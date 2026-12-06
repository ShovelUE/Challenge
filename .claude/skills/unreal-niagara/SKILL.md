---
name: unreal-niagara
description: Use when creating, editing, or inspecting Niagara particle systems via Shovel MCP. Covers systems, emitters, modules, parameters, renderers, DI, and HLSL. Triggers on Niagara, particle, VFX, emitter, particle system.
---

# Unreal Niagara VFX Workflows

**129 actions** via `niagara_query()`. Discover: `shovel_discover({ namespace: "niagara" })`.

## Search / discovery + custom HLSL (v0.18.0)

Find systems without guessing paths, then read/write CustomHlsl nodes:
- `find_niagara_references` — assets referencing a given system/emitter/module
- `find_similar_systems` — systems structurally similar to one
- `search_by_parameter` / `search_by_material` / `search_by_data_interface` — find systems by what they use
- `list_system_data_interfaces` — DIs in a system
- `query_niagara` — general predicate search
- `get_custom_hlsl_text` / `set_custom_hlsl_text` — read/write a CustomHlsl node's source via UPROPERTY reflection
- sim-stage / event-handler targeting on module-stack actions: pass `usage = particle_simulation_stage | particle_event` with `usage_id`/`stage_name`/`stage_index`/`handler_index` selectors.

## Asset Path Conventions

All asset paths follow UE content browser format (no .uasset extension):

| Location | Path Format | Example |
|----------|------------|--------|
| Project Content/ | `/Game/Path/To/Asset` | `/Game/VFX/NS_Sparks` |
| Project Plugins/ | `/PluginName/Path/To/Asset` | `/MassProjectile/VFX/NS_Example` |
| Engine Plugins | `/PluginName/Path/To/Asset` | `/Niagara/DefaultAssets/SystemAssets/NS_Default` |

## Key Parameter Names

- `asset_path` — the Niagara system asset path (NOT `system` or `asset`)
- `emitter` — emitter name (string)
- `module_node` — module GUID returned by `get_ordered_modules` (NOT module display name)

## Cross-Namespace Capabilities

- **Texture/material preview** — `material_query("render_preview", { "asset_path": "/Game/X" })` previews textures/materials before assigning to renderers.
- **Module stage from get_ordered_modules** — `usage` field per module names the stage (`"Emitter Update"`, `"Particle Spawn"`); no separate stage query needed.
- **Available parameters** — `get_available_parameters` with `usage: "particle"` lists all particle attributes including compiled emitter attributes.
- **CustomHlsl module inputs** — `set_module_input_value` auto-detects CustomHlsl modules and uses pin defaults as fallback; set inputs the same way as built-in modules.

## Action Reference

### System Management (14)
| Action | Key Params | Purpose |
|--------|-----------|---------|
| `create_system` | `asset_path` | Create system |
| `duplicate_system` | `asset_path`, `save_path` | Clone entire system asset |
| `add_emitter` | `asset_path`, `emitter` | Add emitter to system |
| `create_emitter` | `asset_path`, `name`, `sim_target`? | Add empty emitter (Minimal template) |
| `remove_emitter` | `asset_path`, `emitter` | Remove emitter |
| `duplicate_emitter` | `asset_path`, `emitter` | Duplicate emitter |
| `set_emitter_enabled` | `asset_path`, `emitter`, `enabled` | Enable/disable emitter |
| `reorder_emitters` | `asset_path`, `order` | Emitter evaluation order |
| `set_emitter_property` | `asset_path`, `emitter`, `property`, `value` | Modify emitter settings |
| `set_fixed_bounds` | `asset_path`, `emitter`?, `min`, `max` | Fixed bounds on system or emitter |
| `set_effect_type` | `asset_path`, `effect_type` | Assign effect type for scalability |
| `export_system_spec` | `asset_path`, `include_values`? | Reverse-engineer to create_system_from_spec JSON |
| `get_system_property` | `asset_path`, `property` | Read system property. Same aliases as set (warmup_time, determinism, random_seed, max_pool_size). |
| `set_system_property` | `asset_path`, `property`, `value` | Set system properties (WarmupTime, bDeterminism, bFixedTickDelta, RandomSeed, MaxPoolSize). Snake_case aliases. |
| `request_compile` | `asset_path` | Force recompile |
| `get_module_graph` | `script_path`, `links`? | Module script's internal graph (`script_path`, NOT asset_path/emitter). `links:true` adds top-level `edges` + `pin_id` per pin. Edge endpoints are `(node_guid, pin_id)` pairs — pin ids alone are NOT unique, engine content really does reuse a pin GUID across nodes. Output unchanged when omitted |

### Read / Inspection (13)
| Action | Key Params | Purpose |
|--------|-----------|---------|
| `list_emitters` | `asset_path` | Emitters (name, index, enabled, sim_target, renderer_count, GUID) |
| `list_renderers` | `asset_path`, `emitter` | Renderers (`type` short name, index, enabled, material) |
| `list_module_scripts` | `query`, `include_metadata`? | Search module scripts. `include_metadata: true` loads each for ModuleUsageBitmask/Category/Description. |
| `list_systems` | `search`?, `path`?, `limit`? | Search/list NiagaraSystem assets |
| `list_renderer_properties` | `asset_path`, `emitter`, `renderer` | Editable props on renderer |
| `list_emitter_properties` | `asset_path`, `emitter` | What `set_emitter_property` accepts (reflection) |
| `get_ordered_modules` | `asset_path`, `emitter` | Modules w/ GUIDs + `usage` stage (needed for module actions) |
| `get_system_diagnostics` | `asset_path` | Compile errors, warnings, incompatibilities |
| `get_system_summary` | `asset_path` | Overview: emitters, user params, module counts, renderer types |
| `get_emitter_summary` | `asset_path`, `emitter` | Modules per stage, renderers, event handlers |
| `get_module_input_value` | `asset_path`, `emitter`, `module_node`, `input` | Read override (literal/bound/DI/dynamic input) |
| `get_module_script_inputs` | `script_path` | Pre-add introspection — inputs, stages, metadata |
| `validate_system` | `asset_path` | Pre-compile: GPU+Light error, missing materials, bounds warnings |

### Module Editing (10)
| Action | Key Params | Purpose |
|--------|-----------|---------|
| `get_module_inputs` | `asset_path`, `emitter`, `module_node` | List inputs (incl. DI curve data; short names) |
| `add_module` | `asset_path`, `emitter`, `module_path`, `stage` | Add module to emitter stage. Refuses (error, nothing changed) if the stage's stack chain is broken, instead of tripping the engine assert |
| `remove_module` | `asset_path`, `emitter`, `module_node` | Remove module. Returns `stack_valid` (+ `warning` → undo 'Remove Module' if false) |
| `clear_emitter_modules` | `asset_path`, `emitter`, `usage`? | Remove ALL modules (optional stage filter) |
| `move_module` | `asset_path`, `emitter`, `module_node`, `new_index` | Reorder (preserves overrides). Validates the chain before/after; failed splice restores original position and errors |
| `set_module_enabled` | `asset_path`, `emitter`, `module_node`, `enabled` | Enable/disable |
| `set_module_input_value` | `asset_path`, `emitter`, `module_node`, `input`, `value` | Literal value. Auto-detects CustomHlsl, uses pin defaults. |
| `set_module_input_binding` | `asset_path`, `emitter`, `module_node`, `input`, `binding` | Bind input to parameter |
| `set_module_input_di` | `asset_path`, `emitter`, `module_node`, `input`, `di_class` | Set data interface. Auto-resolves DI class names. |
| `set_static_switch_value` | `asset_path`, `emitter`, `module_node`, `input`, `value` | Static switch (bool/enum-name/int) |

### Parameters (9)
| Action | Key Params | Purpose |
|--------|-----------|---------|
| `get_all_parameters` | `asset_path` | All (system, emitter, particle) |
| `get_user_parameters` | `asset_path` | User-exposed |
| `get_parameter_value` | `asset_path`, `parameter` | Current value |
| `get_parameter_type` | `asset_path`, `parameter` | Type info |
| `trace_parameter_binding` | `asset_path`, `parameter` | Follow binding chain |
| `add_user_parameter` | `asset_path`, `name`, `type` | Add user param |
| `remove_user_parameter` | `asset_path`, `name` | Remove user param |
| `set_parameter_default` | `asset_path`, `parameter`, `value` | Default value |
| `set_curve_value` | `asset_path`, `emitter`, `module_node`, `input`, `keys` | Curve keys on module input |

### Composite Helpers (1)
| Action | Key Params | Purpose |
|--------|-----------|---------|
| `set_spawn_shape` | `asset_path`, `emitter`, `shape` | Spawn location shape. Cylinder/Sphere/Box/Cone/Torus/Grid/GridV2/Line/Ring/Disc/Wedge/CurlNoise/SkelMesh/StaticMesh/Shape (V2). Line/Ring/Disc use ShapeLocation V2. |

### DI & Curve Configuration (2 new)
| Action | Key Params | Purpose |
|--------|-----------|---------|
| `configure_curve_keys` | `asset_path`, `emitter`, `module_node`, `input`, `keys`, `interp`? | Keys on curve DI (float/color/vector). Auto-creates override. |
| `configure_data_interface` | `asset_path`, `emitter`, `module_node`, `input`, `properties` | DI properties via reflection |

### Dynamic Inputs (8)
| Action | Key Params | Purpose |
|--------|-----------|---------|
| `add_dynamic_input` | `asset_path`, `emitter`, `module_node`, `input`, `dynamic_input_script` | Attach to module pin. Returns node GUID + inputs. |
| `set_dynamic_input_value` | `asset_path`, `emitter`, `dynamic_input_node`, `input`, `value` | Set value on dynamic input |
| `search_dynamic_inputs` | `query`?, `input_type`?, `limit`? | Browse available scripts |
| `list_dynamic_inputs` | `asset_path`, `emitter`, `module_node` | All attached to module's pins |
| `get_dynamic_input_tree` | `asset_path`, `emitter`, `module_node`, `max_depth`? | Recursive tree |
| `remove_dynamic_input` | `asset_path`, `emitter`, `module_node`+`input` OR `dynamic_input_node` | Remove + sub-nodes |
| `get_dynamic_input_value` | `asset_path`, `emitter`, `dynamic_input_node`, `input` | Read sub-pin value |
| `get_dynamic_input_inputs` | `script_path` | Discover inputs on unattached script |

### Event Handlers (4)
| Action | Key Params | Purpose |
|--------|-----------|---------|
| `add_event_handler` | `asset_path`, `emitter`, `event_name`, `source_emitter`? | Inter-emitter event handler |
| `get_event_handlers` | `asset_path`, `emitter` | All handlers w/ full properties |
| `set_event_handler_property` | `asset_path`, `emitter`, `handler_index`/`usage_id`, `property`, `value` | Modify property |
| `remove_event_handler` | `asset_path`, `emitter`, `handler_index`/`usage_id` | Remove |

### Simulation Stages (4)
| Action | Key Params | Purpose |
|--------|-----------|---------|
| `add_simulation_stage` | `asset_path`, `emitter`, `name`, `iteration_source`? | Add GPU sim stage |
| `get_simulation_stages` | `asset_path`, `emitter` | All stages w/ properties |
| `set_simulation_stage_property` | `asset_path`, `emitter`, `stage_index`/`stage_name`, `property`, `value` | Modify property |
| `remove_simulation_stage` | `asset_path`, `emitter`, `stage_index`/`stage_name` | Remove |

### NPC (Niagara Parameter Collections) (5)
| Action | Key Params | Purpose |
|--------|-----------|---------|
| `create_npc` | `save_path`, `namespace` | Create NPC asset |
| `get_npc` | `asset_path` | Read params + defaults |
| `add_npc_parameter` | `asset_path`, `name`, `type` | Add param |
| `remove_npc_parameter` | `asset_path`, `name` | Remove param |
| `set_npc_default` | `asset_path`, `name`, `value` | Set default |

### Effect Types & Scalability (5)
| Action | Key Params | Purpose |
|--------|-----------|---------|
| `create_effect_type` | `save_path`, `cull_reaction`?, `max_distance`? | Create UNiagaraEffectType |
| `get_effect_type` | `asset_path` | Read scalability settings |
| `set_effect_type_property` | `asset_path`, `property`, `value` | Set property |
| `get_scalability_settings` | `asset_path` | Per-quality-level configs |
| `set_scalability_settings` | `asset_path`, `settings` | Per-quality-level (distance, instance counts, proxies) |

### Advanced (6)
| Action | Key Params | Purpose |
|--------|-----------|---------|
| `rename_emitter` | `asset_path`, `emitter`, `name` | Rename |
| `get_emitter_property` | `asset_path`, `emitter`, `property` | Read one property |
| `get_module_output_parameters` | `asset_path`, `emitter`, `module_node` | Attrs module writes to |
| `get_available_parameters` | `asset_path`, `emitter`?, `usage`? | Bindable params. `usage: "particle"` includes compiled emitter attrs. |
| `diff_systems` | `asset_path_a`, `asset_path_b`, `detail_level`? | Compare |
| `save_emitter_as_template` | `asset_path`, `emitter`, `save_path` | Extract to standalone asset |
| `clone_module_overrides` | `asset_path`, `source_emitter`, `source_module`, `target_emitter`, `target_module` | Copy overrides between modules |
| `duplicate_module` | `asset_path`, `source_emitter`, `source_module_node`, `target_emitter`?, `target_usage`?, `target_index`? | Duplicate w/ all overrides (`add_module` + `clone_module_overrides`) |
| `get_emitter_parent` | `asset_path`, `emitter` | Parent emitter asset path |
| `rename_user_parameter` | `asset_path`, `old_name`, `new_name` | Rename + update bindings. HLSL string refs NOT updated. |
| `preview_system` | `asset_path`, `seek_time`?, `resolution`? | Preview screenshot |
| `save_system` | `asset_path`, `only_if_dirty`? | Save asset |
| `get_static_switch_value` | `asset_path`, `emitter`, `module_node`, `input`? | Switch value(s). Omit `input` for all. |
| `import_system_spec` | `asset_path`, `spec`, `mode`? | Overwrite system w/ JSON spec |

### Renderers (6)
| Action | Key Params | Purpose |
|--------|-----------|---------|
| `add_renderer` | `asset_path`, `emitter`, `type` | Add renderer |
| `remove_renderer` | `asset_path`, `emitter`, `renderer` | Remove |
| `set_renderer_material` | `asset_path`, `emitter`, `renderer`, `material` | Assign existing material. Auto-gen one from a prompt: `asset.generate_vfx_texture({ prompt, niagara_system, emitter, renderer_index })` (gen texture → particle material → assign) |
| `set_renderer_property` | `asset_path`, `emitter`, `renderer`, `property`, `value` | Modify settings |
| `get_renderer_bindings` | `asset_path`, `emitter`, `renderer` | Attribute bindings |
| `set_renderer_binding` | `asset_path`, `emitter`, `renderer`, `binding`, `value` | Set binding |

### Batch Operations (2)
| Action | Key Params | Purpose |
|--------|-----------|---------|
| `batch_execute` | `asset_path`, `commands` | Multiple actions in sequence |
| `create_system_from_spec` | `spec` | Full system from JSON spec |

### Data Interface & HLSL (3)
| Action | Key Params | Purpose |
|--------|-----------|---------|
| `get_di_functions` | `di_class` | Functions on DI class |
| `get_di_properties` | `di_class` | Editable props + function sigs via CDO reflection |
| `get_compiled_gpu_hlsl` | `asset_path`, `emitter` | Compiled GPU HLSL (auto-compiles) |

### Custom HLSL Module/Function Creation (2)
| Action | Key Params | Description |
|--------|-----------|-------------|
| `create_module_from_hlsl` | `name`, `save_path`, `hlsl`, `inputs[]`, `outputs[]` | Create a standalone Niagara module from custom HLSL |
| `create_function_from_hlsl` | `name`, `save_path`, `hlsl`, `inputs[]`, `outputs[]` | Create a reusable Niagara function from custom HLSL |

**Input/output format:** `[{"name": "InValue", "type": "float"}, {"name": "Velocity", "type": "vec3"}]`
**Supported types:** `float`, `int`, `bool`, `vec2`, `vec3`, `vec4`, `color`, `position`, `quat`, `matrix`

**HLSL body rules:**
- Use bare input names in HLSL (e.g. `InValue`, NOT `Module.InValue`)
- **Outputs must use bare names** (e.g. `OutValue`, NOT `Particles.Color`) — dots in output names generate broken HLSL (`Out_Particles.Color` → struct member access parse error)
- To write particle attributes, write directly to `Particles.X` in the HLSL body (ParameterMap resolution handles it) — don't put them in the outputs array
- The compiler generates `In_X` for inputs and `Out_X` for outputs internally
- Can't swizzle ParameterMap variables directly (`Particles.Color.xyz` is one token) — assign to local first: `float4 C = Particles.Color;`

## Common Workflows

### Inspect a system
```
niagara_query({ action: "list_emitters", params: { asset_path: "/Game/VFX/NS_Sparks" } })
niagara_query({ action: "get_ordered_modules", params: { asset_path: "/Game/VFX/NS_Sparks", emitter: "Fountain" } })
niagara_query({ action: "get_module_inputs", params: { asset_path: "/Game/VFX/NS_Sparks", emitter: "Fountain", module_node: "<GUID from get_ordered_modules>" } })
```

### Create a system and add an emitter
```
niagara_query({ action: "create_system", params: { asset_path: "/Game/VFX/NS_Sparks" } })
niagara_query({ action: "add_emitter", params: { asset_path: "/Game/VFX/NS_Sparks", emitter: "Fountain" } })
```

### Set a module input value
```
niagara_query({ action: "set_module_input_value", params: {
  asset_path: "/Game/VFX/NS_Sparks", emitter: "Fountain",
  module_node: "<GUID>", input: "Lifetime", value: 2.0
}})
```

### Add a renderer with material
```
niagara_query({ action: "add_renderer", params: { asset_path: "/Game/VFX/NS_Sparks", emitter: "Fountain", type: "SpriteRenderer" } })
niagara_query({ action: "set_renderer_material", params: {
  asset_path: "/Game/VFX/NS_Sparks", emitter: "Fountain",
  renderer: "SpriteRenderer", material: "/Game/Materials/M_Particle"
}})
```

### Find and add a module script
```
niagara_query({ action: "list_module_scripts", params: { query: "ShapeLocation" } })
// Space-separated terms also work — "Gravity Force" matches "GravityForce"
niagara_query({ action: "list_module_scripts", params: { query: "Gravity Force" } })
niagara_query({ action: "add_module", params: { asset_path: "/Game/VFX/NS_Sparks", emitter: "Fountain", module_path: "<path from list_module_scripts>", stage: "Particle Spawn" } })
```

### Inspect renderer properties before setting them
```
niagara_query({ action: "list_renderer_properties", params: { asset_path: "/Game/VFX/NS_Sparks", emitter: "Fountain", renderer: "SpriteRenderer" } })
niagara_query({ action: "set_renderer_property", params: { asset_path: "/Game/VFX/NS_Sparks", emitter: "Fountain", renderer: "SpriteRenderer", property: "SubImageSize", value: "4,4" } })
```

### Preview a texture before using it
```
material_query({ action: "render_preview", params: { asset_path: "/Game/VFX/Textures/T_Smoke" } })
```

## Working with Particle Materials

Material agent creates materials FIRST, then assign to renderers.

### Assigning Materials to Renderers
```
niagara_query({ action: "set_renderer_material", params: {
  asset_path: "/Game/VFX/NS_Fire", emitter: "Fire",
  renderer: "SpriteRenderer", material: "/Game/VFX/Materials/M_FireParticle"
}})
```

### What to Request from Material Agent
1. **Blend mode:** Additive (fire/glow/sparks) or Translucent (smoke/fog/dust)
2. **Shading:** Unlit (always for particles)
3. **Particle Color:** multiply by `Particle Color` node so `Particles.Color` drives it
4. **Dynamic Parameters:** for per-particle control (erosion, intensity)
5. **Soft edges:** procedural radial gradient (Custom HLSL) for textureless soft particles
6. **Depth fade:** for translucent particles intersecting geometry

### Material Conventions
- Path: `/Game/VFX/Materials/M_<Effect>Particle`
- Fire/glow: Additive, emissive × 3-5, tight radial gradient (power 2-3)
- Smoke/fog: Translucent, opacity × 0.3-0.5, DepthFade 50-100u
- Verify material exists before assigning: `project_query("search", { query: "M_FireParticle" })`

### Driving Material from Niagara
- **Color:** `Particles.Color` via `Color` module or `set_module_input_value` — material's `Particle Color` node reads it automatically.
- **Dynamic params:** Bind `Particles.DynamicMaterialParameter` → material's `DynamicParameter` channels (R/G/B/A).
- **SubUV:** Sprite sheets — set renderer's `SubImageSize` + use `SubUV Animation` module.

## GPU vs CPU Sim — Compatibility Rules

Engine-enforced; violation breaks the effect.

### GPU Sim (`GPUCompute Sim`)
- **Bounds:** MUST be `Fixed`, NOT `Dynamic` (GPU can't read back positions). Set via `set_emitter_property`.
- **Light Renderer:** NOT compatible. Use `SpriteRenderer`/`MeshRenderer`.
- **Ribbon Renderer:** NOT compatible.
- **Best for:** 1000+ particles, simple behavior, fire/sparks/debris.

### CPU Sim (`CPUSim`)
- **Bounds:** `Dynamic` OK (default).
- **All renderers supported** including Light + Ribbon.
- **Best for:** Low counts, complex behavior, effects needing Light Renderer, smoke/fog.

### Fire+light pattern
Don't put Light Renderer on GPU emitter:
- Fire sprites → GPU emitter w/ SpriteRenderer
- Dynamic light → separate CPU emitter w/ Light Renderer (low spawn, 1-3 lights)

## Known Issues

- **Emitter display name vs handle ID:** `list_renderers`/`get_ordered_modules`/`get_renderer_bindings` may fail with "Emitter not found" on display name ("Fire") instead of handle ID ("Emitter_0"). `list_emitters` first; try handle ID if display name fails.
- **`set_curve_value` is for inline float curves.** For DataInterface curve inputs (e.g. `NiagaraDataInterfaceCurve`), use `set_module_input_di` with a `config` object holding FRichCurve keys.
- **UseVelDistribution=true ignores Velocity vector** — speed comes from `Velocity Speed`. Set `UseVelDistribution=false` for direct velocity.

## Rules

- `shovel_discover("niagara")` lists 129 action names + one-line descriptions (terse). Add `action_name:"<action>"` for that action's param schema, or `detail:true` to inline all
- Primary asset param is `asset_path`, NOT `system` or `asset`
- Module actions need `module_node` (GUID) from `get_ordered_modules`
- Stages: `Emitter Spawn`, `Emitter Update`, `Particle Spawn`, `Particle Update`, `Render`
- User parameters are the main BP/C++ control interface
- Parameter actions accept `User.` prefix (e.g. `User.MyParam`) or bare names
- `di_class` for `set_module_input_di` accepts `UNiagaraDataInterfaceCurve` or `NiagaraDataInterfaceCurve` — U prefix optional
- `create_module_from_hlsl`/`create_function_from_hlsl`: bare input/output names (no dots — `InColor` not `Module.InColor`). Write to `Particles.X` in HLSL body. Inputs overridable via `set_module_input_value` after add.
- Dispatch material agent FIRST, assign materials after
- Verify materials exist before assigning to renderers

## VFX Training & Recipes

For procedural VFX creation workflows, additional skills are available:
- **vfx-patterns** — Recipe library with verified Niagara specs and parameter values
- **vfx-references** — Physical reference data (fire temps, HLSL functions, performance budgets)
- **vfx-training** — Training rubric and evaluation procedures

## Timing / temporal control (v0.17)

New `niagara` actions for system + emitter time control:
- system: `get_system_timing`, `set_warmup_profile`, `set_fixed_tick_delta`, `set_require_current_frame_data`
- emitter: `set_emitter_loop_profile`, `get_emitter_timing_summary` (read-only summary)
- sim-stage: `set_sim_stage_iteration_count`, `set_sim_stage_execute_behavior`
- particles: `set_particle_lifetime`

Stateless-emitter timer supported.
