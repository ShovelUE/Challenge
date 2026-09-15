# Niagara Gotchas & Footguns (UE 5.8)

Failure modes that compile clean but do the wrong thing (or crash). Each: symptom -> cause -> fix. Sibling docs: `niagara-architecture.md`, `niagara-performance.md`, `niagara-material-integration.md`. Source refs point at `Engine/Plugins/FX/Niagara/Source`.

## Module execution order (Particle Update)

Canonical order inside Particle Update: **Position -> SolveForcesAndVelocity -> Collision/Readers -> Visual (color/scale/renderer-facing)**. Stack runs top-to-bottom; each module mutates the same parameter map in place. Reordering never errors — it silently changes the result.

- Velocity applied after position moves nothing this frame. Symptom: force module has no visible effect / particles look one frame behind. Cause: a Position/integrate module runs *above* SolveForcesAndVelocity, so the new velocity lands after the position write. Fix: keep SolveForces above the position integration; the solve writes velocity, the integrate step consumes it.
- Collision that reads stale position. Symptom: particles tunnel through or bounce late. Cause: Collision module placed before the position update, tests last frame's location. Fix: Collision/Readers sit *after* Position, *before* Visual.
- Color/scale curve overwritten. Symptom: your Set-Color module does nothing. Cause: a later Visual module (Scale Color, Color-over-Life) higher priority in the stack re-writes the attribute. Fix: put the authoritative color write last, or fold into one module. Order = priority; last writer wins.

## GPU sim limitations (ENiagaraSimTarget)

Sim target is `ENiagaraSimTarget { CPUSim, GPUComputeSim }` (`NiagaraCommon.h`), set per-emitter in Emitter Properties. GPU runs as a compute dispatch — many CPU features have no GPU code path.

- GPU emitter with no bounds renders nothing / culls early. Symptom: effect invisible or pops out at screen edges. Cause: GPU can't read particle positions back to the CPU to auto-compute bounds. Fix: set **Fixed Bounds** on the emitter (mandatory for GPU; also the #1 CPU optimization — see `niagara-performance.md`).
- Events silently absent on GPU. Symptom: Event Handler / Generate-Event modules do nothing on a GPU emitter. Cause: **Events are CPU-only** — no GPU event bus exists. Fix: use the **Particle Attribute Reader** DI (`UNiagaraDataInterfaceParticleRead`) as the GPU-safe cross-emitter path (see ordering below).
- Light Renderer emits no lights on GPU. Symptom: added a Light Renderer to a GPU emitter, zero lights. Cause: **Light Renderer is CPU-only** — `IsSimTargetSupported` returns true only for `CPUSim` (`NiagaraLightRendererProperties.h`). Fix: use a CPU emitter for the lights, or a Component Renderer + PointLight component. Keep light counts tiny regardless.
- BP / gameplay can't read GPU attributes. Symptom: Export Particle Data / attribute readback returns nothing. Cause: GPU particle data never round-trips to the game thread cheaply. Fix: do gameplay-coupled logic on a CPU emitter; reserve GPU for pure visuals.
- GPU collision behaves differently from CPU. Symptom: particles pass through thin geometry or collide against nothing. Cause: GPU collision samples the **scene depth buffer** (or a Distance Field), not analytic traces — off-screen / occluded surfaces and thin objects aren't represented; CPU collision uses real world traces. Fix: for reliable collision use CPU line-trace collision; on GPU prefer Distance Field collision and accept depth-buffer limits (no off-screen hits).
- Spawns silently dropped on GPU. Symptom: particle count plateaus below the spawn rate. Cause: a GPU emitter pre-allocates a **fixed max particle count**; once full, new spawns are discarded with no error. Fix: raise the emitter's max count (costs VRAM) or lower spawn rate / lifetime so the working set fits.
- Skeletal Mesh GPU sampling crashes on Vulkan. Symptom: hard crash / GPU hang when a GPU emitter samples a `UNiagaraDataInterfaceSkeletalMesh`. Cause: **GPU skeletal-mesh sampling is D3D12-only** — known platform limitation (the DI source enforces a `bAllowCPUAccess` requirement for the CPU path and warns "may need CPU access ... even when used by GPU emitters", but does not gate the RHI; the Vulkan crash is a runtime platform limitation, not a source guard). Fix: on Vulkan/other RHIs sample on CPU, or drive the effect from a Skeletal Mesh Component sampler that pre-skins on CPU; enable **Allow CPU Access** on the mesh LOD either way.
- GPU-only DIs missing on CPU. Symptom: Grid2D/Grid3D Collection, Neighbor Grid 3D, Distance Field functions don't translate on a CPU emitter. Cause: these DIs report `CanExecuteOnTarget` GPU-only (no VectorVM impl). Fix: put grid/field sims on `GPUComputeSim`; check `CanExecuteOnTarget` before wiring a DI into a CPU stack.

## Attribute Reader (Particle Read DI) ordering

`UNiagaraDataInterfaceParticleRead` (UI name "Particle Attribute Reader") reads another emitter's attributes by index or `NiagaraID`. Works CPU + GPU — the GPU alternative to Events.

- Reader gets zero / garbage from source emitter. Symptom: reads come back empty or one frame stale. Cause: **the source emitter must execute BEFORE the reader** — emitter execution follows top-to-bottom order in the system stack. Fix: drag the source emitter *above* the reader. Binding a *named* source adds a tick dependency (`GetEmitterDependencies` + `RecomputeExecutionOrderForDataInterface`) so the named source is forced first; an unnamed/self read has no such guarantee.
- Reading self returns last frame's data. Symptom: self-referential read is always one frame behind. Cause: by design — self hasn't finished the current frame; the DI function descriptions state "when reading from self this will be the previous frames data". Fix: accept the 1-frame lag for feedback effects, or read a *named* upstream emitter for same-frame values.
- Reorder breaks a working reader. Symptom: coupling that worked stops after you drag emitters around. Cause: you moved the source below the reader. Fix: re-check emitter order; treat top-to-bottom as data-flow order.
- Read-by-index vs read-by-ID mismatch. Symptom: reader tracks the wrong particle as the source spawns/kills. Cause: raw index shifts as particles die and compact; `NiagaraID` is stable. Fix: read by `NiagaraID` when the source population changes over time; index-read only for stable, append-only sources.

## "Map For" node is GPU-only

The **Map For** iteration node (loop over a map/DI, e.g. neighbor-grid / spatial gather) is a **GPU-only** graph construct.

- Map For produces nothing / errors on a CPU emitter. Symptom: graph using Map For yields no output or fails to translate on `CPUSim`. Cause: **Map For does NOT work on CPU** — it lowers to a compute-only loop with no VectorVM (CPU) equivalent. Fix: switch the emitter to `GPUComputeSim`, or restructure the CPU logic without Map For (explicit loop / single-read). Never assume a Map For emitter is CPU-portable.

## Static-switch permutation blow-up

Static switches (`Static Bool`/`Static Enum` inputs) are compile-time branches; each combination is a separate compiled permutation of the script.

- Compile times explode / editor stalls on save. Symptom: a module with several static switches takes seconds-to-minutes to compile, especially on GPU. Cause: permutations multiply — N static bools = 2^N variants, times enum widths, times CPU+GPU. Fix: prefer **runtime** bool/enum inputs unless the branch must strip code (dead-code / unused-DI removal). Reserve static switches for genuine feature toggles; collapse redundant ones.
- Shared module bloats every user. Symptom: one edited module recompiles a whole project's systems slowly. Cause: static-switch surface on a widely-used module fans permutations across every consumer. Fix: keep static-switch count low on shared/library modules; push variant logic into thin wrapper modules.

## Deterministic random (seeds & determinism)

Determinism is opt-in per **emitter** and per **system**: `bDeterminism` (default `false`) + `RandomSeed` (`UNiagaraEmitter`, `UNiagaraSystem`; `NeedsDeterminism()`/`GetRandomSeed()`).

- "Random" effect differs every play / every instance. Symptom: can't reproduce a bug, or two copies look different. Cause: `bDeterminism` disabled -> a fresh `RandomSeed` is generated per instance on reset (header: "When disabled we will generate a RandomSeed per instance on reset which is not deterministic"). Fix: enable **Deterministic** on the emitter/system and set a `RandomSeed`.
- All instances identical / visibly synchronized. Symptom: 20 copies of the effect move in lockstep. Cause: determinism on with the same seed and no per-instance variance. Cause detail: system uses `RandomSeed + component RandomSeedOffset`. Fix: rely on the per-component `RandomSeedOffset` (variance between components while each is reproducible), or drive variance from a per-instance User param — not from wall-clock randomness.
- GPU random doesn't match CPU. Symptom: same seed, different result CPU vs GPU. Cause: RNG streams differ across sim targets; determinism guarantees repeatability *within* a target, not cross-target parity. Fix: don't compare CPU and GPU numerically; pick one target for gameplay-visible determinism.
- Seed reproducible in editor, not across versions. Symptom: a seeded effect looks different after an engine upgrade. Cause: determinism is stable within a build, not a cross-version contract — module internals / RNG can change. Fix: don't bake exact seeded frames into gameplay expectations; re-verify hero seeds after upgrades.

## Warm-up spikes

Warm-up simulates N seconds before the first visible frame so looping effects appear already-running (rain mid-fall, established fire). Cost is a synchronous burst of ticks at spawn.

- Hitch every time the effect spawns. Symptom: frame spike on activation, worst on pooled/repeated spawns. Cause: warm-up runs its whole tick budget synchronously on the spawn frame; large time / fine tick delta on a big GPU system = expensive burst. Fix: keep **warm-up time small** and **tick delta coarse**; use warm-up only on effects that must not "start empty." Lightweight/Stateless emitters are closed-form over age -> need no warm-up. Tune via `niagara` timing actions (`set_warmup_profile`, `set_fixed_tick_delta`).
- Warm-up result looks wrong / diverges. Symptom: warmed state doesn't match the settled look. Cause: coarse warm-up tick delta changes integration/collision results vs the real frame delta. Fix: trade accuracy for cost knowingly; if the settled look must be exact, warm fewer seconds at a delta near runtime.

## Parameter naming rules

Parameter/attribute names become HLSL symbols and object/package names. The translator sanitizes them, so an illegal name compiles but under a mangled identifier.

- Parameter with a space "vanishes" or collides. Symptom: `My Param` and `MyParam` clash, or a spaced name can't be referenced from custom HLSL / scratch. Cause: **no spaces allowed** — `FNiagaraHlslTranslator::GetSanitizedSymbolName` strips spaces from the emitted HLSL symbol (space is in the skip set), and `FNiagaraUtilities::SanitizeNameForObjectsAndPackages` replaces invalid object chars with `_`. Two visibly-different names can sanitize to the same symbol. Fix: **no spaces in parameter names**; use `CamelCase` or `_`. Same for custom HLSL node inputs and DI function params.
- Custom HLSL can't find an attribute. Symptom: `Particles.My Attr` won't compile in a Custom HLSL node. Cause: the in-graph name has a space / illegal char that doesn't survive symbol generation. Fix: rename the attribute to a valid identifier before referencing it in HLSL.
- Leading digit / reserved word breaks translation. Symptom: name starting with a number or matching an HLSL keyword fails or gets remapped. Cause: HLSL identifier rules + keyword-replacement map in the translator. Fix: start names with a letter; avoid HLSL keywords (`float`, `in`, `out`, `sample`, ...).
- Wrong namespace prefix = attribute not found / not persisted. Symptom: value resets each frame, or a Set node targets the wrong scope. Cause: the leading namespace is meaningful — `Particles.` (per-particle, persists across Update), `Emitter.`/`System.` (shared scope), `User.` (exposed to BP/instance), `Transient.`/`Local.` (this-script-only, not persisted). Fix: name to the intended scope; use `Particles.` for anything that must survive frame-to-frame.

## Simulation stages

Named GPU compute passes (grids, fluids, multi-pass solves) with an iteration count/source, run after Particle Update, ordered top-to-bottom, each can read the prior stage's output.

- Stage reads its own writes mid-pass. Symptom: feedback / diffusion looks wrong or unstable. Cause: within one stage a cell may read values another thread is still writing (race). Fix: split read and write across **two stages** (ping-pong buffers), or use a Grid Collection's separate read/write tiles.
- Wrong iteration source. Symptom: stage runs per-particle when you wanted per-grid-cell (or vice-versa). Cause: iteration source set to Particles vs the Data Interface (grid). Fix: set the stage's iteration source to the grid DI for per-cell work; particle count for per-particle.

## Data Channel write is CPU-only

Data Channels are the cross-system / BP <-> Niagara / world-space bus. Write via `UNiagaraDataInterfaceDataChannelWrite`, read via `UNiagaraDataInterfaceDataChannelRead`.

- GPU emitter can't write a channel. Symptom: Write-Data-Channel functions do nothing / don't appear on a GPU emitter. Cause: **Data Channel Write is CPU-only** — the write DI sets `bSupportsGPU = false` ("Write is not supported on GPU"; can't do direct index writes into the shared NDC buffer on GPU). Fix: author the channel from a CPU emitter or Blueprint; **GPU emitters can only read**.
- GPU reader sees no data. Symptom: GPU emitter reads an empty channel that CPU systems see fine. Cause: the written buffer wasn't published to GPU. Fix: enable "Visible to GPU systems" (`bPublishToGPU`) on the write, or rely on the automatic CPU->GPU spawn-data forwarding; see `niagara-architecture.md`.

## Renderer & sorting

- Paying for sort you don't need. Symptom: extra GPU cost on a big additive emitter. Cause: sort mode left on a value that sorts every frame. Cause detail: **additive blending is order-independent** — the result is the same regardless of draw order. Fix: set Sort Mode to **None** on additive/opaque emitters (free perf); only translucent-alpha needs back-to-front sorting.
- Translucent particles pop / sort wrong. Symptom: near/far particles flicker over each other. Cause: per-particle sorting is approximate (sorts by depth key, not per-pixel). Fix: reduce overlap/overdraw, use additive where the look allows, or accept the approximation; see `niagara-performance.md`.
- Sprites face the wrong way. Symptom: camera-facing looks off or ribbons twist. Cause: alignment/facing mode mismatch (Camera-Facing vs Velocity-Aligned vs Custom). Fix: pick the facing mode deliberately per renderer; ribbons need a consistent up-vector. See `niagara-material-integration.md`.

## Dynamic Parameters (material comms)

Particle -> material channel is the **Dynamic Parameter**: up to 4 slots x 4 channels = 16 floats.

- Material ignores the particle value. Symptom: Dynamic Parameter node in the material reads 0 / constant. Cause: the emitter isn't writing that slot, or the material's Dynamic Parameter index doesn't match the renderer binding. Fix: add a Set Dynamic Parameters module, match slot index on both sides, and enable the material usage flag. Details in `niagara-material-integration.md`.
- Ran out of channels. Symptom: need more than 16 floats of per-particle material data. Cause: hard 4x4 limit. Fix: pack booleans/small values into shared channels, or move data into a texture/curve the material samples.

## Scalability & tick

- Effect disappears on lower scalability. Symptom: works on Epic, gone on Medium/Low. Cause: an Effect-Type / scalability rule culls or count-scales the system by distance/quality. Fix: check the system's Effect Type and scalability settings; don't rely on gameplay-critical particles that scalability can cull.
- Fixed tick delta changes the look. Symptom: enabling Fixed Delta Time alters motion/collision vs variable framerate. Cause: integration/collision are delta-dependent; fixed delta decouples sim from frame rate (good for determinism, different result). Fix: choose Fixed Delta for reproducibility, tune modules against that delta; pair with warm-up delta (see above).

## Pooled reuse leftovers

- Pooled effect starts mid-state / wrong color. Symptom: a re-activated pooled `UNiagaraComponent` shows attributes from its previous life. Cause: pooled reuse skips full re-init; stale emitter/particle state persists. Fix: ensure a clean reset on activate (User params re-pushed, no persistent state assumed), or don't pool systems that carry heavy state.
