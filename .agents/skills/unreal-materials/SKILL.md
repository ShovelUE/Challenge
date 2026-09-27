---
name: unreal-materials
description: Use when creating, editing, or inspecting Unreal Engine materials via Shovel MCP. Covers PBR setup, graph building, material instances, templates, HLSL nodes, validation, and previews. Triggers on material, shader, PBR, texture, material instance, material graph.
---

# Unreal Material Workflows

**66 actions** via `material_query()`. Discover: `shovel_discover({ namespace: "material" })`.

**Visual/data verification (v0.16, `editor` namespace):** `editor_query("inspect_material_pbr", {asset_path})` = structured PBR-input dump (no render); `editor_query("inspect_texture_channels", {asset_path})` = per-channel stats; `editor_query("capture_material_grid", {...})` renders a sphere-preview grid PNG; `editor_query("capture_scene_preview", {asset_type:"material", asset_path, uv_tiling?})` = single preview. Use to verify edits per the screenshot rule.

## Key Parameters

- `asset_path` -- material asset path (NOT `asset`)

**Creation destinations** (`create_material`, `create_material_instance`, `create_material_function`,
`create_function_instance`, `create_pbr_material_from_disk`): the path is validated up front.
Malformed input (`//Game/...`) returns an action error instead of asserting inside `CreatePackage`.
Object-path form `/Game/Foo/M_Bar.M_Bar` is accepted and normalised — only when the name after the
`.` matches the asset name; `/Game/Foo/M_Bar.Something` is still rejected. Creation also FullyLoads
the package, so a `.uasset` on disk but missing from the Asset Registry is merged, not clobbered.

## Action Reference

### Read (21)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `get_all_expressions` | `asset_path` | List all expression nodes |
| `get_expression_details` | `asset_path`, `expression_name` | Node properties and pins |
| `get_expression_connections` | `asset_path`, `expression_name` | Input/output connections |
| `get_full_connection_graph` | `asset_path` | Complete topology |
| `get_material_parameters` | `asset_path` | All scalar/vector/texture params |
| `get_material_properties` | `asset_path` | Settings: blend_mode, shading_model, domain, two_sided, usage. Works on UMaterial + UMaterialInstance |
| `get_compilation_stats` | `asset_path` | VS/PS instruction counts, samplers, compile status |
| `get_layer_info` | `asset_path` | Layer/blend stack |
| `list_expression_classes` | `filter`?, `category`? | Available classes (cached) |
| `get_expression_pin_info` | `class_name` | Pin names/types without instance |
| `list_material_instances` | `parent_path`, `recursive`? | All instances (recursive walks chains) |
| `get_function_info` | `asset_path` | Function inputs, outputs, expressions |
| `export_material_graph` / `export_function_graph` | `asset_path`, `include_properties`?, `include_positions`? | Serialize to JSON. `include_properties: false` reduces ~70% |
| `get_function_instance_info` | `asset_path` | MFI parent chain, 11 override types |
| `get_thumbnail` | `asset_path`, `save_to_file`? | Use `save_to_file: true` (base64 wastes context) |
| `validate_material` | `asset_path`, `fix_issues`? | Broken connections, unused nodes |
| `render_preview` | `asset_path`, `uv_tiling`?, `preview_mesh`? | Compile + preview (tiling check at 3x/5x) |
| `get_texture_properties` | `asset_path` | sRGB, dims, compression, recommended_sampler_type |
| `check_tiling_quality` | `asset_path` | Detect tiling issues, missing anti-tiling/macro variation |
| `preview_texture` | `asset_path`, `resolution`?, `output_path`? | Texture preview + full metadata |

### Instance (6)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `get_instance_parameters` | `asset_path` | All overrides: scalar, vector, texture, static switch |
| `set_instance_parameters` | `asset_path`, `parameters` array of `{name, type, value}` | Batch-set, single recompile |
| `set_instance_parent` | `asset_path`, `new_parent` | Reparent a single MIC (reports lost/kept params) |
| `reparent_instances` | `search_path`, `current_parent_contains`, `new_parent`, `param_remap`, `recursive`?, `drop_engine_textures`?, `dry_run`?, `save`? | **Bulk** reparent MICs under `search_path` whose parent path contains substring. Captures textures under old names → reparents → rebinds under remapped names. Drops `/Engine/*` defaults. Interchange→custom-master migration in one call. |
| `clear_instance_parameter` | `asset_path`, `parameter_name`, `parameter_type`? | Remove override (`"all"` clears everything) |
| `save_material` | `asset_path`, `only_if_dirty`? | Save to disk |

> **All actions accept `debug: true`/`"verbose"` — see [unreal-debugging](../unreal-debugging/SKILL.md).** `reparent_instances` debug surfaces `_debug.per_mic` (per-asset rebind log) + counters: `reparented`, `already_ok`, `textures_rebound`, `textures_dropped_engine`, `textures_lost_no_match`.

#### Wohnhaus reparent example (Interchange import → custom master)

```
material_query({ action: "reparent_instances", params: {
    search_path: "/Game/Assets/Meshes/Wohnsitz/Arbeitszimmer",
    current_parent_contains: "PBRSurfaceMaterial_MR",
    new_parent: "/Game/Materials/M_MG_BuildingPBR",
    param_remap: {
        BaseColorMap: "BaseColor",
        NormalMap: "Normal",
        AmbientOcclusionMap: "AO",
        RoughnessMap: "Roughness"
    },
    drop_engine_textures: true,
    save: true
}})
```

### Function (9)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `create_material_function` | `asset_path`, `type`?, `description`?, `expose_to_library`? | Create function/layer/layer_blend |
| `build_function_graph` | `asset_path`, `graph_spec`, `clear_existing`?, `create_if_missing`?, `type`?, `description`? | Build with typed I/O (same spec as build_material_graph). `create_if_missing:true` creates the function first (`type`/`description` used only then); result `created` |
| `set_function_metadata` | `asset_path`, `description`?, `expose_to_library`?, `library_categories`? | Update metadata |
| `delete_function_expression` | `asset_path`, `expression_name` | Remove expression(s), comma-separated |
| `update_material_function` | `asset_path` | Recompile + cascade to referencing materials |
| `create_function_instance` | `asset_path`, `parent`, overrides? | Create MFI with param overrides |
| `set_function_instance_parameter` | `asset_path`, `parameter_name`, value | Set MFI override |
| `layout_function_expressions` | `asset_path` | Auto-arrange function graph |
| `rename_function_parameter_group` | `asset_path`, `old_group`, `new_group` | Rename param group |

### Write (24)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `auto_layout` | `asset_path` | Topological-sort layout (UMaterial + UMaterialFunction) |
| `create_material` | `asset_path`, `blend_mode`?, `shading_model`?, `two_sided`? | Create empty material |
| `create_particle_material` | `asset_path`, `texture`, `blend_mode`?, `unlit`?, `two_sided`? | Minimal VFX material from one texture: RGB→Emissive, A→Opacity. Default Additive+Unlit. For Niagara renderers (see `asset.generate_vfx_texture`) |
| `build_material_graph` | `asset_path`, `graph_spec`, `clear_existing`?, `create_if_missing`?, `blend_mode`?, `shading_model`?, `material_domain`?, `two_sided`? | Build from JSON spec (fastest). Material must exist unless `create_if_missing:true` (then created with the given blend/shading/domain/two_sided; result `created`). Doesn't save — save after |
| `create_custom_hlsl_node` | `asset_path`, `code`, `inputs`?, `additional_outputs`? | Add Custom HLSL |
| `update_custom_hlsl_node` | `asset_path`, `expression_name`, `code`?, `inputs`?, `additional_outputs`? | Edit HLSL without rebuild |
| `replace_expression` | `asset_path`, `expression_name`, `new_class`, `preserve_connections`? | Swap node in-place |
| `rename_expression` | `asset_path`, `expression_name`, `new_desc` | Set label (Desc) |
| `duplicate_expression` | `asset_path`, `expression_name`, `offset_x`?, `offset_y`? | Duplicate (no connections) |
| `move_expression` | `asset_path`, `expression_name`/`expressions`, `pos_x`, `pos_y`, `relative`? | Reposition (batch OK) |
| `set_material_property` | `asset_path`, `blend_mode`?, `shading_model`?, `two_sided`?, `enable_tessellation`?, `displacement_magnitude`?, `displacement_center`? | Short or prefixed enums. Nanite tessellation/displacement (for landscape Nanite displacement): `enable_tessellation` is the master switch; drive the graph's `Displacement` output from a height map. |
| `set_expression_property` | `asset_path`, `expression_name`, `property_name`, `value` | Property on expression |
| `connect_expressions` | `asset_path`, `from_expression`, `to_expression`/`to_property` | Wire nodes or to output |
| `disconnect_expression` | `asset_path`, `expression_name`, `input_name`?, `target_expression`?, `output_index`? | Remove connections |
| `delete_expression` | `asset_path`, `expression_name` | Delete node |
| `delete_expressions` | `asset_path`, `expression_names[]` | Batch delete nodes |
| `clear_graph` | `asset_path`, `preserve_parameters`? | Remove all expressions (optionally keep params) |
| `create_material_instance` | `asset_path`, `parent_material` | Create MIC |
| `set_instance_parameter` | `asset_path`, `parameter_name`, `scalar_value`/`vector_value`/`texture_value`/`switch_value` | Set instance param; refreshes render proxies (placed meshes update live) |
| `duplicate_material` | `source_path`, `dest_path` | Duplicate |
| `recompile_material` | `asset_path` | Force recompile |
| `import_material_graph` | `asset_path`, `graph_json`, `mode`? | Import from JSON |
| `begin_transaction` / `end_transaction` | `transaction_name`? | Undo group |

### Batch (4)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `batch_set_material_property` | `asset_paths`, `properties` | Same props to multiple materials |
| `batch_recompile` | `asset_paths` | Recompile multiple, returns instruction counts |
| `import_texture` | `source_file`, `dest_path`, `compression`?, `srgb`?, `max_size`? | Import from disk |
| `preview_textures` | `asset_paths[]`, `per_texture_size`?, `output_path`? | Contact sheet of multiple textures |

### Compound (1)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `create_pbr_material_from_disk` | `material_path`, `texture_folder`, `maps`, `blend_mode`?, `shading_model`?, `material_domain`?, `two_sided`?, `max_texture_size`?, `opacity_from_alpha`? | Import PBR textures + create material + build graph + compile. Maps keys: basecolor, normal, roughness, metallic, ao, height, emissive, opacity |

## PBR Workflow

**CRITICAL:** `build_material_graph` requires a `graph_spec` wrapper. Spec goes INSIDE `graph_spec`.

```
// Create + build graph in one call (or create_material first, then build without create_if_missing)
material_query({ action: "build_material_graph", params: {
  asset_path: "/Game/Materials/M_Rock", clear_existing: true,
  create_if_missing: true, shading_model: "DefaultLit",
  graph_spec: {
    nodes: [
      { id: "TexBC", class: "TextureSample", props: { Texture: "/Game/Textures/T_Rock_D" }, pos: [-400, 0] },
      { id: "TexN", class: "TextureSample", props: { Texture: "/Game/Textures/T_Rock_N", SamplerType: "Normal" }, pos: [-400, 200] },
      { id: "TexORM", class: "TextureSample", props: { Texture: "/Game/Textures/T_Rock_ORM" }, pos: [-400, 400] }
    ],
    outputs: [
      { from: "TexBC", from_pin: "RGB", to_property: "BaseColor" },
      { from: "TexN", from_pin: "RGB", to_property: "Normal" },
      { from: "TexORM", from_pin: "G", to_property: "Roughness" },
      { from: "TexORM", from_pin: "B", to_property: "Metallic" }
    ]
  }
}})
```

**graph_spec fields:**
- `nodes[]` -- `{ id, class, props?, pos? }`
- `custom_hlsl_nodes[]` -- `{ id, code, description?, output_type?, inputs?, additional_outputs?, pos? }`
- `connections[]` -- `{ from, to, from_pin?, to_pin? }` (inter-node)
- `outputs[]` -- `{ from, from_pin?, to_property }` (to material output)
- `from_pin` on unnamed outputs (`Constant3Vector`, `Constant2Vector`): `RGB`/`RGBA`/`RG`/`XYZ`/`Output`/omit → output 0; `R`/`G`/`B`/`A` (or `X`/`Y`/`Z`/`W`) → channel. Same in `connect_expressions`. Exports write `R`/`G`/`B` for masked unnamed outputs so round-trips keep channels

`clear_existing: true` clears expressions but preserves material properties. Blend mode warnings are informational (connection made but inactive until mode matches).

### One-Shot PBR from Disk
```
material_query({ action: "create_pbr_material_from_disk", params: {
  material_path: "/Game/Materials/SIGIL/M_BloodConcrete",
  texture_folder: "/Game/Textures/SIGIL/BloodConcrete",
  maps: { basecolor: "D:/output/basecolor.png", normal: "D:/output/normal.png", roughness: "D:/output/roughness.png" },
  max_texture_size: 2048
}})
```

For decals: add `blend_mode: "Translucent"`, `material_domain: "DeferredDecal"`, `opacity_from_alpha: true`.

## Editing Existing Materials

Inspect first: `get_all_expressions` + `get_full_connection_graph`. Wrap in `begin_transaction`/`end_transaction` for undo. Use `export_material_graph` to snapshot before destructive changes (`include_properties: false` reduces ~70%).

## Tiling Quality Checklist

Before finalizing any material that uses tiling textures, verify ALL of these:

1. **Macro variation applied?** Add world-space noise overlay on BaseColor (strength 0.1-0.3) and Roughness (multiply by 0.8-1.2 range). Use FluidNinja `T_LowResBlurredNoise_sRGB` at UV scale WorldPosition * 0.0003-0.001.
2. **UVs broken with noise offset or world-position blend?** Base UVs must not feed directly into TextureSample without transformation.
3. **Previewed at 3x tiling?** Use `render_preview` to check appearance at high repetition count. Tiling should not be obvious at 3x3.
4. **`MF_AntiTile_IqOffset` used for organic/terrain textures?** Apply Iq's 2-sample offset technique (cheapest proper anti-tiling, ~15 instructions; hex tiling for large surfaces).
5. **FluidNinja noise textures used for macro variation?** Recommended: `/Game/FluidNinjaLive/Textures/T_LowResBlurredNoise_sRGB` (color), `/Game/FluidNinjaLive/Textures/T_MultilevelNoise1` (roughness).

## Rules

- **Landscape / RVT nodes build directly.** `build_material_graph` resolves any `UMaterialExpression` subclass by reflection (no whitelist) — `LandscapeLayerBlend`, `LandscapeLayerCoords`, `LandscapeGrassOutput`, `RuntimeVirtualTextureSample`/`…Output` all work. Use for auto-material/slope blend, `MF_VT_Blend`, and grass output (see [unreal-landscape](../unreal-landscape/SKILL.md)).
- Graph editing only works on base Materials, not MICs
- Always `validate_material` after graph changes
- `build_material_graph` is fastest for complex graphs (single JSON)
- Use `render_preview` or `get_thumbnail` with `save_to_file: true` (no base64)
- `get_compilation_stats` catches runaway instruction counts after changes
