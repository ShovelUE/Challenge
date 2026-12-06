---
name: unreal-build
description: Use when building, compiling, or fixing build errors in Unreal Engine projects. Determines whether to use Live Coding or UBT based on what changed.
---

# Unreal Build — Smart Build Decision Guide

> **Platform:** Live Coding is Windows-only. On macOS/Linux skip `trigger_build` and use the `build.run` MCP tool for C++ changes (runs UBT; works with the editor open or closed). `python_query.execute_script` for non-C++ iteration.

## Step 1: Check What Changed

Analyze the files you modified. Classify each change:

| Change Type | Build Method |
|---|---|
| `.cpp` body changes only | Live Coding |
| `.h` modified (members, layout, macros) | UBT (editor must close) |
| `.h` added | UBT (editor must close) |
| `.cpp` added | UBT (editor must close) |
| `.cpp` deleted | UBT (editor must close) |
| `.Build.cs` changed | UBT (editor must close) |
| `.uplugin` changed | UBT (editor must close) |

**Rule: If ANY file requires UBT, the whole build requires UBT.**

## Step 2: Check Editor Status

Try calling Shovel MCP: `editor_query({action: 'get_build_status'})` or `shovel_status()`.

- **MCP responds** → Editor is running
- **MCP fails/timeout** → Editor is closed

## Step 3: Execute Build

### Live Coding Path (editor open + .cpp-only changes)

1. Call `editor_query({ action: "trigger_build" })` via MCP
2. Wait ~10 seconds for compilation
3. Call `editor_query({ action: "get_compile_output" })` to check result
4. If errors: call `editor_query({ action: "get_build_errors", params: { compile_only: true } })`

`get_build_errors` also returns `fix_hints[]` (`{error_index, pattern, hint}`) plus a
`fix_hint` string on each matched entry in `errors[]` — purely additive, every other
field is unchanged. Patterns: `LNK2019_Z_Construct` (names the module to add to
Build.cs, resolved from the source index), `LNK2019_DeveloperSettings`,
`C4996_deprecation` (attaches the indexed deprecation message), `generated_h_not_last`.
Read the hint before guessing at a Build.cs edit. Empty `fix_hints[]` just means no
pattern matched — not that the errors are unfixable.

### UBT Path (header / new-file / Build.cs changes, or editor closed)

Use the **`build.run` MCP tool** — it runs UBT for you, works editor-open or closed on Win/Mac/Linux, and takes the shared compile lock so it can't collide with another agent's build or Live Coding. Do NOT call `Build.sh`/`Build.bat`/`UnrealBuildTool` directly — that bypasses the lock (the binary-corruption failure mode).

1. `build.run({})` → returns a `task_id` (defaults: `<Project>Editor`, host platform, Development). Optional: `clean:true`, `extra_args:[…]`, `target`/`platform`/`configuration`, `project`.
2. Poll `build.status({task_id})` until `status` is `succeeded`/`failed`. On `failed` it adds `summary` (one-line headline), `errors[]` (extracted compile/link error lines), `error_count` — read those first; `log_tail` (raw tail) is the fallback.
   - `status:"finished"` = process gone, exit code never recorded. Outcome **unknown**, not success: read `log_tail` before trusting the binaries.
3. Load the new binaries: `editor.restart` (or open the editor if it was closed).

> Client-resolved tasks: if a call comes back with no `job_id`/`async_job_id`, your MCP client
> negotiated `io.modelcontextprotocol/tasks` and already polled the task to completion — use the
> result as-is, there is nothing to poll.

- **Windows:** a full rebuild of the *editor target* fails while the editor runs (it locks the DLLs) — `build.run` returns a `warning`; close the editor first, or use Live Coding for `.cpp`-only changes.
- **macOS/Linux:** `build.run` can run with the editor open (relink), then `editor.restart`.
- Blocked with "A compile is already in progress … retry in N sec" → another build/Live-Coding holds the lock; wait and retry.

### Toolchain preflight (`status: "toolchain_blocked"`)

`build.run`/`package`/`cook` check the host toolchain first. They refuse with `status:"toolchain_blocked"` and put the report in `toolchain`: `{ok, platform, phase, issues[], fix_jobs[], env?}`. Each issue is `{id, severity: blocking|warning, message, evidence, fix:{mode, command, status?, job_log?, user_action?}}`.
- `fix.mode:"auto"`: the proxy already started the fix. Tell the user, then retry once it's done. `job_log` is a file you can tail. `user_action` means a dialog is waiting for one click from the user.
- `fix.mode:"user"`: needs sudo or admin. Show the user `fix.command` verbatim. Never run sudo yourself.
- `skip_toolchain_check:true` bypasses the check. Use it only if the user says the check is wrong.

| id | cause | fix |
|---|---|---|
| `xcode_version_unsupported` | Xcode outside engine `Engine/Config/Apple/Apple_SDK.json` Min..Max (e.g. Xcode 27.0 on UE 5.7, cap 26.9.0) → UBT "Platform Mac is not a valid platform" | auto (warning, build runs): in-range `/Applications/Xcode*.app` exists → `DEVELOPER_DIR` for that build. Else Xcode newer than cap → env `MacManualSDKSetup='{"Sdk":"<cap>"}'` for that build (UBT trusts it as installed SDK version, `EpicGames.Build/UEBuildPlatformSDK.cs` Init) — unsupported clang, may add new warnings/errors; user-exported value kept; `SHOVEL_XCODE_SDK_OVERRIDE=0` → refuse instead. Xcode below Min → user: install in-range Xcode. Editor still launches. Don't edit engine files |
| `xcode_build_stdin` | Xcode ≥ 27 used for a build → UE game builds die at "Failed to finalize the .app with Xcode" (UBT starts xcodebuild with stdin closed → `/bin/sh: Bad file descriptor` in the .xcactivitylog) | auto (warning, build runs): `DEVELOPER_DIR` = `~/.shovel/xcode-shim/Xcode-<ver>.app`, a symlink copy whose `xcodebuild` reads stdin from /dev/null. Off: `SHOVEL_XCODE_STDIN_SHIM=0` |
| `xcode_license` | `xcodebuild -license check` fails | user: `sudo xcodebuild -license accept` |
| `xcode_first_launch` | new Xcode not initialised | user: `sudo xcodebuild -runFirstLaunch` |
| `xcode_not_selected` | `xcode-select -p` = CommandLineTools / missing | user: `sudo xcode-select -s /Applications/Xcode.app/Contents/Developer` |
| `metal_toolchain_missing` | `xcrun -sdk macosx metal -v` fails (dropped by an Xcode/OS update); blocks package/cook + editor launch | auto job: `xcodebuild -downloadComponent MetalToolchain` (~1 GB, minutes) |
| `clt_missing` | Command Line Tools missing / older than Xcode | auto: `xcode-select --install` dialog → user clicks Install |
| `msvc_missing` / `windows_sdk_missing` | no VS with `VC.Tools.x86.x64` / no Windows SDK in engine range | auto: VS Installer `modify --add …` started → UAC prompt. No VS at all → user installs VS 2022 |

A failed `build.status` whose log shows a toolchain cause (`Unable to find valid SDK(s)`, `is not a valid platform to build`, `missing Metal Toolchain`, `No valid Visual C++ toolchain`, `Failed to finalize the .app with Xcode`) gets `toolchain_diagnosis: {log_findings[], preflight, summary}`, and `summary` starts with `TOOLCHAIN:`. The problem is the machine, not the code, so don't edit any code.

Build ran under the `MacManualSDKSetup` override and failed → `toolchain_diagnosis.notes[]` says so, `summary` unchanged. Errors may come from the newer clang (new warnings-as-errors, deprecations) in engine/plugin headers rather than project code — tell the user; permanent fix = in-range Xcode or newer engine.

### Packaging / cooking — `build.package` / `build.cook` (proxy UAT)

Drive UAT `BuildCookRun` from the proxy — works editor-open or **closed**, and is cancellable. Prefer over `editor.package_project`/`cook_content` (those need a live editor, can't be killed). Same async shape as `build.run`: returns `task_id`, poll `build.status`, kill `build.cancel`.

- `build.package({})` → `-build -cook -stage -package -archive` + `-pak`/`-iostore`/`-compressed` from `[/Script/UnrealEd.ProjectPackagingSettings]` `UsePakFile`/`bUseIoStore`/`bCompressed` (engine BaseGame.ini ← project DefaultGame.ini, like editor Package; echoed as `packaging{pak,iostore,compressed}`; flags already in `extra_args` not doubled). UE 5.8 without them stages Zen only → no .pak/.utoc. Defaults: host platform, `Development`, archive to `<Project>/Saved/Packaged` (UAT appends `/<Platform>`). An `output_dir` inside the stage dir `Saved/StagedBuilds` is refused (UAT would copy staged files onto themselves and its retry deletes the exe). Editor open on the project → `-skipbuildeditor` added (Live Coding refuses the editor target; echoed `skip_build_editor`). Pak off in settings → `warnings[]` (Zen/loose layout, not self-contained; UE 5.8 Zen archive embeds zenserver creds). Opt: `platform` (Win64/Mac/Linux/Android/IOS — cross-target needs that SDK), `configuration`, `output_dir`, `skip_cook_if_possible` (`-iterate`), `extra_args[]`, `project`. Holds the compile lock (it builds). Tens of minutes.
- `build.cook({})` → `-cook -skipbuild`. Opt: `map_filter[]` (`/Game/…` maps), `platform`, `extra_args[]`, `project`. No compile lock — don't run during a build.
- Editor open is fine (package builds the game target, cook runs a separate commandlet) but may contend for the DDC.
- After a package succeeds, `build.status` carries `output_dir` → `pak.inspect({path: output_dir})` audits what shipped (dev/test content, stale MapsToCook, cultures, compression). See skill **unreal-pak-inspect**.

### Editor-closed surface — `SHOVEL_OFFLINE_PRESET`

Set `SHOVEL_OFFLINE_PRESET=1` in the proxy env to narrow `tools/list` to only the editor-down-capable tools: the 6 offline `*_query` (source/project/cppreflect/network/decision/risk), `build.*`, `crash.*`, `profile.analyze`, `pak.inspect`. List-only filter (routing unchanged); host sees just what works editor-closed.

## Decision Matrix (Quick Reference)

| Editor | Changes | Action |
|--------|---------|--------|
| Open | .cpp only | Win: `editor_query("trigger_build")` (Live Coding) · Mac/Linux: `build.run` |
| Open | .h / new files / Build.cs | `build.run` (Win: close editor first) |
| Open | .uplugin | `build.run` (Win: close editor first) |
| Closed | Any | `build.run` → `build.launch_editor` |

## Live Coding Gotchas

- **Header changes** (new members, class layout, UCLASS/USTRUCT) → requires editor restart + full UBT build
- **New .cpp files** are NOT picked up by Live Coding — UBT required
- **Deleted files** are NOT handled by Live Coding — UBT required
- After triggering Live Coding, **wait ~10s** before checking compile result
- `"Unable to build while Live Coding is active"` → use `editor_query("trigger_build")` instead of UBT, or close editor first
- When in doubt, close editor and use UBT — it always works

## UBT Gotchas

- **After `build.run`/UBT, editor MUST restart** to load new binaries. Running editor holds previous `.dylib`/`.dll` in memory; UBT updates disk only. Skipping → MCP hits stale code (new `UFUNCTION`s invisible to `list_actor_functions`, new `UPROPERTY`s missing from reflection writes).
  - Use `editor.restart` — relaunches w/ same project + command line. Force-saves every dirty map + content package first (no prompt, non-declinable), so don't hand-save before it; response reports `saved_packages` / `saved_package_count`.
  - Windows: prefer `editor.live_compile` for Live-Coding-eligible changes (faster than restart).
  - macOS/Linux: no Live Coding — `editor.restart` is the standard post-UBT step.
- **Editor closed (cold start, e.g. after `build.run` succeeded) → `build.launch_editor`.** Proxy-local, works editor-down. Execs the editor binary detached (Mac: `…/UnrealEditor.app/Contents/MacOS/UnrealEditor`, never `open -a` — hangs from a Bash tool). Params: `project` (default SHOVEL_UPROJECT / last seen), `engine_root` (default SHOVEL_UE_ROOT, else .uproject `EngineAssociation` via LauncherInstalled.dat / Install.ini / registry / default `UE_<ver>` dir), `wait` (default true, ≤180s until MCP answers), `extra_args[]`, `force`. Returns `{launched, pid, exe, project, engine_root, engine_source, ready, exited?, refused?, reason?, toolchain_diagnosis?}`. Refuses: editor already open on project (→ `editor.restart`), build running/last build FAILED, broken toolchain — `force:true` skips build+toolchain gates (user-approved only).
- **Never launch the editor from a shell/tool call that owns the process.** A foreground or backgrounded child dies with its parent — when the turn ends or the wrapper is killed, UE goes with it, possibly mid-save/mid-cook. Prefer `build.launch_editor` / `editor.restart` / `crash.restart_editor`: the proxy spawns detached (`start_new_session=True` on posix, `DETACHED_PROCESS|CREATE_NEW_PROCESS_GROUP` on Windows). By hand (humans):
  - macOS/Linux: `nohup <UnrealEditor> <uproject> >/dev/null 2>&1 &` then `disown`.
  - Windows: `Start-Process`.
  - Then poll `shovel_status` for readiness (below) — never `wait` on the pid.
- Poll for readiness after `editor.restart` **through the MCP server** (the stdio
  `shovel_proxy`) — never curl a hardcoded port, since ports are per-editor and
  dynamic (see `unreal-debugging`):
  - Call the `shovel_status` MCP tool.
  - While the result is `isError` (proxy reply: "Shovel MCP is not available …") or
    `server_running != true`, wait ~3s and call it again.
  - Stop once `server_running == true` (give up after ~90s / ~30 attempts).

  The proxy forwards `shovel_status` to the editor and, while it's down, returns a
  normal tool result with `isError:true` (each call self-bounds at 30s), so the loop is
  safe and never hangs — just keep retrying until it reports ready.
- macOS/Linux: use `build.run` (runs UBT; editor-open OK) then `editor.restart`. No Live Coding. Don't call `Build.sh` directly — it skips the compile lock.
- `.uproject` module list changes (new/renamed module, `.Build.cs` deps) require UBT + restart even w/o `.cpp` change.
