# Material Performance (UE 5.8)

Budgets, sampler limits, permutation math, batching, and the tools to measure it all. Cycle costs below are rough hardware/driver approximations for reasoning about relative cost — NOT engine constants. Measure with Platform Stats before trusting any number.

## Instruction Budgets

Base-pass pixel-shader instruction counts (Stats window "Instructions"). Guidance, not hard limits — mobile/VR halve these.

| Domain | Target | Notes |
|--------|--------|-------|
| Opaque | < 150 | Bulk of scene; keep tight |
| Translucent | < 200 | Overdraw multiplies real cost; count = per-pixel |
| Post-process | < 100 | Runs full-screen every frame |

- Translucent/masked also add a separate shader per lighting mode + shadow/depth passes — instruction count understates true GPU load.
- "Base pass shader" line in Stats is the number to watch; vertex count matters less on pixel-bound scenes.

## GPU Cycle Costs (approximate)

Relative op cost for math-vs-texture decisions. Real cost depends on GPU, precision, and whether the op vectorizes. Treat as ordering, not truth.

| Op | ~Cycles | Note |
|----|---------|------|
| MAD / Add / Mul / Dot | 4 | Cheapest; the baseline unit |
| Division | 20 | Multiply by reciprocal when reused |
| Pow / Sin / Cos / Exp / Log | 16 | Transcendental; avoid per-pixel loops |
| Tan | 52 | Rare in materials; refactor out |
| Texture sample | varies | Latency-bound, not ALU-bound — often free if ALU-heavy shader hides it |

- A texture lookup trades ALU for bandwidth + a sampler slot. On ALU-bound shaders, baking math into a texture (LUT) can win; on bandwidth-bound / many-sample shaders, recomputing math wins. There is no universal answer — profile.
- `1/x` then `*` beats repeated `/x`. Precompute constants outside the graph (they fold at compile).

## Sampler Budget

- **Hard limit: 16 samplers per material.** Source-confirmed: `MaxSamplers = 16` (`DataDrivenShaderPlatformInfo.cpp`), enforced via `FDataDrivenShaderPlatformInfo::GetMaxSamplers()` in material compilation (`MaterialExpressions.cpp`, `ShaderCompiler.cpp`). Exceeding it fails compile with a sampler-count error.
- A **sampler** is distinct from a texture *reference*. Multiple TextureSample nodes pointing at one texture can share a sampler; the cost is the sampler *source*, not the texture count.
- `SamplerSource` on a TextureSample node (`ESamplerSourceMode`, default `SSM_FromTextureAsset`) picks the slot behavior:

| Enum (display) | Consumes slot? | Behavior |
|----------------|----------------|----------|
| `SSM_FromTextureAsset` ("From texture asset") | **Yes** — one per unique texture | Address/filter from the texture asset |
| `SSM_Wrap_WorldGroupSettings` ("Shared: Wrap") | **No** | Wrap addressing, filter from world texture group |
| `SSM_Clamp_WorldGroupSettings` ("Shared: Clamp") | **No** | Clamp addressing, filter from world texture group |
| `SSM_TerrainWeightmapGroupSettings` | No | Hidden; terrain weightmaps only |

- **Rule:** set every non-tiling-critical TextureSample to **Shared: Wrap** (or Clamp). Shared samplers do NOT count against the 16, so a material can bind far more than 16 textures as long as ≤16 use per-asset samplers. Reserve per-asset samplers for textures needing custom wrap/filter that differs from world settings.
- ~3 samplers are already reserved by the engine (lightmaps, shadow, etc.) on some platforms — effective per-asset budget is lower than 16. Prefer Shared aggressively.

## Static-Switch Permutation Math

- Each `StaticBoolParameter` / static-switch (`UMaterialExpressionStaticSwitchParameter`) **doubles** the compiled shader permutation count: N switches → **2^N** permutations.
- Every combination is a separate shader that cooks, ships, and warms the PSO cache. Cost is in build time, package size, and hitching — not runtime ALU.

| Static switches | Permutations |
|-----------------|--------------|
| 1 | 2 |
| 3 | 8 |
| 6 | 64 |
| 10 | 1024 |

- **Keep ≤ ~6 static switches per master material.** Beyond that, split into separate master materials or move the branch to dynamic.
- Static branch = compile-time, zero runtime cost, but permutation blow-up. Dynamic branch (`StaticBool`-free, runtime `if`) = one shader, runtime cost + both sides may execute. See `material-systems.md` for the static-vs-dynamic decision.
- Static-switch parameters live in Material Instances (no recompile of the master to flip them, but each *value combination used* still needs its permutation cooked).

## Blend-Mode Costs

Cheapest → most expensive, roughly:

| Blend mode | Cost | Notes |
|------------|------|-------|
| Opaque | Lowest | Writes depth, early-Z, no sorting |
| Masked | Low–mid | `clip()`; disables early-Z, one shader; **clip disabled on Nanite** (see below) |
| AlphaComposite | Mid | Correct for premultiplied/RT alpha — use instead of Translucent for UI/RT |
| Translucent | High | No depth write, CPU sort per draw, overdraw stacks, no early-Z |
| Additive / Modulate | High | Overdraw-bound like Translucent |

- **Never use `BLEND_Translucent` for render-target alpha** — use **AlphaComposite** (premultiplied). Translucent double-applies alpha.
- Masked is not free: it breaks early-Z and forces the whole pixel shader before the clip. On Nanite meshes `clip()`/PixelDepthOffset masking runs in a compute path — `clip()` is effectively disabled and `ddx/ddy` return 0. Prefer opaque + dither, or a proper Nanite-masked setup.
- Translucent cost scales with screen coverage × overdraw layers, independent of instruction count — a cheap translucent shader over full screen still hurts.

## CPD (Custom Primitive Data) vs DMI (Dynamic Material Instance)

Both feed per-instance scalar/vector values into a material. The batching consequence is the whole story.

| | Custom Primitive Data | Dynamic Material Instance |
|--|----------------------|---------------------------|
| Draw-call batching | **Preserved** — instances stay in one draw | **Broken** — each unique DMI = own draw call |
| Data path | Per-primitive float array on the component (`SetCustomPrimitiveDataFloat/Vector`) read via the `PerInstanceCustomData` / CPD material nodes | New `UMaterialInstanceDynamic` per actor at runtime |
| Material node | `UMaterialExpressionPerInstanceCustomData` (float) / `...PerInstanceCustomData3Vector` — `DataIndex` selects the slot | Scalar/Vector Parameter nodes |
| Runtime alloc | None (data on component) | Allocates a material instance object per call |
| When | Per-instance color/mask/state, many identical meshes | Rare, per-object, complex param changes; small instance counts |

- **Prefer CPD.** DMIs multiply draw calls — 500 crates with 500 DMIs = 500 draws; with CPD they batch to few draws. Source-confirmed CPD path: `UMaterialExpressionPerInstanceCustomData` with `DataIndex` + `ConstDefaultValue` fallback.
- CPD indices are shared across the primitive; document your slot map (e.g. 0=tintR,1=tintG,...). Set on the component via `SetCustomPrimitiveDataFloat(Index, Value)`.
- Use `MaterialFloat` (== `half`) in Custom HLSL for portability; it does not change batching but affects mobile precision. See the HLSL guide sibling.

## Debugging & Measuring

- **Shader Complexity view** (viewport `Optimization Viewmodes > Shader Complexity`, or `viewmode shadercomplexity`): green→red = cheap→expensive per-pixel; white/pink = over budget. Green-to-red also stacks with overdraw, so translucent layers read hot. Use `ShaderComplexityWithQuadOverdraw` to see quad-overdraw waste.
- **Platform Stats / Stats window** (Material Editor → *Window > Platform Stats*, or the Stats panel): live instruction count, sampler count, texture count, and per-shader-platform estimates. This is the authoritative per-material number — check it after every graph change.
- **Material Stats overlay** in the graph editor toggles base-pass instruction + sampler counts inline.
- Useful `r.` cvars (console / DefaultEngine.ini):

| Cvar | Purpose |
|------|---------|
| `r.ShaderComplexity.*` | Tune complexity-view thresholds |
| `profilegpu` (cmd) / `Ctrl+Shift+,` | Per-pass GPU timing breakdown |
| `r.Shaders.Optimize` | 0 to debug generated HLSL (never ship 0) |
| `stat GPU` | Live GPU pass timings |
| `stat SceneRendering` | Draw-call & primitive counts (batching check) |
| `r.DumpShaderDebugInfo` | Emit generated shader source for inspection |
| `DumpMaterialStats` (cmd) | Batch instruction/sampler report across materials |

- Verify batching held: after switching DMI→CPD, watch `stat SceneRendering` draw-call count drop. If it didn't, a DMI or unique material instance is still in the path.
- The Stats window number is per shader platform — check the target platform (mobile budgets are far tighter), not just the editor default.

See `material-systems.md` (master architecture, MIC vs MID, static-vs-dynamic branch) and `anti-tiling.md` (sample-count tradeoffs) for related decisions.
