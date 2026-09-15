---
name: unreal-mvvm
description: Use when working with UE 5.5+ UMG Model-View-ViewModel via Shovel MCP — authoring view-model Blueprints, FieldNotify properties, binding widget properties to view-model fields, conversion functions, and binding/execution modes. Triggers on MVVM, ViewModel, view model, FieldNotify, UMVVMViewModelBase, BlueprintFieldNotify, INotifyFieldValueChanged, widget binding, UMG data binding, OneWayToDestination, TwoWay binding, ModelViewViewModel, UMVVMBlueprintView, UMVVMEditorSubsystem, GlobalViewModelCollection, conversion function.
---

# Unreal MVVM Workflows

**21 actions** via `mvvm_query({ action, params })`. Editor-only; mutations mark host WBP dirty. Needs engine-bundled `ModelViewViewModel` plugin (default-enabled). Discover: `shovel_discover({ namespace: "mvvm" })`.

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
2. Create the binding as in the basic workflow.
3. Attach the converter: `mvvm.set_binding_conversion({ widget_blueprint, binding_id, direction: "source_to_destination", function_ref: {kind:"native", class:"/Script/Engine.KismetStringLibrary", function_name:"Conv_DoubleToString"} })`.
4. Clear later by omitting `function_ref`.

## Typical workflow: promote a VM to the global collection

1. `mvvm.set_view_model_creation({ widget_blueprint, context_name: "HeroVM", creation_type: "GlobalViewModelCollection", global_identifier: "Player1" })`.
2. At runtime, gameplay code calls `UMVVMGameSubsystem::GetViewModelCollection()->AddViewModelInstance({...}, VM)` with a matching identifier; the widget picks it up automatically.
3. Audit usage across the project: `mvvm.list_global_view_models()` (omit `widget_blueprint` to scan every WBP via the asset registry).

## Action reference

### Read (5)

| Action | Key Params | Purpose |
|---|---|---|
| `list_view_models` | `widget_blueprint` | VM contexts on the WBP: id, name, class, creation_type, all option flags. |
| `list_bindings` | `widget_blueprint` | Every binding: id, source/destination paths, mode, execution mode (when overridden), enabled, compile, per-direction conversion presence. |
| `get_view_model_fields` | `viewmodel_class` | FieldNotify properties via `INotifyFieldValueChanged::GetFieldNotificationDescriptor` — native and BP VMs both supported. |
| `list_global_view_models` | `widget_blueprint?` | VM contexts with `creation_type == GlobalViewModelCollection`, aggregated per-widget or project-wide. Output: `{identifier, class, consumers[]}`. |
| `list_available_conversion_functions` | `widget_blueprint`, `source`, `destination` | Converter candidates for a prospective binding (`UMVVMEditorSubsystem::GetAvailableConversionFunctions`). |

### ViewModel asset authoring (2)

| Action | Key Params | Purpose |
|---|---|---|
| `create_view_model_asset` | `package_path`, `asset_name`, `parent_class?` | New UBlueprint parented to `UMVVMViewModelBase` (default) via `FKismetEditorUtilities::CreateBlueprint`. |
| `add_field_notify_property` | `viewmodel_class`, `name`, `type` | Add a member variable with `FieldNotify` UPROPERTY meta + Category=MVVM. Compiles the BP. |

### Widget ↔ VM wiring (7)

| Action | Key Params | Purpose |
|---|---|---|
| `add_view_model_to_widget` | `widget_blueprint`, `viewmodel_class`, `context_name`, `creation_type?` | `UMVVMEditorSubsystem::AddViewModel` + rename to the requested `context_name`. |
| `add_instanced_view_model` | `widget_blueprint` | Inline VM — data lives on the WBP, not a separate asset. `UMVVMEditorSubsystem::AddInstancedViewModel`. |
| `remove_view_model_from_widget` | `widget_blueprint`, `context_name` | Detach. Bindings referencing the removed context become invalid — remove them first. |
| `rename_view_model` | `widget_blueprint`, `old_name`, `new_name` | Editor-subsystem rename with collision check. |
| `reparent_view_model` | `widget_blueprint`, `context_name`, `new_class` | Swap the backing class; the subsystem preserves bindings whose paths still resolve. |
| `set_view_model_creation` | `widget_blueprint`, `context_name`, `creation_type`, `global_identifier?`, `property_path?`, `resolver_class?` | Set `CreationType` + the field required by the chosen type (identifier / path / resolver). |
| `set_view_model_options` | `widget_blueprint`, `context_name`, `create_setter?`, `create_getter?`, `optional?`, `expose_instance_in_editor?`, `global_collection_update?`, `force_execute_bindings_on_set_source?` | Mutate optional bool flags on `FMVVMBlueprintViewModelContext`. Omitted fields unchanged. |

### Bindings (7)

| Action | Key Params | Purpose |
|---|---|---|
| `create_binding` | `widget_blueprint`, `source`, `destination`, `mode?`, `execution_mode?` | Add binding + set source/destination paths + optional mode + optional exec-mode override. Returns `binding_id`. |
| `remove_binding` | `widget_blueprint`, `binding_id` | Remove by GUID. |
| `set_binding_enabled` | `widget_blueprint`, `binding_id`, `enabled` | Runtime enable flag. Disabled bindings still compile. |
| `set_binding_mode` | `widget_blueprint`, `binding_id`, `mode` | `OneTimeToDestination` / `OneWayToDestination` / `TwoWay` / `OneWayToSource`. |
| `set_binding_execution_mode` | `widget_blueprint`, `binding_id`, `mode?` | `Immediate` / `Delayed` / `Tick` / `Auto`. Omit `mode` to reset the override. |
| `set_binding_conversion` | `widget_blueprint`, `binding_id`, `direction`, `function_ref?` | Direction = `source_to_destination`\|`destination_to_source`. `function_ref = {kind:"native"\|"blueprint", class\|blueprint, function_name}`. Omit to clear. |
| `set_binding_compile` | `widget_blueprint`, `binding_id`, `compile` | Editor-only preview vs. compiled runtime binding. |

## Gotchas

- **`viewmodel_class` must implement `INotifyFieldValueChanged`.** `UMVVMViewModelBase` satisfies it. Resolver fallback: native (`/Script/ModelViewViewModel.MVVMViewModelBase`), BP asset (`/Game/.../BP_Foo.BP_Foo`), or `..._C`.
- **`path` is dot-separated.** `"SubObject.Nested.Value"` walks object-typed props + function returns; failed segment → hard error w/ containing-class name.
- **`view_model` kind needs `context_name` OR `context_id`.** `context_id` = GUID from `add_view_model_to_widget`/`add_instanced_view_model`/`list_view_models`.
- **`set_binding_execution_mode` w/o `mode` resets override** to project-settings default (calls `ResetExecutionModeForBinding`). `"Auto"` maps to `DelayedWhenSharedElseImmediate`.
- **`set_binding_conversion` w/o `function_ref` clears** that direction's converter. `kind:"native"` needs `class` + `function_name`; `kind:"blueprint"` needs `blueprint` + `function_name`.
- **Creation-type fields interlocked.** `GlobalViewModelCollection` → `global_identifier`; `PropertyPath` → `property_path`; `Resolver` → `resolver_class` (subclass of `UMVVMViewModelContextResolver`). Other-type fields ignored.
- **`force_execute_bindings_on_set_source` auto-enables override flag** via `set_view_model_options` — don't set `bOverrideForceExecuteBindingsOnSetSource` separately.
- **Editor subsystem owns undo.** Mutations route through `UMVVMEditorSubsystem` + `MarkBlueprintAsModified`; `editor.undo` cleans up.
- **Instanced VMs auto-named.** `add_instanced_view_model` returns the chosen context_name — don't hardcode.
- **Namespace disable.** `bEnableMvvm` (Plugin Settings) = load gate (restart). `bExposeMvvm` (Custom preset) = live visibility toggle. MVVM is in `Gameplay` preset.
