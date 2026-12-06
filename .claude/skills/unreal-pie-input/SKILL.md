---
name: unreal-pie-input
description: Use when simulating keyboard, mouse, or wheel input inside a running Play-In-Editor session via Shovel MCP, or when driving the player controller / Enhanced Input directly. Triggers on PIE input, simulate key, press key, key down, key up, key axis, mouse axis, mouse look delta, gamepad stick, analog axis, hold key, modifiers, player index, split-screen input, type text, click, double click, right click, mouse move, drag, scroll wheel, mouse wheel, control rotation, look direction, inject input action, spectator camera, free fly, autonomous gameplay verification, drive PIE, simulate input.
---

# Unreal PIE Input Simulation

**15 actions** in the `pie` namespace, dispatched via `pie_query({ action, params })`. Two families.

**Device input** — keyboard: `press_key`/`key_down`/`key_up` take `route` (`auto` default): Slate focus path only if the PIE viewport holds keyboard focus (then UMG sees keys too), else **game input** via viewport client → PlayerController/Enhanced Input. MCP-driven editor is backgrounded → auto = game, and keys still move the pawn. Result reports `route`. `press_key` is **non-blocking** (Down now, Up a few frames later from a ticker). Analog keys (MouseX, sticks, triggers) → `key_axis` (game input only). Wheel reaches widgets + gameplay. Mouse buttons split two ways: `click`/`mouse_down`/`mouse_up`/`double_click` deliver **game input only** (player controller, no UMG); `widget_click` routes through Slate so **UMG buttons fire OnClicked**. See [Clicking UMG widgets](#clicking-umg-widgets--when-pieclick-isnt-enough).

| Action | Purpose |
|--------|---------|
| `press_key` | Keyboard/gamepad-button tap (Down → hold frames → Up), non-blocking, optionally repeated |
| `key_down` | Press and hold a key (movement: W/A/S/D) |
| `key_up` | Release a previously-held key |
| `key_axis` | Analog key value (MouseX/Y delta, Gamepad_LeftX…, trigger axis), held N frames/seconds, auto-zeroed |
| `type_text` | Type a string into the focused text widget |
| `mouse_move` | Move cursor to viewport-local (x, y) |
| `click` | Single mouse click at (x, y) — **game input only**, no UMG |
| `widget_click` | Single click routed through Slate — **UMG/Slate widgets fire OnClicked** |
| `double_click` | Game-input double-click at (x, y) |
| `mouse_down` | Press and hold a mouse button (for drags) |
| `mouse_up` | Release the held mouse button |
| `wheel` | Scroll the mouse wheel — routes to Slate (UMG ScrollBox/lists) |

**Control** — the player controller / Enhanced Input pipeline driven directly. Reaches state no synthetic key can.

| Action | Purpose |
|--------|---------|
| `set_control_rotation` | `SetControlRotation(pitch/yaw/roll)`. `hold_frames:N` re-applies each frame |
| `inject_input_action` | Fire a `UInputAction` through `InjectInputForAction` — runs its real modifiers/triggers |
| `possess_spectator_free` | `enable:true` detaches to a free-fly spectator; `false` re-possesses |

All three take `player_index` (default 0).

```
pie_query({ action: "set_control_rotation", params: { pitch: -15, yaw: 90 } })
pie_query({ action: "inject_input_action",
            params: { input_action: "/Game/Input/IA_Move", value: [1, 0] } })
pie_query({ action: "possess_spectator_free", params: { enable: true } })
```

`inject_input_action` `value` maps by JSON shape: bool → Boolean, number → Axis1D, `[x,y]` → Axis2D, `[x,y,z]` → Axis3D. `input_action` takes a `/Game/...` path or a bare asset name (registry-resolved, first match wins — pass the path if names collide). `repeat_frames:N` re-injects for N frames. Authoring the IA/IMC itself is **unreal-input**.

`set_control_rotation`'s hold is **best-effort, not frame-perfect**: a camera director running later in the frame still wins for that frame. Verify by reading `ControlRotation` back off the controller (`mesh.get_actor_runtime_state` with `world:"pie"`), don't assume.

`possess_spectator_free` spawns the spectator from the game mode's `SpectatorClass`. With none configured the controller still enters the Spectating state but no free-fly pawn appears — reported as `note`. `enable:false` needs a prior `enable:true` in the same PIE session (the stored pawn is dropped on PIE end).

## Precondition

**PIE must be active.** Every action runs `SHOVEL_PIE_GUARD()` and returns an error if `GEditor->IsPlayingSessionInEditor()` is false. Always start with:

```
editor_query({ action: "start_play" })
editor_query({ action: "is_pie_active" })   // expect { active: true }
```

If `bEnablePieInput` is disabled in **Project Settings → Plugins → Shovel → Modules → Enable PIE Input Module**, every action surfaces a disabled-namespace error pointing to the toggle.

### Don't use these against a `run_pie_smoke` PIE

`is_pie_active` reports `owner:"smoke"` when a smoke session owns the PIE. That session starts and ends its own PIE and is driven by the frame observer, so an external `pie.*` call races it — and a short session finishes inside a single poll cycle, so the call often lands after PIE is gone. Use `run_pie_smoke`'s `input_events` instead (same key/button/modifier grammar, scheduled on `at_seconds`); see **unreal-verification**. It also solves the hold problem below: `event:"down"` and `event:"up"` are separate scheduled events, so the hold spans real frames.

## Discovery

```
shovel_discover({ namespace: "pie" })
```

## Coordinate system

`x`/`y` are **viewport-local PHYSICAL pixels**, origin **top-left of PIE viewport** — same unit as `WidgetLayoutLibrary.get_viewport_size`, so `get_viewport_size()/2` is the centre. Handler maps to Slate absolute via the viewport widget's geometry, so DPI scale and the viewport's inset inside the editor window are both handled; callers don't need the PIE window position.

1920×1080 viewport centre = `(960, 540)`. UMG widget position: read via `ui_query` before clicking.

Retina note: don't pre-divide by the display scale. Passing Slate/logical points instead of physical pixels lands at half the intended offset.

## Key naming

`key` accepts any **canonical `EKeys` name** as a string. Examples:

- **Letters / digits** — `"E"`, `"W"`, `"A"`, `"1"`, `"9"`
- **Function keys** — `"F1"`, `"F2"`, `"F12"`
- **Modifiers** — `"LeftShift"`, `"RightControl"`, `"LeftAlt"`, `"LeftCommand"`
- **Movement / navigation** — `"Up"`, `"Down"`, `"Left"`, `"Right"`, `"PageUp"`, `"PageDown"`, `"Home"`, `"End"`
- **Whitespace / editing** — `"SpaceBar"`, `"Enter"`, `"Tab"`, `"BackSpace"`, `"Delete"`, `"Escape"`
- **Numpad** — `"NumPadZero"` … `"NumPadNine"`, `"Add"`, `"Subtract"`, `"Multiply"`, `"Divide"`
- **Mouse buttons** (also usable via `press_key`) — `"LeftMouseButton"`, `"RightMouseButton"`, `"MiddleMouseButton"`, `"ThumbMouseButton"`, `"ThumbMouseButton2"`
- **Gamepad** — `"Gamepad_FaceButton_Bottom"`, `"Gamepad_LeftStick_Up"`, `"Gamepad_LeftThumbstick"`, etc.

A small alias layer accepts common shortcuts: `"space"` → `"SpaceBar"`, `"esc"` → `"Escape"`, `"ctrl"` → `"LeftControl"`, `"shift"` → `"LeftShift"`, `"alt"` → `"LeftAlt"`, `"cmd"`/`"win"` → `"LeftCommand"`, `"enter"`/`"return"`, `"del"`, `"ins"`, `"pgup"`/`"pgdn"`.

Unknown names → `-32602` with hint. Full list: `python_query.execute_script` running `unreal.EnhancedInputLibrary.get_all_player_mappable_keys()` — or read `Engine/Source/Runtime/InputCore/Private/InputCoreTypes.cpp`.

## Modifiers

Every action accepts optional `modifiers`: array `["Ctrl","Shift","Alt","Cmd"]` or comma string `"ctrl,shift"`. Case-insensitive; also `option`, `win`/`meta`, and left/right forms (`RightShift`, `rctrl`, `LeftAlt`…). Unknown name → `-32602`.
- **Slate route** (`route:"slate"`, `widget_click`, `wheel`, Slate side of mouse moves): carried natively in `FModifierKeysState`.
- **Game route** (keys, `key_axis`, `click`/`double_click`/`mouse_down`/`mouse_up`): sent as real modifier key presses (LeftControl…) around the main key/button, so Enhanced Input chords + legacy `bCtrl` mappings see them. Non-blocking `press_key`/`key_axis`: modifiers go down 2 frames before the key, up 2 frames after. `mouse_down` presses them and leaves them down → pass the same `modifiers` to `mouse_up` (same for `key_down`/`key_up`).

```
pie_query({ action: "press_key", params: { key: "S", modifiers: ["Ctrl"] } })   // Ctrl-S
pie_query({ action: "click",     params: { x: 200, y: 300, modifiers: ["Shift"] } })   // Shift-click
```

## Player index

`player_index` (default 0) on `press_key`/`key_down`/`key_up`/`key_axis`/`click`/`double_click`/`mouse_down`/`mouse_up` (+ control family). Resolves `GetPlayerController(pieWorld, i)`, stamps events with that player's **primary input device** (`IPlatformInputDeviceMapper::GetPrimaryInputDeviceForUser(PC->GetPlatformUserId())`), and the game viewport client routes them to the owning local player (`GetLocalPlayerFromInputDevice`). Player with no device of its own (split-screen P2, no gamepad) → sent straight to `APlayerController::InputKey`; result `delivery:"player_controller"` (else `"viewport"`) + `warning` if `bFilterInputByPlatformUser` is on (PC drops it). `route:"slate"` with `player_index>0` → `-32602` (Slate focus = user 0); `auto` → game. Results add `player_index`, `input_device_id`, `delivery`. Unknown index → error "No player controller at player_index N". Multi-client PIE (separate windows/worlds): index is within the first PIE world.

## Action reference

### `pie.press_key`

| Param | Type | Required | Default | Notes |
|-------|------|----------|---------|-------|
| `key` | string | ✓ | — | EKeys name, digital only (analog → `key_axis`). |
| `modifiers` | array\|string | | `[]` | See Modifiers. |
| `hold_frames` | number | | `2` | Min engine frames between Down and Up. Clamped 1–3600. |
| `hold_seconds` | number | | `0` | Min wall-clock seconds between Down and Up. 0–60. Both minimums must pass. |
| `hold_ms` | number | | — | Non-blocking: counts as `hold_seconds = hold_ms/1000`. `blocking:true`: sleep, clamped 0–500, default 50. |
| `repeats` | number | | `1` | Taps, 1–32, spaced 2 frames apart (modifiers held across all). |
| `blocking` | bool | | `false` | `true` = legacy: Down, sleep `hold_ms`, Up — same frame, PIE frozen meanwhile. |
| `player_index` | number | | `0` | See Player index. |
| `route` | string | | `auto` | `auto` \| `game` \| `slate` — see below. |

Non-blocking (default): Down sent in the call, Up from a core ticker once `hold_frames` AND `hold_seconds` passed. 2+ frames → at least one full world tick sees the key down → Enhanced Input `Pressed`/`Hold`/`Tap`/`Released` triggers fire reliably. Call returns at once: `total_steps`, `steps_sent_now`, `steps_scheduled`, `completed` (false = Up still pending), `hold_frames`, `hold_seconds`, `blocking`. Hold trigger needing 0.5 s → `hold_seconds: 0.6`. Pending steps are dropped on PIE end (no Up sent). Next call can be issued right away; wait out the hold before asserting.

`blocking:true` result has `hold_ms` instead. Same-frame Down+Up can miss `Pressed`/`Hold` triggers — only for code relying on the old behaviour.

### `pie.key_down` / `pie.key_up`

| Param | Type | Required | Notes |
|-------|------|----------|-------|
| `key` | string | ✓ | EKeys name. |
| `modifiers` | array\|string | | See Modifiers. Game route: separate modifier key events (down before the key on `key_down`, up after it on `key_up`). |
| `player_index` | number | | Default 0. See Player index. |
| `route` | string | | `auto` (default) \| `game` \| `slate`. `key_up` auto = route its `key_down` used. |

Routes:
- `slate` — `FSlateApplication::ProcessKeyDown/UpEvent`, follows keyboard focus. Reaches UMG + game ONLY if PIE viewport is focused. Backgrounded editor → key lands on an editor widget, game never sees it (call still "succeeds").
- `game` — `ViewportClient->InputKey` (same path as `pie.click`) → `APlayerController::InputKey` → Enhanced Input. Works backgrounded; no UMG.
- `auto` — `slate` iff app active && PIE viewport on user-0 focus path, else `game`.

`key_down` doesn't auto-release. **Always pair with `key_up`** — else the key stays held until PIE ends.

Long hold: `press_key` with `hold_seconds` (non-blocking, PIE keeps ticking) or `key_down` → let frames pass → `key_up`. Never `blocking:true` with a long `hold_ms` — that sleeps the game thread, PIE doesn't advance, pawn never moves.

### `pie.key_axis`

Analog 1D key sample as **game input** (`UGameViewportClient::InputAxis` → `APlayerController::InputKey` → legacy axis mappings + Enhanced Input key mappings). No Slate route.

| Param | Type | Required | Default | Notes |
|-------|------|----------|---------|-------|
| `key` | string | ✓ | — | Analog EKeys: `MouseX`, `MouseY`, `MouseWheelAxis`, `Gamepad_LeftX`/`LeftY`/`RightX`/`RightY`, `Gamepad_LeftTriggerAxis`/`RightTriggerAxis`. 2D keys (`Mouse2D`, `Gamepad_Left2D`) refused → send X/Y. Digital → error, use `press_key`. |
| `value` | number | ✓ | — | Sticks −1..1, triggers 0..1, mouse = per-frame delta. |
| `hold_frames` | number | | `1` | Frames the value is (re-)sent, 1–3600. |
| `hold_seconds` | number | | `0` | Keep re-sending ≥ this long, 0–60. |
| `auto_zero` | bool | | `true` | Send 0 after the hold (≥2 frames after first sample). Stick/trigger otherwise stays deflected (last sample sticks). |
| `modifiers` | array\|string | | `[]` | Held around the samples (down 2 frames before, up 2 after). |
| `player_index` | number | | `0` | See Player index. |

Value sent in-call, re-sent once per frame while held, then 0. Mouse axes are deltas: held `MouseX` keeps turning every frame (scaled by game sensitivity / IMC modifiers). Result: `key`, `value`, `hold_frames`, `hold_seconds`, `auto_zero`, `route:"game"`, player fields, `total_steps`, `steps_sent_now`, `steps_scheduled`, `completed`. Non-blocking; pending samples dropped on PIE end. Exact look angle → `set_control_rotation`; IA with no key bound → `inject_input_action`.

```
pie_query({ action: "key_axis", params: { key: "MouseX", value: 5, hold_frames: 30 } })        // turn right ~30 frames
pie_query({ action: "key_axis", params: { key: "Gamepad_LeftY", value: 1, hold_seconds: 1.5 } }) // stick forward 1.5 s, then 0
pie_query({ action: "key_axis", params: { key: "Gamepad_RightTriggerAxis", value: 1, auto_zero: false } }) // stays pulled
```

### `pie.type_text`

| Param | Type | Required | Default | Notes |
|-------|------|----------|---------|-------|
| `text` | string | ✓ | — | String to type. |
| `delay_ms` | number | | `20` | Per-character delay. Clamped 0–500. |

Emits one `FCharacterEvent` per char via `ProcessKeyCharEvent`. Fills text widgets (`UEditableText`/`UMultiLineEditableText`/`UEditableTextBox`). **Does NOT translate to KeyDown/KeyUp pairs** — game-side input bindings on letter keys won't fire; use `press_key`.

### `pie.mouse_move`

| Param | Type | Required | Notes |
|-------|------|----------|-------|
| `x` | number | ✓ | Viewport-local X (px, origin top-left). |
| `y` | number | ✓ | Viewport-local Y. |

### `pie.click`, `pie.widget_click`, `pie.double_click`, `pie.mouse_down`

| Param | Type | Required | Default | Notes |
|-------|------|----------|---------|-------|
| `x`, `y` | number | ✓ | — | Viewport-local. |
| `button` | string | | `"left"` | `left` / `right` / `middle` / `thumb` / `thumb2`. |
| `modifiers` | array\|string | | `[]` | See Modifiers. |
| `player_index` | number | | `0` | Not `widget_click` (Slate = user 0). |

`pie.click` emits `MouseMove → MouseButtonDown → MouseButtonUp` delivered as **game input** (viewport client → player controller). It does **not** reach UMG/Slate widgets — a UMG button won't fire. `modifiers` are sent as modifier key presses around the button (game input has no modifier state on the event).

`pie.widget_click` — same params — routes the Down/Up through `FSlateApplication` against the PIE window, so **UMG/Slate widgets receive OnClicked**. Modifiers are carried natively in the event. Requires a PIE window backed by a native OS window (returns `-32603` otherwise — see Troubleshooting). Use this to drive UMG buttons; use `pie.click` for gameplay input. Result includes `routed: "slate"`.

> **CRITICAL — show the cursor first.** In PIE's default **GameOnly** input mode the game viewport *hard-captures* the mouse, so even `widget_click`'s synthetic Slate events route to the viewport and the UMG `OnClicked` never fires (the call still returns `success/routed:slate` — it just misses). Before clicking UMG, release capture by showing the cursor on the PIE player controller:
> ```
> python_query.execute_script:
>   pc = unreal.GameplayStatics.get_player_controller(world, 0)
>   pc.set_editor_property('show_mouse_cursor', True)   # or SetInputModeGameAndUI/UIOnly
> ```
> Symptom when skipped: `widget_click` reports success but the widget doesn't react.

`pie.double_click` delivers a game-input double-click (press, release, `IE_DoubleClick`, release) via the viewport client — game input only, like `pie.click`.

### `pie.mouse_up`

| Param | Type | Required | Notes |
|-------|------|----------|-------|
| `button` | string | | If omitted, releases whichever button was held by the last `mouse_down`. |
| `modifiers` | array\|string | | Released after the button — pass the `mouse_down`'s list. |
| `player_index` | number | | Default 0. |

### `pie.wheel`

| Param | Type | Required | Notes |
|-------|------|----------|-------|
| `delta` | number | ✓ | Signed wheel delta. **Positive scrolls up**, negative down. Typically ±1.0 per "notch". |
| `x`, `y` | number | | Optional viewport-local position; defaults to current cursor. |
| `modifiers` | array | | Subset of `Ctrl/Shift/Alt/Cmd`. |

`pie.wheel` goes through `ProcessMouseWheelOrGestureEvent`, so it **routes to Slate widgets** — scrolls a hovered UMG `ScrollBox`/list, not just game input. No separate widget-wheel needed.

## Clicking UMG widgets — when pie.click isn't enough

`pie.click` is **game input only** — it never reaches widgets, so a UMG button won't open its popup. Three ways to drive a UMG button, best first:

1. **`pie.widget_click`** — the real synthetic click. Routes through Slate, button fires `OnClicked`. Needs the button's viewport-local `x,y` (read via `ui_query`). Pixel-accurate, hover/focus behave like a real click.

   ```
   pie_query({ action: "widget_click", params: { x: 880, y: 460 } })
   ```

The other two trigger the *effect* of a click without a pixel event — fallbacks when geometry is unknown or `widget_click` returns `-32603` (no native window, e.g. docked PIE):

2. **`editor_query.run_console_command`** — with PIE active it routes through the PIE PlayerController, so any `exec` UFUNCTION / cheat wired to what the button does fires. No coordinates needed.

   ```
   editor_query({ action: "run_console_command", params: { command: "OpenInventory" } })
   ```

3. **`python_query.execute_script`** — run `unreal` Python to invoke the widget's behavior directly: grab the live widget instance and call its handler / broadcast its bound event, or call any UFUNCTION on the owning actor. Bypasses clicking entirely.

   ```
   python_query({ action: "execute_script", params: { script:
     "import unreal\n"
     "ges = unreal.GameplayStatics\n"
     "# find your widget via your own registry/HUD ref, then call its handler, e.g.:\n"
     "# widget.call_method('OnOpenPopupClicked')\n" } })
   ```

   Honest about scope: this calls the bound logic, not a Slate event — hover/focus side-effects won't run.

## Workflows

### Verify the F2 → E HUD toggle (the canonical autonomous case)

```
editor_query({ action: "start_play" })
pie_query({ action: "press_key", params: { key: "F2" } })
pie_query({ action: "press_key", params: { key: "E"  } })
editor_query({ action: "take_screenshot", params: { path: "<TMP>/pie_e.png" } })  // <TMP>: /tmp mac/Linux, %TEMP% Windows
```

### Movement burst

```
pie_query({ action: "key_down", params: { key: "W" } })
// wait ~1.5 s via your async harness — do NOT block here from the LLM side
pie_query({ action: "key_up",   params: { key: "W" } })
// or, one call: Down now, Up after 1.5 s (non-blocking)
pie_query({ action: "press_key", params: { key: "W", hold_seconds: 1.5 } })
```

### Right-click context menu at the centre of a 1920×1080 viewport

```
pie_query({ action: "click", params: { x: 960, y: 540, button: "right" } })
```

### Drag-select

```
pie_query({ action: "mouse_down", params: { x: 100, y: 100 } })
pie_query({ action: "mouse_move", params: { x: 400, y: 300 } })
pie_query({ action: "mouse_up"  })
```

### Scroll inventory two notches down

```
pie_query({ action: "wheel", params: { delta: -2 } })
```

### Type into the focused text box, Ctrl-A → Ctrl-C

```
pie_query({ action: "type_text", params: { text: "hello world" } })
pie_query({ action: "press_key", params: { key: "A", modifiers: ["Ctrl"] } })
pie_query({ action: "press_key", params: { key: "C", modifiers: ["Ctrl"] } })
```

## Troubleshooting

- **PIE-required error** — msg "This action requires Play-In-Editor (PIE) to be running. Start PIE, then retry." (over MCP: `isError` + that message; the `-32011` code / `error.data` are server-side only). PIE inactive → `editor_query({ action: "start_play" })` first; if paused, key events still route but a hidden window may differ; `resume_pie` if previously paused. Pre-gate via `requires_pie` in `shovel_discover`.
- **Disabled namespace error** — `bEnablePieInput=false` in `<Project>/Config/DefaultShovel.ini` `[/Script/MonolithCore.MonolithSettings]`. Enable in Project Settings → Plugins → Shovel → Modules.
- **Key has no effect** — check result `route`. `slate` + no effect → focus is elsewhere; re-issue with `route:"game"` for gameplay bindings (`pie.click` does NOT give Slate focus — it bypasses Slate). `game` + no effect → binding issue: IMC not added on the local player, or action bound to a different key; `pie.inject_input_action` bypasses keys entirely. UMG-only key flows need `route:"slate"` with a focused widget (focus via `ui_query` first).
- **UMG button doesn't respond to `pie.click`** — by design; `pie.click` is game input only. Use `pie.widget_click` (Slate-routed), or the Python fallbacks above.
- **`widget_click` returns `-32603` "No native OS window"** — PIE has no real OS window (docked/synthesised PIE). Run PIE in a separate window, or fall back to `run_console_command` / `python.execute_script`.
- **`widget_click` returns success but the UMG button doesn't react** — GameOnly input mode is capturing the mouse. Show the cursor first: `pc.set_editor_property('show_mouse_cursor', True)` (see `pie.widget_click` note above). This is the #1 widget_click gotcha.
- **Modifier "sticks" between calls** — game route presses real modifier keys: `key_down`/`mouse_down` with `modifiers` leave them down until `key_up`/`mouse_up` gets the same `modifiers`. Slate route is per-event only.
- **`Unknown mouse button`** — only `left/right/middle/thumb/thumb2`.
- **Game-side input doesn't fire from `type_text`** — by design. `type_text` is char-only for text widgets. Use `press_key`/`key_down`/`key_up` for game bindings.
- **`hold_ms × repeats` blocks editor** — only with `blocking:true` (clamped 500ms × 32 = 16s max). Default non-blocking path never sleeps.
- **Hold/Pressed trigger missed** — `blocking:true` puts Down+Up in one frame. Drop it; raise `hold_frames`/`hold_seconds` past the trigger's hold time.
- **`completed:false` in result** — normal: the Up (or axis zero / modifier releases) is still scheduled. Wait `hold_seconds` + a few frames before asserting.
- **`key_axis` stick drifts after call** — `auto_zero:false` or PIE ended mid-hold. Send `value:0`.
- **`delivery:"player_controller"` + `warning`** — that player has no input device; turn off `bFilterInputByPlatformUser` or assign a device.
- **`Unknown modifier`** — only ctrl/shift/alt/cmd families (see Modifiers).

## See also

- `editor_query` — PIE lifecycle (`start_play`/`pause_pie`/`resume_pie`/`stop_pie`/`step_pie`/`is_pie_active`/`take_screenshot`)
- `ui_query` — UMG widget screen positions
- `unreal-debugging` — broader PIE + debug workflow
