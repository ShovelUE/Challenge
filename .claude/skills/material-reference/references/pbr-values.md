# PBR Values Reference (UE 5.8)

Albedo/roughness numbers below are **art-reference ranges** (Substance/Quixel-style), not engine constants. The **engine-verifiable** part is the Metallic split and the Specular→F0 mapping — those are cited from source. Sibling docs: `material-patterns.md` (wet/SSS/dissolve recipes), `material-performance.md` (budgets).

## Key PBR rules

- **Metals: Metallic=1.0.** BaseColor IS the specular/reflectance color (F0), not a diffuse color. Metals have no diffuse term.
- **Dielectrics (everything else): Metallic=0.0.** BaseColor is diffuse albedo; reflectance comes from the Specular input (default 0.5).
- **Rust is NOT metallic.** Iron oxide is a dielectric → Metallic=0.0. Same for verdigris/patina, paint, dirt on metal. Weathered metal = mask blending M=1 (clean metal) with M=0 (oxide) — never a constant middle value.
- **No intermediate Metallic.** Keep it 0 or 1. Use a mask/dither for transitions, not 0.5.
- **Non-metal BaseColor clamp:** never darker than sRGB 30, never brighter than sRGB 240. Pure black/white albedo is physically impossible and breaks GI/AO. Deep water/soot ≈ 30-ish; snow/fresh plaster ≈ 235, not 255.
- **Roughness carries the read.** Most material identity is in Roughness, not BaseColor. Wet = lower roughness; weathered = higher.
- **Leave Specular at 0.5** for ~all dielectrics (→ F0 0.04, IoR 1.5). Only touch it for water/ice/gems (below).

## Specular → F0 mapping (engine-verified, UE 5.8)

Source: `Engine/Shaders/Private/ShadingCommon.ush`.

```
DielectricSpecularToF0(Specular) = 0.08 * Specular          // line 122-125
ComputeF0(Specular, BaseColor, Metallic) =
    lerp( DielectricSpecularToF0(Specular).xxx, BaseColor, Metallic )  // line 169-172
```

- **Default Specular = 0.5 → F0 = 0.08 × 0.5 = 0.04** (≈4% normal-incidence reflectance, IoR 1.5). Confirmed by `DielectricF0ToIor(0.04) = 2/(1-sqrt(0.04)) - 1 = 1.5`.
- Metallic=0 → F0 is a **grayscale** value driven purely by Specular. BaseColor plays no part in reflectance.
- **Metallic=1 → F0 = BaseColor.** The Specular input has **zero effect** on metals — don't bother wiring it.
- The GBuffer conversion runs `ComputeF0(...)` in `GBufferHelpers.ush:445`, `DeferredShadingCommon.ush:846/1151`.
- **Specular floor:** `GetF0MicroOcclusionThreshold() = 0.02` (`ShadingCommon.ush:158-161`); F0 below 2% is treated as shadowing, not reflectance. That is Specular ≈ 0.25. Do NOT push Specular below ~0.25 to darken a surface — use Roughness/cavity instead.

| IoR (real) | F0 | Specular input | Use |
|---|---|---|---|
| 1.33 | 0.02 | 0.25 | Water |
| 1.5 | 0.04 | 0.5 (default) | Plastic, wood, stone, skin, most dielectrics |
| 1.33–1.5 | 0.02–0.04 | 0.25–0.5 | Ice, wet organics |

## Metals — Metallic 1.0

BaseColor = measured sRGB reflectance (F0). Roughness is the only weathering lever besides masking in oxide.

| Metal | BaseColor sRGB | Hex | Roughness (polished→rough) |
|---|---|---|---|
| Iron / steel | 198,198,200 | #C6C6C8 | 0.15 → 0.6 |
| Aluminium | 245,246,246 | #F5F6F6 | 0.1 → 0.5 |
| Chromium | 196,197,197 | #C4C5C5 | 0.05 → 0.3 |
| Silver | 252,250,245 | #FCFAF5 | 0.05 → 0.3 |
| Gold | 255,226,155 | #FFE29B | 0.1 → 0.4 |
| Copper | 250,208,192 | #FAD0C0 | 0.1 → 0.5 |
| Brass | 213,181,109 | #D5B56D | 0.15 → 0.5 |
| Bronze | 176,141,87 | #B08D57 | 0.2 → 0.6 |
| Nickel | 211,203,190 | #D3CBBE | 0.1 → 0.4 |
| Titanium | 195,186,177 | #C3BAB1 | 0.2 → 0.5 |
| Platinum | 213,208,200 | #D5D0C8 | 0.1 → 0.4 |

Notes: metals never go below sRGB ~120 (they are bright reflectors). Fingerprints/grime = local Roughness bump, not albedo darkening. Anodized/painted metal is a dielectric coat on top → that layer is Metallic 0.

## Organics / horror — Metallic 0.0

Blood/flesh/skin want a Subsurface or Subsurface Profile shading model to read right (see `material-patterns.md`). Values are the opaque BaseColor.

| Material | BaseColor sRGB | Hex | Roughness | Notes |
|---|---|---|---|---|
| Fresh blood (wet) | 90,14,14 | #5A0E0E | 0.1–0.25 | Wet sheen is low-rough; translucent → needs SSS/thin-film |
| Pooled/venous blood | 70,10,12 | #46080C | 0.15–0.3 | Keep ≥ sRGB 30, don't crush to black |
| Dried blood | 74,38,30 | #4A261E | 0.6–0.8 | Browner, matte, crusty |
| Raw flesh / muscle | 138,58,50 | #8A3A32 | 0.3–0.5 | Wet fibrous; SSS red |
| Fat / viscera | 200,170,120 | #C8AA78 | 0.35–0.55 | Yellowish, greasy low-rough patches |
| Bone (fresh) | 216,205,180 | #D8CDB4 | 0.35–0.55 | Ivory, slight SSS |
| Bone (old/dry) | 180,168,140 | #B4A88C | 0.6–0.8 | Chalky, matte, dirt in crevices |
| Teeth / enamel | 232,226,208 | #E8E2D0 | 0.2–0.4 | Enamel is glossier than bone |
| Skin (light) | 200,150,130 | #C89682 | 0.35–0.5 | Subsurface Profile; oily T-zone lower rough |
| Skin (dark) | 110,74,56 | #6E4A38 | 0.35–0.5 | Stay ≥ sRGB 30 |
| Necrotic flesh | 96,102,74 | #60664A | 0.45–0.65 | Greenish-gray rot; blotch with a mask over healthy skin |
| Pus / mucus | 210,200,150 | #D2C896 | 0.1–0.3 | Wet, translucent, low-rough glint |
| Mold / mildew | 90,96,70 | #5A6046 | 0.7–0.9 | Fuzzy matte; two-sided if thin fronds |

## Building materials — Metallic 0.0

| Material | BaseColor sRGB | Hex | Roughness | Notes |
|---|---|---|---|---|
| Concrete | 138,136,128 | #8A8880 | 0.7–0.95 | Very matte; wetness/polish = local rough drop |
| Brick (red) | 155,74,58 | #9B4A3A | 0.7–0.9 | Mortar lighter/rougher |
| Plaster / drywall | 214,208,196 | #D6D0C4 | 0.7–0.9 | Off-white, never sRGB 255 |
| Wood — oak | 110,75,42 | #6E4B2A | 0.4–0.7 | Grain drives spec-glint via rough variation |
| Wood — walnut | 74,51,31 | #4A331F | 0.4–0.65 | Dark, satin finish lower rough |
| Wood — pine | 176,138,90 | #B08A5A | 0.45–0.7 | Light, knotty |
| Painted/varnished wood | (paint color) | — | 0.2–0.4 | Coat is glossy dielectric |
| Cinderblock | 150,148,140 | #96948C | 0.8–0.95 | Porous, matte |

## Environment — Metallic 0.0

| Material | BaseColor sRGB | Hex | Roughness | Notes |
|---|---|---|---|---|
| Dirt / soil (dry) | 74,53,36 | #4A3524 | 0.85–0.95 | Matte; wet mud → rough 0.3–0.5, darker |
| Grass (healthy) | 74,90,40 | #4A5A28 | 0.6–0.8 | Two-sided foliage; dead grass browner |
| Rock / stone | 107,101,92 | #6B655C | 0.6–0.9 | Granite/slate vary; wet lowers rough |
| Sand | 210,180,140 | #D2B48C | 0.5–0.7 | Slight glint from grains |
| Snow (fresh) | 224,228,232 | #E0E4E8 | 0.4–0.6 | Bright but ≤ sRGB 240; SSS optional |
| Ice | 200,215,225 | #C8D7E1 | 0.05–0.2 | Specular 0.25 (IoR 1.33); clear → translucent |
| Water | 10,15,20 | #0A0F14 | 0.0–0.08 | **Specular 0.25** (F0 0.02); look is refraction/reflection, not albedo |

## Corrosion / rust — Metallic 0.0 (dielectric)

Rust, patina and paint are **not** metal. Model weathered metal as a **mask** that blends a clean-metal layer (Metallic=1, bright BaseColor) with an oxide layer (Metallic=0, values below). Never lerp Metallic to a middle value across the whole surface.

| Material | BaseColor sRGB | Hex | Roughness | Notes |
|---|---|---|---|---|
| Rust — fresh/flaky | 139,74,43 | #8B4A2B | 0.7–0.9 | Orange, powdery, catches dirt |
| Rust — deep/old | 90,46,28 | #5A2E1C | 0.8–0.95 | Dark red-brown, very matte |
| Rust streaks | 110,58,34 | #6E3A22 | 0.75–0.9 | Painted-on via runoff mask below clean areas |
| Copper patina (verdigris) | 74,122,106 | #4A7A6A | 0.5–0.7 | Green-cyan dielectric crust on M=1 copper |
| Tarnish (silver) | — | — | +0.2–0.4 rough | Mostly still metallic; darken F0 + raise rough, keep M=1 |
| Oxidized/anodized coat | (coat color) | — | 0.3–0.6 | Thin dielectric layer; underlying metal masked out |

## Sanity checks

- Non-metal BaseColor inside sRGB 30–240? Sample the darkest and brightest texel.
- Metallic strictly 0 or 1 (mask, not gradient)? Rust/paint/patch = 0.
- Roughness doing the weathering, BaseColor roughly constant across wear states?
- Specular left at 0.5 unless water/ice (0.25)? Never below ~0.25 (F0 < 0.02 = engine treats as shadowing).
- Metals bright (≥ sRGB ~120) and tinted only by real metal hue?
- Preview in `BaseColor` and `Roughness` view modes; check under a neutral HDRI, not just one light.

## Reminder

Albedo/roughness columns are starting-point reference ranges, not engine-exact constants — tune per lighting and reference. The Metallic split and the `0.08 × Specular` F0 mapping ARE engine-exact for UE 5.8's default-lit/GBuffer path as cited above.
