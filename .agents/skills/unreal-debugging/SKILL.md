---
name: unreal-debugging
description: Use when debugging Unreal Engine issues via Shovel MCP — build errors, editor log searching, crash context, Live Coding builds, PIE control (pause/resume/step), level save/create, package/cook/lighting/navmesh pipeline, viewport camera steering (move/look_at/fov/view_mode/realtime/game_view), and common UE error patterns. Triggers on build error, compile error, crash, log, debug, stack trace, assertion, PIE, play-in-editor, package, cook, lighting build, navmesh, save level, create level, move camera, look at, set fov, view mode, wireframe, game view.
---

# Unreal Debugging & Editor Control Workflows

**50+ actions** via `editor_query()`. Discover: `shovel_discover({ namespace: "editor" })`.

## Debugging failed calls — opt-in `debug` parameter

Every action accepts `debug`:
- omitted/`false` (default) — compact response, no `_debug` block.
- `true` — adds `_debug`: resolved class/asset/actor paths, write counters, world/PIE state, package dirty flags, timings.
- `"verbose"` — also adds per-field `write_verify` (read-back of every property write).

Errors **always** carry `_validation: [{field, reason, hint, allowed?}]` regardless of `debug`. Validator collects every offending field at once — fix in one retry.

**When:** retry failing call with `debug: true` before guessing. Don't set on every call — bloats response.

`_debug` fields:
- `resolved_paths` — class/asset/actor paths used
- `world` — `{ pie, package, is_dirty, world_type }` (catches "saved wrong world")
- `counters` — `props_written`, `props_failed`, `fast_path`, `import_text`, `unknown_properties`, `textures_rebound`
- `write_verify` *(verbose only)* — per-field read-back
- `timings_ms` — per-phase
- `notes` / `warnings`

## Action Reference — diagnostics & build output

| Action | Purpose |
|--------|---------|
| `trigger_build` / `live_compile` | Live Coding compile. `live_compile` accepts `wait` (bool) |
| `get_build_errors` | Compile errors/warnings + additive `fix_hints[]` / per-error `fix_hint` (LNK2019 module resolution, C4996 deprecation message, generated.h-last). Params: `since`, `since_marker`, `since_iso`, `clear_baseline`, `category`, `compile_only`, `exclude_categories` |
| `get_build_status` | Build in progress / succeeded / failed |
| `get_build_summary` | Stats across recent builds |
| `search_build_output` | Search build output by pattern |
| `get_recent_logs` | N most recent log entries |
| `search_logs` | Search by pattern, category, verbosity |
| `tail_log` | Latest log entries (like `tail -f`) |
| `get_log_categories` | All active log categories |
| `get_log_stats` | Error/warning counts by category |
| `get_compile_output` | Structured compile report: result, time, errors, patch status |
| `get_crash_context` | Crash dump, stack trace, system info (post-mortem; reads `Saved/Logs/CrashContext.runtime-xml`) |
| `get_stat_group_values` | Read a stat group as typed data instead of a HUD screenshot — see below |

### `get_stat_group_values` — stats as data

```
editor_query({ action: "get_stat_group_values",
               params: { group_name: "Anim", sample_frames: 4 } })
```

`group_name` takes `STATGROUP_Anim` or bare `Anim`; project-defined groups work the same. Counters come back raw, cycle stats in **milliseconds**. `sample_frames > 1` returns per-stat min/avg/max over the last N already-settled frames.

**Enabling a group is not enough to get data.** It reads the live stats stream, which only produces frames while collection is primary-enabled. Have stats already running — PIE up with an on-screen stat, or `run_console_command({ command: "stat Anim" })` first — otherwise you get `settled:false` with zero stats, which means "retry once a frame has gone by", not "this group is empty". A group this action enables is disabled again on completion; one already collecting is left alone.

`#if STATS` gated: present in Development editor builds, absent in Shipping/Test, where it returns a clean "stats system not compiled in" error rather than vanishing from the namespace.

## `crash.*` — post-crash triage only

Top-level MCP tools (not actions inside `editor_query`) **owned by the
proxy**, not the editor. Use ONLY when responding to a crash — never during
normal operation. For routine diagnostics use `get_recent_logs` /
`search_logs` / `get_crash_context` above.

The Shovel plugin writes `<ProjectDir>/Saved/Monolith/Crashes/live_crash.json`
from its fatal-error hook before the CrashReportClient dialog appears. The
two proxies (`Tools/MonolithProxy/` C++ and `Scripts/shovel_proxy.py`
Python) read that file on disk and serve it via MCP — so these tools work
even while the editor is dead and the crash dialog is still on screen. The
crash dialog itself is **deliberately not dismissed** by the MCP layer; the
user sees and dismisses it normally.

Each dump is also archived beside the live one as `Crashes/<timestamp>.json`,
newest 20 kept. Nothing reads the archive automatically — it exists so a second
crash cannot erase the first. If the user asks about a crash from earlier in the
session, read those files directly.

| Tool | Purpose |
|------|---------|
| `crash.get_dump` | Returns `{ has_fresh_dump, is_fresh, crash_origin, known_issue, top_module, timestamp_iso, age_hours, editor_alive, editor_pid, has_dump, live_crash, crash_context_xml }` — headline verdict first. `live_crash` carries `stack_text`, `error_message`, `recent_log[]`, `allow_restart_on_crash`. **Read `has_fresh_dump`, not `has_dump`**: `has_dump` only means a dump FILE exists, which stays true forever after any past crash; `has_fresh_dump` (≤24 h old and belonging to this session) is what says a crash just happened. Pass `compact:true` for a ~1 KB summary (no XML/recent_log, top 25 frames) instead of the full ~16 KB. **Check `known_issue` before you read the stack** — see below. |
| `crash.restart_editor` | Kills the dead editor pid and spawns a fresh one with the project re-opened. Param: `force` (bool, default false). Returns `{ refused, reason, restarting, stopped_pie, killed_old_pid, new_pid, ready }`. Ends a live PIE session before it signals the old pid (`stopped_pie`) — a PIE world that survives to the exit purge crashes the editor a second time on the way out. Does NOT save — the editor is already dead, so anything unsaved from that session is gone (unlike `editor.restart`, which force-saves). `ready` is the readiness signal — see "After restart — readiness" below. Refuses when `live_crash.json` is missing OR `allow_restart_on_crash` is false OR `crash_origin != "game"` (unless `force: true`). Also refuses when a `build.run` for this project is still running, or when the last one FAILED — relaunching then hangs on UE's "Missing Modules" dialog, which fires before the plugin loads and can't be auto-dismissed. `force: true` overrides that gate too. The gate reads the newest build job for the project from any session, so fix the build (or `build.run` again) rather than retrying blind. |

### Decision rule (before calling `crash.restart_editor`)

**First read `known_issue`.** Non-empty means the crash is already diagnosed and
written up: report that one line and stop. Don't read the stack, don't restart.
The string names its own write-up if you need more.

Otherwise read `crash_origin`. Buckets come from descriptors, not name guesses: `game` = any
module the `.uproject` declares (or the project-named module); `shovel_plugin` = a module
`Shovel.uplugin` declares. Project-local plugins and engine plugins (e.g. ZoneGraph) are
`third_party`.

- `game` — restart is appropriate. Explain to the user what crashed first
  (one or two sentences from `error_message` + `top_module`), then call
  `crash.restart_editor` with no params.
- `shovel_plugin` / `engine` / `third_party` / `unknown` — **PAUSE.**
  Report the stack trace + `error_message` to the user. Do NOT try to fix
  it and do NOT restart. These are bugs outside the game's project source;
  silently restarting masks the real problem. If the Shovel plugin
  itself crashed, that especially needs human attention, not an automatic
  relaunch. Only pass `force: true` if the user, after seeing your report,
  explicitly asks for a restart.

### A dirty exit is not always a crash

After a tooling-initiated kill (`crash.restart_editor`, or an external `SIGTERM`),
a session log that just stops — no trailing `LogExit: Exiting.` → `Log file closed`
— is the exit path failing, not a new runtime failure. Two shapes:

- **PIE was live at exit** — a world subsystem crashed during the exit purge.
  `known_issue` names it. Shovel prevents it (**End PIE On Editor Exit**, default
  on) and `crash.restart_editor` drains PIE before it signals; a log carrying
  `OnEditorPreExit: ending live PIE session` then exiting cleanly is that working.
- **`MODAL_OPEN` with no matching close** — the game thread was blocked in a Slate
  modal, never serviced the signal, and was `SIGKILL`ed. Truncated log, and **no
  crash dump at all**. Don't go looking for one.

### After restart — readiness (don't poll the filesystem)

`crash.restart_editor` already blocks up to 120s polling the editor's `/health`
endpoint, then returns `ready`. Just read it:
- `ready: true` → editor back + MCP answering. Proceed.
- `ready: false` → 120s elapsed, server never came up. Real failure — report it, don't bash-loop. If it has `toolchain_diagnosis`, UE died at startup behind a dialog (see Toolchain below), so report that.
- Refused with `toolchain` → the editor would fail to start. Apply the fixes (below), then retry. `force:true` skips the check.

Do NOT poll `~/.shovel/instances/` to detect readiness. The sentinel
`shovel-<pid>.json` is written when the editor *binds its port*, before the MCP
server answers — and a dead-PID ghost file fools the check until it's pruned.

Need to extend the wait (you spawned the editor yourself, or `ready:false` and want
longer)? Poll through MCP — `shovel_status` or any cheap call, not the filesystem.
The proxy re-resolves its target on every health poll, so it auto-follows the editor
even when `bAutoSelectPort` moves it to a new port (9417→9418…); a file/port loop
can't. Raw-shell fallback only if no MCP client: read the port from a sentinel and
curl that — `curl -sf localhost:$(jq -r .port ~/.shovel/instances/*.json | head -1)/health`
(Windows PowerShell, registry under `%LOCALAPPDATA%\Shovel\instances`:
`curl.exe -sf "localhost:$((Get-Content $env:LOCALAPPDATA\Shovel\instances\*.json -Raw | ConvertFrom-Json | Select -First 1).port)/health"`)
— never a hardcoded 9417 and never a 9417..9432 scan, both of which can answer from
the wrong editor. Reading the file for the *port* is fine; what you must not do is
poll it for *readiness* (see above).

### API parity

C++ proxy (`Tools/MonolithProxy/`) and Python proxy
(`Scripts/shovel_proxy.py`) expose the **same** `crash.*` API — same
schemas, same descriptions, same refusal messages. The plugin inside
Unreal does NOT register `crash.*` actions; both tools always answer from
the proxy reading `live_crash.json` on disk, regardless of whether the
editor is alive.

### Configuration

Both proxies auto-discover what they need to relaunch the editor from the live
editor they route to — uproject from `~/.shovel/instances`, engine exe from
the running process — cached so they survive the crash. So
`crash.restart_editor` targets whatever editor is open; no `.mcp.json` env vars
needed. Both spawn the editor **detached** — if you ever relaunch by hand instead,
detach it too (`nohup … &` + `disown` / `open -a` / `Start-Process`), never from a
shell call that owns the process. See **unreal-build**.

Optional overrides (win when set):
- `SHOVEL_UE_EXE` — `UnrealEditor[.exe]` path
- `SHOVEL_UPROJECT` — `.uproject` path
- `SHOVEL_CRASH_DUMP_PATH` — live_crash.json location (default `<uproject-dir>/Saved/Monolith/Crashes/live_crash.json`)

restart refuses for missing identity only if no editor seen this session and no
override set; get_dump works whenever the dump path is known.

The project setting `Allow Restart On Crash` (Project Settings → Plugins →
Shovel → Action Gates, default **true**) is the kill switch — the
plugin writes its current value into `live_crash.json` and the proxy
refuses when it's false.

`End PIE On Editor Exit` (Project Settings → Plugins → Shovel → Stability,
default **true**) ends a live PIE session as the editor starts to exit. Leave it
on unless PIE teardown at exit interferes with something you are measuring.

### Multiple editors at once

Several editors can run in parallel — each auto-selects its own port
(`bAutoSelectPort`, default on) and publishes a sentinel under
`~/.shovel/instances/` (Windows: `%LOCALAPPDATA%\Shovel\instances\`).
Run one pinned proxy per editor:

- `SHOVEL_PROJECT` — route by project name, `.uproject` path, or stem.
- `SHOVEL_INSTANCE` — route to a specific editor PID.
- `SHOVEL_ANY_PROJECT=1` — allow driving an editor running a *different* project
  than the working directory. Off by default.
- `SHOVEL_URL` — set only to pin a fixed endpoint; **disables discovery**, instance
  selection and the project check. Exactly `http://localhost:9417/mcp` is a no-op
  (treated as unset).

With no explicit selector the proxy routes only to an editor running the
`.uproject` that owns its working directory (found by walking cwd upward), and
**refuses** otherwise — error names the session's project and lists what is live.
That is deliberate: a lone editor of another project used to be adopted silently,
and a pinned editor exiting used to migrate the proxy onto the survivor. If cwd
names no project, a sole live editor is still adopted; several live and no
selector is still ambiguous. Inspect live editors with `ls ~/.shovel/instances/`.

VRoid OAuth caveat: the loopback redirect URI carries the port the editor
**actually bound**, and the hub only accepts a pre-registered one — so with
`bAutoSelectPort` on, an editor on 9418+ gets rejected (and logs a warning saying
so). That is the safe failure: using the configured port instead would hand the
completed sign-in to whichever editor holds it, i.e. the wrong process. Set
`bAutoSelectPort=false`, use the registered-port instance, or register the
`9417-9432` range on the OAuth app.

### Auto-hint on failed calls

When any forwarded tool call fails with "Shovel MCP is not available"
and the result's `structuredContent.crash_hint.crash_detected` is true, call `crash.get_dump` immediately instead of retrying the original tool — a fresh crash has just been written. A dump older than 24 h is never announced this way, so a `crash_hint` always means something just happened.

## Action Reference — level lifecycle

| Action | Purpose |
|--------|---------|
| `open_level` | Load a `/Game/Maps/...` level. `level_path`, `save_current`. |
| `save_level` | Save the current persistent level. `map_path` (verify/load before save — closes "saved wrong world" footgun), `force`. Returns `{ saved, was_dirty, level_path, filename, fallback_used, world_loaded }`. Falls back `SaveCurrentLevel` → `SaveAsset`. Errors "use create_level first" if never saved. |
| `create_level` | New level at `/Game/` path. `level_path`, `template` (`empty` or `/Game/...` path), `save_current`. Refuses to overwrite. |
| `create_empty_map` | Blank UWorld at `path` (`/Game/...`), saved immediately, no dialog. **Does NOT switch the open world** by default — a following spawn edits the OLD level. Pass `open:true` (same guards as `load_level`, `dirty_policy` forwarded) to switch. Response always has `opened` + `current_world`; refused open still succeeds with `opened:false` + `open_error` (asset exists — don't retry create, call `load_level`). |
| `load_level` | Close current persistent level and load via `ULevelEditorSubsystem::LoadLevel`. `path` = `/Game/...` asset path; never prompts. **Fail-closed:** refuses if the current map is dirty (unsaved work would be discarded silently) — pass `dirty_policy:"discard"` to override; also refuses if a stale rooted copy of the target world is resident, instead of tripping the fatal "World Memory Leaks" assert. |
| `editor.restart` | Quit + relaunch, same project/command line. Force-saves all dirty maps + content first (no prompt, non-declinable) — no manual save needed. Returns `saved_packages`, `saved_package_count`, `saved_dirty_packages`; w/ PIE live it drains PIE first and reports `pending_save_packages` instead (flush happens after teardown, see log). |
| `get_module_status` | Module loader snapshot — which `Monolith*` modules are loaded/registered/failing. For "action namespace missing". |

**Project index kick (`shovel_reindex`):** read `status`, not just success. `reindex_started` = running; `reindex_not_started` = nothing started (already indexing, or index DB not open — check `shovel_status` + log); `function_not_found` = index module too old. Non-force resumes an interrupted full index (keeps committed batches after a crash); `force:true` wipes and starts over.

## Action Reference — automation tests (upstream v0.14.8)

| Action | Purpose |
|--------|---------|
| `list_automation_tests` | Enumerate UE automation-framework tests, optional `prefix` (e.g. `"MazeLegends.Bow"`). Returns `{ tests: [{ name, full_path, source_file, source_line }] }`. |
| `run_automation_tests` | Run by `prefix` **inside running editor** — no PIE, no separate process. Sync only (latent/async skipped). Returns `{ passed, failed, skipped, errors[] }`. `max_tests` cap default 200. Wired into `Tests/run_all.py` via `--ue-automation-prefix`. |

## Action Reference — PIE control

| Action | Purpose |
|--------|---------|
| `start_play` | Begin PIE (`GEditor->RequestPlaySession`). **Async** — poll `is_pie_active` until `active==true`. Idempotent: `already_active:true`. Always emits `blueprint_compile_errors[]` + `compile_error_policy`. `on_compile_errors`: `"suppress"` (default) bypasses UE's blocking "Blueprint Compilation Errors" modal and starts (mirrors dialog's "Play in Editor"); `"refuse"` errors with the list, PIE not started; other values → -32602. Suppress doesn't hide those BPs from later checks (`start_pie`, `run_pie_smoke`, `list_errored_blueprints`). |
| `start_pie` | **Sync** in-viewport PIE. `on_compile_errors`: `"refuse"` (default — safe for unattended runs) errors with `errored_blueprints[{name,path}]` and does not start; `"suppress"` starts with the modal silenced; other → -32602. Returns `{started, mode, compile_error_policy, errored_blueprint_count, errored_blueprints}`; already running → `started:false` + `reason`. |
| `stop_play` | End PIE (`GEditor->RequestEndPlayMap`). **Async** — poll `is_pie_active` until `active==false`. Idempotent: `was_active:false`. |
| `is_pie_active` | Returns `{ active, is_paused, is_simulating, world_name, world_type, owner }`. `owner:"smoke"` (+ `session_id`, `session_ready`) means a `run_pie_smoke` session owns this PIE and it ends when that session's duration elapses — drive it via the session's `input_events`/`probe_scripts`/`stages`, not from outside. `owner:"user"` = an ordinary PIE. Never errors. |
| `validate_map` | Read-only PIE **pre-flight**, no PIE start: `{ pie_ready, compile_clean, blueprint_errors[], nav_built, nav_tiles, nav_bounds_volumes, player_starts, game_mode, default_pawn, warnings[] }`. Run before spending a PIE session on an unfamiliar map — unbuilt nav or a missing PlayerStart still produces a full run and plausible-looking numbers that mean nothing. Optional `map` loads that level first (skipped if already open; `force_reload:true` forces). |
| `pause_pie` | Pause PIE. Errors if no PIE world. |
| `resume_pie` | Resume PIE. Cancels pending `step_pie` repause. |
| `step_pie` | Advance N frames (1-120, default 1), then re-pause. Re-entrant calls cancel previous step. Counts observer ticks at the real frame delta — it is not a fixed-`dt` frame step. |

**Pausing a PIE that a smoke session owns stalls that session.** `run_pie_smoke` runs on `UWorld::TimeSeconds`, which stops while paused — so `pause_pie`/`step_pie` (or a probe issuing `Pause`) freezes its timeline and its wall-clock watchdog ends it as `status:"error"` naming the stall. That is the honest outcome, not a bug: the alternative was the old behaviour where the session completed on schedule and reported plausible numbers about a frozen world. Check `is_pie_active` → `owner` first; to step-debug deliberately, raise the session's `max_wall_seconds`.

**`editor.run_console_command` + PIE:** with a PIE session active it routes through the PIE PlayerController, so gameplay `exec` UFUNCTIONs / cheats fire (`God`, `Fly`, custom exec funcs) — not just editor CVars/`stat`. `target` = `auto` (default, prefer PIE) | `editor` | `pie`. Result adds `world` + `via_player_controller`. Deny-list + output capture unchanged. Pair `showdebug abilitysystem`/`showdebug ai`/`stat *` with `search_logs` to read debug HUDs as text — see **unreal-verification**.

## Action Reference — PIE smoke & verification

A functional-test harness that verifies runtime behavior by **asserting on typed state**, not screenshots. Full grammar (`sample_spec` sources/roots, the `expect` operator set, live-world reads) + workflows live in the **unreal-verification** skill; the dispatch essentials:

| Action | Purpose |
|--------|---------|
| `run_pie_smoke` | **Async.** Start PIE, sample typed state each real tick, evaluate assertions, auto-complete. Params: `map?` (omit = current level), `duration`, `sample_spec[]` (UPROPERTY / anim / GAS / blackboard reads), `expect[]` (declarative pass/fail — the harness is the oracle), `sample_vars` (legacy anim), `log_patterns` (flat array = must_absent, or `{must_absent, must_present, observe_only, warn}`; `must_present` counts from PIE start so BeginPlay/OnPossess lines before the marker match — see `present_before_marker`; others count after the marker), `csv_profile`, `view_target_actor`, `probe_scripts`, `stages`, `actor_setup`. Returns `{session_id, started:true}` — poll `poll_pie_smoke`. |
| `poll_pie_smoke` | Report: `sample_resolution[]` (per-spec resolved/unresolved + reason), `var_summary`, `expectations[]` (each with the violating sample), `expectations_summary`, `expectations_failed[]`, and four sibling verdicts `log_ok`/`sample_ok`/`expectations_ok`/`ok`. |
| `stop_pie_smoke` | Force-end a running session. |
| `capture_pie_movement_clip` | Same sampler + a saved frame sequence; rolls up `capture_validity.captured_ok` (uniform/black frames flip it false). `include_ui:true` composites live PIE Slate/UMG + debug HUD into every frame (same offscreen `FWidgetRenderer` path as `capture_viewport include_hud`; sync, window needn't be frontmost, validity verdict still applies). Default scene-only never shows UMG. |

**Prefer this over screenshot verification for anything with a typed answer.** A typo'd `sample_spec` path latches `unresolved` with a concrete error and fails `sample_ok` — it never silently vanishes. Live-world reads without pixels: `mesh.get_actor_runtime_state`, `mesh.query_* world:"pie"`, `ui.get_live_widget_tree`, `gas.snapshot_gas_state`/`compare_gas_states`, `ai.runtime_get_bt_state`/`runtime_get_bb_value`. See **unreal-verification**.

## Action Reference — viewport camera steering

Six sync actions; each echoes post-call `{ camera_location, camera_rotation, fov, realtime, game_view }` for verification. Pairs with `capture_viewport`.

**Editor viewport only — these do NOT move the PIE camera.** They steer the level-editor `FLevelEditorViewportClient`; PIE renders from the player camera and ignores them (and `capture_viewport` in PIE reads the PIE viewport, so it won't show them either). **To move the PIE view (what the player sees), see "Move the PIE view" below.**

`capture_viewport` extras:
- `include_hud` (default `false`) — bare SceneColor; faster, no Slate wait, good for regression diffs. Set `true` in PIE/SIE to composite Slate UI (UMG via `AddToViewport`, debug HUD) into the PNG. Ignored for editor viewport. Response echoes `include_hud_requested`/`include_hud_actual`. `resolution` override + `include_hud=true` is incompatible — Slate path writes at native back-buffer size; surfaces a `warning` field.
- PIE resolution: resolves PIE via `GetPIEViewport()` → PIE `GameViewport` (catches separate-window PIE, esp. Windows). PIE active but no PIE viewport (Standalone separate process, or PIE window not owned by this editor) → captures the level-editor viewport, returns `viewport_type:"editor"` + a `warning`; that frame is NOT the game. Fix: PIE as 'Selected Viewport', or run MCP in the PIE-owning editor.

| Action | Purpose |
|--------|---------|
| `move_camera` | Set viewport camera `location[3]` and/or `rotation[3]` (pitch/yaw/roll). At least one. |
| `look_at` | Aim at world-space `target[3]`. Optional `distance` repositions to `target - forward*distance`. |
| `set_fov` | FOV degrees (5-170). No-op on ortho. |
| `set_view_mode` | `mode`: `lit`, `unlit`, `wireframe`, `detail_lighting`, `lighting_only`, `shader_complexity`, `lightmap_density`, `reflections`, `collision_pawn`, `collision_visibility`, `lod`, `quad_overdraw`. |
| `toggle_realtime` | `enabled` to set; omit to flip. |
| `toggle_game_view` | `enabled` to set; omit to flip. Hides editor sprites/icons. |

## Move the PIE view (what the player sees)

The 6 actions above are editor-only. The user's PIE view = the **player camera** — drive it via `run_console_command` (auto-routes through the PIE PlayerController) or actor edits, never `move_camera`.

- **Read pose:** `BugIt` → logs `BugItGo X Y Z P Y R` of the live player camera. Waypoint + before/after check.
- **Teleport+pan:** `BugItGo X Y Z Pitch Yaw Roll`. The camera rig clamps what sticks — **`BugIt` after to read the real result.** Verified in Koeln (fixed top-down rig): X/Y exact, but **Z snapped to ground (~95)** and **Pitch/Yaw forced to -75/0** (rotation args ignored).
  - FPS/third-person (camera follows control rotation) → full BugItGo control.
  - Fixed/strategy cam (MedievalGuild) → BugItGo = **pan only** (X/Y); rig owns Z + angle.

Verified pan on the hardened build — 4/4 captures `viewport_type:"pie"` (native 1920×1300; the pre-fix binary flip-flopped to `editor`/3466×1401):

| `BugItGo 300 725 95 -75 0 0` | `BugItGo 1900 1900 95 -75 0 0` |
|---|---|
| ![Koeln player cam at 300,725](img/koeln_pan_300_725.png) | ![Koeln player cam at 1900,1900](img/koeln_pan_1900_1900.png) |

- **Angle/zoom on a fixed cam** (BugItGo can't): zoom via `set_actor_uproperties` pawn `SpringArm.TargetArmLength` (component/prop names via `mesh.get_actor_component_properties`); or decouple — spawn `CameraActor` (`mesh.spawn_actor`), place with `mesh.move_actor`, point the player at it via `mesh.call_actor_function` PlayerController → `SetViewTargetWithBlend` (confirm fn+params with `editor.list_actor_functions`); restore by view-targeting the pawn.
- **Free-fly look:** `ToggleDebugCamera` (toggle again to exit). Steering needs live input — drive via the `pie` input actions; console alone can't fly it.

**Verify every move:** `capture_viewport` reflects player moves (PIE reads the player viewport) + a `BugIt` readback. **Confirm `viewport_type:"pie"`** — `"editor"` (+ a `warning` on hardened builds) means you captured the level-editor viewport, not the game. Below: same player pose `~300 725` as the left image above, but the pre-fix binary returned the editor viewport — a completely different frame:

![capture_viewport editor-fallback bug — wrong frame for the same PIE pose](img/koeln_capture_editor_fallback.png)

Only works against the editor that owns the PIE you're watching — a different editor/machine never matches.

## Action Reference — async build pipeline

Four return `{ async_job_id, poll_with: "shovel_get_async_job" }` — poll `shovel_get_async_job({ job_id })` until `status: completed`/`failed`.

> Client-resolved tasks: if a call comes back with no `job_id`/`async_job_id`, your MCP client
> negotiated `io.modelcontextprotocol/tasks` and already polled the task to completion — use the
> result as-is, there is nothing to poll.

| Action | Purpose |
|--------|---------|
| `package_project` | UAT `BuildCookRun -package -stage -archive`. `platform`, `configuration`, `output_dir`, `skip_cook_if_possible`. |
| `cook_content` | UAT `BuildCookRun -cook -skipbuild`. `platform`, `map_filter[]`. |
| `build_lighting` | `GEditor->BuildLighting`. `quality` (preview/medium/high/production), `apply_to` (whole_world/current_level). Serialized — errors if another build is in flight. |
| `rebuild_navigation` | `UNavigationSystemV1::Build`. `force_rebuild` cancels+restarts. Completion gated on `GetNumRemainingBuildTasks() == 0`. |
| `set_lightmap_settings` | (sync) Override `OverriddenLightMapRes` on every static mesh component of an actor. Power-of-two, 32-2048. |

`package_project`/`cook_content` need a live editor and can't be cancelled. To package/cook with the **editor closed**, or to cancel a run, use the proxy `build.package`/`build.cook` tools instead (poll `build.status`, kill `build.cancel`) — see `unreal-build`.

## Perf capture analysis — `profile.analyze`

Proxy-local tool (works editor-open or **closed**, never forwarded). Parses an FCsvProfiler capture (`<project>/Saved/Profiling/pie_*.csv`) → structured report:

- `profile.analyze({})` — analyzes the **newest** `pie_*.csv`. Or `csv_path:<abs>` for a specific one; `project`/`hitch_ms`/`top_n`/`worst_n` optional.
- Returns: `bound.verdict` (`gpu_bound`/`game_thread_bound`/`render_thread_bound`/`balanced`, with the means), `frame_time_ms` (mean/median/p95/p99/max + `avg_fps`), `hitches` (frames over `max(50, 2×median)` ms, worst N with `EVENTS`), `hot_stats` (top scoped stats).
- The CSV comes from an `editor.run_pie_smoke` session run with `csv_profile=true` (path is its `profiling.csv_path`) — see "PIE smoke & verification" above and the **unreal-verification** skill. Binary `.utrace` is not parsed — open in Insights.

## Workflows

### After modifying C++
```
editor_query({ action: "trigger_build", params: {} })
// Wait ~10s for Live Coding
editor_query({ action: "get_build_errors", params: {} })
```

### Investigate a crash
```
// Preferred (works while the editor is dead and the crash dialog is up):
crash.get_dump({})
// known_issue non-empty → report that one line and stop. Already diagnosed.
// Otherwise inspect crash_origin:
//   "game"            → safe to restart; explain + crash.restart_editor({})
//   anything else     → PAUSE. Report stack to user. No restart unless asked.

// Fallback (editor must be alive — post-mortem after dialog dismiss):
editor_query({ action: "get_crash_context", params: {} })
editor_query({ action: "search_logs", params: { pattern: "Fatal", limit: 20 } })
```

### Find specific log output
```
editor_query({ action: "search_logs", params: { pattern: "MyActor", category: "LogTemp", verbosity: "Warning" } })
```

### Step through gameplay frame-by-frame
```
editor_query({ action: "start_play" })                  // async — poll is_pie_active until true
editor_query({ action: "is_pie_active" })               // { active: true, is_paused: false, ... }
editor_query({ action: "pause_pie" })
editor_query({ action: "step_pie", params: { frames: 3 } })  // auto-repauses after 3 ticks
editor_query({ action: "resume_pie" })                  // cancels any pending step repause
editor_query({ action: "stop_play" })                   // async — poll is_pie_active until false
```

### Capture a specific angle programmatically
> Editor/SIE viewport only — during PIE `move_camera`/`look_at` are ignored (they steer the editor camera, not the player). Teleport the player instead: `run_console_command` `BugItGo X Y Z Pitch Yaw Roll`.
```
editor_query({ action: "move_camera", params: { location: [0, 0, 1500] } })
editor_query({ action: "look_at", params: { target: [0, 0, 0] } })
editor_query({ action: "set_view_mode", params: { mode: "wireframe" } })
editor_query({ action: "capture_viewport", params: { output_path: "Saved/Screenshots/top_wireframe.png", include_hud: false } })
```

### Run a package/cook/lighting build without blocking
```
// Kick off
const { async_job_id } = editor_query({ action: "package_project",
    params: { platform: "Mac", configuration: "Development" } })

// Poll until terminal
shovel_get_async_job({ job_id: async_job_id })
// -> { status: "running", progress: -1, message: "..." }
// -> { status: "completed", result: { output_dir, build_time_s, ... } }
// -> { status: "failed", error: "..." }
```

## Action Reference — reflection-driven asset & actor authoring

Close gaps that previously forced `python_query` fallback for custom-UCLASS authoring (waypoint DataAssets, AMGFireLight UPROPERTY writes, Interchange→custom-master MIC migrations).

| Action | Purpose |
|--------|---------|
| `create_data_asset` | Alias of `blueprint.create_data_asset` — create UObject asset + init UPROPERTYs in one call. `save_path`, `class_name`, `properties:{...}`, `save`, `strict`. Writer handles primitives, `FVector/FRotator/FTransform/FLinearColor` (object/array form), `FGameplayTag`, `FKey`, enum-by-name, asset paths, `TArray<>`. Strict rolls back on any write failure. |
| `set_asset_properties` | Update UPROPERTYs on existing asset. Refuses BP-generated classes (use `blueprint.*`). Returns `bulk_write` summary; `debug:true` adds per-field `_debug.write_verify`. |
| `set_actor_uproperties` | Reflection peer to `mesh.set_actor_properties` (fixed `mobility/physics/tags` schema). Writes any UPROPERTY on an actor including custom UCLASS UPROPERTYs (e.g. `AMGFireLight.FireColor`). Dotted `Component.Field` keys (e.g. `"PointLightComponent.Intensity"`). PIE-first lookup w/ editor fallback. Actor refs (single/array/soft) take label, object name or full path from the same world; ambiguous label = error. Each array/map write is all-or-nothing. `strict:false` still returns `failed_fields` + `warnings`. |
| `list_actor_functions` | Enumerate `UFunction`s on actor/component. Closes `mesh.call_actor_function` discoverability gap. Returns `[{ name, flags, params:[{name,type,is_out,is_ref,is_const}], return_type }]`. |
| `spawn_post_process_volume` | Spawn `APostProcessVolume` w/ auto-flipped `bOverride_*` flags. Pass `auto_exposure: { method:"Manual", bias:0.0 }` and writer flips `bOverride_AutoExposureMethod` + `bOverride_AutoExposureBias`. |
| `set_post_process_settings` | Same auto-override-flag autopilot for existing PPV actor. |
| `set_component_mobility` | Component-level mobility setter; hides "`SetMobility()` throws / `set_editor_property` is type-strict" dance. `_debug.api_path_used` reports path taken. |
| `capture_waypoints` | Render PNG screenshots from waypoint transforms (or `UDataAsset.waypoints` array + optional `waypoint_names: [Text]`). Spawns transient `SceneCapture2D` + `RenderTarget`. |

### Property-writer JSON encoding cheat sheet

| Property type | Accepted JSON |
|---------------|---------------|
| Bool / numeric / string / FName / FText | direct primitive |
| FVector | `[x,y,z]` array, `{x,y,z}` object, or text-form `"(X=1,Y=2,Z=3)"` |
| FRotator | `[pitch,yaw,roll]`, `{pitch,yaw,roll}`, or text-form |
| FTransform | `{translation:[...],rotation:[...],scale:[...]}` (or `location` instead of `translation`) |
| FLinearColor | `[r,g,b,a?]`, `{r,g,b,a?}`, or text-form |
| Enum | name string (e.g. `"PLAYER0"`, `"Movable"`) — case-insensitive lookup |
| UObject / soft-object | asset path string `/Game/...` (or `null` to clear) |
| FGameplayTag | tag string `"Foo.Bar"` (or `null`) |
| FKey | key name string `"Gamepad_FaceButton_Bottom"` |
| TArray | JSON array; inner type uses the same rules |

### Workflow — author a waypoint DataAsset + spawn an FX actor + save

```
// 1. Create the DataAsset and initialize all fields in one call.
editor_query({ action: "create_data_asset", params: {
    save_path: "/Game/Camera/DA_Wohnsitz_Arbeitszimmer_Waypoints",
    class_name: "MGInteriorWaypointAsset",
    properties: {
        waypoints: [
            { translation: [0,0,180], rotation: [0,0,0] },
            { translation: [400,0,180], rotation: [0,180,0] }
        ],
        waypoint_names: ["Entry", "Kamin"]
    },
    save: true, strict: true
}})

// 2. Spawn AMGFireLight and write its UPROPERTYs in one call.
mesh_query({ action: "spawn_actor", params: {
    class_or_mesh: "MGFireLight",
    location: [200, 0, 80],
    properties: {
        FireColor: "(R=1,G=0.32,B=0.013,A=1)",   // text-form
        BaseIntensity: 350.0,
        FlickerAmplitude: 90.0,
        AttenuationRadius: 300.0,
        FlameSystem: null, SparkSystem: null
    }
}})

// 3. Save the level — pass map_path so we don't accidentally save a different world.
editor_query({ action: "save_level", params: {
    map_path: "/Game/Maps/Interiors/Wohnsitz_Arbeitszimmer", force: true
}})
```

### Workflow — render waypoint screenshots from a DataAsset

```
editor_query({ action: "capture_waypoints", params: {
    map_path: "/Game/Maps/Interiors/Wohnsitz_Arbeitszimmer",
    asset_path: "/Game/Camera/DA_Wohnsitz_Arbeitszimmer_Waypoints",
    output_dir: "Docs/Screens/Wohnsitz_Arbeitszimmer_Fresh",
    filename_prefix: "wohnsitz_arbeitszimmer",
    resolution: [1280, 720],
    fov: 90
}})
```

## Action-scoped log diagnostics (`warnings[]` / `errors[]`)

Some handlers return UE-side warnings/errors **inline**, captured during action execution from the global `FMonolithLogCapture` ring buffer:

- `mesh.import_mesh`, `mesh.import_meshes_batch` — Interchange/static-mesh/texture/material. Missing textures, MikkTSpace degenerate-tangent, `bReplaceExisting=false` skips.
- `python.execute_script` — asset-tools/object-tools/python. "Asset in use" referencer warnings, create/delete failures, `LogPython`.

Shape (always present, empty `[]` when clean):

```jsonc
{
  "warnings": [{ "category": "LogInterchangeEngine", "verbosity": "Warning",
                 "message": "...", "asset_hint": "ub_KAMIN.obj", "timestamp_ms": 12.3 }],
  "errors":   [{ "category": "...", "verbosity": "Error", "message": "...", "asset_hint": "..." }]
}
```

**Real success = `total_imported > 0` AND `errors.length === 0`** (not just the first).

Mechanism: `Monolith::Diagnostics::FActionLogScope` + `AttachLogDiagnostics(Result, ...)` in `MonolithEditorDiagnostics.h`. Other handlers (material reparenting, texture import, `save_level`) adopt the same pattern. When response lacks top-level `warnings[]`/`errors[]`, fall back to `editor_query("get_recent_logs", { count: N })`.

### Modal dialogs across all MCP actions (`dialogs[]`)

UE editor ops routinely fire `FMessageDialog::Open` ("Overwrite Existing Object", "X is in use", "Save changes?", "Terminate PIE? Continue?"). Without intervention these block waiting for a human click; an MCP call would hang.

**Every MCP action** runs with `GIsRunningUnattendedScript = true` (via `Monolith::Diagnostics::FScopedUnattendedScript`). `FMessageDialog::Open` **skips the UI** and returns caller-provided default or per-type default. Title + body text captured into top-level `dialogs[]` on **every action's** response — empty `[]` when none fired.

```jsonc
// editor.open_level while PIE active:
{
  "ok": true,
  "level_path": "/Game/Maps/Interiors/Wohnsitz_Arbeitszimmer",
  "dialogs": [
    { "title": "Message",
      "message": "This action will terminate your Play In Editor session.  Continue?",
      "default_response": "yes",          // caller-provided default
      "would_have_blocked": true,
      "timestamp_ms": 4.1 }
  ]
}

// python.execute_script triggering Overwrite dialog:
{
  "output": "...",
  "dialogs": [
    { "title": "Overwrite Existing Object",
      "message": "An object already exists with this name. ...",
      "default_response": "no",           // YesNo default = No
      "would_have_blocked": true,
      "timestamp_ms": 4.1 }
  ]
}
```

**Default-response table** (per `Runtime/Core/Private/Misc/MessageDialog.cpp:101-126`):

| Dialog type | Default in unattended mode |
|---|---|
| `Ok` | `Ok` |
| `YesNo` | **`No`** (PIE-terminate uses `Yes` via explicit default) |
| `OkCancel` | `Cancel` |
| `YesNoCancel` | `Cancel` |
| `CancelRetryContinue` | `Cancel` |
| `YesNoYesAllNoAll` | `No` |
| `YesNoYesAllNoAllCancel` | `Yes` |

**Implication.** Flows assuming "Yes"/"Overwrite" silently get `No` for plain `YesNo` without explicit defaults — `create_asset` returns `None`, `delete_asset` returns `False`. Inspect `result.dialogs[]` to confirm UE's choice; pre-clear (e.g. `does_asset_exist` + `delete_asset(force=True)`) for overwrite semantics.

`dialogs[]` always emitted; universal across MCP surface, no per-action opt-in.

### `editor.start_play` — `blueprint_compile_errors[]`

`RequestPlaySession` is **async**; the "Blueprint Compilation Errors — Play in Editor?" modal fires on a later tick after `FScopedUnattendedScript` is gone, so universal `dialogs[]` capture can't see it. Instead, `start_play` pre-flights UE's gathering logic (`PlayLevel.cpp:ResolveDirtyBlueprints`) and surfaces a dedicated field:

```jsonc
// editor.start_play with one or more BPs in BS_Error:
{
  "ok": true,
  "requested": true,
  "already_active": false,
  "blueprint_compile_errors": [
    { "name": "BP_MedievalCitizen_01",
      "asset_path": "/Game/Characters/BP_MedievalCitizen_01",
      "errors": [
        { "message": "Pin Target must have a connection",
          "node_id": "K2Node_CallFunction_42",
          "graph_name": "EventGraph" }
      ] }
  ],
  "dialogs": [],
  "hint": "PIE starts asynchronously. Poll editor.is_pie_active until active==true."
}
```

**Mirrors clicking the modal's "Play in Editor"**: PIE starts, `bDisplayCompilePIEWarning` cleared per errored BP (dialog suppressed this session). Per-BP `errors[]` reads `UEdGraphNode::ErrorMsg` cached on graph nodes (no recompile) — empty when cache empty; call `blueprint.compile_blueprint` for fresh `FCompilerResultsLog`.

Always emitted (empty `[]` when none). `already_active` short-circuit also emits `[]`.

## Common Error Patterns

- **LNK2019/LNK2001:** Missing module in `.Build.cs`. `DeveloperSettings` is separate from `Engine`.
- **Include errors:** `source_query("get_include_path", symbol="AActor")` — returns the header to include. Works offline too.
- **Live Coding limits:** Header changes (members, layout) need UBT — run it via the `build.run` MCP tool (not `Build.sh` directly; it takes the shared compile lock), then `editor.restart`. Only `.cpp` body changes work via `trigger_build`.
- **Package errors:** `CreatePackage` with same path returns existing in-memory package.
- **Editor won't start after an OS/Xcode update.** Log shows `Message dialog closed … text: Xcode Metal Compiler error: … missing Metal Toolchain`, then `RequestExit(1)`. Cause: MetalRHI checks `xcode-select -p`, `xcodebuild -license check` and `xcrun -sdk macosx metal -v` at PreRHIInit, before plugins load. The proxy checks the same things:
  - While the editor is down, every tool error carries `toolchain_diagnosis` (`last_launch_dialogs[]` from the editor log, plus `preflight.issues[]`).
  - Safe fixes start on their own: `xcodebuild -downloadComponent MetalToolchain`, and `xcode-select --install`, whose dialog the user clicks.
  - sudo fixes are returned as commands for the user: `sudo xcodebuild -license accept`, `sudo xcode-select -s …`, `sudo xcodebuild -runFirstLaunch`.
  - Windows equivalent: a missing VC++ runtime (`vc_redist_missing`). The proxy starts `Engine/Extras/Redist/en-us/UEPrereqSetup_x64.exe`, which shows a UAC prompt.
- **"Platform Mac is not a valid platform" (UBT).** Xcode is newer than the engine's `Engine/Config/Apple/Apple_SDK.json` MaxVersion (UE 5.7: 26.9.0, UE 5.8: 27.9.0). This affects builds only; the editor still runs. `build.run` reports `xcode_version_unsupported` (warning) and still builds: with `DEVELOPER_DIR` if an in-range `Xcode*.app` exists, else with env `MacManualSDKSetup='{"Sdk":"<cap>"}'` (UBT takes it as the installed version; unsupported compiler, so new clang errors possible). Refused only for Xcode below Min or `SHOVEL_XCODE_SDK_OVERRIDE=0`. Don't edit the engine's JSON.

## Tips

- Log buffer: 10,000 entries, 5 build histories
- `search_logs` with category filters reduces noise
- `get_build_summary` shows trends — useful for regressions
- Combine with `source_query` for engine internals
