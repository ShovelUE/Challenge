---
name: unreal-blueprints
description: Use when working with Unreal Engine Blueprints via Shovel MCP — reading, creating, modifying, compiling Blueprints. Covers variables, components, functions, nodes, pins, interfaces, graph management, DataTables, structs, enums, templates, layout, timelines, level blueprints, CDO properties, and graph export/import. Triggers on Blueprint, BP, event graph, node, variable, function graph, component, compile, interface, DataTable, struct, enum, template, layout, timeline, level blueprint, CDO.
---

# Unreal Blueprint Workflows

**131 actions** via `blueprint_query()`. Discover: `shovel_discover({ namespace: "blueprint" })`

## v0.18.1 additions

- **Cross-class property access:** `add_property_access` (foreign-class VariableGet/Set, binds external member) and `add_property_access_node` (GENUINE thread-safe `UK2Node_PropertyAccess` — use this inside AnimBP `BlueprintThreadSafeUpdateAnimation` to avoid "not thread-safe" errors).
- **Function authoring:** `override_parent_function` (override a BlueprintImplementableEvent/NativeEvent incl. value-returning ones — `add_function` can't), `set_function_thread_safe` (toggle the Thread Safe flag).
- **Motion-Matching character scaffolds:** `scaffold_motion_matching_character`, `scaffold_locomotion_input`, `scaffold_locomotion_anim_values`, `scaffold_threadsafe_update`, `apply_movement_preset`, `apply_locomotion_speed_band`, `set_anim_class`, `add_pawn_owner_access`, `add_engine_component_typed`, `get_inherited_component_override`.
- **Variable-contract reconciliation:** `compare_class_variable_contract`, `validate_animbp_variable_contract`, `promote_variables_to_parent` — keep a child BP's vars in sync with its parent / an ABP's required contract.

Also works on: Level Blueprints (map path or `$current`), Widget Blueprints.

## Key Parameters

- `asset_path` -- Blueprint path (NOT `asset`). Level BPs: map path or `"$current"`
- `graph_name` -- from `list_graphs`
- `node_id` -- from `get_graph_data` or `add_node` response
- `component_name` -- from `get_components`

## Action Reference

### Read (19)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `list_graphs` | `asset_path` | All event/function/macro graphs + nested `subgraph`s (collapsed composites, macro internals) with `parent_graph` |
| `get_graph_summary` | `asset_path`, `graph_name` | Node counts by type |
| `get_graph_data` | `asset_path`, `graph_name`, `node_class_filter`? | Full topology: pins, connections, positions. Resolves nested graphs by name; reports `graph_type` + `parent_graph` |
| `get_variables` | `asset_path` | Variables with types, defaults, replication. Types use the writer grammar (full `map:K:V`), feed straight back into `add_variable` |
| `get_execution_flow` | `asset_path`, `graph_name`, `entry_point` | Trace execution wires |
| `search_nodes` | `asset_path`, `query` | Find by class/name/title + input-pin default values (finds string-bound callers e.g. `SetTimerByFunctionName`). Recurses into composites, macro internals, interface graphs. Hits report `matched_pin` |
| `find_variable_references` | `asset_path`, `variable_name`, `include_inherited`? (**default true**) | Every Get/Set/PropertyAccess of a member variable, across all graphs incl. composites + interface graphs. Each hit: `graph`, `graph_type`, `parent_graph`, `node_id`, `access` (`read`/`write`/`other`) + a `summary` roll-up. Member variables only — locals are out of scope |
| `get_components` | `asset_path` | Component hierarchy |
| `get_component_details` | `asset_path`, `component_name` | Full property dump, read from THIS Blueprint (not the native parent's constructor defaults). `source`: `scs` (BP-added) / `cdo_native` (C++ parent) / `ich_override` (override of parent-BP comp) / `inherited_scs` / `parent_cdo_fallback`; `note` carries caveats. Aliases: Mesh, Capsule, Movement, Root |
| `get_functions` | `asset_path` | Functions with I/O, metadata |
| `get_event_dispatchers` | `asset_path` | Dispatchers with pins |
| `get_parent_class` | `asset_path` | Parent, type, status |
| `get_interfaces` | `asset_path` | Implemented interfaces |
| `get_construction_script` | `asset_path` | Construction script data |
| `get_node_details` | `asset_path`, `node_id`, `graph_name`? | Full pin dump |
| `search_functions` | `query`, `class_filter`?, `pure_only`?, `limit`? | Find BP-callable functions |
| `get_interface_functions` | `interface_class` | Interface required functions |
| `get_function_signature` | `asset_path`, `function_name` | Inputs, outputs, flags |
| `get_blueprint_info` | `asset_path` | Comprehensive overview |
| `get_event_dispatcher_details` | `asset_path`, `dispatcher_name` | Signature + referencing nodes |

### CDO (2)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `get_cdo_properties` | `asset_path`, `category_filter`? | Read UPROPERTY defaults |
| `set_cdo_property` | `asset_path`, `property_name`, `value` | Write CDO property (ImportText). Replaces the whole top-level value |
| `set_property_at_path` | `asset_path`, `path`, `value`, `dry_run`?, `strict`?, `create_missing_keys`?, `save`? | Write ONE leaf deep inside a struct/array/map. Path is dotted+bracket: `Standing.Gaits[Jog].Starts.Forward` — `.`=struct member, `[N]`=array index, `[Key]`=map key (enum name/int/FName resolve through the map key grammar). Siblings untouched. Reaches `EditDefaultsOnly` fields the editor blocks on saved instances. `create_missing_keys` adds an absent map key; default errors |

### Discovery (1)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `resolve_node` | `node_type`, `function_name`?, `target_class`? | Dry-run: returns resolved type + pins |

### Variable CRUD (8)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `add_variable` | `asset_path`, `name`, `type`, `default_value`?, `category`?, `instance_editable`?, `expose_on_spawn`? | Add member var (`expose_on_spawn:true` → Create Widget / SpawnActor exposes it as a pin) |
| `remove_variable` / `rename_variable` | `asset_path`, `name`/`old_name`, `new_name`? | Remove/rename |
| `set_variable_type` | `asset_path`, `name`, `type` | Change type |
| `set_variable_defaults` | `asset_path`, `name`, flags | Update metadata |
| `add_local_variable` / `remove_local_variable` | `asset_path`, `function_name`, `name`, `type`? | Function locals |
| `add_replicated_variable` | `asset_path`, `variable_name`, `type`, `replication_condition`? | With OnRep stub |

**Type strings:** `bool`, `int`, `int64`, `float`, `double`, `string`, `name`, `text`, `byte`, `object:Class`, `class:Class`, `struct:Struct`, `enum:Enum`, `exec`, `wildcard`, `array:T`, `set:T`, `map:K:V`

`map:K:V` takes compound key AND value types: `map:enum:ESlateVisibility:struct:LinearColor`,
`map:name:object:Texture2D`. Prefixes recognised on the key: `enum:` `struct:` `object:` `class:`
`softobject:` `softclass:`. An unprefixed compound key used to silently degrade to a bool key
("key type of Boolean cannot be hashed"). Readers (`get_variables`, pin dumps, function signatures,
`get_struct_fields`) report the same full `map:K:V`, so read → write round-trips.

### Component CRUD (6)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `add_component` | `asset_path`, `component_class`, `name`?, `parent`? | Add SCS component. `parent` may be inherited (`Mesh`, `CapsuleComponent`, parent-BP comp) → `parent_source` |
| `remove_component` | `asset_path`, `component_name`, `promote_children`? | Remove |
| `rename_component` / `reparent_component` | `asset_path`, `component_name`, `new_name`/`new_parent` | Rename/reparent |
| `set_component_property` | `asset_path`, `component_name`, `property_name`, `value` | Set via text import. Parent-BP components get an ICH override on THIS BP (parent untouched). Returns `source` (`scs`/`cdo_native`/`ich_override`) + `persisted` (false = equalled inherited default, override pruned on compile) |
| `duplicate_component` | `asset_path`, `component_name`, `new_name`? | Duplicate |

### Graph Management (14)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `add_function` | `asset_path`, `name`, `inputs`?, `outputs`?, `replication`?, `reliable`? | Create function |
| `remove_function` / `rename_function` | `asset_path`, `name`/`old_name` | Remove/rename |
| `add_macro` / `remove_macro` / `rename_macro` | `asset_path`, `name`/`macro_name` | Macro CRUD |
| `add_event_dispatcher` / `remove_event_dispatcher` | `asset_path`, `name`/`dispatcher_name` | Dispatcher CRUD. Creates/removes the multicast delegate member var too, so `CallDelegate`/`AddDelegate` can bind after a compile |
| `set_event_dispatcher_params` | `asset_path`, `dispatcher_name`, `params` | Set signature |
| `set_function_params` | `asset_path`, `function_name`, `inputs`?, `outputs`? | Set signature |
| `implement_interface` / `remove_interface` | `asset_path`, `interface_class` | Add/remove interface |
| `scaffold_interface_implementation` | `asset_path`, `interface_class` | Add + create stubs |
| `reparent_blueprint` | `asset_path`, `new_parent_class` | Change parent |

### Node & Pin (7)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `add_node` | `asset_path`, `node_type`, `graph_name`?, `position`? (alias `pos`), `replication`?, `reliable`? | Add node. No `position` → placed in clear space beside existing nodes (empty graph → [0,0]); response has chosen position + `position_source` (`auto`/`explicit`). Auto-placed nodes are NOT `auto_layout new_only` candidates — use `layout_mode:"all"` to fold them into the flow |
| `remove_node` | `asset_path`, `node_id`, `graph_name`? | Remove node |
| `connect_pins` | `asset_path`, `source_node`, `source_pin`, `target_node`, `target_pin`, `graph_name`? | Wire pins (case-insensitive). Node ids are unique per-graph, not per-BP — if one exists in several graphs you get an error naming them, pass `graph_name` |
| `disconnect_pins` | `asset_path`, `node_id`, `pin_name` | Break connections |
| `set_pin_default` | `asset_path`, `node_id`, `pin_name`, `value` | Set default |
| `set_node_position` | `asset_path`, `node_id`, `position` | Move to [x,y] |
| `promote_pin_to_variable` | `asset_path`, `node_id`, `pin_name`, `variable_name`? | Pin to member var |

#### `add_node` Types (~25)

| node_type | Extra Params | Aliases/Notes |
|-----------|-------------|-------|
| `CallFunction` | `function_name`, `target_class`? (aliases `function_class`, `member_class`) | `call`, `function`. `target_class` also takes a **Blueprint**: asset path, `_C` class path/name, or bare BP name. Omitted → a function on this BP binds as a self member; else all loaded classes are searched (Widget BPs prefer UWidget-derived owners, so `SetVisibility` hits the widget not a random engine class) |
| `VariableGet`/`VariableSet` | `variable_name` | `get`/`set` |
| `CustomEvent` | `event_name`, `replication`?, `reliable`? | `event`. Server/client/multicast RPC |
| `Branch` / `Sequence` | — | |
| `MacroInstance` | `macro_name`, `macro_blueprint`? | `macro` |
| `SpawnActorFromClass` | `actor_class` | `spawn`, `spawn_actor`, `SpawnActor` (bare `SpawnActor` is aliased on purpose -- the legacy K2Node it would otherwise hit crashes the editor) |
| `DynamicCast` | `cast_class` | `cast` |
| `Self` / `Return` | — | |
| `MakeStruct` / `BreakStruct` | `struct_type` | |
| `SwitchOnEnum` / `SwitchOnInt` / `SwitchOnString` | `enum_type`? (aliases `enum`, `enum_path`) | `enum_type` takes a short name, `E`-prefixed name, `/Script` path, or a **UserDefinedEnum** asset path (`/Game/Enums/EMyEnum.EMyEnum`) — loaded on demand |
| `FormatText` | `format`? | `"Hello {Name}"` creates arg pins |
| `MakeArray` | `num_entries`? | |
| `Select` / `ForEachLoop` / `ForLoop` / `ForLoopWithBreak` | — | |
| `DoOnce` / `FlipFlop` / `Gate` | — | Engine macros |
| `IsValid` / `Delay` / `RetriggerableDelay` | — | |
| `ComponentBoundEvent` | `component_name`, `delegate_property_name` | "+OnClicked" event entry. Rejects duplicate (component, delegate) BP-wide. Component must be SCS or UMG widget; delegate must be `BlueprintAssignable` multicast on the component class |
| `AddDelegate` | `delegate_property_name`, `target_class`? | "Bind Event to..." for `BlueprintAssignable` multicast. Defaults to self-context (BP's class); `target_class` accepts bare or prefixed forms |
| `RemoveDelegate` | `delegate_property_name`, `target_class`? | "Unbind Event from..." — removes one previously bound event. Same params as `AddDelegate` |
| `ClearDelegate` | `delegate_property_name`, `target_class`? | "Unbind all Events from..." — clears every bound listener. Same params as `AddDelegate` |
| `CallDelegate` | `delegate_property_name`, `target_class`? | "Call ..." — broadcasts a BP-resident multicast delegate to all listeners. Spawned node has one input pin per delegate signature parameter |
| *(any UK2Node_ class)* | — | Generic fallback |

### Compile & Create (6)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `compile_blueprint` | `asset_path` | Errors include node_id + graph_name |
| `validate_blueprint` | `asset_path` | Lint: unused vars, disconnected nodes |
| `create_blueprint` | `save_path`, `parent_class`, `blueprint_type`? | Create new BP |
| `duplicate_blueprint` | `asset_path`, `new_path` | Duplicate |
| `get_dependencies` | `asset_path`, `direction`? | Asset deps |
| `save_asset` | `asset_path` | Save to disk |

### Timeline (4)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `add_timeline` | `asset_path`, `timeline_name`?, `auto_play`?, `loop`? | Create timeline |
| `get_timeline_data` | `asset_path`, `timeline_name`? | Read tracks, keys |
| `add_timeline_track` | `asset_path`, `timeline_name`, `track_name`, `track_type`? | float/vector/event/color track. Registers the display track + reconstructs the Timeline node, so the output pin appears and is wirable |
| `set_timeline_keys` | `asset_path`, `timeline_name`, `track_name`, `keys` | `[{time, value, interp_mode?}]` |

### Struct, Enum & DataTable (11)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `create_user_defined_struct` | `save_path`, `fields` | `[{name, type, default_value?}]`. Reports `placeholder_field` + `placeholder_note` — engine seeds every new struct with one member |
| `get_struct_fields` | `asset_path` | Schema in declaration order: `name` (display name the other field actions target), `type` (writer grammar, full `map:K:V`), `guid`, `var_name`, `default_value`, `tooltip`. Never-named seeded member flagged `placeholder` |
| `add_struct_field` | `asset_path`, `name`, `type`, `default_value`?, `after`?, `skip_save`? | Append (or insert after a field). Recompiles struct; breaking assets listed in `dependents`, NOT recompiled. Name colliding with the placeholder is refused with the recipe |
| `remove_struct_field` | `asset_path`, `name`, `skip_save`? | Remove. Refuses the last field (struct can't be empty). Recompile drops the member from every BP that breaks it — audit `dependents` first |
| `rename_struct_field` | `asset_path`, `name`, `new_name`, `skip_save`? | GUID kept → Break/Make links survive. Case-only rename refused |
| `set_struct_field_type` | `asset_path`, `name`, `type`, `skip_save`? | MIGRATION: default cleared, old-type pins on Break/Make disconnected |
| `create_user_defined_enum` | `save_path`, `values` | `["Value1", "Value2"]` |
| `create_data_table` | `save_path`, `row_struct` | DataTable for struct |
| `create_data_asset` | `save_path`, `class_name`, `properties`?, `save`?, `strict`? | Raw UObject (DataAssets, MPCs). **`properties`** dict initializes UPROPERTYs via reflection (FVector/FRotator/FTransform/FLinearColor/FGameplayTag/FKey/enum-by-name/asset-path/arrays). Alias: `editor.create_data_asset`. |
| `add_data_table_row` | `asset_path`, `row_name`, `values` | `{column: value}`. UserDefinedEnum fields accept the enum's display/authored name (not just the int index). |
| `get_data_table_rows` | `asset_path`, `row_name`? | Read rows |

### Datasets — DataTable / CurveTable / StringTable read+edit (17)

Schema-inline-with-data: reads return the row schema (field names, types, enum values via the reflection walker) so you never guess names. `dry_run`/`strict` on writes validate before mutating.

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `read_data_table` / `describe_data_table_schema` | `asset_path`, `row_name`? / `include_schema`? | Read rows+inline schema / schema only. `import_text_form` for a TMap field is the **positional** `((K,V))` the engine actually parses — not `((Key=..,Value=..))` |
| `set_data_table_rows` | `asset_path`, `rows[]`, `dry_run`?, `strict`?, `save`? | Bulk upsert/add/update rows, one transaction. Array/map/set fields take JSON (array / object) OR the `import_text_form` string from the schema, e.g. map `((Visible,(R=1,G=1,B=1,A=1)))`. Same for `set_property_at_path` + `seed_data_asset` |
| `remove_` / `rename_` / `duplicate_data_table_row` | `asset_path`, `row_name` / `old_name`+`new_name` / `source_row`+`new_name` | Row lifecycle |
| `export_data_table` / `import_data_table` | `asset_path`, `format`?(json/csv), `text`(import), `mode`("replace") | Whole-table text round-trip (import REPLACES all rows) |
| `read_curve_table` | `asset_path`, `row_name`? | Read curves (rich/simple) |
| `set_curve_table_keys` | `asset_path`, `row_name`, `keys[]`, `mode`?, `interp_mode`? | Write curve keys (first add locks rich vs simple) |
| `add_` / `remove_` / `rename_curve_table_row` | `asset_path`, `row_name` / `old_name`+`new_name` | Curve-row lifecycle |
| `read_string_table` / `set_string_table_entries` / `remove_string_table_entry` | `asset_path`, `entries[]` / `key` | StringTable key→source CRUD. Bounded read-only inspection (cultures, table listing, paginated keys, validation) is the `localization` namespace: `list_cultures`, `list_string_tables`, `get_string_table`, `validate_string_table` |
| `seed_data_asset` | `save_path`, `class_name`, `tree`, `dry_run`?, `strict`? | Create DataAsset + populate from nested tree in one call |

**Destinations** (`create_user_defined_struct` / `_enum`, `create_data_table`, `create_data_asset`,
`seed_data_asset`): `save_path` is validated before any registry lookup or package creation.
`//Game/...` and other malformed paths now return a normal action error instead of asserting inside
`CreatePackage`. `seed_data_asset dry_run:true` validates the path too, so a bad path errors rather
than returning a dry-run report. Object-path form `/Game/Foo/DA_Bar.DA_Bar` is accepted and
normalised (only when the name after the `.` matches the asset name).

### Build from Spec (1)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `build_blueprint_from_spec` | `asset_path`, `graph_name`?, `variables`?, `components`?, `nodes`, `connections`?, `pin_defaults`?, `auto_compile`? | One-shot declarative builder |

Nodes use spec IDs (e.g., `"id": "evt"`) mapped to real IDs in connections/pin_defaults.
- `type:"event"` + parent-class `event_name` → native override (`K2Node_Event`, `is_override:true`). Accepts `ReceiveActorBeginOverlap`, `ActorBeginOverlap`, aliases `beginplay`/`tick`/`begin_overlap`/`hit`. Existing override reused (`reused:true`); disabled ghost default nodes replaced. No match → CustomEvent
- `type:"OverrideEvent"` = override only (error if parent has no such event). `type:"CustomEvent"` = never overrides
- `type:"ComponentBoundEvent"` + `component_name` + `delegate_property_name` (e.g. `OnComponentBeginOverlap`) → "On Component Begin Overlap (Box)"
- `components[].parent` may name inherited comps: native (`Mesh`, `CapsuleComponent`, `CharacterMesh0`) or parent-BP SCS. Response `parent_source`: `scs`/`cdo_native`/`inherited_scs`

### Graph Export (3)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `export_graph` | `asset_path`, `graph_name`? | Export to JSON (build_from_spec compatible) |
| `copy_nodes` | `source_asset`, `source_graph`, `node_ids`, `target_asset`, `target_graph` | Copy via T3D |
| `duplicate_graph` | `asset_path`, `graph_name`, `new_name` | Duplicate within BP |

### Diff, Template, Layout, Batch, Events (11)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `compare_blueprints` | `asset_path_a`, `asset_path_b` | Structural diff |
| `list_templates` | — | Available templates |
| `apply_template` | `template_name`, `asset_path`, `params`? | Apply template |
| `auto_layout` | `asset_path`, `graph_name`?, `layout_mode`?, `formatter`? | Auto-arrange. Modes: `all` (default) / `new_only` (nodes at 0,0 or piled on another; hand-placed + `add_node` auto-placed left alone) / `selected` (`node_ids`). Formatter: `shovel`/`blueprint_assist` |
| `add_event_node` | `asset_path`, `event_name`, `replication`?, `reliable`? | Override/custom event with RPC. Same name resolution as spec `type:"event"`; errors on existing override (ghost defaults replaced) |
| `add_comment_node` | `asset_path`, `text`, `node_ids`?, `color`? | Comment box |
| `batch_execute` | `asset_path`, `operations`, `compile_on_complete`?, `graph_name`? | Multiple ops, one round-trip. `graph_name` = default graph for every op; per-op `graph_name` wins. Omit it and ops hit the EventGraph |
| `add_nodes_bulk` | `asset_path`, `nodes` (with `temp_id`) | Place multiple, returns ID map |
| `connect_pins_bulk` | `asset_path`, `connections` | Wire multiple |
| `set_pin_defaults_bulk` | `asset_path`, `defaults` | Set multiple defaults |

## Common Workflows

### Build from Spec (one call)
```
blueprint_query({ action: "build_blueprint_from_spec", params: {
  asset_path: "/Game/Test/BP_Door",
  nodes: [
    {"id": "evt", "type": "CustomEvent", "event_name": "OnInteract", "position": [0, 0]},
    {"id": "print", "type": "CallFunction", "function_name": "PrintString", "position": [300, 0]}
  ],
  connections: [{"source": "evt", "source_pin": "Then", "target": "print", "target_pin": "execute"}],
  pin_defaults: [{"node_id": "print", "pin_name": "InString", "value": "Door opened!"}],
  auto_compile: true
}})
```

### Native + component events from spec (Character parent)
```
blueprint_query({ action: "build_blueprint_from_spec", params: {
  asset_path: "/Game/Test/BP_Pickup",
  components: [{"name": "Trigger", "class": "BoxComponent", "parent": "Mesh"}],   // inherited native parent
  nodes: [
    {"id": "ov",  "type": "event", "event_name": "ActorBeginOverlap"},             // ReceiveActorBeginOverlap override
    {"id": "cb",  "type": "ComponentBoundEvent", "component_name": "Trigger",
     "delegate_property_name": "OnComponentBeginOverlap"},
    {"id": "p1",  "type": "CallFunction", "function_name": "PrintString"},
    {"id": "p2",  "type": "CallFunction", "function_name": "PrintString"}
  ],
  connections: [
    {"source": "ov", "source_pin": "then", "target": "p1", "target_pin": "execute"},
    {"source": "cb", "source_pin": "then", "target": "p2", "target_pin": "execute"}
  ],
  auto_compile: true
}})
```
Components are created before nodes, so a spec component can be bound in the same call.

### Server RPC
```
blueprint_query({ action: "add_node", params: {
  asset_path: "/Game/BP_Player", node_type: "CustomEvent",
  event_name: "ServerTakeDamage", replication: "server", reliable: true
}})
```

### Input events & gameplay glue

Beginner "make a game" input + framework wiring. Input **assets** (Input Action / Mapping Context, key mappings) are a separate namespace — see [unreal-input](../unreal-input/SKILL.md). The **event nodes** and glue are `add_node` here:

- **Enhanced Input event:** `add_node({ node_type: "UK2Node_EnhancedInputAction" })` — the `EnhancedInputAction IA_x` event. Bind its `InputAction` (set the property + reconstruct, or `unreal-python` if the generic path leaves it unbound).
- **Raw key event:** `add_node({ node_type: "UK2Node_InputKey" })` — a specific keyboard/mouse event (e.g. Left Mouse Button). The FPS beginner tutorials use these instead of Enhanced Input.
- **GameMode Default Pawn:** set on the GM Blueprint CDO — `set_cdo_property({ property_name: "DefaultPawnClass", value: "/Game/BP_Player.BP_Player_C" })`; select the GM per-level via World Settings → GameMode Override.
- **PlayerController input mode:** `add_node` CallFunction `SetInputModeGameOnly` / `SetInputModeUIOnly` + `SetShowMouseCursor` on the controller.
- **Win/lose scan:** `add_node` CallFunction `GetAllActorsOfClass` → `Length`; compare to score.
- **Spawn + attach a weapon:** `add_node({ node_type: "SpawnActorFromClass" })` then `AttachComponentToComponent` (socket name, `SnapToTarget`).
- **Projectile:** no projectile action — add a `ProjectileMovementComponent` with `add_engine_component_typed({ bp_path, component_type: "ProjectileMovementComponent", component_name: "Projectile" })`, set `InitialSpeed`/`MaxSpeed` on the component.

## Rules

- Pin names are case-insensitive. Wrong names show available pins in error.
- `find_variable_references` defaults `include_inherited: true` — a deletion audit must over-report. Pass `false` only to scope strictly to this Blueprint's own class; a `0` from the narrow scope does **not** mean the variable is unused.
- `auto_layout`: `formatter` is `auto` / `blueprint_assist` / `shovel` (built-in Sugiyama), returning `formatter_used`. Same vocabulary in every namespace; `monolith`, `builtin` and `default` are all rejected.
- Compile errors include `node_id` + `graph_name` for targeted debugging.
- Any `UK2Node_` subclass name works as `node_type` (generic fallback, unconfigured). Exception: `K2Node_Event` is refused — use `event`/`OverrideEvent` + `event_name`.
- Use `get_graph_summary` first, then `get_graph_data` with `node_class_filter` for specifics.
- Always compile after structural changes.
