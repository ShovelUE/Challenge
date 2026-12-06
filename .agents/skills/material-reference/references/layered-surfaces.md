# Layered Surfaces & Nanite Displacement (UE 5.8)

Techniques an "all-in-one" master material stacks on top of plain PBR: real geometric displacement, UV-free projection, painted multi-layer height-blends, puddles. Wet response in `material-patterns.md` (Lagarde); height-blend node in `material-patterns.md` (Damage overlay); hand-rolled projection in `hlsl-custom-node-guide.md`; cost in `material-performance.md`.

## Nanite tessellation / displacement

Real geometry from a height map (vs `POM` fake depth in `material-patterns.md`). Adds triangles on Nanite meshes at runtime, LOD-scaled by screen size.

- **Enable per material:** turn on Nanite **Tessellation** (material's Nanite settings) and drive the **Displacement** output from a height map (0–1 → offset along normal). White raises, black holds.
- **Mesh must be Nanite.** Tessellation runs only on Nanite meshes — a non-Nanite mesh with the material shows no displacement (mesh painting/blends still work, just flat).
- **Displacement Scaling → Magnitude** (`FDisplacementScaling`, cm, default 4) = span from lowest to highest displaced point; **Center** (0–1, default 0.5) = the zero plane. Keep Magnitude as small as fits — oversized Magnitude inflates the mesh's tessellation bounds → wasted compute even at a low displacement amount.
- **Scale couples in:** actor scale (esp. a stretched Z) multiplies displacement — same material reads deeper on a bigger mesh. Check the transform when depth looks inconsistent.
- **On by default in 5.8:** `r.Nanite.Tessellation` defaults to 1; also needs Nanite programmable + compute rasterization (default-on on supported platforms). No displacement showing → confirm the mesh is Nanite and neither is disabled.
- **`clip()` disabled on Nanite passes** (see Quick Reference) — masked cuts won't work on the same mesh.

**Shadow Cache Invalidation Behavior** (mesh component setting): default **Auto** does NOT re-cache shadows when only the material's displacement changes → shadows look stale/glitched while tuning. Set to **Always** while authoring so shadows track edits live; revert to **Auto** before shipping (**Always** re-caches every frame → real per-mesh cost across a level).

## Triplanar / world-aligned projection

Project a tiling texture on the 3 world axes — no UVs, no stretching, no seams. Built-in Material Functions **`WorldAlignedTexture`** / **`WorldAlignedNormal`** (color + normal must both use the aligned pair, else the normal fights the projection).

- **Inputs:** TextureObject, world-space scale/tiling, and a **blend sharpness** = width of the transition band where two axis projections overlap (lower = softer seam between top/side/front). Costs ~3× samples per map.
- **World vs local space:** default absolute world position locks the texture to the world → the texture stays put while a moving mesh slides through it ("swimming"). For moving/rotating objects feed **local** position so the projection travels with the mesh.
- **Seamless neighbors:** meshes sharing world-space projection tile in-phase → adjacent static meshes blend at their borders with no visible break.
- **Per-axis control:** transform the position feeding each projection for per-axis size / offset / rotation.
- Cheaper / full control: hand-rolled 3-sample triplanar in `hlsl-custom-node-guide.md`.

## Height-blend layer painting (RVT mesh paint)

Paint up to ~3 material layers onto one mesh via a per-mesh paint texture; blend them by height so an upper layer settles into crevices first.

- **Project settings** (Rendering): **Enable Virtual Texture Support** + **Enable Virtual Texture Mesh Painting** (both default-on in 5.7+). Off → the paint texture won't exist.
- **Mesh Paint mode → Add** creates the paint texture; paint RGB channels; a TextureSample of that paint texture feeds layer masks in the material. Raise fidelity via *override mesh paint texture resolution* + **Fix**.
- **Channel convention is author-defined**, e.g. R → layer B, G → layer C, B → puddle. Erase = paint the opposite/black.
- **Height blend:** use a height-lerp (`HeightLerp(a,b,mask,heightmap,contrast)`, see `material-patterns.md` Damage overlay) so the higher layer wins in transition → incoming layer fills low points first, then engulfs. Controls: **contrast** (falloff sharpness), **offset** (bias one layer everywhere, blends without painting), **invert** (put the base layer on top instead).
- **Blend by displacement** (Nanite) auto-aligns the transition to the geometry — no need to match two layers' height maps. Use a **separate height/blend texture** only when the transition must be independent of displacement.

## Puddle / wetness accumulation

- **Height-driven pooling:** with *use height for blend* on, water fills the lowest points first; raise the threshold → the puddle creeps up and engulfs. Contrast = edge falloff.
- **Flatten displacement under water** — geometric depth reads wrong through a flat pool; zero out tessellation where the puddle mask is high.
- **Wet look:** don't duplicate — apply the Lagarde response from `material-patterns.md` (`Roughness * 0.3`, `BaseColor` squared) plus near-mirror low roughness on the flat water for reflections. Drive puddle amount from a painted channel or a weather scalar (CPD/MPC).

## Texture import gotchas

- **sRGB OFF for every non-color texture:** masks, packed ORM, height/displacement, roughness, metallic, AO. sRGB **on** only for BaseColor/albedo and emissive color. Left on → washed-out, wrong mask/height values.
- **ORM packing (Quixel/Megascans):** **R = AO, G = Roughness, B = Metallic**. Other sources differ (MRA: R = Metal, G = Rough, B = AO) — verify per pack. Sample the matching channel into each output (see `unreal-materials` graph_spec ORM example).
- **Megascans height:** the displacement map ships only with the **high-quality** download; medium/low omit it, and some surfaces have none (check the asset's map list).

## Decision checklist

- Displacement looks flat / clamped at a ceiling → raise Displacement Magnitude (and check the mesh isn't scaled down).
- Shadows don't update while tuning displacement → Shadow Cache Invalidation Behavior = **Always** (authoring only; **Auto** to ship).
- Washed-out / wrong mask or height values → sRGB left **on** for a data/packed texture.
- No displacement on a Nanite material → mesh isn't Nanite, Tessellation disabled, or `r.Nanite.Tessellation` off.
- Texture stretching / UV seams (sphere, organic mesh) → triplanar / `WorldAlignedTexture`.
- Moving object's texture swims → feed **local** position (triplanar local space).
- Two adjacent meshes' tiling mismatched → shared world-space triplanar (in-phase).
