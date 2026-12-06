---
name: unreal-mvvm
description: Use when working with UE 5.5+ UMG Model-View-ViewModel via Shovel MCP — authoring view-model Blueprints, FieldNotify properties, binding widget properties to view-model fields, conversion functions, and binding/execution modes. Triggers on MVVM, ViewModel, view model, FieldNotify, UMVVMViewModelBase, BlueprintFieldNotify, INotifyFieldValueChanged, widget binding, UMG data binding, OneWayToDestination, TwoWay binding, ModelViewViewModel, UMVVMBlueprintView, UMVVMEditorSubsystem, GlobalViewModelCollection, conversion function.
---

# Unreal MVVM Workflows

**24 actions** via `mvvm_query({ action, params })`. Editor-only; mutations mark host WBP dirty. Needs engine-bundled `ModelViewViewModel` plugin (default-enabled). Discover: `shovel_discover({ namespace: "mvvm" })`.

## Key parameters

- `widget_blueprint` — WBP object path, e.g. `/Game/UI/WBP_HUD.WBP_HUD`.
- `viewmodel_class` — VM BP asset path (`/Game/UI/BP_PlayerVM.BP_PlayerVM`) or native class (`/Script/ModelViewViewModel.MVVMViewModelBase`). Must implement `INotifyFieldValueChanged`.
- `context_name` — VM accessor name on the widget (also the generated property).
- `binding_id` — GUID returned by `create_binding`.
- **Property-path spec** (used by `create_binding` / `list_available_conversion_functions`):
  ```
  { "kind": "view_model" | "widget" | "self",
    "context_name" | "context_id": "...",    // view_model
    "widget_name": "...",                    // widget
    "path": "FieldA.SubField.Leaf" }
  ```

## Typical workflow: create a VM and bind a string to a TextBlock

1. Author the VM asset: `mvvm.create_view_model_asset({ package_path: "/Game/UI/ViewModels", asset_name: "BP_PlayerVM" })`. Default parent is `UMVVMViewModelBase`.
2. Add a FieldNotify property: `mvvm.add_field_notify_property({ viewmodel_class: "/Game/UI/ViewModels/BP_PlayerVM.BP_PlayerVM", name: "PlayerName", type: "string" })`. Types: `bool`, `byte`, `int`, `int64`, `float`/`double`, `name`, `string`, `text`, or `object:/Script/Engine.Actor`.
3. Attach to a widget BP: `mvvm.add_view_model_to_widget({ widget_blueprint: "/Game/UI/WBP_HUD.WBP_HUD", viewmodel_class: "/Game/UI/ViewModels/BP_PlayerVM.BP_PlayerVM_C", context_name: "HeroVM" })`. Returns `context_id` (GUID).
4. Wire the binding: `mvvm.create_binding({ widget_blueprint: "...WBP_HUD", source: {kind:"view_model", context_name:"HeroVM", path:"PlayerName"}, destination: {kind:"widget", widget_name:"NameText", path:"Text"} })`. Mode defaults to `OneWayToDestination`.
5. Compile: `ui.compile_widget({ asset_path: "...WBP_HUD" })`. At runtime, setting `PlayerName` on the VM instance now broadcasts via FieldNotify and the TextBlock updates.

## Typical workflow: bind a Float to a Text via a converter

1. Discover converter candidates: `mvvm.list_available_conversion_functions({ widget_blueprint, source: {kind:"view_model", context_name:"HeroVM", path:"Health"}, destination: {kind:"widget", widget_name:"HealthText", path:"Text"} })`.
2. One step: `mvvm.create_binding({ widget_blueprint, source, destination, conversion_function: "/Script/Engine.KismetTextLibrary:Conv_DoubleToText", conversion_argument: "Value" })`. `conversion_argument` optional (default = first type-compatible arg).
3. Or on an existing binding: `mvvm.set_binding_conversion({ widget_blueprint, binding_id, direction: "source_to_destination", function_ref: {kind:"native", class:"/Script/Engine.KismetStringLibrary", function_name:"Conv_DoubleToString"}, argument: "InDouble" })`.
4. Check: `list_bindings` → `conversion.source_to_destination.pins[]` shows the arg carrying `path`; binding `source.kind` is now `none` (expected).
5. Clear by omitting `function_ref` — the path the converter read goes back onto the binding.

## Typical workflow: button click → VM function (event)

1. VM needs a callable function (e.g. BP function `StartGame` on `BP_MenuVM`).
2. `mvvm.add_event({ widget_blueprint, event: {kind:"widget", widget_name:"PlayButton", path:"OnClicked"}, destination: {kind:"view_model", context_name:"MenuVM", path:"StartGame"}, arguments: {Difficulty: {kind:"widget", widget_name:"DiffSlider", path:"Value"}} })` → `event_name`.
3. Verify: `list_bindings` → `events[]` (pins show which arg is fed by which path).
4. Remove: `mvvm.remove_event({ widget_blueprint, event_name })`.

## Typical workflow: promote a VM to the global collection

1. `mvvm.set_view_model_creation({ widget_blueprint, context_name: "HeroVM", creation_type: "GlobalViewModelCollection", global_identifier: "Player1" })`.
2. At runtime, gameplay code calls `UMVVMGameSubsystem::GetViewModelCollection()->AddViewModelInstance({...}, VM)` with a matching identifier; the widget picks it up automatically.
3. Audit usage across the project: `mvvm.list_global_view_models()` (omit `widget_blueprint` to scan every WBP via the asset registry).

## Action reference

### Read (5)

| Action | Key Params | Purpose |
|---|---|---|
| `list_view_models` | `widget_blueprint` | VM contexts on the WBP: id, name, class, creation_type, all option flags. |
| `list_bindings` | `widget_blueprint` | Every binding: id, source/destination paths, mode, execution mode (when overridden), enabled, compile, per-direction converter (function, owner, pins). Plus `events[]`: event_name, event_index, event/destination paths, enabled, compile, pins. Each binding/event has `messages:{errors,warnings,info}` from the last WBP compile. |
| `get_view_model_fields` | `viewmodel_class` | FieldNotify properties via `INotifyFieldValueChanged::GetFieldNotificationDescriptor` — native and BP VMs both supported. |
| `list_global_view_models` | `widget_blueprint?` | VM contexts with `creation_type == GlobalViewModelCollection`, aggregated per-widget or project-wide. Output: `{identifier, class, consumers[]}`. |
| `list_available_conversion_functions` | `widget_blueprint`, `source`, `destination` | Converter candidates for a prospective binding (`UMVVMEditorSubsystem::GetAvailableConversionFunctions`). |

### ViewModel asset authoring (2)

| Action | Key Params | Purpose |
|---|---|---|
| `create_view_model_asset` | `package_path`, `asset_name`, `parent_class?` | New UBlueprint parented to `UMVVMViewModelBase` (default) via `FKismetEditorUtilities::CreateBlueprint`. |
| `add_field_notify_property` | `viewmodel_class`, `name`, `type` | Add a member variable with `FieldNotify` UPROPERTY meta + Category=MVVM. Compiles the BP. |
| `set_field_notify` | `viewmodel_class`, `name`, `enabled?`, `compile?` | Toggle FieldNotify on an EXISTING member var (VM or widget BP). Off also strips it from other fields' notify lists (`RemoveFieldNotifyFromAllMetadata`). Compiles unless `compile:false`. |

### Widget ↔ VM wiring (7)

| Action | Key Params | Purpose |
|---|---|---|
| `add_view_model_to_widget` | `widget_blueprint`, `viewmodel_class`, `context_name`, `creation_type?` | `UMVVMEditorSubsystem::AddViewModel` + rename to the requested `context_name` (failed rename → `warning`, actual name returned). `creation_type` checked vs `UE::MVVM::GetAllowedContextCreationType(class)`. |
| `add_instanced_view_model` | `widget_blueprint` | Inline VM — data lives on the WBP, not a separate asset. `UMVVMEditorSubsystem::AddInstancedViewModel`. |
| `remove_view_model_from_widget` | `widget_blueprint`, `context_name`, `remove_bindings?` | Detach. Refused while bindings/events use the VM (paths or converter/event arg pins) — error lists binding ids + event names. `remove_bindings:true` cascades; result lists `removed_bindings`/`removed_events`. |
| `rename_view_model` | `widget_blueprint`, `old_name`, `new_name` | Editor-subsystem rename with collision check. |
| `reparent_view_model` | `widget_blueprint`, `context_name`, `new_class` | Swap the backing class; the subsystem preserves bindings whose paths still resolve. |
| `set_view_model_creation` | `widget_blueprint`, `context_name`, `creation_type`, `global_identifier?`, `property_path?`, `resolver_class?` | Set `CreationType` + the field required by the chosen type (identifier / path / resolver). Type must be allowed for the class; required field must be passed or already set. |
| `set_view_model_options` | `widget_blueprint`, `context_name`, `create_setter?`, `create_getter?`, `optional?`, `expose_instance_in_editor?`, `global_collection_update?`, `force_execute_bindings_on_set_source?` | Mutate optional bool flags on `FMVVMBlueprintViewModelContext`. Omitted fields unchanged. |

### Bindings (7)

| Action | Key Params | Purpose |
|---|---|---|
| `create_binding` | `widget_blueprint`, `source`, `destination`, `mode?`, `execution_mode?`, `conversion_function?`, `conversion_argument?` | Add binding + set source/destination paths + optional mode + optional exec-mode override + optional converter (s2d for `*ToDestination`/`TwoWay`, d2s for `*ToSource`). All params validated before the asset is touched. Returns `binding_id`. |
| `remove_binding` | `widget_blueprint`, `binding_id` | Remove by GUID. |
| `set_binding_enabled` | `widget_blueprint`, `binding_id`, `enabled` | Runtime enable flag. Disabled bindings still compile. |
| `set_binding_mode` | `widget_blueprint`, `binding_id`, `mode` | `OneTimeToDestination` / `OneWayToDestination` / `TwoWay` / `OneWayToSource`. |
| `set_binding_execution_mode` | `widget_blueprint`, `binding_id`, `mode?` | `Immediate` / `Delayed` / `Tick` / `Auto`. Omit `mode` to reset the override. |
| `set_binding_conversion` | `widget_blueprint`, `binding_id`, `direction`, `function_ref?`, `argument?` | Direction = `source_to_destination`\|`destination_to_source`. `function_ref = {kind:"native"\|"blueprint", class\|blueprint, function_name}` or `"Owner:Function"`. Read-side path wired into `argument` (default first compatible). Omit `function_ref` to clear + restore path. |
| `set_binding_compile` | `widget_blueprint`, `binding_id`, `compile` | Editor-only preview vs. compiled runtime binding. |

### Widget-delegate events

| Action | Key Params | Purpose |
|---|---|---|
| `add_event` | `widget_blueprint`, `event`, `destination`, `arguments?`, `enabled?`, `compile?` | `UMVVMBlueprintViewEvent`: multicast delegate (path spec) → VM function/property. `arguments` = `{argName: pathSpec}`. Unknown arg → error, event rolled back. |
| `remove_event` | `widget_blueprint`, `event_name?` \| `event_index?` | Remove by name (from `add_event`/`list_bindings.events`) or index. |

## Gotchas

- **`viewmodel_class` must implement `INotifyFieldValueChanged`.** `UMVVMViewModelBase` satisfies it. Resolver fallback: native (`/Script/ModelViewViewModel.MVVMViewModelBase`), BP asset (`/Game/.../BP_Foo.BP_Foo`), or `..._C`.
- **`path` is dot-separated.** `"SubObject.Nested.Value"` walks object-typed props + function returns; failed segment → hard error w/ containing-class name.
- **`view_model` kind needs `context_name` OR `context_id`.** `context_id` = GUID from `add_view_model_to_widget`/`add_instanced_view_model`/`list_view_models`.
- **`set_binding_execution_mode` w/o `mode` resets override** to project-settings default (calls `ResetExecutionModeForBinding`). `"Auto"` maps to `DelayedWhenSharedElseImmediate`.
- **Converter replaces the read-side path.** Engine (`UMVVMEditorSubsystem::SetSourceToDestinationConversionFunction`) clears `SourcePath` (d2s: `DestinationPath`) and leaves converter args unconnected. Shovel re-wires that path into `argument` via `SetPathForConversionFunctionArgument`; result echoes `argument` + `argument_path`. No read-side path → warning, args unwired. Re-setting same converter rebuilds its pins (other pin defaults reset).
- **Converter rules** (`UMVVMBlueprintViewConversionFunction::IsValidConversionFunction`): pure+const member of the widget, or static pure fn on a `BlueprintFunctionLibrary`; allowed by MVVM project settings; one arg compatible w/ read value; return assignable to the other side. Validated up front → error, asset untouched.
- **`set_binding_conversion` w/o `function_ref` clears** that direction's converter and puts the path it read back on the binding. `kind:"native"` needs `class` + `function_name`; `kind:"blueprint"` needs `blueprint` + `function_name` (fn may live on another BP, e.g. a BP function library).
- **Events need `bAllowBindingEvent`** (Project Settings → UMG Model View Viewmodel → Allow Binding Event, default on). `event` path must end on a multicast delegate (`OnClicked`, `OnValueChanged`…); fresh widgets may need a compile first so the skeleton class has them. Delegate as `create_binding` destination is NOT auto-converted to an event — use `add_event`.
- **`list_bindings` conversion shape:** `conversion.{source_to_destination|destination_to_source} = {function, owner, pins:[{name, path|value}]}`, key present only when set.
- **Creation-type fields interlocked.** `GlobalViewModelCollection` → `global_identifier`; `PropertyPath` → `property_path`; `Resolver` → `resolver_class` (subclass of `UMVVMViewModelContextResolver`). Missing → error. Other-type fields ignored.
- **Creation type must be allowed for the VM class** (`UE::MVVM::GetAllowedContextCreationType`; class meta `MVVMAllowedContextCreationType` / `MVVMDisallowedContextCreationType` + MVVM project settings). Error lists allowed types. `add_view_model_to_widget` w/o `creation_type`: `CreateInstance` if allowed, else class's first allowed. UE 5.8 adds `Context`.
- **`force_execute_bindings_on_set_source` auto-enables override flag** via `set_view_model_options` — don't set `bOverrideForceExecuteBindingsOnSetSource` separately.
- **Undo:** every write = one `FScopedTransaction` ("MVVM: …") wrapping the subsystem calls → one `editor.undo` step. `rename_view_model` uses the subsystem's own transaction.
- **PIE guard:** all write actions error while PIE runs ("Stop PIE and retry"). Reads still work.
- **Compiler messages** (`list_bindings` `messages`) reflect the LAST compile — compile the WBP after edits, then read them to verify bindings/events/converters.
- **Instanced VMs auto-named.** `add_instanced_view_model` returns the chosen context_name — don't hardcode.
- **Namespace disable.** `bEnableMvvm` (Plugin Settings) = load gate (restart). `bExposeMvvm` (Custom preset) = live visibility toggle. MVVM is in `Gameplay` preset.
