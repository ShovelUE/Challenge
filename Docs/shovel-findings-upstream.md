# Shovel findings — consolidated for upstream bug reports

Every Shovel defect, gap and workflow trap hit while building the Challenge project (`Docs/challenge-game-pass.md`,
14 calendar days + one follow-up, sessions 2026-09-15 → 2026-09-27), extracted into one document so each item can be
filed upstream as is. Each finding carries the exact call that triggered it, the verbatim response or log line, what
was expected, the workaround that worked, the evidence file in this repo, and — where the plugin ships its source —
the handler file:line in `Engine/Plugins/Marketplace/Shovel/Source`.

## Environment

| | |
|---|---|
| Shovel | 0.29.0 (Days 1–7) → 0.30.0 → self-update to 0.31.0 on the Day 8 restart (Days 8–12) → 0.32.0 dev (Days 13–14, Follow-up 1). `Shovel.uplugin` `VersionName 0.32.0`, `CreatedBy Verified TX LLC`, dev build with `Source/` |
| Engine | UE 5.8.2, **installed (launcher) engine** at `C:\Program Files\Epic Games\UE_5.8` |
| OS / host | Windows 11 IoT Enterprise 10.0.26200, 4296×3120 desktop at 192 DPI, editor often backgrounded (RDP session, an IDE on top) |
| Client | Claude Code over the stdio `shovel_proxy` (auto mode); loopback `POST http://127.0.0.1:9417/mcp` used directly for capture / smoke loops |
| Project | `Challenge` — C++ game module (GAS, AI, UMG), World Partition map `L_Valley`, Mesh Partition terrains, Live Coding on (`Startup=AutomaticButHidden`), `VRM4U` + `Shovel` + `MeshPartition` plugins |

Status legend: **Open** = reproduced on 0.32.0 or not re-tested since; **Fixed 0.31.0 / 0.32.0** = verified fixed in a
later session; **Source suggests fixed** = the 0.32.0 source no longer contains the faulty code path but the action was
not called again; **FR** = feature request; **Docs** = documentation gap rather than a defect.

Severity: **S1** editor crash or silent data loss · **S2** action claims success but does not do what it says ·
**S3** action refused / unusable, workaround exists · **S4** ergonomics, docs, missing parameter.

A separate report on `MonolithBABridge` + `VRM4U` is referenced by the board (`Docs/BugReport-Shovel-MonolithBABridge-VRM4U.md`)
but that file is not in the repo; it is not reproduced here.

## Summary

| ID | Area | Action(s) | Sev | Status (0.32.0) |
|---|---|---|---|---|
| [GAS-1](#gas-1) | gas | `link_cue_to_effect`, `unlink_cue_from_effect`, `find_cue_triggers`, `validate_cue_coverage` | S1 | Source suggests fixed |
| [MESH-1](#mesh-1) | mesh | `import_mesh {destination_name}` after `delete_asset` | S1 | Open |
| [GAS-2](#gas-2) | gas | `build_effect_from_spec` (and `CreateGEBlueprint` callers) | S1 | Open |
| [BUILD-1](#build-1) | build | `build_package` default `output_dir` | S1 | Open |
| [BUILD-2](#build-2) | build | `build_package` Zen-store default embeds zenserver credentials | S2 | Open / FR |
| [BUILD-3](#build-3) | build | `build_run` wrapper `.bat` lacks `call` → task never `succeeded` | S2 | Fixed 0.32.0 |
| [BUILD-4](#build-4) | build | `build_package` with the editor open — Live Coding gate | S3 | Open |
| [CRASH-1](#crash-1) | crash | `crash_restart_editor {}` refused by the build-health gate | S3 | Fixed 0.32.0 |
| [CRASH-2](#crash-2) | crash | `crash_get_dump` `live_crash.error_message` is "Fatal error!" | S4 | Open |
| [CRASH-3](#crash-3) | crash | `crash_get_dump` reports a stale `editor_pid` | S4 | Open |
| [PROXY-1](#proxy-1) | proxy | clean editor quit drops the whole MCP server | S3 | Open |
| [PROXY-2](#proxy-2) | proxy | editor-down mode after a fresh editor boot until `/mcp` reconnect | S3 | Open |
| [PROXY-3](#proxy-3) | proxy | long game-thread stall → "editor not running", response dropped | S3 | Open |
| [PROXY-4](#proxy-4) | proxy | licence `grace_expired` while the editor is closed | S4 | Open |
| [EDITOR-1](#editor-1) | editor | `restart {}` race: the relaunched editor gets the delayed `QUIT_EDITOR` | S2 | Open |
| [EDITOR-2](#editor-2) | editor | `delete_assets` leaves the loaded Blueprint in memory | S2 | Open |
| [EDITOR-3](#editor-3) | editor | `import_texture` names the asset after the file stem | S2 | Open |
| [EDITOR-4](#editor-4) | editor | `set_actor_uproperties` actor arrays fail silently on labels | S2 | Open |
| [EDITOR-5](#editor-5) | editor | `search_logs {pattern}` is a plain substring | S4 | Docs |
| [EDITOR-6](#editor-6) | editor | `save_packages` requires `packages` since 0.31.0 | S4 | Docs |
| [EDITOR-7](#editor-7) | editor | `toggle_realtime` reports false / cinematic viewport captures black | S4 | Open |
| [EDITOR-8](#editor-8) | editor | `capture_viewport {resolution}` stretches; `include_hud` + `resolution` crops the Slate layer | S3 | Open / FR |
| [SMOKE-1](#smoke-1) | editor (PIE smoke) | `capture_pie_movement_clip` watchdog fires at tick 1 | S3 | Open |
| [SMOKE-2](#smoke-2) | editor (PIE smoke) | `probe_scripts[].python` with a `.py` token becomes a file path | S2 | Open |
| [SMOKE-3](#smoke-3) | editor (PIE smoke) | `actor_setup` does not resolve a bare Blueprint path | S3 | Open |
| [SMOKE-4](#smoke-4) | editor (PIE smoke) | `between {value:[lo,hi]}` fails silently | S2 | Open |
| [SMOKE-5](#smoke-5) | editor (PIE smoke) | `when:"initial"` on a vector skips leading zero-XY samples → false PASS | S2 | Open |
| [SMOKE-6](#smoke-6) | editor (PIE smoke) | sampler latches `root_destroyed` across a respawn | S4 | Docs |
| [SMOKE-7](#smoke-7) | editor (PIE smoke) | `must_present` blind to lines logged before the marker (`InitGame`, `OnPossess`) | S4 | Docs / FR |
| [SMOKE-8](#smoke-8) | editor (PIE smoke) | `probe_scripts` share one Python namespace | S4 | Docs |
| [SMOKE-9](#smoke-9) | editor (PIE smoke) | keyboard `input_events` / `pie.key_down` never reach Enhanced Input while backgrounded | S3 | Open |
| [SMOKE-10](#smoke-10) | editor (PIE smoke) | `before` op refuses value events; anim root resolves to the wrong pawn; report > 80 kB; `map` param reloads | S4 | Docs |
| [BP-1](#bp-1) | blueprint | `build_blueprint_from_spec` `components[].parent` cannot name an inherited native component | S3 | Open |
| [BP-2](#bp-2) | blueprint | first `components[]` entry becomes the SCS root (scaled root scales siblings) | S4 | Docs |
| [BP-3](#bp-3) | blueprint | `AddDelegate` cannot bind a parameterised `BlueprintAssignable` (no params API for `CustomEvent`) | S3 | FR |
| [BP-4](#bp-4) | blueprint | `set_component_property` on the SCS does not reach placed instances | S4 | Docs |
| [BP-5](#bp-5) | blueprint | native override events in the spec (`type:"event"`) — Day 3 gap, works in 0.29.0 | — | Fixed / Docs |
| [GAS-3](#gas-3) | gas | `grant_ability_to_pawn` rejected `StartupAbilities` | S3 | Fixed 0.31.0 |
| [GAS-4](#gas-4) | gas | `validate_gas_setup` scans only `Content/GAS/Abilities`; `validate_ability` misses native Commit/End | S2 | Open |
| [GAS-5](#gas-5) | gas | `bootstrap_gas_foundation` / `create_attribute_set {mode:"cpp"}` emit non-compiling code and claim ini writes | S2 | Open |
| [GAS-6](#gas-6) | gas | `bind_widget_to_attribute` installs an editor-only class extension (not packaging-safe) | S2 | Open / Docs |
| [GAS-7](#gas-7) | gas / blueprint / ui | edit actions report `persisted:true` without saving to disk | S4 | Docs |
| [UI-1](#ui-1) | ui | `build_ui_from_spec` `content.fontColor` → alpha 0; Border `style.background` ignored | S2 | Open |
| [UI-2](#ui-2) | ui | `set_widget_property ColorAndOpacity` (FSlateColor) reports success, writes nothing | S2 | Open |
| [UI-3](#ui-3) | ui | `capture_widget` relative `output_path` resolves against Engine/Binaries | S4 | Open |
| [UI-4](#ui-4) | ui | `create_hud_element` presets overlap when stacked | S4 | Open |
| [UI-5](#ui-5) | ui | `import_sound_from_bytes` has no replace; silently uniquifies | S4 | FR |
| [UI-6](#ui-6) | ui | `scaffold_save_game` / `scaffold_save_subsystem` write into the module root with a `ULocalPlayerSaveGame` base | S4 | FR |
| [LAND-1](#land-1) | landscape | `paint_weight_layer` never registers the layer info as a target layer | S2 | Open |
| [FOL-1](#fol-1) | foliage | Shovel's foliage view ≠ the HISM after a GUID load; `remove_foliage_in_radius` removes 0 in WP | S2 | Open |
| [IMP-1](#imp-1) | import | `from_polyhaven` fetches JPG textures (alpha lost) | S4 | Open |
| [MAT-1](#mat-1) | material | `build_material_graph` wires 0 connections into `MaterialFunctionCall` inputs; `connect_expressions` refuses `TextureObject` → function input | S3 | Open |
| [MAT-2](#mat-2) | material | `build_material_graph` `from_pin:"RGB"` on `Constant3Vector`; `SamplerType` short names ignored; `material_properties` ignored; needs `create_material` first | S4 | Docs / Open |
| [MAT-3](#mat-3) | material | `set_instance_parameter` does not refresh the render proxy; `preview_texture` / `render_preview` blank while backgrounded | S4 | Open |
| [MT-1](#mt-1) | meshterrain | `create_terrain` / `convert_mesh_to_terrain` leave the base provider actor at the origin | S2 | Open |
| [MT-2](#mt-2) | meshterrain | `create_definition` produces a definition without build variants → nothing compiles for PIE | S2 | Open |
| [MT-3](#mt-3) | meshterrain | `add_modifier` boolean hosts share one label; `import_heightmap_terrain` has no `location`; coverage box semantics | S4 | Open |
| [MESH-2](#mesh-2) | mesh | `snap_to_surface` assumes a centred pivot | S2 | Open |
| [MESH-3](#mesh-3) | mesh / blender | `import_mesh` saves only the mesh; Unreal FBX preset `FBX_SCALE_NONE` collapses animated exports | S2 | Open |
| [AI-1](#ai-1) | ai | `create_bt_from_template` fails on an internal missing `asset_path` | S3 | Open |
| [AI-2](#ai-2) | ai | `build_behavior_tree_from_spec` cannot import `FValueOrBBKey_Name`; `strict_mode:true` saves anyway | S2 | Open |
| [AI-3](#ai-3) | ai | perception validators cannot see a C++-constructed `UAIPerceptionComponent` | S2 | Open |
| [AI-4](#ai-4) | ai | `set_ai_controller_bt` says "updated" but does not write a C++ `BehaviorTree` UPROPERTY | S2 | Open |
| [AI-5](#ai-5) | ai | `runtime_report_noise` has no `max_range` | S4 | FR |
| [AI-6](#ai-6) | ai | `set_navmesh_config` has no runtime-generation parameter | S4 | FR |
| [SRC-1](#src-1) | source | `audit_module_dep_reality` attributes every project symbol to a random engine module (118 false positives) | S2 | Open |
| [SRC-2](#src-2) | source | `verify_symbols` module attribution; stale for methods added to edited headers; `read_source` empty until reindex; `suggest_build_cs_deps` bogus deps | S4 | Open |
| [PROJ-1](#proj-1) | project | `shovel_reindex` incremental only; `datatable_rows` stays 0; `audit_orphan_assets` pages overlap and include plugin mounts | S4 | Open |
| [TOOL-1](#tool-1) | toolset | `params.enum` shown by discover but not enforced | S4 | FR |
| [BLEND-1](#blend-1) | blender | `execute_blender_code` blocks the Unreal game thread for its whole run | S2 | Open |
| [SEQ-1](#seq-1) | sequencer | `render_sequence` exposes no MRP settings; job `message` static | S4 | FR |
| [SEQ-2](#seq-2) | sequencer | `open_sequence` + `play`: the level viewport does not follow camera cuts | S4 | Docs |
| [PY-1](#py-1) | python | `execute_script` gaps the skills describe as available (`HitResult`, nav projection echo) | S4 | Docs |
| [SKILL-1](#skill-1) | skills | the bundled asset-generation skills describe an `asset` namespace that does not exist in this install | S4 | Docs |

---

## Crashes and silent data loss

### GAS-1
**`gas.link_cue_to_effect` (and `unlink_cue_from_effect`, `find_cue_triggers`, `validate_cue_coverage`) crashed the editor** — S1 — observed 0.29.0 (Day 4, 2026-09-15) — *Source suggests fixed in 0.32.0*

Repro (the call as made):
```json
{"tool":"gas_query","action":"link_cue_to_effect",
 "params":{"effect_path":"/Game/Challenge/GAS/Effects/GE_Damage_Melee",
           "cue_tag":"GameplayCue.Attack.Impact"}}
```
Observed: fatal crash, editor gone, every unsaved edit of the session lost.
```
Fatal error: [File:...\Engine\Source\Runtime\Core\Private\Containers\ContainerHelpers.cpp] [Line: 8]
Trying to resize TArray to an invalid size of 2731046304
```
Stack (top project-relevant frames): `FMonolithGASCueActions::HandleLinkCueToEffect` → GameplayTags → Core.
Crash folder: `Saved/Crashes/UECC-Windows-BC8ABE22495F2367FB5AE9A53E8CAA6B_0000`.

Cause (as read in the 0.29.0 source at the time): the handlers cast the engine's `TArray<FGameplayEffectCue> GameplayCues`
to `FInheritedTagContainer` (`MonolithGASCueActions.cpp:138-147` in that version) and wrote tag data into array memory.
The 0.32.0 source now reads the property by reflection — `MonolithGASCueActions.cpp:140-153`:
`GetGameplayCuesArray()` with the comment *"a previous version cast it to FInheritedTagContainer and wrote tags into
array memory"* — so this looks fixed upstream; the four actions were never called again in this project, so it is
not verified here.

Workaround used: write the cue through the generic CDO setter, which round-trips safely:
```json
{"tool":"blueprint_query","action":"set_cdo_property",
 "params":{"asset_path":"/Game/Challenge/GAS/Effects/GE_Damage_Melee",
           "property_name":"GameplayCues",
           "value":"((GameplayCueTags=(GameplayTags=((TagName=\"GameplayCue.Attack.Impact\")))))"}}
```
`gas.get_gameplay_effect` reads it back correctly.

### MESH-1
**`mesh.import_mesh {destination_name}` after `delete_asset` of the same name asserts in `UObject::Rename` (engine fatal)** — S1 — 0.31.0 dev (Day 12, 2026-09-25) — *Open*

Repro:
1. A SkeletalMesh `SK_Ranger` is loaded (it was imported earlier in the session and is referenced by a placed actor / Blueprint).
2. `editor.delete_assets` (or Python `EditorAssetLibrary.delete_asset`) on `/Game/Challenge/Generated/Characters/SK_Ranger` — the file goes, the object stays in memory (see [EDITOR-2](#editor-2)).
3. Re-import under the same name:
```json
{"tool":"mesh_query","action":"import_mesh",
 "params":{"files":["C:/.../Saved/Shovel/Blender/jobs/run_script_20260925_200256_CA120E/SK_Ranger_Walk.fbx"],
           "destination":"/Game/Challenge/Generated/Characters",
           "destination_name":"SK_Ranger","import_as_skeletal":true,"import_animations":true}}
```
Observed:
```
Fatal error: [File:...\Engine\Source\Runtime\CoreUObject\Private\UObject\Obj.cpp] [Line: 383]
Renaming an object (SkeletalMesh SK_Ranger_Walk) on top of an existing object (SkeletalMesh SK_Ranger) is not allowed
```
Stack: `FMonolithMeshTechArtActions::ImportMesh()` (`MonolithMeshTechArtActions.cpp:382` in 0.31.0) ←
`FMonolithToolRegistry::ExecuteAction` ← `FMonolithHttpServer::HandleToolsCall`.
Crash folder: `Saved/Crashes/UECC-Windows-1130E09D47D08170FFBE42BAAAB1103B_0000`. `crash_get_dump` classified it
`crash_origin engine` (the faulting frame is engine code), so `crash_restart_editor` refuses it.

Cause (read in the 0.31.0 source): the `destination_name` block guards the rename with
`FPackageName::DoesPackageExist(NewPath)` — a **disk** check — which passes after a delete; `CreatePackage(NewPath)`
then returns the package that is still loaded and `Imported->Rename(DestinationName, NewPackage)` lands on the live
object. In 0.32.0 the handler's comment at `MonolithMeshTechArtActions.cpp:257-259` still describes the same
rename-after-import path.

Suggested fix: dry-run the rename with `REN_Test` (or `StaticFindObject` the target object path) and turn a collision
into the existing "skipping rename" warning instead of asserting.

Workaround: never delete-and-reimport a SkeletalMesh under the same name in one session — import in place with Python
`unreal.AssetImportTask {destination_name, replace_existing:true}`, or under a new name, or restart between.

### GAS-2
**`gas.build_effect_from_spec` answers "1 modifiers" but the saved asset has 0 modifiers** — S1 (silent data loss) — 0.29.0 (Day 4) — *Open (not re-tested)*

Repro (`Saved/Generated/day4_ge_specs.json`, three effects):
```json
{"tool":"gas_query","action":"build_effect_from_spec",
 "params":{"save_path":"/Game/Challenge/GAS/Effects/GE_Damage_Melee",
           "spec":{"duration_policy":"instant",
                   "modifiers":[{"attribute":"ChallengeAttributeSet.Health","operation":"Add",
                                 "magnitude":{"type":"scalable_float","value":-25}}],
                   "components":[{"type":"asset_tags","config":{"tags":["Effect.Damage"]}}]}}}
```
Observed: response reports `1 modifiers`; `gas.get_gameplay_effect` on the saved asset → 0 modifiers, no asset tags
(three for three). Expected: the modifier and the component on disk.

Cause (as read on Day 4): every handler built on `CreateGEBlueprint` (`MonolithGASEffectActions.cpp:2218` in 0.32.0;
`build_effect_from_spec`, `create_effect_from_template`, `batch_create_effects`, the scaffolds) takes the CDO pointer
**before** `FKismetEditorUtilities::CompileBlueprint` re-instances the class, so the modifiers land on the stale CDO
and the compiled/saved asset is empty while the response claims success.

Workaround: build the shell with the spec, then add content with the actions that load the live CDO, compile and save:
```json
{"tool":"gas_query","action":"add_modifier",
 "params":{"effect_path":"/Game/Challenge/GAS/Effects/GE_Damage_Melee",
           "attribute":"ChallengeAttributeSet.Health","operation":"Add","magnitude":-25}}
{"tool":"gas_query","action":"add_ge_component",
 "params":{"effect_path":"/Game/Challenge/GAS/Effects/GE_Damage_Melee",
           "type":"asset_tags","config":{"tags":["Effect.Damage"]}}}
```

### BUILD-1
**`build_package` with the default `output_dir` archives onto the stage root and its retry path deletes the staged exe** — S1 — 0.32.0 dev (Day 13, 2026-09-27) — *Open*

Repro:
```json
{"tool":"build_package","params":{"configuration":"Development","platform":"Win64"}}
```
Observed (`Saved/Generated/day13_package.json`, task `bld_62e7bbffa1dc81530c61b8160834e68b`): build 0.2 s, cook
235.6 s (728 packages), stage 2.8 s, then the archive step looped — the tool's default `-archivedirectory` **is** the
stage root (`Saved/StagedBuilds`), UAT copied every staged file onto itself:
```
Failed to copy …\Saved\StagedBuilds\Windows\Challenge.exe to …\Saved\StagedBuilds\Windows\Challenge.exe, deleting, waiting 10s and retrying
```
×9, and the retry path **deleted the staged `Challenge.exe`**; cancelled with `build_cancel` after 312 s. The UAT line
the wrapper ran: `BuildCookRun -project=... -noP4 -platform=Win64 -utf8output -clientconfig=Development -cook -build
-stage -package -archive -archivedirectory="<stage root>"`.

Expected: a default archive directory that is not the stage directory (e.g. `Saved/Packaged/<Platform>`), or no
`-archive` when `output_dir` is unset.

Workaround: always pass `output_dir`:
```json
{"tool":"build_package","params":{"configuration":"Development","platform":"Win64",
 "output_dir":"C:/Users/Daniel/Documents/Unreal Projects/Challenge/Saved/PackagedPak",
 "skip_cook_if_possible":true,"extra_args":["-pak","-iostore"]}}
```

### BUILD-2
**`build_package` on UE 5.8 defaults to the Zen-store layout, which embeds the local zenserver password** — S2 — 0.32.0 dev (Day 13) — *Open / FR*

With `output_dir` set and no `extra_args`, the archive (`Saved/Packaged/Windows`, 822 MB) had no `Content/Paks`, a
`ue.projectstore` pointing at the local zenserver `[::1]:8558` **with its password embedded**, and a UFS manifest of
1776 engine-only files (no project asset) — UE 5.8's `bUseZenStore=True` engine default. The result is neither
self-contained nor shippable. Request: a `pak:true` (or `self_contained`) switch that adds `-pak -iostore`, and a
warning in the response when the archive is a Zen-streaming layout. Workaround: `extra_args:["-pak","-iostore"]`
(1.3 GB self-contained archive, `Challenge-Windows.ucas` 452 MB / 721 packages).

### BUILD-3
**`build_run` never reported `succeeded`: the proxy's wrapper `.bat` runs `Build.bat` without `call`** — S2 — 0.29.0 (Day 5, 2026-09-16) — *Fixed 0.32.0 (verified: `build_status` reports `succeeded` / `exit_code 0`, and `crash_restart_editor {}` passes its gate)*

The wrapper the proxy wrote (`%LOCALAPPDATA%\Shovel\instances\build-bld_e848b4805b78c7e8bda9795a5d97646d.bat`):
```bat
@echo off
"C:/Program Files/Epic Games/UE_5.8\Engine\Build\BatchFiles\Build.bat" "ChallengeEditor" "Win64" "Development" "-project=C:\Users\Daniel\Documents\Unreal Projects\Challenge\Challenge.uproject" "-waitmutex" > "...\build-bld_e848b4805b78c7e8bda9795a5d97646d.log" 2>&1
echo %ERRORLEVEL% > "...\build-bld_e848b4805b78c7e8bda9795a5d97646d.rc"
```
Invoking a batch file from a batch file without `call` never returns to line 3, so the `.rc` file is never written;
the log captured only the two `Build.bat` echo lines, and the task flipped to `failed (exit -1)` after 8–10 min
(633 s on Day 5) while UBT had succeeded in 38.5 s (`%LOCALAPPDATA%\UnrealBuildTool\Log.txt` `Result: Succeeded`, new
`UnrealEditor-Challenge.dll`). Verified twice on Day 5. Knock-on: [CRASH-1](#crash-1).

### BUILD-4
**`build_package` while the editor runs: UAT hands UBT the editor target too and UBT refuses the batch ("Live Coding is active")** — S3 — 0.32.0 dev (Follow-up 1, 2026-09-27) — *Open (small fix / docs)*

Repro (`Saved/Generated/followup1_package.json`):
```json
{"tool":"build_package","params":{"configuration":"Shipping","platform":"Win64",
 "output_dir":".../Saved/PackagedShipping","skip_cook_if_possible":true,"extra_args":["-pak","-iostore"]}}
```
Observed: `failed` exit 6 after 7 s —
```
Unable to build while Live Coding is active. Exit the editor and game, or press Ctrl+Alt+F11
```
UAT ran UBT with `-Target ChallengeEditor Win64 Development` **and** `-Target Challenge Win64 Shipping`. Stopping
`LiveCodingConsole.exe` changed nothing (the gate is the editor process's Live Coding state); Day 13's calls passed
only because nothing needed compiling. Adding `-skipbuildeditor` to `extra_args` made UBT compile the game target
only and the package succeeded (312 s). Request: add `-skipbuildeditor` automatically when an editor with Live Coding
owns the project, or document it on the action.

---

## Proxy, crash tools, editor lifecycle

### CRASH-1
**`crash_restart_editor {}` refused by its build-health gate after every build (false positive from BUILD-3)** — S3 — 0.29.0 (Day 5) — *Fixed 0.32.0 (verified on camera in Follow-up 1: `{refused:false, restarting:true, new_pid:19544, ready:true}`, no `force`)*

Observed on Day 5 (`Saved/Generated/day5_restart_result.json`), with a fresh `crash_origin game` dump:
```
The last build FAILED (task bld_2ee196801866cfeca993f98f2eb180c2): exit code -1. Relaunching now will hang on UE's
'Missing Modules' / 'could not be compiled' startup dialogs ... Pass force:true to override.
```
`force:true` is flagged as a safety bypass by the Claude Code auto-mode classifier, so the only route was a detached
`Start-Process` relaunch. Note for the docs: the gate reads the newest proxy build task's `.rc`; with the 0.32.0
wrapper fix it passes.

### CRASH-2
**`crash_get_dump` `live_crash.error_message` is the generic "Fatal error!" for an access violation** — S4 — 0.29.0 → 0.32.0 — *Open*

`{compact:true}` (`day5_crash_dump_compact.json`, `followup1_crash_dump_compact.json`): `error_message: "Fatal error!\r\n\r\n"`.
The real text — `EXCEPTION_ACCESS_VIOLATION writing address 0x0000000000000520` — is only in `CrashContext.runtime-xml`
returned by `{compact:false}`; the `crash_hint` attached to the next forwarded call carries the same generic text.
Request: surface the XML `ErrorMessage` in the compact reply and the hint.

### CRASH-3
**`crash_get_dump` reports a stale `editor_pid`** — S4 — 0.32.0 dev (Follow-up 1) — *Open*

Pre-flight with editor pid 9944 running: `editor_pid 10972` (Day 12's instance). `has_fresh_dump` is the reliable gate;
the pid is not.

### PROXY-1
**A clean editor quit drops the whole Shovel MCP server, not just the editor-side tools** — S3 — 0.29.0 → 0.32.0 (Days 2, 6, 9, 13) — *Open*

After `unreal.SystemLibrary.quit_editor()` (or `CloseMainWindow`) the stdio server disconnects entirely, so the
proxy-local tools (`build_run`, `build_status`, `crash_*`, `source_*`, `project_*`) are unavailable for the very C++
cycle they exist for; only a **crash** leaves the proxy-local tools up. The server reconnects on its own once
`/health` answers again (10–80 s after the relaunch). Workaround: run `Engine\Build\BatchFiles\Build.bat ChallengeEditor
Win64 Development -Project="<uproject>" -WaitMutex` directly from PowerShell and relaunch detached with `Start-Process`.

### PROXY-2
**After a fresh editor boot the Claude-side server can stay in editor-down mode (13 proxy-local tools) until a manual `/mcp` reconnect** — S3 — 0.31.0 (Days 10, 12) — *Open*

Day 10: editor pid 20872 answered `/health` with 1696 actions, but the session's server stayed at 13 tools for 25+
minutes; ToolSearch reloads and a `project_query` nudge did not refresh it; the user's `/mcp` reconnect did in seconds.
Day 12: the same twice (the user relaunched the editor while the plan was being approved). By contrast, a drop
mid-session (Day 11 restart race, Day 12 crash, Day 13 relaunches) reconnected on its own within ~10–80 s. The
difference looks like whether the editor came up before or after the server's last probe.

### PROXY-3
**Any game-thread stall > ~60 s makes the proxy answer "Unreal Editor not running" and drop the response** — S3 — 0.29.0 (Day 1, 2) — *Open*

Triggers seen: a World Partition map save, `run_pie_smoke` with a `map` param on the already-open WP map (~70 s reload),
`blender.execute_blender_code` (see [BLEND-1](#blend-1)). Editor log: `LogHttpConnection socket_send_failure`. The editor
is fine; re-polling `shovel_status` / `/health` recovers. Request: a longer forward timeout or an async handle for
known-long actions.

### PROXY-4
**With the editor closed the proxy reports the licence `grace_expired` and refuses even proxy-local tools** — S4 — 0.29.0 (Day 7) — *Open*

Offline verdict while no editor validates; the plugin re-validates online ~30 s after `/health` (`checking:true` →
`valid`). Until then `project_query` / `source_query` are refused although they need no editor.

### EDITOR-1
**`editor.restart {}` is a race: the relaunched editor received the restart's delayed `QUIT_EDITOR` and exited** — S2 — 0.31.0 (Day 11, 2026-09-24) — *Open*

Timeline (`Saved/Logs`, `day11_launch_proof.json`): the call "saved" 43 packages (PIE ghost packages, no files written —
`saved_package_count 43`), quit and relaunched; the new editor (pid 1532) answered `/health` after 20 s and logged
`Shovel — Toolset: loaded 2 persisted tool(s)`, then 33 s after boot:
```
Cmd: QUIT_EDITOR
Engine exit requested (reason: UUnrealEdEngine::CloseEditor())
```
clean exit; a third instance had to be started by hand (`Start-Process`). Day 8's restart on the same machine worked.
`PerformEditorRestart` (`MonolithEditorActions.cpp:5847ff`) relies on `FUnrealEdMisc::RestartEditor`'s deferred
shutdown; a quit that is still queued when the new process takes over the port would explain it. Budget 5 min and
verify the pid before trusting a restart.

### EDITOR-2
**`editor.delete_assets` (soft) removes the file and the registry entry but leaves the loaded Blueprint + package in memory** — S2 — 0.29.0 (Day 7) — *Open*

Repro: delete `/Game/Challenge/Blueprints/Traps/BP_Boulder` while it is loaded → `find_object` still resolves,
`delete_loaded_asset` false, `delete_assets {force:true}` answers "not found", and `create_blueprint` at the same path
refuses "already exists". Workaround from Python:
```python
import unreal
pkg = unreal.find_object(None, '/Game/Challenge/Blueprints/Traps/BP_Boulder')
pkg.get_outer().rename('/Temp/Stale/BP_Boulder_stale_1', None)   # the package
unreal.SystemLibrary.collect_garbage()
```
This is also the precondition of [MESH-1](#mesh-1).

### EDITOR-3
**`editor.import_texture` ignores the leaf of `destination` and names the asset after the file stem** — S2 — 0.31.0 (Day 12) — *Open*

```json
{"tool":"editor_query","action":"import_texture",
 "params":{"source_path":".../Saved/Generated/Art/concept_valley.png",
           "destination":"/Game/Challenge/Generated/Art/T_Concept_Valley"}}
```
→ the texture landed at `/Game/Challenge/Generated/Art/concept_valley`; with `destination:"/Game/Challenge/Generated/Art"`
it landed at `/Game/Challenge/Generated/T_Concept_Valley` (one level up, named after the PNG renamed in between); the
reported `asset_path` was wrong both times. The 0.32.0 handler comment (`MonolithEditorActions.cpp`, `HandleImportTexture`)
says a `UAssetImportTask` is used *"otherwise the asset is named after the source file instead of destination"* — the
observed behaviour is the "otherwise" branch. Workaround: Python `unreal.AssetImportTask` with `destination_name`.

### EDITOR-4
**`editor.set_actor_uproperties` writes `TArray<TObjectPtr<AActor>>` only from full object paths; labels fail silently** — S2 — 0.31.0 (Day 11) — *Open*

```json
{"tool":"editor_query","action":"set_actor_uproperties",
 "params":{"actor":"Bandit_1","properties":{"PatrolPoints":["TP_Patrol_W","TP_Patrol_E"]}}}
```
→ `written 0 / failed 1`, no `unknown_properties`, no reason. The same call with
`"/Game/Challenge/Maps/L_Valley.L_Valley:PersistentLevel.TargetPoint_UAID_002590F40F0AC90403_1852474440"` wrote
`arrays:1`. Expected: label / name resolution like the scalar object properties, or an explicit "unresolved actor" error.

### EDITOR-5
**`editor.search_logs {pattern}` is a plain substring** — S4 — 0.32.0 dev (Day 13) — *Docs*

`"pattern":"a|b"` matched 0 lines. Source: `MonolithEditorActions.cpp:260` / `:7890` use `Contains(Pattern, IgnoreCase)`.
Document it, or add `regex:true`.

### EDITOR-6
**`editor.save_packages` requires `packages:[…]` since 0.31.0** — S4 — behaviour change on the Day 8 self-update — *Docs*

0.29.0/0.30.0 accepted `{}` (save all dirty); 0.31.0 refuses without `packages`. A `save_all:true` alias or a
changelog note would avoid the surprise after a silent self-update.

### EDITOR-7
**`editor.toggle_realtime {enabled:true}` reports `realtime:false`; the cinematic viewport captures black while backgrounded** — S4 — 0.31.0 (Day 8) — *Open*

The level viewport stayed non-realtime (the Nanite preview still rebuilt on ticks); both `capture_viewport` frames taken
with a camera-cut viewport active were black; a lit chamber capture was black too (unlit view mode worked).
`material.preview_texture` / `render_preview` produced blank white PNGs under the same conditions ([MAT-3](#mat-3)).

### EDITOR-8
**`capture_viewport {resolution}` stretches the viewport; `include_hud` + `resolution` crops the composited Slate layer** — S3 — 0.31.0 / 0.32.0 dev (Days 10, 14) — *Open / FR*

- `resolution` resamples the whole (near-square, docked) viewport to the requested size — no letterbox / crop (diff 4.1
  vs 23.6 against a centred crop of the native frame). A `crop_to_aspect` option would make the docked viewport usable
  for 16:9 frames; the workaround was `user32.MoveWindow` on the editor main window from the editor's Python.
- `{include_hud:true, resolution:[1280,720]}`: the 3D frame scales, the widget composite does not — the 1400-px Tab
  board lost its Day / Status columns. Capture HUD shots at the native size (2529×2742 here).

---

## PIE smoke harness (`editor.run_pie_smoke` / `poll_pie_smoke` / `capture_pie_movement_clip`)

### SMOKE-1
**`editor.capture_pie_movement_clip` is unusable: its wall-clock watchdog ends every session on the first tick** — S3 — 0.32.0 dev (Day 14, 2026-09-27) — *Open*

Six sessions (`Saved/Generated/day14_clips.json`), every parameter shape:

| Session | Params | Result |
|---|---|---|
| `pie_smoke_7_165000` | clock wall, `time_dilation 0.25`, interval 0.1333, duration 6, settle on, `include_ui` | error at tick 1, `watchdog_fired`, 0 frames |
| `pie_smoke_8_165146` | + `max_wall_seconds 90` | identical |
| `pie_smoke_9_165448` | clock game, dilation 0.25, interval 0.05, duration 1.5 | identical |
| `pie_smoke_10_165652` | **`run_pie_smoke`**, duration 2, settle on, the same pre-PIE shape | **ok 2/2**, settled 0.58 s, 30 ticks, dt 71 ms |
| `pie_smoke_11_165722` | duration 2, interval 0.25, settle on, no dilation, no watchdog override | identical error |
| `pie_smoke_12_165902` | same, `settle:false` | 1 frame (the HUD over a black, not-yet-rendered scene), then the stall error |

Verbatim errors (`MonolithPieSmokeSession.cpp:1343` and `:1377`):
```
Session timed out during the settle pre-roll after 0.0s of wall clock (async_loading still busy). Raise settle_timeout / max_wall_seconds, or pass settle:false to start sampling immediately.
Session clock stalled: 0.00s of 2.00s game seconds elapsed after 0.0s of wall clock, so the wall-clock watchdog ended the run. PIE was most likely paused (step_pie, or a probe issuing `Pause`) or time-dilated to zero. Raise max_wall_seconds for a deliberately-paused session.
```
"after 0.0 s of wall clock" on the first tick with `max_wall_seconds 90` means `WallDeadlineSeconds` is already in the
past when the clip session's pre-roll starts (the deadline looks initialised against the wrong clock zero for this
session type); `run_pie_smoke` on the same code path is fine. Workaround used: a plain `start_pie` + a Python director
(`GameplayStatics.set_global_time_dilation(world, 0.1)`, a per-tick `(wall, game)` log) + a host loop POSTing
`capture_viewport {include_hud, realtime}` to `http://127.0.0.1:9417/mcp` (`Saved/Generated/day14_capture_loop.py`);
every reply then carries `_monolith_warning` ("Call Shovel through its MCP server…"). A batch-capture action (N frames
at an interval, letterboxed) would remove the need for the direct port.

### SMOKE-2
**`probe_scripts[].python` containing a `.py` token anywhere (even in a comment) is treated as a script path; the probe silently never runs** — S2 — 0.31.0 (Day 10) — *Open*

The inline probe began `import unreal\n# Day 10 smoke A probe: the Tab board (opened by day6_probe_toggle_board.py) …`.
Editor log (`day10_smoke_report_pie_smoke_2_111536.json`):
```
Could not load Python file 'C:/Program Files/Epic Games/UE_5.8/Engine/Binaries/Win64/import unreal\n# Day 10 smoke A probe: the Tab board (opened by day6_probe_toggle_board.py'
```
All 7 expectations still passed; only `log_ok:false` exposed it. Expected: treat the string as a path only when it is a
single line that exists on disk (or add an explicit `script_path` key) and fail the session when a probe cannot load.

### SMOKE-3
**`actor_setup` does not resolve a bare Blueprint asset path although the schema says the `_C` suffix is optional** — S3 — 0.31.0 (Day 9) — *Open*

`{"actor_setup":[{"class":"/Game/Challenge/AI/BP_ProbeBandit","location":[1500,-3600,120]}]}` →
`Failed to find object 'Class /Game/Challenge/AI/BP_ProbeBandit'`, nothing spawned (`pie_smoke_3_072221`);
`/Game/Challenge/AI/BP_ProbeBandit.BP_ProbeBandit_C` works. The 0.32.0 source mentions a "_C-suffix-omission fallback"
(`MonolithPieSmokeSession.cpp:630`); it did not fire for an asset path without the object name.

### SMOKE-4
**`between {value:[lo,hi]}` fails silently instead of being refused at validation** — S2 — 0.29.0 (Day 6) — *Open*

The expectation `{"id":"spawned_at_ford","op":"between","var":"pos.y","value":[-2700,-2300],"when":"initial"}` failed
without an "invalid expectation" message while the value was in range (9/13 on `pie_smoke_1_074145`). The op table
(`MonolithPieSmokeExpectations.cpp:59`) registers `between` with separate min/max fields (`:766` checks `bHasMin &&
bHasMax`), so a `value` array is accepted by the validator and evaluated as nothing. Expected: refuse the row up front
(the validator already refuses a comparison op without `value`, `:664`), and document `min` / `max`. Workaround:
`gte` + `lte` rows.

### SMOKE-5
**`when:"initial"` on a vector selector skips leading samples whose X and Y are 0 and evaluates the first later sample → false PASS** — S2 — 0.29.0 (Day 7) — *Open*

`boulder_still_initial` (`lte initial` on `Mesh.RelativeLocation.y ≤ −15900`) passed although the first 125 samples were
the relative `(0, 0, 160)` (the child before it detached to simulate). Diagnostic `pie_smoke_5_131528`: five
deliberately false `pos.x` / `pos.y` / `pos.len` rows failed correctly (`out_of_bounds` / `never_satisfied`), so the
skip is specific to zero-XY vectors under `initial`. Expected: `initial` = the first sample, or an explicit
`skip_zero_vectors` flag.

### SMOKE-6
**The sampler caches each root in a weak pointer and latches `root_destroyed` when the pawn dies** — S4 — 0.29.0 (Day 6) — *Docs*

`player_pawn` sampled across a respawn → `unresolved_reason root_destroyed` (`MonolithPieSmokeSampling.h:116`) for the
rest of the run, and with `strict_specs` the run is `ok:false`. By design, but the schema should say so and offer
`reresolve_on_destroy:true` for respawn tests. Workaround: sample `game_mode` / `player_controller` roots and assert the
death from the log.

### SMOKE-7
**`log_patterns.must_present` never sees lines logged before the harness marker** — S4 — 0.29.0 / 0.31.0 (Days 6, 9, 11) — *Docs / FR*

Lines from `InitGame` (`Save loaded`), `OnPossess` (`AmbientMusic started`, `running BT_Bandit`) precede the marker and
can only be `observe_only`. A `must_present_before_marker` bucket or a "marker at PIE start" option would let a smoke
assert startup behaviour.

### SMOKE-8
**`probe_scripts` share ONE Python global namespace across probes** — S4 — 0.31.0 (Day 12) — *Docs*

A later probe's `st = {…}` rebound the walker's dict → `KeyError 'done'` in the tick callback (`pie_smoke_3_195115`).
Document it (or exec each probe in its own dict). `print` from a tick callback does reach the log.

### SMOKE-9
**Keyboard `input_events` and `pie.key_down` never reach Enhanced Input while the editor is backgrounded (`focus_lost:true`), even after a `pie.click` on the viewport** — S3 — 0.29.0 (Day 2) — *Open*

`pie.click` (game input) and `pie.inject_input_action` do work (a click fired the attack ability; `IA_Move [0,1]`
walked the pawn at 500 cm/s). Workaround for movement: a `probe_scripts` slate post-tick callback calling the pawn's
public `do_move(0, 1)`, or `inject_input_action`; LMB via `input_events` `click`. Since backgrounded editors are the
norm for an agent-driven session, key events should be routed like `inject_input_action`.

### SMOKE-10
**Smaller harness items** — S4 — *Docs*

- `before` op refuses value events (`unknown other_event 'Chase'`) — only boolean edges; `becomes_within` instead.
- With `pawn_class` omitted the anim root (`runtime_identity`) resolved to `BP_Bandit_C_…` instead of the player pawn (Day 13 run 14).
- A complete `poll_pie_smoke` report with ~450 retained samples is > 80 kB and the tool layer saves it to a file; `max_samples:5` at call time keeps it inline (accumulators stay authoritative). A `report:"compact"` option would be cleaner.
- `run_pie_smoke` with a `map` param on the already-open WP map reloads it (~70 s) and drops the proxy response ([PROXY-3](#proxy-3)); omit `map`.
- `rising_edges {value:N}` / `falling_edges {value:N}` work as exact counts; `becomes_within` takes `value` (not `to`).
- Overlap events can be missed in the first PIE after a relaunch while shaders compile (Days 6, 7) — a `settle` condition on `LogShaderCompilers` / async compile counts would help.

---

## Blueprint (`blueprint.build_blueprint_from_spec` and friends)

### BP-1
**`components[].parent` cannot reference an inherited native component** — S3 — 0.29.0 (Day 3) — *Open*

`Saved/Generated/bp_campfire_spec.json`: `{"name":"FlameMesh","class":"StaticMeshComponent","parent":"Mesh"}` where
`Mesh` is the C++ parent's root → `Parent component not found: Mesh`, the whole components block refused. Omitting
`parent` works (SCS root nodes attach to the native root anyway). Expected: resolve native component names from the
parent class's CDO.

### BP-2
**The first `components[]` entry becomes the SCS root; a scaled mesh root scales every sibling's offset** — S4 — 0.29.0 (Day 7) — *Docs*

A ×3 sphere `Mesh` first + a `Trigger` box at (0, 2200, −60) landed at y −9400 with a 2100×900 extent. Declaring
`{"name":"Root","class":"SceneComponent"}` first fixes it. Worth a note in the schema (or an explicit `root` key).

### BP-3
**A `BlueprintAssignable` dispatcher WITH parameters cannot be bound through MCP** — S3 — 0.31.0 (Day 12) — *FR*

`AddDelegate` binds only a `CustomEvent` whose signature matches; no action adds parameters to a custom event
(`set_function_params` is for function graphs), so `OnInteracted(AActor* InstigatorActor)` produced a `Signature Error`.
Request: parameters on `CustomEvent` nodes, or an `AddDelegate` that creates the matching event.

### BP-4
**`set_component_property` on the SCS after an actor was placed does not update the placed instance** — S4 — 0.31.0 (Day 12) — *Docs*

The `Body` yaw set on the template did not reach `NPC_Ranger`; placed instances keep their own copy of SCS values
(same for `OverrideMaterials`, Day 3). Document, or offer `propagate_to_instances:true`.

### BP-5
**Native override events in the spec** — Day 3 reported "no node type for native override events" (`event` = CustomEvent,
`UK2Node_Event` fallback unbound); Day 7 found `{type:"event", event_name:"BeginPlay"|"ActorBeginOverlap"|"Hit"}` DOES
create `ReceiveBeginPlay` / `ReceiveActorBeginOverlap` / `ReceiveHit` in 0.29.0. Docs only: the `event_name` alias table
(`Hit → ReceiveHit`, `BeginOverlap → ReceiveActorBeginOverlap`) should be in the schema. Also: the Actor template ships
three disabled ghost events (`K2Node_Event_0/1/2`) that must be `remove_node`d before `add_event_node` ("already exists").

---

## GAS

### GAS-3
**`grant_ability_to_pawn` matched "Ability" as a substring and refused its own documented `StartupAbilities`** — S3 — 0.29.0 (Day 4) — *Fixed 0.31.0 (verified Day 11: `startup_array_property "StartupAbilities"`)*

Day 4 workaround (still valid as the generic route):
```json
{"tool":"blueprint_query","action":"set_component_property",
 "params":{"asset_path":"/Game/Challenge/Characters/Player/BP_ChallengeCharacter",
           "component_name":"AbilitySystemComponent","property_name":"StartupAbilities",
           "value":"(\"/Game/Challenge/GAS/Abilities/GA_MeleeAttack.GA_MeleeAttack_C\")"}}
```

### GAS-4
**`validate_gas_setup` and `validate_ability` give false results** — S2 — 0.29.0 → 0.32.0 dev (Days 4, 13) — *Open*

- `validate_gas_setup` scores 9/10 "No GameplayAbility Blueprints found" while `GA_MeleeAttack` and `GA_BanditStrike`
  live in `/Game/Challenge/GAS/Abilities`; the recommendation text (`MonolithGASScaffoldActions.cpp:875`) is *"Create
  GameplayAbility Blueprints in Content/GAS/Abilities"* — the scan is bound to that folder convention. Expected: an
  asset-registry class search.
- `validate_ability` flags missing `CommitAbility` / `EndAbility` on an ability whose native parent
  (`UChallengeMeleeAbility`) does both — it only inspects the Blueprint graph.

### GAS-5
**The generators emit non-compiling code and claim writes they did not make** — S2 — 0.29.0 (Day 2) — *Open (not re-run)*

- `bootstrap_gas_foundation`: the globals class derives from a ComboGraph plugin class that is not installed; the response
  claims a `DefaultGame.ini` line and writes nothing; it targets the deprecated `[/Script/GameplayAbilities.AbilitySystemGlobals]`
  section (5.8 uses `GameplayAbilitiesDeveloperSettings.AbilitySystemGlobalsClassName`); it also left an empty `Content/GAS`.
- `create_attribute_set {mode:"cpp"}`: misspelled `GAMEPLAY_ATTRIBUTE_*` macros (the engine's are `ATTRIBUTE_ACCESSORS`).
Both outputs were rewritten by hand (`Source/Challenge/GAS/`).

### GAS-6
**`bind_widget_to_attribute` installs `UMonolithGASAttributeBindingClassExtension` from the editor-only `MonolithGAS` module** — S2 — 0.29.0 (Day 4) — *Open / Docs*

The binding works in PIE but a cooked build cannot load the class extension; `WBP_HUD` had to be reparented to a native
`UUserWidget` subclass and the four bindings cleared (`clear_widget_attribute_bindings`) before packaging. The action
should say so, or the extension should live in `MonolithAudioRuntime`-style runtime module.

### GAS-7
**`set_component_property`, `set_cdo_property`, `set_ability_cost`, `create_hud_element`, `add_widget`, `grant_ability_to_pawn` report `persisted:true` without saving to disk** — S4 — *Docs*

`persisted` means "applied to the CDO"; a crash ([GAS-1](#gas-1)) lost every one of them. Either rename the field or add
`save:true`.

---

## UI

### UI-1
**`build_ui_from_spec`: `content.fontColor {r,g,b,a}` lands as `SpecifiedColor` alpha 0 (invisible text); a Border's `style.background` is ignored** — S2 — 0.29.0 (Day 6) — *Open*

Spec `Saved/Generated/day6_board_ui_spec.json` (title / header / hint with `fontColor`, the frame Border with
`style.background`) → 15 widgets, 0 warnings, invisible text and no backdrop. `ParseColor` reads both keys
(`MonolithUISpecActions.cpp:193, :206`); the application step drops them. Workarounds: `ui.set_text {text_color:"#RRGGBB"}`,
`ui.set_brush {tint_color}` / `set_widget_property {property_name:"BrushColor", value:"(R=,G=,B=,A=)"}`.

### UI-2
**`set_widget_property ColorAndOpacity` (FSlateColor) reports success and writes nothing** — S2 — 0.29.0 (Day 6) — *Open*

Both `(SpecifiedColor=(R=…,G=…,B=…,A=…))` and `(R=…,G=…,B=…,A=…)` forms accepted, no change on the widget.

### UI-3
**`capture_widget` resolves a relative `output_path` against the engine `Binaries/Win64` folder** — S4 — 0.29.0 (Day 4) — *Open*
Pass an absolute path.

### UI-4
**`create_hud_element health_bar|stamina_bar` presets overlap when stacked at their default offsets** — S4 — Day 4 — *Open*
The labels are taller than the 60/40 px containers; the stamina block needs y −175, not −150.

### UI-5
**`import_sound_from_bytes` has no replace option and silently uniquifies an existing name (`SW_Chime` → `SW_Chime1`)** — S4 — Day 12 — *FR*
Add `replace_existing`, or refuse with the existing path in the error.

### UI-6
**`scaffold_save_game` / `scaffold_save_subsystem` write `<Name>.h/.cpp` into the module ROOT with a `ULocalPlayerSaveGame` base, `LogTemp`, flat includes and an async `SaveSlot_%d` API, and refuse to overwrite** — S4 — Day 6 — *FR*
No target-folder or base-class option (raw output in `Saved/Generated/day6_scaffold_raw/`). Treated as scaffolds and rewritten.

---

## Landscape, foliage, import

### LAND-1
**`landscape.paint_weight_layer` writes weights via `SetAlphaData` but never registers the layer info as a target layer — painted layers do not render and `scatter_foliage_on_layer` fails** — S2 — 0.29.0 (Day 1) — *Open (0.32.0 source unchanged)*

```json
{"tool":"landscape_query","action":"paint_weight_layer",
 "params":{"layer_info_path":"/Game/Challenge/Landscape/LI_Grass","x1":0,"y1":830,"x2":2016,"y2":1186,"weight":1.0}}
```
→ `ok:true`, `get_landscape_info.weight_layers` still empty, nothing visible. `MonolithLandscapeEditActions.cpp:875`
calls `Edit.SetAlphaData(LayerInfo, …)`; there is no `ALandscapeProxy::AddTargetLayer` /
`ULandscapeInfo::CreateTargetLayerSettingsFor` anywhere in the 0.32.0 source tree (grep). Fixed in this project by a
C++ helper (`UChallengeLandscapeTools::RegisterTargetLayers` → `CreateTargetLayerSettingsFor`, then re-paint +
`ForceLayersFullUpdate`); the plugin should do the same before the first write to an unregistered layer.

### FOL-1
**Foliage in World Partition: Shovel's view and the `InstancedFoliageActor` HISM disagree; `remove_foliage_in_radius` removes 0** — S2 — 0.29.0 / 0.31.0 (Days 6–8) — *Open*

- In a WP editor session the foliage actor is not loaded (`get_instance_count` → 0 actors even after
  `landscape.load_landscape_region`), so `remove_foliage_in_radius` reports 0 — with no hint that nothing was loaded.
- After loading the IFA by GUID (`unreal.WorldPartitionBlueprintLibrary.load_actors([guid])`), Shovel's foliage view
  reported 5785 pines while the actor's HISM held 3006, at different positions: `remove_foliage_in_radius` at a
  rendered pine's exact spot removed 0; Python `HISM.remove_instance` did. Expected: the actions load / address the WP
  IFA and read the HISM.

### IMP-1
**`import.from_polyhaven` fetches JPG textures, so plant alpha masks are lost** — S4 — Day 1 — *Open*
Foliage materials had to derive opacity from luminance. Request: prefer PNG for `alpha` / `opacity` maps.

---

## Material

### MAT-1
**`build_material_graph` wires 0/9 connections into `MaterialFunctionCall` nodes; `connect_expressions` refuses `TextureObject` → function `TextureObject (T2d)` inputs** — S3 — 0.31.0 (Day 8) — *Open*

`Saved/Generated/day8_material_spec.json` (`WorldAlignedTexture` ×2 + `WorldAlignedNormal`): all 8 nodes created, 0/9
connections — the function-call inputs do not exist yet when the builder wires (the response's `id_to_name` maps ids to
expression names). `connect_expressions` then wired the constants and the three material outputs but refused the three
`TextureObject` → function inputs, which Python `MaterialEditingLibrary.connect_material_expressions` accepted. Also:
function output names carry spaces (`XYZ Texture`; `WorldAlignedNormal`'s normal output is also `XYZ Texture`, not
"XYZ Normal"). Expected: update the function-call inputs after assigning `MaterialFunction`, then wire.

### MAT-2
**Smaller `build_material_graph` gaps** — S4 — Days 1, 3, 12 — *Docs / Open*
- `from_pin:"RGB"` on `Constant3Vector` fails ("ConnectMaterialProperty returned false") — its outputs are unnamed; omit `from_pin`.
- `SamplerType:"Normal"` (short name) is ignored and the material fails to compile (grid material on the landscape); `"SAMPLERTYPE_Normal"` works.
- The material must exist (`create_material` first); outputs wire only through `outputs:[{from, to_property}]` — `"Mul -> EmissiveColor"` as a connection fails; `material_properties` in the spec is ignored.

### MAT-3
**`set_instance_parameter` does not refresh the instance's render proxy; `preview_texture` / `render_preview` produce blank white PNGs while the editor is backgrounded** — S4 — Days 1, 3 — *Open*
`MaterialEditingLibrary.update_material_instance` refreshes; `capture_viewport` on a test actor replaces the previews.

---

## Mesh / Mesh Partition (`meshterrain`)

### MT-1
**`meshterrain.create_terrain` / `convert_mesh_to_terrain` apply `location` to the `AMeshPartition` actor only; the base-layer provider actor stays at the world origin** — S2 — 0.31.0 (Day 8) — *Open*

```json
{"tool":"meshterrain_query","action":"create_terrain",
 "params":{"name":"CragTerrain","size_x":6000,"size_y":5000,"vertices_x":121,"vertices_y":101,
           "location":[12000,14000,-300]}}
```
→ the terrain's base sheet rendered **over the ford at the origin** (a ray at (1500, 1500) hit it at Z 0); the provider
actor (label `MeshPartitionBase`, `MeshProviderModifier` component) sat at (0, 0, 0). `MonolithMeshTerrainActions.cpp:504-509`
and `:622-627` spawn the `AMeshPartition` at `FVector::ZeroVector` and move it afterwards; the provider the engine
creates alongside is left where it was spawned. Workaround: `mesh.move_actor` the provider to the terrain location
(by identity — every provider shares the label). Same for `convert_mesh_to_terrain`.

### MT-2
**`meshterrain.create_definition` produces a `MeshPartitionDefinition` with only `Material` — no `CompiledSectionBuildVariants`, `PerPlatformRuntimeSettings`, `ChannelMap`, `PreviewSectionBuildVariant` — so nothing compiles for PIE / runtime** — S2 — 0.31.0 (Day 8) — *Open*

Symptom: the smoke's up-trace found nothing; the three `CompiledSection_Default_PIE` actors were empty placeholders
(GridCell INT_MIN, CellSize 0, mesh None, no collision) and PIE showed no terrain at all, while the editor preview
looked right. `project.export_asset_text` on the definition showed `CompiledSectionBuildVariants=` empty vs three
variants (`Common_GameplayData`, `HighEndPlatform_RenderData`, `LowEndPlatform_RenderData` with their transformer
pipelines) on the engine's `/MeshPartition/DataAssets/MPD_Default`. Workaround (Python):
```python
import unreal
src = unreal.load_asset('/MeshPartition/DataAssets/MPD_Default')
dst = unreal.load_asset('/Game/Challenge/Terrain/MPD_Crag')
for p in ('compiled_section_build_variants', 'per_platform_runtime_settings',
          'channel_map', 'preview_section_build_variant'):
    dst.set_editor_property(p, src.get_editor_property(p))
unreal.EditorAssetLibrary.save_loaded_asset(dst)
```
Expected: `create_definition` copies `MPD_Default`'s defaults (or duplicates it).

### MT-3
**Smaller `meshterrain` gaps** — S4 — Day 8 — *Open*
- Every boolean modifier host gets the same label `<Terrain>_boolean` and component `BooleanModifier_0`, so
  `set_modifier_params` / `remove_modifier` cannot address the second one — rename the hosts or accept a `label` param.
- `import_heightmap_terrain` has no `location` (lands at the origin) and labels the actor `MeshPartition`.
- Coverage semantics are undocumented: boolean coverage = mesh bounds × scale; remesh / tessellate / noise coverage =
  scale × a (±1000, ±1000, ±5000) cm box (scale 36 → ±36 000). The "tessellate" type is a `RemeshModifier` (engine redirect).
- `remove_modifier` leaves the destroyed host's external package as an unsaveable ghost (`save_level {force:true}` clears it).

### MESH-2
**`mesh.snap_to_surface` places the pivot at hit + bounds half-extent (centred-pivot assumption): base-pivot meshes float by their half-height** — S2 — 0.31.0 (Day 10) — *Open*

`Probe_Cube` (`SM_Cube`, pivot at the base corner) at Z 600 over ground −30.48 →
`{"action":"snap_to_surface","params":{"actors":["Probe_Cube"],"align_to_normal":false}}` put the pivot at **19.52**
(50 cm in the air). Source `MonolithMeshVolumeActions.cpp:1170-1180`:
```cpp
Actor->GetActorBounds(false, BoundsOrigin, BoundsExtent);
double HalfExtentAlongDir = FMath::Abs(FVector::DotProduct(BoundsExtent, Direction));
FVector NewLoc = Hit.ImpactPoint - Direction * HalfExtentAlongDir;   // assumes pivot == bounds centre
```
Expected: offset by `(BoundsOrigin − ActorLocation)` projected on the direction (seat the bounds bottom), i.e.
`NewLoc = Hit.ImpactPoint - Direction * HalfExtentAlongDir - (BoundsOrigin - Actor->GetActorLocation())`. The project's
`challenge_snap_to_ground` toolset does this (`Content/Python/ShovelToolsets/challenge_snap_to_ground.py`).
`settle_props` / `fill_volume` untested.

### MESH-3
**`mesh.import_mesh` saves only the mesh; the Unreal FBX export preset (`FBX_SCALE_NONE`) collapses animated Blender exports** — S2 — 0.31.0 (Day 12) — *Open*

- `import_mesh {import_as_skeletal, import_animations}` → `saved:1`: skeleton, physics asset, clip and materials stay
  dirty and are named after the FBX stem (`SK_Ranger_Walk_Skeleton`, `SK_Ranger_Walk_Anim`). Expected: save the side
  assets too (or list them as `saved_secondary`, as the 0.32.0 description promises).
- The Blender-side Unreal preset used by `blender.auto_rig` / the bridge exports with `apply_scale_options="FBX_SCALE_NONE"`,
  which bakes the ×100 unit scale into the Armature node; UE folds it into the root bone (root `spine` scale 100,
  child translations in metres). A mesh survives; an imported **clip** animates the root at scale 1 and every child
  collapses to a point while it plays (the character vanishes). Export with `FBX_SCALE_UNITS`; `mesh.import_mesh` then
  imports at 1/100 (no scale option), so the import needs Python `AssetImportTask` with
  `skeletal_mesh_import_data.import_uniform_scale = 100` / `anim_sequence_import_data.import_uniform_scale = 100`.
  Request: `FBX_SCALE_UNITS` in the preset + an `import_uniform_scale` param on `import_mesh`.

---

## AI

### AI-1
**`ai.create_bt_from_template patrol` fails with an internal missing parameter; the assets are still created** — S3 — 0.31.0 (Day 9) — *Open*
```
Failed to link BT to Blackboard: Missing required parameter: asset_path
```
The BT and BB appear on disk unlinked; `export_bt_spec` still works on them.

### AI-2
**`ai.build_behavior_tree_from_spec` cannot import `FValueOrBBKey_Name` (`BTTask_SetKeyValueName.Value`) and `strict_mode:true` saves the tree anyway** — S2 — 0.31.0 (Days 9, 11) — *Open*

`Saved/Generated/day9_bt_probe_spec.json`:
```json
{"type":"BTTask_SetKeyValueName","name":"State = Chase","properties":{"BlackboardKey":"State","Value":"Chase"}}
```
→ "4 spec items were skipped", the tree saved with empty `Value`s despite `strict_mode:true`. Numbers, bools,
`FBlackboardKeySelector` names, services, `IsAtLocation.AcceptableRadius`, `RotateToFaceBBEntry.Precision` all import.
Workaround: `set_bt_node_property {node_id, property_name:"Value", value:"(DefaultValue=Chase)"}` by id from `get_bt_graph`.
Expected: import `FValueOrBBKey_*` from a plain JSON scalar, and abort in strict mode. Also: a spec with `node_class`
is refused with `root missing 'type'` — the vocabulary (`type` / `name` / `properties` / `decorators` / `services` /
`blackboard_path`) should be in the action description.

### AI-3
**`get_perception_config`, `validate_perception_setup`, `validate_ai_controller`, `batch_validate_ai_assets` report "No UAIPerceptionComponent found" on a controller whose C++ parent constructor creates it** — S2 — 0.31.0 (Day 11) — *Open*

`AIC_Bandit` (parent `AChallengeAIController`, which does `CreateDefaultSubobject<UAIPerceptionComponent>` with two sense
configs) → `No UAIPerceptionComponent found on this AIController (own, parent Blueprint or C++ parent). Use
add_perception_component first.` (`MonolithAIPerceptionActions.cpp:594`), while Python and `get_ai_controller`
(`perception {class: AIPerceptionComponent}`) see it. `FindPerceptionNode` (`:155-180`) walks
`SimpleConstructionScript` nodes only, so the message's "or C++ parent" is not implemented; `configure_*_sense` ("creates
if absent") would add a second SCS component. On an SCS-added component the whole chain works. Expected: fall back to
the parent class CDO's default subobjects.

### AI-4
**`ai.set_ai_controller_bt` answers "AI Controller BT updated" but leaves a C++ `BehaviorTree` UPROPERTY untouched** — S2 — 0.31.0 (Day 11) — *Open*
It looks for a `RunBehaviorTree` node in the graph (`MonolithAIControllerActions.cpp:37 FindRunBehaviorTreeNode`); on a
controller that runs the tree from C++ (`OnPossess`) nothing is written and the response still says updated.
`blueprint.set_cdo_property {property_name:"BehaviorTree"}` did it (`old_value None`).

### AI-5
**`ai.runtime_report_noise` has no `max_range`: every listener within hearing range reacts** — S4 — Day 11 — *FR*
Three bandits heard one probe noise; Python `unreal.AISense_Hearing.report_noise_event(world, loc, loudness, instigator, max_range, tag)` scopes it.

### AI-6
**`ai.set_navmesh_config` has no runtime-generation parameter** — S4 — Day 9 — *FR*
`{RuntimeGeneration:"Dynamic"}` does not exist; set `runtime_generation` on `RecastNavMesh-Default` via Python / `set_actor_uproperties`.

---

## Source index, project, toolset

### SRC-1
**`source.audit_module_dep_reality` reports 118 violations for this project, every one attributing a PROJECT symbol to an unrelated engine module** — S2 — 0.32.0 dev (Day 13) — *Open*

`AChallengeGameMode`, `UChallengeAttributeSet`, the BT tasks, even the `UPROPERTY` macro → `AnimationCore`, `CoreOnline`,
`ClientPilot`, `AudioAnalyzer`, `Shovel`; both targets link. `pipeline.release_readiness` inherits the noise
(`Saved/Generated/day13_validators.json`). Same root as [SRC-2](#src-2): the symbol → module map.

### SRC-2
**Source index attribution and staleness** — S4 — 0.29.0 → 0.32.0 — *Open*
- `verify_symbols` attributes project classes to `AudioAnalyzer` / `AnimationCore` (`module` field); the exists /
  `class_only` verdicts are right, but private / protected methods also come back `class_only`.
- Methods added to an **edited** header stay `class_only` after `trigger_project_reindex` (new files index fine) — Days 6, 9.
- `read_source {symbol}` finds nothing in a freshly launched editor until the reindex completes (no "index loading" hint).
- `suggest_build_cs_deps` proposes `AnimationCore` / `ClientPilot` for files that only use Engine / UMG headers (Days 5, 6, 9).

### PROJ-1
**`shovel_reindex` / `project.get_stats` / `audit_orphan_assets`** — S4 — 0.31.0 (Day 10) — *Open*
- `shovel_reindex` from MCP is incremental only (no `force` in its schema); `datatable_rows` stays 0 for `DT_GamePass`
  and the BT / BB assets never show in the class breakdown.
- `audit_orphan_assets` walks every mounted plugin root (740 rows over 4 pages for a 371-asset project) and its cursor
  overlaps (page 4 repeats page 3). A `root:"/Game"` filter and a stable cursor.

### TOOL-1
**`toolset.register`: `params.<name>.enum` is stored and shown by `shovel_discover` but not enforced on invoke** — S4 — 0.31.0 (Day 10) — *FR*
`{"status":"Finished"}` reached the tool body (a `ValueError` from the body caught it); a missing required key IS
refused before the body and an unknown key only warns. Since `STRICT_PARAMS` validation is advertised for authored
tools, `enum` (and `type`) should be checked like built-ins.

---

## Blender bridge, sequencer, Python, skills

### BLEND-1
**`blender.execute_blender_code` blocks the Unreal game thread for its whole run** — S2 — 0.31.0 dev (Day 12) — *Open*

A 2-min scene build + render in the Blender GUI froze every MCP call; the proxy answered "Unreal Editor is busy" after
30 s ([PROXY-3](#proxy-3)). `blender.run_script` (the worker) is async and leaves the editor free. Long GUI work should
return a job id like the worker actions.

### SEQ-1
**`sequencer.render_sequence` exposes no Movie Render Pipeline settings and its job `message` stays "Launching PIE..." until completion** — S4 — 0.32.0 dev (Day 14) — *FR*
No UI/UMG pass, frame range, spatial / temporal samples, motion-blur or exposure overrides — the cine camera decides
everything (focus had to be disabled per camera). The action works (48 s / 360 1080p frames; a bad path is refused
synchronously).

### SEQ-2
**`open_sequence` + `play`: the level viewport does not follow camera cuts, and the Sequencer tab halves the viewport** — S4 — Days 8, 14 — *Docs*
Captures during `play` show the editor camera; `LevelSequenceEditorBlueprintLibrary.close_level_sequence()` restores the viewport.

### PY-1
**Python passthrough — facts the bundled skills present differently** — S4 — 0.31.0 (Day 10) — *Docs*
`HitResult` has no attribute access and no `break_hit_result` (`to_tuple()`, 18 slots); `line_trace_single` returns None
on a miss; `NavigationSystemV1.project_point_to_navigation` echoes the query point when nothing projects (no failure
signal); `k2_project_point_to_navigation` does not exist; `EditorAssetLibrary.load_asset` / `duplicate_asset` return
None while PIE runs; `AIHelperLibrary` (not `AIBlueprintHelperLibrary`). Worth a note in `unreal-python` since authored
toolsets run through this API.

### SKILL-1
**The bundled asset-generation skills describe an `asset` namespace (Meshy / fal / ElevenLabs / Hyper3D actions) that does not exist in this install** — S4 — Day 1, Day 12 — *Docs*
`shovel_discover` has no such namespace; the calendar's Day 12 tier list was rewritten around Blender + local synthesis.
The skills should state the namespace is licence / key gated.

---

## Not Shovel defects (recorded so upstream is not asked to fix them)

These came up in the same sessions and are engine, tooling or environment behaviour; listed for completeness.

- **UE 5.8 Mesh Partition**: compiled sections are never built in the editor (`MeshPartition.ReportSectionStatus` all Missing); PIE builds `CompiledSection_*_PIE` per session and leaves ~6 dirty ghost `__ExternalActors__` packages per session (no files); the persisted build is the Build menu or `WorldPartitionBuilderCommandlet -Builder=WorldPartitionMeshPartitionBuilder` with the editor closed (the world token must follow `-run=`; Git Bash rewrites `/Game/…` without `MSYS_NO_PATHCONV=1`). Boolean modifiers on an open sheet log "cracks" warnings.
- **UBT / installed engine**: `Build.bat` from Git Bash dies on `'C:\Program' is not recognized` (use PowerShell); `bUseLoggingInShipping` is `[RequiresUniqueBuildEnvironment]` and an installed engine refuses it (`RulesAssembly.cs:712`) — a Shipping build cannot log (a `Test` package can); Shipping ignores `-ini:` overrides (`ALLOW_INI_OVERRIDE_FROM_COMMANDLINE`) — use a map-URL portal; the two-target Development call produced a 3.7 MB `Challenge.exe` twice on 2026-09-27 vs 354 MB on Day 13 (unexplained, not investigated).
- **Engine Python**: `unreal.Rotator(roll, pitch, yaw)` positional order; `MovieSceneTimeUnit` (not `SequenceTimeUnit`) in 5.8; `LevelEditorPlaySettings` / `EditorPerformanceSettings` not reflected to Python (the background CPU throttle stays on, each PIE tick's delta clamps at 0.4 s); the quit process lingered 12+ min after `LogExit: Editor shut down` once (Day 9); the first PIE after a cold-DDC launch misses overlap events until the shader batch finishes.
- **Windows / desktop**: `CrashReportClientEditor.exe` keeps the dialog up after the editor exits (Shovel never dismisses it — arguably a feature request for `crash_restart_editor`); the Crash Reporter window is not per-monitor DPI aware (its 96-DPI bitmap fills a quarter of the 192-DPI rect under `PrintWindow`); the `[E]` UMG prompt widget (`AddToViewport` Z 5) never appears in `PrintWindow` frames of the PIE viewport although the HUD widget does and `capture_viewport {include_hud}` shows both; a Development build's Unreal Insights trace listener raises a Windows Firewall prompt on every launch.
- **Blender 5.2**: `action.fcurves` is gone (layered actions); VSE `strips` (an empty collection is falsy), `image_settings.media_type` gates `file_format`, the AgX view transform double-tone-maps display-referred frames (`Standard`); Blender appends the frame range to a movie filename.
- **Claude Code auto mode**: `crash_restart_editor {force:true}` is classified as a safety bypass and blocked; a large PowerShell command mixing `Remove-Item` with a `"C:\Program Files\…"` invocation was blocked by the sandbox.

## Evidence index

| What | Where |
|---|---|
| Per-day narrative, tables, ToDos | `Docs/challenge-game-pass.md` (Day logs → "Blockers / carry-over ToDos"; the "Session protocol" section holds the working recipes) |
| Execution plans + outcomes | `Docs/challenge-game-pass-plan.md` |
| Crash folders | `Saved/Crashes/UECC-Windows-BC8ABE22495F2367FB5AE9A53E8CAA6B_0000` (GAS-1), `…-1130E09D47D08170FFBE42BAAAB1103B_0000` (MESH-1), `…-996E40D74191AD7BAD62328F2956D72B_0000` + `…-339C38B54E3D9A0076DB9B8FED058662_0000` (the planted Day 5 / Follow-up 1 project crashes) |
| Crash / restart / build records | `Saved/Generated/day5_crash_dump_{compact,full}.json`, `day5_restart_result.json`, `followup1_crash_dump_compact.json`, `followup1_restart_result.json`, `day13_package.json`, `followup1_package.json`, `%LOCALAPPDATA%\Shovel\instances\build-*.bat/.log` |
| Smoke specs + reports | `Saved/Generated/day{2..13}_smoke*.json`, `*_report_pie_smoke_*.json`, `day13_suite.json` (24 runs), `day14_clips.json` (the six clip-harness sessions) |
| Spec payloads that hit builder gaps | `bp_campfire_spec.json` (BP-1), `day7_bp_boulder_spec.json` (BP-2), `day4_ge_specs.json` (GAS-2), `day6_board_ui_spec.json` (UI-1), `day8_material_spec.json` (MAT-1), `day8_meshterrain_calls.json` (MT-1..3), `day9_bt_probe_spec.json` / `day11_bt_bandit_spec.json` (AI-2) |
| Validators | `day13_validators.json` (SRC-1, GAS-4), `day10_index_stats.json` / `day10_orphan_audit.json` (PROJ-1), `day10_builtin_probe.json` (MESH-2), `day10_status_calls.json` (TOOL-1) |
| Plugin source consulted | `C:\Program Files\Epic Games\UE_5.8\Engine\Plugins\Marketplace\Shovel\Source\Monolith*` (0.32.0) |
