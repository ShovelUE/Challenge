---
name: unreal-foliage
description: Use when scattering instanced foliage (grass, trees, rocks, ferns), creating UFoliageType assets from static meshes, configuring foliage density / cull / align / slope params, scattering weighted by a landscape layer, removing foliage by radius, or deciding between instanced foliage and material-driven landscape grass. Triggers on foliage, instanced foliage, scatter, scatter on layer, weight-layer scatter, grass, tree placement, UFoliageType, AInstancedFoliageActor, vegetation, ground cover, spread, density, cull distance, align to normal, random yaw, slope angle, z offset, foliage type, procedural grass, landscape grass, LandscapeGrassOutput, foliage remover layer.
---

# Unreal Foliage Workflows

**12 actions** via `foliage_query({ action, params })`. Editor-only; PIE-blocked. Edit actions undoable (single `FScopedTransaction` per call).

Foliage paths = **UFoliageType** asset (`/Game/Foliage/FT_Oak.FT_Oak`), NOT underlying static mesh. Passing a `UStaticMesh` to scatter/add → error pointing at `create_foliage_type`.

## Discovery

```
shovel_discover({ namespace: "foliage" })
```

## Typical workflow: trees on a flat rect

1. Find a static mesh: `project.search_assets({ query: "SM_Oak", limit: 5 })`.
2. Create the foliage type (optionally seed curated fields in the same call): `foliage.create_foliage_type({ static_mesh: "/Game/Meshes/SM_Oak.SM_Oak", save_path: "/Game/Foliage/FT_Oak", align_to_normal: true, random_yaw: true, random_scale: { min: 0.8, max: 1.2 } })`. Returns the foliage_type path.
3. Tune more later: `foliage.set_foliage_type_params({ foliage_type: "/Game/Foliage/FT_Oak.FT_Oak", ground_slope_angle: { min: 0, max: 30 } })`. Trees: no cull (default 0 = never) or a large one (≥50000). Small ground cover only: `cull_distance: { min: 10000, max: 15000 }` (cm) on e.g. FT_Grass — `{1000,5000}` pops at 50 m.
4. **Dry-run first** to preview count: `foliage.scatter_foliage_rect({ foliage_type: "...FT_Oak", min: [-2000,-2000,-200], max: [2000,2000,500], count: 200, min_spacing: 300, seed: 42, dry_run: true })`.
5. Commit: same call with `dry_run: false`. Verify with `foliage.get_instance_count({ foliage_type: "...FT_Oak" })`.
6. Refine: bad area? `foliage.remove_foliage_in_radius({ center: [x,y,z], radius: 500 })` then re-scatter that spot.

**Curated-field shape:** pass each field at the top level of the call. Scalar fields (`density`, `align_to_normal`, `random_yaw`) are scalars; range fields (`cull_distance`, `random_scale`, `z_offset`, `ground_slope_angle`) are `{min, max}` objects.

## Action reference

### Type CRUD (2)

| Action | Key Params | Purpose |
|---|---|---|
| `create_foliage_type` | `static_mesh`, `save_path`, + any curated fields | Create `UFoliageType_InstancedStaticMesh` from a mesh. Auto-saves. Returns the path to pass into scatter actions. |
| `set_foliage_type_params` | `foliage_type`, + any curated fields | Update curated fields at the top level: `density`, `cull_distance {min,max}`, `random_scale {min,max}`, `align_to_normal`, `random_yaw`, `z_offset {min,max}`, `ground_slope_angle {min,max}`. Auto-saves dirty asset. |

### Query (3)

| Action | Key Params | Purpose |
|---|---|---|
| `list_foliage_types` | `path_filter?`, `limit?` | Enumerate all UFoliageType assets via AssetRegistry. |
| `get_instance_count` | `foliage_type?` | Aggregate across loaded IFAs. Returns `per_type_counts` when unfiltered. Warns if World Partition cells are unloaded. |
| `get_foliage_in_radius` | `center`, `radius`, `foliage_type?`, `limit?` | Enumerate instances within a sphere with their transforms + `index`, `ifa`. Caps at 5000 per call; sets `truncated:true` when over. |
| `set_foliage_instance_transform` | `foliage_type`, `index`+`ifa?` OR `location_near`+`tolerance?` (50), `location?`, `rotation?`, `scale?` (num or xyz), `relative?` | Move/rotate/scale ONE instance (editor Select tool). `ifa` needed when several IFAs hold the type. `location` = final pivot (no re-trace; `resnap_instances` to ground). Indices shift after removals — re-query. Returns `old`/`new` |

### Edit (6)

All three scatters: `foliage_type` OR `foliage_types` (`[{foliage_type, weight}]` or `[path,...]`, ≤32; weighted pick per sample, each type keeps its own slope/align/scale/z_offset = editor multi-mesh paint) + `surface_filter` (`any` default \| `landscape` \| `static_mesh`). Traces never hit existing foliage or volumes (no trees on trees). Result adds `per_type[{foliage_type,weight,placed}]`, `place_failed`. Instances attach to the hit component (BaseComponent) → move with it.

| Action | Key Params | Purpose |
|---|---|---|
| `scatter_foliage` | `foliage_type`\|`foliage_types`, `surface_filter?`, `center`, `radius`, `count`, `min_spacing?`, `seed?`, `align_to_normal?`, `trace_height?`, `dry_run?` | Poisson-disk scatter inside a sphere. Floor-traces each sample (`FoliageTrace`, filtered); honors the type's `GroundSlopeAngle` gate. |
| `scatter_foliage_rect` | `foliage_type`\|`foliage_types`, `surface_filter?`, `min`, `max`, `count`, `min_spacing?`, `seed?`, `align_to_normal?`, `dry_run?` | Same as above but in an XY rectangle. `min.z` / `max.z` define the downward trace range. |
| `scatter_foliage_on_layer` | `foliage_type`\|`foliage_types`, `surface_filter?`, `landscape`, `layer_name`, `density?`, `threshold?`, `min_spacing?`, `count?`, `seed?`, `align_to_normal?`, `edit_layer_name?`, `dry_run?` | Poisson-disk scatter across a landscape gated by weight-layer painting. Weight (0..1) × `density` must exceed `threshold`; probabilistic acceptance uses the same effective value. Bulk-queries the weight map up front via `GetWeightDataFast`. |
| `add_foliage_instances` | `foliage_type`, `instances[]` | Explicit `{location, rotation?, scale?}` transform list. Rejects NaN/non-finite. Cap 10 000 per call. |
| `resnap_instances` | region: `center`+`radius` OR `min`/`max` (XY) (omit = all loaded), `foliage_type?`, `mode?` (`auto`\|`landscape`\|`retrace`), `trace_up?` (5000, depth below), `trace_above?` (200; = trace_up when `surface_filter=landscape`), `remove_unsupported?`, `surface_filter?` | Re-seat floating/buried instances after terrain edits. Flushes landscape collision first. `landscape` = snap landscape-based instances (all types; can't combine with `foliage_type`; no landscape below -> removed); rect/all via engine `SnapFoliageInstances`, circle = per-instance landscape-only trace (only inside circle). `retrace` = per-instance trace from ground+`trace_above` down (re-base, re-align, keeps z offset); short default avoids snapping onto bridges/roofs above — raise `trace_above` if terrain rose above instances. `auto` = both. Returns `moved`, `removed`, `landscape{}`, `retrace{}`. |
| `remove_foliage_in_radius` | `center`, `radius`, `foliage_type?` | Bulk delete. Cleanup path (no session tags). Returns `per_type_removed`, `warnings[]`. World Partition: only LOADED foliage actors are touched. Unloaded IFAs overlapping the sphere → `unloaded_foliage_actors:[{guid,label,name}]` + warning; load them via `unreal.WorldPartitionBlueprintLibrary.load_actors([unreal.GuidLibrary.parse_string_to_guid(g)[0] for g in guids])`, re-run. `landscape.load_landscape_region` does NOT load IFAs. |

## Gotchas

- **Instances aren't tagged.** `AInstancedFoliageActor` stores `FFoliageInstance` structs, not actors — no `AActor::Tags` channel. Use `remove_foliage_in_radius` for cleanup. Optional `session_id` accepted but ignored in v1.
- **PIE blocks edits.** Every edit refuses if `GEditor->PlayWorld != nullptr`. Exit PIE first.
- **World Partition:** instances live in per-cell `AInstancedFoliageActor`s. Queries cover loaded cells only. `get_instance_count` surfaces `warnings: ["N WP cells unloaded..."]`.
- **UFoliageType vs UStaticMesh:** mesh path where foliage type expected → clean error + `create_foliage_type` call.
- **Dry-run writes nothing.** `bounds`/`placed`/`rejected` reflect would-happen. Same seed reproduces real call.
- **Slope gate is on the type.** Set `ground_slope_angle` on foliage type, not per-scatter. Scatter reads type's min/max.
- **Foliage floats after re-sculpting** — UE 5.8 default `FoliageLandscapeSnappingMode = DontSnap`; Shovel sculpt never snaps. Fix: `resnap_instances` (or `remove_foliage_in_radius` + rescatter).
- **Uniform scale only in v1.** `random_scale {min,max}` sets `UFoliageType::ScaleX`, mirrors into ScaleY/Z. Per-axis non-uniform: use editor's Foliage panel.

## Procedural grass via landscape (vs instanced foliage)

Two ways to vegetate a **classic** landscape — pick by asset:
- **Landscape grass** (material-driven): small dense clutter (grass, ferns, pebbles). No collision; spawns only near the camera. Cheapest for wall-to-wall ground cover.
- **This foliage tool** (`foliage_query`): trees / large assets that need collision and must be visible at distance.

Landscape-grass pipeline: `landscape.create_grass_type` + `landscape.add_grass_variety` (the asset) → wire a `LandscapeGrassOutput` node into the landscape material referencing that grass type (via `material_query.build_material_graph`; see [unreal-landscape](../unreal-landscape/SKILL.md) → Material recipes) → tune per-layer density on the node. Grass won't render without the material node.

**Foliage-remover:** to keep grass/rocks off a path, paint a **non-weight-blended** layer info (`landscape.create_layer_info({ layer_name, save_path, blend_method:"none" })` — pass `"none"` explicitly, the project default may be weight-blended; fix an existing one with `landscape.set_layer_info({ layer_info, blend_method:"none" })`) and exclude that area — same idea as this tool's `remove_foliage_in_radius` but material-side.

## Megascans plants + wind (UE 5.8)

Megascans/Fab plant packs ship `MI_<plant>` instances of a foliage master that reads global wind from MPC `QMPC_GlobalFoliageActor` (normally driven at runtime by `BP_GlobalFoliageActor`). In 5.8.3 that BP is broken (no wind / errors) → set the MPC defaults instead:
1. `material.set_mpc_parameter({ asset_path: "<pack>/QMPC_GlobalFoliageActor", name: "<WindParam>", value: 1.0 })` — list names first with `material.get_material_parameters` on a plant MI or inspect the MPC asset; vectors take `[r,g,b,a]`.
2. Create foliage types from the plant `SM_*` (keep the pack's MIs), scatter with `foliage_types` weights for variety (e.g. 3 grass variants 60/30/10).
3. Cull: small plants `cull_distance {10000,15000}`; trees none/large. Enable Nanite on plant meshes only if the pack supports it (masked foliage).
