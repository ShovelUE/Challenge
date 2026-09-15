# HLSL Custom Node Guide (UE 5.8)

Field/uniform/function names verified against UE 5.8 engine source (`MaterialTemplate.ush`, `Common.ush`, `SceneTexturesCommon.ush`, `MaterialExpressionCustom.h`, `HLSLMaterialTranslator.cpp`). See also `material-performance.md`, `material-patterns.md`, `anti-tiling.md`, `pbr-values.md`, `material-systems.md`.

## How the Custom node compiles

Your `Code` becomes a function body. The translator emits (see `FHLSLMaterialTranslator::CustomExpression`):

```
<OutType> CustomExpression<N>(FMaterialPixelParameters Parameters <, inputs> <, inout outputs>)
{
    <your code>
}
```

- Struct is `FMaterialVertexParameters` when the node feeds a vertex stage (WPO), else `FMaterialPixelParameters`. Always named `Parameters`.
- **Return required.** If `Code` contains no `return`, translator wraps it as `return <Code>;` — so a single expression works, but any multi-line body MUST `return` explicitly and end with `;`.
- **Output type** = node's `Output Type` property → HLSL type: `CMOT_Float1..4` → `MaterialFloat`/`MaterialFloat2/3/4`, `CMOT_MaterialAttributes` → `FMaterialAttributes`. The returned value must match.
- **Inputs**: each named input arrives as a param typed from its wire (`MaterialFloat`, `MaterialFloat3`, …). Unnamed inputs are skipped. Texture inputs arrive as TWO params: `<Name>` (the `Texture2D`/`TextureCube`/`Texture3D`/`Texture2DArray`) **plus** `<Name>Sampler` (`SamplerState`). LWC inputs arrive as a demoted `float3` **plus** `LWC<Name>` (`FWSVector3`).
- **AdditionalOutputs**: declared as extra `inout` params (default 0 if unset). Add them to return >1 value.
- `AdditionalDefines` → `#ifndef/#define` guards prepended. `IncludeFilePaths` → `#include "..."` prepended. `Description` is only the node caption.

## FMaterialPixelParameters — confirmed fields

`MaterialFloat == half` in the pixel path (`Common.ush`: `#if PIXELSHADER && !FORCE_MATERIAL_FLOAT_FULL_PRECISION`). Precision below reflects the struct decl.

| Field | Type | Notes |
|---|---|---|
| `TexCoords[i]` | `float2` | Only exists `#if NUM_TEX_COORD_INTERPOLATORS` — a UV must actually be used or index is out of range |
| `VertexColor` | `half4` | Linear-space interpolated vertex color |
| `WorldNormal` | `half3` | Normalized world normal |
| `WorldTangent` | `half3` | Normalized world tangent |
| `TangentToWorld` | `half3x3` | Tangent→world (orthonormal); `[2]` = world vertex normal; transpose = world→tangent |
| `ReflectionVector` | `half3` | World-space reflected camera vector |
| `CameraVector` | `float3` | Normalized point→camera vector (use this, not a View subtraction) |
| `LightVector` | `half3` | Valid only in light-function materials |
| `AbsoluteWorldPosition` | `FDFVector3` | **LWC** — not a plain float3. Demote before math (see gotchas) |
| `WorldPosition_CamRelative` | `float3` | Camera-relative world pos, plain float3 — cheapest usable position |
| `WorldPosition_NoOffsets` | `FDFVector3` | Pre-WPO; only valid with `NEEDS_WORLD_POSITION_EXCLUDING_SHADER_OFFSETS` |
| `SvPosition` | `float4` | `.xy` pixel center, `.z` DeviceZ, `.w` SceneDepth; NOT viewport-relative (subtract `View.ViewRectMin.xy`) |
| `ScreenPosition` | `float4` | Post-projection, pre-W-divide; `.w` = SceneDepth |
| `ViewBufferUV` | `float2` | Precomputed per-view UV, PDO-safe |
| `TwoSidedSign` | `half` | +1 front / -1 back face |
| `UnMirrored` | `half` | Mirror sign |
| `PerInstanceRandom` | `half` | Per-instance random |
| `PrimitiveId` | `uint` | Index into `View.PrimitiveSceneData` |
| `Particle` | `FMaterialParticleParameters` | Only valid on particle VFs (`.Color`, etc.) |
| `MaterialAttributes` | `FMaterialAttributes` | |
| `LWCData` | `FMaterialLWCData` | |

Derivatives present as struct members (safe in pixel passes): `WorldPosition_DDX/_DDY`, `WorldGeoNormal_DDX/_DDY`, `VertexColor_DDX/_DDY`, `ScreenPosition_DDX/_DDY`, and `TexCoords_DDX/_DDY[i]`.

## FMaterialVertexParameters — confirmed fields

| Field | Type | Notes |
|---|---|---|
| `WorldPosition` | `float3` | Translated (camera-relative) world position |
| `PositionPrimitiveSpace` | `float3` | Pre-transform local (primitive) position |
| `PositionInstanceSpace` | `float3` | Per-instance local position (== primitive space if no instancing) |
| `PreSkinnedPosition` | `float3` | Pre-skin local pos (good for object-space noise on skeletal meshes) |
| `PreSkinnedNormal` | `float3` | Pre-skin local normal |
| `TangentToWorld` | `half3x3` | `[2]` = world vertex normal |
| `VertexColor` | `half4` | |
| `TexCoords[i]` | `float2` | Guarded by `NUM_TEX_COORD_INTERPOLATORS` / `NUM_MATERIAL_TEXCOORDS_VERTEX` |
| `PerInstanceRandom` | `float` | |
| `WorldPositionOffset` | `MaterialFloat3` | The WPO output |
| `Particle` | `FMaterialParticleParameters` | |
| `SceneData` | `FSceneDataIntermediates` | Cached primitive/instance data |

## View uniforms (resolve inside a Custom node)

Access as `View.<Member>`. Confirmed members (`SceneView.h` VIEW_UNIFORM_BUFFER_MEMBER):

| Uniform | Type | Use |
|---|---|---|
| `View.GameTime` | float | Seconds; pauses with game. Animate here, not with a Time node inside custom |
| `View.RealTime` | float | Wall-clock seconds |
| `View.DeltaTime` | float | Frame delta |
| `View.PrevFrameGameTime` / `View.PrevFrameRealTime` | float | Previous frame |
| `View.ViewSizeAndInvSize` | float4 | `.xy` = px size, `.zw` = 1/size |
| `View.ViewRectMin` | float4 | Viewport origin; subtract from `SvPosition.xy` |
| `View.TranslatedWorldCameraOrigin` | float3 | Camera pos in translated world (plain float3 — safe) |
| `View.MaterialTextureMipBias` | float | Pass as mip bias to manual samples |
| `View.FrameNumber` | uint | |
| `View.Random` | uint | Per-frame random |
| `View.PreExposure` / `View.OneOverPreExposure` | float | Scale emissive/scene-color for exposure |
| `View.FieldOfViewWideAngles`, `View.ViewToClip`, `View.ClipToView`, `View.TranslatedWorldToClip`, `View.ScreenPositionScaleBias`, `View.PreViewTranslation` | matrices/vec | Projection & screen mapping |

`View.WorldCameraOrigin` is an **LWC/DF** value, not a plain float3 — prefer `View.TranslatedWorldCameraOrigin` or `Parameters.CameraVector`.

## Scene textures / helpers

- Scene textures live in `SceneTexturesStruct` (desktop) / `MobileSceneTextures` (mobile), not `View`. Helpers in `SceneTexturesCommon.ush`: `CalcSceneColor(ScreenUV)`, `CalcSceneDepth(ScreenUV)`, `LookupDeviceZ(ScreenUV)`, `ConvertFromDeviceZ(z)`. Requires the material's scene-texture usage flags — prefer the SceneTexture/SceneColor nodes over hand-rolling.
- Texture sampling: `Texture2DSample(Tex, TexSampler, UV)` returns `MaterialFloat4`; also `Texture3DSample`, `TextureCubeSample`, `Texture2DSampleLevel(..., Mip)`, `Texture2DSampleGrad(..., ddx, ddy)`. For a texture wired as input `X`, call `Texture2DSample(X, XSampler, uv)`.
- LWC: `LWCToFloat(v)` / `DFDemote(v)` collapse an `FDFVector3` to `float3` (precision loss far from origin — subtract a reference position first). Prefer `WorldPosition_CamRelative` when you just need relative coords.

## HLSL gotchas

- **`MaterialFloat == half`** in pixel shaders — 16-bit. Use it for portability, but do position/time/UV math in `float` (half overflows past ~2048 and quantizes world coords). Vertex path already forces `MaterialFloat = float`.
- **`clip()` is disabled on Nanite passes.** Masked/dissolve via `clip()` won't discard under Nanite. Author masking through the Opacity Mask output; the node's `ContainsClipInstruction` (Search/Yes/No) only controls permutation detection, not Nanite behavior.
- **`ddx`/`ddy` return 0 in compute shaders** (no quads) — hair/compute/ray passes. Use the struct `*_DDX/_DDY` members or pass explicit derivatives; don't call the intrinsics for mips there.
- **Sampler limit: 16 per material.** Each texture input to a Custom node consumes one. Use `Shared: Wrap/Clamp` sampler source on TextureSample params to pool them; over budget = compile fail. See `material-performance.md`.
- `TexCoords[]` / particle / instancing members are `#if`-guarded — reference an unused UV set and it's an out-of-range compile error. Ensure the channel is used elsewhere in the graph.
- Custom node output feeding Normal must be tangent-space unless you transform it yourself.
- No access to other graph nodes' locals — everything must be a declared **input**; textures cannot be referenced by asset name, only wired in.
- `return` + `;` mandatory for multi-statement bodies (see compile section).

## Recipes

Hash noise (value noise, tileable-ish):
```hlsl
float2 i = floor(uv), f = frac(uv);
f = f*f*(3-2*f);
float2 h = float2(1,57);
#define H(p) frac(sin(dot(p,h))*43758.5453)
float n = lerp(lerp(H(i),H(i+float2(1,0)),f.x), lerp(H(i+float2(0,1)),H(i+float2(1,1)),f.x), f.y);
return n;
```

Fresnel (power/exponent as inputs):
```hlsl
return pow(saturate(1.0 - dot(normalize(Parameters.WorldNormal), Parameters.CameraVector)), Power);
```

Dissolve mask (Mask tex + Threshold input; emit to Opacity Mask, not clip — Nanite-safe):
```hlsl
return step(Threshold, Texture2DSample(Mask, MaskSampler, Parameters.TexCoords[0]).r);
```

Triplanar (Tex, Sampler, Tiling; world pos + world normal):
```hlsl
float3 wp = Parameters.WorldPosition_CamRelative * Tiling;
float3 bw = pow(abs(normalize(Parameters.WorldNormal)), 4);
bw /= (bw.x + bw.y + bw.z);
float3 x = Texture2DSample(Tex, TexSampler, wp.yz).rgb;
float3 y = Texture2DSample(Tex, TexSampler, wp.xz).rgb;
float3 z = Texture2DSample(Tex, TexSampler, wp.xy).rgb;
return x*bw.x + y*bw.y + z*bw.z;
```

Flow map (Flow tex in [-1,1] after *2-1, Tex, Speed):
```hlsl
float2 uv = Parameters.TexCoords[0];
float2 flow = (Texture2DSample(Flow, FlowSampler, uv).rg * 2 - 1);
float t = View.GameTime * Speed;
float p0 = frac(t), p1 = frac(t + 0.5);
float3 a = Texture2DSample(Tex, TexSampler, uv - flow*p0).rgb;
float3 b = Texture2DSample(Tex, TexSampler, uv - flow*p1).rgb;
return lerp(a, b, abs(p0 - 0.5) * 2);
```

Recipes prefer built-in nodes when one exists — Custom HLSL breaks graph optimization and derivative analysis. Use it for math the node set can't express. Tiling/variation techniques: see `anti-tiling.md`.
