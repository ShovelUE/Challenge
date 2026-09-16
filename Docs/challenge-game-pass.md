# Challenge Game Pass — the board

One Claude Code session per calendar day of `x-content-calendar.md` (2026-09-05 → 2026-09-18). Every
session adds that day's demo to **one growing game**: third-person action in a foggy alpine valley
(river, GAS melee ability, health HUD, bandit camp with patrol → investigate → chase → melee AI, a
Mesh Partition cave, generated assets, a 30 s montage). This file is the single source of truth for
progress: **read it first, update it last.** Full payloads (smoke specs, BT spec, Blueprint spec) live
in the approved master plan `C:\Users\Daniel\.claude\plans\read-c-users-daniel-documents-unreal-pro-curried-harbor.md`.

## Board

| Day | Date | Post | Build goal | Status | Session | PIE tag | Clip |
|---|---|---|---|---|---|---|---|
| 1 | Sat 09-05 | #screenshotsaturday landscape | `L_Valley` (WP) + 2 km landscape sculpted/eroded/painted, grass, river, fog + sky | ✅ (painted layers fixed on Day 2) | 2026-09-15 | `Camp` | orbit sequence ready, not yet filmed |
| 2 | Sun 09-06 | poll (no media) | C++ framework, Manny character, Enhanced Input, GameMode with `challenge.StartTag`, startup map | ✅ | 2026-09-15 | `Camp` | n/a (no media day) |
| 3 | Mon 09-07 | Thread #1 | `BP_Campfire` from JSON spec + auto-layout, `verify_symbols` rejects a hallucinated call, PIE proof | ✅ | 2026-09-15 | `Camp` | graph build + PIE proof staged, not yet filmed |
| 4 | Tue 09-08 | PIE verification | `GA_MeleeAttack` + GEs, training dummy, `WBP_HUD` bound to attributes, `run_pie_smoke` typed assertions | ✅ | 2026-09-15 | `Camp` | smoke + PIE proof staged, not yet filmed |
| 5 | Wed 09-09 | crash fix | planted null deref → `crash_get_dump` → `.cpp` fix → `crash_restart_editor` → Live Coding → PIE clean | ✅ (tool restart refused — wrapper bug; manual relaunch) | 2026-09-16 | `Camp` | crash → dump → fix → Live Coding → smoke staged, not yet filmed |
| 6 | Thu 09-10 | newsjack (no media) | checkpoints, save system, `DT_GamePass` + in-game Game Pass board | 🔒 | | `Ford` | |
| 7 | Fri 09-11 | setup speed | `BP_Boulder` physics trap from spec in < 90 s | 🔒 | | `Boulder` | |
| 8 | Sat 09-12 | #screenshotsaturday mesh terrain | Mesh Partition crag with a boolean-carved cave, all 13 actions | 🔒 | | `Cave` | |
| 9 | Sun 09-13 | builder's note (no media) | `AChallengeAIController` + BT tasks, navmesh via async job, audio foundation | 🔒 | | `Camp` | |
| 10 | Mon 09-14 | Thread #2 | `toolset.register` two custom Python MCP tools, python passthrough census | 🔒 | | `Camp` | |
| 11 | Tue 09-15 | Game AI | `BT_Bandit` from spec (patrol → investigate → chase → melee), perception, bandit camp, PIE proof | 🔒 | | `EnemyCamp` | |
| 12 | Wed 09-16 | asset generation | Blender concept render, rigged NPC, TTS voice line, synthesized SFX + music — imported and used | 🔒 | | `Campfire` | |
| 13 | Thu 09-17 | objections (no media) | validators, regression smoke suite, packaged Windows build | 🔒 | | `Camp` | |
| 14 | Fri 09-18 | wrap | 4 shots (orbit, ability + HUD, chase, cave) rendered and cut into a 30 s mp4 | 🔒 | | `Camp` | |

Status: 🔒 locked · 🔄 in progress · ✅ done · ⚠️ blocked

## Session protocol

**Start**
1. Read this file (board, the day's brief, the previous day's log and carry-over ToDos).
2. `shovel_status` — editor up, licence valid (the licence showed "valid until 2026-09-15"; stop and tell the user if it lapsed).
3. Open `/Game/Challenge/Maps/L_Valley`; re-run the previous day's smoke session to catch regressions.
4. Flip the day's board row to 🔄.

**Build**
- C++ first, in one batch, then the C++ cycle (below); content work after the editor is back.
- Never remove `VRM4U` from `Challenge.uproject` (see `BugReport-Shovel-MonolithBABridge-VRM4U.md`).
- Stop PIE before any landscape / foliage / meshterrain edit.

**End**
1. `editor.save_packages` → `editor.validate_map`.
2. One `editor.run_pie_smoke` with the day's `expect` list (`stages.pre_pie.console ["challenge.StartTag <Tag>"]` from Day 2 on); paste the expectations table into the day log.
3. `editor.run_console_command "challenge.StartTag <Tag>"` → `editor.start_pie` and leave it running → `editor.capture_viewport` (check `capture_validity.captured_ok`).
4. Write the day log (deliverables, actions used per namespace, verification, clip notes, blockers), flip the row to ✅, list carry-over ToDos.

**The C++ cycle** (Days 2, 5-prep, 6, 9)
1. Batch all header / .cpp / `Build.cs` / `.uproject` edits; `source.lint_header`, `source.suggest_build_cs_deps`.
2. `editor.stop_pie` → `editor.save_packages` until clean.
3. Quit the editor with `python_query.execute_script` running `import unreal; unreal.SystemLibrary.quit_editor()` (a transport error means it worked). Fallback: PowerShell `(Get-Process UnrealEditor).CloseMainWindow()`. Never force-kill unless hung.
4. `mcp__shovel__build_run {}` (never call Build.bat directly). **On this machine `build_status` never reaches `succeeded`** (Day 5 finding: the proxy wrapper runs `Build.bat` without `call`, so its exit-code file is never written and the task flips to `failed` after ~8–10 min): watch `%LOCALAPPDATA%\UnrealBuildTool\Log.txt` for `Result: Succeeded` + the action list and check the `Binaries/Win64/UnrealEditor-Challenge.dll` timestamp instead.
5. Relaunch **detached** from PowerShell with `Start-Process` on `C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe` passing the `.uproject` path as the argument. The shell returns immediately; UE is not a child of the tool call.
6. Poll `shovel_status` until `server_running` → `source.trigger_project_reindex`.
`.cpp`-body-only edits use `editor.trigger_build {wait:false}` + poll `editor.get_compile_output` until `compiling:false` (Live Coding; `wait:true` can exceed the proxy's 30 s forward timeout). A Live Coding patch dies with the editor — bake it with a UBT cycle before the session ends. Plugin-list-only edits use `editor.restart`.

**After a crash** (Day 5): only the proxy-local tools answer — `crash_get_dump {compact:true}` (gate fields: `has_fresh_dump`, `known_issue`, `crash_origin`, `top_module`, `allow_restart_on_crash`), then `{compact:false}` for the stack + `CrashContext.runtime-xml`; read/edit the source locally; `crash_restart_editor {}` is refused here by its build-health gate (the `build_run` wrapper bug above) and `force:true` needs a user-approved permission rule → relaunch detached with `Start-Process`, poll `/health`, reload the tool schemas via ToolSearch, `trigger_build {wait:false}` + `get_compile_output` (`patch_applied:true`), smoke. The CrashReportClient dialog is never dismissed by Shovel; close it with `Stop-Process CrashReportClientEditor` when done.

## Shared geography (cm) — every day uses these numbers

Landscape 2016×2016 quads (2.016 km) centred on the origin, placed at (−100800, −100800); quad → world:
`world = −100800 + 100·quad`. Valley axis along **X**; river along the X axis, `|y| ≤ 1200`, bed Z ≈ −600,
water surface Z −300; floor `|y| < 15000`; walls rise to ~150 m by `|y| = 80000` (peaks ~176 m).

| Landmark | Location (x, y, z) | Facing | PlayerStart tag (day) |
|---|---|---|---|
| Trailhead camp, south bank | (0, −4000, 200) | +Y toward the river | `Camp` (1) |
| Training dummy | (0, −3750, 0), faces the camp | | |
| Campfire · NPC · concept board · music | (−3000, −3000) flattened pad | | `Campfire` (−3000, −4500) yaw 90 (5, 12) |
| Ford (shallow crossing) | (0, 0) flattened to Z −150; checkpoint (0, −2000) | | `Ford` (0, −2500) yaw 90 (6) |
| Boulder slope | (6000, −16000) south wall foot | | `Boulder` (6000, −12000) yaw −90 (7) |
| Bandit camp, north bank | (6000, 6000); patrol points (5400, 6000) / (6600, 6000) | | `EnemyCamp` (6000, 2500) yaw 90 (6, 11) |
| Cave crag (Mesh Terrain) | (12000, 14000); mouth (12000, 11200); chamber (13000, 14100) | | `Cave` (12000, 10600, 150) yaw 90 (8) |
| Nav bounds | centre (6000, 5000), extent (9000, 10000, 1500) | | (9) |
| Cine cameras | `Cam_Orbit`, `Cam_Campfire`, `Cam_Chase`, `Cam_Cave` | | (1, 8, 14) |

## Day briefs

### Day 1 — landscape
Pre-flight: `import.from_ambientcg` Grass005/Rock030/Snow006/Gravel023; `import.from_polyhaven` grass_bermuda_01/moon_rock_02/pine_sapling_small; simplify the grass to ~1.5k tris (`mesh.create_handle` → `mesh_simplify` → `save_handle /Game/Challenge/Foliage/SM_GrassClump`); `landscape.create_grass_type GT_Valley` + `add_grass_variety`; landscape material `M_Valley` (`material.build_material_graph {asset_path, graph_spec}` — slope/height auto-blend + `LandscapeLayerWeight` overrides + `LandscapeGrassOutput`); `M_River` translucent; heightmap `Scripts/gen_valley_heightmap.py` → `Saved/Generated/valley_2017.r16`.
Filmed: new WP map via Python `LevelEditorSubsystem.new_level(path, True)` → `landscape.create_landscape {size_quads 2016², component_size {63, 2}, location (−100800, −100800, 0), material M_Valley}` → `import_heightmap` → `erode_heightmap` ×8 → `smooth_heightmap` floor → `flatten_heightmap` pads (camp quad (1008, 968), campfire (978, 978), ford (1008, 1008) → −150) → `create_layer_info` ×4 → `paint_weight_layer` rects (Grass y 830–1186, Snow y 0–180 & 1836–2016, Riverbed y 992–1024) → foliage `FT_Pine` on the Grass layer, `FT_Rock` along the banks → `set_landscape_nanite` → river plane → sky rig (Sun, SkyAtmosphere, SkyLight, ExponentialHeightFog, VolumetricCloud, PPV) → `author_map_settings` PS_Camp → save. Set `EditorStartupMap`/`GameDefaultMap` in `DefaultEngine.ini`. Orbit script for the clip. End: PIE at `Camp` (engine default pawn).

### Day 2 — framework
Generators (`gas.bootstrap_gas_foundation`, `gas.create_attribute_set {mode:"cpp"}`) → all framework C++ (`Core/`, `GAS/`, `Interaction/`, `Characters/` — see the plan's class table), `Build.cs` deps (GameplayAbilities, GameplayTags, GameplayTasks, AIModule, UMG, NavigationSystem; private Slate, SlateCore), `.uproject` `GameplayAbilities`, `DefaultEngine.ini` `GlobalDefaultGameMode` + `GameInstanceClass`, `DefaultGame.ini` AbilitySystemGlobals → C++ cycle; copy `Templates\TemplateResources\High\{Characters,Input,LevelPrototyping}\Content` into `Content\Characters`, `Content\Input`, `Content\LevelPrototyping` while the editor is down → BP_ChallengeGameMode / PlayerController / Character (SKM_Manny_Simple, ABP_Unarmed, offset (0,0,−96) yaw −90), IA_Interact (E) / IA_Attack (LMB) / IA_ToggleBoard (Tab) in `IMC_Challenge`, PC `DefaultMappingContexts` → `author_map_settings` game-mode override, `PlayerStartTag=Camp` → export one hand-built BP graph to learn the spec vocabulary. End: smoke (W held → `vel.len gt 50 ever`), PIE at `Camp`.

### Day 3 — Blueprint from spec
`blueprint.create_blueprint BP_Campfire parent ChallengeInteractableActor` → `build_blueprint_from_spec` (heal-over-time on overlap via `ApplyHealth`; full spec in the plan — **reconcile it with `shovel_discover blueprint build_blueprint_from_spec` first; the export vocabulary captured on Day 2 uses node `class:"K2Node_*"`, lowercase exec pins `execute`/`then`, and connections `{from_node, from_pin, to_node, to_pin}`, see `Saved/Generated/bp_spec_probe.json`**) → `auto_layout {formatter:"shovel"}` → `compile_blueprint` → place at (−3000, −3000). On camera: `source.verify_symbols ["AChallengeCharacterBase::ApplyHealth", "AChallengeCharacterBase::RestoreFullHealth", "UKismetSystemLibrary::K2_SetTimer"]` — the second is rejected (`class_only`). End: smoke (probe damages the player at t=1, walk to the campfire, `player_hp gt 60 final`), PIE at `Camp`.

### Day 4 — PIE verification (assets only)
`gas.build_effect_from_spec` GE_Damage_Melee (Health −25) / GE_Cost_Stamina (−10) / GE_Damage_Bandit (−10) → `create_gameplay_cue_notify GCN_Attack_Impact` + `link_cue_to_effect` → `build_ability_from_spec GA_MeleeAttack {parent_class:"ChallengeMeleeAbility", tag Ability.Attack.Melee, cost GE_Cost_Stamina}` + `set_cdo_property DamageEffect` → `grant_ability_to_pawn` → `BP_TrainingDummy` (parent ChallengeEnemyCharacter, `AutoPossessAI: Disabled`) at (0, −3750) → `WBP_HUD` (`create_hud_element health_bar`, `HealthText`/`StaminaText` TextBlocks set `IsVariable`, `bind_widget_to_attribute` ×3) → PC CDO `HUDWidgetClass`. Smoke (full JSON in the plan, **with two Day 2 corrections: gas attributes are addressed as `ChallengeAttributeSet.Health` (no `U` prefix), and keyboard `input_events` do not reach Enhanced Input in the backgrounded editor — fire the attack with an `input_events` `click` at the viewport centre (a click triggered `DoAttack` on Day 2) or a `probe_scripts` python call to `do_attack()`; run the smoke without the `map` param**): sample `dummy_hp`/`player_hp`/`stamina` (gas), `vel` (property); attack at 1 s; python probe prints `CHALLENGE_HUD health_text=100 stamina_text=90` as `must_present`; expect dummy 100 → `becomes_within value 75 in 2 s (the op takes `value`, not `to`)` → `eq 75 final`, player 100 always, stamina 90 final, `no_error`. Place the dummy with `bIsSpatiallyLoaded=false` so the sampler resolves it. End: PIE at `Camp`.

### Day 5 — crash fix
Prep C++ cycle: `UChallengeInteractionComponent` with `ShowPrompt` dereferencing an unset `PromptWidget` (bug is real: `PromptWidgetClass` never assigned on the BP); console command `Challenge.ShowPromptTest`. Rehearse off camera (`crash_origin` must be `game`). Save everything. Take: PIE → walk into the campfire sphere → crash → `crash_get_dump {compact:true}` (has_fresh_dump, known_issue empty, origin game) → `crash_get_dump` full stack → `source.read_source` → `.cpp`-only null guard → `crash_restart_editor` → `editor.trigger_build {wait:true}` (Live Coding) → smoke (`InteractionComponent.bPromptVisible becomes_true_within 3`, `no_error`). End: PIE at `Camp`, prompt shows, no crash.

### Day 6 — checkpoints, save, Game Pass board
`ui.scaffold_save_game` / `scaffold_save_subsystem`, `AChallengeCheckpoint`, `FChallengeGamePassRow`, GameMode `SetActiveCheckpoint`/`RespawnPlayer`, PC `ToggleGamePassBoard` → C++ cycle → `blueprint.create_data_table DT_GamePass` (14 rows = this board) → `ui.build_ui_from_spec WBP_GamePassBoard` → `BP_GamePassBoard` at the camp, `BP_Checkpoint` at Ford (0, −2000), EnemyCamp (6000, 2500), Cave (12000, 10600) + PlayerStarts `Ford`/`EnemyCamp`/`Cave`. End: smoke (E at Ford → `game_mode.ActiveCheckpointTag eq "Ford"`), PIE at `Ford`. **Also in the C++ cycle (from Day 4):** `UI/ChallengeHUDWidget` (`UChallengeHUDWidget : UUserWidget`, `BindWidget` `Health_Bar`, `Stamina_Bar`, `HealthText`, `StaminaText`; `NativeConstruct` subscribes to the owning pawn's ASC `GetGameplayAttributeValueChangeDelegate` for Health/MaxHealth/Stamina/MaxStamina and pushes the initial values) → `blueprint.reparent_blueprint WBP_HUD` → `gas.clear_widget_attribute_bindings` (Shovel's binding extension lives in the editor-only `MonolithGAS` module and cannot ship in the Day 13 package) → re-run the Day 4 smoke. **From Day 5:** Live Coding is on (starts hidden at launch); `build_run` never reports `succeeded` (watch UBT's Log.txt); new PlayerStarts via `author_map_settings {player_starts}` + `set_actor_uproperties {PlayerStartTag}` (WP puts them in `__ExternalActors__`); the interaction prompt (`UChallengeInteractionComponent`, `WBP_Prompt`) shows for any `IChallengeInteractable`, so `AChallengeCheckpoint` gets a prompt for free by returning its `Prompt`.

### Day 7 — 90-second Blueprint
`BP_Boulder` from spec (sphere mesh + box trigger; overlap → `SetSimulatePhysics` + `AddImpulse`; hit → `ApplyHealth(-30)` + `MakeNoise`), `auto_layout`, placed at (6000, −16000); stopwatch time recorded here. End: smoke (`player_hp lt 100 ever`), PIE at `Boulder`.

### Day 8 — Mesh Partition cave
`.uproject` + `MeshPartition` (+ `MeshTerrainMode` editor-only) → `editor.restart`; `M_RockTriplanar`; tunnel `mesh.create_pipe_network` → `SM_CaveTunnel`. Filmed: `meshterrain.create_terrain CragTerrain {8000², 161², at (12000, 14000, 5)}` → `create_definition MPD_Crag` → `set_terrain_definition` → `add_modifier` boolean Union sphere (30, 22, 14) at Z 500 → tessellate → boolean Subtract tunnel + chamber sphere (13000, 14100, 260) → noise → remesh → `rebuild_terrain` → `list_modifiers` → tune with `set_modifier_params`/`set_modifier_priority`/`remove_modifier` → raycast collision proof → PlayerStart `Cave` → nav bounds → `LS_CaveFly` flythrough. End: smoke (W held; `pz.z gt -150 always`, `pz.y gt 12000 final`), PIE at `Cave`.

### Day 9 — AI controller, navmesh, audio
C++ `AChallengeAIController` (perception → blackboard), `BTTask_ChallengeMeleeAttack`, `BTTask_ChallengeNextPatrolPoint`, PC `AmbientMusic` → C++ cycle → `ai.set_navmesh_config Dynamic`, nav bounds, `editor.rebuild_navigation` polled via `shovel_get_async_job`, `ai.test_path` → sound classes / submix / attenuation, wind + river ambient MetaSounds, `bind_sound_to_perception`. End: smoke (`validate_map.nav_built`), PIE at `Camp`.

### Day 10 — custom tools
`toolset.register challenge_snap_to_ground` and `challenge_gamepass_set_status` (persist to `Content/Python/ShovelToolsets/`) → asset census via `python.execute_script` → `shovel_reindex`, `project.audit_orphan_assets` → place camp props with the new tool. End: PIE at `Camp`.

### Day 11 — Game AI (assets only)
`BP_Bandit` (parent ChallengeEnemyCharacter, `MI_Bandit_Red`), `GA_BanditStrike` → `ai.create_blackboard BB_Bandit` + keys (TargetActor, LastKnownLocation, NoiseLocation, PatrolLocation, bHasNoise, bCanSeePlayer, PatrolIndex, State) → probe `create_bt_from_template patrol` + `export_bt_spec` for key spelling → `build_behavior_tree_from_spec BT_Bandit` (Selector: Melee | Chase | Investigate | Patrol; branches write `State`) → `AIC_Bandit` (parent ChallengeAIController) `set_ai_controller_bt`, `configure_sight_sense`/`configure_hearing_sense`, `set_pawn_ai_controller_class`, `set_ai_team 2` → camp at (6000, 6000): TargetPoints + 3 bandits with `PatrolPoints` → validate/lint/diagram. Smoke (14 s, `StartTag EnemyCamp`, W 1–5 s): `state eq Patrol initial`, `aggro becomes_within set 6 s`, `before(sees→true, state→Chase, 2 s)`, `state eq Chase/Melee ever`, `player_hp lt 100 ever + final`, `no_error`. End: PIE at `EnemyCamp`.

### Day 12 — assets (needs Blender open with the MCP addon)
Concept art: Blender render (PolyHaven HDRI + scene) → `editor.import_texture T_Concept_Valley` → `M_ConceptBoard` on a plane at the campfire. Character: Hyper3D text-to-3D (key) → Poly Pizza / Sketchfab CC0 → VRM; auto-rig in Blender (`ARMATURE_AUTO`), procedural walk, FBX → `mesh.import_mesh {import_as_skeletal, import_animations}` → `NPC_Ranger` at (−3000, −2700). Audio: `Scripts/tts_line.ps1` (System.Speech) + `Scripts/synth_audio.py` (stdlib WAV: whoosh, hit, chime, 24 s theme) → `ui.import_sound_from_bytes` / `AssetImportTask` → MetaSound wrappers → `AmbientSound` music at the campfire, trigger + voice line, whoosh on the attack cue. Copy must say what really happened. `PS_Campfire` (tag `Campfire`) exists since Day 5. End: PIE at `Campfire`.

### Day 13 — polish + package
`validate_map`, `list_errored_blueprints`, `gas.validate_gas_setup`, `input.validate_input_mappings`, `ai.batch_validate_ai_assets`, `source.audit_module_dep_reality`, `pipeline.release_readiness`, re-run Day 3/4/7/8/11 smokes, `+MapsToCook`, `build_package Development` → run the staged exe. End: PIE at `Camp`.

### Day 14 — montage
`render_sequence LS_ValleyOrbit` + `LS_CaveFly` (MRP PNGs), `capture_pie_movement_clip` for ability + HUD and the chase (`include_ui`), `Scripts/montage_blender.py` headless VSE → `Saved/Renders/Shovel_TwoWeeks_30s.mp4`. End: `LS_Wrap` play, then PIE at `Camp`.

## Day logs

### Day 1 — landscape (2026-09-15)

**Deliverables**
- Map `/Game/Challenge/Maps/L_Valley` (World Partition, created via Python `LevelEditorSubsystem.new_level(path, True)`); `DefaultEngine.ini` now points `EditorStartupMap` and `GameDefaultMap` at it.
- Landscape actor `Landscape`: 2016×2016 quads, 256 components (63×2), at (−100800, −100800, 0), Nanite on, material `M_Valley`, edit layer `Layer`.
- Heightmap: `Scripts/gen_valley_heightmap.py` → `Saved/Generated/valley_2017.r16` (floor |y| < 150 m, walls to 150 m by |y| = 500 m, peaks 183 m, 6 m river channel, closed ends). Imported twice (second pass steepened the walls).
- Materials: `/Game/Challenge/Landscape/M_Valley` (40 nodes: AmbientCG Grass005/Rock030/Snow006/Gravel023, slope mask rock at normal.z < 0.82, snow above 100 m, `LandscapeLayerWeight` overrides Riverbed/Snow/Grass/Rock, `LandscapeGrassOutput` → `GT_Valley`); `/Game/Challenge/Materials/M_River` (translucent); `/Game/Challenge/Foliage/M_GrassCard` and `M_PineTwig` (masked two-sided foliage, opacity from luminance because the JPG imports have no alpha); `M_GrassBlade` (unused, opaque).
- Layer infos `LI_Grass`, `LI_Rock`, `LI_Snow`, `LI_Riverbed`; grass type `GT_Valley` (card `grass_bermuda_01_medium_c`, density 180 per 10 m², scale 4–6.5).
- Foliage types `FT_Pine` (`pine_sapling_small_a`, scale 4–7) and `FT_Rock` (`moon_rock_02_2k`, scale 4–12); ~3000 pines in the bands |y| 25–300 m, ~560 boulders along the banks.
- Sky rig (folder `Challenge/Sky`): `Sun` (10 lux, 5200 K, atmosphere sun, cloud shadows), `SkyAtmosphere`, `SkyLight` (movable, real-time capture), `HeightFog` (density 0.025, falloff 0.45, volumetric), `Clouds`, `PPV_Global` (histogram exposure, bias 0.3). `RiverSurface` plane at Z −300 (2020 × 26 m). `PS_Camp` at (0, −4000, 200) yaw 90.
- Cinematic `/Game/Challenge/Cinematics/LS_ValleyOrbit` (12 s, `Cam_Orbit`, 300° orbit around (0, −2000) at r 90 m / h 35 m, camera cut at 0).
- Imports: `/Game/Imported/AmbientCG/{Grass005,Rock030,Snow006,Gravel023}` (MIC + 5 maps each), `/Game/Imported/PolyHaven/{grass_bermuda_01_2k,moon_rock_02_2k,pine_sapling_small_2k}`.
- `source.trigger_reindex` started (engine + project) for Day 3's `verify_symbols`.

**Shovel actions used** — landscape 13 distinct of 34 (`create_landscape`, `get_landscape_info`, `set_landscape_material`, `import_heightmap` ×2, `erode_heightmap` ×16, `smooth_heightmap` ×2, `flatten_heightmap` ×6, `create_layer_info` ×4, `paint_weight_layer` ×5, `create_grass_type`, `add_grass_variety`, `set_landscape_nanite`); material 9 (`create_material` ×5, `build_material_graph` ×5, `set_expression_property` ×4, `recompile_material`, `validate_material`, `get_texture_properties`, `get_material_properties`, `preview_texture`, `render_preview`); mesh 6; foliage 2 (`create_foliage_type` ×2, `scatter_foliage_rect` ×8); import 2 (×7 assets); editor 11; sequencer 2; python 18 scripts.

**Verification** — screenshots in `Saved/Screenshots/Challenge/day1_01…11*.png` (heightmap overview, camp view before/after material fix, foliage, rim overview, valley floor, PIE at the camp). PIE started at `PS_Camp` with the engine default pawn (no game mode yet) and left running; `day1_11_pie_camp.png` shows grass tufts, boulders, pines, the river bank and the fogged north wall with snow on the ridge.

**Clip notes** — film the action list above as the "one sentence" sequence (4× speed-up), then `sequencer.open_sequence` + `play` on `LS_ValleyOrbit` for the orbit. Best stills: valley floor looking north from (−2500, −9500, 650) yaw 80; rim overview from (−20000, −75000, 26000) pitch −14 yaw 75.

**Blockers / carry-over ToDos**
1. ~~**Shovel bug** — `landscape.paint_weight_layer` never registers the layer info as a target layer~~ **Closed on Day 2**: `UChallengeLandscapeTools::RegisterTargetLayers` (→ `ULandscapeInfo::CreateTargetLayerSettingsFor`) registered Grass/Rock/Snow/Riverbed; layers re-painted, test Rock rect cleared, `scatter_foliage_on_layer` works. The Shovel-side bug report stands.
2. Grass cards are hard to see at distance; re-tune density/scale. The painted Grass override (weight 1) now renders as flat bright green — consider re-painting at alpha 0.6 so the auto-blend shows through.
3. PolyHaven glTF imports arrive as JPG (alpha lost) — any new plant needs a luminance-masked material like `M_PineTwig`.
4. Long game-thread stalls (WP save, map reload) make the proxy report "editor not running"; the editor is fine. Wait and re-poll `shovel_status` instead of relaunching.
5. ~~Clear pines within 15 m of the camp pad~~ **Closed on Day 2** (34 instances removed around the camp and campfire pads).
6. ~~Set the World Partition runtime loading range~~ **Closed on Day 2**: PlayerStarts are non-spatial already; the convention is `bIsSpatiallyLoaded=false` on every gameplay actor a smoke samples (dummy, bandits).

### Day 2 — framework (2026-09-15)

**Deliverables**
- C++ module `Source/Challenge/` (C++23 style, `TObjectPtr`, private functions last, ToDo comments kept), 32 files, built once with UnrealBuildTool (`ChallengeEditor Win64 Development`, 23 s):
  - `Challenge.h/.cpp` — `LogChallenge`; `ChallengeGameplayTags.h/.cpp` — native tags `Ability.Attack.Melee`, `Effect.Damage`, `Effect.Heal`, `State.Dead`, `Team.Player`, `Team.Bandit`, `GameplayCue.Attack.Impact`.
  - `Core/ChallengeGameInstance` (guarded GAS `InitGlobalData`), `Core/ChallengeGameMode` (`challenge.StartTag` console variable → `ChoosePlayerStart_Implementation` picks the `APlayerStart` with that `PlayerStartTag`; empty = engine default so "Play From Here" still works), `Core/ChallengePlayerController` (`DefaultMappingContexts` added in `SetupInputComponent`, `HUDWidgetClass` created on possess, `ToggleGamePassBoard` stub).
  - `GAS/ChallengeAbilitySystemGlobals`, `GAS/ChallengeAbilitySystemComponent` (`StartupAbilities`/`StartupEffects`, `GrantStartup`), `GAS/ChallengeAttributeSet` (Health/MaxHealth/Stamina/MaxStamina/AttackPower, `ATTRIBUTE_ACCESSORS_BASIC`, clamps, rep-notifies), `GAS/ChallengeMeleeAbility` (commit → avatar `PerformMeleeSweep` → end; asset tag `Ability.Attack.Melee`, blocked by `State.Dead`).
  - `Interaction/ChallengeInteractable` (interface: `Interact(InstigatorActor)`, `GetInteractPrompt`), `Interaction/ChallengeInteractableActor` (`Mesh` root + 250 cm `InteractionSphere` overlapping pawns, `Prompt`, `OnInteracted`).
  - `Characters/ChallengeCharacterBase` (ASC + attribute set, `InitAbilityActorInfo` in `PossessedBy` and `BeginPlay`, `ApplyHealth`, `GetHealth`, `GetMaxHealth`, `IsDead`, `PerformMeleeSweep(Range, Radius, Damage, DamageEffect)`, health-zero → `OnDeath` + `OnDied`, 0.4 s footstep `ReportNoiseEvent`), `Characters/ChallengePlayerCharacter` (template camera/movement values, Manny offset (0,0,−96) yaw −90 in C++, stimuli source for Sight + Hearing, `MoveAction/LookAction/MouseLookAction/JumpAction/InteractAction/AttackAction/ToggleBoardAction`, public `DoMove/DoLook/DoJumpStart/DoJumpEnd/DoInteract/DoAttack/DoToggleBoard`), `Characters/ChallengeEnemyCharacter` (`AutoPossessAI`, `MeleeRange/Radius/Damage`, `PatrolPoints`, `DoMeleeAttack`, `GetNextPatrolPoint`).
  - `Editor/ChallengeLandscapeTools` — `RegisterTargetLayers`, `GetRegisteredTargetLayers`, `ForceLayersFullUpdate` (bodies `WITH_EDITOR`, Python-callable).
  - `Challenge.Build.cs`: `PublicIncludePaths.Add(ModuleDirectory)` (5.8 flat modules need it), Public `Core, CoreUObject, Engine, InputCore, EnhancedInput, GameplayAbilities, GameplayTags, GameplayTasks, AIModule, UMG, NavigationSystem`; Private `Slate, SlateCore, PhysicsCore, Landscape`. `Challenge.uproject`: `GameplayAbilities` plugin + `AdditionalDependencies`.
  - `DefaultEngine.ini`: `GlobalDefaultGameMode=/Script/Challenge.ChallengeGameMode`, `GameInstanceClass=/Script/Challenge.ChallengeGameInstance`. `DefaultGame.ini`: `[/Script/GameplayAbilities.GameplayAbilitiesDeveloperSettings] AbilitySystemGlobalsClassName=/Script/Challenge.ChallengeAbilitySystemGlobals` (the 5.8 section; the old `AbilitySystemGlobals` section is deprecated).
- Template packs copied verbatim (166 files, 128 MB): `Content/Characters` (Manny/Quinn, `ABP_Unarmed`), `Content/Input` (`IMC_Default`, `IMC_MouseLook`, `IA_Move/Look/MouseLook/Jump`), `Content/LevelPrototyping`.
- Input: `/Game/Challenge/Input/IA_Interact` (E), `IA_Attack` (LeftMouseButton), `IA_ToggleBoard` (Tab) in `IMC_Challenge`; `validate_input_mappings` clean across all three contexts.
- Blueprints: `/Game/Challenge/Core/BP_ChallengeGameMode` (DefaultPawnClass/PlayerControllerClass → the BPs), `/Game/Challenge/Core/BP_ChallengePlayerController` (`DefaultMappingContexts` = IMC_Default, IMC_MouseLook, IMC_Challenge), `/Game/Challenge/Characters/Player/BP_ChallengeCharacter` (`SKM_Manny_Simple`, AnimClass `ABP_Unarmed`, the seven action refs). All compile clean.
- Map: World Settings game mode override → `BP_ChallengeGameMode`; `PS_Camp.PlayerStartTag=Camp`; foliage cleared on the camp (r 20 m) and campfire (r 15 m) pads (34 instances); target layers Grass/Rock/Snow/Riverbed registered, Rock cleared, Grass (y 830–1186) / Snow (y 0–180, 1836–2016) / Riverbed (y 992–1024) re-painted, `get_landscape_info.weight_layers` lists all four, `scatter_foliage_on_layer` dry run places 173 pines on Grass.
- Spec vocabulary probe: `Saved/Generated/bp_spec_probe.json` (export of a scratch BP, deleted afterwards).
- Screenshots: `Saved/Screenshots/Challenge/day2_01_ford_layers.png` (gravel riverbed strip + ridge snow from the painted layers), `day2_02_pie_camp.png` (PIE, Manny at the camp).

**Shovel actions used** — gas 3 (`bootstrap_gas_foundation`, `create_attribute_set`, `get_attribute_value`); source 4 (`lint_header` ×14, `suggest_build_cs_deps` ×4, `verify_symbols` ×3, `trigger_project_reindex`); input 5 (`create_action` ×3, `create_mapping_context`, `add_key_mapping` ×3, `validate_input_mappings`, `get_context`); blueprint 11 (`create_blueprint` ×4, `set_component_property`, `set_anim_class`, `set_cdo_property` ×10, `compile_blueprint` ×4, `add_node` ×3, `add_variable`, `connect_pins` ×2, `set_pin_default` ×2, `export_graph`); editor 14 (`stop_pie`, `list_dirty_packages`, `save_packages`, `author_map_settings`, `set_actor_uproperties`, `move_camera`, `look_at`, `capture_viewport` ×2, `validate_map`, `list_errored_blueprints`, `run_pie_smoke` ×3, `poll_pie_smoke`, `run_console_command`, `start_pie`); landscape 3 (`get_landscape_info` ×3, `clear_weight_layer`, `paint_weight_layer` ×4); foliage 2 (`remove_foliage_in_radius` ×4, `scatter_foliage_on_layer`); pie 4 (`key_down`, `key_up`, `click`, `inject_input_action`); project 1 (`cleanup_generated_assets`); python 14 scripts. The compile ran through `Engine\Build\BatchFiles\Build.bat` because the Shovel proxy dropped when the editor quit (`build_run` was unavailable for ~1 min).

**Verification** — `run_pie_smoke` session `pie_smoke_3_110559` (marker `CHALLENGE_DAY2`, 6 s, `pre_pie.console ["challenge.StartTag Camp"]`, movement driven by a `probe_scripts` Python tick callback calling the public `do_move(0, 1)` for 3 s):

| id | op | var | expected | observed | PASS/FAIL |
|---|---|---|---|---|---|
| spawned_at_camp_min | gte initial | pos.y | ≥ −4400 | −3976.9 | PASS |
| spawned_at_camp_max | lte initial | pos.y | ≤ −3600 | −3976.9 | PASS |
| walked | gt ever | vel.len | > 50 | max 500.0 | PASS |
| moved_north | gt final | pos.y | > −3800 | −2535.0 | PASS |
| attributes_live | eq always | hp (`ChallengeAttributeSet.Health`) | 100 | 100 (55 reads) | PASS |
| clean_log | no_error | — | — | no harness error | PASS |

`ok:true`, `log_ok:true`, `sample_ok:true`, `expectations_ok:true`, `stable_ok:true`; 216 samples; `spd` (ABP_Unarmed `GroundSpeed`, root `anim`) peaked at 500; runtime identity `BP_ChallengeCharacter_C` with `ABP_Unarmed_C`. Log proof: `challenge.StartTag=Camp -> spawning at PlayerStart…`, `3 mapping contexts registered`. `validate_map`: compile clean, game mode + default pawn resolved (nav not built — expected until Day 9). `verify_symbols`: `AChallengeCharacterBase::ApplyHealth` confirmed, `RestoreFullHealth` class_only (the Day 3 rejection rehearsed), `UChallengeLandscapeTools::RegisterTargetLayers` confirmed.

**Clip notes** — no media day. Reusable later: Manny walking north from the camp at 500 cm/s (Day 14 shot 2), the ford view from (−1500, −2500, 700) looking at (0, 0, −150).

**Blockers / carry-over ToDos**
1. **Shovel finding** — keyboard injection (`run_pie_smoke input_events` key events, `pie.key_down`) never reaches Enhanced Input while the editor is backgrounded (`focus_lost:true`), even after a `pie.click` on the viewport; `pie.click` (game input) and `pie.inject_input_action` do work (a click fired `DoAttack`, an injected `IA_Move [0,1]` walked the pawn at 500 cm/s). Drive movement in smokes with Python `do_move` on a slate post-tick callback (as above) or `inject_input_action`; use `click` for LMB.
2. **Shovel generators** — `gas.bootstrap_gas_foundation` emitted a globals class deriving from an absent ComboGraph class, wrote no ini line (claimed success) and targets the deprecated ini section; `gas.create_attribute_set {mode:"cpp"}` emitted misspelled `GAMEPLAY_ATTRIBUTE_*` macros. Both outputs were rewritten by hand. It also left an empty `Content/GAS` folder — delete it when convenient.
3. GAS sampler / `get_attribute_value` address attributes as `ChallengeAttributeSet.Health` (no `U`); the Day 4 spec is corrected above.
4. `run_pie_smoke` with a `map` param on the already-open WP map reloads it (~70 s), which drops the proxy response; omit `map`.
5. Day 5 prep: confirm the Shovel plugin setting `Allow Restart On Crash` (required by `crash_restart_editor`) before the take.
6. Grass tuning (Day 1 ToDo 2) still open; the flat green Grass override could be re-painted at alpha 0.6.

### Day 3 — Blueprint from spec (2026-09-15)

**Deliverables**
- `/Game/Challenge/Blueprints/Interactables/BP_Campfire` (parent `ChallengeInteractableActor`): variables `HealPerSecond` (float 10, instance-editable, category Campfire) and `CurrentPlayer` (ChallengePlayerCharacter); components under the native `Mesh` root: `AshBed` (`SM_Cylinder` × (1.2, 1.2, 0.08), `MI_PrototypeGrid_TopDark`), `FlameMesh` (`/Engine/BasicShapes/Cone` × (0.6, 0.6, 0.9) at Z 52, `M_CampfireFlame`), `FireLight` (point light at Z 90, intensity 2500, colour (255, 140, 50), radius 1500), `Stone_A/B/C` (`moon_rock_02_2k` × 3 / 2.6 / 2.8 on an 80 cm ring); CDO `Prompt` = "Rest by the fire". EventGraph (11 nodes, 10 connections): `ActorBeginOverlap → Cast To ChallengePlayerCharacter → Set CurrentPlayer → Set Timer by Function Name ("HealTick", 1 s, looping)`; `HealTick → CurrentPlayer.ApplyHealth(HealPerSecond) → Print String "Campfire heals +10"`; `ActorEndOverlap → Clear Timer by Function Name ("HealTick")`. Compile clean (0 errors / 0 warnings), `validate_blueprint` clean.
- Materials: `/Game/Challenge/Materials/M_CampfireFlame` (Unlit, opaque, two-sided, emissive (2.0, 0.55, 0.06)); `/Game/Challenge/Materials/MI_CampfireGlow` (instance of the LevelPrototyping `M_SimpleGlow` — unused, see ToDo 4).
- Level: actor `Campfire` (folder `Challenge/Interactables`) at (−3000, −3000, 0), `bIsSpatiallyLoaded=false`, saved as the World Partition external-actor package `/Game/__ExternalActors__/Challenge/Maps/L_Valley/9/IC/AEMFJTXZR9VOVI8HF7HQ9R`.
- Files: `Saved/Generated/bp_campfire_spec.json` (the spec as sent), `bp_campfire_export.json` (`export_graph` after auto-layout, with positions), `day3_smoke.json` + `day3_probe_damage.py` + `day3_probe_walk.py` (smoke payload), `day2_smoke_regression.json` + `day2_probe_walk_north.py`, `day3_smoke_report_pie_smoke_3_212018.json` (full harness report).
- Screenshots: `Saved/Screenshots/Challenge/day3_01_campfire_editor.png` (editor: stone ring, ash bed, orange flame, light), `day3_02_pie_camp.png` (PIE at `Camp`, camera turned toward the campfire), `day3_03_pie_campfire_heal.png` (PIE, Manny standing in the fire ring with "Campfire heals +10" on screen; captured with `include_hud:true`).

**How the graph was built (the filmed sequence)**
1. `blueprint.create_blueprint {parent_class:"ChallengeInteractableActor"}` — the Actor template ships three disabled ghost events (`K2Node_Event_0/1/2`); `remove_node` × 3 so the graph starts empty.
2. `blueprint.add_event_node BeginOverlap` (→ `K2Node_Event_4`) and `EndOverlap` (→ `K2Node_Event_3`): the spec builder cannot create native override events (ToDo 1).
3. `blueprint.build_blueprint_from_spec` (spec in `bp_campfire_spec.json`): 2 variables, 9 nodes, 7/7 connections (including the cast output pin `AsChallenge Player Character`), 7/7 pin defaults in one call. The five components in the same call were refused because `parent:"Mesh"` names an inherited native component (ToDo 2); a second components-only spec without `parent` added them (plus `AshBed`) — SCS root nodes attach to the native root anyway.
4. `blueprint.connect_pins_bulk` × 3 to bridge the two native events into the spec nodes.
5. `blueprint.set_component_property` × 22 (meshes, materials, transforms, light) + `set_cdo_property Prompt`.
6. `blueprint.auto_layout {formatter:"shovel"}` → 11 nodes repositioned, 4 layers (5 / 3 / 2 / 1), 8 edges, 0 cycles → `compile_blueprint` (UpToDate) → `validate_blueprint` (nothing disconnected) → `export_graph`.
7. `source.verify_symbols` — the rejection clip:

| symbol | exists | evidence | signature / include | deprecated |
|---|---|---|---|---|
| `AChallengeCharacterBase::ApplyHealth` | true | confirmed | `void ApplyHealth(float Delta)` — `ChallengeCharacterBase.h` | false |
| `AChallengeCharacterBase::RestoreFullHealth` | **false** | **class_only** (class is real, method not confirmed anywhere) | `ChallengeCharacterBase.h` | — |
| `UKismetSystemLibrary::K2_SetTimer` | true | confirmed | `static ENGINE_API FTimerHandle K2_SetTimer(UObject* Object, FString FunctionName, float Time, bool bLooping, bool bMaxOncePerFrame = false, float InitialStartDelay = 0.f, float InitialStartDelayVariance = 0.f)` — `Kismet/KismetSystemLibrary.h` | false |

8. `mesh.query_raycast` for the pad height (landscape hit at Z −0.007) → `mesh.place_blueprint_actor` → `editor.capture_viewport`.

**Shovel actions used** — blueprint 15 distinct (`create_blueprint`, `add_event_node` × 3, `remove_node` × 3, `build_blueprint_from_spec` × 3, `connect_pins_bulk`, `set_component_property` × 22, `set_cdo_property`, `auto_layout`, `compile_blueprint` × 2, `validate_blueprint`, `export_graph` × 2, `get_components`, `get_component_details`); source 1 (`verify_symbols`); material 14 (`create_material_instance`, `set_instance_parameter` × 2, `get_material_parameters`, `get_all_expressions`, `get_full_connection_graph`, `get_material_properties`, `get_compilation_stats`, `validate_material` × 2, `create_material`, `build_material_graph`, `connect_expressions`, `get_expression_details`, `recompile_material`); mesh 3 (`get_mesh_bounds` × 3, `query_raycast`, `place_blueprint_actor`); foliage 1 (`get_foliage_in_radius`); editor 15 (`list_dirty_packages` × 5, `save_packages` × 5, `save_level`, `validate_map`, `list_errored_blueprints`, `move_camera`, `look_at`, `set_view_mode` × 2, `capture_viewport` × 6, `run_pie_smoke` × 3, `poll_pie_smoke` × 6, `run_console_command`, `start_pie`); pie 1 (`set_control_rotation`); python 7 scripts. The editor was found closed at session start (clean `LogExit: Exiting` at 20:31, no crash dump), relaunched detached with `Start-Process`; the health endpoint answered after 20 s.

**Verification**
- Start protocol: the Day 2 smoke re-run first — `pie_smoke_1_210854`, `ok:true`, 6/6 (spawned at the camp, walked north at 500 cm/s, Health 100 live).
- Day 3 smoke `pie_smoke_3_212018` (marker `CHALLENGE_DAY3`, 14 s, `pre_pie.console ["challenge.StartTag Camp"]`; probe at 1.0 s calls `apply_health(-40)`; probe at 1.5 s registers a slate post-tick callback that steers `do_move` toward (−3000, −3000) in the control-rotation frame and stops 150 cm short; `must_present` `CHALLENGE_DAMAGE applied hp=60` × 1 and `Campfire heals` × 6):

| id | op | var | expected | observed | PASS/FAIL |
|---|---|---|---|---|---|
| starts_full | eq initial | player_hp | 100 | 100 | PASS |
| damaged_to_60 | eq ever | player_hp | 60 | 60 at t 1.1 s | PASS |
| walked | gt ever | vel.len | > 50 | max 500.0 | PASS |
| reached_campfire_x | lt final | pos.x | < −2500 | −2865.6 | PASS |
| reached_campfire_y | gt final | pos.y | > −3500 | −3064.9 | PASS |
| heal_started | becomes_within 10 s (window 1.5–14) | player_hp | reaches 70 | 70 at t 8.5 s | PASS |
| healed | gt final | player_hp | > 60 | 100 | PASS |
| healed_two_ticks (warn) | gte final | player_hp | ≥ 80 | 100 | PASS |
| clean_log | no_error | — | — | no harness error | PASS |

`ok:true`, `log_ok`, `sample_ok`, `expectations_ok`, `stable_ok` all true; 465 samples, settle 0.36 s, 2 hitch frames. Health timeline: 100 → 60 (1.1 s) → 70 (8.5) → 80 (9.5) → 90 (10.5) → 100 (clamped by the attribute set). A first run (`pie_smoke_2_211907`) showed identical gameplay values but failed one entry because the expectation was written `becomes_within {to:…}` — the harness wants `value`; the Day 4 brief is corrected.
- `validate_map` compile clean (nav still unbuilt — Day 9), `list_errored_blueprints` empty, no dirty packages, PIE left running at `PS_Camp` with the camera turned toward the fire (`day3_02_pie_camp.png`); the pawn was then walked into the fire ring in the live session (`day3_03_pie_campfire_heal.png`, heal line every second in `Saved/Logs/Challenge.log`).

**Clip notes** — 45 s clip for tweet 1: (1) `BP_Campfire`'s EventGraph open while the `build_blueprint_from_spec` call runs (nodes land at their spec positions), (2) `auto_layout` snaps them into the four-layer flow, (3) the `verify_symbols` call with the `RestoreFullHealth` line for tweet 4, (4) PIE: walk west-north-west from the camp (yaw ≈ 162°) into the fire ring — "Campfire heals +10" prints on screen every second; the Day 4 HUD will show the bar refilling. For a retake, `editor.delete_assets` on BP_Campfire and repeat steps 1–6 (about 30 s of calls); the placed actor must then be re-placed.

**Blockers / carry-over ToDos**
1. **Shovel finding** — `build_blueprint_from_spec` has no node type for native override events (`event` maps to CustomEvent; the generic `UK2Node_Event` fallback is an unbound node). Workaround: `add_event_node` + `connect_pins_bulk`. Worth a bug report next to the Day 1 landscape one.
2. **Shovel finding** — the spec's `components[].parent` cannot reference an inherited native component ("Parent component not found: Mesh"); omit `parent`.
3. **Shovel finding** — `material.set_instance_parameter` does not refresh the instance's render proxy (`MaterialEditingLibrary.update_material_instance` does); `build_material_graph` rejects `from_pin:"RGB"` on `Constant3Vector` (its outputs are unnamed) — use `connect_expressions {to_property}`.
4. The LevelPrototyping `M_SimpleGlow` reads its colour from per-primitive custom data, so it renders white on a plain mesh; `MI_CampfireGlow` is unused — delete it, or drive it through `CustomPrimitiveData` when the fire gets VFX on Day 12.
5. Placed Blueprint instances keep their own copy of SCS component values (`OverrideMaterials`); template edits after placement need the instance fixed (Python `set_material`) or the actor re-placed.
6. `OnInteracted` (E key) is still unbound on the campfire; Day 5's prompt work is the natural place to bind it. Fire VFX and `Music_Campfire` are Day 12.
7. Day 4 brief: `becomes_within` takes `value` (fixed above); keep running smokes without `map`.
8. Day 2 carry-overs stay open (keyboard injection quirk, generator bugs / empty `Content/GAS`, grass tuning).

### Day 4 — PIE verification (2026-09-15)

**Deliverables**
- Effects `/Game/Challenge/GAS/Effects/GE_Damage_Melee` (Instant, `ChallengeAttributeSet.Health` Add −25, asset tag `Effect.Damage`, cue `GameplayCue.Attack.Impact`), `GE_Cost_Stamina` (Instant, Stamina Add −10), `GE_Damage_Bandit` (Instant, Health Add −10, `Effect.Damage`; reserved for Day 11).
- Cue `/Game/Challenge/GAS/Cues/GCN_Attack_Impact` (burst `GameplayCueNotify_Static`, tag `GameplayCue.Attack.Impact`); its `OnExecute` override prints "GCN_Attack_Impact: hit" (red, 1.5 s) on screen and in the log, then returns the parent's value.
- Ability `/Game/Challenge/GAS/Abilities/GA_MeleeAttack` (parent `ChallengeMeleeAbility`; InstancedPerActor, LocalPredicted; `AbilityTags` `Ability.Attack.Melee`, `ActivationBlockedTags` `State.Dead`; cost `GE_Cost_Stamina`; `DamageEffect` = `GE_Damage_Melee`; Range 300 / Radius 80 inherited). Granted through `BP_ChallengeCharacter`'s ASC `StartupAbilities` (`UChallengeAbilitySystemComponent::GrantStartup`). No Blueprint graph: the native `ActivateAbility` commits, sweeps and ends.
- `/Game/Challenge/Characters/Enemies/BP_TrainingDummy` (parent `ChallengeEnemyCharacter`; `CharacterMesh0` = `SKM_Quinn_Simple` + `ABP_Unarmed`; capsule 42 × 96; `CharMoveComp.bRunPhysicsWithNoController`; CDO `AutoPossessAI = Disabled`). Actor `TrainingDummy` at (0, −3750, 97) yaw −90 (faces the camp), folder `Challenge/Enemies`, `bIsSpatiallyLoaded=false`, WP package `/Game/__ExternalActors__/Challenge/Maps/L_Valley/E/R3/YE0P8NBEPF63PGO7FNH87C` (+ `__ExternalObjects__/.../E/0A/9KYCPW03U7NP67MLDDFIP3`).
- `/Game/Challenge/UI/WBP_HUD` (UserWidget, CanvasPanel): `Health_Container/_Bar/_Label` bottom-left (red bar), `Stamina_Container/_Bar/_Label` above it at y −175 (blue bar), `HealthText` / `StaminaText` (font 24) beside them; four Shovel attribute bindings — `Health_Bar.Percent` = Health/MaxHealth (`percent_0_1`), `Stamina_Bar.Percent` = Stamina/MaxStamina, `HealthText.Text` = Health (`int_text`), `StaminaText.Text` = Stamina (`int_text`), owner `owning_player_pawn`, `on_change`. `BP_ChallengePlayerController` CDO `HUDWidgetClass = WBP_HUD_C` (the C++ `EnsureHUD` adds it on possess).
- Files: `Saved/Generated/day4_ge_specs.json` (the three effect specs as sent), `day4_ga_melee_spec.json`, `day4_smoke.json`, `day4_probe_hud.py`, `day4_smoke_report_pie_smoke_3_222847.json` (compact summary), `day3_smoke_regression.json` + `day3_regression_report_pie_smoke_1_221612.json` (the corrected Day 3 smoke and its full report), `day4_link_cue.py` (abandoned: `GameplayTag.tag_name` is read-only from Python).
- Screenshots: `Saved/Screenshots/Challenge/day4_01_hud_offscreen.png` (`ui.capture_widget`, no PIE), `day4_02_dummy_editor.png` (Quinn on the camp pad, capsule + PlayerStart gizmos), `day4_03_pie_camp_hud.png` (PIE at `Camp`, HUD 100 / 100), `day4_04_pie_after_hit.png` (after one click: stamina 90, Quinn facing Manny).

**How it was built (the sequence, including what broke)**
1. Start protocol: the editor was closed again (clean `LogExit: Exiting` at 21:45, no dump) → relaunched detached, up in 20 s. Day 3 regression re-run with the corrected `becomes_within {value:70}` → `pie_smoke_1_221612` `ok:true` 9/9 (484 samples, settle 0.67 s, `Campfire heals` × 6, final pos (−2868, −3067)).
2. `gas.build_effect_from_spec` × 3 answered "1 modifiers" but the saved assets had **0 modifiers** (ToDo 1) → `gas.add_modifier` × 3 + `gas.add_ge_component asset_tags` × 2 (these load the live CDO, compile and save) → `get_gameplay_effect` confirms −25 / −10 / −10.
3. `gas.create_gameplay_cue_notify` ok. `gas.link_cue_to_effect` **crashed the editor** (fatal "Trying to resize TArray to an invalid size of 2731046304" in `ContainerHelpers.cpp`, stack `FMonolithGASCueActions::HandleLinkCueToEffect` → GameplayTags → Core; `Saved/Crashes/UECC-Windows-BC8ABE22495F2367FB5AE9A53E8CAA6B_0000`, ToDo 2). Relaunched; every unsaved edit was gone (ability cost + `DamageEffect`, all dummy properties, the whole HUD tree — ToDo 4) and was redone; the cue tag went in with `blueprint.set_cdo_property {property_name:"GameplayCues", value:"((GameplayCueTags=(GameplayTags=((TagName=\"GameplayCue.Attack.Impact\")))))"}`.
4. `gas.build_ability_from_spec` (`applied_steps` policies, tags, cost) + `set_cdo_property DamageEffect`. `gas.grant_ability_to_pawn` refused (`StartupAbilities` does not contain the substring "Ability", ToDo 3) → `blueprint.set_component_property {component_name:"AbilitySystemComponent", property_name:"StartupAbilities", value:"(\"/Game/Challenge/GAS/Abilities/GA_MeleeAttack.GA_MeleeAttack_C\")"}`.
5. Dummy: `create_blueprint` → 5 component properties + `set_anim_class` + CDO `AutoPossessAI` → `query_raycast` (ground Z −0.007) → `place_blueprint_actor` at Z 97.
6. HUD: `create_widget_blueprint` → `create_hud_element health_bar|stamina_bar` (prefixes `Health`/`Stamina`) → `add_widget` × 2 + `set_slot_property` alignment (0, 1) → `set_text`, `set_font 24`, `set_widget_is_variable` × 4 → `gas.bind_widget_to_attribute` × 4 (compile + save each) → `capture_widget` showed the two bars overlapping (the preset labels are taller than the 60/40 px containers) → stamina block moved to y −175, bars tinted → `set_cdo_property HUDWidgetClass`.
7. Cue graph: `blueprint.override_parent_function OnExecute` → `add_node PrintString` → `connect_pins` entry → print → return (the entry's old link is replaced automatically; `disconnect_pins` wants `node_id`/`pin_name`) → `set_pin_default` × 3 → compile.
8. `validate_map` compile clean (nav unbuilt until Day 9), `list_errored_blueprints` empty, `gas.validate_gas_setup` 9 / 10 ("No GameplayAbility Blueprints found" — it only scans `Content/GAS/Abilities`), `gas.validate_ability` flags missing Commit/EndAbility (false positive: the native parent does both).

**Shovel actions used** — gas 20 distinct (`build_effect_from_spec` × 3, `add_modifier` × 3, `add_ge_component` × 2, `get_gameplay_effect` × 6, `validate_effect` × 3, `list_modifiers`, `create_gameplay_cue_notify`, `link_cue_to_effect` (crash), `get_cue_info`, `build_ability_from_spec`, `get_ability_tags`, `get_ability_info` × 2, `set_ability_cost`, `validate_ability`, `grant_ability_to_pawn` (refused), `bind_widget_to_attribute` × 4, `list_attribute_bindings`, `validate_gas_setup`, `get_attribute_value`); blueprint 11 (`create_blueprint`, `set_component_property` × 11, `set_anim_class` × 2, `set_cdo_property` × 6, `compile_blueprint` × 5, `override_parent_function`, `get_graph_data` × 2, `add_node`, `connect_pins` × 2, `disconnect_pins`, `set_pin_default` × 3); ui 12 (`create_widget_blueprint`, `create_hud_element` × 4, `add_widget` × 4, `set_slot_property` × 6, `set_text` × 2, `set_font` × 2, `set_widget_is_variable` × 4, `set_widget_property` × 2, `compile_widget`, `get_widget_tree` × 3, `capture_widget` × 2); mesh 2 (`query_raycast`, `place_blueprint_actor`); editor 14 (`list_dirty_packages` × 7, `save_packages` × 5, `validate_map`, `list_errored_blueprints`, `run_pie_smoke` × 4, `poll_pie_smoke` × 7, `run_console_command`, `start_pie`, `move_camera`, `look_at`, `capture_viewport` × 5, `get_viewport_info` × 2, `is_pie_active` × 2); pie 2 (`set_control_rotation` × 3, `click`); project 2 (`search`, `search_gameplay_tags`); python 9 scripts. The editor was relaunched twice (clean exit at session start; the cue crash).

**Verification**
- Regression: `pie_smoke_1_221612` (Day 3 smoke, 14 s) `ok:true`, 9 / 9.
- Day 4 smoke `pie_smoke_3_222847` (marker `CHALLENGE_DAY4`, 5 s, `pre_pie.console ["challenge.StartTag Camp"]`, `strict_specs`, `dispatch_interval 0.05`; `input_events` left click at (400, 300) at 1.0 s; probe at 3.5 s reads `WBP_HUD`'s `HealthText`/`StaminaText`/bar percents):

| id | op | var | expected | observed | PASS/FAIL |
|---|---|---|---|---|---|
| dummy_starts_full | eq initial | dummy_hp (`actor:TrainingDummy`, `ChallengeAttributeSet.Health`) | 100 | 100 | PASS |
| stamina_starts_full | eq initial | stamina (player, `ChallengeAttributeSet.Stamina`) | 100 | 100 | PASS |
| ability_applied_2s | becomes_within 2 s (window 1–5) | dummy_hp | reaches 75 | 75 at t 1.060 s (click fired at 1.038 s) | PASS |
| dummy_final_75 | eq final | dummy_hp | 75 | 75 | PASS |
| player_untouched | eq always | player_hp | 100 | 100 (83 reads) | PASS |
| cost_paid | eq final | stamina | 90 | 90 | PASS |
| player_stood_still (warn) | lt always, window 1.5–5 | vel.len | < 5 | max 0 | PASS |
| clean_log | no_error | — | — | no harness error | PASS |

`ok:true`, `log_ok`, `sample_ok`, `expectations_ok`, `stable_ok` all true; 164 samples, settle 0.36 s, 2 hitch frames (advisory). `must_present`: `melee sweep: 1 victim` × 1 and the probe line `CHALLENGE_HUD health_text=100 stamina_text=90 health_pct=1.00 stamina_pct=0.90` × 1; `observe_only` `GCN_Attack_Impact: hit` × 1 (the cue fired). Two earlier runs (`pie_smoke_1_222741`, `pie_smoke_2_222816`) had identical gameplay values and failed only on the probe's Python names (`unreal.WidgetBlueprintLibrary` → `unreal.WidgetLibrary`; `ProgressBar.get_percent()` → `get_editor_property('percent')`).
- End protocol: `validate_map` clean, no errored Blueprints, no dirty packages; PIE running at `PS_Camp` with the HUD (`day4_03_pie_camp_hud.png`); one `pie.click` → `gas.get_attribute_value TrainingDummy ChallengeAttributeSet.Health` = 75, HUD stamina 90 (`day4_04_pie_after_hit.png`).

**Clip notes** — split screen: `Saved/Generated/day4_smoke.json` (the `expect` list) on the left, the PIE viewport on the right; `run_pie_smoke` → `poll_pie_smoke` → the 8-row table with `ok:true`; the second beat is the probe line proving the HUD text. Retakes: just re-run the smoke (each PIE resets the dummy to 100). In free play four hits kill the dummy (`OnDeath` → `State.Dead`, collision off) — restart PIE. Keep the camera yawed ~30° off the dummy so Quinn is not hidden behind Manny (`pie.set_control_rotation yaw 58`).

**Blockers / carry-over ToDos**
1. **Shovel finding** — `gas.build_effect_from_spec` (and every handler built on `CreateGEBlueprint`: `create_effect_from_template`, `batch_create_effects`, scaffolds) takes the CDO pointer before compiling, so modifiers/components land on a re-instanced stale CDO and the saved asset is empty while the response claims success. Workaround: build the shell, then `add_modifier` / `add_ge_component`. Bug report.
2. **Shovel finding (crash)** — `gas.link_cue_to_effect`, `unlink_cue_from_effect`, `find_cue_triggers`, `validate_cue_coverage` cast the engine's `TArray<FGameplayEffectCue> GameplayCues` to `FInheritedTagContainer` (`MonolithGASCueActions.cpp:138-147`) → fatal TArray resize, editor gone. Never call them on 5.8; write cues with `set_cdo_property GameplayCues`. Bug report with the crash folder above.
3. **Shovel findings** — `grant_ability_to_pawn` matches "Ability" as a substring, so its own documented `StartupAbilities` fails; `validate_ability` cannot see native `CommitAbility`/`EndAbility`; `validate_gas_setup` only scans `Content/GAS/Abilities`; `ui.capture_widget` resolves a relative `output_path` against the engine Binaries folder; the `health_bar`/`stamina_bar` presets overlap when stacked at their default offsets.
4. **Process rule** — `set_component_property`, `set_cdo_property`, `set_ability_cost`, `create_hud_element`, `add_widget` and `grant_ability_to_pawn` do not save (`persisted:true` means applied to the CDO). `save_packages` after every group of edits; a crash otherwise loses them.
5. **Packaging risk** — `WBP_HUD`'s bindings are `UMonolithGASAttributeBindingClassExtension` objects from the editor-only `MonolithGAS` module; a cooked build cannot load them. Day 6's C++ cycle adds the native `UChallengeHUDWidget` base (brief updated) and clears the Shovel bindings; Day 13 depends on it.
6. The dummy has no respawn/reset; Day 6's respawn work (or a heal-on-death loop on `OnDied`) can reset it for repeated demos.
7. Day 3 carry-overs stay open (spec builder native events, components `parent`, `MI_CampfireGlow`, `OnInteracted` unbound until Day 5, Day 2 items).

### Day 5 — crash fix (2026-09-16)

**Deliverables**
- C++ (`Source/Challenge/`): `Interaction/ChallengeInteractionComponent.h/.cpp` — `UChallengeInteractionComponent : UActorComponent` (binds the owner's `OnActorBeginOverlap`/`OnActorEndOverlap`; `ShowPrompt(FText)`, `HidePrompt()`, `GetFocusedInteractable()`; `PromptWidgetClass` (`TSubclassOf<UChallengePromptWidget>`), `PromptZOrder 5`, `bPromptVisible`, `CurrentPrompt`; private `EnsurePromptWidget()` creates the widget from the class with the owning PlayerController) + console command `Challenge.ShowPromptTest` (resolves the PIE world, null-guards pawn/component); `UI/ChallengePromptWidget.h/.cpp` — `UChallengePromptWidget : UUserWidget` (`SetPromptText` formats "[E] {0}" into the `BindWidgetOptional` TextBlock `PromptText`; `GetPromptText`, `UpdateCount`); `AChallengePlayerCharacter` gains the native default subobject `InteractionComponent` (+ getter) and `DoInteract` prefers its focused interactable before the overlap search; the two Day 5 ToDos in `ChallengePlayerCharacter.h` / `ChallengeInteractableActor.h` are closed. `Build.cs` unchanged (UMG/Slate already present).
- The planted bug (shipped in the prep build, archived in `Saved/Generated/day5_ShowPrompt_planted.cpp.txt`): `ShowPrompt` called `PromptWidget->SetPromptText()` assuming `BeginPlay` had created the widget — but `BeginPlay` runs before possession and `BP_ChallengeCharacter` never set `PromptWidgetClass`, so the pointer was null. The fix (`day5_ShowPrompt_fixed.cpp.txt`, `.cpp` body only): set the state + log first, `EnsurePromptWidget()` lazily, warn and return when no class is set, only then touch the widget. No `ensureMsgf` (an ensure logs at Error and files its own crash report).
- Content: `/Game/Challenge/UI/WBP_Prompt` (parent `ChallengePromptWidget`, CanvasPanel, TextBlock `PromptText` bottom-centre (0, −240), alignment (0.5, 1), font 28, IsVariable); `PS_Campfire` at (−3000, −4500, 200) yaw 90, `PlayerStartTag=Campfire`, WP package `/Game/__ExternalActors__/Challenge/Maps/L_Valley/5/L8/GDTDK6NBQRHYQ2T4X71NCY`; `BP_ChallengeCharacter` `InteractionComponent.PromptWidgetClass = WBP_Prompt_C` (set only after the take, as the content half of the fix). Foliage within 6 m of the new start: none.
- Files (`Saved/Generated/`): `day4_smoke_regression_report_pie_smoke_1_014654.json`, `day5_probe_walk.py`, `day5_probe_prompt.py`, `day5_smoke.json` (full spec) + `day5_smoke_A.json` (no widget probe), `day5_rehearsal_dump_compact.json`, `day5_crash_dump_compact.json`, `day5_crash_dump_full.json`, `day5_restart_result.json`, `day5_compile_output.json`, `day5_smoke_report_pie_smoke_1_021339.json` (A), `day5_smoke_report_pie_smoke_1_021644.json` (B), `day5_ShowPrompt_planted.cpp.txt`, `day5_ShowPrompt_fixed.cpp.txt`.
- Screenshots (`Saved/Screenshots/Challenge/`): `day5_01_pie_campfire_start.png` (PIE at `Campfire`, the fire 15 m ahead), `day5_02_crash_dialog.png` (desktop capture with the CrashReportClient dialog), `day5_03_pie_prompt.png` (after the fix: "[E] Rest by the fire" over the HUD, Manny at the fire), `day5_04_pie_camp_final.png` (same spot, camera toward the camp). Crash folders: rehearsal + take under `Saved/Crashes/` (take: `UECC-Windows-996E40D74191AD7BAD62328F2956D72B_0000`).

**Prep (off camera)**
1. Start protocol: Day 4 regression `pie_smoke_1_014654` `ok:true` 8/8 (click at 1.02 s → dummy 75 at 1.04 s, stamina 90). No dirty packages.
2. C++ batch written; `lint_header` clean ×2; `suggest_build_cs_deps` proposed `AnimationCore` for the component (false positive — ToDo 2). Editor quit via Python, `build_run` → UBT `Result: Succeeded` in 38.5 s (8 actions: 4 compiles, `Module.Challenge.cpp`, lib, dll, target) while the proxy task `bld_e848b4…` sat at "running" and became `failed (exit -1)` after 633 s (ToDo 1). Relaunched detached; `verify_symbols` 3/3 confirmed; `get_component_details BP_ChallengeCharacter InteractionComponent` → `PromptWidgetClass None`, `bPromptVisible False` (the evidence line).
3. `WBP_Prompt` built (`create_widget_blueprint` → `add_widget` → `set_slot_property` → `set_text` → `set_font` → `set_widget_is_variable` → `compile_widget`); `PS_Campfire` via `author_map_settings` + `set_actor_uproperties`; both packages saved. Live Coding was already running (`Startup=AutomaticButHidden`, console spawned at launch); the warm-up `trigger_build {wait:false}` answered "no code changes detected" in 3 s.
4. Rehearsal: `challenge.StartTag Campfire` → `start_pie` → walk → crash at 00:08:09Z. `crash_get_dump {compact:true}` → `has_fresh_dump true`, `age_hours 0.01`, `known_issue ""`, `crash_origin "game"`, `top_module "UnrealEditor-Challenge.dll"`, `origin_source "live_stack"`, `allow_restart_on_crash true`, stack `UChallengePromptWidget::SetPromptText` (`ChallengePromptWidget.cpp:7`) ← `UChallengeInteractionComponent::ShowPrompt` (`:65`) ← `HandleOwnerBeginOverlap` (`:129`). `crash_restart_editor {}` → **refused**: "The last build FAILED (task bld_2ee196…): exit code -1 … Pass force:true to override" (the wrapper bug, not a real failure). `crash_restart_editor {force:true}` → blocked by the Claude Code auto-mode permission classifier (safety-bypass flag) — not retried. Relaunched with `Start-Process` (pid 11864, health in 27 s); the rehearsal's dialog was closed.

**The take (uncut, 02:10–02:14 local)**
1. `run_console_command "challenge.StartTag Campfire"` → `editor.start_pie` → `python.execute_script` (the Day 3 walker toward (−3000, −3000)). ~3 s later the capsule entered the campfire's 250 cm sphere → `HandleOwnerBeginOverlap` → `ShowPrompt` → `SetPromptText` on a null widget → `EXCEPTION_ACCESS_VIOLATION writing address 0x0000000000000520` (the `++UpdateCount` store), 63 s after editor start. The editor process exited within seconds; the CrashReportClient dialog stayed on screen (`day5_02_crash_dialog.png`).
2. `crash_get_dump {compact:true}` → `has_fresh_dump:true`, `is_fresh:true`, `age_hours 0.01`, `known_issue ""`, `crash_origin "game"`, `top_module "UnrealEditor-Challenge.dll"`, `origin_source "live_stack"`, `stack_source "faulting_thread"`, `editor_alive false`, `editor_pid 11864`, `live_crash.allow_restart_on_crash true`, `project_modules ["Challenge"]` (`day5_crash_dump_compact.json`).
3. `crash_get_dump {compact:false}` → 35-frame stack (4 project frames with file:line, then CoreUObject/Engine/UnrealEd/UnrealEditor.exe/KERNEL32) + `CrashContext.runtime-xml` (`ErrorMessage` above, `SecondsSinceStart 63`, `CrashType Crash`, `IsEnsure false`) (`day5_crash_dump_full.json`). `error_message` in `live_crash` is only "Fatal error!" — the real text is in the XML (ToDo 3).
4. Diagnosis with the editor dead (every `source.*`/`blueprint.*` call would fail): the `.cpp` was read locally at frame 2's line 65 — the widget is created in `BeginPlay` only when `PromptWidgetClass` is set, and it never was (confirmed after the relaunch: `get_component_details` → `PromptWidgetClass None`).
5. Fix written with the dialog still open: the `ShowPrompt` body above (23 lines, no header change).
6. `crash_restart_editor {}` → **refused** again on the build-health gate (`day5_restart_result.json`); relaunched detached with `Start-Process` (pid 12580, `/health` ok after 29 s), tool schemas reloaded. `read_source {symbol}` could not find the symbol in the fresh instance (index not loaded yet — ToDo 2); `trigger_project_reindex` issued.
7. `editor.trigger_build {wait:false}` → `get_compile_output`: `last_result "success"`, `patch_applied true`, 13.5 s (00:13:05 → 00:13:19), `UnrealEditor-Challenge.patch_0.dll`, 0 errors / 0 warnings (`day5_compile_output.json`).
8. Proof smoke A `pie_smoke_1_021339` (`day5_smoke_A.json`) → `ok:true` 8/8 — table below.
9. Content fix: `blueprint.set_component_property {component_name:"InteractionComponent", property_name:"PromptWidgetClass", value:".../WBP_Prompt.WBP_Prompt_C"}` → `compile_blueprint` → `save_packages`; the take's dialog closed (`Stop-Process` on the old CrashReportClient pid).
10. Bake: quit → `build_run` (UBT `Result: Succeeded` 11.1 s: `ChallengeInteractionComponent.cpp` + lib + dll + target; the proxy task reported `failed` again) → relaunch (pid 23160) → smoke B `pie_smoke_1_021644` `ok:true` 8/8 with the widget probe → Day 4 regression `pie_smoke_2_021742` `ok:true` 8/8 → `validate_map` compile clean (nav unbuilt until Day 9), no errored Blueprints, no dirty packages → `challenge.StartTag Camp` → `start_pie` → walk to the fire → `day5_03_pie_prompt.png` → Python `do_interact()` → log `BP_Campfire_C_…: interacted by BP_ChallengeCharacter_C_0` → camera toward the camp → `day5_04_pie_camp_final.png`. PIE left running at the fire, prompt visible.

**Shovel actions used** — crash 2 (`crash_get_dump` × 4 [compact + full, rehearsal + take], `crash_restart_editor` × 3 [2 refused by the build gate, 1 `force:true` blocked by the harness]); build 2 (`build_run` × 3, `build_status` × 3); editor 19 (`run_pie_smoke` × 4, `poll_pie_smoke` × 4, `trigger_build` × 2, `get_compile_output` × 2, `get_build_status`, `run_console_command` × 4, `start_pie` × 3, `is_pie_active` × 2, `capture_viewport` × 3, `author_map_settings`, `set_actor_uproperties`, `save_packages` × 3, `list_dirty_packages` × 6, `save_level`, `validate_map`, `list_errored_blueprints`); source 5 (`lint_header` × 2, `suggest_build_cs_deps` × 2, `trigger_project_reindex` × 3, `verify_symbols`, `read_source`); blueprint 3 (`compile_blueprint` × 3, `get_component_details` × 4, `set_component_property`); ui 8 (`create_widget_blueprint`, `add_widget`, `set_slot_property`, `set_text`, `set_font`, `set_widget_is_variable`, `compile_widget`, `get_widget_tree`); mesh 1 (`query_raycast`); foliage 1 (`remove_foliage_in_radius`); pie 1 (`set_control_rotation`); python 9 scripts. The editor was relaunched 4× (prep, rehearsal, take, bake), always detached from PowerShell.

**Verification**
- Regression before Day 5 work: `pie_smoke_1_014654` (Day 4 spec) `ok:true` 8/8; after the bake: `pie_smoke_2_021742` `ok:true` 8/8.
- Rehearsal + take dumps: both `crash_origin "game"`, `top_module "UnrealEditor-Challenge.dll"`, `known_issue ""`, fresh (`age_hours 0.01`), same three project frames on top.
- Live Coding: `last_result success`, `patch_applied true`, 13.5 s.
- Smoke A `pie_smoke_1_021339` (Live Coding patch, `PromptWidgetClass` still None; marker `CHALLENGE_DAY5`, 8 s, `pre_pie.console ["challenge.StartTag Campfire"]`, walk probe at 1.0 s):

| id | op | var | expected | observed | PASS/FAIL |
|---|---|---|---|---|---|
| prompt_hidden_at_start | eq initial | prompt_visible (`InteractionComponent.bPromptVisible`) | false | false | PASS |
| walked | gt ever | vel.len | > 50 | yes | PASS |
| prompt_within_6s | becomes_true_within 6 s | prompt_visible | true | first true at 3.60 s | PASS |
| prompt_final | eq final | prompt_visible | true | true (1 rising edge) | PASS |
| reached_sphere | gt final | pos.y | > −3400 | −3135 (x −2998) | PASS |
| spawned_at_campfire_start | lt initial | pos.x | < −2800 | −3000 | PASS |
| player_untouched | eq always | player_hp | 100 | 100 (122 reads) | PASS |
| clean_log | no_error | — | — | no harness error | PASS |

`ok`, `log_ok`, `sample_ok`, `expectations_ok`, `stable_ok` all true; 241 samples, settle 0.75 s. `must_present` `prompt shown: Rest by the fire` × 1; `observe_only` `Campfire heals` × 4, `PromptWidgetClass is not set` × 1 (the state-only branch of the fix, as designed).
- Smoke B `pie_smoke_1_021644` (baked DLL, `WBP_Prompt` assigned): the same 8 rows PASS (prompt true at 3.62 s, 259 samples, settle 0.66 s); `must_present` `prompt shown: Rest by the fire` × 1 and the probe line `CHALLENGE_PROMPT in_viewport=True text=Rest by the fire` × 1; `must_absent` `PromptWidgetClass is not set` × 0; `Campfire heals` × 4.
- End protocol: `validate_map` compile clean, `list_errored_blueprints` empty, no dirty packages; PIE at `Camp` → fire with the prompt on screen (`day5_03_pie_prompt.png`), `interacted by` logged.

**Clip notes** — split screen: the tool calls (terminal) left, PIE right. Beats: Manny walks to the fire → the CrashReportClient dialog pops → `crash_get_dump {compact:true}` (the four gate fields + the three project frames) → the `.cpp` diff (`git diff` of `ShowPrompt`) with the dialog still on screen → relaunch → `get_compile_output` (`patch_applied:true`) → the 8-row smoke table → the prompt "[E] Rest by the fire" in PIE. **Re-running the take for filming**: (1) restore the planted body (`Saved/Generated/day5_ShowPrompt_planted.cpp.txt` over `ShowPrompt`, or `git stash` the fix), (2) `blueprint.set_component_property BP_ChallengeCharacter InteractionComponent PromptWidgetClass "None"` + save, (3) UBT build with the editor closed, relaunch, (4) `challenge.StartTag Campfire` → `start_pie` → the walk (`day5_probe_walk.py`) or `run_console_command "Challenge.ShowPromptTest"`. For `crash_restart_editor` to work on camera either the proxy wrapper needs the `call` fix or `force:true` must be allowed (a Claude Code permission rule for `mcp__shovel__crash_restart_editor`); otherwise use the detached `Start-Process` relaunch as done here. Each PIE resets the prompt state; the crash is deterministic while `PromptWidgetClass` is None.

**Blockers / carry-over ToDos**
1. **Shovel finding (proxy, Windows)** — `build_run` writes a wrapper `.bat` that runs `Engine\Build\BatchFiles\Build.bat` **without `call`**, so control never returns to the line that writes the `.rc` exit-code file; the log captures only the two `Build.bat` echo lines and the task ends `failed (exit -1)` after 8–10 min although UBT succeeded (verified twice: `%LOCALAPPDATA%\UnrealBuildTool\Log.txt` `Result: Succeeded`, new DLL). Knock-on: `crash_restart_editor {}` is refused by its build-health gate ("The last build FAILED …") after any build. Report with the wrapper file `%LOCALAPPDATA%\Shovel\instances\build-bld_e848b4805b78c7e8bda9795a5d97646d.bat`.
2. **Shovel findings (source index)** — `verify_symbols` attributes project symbols to `AudioAnalyzer`/`AnimationCore`; `suggest_build_cs_deps` suggests `AnimationCore` for a file that only uses Engine/UMG headers; `read_source {symbol}` finds nothing in a freshly launched editor until `trigger_project_reindex` completes.
3. **Shovel finding (crash dump)** — `live_crash.error_message` is the generic "Fatal error!" for an access violation; the exception text (`EXCEPTION_ACCESS_VIOLATION writing address …`) is only in `CrashContext.runtime-xml` (`compact:false`). The crash hint on the next forwarded call carried the same generic text.
4. **Harness** — `crash_restart_editor {force:true}` is blocked by Claude Code auto mode ("Safety Bypass Flag"); to let the tool relaunch on camera the user must approve it (permission rule) — or the proxy bug in ToDo 1 gets fixed so the non-forced call passes.
5. Live Coding patch files `Binaries/Win64/UnrealEditor-Challenge.patch_0.*` linger after the bake (harmless; UBT ignores them).
6. The campfire's `OnInteracted` dispatcher is still unbound in `BP_Campfire` (the C++ `Interact_Implementation` logs "interacted by"); Day 12's voice line is the natural consumer. `WBP_Prompt` is a bare TextBlock (no backdrop) — restyle with the Day 6 HUD work if wanted.
7. Day 4 carry-overs stay open (effect-spec stale CDO, cue-link crash family, `grant_ability_to_pawn`, non-saving edit actions, editor-only HUD binding → `UChallengeHUDWidget` on Day 6, dummy reset, Day 3/2 items).

## Claim ledger

| Calendar claim | Proof in this project | Day |
|---|---|---|
| "34 landscape actions, one sentence" — sculpt, erode, paint, grass | `L_Valley` landscape + actions listed in the Day 1 log | 1 |
| Blueprints build from a JSON spec, Sugiyama auto-layout | `BP_Campfire` (Day 3 log: `bp_campfire_spec.json` → 9 nodes + 2 native events, `auto_layout` shovel 4 layers), `BP_Boulder` | 3, 7 |
| Hallucinated engine calls die before the compiler | `verify_symbols` table in the Day 3 log (`RestoreFullHealth` → `exists:false`, `class_only`) | 3 |
| Assert on state, not screenshots | Day 4 log: `pie_smoke_3_222847` — 8 typed assertions on GAS attributes of two actors, the ability cost, velocity and the live UMG text, all PASS, driven by an `input_events` click; Day 11 adds the AI table | 4, 11 |
| Crash fixed before the dialog closed | Day 5 log: take at 02:11 — `crash_get_dump` (`crash_origin game`, `top_module UnrealEditor-Challenge.dll`, AV at `ChallengePromptWidget.cpp:7` ← `ShowPrompt:65`), the `.cpp` fix written while the CrashReportClient dialog was still open, relaunch, Live Coding `patch_applied:true` in 13.5 s, smoke `pie_smoke_1_021339` 8/8; `crash_restart_editor` refused by a false-positive build gate (finding 1), relaunch done with `Start-Process` | 5 |
| Zero to first AI-built Blueprint in real time | Day 7 stopwatch | 7 |
| Heightmaps can't do caves — Shovel drives all 13 mesh-terrain actions | `CragTerrain` modifier stack | 8 |
| MCP tasks extension (async jobs) | navmesh / render job ids | 9, 14 |
| The toolbox grows itself | `Content/Python/ShovelToolsets/` | 10 |
| 230 game-AI actions, enemy fights back | `BT_Bandit` + Day 11 log | 11 |
| Generated assets land as project assets | `/Game/Challenge/Generated/` | 12 |
| Two weeks in 30 seconds | `Saved/Renders/Shovel_TwoWeeks_30s.mp4` | 14 |

## Registry

| Kind | Path / name | Since |
|---|---|---|
| Map | `/Game/Challenge/Maps/L_Valley` (World Partition) | 1 |
| Heightmap script | `Scripts/gen_valley_heightmap.py` → `Saved/Generated/valley_2017.r16` | 1 |
| Landscape actor | `Landscape` (2016² quads at (−100800, −100800), Nanite, edit layer `Layer`) | 1 |
| Landscape material | `/Game/Challenge/Landscape/M_Valley` (+ `LI_Grass/Rock/Snow/Riverbed`, `GT_Valley`) | 1 |
| Foliage | `/Game/Challenge/Foliage/{FT_Pine,FT_Rock,M_GrassCard,M_PineTwig}` | 1 |
| Water | `/Game/Challenge/Materials/M_River` on actor `RiverSurface` (Z −300) | 1 |
| Sky rig actors | `Sun`, `SkyAtmosphere`, `SkyLight`, `HeightFog`, `Clouds`, `PPV_Global` (folder `Challenge/Sky`) | 1 |
| PlayerStart | `PS_Camp` (0, −4000, 200) yaw 90 — tag `Camp` to be set on Day 2 | 1 |
| Cinematic | `/Game/Challenge/Cinematics/LS_ValleyOrbit` + actor `Cam_Orbit` | 1 |
| Imports | `/Game/Imported/AmbientCG/*`, `/Game/Imported/PolyHaven/*` (CC0) | 1 |
| Config | `DefaultEngine.ini` `EditorStartupMap` / `GameDefaultMap` = L_Valley | 1 |
| C++ module | `Source/Challenge/{Core,GAS,Interaction,Characters,Editor}/` — `AChallengeGameMode` (cvar `challenge.StartTag`), `AChallengePlayerController`, `UChallengeGameInstance`, `UChallengeAbilitySystemComponent`, `UChallengeAttributeSet`, `UChallengeMeleeAbility`, `UChallengeAbilitySystemGlobals`, `IChallengeInteractable`, `AChallengeInteractableActor`, `AChallengeCharacterBase`, `AChallengePlayerCharacter`, `AChallengeEnemyCharacter`, `UChallengeLandscapeTools`; tags in `ChallengeGameplayTags.h` | 2 |
| Config | `DefaultEngine.ini` `GlobalDefaultGameMode` (native) + `GameInstanceClass`; `DefaultGame.ini` `GameplayAbilitiesDeveloperSettings.AbilitySystemGlobalsClassName`; `Challenge.uproject` `GameplayAbilities` | 2 |
| Engine packs | `/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple`, `/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed`, `/Game/Input/{IMC_Default,IMC_MouseLook}`, `/Game/Input/Actions/IA_{Move,Look,MouseLook,Jump}`, `/Game/LevelPrototyping/*` | 2 |
| Input | `/Game/Challenge/Input/{IA_Interact,IA_Attack,IA_ToggleBoard,IMC_Challenge}` (E / LMB / Tab) | 2 |
| Blueprints | `/Game/Challenge/Core/{BP_ChallengeGameMode,BP_ChallengePlayerController}`, `/Game/Challenge/Characters/Player/BP_ChallengeCharacter` | 2 |
| Map settings | World Settings game mode override → `BP_ChallengeGameMode`; `PS_Camp` tag `Camp`; target layers Grass/Rock/Snow/Riverbed registered and painted | 2 |
| Smoke pattern | `run_pie_smoke` without `map`, `pre_pie.console ["challenge.StartTag <Tag>"]`, movement via `probe_scripts` Python `do_move` tick callback, gas attributes `ChallengeAttributeSet.<Attr>` | 2 |
| Spec vocabulary | `Saved/Generated/bp_spec_probe.json` (export_graph reference for build_blueprint_from_spec) | 2 |
| Blueprint | `/Game/Challenge/Blueprints/Interactables/BP_Campfire` (heals 10 HP/s on overlap; `HealPerSecond`, `CurrentPlayer`; prompt "Rest by the fire") | 3 |
| Materials | `/Game/Challenge/Materials/M_CampfireFlame` (unlit emissive), `MI_CampfireGlow` (unused) | 3 |
| Level actor | `Campfire` at (−3000, −3000, 0), folder `Challenge/Interactables`, non-spatial; WP package `/Game/__ExternalActors__/Challenge/Maps/L_Valley/9/IC/AEMFJTXZR9VOVI8HF7HQ9R` | 3 |
| Spec + smoke files | `Saved/Generated/bp_campfire_spec.json`, `bp_campfire_export.json`, `day3_smoke.json`, `day3_probe_damage.py`, `day3_probe_walk.py`, `day2_smoke_regression.json`, `day3_smoke_report_pie_smoke_3_212018.json` | 3 |
| Effects | `/Game/Challenge/GAS/Effects/{GE_Damage_Melee,GE_Cost_Stamina,GE_Damage_Bandit}` (Instant; Health −25 / Stamina −10 / Health −10; `Effect.Damage` asset tag; the melee GE carries `GameplayCue.Attack.Impact`) | 4 |
| Cue | `/Game/Challenge/GAS/Cues/GCN_Attack_Impact` (burst; `OnExecute` prints "GCN_Attack_Impact: hit") | 4 |
| Ability | `/Game/Challenge/GAS/Abilities/GA_MeleeAttack` (parent `ChallengeMeleeAbility`, cost `GE_Cost_Stamina`, `DamageEffect` `GE_Damage_Melee`); granted via `BP_ChallengeCharacter` ASC `StartupAbilities` | 4 |
| Enemy Blueprint | `/Game/Challenge/Characters/Enemies/BP_TrainingDummy` (Quinn, `AutoPossessAI` Disabled, capsule 42 × 96) | 4 |
| Level actor | `TrainingDummy` at (0, −3750, 97) yaw −90, folder `Challenge/Enemies`, non-spatial; WP package `/Game/__ExternalActors__/Challenge/Maps/L_Valley/E/R3/YE0P8NBEPF63PGO7FNH87C` | 4 |
| UI | `/Game/Challenge/UI/WBP_HUD` (`Health_Bar`, `Stamina_Bar`, `HealthText`, `StaminaText`; 4 Shovel attribute bindings — editor-only, see Day 6); `BP_ChallengePlayerController.HUDWidgetClass` | 4 |
| Spec + smoke files | `Saved/Generated/day4_ge_specs.json`, `day4_ga_melee_spec.json`, `day4_smoke.json`, `day4_probe_hud.py`, `day4_smoke_report_pie_smoke_3_222847.json`, `day3_smoke_regression.json`, `day3_regression_report_pie_smoke_1_221612.json` | 4 |
| C++ (Day 5) | `Source/Challenge/Interaction/ChallengeInteractionComponent` (`UChallengeInteractionComponent`: overlap → prompt, `ShowPrompt`/`HidePrompt`/`GetFocusedInteractable`, `PromptWidgetClass`, `bPromptVisible`; console command `Challenge.ShowPromptTest`), `Source/Challenge/UI/ChallengePromptWidget` (`UChallengePromptWidget`, `BindWidgetOptional` `PromptText`); `AChallengePlayerCharacter.InteractionComponent` | 5 |
| UI | `/Game/Challenge/UI/WBP_Prompt` (parent `ChallengePromptWidget`, TextBlock `PromptText` bottom-centre) — assigned to `BP_ChallengeCharacter` `InteractionComponent.PromptWidgetClass` | 5 |
| PlayerStart | `PS_Campfire` (−3000, −4500, 200) yaw 90, tag `Campfire`; WP package `/Game/__ExternalActors__/Challenge/Maps/L_Valley/5/L8/GDTDK6NBQRHYQ2T4X71NCY` | 5 |
| Spec + smoke files | `Saved/Generated/day5_smoke.json`, `day5_smoke_A.json`, `day5_probe_walk.py`, `day5_probe_prompt.py`, `day5_crash_dump_compact.json`, `day5_crash_dump_full.json`, `day5_rehearsal_dump_compact.json`, `day5_restart_result.json`, `day5_compile_output.json`, `day5_smoke_report_pie_smoke_1_021339.json`, `day5_smoke_report_pie_smoke_1_021644.json`, `day5_ShowPrompt_planted.cpp.txt`, `day5_ShowPrompt_fixed.cpp.txt`, `day4_smoke_regression_report_pie_smoke_1_014654.json` | 5 |
