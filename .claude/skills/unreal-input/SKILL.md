---
name: unreal-input
description: Use when authoring Enhanced Input via Shovel MCP — creating Input Action (IA) and Input Mapping Context (IMC) assets, mapping keys to actions with modifiers/triggers, reading back an IMC, wiring input-event nodes into a character/pawn Blueprint, and registering an IMC on the player. Also covers raw key/mouse event nodes and legacy Project Settings action/axis mappings. Triggers on input, enhanced input, input action, IA, input mapping context, IMC, key mapping, MapKey, bind key, WASD, jump, shoot, fire, mouse look, modifier, trigger, swizzle, negate, InputAction event, EnhancedInputAction, AddMappingContext, action mapping, axis mapping, legacy input, project settings input, key binding, remap key.
---

# Unreal Enhanced Input Authoring

**18 actions** via `input_query({ action, params })`. Editor-only. Asset authoring (create IA/IMC, map keys) is here; the input EVENT NODES + subsystem wiring live in the character Blueprint via [unreal-blueprints](../unreal-blueprints/SKILL.md) `add_node`.

Fills the gap in `blueprint.scaffold_locomotion_input` (creates IA/IMC assets but adds **no key mappings**, wires only `AddMovementInput`).

To FIRE an action in a running PIE instead of authoring one, use `pie.inject_input_action` (**unreal-pie-input**) — it runs the IA's real modifiers and triggers, and works even before any key is mapped to it, so you can test an IA the moment it exists.

## Discovery

```
shovel_discover({ namespace: "input" })
```

## Typical workflow: FPS shoot on Left Mouse

1. Action: `input.create_action({ save_path: "/Game/Input/IA_Shoot", value_type: "Digital" })`. Value types: `Digital`(bool) / `Axis1D`(float) / `Axis2D`(Vector2D) / `Axis3D`(Vector).
2. Context: `input.create_mapping_context({ save_path: "/Game/Input/IMC_Default" })`.
3. Map key: `input.add_key_mapping({ imc: "/Game/Input/IMC_Default.IMC_Default", input_action: "/Game/Input/IA_Shoot.IA_Shoot", key: "LeftMouseButton", triggers: ["Pressed"] })`.
4. Verify: `input.get_context({ imc: "...IMC_Default" })` → lists each mapping's `input_action`, `key`, modifiers, triggers.
5. **Event node** (character BP): add the `EnhancedInputAction IA_Shoot` event — see "Event nodes" below.
6. **Register the IMC** on the player — see "Register on player" below.

Movement (WASD → IA_Move Axis2D) uses modifiers/swizzle: e.g. four `add_key_mapping` calls, `W`=none, `S`=`["Negate"]`, `A`=`["Negate","SwizzleAxis"]`, `D`=`["SwizzleAxis"]`.

## Typical workflow: Sprint on Left Shift (hold)

1. `input.create_action({ save_path: "/Game/Input/IA_Sprint", value_type: "Digital" })`.
2. `input.add_key_mapping({ imc: ".../IMC_Default.IMC_Default", input_action: "/Game/Input/IA_Sprint.IA_Sprint", key: "LeftShift" })` — no trigger = Down; use the event's **Started** (press) + **Completed** (release) exec pins.
3. Character BP: `UK2Node_EnhancedInputAction` event for IA_Sprint (see "Event nodes"); `VariableGet` `CharacterMovement` (component); two setters: `blueprint.add_property_access({ asset_path, member_class: "CharacterMovementComponent", member_name: "MaxWalkSpeed", is_setter: true })` ×2.
4. Wire Started → set 1000 (sprint), Completed → set 500 (walk; match the CMC default you read via `blueprint.get_cdo_properties`). Feed `CharacterMovement` into each setter's `target_pin_id`. Compile.
5. Verify in PIE: `pie.key_down({key:"LeftShift"})` + `pie.key_down({key:"W"})`, wait, read the pawn velocity length (≈1000), then `key_up`.

## Action reference

| Action | Key Params | Purpose |
|---|---|---|
| `create_action` | `save_path`, `value_type?`, `consume_input?`, `trigger_when_paused?`, `save?` | Create a `UInputAction`. `value_type` Digital/Axis1D/Axis2D/Axis3D (default Digital). Auto-saves. Returns `ia_path`. |
| `create_mapping_context` | `save_path`, `save?` | Create an empty `UInputMappingContext`. Auto-saves. Returns `imc_path`. |
| `add_key_mapping` | `imc`, `input_action`, `key`, `modifiers?`, `triggers?`, `save?` | `UInputMappingContext::MapKey`. `key` = FKey name (`LeftMouseButton`, `SpaceBar`, `W`, `Gamepad_FaceButton_Bottom`). `modifiers`/`triggers` = built-in subclass names (bare/short/`U`-prefixed). Returns `mapping_count`. |
| `get_context` | `imc` | Read `GetMappings()` — `mappings[]` of `{input_action, key, modifiers[], triggers[]}` + `count`. |
| `remove_key_mapping` | `asset_path`, `mapping_index` **or** `input_action`+`key`, `save?` | Remove one row; others keep order (not `UnmapKey`, which swap-removes and renumbers). Returns `removed_index`, `removed_mapping`, `mapping_count`. |

### Inspect + list (read-only, all paginated)

| Action | Key Params | Purpose |
|---|---|---|
| `list_input_actions` | `limit?`, `offset?` | Enumerate IA assets. Bounded — pass `limit`; the response carries the next offset. |
| `list_input_mapping_contexts` | `limit?`, `offset?` | Same for IMC assets. |
| `get_input_action` | `input_action` | One IA's value type, consume/pause flags, and its asset-level modifier + trigger arrays. |
| `get_input_mapping_context` | `imc`, `limit?`, `offset?` | One IMC with paginated mappings. Use over `get_context` when the IMC is large. |
| `validate_input_mappings` | `imc?` | Missing actions, invalid key names, duplicate-key warnings, scan completeness. Read-only — run it before shipping a remap screen. |

### Modifiers + triggers

Two levels, and mixing them up is the usual mistake:

- **On the IA asset** — applies everywhere that action is mapped.
  `set_input_action_modifiers` / `set_input_action_triggers` (`input_action`, `modifiers`/`triggers`). Replace the whole array; `[]` clears it.
- **On one key mapping inside an IMC** — applies to that key only. This is where WASD swizzle/negate belongs.
  `set_mapping_modifiers` / `set_mapping_triggers` (`asset_path` = IMC, `mapping_index` or `input_action`+`key`, array) replace wholesale;
  `add_mapping_modifier` / `add_mapping_trigger` append one;
  `remove_mapping_modifier` / `remove_mapping_trigger` drop one by array index **or** by class.

Added instances are outered to the IMC so they survive save/reload — a modifier created any other way is silently gone the next time the asset loads.


**Built-in triggers:** `Pressed`, `Released`, `Down`, `Hold`, `HoldAndRelease`, `Tap`, `Pulse`, `ChordAction`. **Do NOT use `Combo` — deprecated in UE 5.8.**
**Built-in modifiers:** `Negate`, `SwizzleAxis`, `Scalar`, `DeadZone`, `Smooth`, `ScaleByDeltaTime`, `ResponseCurveExponential`.

## Event nodes (character/pawn Blueprint)

No dedicated typed action ships for the `EnhancedInputAction` event node — author it via `blueprint.add_node` with the K2Node class name:

```
blueprint.add_node({ asset_path: "/Game/BP_Player", graph_name: "EventGraph", node_type: "UK2Node_EnhancedInputAction" })
```

`add_node` accepts **any `UK2Node_` class name** (generic fallback). The node needs its bound `InputAction` set — if the generic path leaves it unbound, set the `InputAction` property + reconstruct via [unreal-python](../unreal-python/SKILL.md). Same pattern for raw keyboard/mouse events: `node_type: "UK2Node_InputKey"` (a specific key event, e.g. Left Mouse Button) — used by the beginner FPS tutorials that skip Enhanced Input entirely.

## Register on player

Adding the IMC at runtime is `UEnhancedInputLocalPlayerSubsystem::AddMappingContext(IMC, Priority)` — BlueprintCallable, so wire it as a CallFunction node in BeginPlay:

```
blueprint.add_node({ asset_path: "/Game/BP_Player", node_type: "call", function_name: "AddMappingContext", target_class: "EnhancedInputLocalPlayerSubsystem" })
```

Get the subsystem from the player controller's local player first (`GetEnhancedInputLocalPlayerSubsystem` / `GetLocalPlayer` → subsystem).

## Related, elsewhere

- **IA → GAS ability binding:** [unreal-gas](../unreal-gas/SKILL.md) — `gas.bind_ability_to_input`, `gas.setup_ability_input_binding` bind an *existing* IA to an ability.
- **CommonUI key remapping tables / settings:** [unreal-ui](../unreal-ui/SKILL.md) — `ui.create_input_action_data_table`, `ui.scaffold_input_remapping`, `ui.set_input_type_override`.

## Legacy Project Settings input (fallback)

Old action/axis mappings (`UInputSettings`) have no typed action — the FPS tutorials touch them only to fix a dead template binding. Use [unreal-python](../unreal-python/SKILL.md) (`UInputSettings::AddActionMapping` / `AddAxisMapping` are BlueprintCallable; verify exact Python symbols in-editor):

```python
import unreal
s = unreal.InputSettings.get_input_settings()
s.add_action_mapping(unreal.InputActionKeyMapping(action_name="Fire", key=unreal.Key("LeftMouseButton")), force_rebuild_keymaps=True)
s.save_config()   # persist to DefaultInput.ini
```

Prefer Enhanced Input (the actions above) for new work.

## Gotchas

- **`add_key_mapping` needs both assets on disk.** Create the IA + IMC first (or pass existing paths). Pass the full object path (`/Game/Input/IA_Shoot.IA_Shoot`).
- **Modifiers/triggers are per-mapping**, instanced onto the returned `FEnhancedActionKeyMapping`. Action-level triggers/modifiers on the IA itself are a separate array (not exposed here — set via `unreal-python` if needed).
- **`Combo` trigger is deprecated in 5.8** — omit it.
- **Unknown key** → clean error; use canonical FKey names (`SpaceBar` not `Space`, `LeftMouseButton` not `LMB`).
- **scaffold_locomotion_input** (in `unreal-blueprints`) still only creates assets + `AddMovementInput`; use `add_key_mapping` here to actually bind keys.
