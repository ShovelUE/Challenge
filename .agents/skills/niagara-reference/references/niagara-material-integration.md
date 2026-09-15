# Niagara ↔ Material Integration (UE 5.8)

How particle attributes reach the shader, which material nodes read them, and the Usage flags that gate rendering. A Niagara renderer draws nothing without a material; the material must opt in to the renderer type and read particle data through dedicated expression nodes. Siblings: `niagara-performance.md`, `niagara-gotchas.md`, `niagara-architecture.md`, `niagara-effect-recipes.md`.

## Required material Usage flags

A material only renders on a Niagara renderer if its matching Usage flag is set — else you get the default checker material or nothing. In-editor, assigning the material to a renderer auto-sets the flag and recompiles. At runtime / in cooked builds / for materials created via C++ or `CreateDynamicMaterialInstance`, the flag must already be baked in (you can't flip Usage at runtime). Set it on the base `UMaterial`, not the instance.

`EMaterialUsage` (`Materials/MaterialInterface.h`) + `UMaterial` bool (`Materials/Material.h`):

| Renderer | UMaterial property | EMaterialUsage enum | Editor checkbox |
|----------|--------------------|--------------------|-----------------|
| Sprite | `bUsedWithNiagaraSprites` | `MATUSAGE_NiagaraSprites` | Used with Niagara Sprites |
| Mesh | `bUsedWithNiagaraMeshParticles` | `MATUSAGE_NiagaraMeshParticles` | Used with Niagara Mesh Particles |
| Ribbon | `bUsedWithNiagaraRibbons` | `MATUSAGE_NiagaraRibbons` | Used with Niagara Ribbons |

No Light/Component/Decal renderer flag — those don't draw through the sprite/mesh/ribbon vertex factories. A material used on two renderer types needs both flags. Each flag adds a shader permutation, so don't set flags you don't use (see `niagara-performance.md`).

## Particle attribute → material nodes

Particle attributes are exposed to the shader through fixed material expression nodes (grepped `Materials/MaterialExpressionParticle*.h`):

| Node class | Reads | Outputs |
|------------|-------|---------|
| `UMaterialExpressionParticleColor` | `Particles.Color` | RGB + Alpha (also split R/G/B/A) |
| `UMaterialExpressionParticleSubUV` | flipbook frame (extends `TextureSample`) | interpolated Sub-UV texture sample |
| `UMaterialExpressionParticleMacroUV` | system-space macro UV | UV coords spanning the whole system |
| `UMaterialExpressionDynamicParameter` | `Particles.DynamicMaterialParameter*` | 4-channel Vec4 (see below) |

Others available: `ParticleRadius`, `ParticleSize`, `ParticleSpeed`, `ParticleDirection`, `ParticleRelativeTime`, `ParticleRandom`, `ParticleMotionBlurFade`, `ParticlePositionWS`, `ParticleSpriteRotation`.

### Particle Color → material

Drop a **Particle Color** node, wire RGB → Emissive Color (Additive/Translucent) or Base Color, and Alpha → Opacity. This is how a Niagara **Color** module or **Scale Color** drives the look — the material multiplies its texture by this per-particle color. If the node reads black/zero, the emitter has no Color attribute set. For a mesh renderer, Particle Color only works when the renderer's *Override Material* / color binding is enabled; mesh particles otherwise ignore it.

## Dynamic Parameters (4 slots × 4 channels = 16 floats)

The general-purpose channel from sim to shader. **4 slots, each a Vec4 → 16 float scalars total.**

- Material side: `UMaterialExpressionDynamicParameter`, `ParameterIndex` clamped `0..3` (`ClampMax=3`), default value is an `FLinearColor` (4 channels). Add up to four nodes, one per index. Name each channel via the node's `ParamNames` array (shows in the Niagara stack).
- Niagara side: sprite/mesh/ribbon renderer properties expose `DynamicMaterialBinding`, `DynamicMaterial1Binding`, `DynamicMaterial2Binding`, `DynamicMaterial3Binding` — these bind particle attributes `Particles.DynamicMaterialParameter`, `...Parameter1/2/3`, each `FNiagaraTypeDefinition::GetVec4Def()` (confirmed `NiagaraModule.cpp`).

| Material node ParameterIndex | Niagara renderer binding | Particle attribute | Channels |
|------------------------------|--------------------------|--------------------|----------|
| 0 | `DynamicMaterialBinding`  | `Particles.DynamicMaterialParameter`  | X Y Z W |
| 1 | `DynamicMaterial1Binding` | `Particles.DynamicMaterialParameter1` | X Y Z W |
| 2 | `DynamicMaterial2Binding` | `Particles.DynamicMaterialParameter2` | X Y Z W |
| 3 | `DynamicMaterial3Binding` | `Particles.DynamicMaterialParameter3` | X Y Z W |

Flow: a **Dynamic Material Parameters** module (or Set: `Particles.DynamicMaterialParameter`) writes the Vec4 in the emitter stack → renderer binding forwards it → material's Dynamic Parameter node index 0 reads it. Common uses: erosion/dissolve threshold, emissive boost, panner speed, mask lerp, per-particle random seed.

Gotchas:
- **No spaces in parameter names.** Channel names in `ParamNames` (and any bound Niagara parameter) must be identifier-safe; spaces break the binding lookup silently.
- Only channels actually read by the material are computed — unread channels are stripped (`GetDynamicParameterCombinedChannelMask` in `NiagaraRendererProperties.h`). Bind a slot with zero material readers = wasted write.
- Each populated Vec4 slot forces a MID (material instance dynamic) per renderer when bound to a curve/attribute — keep slot count minimal.

## Blend modes for particles

Set on the material (`EBlendMode`, `Material.h`). Pick per look:

| Blend mode | Use | Sorting |
|------------|-----|---------|
| `BLEND_Additive` | fire, sparks, energy, glow — brightens background | **None needed** — order-independent |
| `BLEND_Translucent` | smoke, dust, soft alpha | needs back-to-front sort |
| `BLEND_AlphaComposite` (premultiplied) | mixed additive+alpha in one sheet | needs sort |
| `BLEND_Modulate` | shadows, darkening decals | order-independent-ish, no lighting |
| `BLEND_Masked` | hard-edged debris/leaves (opaque + clip) | no sort, writes depth |

**Additive + Modulate are commutative → set the emitter Sort Mode to `None`** (`ENiagaraSortMode::None`, `NiagaraGPUSortInfo.h`) to skip the per-frame sort entirely. Translucent / AlphaComposite need `ViewDepth`/`ViewDistance` sorting or they visibly pop. See `niagara-performance.md` for sort cost.

## Sub-UV / flipbook

Animated sprite sheets. Two halves must agree:
- **Renderer**: Sprite Renderer *Sub Image Size* = grid dims (e.g. 8×8 = 64 frames). Enable *Sub UV Blending Enabled* for smooth cross-fade between frames.
- **Emitter**: a **Sub UV Animation** module drives `Particles.SubImageIndex` (0 → frame count). Linear mode plays straight through; Random/Direct Set for variation.
- **Material**: use `UMaterialExpressionParticleSubUV` (not a plain TextureSample) so the two frames blend. It samples the correct frame pair using the renderer's grid + the particle's SubImageIndex. Wire its RGB/A like a normal texture.

Blended Sub-UV samples *two* frames per pixel → ~2× texture cost; disable blending for cheap effects. Motion-vector (gradient) flipbooks need a second texture and custom UVs, not the built-in node.

## Soft particles

Kills the hard seam where a translucent sprite intersects opaque geometry. Use `UMaterialExpressionDepthFade` (`MaterialExpressionDepthFade.h`): it compares pixel depth to scene depth and fades opacity near intersections. Wire DepthFade → Opacity, set *Fade Distance* to the world-space softness. Requires a Translucent (or AlphaComposite) blend mode and scene depth availability — works on translucency; opaque/masked can't read scene depth this way. GPU sim + large smoke cards benefit most.

## Distortion / heat haze

Screen-space refraction of what's behind the particle.
- Material: **Translucent** blend, Shading Model *Default Lit* or *Unlit*, and use the **Refraction** output. Set *Refraction Mode* to **Pixel Normal Offset** (screen-distortion look) rather than physical Index Of Refraction.
- Feed a scrolling/animated normal map (Panner + noise) into Refraction, scaled by a small amount; keep Opacity low or near-zero so only the distortion reads. A Fresnel or DepthFade mask keeps edges subtle.
- Drive distortion strength per-particle via a **Dynamic Parameter** channel (fade heat haze in/out over lifetime).
- Cost: refraction forces a scene-color copy; heat-haze walls of particles get expensive fast (overdraw). Keep counts low and bounds tight — see `niagara-performance.md`.

## Camera-facing: facing & alignment

Sprite billboards are oriented by two independent enums on the Sprite Renderer (`NiagaraSpriteRendererProperties.h`). **Facing** = which way the sprite's normal points; **Alignment** = which way its "up" axis rolls.

`ENiagaraSpriteFacingMode`:

| Value | Behavior |
|-------|----------|
| `FaceCamera` | looks at camera origin, keeps up aligned to camera up (default) |
| `FaceCameraPlane` | parallel to camera plane — always looks flat |
| `CustomFacingVector` | faces `Particles.SpriteFacing`; falls back to FaceCamera if missing |
| `FaceCameraPosition` | faces camera position, ignores camera roll — steadier under rotation, up = (0,0,1) |
| `FaceCameraDistanceBlend` | blends FaceCamera ↔ FaceCameraPosition by distance |
| `Automatic` | picks FaceCamera vs CustomFacingVector based on whether SpriteFacing binding is valid |

`ENiagaraSpriteAlignment`:

| Value | Behavior |
|-------|----------|
| `Unaligned` | only `Particles.SpriteRotation` + FacingMode drive orientation (default) |
| `VelocityAligned` | up axis points along `Particles.Velocity` (streaks, rain) |
| `CustomAlignment` | up axis toward `Particles.SpriteAlignment`; falls back to Unaligned if missing |
| `Automatic` | picks Unaligned vs CustomAlignment based on whether SpriteAlignment binding is valid |

Notes:
- `CustomFacingVector`/`CustomAlignment` require the matching particle attribute to exist; without it they silently degrade (FaceCamera / Unaligned).
- **Mesh** particles don't use these sprite enums — mesh orientation comes from `Particles.MeshOrientation` (quaternion) + the mesh renderer's facing/alignment settings and *Local Space*.
- For velocity streaks: `VelocityAligned` + a stretched Sub Image / non-square sprite, not a facing tweak.

## Quick checklist

1. Material Usage flag matches renderer type (Sprite/Mesh/Ribbon) — on the base material.
2. Blend mode chosen; Additive/Modulate → emitter Sort Mode `None`.
3. Particle Color node wired to Emissive/Opacity if a Color module runs.
4. Dynamic Parameter node indices ↔ renderer `DynamicMaterialN` bindings; names have no spaces; unused slots pruned.
5. Sub-UV: renderer grid size = material `ParticleSubUV` node = emitter SubImageIndex range.
6. Soft particles → DepthFade + Translucent; heat haze → Refraction (Pixel Normal Offset) + Translucent.
