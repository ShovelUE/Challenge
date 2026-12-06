---
name: unreal-materials
description: Use when creating, editing, or inspecting Unreal Engine materials via Shovel MCP. Covers PBR setup, graph building, material instances, templates, HLSL nodes, validation, and previews. Triggers on material, shader, PBR, texture, material instance, material graph.
---

# Unreal Material Workflows

**68 actions** via `material_query()`. Discover: `shovel_discover({ namespace: "material" })`.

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
| `get_all_expressions` | `asset_path`, `expression_names`?, `measure`? | List all expression nodes (`expression_names` string/array limits output; missing → `unknown_expression_names[]`). `measure` (bool or string): `auto` (default; only if asset already open in material editor) / `true` (opens it) / `false`. Measured → per expression `size` [w,h] + `pin_offsets[]` `{name, direction, offset}` (wire attach point rel. to node), `size_source:"measured"`, `unmeasured[]` = not in editor copy (added since open / inside composite). Comment boxes measured too. Else `size_source:"none"`, no sizes |
| `get_expression_details` | `asset_path`, `expression_name` | Node properties and pins |
| `get_expression_connections` | `asset_path`, `expression_name` | Input/output connections |
| `get_full_connection_graph` | `asset_path` | Complete topology |
| `get_material_parameters` | `asset_path` | All scalar/vector/texture params |
| `get_material_properties` | `asset_path` | Settings: blend_mode (UMaterial: AUTHORED, e.g. `BLEND_Masked` even if engine treats it as opaque; MI: effective/override), shading_model (AUTHORED, e.g. `MSM_FromMaterialExpression`), `resolved_shading_models[]` (what renderer compiles; `shading_models` same list), domain, two_sided, usage. Works on UMaterial + UMaterialInstance |
| `get_compilation_stats` | `asset_path` | VS/PS instruction counts, samplers, compile status |
| `get_layer_info` | `asset_path` | Layer/blend stack |
| `list_expression_classes` | `filter`?, `category`? | Available classes (cached) |
| `get_expression_pin_info` | `class_name` | Pin names/types without instance |
| `list_material_instances` | `parent_path`, `recursive`? | All instances (recursive walks chains) |
| `get_function_info` | `asset_path` | Function inputs, outputs, expressions |
| `export_material_graph` / `export_function_graph` | `asset_path`, `include_properties`?, `include_positions`? | Serialize to JSON. `include_properties: false` reduces ~70% |
| `get_function_instance_info` | `asset_path` | MFI parent chain, 11 override types |
| `get_thumbnail` | `asset_path`, `save_to_file`? | Use `save_to_file: true` (base64 wastes context) |
| `validate_material` | `asset_path`, `fix_issues`? | Broken connections, unused nodes, SubsurfaceColor wired with no subsurface-type model in the resolved set |
| `render_preview` | `asset_path`, `uv_tiling`?, `preview_mesh`? | Compile + preview (tiling check at 3x/5x). `preview_mesh`: `sphere` (default)\|`cube`\|`cylinder`\|`plane` or any StaticMesh path (e.g. `/Engine/EngineMeshes/SM_MatPreviewMesh_01` = editor preview mesh, `/Engine/EditorMeshes/ColorCalibrator/SM_ColorCalibrator`); unknown → error. `/Engine/BasicShapes/*` are not Nanite → no displacement/tessellation shown: preview displacement on a Nanite mesh |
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

### Write (26)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `auto_layout` | `asset_path`, `formatter`?, `measure`? | Column layout (UMaterial + UMaterialFunction). `measure` `auto`/`true`/`false`: measured = columns sized to widest real node, rows by real height (`true` opens editor). Open editor's working copy synced (`editor_nodes_synced`). `size_source` in result |
| `create_material` | `asset_path`, `blend_mode`?, `shading_model`?, `two_sided`? | Create empty material |
| `create_particle_material` | `asset_path`, `texture`, `blend_mode`?, `unlit`?, `two_sided`? | Minimal VFX material from one texture: RGB→Emissive, A→Opacity. Default Additive+Unlit. For Niagara renderers (see `asset.generate_vfx_texture`) |
| `build_material_graph` | `asset_path`, `graph_spec`, `clear_existing`?, `create_if_missing`?, `blend_mode`?, `shading_model`?, `material_domain`?, `two_sided`? | Build from JSON spec (fastest). Material must exist unless `create_if_missing:true` (then created with the given blend/shading/domain/two_sided; result `created`). Doesn't save — save after |
| `create_custom_hlsl_node` | `asset_path`, `code`, `inputs`?, `additional_outputs`? | Add Custom HLSL |
| `update_custom_hlsl_node` | `asset_path`, `expression_name`, `code`?, `inputs`?, `additional_outputs`? | Edit HLSL without rebuild |
| `replace_expression` | `asset_path`, `expression_name`, `new_class`, `preserve_connections`? | Swap node in-place (values NOT copied — use `convert_to_parameter` for constant↔param) |
| `convert_to_parameter` | `asset_path`, `expression_name`\|`expression_names[]`, `parameter_name`? ("Param", auto `_1`… unique), `group`?, `sort_priority`?, `reverse`? | Editor "Convert to Parameter": Constant→Scalar, Constant2/3/4Vector→Vector, TextureSample→TextureSampleParameter2D (Cube/2DArray/Volume by texture), TextureObject→TextureObjectParameter, ComponentMask→StaticComponentMaskParameter. Keeps value/texture/sampler + links. `reverse:true` = param→constant (exact classes only: Scalar/Vector/TextureSampleParameter2D|Cube|2DArray|CubeArray|Volume/TextureObjectParameter/StaticComponentMaskParameter; SubUV→ParticleSubUV; ChannelMask/CurveAtlasRow etc refused). Doesn't save. Returns `converted[{old_name,new_name,new_class,parameter_name,reconnected,failed_reconnections}]` |
| `set_mpc_parameter` | `asset_path` (MaterialParameterCollection), `name`, `value` (number or `[r,g,b,a]`/`{r,g,b,a}`), `type`? (auto/scalar/vector), `create_if_missing`?, `save`? (true) | Set an MPC default (global wind, time-of-day tint…). Errors list existing names; base-collection params refused. Returns `old_value`, `created` |
| `rename_expression` | `asset_path`, `expression_name`, `new_desc` | Set label (Desc) |
| `duplicate_expression` | `asset_path`, `expression_name`, `offset_x`?, `offset_y`? | Duplicate (no connections) |
| `move_expression` | `asset_path`, `expression_name`/`expressions`, `pos_x`, `pos_y`, `relative`? | Reposition (batch OK) |
| `set_material_property` | `asset_path`, `blend_mode`?, `shading_model`?, `two_sided`?, `enable_tessellation`?, `displacement_magnitude`?, `displacement_center`? | Short or prefixed enums. `*_NUM`/`*_MAX` sentinels rejected; `shading_model:"FromMaterialExpression"` is accepted and survives `build_material_graph clear_existing` / `clear_graph`. Nanite tessellation/displacement (for landscape Nanite displacement): `enable_tessellation` is the master switch; drive the graph's `Displacement` output from a height map. |
| `set_expression_property` | `asset_path`, `expression_name`, `property_name`, `value` | Property on expression |
| `connect_expressions` | `asset_path`, `from_expression`, `to_expression`/`to_property` | Wire nodes or to output. Output connects (here + all graph builders) clear the input's `UseConstant`, so the wire compiles instead of the constant |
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
| `create_pbr_material_from_disk` | `material_path`, `texture_folder`, `maps`, `blend_mode`?, `shading_model`?, `material_domain`?, `two_sided`?, `max_texture_size`?, `opacity_from_alpha`? | Import PBR textures + create material + build graph + compile. Maps keys: basecolor, normal, roughness, metallic, ao, height, emissive, opacity, `packed` (alias `orm`/`mask`: path or `{path, channel_order}`). `channel_order`? ("ORM") letters O/A=AO, R=Rough, M=Metal, H=height, X=unused → one linear mask sampler wired per channel; returns `packed_channels`. Can't combine with separate rough/metal/ao |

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
- `connections[]` -- `{ from, to, from_pin?, to_pin? }` (inter-node), or shorthand string `"A.pin -> B.pin"` / `"Mul -> EmissiveColor"` (right side not a node id = material output)
- `outputs[]` -- `{ from, from_pin?, to_property }` (to material output)
- `material_properties` -- `{blend_mode, shading_model, two_sided, opacity_mask_clip_value, ...}` = `set_material_property` keys, applied after the graph (`material_properties_applied`)
- `MaterialFunctionCall` node: set `props.MaterialFunction`; its inputs/outputs are built from the function, then wire by the function's own pin names (`TextureObject`, `XYZ Texture` — NOT the `Tex` alias texture samples use)
- Enum props: full (`SAMPLERTYPE_Normal`) or short (`Normal`) name; unknown value → `errors[]` warning, prop left unchanged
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

Packed mask: `maps: { basecolor, normal, packed: "D:/tex/rock_MRA.png" }, channel_order: "MRA"` — **check the pack's order** (Megascans/Epic = ORM; many tutorials/Substance = MRA/MRAO). Wrong order = AO in roughness → flat/shiny look.

For decals: add `blend_mode: "Translucent"`, `material_domain: "DeferredDecal"`, `opacity_from_alpha: true`.

### Master Material + Instances (reusable PBR)

One parameterized master → many MIs (no recompile per variant). Param names = what MIs set.
```
material_query({ action: "build_material_graph", params: { asset_path: "/Game/Materials/M_Master", create_if_missing: true, clear_existing: true, graph_spec: {
  nodes: [
    { id: "UV",   class: "TextureCoordinate" },
    { id: "Til",  class: "ScalarParameter", props: { ParameterName: "Tiling", DefaultValue: 1 } },
    { id: "UVx",  class: "Multiply" },
    { id: "BC",   class: "TextureSampleParameter2D", props: { ParameterName: "BaseColor", Texture: "/Engine/EngineResources/WhiteSquareTexture" } },
    { id: "Tint", class: "VectorParameter", props: { ParameterName: "Tint", DefaultValue: "(R=1,G=1,B=1,A=1)" } },
    { id: "BCx",  class: "Multiply" },
    { id: "N",    class: "TextureSampleParameter2D", props: { ParameterName: "Normal", Texture: "/Engine/EngineMaterials/DefaultNormal", SamplerType: "Normal" } },
    { id: "Flat", class: "MaterialFunctionCall", props: { MaterialFunction: "/Engine/Functions/Engine_MaterialFunctions01/Texturing/FlattenNormal" } },
    { id: "NStr", class: "ScalarParameter", props: { ParameterName: "NormalFlatness", DefaultValue: 0 } },
    { id: "M",    class: "TextureSampleParameter2D", props: { ParameterName: "Mask", Texture: "/Engine/EngineResources/Gray", SamplerType: "Masks" } },
    { id: "Met",  class: "StaticSwitchParameter", props: { ParameterName: "IsMetallic", DefaultValue: false } },
    { id: "Zero", class: "Constant", props: { R: 0 } }
  ],
  connections: [ "UV -> UVx.A", "Til -> UVx.B", "UVx -> BC.UVs", "UVx -> N.UVs", "UVx -> M.UVs",
    "BC.RGB -> BCx.A", "Tint.RGB -> BCx.B", "N.RGB -> Flat.Normal", "NStr -> Flat.Flatness",
    "M.B -> Met.True", "Zero -> Met.False" ],
  outputs: [ { from: "BCx", to_property: "BaseColor" }, { from: "Flat", to_property: "Normal" },
    { from: "M", from_pin: "G", to_property: "Roughness" }, { from: "Met", to_property: "Metallic" },
    { from: "M", from_pin: "R", to_property: "AmbientOcclusion" } ] } } })
```
Then per variant: `create_material_instance` → `set_instance_parameters` (textures, `Tint`, `Tiling`, `IsMetallic`). Rules:
- Neutral defaults (white BaseColor, flat normal, gray mask, Tint 1, Tiling 1) → an MI with nothing set still looks sane.
- Mask channel order here = ORM; for MRA packs rewire (M.R → Metal, M.B → AO) or use separate params.
- Meshes with unique (non-tileable) UVs keep `Tiling = 1`; only tiling textures on tiling UVs go >1.
- Already have constants/textures? `convert_to_parameter` instead of rebuilding.
- `get_material_parameters` on the master lists what MIs can override.

## Editing Existing Materials

Inspect first: `get_all_expressions` + `get_full_connection_graph`. Wrap in `begin_transaction`/`end_transaction` for undo. Use `export_material_graph` to snapshot before destructive changes (`include_properties: false` reduces ~70%).

## Tiling Quality Checklist

Before finalizing any material that uses tiling textures, verify ALL of these:

1. **Macro variation applied?** Add world-space noise overlay on BaseColor (strength 0.1-0.3) and Roughness (multiply by 0.8-1.2 range). Use a low-frequency noise texture (project asset, or the `Noise` expression / `/Engine/EngineMaterials/` noise) at UV scale WorldPosition * 0.0003-0.001.
2. **UVs broken with noise offset or world-position blend?** Base UVs must not feed directly into TextureSample without transformation.
3. **Previewed at 3x tiling?** Use `render_preview` to check appearance at high repetition count. Tiling should not be obvious at 3x3.
4. **`MF_AntiTile_IqOffset` used for organic/terrain textures?** Apply Iq's 2-sample offset technique (cheapest proper anti-tiling, ~15 instructions; hex tiling for large surfaces).
5. **Macro noise texture is low-frequency + blurred?** Find candidates with `project_query("search", { query:"Noise" })`; sharp/high-freq noise just adds a second visible tile. One soft noise for color, a multi-octave one for roughness.

## Rules

- **Landscape / RVT nodes build directly.** `build_material_graph` resolves any `UMaterialExpression` subclass by reflection (no whitelist) — `LandscapeLayerBlend`, `LandscapeLayerCoords`, `LandscapeGrassOutput`, `RuntimeVirtualTextureSample`/`…Output` all work. Use for auto-material/slope blend, `MF_VT_Blend`, and grass output (see [unreal-landscape](../unreal-landscape/SKILL.md)).
- Graph editing only works on base Materials, not MICs
- Always `validate_material` after graph changes
- `build_material_graph` is fastest for complex graphs (single JSON)
- Use `render_preview` or `get_thumbnail` with `save_to_file: true` (no base64)
- `get_compilation_stats` catches runaway instruction counts after changes
