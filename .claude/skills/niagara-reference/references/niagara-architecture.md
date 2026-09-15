# Niagara Architecture (UE 5.8)

System > Emitter > Module hierarchy:

- `UNiagaraSystem` — the asset you spawn. Owns N emitter handles + system scripts + user-exposed parameters.
- Emitter — runs particle scripts (Spawn/Update), an emitter script, event handlers, sim stages, and renderers.
- Module — an HLSL/graph snippet stacked in a script; execution order = stack order.
- Renderer — turns final particle attributes into draw output (Sprite / Mesh / Ribbon / Light / Component / Decal).

This doc: sim-target choice, emitter modes, lifecycle stages, parent-child comms, data interfaces, archetypes, warm-up/pooling. Siblings: `niagara-performance.md`, `niagara-gotchas.md`, `niagara-effect-recipes.md`, `niagara-material-integration.md`.

## CPU vs GPU decision tree

Sim target = `ENiagaraSimTarget` (`NiagaraCommon.h`): values `CPUSim` / `GPUComputeSim`. Set per-emitter in Emitter Properties.

| Signal | -> Target |
|--------|-----------|
| < 100 particles | CPU |
| 100–1000 particles | test both, profile |
| > 1000 particles | GPU |
| Needs Events / spawn-from-other-emitter | CPU (Events are CPU-only) |
| Needs CPU->game readback (BP reads attributes, Export Particle Data) | CPU |
| Light Renderer, most gameplay callbacks | CPU |
| Heavy per-particle math, collision-heavy, flipbook smoke | GPU |
| GPU-only DIs (Distance Field, Grid2D/3D, Neighbor Grid) | GPU |

Rules of thumb:

- CPU cost scales with particle count x VM instruction count. GPU has fixed dispatch overhead but very cheap per-particle work.
- GPU **requires fixed bounds** — no CPU readback exists to auto-compute them. CPU can auto-calc bounds, but fixed bounds is still the #1 optimization either way.
- **1 emitter x 1000 particles beats 10 emitters x 100.** Per-emitter overhead (dispatch, bounds, tick, renderer) is fixed, so fewer fatter emitters win. See `niagara-performance.md`.
- Most CPU-only features have a GPU alternative: Events -> Attribute Reader; Light Renderer -> Component Renderer + PointLight. See `niagara-gotchas.md`.
- Don't flip to GPU reflexively — a 200-particle CPU emitter often beats the GPU dispatch fixed cost. Profile the middle band.

## Lightweight (Stateless) emitters — UE 5.4+

Editor UI calls them **Lightweight**; the code name is **Stateless**.

- `ENiagaraEmitterMode` (`NiagaraEmitterHandle.h`): `Standard` vs `Stateless`.
- Class `UNiagaraStatelessEmitter : UNiagaraEmitterBase`; modules are `UNiagaraStatelessModule`.
- New-emitter picker offers a "Lightweight" template; the viewport tags such emitters `[Lightweight]`.

How they work:

- **No per-particle simulation state.** Position/color/size are closed-form functions of particle age evaluated from a fixed module template — there is no Update integration loop, so tick cost is ~zero.
- Ideal for high-count simple ambient FX: sparks, embers, falling leaves, dust motes, drifting snow — anything expressible as spawn params + deterministic curves over lifetime.
- Warm-up-free: because output is a pure function of age, they always look "already running" without simulating history.

Limits:

- Only the curated stateless module set — no arbitrary custom HLSL, no Events, no reading other emitters, no collision/state feedback.
- Still marked experimental; a `Lightweight` validation rule flags disallowed usage in a system.
- Pick Lightweight first for cheap ambient FX; fall back to a Standard CPU/GPU emitter only when you need genuine per-particle state.

## Lifecycle / execution stages

Per frame, scripts run in this fixed order:

1. **System Spawn / System Update** — system scope: spawn-count decisions, system attributes, whole-system state.
2. **Emitter Spawn / Emitter Update** — emitter scope: emitter state (loop, scalability), spawn rate + bursts.
3. **Particle Spawn** — once per new particle: init position, velocity, color, lifetime, size, sprite/mesh params.
4. **Particle Update** — every frame per live particle: forces, aging, collision, curve reads, kill conditions.
5. **Event Handlers** (CPU only) — react to events emitted this frame by this or another emitter.
6. **Simulation Stages** (GPU-centric) — extra named compute passes with an iteration count + source binding; used for grids, fluids, multi-pass solves. Ordered; a stage can read the prior stage's output.
7. **Renderers** — read final attributes and produce draw data.

Ordering notes:

- Module order **within** Particle Update matters: Position -> SolveForcesAndVelocity -> Collision/Readers -> visual/color. Reordering silently changes the result (see `niagara-gotchas.md`).
- Emitter order **within** the system matters for cross-emitter reads (see Attribute Reader below).

## Parent-child / emitter-to-emitter communication

Three mechanisms; pick by sim target and coupling distance.

**Events (CPU only).**

- One emitter writes an Event payload (Location / Death / Collision / Generic); another emitter's Event Handler consumes it to spawn or react.
- Classic use: spawn sparks where a particle collided, spawn smoke on particle death.
- Free on the reader until events actually fire. **Not available on GPU** — use Attribute Reader instead.

**Attribute Reader / Particle Read DI (CPU + GPU).**

- `UNiagaraDataInterfaceParticleRead` — editor DisplayName "Particle Attribute Reader".
- One emitter reads another emitter's particle attributes by index or `NiagaraID`. This is the **GPU-safe alternative to Events** and the standard way to couple emitters on GPU.
- **Ordering constraint: the source emitter must execute BEFORE the reader** (top-to-bottom emitter order in the stack). Reading a *named* source adds a tick dependency so it runs first.
- Reading from **self** returns the **previous frame's data** (stated directly in the DI's function descriptions) — self hasn't finished the current frame yet. Read a named earlier emitter for same-frame data.

**Data Channels.**

- Decoupled pub/sub bus for cross-system, BP <-> Niagara, and world-space data. Backed by a `UNiagaraDataChannel` asset (referenced via `UNiagaraDataChannelAsset`).
- Write: `UNiagaraDataInterfaceDataChannelWrite` ("Data Channel Writer"). Read: `UNiagaraDataInterfaceDataChannelRead` ("Data Channel Reader").
- **Writing is a CPU path.** Visibility flags — "Visible to CPU systems" / "Visible to GPU systems" (`bPublishToCPU` / `bPublishToGPU`) — publish the written buffer so **GPU emitters can read** it. GPU can only *read* a channel, never author one.
- Enable GPU visibility only when a GPU emitter reads the channel directly; CPU-published spawn data is forwarded to the GPU automatically otherwise (avoids paying for the GPU copy you don't need).
- Use when Events/readers (same-system only) can't reach: one impact broadcast to any listening system, gameplay -> FX fan-out, cross-system coordination.

Decoupling ladder (tightest -> loosest):

- Same-emitter attributes -> Particle Read (same system, GPU-ok) / Events (same system, CPU-only) -> Data Channels (cross-system / world / Blueprint).

## Data interfaces overview

DIs (`UNiagaraDataInterface` base) expose external data + functions to particle scripts. Each declares `CanExecuteOnTarget` (CPU / GPU / both) — check it before assuming GPU support. Common families:

- **Mesh/geometry sampling:** Static Mesh, Skeletal Mesh (GPU skel sampling is D3D12-only — crashes on Vulkan), Spline.
- **Spatial/field:** Distance Field, Grid2D / Grid3D Collection, Neighbor Grid 3D, Vector Field (mostly GPU).
- **Cross-emitter/system:** Particle Attribute Reader, Data Channel Read / Write (above).
- **Curves & math:** Curve, Vector/Color curves, Camera, Random.
- **Gameplay/IO:** Collision Query, Export Particle Data (CPU->game), Audio, User Parameters.

Guidance:

- Prefer curves / user params over per-frame Blueprint pushes.
- Keep DI function calls out of hot per-particle loops when a single spawn-time read suffices.

## Common system archetypes

- **Single-emitter ambient (Lightweight):** dust, embers, snow — one stateless emitter, high count, sprite renderer.
- **Layered impact / explosion (multi-emitter):** flash + core + smoke + sparks + debris as separate emitters in one system; sparks/debris spawn via Events or Particle Read off the core. See `niagara-effect-recipes.md`.
- **GPU volumetric:** flipbook smoke/fire, thousands of GPU sprites, fixed bounds, curve-driven color/opacity.
- **Ribbon trails:** projectiles / swords — ribbon renderer, one particle chain, usually CPU for gameplay hookup.
- **Grid/fluid sim:** Grid2D/3D + simulation stages, GPU only.
- **Mesh particles:** debris/shells — mesh renderer, moderate count, collision on CPU or GPU.

## Warm-up & pooling

**Warm-up.**

- System simulates N seconds (or ticks) before the first visible frame so looping/ambient effects appear already-running (rain mid-fall, fire established).
- Set on the system: warm-up time + warm-up tick delta.
- Cost = a synchronous burst of ticks at spawn. Heavy warm-up on a large GPU system causes a hitch — keep tick delta coarse and time small, and apply only to effects that must not "start empty."
- Lightweight/stateless emitters need no warm-up (closed-form over age).
- `niagara` timing actions tune this: `set_warmup_profile`, `set_fixed_tick_delta`.

**Pooling.**

- Reuse `UNiagaraComponent`s instead of spawn/destroy churn. `SpawnSystemAtLocation` / `SpawnSystemAttached` take a Pooling Method (`AutoRelease` / `ManualRelease`).
- Pooled components reset + re-activate, skipping allocation and first-tick bind cost. Use for frequent one-shots: impacts, muzzle flashes, footsteps.
- Combine with fixed bounds and modest warm-up.
- Watch: reuse must fully reset — leftover attributes/emitter state from the prior life is a classic pooled-FX bug (see `niagara-gotchas.md`).
