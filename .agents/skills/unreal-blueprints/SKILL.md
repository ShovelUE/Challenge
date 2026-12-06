---
name: unreal-blueprints
description: Use when working with Unreal Engine Blueprints via Shovel MCP — reading, creating, modifying, compiling Blueprints. Covers variables, components, functions, nodes, pins, interfaces, graph management, DataTables, structs, enums, templates, layout, timelines, level blueprints, CDO properties, and graph export/import. Triggers on Blueprint, BP, event graph, node, variable, function graph, component, compile, interface, DataTable, struct, enum, template, layout, timeline, level blueprint, CDO.
---

# Unreal Blueprint Workflows

**154 actions** via `blueprint_query()`. Discover: `shovel_discover({ namespace: "blueprint" })`

## v0.18.1 additions

- **Cross-class property access:** `add_property_access` (foreign-class VariableGet/Set, binds external member) and `add_property_access_node` (GENUINE thread-safe `UK2Node_PropertyAccess` — use this inside AnimBP `BlueprintThreadSafeUpdateAnimation` to avoid "not thread-safe" errors); re-point one with `set_property_access_path`.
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
| `get_graph_data` | `asset_path`, `graph_name`, `node_class_filter`?, `node_ids`?, `measure`? | Full topology: pins (`is_reference`/`is_const` only when true), connections, positions. Resolves nested graphs by name; reports `graph_type` + `parent_graph`. Each node `size` [w,h]; `size_source` `measured`/`estimated`. `measure`: `auto` (default; measure only if graph tab already open) / `true` (opens graph in BP editor, measures; each pin gets `offset` [x,y] = wire attach point rel. to node: left edge inputs, right edge outputs, row centre) / `false`. Estimate = 300 wide, 50+24/pin row — real Get ≈132×38. `measure` takes bool or string. `node_ids` (string/array) limits output to those nodes; missing → `unknown_node_ids[]` |
| `get_variables` | `asset_path` | Variables with types, defaults, replication. Types use the writer grammar (full `map:K:V`), feed straight back into `add_variable` |
| `get_execution_flow` | `asset_path`, `graph_name`, `entry_point` | Trace execution wires |
| `search_nodes` | `asset_path`, `query` | Find by class/name/title + input-pin default values (finds string-bound callers e.g. `SetTimerByFunctionName`). Recurses into composites, macro internals, interface graphs. Hits report `matched_pin` |
| `find_variable_references` | `asset_path`, `variable_name`, `include_inherited`? (**default true**) | Every Get/Set/PropertyAccess of a member variable, across all graphs incl. composites + interface graphs. Each hit: `graph`, `graph_type`, `parent_graph`, `node_id`, `access` (`read`/`write`/`other`) + a `summary` roll-up. Member variables only — locals are out of scope |
| `get_components` | `asset_path` | Component hierarchy |
| `get_component_details` | `asset_path`, `component_name` | Full property dump, read from THIS Blueprint (not the native parent's constructor defaults). `source`: `scs` (BP-added) / `cdo_native` (C++ parent) / `ich_override` (override of parent-BP comp) / `inherited_scs` / `parent_cdo_fallback`; `note` carries caveats. Aliases: Mesh, Capsule, Movement, Root |
| `get_functions` | `asset_path` | Functions with I/O (each param `is_reference`, `is_const`), metadata |
| `get_event_dispatchers` | `asset_path` | Dispatchers with pins (`is_reference`, `is_const`) |
| `get_parent_class` | `asset_path` | Parent, type, status |
| `get_interfaces` | `asset_path` | Implemented interfaces |
| `get_construction_script` | `asset_path` | Construction script data |
| `get_node_details` | `asset_path`, `node_id`, `graph_name`? | Full pin dump. Per pin: `default_value` / `default_object` / `default_text` (Text pins only carry the last); `is_reference`/`is_const` when true |
| `search_functions` | `query`, `class_filter`?, `pure_only`?, `limit`? | Find BP-callable functions |
| `get_interface_functions` | `interface_class` | Interface required functions |
| `get_function_signature` | `asset_path`, `function_name` | Inputs, outputs (each `is_reference`, `is_const`; native from `CPF_ReferenceParm`/`CPF_ConstParm`), flags |
| `get_blueprint_info` | `asset_path` | Comprehensive overview |
| `get_event_dispatcher_details` | `asset_path`, `dispatcher_name` | Signature (`is_reference`, `is_const`) + referencing nodes |

### CDO (3)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `get_cdo_properties` | `asset_path`, `category_filter`?, `property_names`?, `name_pattern`?(alias `name_filter`), `owner_class_filter`?, `exclude_categories`?, `include_parent_defaults`? | Read UPROPERTY defaults. Filter to cut tokens: `property_names` exact (case-insens.) → unreturned names in `missing_property_names`; `name_pattern`/`owner_class_filter` substring; `exclude_categories` exact. `deprecated:true` (+ `deprecation_message`) = dead storage, engine no longer reads it |
| `set_cdo_property` | `asset_path`, `property_name`, `value`, `allow_deprecated`? | Write CDO property (ImportText). Replaces the whole top-level value. Deprecated property → error w/ engine's replacement hint unless `allow_deprecated` |
| `set_property_at_path` | `asset_path`, `path`, `value`, `dry_run`?, `strict`?, `create_missing_keys`?, `new_element_value`?, `allow_external`?, `save`?, `allow_deprecated`? | Write ONE leaf deep inside a struct/array/map. Path is dotted+bracket: `Standing.Gaits[Jog].Starts.Forward` — `.`=struct member (or member of the object a ref points at, e.g. `Source.Nodes[3].Prop`), `[N]`=array index, `[Key]`=map key (enum name/int/FName resolve through the map key grammar), `[@ObjName]` / `[@class=ClassName]`=unique element of an object-ref array. Siblings untouched. Reaches `EditDefaultsOnly` fields the editor blocks on saved instances. `create_missing_keys` adds an absent map key (default errors); leaf-only create leaves the entry's other fields default → `defaulted_fields` + warning, pass `new_element_value` (ImportText or JSON for the whole entry) to init it first. Writes into objects outside the asset's package refused unless `allow_external` (dry run lists `external_objects`). `dry_run` reports the live value as `current`, honours `create_missing_keys`, never mutates. `strict` rejects partly-numeric text (`'abc'` for float). `save` failure → `saved:false` + `save_error`, edit kept in memory. Path through a deprecated member → refused w/ engine's hint (`allow_deprecated` overrides). InputMappingContext: top-level `Mappings` is dead since 5.7, rows live at `DefaultKeyMappings.Mappings[i]`; new row = `input.add_key_mapping` |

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
| `set_component_property` | `asset_path`, `component_name`, `property_name`, `value`, `save?` | Set via text import. Parent-BP components get an ICH override on THIS BP (parent untouched). Returns `source` (`scs`/`cdo_native`/`ich_override`), `applied` (alias `persisted`; false = equalled inherited default, override pruned on compile — IN MEMORY only), `saved` (pass `save:true` to write to disk), `propagated_instances` (placed actors still at the old default get the new value; per-instance overrides kept) |
| `duplicate_component` | `asset_path`, `component_name`, `new_name`? | Duplicate |
| `swap_component_class` | `asset_path`, `component_name`, `new_class`, `allow_unrelated`? (false), `include_child_blueprints`? (true), `preserve_level_instances`? (false), `save`? (false) | Change SCS comp class in place. Keeps var name/GUID/children/socket/graph refs. Copies designer changes (delta vs OLD class defaults), rest = new class defaults. `asset_path` = declaring BP (child BP → error naming parent). Child-BP ICH overrides rebuilt (loaded or not) + all compiled. Rejects native comps, `DefaultSceneRoot`, scene↔non-scene, non-subclass unless `allow_unrelated`. `new_class`: `SkeletalMeshComponent` / `/Script/Engine.X` / BP comp path. Placed actors lose per-instance comp values on reinstance → `preserve_level_instances:true` or dump/restore. `save:true` saves BP + children, errors on compile errors or failed save (swap stays in memory). Returns `class_applied`, `guid_preserved`, `template_non_default_properties`, `compiled`, `child_blueprints[]` `{override_status: migrated / pruned_identical_to_parent / class_mismatch}`, `level_instances[]`, `warnings`. Stop PIE first |
| `dump_instance_component_values` | `actor`, `component_name`? | Placed actor (label / name / full path, editor world): per-instance comp overrides = editable props differing from archetype, as export text. `values` `{comp: {prop: text}}` + `components[]` with `skipped` (`instanced_subobject`, `static_array`, `edit_const`, `disable_edit_on_instance`). UCS-created comps noted, not dumped |
| `restore_instance_component_values` | `actor`, `values`, `component_name`? | Re-apply a dump (`values` field or whole dump response; JSON string ok). Imports all, reruns construction script once, reads back live comp. `applied[]`, `skipped[]`, `failed[]` (`did_not_persist` = construction script sets it). Dirties level, no save |

### Graph Management (18)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `add_function` | `asset_path`, `name`, `is_pure`?, `is_const`?, `is_static`?, `call_in_editor`?, `access`?, `category`?, `description`?, `replication`?, `reliable`?, `prototype_class`?+`prototype_function`? | Create function. Params: `set_function_params`, or seed from a prototype UFunction (copies names/types/ref/const exactly; `prototype_function` may be full `/Script/Mod.Class:Fn`). Unresolved prototype → error, BP untouched. Response `prototype`, `params[]` `{name, direction, type, is_reference, is_const}` |
| `set_function_flags` | `asset_path`, `function_name`, `is_pure`?, `is_const`?, `is_static`?, `call_in_editor`?, `access`?, `category`?, `description`? | Change flags on EXISTING function; only passed params change (≥1 required). `access`: Public/Protected/Private. `""` clears category/description. `is_pure` toggle rebuilds call sites in all loaded BPs (`call_sites_reconstructed`, `call_sites[]`; exec links on them drop) — recompile dependents. No function graph → CustomEvent fallback, `call_in_editor` only. Returns `node_kind`, `changed[]`, resulting state |
| `remove_function` / `rename_function` | `asset_path`, `name` / `old_name`+`new_name` | Remove/rename. Rename keeps flags; errors if `new_name` used by any graph (function/macro/event graph/dispatcher) |
| `add_event_graph` | `asset_path`, `name` | New empty event graph page. Target via `graph_name` in `add_node`/`add_event_node`/`batch_execute`. Errors on libraries/interfaces + name collision |
| `add_macro` / `remove_macro` / `rename_macro` | `asset_path`, `name`/`macro_name` | Macro CRUD. Rename collision rules same as `rename_function` |
| `add_event_dispatcher` / `remove_event_dispatcher` | `asset_path`, `name`/`dispatcher_name` | Dispatcher CRUD. Creates/removes the multicast delegate member var too, so `CallDelegate`/`AddDelegate` can bind after a compile |
| `set_event_dispatcher_params` | `asset_path`, `dispatcher_name`, `params` | Set signature. `params[]` `{name, type, is_reference?, is_const?}` |
| `set_function_params` | `asset_path`, `function_name`, `inputs`?, `outputs`? | Add params (appends; remove/reorder → next rows). `inputs[]` `{name, type, is_reference?, is_const?}` — `is_const` needs `is_reference` (`const FFoo&`); flags on `outputs` → error. No function graph of that name → falls back to a CustomEvent with that name in any event graph (`inputs` = event params, `outputs` rejected, delegate-bound event rejected). Rebuilds entry + every result node + call sites in all loaded BPs → `call_sites_reconstructed`, `call_sites[]` `{blueprint, graph, node_id}` (same on remove/reorder). Response `node_kind`: `function`/`custom_event` |
| `remove_function_params` | `asset_path`, `function_name`, `names` | Remove inputs/outputs (CustomEvent fallback). Unknown name → error, nothing changed. Links on removed pins (inside fn + call sites in all loaded BPs) broken first → `links_broken[]` `{node_id, pin, linked_node, linked_pin}`; split struct pins: links on sub-pins broken too. Call sites rebuilt, stale orphan pins dropped. Unloaded BPs refresh on their own compile. Delegate-bound event / override → error |
| `reorder_function_params` | `asset_path`, `function_name`, `inputs`?, `outputs`? | New order; each list = every name of that direction once (else error w/ current order). Links + defaults kept. Call sites in all loaded BPs rebuilt. Response `params[]` |
| `implement_interface` / `remove_interface` | `asset_path`, `interface_class` | Add/remove interface |
| `scaffold_interface_implementation` | `asset_path`, `interface_class` | Add + create stubs |
| `reparent_blueprint` | `asset_path`, `new_parent_class` | Change parent |

### Node & Pin (13)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `add_node` | `asset_path`, `node_type`, `graph_name`?, `position`? (alias `pos`), `replication`?, `reliable`? | Add node. No `position` → placed in clear space beside existing nodes (empty graph → [0,0]); response has chosen position + `position_source` (`auto`/`explicit`). Auto-placed nodes are NOT `auto_layout new_only` candidates — use `layout_mode:"all"` to fold them into the flow |
| `remove_node` | `asset_path`, `node_id`, `graph_name`? | Remove node |
| `connect_pins` | `asset_path`, `source_node`, `source_pin`, `target_node`, `target_pin`, `graph_name`? | Wire pins (case-insensitive; source resolved among outputs, target among inputs first — same-name in/out pins OK). Node ids are unique per-graph, not per-BP — if one exists in several graphs you get an error naming them, pass `graph_name` |
| `disconnect_pins` | `asset_path`, `node_id`, `pin_name` | Break connections |
| `split_pin` | `asset_path`, `node_id`, `pin_name`, `pin_direction`?, `graph_name`? | Split unlinked struct pin → member pins (Vector → `<Pin>_X/_Y/_Z`); default carries over. `pin_direction` (`input`/`output`) picks between same-named in/out pins (also on `recombine_pin`, `remove_pin`). Response `sub_pins[]` `{name, type, direction}`. Linked / non-struct / container / no exposed members → error |
| `recombine_pin` | `asset_path`, `node_id`, `pin_name`, `pin_direction`?, `break_links`? (false), `graph_name`? | Undo split. `pin_name` = original struct pin or any sub-pin. Linked sub-pins → error naming them, unless `break_links:true` (→ `links_broken`) |
| `add_pin` | `asset_path`, `node_id`, `count`? (1, max 32), `graph_name`? | "Add pin" on variadic nodes (math/bool ops, Append, Sequence, Select, MultiGate, Make Array/Set/Map) → `A*B*C` in one node. Switch on Int/String/Name → adds case outputs (enum/tag switch → error). Response `pins_added[]` (diffed by name+direction, so Select's node rebuild reports only the new pin), `capped:true` if node hit its limit. Other nodes → error |
| `remove_pin` | `asset_path`, `node_id`, `pin_name`, `pin_direction`?, `graph_name`? | Remove an added pin (links broken). Sequence/MultiGate: exec outputs, min 2, later pins renumber (`then_2`→`then_1`). Select: last option only. Switch on Int/String/Name: a case output or `Default` (Int: last case only); enum switch: `Default` only. Other nodes: top-level input pins only — output / split sub-pin → error. Fixed pin / at minimum → error. Response `pins[]` remaining |
| `set_pin_default` | `asset_path`, `node_id`, `pin_name`, `value` | Set default via K2 schema — value the pin type rejects = error. Text pins: plain string / `INVTEXT("..")` / `NSLOCTEXT(..)`. Object/class pins: asset or class path. Clear object/class/interface/soft pin to None: `value` `""`, `"None"` or `"null"`. Returns read-back `default_value` / `default_object` / `default_text`, `cleared` |
| `set_node_position` | `asset_path`, `node_id`, `position` | Move to [x,y] |
| `promote_pin_to_variable` | `asset_path`, `node_id`, `pin_name`, `variable_name`? | Pin to member var |
| `add_property_access_node` | `asset_path`, `path[]`, `graph_name`?, `context_id`?, `position`? | Real thread-safe `UK2Node_PropertyAccess`. `path[0]` = member/function on access root; then struct field internal names (GUID-suffixed for UDS). Returns `node_id`, `value_pin_id`; `warning` if `Value` didn't resolve |
| `set_property_access_path` | `asset_path`, `node_id`, `path[]`, `graph_name`?, `node_guid`? | Re-point EXISTING Property Access node in place; searches nested graphs (state/transition). Keeps `Value` links where reconstruct can. Returns `old_path`, `path`, `value_pin_id`, `value_link_count`; ambiguous `node_id` → error listing graphs+guids |

#### `add_node` Types (~25)

| node_type | Extra Params | Aliases/Notes |
|-----------|-------------|-------|
| `CallFunction` | `function_name`, `target_class`? (aliases `function_class`, `member_class`) | `call`, `function`. `target_class` also takes a **Blueprint**: asset path, `_C` class path/name, or bare BP name. Omitted → a function on this BP binds as a self member; else all loaded classes are searched (Widget BPs prefer UWidget-derived owners, so `SetVisibility` hits the widget not a random engine class) |
| `VariableGet`/`VariableSet` | `variable_name` | `get`/`set`. Name resolves local var → function input (Get of an input param, one per consumer) → member |
| `CustomEvent` | `event_name`, `replication`?, `reliable`?, `params`? \| `signature_from_delegate`? | `event`. Server/client/multicast RPC. `params:[{name,type}]` (strict type parse, same grammar as `add_variable`) OR `signature_from_delegate:{delegate_property_name, target_class?}` (copies a multicast delegate's params via engine `CreateFromFunction`; `target_class` default = this BP) — mutually exclusive. Response echoes `params` |
| `Branch` / `Sequence` | — | |
| `MacroInstance` | `macro_name`, `macro_blueprint`? | `macro` |
| `CreateWidget` | `widget_class` (`/Game/UI/WBP_X`, `…WBP_X_C`, or class name) | `create_widget`. Sets the class + types ReturnValue, adds expose-on-spawn pins (WBP must be compiled). Not `CallFunction` — `WidgetBlueprintLibrary::Create` is internal-only |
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
| `ActorBoundEvent` | `actor_name`, `delegate_property_name` | **Level BP only** (`asset_path:"$current"`/map path). Event bound to a placed actor's delegate, e.g. `OnActorBeginOverlap` → pins `OverlappedActor`, `OtherActor`. `actor_name` = label (ambiguous → error) or internal name. Event graph only. Duplicate (actor, delegate) rejected (error names existing node). Unknown delegate → error lists assignable ones. Aliases `actor_event`, `actor_bound_event`. Raw `K2Node_ActorBoundEvent`/any `K2Node_Event` subclass via generic fallback is refused |
| `ActorReference` | `actor_name` | **Level BP only**. "Reference to <Actor>" (`K2Node_Literal`), pure, one object output pin typed to actor class. Aliases `actor_ref`, `Literal` |
| `AddDelegate` | `delegate_property_name`, `target_class`? | "Bind Event to..." for `BlueprintAssignable` multicast. Defaults to self-context (BP's class); `target_class` accepts bare or prefixed forms |
| `RemoveDelegate` | `delegate_property_name`, `target_class`? | "Unbind Event from..." — removes one previously bound event. Same params as `AddDelegate` |
| `ClearDelegate` | `delegate_property_name`, `target_class`? | "Unbind all Events from..." — clears every bound listener. Same params as `AddDelegate` |
| `CallDelegate` | `delegate_property_name`, `target_class`? | "Call ..." — broadcasts a BP-resident multicast delegate to all listeners. Spawned node has one input pin per delegate signature parameter |
| *(any UK2Node_ class)* | — | Generic fallback |

### Event, Delegate, Async & Construct Nodes (5)

Pin ref = `{node, pin, graph?}` (also `node_id`/`pin_name`; a JSON string works too). Node-creating ones take `position`? `[x,y]` (else free slot, or below-left of the delegate node for `add_event_for_delegate`; `position_source:"auto"`).

| Action | Params | Notes |
|--------|--------|-------|
| `add_custom_event_input` | `asset_path`, `pin_name` (alias `name`, `param_name`), `node_id`? \| `event_name`?, `graph_name`?, `type`? \| `like_pin`?, `is_reference`? | Add one input to an existing CustomEvent. `type` = pin-type grammar (`float`, `struct:Vector`, `array:object:Actor`, `map:name:int`); `like_pin` copies an existing pin's type (ref/const dropped) — easiest for arrays/maps/structs. Exactly one of the two. Exec/wildcard, duplicate name, delegate-bound event → error. Rebuilds event + call sites in all loaded BPs → `added_pin`, `added_pin_type`, `call_sites[]` |
| `add_event_for_delegate` | `asset_path`, `node_id`, `pin_name`?, `graph_name`?, `event_name`?, `replace_existing`? (false) | Editor's "Create matching event": new CustomEvent with the delegate's signature, `OutputDelegate` wired to the delegate pin. Bind/Unbind/Assign node → its `Delegate` pin by default; any other node (e.g. `SetTimerByEvent`) → pass `pin_name` of a delegate input. Event graphs only. Linked pin → error unless `replace_existing` (→ `links_replaced`). Default name `<Delegate>_Event` (unique). BP dispatcher signature unresolved → compile first. Response `event_name`, `signature`, `connected` |
| `add_create_delegate_node` | `asset_path`, `function_name`, `graph_name`?, `delegate_pin`?, `target_object`? | "Create Event" node (`K2Node_CreateDelegate`) bound to a function/event. Links output → `delegate_pin` FIRST (supplies signature), then sets function, reads binding back. `target_object` = object output whose class owns the function (omit → self). Validates bindable + signature match; failure removes the node. No `delegate_pin` → `warning` (binding unvalidated, editor may clear it later). Response `selected_function`, `scope_class`, `signature` |
| `add_async_action_node` | `asset_path`, `factory_class` (alias `target_class`, `class`), `function_name`, `node_class`?, `graph_name`? | Async action node from a static factory returning a `UBlueprintAsyncActionBase` (e.g. `AsyncAction_*`; BlueprintInternalUseOnly OK). `node_class` = other `UK2Node_BaseAsyncTask` subclass (needed for non-AsyncActionBase proxies / `HasDedicatedAsyncNode`). Event graphs + macros only. Wrong name → error lists static factories. Response `proxy_class`, `factory_function` |
| `add_construct_object_node` | `asset_path`, `class` (alias `object_class`, `widget_class`), `kind`? (`construct_object`\|`create_widget`), `node_class`?, `node_id`?, `graph_name`? | Construct Object from Class / Create Widget with class set + expose-on-spawn pins built. `node_id` → retarget an existing ConstructObjectFromClass-family node instead (`created:false`, `position_source:"existing"`); unlinked stale spawn pins removed (`removed_orphan_pins`), linked ones kept + `warning` (`orphaned_spawn_pins`). Linked Class pin → error. Rejects classes the node won't build (abstract, deprecated, Actor/Component, not BlueprintType, `DontUseGenericSpawnObject` e.g. widgets → use `create_widget`). Response `class_to_spawn`, `spawn_pins[]` |

### Compile & Create (6)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `compile_blueprint` | `asset_path`, `save?` (false), `save_on_error?` (false) | Errors include node_id + graph_name. `save:true` saves only on a clean compile (→ `saved`, `save_error`); Level BP → saves owning map pkg (`saved_package`), untitled map → save_error |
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

### Datasets — DataTable / CurveTable / CurveFloat / StringTable read+edit (19)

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
| `get_curve_float_keys` | `asset_path` | Standalone `UCurveFloat` (FloatCurve unreachable from Python): `keys[]` `{time, value, interp_mode, tangent_mode, arrive/leave_tangent}`, `default_value`, pre/post infinity, ranges |
| `set_curve_float_keys` | `asset_path`, `keys[]`, `replace`?(true), `save`? | Write keys; all validated first. `interp_mode` linear/constant/cubic (default cubic), `tangent_mode` auto/smart_auto/user/break (user/break keep passed tangents). `replace:false` updates same-time keys (omitted `interp_mode`/`tangent_mode` keep key's current; passed tangents → user), adds rest (defaults). Undoable |
| `create_curve_asset` | `asset_path`, `curve_type`(`float`/`vector`/`linear_color`), `keys`?, `save`?(true) | New CurveFloat / CurveVector / CurveLinearColor, optional seed keys. Fails if asset exists |
| `get_curve_asset_keys` / `set_curve_asset_keys` | `asset_path`, `channel`?; set: `keys[]`, `replace`?, `save`? | Any curve asset type. Key `{time, value, channel?, interp?, tangent_mode?, arrive/leave_tangent?}`; `channel` = `value` (float), `x`/`y`/`z` (vector), `r`/`g`/`b`/`a` (color). For CurveFloat the `*_curve_float_keys` pair also works |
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
- `type:"event"` + parent-class `event_name` → native override (`K2Node_Event`, `is_override:true`). Accepts `ReceiveActorBeginOverlap`, `ActorBeginOverlap`, or alias (case-insens., `_` ok): BeginPlay→ReceiveBeginPlay, Tick→ReceiveTick, EndPlay→ReceiveEndPlay, BeginOverlap→ReceiveActorBeginOverlap, EndOverlap→ReceiveActorEndOverlap, Hit→ReceiveHit, Destroyed→ReceiveDestroyed, AnyDamage/PointDamage/RadialDamage→Receive*. Existing override reused (`reused:true`); disabled ghost default nodes replaced. No match → CustomEvent
- `type:"OverrideEvent"` = override only (error if parent has no such event). `type:"CustomEvent"` = never overrides
- CustomEvent nodes forward `params` / `signature_from_delegate` (see `add_node`)
- `type:"ComponentBoundEvent"` + `component_name` + `delegate_property_name` (e.g. `OnComponentBeginOverlap`) → "On Component Begin Overlap (Box)"
- Level BP (`asset_path:"$current"`): `type:"ActorBoundEvent"` + `actor_name` + `delegate_property_name`; `type:"ActorReference"` + `actor_name`
- `components[].parent` may name inherited comps: native (`Mesh`, `CapsuleComponent`, `CharacterMesh0`) or parent-BP SCS. Response `parent_source`: `scs`/`cdo_native`/`inherited_scs`
- Actor with no native root: the FIRST parentless entry becomes the SCS root and siblings inherit its scale. Scaled mesh first → declare `{name:"Root", class:"SceneComponent"}` first, or flag it `root:true` anywhere in the list (created first; scene comp, no `parent`; >1 `root:true` or root+parent → error, nothing built). Response `root_component` when confirmed; warning in `details` if a native/pre-existing root wins

### Graph Export (3)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `export_graph` | `asset_path`, `graph_name`? | Export to JSON (build_from_spec compatible) |
| `copy_nodes` | `source_asset`, `source_graph`, `node_ids`, `target_asset`, `target_graph` | Copy via T3D |
| `duplicate_graph` | `asset_path`, `graph_name`, `new_name` | Duplicate function/macro graph within BP (not event graphs — use `add_event_graph` + `copy_nodes`) |

### Diff, Template, Layout, Batch, Events (12)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `compare_blueprints` | `asset_path_a`, `asset_path_b` | Structural diff |
| `refresh_all_nodes` | `asset_path`, `compile`? (true) | Editor "Refresh All Nodes" (after class pin / component type change) + compile. Response `nodes_refreshed`, `orphan_pins[]` `{node_id, graph, pin}` (each = compile error until unlinked), `compile_success` (real verdict = `compile_result.success`; false on compile errors), `compile_result` |
| `list_templates` | — | Available templates |
| `apply_template` | `template_name`, `asset_path`, `params`? | Apply template |
| `auto_layout` | `asset_path`, `graph_name`?, `layout_mode`?, `formatter`? | Auto-arrange. Modes: `all` (default) / `new_only` (nodes at 0,0 or piled on another; hand-placed + `add_node` auto-placed left alone) / `selected` (`node_ids`). Formatter: `shovel`/`blueprint_assist`. `measure`? (built-in only, same values as `get_graph_data`): measured → real widths/heights + wires straightened by pin position; columns widen for wide nodes. Response `size_source` |
| `add_event_node` | `asset_path`, `event_name`, `replication`?, `reliable`?, `params`?, `signature_from_delegate`? | Override/custom event with RPC. `params`/`signature_from_delegate` as `add_node` CustomEvent (error if name resolves to an override). Same name resolution as spec `type:"event"`; errors on existing override (ghost defaults replaced) |
| `add_comment_node` | `asset_path`, `text`, `node_ids`?, `color`? | Comment box |
| `batch_execute` | `asset_path`, `operations`, `compile_on_complete`?, `graph_name`? | Multiple ops, one round-trip. `compile_on_complete` → `compile_success` (false on compile errors) + `compile_result`. `graph_name` = default graph for every op; per-op `graph_name` wins. Omit it and ops hit the EventGraph. Ops also include pin shape (`split_pin`, `recombine_pin`, `add_pin`, `remove_pin`, `refresh_all_nodes`) and `remove_function_params` / `reorder_function_params` |
| `add_nodes_bulk` | `asset_path`, `nodes` (with `temp_id`) | Place multiple, returns ID map |
| `connect_pins_bulk` | `asset_path`, `connections` | Wire multiple |
| `set_pin_defaults_bulk` | `asset_path`, `defaults` | Set multiple defaults |

## BP or C++? (routing rule)

- **Blueprint** (editor running): small gameplay glue, tuning, level scripting, prototypes, anything a designer will tweak → `build_blueprint_from_spec` (one call) + compile. No restart, instant iteration.
- **C++** (`unreal-cpp` + `build.run`): complex/hot-path logic, many nodes (>~40), math/loops, reusable base classes, anything needing source control diffs; also when the editor is closed. Header changes need UBT + restart (`build.launch_editor`).
- Tick logic: scale every per-frame change by `DeltaSeconds` (`Speed * DeltaSeconds`), else speed depends on FPS. Verify in PIE with `editor.run_console_command("t.MaxFPS 30")` then `144` — motion must match; reset `t.MaxFPS 0`. Prefer timers/timelines over Tick for non-continuous work.
- Hybrid default: C++ base class exposing `UPROPERTY(EditAnywhere, BlueprintReadWrite)` / `UFUNCTION(BlueprintCallable)`, BP child for values + art.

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

### Level BP win zone (trigger volume → next level)
```
// TriggerVolume placed in the open level, label "WinZone" (mesh.spawn_volume or editor)
blueprint_query({ action: "build_blueprint_from_spec", params: {
  asset_path: "$current",
  nodes: [
    {"id": "ov",   "type": "ActorBoundEvent", "actor_name": "WinZone", "delegate_property_name": "OnActorBeginOverlap"},
    {"id": "cast", "type": "DynamicCast", "cast_class": "Character"},      // or BP_Player
    {"id": "msg",  "type": "CallFunction", "function_name": "PrintString"},
    {"id": "go",   "type": "CallFunction", "function_name": "OpenLevel", "target_class": "GameplayStatics"}
  ],
  connections: [
    {"source": "ov",   "source_pin": "then",      "target": "cast", "target_pin": "execute"},
    {"source": "ov",   "source_pin": "OtherActor", "target": "cast", "target_pin": "Object"},
    {"source": "cast", "source_pin": "then",      "target": "msg",  "target_pin": "execute"},
    {"source": "msg",  "source_pin": "then",      "target": "go",   "target_pin": "execute"}
  ],
  pin_defaults: [{"node_id": "msg", "pin_name": "InString", "value": "You win!"},
                 {"node_id": "go",  "pin_name": "LevelName", "value": "Level2"}],
  auto_compile: true
}})
```
Actor ref for `SetActorHiddenInGame` etc.: `add_node({asset_path:"$current", node_type:"ActorReference", actor_name:"Door"})` → wire its output into `Target`. Save the map afterwards (level BP lives in the map package).

### Custom event bound to a dispatcher
```
// dispatcher with params (compile so the delegate property exists; skeleton also works)
blueprint_query({ action: "set_event_dispatcher_params", params: { asset_path: "/Game/BP_Door",
  dispatcher_name: "OnOpened", params: [{name:"Amount", type:"float"}, {name:"Who", type:"object:Actor"}] }})
// event with the dispatcher's exact signature
blueprint_query({ action: "add_node", params: { asset_path: "/Game/BP_Door", node_type: "CustomEvent",
  event_name: "HandleOpened", signature_from_delegate: { delegate_property_name: "OnOpened" } }})
// bind: AddDelegate.Delegate <- CustomEvent.OutputDelegate
blueprint_query({ action: "add_node", params: { asset_path: "/Game/BP_Door", node_type: "AddDelegate",
  delegate_property_name: "OnOpened" }})
blueprint_query({ action: "connect_pins", params: { asset_path: "/Game/BP_Door",
  source_node: "<event id>", source_pin: "OutputDelegate", target_node: "<bind id>", target_pin: "Delegate" }})
```
Explicit params instead: `params: [{name:"Amount", type:"float"}]`. A bound event's signature is locked (edit the dispatcher instead).
Shortcut after the AddDelegate node: `add_event_for_delegate({asset_path, node_id:"<bind id>"})` creates the matching event and wires it in one call.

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
