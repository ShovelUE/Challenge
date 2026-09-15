# Material Patterns (UE 5.8)

Recipe cookbook. One block per effect: nodes → blend/shading → key params. Values in `pbr-values.md`; HLSL in `hlsl-custom-node-guide.md`; cost in `material-performance.md`.

## Verified enum names (UE 5.8)

`EBlendMode` (EngineTypes.h) — all present in 5.8:
`BLEND_Opaque`, `BLEND_Masked`, `BLEND_Translucent`, `BLEND_Additive`, `BLEND_Modulate`, `BLEND_AlphaComposite`, `BLEND_AlphaHoldout`. Substrate-only extras: `BLEND_TranslucentColoredTransmittance` (+ hidden `BLEND_TranslucentGreyTransmittance`→Translucent, `BLEND_ColoredTransmittanceOnly`→Modulate).

Shading models (`ShadingModels.ush` `SHADINGMODELID_*`): `DEFAULT_LIT`, `SUBSURFACE`, `PREINTEGRATED_SKIN`, `SUBSURFACE_PROFILE`, `TWOSIDED_FOLIAGE`, `CLEAR_COAT`, `CLOTH`, `EYE`, `HAIR`, `THIN_TRANSLUCENT`, `SINGLELAYERWATER`, `SUBSTRATE_TOON`. Editor dropdown names drop the prefix (Subsurface, Preintegrated Skin, Subsurface Profile, Two Sided Foliage).

Rules that never bend:
- **RT alpha:** never `BLEND_Translucent` for render-target / premultiplied alpha → use `BLEND_AlphaComposite`.
- **Nanite:** `clip()` is disabled on Nanite passes → a masked dissolve on a Nanite mesh won't cut. Author dissolve as opaque+dither or drive Nanite pixel-depth-offset/masked-with-fallback, not raw `clip()`.

---

## Wet surface (Lagarde)
- Nodes: Lerp dry↔wet by wetness mask (puddle mask × height × porosity).
- Roughness → `Roughness * 0.3` when wet (smoother).
- BaseColor → `BaseColor * BaseColor` (square = darker, saturated wet look).
- Optional saturation boost on wet BaseColor (Desaturation node, negative amount / HSV push).
- Specular → keep 0.5; flatten normal micro-detail slightly toward puddle pools.
- Blend: `BLEND_Opaque`. No SSS.
- Params: `Wetness` 0–1 scalar, `PuddleDepth`, porosity map. Drive Wetness from CPD or MPC (weather).

## Subsurface — blood / skin
- Shading model: **Subsurface** (`SUBSURFACE`) for thin translucent flesh/blood; **Preintegrated Skin** (`PREINTEGRATED_SKIN`) for faces; **Subsurface Profile** (`SUBSURFACE_PROFILE`) for hero skin (best, uses SSS profile asset).
- Inputs: BaseColor + **Subsurface Color** (deep red for blood/flesh, e.g. `(0.6,0.05,0.05)`) + **Opacity** = scatter radius 0–1 (Subsurface/Preint only; profile ignores Opacity).
- Blood pooling: high Subsurface red, low Roughness (0.1–0.25) wet sheen, Specular 0.5.
- Blend: `BLEND_Opaque` (SSS is opaque). Thin ears/membranes: **Two Sided Foliage** (`TWOSIDED_FOLIAGE`) + Two Sided flag.
- Params: `ScatterRadius` (Opacity), `SubsurfaceTint`. See flesh/blood PBR in `pbr-values.md`.

## Dissolve (masked, edge glow)
- Noise texture (or `hlsl-custom-node-guide.md` noise) → `Threshold` scalar compare.
- OpacityMask = `Noise - Threshold` (step). Edge band = `smoothstep(T, T+width, Noise)` → invert → Emissive × glow color for the burning rim.
- Blend: `BLEND_Masked`, OpacityMask threshold 0.333, Two Sided if seeing backfaces.
- **Nanite:** masked `clip()` disabled on Nanite passes — dissolve won't cut on a Nanite mesh. Use non-Nanite LOD for the effect, or dither+opaque, or pixel-depth-offset trick.
- Params: `DissolveAmount` 0→1 (Threshold), `EdgeWidth`, `EdgeColor` (emissive, HDR >1).

## Emissive pulse
- `Time` → `Sin` → remap `*0.5+0.5` → Lerp(min,max) → × EmissiveColor.
- Faster/cheaper: precomputed via panner or `sin(Time*Speed)`; avoid per-pixel `Sin` where a scalar-param pulse (CPD, tick-driven) works.
- Blend: `BLEND_Opaque` if surface lit; `BLEND_Additive` for glowing volumes/holos.
- Params: `PulseSpeed`, `EmissiveMin/Max`, HDR color (values >1 to bloom).

## Damage / decal overlay (blend by mask or vertex color)
- Mask source: **VertexColor** channel (R=dirt, G=damage, B=wear) or a damage RT / painted mask.
- Lerp base↔damaged BaseColor/Normal/Roughness by mask. Layer per channel (each vertex color channel = one overlay).
- Height-blend for realism: `HeightLerp(a,b, mask, heightmap, contrast)` so damage settles in crevices.
- Blend: `BLEND_Opaque` (in-material). If a separate decal actor, see Decals.
- Params: per-channel `DamageAmount`, `HeightContrast`. Drive channels from CPD for per-instance variety without new draw calls.

## Decals
- Material Domain = **Deferred Decal**. Decal Blend Mode picks GBuffer writes:
  - Translucent = full PBR (BaseColor+Normal+Rough+Metallic).
  - DBuffer Translucent = respects baked lighting (recommended for static).
  - Emissive / Normal / AlphaComposite for specific channels only.
- Opacity fades edges; use `DecalMipmapLevel` / derivative fix to avoid mip artifacts.
- Sort order matters (higher = on top). Fade screen size to cull.
- Params: `Opacity`, `NormalStrength`, sort priority. Splatter/blood/graffiti all use this.

## Masked vs Translucent — decision
- **`BLEND_Masked`**: hard 1-bit edges (foliage, chain-link, decals-as-mesh). Cheap, writes depth, casts sharp shadows, works with lit shading. Aliases without TAA. **Note Nanite `clip()` restriction above.**
- **`BLEND_Translucent`**: smooth alpha (glass, smoke, fade). No depth write by default, sorting issues, no full deferred lighting (forward-shaded translucency), pricier.
- **`BLEND_AlphaComposite`**: premultiplied alpha — use for render-target / UI / composited alpha, NOT `BLEND_Translucent`.
- **`BLEND_Additive`**: energy/fire/holo glow (adds light, never darkens).
- **`BLEND_Modulate`**: multiply (shadows/tint decals, cheap darkening).
- Rule: if you can tolerate hard edge → Masked (cheaper, sorts correctly). Only go Translucent when soft blending is mandatory.

## Degradation / aging
- Stack masks: rust/moss/dust each a height-blended layer over base (see Damage overlay).
- Rust: **dielectric** — Metallic goes 1→0 where rusted (iron oxide is not metal). Roughness ↑ toward 0.9.
- Edge wear: curvature/AO mask or `1 - VertexAO` reveals bare metal on exposed edges.
- Drive age with one `Age` scalar feeding all layer thresholds → single knob weathering.
- Blend: `BLEND_Opaque`. Params: `Age`, per-layer coverage, `EdgeWearContrast`. Rust/corrosion PBR in `pbr-values.md`.

## Dark-environment readability
- Add a floor to lighting: small constant Emissive (0.02–0.08) or rim/Fresnel emissive so silhouettes read in near-black.
- Fresnel (`Fresnel` node, exponent 4–8) × subtle cool emissive → edge light without a light source.
- Keep interactables at higher emissive / distinct hue; avoid pure-black BaseColor (never below sRGB 30 — see `pbr-values.md`).
- Optional: distance-based emissive boost so key props glow as player nears.
- Blend: `BLEND_Opaque`. Params: `AmbientFloor`, `FresnelPower`, `RimColor`.

## Hologram
- Emissive base color (cyan/HDR) × scanlines (`frac(WorldPos.z * density - Time*speed)`).
- Fresnel edge glow (exponent 2–4) added to emissive → bright rim.
- Flicker: `Time`→noise/`Sin` gate on emissive. Optional vertical glitch offset on WPO.
- Opacity = Fresnel + scanline (semi-transparent body).
- Blend: `BLEND_Translucent` (soft) or `BLEND_Additive` (pure glow, no darkening). Two Sided on.
- Params: `ScanDensity`, `ScanSpeed`, `FlickerAmount`, `FresnelPower`, HDR `HoloColor`.

## POM — parallax occlusion mapping
- **No dedicated UMaterialExpression.** Use engine Material Function **`ParallaxOcclusionMapping`** (Content/Functions/Engine_MaterialFunctions01/Texturing) — internally a Custom HLSL ray-march loop. Also `ParallaxOcclusionMapping_BoundedUVs`.
- Inputs: Heightmap texture object, `HeightRatio` (depth ~0.02–0.05), `MaxSteps`/`MinSteps` (8–32; cost scales with steps), base UVs.
- Outputs: parallax-offset UVs → feed ALL other texture samples (BaseColor/Normal/Rough) with them.
- Optional Pixel Depth Offset output for correct self-occlusion/shadowing at silhouettes.
- Blend: `BLEND_Opaque`/`BLEND_Masked`. Expensive (loop + multiple samples) — LOD-fade steps to 0 with distance; prefer over real geo only on close hero surfaces.
- Params: `HeightRatio`, `Min/MaxSteps`, `HeightmapChannel`. Custom-node variant in `hlsl-custom-node-guide.md`; step budget in `material-performance.md`.
