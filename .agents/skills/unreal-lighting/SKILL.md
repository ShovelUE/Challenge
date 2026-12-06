---
name: unreal-lighting
description: Use when setting up or debugging Unreal scene lighting via Shovel MCP — placing directional/point/spot/rect lights, the outdoor sky rig (sky light, sky atmosphere, exponential height fog, volumetric cloud), post-process volumes & exposure, Lumen GI/reflections, reflection captures, emissive light, lightmap baking, and lighting-debug view modes. Triggers on lighting, light, relight, lumen, global illumination, GI, directional light, sun, sky light, sky atmosphere, exponential height fog, volumetric fog, volumetric cloud, reflection capture, sphere reflection, post process volume, exposure, auto exposure, eye adaptation, bloom, vignette, color grading, IES, light temperature, kelvin, lightmap, lightmass, build lighting, bake lighting, movable, stationary, static light, emissive light, day night, mood lighting, dark corners, light coverage.
---

# Unreal Lighting Workflows

No dedicated `lighting` namespace — actions span **`mesh.*`** (place/edit/analyze lights, spawn actors) and **`editor.*`** (post-process, build, view modes). Editor-only; edit actions PIE-blocked. Discover: `shovel_discover({ namespace: "mesh" })` / `{ namespace: "editor" }`. Live lighting snapshot via resource `unreal://level/lighting`.

## Capability tiers — pick the lowest that reaches the field

1. **Typed action** (first choice): `mesh.place_light`/`set_light_properties` (common light props), `editor.spawn_post_process_volume`/`set_post_process_settings` (typed exposure/bloom/indirect + `settings:{}` for ANY `FPostProcessSettings` field — auto-flips `bOverride_*`), `editor.build_lighting`, `editor.set_lightmap_settings`, `editor.set_view_mode`.
2. **Reflection writer** (`mesh.spawn_actor` `properties` / `editor.set_actor_uproperties`): dotted **`ComponentClassName.Field`**, ONE level deep. Reaches every UPROPERTY on a light/atmosphere/fog/capture component — sky atmosphere, height fog, sky light, IES, volumetric scattering. Component resolved by class name (or FName). Struct sub-fields do NOT resolve.
3. **`python.execute_script`** (last resort): Lightmass world settings, forced reflection-capture/sky recapture. (PPV fields → `settings:{}` passthrough, not python; tier-2 dotted keys can't reach the `Settings` struct.)

Project-level rendering switches (Hardware Ray Tracing, Lumen/GI method defaults) → `config.set_setting({ class:"RendererSettings", property:"bEnableRayTracing", value:true })` — writes DefaultEngine.ini, auto-enables skin-cache shaders (avoids the engine's modal), reports `restart_required` (true for RT → restart editor).

## Workflow: outdoor daylight rig (the ~5 actors that light most exteriors)

1. **Sun** — `mesh.place_light({ type:"directional", location:[0,0,3000], rotation:[-38,45,0], intensity:10, use_temperature:true, temperature:5500, mobility:"Movable", name:"Sun" })`. Rotation pitch = sun elevation (negative = above horizon). Then flag it as the atmosphere sun (else the sky stays dark): `mesh.set_light_properties` can't reach it, so use `editor.set_actor_uproperties({ actor_name:"Sun", properties:{ "DirectionalLightComponent.bAtmosphereSunLight":true } })`.
2. **Sky light** — `mesh.spawn_actor({ class_or_mesh:"SkyLight", location:[0,0,200], name:"SkyLight", properties:{ "SkyLightComponent.Mobility":"Movable", "SkyLightComponent.bRealTimeCapture":true } })`. Real-time capture needs Movable; it then re-captures the atmosphere every frame (no manual recapture).
3. **Sky atmosphere** — `mesh.spawn_actor({ class_or_mesh:"SkyAtmosphere", location:[0,0,0], name:"SkyAtmosphere" })`. Defaults give Earth sky; tune `"SkyAtmosphereComponent.RayleighScattering"` (FLinearColor) / `.MieScatteringScale` for alien/sunset moods.
4. **Height fog** — `mesh.spawn_actor({ class_or_mesh:"ExponentialHeightFog", location:[0,0,0], name:"HeightFog", properties:{ "ExponentialHeightFogComponent.FogDensity":0.02, "ExponentialHeightFogComponent.bEnableVolumetricFog":true } })`.
5. **(Optional) clouds** — `mesh.spawn_actor({ class_or_mesh:"VolumetricCloud", location:[0,0,0] })`; for cloud shadows set `"DirectionalLightComponent.bCastCloudShadows":true` on the Sun.
6. **Exposure** — `editor.spawn_post_process_volume({ unbound:true, auto_exposure:{ method:"Manual", bias:10.5 }, name:"PPV_Global" })`. Manual exposure stops the auto eye-adaptation "breathing" while you author. Manual mode: bias ≈ EV100 — outdoor sun 10–13, interiors/night lower (bias 0–1 = blown-out white). Viewport must use game exposure or captures ignore the PPV: `editor.set_viewport_exposure({ mode:"game" })`.
7. **Verify** — `editor.set_view_mode({ mode:"lit" })` + capture the viewport; `editor.set_view_mode({ mode:"lighting_only" })` to judge bounce/shadow without albedo.

## Workflow: interior / point lighting + mood

1. Place lights: `mesh.place_light({ type:"point", location:[x,y,z], intensity:5000, attenuation_radius:600, use_temperature:true, temperature:3200, source_radius:15, cast_shadows:true })`. `spot` adds `inner_cone_angle`/`outer_cone_angle`; `rect` adds `source_width`/`source_height`. Warm (2700–3200 K) vs cool (5500–6500 K) via `temperature`.
2. Get suggestions first (optional): `mesh.suggest_light_placement({ volume_name:"Room_01", mood:"safe_room" })` (moods: `horror_dim`/`safe_room`/`clinical`/`ambient`) — returns proposed transforms only, then feed into `place_light`.
3. Measure: `mesh.get_light_coverage({ volume_name:"Room_01" })` → % lit/shadow/dark; `mesh.sample_light_levels({ points:[[x,y,z]] })` → per-point luminance; `mesh.find_dark_corners({ volume_name:"Room_01" })`; `mesh.analyze_light_transitions({ path_points:[...] })` flags harsh bright↔dark (>4:1) along a path.
4. Tweak an existing light: `mesh.set_light_properties({ actor_name:"PointLight_3", intensity:8000, temperature:3000 })`.

## Workflow: relight an existing level (mood change, e.g. twilight + ground fog + god rays)

Inspect + snapshot before touching anything — the user may want it back.
1. Inventory: `unreal://level/lighting` (lights only) + `mesh.get_level_actors({ class_filter:"<one class>" })` per class (DirectionalLight, SkyLight, ExponentialHeightFog, SkyAtmosphere, PostProcessVolume, VolumetricCloud; one class per call).
2. Snapshot: `mesh.get_actor_info` (transform) + `mesh.get_actor_properties({ actor_name, component:"DirectionalLightComponent", properties:["Intensity","Temperature","bUseTemperature","VolumetricScatteringIntensity","bEnableLightShaftBloom","bEnableLightShaftOcclusion"] })`; fog: `FogDensity`, `FogHeightFalloff`, `bEnableVolumetricFog`. Keep the JSON in your notes.
3. Sun low + warm: `mesh.move_actor({ actor_name:"Sun", rotation:[-6,<yaw>,0] })` (pitch −2…−10 = golden hour/twilight), `mesh.set_light_properties({ actor_name:"Sun", use_temperature:true, temperature:3500, intensity:3 })`.
4. Ground fog: `editor.set_actor_uproperties({ actor_name:"HeightFog", properties:{ "ExponentialHeightFogComponent.FogHeightFalloff":1.0, "ExponentialHeightFogComponent.FogDensity":0.05, "ExponentialHeightFogComponent.bEnableVolumetricFog":true } })` (higher falloff = fog hugs the ground).
   Interiors: fog fills rooms too — push it out of the near field with `"ExponentialHeightFogComponent.StartDistance"` (cm, e.g. 2000), cap it with `FogCutoffDistance`; volumetric fog has its own `VolumetricFogStartDistance`.
5. God rays: `"DirectionalLightComponent.VolumetricScatteringIntensity":4`, `"DirectionalLightComponent.bEnableLightShaftBloom":true`, `"DirectionalLightComponent.bEnableLightShaftOcclusion":true` (volumetric fog must be on).
6. Re-expose: lower Manual bias 1–2 stops (darker scene) via `set_post_process_settings`; capture; iterate.
7. Revert = replay the snapshot values through the same actions.

## Post-process, exposure & Lumen

Typed PPV params (`spawn_post_process_volume` / `set_post_process_settings`): `auto_exposure{ method:Manual|Histogram|Basic, bias, min_brightness, max_brightness }`, `indirect_lighting_intensity`, `bloom{ intensity, threshold }`, actor-level `unbound`(default true), `priority`, `blend_radius` — plus **`settings:{ <FPostProcessSettings field>: value }`** for everything else. Keys: exact UPROPERTY name, case-insensitive, or snake_case (`lumen_scene_lighting_quality`); matching `bOverride_*` flipped automatically (don't pass `bOverride_*` keys). Enums by name, colors/vector4 as `[r,g,b,a]` or `{r,g,b,a}`. Result: `override_flags_set`, `unknown_settings` (typos), `failed_settings`.

```
editor.set_post_process_settings({ actor_name:"PPV_Global", settings:{
  DynamicGlobalIlluminationMethod:"Lumen", ReflectionMethod:"Lumen",
  LumenSceneLightingQuality:2, LumenSceneDetail:2, LumenFinalGatherQuality:2,
  ColorSaturation:[0.9,0.9,0.9,1], VignetteIntensity:0.4,
  BloomMethod:"BM_SOG", AutoExposureBias:10.5 } })
```

Common keys: GI/reflections (`DynamicGlobalIlluminationMethod`, `ReflectionMethod`, `LumenSceneLightingQuality` .25–2, `LumenSceneDetail`, `LumenFinalGatherQuality`), grading (`ColorSaturation`, `ColorContrast`, `ColorGamma`, `ColorGain` vector4; `WhiteTemp`), lens (`VignetteIntensity`, `BloomMethod`, `SceneFringeIntensity`), `AmbientOcclusionIntensity`.

**Lighting-debug view modes** (`editor.set_view_mode`): `lit`, `unlit`, `lighting_only` (bounce/shadow, no albedo), `detail_lighting` (neutral-albedo normals check), `reflections`, `lightmap_density` (bake budget). Pair with `editor.toggle_realtime` / `editor.toggle_game_view`.

## Reflection captures

- **Place**: `mesh.spawn_actor({ class_or_mesh:"SphereReflectionCapture", location:[x,y,z], properties:{ "SphereReflectionCaptureComponent.InfluenceRadius":1500, "SphereReflectionCaptureComponent.Brightness":1.0 } })` (or `BoxReflectionCapture`). Captures update on placement/edit.
- **No global "Build Reflection Captures" action** — `UEditorEngine::BuildReflectionCaptures` is not a UFUNCTION, so it's unreachable from typed actions AND from `python.execute_script`; trigger it manually via the editor Build menu if you need a full rebake. With **Lumen enabled (UE5 default) reflections are dynamic**, so a capture rebake is usually unnecessary — reach for captures mainly in non-Lumen / baked setups.

## Static / baked lighting

- **Mobility drives cost & bake**: `Static` (fully baked), `Stationary` (direct dynamic + baked bounce/shadow — the `place_light` default), `Movable` (fully dynamic). Set via `place_light` `mobility` or `mesh.set_actor_properties({ actor_name, mobility:"Movable" })`.
- **Per-actor lightmap res**: `editor.set_lightmap_settings({ actor_name:"SM_Wall", resolution:256 })` — power-of-two 32–2048; sets `OverriddenLightMapRes` on every static-mesh component. Judge with `set_view_mode lightmap_density` and `mesh.analyze_lightmap_density`.
- **Bake**: `editor.build_lighting({ quality:"medium", apply_to:"whole_world" })` — **async**, returns `{ async_job_id }`; poll `shovel_get_async_job({ id })`. One build at a time; there is no direct failure signal, so confirm via the resulting scene. `quality`: preview|medium|high|production.
- Lightmass world settings (indirect bounces, importance volume) aren't typed — reflection-write `WorldSettings`/`ALightmassImportanceVolume` or python.

> Client-resolved tasks: if a call comes back with no `job_id`/`async_job_id`, your MCP client
> negotiated `io.modelcontextprotocol/tasks` and already polled the task to completion — use the
> result as-is, there is nothing to poll.

## Light types & key params

`place_light`/`set_light_properties` common: `intensity`, `color[r,g,b 0-1]`, `attenuation_radius`, `cast_shadows`, `temperature`+`use_temperature`, `mobility`, `indirect_lighting_intensity` (bounce multiplier, 1), `volumetric_scattering_intensity` (god-ray/vol-fog strength, 1), `light_source_angle` (directional only: sun disc deg, soft shadows; other types → `warnings[]`). Type-specific and reflection-only extras:

| Type (actor) | Typed extras | Reflection-only extras (`Comp.Field`) |
|---|---|---|
| `point` (APointLight) | `source_radius` | `PointLightComponent.SoftSourceRadius`, `.SourceLength`, `.IESTexture` (asset path), `.VolumetricScatteringIntensity`, `.LightFunctionMaterial` |
| `spot` (ASpotLight) | `inner_cone_angle`, `outer_cone_angle`, `source_radius` | `SpotLightComponent.IESTexture`, `.VolumetricScatteringIntensity` |
| `rect` (ARectLight) | `source_width`, `source_height` | `RectLightComponent.BarnDoorAngle`, `.SourceTexture` |
| `directional` (ADirectionalLight) | — | `DirectionalLightComponent.LightSourceAngle` (soft-shadow penumbra), `.bAtmosphereSunLight`, `.bCastCloudShadows`, `.DynamicShadowCascades` |

Intensity units: directional = lux; point/spot/rect = candelas/lumens per `LocalLightComponent.IntensityUnits`. Values are starting points — tune against the viewport under your exposure.

## Action reference

### Placement & editing (`mesh`)

| Action | Key Params | Purpose |
|---|---|---|
| `place_light` | `type`(point/spot/rect/directional), `location`, `rotation?`, `intensity?`, `color?`, `attenuation_radius?`, `cast_shadows?`, `temperature?`+`use_temperature?`, `source_radius?`, `source_width/height?`, `inner/outer_cone_angle?`, `indirect_lighting_intensity?`, `volumetric_scattering_intensity?`, `light_source_angle?`, `mobility?`(def Stationary), `name?`, `folder?`(def `Lights`) | Spawn a light actor. **No `sky` type** — sky light/atmosphere via `spawn_actor`. |
| `set_light_properties` | `actor_name`, same props (no location/type/name) | Edit an existing light. Works on all mobilities (Static lights are written directly + render state refreshed); Static/Stationary still need a lighting rebuild to bake. |
| `spawn_actor` | `class_or_mesh`(class **short name**, not `/path`), `location`, `rotation?`, `scale?`, `name?`, `folder?`, `properties?`(dotted keys), `strict?`(def true, rolls back spawn on write fail) | Spawn any native env-lighting actor (SkyLight, SkyAtmosphere, ExponentialHeightFog, VolumetricCloud, SphereReflectionCapture, PostProcessVolume…) + reflection props. |
| `set_actor_properties` | `actor_name`, `mobility?`, `cast_shadow?`, `tags?`… | Fixed-schema fast path (mobility/shadow). |

### Environment & post-process (`editor`)

| Action | Key Params | Purpose |
|---|---|---|
| `set_actor_uproperties` | `actor_name`, `properties`(dotted keys), `strict?` | Reflection writer on placed actors — atmosphere/fog/skylight/light-detail fields. **No rollback** across fields on partial failure (unlike `spawn_actor`); a single array/map field is all-or-nothing. |
| `spawn_post_process_volume` | `unbound?`(def true), `priority?`, `blend_radius?`, `auto_exposure?{method,bias,min/max_brightness}`, `indirect_lighting_intensity?`, `bloom?{intensity,threshold}`, `settings?{field:value}`, `location?`, `name?` | Spawn PPV; auto-flips `bOverride_*`. `settings` = any FPostProcessSettings field (Lumen, vignette, grading…). |
| `set_post_process_settings` | `actor_name`, same settings block | Same on an existing PPV. |
| `build_lighting` | `quality?`(preview/medium/high/production), `apply_to?`(current_level/whole_world) | **Async** static-lighting bake; poll `shovel_get_async_job`. One at a time. |
| `set_lightmap_settings` | `actor_name`, `resolution`(pow2 32–2048) | Override lightmap res on the actor's static-mesh components. Sync. |
| `set_view_mode` | `mode`(lit/unlit/lighting_only/detail_lighting/reflections/lightmap_density/…) | Lighting-debug viewport modes. |

### Analysis (`mesh`, read-only)

| Action | Key Params | Purpose |
|---|---|---|
| `sample_light_levels` | `points`(≤50), `mode?` | Per-point luminance, dominant light, color temp, in-shadow. |
| `get_light_coverage` | `volume_name` | % lit/shadow/dark + light inventory. |
| `find_dark_corners` | `volume_name` or `region_min/max`, `threshold?` | Flood-fill unlit zones. |
| `analyze_light_transitions` | `path_points`, `sample_interval?`, `harsh_ratio?` | Flag harsh bright↔dark along a path. |
| `suggest_light_placement` | `volume_name`, `mood`(horror_dim/safe_room/clinical/ambient), `max_lights?` | Proposals only — does not place. |
| `analyze_lightmap_density` | `region` or `actors` | Lightmap res vs UV density. |

## Gotchas

- **`place_light` has no `sky` type** — SkyLight/SkyAtmosphere/HeightFog/captures are spawned via `mesh.spawn_actor` by class name + reflection props.
- **Sky stays black without the atmosphere sun flag** — set `DirectionalLightComponent.bAtmosphereSunLight = true` on the sun (the `_DEPRECATED` variant is a trap; use `bAtmosphereSunLight`). A freshly `place_light`-ed directional light does not set it.
- **Real-time sky capture needs Movable** — `SkyLightComponent.bRealTimeCapture` only works with `Mobility:"Movable"`; on Static/Stationary it won't refresh without a recapture.
- **`spawn_actor` resolves class by NAME, not path** — `"SkyAtmosphere"` ✓; a leading `/` routes to the StaticMesh loader instead.
- **Dotted keys are component-only, one level** — `"PointLightComponent.Intensity"` ✓; `"Settings.LumenSceneDetail"` ✗ (`Settings` is a struct → "component not found"). PPV fields ⇒ `set_post_process_settings({ settings:{...} })`.
- **`spawn_actor` rolls back on write failure; `set_actor_uproperties` does NOT** — fields written before a failing one persist even under `strict:true` (a failing array/map field itself stays unchanged). Read back and fix, or re-apply.
- **Default light mobility is Stationary.** Pick `mobility` deliberately (Movable for dynamic sun/sky, Stationary/Static for baked). Typed `set_light_properties` writes any mobility; raw engine setters (python `set_intensity`) silently no-op on **Static** only.
- **`build_lighting` is async & singleton, no failure signal** — poll `shovel_get_async_job`; verify the scene, don't trust silence. Lightmap res must be power-of-two 32–2048.
- **Reflection-capture rebuild is unreachable programmatically** — no typed action and `BuildReflectionCaptures` isn't a UFUNCTION (so python can't call it either). Lumen (default) makes it mostly unneeded; else use the editor Build menu.
- **Use concrete component class names in dotted keys** — `DirectionalLightComponent`/`PointLightComponent`/`SkyAtmosphereComponent`, not the base `LightComponent`.

## Related skills

- [unreal-mesh](../unreal-mesh/SKILL.md) — `place_light`/`set_light_properties`, `spawn_actor`, and the lighting-analysis actions live in the `mesh` namespace; scene spatial queries.
- [unreal-debugging](../unreal-debugging/SKILL.md) — `build_lighting`, `set_lightmap_settings`, `spawn_post_process_volume`, `set_view_mode`, async-job polling, PIE control.
- [unreal-materials](../unreal-materials/SKILL.md) — emissive materials as light sources; material-side setup.
- [unreal-python](../unreal-python/SKILL.md) — `python.execute_script` fallback for Lightmass world settings, recaptures.
- [unreal-mcp-resources](../unreal-mcp-resources/SKILL.md) — read `unreal://level/lighting` for a cheap lighting snapshot.
