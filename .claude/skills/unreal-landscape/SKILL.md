---
name: unreal-landscape
description: Use when creating or editing Unreal landscapes (classic ALandscape heightfield) — spawning ALandscape actors, importing/exporting heightmaps, sculpting terrain (rect or soft-brush smooth/flatten/erode), painting weight layers, landscape splines, Nanite toggle + displacement, World Partition region loading, ULandscapeGrassType assets, runtime virtual texture (RVT) object blending, landscape patches (Landmass), and auto-material / slope-blend material recipes. For UE 5.8 Mesh Terrain (Mesh Partition) instead, use unreal-mesh-terrain. Triggers on landscape, terrain, heightmap, heightfield, sculpt, smooth, flatten, erode, weight layer, paint layer, layer info, ULandscapeLayerInfoObject, ALandscape, edit layer, raise terrain, lower terrain, import png heightmap, export heightmap, r16, grayscale heightmap, landscape material, landscape spline, landscape proxy, world partition landscape, Nanite landscape, nanite displacement, tessellation, grass type, FGrassVariety, runtime virtual texture, RVT, virtual texture blend, MF_VT_Blend, landscape patch, texture patch, circle patch, Landmass, auto material, slope blend, distance blend, cell bombing, triplanar, LandscapeGrassOutput.
---

# Unreal Landscape Workflows

**34 actions** via `landscape_query({ action, params })`. Editor-only; PIE-blocked. Edit actions undoable (single `FScopedTransaction` per call). Coords in **landscape quads** (integer grid), not world cm — `(size+1)` vertices per axis. Discover: `shovel_discover({ namespace: "landscape" })`.

## Workflow: hill with grass paint

1. Flat landscape: `landscape.create_landscape({ size_quads: { x: 255, y: 255 } })`. Returns `landscape_name`, `default_layer_guid`, component grid. Component sizing auto via `FLandscapeImportHelper::ChooseBestComponentSizeForImport` — override only if needed.
2. Material: `landscape.set_landscape_material({ landscape_name: "Landscape_0", material_path: "/Game/Landscape/M_Terrain" })`.
3. Raise hill: `landscape.sculpt_heightmap({ landscape_name: "Landscape_0", min_xy: {x:64,y:64}, max_xy: {x:191,y:191}, delta_z: 2000 })`. `delta_z` = world cm (+raises, −lowers). 2048×2048 quad cap per call.
4. Weight layer asset: `landscape.create_layer_info({ layer_name: "Grass", save_path: "/Game/Landscape/LI_Grass" })`. Material's weight-blended layer name must match `layer_name`.
5. Paint hilltop: `landscape.paint_weight_layer({ landscape_name: "Landscape_0", layer_info_path: "/Game/Landscape/LI_Grass.LI_Grass", min_xy: {x:80,y:80}, max_xy: {x:175,y:175}, alpha: 1.0, blend_mode: "additive" })`.
6. Verify: `landscape.get_landscape_info` returns bounds, edit layers, weight layer infos.
7. Backup slab: `landscape.get_heightmap_region({ ..., min_xy: {x:0,y:0}, max_xy: {x:255,y:255} })` — base64-uint16-le.

## Workflow: import heightmap from disk

1. Check dims: `get_landscape_info` → `bounds.{min,max}_xy`. Expected size = `(max_x-min_x+1) × (max_y-min_y+1)` px. **No auto-resize** — mismatch hard-errors.
2. File: **PNG 16-bit grayscale** or **.r16** raw (square uint16). Not 8-bit, not RGB.
3. Import: `landscape.import_heightmap({ landscape_name, file_path })`. Returns `{ async_job_id, poll_with: "shovel_get_async_job" }`.
4. Poll `shovel_get_async_job({ id })` until `status == "completed"`. Failures surface under `error`.

> Client-resolved tasks: if a call comes back with no `job_id`/`async_job_id`, your MCP client
> negotiated `io.modelcontextprotocol/tasks` and already polled the task to completion — use the
> result as-is, there is nothing to poll.

## Workflow: AI heightmap from a text prompt

1. Need an existing landscape (`create_landscape` first) + a fal.ai or OpenAI key in Asset Generation settings.
2. `landscape.heightmap_from_prompt({ landscape_name, prompt: "eroded desert mesas with a dry riverbed", amplitude_cm: 4000 })`. Heightmap-style guidance is prepended automatically. Returns `async_job_id`.
3. Poll until `completed`. It generates a grayscale image → luminance → bilinear-resample to the landscape's exact extent → maps brightness over `amplitude_cm` → writes the edit layer.
4. Approximate (image models emit RGB art, not calibrated terrain). Tune with `smooth_iterations` (banding), `white_is_high`, `base_z`. A byproduct source texture lands under `source_destination`.

## Action reference

### Type / CRUD (3)

| Action | Key Params | Purpose |
|---|---|---|
| `create_landscape` | `size_quads{x,y}`, `location?`, `component_size?`, `material?`, `flat_height?` | Spawn `ALandscape` with default edit layer. Returns `landscape_name`, `default_layer_guid`, component grid. |
| `set_landscape_material` | `landscape_name`, `material_path` | Assign `UMaterialInterface` + rebuild per-component MICs. |
| `create_layer_info` | `layer_name`, `save_path`, `phys_material?`, `hardness?` | Create and save a `ULandscapeLayerInfoObject` asset. Required before painting. |

### Query (3)

| Action | Key Params | Purpose |
|---|---|---|
| `list_landscapes` | — | Enumerate `ALandscape` + `ALandscapeStreamingProxy` in the editor world. WP warning emitted when applicable. |
| `get_landscape_info` | `landscape_name` | Detailed metadata: bounds, component grid, edit layers, weight layer infos, material. |
| `get_heightmap_region` | `landscape_name`, `min_xy`, `max_xy`, `edit_layer_name?` | Export uint16 slab as base64-uint16-le. 2048×2048 cap; `truncated:true` if exceeded. |

### Edit (6) — all PIE-guarded

| Action | Key Params | Purpose |
|---|---|---|
| `import_heightmap` | `landscape_name`, `file_path`, `edit_layer_name?` | **Async**. Load `.png` (16bpp grayscale) or `.r16` raw, validate dims, write via `SetHeightData` on the next tick. Returns `async_job_id`. |
| `heightmap_from_prompt` | `landscape_name`, `prompt`, `amplitude_cm?`, `base_z?`, `backend?`, `smooth_iterations?`, `white_is_high?` | **Async**. Generate a grayscale heightmap via fal/OpenAI, luminance→bilinear-resample to extent→write edit layer. Needs an image key. Approximate. Returns `async_job_id`. |
| `export_heightmap` | `landscape_name`, `file_path`, `min_xy?`, `max_xy?`, `edit_layer_name?` | Write the heightmap (or a subregion) to a 16-bit grayscale PNG file. Read-only; no PIE guard. |
| `sculpt_heightmap` | `landscape_name`, `min_xy`, `max_xy`, `delta_z` OR `absolute_z`, `edit_layer_name?` | Synchronous rect sculpt. Exactly one of `delta_z` (cm relative) / `absolute_z` (cm absolute). 2048×2048 cap. |
| `paint_weight_layer` | `landscape_name`, `layer_info_path`, `min_xy`, `max_xy`, `alpha?`, `blend_mode?`, `edit_layer_name?` | `SetAlphaData` on a rect. `alpha` in [0..1]; `blend_mode` = `additive`/`layered`. 2048×2048 cap. |
| `clear_weight_layer` | `landscape_name`, `layer_info_path`, `edit_layer_name?` | Zero a layer's weights across the full landscape extent. |

### Soft-brush sculpt (3) — all PIE-guarded

All three take a circular brush at `center_xy` with `radius` (quads) and an optional radial `falloff` (0=hard, 1=softest). AABB capped at 2048×2048 quads.

| Action | Key Params | Purpose |
|---|---|---|
| `smooth_heightmap` | `center_xy`, `radius`, `falloff?`, `strength?`, `iterations?` (1..8), `edit_layer_name?` | 4-neighbor box-blur. Per-vertex `New = Lerp(Old, Avg, mask*strength)`. |
| `flatten_heightmap` | `center_xy`, `radius`, `target_z?` (auto if omitted → center height), `falloff?`, `strength?` | Pull vertices toward `target_z` (world cm). |
| `erode_heightmap` | `center_xy`, `radius`, `iterations?` (1..32), `talus_angle?` (deg), `transfer_rate?` | Thermal erosion: per iteration, material moves down-slope from neighbors steeper than talus. |

### Landscape splines (4)

| Action | Key Params | Purpose |
|---|---|---|
| `add_landscape_spline_control_point` | `landscape_name`, `location{x,y,z}`, `rotation?`, `width?`, `side_falloff?`, `end_falloff?`, `layer_name?`, `raise_terrain?`, `lower_terrain?` | Add a `ULandscapeSplineControlPoint`. Returns `id` (UObject name) for use in `connect_*`. Locations in world cm — auto-converted to landscape-local. |
| `connect_landscape_spline_segment` | `landscape_name`, `start_cp_id`, `end_cp_id`, `auto_rebuild?` | Wire two CPs with a `ULandscapeSplineSegment`; optionally rebuilds after. |
| `list_landscape_splines` | `landscape_name` | Enumerate all CPs + segments (ids, locations, widths). |
| `rebuild_landscape_splines` | `landscape_name`, `build_collision?` | Force `ALandscape::UpdateAllLandscapeSplines` (rebuilds spline meshes; `build_collision` is reserved for parity with the component-level API). |

### Grass types (2)

| Action | Key Params | Purpose |
|---|---|---|
| `create_grass_type` | `save_path` | Create a new `ULandscapeGrassType` asset (no varieties yet). |
| `add_grass_variety` | `asset_path`, `mesh_path`, `density?`, `placement_jitter?`, `start_cull_distance?`, `end_cull_distance?`, `scale_x_min?`, `scale_x_max?`, `random_rotation?`, `align_to_surface?` | Append a `FGrassVariety` entry. Varieties are append-only in v1. |

**Note:** Wiring a grass type to a weight layer is **material-side only** — set it via a `MaterialExpressionLandscapeGrassOutput` node's `GrassTypes` array in the landscape material. Grass does not render without this node.

### Nanite / WP (4)

| Action | Key Params | Purpose |
|---|---|---|
| `set_landscape_nanite` | `landscape_name`, `enable`, `lod_index?`, `skirt_depth?` | Toggle Nanite + set LOD/skirt. Build runs on next editor tick (not an async job). |
| `list_landscape_streaming_proxies` | `landscape_name?` | List loaded `ALandscapeStreamingProxy` actors (bounds + parent). v1: unloaded proxies not enumerated. |
| `load_landscape_region` | `min_xy_world`, `max_xy_world`, `label?` | Load all WP actors intersecting an XY rect via `FLoaderAdapterShape`. Returns opaque `handle`. |
| `unload_landscape_region` | `handle` | Release the loader and unload its actors. |

## Gotchas

- **Coords are landscape quads, NOT world cm.** `size_quads: {x: 255, y: 255}` → 256×256 verts, 255×255 quads. World Z (cm) via `delta_z`/`absolute_z`/`flat_height`.
- **Heights `uint16` internally** but pass float Z in cm. Module maps via `WorldZToHeight` clamped to [0, 65535].
- **Edit layers mandatory (UE 5.5+).** `create_landscape` always creates default; every action accepts `edit_layer_name` (omit → first/default). Names via `get_landscape_info.edit_layers[].name`.
- **Heightmap file dims must match.** No auto-resize; mismatch hard-errors w/ expected dims. Resize first.
- **PNG 16-bit grayscale only.** 8-bit/RGB → import fails w/ clear msg. `.r16` must be square uint16.
- **`blend_mode: "additive"` default.** Weights sum to 1.0 per pixel across layers. `"layered"` overwrites.
- **`ULandscapeLayerInfoObject` must pre-exist** before paint. `create_layer_info` first; paint refuses non-layer-info paths.
- **PIE corrupts landscape state.** Edit actions refuse w/ "Exit PIE first". Run before/after, never during.
- **WP aggregation.** `list_landscapes` emits `warnings:[...]` when WP detected; unloaded proxies aren't counted. Load region first for full coverage.
- **2048×2048 per-call cap** on `sculpt_heightmap`, `paint_weight_layer`, `get_heightmap_region`, smooth/flatten/erode brushes (cap on AABB). Larger → multiple calls or async `import_heightmap`.
- **Undo:** every edit wraps in `FScopedTransaction` — Ctrl-Z restores cleanly.
- **Brush falloff** = smoothstep from inner disc (`radius * (1 - falloff)`) to `radius`. `0` = hard, `1` = softest.
- **Erosion talus** converts deg → per-quad uint16 step via actor XY/Z scale; <5° = no motion, >70° = aggressive collapse. Start 30°.
- **Nanite build deferred.** `set_landscape_nanite` returns w/ `note: "Nanite build runs asynchronously..."`. Don't poll — scheduled next tick, logs progress.
- **WP `load_landscape_region` handles are module-lifetime.** Always `unload_landscape_region`. v1 lists **loaded** proxies only.
- **Grass types need material.** `create_grass_type` + `add_grass_variety` make asset only; landscape material must have `LandscapeGrassOutput` referencing it.

## Runtime Virtual Texture (RVT) blending (4)

Blend static meshes into the landscape (grass grows over a placed rock). Landscape renders into RVTs; the mesh's material samples them. The material-side `MF_VT_Blend` (RuntimeVirtualTextureSample / Output nodes) is authored via `material_query.build_material_graph`; these actions cover the asset/volume/registration wiring.

| Action | Key Params | Purpose |
|---|---|---|
| `check_virtual_texture_support` | — | Read `r.VirtualTextures`. **Prereq** — must be ON (Project Settings → Rendering) and needs an editor **restart** to change. |
| `create_runtime_virtual_texture` | `save_path`, `material_type?`, `tile_count?`, `tile_size?` | Create a `URuntimeVirtualTexture`. Typically two: one `WorldHeight`, one `BaseColor_Normal_Roughness`. |
| `create_rvt_volume` | `rvt`, `landscape?`, `snap_to_landscape?` | Spawn `ARuntimeVirtualTextureVolume`, bind the RVT, fit bounds to the landscape (SetBoundsAlignActor + SetBounds). |
| `add_landscape_rvt` | `rvt`, `landscape?`, `render_pass_type?` | Add the RVT to `ALandscapeProxy::RuntimeVirtualTextures` so the landscape draws into it. |

Then add an `MF_VT_Blend` function to the blended mesh's material (RVT sample nodes → `build_material_function`) and enable virtual textures on that material.

## Landscape patches (Landmass) (5)

Non-destructive stamps on a **classic** landscape (auto-create a "Patches" edit layer). A patch is a component on an actor — move the actor, the terrain follows.

| Action | Key Params | Purpose |
|---|---|---|
| `add_texture_patch` | `texture`, `landscape?`, `location?`, `coverage_x/y?`, `blend_mode?`, `falloff?`, `zero_height_meaning?`, `edit_layer?`, `name?` | `ULandscapeTexturePatch` height stamp from a texture. `blend_mode`: AlphaBlend/Additive/Min/Max. `zero_height_meaning`: PatchZ/LandscapeZ/WorldZero. |
| `add_circle_height_patch` | `landscape?`, `location?`, `radius?`, `falloff?`, `edit_layer?`, `name?` | `ULandscapeCircleHeightPatch` radial raise/lower. |
| `set_patch_params` | `patch`, `params` | Retune a patch's UPROPERTYs (by host-actor label or component name). |
| `create_weight_patch` | `patch`, `layer_name`, `texture?` | Add a weight-layer patch to a texture patch (5.7 AddWeightPatch / 5.8 CreateWeightPatch — handled internally). |
| `list_patches` | — | Enumerate patch components in the level. |

## Nanite displacement

1. Enable Nanite on the landscape: `set_landscape_nanite({ landscape_name, enable:true })` (build runs next tick).
2. Give it a displacement material: `material_query.set_material_property({ asset_path, enable_tessellation:true, displacement_magnitude:4, displacement_center:0.5 })` and drive the material's **Displacement** output from a height map (`build_material_graph` `outputs:[{ from:"HeightTex", from_pin:"R", to_property:"Displacement" }]`).
3. Height textures: import single-channel height as `TC_Alpha` compression (avoids jagged geometry).
`r.Nanite.Tessellation` defaults on in 5.8; pre-5.4 needed `r.Nanite.AllowTessellation=1` + `r.Nanite.Tessellation=1` in DefaultEngine.ini.

## Material recipes (via `material_query.build_material_graph`)

Landscape-specific expression nodes resolve by reflection (no whitelist) — build them directly:
- **Auto-material / slope blend:** `LandscapeLayerBlend` node fed by a world-normal·Z → `saturate`/`lerp` slope mask (cliff on steep, grass on flat). Painted layers override the auto layer.
- **Height-blend layers:** blend adjacent layers by their height maps so rock pokes through grass at the transition (more realistic than a flat lerp).
- **Anti-tiling:** distance blend (two texture sizes lerped by camera distance) + cell bombing (random-rotate stamps) + macro/color variation. See `material-reference/references/anti-tiling.md`.
- **Triplanar projection** on cliff/B layer to kill stretching on steep slopes (required when displacing).
- **`LandscapeGrassOutput` wiring:** add a `LandscapeGrassOutput` node referencing your `ULandscapeGrassType` (its `GrassTypes` array-of-struct needs an ImportText literal in the node `props`). Pairs with `create_grass_type`/`add_grass_variety`. See [unreal-foliage](../unreal-foliage/SKILL.md) for grass-vs-foliage guidance.
