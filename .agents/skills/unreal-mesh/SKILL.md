---
name: unreal-mesh
description: Use when working with Unreal Engine meshes, scene spatial queries, level blockout, actor manipulation, lighting/audio analysis, performance budgeting, procedural geometry (furniture, structures, mazes, terrain), and procedural town generation (buildings, facades, roofs, streets, floor plans) via Shovel MCP. Triggers on mesh, StaticMesh, SkeletalMesh, blockout, spatial, raycast, overlap, actor, spawn, LOD, collision, UV, bounds, scatter, navmesh, sightline, horror, accessibility, lighting, audio, acoustic, performance, budget, draw call, decal, volume, sublevel, prefab, spline, import, texel, instancing, HISM, maze, terrain, preset, encounter, town, city, building, facade, roof, street, floor plan, furniture, validate building.
---

# Unreal Mesh & Spatial Workflows

**265 actions** (220 core + 45 experimental town gen) via `mesh_query()`. Town gen needs `bEnableProceduralTownGen = true` (off by default, known geometry issues). Architectural composites: `construct_house`, `construct_mansion`, `construct_castle_fortress`, `construct_town`, `create_suspension_bridge`, `create_aqueduct`, `get_composite_info`, `move_volume`, `reload_composite_defaults`, `get_composite_defaults`. All tunables (sizes, wall thicknesses, wing angles, cable sag, fountain tiers) live in `Config/MonolithComposites.json` — edit + `mesh.reload_composite_defaults()` to iterate without editor restart.

**Offline asset previews (v0.16, `editor` namespace):** `editor_query("capture_scene_preview", {asset_type:"static_mesh"|"skeletal_mesh", asset_path, animation_path?, ...})` renders a mesh to PNG offscreen (skeletal takes an optional `animation_path` + seek); `editor_query("capture_with_overlay", {..., mode:"wireframe"|"normals"|"uv_density"|"lightmap_density"|"shader_complexity"})` for tech-art overlays.

**Overhaul additions:** `create_blueprint_prefab`, proc mesh cache (`list_cached_meshes`/`clear_cache`/`validate_cache`/`get_cache_stats`), sweep thin walls (`wall_mode: "sweep"`), auto-collision on `save_handle`, floor snap (`snap_to_floor`), collision-aware scatter (`collision_mode`), trim frames (`add_trim: true`), proc mesh caching (`use_cache`/`auto_save`).

## World Outliner Organization (MANDATORY)

**Every spawned actor MUST be in an Outliner folder.** Always pass `folder` param. Defaults:

- Procedural gen: `/Procedural/{Type}` (Structure, Horror, Maze, Building, Pipes, Terrain)
- Town gen: `/Procedural/Town/{BuildingName|BlockName|Streets|Features|Furniture|Foundations|StreetFurniture}`
- Scatter: `/Scatter/{VolumeName}` (walls: `/Walls`, ceiling: `/Ceiling`), surfaces: `/Surface/{Name}`
- Lights: `/Lights` | Spawned: `/Spawned` | Prefabs: `/Prefabs` | Decals: `/Decals`
- Props: `/Props/Kits/{KitName}` | Storytelling: `/Storytelling/{Pattern}` | Path: `/PathProps`

## Discovery

```
shovel_discover({ namespace: "mesh" })
```

## Key Parameter Names

- `asset_path` -- mesh asset path | `actor_name` -- placed level actor
- `volume_name` -- BlockingVolume with Monolith.Blockout tag | `handle` -- GeometryScript mesh handle
- `building_id` / `room_id` / `block_id` -- spatial registry identifiers (town gen)

## Action Reference

### Mesh Inspection (13)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `get_mesh_info` | `asset_path` | Tri/vert count, bounds, materials, LODs, collision, Nanite, vertex colors |
| `get_mesh_bounds` | `asset_path` | AABB, extent, sphere radius, volume, area |
| `get_mesh_materials` | `asset_path` | Per-section material paths + tri counts |
| `set_static_mesh_material` | `asset_path`, `material` (+`slot` idx \| `slot_name`; neither = all slots) OR `materials[]` (per slot, null/"" skip), `save`? (true) | Set the StaticMesh **asset's** default material (Static Mesh Editor slot) — every placed instance without an override picks it up. Returns `slots[{index,name,old_material,new_material}]`. Per-actor override → `set_actor_material` |
| `get_mesh_lods` | `asset_path` | Per-LOD tri/vert counts + screen sizes |
| `get_mesh_collision` | `asset_path` | Collision type, shape counts |
| `get_mesh_uvs` | `asset_path`, `lod_index`?, `uv_channel`? | UV channels, island count, overlap % |
| `analyze_skeletal_mesh` | `asset_path` | Bone weights, degenerate tris, LOD delta |
| `analyze_mesh_quality` | `asset_path` | Non-manifold, degenerate tris, loose verts, score |
| `compare_meshes` | `asset_path_a`, `asset_path_b` | Side-by-side delta with % |
| `get_vertex_data` | `asset_path`, `offset`?, `limit`? | Paginated positions + normals (max 5000) |
| `search_meshes_by_size` | `min_bounds`, `max_bounds`, `category`? | Find by dimension range |
| `get_mesh_catalog_stats` | -- | Total indexed, category + size breakdown |

### Scene Manipulation (8)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `get_actor_info` | `actor_name` | Class, transform, mesh, materials, mobility, tags, components |
| `spawn_actor` | `class_or_mesh`, `location`, `rotation`?, `scale`?, `name`?, `folder`?, `properties`?, `strict`? | Spawn StaticMeshActor (path starts with `/`) or class. **`properties` dict** writes UPROPERTYs post-spawn via reflection — primitives, FVector/FRotator/FTransform/FLinearColor, FGameplayTag/FKey, enum-by-name, asset paths, arrays, dotted `Component.Field` (e.g. `"PointLightComponent.Intensity": 450`). `strict:true` (default) rolls back on any write failure. |
| `move_actor` | `actor_name` OR `actors[]`, `location`?, `rotation`?, `scale`?, `relative`?, `space`? (`world`\|`local`) | Set or offset transform, one undo. `space:"local"`+`relative` = move along the actor's own axes (`AddActorLocalOffset/Rotation`). `actors[]` → `results[]`; one unknown name fails all |
| `duplicate_actor` | `actor_name`, `new_name`?, `offset`? | Clone w/ optional offset |
| `delete_actors` | `actor_names` | Delete placed actors (NOT asset files) |
| `group_actors` | `actor_names`, `group_name` | Move to folder |
| `set_actor_properties` | `actor_name`, `mobility`?, `simulate_physics`?, `tags`? | Mobility, physics, shadows, tags, mass |
| `batch_execute` | `actions` | Multiple actions in one undo transaction (cap 200) |

### Scene Spatial Queries (12)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `query_raycast` | `start`, `end`, `channel`? | Line trace — hit actor, location, normal, distance |
| `query_multi_raycast` | `start`, `end`, `max_hits`? | Multi-hit trace sorted by distance |
| `query_radial_sweep` | `origin`, `radius`?, `ray_count`?, `vertical_angles`? | Sonar sweep (cap 512 rays) |
| `query_overlap` | `location`, `shape`, `extent` | Box/sphere/capsule overlap |
| `query_nearest` | `location`, `class_filter`?, `tag_filter`?, `radius`? | Find nearest actors |
| `query_line_of_sight` | `from`, `to` | Visibility bool + blocking actor |
| `get_actors_in_volume` | `volume_name` | All actors in named volume |
| `get_scene_bounds` | `class_filter`? | World AABB |
| `get_scene_statistics` | `region_min`?, `region_max`? | Actor counts, tris, lights, navmesh |
| `get_spatial_relationships` | `actor_name`, `radius`?, `limit`? | Neighbors w/ relationships (on_top_of, adjacent, near…) |
| `query_navmesh` | `start`, `end`, `agent_radius`? | Nav path query |
| `get_actor_runtime_state` | `actor_name`, `properties`?, `include_components`?, `world`? | Live transform/velocity/components + UPROPERTYs by dotted path |

All of the above take `world`: `editor` (default) | `pie` (live play session) | `auto`. Resolved world echoed as `world` in the response. `pie` with no PIE = error -32011, never a silent editor answer. `get_actor_runtime_state` defaults to `auto`.

Prefer these over screenshots for anything with a typed answer — did it move, is it in range, what is the health. Exact, ~1ms, no vision inference.

### Level Blockout (15)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `get_blockout_volumes` | -- | List Monolith.Blockout volumes |
| `get_blockout_volume_info` | `volume_name` | Volume details, primitive list |
| `setup_blockout_volume` | `volume_name`, `room_type`, `tags`?, `density`? | Apply Shovel tags |
| `create_blockout_primitive` | `shape`, `location`, `scale`, `label`?, `volume_name`? | Spawn tagged primitive |
| `create_blockout_primitives_batch` | `primitives`, `volume_name`? | Batch place (cap 200) |
| `create_blockout_grid` | `volume_name`, `cell_size` | Floor grid in volume |
| `match_asset_to_blockout` | `blockout_actor`, `tolerance_pct`?, `top_n`? | Size-matched assets from catalog |
| `match_all_in_volume` | `volume_name`, `tolerance_pct`?, `top_n`? | Batch match all primitives |
| `apply_replacement` | `replacements` | Atomic replace blockouts → real assets |
| `set_actor_tags` | `actor_tags` | Batch tag |
| `clear_blockout` | `volume_name`, `keep_tagged`? | Remove blockout primitives |
| `export_blockout_layout` / `import_blockout_layout` | `volume_name`, `layout_json`? | JSON I/O |
| `scan_volume` | `volume_name`, `ray_density`? | Daredevil scan — walls, floor, ceiling, openings |
| `scatter_props` | region: `volume_name` OR `center`+`radius` (+`trace_height`? 10000); meshes: `asset_paths[]` and/or `asset_folder` (+`recursive`? true; StaticMeshes, ≤256); `count`, `min_spacing`?, `seed`?, `random_rotation`?, `random_scale_range`?, `surface_align`?, `collision_mode`? | Scatter props on surfaces. Circle mode = "around this spot" (no volume needed; pair with `editor.get_view_target` for "where I'm looking"); big radius vs small `min_spacing` → spacing auto-widened so props still cover whole circle (`effective_spacing` in result). Region/spacing needing >16M sampler cells → error (raise `min_spacing`). Outliner `Scatter/Props` |

### Mesh Operations (12) -- `#if WITH_GEOMETRYSCRIPT`, handle-based

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `create_handle` | `source`, `handle` | Load mesh into editable handle |
| `release_handle` / `list_handles` | `handle` | Free / list |
| `save_handle` | `handle`, `target_path`, `overwrite`? | Commit to StaticMesh |
| `mesh_boolean` | `handle_a`, `handle_b`, `operation`, `result_handle` | Union/subtract/intersect |
| `mesh_simplify` | `handle`, `target_triangles`? | Reduce tri count |
| `mesh_remesh` | `handle`, `target_edge_length` | Isotropic remesh |
| `generate_collision` / `generate_lods` | `handle`, method/count | Convex decomp / LOD chain |
| `fill_holes` / `mirror_mesh` | `handle`, `axis`? | Auto fill / mirror X/Y/Z |
| `compute_uvs` | `handle`, `method` | Auto-unwrap/box/planar/cylinder |

### Horror Spatial Analysis (8)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `analyze_sightlines` | `location`, `fov`?, `ray_count`? | Claustrophobia score, blocked % at 5/10/20m |
| `find_hiding_spots` | `region_min/max`, `viewpoints` | Grid-sample concealment |
| `find_ambush_points` | `path_points`, `lateral_range`? | Concealed surprise-angle positions |
| `analyze_choke_points` | `start`, `end` | Navmesh path width, flank possibility |
| `analyze_escape_routes` | `location`, `exit_tags`? | Exit paths scored by threat exposure |
| `classify_zone_tension` | `location`, `radius`? | Calm/uneasy/tense/dread/panic |
| `analyze_pacing_curve` | `path_points` | Tension along path, scare points |
| `find_dead_ends` | `region_min/max`? | Navmesh flood-fill for single-exit regions |

### Accessibility Analysis (6) -- Serves the hospice mission

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `validate_path_width` | `start`, `end`, `min_width`? | Wheelchair clearance (120cm default) |
| `validate_navigation_complexity` | `start`, `end` | Cognitive difficulty score |
| `analyze_visual_contrast` | `location`, `forward`? | WCAG-style contrast for interactables |
| `find_rest_points` | `start`, `end`, `max_gap`? | Safe room spacing along path |
| `validate_interactive_reach` | `region`, `tags`? | Height/distance/obstruction checks |
| `generate_accessibility_report` | `start`, `end`, `profile`? | Motor/vision/cognitive profile, A-F grade |

### Lighting Analysis (5)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `sample_light_levels` | `points`, `mode`? | Per-point luminance |
| `find_dark_corners` | `volume_name` or `region`, `threshold`? | Ortho capture + flood-fill dark zones |
| `analyze_light_transitions` | `path_points`, `sample_interval`? | Flag harsh bright→dark (>4:1) |
| `get_light_coverage` | `volume_name` | % lit/shadow/dark, light inventory |
| `suggest_light_placement` | `volume_name`, `mood`? | Inverse-square (horror_dim/safe_room/clinical) |

### Audio & Acoustics (14)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `get_audio_volumes` | -- | Enumerate AudioVolumes w/ reverb |
| `get_surface_materials` | `volume_name` or `region` | Physical material breakdown |
| `estimate_footstep_sound` | `location` | Surface → loudness (0-1) |
| `analyze_room_acoustics` | `volume_name` | Sabine RT60 estimation |
| `analyze_sound_propagation` | `from`, `to` | Material occlusion, walls, dB reduction |
| `find_loud_surfaces` | `volume_name` or `region` | Dangerous surfaces (metal, glass, gravel) |
| `find_sound_paths` | `from`, `to`, `max_bounces`? | Image-source reflection paths |
| `can_ai_hear_from` | `ai_location`, `player_location` | Monster hearing check |
| `get_stealth_map` | `volume_name`, `grid_size`? | Per-cell loudness + detection-radius heatmap |
| `find_quiet_path` | `start`, `end` | Navmesh path favoring quiet surfaces |
| `suggest_audio_volumes` | `volume_name` | Auto-suggest reverb from room materials |
| `create_audio_volume` | `volume_name`, `reverb_preset` | Spawn AudioVolume |
| `set_surface_type` | `actor_name`, `surface_type` | Physical material override |
| `create_surface_datatable` | `template`? | Bootstrap acoustic system (12 horror surfaces) |

### Performance Analysis (5)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `get_region_performance` | `region_min`, `region_max` | Tris, draw calls, lights, shadow casters |
| `estimate_placement_cost` | `assets` (array) | Pre-spawn budgeting |
| `find_overdraw_hotspots` | `viewpoint`, `fov`? | Translucent screen-space overlap |
| `analyze_shadow_cost` | `region_min`, `region_max` | Flag pointless small-prop shadows |
| `get_triangle_budget` | `viewpoint`, `fov`?, `budget`? | Frustum-culled LOD-aware count vs budget |

### Decal & Detail (4)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `place_decals` | `material`, `locations` or `region`+`count` | Surface-aligned Poisson scatter |
| `place_along_path` | `path_points`, `pattern`? | Blood trails, footprints, drag marks |
| `analyze_prop_density` | `volume_name`, `target_density`? | Grid-cell density vs target |
| `place_storytelling_scene` | `location`, `pattern`, `intensity`? | 5 horror presets (violence/abandoned/dragged/medical/corruption) |

### Level Design (10)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `place_light` | `type`, `location`, `intensity`?, `color`? | Spawn point/spot/rect/directional |
| `set_light_properties` | `actor_name`, properties... | Modify existing light |
| `set_actor_material` | `actor_name`, `material`, `slot`? | Assign material |
| `swap_material_in_level` | `source_material`, `target_material` | Bulk replace |
| `find_replace_mesh` | `source_mesh`, `target_mesh` | Swap all instances |
| `set_lod_screen_sizes` | `asset_path`, `screen_sizes` | LOD thresholds |
| `set_mesh_nanite` | `asset_path` OR `asset_paths[]` (≤200 → `results[]`, `succeeded`/`failed`), `enable`?, `position_precision`?, `fallback_percent`? | Enable/disable Nanite on a static-mesh asset (accessor + PostEditChange rebuild). Read state via `get_mesh_info` `nanite_enabled`. |
| `find_instancing_candidates` | `min_count`? | Find repeated meshes for HISM |
| `convert_to_hism` | `mesh`, `actors` | Convert to HISM |
| `get_actor_component_properties` | `actor_name`, `component_class`? | Read UPROPERTYs |

### Volumes & Properties (8)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `spawn_volume` | `type`, `location`, `extent` | Trigger/kill/pain/blocking/audio/post_process |
| `get_actor_properties` | `actor_name`, `properties`? | Read via reflection |
| `copy_actor_properties` | `source_actor`, `target_actors` | Copy settings |
| `call_actor_function` | `actor_name`, `function_name`, `parameters`?, `component`?, `ignore_return`? | Invoke UFunction via reflection (PIE-preferred). Requires FUNC_BlueprintCallable; K2_ fallback; returns `return_value` + `out_params`. Struct/array inputs as UE text-form strings (e.g. `"(X=1,Y=2,Z=3)"`). **Refuses** FUNC_Exec, FUNC_Net (replicated — ProcessEvent bypasses replication routing, so it would run locally and diverge) and latent functions (need a world-managed FLatentActionInfo ProcessEvent can't supply). |
| `build_navmesh` | -- | Trigger navmesh rebuild |
| `select_actors` | `sub_action` (`select`\|`deselect`\|`clear`\|`get`\|`focus`), `actors[]`?, `filter{class, exclude_class, tag, sublevel, center+radius, box{min,max}}`?, `add_to_selection`?, `focus_camera`? | Editor selection + camera focus. `box` = actor location in AABB; `exclude_class` str/array (IsA). Unknown names silently skipped |
| `set_actor_hidden_in_editor` | `hidden`, `actors[]` and/or `filter` (as select_actors), `persistent`? (false) | Outliner eye. `false` = session-only `SetIsTemporarilyHiddenInEditor` (H key, no undo); `true` = also `bHiddenEd` (saved, undoable). Never affects game/PIE. Returns `actors[]`, `not_found[]`. Unhide before verification screenshots |
| `snap_to_surface` | `actor_names`, `direction`? | Trace + normal alignment. Seats the BOUNDS face on the hit, so base-pivot and centre-pivot meshes both land flush. |
| `set_collision_preset` | `actor_name`, `preset` | Set collision profile |

### Horror Intelligence (4)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `predict_player_paths` | `start`, `end`, `strategies`? | shortest/safest/curious/cautious |
| `evaluate_spawn_point` | `location`, `player_paths`? | Spawn quality (S-F grade) |
| `suggest_scare_positions` | `path_points` | Optimal scripted-event positions |
| `evaluate_encounter_pacing` | `encounters`, `path_points` | Spacing/intensity/rest analysis |

### Tech Art Pipeline (7)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `import_mesh` | `files[]`, `destination`, `destination_name`?, `save`?, `replace_existing`?, `combine_meshes`?, `material_import`?, `import_as_skeletal`?, `import_animations`?, `import_uniform_scale`?, `convert_scene_unit`?, ... | FBX/glTF/OBJ import. **Skeletal:** `import_as_skeletal=true` imports as USkeletalMesh (+auto skeleton); `import_animations=true` also imports FBX anim clips (implies skeletal). `destination_name` = asset name given to the importer (no `.001` suffix on re-import; skeleton/physics asset named `<name>_Skeleton`/`<name>_PhysicsAsset`); target already exists + no `replace_existing:true` → error, nothing imported. Multi-file `files[]` + `destination_name` → name ignored + `warnings[]` entry. `save` defaults true and also saves the materials/textures/skeleton the import created next to the mesh (legacy FBX path doesn't return them) → listed in `saved_secondary[]`. `material_import`: `create_new` | `find_existing` | `skip` (or `false`). **Units (FBX only):** `import_uniform_scale` (>0, default 1) scales mesh+skeleton+anim — 100 for a metres FBX (Blender "FBX Units Scale") that otherwise lands at 1/100; `convert_scene_unit:true` converts the file unit to cm. On a skeletal FBX both put the factor on the root bone (root scale ≠ 1) — prefer an FBX already in cm. Returns top-level `warnings[]` + `errors[]` — see "Import diagnostics" below. **VRM tip:** a `.vrm` is usually a glTF binary. VRM4U headless bypass (used by `import.from_url` for VRoid Hub) has produced skel meshes that fail to spawn as actors via MCP. If you only need geometry + materials (no humanoid bones, blendshape clips, spring bones), rename `.vrm` → `.glb` and use `import_mesh`. |
| `import_meshes_batch` | `tasks: [{ file_path, destination_path, destination_name?, replace_existing?, save? }]`, `fbx_options`? | Per-task `UAssetImportTask` batch in one transaction. Tasks with `save` also save created materials/textures (`saved_secondary[]`); `fbx_options.material_import` accepts `skip`/`false`. Each task gets own destination_name — no `.001` dance for 11 OBJs at once. Returns aggregate `imported[]` + per-task telemetry + top-level `warnings[]`/`errors[]`. |
| `export_mesh` | `asset_path`, `file_path`, `replace_existing`? | Export `UStaticMesh`/`USkeletalMesh` to disk; extension picks format: **`.fbx`** (FBX exporter) or **`.glb`/`.gltf`** (GLTFExporter; `.glb`=self-contained binary). DCC round-trip, VCS snapshots, deliverables. (`.glb` export also powers `asset.rig_mesh` Meshy upload.) |

**Import diagnostics (`warnings[]` / `errors[]`).** Both import actions capture every UE-side log entry during the import call — missing textures referenced by MTL/FBX, MikkTSpace degenerate-tangent warnings, `bReplaceExisting=false` skips — as top-level structured arrays. Always present (empty `[]` when clean). Each entry: `{ category, verbosity, message, asset_hint?, timestamp_ms }`. **Check `result.warnings.length` and `result.errors.length` after every import** — `total_imported > 0` alone is not "clean import".

```jsonc
// Example shape after importing a Gilde MTL whose BMP textures don't ship:
{
  "imported": [...],
  "total_imported": 1,
  "warnings": [
    { "category": "LogInterchangeEngine",
      "verbosity": "Warning",
      "message": "[ub_KAMIN.obj : '', Texture2D] bReplaceExisting is false, not overriding 'TEX_x'",
      "asset_hint": "ub_KAMIN.obj",
      "timestamp_ms": 12.3 }
  ],
  "errors": [
    { "category": "LogInterchangeEngine",
      "verbosity": "Error",
      "message": "[ub_KAMIN.mtl] missing texture file st_tchr_03g_1n_gelbbraundunk.BMP",
      "asset_hint": "ub_KAMIN.mtl" }
  ]
}
```

Categories captured: `LogInterchangeEngine`, `LogInterchangePipeline`, `LogInterchangeImport`, `LogStaticMesh`, `LogTexture`, `LogMaterial`, `LogAssetTools`, `LogMeshUtilities`. For other categories, use `editor_query("get_recent_logs")` — see the `unreal-debugging` skill.

**Blender → UE FBX discipline.** Before `import_mesh` of a Blender FBX: in Blender **Apply Rotation & Scale (Ctrl+A)** (else the mesh imports rotated/mis-scaled), and set FBX **Smoothing = Face** (avoids "no smoothing group" warnings). UE is **1 Unreal Unit = 1 cm**, so a 2 m object = 200 units — verify scale in an ortho view against `SK_Mannequin` (~180 cm) or the middle-mouse ruler. Pass `material_import:false` (Blender's "Do Not Create Material" equivalent) when you'll author materials in UE. Center the object at Blender's origin so the pivot lands where you expect.

**Destruction (Chaos) — no typed action.** Geometry Collections / fracture / fields have **no MCP action** and no clean scripting path; author in the editor's **Modes → Fracture** (create a Geometry Collection from selected meshes → Uniform/Clustered fracture → add a field for the break impulse). Asset creation only can go through `python.execute_script` (verify symbols in-editor):
```python
import unreal
tools = unreal.AssetToolsHelpers.get_asset_tools()
gc = tools.create_asset("GC_Target", "/Game/Destruction", unreal.GeometryCollection, unreal.GeometryCollectionFactory())
# Fracture + field wiring remain editor-tool only (Modes → Fracture).
```
| `fix_mesh_quality` | `asset_path`, `ops`? | GeometryScript repair |
| `auto_generate_lods` | `asset_path`, `lod_count`? | One-shot LOD chain |
| `analyze_texel_density` | `asset_path` or `region` | UV area × texture res = texels/cm |
| `analyze_material_cost_in_region` | `region` or `actors` | Shader complexity per mesh |
| `set_mesh_collision` | `asset_path`, `type`?, `auto_convex`? | Write collision |
| `analyze_lightmap_density` | `region` or `actors` | Lightmap res + UV density |

### Advanced Level Design (8)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `manage_sublevel` | `action`, `sublevel`? | Create/add/remove/move_actors_to |
| `place_blueprint_actor` | `blueprint`, `location`, `properties`? | Spawn BP w/ property values |
| `place_spline` | `points`, `mesh`? | Spline actor w/ mesh segments |
| `create_prefab` / `spawn_prefab` | `actors` / `prefab`, `location` | Level Instance create + place |
| `randomize_transforms` | `actor_names`, ranges... | Batch random offset/rotation/scale |
| `get_level_actors` | filters... | Filtered actor enumeration |
| `measure_distance` | `from`, `to`, `mode`? | Euclidean/horizontal/navmesh |

### Context-Aware Props (9)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `scatter_on_surface` | `surface_actor`, `assets`, `count` | Props ON shelves/tables |
| `set_room_disturbance` | `volume_name`, `level` | Orderly/slightly_messy/ransacked/abandoned |
| `configure_physics_props` | `actor_names`, `sleep`? | SimulatePhysics + sleep state |
| `settle_props` | `actor_names`, `seed`? | Trace-snap w/ random tilt |
| `create_prop_kit` / `place_prop_kit` | kit JSON | Themed prop group authoring + placement |
| `scatter_on_walls` | `volume_name`, `assets`, `count` | Horizontal-trace wall placement |
| `scatter_on_ceiling` | `volume_name`, `assets`, `count` | Upward-trace ceiling placement |
| `fill_volume` | `volume_name`, `asset_paths`, `count`\|`density` | TRUE 3D interior fill (floating debris/asteroids/contents). 3D dart-throw, `confine_to_shape` clips to Brush/AVolume, `settle_to_support` drops to floor, spawns StaticMeshActors |

`fill_volume` vs scatter_on_*: those raycast onto a surface (XY+Z-trace); fill_volume distributes points throughout the volume's 3D interior. Float (full random rot) by default; `settle_to_support=true` traces down + yaw-only.

### PCG framework (2) -- author + run real UPCGGraph assets

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `build_pcg_scatter_graph` | `destination`, `mesh_entries` | Author a UPCGGraph: SurfaceSampler→TransformPoints→StaticMeshSpawner(weighted). Tweak `points_per_sqm`/`rotation_jitter`/`scale_range`. Saves an inspectable asset |
| `run_pcg_graph` | `target_actor`, `pcg_graph_path` | Attach UPCGComponent + Generate (async job). Target should be/overlap a Landscape (SurfaceSampler reads the Landscape pin) |

PCG output = PCG-managed instances on the component (the framework's model), NOT standalone actors like fill_volume. Graph samples the LANDSCAPE the component overlaps. `run_pcg_graph` is async — poll `shovel_get_async_job`.

> Client-resolved tasks: if a call comes back with no `job_id`/`async_job_id`, your MCP client
> negotiated `io.modelcontextprotocol/tasks` and already polled the task to completion — use the
> result as-is, there is nothing to poll.

Gotchas: target an ALREADY-LOADED landscape — a just-created one stalls (PCG landscape cache unbuilt) → 120s timeout. SurfaceSampler domain = target actor bounds: on a multi-km WP landscape sampling the landscape actor itself = millions of instances/freeze; attach to a small actor (e.g. a 20m cube) overlapping the landscape to cap the domain. Delete that actor to remove its instances.

### Procedural Geometry (8) -- GeometryScript, handle pool

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `create_parametric_mesh` | `type`, `params` | 15 furniture types (chair→bathtub) |
| `create_horror_prop` | `type`, `params`, `seed`? | 7 horror types (barricade→vent_grate) |
| `create_structure` | `type`, `params` | Room/corridor/L/T-junction w/ openings |
| `create_building_shell` | `floors`, `footprint` | Multi-story from 2D polygon |
| `create_maze` | `algorithm`, `grid_size`, `seed`? | 3 algorithms + layout JSON |
| `create_pipe_network` | `path_points`, `radius`? | Swept polygon w/ ball joints |
| `create_fragments` | `source_handle`, `count`?, `seed`? | Plane-slice fragmentation |
| `create_terrain_patch` | `size`, `noise`? | Perlin noise heightmap |

### Procedural Town Generation (46) — EXPERIMENTAL

Pipeline: floor plans → grid geometry → facades → roofs → streets → spatial registry → volumes → furnishing.

**SP1 Grid Building (2):** `create_building_from_grid` (grid→geometry, `omit_exterior_walls` for facade), `create_grid_from_rooms` (room rects→grid)

**SP2 Floor Plans (3):** `generate_floor_plan` (archetype+footprint→grid/rooms/doors), `list_building_archetypes`, `get_building_archetype`

**SP3 Facades (3):** `generate_facade` (exterior faces→windows/doors/trim), `list_facade_styles`, `apply_horror_damage`

**SP4 Roofs (1):** `generate_roof` (gable/hip/flat/shed/gambrel)

**SP5 City Blocks (4):** `create_city_block` (full pipeline), `create_lot_layout`, `create_street`, `place_street_furniture`

**SP6 Spatial Registry (10):** `register_building`, `register_room`, `register_street_furniture`, `query_room_at`, `query_adjacent_rooms`, `query_rooms_by_filter`, `query_building_exits`, `path_between_rooms`, `save_block_descriptor`, `load_block_descriptor`

**SP7 Auto-Volumes (3):** `auto_volumes_for_building`, `auto_volumes_for_block`, `spawn_nav_link`

**SP8a Terrain+Foundations (5):** `sample_terrain_grid`, `analyze_building_site`, `create_foundation` (slab/piers/stepped/stilts/basement), `create_retaining_wall`, `place_building_on_terrain`

**SP8b Architectural Features (5):** `create_balcony`, `create_porch`, `create_fire_escape`, `create_ramp_connector` (ADA-compliant), `create_railing` — all accept `building_context` for auto-orientation, emit `wall_openings`

**SP9 Debug Views (6):** `toggle_section_view`, `toggle_ceiling_visibility`, `capture_floor_plan`, `highlight_room`, `save_camera_bookmark`, `load_camera_bookmark` (JSON in `Saved/Monolith/CameraBookmarks`, survive across maps; active viewport)

**Native level bookmarks (4)** = Ctrl+0-9 / numpad bookmarks, stored in the level's WorldSettings (save the level): `set_level_bookmark { index, location?, rotation? }` (moves camera first if given), `jump_to_level_bookmark { index }` (moves ALL level viewports; empty slot → error), `list_level_bookmarks` (`max_bookmarks`, usually 10), `clear_level_bookmark { index | all:true }`. Always registered. Use these when the user says "bookmark 3"; the JSON `save/load_camera_bookmark` are town-gen gated (`bEnableProceduralTownGen`).

**SP10 Furnishing (3):** `furnish_room`, `furnish_building`, `list_furniture_presets`

**Validation (1):** `validate_building` — capsule sweep, BFS connectivity, stair angles, window raycasts

### Genre Presets (8)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `list/create_storytelling_patterns` | `name`, `elements` | Horror/fantasy/sci-fi storytelling |
| `list/create_acoustic_profiles` | `name`, `surfaces` | Genre acoustics |
| `create_tension_profile` | `name`, `weights` | Tension factor weights |
| `list_genre_presets` | -- | Browse preset packs |
| `export/import_genre_preset` | `path`, `merge_mode`? | Bundle/load presets |

### Encounter Design (8)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `design_encounter` | `region`, `archetype`? | Capstone: spawn+patrol+exits+sightlines |
| `suggest_patrol_route` | `path_points`, `archetype` | Stalker/patrol/ambusher routes |
| `analyze_ai_territory` | `region` | Hiding/patrol/ambush heatmap |
| `evaluate_safe_room` | `volume_name` | Defensibility + hospice amenity score |
| `analyze_level_pacing_structure` | `path_points` | Macro tension→release map |
| `generate_scare_sequence` | `path_points`, `style`? | slow_burn/escalating/relentless/single_peak |
| `validate_horror_intensity` | `path_points` | Hospice intensity cap audit |
| `generate_hospice_report` | `start`, `end`, `profile`? | 5-section accessibility audit, A-F |

### Quality & Polish (9)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `validate_naming_conventions` | `scan_path`? | Flag assets missing SM_/M_/T_ prefixes |
| `batch_rename_assets` | `asset_paths[]`, `find`?/`replace`?, `add_prefix`?/`remove_prefix`?/`add_suffix`?/`remove_suffix`?, `dry_run`? | In-place rename (max 200; order: remove_prefix→remove_suffix→find/replace→add_prefix→add_suffix), redirectors + reference fixup. No folder moves — use `editor.rename_asset` |
| `generate_proxy_mesh` | `actors` | Merge meshes into proxy |
| `setup_hlod` | `layer_type`, `cell_size`? | Configure HLOD layers |
| `analyze_texture_budget` | -- | Streaming pool + top textures |
| `analyze_framing` | `viewpoint` | Rule-of-thirds composition score |
| `evaluate_monster_reveal` | `monster_location`, `player_location` | Silhouette/distance/backlight score |
| `analyze_co_op_balance` | `player_positions` | Coverage blind spots (P3 placeholder) |
| `integration_hooks_stub` | `hook_type` | AI Director/GAS/telemetry stubs |

### Architectural Composites (10) — all shipped

One-shot builders composed from primitives (`create_blockout_primitives_batch`, `set_actor_tags`, `match_all_in_volume`, `apply_replacement`, `clear_blockout`). Full Flopperam parity. All tunables in `Config/MonolithComposites.json` — composites only register on successful config load; missing/malformed file leaves editor healthy and other mesh actions working, startup log names the missing key.

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `construct_house` | `location`, `size`?, `style`?, `floors`?, `width`?, `depth`?, `height`?, `rotation`?, + universal composite params | Single-family house: foundation + per-floor walls w/ door/window gaps + roof. Styles: cottage (pitched + chimney), modern (flat + garage), ranch (flat + porch). Sizes: small/medium/large. |
| `construct_mansion` | `location`, `size`?, `wings`?, `floors`?, `main_width`?, `main_depth`?, `wing_length`?, `wing_width`?, `floor_height`?, `garden_radius`?, `fountain_count`?, `include_rooftop_deck`?, `include_driveway`?, `include_gardens`?, `include_garage`?, `rotation`?, + universal composite params | Multi-wing mansion: central body + N radial wings + rooftop bar deck + 32-hedge garden ring + tiered fountains + driveway + front-gate columns + garage. Presets: small (2w/2f), large (3w/3f, default), epic (4w/4f), legendary (5w/5f). `max_actors=4000` default. |
| `construct_castle_fortress` | `location`, `size`?, `style`?, `outer_width`?, `outer_depth`?, `inner_width`?, `inner_depth`?, `wall_height`?, `tower_count`?, `tower_height`?, `wall_thickness`?, `include_drawbridge`?, `include_siege_weapons`?, `include_village`?, `include_flags`?, `rotation`?, + universal composite params | Medieval castle: outer + inner bailey walls w/ merlons + west-wall gate + gate-tower complex + 4 outer corner cylinder towers (cone tops medieval/fantasy, flat gothic) + 4 larger inner corner towers + intermediate wall towers + central keep (cube base + spire + great hall + 4 keep corner towers) + optional drawbridge + moat + siege catapults + 8-house village + 4 flags. Sizes: small/medium/large (default)/epic. Styles: medieval/fantasy/gothic. `max_actors=4000` default. |
| `construct_town` | `location`, `size`?, `style`?, `blocks`?, `block_size`?, `building_density`?, `max_building_floors`?, `include_infrastructure`?, `include_plaza`?, `rotation`?, + universal composite params | N×N block grid + one simple building per populated block (foundation + body + roof, 3 prims) + streetlights at intersections + trees + optional central plaza + cube vehicles. Per-block archetype RNG by style. Presets: small (3×3), medium (5×5), large (7×7 + plaza), metropolis (10×10 + plaza). Styles: mixed/modern/cottage/downtown/futuristic/mansion. `max_actors=10000` default. Separate from the 47 experimental town-gen actions (`bEnableProceduralTownGen`) which do per-building floor plans + furnishing — `construct_town` is fast massing. |
| `create_suspension_bridge` | `location`, `size`?, `span_length`?, `deck_width`?, `tower_height`?, `cable_sag_ratio`?, `module_size`?, `rotation`?, + universal composite params | Twin-tower bridge: 2 towers (base + shaft + cap + cable anchors), flat deck grid, two parabolic main cables (cylinders), vertical suspenders. Sizes: small/medium/large/epic. Spans local +X; `rotation=[0,90,0]` for Y. |
| `create_aqueduct` | `location`, `size`?, `arches`?, `arch_radius`?, `pier_width`?, `tiers`?, `deck_width`?, `module_size`?, `rotation`?, + universal composite params | Multi-tier Roman aqueduct: stacked tapering piers + semi-circular arches (cylinder voussoirs) + water-channel deck w/ side walls. Sizes: small/medium/large/epic (epic may exceed `max_actors=2000`). Runs local +X. |
| `get_composite_info` | `composite_id`, `include_actors`? | Read-only: role counts, bounds, blockout-vs-replaced, optional per-actor list |
| `move_volume` | `volume_name`, `delta` \| `location`, `rotate_delta`? | Move every `Monolith.Owner:{name}`-tagged actor as a rigid group. Works for any blockout volume. |
| `reload_composite_defaults` | — | Re-read `Config/MonolithComposites.json`. Atomic swap on success; previous state preserved on failure. Returns `{ok, path, version}` or `{ok:false, error}`. |
| `get_composite_defaults` | `composite`? | Currently-loaded defaults as JSON. `composite="mansion"` returns just that section; no arg = whole config. |

Every composite tags output with three coordinated tags:

```
Monolith.Owner:{composite_id}    -- drives get_actors_in_volume / match_all_in_volume / clear_blockout
Monolith.Role:{role}             -- wall, floor, ceiling, roof, door, window, column, tower, cable, deck, pylon, anchor, pier, tier_arch, aqueduct_channel, foundation, …
Monolith.Composite:{type}        -- House, Mansion, CastleFortress, Town, SuspensionBridge, Aqueduct
```

Tags survive `apply_replacement` (only `Monolith.BlockoutPrimitive` is stripped), so refining blockouts preserves the surface. Composite actors also carry `Monolith.Label:{composite_id}_{role}_{index}` for pattern matching.

**Refinement workflow** (after `construct_house` returns `composite_id="House_a3f2b1"`):

- Apply stone to every wall: `get_actors_in_volume({ volume_name: "House_a3f2b1" })` → filter client-side for `Monolith.Role:wall` → loop `material.apply_to_actor`
- Upgrade blockouts to catalog meshes: `match_all_in_volume` → `apply_replacement`
- Re-scatter interior: new `BlockingVolume` sized to interior → `setup_blockout_volume` → `scatter_props`
- Move whole house: `move_volume({ volume_name: "House_a3f2b1", delta: [1000, 0, 0] })`
- Delete: `clear_blockout({ volume_name: "House_a3f2b1" })`
- Introspect: `get_composite_info({ composite_id: "House_a3f2b1" })`

## Blockout Tag Convention

```
Monolith.Blockout                -- sentinel (required)
Monolith.Room:Kitchen            -- room type
Monolith.Tag:Furniture.Kitchen   -- asset matching tag
Monolith.Density:Normal          -- Sparse/Normal/Dense/Cluttered
Monolith.AllowPhysics            -- presence = true
Monolith.Owner:BV_Kitchen        -- on primitives, links to volume
Monolith.BlockoutPrimitive       -- marks as blockout primitive
Monolith.Label:Counter_North     -- human-readable label
Monolith.Role:wall               -- composite role (wall, roof, door, …)
Monolith.Composite:House         -- composite type marker
```

## Typical Workflows

- **Blockout room:** `get_blockout_volumes → scan_volume → create_blockout_primitives_batch → match_all_in_volume → apply_replacement`
- **Inspect mesh:** `get_mesh_info → analyze_mesh_quality → compare_meshes`
- **Edit mesh (GS):** `create_handle → [ops] → save_handle → release_handle`
- **Horror level:** `analyze_sightlines → find_hiding_spots → analyze_escape_routes → classify_zone_tension → analyze_pacing_curve`
- **Accessibility:** `generate_accessibility_report` (or individual `validate_` actions)
- **Audio design:** `create_surface_datatable → get_surface_materials → analyze_room_acoustics → get_stealth_map → can_ai_hear_from → suggest_audio_volumes`
- **Lighting audit:** `get_light_coverage → find_dark_corners → analyze_light_transitions → suggest_light_placement`
- **Performance:** `get_region_performance → get_triangle_budget → analyze_shadow_cost → find_overdraw_hotspots`
- **Storytelling:** `place_storytelling_scene → place_along_path → scatter_props → analyze_prop_density`
- **Scene overview:** `get_scene_statistics → query_radial_sweep → get_spatial_relationships`
- **Single building (town):** `list_building_archetypes → generate_floor_plan → create_building_from_grid → generate_facade → generate_roof → register_building → auto_volumes_for_building → furnish_building → validate_building`
- **Composite:** `construct_house → get_composite_info → match_all_in_volume + apply_replacement → move_volume / clear_blockout`
- **City block:** `create_city_block` (all-in-one) OR step-by-step + `create_street → place_street_furniture → auto_volumes_for_block → save_block_descriptor`
- **Building on terrain:** `sample_terrain_grid → analyze_building_site → create_foundation → place_building_on_terrain`
- **Debug building:** `toggle_section_view → toggle_ceiling_visibility → capture_floor_plan → highlight_room`
- **Architectural details:** `create_balcony / create_porch / create_fire_escape / create_ramp_connector → apply_horror_damage`
- **Modular kit assembly** (walls/floors from a kit): `get_mesh_bounds` per piece → grid step = bounds extent×2 (usually 100/200/400/500 cm; pivot at corner vs centre changes the offset) → `spawn_actor` at multiples of the step (rotate 90° steps around the pivot) → `duplicate_actor({ offset:[step,0,0] })` to run a wall → `find_replace_mesh` to swap a piece type everywhere (wall → door/window variant, `preview:true` first) → capture. Pieces overlapping at the same plane = z-fighting: check identical locations via `get_level_actors` and nudge/delete duplicates. Copy actors between maps: python (`EditorLevelLibrary`/copy-paste) — no typed action.

## Gotchas

- `spawn_actor` does NOT spawn `ABlockingVolume` — use editor
- `delete_actors` deletes placed actors, NOT asset files
- `batch_execute` rejects nesting, caps at 200
- `set_actor_properties`: Mobility "Movable" BEFORE SimulatePhysics
- `query_radial_sweep`: `ray_count * vertical_angles <= 512`
- `search_meshes_by_size` requires `shovel_reindex()` first
- Spatial queries work in editor WITHOUT play session
- `query_` = active physics, `get_` = stored data
- `create_city_block` is full pipeline — use step-by-step for fine control
- `register_building`/`register_room` required before spatial registry queries
- `save/load_block_descriptor` persists to JSON, not uasset
- `create_ramp_connector` follows ADA slope by default — override with `max_slope`
- `furnish_room` requires registered room
- Stairwells need ≥4×6 cells (24) for switchback at 270cm floor height
- `omit_exterior_walls: true` with `generate_facade` avoids double walls
- Pass `building_context` to architectural features for auto-orientation
- Run `validate_building` after generation
