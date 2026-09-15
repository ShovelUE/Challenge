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
| 1 | Sat 09-05 | #screenshotsaturday landscape | `L_Valley` (WP) + 2 km landscape sculpted/eroded/painted, grass, river, fog + sky | ✅ (painted overrides pending, see log) | 2026-09-15 | `Camp` | orbit sequence ready, not yet filmed |
| 2 | Sun 09-06 | poll (no media) | C++ framework, Manny character, Enhanced Input, GameMode with `challenge.StartTag`, startup map | 🔒 | | `Camp` | |
| 3 | Mon 09-07 | Thread #1 | `BP_Campfire` from JSON spec + auto-layout, `verify_symbols` rejects a hallucinated call, PIE proof | 🔒 | | `Camp` | |
| 4 | Tue 09-08 | PIE verification | `GA_MeleeAttack` + GEs, training dummy, `WBP_HUD` bound to attributes, `run_pie_smoke` typed assertions | 🔒 | | `Camp` | |
| 5 | Wed 09-09 | crash fix | planted null deref → `crash_get_dump` → `.cpp` fix → `crash_restart_editor` → Live Coding → PIE clean | 🔒 | | `Camp` | |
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
4. `mcp__shovel__build_run {}` → poll `build_status` until `succeeded` (never call Build.bat directly).
5. Relaunch **detached** from PowerShell with `Start-Process` on `C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe` passing the `.uproject` path as the argument. The shell returns immediately; UE is not a child of the tool call.
6. Poll `shovel_status` until `server_running` → `source.trigger_project_reindex`.
`.cpp`-body-only edits use `editor.trigger_build {wait:true}` (Live Coding). Plugin-list-only edits use `editor.restart`.

## Shared geography (cm) — every day uses these numbers

Landscape 2016×2016 quads (2.016 km) centred on the origin, placed at (−100800, −100800); quad → world:
`world = −100800 + 100·quad`. Valley axis along **X**; river along the X axis, `|y| ≤ 1200`, bed Z ≈ −600,
water surface Z −300; floor `|y| < 15000`; walls rise to ~150 m by `|y| = 80000` (peaks ~176 m).

| Landmark | Location (x, y, z) | Facing | PlayerStart tag (day) |
|---|---|---|---|
| Trailhead camp, south bank | (0, −4000, 200) | +Y toward the river | `Camp` (1) |
| Training dummy | (0, −3750, 0), faces the camp | | |
| Campfire · NPC · concept board · music | (−3000, −3000) flattened pad | | `Campfire` (−3000, −4500) yaw 90 (12) |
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
`blueprint.create_blueprint BP_Campfire parent ChallengeInteractableActor` → `build_blueprint_from_spec` (heal-over-time on overlap via `ApplyHealth`; full spec in the plan) → `auto_layout {formatter:"shovel"}` → `compile_blueprint` → place at (−3000, −3000). On camera: `source.verify_symbols ["AChallengeCharacterBase::ApplyHealth", "AChallengeCharacterBase::RestoreFullHealth", "UKismetSystemLibrary::K2_SetTimer"]` — the second is rejected (`class_only`). End: smoke (probe damages the player at t=1, walk to the campfire, `player_hp gt 60 final`), PIE at `Camp`.

### Day 4 — PIE verification (assets only)
`gas.build_effect_from_spec` GE_Damage_Melee (Health −25) / GE_Cost_Stamina (−10) / GE_Damage_Bandit (−10) → `create_gameplay_cue_notify GCN_Attack_Impact` + `link_cue_to_effect` → `build_ability_from_spec GA_MeleeAttack {parent_class:"ChallengeMeleeAbility", tag Ability.Attack.Melee, cost GE_Cost_Stamina}` + `set_cdo_property DamageEffect` → `grant_ability_to_pawn` → `BP_TrainingDummy` (parent ChallengeEnemyCharacter, `AutoPossessAI: Disabled`) at (0, −3750) → `WBP_HUD` (`create_hud_element health_bar`, `HealthText`/`StaminaText` TextBlocks set `IsVariable`, `bind_widget_to_attribute` ×3) → PC CDO `HUDWidgetClass`. Smoke (full JSON in the plan): sample `dummy_hp`/`player_hp`/`stamina` (gas), `vel` (property); LMB press at 1 s; python probe prints `CHALLENGE_HUD health_text=100 stamina_text=90` as `must_present`; expect dummy 100 → `becomes_within 75 in 2 s` → `eq 75 final`, player 100 always, stamina 90 final, `no_error`. End: PIE at `Camp`.

### Day 5 — crash fix
Prep C++ cycle: `UChallengeInteractionComponent` with `ShowPrompt` dereferencing an unset `PromptWidget` (bug is real: `PromptWidgetClass` never assigned on the BP); console command `Challenge.ShowPromptTest`. Rehearse off camera (`crash_origin` must be `game`). Save everything. Take: PIE → walk into the campfire sphere → crash → `crash_get_dump {compact:true}` (has_fresh_dump, known_issue empty, origin game) → `crash_get_dump` full stack → `source.read_source` → `.cpp`-only null guard → `crash_restart_editor` → `editor.trigger_build {wait:true}` (Live Coding) → smoke (`InteractionComponent.bPromptVisible becomes_true_within 3`, `no_error`). End: PIE at `Camp`, prompt shows, no crash.

### Day 6 — checkpoints, save, Game Pass board
`ui.scaffold_save_game` / `scaffold_save_subsystem`, `AChallengeCheckpoint`, `FChallengeGamePassRow`, GameMode `SetActiveCheckpoint`/`RespawnPlayer`, PC `ToggleGamePassBoard` → C++ cycle → `blueprint.create_data_table DT_GamePass` (14 rows = this board) → `ui.build_ui_from_spec WBP_GamePassBoard` → `BP_GamePassBoard` at the camp, `BP_Checkpoint` at Ford (0, −2000), EnemyCamp (6000, 2500), Cave (12000, 10600) + PlayerStarts `Ford`/`EnemyCamp`/`Cave`. End: smoke (E at Ford → `game_mode.ActiveCheckpointTag eq "Ford"`), PIE at `Ford`.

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
Concept art: Blender render (PolyHaven HDRI + scene) → `editor.import_texture T_Concept_Valley` → `M_ConceptBoard` on a plane at the campfire. Character: Hyper3D text-to-3D (key) → Poly Pizza / Sketchfab CC0 → VRM; auto-rig in Blender (`ARMATURE_AUTO`), procedural walk, FBX → `mesh.import_mesh {import_as_skeletal, import_animations}` → `NPC_Ranger` at (−3000, −2700). Audio: `Scripts/tts_line.ps1` (System.Speech) + `Scripts/synth_audio.py` (stdlib WAV: whoosh, hit, chime, 24 s theme) → `ui.import_sound_from_bytes` / `AssetImportTask` → MetaSound wrappers → `AmbientSound` music at the campfire, trigger + voice line, whoosh on the attack cue. Copy must say what really happened. End: PIE at `Campfire`.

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
1. **Shovel bug** — `landscape.paint_weight_layer` writes weight data with `SetAlphaData` but never registers the layer info as a target layer (`ALandscapeProxy::AddTargetLayer`), so `get_landscape_info.weight_layers` stays empty, painted overrides do not render, and `foliage.scatter_foliage_on_layer` fails with "Weight layer 'Grass' not found". Python cannot fix it (`TargetLayers` is read-only, `EditorApplySpline` does not register either). **Day 2:** add a small editor-only C++ helper (`UChallengeLandscapeTools::RegisterTargetLayers` → `ULandscapeInfo::CreateTargetLayerSettingsFor`) in the Day 2 build, then re-paint Grass (floor y 830–1186), Snow (y 0–180, 1836–2016), Riverbed (y 992–1024) and paint the test Rock rect at quads (1020–1060, 955–985) back to Grass.
2. Grass cards are hard to see at distance; re-tune density/scale after the layers register.
3. PolyHaven glTF imports arrive as JPG (alpha lost) — any new plant needs a luminance-masked material like `M_PineTwig`.
4. First `save_level` on this WP map blocked the game thread ~80 s and the proxy reported "editor not running"; the editor was fine. Wait and re-poll `shovel_status` instead of relaunching.
5. Clear pines within 15 m of the camp pad (`foliage.remove_foliage_in_radius`) before placing the campfire on Day 3.
6. Set the World Partition runtime loading range on WorldSettings before the Day 2 smoke test.

## Claim ledger

| Calendar claim | Proof in this project | Day |
|---|---|---|
| "34 landscape actions, one sentence" — sculpt, erode, paint, grass | `L_Valley` landscape + actions listed in the Day 1 log | 1 |
| Blueprints build from a JSON spec, Sugiyama auto-layout | `BP_Campfire`, `BP_Boulder` | 3, 7 |
| Hallucinated engine calls die before the compiler | `verify_symbols` verdict in the Day 3 log | 3 |
| Assert on state, not screenshots | Day 4 / 11 expectations tables | 4, 11 |
| Crash fixed before the dialog closed | Day 5 log (dump summary, restart, Live Coding) | 5 |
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
