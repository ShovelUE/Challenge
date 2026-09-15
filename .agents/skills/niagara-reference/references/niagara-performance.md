# Niagara Performance (UE 5.8)

Budgets, cull knobs, and the per-frame costs that decide whether an effect ships. Order of impact: fixed bounds > emitter count > overdraw/material > sort mode > collision. Set bounds first, cut emitters second, everything else is tuning. Siblings: `niagara-architecture.md` (sim-target choice, Lightweight emitters), `niagara-gotchas.md` (GPU limits, warm-up spikes), `niagara-effect-recipes.md`.

## Particle-count budgets

| Sim target | Sweet spot | Why |
|-----------|-----------|-----|
| CPU | < 100 particles | Cost scales with count x VM instruction count; runs on worker threads, competes with game logic |
| CPU/GPU | 100–1000 | Profile both. CPU wins if low count or needs readback; GPU wins if per-particle math heavy |
| GPU | > 1000 particles | Fixed dispatch overhead amortizes; per-particle math is cheap on-GPU |

- GPU count ceilings are memory-bound, not free. Per-emitter GPU buffer element cap is governed by `fx.Niagara.Emitter.MaxGPUBufferElements`.
- CPU particles readback-cost the game thread if attributes are exported (`ExportParticleData`, Light Renderer, BP reads). GPU cannot cheaply hand data back — see `niagara-architecture.md`.
- Count is not the whole cost: overdraw (below) usually caps a full-screen effect long before particle math does.

## Fixed bounds — THE #1 optimization

**ALWAYS set fixed bounds.** GPU emitters REQUIRE them (no CPU readback exists to compute a bounding box, so dynamic bounds are unavailable). Without fixed bounds a system either can't cull correctly or pays per-frame bounds recompute.

Why it matters: bounds drive frustum/visibility culling and occlusion. A too-large or missing box means the effect never culls off-screen and keeps ticking + rendering. A too-small box pops the effect out while still visible.

Where set (source-confirmed, UE 5.8):

| Scope | Setting | Notes |
|-------|---------|-------|
| System | `bFixedBounds` toggle + `FixedBounds` (`FBox`) | System Properties. `SetFixedBounds()` at runtime. System fixed bounds **override** emitter bounds. |
| Emitter | `CalculateBoundsMode` = `ENiagaraEmitterCalculateBoundMode` | `Dynamic` (CPU-only, per-frame recompute), `Fixed` (uses emitter `FixedBounds`), `Programmable` (set from script/BP; no bounds if unset) |

- Emitter `Dynamic` mode is explicitly CPU-only in source — pick `Fixed` for any GPU emitter.
- Default fixed box is `FBox(-100, 100)`; size it to the real worst-case travel of the effect (moving/attached effects need the box that contains the whole motion, or set bounds in local space and move the component).
- Dynamic-bounds expansion is tunable via `fx.Niagara.EmitterBounds.DynamicExpandMultiplier` / `...DynamicSnapValue`, but Fixed is cheaper — prefer it.

## Emitter-count impact

**1 emitter x 1000 particles beats 10 emitters x 100.** Per-emitter overhead (tick, dispatch, bounds merge, renderer setup) is fixed and paid regardless of particle count, so fewer fatter emitters win.

| Layout | Relative overhead |
|--------|------------------|
| 1 emitter, 1000 particles | 1x fixed emitter overhead |
| 10 emitters, 100 particles each | ~10x fixed emitter overhead, same particle work |

- Merge emitters that share a sim target + renderer type. Use particle attributes / material switches to vary look instead of splitting into more emitters.
- **Lightweight (Stateless) emitters, UE 5.4+** (`UNiagaraStatelessEmitter`): near-zero tick cost — particle state is closed-form over age, no Update-loop integration. First choice for high-count simple ambient FX (sparks, embers, dust, snow). Details in `niagara-architecture.md`.
- Fewer emitters also means fewer draw calls (one renderer per emitter typically maps to one batch).

## Overdraw reduction

Overdraw = same pixel shaded many times by stacked translucent particles. The dominant cost of most sprite FX; a handful of huge additive sprites can cost more than 10k tiny ones.

- Shrink sprites; kill particles once faded (don't let alpha≈0 particles linger and still shade pixels).
- Fewer, denser particles over many large transparent ones. Reduce spawn rate before reducing sprite quality.
- Use opaque or masked blend where the look allows — opaque writes depth, skips blending, and does not sort.
- Soft particles / camera-distance fade to avoid hard intersection stacking (see `niagara-material-integration.md`).
- Enable per-sprite frustum culling: `bEnableCameraDistanceCulling` / camera-distance cull on the renderer trims off-screen and far sprites.
- Watch large SubUV/flipbook smoke sheets — biggest overdraw offenders; cap their on-screen size via scalability.

## Sort-mode costs

Sorting orders particles back-to-front so translucency blends correctly. It costs a per-frame sort over live particles (GPU sort for GPU sims). `ENiagaraSortMode` (source: `NiagaraGPUSortInfo.h`, used on Sprite/Mesh renderers), values:

| `ENiagaraSortMode` | Cost | Use |
|--------------------|------|-----|
| `None` | free (default) | Additive/opaque — order-independent |
| `ViewDepth` | sort key = depth to camera near plane | Alpha-blended translucency |
| `ViewDistance` | sort key = distance to camera origin | Alpha-blended, radial |
| `CustomAscending` | sort by bound attribute, low draws under high | Custom (default binding `Particles.NormalizedAge`) |
| `CustomDecending` | sort by bound attribute, high draws under low | Custom (note: engine spells it "Decending") |

**Additive materials don't need sorting — set sort mode to `None` for free perf.** Additive/modulate blending is commutative, so draw order does not change the result; sorting them is pure wasted work. Default is already `None` — only raise it for straight alpha-blend translucency.

- Sprite renderers expose `bSortOnlyWhenTranslucent` — leave on so opaque materials never sort even if a mode is set.
- `SortPrecision` (`ENiagaraRendererSortPrecision`) trades sort accuracy vs cost; Default is fine for most.

## Mesh vs sprite tradeoffs

| | Sprite | Mesh |
|--|--------|------|
| Per-particle GPU cost | cheap (2 tris, camera-facing quad) | high (full mesh vert/tri count x particle count) |
| Overdraw | high (large transparent quads) | low (opaque solids write depth) |
| Best for | smoke, fire, sparks, magic, high count | debris, shells, rocks, gears, gibs, low-medium count |
| Lighting | flat / faked | real normals, real shadows |
| Budget rule | count-limited by overdraw | count-limited by triangles |

- Mesh particles: keep source mesh low-poly, add LODs, avoid at high counts. Prefer instanced-static-mesh-style density only for tens–low-hundreds.
- Sprites lose to meshes when the shape needs real silhouette/lighting; meshes lose to sprites for any soft/volumetric look.

## Shader / material budget

Material instruction count multiplies by every shaded pixel, so it compounds with overdraw.

- Keep particle materials cheap: minimize texture samples, avoid heavy math per pixel, prefer `Unlit` shading where possible.
- Translucency is the expensive blend mode (no early-Z, full overdraw); use `Masked`/`Opaque` when the look permits.
- Dynamic Parameters (4 slots x 4 channels) push per-particle data to the material without extra emitters — cheaper than splitting looks across emitters. See `niagara-material-integration.md`.
- Check shader complexity view mode; a full-screen translucent effect in the red is an overdraw+instruction problem, not a particle-count one.

## Scalability integration

Scalability lets one system auto-scale by platform/quality without editing the asset. Two layers: global **quality level** cvars and per-system **Effect Type** settings.

Quality / detail cvars (source-confirmed, `NiagaraPlatformSet.cpp` / scalability):

| CVar | Effect |
|------|--------|
| `fx.Niagara.QualityLevel` | Global quality level (0=Low … 4=Cinematic); drives platform-set filtering + `Engine.QualityLevel` param |
| `fx.Niagara.QualityLevel.Min` / `.Max` | Clamp the effective quality range |
| `fx.Niagara.Scalability.CullingMode` | Master switch for scalability culling |
| `fx.Niagara.Scalability.DistanceCulling` | Toggle distance-based culling |
| `fx.Niagara.Scalability.InstanceCountCulling` | Toggle instance-count culling |
| `fx.Niagara.Scalability.GlobalBudgetCulling` / `fx.Niagara.UseGlobalFXBudget` | Scale down FX when the global FX time budget is exceeded |
| `fx.Niagara.AllowCullProxies` | Allow cheap proxy stand-ins for culled systems |
| `fx.NiagaraAllowRuntimeScalabilityChanges` | Let scalability re-evaluate live |

**Effect Types** (`UNiagaraEffectType`) carry per-quality-level `FNiagaraSystemScalabilitySettings` (+ emitter-level `FNiagaraEmitterScalabilitySettings`). Assign every system an Effect Type. Key knobs:

- `bCullByDistance` + `MaxDistance` — cull past a distance.
- `bCullMaxInstanceCount` + `MaxInstances` — cap total instances of this Effect Type; `bCullPerSystemMaxInstanceCount` + `MaxSystemInstances` caps a single system.
- `ENiagaraCullReaction` `CullReaction` — what culling does (deactivate / kill / pause-and-resume, etc.).
- `UNiagaraSignificanceHandler` (`...Distance` / `...Age`) — when over the instance cap, keep the N most significant, cull the rest (else cap is spawn-time only).
- `CullProxyMode` + `MaxSystemProxies` (default 32), `VisibilityCulling`, `BudgetScaling`.
- `UpdateFrequency` (`ENiagaraScalabilityUpdateFrequency`) — how often scalability re-checks (High/Medium/Low), a cost/responsiveness tradeoff.

Use platform-set overrides on emitters/renderers to drop spawn counts, disable emitters, or force CPU→cheaper paths at low quality — the same asset scales from mobile to cinematic.

## Collision costs

Collision is opt-in per emitter via a Collision Query DI or a Collision module. Cost and fidelity differ sharply by method.

| Method | Sim | Cost | Fidelity / limits |
|--------|-----|------|-------------------|
| GPU distance-field collision | GPU | cheap, scales to high counts | Needs Global Distance Field enabled; approximate; misses thin/non-DF geometry |
| GPU depth-buffer collision | GPU | cheapest | Screen-space only — no collision with off-screen or occluded surfaces |
| CPU collision (ray/sweep) | CPU | expensive per particle, scales with count | Accurate world collision, physics traces; keep counts low |

Source-confirmed DI: `UNiagaraDataInterfaceCollisionQuery` — `RequiresGlobalDistanceField()` returns true and `RequiresDepthBuffer()` returns true (enabling it forces those GPU resources). Its GPU query functions are `QueryMeshDistanceFieldGPU` (distance field) and `QuerySceneDepthGPU` (depth buffer); CPU paths are `PerformCollisionQuerySyncCPU` / `PerformCollisionQueryAsyncCPU`. For precise per-mesh GPU collision there is `UNiagaraDataInterfaceRigidMeshCollisionQuery`.

- Prefer GPU depth-buffer for cheap "particles rest on visible surfaces" (rain splashes, sparks); accept the off-screen blind spot.
- Prefer GPU distance-field when off-screen/occluded collision matters and the Global Distance Field is available.
- Reserve CPU collision for low-count, gameplay-accurate needs. Disable globally via `fx.Niagara.Collision.CPUEnabled 0` to audit cost.
- Collision runs in Particle Update after forces/velocity — order matters (`niagara-gotchas.md`).
