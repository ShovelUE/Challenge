---
name: unreal-foliage
description: Use when scattering instanced foliage (grass, trees, rocks, ferns), creating UFoliageType assets from static meshes, configuring foliage density / cull / align / slope params, scattering weighted by a landscape layer, removing foliage by radius, or deciding between instanced foliage and material-driven landscape grass. Triggers on foliage, instanced foliage, scatter, scatter on layer, weight-layer scatter, grass, tree placement, UFoliageType, AInstancedFoliageActor, vegetation, ground cover, spread, density, cull distance, align to normal, random yaw, slope angle, z offset, foliage type, procedural grass, landscape grass, LandscapeGrassOutput, foliage remover layer.
---

# Unreal Foliage Workflows

**10 actions** via `foliage_query({ action, params })`. Editor-only; PIE-blocked. Edit actions undoable (single `FScopedTransaction` per call).

Foliage paths = **UFoliageType** asset (`/Game/Foliage/FT_Oak.FT_Oak`), NOT underlying static mesh. Passing a `UStaticMesh` to scatter/add → error pointing at `create_foliage_type`.

## Discovery

```
shovel_discover({ namespace: "foliage" })
```

## Typical workflow: trees on a flat rect

1. Find a static mesh: `project.search_assets({ query: "SM_Oak", limit: 5 })`.
2. Create the foliage type (optionally seed curated fields in the same call): `foliage.create_foliage_type({ static_mesh: "/Game/Meshes/SM_Oak.SM_Oak", save_path: "/Game/Foliage/FT_Oak", align_to_normal: true, random_yaw: true, random_scale: { min: 0.8, max: 1.2 } })`. Returns the foliage_type path.
3. Tune more later: `foliage.set_foliage_type_params({ foliage_type: "/Game/Foliage/FT_Oak.FT_Oak", ground_slope_angle: { min: 0, max: 30 }, cull_distance: { min: 1000, max: 5000 } })`.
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
| `get_foliage_in_radius` | `center`, `radius`, `foliage_type?`, `limit?` | Enumerate instances within a sphere with their transforms. Caps at 5000 per call; sets `truncated:true` when over. |

### Edit (5)

| Action | Key Params | Purpose |
|---|---|---|
| `scatter_foliage` | `foliage_type`, `center`, `radius`, `count`, `min_spacing?`, `seed?`, `align_to_normal?`, `trace_height?`, `dry_run?` | Poisson-disk scatter inside a sphere. Floor-traces each sample against `ECC_WorldStatic`; honors the type's `GroundSlopeAngle` gate. |
| `scatter_foliage_rect` | `foliage_type`, `min`, `max`, `count`, `min_spacing?`, `seed?`, `align_to_normal?`, `dry_run?` | Same as above but in an XY rectangle. `min.z` / `max.z` define the downward trace range. |
| `scatter_foliage_on_layer` | `foliage_type`, `landscape`, `layer_name`, `density?`, `threshold?`, `min_spacing?`, `count?`, `seed?`, `align_to_normal?`, `edit_layer_name?`, `dry_run?` | Poisson-disk scatter across a landscape gated by weight-layer painting. Weight (0..1) × `density` must exceed `threshold`; probabilistic acceptance uses the same effective value. Bulk-queries the weight map up front via `GetWeightDataFast`. |
| `add_foliage_instances` | `foliage_type`, `instances[]` | Explicit `{location, rotation?, scale?}` transform list. Rejects NaN/non-finite. Cap 10 000 per call. |
| `remove_foliage_in_radius` | `center`, `radius`, `foliage_type?` | Bulk delete. Cleanup path (no session tags). Returns `per_type_removed`. |

## Gotchas

- **Instances aren't tagged.** `AInstancedFoliageActor` stores `FFoliageInstance` structs, not actors — no `AActor::Tags` channel. Use `remove_foliage_in_radius` for cleanup. Optional `session_id` accepted but ignored in v1.
- **PIE blocks edits.** Every edit refuses if `GEditor->PlayWorld != nullptr`. Exit PIE first.
- **World Partition:** instances live in per-cell `AInstancedFoliageActor`s. Queries cover loaded cells only. `get_instance_count` surfaces `warnings: ["N WP cells unloaded..."]`.
- **UFoliageType vs UStaticMesh:** mesh path where foliage type expected → clean error + `create_foliage_type` call.
- **Dry-run writes nothing.** `bounds`/`placed`/`rejected` reflect would-happen. Same seed reproduces real call.
- **Slope gate is on the type.** Set `ground_slope_angle` on foliage type, not per-scatter. Scatter reads type's min/max.
- **Uniform scale only in v1.** `random_scale {min,max}` sets `UFoliageType::ScaleX`, mirrors into ScaleY/Z. Per-axis non-uniform: use editor's Foliage panel.

## Procedural grass via landscape (vs instanced foliage)

Two ways to vegetate a **classic** landscape — pick by asset:
- **Landscape grass** (material-driven): small dense clutter (grass, ferns, pebbles). No collision; spawns only near the camera. Cheapest for wall-to-wall ground cover.
- **This foliage tool** (`foliage_query`): trees / large assets that need collision and must be visible at distance.

Landscape-grass pipeline: `landscape.create_grass_type` + `landscape.add_grass_variety` (the asset) → wire a `LandscapeGrassOutput` node into the landscape material referencing that grass type (via `material_query.build_material_graph`; see [unreal-landscape](../unreal-landscape/SKILL.md) → Material recipes) → tune per-layer density on the node. Grass won't render without the material node.

**Foliage-remover:** to keep grass/rocks off a path, paint a **non-weight-blended** layer info (`landscape.create_layer_info`, non-weight-blended) and exclude that area — same idea as this tool's `remove_foliage_in_radius` but material-side.
