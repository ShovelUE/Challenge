---
name: unreal-landscape
description: Use when creating or editing Unreal landscapes (classic ALandscape heightfield) — spawning ALandscape actors, importing/exporting heightmaps, sculpting terrain (rect or soft-brush smooth/flatten/erode), painting weight layers, landscape splines, Nanite toggle + displacement, World Partition region loading, ULandscapeGrassType assets, runtime virtual texture (RVT) object blending, landscape patches (Landmass), and auto-material / slope-blend material recipes. For UE 5.8 Mesh Terrain (Mesh Partition) instead, use unreal-mesh-terrain. Triggers on landscape, terrain, heightmap, heightfield, sculpt, smooth, flatten, erode, weight layer, paint layer, layer info, ULandscapeLayerInfoObject, ALandscape, edit layer, raise terrain, lower terrain, import png heightmap, export heightmap, r16, grayscale heightmap, landscape material, landscape spline, landscape proxy, world partition landscape, Nanite landscape, nanite displacement, tessellation, grass type, FGrassVariety, runtime virtual texture, RVT, virtual texture blend, MF_VT_Blend, landscape patch, texture patch, circle patch, Landmass, auto material, slope blend, distance blend, cell bombing, triplanar, LandscapeGrassOutput.
---

# Unreal Landscape Workflows

**40 actions** via `landscape_query({ action, params })`. Editor-only; PIE-blocked. Edit actions undoable (single `FScopedTransaction` per call). Coords in **landscape quads** (integer grid), not world cm — `(size+1)` vertices per axis. Discover: `shovel_discover({ namespace: "landscape" })`.

## Workflow: hill with grass paint

1. Flat landscape: `landscape.create_landscape({ size_quads: { x: 255, y: 255 } })`. Returns `landscape_name`, `default_layer_guid`, component grid. Component sizing auto via `FLandscapeImportHelper::ChooseBestComponentSizeForImport` — override only if needed.
2. Material: `landscape.set_landscape_material({ landscape_name: "Landscape_0", material_path: "/Game/Landscape/M_Terrain" })`.
3. Raise hill: `landscape.sculpt_heightmap({ landscape_name: "Landscape_0", center_xy: {x:128,y:128}, radius: 64, falloff: 0.7, delta_z: 2000 })` (circle brush; rect form `min_xy`/`max_xy` = hard plateau). `delta_z` = world cm (+raises, −lowers). Break it up: `noise_heightmap({ center_xy, radius: 120, amplitude_cm: 300 })`.
4. Weight layer asset: `landscape.create_layer_info({ layer_name: "Grass", save_path: "/Game/Landscape/LI_Grass", blend_method: "advanced" })`. Material's weight-blended layer name must match `layer_name`. Omit `blend_method` → project default (Project Settings → Landscape).
4b. Layers already in the material? `create_layers_from_material({ landscape_name, blend_method: "advanced" })` does step 4 for all of them. Base fill: `paint_weight_layer({ landscape_name, layer_info_path })` (no rect).
5. Paint hilltop: `landscape.paint_weight_layer({ landscape_name: "Landscape_0", layer_info_path: "/Game/Landscape/LI_Grass.LI_Grass", min_xy: {x:80,y:80}, max_xy: {x:175,y:175}, alpha: 1.0 })`.
6. Verify: `landscape.get_landscape_info` returns bounds, edit layers, weight layer infos.
7. Rebuild derived data before screenshots: `landscape.build_landscape_data({ what: "all" })` (grass maps, physical material, Nanite).
8. Backup slab: `landscape.get_heightmap_region({ ..., min_xy: {x:0,y:0}, max_xy: {x:255,y:255} })` — base64-uint16-le.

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

### Type / CRUD (5)

| Action | Key Params | Purpose |
|---|---|---|
| `create_landscape` | `size_quads{x,y}`, `location?`, `component_size?`, `material?`, `flat_height?` | Spawn `ALandscape` with default edit layer. Returns `landscape_name`, `default_layer_guid`, component grid. |
| `set_landscape_material` | `landscape_name`, `material_path` | Assign `UMaterialInterface` + rebuild per-component MICs. |
| `create_layer_info` | `layer_name`, `save_path`, `phys_material?`, `hardness?`, `blend_method?`, `blend_group?` | Create and save a `ULandscapeLayerInfoObject` asset. Required before painting. Echoes effective `blend_method` (`none`/`legacy`/`advanced`), `blend_method_enum`, `blend_group`. `blend_group` only with `advanced`. |
| `create_layers_from_material` | `landscape_name`, `asset_folder?` (`/Game/Landscape/Layers`), `create_assets?` (true), `blend_method?`, `dry_run?` | = editor "Create Layers from Assigned Materials" (+ auto-fill). Reads layer names from the landscape material (visibility layer skipped), reuses/creates `LI_<Name>` and registers target layers. `create_assets:false` = name-only target layers. Returns `material_layers[]`, `created[]`, `existing[]`, `skipped[]`. |
| `set_layer_info` | `layer_info`, `blend_method?`, `blend_group?` (`""` clears), `hardness?`, `phys_material?` (`""` clears) | Edit an existing layer info + save. Landscapes using it re-evaluate weights. Same echo as `create_layer_info`. |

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
| `sculpt_heightmap` | `landscape_name`, region: `min_xy`+`max_xy` (rect) OR `center_xy`+`radius` (+`falloff?` 0.5, `strength?` 1) (circle brush), `delta_z` OR `absolute_z`, `edit_layer_name?` | Raise/lower. Rect = hard edges; circle = soft hill/pit (`delta*mask*strength`, absolute lerps toward Z). Returns `shape`, `mode`, circle adds `vertices_changed`. 2048×2048 cap. |
| `paint_weight_layer` | `landscape_name`, `layer_info_path`, `min_xy?`+`max_xy?` (omit both = **fill whole landscape**, tiled internally; = editor "Fill Layer"), `alpha?`, `blend_mode?`, `edit_layer_name?` | `SetAlphaData` on a rect. `alpha` in [0..1]; `blend_mode` = `replace` (default, weight=alpha) / `additive` (existing+alpha, clamped); anything else refused. Echoes `layer_blend_method`. 2048×2048 cap. A layer info the landscape doesn't list yet is registered as a target layer first (`registered_target_layer:true`) — the landscape MATERIAL still needs a matching layer to show it. |
| `clear_weight_layer` | `landscape_name`, `layer_info_path`, `edit_layer_name?` | Zero a layer's weights across the full landscape extent. |

### Soft-brush sculpt (4) — all PIE-guarded

All three take a circular brush at `center_xy` with `radius` (quads) and an optional radial `falloff` (0=hard, 1=softest). AABB capped at 2048×2048 quads.

| Action | Key Params | Purpose |
|---|---|---|
| `smooth_heightmap` | `center_xy`, `radius`, `falloff?`, `strength?`, `iterations?` (1..8), `edit_layer_name?` | 4-neighbor box-blur. Per-vertex `New = Lerp(Old, Avg, mask*strength)`. |
| `flatten_heightmap` | `center_xy`, `radius`, `target_z?` (auto if omitted → center height), `falloff?`, `strength?` | Pull vertices toward `target_z` (world cm). |
| `noise_heightmap` | `center_xy`, `radius`, `amplitude_cm?` (500), `scale_quads?` (64, feature size), `octaves?` (4, 1..8), `seed?`, `falloff?`, `strength?`, `edit_layer_name?` | fBm Perlin noise (editor Noise tool): break up flat/procedural terrain. Returns `min_delta_cm`/`max_delta_cm`. |
| `erode_heightmap` | `center_xy`, `radius`, `iterations?` (1..32), `talus_angle?` (deg), `transfer_rate?` | Thermal erosion: per iteration, material moves down-slope from neighbors steeper than talus. |

### Edit layers (1)

| Action | Key Params | Purpose |
|---|---|---|
| `collapse_edit_layers` | `landscape?`, `layer?` (name or index ≥1; omit = all), `dry_run?` | Bake edit layers. Omit `layer` → collapse ALL into base layer (bakes patches/procedural layers, drops BP brushes + hidden layer data). With `layer` → merge it into the layer below (persistent layers only). Returns `can_collapse`, `reason`, `layers_before`/`layers_after` (`{index,name,class,locked,brushes,...}`), `unbound_patches[]` after collapse-all. Refuses (instead of engine `check()` crash) on: 1 layer, index 0, procedural top layer, locked, brushes, target layer w/o layer info. |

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

### Nanite / build / WP (6)

| Action | Key Params | Purpose |
|---|---|---|
| `set_landscape_nanite` | `landscape_name`, `enable`, `lod_index?`, `skirt_depth?`, `build?` | Toggle Nanite + set LOD/skirt. `build` (default true when enabling) builds the Nanite mesh synchronously before returning; echoes `built`. |
| `build_landscape_data` | `what?` (`all`\|`nanite`\|`grass`\|`physical_material`, default all), `landscape?` (nanite only), `force?` | Synchronous `ULandscapeSubsystem` build = editor's Build → Build Landscape / "landscape needs rebuild" message. Returns `outdated_before`/`outdated_after` `{proxies, grass, physical_material, nanite, package_modified}` + `seconds`. |
| `get_outdated_data` | — | Read-only. `proxies[]` `{name, grass, physical_material, nanite, package_modified}` + `counts` + `up_to_date`. |
| `list_landscape_streaming_proxies` | `landscape_name?` | List loaded `ALandscapeStreamingProxy` actors (bounds + parent). v1: unloaded proxies not enumerated. |
| `load_landscape_region` | `min_xy_world`, `max_xy_world`, `label?` | Load all WP actors intersecting an XY rect via `FLoaderAdapterShape`. Returns opaque `handle`. |
| `unload_landscape_region` | `handle` | Release the loader and unload its actors. |

## Gotchas

- **Coords are landscape quads, NOT world cm.** `size_quads: {x: 255, y: 255}` → 256×256 verts, 255×255 quads. World Z (cm) via `delta_z`/`absolute_z`/`flat_height`. Default actor scale 100 → **1 quad = 1 m** (255 quads ≈ 255 m); world cm = quad × actor scale XY.
- **Heights `uint16` internally** but pass float Z in cm. Module maps via `WorldZToHeight` clamped to [0, 65535].
- **Edit layers mandatory (UE 5.5+).** `create_landscape` always creates default; every action accepts `edit_layer_name` (omit → first/default). Names via `get_landscape_info.edit_layers[].name`.
- **Heightmap file dims must match.** No auto-resize; mismatch hard-errors w/ expected dims. Resize first.
- **PNG 16-bit grayscale only.** 8-bit/RGB → import fails w/ clear msg. `.r16` must be square uint16.
- **`blend_mode` only combines alpha with THIS layer's existing weight** (`replace`/`additive`) in the chosen edit layer. Cross-layer normalisation is NOT done by the action — it's the layer info's `BlendMethod`, applied at composite time. Set via `create_layer_info`/`set_layer_info` `blend_method`:

  | Editor UI (Layer Info → Blend Method) | `blend_method` | enum |
  |---|---|---|
  | No Weight Blending | `none` | `None` |
  | Weight Blending (Legacy) | `legacy` | `FinalWeightBlending` |
  | Advanced Weight Blending | `advanced` | `PremultipliedAlphaBlending` |

  Painted layers that should push each other out (grass vs rock) → `advanced` (or `legacy`), same method on all of them. Masks / foliage-remover / "extra" layers → `none`.
- **Erasing paint (5.8):** no eraser — paint another layer over it (with `advanced`/`legacy` blending the others yield). Base layer everywhere first: `paint_weight_layer` without a rect.
- **`ULandscapeLayerInfoObject` must pre-exist** before paint. `create_layer_info` first; paint refuses non-layer-info paths.
- **PIE corrupts landscape state.** Edit actions refuse w/ "Exit PIE first". Run before/after, never during.
- **WP aggregation.** `list_landscapes` emits `warnings:[...]` when WP detected; unloaded proxies aren't counted. Load region first for full coverage.
- **2048×2048 per-call cap** on `sculpt_heightmap`, `paint_weight_layer` (explicit rect; full-extent fill is tiled), `get_heightmap_region`, smooth/flatten/noise/erode brushes (cap on AABB). Larger → multiple calls or async `import_heightmap`.
- **Undo:** every edit wraps in `FScopedTransaction` — Ctrl-Z restores cleanly.
- **Brush falloff** = smoothstep from inner disc (`radius * (1 - falloff)`) to `radius`. `0` = hard, `1` = softest.
- **Erosion talus** converts deg → per-quad uint16 step via actor XY/Z scale; <5° = no motion, >70° = aggressive collapse. Start 30°.
- **Foliage floats after re-sculpting** (5.8 default: no auto-snap). Run `foliage.resnap_instances({ center, radius })` after sculpt passes.
- **Derived data is NOT rebuilt automatically.** Sculpt/paint/patch edits make Nanite meshes, grass maps and physical material outdated (viewport shows "landscape needs to be rebuilt"; Nanite landscape renders stale geometry). Call `build_landscape_data` before screenshots/packaging; `get_outdated_data` to check. Enable Nanite **after** sculpting (or rebuild after each sculpt pass) — Nanite builds are slow on big landscapes.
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
| `add_texture_patch` | `texture`, `landscape?`, `location?`, `coverage_x/y?`, `blend_mode?`, `falloff?`, `zero_height_meaning?`, `height_encoding?`, `encoding_zero?`, `encoding_scale?`, `edit_layer?`, `name?` | `ULandscapeTexturePatch` height stamp from a texture. `blend_mode`: AlphaBlend/Additive/Min/Max. `zero_height_meaning`: PatchZ/LandscapeZ/WorldZero. `height_encoding`: `ZeroToOne` (default; texture 0..1, `encoding_zero` 0.5 = no change, `encoding_scale` 400 cm = full range) / `WorldUnits` (texel value = cm → an 8-bit texture moves terrain ≤1 cm, looks like nothing happened) / `NativePackedHeight`. Echoes `height_encoding`, `encoding_zero`, `encoding_scale`. |
| `add_circle_height_patch` | `landscape?`, `location?`, `radius?`, `falloff?`, `edit_layer?`, `name?` | `ULandscapeCircleHeightPatch` radial raise/lower. |
| `set_patch_params` | `patch`, `params` | Retune a patch's UPROPERTYs (by host-actor label or component name). |
| `create_weight_patch` | `patch`, `layer_name`, `texture?` | Add a weight-layer patch to a texture patch (5.7 AddWeightPatch / 5.8 CreateWeightPatch — handled internally). |
| `list_patches` | — | Enumerate patch components in the level. |

Patch gotchas:
- **Mountains/ridges from a height texture: `blend_mode:"Max"`** — keeps whichever is higher (patch or terrain), so the stamp never digs holes; AlphaBlend replaces terrain inside the patch footprint. Raise `encoding_scale` (e.g. 5000) for big mountains.
- **Sculpting ignores the patch until baked.** Patches live in a procedural "Patches" edit layer evaluated on top; sculpt/smooth/flatten write the layer below and can't touch the stamped shape. Bake: `collapse_edit_layers({ landscape })` (collapse-all — the only way, procedural layers refuse single-layer collapse), then delete the returned `unbound_patches` hosts via `mesh_query.delete_actors`. `dry_run:true` first to see layers + reason.

## Nanite displacement

1. Enable Nanite on the landscape: `set_landscape_nanite({ landscape_name, enable:true })` (builds synchronously; after more sculpting `build_landscape_data({ what:"nanite" })`).
2. Give it a displacement material: `material_query.set_material_property({ asset_path, enable_tessellation:true, displacement_magnitude:4, displacement_center:0.5 })` and drive the material's **Displacement** output from a height map (`build_material_graph` `outputs:[{ from:"HeightTex", from_pin:"R", to_property:"Displacement" }]`).
3. Height textures: import single-channel height as `TC_Alpha` compression (avoids jagged geometry).
Cost: displacement tessellates every visible Nanite cluster — use it on landscape and close-up hero surfaces, not on far/small props (flat normal map is enough there). After toggling Nanite/displacement, stale shadows = virtual shadow cache: set the material's Shadow Cache Invalidation Behavior = Always while authoring, Auto to ship.
`r.Nanite.Tessellation` defaults on in 5.8; pre-5.4 needed `r.Nanite.AllowTessellation=1` + `r.Nanite.Tessellation=1` in DefaultEngine.ini.

## Material recipes (via `material_query.build_material_graph`)

Landscape-specific expression nodes resolve by reflection (no whitelist) — build them directly:
- **Auto-material / slope blend:** `LandscapeLayerBlend` node fed by a world-normal·Z → `saturate`/`lerp` slope mask (cliff on steep, grass on flat). Painted layers override the auto layer.
- **Height-blend layers:** blend adjacent layers by their height maps so rock pokes through grass at the transition (more realistic than a flat lerp).
- **Anti-tiling:** distance blend (two texture sizes lerped by camera distance) + cell bombing (random-rotate stamps) + macro/color variation. See `material-reference/references/anti-tiling.md`.
- **Triplanar projection** on cliff/B layer to kill stretching on steep slopes (required when displacing).
- **`LandscapeGrassOutput` wiring:** add a `LandscapeGrassOutput` node referencing your `ULandscapeGrassType` (its `GrassTypes` array-of-struct needs an ImportText literal in the node `props`). Pairs with `create_grass_type`/`add_grass_variety`. See [unreal-foliage](../unreal-foliage/SKILL.md) for grass-vs-foliage guidance.
