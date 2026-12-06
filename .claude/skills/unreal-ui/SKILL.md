---
name: unreal-ui
description: Use when working with Unreal Engine UI via Shovel MCP — creating widget blueprints, building HUDs, menus, settings panels, styling, animations, data binding, save systems, and accessibility. Triggers on UI, HUD, widget, menu, settings, save game, accessibility, font, anchor, toast, dialog, loading screen.
---

# Unreal UI Workflows

**141 actions** via `ui_query()`: 79 always-on + 62 CommonUI (plugin-conditional). Discover: `shovel_discover({ namespace: "ui" })`. CommonUI only: `shovel_discover({ namespace: "ui", category: "CommonUI" })`. Always-on: Widget CRUD (8), Slot (3), Templates (8), Styling (6), v1 Animation (5 — `create_animation` + `add_animation_keyframe` `[DEPRECATED]`; prefer `create_animation_v2`), v2 Animation hoisted (5), Bindings (4), Settings scaffolds (5), Accessibility (4), Hoisted Design Import (5), EffectSurface (10), **Spec Builder (3 — `build_ui_from_spec`, `dump_ui_spec_schema`, `dump_ui_spec`)**, **Capture (1 — `capture_widget`)**, Type Registry diagnostic (1), GAS attribute binding (4 — `bind_widget_to_attribute`, `unbind_widget_attribute`, `list_attribute_bindings`, `clear_widget_attribute_bindings`; registered into `ui` from MonolithGAS; runtime extension ships in Runtime module `MonolithGASRuntime` → works in packaged builds too), Sound ingest (1 — `import_sound_from_bytes`), Menus + variables + widget identity (6 — `build_menu_from_spec`, `add_widget_variable`, `list_widget_property_enums`, `set_widget_is_variable`, `rename_widget`, `dump_blueprint_compile_log`).

**Offscreen widget→PNG (v0.16, `editor` namespace):** besides `ui.capture_widget`, `editor_query("capture_scene_preview", {asset_type:"widget", asset_path, scale?})` renders a Widget Blueprint to PNG in an offscreen world (optional `scale`, transparent background) — handy for thumbnailing menus/HUDs without entering PIE.

**CommonUI actions need the CommonUI plugin** (stock UE 5.7 at `Engine/Plugins/Runtime/CommonUI/`). Absent → 62 actions silently unregister (61 in `Source/MonolithUI/Private/CommonUI/*.cpp` + inline `dump_style_cache_stats` lambda). Detect via `shovel_discover`.

## Key Parameters

- `asset_path` -- Widget Blueprint path (e.g. `/Game/UI/WBP_MyWidget`)
- `save_path` -- destination for new WBP assets
- `widget_name` / `widget_class` -- widget name in tree / type (`TextBlock`, `Image`, `Button`, etc.)
- `parent_name` -- parent panel (omit for root)
- `anchor_preset` -- `center`, `top_left`, `stretch_fill`, etc.

## Action Reference

| Action | Key Params | Purpose |
|--------|-----------|---------|
| **Widget CRUD (8)** | | |
| `create_widget_blueprint` | `save_path`, `parent_class`?, `root_widget`?, `editor_utility`? | Create new WBP. `editor_utility:true` → Editor Utility Widget BP (default parent `EditorUtilityWidget`; auto-on when parent derives from it). Returns `asset_class`, `editor_utility` |
| `get_widget_tree` | `asset_path` | Full hierarchy as JSON |
| `get_live_widget_tree` | `root_widget_name`?, `include_runtime_fields`?, `max_depth`? | **PIE.** What's actually on screen: live text, cached geometry, effective visibility |
| `add_widget` | `asset_path`, `widget_class`, `widget_name`?, `parent_name`? (alias `parent`), `anchor_preset`?, `position`?, `size`?, `save`? | Add widget to panel. Compiles, but only on disk with `save:true` (`saved`) |
| `remove_widget` | `asset_path`, `widget_name` | Remove from tree |
| `set_widget_property` | `asset_path`, `widget_name`, `property_name`, `value` | Set any UPROPERTY. `value` is `any` — send real JSON |
| `compile_widget` | `asset_path` | Compile WBP |
| `list_widget_types` | `filter`? | Available widget classes |
| **Slot & Layout (3)** | | |
| `set_slot_property` | `asset_path`, `widget_name`, `anchors`?, `offsets`?, `position`?, `size`?, `z_order`?, `padding`?, `row`?, `column`?, `row_span`?, `column_span`? | Any slot property. Grid params hit UniformGrid/Grid slots (spans = Grid only) |
| `set_anchor_preset` | `asset_path`, `widget_name`, `preset` | Named anchor preset |
| `move_widget` | `asset_path`, `widget_name`, `new_parent_name` | Reparent widget |
| **Templates (8)** | | |
| `create_hud_element` | `asset_path`, `element_type`, `save`? | crosshair, health_bar, ammo_counter, stamina_bar, interaction_prompt, damage_indicator, compass, subtitles, flashlight_battery. `save:true` writes to disk (`saved`) |
| `create_menu` | `save_path`, `menu_type`, `buttons`? | main_menu, pause_menu, death_screen, credits |
| `create_settings_panel` | `save_path`, `tabs`? | Tabbed settings (graphics, audio, controls, gameplay, accessibility) |
| `create_dialog` | `save_path`, `title`?, `body`?, `confirm_text`?, `cancel_text`? | Confirmation dialog |
| `create_notification_toast` | `save_path`, `position`? | Toast widget |
| `create_loading_screen` | `save_path`, `show_progress`?, `show_tips`?, `show_spinner`? | Loading screen |
| `create_inventory_grid` | `save_path`, `columns`?, `rows`?, `slot_size`? | Inventory grid |
| `create_save_slot_list` | `save_path`, `max_slots`? | Save slot selector |
| **Styling (6)** | | |
| `set_brush` | `asset_path`, `widget_name`, `property_name`?, `draw_type`?, `tint_color`? (alias `color`), `corner_radius`?, `texture_path`? | Configure brush. Omit `property_name` → auto: Image→`Brush`, Border/RoundedBorder→`Background` |
| `set_font` | `asset_path`, `widget_name`, `font_size`?, `typeface`?, `outline_size`?, `outline_color`? | Font on text widgets |
| `set_color_scheme` | `colors` | EStyleColor User1-16 palette |
| `batch_style` | `asset_path`, `widget_class`, `property_name`, `value` | Apply to all widgets of class |
| `set_text` | `asset_path`, `widget_name`, `text`, `text_color`?, `font_size`?, `justification`? | Convenience text setter |
| `set_image` | `asset_path`, `widget_name`, `texture_path`?, `material_path`?, `tint_color`?, `size`? | Convenience image setter |
| **Animation (5)** | | |
| `list_animations` | `asset_path` | List UWidgetAnimations |
| `get_animation_details` | `asset_path`, `animation_name` | Tracks, sections, keyframes |
| `create_animation` | `asset_path`, `animation_name`, `duration`, `tracks` | Create with keyframed tracks |
| `add_animation_keyframe` | `asset_path`, `animation_name`, `widget_name`, `property`, `time`, `value` | Add keyframe |
| `remove_animation` | `asset_path`, `animation_name` | Remove animation |
| **Data Binding (4)** | | |
| `list_widget_events` | `asset_path`, `widget_name`? | Bindable events |
| `list_widget_properties` | `asset_path`, `widget_name` | Settable properties with types |
| `setup_list_view` | `asset_path`, `list_widget_name`, `entry_widget_class`?, `entry_height`? | Configure ListView/TileView |
| `get_widget_bindings` | `asset_path` | All property bindings |
| **Settings & Save Scaffolding (5)** | | |
| `scaffold_game_user_settings` | `class_name`, `module_name`, `features`?, +layout opts | UGameUserSettings subclass C++ |
| `scaffold_save_game` | `class_name`, `module_name`, `properties`?, `base_class`?, `log_category`?, +layout opts | `base_class`: `LocalPlayerSaveGame` (default, engine versioning) \| `SaveGame` (plain USaveGame, scaffold stamps `SavedDataVersion` in `Serialize`) |
| `scaffold_save_subsystem` | `class_name`, `module_name`, `save_game_class`, `save_game_header`?, `log_category`?, +layout opts | Save management subsystem C++. `save_game_header` default = save class header in same subfolder/layout |
| `scaffold_audio_settings` | `categories`? | Audio settings wiring info |

Scaffold layout opts (3 file scaffolds above): `subfolder` (relative, no `..`/absolute), `layout`: `flat` (default, .h+.cpp in `Source/<Module>[/<sub>]`) \| `public_private` (.h → `Public/<sub>`, .cpp → `Private/<sub>`, .cpp includes `"<sub>/<Name>.h"`), `overwrite` (default false; refuses if .h OR .cpp exists). Module dir must exist. Response: `header_path`, `cpp_path`, `files_written[]`, `include_path`, `layout`, `overwritten`. `log_category` default = `DEFINE_LOG_CATEGORY_STATIC(Log<Class>, Log, All)` in the .cpp (not LogTemp); a given name is used verbatim (must be visible to the .cpp).
| `scaffold_input_remapping` | `actions`? | Keybinding remapping setup |
| **Accessibility (4)** | | |
| `scaffold_accessibility_subsystem` | `class_name`, `module_name` | Accessibility settings subsystem C++ |
| `audit_accessibility` | `asset_path` | Audit font size, focus, navigation, tooltips |
| `set_colorblind_mode` | `mode`, `severity`?, `correct`? | Colorblind correction (runtime) |
| `set_text_scale` | `scale` | UI text scale (runtime) |
| **Effect Surface (Phase J — visual styling)** | | |
| `apply_box_shadow` | `widget_blueprint_path`, `widget_name`, `offset_x/y`, `blur`, `spread?`, `color?`, `inset?` | One-shot CSS-style box shadow applied to a widget's effect surface. Round-trips through `apply_effect_surface_preset` semantics. |
| `set_rounded_corners` | `widget_blueprint_path`, `widget_name`, `radius` (or per-corner `top_left`/`top_right`/`bottom_left`/`bottom_right`) | Corner-rounding on the effect surface. |
| `set_effect_surface_fill` / `set_effect_surface_border` / `set_effect_surface_glow` / `set_effect_surface_filter` / `set_effect_surface_corners` | `widget_blueprint_path`, `widget_name`, surface-specific params | Granular setters for each effect-surface stack layer. |
| `apply_effect_surface_preset` | `widget_blueprint_path`, `widget_name`, `preset_name` | Apply a named composite (fill+border+glow+corners+filter) preset in one call. |
| `create_gradient_mid_from_spec` | `save_path`, `spec` | Generate a UMG-compatible gradient material instance from a spec. |
| **Animation events (Phase J — UMG anim sequencing)** | | |
| `add_animation_event_track` | `widget_blueprint_path`, `animation_name`, `event_name` | Create a named event track on a UMG animation. |
| `bind_animation_to_event` | `widget_blueprint_path`, `animation_name`, `event_name`, `handler` | Wire a track event to a BP function or delegate. |
| `add_bezier_eased_segment` | `widget_blueprint_path`, `animation_name`, `track`, `start`, `end`, `easing` | Add a bezier-eased segment to an animation track. |
| `bake_spring_animation` | `widget_blueprint_path`, `animation_name`, `track`, `spring_params` | Bake a spring response into keyframes for a UMG anim track. |
| **Asset import** | | |
| `import_font_family` | `directory`, `family_name` | Import a font family (multiple weights/styles) as a single Unreal font asset. |
| `import_texture_from_bytes` | `bytes` (base64), `save_path`, `format?` | Inline texture import from in-memory bytes — useful for tests and procgen flows that don't want a file-on-disk round-trip. |
| **Diagnostics** | | |
| `dump_property_allowlist` | — | Dump the property allowlist that bounds what `set_*` actions are willing to write — handy when an unexpected "property not allowed" error fires. |
| **Capture (1)** | | |
| `capture_widget` | `asset_path`, `width`?, `height`?, `widget_name`?, `output_path`?, `as_base64`?, `force_render`? | Render WBP→PNG **offscreen, no PIE** + return compile errors/warnings. Compiles first; skips render on compile errors unless `force_render`. Size: omit width/height → widget desired size (fallback 1280×720). Returns `saved_path` (Saved/Screenshots/Shovel/ by default); `as_base64` adds `image_base64`. Use to visually verify UMG. Screen-space only — world-space WidgetComponents use `editor.capture_viewport`. Relative `output_path` resolves against the project dir. |

### Menus, variables + widget identity (always-on)

| Action | Key Params | Purpose |
|---|---|---|
| `build_ui_from_spec` | `asset_path`, `spec`, `mode?` (`rebuild` default / `patch`), `overwrite?`, `dry_run?`, `treat_warnings_as_errors?`, `raw_mode?`, `request_id?` | One WBP from a UISpec (`dump_ui_spec_schema` for shape; `dump_ui_spec` reads one back). Transactional, rolls back on failure. **`rebuild` tears the tree down**: props the spec can't model (WidgetStyle tints, BlurStrength, tooltips, render transforms, unmodelled slot fields, loc keys) reset to class defaults — listed under `data_loss {property_count, widget_count, widgets_audited, localization_keys_reset, suppressed, advice, properties[{kind, widget, widget_class, property_path, current_value, resets_to}]}`. **`patch`** reuses widgets by id + exact class, writes only what the spec names, keeps unchanged FText loc keys; `overwrite` ignored. Audit runs on `dry_run:true` — preview the loss before committing. Unknown `mode` → -32602 |
| `build_menu_from_spec` | `screens`, `nav_overrides?`, `focus_table?`, `layers?`, `mode?`, `overwrite?`, `dry_run?` | Build a whole menu from ONE document. Each `screens[]` entry is `{id, asset_path, spec}` and goes through the same pipeline as `build_ui_from_spec` (`mode` applies to every screen; default `rebuild` tears each existing screen down); a second pass then applies `nav_overrides[]` across every screen once they all exist — which is the point, since a single-screen call cannot see the others. Returns per-screen `build_result`, `aggregation`, and `aggregate_data_loss {property_count, suppressed, screens_with_loss[], advice}` when any screen lost properties. See below. |
| `add_widget_variable` | `asset_path`, `var_name`, `var_type` | Add a member variable to the WBP. `var_type` tokens: `bool`/`int`/`int64`/`float`/`double`/`name`/`text`/`string`/`byte`, `object:Class`, `class:Class`, `struct:Name`, `enum:Name`, `softobject:Class`, and container forms. An unresolvable sub-object is a hard error, not a silently-plain variable. |
| `list_widget_property_enums` | `asset_path`, `widget_name`, `property` | The legal enum values for one widget property — call before `set_widget_property` instead of guessing a token. |
| `set_widget_is_variable` | `asset_path`, `widget_name`, `is_variable` | Flip `bIsVariable` so the widget becomes addressable from the event graph. |
| `rename_widget` | `asset_path`, `old_name`, `new_name` | Rename a widget and fix up the references that point at it. |
| `dump_blueprint_compile_log` | `asset_path` | The compiler's own log for a WBP — use when `compile_widget` reports failure without enough detail. |

#### `build_menu_from_spec` — what it applies, and what it does not

- `nav_overrides[]` — `{screen, widget, direction, target?, rule?}`. **Applied.** Pure UMG, so it works in every build. An explicit `target` must live in the SAME screen: UMG resolves navigation targets by name within one widget tree, so a cross-screen target is rejected rather than written and silently ignored.
- `focus_table[]` — `{screen, target}`. **Applied where CommonUI exists.** Writes `DesiredFocusTargetName` on the screen's CDO; the screen must be a `UCommonActivatableWidget` exposing that `FName` UPROPERTY (add one with `add_widget_variable` and override `NativeGetDesiredFocusTarget`). Reports itself skipped when `WITH_COMMONUI=0`.
- `layers[]` — **NOT applied**, and the response says so. Activatable-stack membership is runtime container state that no WBP can record. Build the stack with `create_activatable_stack` and push screens at runtime.
- Unknown direction/rule tokens and duplicate screen ids are errors, never defaults.
- Rebuilding over existing screens: check top-level `aggregate_data_loss` (not just `bSuccess` + counts). Run `dry_run:true` first; if loss shows, re-issue with `mode:"patch"`. Per-widget detail stays in `screens[N].build_result.data_loss`.

## Property values (`set_widget_property`)

Allowlist-gated by default. These UWidget base props work on **every** widget, registered type or
not — no `raw_mode` needed: `Visibility`, `RenderOpacity`, `ToolTipText`, `bIsEnabled`,
`RenderTransform.Angle`, `RenderTransform.Scale`, `RenderTransform.Translation`.
`raw_mode=true` still bypasses the gate for anything else. `dump_property_allowlist` shows what's
allowed for a type.

Struct shapes accepted:

| Type | Shapes |
|------|--------|
| Margin | `20` (uniform), `[l,t,r,b]`, `{left,top,right,bottom}`, `"l,t,r,b"` — plus any of these as a JSON *string* |
| Vector4 | `[x,y,z,w]`, `{x,y,z,w}`, `"x,y,z,w"` — plus stringified forms |
| Vector2D | `[x,y]`, `{x,y}`, `"x,y"` |
| LinearColor / SlateColor | `#RRGGBB` / `#RRGGBBAA`, `{r,g,b,a}`, `[r,g,b,a]`, `"r,g,b[,a]"`, UE text `"(R=1,G=0.5,B=0,A=1)"` or `"(SpecifiedColor=(R=..,G=..,B=..,A=..))"`. Anything else is an error, never a silent `(0,0,0,0)` |

`build_ui_from_spec` colors (`fontColor`, `background`, `borderColor`, `solidColor`) take the same: `#hex`, `"r,g,b,a"`, `{r,g,b,a}` object or `[r,g,b,a]` (linear 0..1).

String coercion exists because the proxy/CLI serialise nested params to text. Malformed lists are
rejected, not zero-filled: `"-"`, `"+"`, `"."` and `"1,,2,3,4"` all error.

## Anchor Presets

`top_left`(0,0,0,0) `top_center`(0.5,0,0.5,0) `top_right`(1,0,1,0) `center_left`(0,0.5,0,0.5) `center`(0.5,0.5,0.5,0.5) `center_right`(1,0.5,1,0.5) `bottom_left`(0,1,0,1) `bottom_center`(0.5,1,0.5,1) `bottom_right`(1,1,1,1) `stretch_fill`(0,0,1,1) `stretch_horizontal`(0,0.5,1,0.5) `stretch_vertical`(0.5,0,0.5,1)

## Typical Workflow: Build a HUD

```
1. ui_query("create_widget_blueprint", {"save_path": "/Game/UI/WBP_GameHUD"})
2. ui_query("create_hud_element", {"asset_path": "/Game/UI/WBP_GameHUD", "element_type": "health_bar"})
3. ui_query("create_hud_element", {"asset_path": "/Game/UI/WBP_GameHUD", "element_type": "crosshair"})
4. ui_query("set_font", {"asset_path": "/Game/UI/WBP_GameHUD", "widget_name": "ammo_counter_Current", "font_size": 28, "typeface": "Bold"})
```

## Verifying a HUD (don't screenshot it)

`get_widget_tree` reads the **asset** — design-time defaults. `get_live_widget_tree` reads what's **on screen** in PIE. They disagree exactly where bugs live: text set by `SetText`, panels collapsed by game logic, widgets pushed from C++ that exist in no asset hierarchy.

```
1. editor.run_pie_smoke({ map: "...", duration: 3 })     # or any running PIE
2. ui_query("get_live_widget_tree", { root_widget_name: "WBP_HUD" })
```

Per node: `text` (exact string), `geometry` (`absolute_x/y`, `local_width/height`), `is_effectively_visible` (ancestor-walked — a "Visible" widget under a Collapsed parent is not on screen), `truncated` at `max_depth`.

Assert on those instead of reading pixels. `count:0` with a `note` distinguishes "nothing in viewport" from "your filter matched nothing". Nested `UUserWidget`s are descended into (the asset walk stops at them). For the full assert-on-state playbook (verification tiers, `sample_spec`+`expect`, when pixels ARE right) see the **unreal-verification** skill.

## Gameplay HUD recipe (score / countdown / win-lose / restart)

The classic beginner-game HUD (bound score, countdown timer, end screen, restart). Widget assets are `ui_query`; the runtime wiring is `blueprint.add_node` in the GameMode/PlayerController/HUD BP — see [unreal-blueprints](../unreal-blueprints/SKILL.md).

1. **Widget:** `create_widget_blueprint({ save_path: "/Game/UI/WBP_HUD" })` → `add_widget` a Canvas + `TextBlock` (anchor `top_right` for a timer, `top_left` for score).
2. **Show it at runtime:** in GameMode `BeginPlay`, author `blueprint.add_node({ node_type:"CreateWidget", widget_class:"/Game/UI/WBP_HUD" })` (typed ReturnValue + expose-on-spawn pins; NOT CallFunction — `WidgetBlueprintLibrary::Create` is internal-only) + `Add to Viewport` (CallFunction `AddToViewport` on the ReturnValue). Promote the widget to a variable to update it later.
3. **Bind text:** mark the Text "Is Variable"; drive it with `Set Text (Text)` from a score/time var, building the string with `FormatText`/Append (`blueprint.add_node`).
4. **Countdown:** a `Time` int var + `Set Timer by Event` (looping, 1.0s) that decrements it; `Branch` on `Time <= 0` → lose. A separate `bGameOver` bool gates the loop.
5. **End screen:** a `WBP_EndScreen` with centered text + a `Button`. On the button's `On Clicked`, author `Open Level` (the `GameplayStatics::OpenLevel` node — NOT `editor.open_level`, which is editor-only) to restart the current level.
6. **Reusable win/lose screen:** give `WBP_EndScreen` a message var with `add_variable({ ..., instance_editable: true, expose_on_spawn: true })` so `Create Widget` exposes it as a spawn pin (verified flags). One widget, both outcomes.

## Horror UI + Accessibility Guidelines

**Horror:**
- No health bar — vignette + desaturation + heartbeat audio via post-process
- Minimal HUD — auto-hide when full (stamina)
- Subtitles ON by default — caption ALL sounds
- Diegetic — flashlight battery on prop, not overlay
- No minimap — navigation uncertainty = horror
- Short interaction trace — must get close

**Accessibility (hospice-critical):**
- **Atkinson Hyperlegible** at `Content/UI/Fonts/Atkinson/`
- Min: 18pt body, 22pt subtitles
- Always offer: text scale, colorblind mode, reduced motion, hold-vs-toggle
- Focus indicators visually distinct (not just color)
- Run `audit_accessibility` on every WBP before shipping

---

## CommonUI Actions (62, conditional)

Need CommonUI plugin (stock UE 5.7). Build.cs detects via 3-location scan; missing → silent unregister.

Filter: `shovel_discover({ namespace: "ui", category: "CommonUI" })`. `[RUNTIME]` actions require PIE — without it they return the canonical "requires Play-In-Editor (PIE)" error (over MCP: `isError` + message text; the `-32011` code / `error.data` are server-side only). Pre-gate via the `requires_pie:true` flag `shovel_discover` sets on them.

### A: Activatable Lifecycle (8)

| Action | Params | Purpose |
|---|---|---|
| `create_activatable_widget` | `save_path`, `root_widget`? | New WBP subclass of UCommonActivatableWidget |
| `create_activatable_stack` | `wbp_path`, `widget_name`, `parent_widget`? | Add UCommonActivatableWidgetStack into existing tree |
| `create_activatable_switcher` | `wbp_path`, `widget_name`, `parent_widget`? | Add UCommonActivatableWidgetSwitcher |
| `configure_activatable` | `wbp_path`, `bAutoActivate`?, `bIsModal`?, `bIsBackHandler`?, `activated_visibility`?, `deactivated_visibility`?, `input_mapping`?, `input_mapping_priority`? | Stamp CDO flags |
| `push_to_activatable_stack` `[RUNTIME]` | `container_name`, `widget_class` | Push widget class onto named container |
| `pop_activatable_stack` `[RUNTIME]` | `container_name`, `mode`? (top/all) | Pop top or clear |
| `get_activatable_stack_state` `[RUNTIME]` | `container_name` | Depth + top widget |
| `set_activatable_transition` | `wbp_path`, `widget_name`, `transition_type`?, `transition_duration`?, `transition_curve_type`? | Tune transition |

### B: Buttons + Styling (9)

| Action | Params | Purpose |
|---|---|---|
| `convert_button_to_common` | `wbp_path`, `widget_name` | Replace UButton with UCommonButtonBase (child NOT auto-transferred — see Limitations) |
| `configure_common_button` | `wbp_path`, `widget_name`, `is_toggleable`?, `requires_hold`?, `min/max_width/height`?, `click_method`?, `disabled_reason`? | Set button behavior |
| `create_common_button_style` | `package_path`, `asset_name`, `properties`? | Create UCommonButtonStyle asset |
| `create_common_text_style` | same | Create UCommonTextStyle asset |
| `create_common_border_style` | same | Create UCommonBorderStyle asset |
| `apply_style_to_widget` | `wbp_path`, `widget_name`, `style_asset` | Assign style class to button/text/border |
| `batch_retheme` | `folder_path`, `old_style`, `new_style` | Swap style class refs across WBPs |
| `configure_common_text` | `wbp_path`, `widget_name`, `wrap_text_width`?, `line_height_percentage`?, `mobile_font_size_multiplier`?, `scrolling_enabled`?, `text_case`? | UCommonTextBlock props |
| `configure_common_border` | `wbp_path`, `widget_name`, `reduce_padding_by_safezone`?, `minimum_padding`? | UCommonBorder props |

### C: Input / Actions / Glyphs (7)

| Action | Params | Purpose |
|---|---|---|
| `create_input_action_data_table` | `package_path`, `asset_name` | UDataTable of FCommonInputActionDataBase |
| `add_input_action_row` | `table_path`, `row_name`, `display_name`, `hold_display_name`?, `nav_bar_priority`?, `keyboard_key`?, `gamepad_key`?, `touch_key`? | Add action row (struct fields as UE text format) |
| `bind_common_action_widget` | `wbp_path`, `widget_name`, `table_path`, `row_name` | Point UCommonActionWidget at DataTable row |
| `create_bound_action_bar` | `wbp_path`, `widget_name`, `parent_widget`?, `action_button_class`? | Add UCommonBoundActionBar to tree. Omitting `action_button_class` uses the stock button, created on first use (a bar with no button class fails compile) |
| `get_active_input_type` `[RUNTIME]` | — | Current ECommonInputType from LocalPlayer subsystem |
| `set_input_type_override` `[RUNTIME]` | `input_type` (MouseAndKeyboard/Gamepad/Touch) | Force input type for test |
| `list_platform_input_tables` | — | UCommonInputSettings.ControllerData entries |

### D: Navigation / Focus (5)

| Action | Params | Purpose |
|---|---|---|
| `set_widget_navigation` | `wbp_path`, `widget_name`, `direction` (Up/Down/Left/Right/Next/Previous), `rule` (Escape/Stop/Wrap/Explicit/Custom/CustomBoundary), `explicit_target`? | Set per-direction nav rule |
| `set_initial_focus_target` | `wbp_path`, `target_widget` | Stamp DesiredFocusTargetName on UCommonActivatableWidget CDO (WBP must expose property) |
| `force_focus` `[RUNTIME]` | `widget_name` | SetFocus on named live widget |
| `get_focus_path` `[RUNTIME]` | — | Slate focus chain leaf→root |
| `request_refresh_focus` `[RUNTIME]` | `widget_name` | Trigger RequestRefreshFocus on activatable |

### E: Lists / Tabs / Groups / Switchers / Carousel / HW Visibility (7)

| Action | Params | Purpose |
|---|---|---|
| `setup_common_list_view` | `wbp_path`, `widget_name`, `entry_class`, `entry_spacing`?, `pool_size`? | Configure UCommonListView / UCommonTileView |
| `create_tab_list_widget` | `save_path` | New WBP subclass of UCommonTabListWidgetBase |
| `register_tab` `[RUNTIME]` | `tab_list_name`, `tab_id`, `button_class`, `tab_index`? | RegisterTab on live instance |
| `create_button_group` `[RUNTIME]` | `button_names` (array), `selection_required`? | UCommonButtonGroupBase wrapping PIE widgets |
| `configure_animated_switcher` | `wbp_path`, `widget_name`, `transition_type`?, `transition_duration`?, `transition_curve_type`? | UCommonAnimatedSwitcher props |
| `create_widget_carousel` | `wbp_path`, `widget_name`, `parent_widget`? | Add UCommonWidgetCarousel to tree |
| `create_hardware_visibility_border` | `wbp_path`, `widget_name`, `parent_widget`?, `visibility_query`? | Add UCommonHardwareVisibilityBorder with optional FGameplayTagQuery |

### F: Content (4)

| Action | Params | Purpose |
|---|---|---|
| `configure_numeric_text` | `wbp_path`, `widget_name`, `numeric_type`?, `current_value`?, `formatting_specification`?, `ease_out_exponent`?, `post_interpolation_shrink_duration`? | UCommonNumericTextBlock |
| `configure_rotator` | `wbp_path`, `widget_name`, `labels`?, `selected_index`? | UCommonRotator labels |
| `create_lazy_image` | `wbp_path`, `widget_name`, `parent_widget`? | Add UCommonLazyImage |
| `create_load_guard` | `wbp_path`, `widget_name`, `parent_widget`? | Add UCommonLoadGuard |

### G: Dialog / Modal (2)

| Action | Params | Purpose |
|---|---|---|
| `show_common_message` `[RUNTIME]` | `container_name`, `dialog_class` | Push dialog WBP onto named container (fire-and-forward — result binding in dialog WBP) |
| `configure_modal_overlay` | `wbp_path`, `parent_widget`, `blur_widget_name`?, `blur_strength`? | Add UBackgroundBlur behind a parent panel |

### H: Audit + Lint (4)

| Action | Params | Purpose |
|---|---|---|
| `audit_commonui_widget` | `wbp_path` | Per-WBP lint: missing styles, unbound action widgets, missing focus target |
| `export_commonui_report` | `folder_path`? | Project-wide coverage report: activatable count, button styling ratio, action-widget binding ratio |
| `hot_reload_styles` `[RUNTIME, EXPERIMENTAL]` | — | Re-apply styles to all PIE buttons |
| `dump_action_router_state` `[RUNTIME, EXPERIMENTAL]` | — | Input subsystem + activatable container states |

### I: Accessibility Bridge (4)

| Action | Params | Purpose |
|---|---|---|
| `enforce_focus_ring` | `folder_path` | Audit: report unstyled UCommonButtonBase widgets |
| `wrap_with_reduce_motion_gate` | `folder_path` | Stamp bRespectReduceMotion on WBP CDOs (author must expose property + branch animation on subsystem) |
| `set_text_scale_binding` | `folder_path` | Stamp bHonorAccessibilityTextScale on WBP CDOs |
| `apply_high_contrast_variant` | `folder_path`, `normal_style`, `high_contrast_style` | Swap style class refs to HC variant |

### J: Scaffolders + conversions (11)

One-shot menu builders and the widget-surgery helpers, all CommonUI-only.

| Action | Purpose |
|---|---|
| `scaffold_main_menu` | Package + WBP on `UCommonActivatableWidget` + Overlay/VerticalBox/buttons/ActionBar/focus/nav, compiled. Default buttons Continue/NewGame/Options/Quit. Buttons built from `button_class`? (concrete `_C`; default = Tokenforge button if enabled, else stock `/Game/Monolith/CommonUI/MonolithDefaultCommonButton`, created on first use); response echoes `button_class`. Up/Down nav persists across reload. |
| `scaffold_settings_panel_with_tabs` | `UCommonTabListWidgetBase` + `UCommonAnimatedSwitcher` content area + N placeholder panels. Default tabs Gameplay/Audio/Video/Accessibility/Controls. |
| `scaffold_pause_menu` | Resume/Settings/Inventory/Quit, Resume focused first, Quit requires hold, plus a backdrop `UBorder` for blur. Same `button_class`? default as main menu. |
| `apply_token_binding` | Bind a design-token style set. Needs the optional Tokenforge plugin; returns a clear error when absent. |
| `set_action_bar_button_class` | Stamp the ActionBar's button class as an archetype write, so it survives recompile. |
| `convert_textblock_to_common` / `convert_border_to_common` | Swap a stock widget for its CommonUI equivalent in place. |
| `reparent_widget_root` | Reparent a WBP's root widget. |
| `audit_focus_chain` | Walk the gamepad focus chain and report breaks. |
| `dump_widget_navigation` | Read back every navigation rule on a WBP — pairs with `set_widget_navigation`. |
| `set_widget_navigation_bulk` | Set many navigation rules in one call instead of N. |

### CommonUI Known Limitations

- `convert_button_to_common` does NOT auto-transfer UButton children — UCommonButtonBase uses internal tree. Rewire manually.
- `set_initial_focus_target` needs WBP to expose `DesiredFocusTargetName` FName UPROPERTY.
- `show_common_message` is fire-and-forward — async result-binding in dialog WBP.
- `dump_action_router_state` can't read private `CurrentInputLocks` (engine PR candidate).
- 50 CommonUI actions need PIE for functional testing.
