---
name: unreal-ai
description: Use when authoring AI via Shovel MCP — behavior trees, blackboards, state trees, EQS, smart objects, AI perception, navigation, AI controllers, Mass AI, and runtime/PIE debugging. Triggers on behavior tree, BT, blackboard, state tree, EQS, smart object, AI perception, navmesh, AI controller, patrol, enemy AI, boss AI, MassAI, zone graph.
---

# Unreal AI Workflows

**230 actions** across 12 categories via `ai_query()`. Discover: `shovel_discover({ namespace: "ai" })`. Sections below highlight most-used actions; use discover for the rest.

## Key Parameters

- `asset_path` — existing asset path (BT, BB, ST, EQS, SO, AIController)
- `save_path` — destination folder when creating (no `.AssetName` suffix)
- `blackboard_path` / `bt_path` / `bb_path` / `eqs_path` / `definition_path` — full asset paths
- `parent_id` — BT node GUID (from prior action result); omit/null for root
- `spec` — JSON tree/state spec for one-shot declarative builders
- `template` — named preset used by `create_bt_from_template`, `create_eqs_from_template`, `create_so_from_template`, `create_st_from_template` and the `scaffold_*` archetypes

## Action Reference

### Behavior Trees (30)
| Action | Key Params | Purpose |
|--------|-----------|---------|
| `create_behavior_tree` | `save_path`, `name`, `blackboard_path?` | Create BT asset |
| `build_behavior_tree_from_spec` | `save_path`, `spec`, `strict_mode`? | One-shot BT from JSON. Spec = `{root, blackboard_path? \| blackboard?:{keys:[{name,type}]}}` (inline BB saved next to BT as `BB_*`). Node = `{type (alias node_class), name?, properties?, decorators?:[{class, properties?}], services?:[{class, properties?}], children?}`; root must be composite. `FValueOrBBKey_*` props (e.g. `BTTask_SetKeyValueName.Value`) take a plain value, `{key:"BBKey"}`, or `"(DefaultValue=...)"`. `strict_mode:true` = any skipped node OR failed property aborts, nothing saved |
| `export_bt_spec` / `import_bt_spec` | `asset_path`, `spec?` | Round-trip tree as JSON |
| `add_bt_node` | `asset_path`, `node_class`, `parent_id?` | Add composite/task; parent_id null = root |
| `remove_bt_node` / `move_bt_node` / `reorder_bt_children` | `asset_path`, `node_id`, ... | Structural edits |
| `add_bt_decorator` / `add_bt_service` | `asset_path`, `node_id`, `class`, `properties?` | Attach decorator/service |
| `add_bt_run_eqs_task` | `asset_path`, `parent_id`, `eqs_path` | Shortcut: RunEQS task |
| `add_bt_smart_object_task` | `asset_path`, `parent_id`, `activity_tags` | Shortcut: SmartObject task |
| `set_bt_node_property` | `asset_path`, `node_id`, `property`, `value` | Edit props (FBlackboardKeySelector auto-resolves) |
| `get_bt_node_properties` | `asset_path`, `node_id` | Read props |
| `set_bt_blackboard` | `asset_path`, `blackboard_path` | Link BT to BB |
| `list_bt_node_classes` | `filter?` | Enumerate valid node classes |
| `validate_behavior_tree` / `lint_behavior_tree` | `asset_path` | Structural check / style lint |
| `clone_bt_subtree` / `auto_arrange_bt` / `generate_bt_diagram` | `asset_path`, `formatter`? ... | Refactor / layout / mermaid export |
| `create_bt_task_blueprint` / `create_bt_decorator_blueprint` / `create_bt_service_blueprint` | `save_path`, `name` | Scaffold BP node subclasses |

### Blackboards (12)
| Action | Key Params | Purpose |
|--------|-----------|---------|
| `create_blackboard` | `save_path`, `name`, `parent?` | Create BB asset |
| `batch_add_bb_keys` | `asset_path`, `keys` | Add many keys in one call |
| `add_bb_key` | `asset_path`, `name`, `type`, `base_class?`, `enum_type?` | Add single key |
| `remove_bb_key` / `rename_bb_key` | `asset_path`, `name`, `new_name?` | Edit keys |
| `get_blackboard` / `get_bb_key_details` | `asset_path`, `name?` | Introspect |
| `set_bb_parent` | `asset_path`, `parent_path` | Inheritance chain |
| `compare_blackboards` / `duplicate_blackboard` | `asset_path`, ... | Diff / copy |

### StateTree (35)
| Action | Key Params | Purpose |
|--------|-----------|---------|
| `create_state_tree` | `save_path`, `name` | Create ST asset |
| `build_state_tree_from_spec` | `save_path`, `spec` | One-shot ST from JSON |
| `add_st_state` / `remove_st_state` / `move_st_state` | `asset_path`, `state_name`, ... | State structure |
| `set_st_state_properties` | `asset_path`, `state_name`, `properties` | Edit state fields |
| `add_st_task` / `remove_st_task` | `asset_path`, `state_name`, `task_class`, `properties?` | Per-state tasks |
| `add_st_transition` / `add_st_transition_condition` | `asset_path`, `from`, `to`, `trigger` | Wire transitions |
| `add_st_enter_condition` / `remove_st_enter_condition` | `asset_path`, `state_name`, `condition_class` | Gate entry |
| `add_st_consideration` / `configure_st_consideration` | `asset_path`, `state_name`, `consideration_class`, `weight?` | Utility scoring |
| `add_st_property_binding` / `remove_st_property_binding` | `asset_path`, `source`, `target` | Data binding |
| `get_st_bindings` / `get_st_bindable_properties` | `asset_path`, ... | Inspect bindings |
| `list_st_task_types` / `list_st_condition_types` / `list_st_extension_types` | `filter?` | Enumerate classes |
| `set_st_schema` / `add_st_extension` | `asset_path`, ... | Schema/extensions |
| `compile_state_tree` | `asset_path` | **Required after any ST edit** |
| `validate_state_tree` / `auto_arrange_st` / `generate_st_diagram` | `asset_path`, `formatter`? / `format?` | Lint / layout / mermaid |

### EQS (20)
| Action | Key Params | Purpose |
|--------|-----------|---------|
| `create_eqs_query` | `save_path`, `name` | Create EQS asset |
| `build_eqs_query_from_spec` | `save_path`, `spec` | One-shot EQS from JSON |
| `create_eqs_from_template` | `save_path`, `template`, `properties?` | From preset (e.g. `find_cover`) |
| `add_eqs_generator` / `configure_eqs_generator` | `asset_path`, `generator_class`, `properties` | Points/actors source |
| `add_eqs_test` / `configure_eqs_test` / `reorder_eqs_tests` | `asset_path`, `test_class`, `properties` | Filter/score tests |
| `configure_eqs_scoring` / `configure_eqs_filter` | `asset_path`, `test_index`, ... | Per-test scoring/filter |
| `list_eqs_generator_types` / `list_eqs_test_types` / `list_eqs_contexts` | `filter?` | Enumerate classes/contexts |
| `validate_eqs_query` / `find_eqs_references` | `asset_path` | Lint / back-refs |

### Smart Objects (16)
| Action | Key Params | Purpose |
|--------|-----------|---------|
| `create_smart_object_definition` | `save_path`, `name` | Create SO asset |
| `add_so_slot` / `remove_so_slot` / `configure_so_slot` | `asset_path`, `offset?`, `rotation?`, `slot_index?` | Interaction slot (0-based) |
| `add_so_behavior_definition` / `remove_so_behavior_definition` | `asset_path`, `slot_index`, `behavior_class` | Activity def |
| `set_so_tags` | `asset_path`, `activity_tags`, `user_tags?` | Classify |
| `place_smart_object_actor` | `definition_path`, `location`, `rotation?` | Spawn in level |
| `add_smart_object_component` | `actor_path`, `definition_path` | Attach to existing actor |
| `find_smart_objects_in_level` / `find_so_references` | `filter?` | Discover placed SOs / usages |
| `create_so_from_template` / `validate_smart_object_definition` | `save_path`, `template` / `asset_path` | Preset / lint |

### Navigation (24)
| Action | Key Params | Purpose |
|--------|-----------|---------|
| `add_nav_bounds_volume` | `location`, `extent` | Bounds for navmesh build |
| `build_navigation` | — | **Async**; returns `async_job_id` |
| `get_nav_build_status` / `get_navmesh_stats` | — | Poll / stats |
| `get_navmesh_config` / `set_navmesh_config` | set: flat opt `agent_radius`, `agent_height`, `cell_size`, `cell_height`, `tile_size`, `agent_max_slope`, `agent_max_step_height`, `resolution_params[3]`, `runtime_generation` (Static\|DynamicModifiersOnly\|Dynamic, case-insens.) | Agent size, cell size, etc. Both return `runtime_generation` (current mode). Mode set on level RecastNavMesh actor via reflection + PostEditChange; bad name → error, nothing changed. Setting `Static` also writes it to DefaultEngine.ini (engine behavior). Rebuild after. |
| `get_nav_system_config` / `configure_nav_agent` | `agent?` | Multi-agent config |
| `find_path` / `test_path` | `start`, `end`, `agent?` | Pathfinding query |
| `project_point_to_navigation` / `get_random_navigable_point` / `navigation_raycast` | `point?`, `radius?` | Spatial helpers |
| `add_nav_modifier_volume` / `add_nav_link_proxy` / `configure_nav_link` | `location`, `class?` | Areas / off-mesh links |
| `list_nav_areas` / `create_nav_area` / `list_nav_links` / `list_nav_bounds_volumes` | `filter?` | Enumerate |
| `add_nav_invoker_component` | `actor_path` | Dynamic navmesh gen |
| `get_crowd_manager_config` / `set_crowd_manager_config` | `properties` | Crowd avoidance |
| `analyze_navigation_coverage` | — | Coverage report |

### Perception (11)
| Action | Key Params | Purpose |
|--------|-----------|---------|
| `add_perception_component` | `asset_path`, `dominant_sense?` | Attach to AIController. Refuses if one exists anywhere (own/parent BP/C++) |
| `configure_sight_sense` | `asset_path`, `radius`, `lose_radius`, `fov?`, `affiliation?` | Sight |
| `configure_hearing_sense` | `asset_path`, `range`, `affiliation?` | Hearing |
| `configure_damage_sense` / `configure_touch_sense` | `asset_path`, `properties` | Damage/touch |
| `remove_sense` | `asset_path`, `sense_class` | Remove sense |
| `get_perception_config` / `validate_perception_setup` | `asset_path` | Inspect / lint. Returns `component_source` |
| `add_stimuli_source_component` / `configure_stimuli_source` | `actor_path`, `auto_register?`, `senses?` | Source side |
| `get_ai_system_config` | — | Global AI system state |
| `add_perception_to_actor` | `actor_bp_path`, `senses[]` (Sight/Hearing/Damage), `sight_radius?`=1500, `hearing_range?`=3000 | One-shot perception on ANY Actor BP. Reuses an existing perception component (own / parent BP / C++ parent → `component_source`, `perception_component_added:false`); only adds one when none exists. Idempotent. |

### BT-to-GAS bridge (1)
| Action | Key Params | Purpose |
|--------|-----------|---------|
| `add_bt_use_ability_task` | `bt_path`, `parent_node_id`, `ability_class_path`, `wait_for_end?` | Drop `UBTTask_TryActivateAbility` to fire GAS ability on tick. No custom BT decorator needed. |

### AI Controllers (10)
| Action | Key Params | Purpose |
|--------|-----------|---------|
| `create_ai_controller` | `save_path`, `bt_path?`, `bb_path?` | Create AIC BP; with `bt_path` assigns it like `set_ai_controller_bt` (`bt_assigned`, `assigned_via`) |
| `set_ai_controller_bt` | `asset_path`, `bt_path`, `bb_path?`, `bt_property?`, `bb_property?`, `wire_graph?` | Make the controller run the BT on possess. `assigned_via`: `property` (BehaviorTree UPROPERTY/BP var on CDO) → `graph_literal` (existing RunBehaviorTree node) → `event_graph` (adds OnPossess→RunBehaviorTree). Several BT props → pass `bt_property`. `wire_graph:false` + nothing to write = error |
| `set_pawn_ai_controller_class` | `pawn_path`, `controller_class` | Bind pawn → AIC |
| `set_ai_controller_flags` | `asset_path`, flags | Possession/net flags |
| `set_ai_team` / `get_ai_team` | `asset_path`, `team_id?` | Genericteam ID |
| `spawn_ai_actor` | `controller_class`, `pawn_class`, `location` | Spawn NPC at runtime |
| `get_ai_controller` / `list_ai_controllers` / `get_ai_actors` | `filter?` | Discover |

### Runtime / PIE (21)
All `runtime_*` actions require PIE — error if not active.

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `runtime_get_bb_value` / `runtime_set_bb_value` / `runtime_clear_bb_value` | `actor_path`, `key`, `value?` | Live BB read/write |
| `runtime_get_all_bb_values` | `actor_path` | Snapshot BB |
| `runtime_get_bt_state` / `runtime_get_bt_execution_path` | `actor_path` | BT introspection |
| `runtime_start_bt` / `runtime_stop_bt` | `actor_path`, `bt_path?` | Force restart/stop |
| `runtime_get_st_active_states` / `runtime_send_st_event` | `actor_path`, `event?` | StateTree live |
| `runtime_get_perceived_actors` / `runtime_check_perception` / `runtime_report_noise` | `actor_path`, ...; noise: `location`, opt `loudness`, `instigator`, `tag`, `max_range` (cm, >=0; 0 = unlimited) | Perception probe. Noise heard only if dist <= `max_range * loudness` (when >0) AND <= listener HearingRange * loudness; response echoes `max_range` |
| `runtime_run_eqs_query` | `querier_actor`, `query_path` | Fire EQS now |
| `runtime_find_smart_objects` | `actor_path`, `tags?` | Live SO lookup |
| `runtime_move_to_location` / `runtime_move_to_actor` / `runtime_stop_movement` | `actor_path`, `target` | Movement |
| `runtime_set_focus` / `runtime_clear_focus` | `actor_path`, `target?` | Focus |
| `runtime_get_ai_state` | `actor_path` | One-call snapshot |

**Verify AI behavior** without screenshots: assert on `runtime_get_bt_state` / blackboard keys, or sample them live across ONE `editor.run_pie_smoke` session (`sample_spec` `source:"blackboard"`, `expect` e.g. `becomes_within` for aggro). See the **unreal-verification** skill.

### Discovery & Validation (11)
| Action | Key Params | Purpose |
|--------|-----------|---------|
| `get_ai_overview` / `get_ai_behavior_summary` | `filter?` | Project-wide AI map |
| `search_ai_assets` | `query` | Full-text AI asset search |
| `list_ai_node_types` | `filter?` | Enumerate BT/ST/EQS class types |
| `lint_behavior_tree` / `lint_state_tree` | `asset_path` | Style issues |
| `validate_ai_data_flow` / `detect_ai_circular_references` | `filter?` | Cross-asset integrity |
| `export_ai_manifest` | `path?` | Dump full project AI graph |

### Scaffolding (23)
One-call AI archetype — BT + BB + Controller + (optional) perception/team/pawn.

| Action | Purpose |
|--------|---------|
| `hello_world_ai` | Minimal working AI stack for smoke-testing |
| `scaffold_complete_ai_character` | Full stack: pawn + controller + BT + BB + perception + team |
| `scaffold_patrol_investigate_ai` / `scaffold_enemy_ai` / `scaffold_companion_ai` / `scaffold_boss_ai` / `scaffold_ambient_npc` | Archetype presets |
| `scaffold_horror_stalker` / `scaffold_horror_ambush` / `scaffold_horror_presence` / `scaffold_horror_mimic` | Horror genre |
| `scaffold_stealth_game_ai` / `scaffold_turret_ai` / `scaffold_flying_ai` / `scaffold_group_coordinator` | Specialized |
| `scaffold_perception_to_blackboard` / `scaffold_team_system` / `scaffold_eqs_move_sequence` | Cross-system wiring |
| `scaffold_ai_controller_blueprint` / `validate_ai_controller` / `batch_validate_ai_assets` | Controller / batch |

Enumerate the full set via `shovel_discover({ namespace: "ai" })` (terse: names + one-line descriptions). For one action's params add `action_name: "<action>"`.

### Mass AI & Zone Graph (12)
| Action | Key Params | Purpose |
|--------|-----------|---------|
| `create_mass_entity_config` / `get_mass_entity_config` / `list_mass_entity_configs` | `save_path?` / `asset_path?` / `filter?` | Asset mgmt |
| `add_mass_trait` / `remove_mass_trait` / `list_mass_traits` | `asset_path`, `trait_class` | Traits (ECS components); additive, dedupe first |
| `list_mass_processors` | `filter?` | Processors auto-register; read-only |
| `validate_mass_entity_config` / `get_mass_entity_stats` | `asset_path` | Lint / runtime stats |
| `list_zone_graphs` / `query_zone_lanes` / `get_zone_lane_info` | `level?`, `lane_id?` | Zone graph = level-placed actor, not asset |

## Common Workflows

### A. Patrol guard end-to-end
```js
// 1. Blackboard
ai_query({ action: "create_blackboard", params: { save_path: "/Game/AI/BB", name: "BB_Guard" } })
ai_query({ action: "batch_add_bb_keys", params: {
  asset_path: "/Game/AI/BB/BB_Guard",
  keys: [
    { name: "TargetActor", type: "Object", base_class: "/Script/Engine.Actor" },
    { name: "PatrolIndex", type: "Int" },
    { name: "LastHeardLocation", type: "Vector" }
  ]
}})

// 2. Behavior tree via spec
ai_query({ action: "create_behavior_tree", params: { save_path: "/Game/AI/BT", name: "BT_Guard", blackboard_path: "/Game/AI/BB/BB_Guard" } })
ai_query({ action: "build_behavior_tree_from_spec", params: {
  save_path: "/Game/AI/BT/BT_Guard",
  spec: { root: { type: "Selector", children: [
    { type: "BTTask_MoveTo", properties: { AcceptableRadius: 100 } },
    { type: "BTTask_Wait", properties: { WaitTime: 2.0 } }
  ]}}
}})

// 3. Controller + perception
ai_query({ action: "create_ai_controller", params: { save_path: "/Game/AI/AIC/AIC_Guard", bt_path: "/Game/AI/BT/BT_Guard", bb_path: "/Game/AI/BB/BB_Guard" } })
ai_query({ action: "add_perception_component", params: { asset_path: "/Game/AI/AIC/AIC_Guard", dominant_sense: "Sight" } })
ai_query({ action: "configure_sight_sense", params: { asset_path: "/Game/AI/AIC/AIC_Guard", radius: 2000, lose_radius: 2500, affiliation: "DetectEnemies" } })
```

### B. EQS cover query wired into a BT
```js
ai_query({ action: "create_eqs_from_template", params: {
  save_path: "/Game/AI/EQS/EQS_FindCover",
  template: "find_cover",
  properties: { search_radius: 3000, min_distance_to_querier: 500 }
}})
ai_query({ action: "add_bt_run_eqs_task", params: {
  asset_path: "/Game/AI/BT/BT_Combat",
  parent_id: null,
  eqs_path: "/Game/AI/EQS/EQS_FindCover"
}})
```

### C. StateTree boss with phases (compile required!)
```js
ai_query({ action: "build_state_tree_from_spec", params: {
  save_path: "/Game/AI/ST/ST_Boss",
  spec: { states: [
    { name: "Idle",   tasks: [{ task_class: "BossIdleTask" }],  transitions: [{ trigger: "OnSpotted", target_state: "Phase1" }] },
    { name: "Phase1", tasks: [{ task_class: "BossAttackTask" }], transitions: [{ trigger: "OnHealthBelow50", target_state: "Phase2" }] },
    { name: "Phase2", tasks: [{ task_class: "BossSpellTask" }],  transitions: [{ trigger: "OnDeath", target_state: "Dead" }] },
    { name: "Dead",   tasks: [{ task_class: "BossDeathTask" }] }
  ]}
}})
ai_query({ action: "compile_state_tree", params: { asset_path: "/Game/AI/ST/ST_Boss" } })
```

### D. PIE-time debugging
```js
ai_query({ action: "runtime_get_ai_state", params: { actor_path: "PersistentLevel.BP_Guard_C_0" } })
ai_query({ action: "runtime_set_bb_value", params: { actor_path: "PersistentLevel.BP_Guard_C_0", key: "TargetActor", value: "PersistentLevel.BP_Player_0" } })
ai_query({ action: "runtime_run_eqs_query", params: { querier_actor: "PersistentLevel.BP_Guard_C_0", query_path: "/Game/AI/EQS/EQS_FindCover" } })
```

## Gotchas

- **StateTree edits require `compile_state_tree`** — `add_st_*`/`remove_st_*`/`set_st_*` leave asset uncompiled. #1 ST mistake.
- **`build_navigation` is async** — returns `async_job_id`; poll `get_nav_build_status` or `shovel_get_async_job`. Place `add_nav_bounds_volume` first or navmesh won't generate.
- **All `runtime_*` require PIE** — errors outside. `editor_query({ action: "start_play" })` then poll `is_pie_active`.
- **BB key types case-sensitive**: `Bool`, `Int`, `Float`, `String`, `Name`, `Vector`, `Rotator`, `Object`, `Class`, `Enum`, `NativeEnum`. `Object`/`Class` need `base_class: "/Script/Engine.Actor"`; `Enum`/`NativeEnum` need `enum_type`.
- **`FBlackboardKeySelector` props accept plain string** — just the key name; MCP resolves against linked BB.
- **`parent_id` in BT ops = GUID** from prior action, not display name. `null`/omit for root.
- **BT node classes come from `list_bt_node_classes`** — mismatched names fail loudly.
- **Scaffolding builds full stacks** — don't stack on existing setups; each call creates new BT/BB/AIC.
- **`asset_path` vs `save_path`**: `save_path` (no class suffix) for create; full `asset_path` (`/Game/.../Name`) for edit. `list_*` first if unsure.
- **BT spec nodes use `type`** (`Selector`/`Sequence`/`SimpleParallel` or a class like `BTTask_Wait`), `node_class` accepted as alias (so `get_behavior_tree` output can be fed back). Decorators/services use `class` (alias `type`/`node_class`); entries with no class are reported in `skipped_nodes` (strict_mode aborts).
- **Perception/stimuli on parent BP or C++ parent** are found and edited in place: `component_source` = `blueprint` | `inherited_blueprint` (edit goes to this BP's override, parent untouched) | `native` (this BP's CDO component). Don't add a second one.
- **Perception `affiliation`**: `DetectEnemies`, `DetectFriendlies`, `DetectNeutrals`, `DetectAll`. Default usually too broad.
- **Mass traits dedupe-checked** — `list_mass_traits` first to avoid "duplicate trait".
- **Zone graphs are level actors, not assets** — `list_zone_graphs` returns per-level.
- **`auto_arrange_bt` / `auto_arrange_st` formatter** — `auto` (default, BA then built-in) / `blueprint_assist` (BA or error) / `shovel` (built-in only). Returns `formatter_used: blueprint_assist|shovel`. `builtin` and `default` were these actions' old spellings of `shovel` and `auto` — **rejected** now, same vocabulary as blueprint/material/animation. BA is compiled out of release builds, so `shovel` is the only layout there. StateTrees are hierarchical, so the built-in pass normalizes states rather than positioning nodes — use `generate_st_diagram` to see one.

> Client-resolved tasks: if a call comes back with no `job_id`/`async_job_id`, your MCP client
> negotiated `io.modelcontextprotocol/tasks` and already polled the task to completion — use the
> result as-is, there is nothing to poll.
