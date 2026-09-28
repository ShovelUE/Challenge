# Challenge Game Pass — 14 calendar days, 14 sessions, one growing game

## Context

`Docs/x-content-calendar.md` is a 14-day X/Twitter content calendar (2026-09-05 → 2026-09-18) for the
Shovel plugin. Every media day claims something Shovel can do in Unreal ("sculpt a foggy alpine
valley", "assert on GAS state in PIE", "fix a crash before the dialog closes", "dig a cave in Mesh
Partition terrain", "build a patrol→investigate→chase→melee enemy", "generate a character, SFX, voice
and music") and needs a clip to prove it. The project `Challenge` is a **blank UE 5.8 C++ project**
(empty Content, boilerplate module only) with Shovel 0.29.0 live in the editor.

User decisions (confirmed):
- **Shape:** one game that grows every day, in one persistent map. Day 14's wrap is a real playthrough.
- **Days:** all 14 calendar days map 1:1 to sessions. The five media-free days (2, 6, 9, 10, 13)
  are short infrastructure sessions that later days depend on.
- **Concept:** third-person action in a foggy alpine valley: river, one GAS melee ability, health HUD,
  a bandit camp with patrol/investigate/chase/melee AI, a cave carved into the mountainside, generated
  assets, a 30 s montage.
- **Kickoff:** after plan approval, this session creates the tracking doc and runs **Day 1**.
- **Tracking:** new doc `Docs/challenge-game-pass.md` ("the board") is the single source of truth for
  progress. Each session reads it first and updates it last. It also carries a condensed brief for
  every day (copied from this plan on Day 1) so a fresh session never depends on this plan file.

## Verified environment (2026-09-15)

| Fact | Consequence |
|---|---|
| UE 5.8, DX12, Lumen + VSM + ray tracing + Substrate on | heavy renderer; keep the landscape at 2 km |
| Shovel 0.29.0: 34 namespaces / 1696 actions; licence "valid until 2026-09-15" | **licence date is today** — check `shovel_status` at every session start |
| No `asset` namespace (no MonolithAssetGen module) | no Meshy/fal/ElevenLabs; Day 12 = Blender MCP + `import` namespace + local synthesis |
| Blender 5.2 installed, Blender MCP configured, **addon not connected** | Day 12 needs Blender open with the addon; Day 14 uses `blender.exe -b` headless (bundled ffmpeg; none on PATH) |
| UE Python 3.11 has no numpy/PIL; host Python 3.13 has Pillow only | heightmap/WAV generation uses stdlib (`array`, `wave`, `math`) |
| `Shovel.uplugin` already loads GameplayAbilities, MeshPartition (editor), PythonScriptPlugin, Water, LandscapePatch, Landmass, MovieRenderPipeline | `gas`/`meshterrain` work now; the **game target** still needs `GameplayAbilities` (Day 2) and `MeshPartition` (Day 8) in `Challenge.uproject` |
| `source.verify_symbols` → "Engine source DB not available" | kick `source.trigger_reindex` on Day 1 (background); Day 3 needs it |
| `QUIT_EDITOR` is on the `run_console_command` deny-list | quit via Python `unreal.SystemLibrary.quit_editor()` |
| UBT cannot build while the editor holds the DLL | C++ days: quit → `build_run` → relaunch detached |
| Manny/Quinn/ABP_Unarmed/IA/IMC live in `C:\Program Files\Epic Games\UE_5.8\Templates\TemplateResources\High\{Characters,Input,LevelPrototyping}\Content` | copy verbatim to `Content\Characters`, `Content\Input`, `Content\LevelPrototyping` (hard `/Game/...` paths inside); never copy `TP_ThirdPerson\Content\ThirdPerson` or `Variant_*` |
| PolyHaven + AmbientCG import need no keys; Sketchfab token empty; `from_polyhaven` models only | free CC0 meshes/materials for grass, rocks, pines |
| `run_pie_smoke.sample_spec` sources = `anim|property|gas|blackboard`; `paint_weight_layer` is rect-only; landscape coords are quads, heights `uint16 = 32768 + Z_cm×1.28`; `spawn_actor` takes class short names; `render_sequence` = PNG frames, no UMG; `capture_pie_movement_clip` ≤ 20 fps | shapes the specs below |
| VRM4U enabled as a load-bearing workaround (`Docs/BugReport-…VRM4U.md`) | never remove |
| Not a git repo; project rules: C++23, private functions last, keep ToDo comments, `.md` only in `Docs/`, player actions public `BlueprintCallable`, compile ⇒ restart, never launch UE from a process-owning script, no `git add/commit`, end every session in PIE at the built location | applied throughout |

## Tracking doc: `Docs/challenge-game-pass.md`

Created on Day 1 (step 0), updated at the end of every session. Sections:
1. **Board** — one row per day: `Day | Date | Post | Build goal | Status (🔒/🔄/✅/⚠️) | Session date | PIE tag | Clip filmed`.
2. **Session protocol** — start: read the board, `shovel_status` (licence + editor), open `L_Valley`,
   re-run the previous day's smoke to catch regressions, mark the row 🔄. Build: C++ first (batch),
   then content. End: `save_packages`, `validate_map`, smoke, PIE at the day's tag + screenshot, day
   log, row ✅, carry-over ToDos.
3. **Day briefs** — the 14 condensed briefs from this plan (goal, steps, action names, smoke spec, end tag).
4. **Day logs** — per completed day: deliverables (asset/class/config paths), Shovel actions used (per
   namespace — feeds the calendar's claim sheet), verification table (`id | op | var | expected |
   observed | t | PASS/FAIL` + `ok/log_ok/sample_ok/expectations_ok/stable_ok`), clip notes (camera,
   what to film, sped-up or not), blockers.
5. **Claim ledger** — calendar claim → what in the project proves it.
6. **Registry** — every path the game depends on (maps, PlayerStart tags, classes, assets, scripts).

## Cross-cutting mechanics

### Principle: C++ on infrastructure days, media days asset-only
Framework C++ lands on Days 2, 6, 9 (plus a short prep cycle before filming on Day 5), so filmed
days (1, 3, 4, 7, 8, 11, 12, 14) never wait on a compile or restart.

### The C++ cycle (Days 2, 5-prep, 6, 9)
1. Batch all header/.cpp/`Build.cs`/`.uproject` changes; pre-flight with `source.lint_header` and
   `source.suggest_build_cs_deps`.
2. `editor.stop_pie` if active → `editor.list_dirty_packages` → `editor.save_packages` until clean.
3. Quit: `python_query.execute_script {code:"import unreal\nunreal.SystemLibrary.quit_editor()"}`
   (transport error = success). Fallback `(Get-Process UnrealEditor).CloseMainWindow()`. Never
   `Stop-Process -Force` unless hung. Confirm `Get-Process UnrealEditor` returns nothing.
4. `mcp__shovel__build_run {}` → poll `build_status {task_id}` ~10 s until `succeeded` (read `errors[]`).
   Never call `Build.bat` directly.
5. Relaunch detached (shell returns immediately, UE is not a child of the call):
   `Start-Process -FilePath 'C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe' -ArgumentList '"C:\Users\Daniel\Documents\Unreal Projects\Challenge\Challenge.uproject"'`
6. Poll `shovel_status` every 5 s until `server_running` (cap ~4 min).
7. `source.trigger_project_reindex`.
`.cpp`-body-only edits: `editor.trigger_build {wait:true}` (Live Coding) + `get_compile_output`.
Plugin-list-only edits (Day 8): `editor.restart`. After a crash (Day 5): `crash_get_dump` →
`crash_restart_editor` (spawns detached itself) → `trigger_build`.

### C++ framework (`Source/Challenge/`, module `Challenge`)
C++23, `TObjectPtr<>`, private functions after public ones at file end, keep every `// ToDo`.
ASC on the Character (single player; enemies need ASCs; smoke `source:"gas"` reads it directly).

| Day | File(s) | Class | Purpose / public API (player actions `UFUNCTION(BlueprintCallable)`) |
|---|---|---|---|
| 2 | `Challenge.h/.cpp` | — | `LogChallenge` category |
| 2 | `ChallengeGameplayTags.h/.cpp` | native tags | `Ability.Attack.Melee`, `Effect.Damage`, `Effect.Heal`, `State.Dead`, `Team.Player`, `Team.Bandit` |
| 2 | `Core/ChallengeGameInstance` | `UChallengeGameInstance` | `Init()` → `UAbilitySystemGlobals::Get().InitGlobalData()` |
| 2 | `Core/ChallengeGameMode` | `AChallengeGameMode : AGameModeBase` | `ChoosePlayerStart` honours cvar `challenge.StartTag` vs `PlayerStartTag` (how every session "enters PIE at the location"); Day 6 adds `SetActiveCheckpoint`/`RespawnPlayer` |
| 2 | `Core/ChallengePlayerController` | `AChallengePlayerController` | `DefaultMappingContexts` in `SetupInputComponent`; `HUDWidgetClass` created in `OnPossess`; Day 6 `ToggleGamePassBoard()`; Day 9 `AmbientMusic` |
| 2 | `GAS/ChallengeAbilitySystemComponent` | `UChallengeAbilitySystemComponent` | `StartupAbilities` (name contains "Ability" for `grant_ability_to_pawn`), `StartupEffects`, `GrantStartup()` once |
| 2 | `GAS/ChallengeAttributeSet` | `UChallengeAttributeSet` | Health, MaxHealth, Stamina, MaxStamina, AttackPower; `ATTRIBUTE_ACCESSORS`; clamp in `PreAttributeChange`/`PostGameplayEffectExecute`. Generate via `gas.create_attribute_set {mode:"cpp"}`, then normalise |
| 2 | `GAS/ChallengeAbilitySystemGlobals` | from `gas.bootstrap_gas_foundation {project_name:"Challenge"}` | move under `GAS/`, register in `DefaultGame.ini` |
| 2 | `GAS/ChallengeMeleeAbility` | `UChallengeMeleeAbility : UGameplayAbility` | `DamageEffect`, `Range=300`, `Radius=80`; `ActivateAbility` = commit → avatar `PerformMeleeSweep` → end. Parent of `GA_MeleeAttack` / `GA_BanditStrike` |
| 2 | `Interaction/ChallengeInteractable` | `IChallengeInteractable` | `Interact(AActor*)`, `GetInteractPrompt()` |
| 2 | `Interaction/ChallengeInteractableActor` | `AChallengeInteractableActor` | Mesh + 250 cm `InteractionSphere`, `OnInteracted` BP event; parent of BP_Campfire (3), BP_Checkpoint/BP_GamePassBoard (6) |
| 2 | `Characters/ChallengeCharacterBase` | `AChallengeCharacterBase : ACharacter, IAbilitySystemInterface` | ASC + AttributeSet subobjects; `InitAbilityActorInfo` in `PossessedBy` **and** `BeginPlay`; `ApplyHealth(Delta)`, `GetHealth()`, `IsDead()`, `PerformMeleeSweep(Radius, Damage, Effect)` (sphere sweep on `ECC_Pawn`, applies GE or `ApplyHealth`, `MakeNoise`); `OnDeath` → `State.Dead`; 0.4 s footstep `UAISense_Hearing::ReportNoiseEvent` while moving |
| 2 | `Characters/ChallengePlayerCharacter` | `AChallengePlayerCharacter` | boom + follow cam, stimuli source (Sight, Hearing), `UInputAction` props, `DoMove/DoLook/DoJumpStart/DoJumpEnd/DoInteract/DoAttack/DoToggleBoard` (`DoAttack` → `TryActivateAbilitiesByTag(Ability.Attack.Melee)`, fallback `PerformMeleeSweep`) |
| 2 | `Characters/ChallengeEnemyCharacter` | `AChallengeEnemyCharacter` | `AutoPossessAI = PlacedInWorldOrSpawned`, `MeleeRange/MeleeDamage`, `PatrolPoints` (EditInstanceOnly), `DoMeleeAttack()`, `GetNextPatrolPoint()`; also parent of BP_TrainingDummy |
| 5-prep | `Interaction/ChallengeInteractionComponent` | `UChallengeInteractionComponent` | prompt widget; **planted bug**: `ShowPrompt` dereferences `PromptWidget` with no null check while `PromptWidgetClass` is unset on the BP → access violation in `UnrealEditor-Challenge.dll` (origin `game`). Fix is `.cpp`-only |
| 6 | `Save/ChallengeSaveGame`, `Save/ChallengeSaveSubsystem` | via `ui.scaffold_save_game` / `scaffold_save_subsystem` | `CheckpointTag`, `Health`, `DayStatus[]`; `SaveCheckpoint(FName)`, `LoadLatest()` |
| 6 | `Interaction/ChallengeCheckpoint` | `AChallengeCheckpoint` | `CheckpointTag`; interact → GameMode + save + voice line (12) |
| 6 | `Data/ChallengeGamePassRow.h` | `FChallengeGamePassRow`, `EChallengeDayStatus` | backs `DT_GamePass` (14 rows mirroring the board) |
| 9 | `AI/ChallengeAIController` | `AChallengeAIController : AAIController` | team 1; `RunBehaviorTree` on possess; perception (Sight 2500/3000/80°, affiliation enemies + **neutrals** — the player has no team; Hearing 2500, max age 5) with `OnTargetPerceptionUpdated` → blackboard `TargetActor`, `bCanSeePlayer`, `LastKnownLocation`; lost sight → `NoiseLocation`, `bHasNoise` |
| 9 | `AI/BTTask_ChallengeMeleeAttack`, `AI/BTTask_ChallengeNextPatrolPoint` | `UBTTask_*` | referenced by `node_class` in the Day 11 spec (packaging-safe; Shovel's editor-only `BTTask_TryActivateAbility` is the alternative) |

`Challenge.Build.cs` (Day 2, one edit): Public `Core, CoreUObject, Engine, InputCore, EnhancedInput,
GameplayAbilities, GameplayTags, GameplayTasks, AIModule, UMG, NavigationSystem`; Private `Slate, SlateCore`.
`Challenge.uproject`: Day 2 `GameplayAbilities`; Day 8 `MeshPartition` (+ `MeshTerrainMode` editor-only).

### Map, config, shared geography (cm; every session uses these numbers)
- Map `/Game/Challenge/Maps/L_Valley`, **World Partition**, landscape 2016×2016 quads (2.016 km) centred on
  the origin; valley axis along **X**, river along the X axis at `|y| ≤ 1200` (bed Z ≈ −600), floor
  `|y| < 15000`, walls rise to +220 m by `|y| = 80000`. Quad→world: `world = −100800 + 100·quad`.
- `DefaultEngine.ini` Day 1: `EditorStartupMap`/`GameDefaultMap` = `/Game/Challenge/Maps/L_Valley.L_Valley`.
  Day 2: `GlobalDefaultGameMode=/Game/Challenge/Core/BP_ChallengeGameMode.BP_ChallengeGameMode_C`,
  `GameInstanceClass=/Script/Challenge.ChallengeGameInstance`; `DefaultGame.ini` AbilitySystemGlobals (2),
  `+MapsToCook` (13).
- WP + smoke: set a large runtime-grid loading range on WorldSettings (`editor.set_actor_uproperties`) or
  mark gameplay actors `bIsSpatiallyLoaded=false`, otherwise `sample_spec` on distant actors latches unresolved.
- Landmarks and tagged PlayerStarts (`editor.author_map_settings` + `PlayerStartTag`):

| Landmark | Location (x, y, z) | Facing | PlayerStart tag |
|---|---|---|---|
| Trailhead camp (south bank) | (0, −4000, 200) | +Y (north, toward the river) | `Camp` (Day 1) |
| Training dummy (4) | (0, −3750, 0) faces the camp | | |
| Campfire (3), NPC + concept board + music (12) | (−3000, −3000) flattened pad | | `Campfire` (−3000, −4500) yaw 90 (Day 12) |
| Ford (shallow crossing, checkpoint 6) | (0, 0) flattened to Z −150; checkpoint at (0, −2000) | | `Ford` (0, −2500) yaw 90 (Day 6) |
| Boulder slope (7) | (6000, −16000) on the south wall foot | | `Boulder` (6000, −12000) yaw −90 (Day 7) |
| Bandit camp (11), north bank | (6000, 6000); patrol points (5400, 6000) / (6600, 6000) | | `EnemyCamp` (6000, 2500) yaw 90 (Day 6 checkpoint + Day 11) |
| Cave hill (8) | Mesh Terrain at (12000, 14000); mouth at (12000, 11200); chamber (13000, 14100) | | `Cave` (12000, 10600, 150) yaw 90 (Day 8) |
| Nav bounds (9) | centre (6000, 5000), extent (9000, 10000, 1500) | | |
| Cine cameras | `Cam_Orbit` (valley), `Cam_Campfire`, `Cam_Chase`, `Cam_Cave` | | |

### Content conventions
`/Game/Challenge/`: `Maps`, `Core`, `Characters/Player` (BP_ChallengeCharacter), `Characters/Enemies`
(BP_Bandit, BP_TrainingDummy), `Input` (IA_Interact, IA_Attack, IA_ToggleBoard, IMC_Challenge),
`GAS/{Abilities,Effects,Cues}`, `UI` (WBP_HUD, WBP_GamePassBoard), `Blueprints/Interactables` (BP_Campfire,
BP_Checkpoint, BP_Boulder, BP_GamePassBoard), `AI` (BB_Bandit, BT_Bandit, AIC_Bandit, MI_Bandit_Red),
`Audio/{Classes,SFX,Music,Voice}`, `Data` (DT_GamePass), `Landscape` (M_Valley, LI_*, GT_Valley),
`Foliage` (SM_GrassClump, FT_Pine, FT_Rock), `Materials` (M_River, M_RockTriplanar, M_ConceptBoard),
`Terrain` (MPD_Crag, SM_CaveTunnel), `Generated/{Art,Characters,Audio}` (12), `Cinematics` (LS_*).
Imports under `/Game/Imported/{AmbientCG,PolyHaven}`. Engine packs at `/Game/Characters`, `/Game/Input`,
`/Game/LevelPrototyping`. Kept scripts in `Scripts/` (heightmap, audio synth, TTS, montage). Disk scratch in
`Saved/Generated/`, renders in `Saved/Renders/`. Runtime tools in `Content/Python/ShovelToolsets/`.

### Every session ends the same way
`editor.save_packages` → `editor.validate_map` → one `run_pie_smoke` (`stages.pre_pie.console
["challenge.StartTag <Tag>"]` from Day 2 on) → `editor.run_console_command "challenge.StartTag <Tag>"` →
`editor.start_pie` left running → `editor.capture_viewport` (check `capture_validity.captured_ok`) →
board row + day log. Stop PIE before any landscape/foliage/meshterrain edit.

## Day-by-day plan

### Day 1 — Sat 09-05 — the foggy alpine valley (landscape)
**Step 0**: create `Docs/challenge-game-pass.md` (board, protocol, all 14 briefs, empty logs, registry).
Kick `source.trigger_reindex` (background). Write `EditorStartupMap`/`GameDefaultMap` into `DefaultEngine.ini`.
**Pre-flight (off camera, ~20 min)**:
1. `import.from_ambientcg` Grass005, Rock030, Snow006, Gravel023 → MIC + textures under `/Game/Imported/AmbientCG`;
   `project.search` to learn the exact texture paths. `import.from_polyhaven` grass_bermuda_01, moon_rock_02,
   pine_sapling_small (async → `shovel_get_async_job`); `mesh.create_handle` → `mesh_simplify {target_triangles:1500}`
   → `save_handle` `/Game/Challenge/Foliage/SM_GrassClump`; `mesh.set_mesh_nanite` on the pine.
2. `landscape.create_grass_type GT_Valley` (referenced by the material) → `add_grass_variety {mesh_path:SM_GrassClump, density:250, start_cull_distance:6000, end_cull_distance:9000, random_rotation:true, align_to_surface:true}`.
3. Landscape material `material.create_material /Game/Challenge/Landscape/M_Valley` + `build_material_graph {asset_path, graph_spec:{…}}`
   (wrapper key required): `LandscapeLayerCoords` → 8 `TextureSample`s; slope mask `VertexNormalWS.B` →
   `(z−0.70)/0.25` → saturate → one-minus = rock; height mask `WorldPosition.B` → `(z−15000)/3000` = snow;
   `LinearInterpolate` grass→rock→snow (colour + normal); painted overrides via `LandscapeLayerWeight`
   `Riverbed`/`Snow`/`Grass`; `LandscapeGrassOutput` (`GrassTypes` ImportText literal → GT_Valley; python
   `MaterialEditingLibrary` fallback). `validate_material`, `recompile_material`. Water `M_River`
   (Translucent, BaseColor (0.02,0.08,0.09), Opacity 0.55, Roughness 0.05).
4. Heightmap on the host (`Scripts/gen_valley_heightmap.py`, stdlib `array('H')` → 2017×2017 `.r16`):
   `uint16 = clamp(32768 + Z_cm×1.28)`; Z = smoothstep walls (floor ±150 m, 220 m walls by ±800 m) +
   2-octave value-noise spurs + closed valley ends (keep a river notch) + parabolic river channel
   (−600 cm at `|y| < 1200`). Output `Saved/Generated/valley_2017.r16`.
**Filmed sequence (the "one sentence")**:
1. New WP map: `python.execute_script` `unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).new_level("/Game/Challenge/Maps/L_Valley", True)` → `editor.save_level`.
   Fallback: `new_level_from_template(..., "/Engine/Maps/Templates/OpenWorld")` and sculpt its existing landscape (`edit_layer_name:"Base Landscape"`).
2. `landscape.create_landscape {size_quads:{x:2016,y:2016}, component_size:{quads_per_section:63, sections_per_component:2}, location:{x:-100800,y:-100800,z:0}, material:"/Game/Challenge/Landscape/M_Valley", flat_height:0}` → `get_landscape_info` (bounds 0..2016, layer name). On WP: `load_landscape_region` over the full extent (keep the handle).
3. `landscape.import_heightmap {landscape_name, file_path:".../valley_2017.r16"}` (dims must equal `(quads+1)²`) → poll async job.
4. Erode the slopes: `erode_heightmap {center_xy, radius:360, iterations:16, talus_angle:32, transfer_rate:0.5}` ×6 at x∈{300,1008,1716}, y∈{560,1456}; ridge passes at y 150 / 1866 (radius 300, talus 38).
5. `smooth_heightmap {center_xy:{x:1008,y:1008}, radius:600, falloff:0.6, strength:0.5, iterations:2}`;
   `flatten_heightmap` pads: camp quad (1008, 968) r40 → Z 0; campfire (978, 978) r30 → Z 0; ford (1008, 1008) r15 → Z −150.
6. `create_layer_info` Grass/Rock/Snow/Riverbed → `paint_weight_layer` rects (quads): Grass floor y 830–1186 (additive);
   Snow y 0–180 and 1836–2016; Riverbed y 992–1024 (layered, last) → `get_landscape_info.weight_layers` shows all four.
7. Foliage: `foliage.create_foliage_type FT_Pine {random_yaw, random_scale 1.6–2.6, ground_slope_angle 0–32}` →
   `scatter_foliage_on_layer {landscape:"Landscape", layer_name:"Grass", density:0.5, threshold:0.3, min_spacing:1200, count:2500, seed:7}` (dry run first);
   `FT_Rock` from moon_rock_02 → `scatter_foliage_rect` along the banks (count 600, min_spacing 700).
8. `set_landscape_nanite {enable:true}` (deferred build; start it early, watch `editor.tail_log`).
9. River surface: `mesh.spawn_actor {class_or_mesh:"/Engine/BasicShapes/Plane", location:[0,0,-300], scale:[2020,0.36,1], name:"RiverSurface", properties:{"StaticMeshComponent.OverrideMaterials":[M_River]}}`.
10. Sky/fog rig: `mesh.place_light {type:"directional", rotation:[-22,-35,0], intensity:6, temperature:5200, mobility:"Movable", name:"Sun"}` + `set_actor_uproperties` (`bAtmosphereSunLight`, `bCastCloudShadows`); `mesh.spawn_actor` SkyAtmosphere, SkyLight (Movable, real-time capture), ExponentialHeightFog (`FogDensity 0.06`, `FogHeightFalloff 0.3`, volumetric on, scattering 0.4), VolumetricCloud; `editor.spawn_post_process_volume {unbound:true, auto_exposure:{method:"Manual", bias:0.8}}`.
11. `editor.author_map_settings {player_starts:[{location:[0,-4000,200], rotation:[0,90,0], name:"PS_Camp"}], save:true}` (tag later).
12. `save_level`, `unload_landscape_region`.
**Orbit for the clip**: `python.execute_script` slate-tick orbit (300° sweep in 10 s, radius 120 m, height 70 m) or
`sequencer.create_sequence LS_ValleyOrbit` + 8 keyframes (yaw −150…+150, stay inside (−180,180]) + `add_camera_cut` (reused Day 14).
**End**: `editor.move_camera [-9000,-9000,9000]` + `look_at [0,0,0]` → `capture_viewport` → `editor.start_pie` (engine default pawn at PS_Camp). **Record**: landscape name/extent, layer/material/foliage paths, ~18 of 34 landscape actions used.
**Riskiest**: the landscape material (grass-output literal, Substrate compile) → build/validate in pre-flight; `create_landscape` inside WP → fall back to the OpenWorld template landscape.

### Day 2 — Sun 09-06 — infrastructure: framework, character, input, startup map
1. Generators first: `gas.bootstrap_gas_foundation {project_name:"Challenge"}`, `gas.create_attribute_set {mode:"cpp", …}`; move outputs under `Source/Challenge/GAS/` and normalise to project style.
2. Write all Day-2 C++ from the framework table, `Build.cs` deps, `.uproject` `GameplayAbilities`, ini lines.
3. C++ cycle. While the editor is down, copy the three template packs into `Content\Characters`, `Content\Input`, `Content\LevelPrototyping`.
4. `blueprint.create_blueprint` `BP_ChallengeGameMode`, `BP_ChallengePlayerController`, `BP_ChallengeCharacter` (parent `ChallengePlayerCharacter`; Mesh `/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple`, AnimClass `ABP_Unarmed`, mesh offset (0,0,−96) yaw −90, IA_* CDO refs); `input.create_action` IA_Interact/IA_Attack/IA_ToggleBoard + `create_mapping_context IMC_Challenge` + `add_key_mapping` E / LeftMouseButton / Tab; PC CDO `DefaultMappingContexts = [/Game/Input/IMC_Default, /Game/Input/IMC_MouseLook, /Game/Challenge/Input/IMC_Challenge]`.
5. `editor.author_map_settings {game_mode_override:BP_ChallengeGameMode}`; set `PlayerStartTag=Camp` on PS_Camp; WorldSettings loading range.
6. Hand-build one tiny BP and `blueprint.export_graph` it to learn the exact spec vocabulary for Day 3.
7. Confirm Shovel settings `Allow Restart On Crash` and `editor.restart` are enabled; confirm `source.trigger_reindex` finished.
**End**: smoke `pawn_class:"ChallengeCharacter"`, W down 1 s/up 3 s → `vel.len gt 50 ever`, `no_error`; PIE at `Camp`. **Record**: classes, deps, plugins, build task id, index status.
→ **Detailed, verified execution plan for this day: see "Day 2 execution plan" at the end of this file.**

### Day 3 — Mon 09-07 — Thread #1: Blueprint from spec + auto-layout + symbol check
1. `blueprint.create_blueprint BP_Campfire parent ChallengeInteractableActor` → `blueprint.build_blueprint_from_spec` (spec below) → `blueprint.auto_layout {formatter:"shovel"}` → `compile_blueprint` → `mesh.place_blueprint_actor` at (−3000, −3000).
2. On-camera rejection: `source.verify_symbols {symbols:["AChallengeCharacterBase::ApplyHealth", "AChallengeCharacterBase::RestoreFullHealth", "UKismetSystemLibrary::K2_SetTimer"]}` → the second returns `exists:false, evidence:"class_only"`.
3. Spec (verified params `asset_path, variables[], components[], nodes[{id,type,…}], connections[], pin_defaults[], auto_compile`; node `type` = `CustomEvent`, `CallFunction`, or any `UK2Node_*`):
```json
{"asset_path":"/Game/Challenge/Blueprints/Interactables/BP_Campfire",
 "variables":[{"name":"HealPerSecond","type":"Float","default_value":"10.0","instance_editable":true},
              {"name":"CurrentPlayer","type":"Object:ChallengeCharacterBase"}],
 "components":[{"name":"FireLight","class":"PointLightComponent","parent":"Mesh"}],
 "nodes":[{"id":"begin","type":"UK2Node_Event","event_name":"ReceiveActorBeginOverlap"},
          {"id":"cast","type":"UK2Node_DynamicCast","cast_class":"ChallengeCharacterBase"},
          {"id":"setP","type":"UK2Node_VariableSet","variable_name":"CurrentPlayer"},
          {"id":"timer","type":"CallFunction","function_name":"K2_SetTimer","target_class":"KismetSystemLibrary"},
          {"id":"tick","type":"CustomEvent","event_name":"HealTick"},
          {"id":"getP","type":"UK2Node_VariableGet","variable_name":"CurrentPlayer"},
          {"id":"getH","type":"UK2Node_VariableGet","variable_name":"HealPerSecond"},
          {"id":"heal","type":"CallFunction","function_name":"ApplyHealth","target_class":"ChallengeCharacterBase"},
          {"id":"end","type":"UK2Node_Event","event_name":"ReceiveActorEndOverlap"},
          {"id":"clear","type":"CallFunction","function_name":"K2_ClearTimer","target_class":"KismetSystemLibrary"}],
 "connections":[{"source":"begin","source_pin":"Then","target":"cast","target_pin":"execute"},
                {"source":"begin","source_pin":"OtherActor","target":"cast","target_pin":"Object"},
                {"source":"cast","source_pin":"Then","target":"setP","target_pin":"execute"},
                {"source":"cast","source_pin":"AsChallengeCharacterBase","target":"setP","target_pin":"CurrentPlayer"},
                {"source":"setP","source_pin":"Then","target":"timer","target_pin":"execute"},
                {"source":"tick","source_pin":"Then","target":"heal","target_pin":"execute"},
                {"source":"getP","source_pin":"CurrentPlayer","target":"heal","target_pin":"self"},
                {"source":"getH","source_pin":"HealPerSecond","target":"heal","target_pin":"Delta"},
                {"source":"end","source_pin":"Then","target":"clear","target_pin":"execute"}],
 "pin_defaults":[{"node_id":"timer","pin_name":"FunctionName","value":"HealTick"},
                 {"node_id":"timer","pin_name":"Time","value":"1.0"},
                 {"node_id":"timer","pin_name":"bLooping","value":"true"},
                 {"node_id":"clear","pin_name":"FunctionName","value":"HealTick"}],
 "auto_compile":true}
```
**End**: smoke — probe at t=1 calls `ApplyHealth(-40)` on the player, `input_events` walk west to the campfire, expect `player_hp gt 60 when final`, `no_error`; PIE at `Camp`. **Record**: spec path, node count, `verify_symbols` verdict.
→ **Detailed, verified execution plan for this day: see "Day 3 execution plan" at the end of this file** (the spec above is superseded there: native overlap events cannot come from the spec builder, pin names are lowercase, the cast pin is `AsChallenge Player Character`).

### Day 4 — Tue 09-08 — PIE verification (GAS ability + HUD + typed assertions) — assets only
1. `gas.add_gameplay_tags` for any tag not native (`GameplayCue.Attack.Impact`).
2. `gas.build_effect_from_spec` → `GE_Damage_Melee` (Instant, `UChallengeAttributeSet.Health` −25), `GE_Cost_Stamina` (Stamina −10), `GE_Damage_Bandit` (Health −10) under `/Game/Challenge/GAS/Effects/` (if the qualified attribute is rejected use `"Health"`).
3. `gas.create_gameplay_cue_notify GCN_Attack_Impact` (burst) + `link_cue_to_effect` GE_Damage_Melee.
4. `gas.build_ability_from_spec` → `GA_MeleeAttack` (`parent_class:"ChallengeMeleeAbility"`, InstancedPerActor, LocalPredicted, AbilityTags `Ability.Attack.Melee`, ActivationBlocked `State.Dead`, cost `GE_Cost_Stamina`) → `set_cdo_property DamageEffect=GE_Damage_Melee` → `gas.validate_ability` → `gas.grant_ability_to_pawn BP_ChallengeCharacter`.
5. `blueprint.create_blueprint BP_TrainingDummy parent ChallengeEnemyCharacter` (Manny, `AutoPossessAI: Disabled`) → `mesh.place_blueprint_actor` at (0, −3750, 0) yaw −90 (facing the camp), label `TrainingDummy`.
6. HUD: `ui.create_widget_blueprint WBP_HUD` → `ui.create_hud_element health_bar` → `ui.add_widget TextBlock HealthText` (40,80) + `StaminaText` (40,110), text `--` → `ui.set_widget_is_variable` both → `ui.bind_widget_to_attribute` ×3 (bar Percent = Health/MaxHealth `percent_0_1`, HealthText `int_text`, StaminaText `int_text`; `update_policy:"tick"` if the initial value does not push) → `set_cdo_property HUDWidgetClass` on BP_ChallengePlayerController.
7. `save_packages`, `save_level`, `gas.validate_gas_setup`, `editor.validate_map`.
**Assertion session** (`run_pie_smoke`; poll `poll_pie_smoke` every 2 s):
```json
{"map":"/Game/Challenge/Maps/L_Valley","marker":"CHALLENGE_DAY4","duration":5,"sample_vars":[],
 "dispatch_interval":0.05,"strict_specs":true,
 "stages":{"pre_pie":{"console":["challenge.StartTag Camp"]}},
 "sample_spec":[
  {"name":"dummy_hp","source":"gas","root":"actor:TrainingDummy","attribute":"UChallengeAttributeSet.Health"},
  {"name":"player_hp","source":"gas","root":"player_pawn","attribute":"UChallengeAttributeSet.Health"},
  {"name":"stamina","source":"gas","root":"player_pawn","attribute":"UChallengeAttributeSet.Stamina"},
  {"name":"spd","source":"anim","root":"pawn","path":"GroundSpeed","required":false},
  {"name":"vel","source":"property","root":"player_pawn","path":"CharacterMovement.Velocity"}],
 "input_events":[{"at_seconds":1.0,"event":"press","key":"LeftMouseButton","hold_ms":60}],
 "probe_scripts":[{"at_seconds":3.5,"python":"import unreal\nw=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()\nc=unreal.load_class(None,'/Game/Challenge/UI/WBP_HUD.WBP_HUD_C')\nh=unreal.WidgetBlueprintLibrary.get_all_widgets_of_class(w,c,True)[0]\nprint('CHALLENGE_HUD health_text=%s stamina_text=%s' % (h.get_editor_property('HealthText').get_text(), h.get_editor_property('StaminaText').get_text()))"}],
 "log_patterns":{"must_present":["CHALLENGE_HUD health_text=100 stamina_text=90"]},
 "expect":[
  {"id":"dummy_starts_full","op":"eq","var":"dummy_hp","value":100,"when":"initial"},
  {"id":"ability_applied_2s","op":"becomes_within","var":"dummy_hp","to":75,"seconds":2.0,"window":{"from":1.0,"to":5.0}},
  {"id":"dummy_final_75","op":"eq","var":"dummy_hp","value":75,"when":"final"},
  {"id":"player_untouched","op":"eq","var":"player_hp","value":100,"when":"always"},
  {"id":"cost_paid","op":"eq","var":"stamina","value":90,"when":"final"},
  {"id":"player_stood_still","op":"lt","var":"vel.len","value":5,"when":"always"},
  {"id":"clean_log","op":"no_error"}]}
```
(No UMG sampler exists; the HUD number is proven by the probe + `must_present`. `GetWidgetFromName` is not a UFUNCTION, hence `IsVariable` + `get_editor_property`. LMB fallback: `event:"click"` at viewport centre or an `F` mapping.)
**End**: PIE at `Camp` facing the dummy. **Record**: the expectations table, `ok` + four siblings, `var_summary`, probe line.
→ **Detailed, verified execution plan for this day: see "Day 4 execution plan" at the end of this file** (the smoke JSON above is superseded there: `becomes_within` takes `value`, attributes are `ChallengeAttributeSet.<Attr>`, the attack is fired by an `input_events` click, no `map`, HUD widget names come from `create_hud_element`'s prefix).

### Day 5 — Wed 09-09 — the crash, the dump, the fix, the restart
**Prep (C++ cycle before filming)**: `UChallengeInteractionComponent` (prompt widget, `ShowPrompt(FText)` dereferences `PromptWidget` with no null check; `PromptWidgetClass` deliberately unset) added to BP_ChallengeCharacter; the player's `DoInteract`/overlap with an interactable sphere calls `ShowPrompt`. Deterministic trigger: `FAutoConsoleCommandWithWorld Challenge.ShowPromptTest` (never name it with "crash"/"exit"/"quit"). Rehearse once off camera: confirm `crash_origin:"game"`, `top_module` = `UnrealEditor-Challenge.dll`. **Save everything** — `crash_restart_editor` does not save.
**The uncut take**:
1. `editor.start_pie` → walk west into the campfire's sphere (or `pie.press_key E`, or the console command). Editor crashes; dialog stays on screen.
2. Forwarded calls now return `crash_hint.crash_detected:true` → do not retry. `crash_get_dump {compact:true}`: require `has_fresh_dump`, `known_issue == ""`, `crash_origin == "game"`, `allow_restart_on_crash`.
3. `crash_get_dump {compact:false}` → `stack_text` top frames `UChallengeInteractionComponent::ShowPrompt` ← `AChallengePlayerCharacter::…`.
4. Diagnose: `source.read_source` on the frame's line; `blueprint.get_cdo_properties BP_ChallengeCharacter` shows `PromptWidgetClass = None`.
5. Fix — **.cpp body only**: guard with `if (!PromptWidget) { /* create from class or */ return; }` + `ensureMsgf`; keep the ToDo.
6. `crash_restart_editor {}` (kills the dead pid, relaunches detached, waits for `/health`). If `ready:false`, poll `shovel_status`.
7. `editor.trigger_build {wait:true}` → `get_compile_output` shows the Live Coding patch. (Fallbacks: `checkf` if no dump appears; full rebuild if Live Coding is off — rehearse so neither is needed.)
8. Proof smoke: `sample_spec [{name:"prompt", source:"property", root:"player_pawn", path:"InteractionComponent.bPromptVisible"}]`, walk into the campfire sphere, expect `prompt becomes_true_within 3`, `no_error`.
9. **End**: PIE at `Camp`, walk to the campfire, prompt shows, no crash.
**Record**: `crash: age_hours, crash_origin, top_module / error: EXCEPTION_ACCESS_VIOLATION at … (file:line) / restart: killed_old_pid, new_pid, ready / fix: one line + live-compile OK / proof: session id, PASS @t`.
→ **Detailed, verified execution plan for this day: see "Day 5 execution plan" at the end of this file** (supersedes the above: `source.*`/`blueprint.*` are dead while the editor is down, so the diagnosis reads the file locally and the fix is edited before `crash_restart_editor`; Live Coding is off in this project and must be warmed up in prep; a Live Coding patch dies with the editor, so the day ends with a UBT build; no `ensureMsgf` in the fix; a `Campfire` PlayerStart is added today; the smoke op is `becomes_true_within {seconds}`).

### Day 6 — Thu 09-10 — infrastructure: checkpoints, save system, the in-game Game Pass board
1. `ui.scaffold_save_game {class_name:"UChallengeSaveGame", module_name:"Challenge", properties:[CheckpointTag FName, Health float, DayStatus TArray<uint8>]}`, `ui.scaffold_save_subsystem {…}`; `AChallengeCheckpoint`; `FChallengeGamePassRow`; GameMode `SetActiveCheckpoint`/`RespawnPlayer`; PC `ToggleGamePassBoard`. C++ cycle.
2. `blueprint.create_data_table DT_GamePass {row_struct:"ChallengeGamePassRow"}` + 14 rows mirroring the board.
3. `ui.build_ui_from_spec` → `WBP_GamePassBoard` (14 rows: day, date, title, status). `BP_GamePassBoard` interactable at the camp.
4. `BP_Checkpoint` ×3: Ford (0, −2000), EnemyCamp (6000, 2500), Cave (12000, 10600); PlayerStarts `Ford`, `EnemyCamp`, `Cave` tags; death → respawn at the active checkpoint.
**End**: smoke — E at the Ford checkpoint → `property game_mode.ActiveCheckpointTag eq "Ford"`; Tab opens the board; PIE at `Ford`.
→ **Detailed, verified execution plan for this day: see "Day 6 execution plan" at the end of this file** (supersedes the above: the save scaffolds are generators to normalise, the board rows are built natively from `DT_GamePass`, the respawn proof is a second smoke rooted on `game_mode` because the sampler latches `root_destroyed` when the pawn dies, and the Day 4 carry-over `UChallengeHUDWidget` lands in the same C++ cycle).

### Day 7 — Fri 09-11 — setup speed: a useful Blueprint in under 90 s
`BP_Boulder` from spec (StaticMesh sphere + Box trigger; BeginOverlap → `SetSimulatePhysics` + `AddImpulse` downhill; `ReceiveHit` → `ApplyHealth(-30)` + `MakeNoise`), `auto_layout`, placed on the slope at (6000, −16000); PowerShell stopwatch time recorded in the doc.
**End**: smoke — walk into the trigger → `player_hp lt 100 ever`; PIE at `Boulder`.
→ **Detailed, verified execution plan for this day: see "Day 7 execution plan" at the end of this file** (supersedes the above: the trap is graph-only — collision set at BeginPlay, three native events via `add_event_node`, `Armed`/`Released` guards, `YZPlane` rail; the smoke samples the trap actor `BoulderTrap` and expects one −30 hit; the `Boulder` PlayerStart is created today).

### Day 8 — Sat 09-12 — Mesh Partition cave in the same map
**Pre-flight**: `.uproject` add `MeshPartition` (+ `MeshTerrainMode` editor-only for the on-camera mode UI) → `editor.restart`. Rock material `M_RockTriplanar` (`WorldAlignedTexture` function fed by Rock030 textures). Tunnel mesh `mesh.create_pipe_network {path_points:[[12000,11200,150],[12000,12800,220],[12600,14100,260],[13900,14300,330]], radius:230, segments:16, ball_joints:true, joint_radius_scale:1.7, save_path:"/Game/Challenge/Terrain/SM_CaveTunnel"}` → `get_mesh_info` (pivot absolute or re-centred?).
**Filmed sequence** (all 13 actions exercised):
1. `meshterrain.create_terrain {name:"CragTerrain", size_x:8000, size_y:8000, vertex_count_x:161, vertex_count_y:161, location:{x:12000,y:14000,z:5}}` → `list_terrains`.
2. `create_definition {save_path:"/Game/Challenge/Terrain/MPD_Crag", material:M_RockTriplanar}` → `set_terrain_definition` (`set_definition_material` later when swapping variants).
3. Mass: `add_modifier {modifier_type:"boolean", static_mesh:"/Engine/BasicShapes/Sphere", location:{x:12000,y:14000,z:500}, scale:{x:30,y:22,z:14}, priority:0, params:{BooleanOp:"Union"}}` (check `unknown_params`; spelling `BooleanOp`/`boolean_op` is reflected).
4. `add_modifier tessellate` (same volume, `TessellationLevel:2`, priority 1).
5. Carve: `add_modifier boolean Subtract` with `SM_CaveTunnel` (priority 2) + chamber sphere at (13000, 14100, 260) scale (9, 9, 5.5) (priority 3).
6. `add_modifier noise {Intensity:70, FBMOctaves:5, FBMLacunarity:2.2, FBMGain:0.5, Falloff:0.3}` (priority 4) → `add_modifier remesh {target_edge_length:50}` (priority 5, scoped to the crag volume).
7. `rebuild_terrain` → `list_modifiers` → iterate on camera with `set_modifier_params`, `set_modifier_priority`, `remove_modifier`. Give Nanite/VSM a minute; move the camera to refresh.
8. Collision proof: `mesh.query_raycast` down at (12600, 14100) hits terrain; inside the tunnel at (12000, 12800) hits the floor near Z 0–50, not the ceiling. If nothing hits, enable collision on the sections via python.
9. `BP_Checkpoint` at the mouth (12000, 11000) if Day 6 did not; PlayerStart `Cave` at (12000, 10600, 150) yaw 90.
10. Nav for Day 11: `ai.add_nav_bounds_volume` (see geography) → `editor.rebuild_navigation` → `ai.project_point_to_navigation [12600,14100,60]`, `ai.analyze_navigation_coverage`. If the MegaMesh does not contribute, set `bCanEverAffectNavigation` on its sections.
11. Flythrough `sequencer.create_sequence LS_CaveFly {duration:8, camera_name:"Cam_Cave"}` + keys at t 0/2.5/4.5/6.5/8 from (12000, 8000, 900) into the chamber (13800, 14300, 330); `add_camera_cut`; `open_sequence` + `play`.
**End**: smoke — W held 1–6.5 s from `Cave`, `sample_spec pz = player_pawn RootComponent.RelativeLocation`, expect `pz.z gt -150 always` (never fell through), `pz.y gt 12000 final` (inside the tunnel); PIE at `Cave`. **Riskiest**: boolean semantics/param names on the MegaMesh — fallback tunnel = `/Engine/BasicShapes/Cube` scaled (40, 8, 6).
→ **Detailed, verified execution plan for this day: see "Day 8 execution plan" at the end of this file** (supersedes the above: the cave-site floor is flat at Z ≈ −20, so the dome/tunnel/chamber heights are re-derived; all 13 `meshterrain` actions are exercised — 11 on `CragTerrain`, `import_heightmap_terrain` and `convert_mesh_to_terrain` on two side terrains; the walker skirts the `Checkpoint_Cave` post; nav bounds stay on Day 9).

### Day 9 — Sun 09-13 — infrastructure: AI controller, navmesh (async jobs), audio foundation
1. C++: `AChallengeAIController`, `BTTask_ChallengeMeleeAttack`, `BTTask_ChallengeNextPatrolPoint`, PC `AmbientMusic`. C++ cycle.
2. Nav: `ai.set_navmesh_config {RuntimeGeneration:"Dynamic"}` (WP-safe), nav bounds volume from geography, `editor.rebuild_navigation` → poll `shovel_get_async_job` (the tasks-extension story), `ai.test_path Camp→EnemyCamp→Cave`, `editor.validate_map` nav tiles > 0.
3. Audio: `audio.create_sound_class` Master/SFX/Music/Voice, `create_sound_submix`, `create_sound_attenuation ATT_Default` (600–2500 cm), wind + river ambient via `audio.create_looping_ambient_metasound` / `create_synthesized_tone`, `audio.bind_sound_to_perception` on the attack sound.
**End**: smoke — `validate_map.nav_built`, ambient actor present; PIE at `Camp`.
→ **Detailed, verified execution plan for this day: see "Day 9 execution plan" at the end of this file** (supersedes the above: `set_navmesh_config` has no runtime-generation parameter, the navmesh runs as `editor.rebuild_navigation` → `shovel_get_async_job`, a runtime-spawned `BP_ProbeBandit` with `BT_ProbePatrol` proves the controller + tasks in a typed smoke, the audio foundation includes wind / river / whoosh MetaSounds and the perception binding).

### Day 10 — Mon 09-14 — Thread #2: the toolbox grows itself
1. `toolset.register` `challenge_snap_to_ground` (line-trace placement) and `challenge_gamepass_set_status` (writes a DT_GamePass row) → persisted under `Content/Python/ShovelToolsets/`; `toolset.list`.
2. `python.execute_script` asset census per folder (→ doc), `shovel_reindex`, `project.audit_orphan_assets`.
3. Use the new tool on camera to place bandit-camp props (LevelPrototyping meshes) at (6000, 6000).
**End**: PIE at `Camp`. **Record**: tool names/paths, `toolset.list` output.
→ **Detailed, verified execution plan for this day: see "Day 10 execution plan" at the end of this file** (supersedes the above: the tool sources are probed by three `python.execute_script` dry runs before `register`, the built-in `mesh.snap_to_surface` is recorded next to the custom tool, the board flips go through the new status tool with a DataTable backup and rollback, two smokes read the seated props and the board row back in PIE).

### Day 11 — Tue 09-15 — Game AI (patrol → investigate → chase → melee) — assets only
1. `blueprint.create_blueprint BP_Bandit parent ChallengeEnemyCharacter` (Manny, `MI_Bandit_Red` via `material.create_material_instance` + `set_instance_parameter`, `ABP_Unarmed`); `GA_BanditStrike` via `build_ability_from_spec` (parent `ChallengeMeleeAbility`, `DamageEffect=GE_Damage_Bandit`, Range 200) → `grant_ability_to_pawn`.
2. `ai.create_blackboard BB_Bandit` → `batch_add_bb_keys`: TargetActor (Object/Actor), LastKnownLocation, NoiseLocation, PatrolLocation (Vector), bHasNoise, bCanSeePlayer (Bool), PatrolIndex (Int), State (Name).
3. Before the take: `ai.create_bt_from_template patrol` into `/Game/Tests/Monolith/BT_Probe` + `export_bt_spec` to copy the canonical key spelling; `project.cleanup_generated_assets`.
4. `ai.build_behavior_tree_from_spec {save_path:"/Game/Challenge/AI/BT_Bandit", strict_mode:true, spec:…}` — Selector root, `BTService_DefaultFocus(TargetActor)`; branches in priority order:
   - **Melee**: decorators `BTDecorator_Blackboard TargetActor IsSet abort Both` + `BTDecorator_IsAtLocation TargetActor 180`; tasks `BTTask_SetKeyValueName State=Melee`, `BTTask_RotateToFaceBBEntry TargetActor`, `BTTask_ChallengeMeleeAttack`, `BTTask_Wait 1.0`.
   - **Chase**: decorator `TargetActor IsSet abort Both`; `State=Chase`, `BTTask_MoveTo TargetActor r=120 track moving goal`.
   - **Investigate**: decorator `bHasNoise IsSet abort Both`; `State=Investigate`, `MoveTo NoiseLocation r=100`, `Wait 2`, `BTTask_SetKeyValueBool bHasNoise=false`.
   - **Patrol**: `State=Patrol`, `BTTask_ChallengeNextPatrolPoint`, `MoveTo PatrolLocation r=80`, `Wait 1.5±0.5`.
   If `FValueOrBBKey` numbers are rejected, fall back to `add_bt_node`/`set_bt_node_property` with GUIDs from `get_bt_graph`.
5. `blueprint.create_blueprint AIC_Bandit parent ChallengeAIController` → `ai.set_ai_controller_bt` → `configure_sight_sense`/`configure_hearing_sense` (on-camera tuning) → `validate_perception_setup` → `set_pawn_ai_controller_class` on BP_Bandit → `set_ai_team 2`.
6. Camp at (6000, 6000): two `TargetPoint`s (5400/6600, 6000), three `BP_Bandit` via `ai.spawn_ai_actor` / `place_blueprint_actor` with `PatrolPoints`, labels `Bandit_1..3`. Verify live in a plain PIE with `ai.runtime_get_perceived_actors` before filming.
7. `validate_behavior_tree`, `lint_behavior_tree`, `generate_bt_diagram` (mermaid → doc), save.
**Proof session** (`run_pie_smoke`, duration 14, `settle_timeout 20`, `StartTag EnemyCamp`): sample blackboard on `actor:Bandit_1` (`aggro`=TargetActor, `sees`=bCanSeePlayer, `state`, `noise`), player Health (gas), player + bandit `CharacterMovement.Velocity`; W down 1 s / up 5 s; `expect`: `state eq Patrol initial`, `bandit_vel.len gt 50 ever`, `vel.len gt 300 ever`, `aggro becomes_within to:"set" 6 s`, `before(sees→true, state→Chase, max_gap 2.0)` (the calendar's "aggro inside 2 s"), `state eq Chase ever`, `state eq Melee ever`, `before(Chase, Melee, 10 s)`, `player_hp lt 100 ever` + `final`, `no_error`.
**End**: PIE at `EnemyCamp`; walk in for the on-camera fight. **Record**: expectations table, `first_true_t` for `sees`/`aggro`, nav tile count, mermaid.
**Done 2026-09-24** — see the Day 11 execution plan + Outcome at the end of this file and the Day 11 log in `challenge-game-pass.md`.

### Day 12 — Wed 09-16 — "the whole team": assets without the asset namespace
Honesty note for the copy: concept art is a real Blender render, the character is Hyper3D-generated (if a key exists) or CC0, and it is script-auto-rigged. Adjust the tweet wording to what actually happened. Requires Blender open with the MCP addon started.
**A. Concept art**: Blender MCP `download_polyhaven_asset` (alpine HDRI) + `execute_blender_code` plate (displaced ground, character from B, volumetric fog, Eevee 1920×1080) → `Saved/Generated/Art/concept_valley.png` → `editor.import_texture {destination:"/Game/Challenge/Generated/Art/T_Concept_Valley"}` → unlit `M_ConceptBoard` on a plane "painting" prop at the campfire.
**B. Rigged character** (pick the first available tier): (1) `generate_hyper3d_model_via_text` → `poll_rodin_job_status` → `import_generated_asset`; (2) `search_polypizza_models {animated:true}` / Sketchfab (`import.from_sketchfab` lands as SkeletalMesh + anims if the user sets the free token); (3) a `.vrm` through VRM4U. Auto-rig unrigged tiers in Blender: bounding-box 15-bone humanoid armature, `parent_set(type='ARMATURE_AUTO')`, bake a 24-frame procedural walk, `export_scene.fbx` → `mesh.import_mesh {import_as_skeletal:true, import_animations:true}` → `/Game/Challenge/Generated/Characters/SK_Ranger`. Retarget only if needed (`create_ik_rig` ×2, `create_ik_retargeter {auto_map:"fuzzy"}`, `batch_retarget_animations`). Place `NPC_Ranger` (`SkeletalMeshActor`, AnimationSingleNode looping) at (−3000, −2700). (`animation.rig_static_mesh` is a single-bone rigid rig — not usable for a walker.)
**C. SFX / voice / music**: `Scripts/tts_line.ps1` (`System.Speech`, voice David → `vo_campfire.wav`); `Scripts/synth_audio.py` (stdlib `wave`: whoosh 0.6 s, hit 0.3 s, chime 0.4 s, 24 s looping valley theme); import small files via `ui.import_sound_from_bytes {bytes_b64, format_hint:"wav"}`, the theme via python `unreal.AssetImportTask`; wrap with `audio.create_oneshot_sfx`, `create_looping_ambient_metasound`, attenuation. Use them the same day: `AmbientSound` `Music_Campfire` at the campfire (attenuated = fades in as you approach), trigger volume + voice line at the campfire, whoosh on `GCN_Attack_Impact`.
**End**: PIE at `Campfire`: music fades in, NPC walks in place, voice line fires, concept board visible. **Record**: asset paths + provenance (tier used).
**Done 2026-09-25** — see the Day 12 execution plan + Outcome at the end of this file and the Day 12 log in `challenge-game-pass.md` (keyless tier; the `blender` namespace replaced the separate Blender MCP server).

### Day 13 — Thu 09-17 — polish, validation, packaged build
`editor.validate_map`, `list_errored_blueprints`, `gas.validate_gas_setup`, `input.validate_input_mappings`, `ai.batch_validate_ai_assets`, `source.audit_module_dep_reality {module_name:"Challenge"}`, `pipeline.release_readiness`, re-run the Day 3/4/7/8/11 smoke sessions as a regression suite, `DefaultGame.ini +MapsToCook`, `mcp__shovel__build_package {configuration:"Development"}` → `build_status`, launch `Saved/StagedBuilds/Windows/Challenge.exe` via `Start-Process`. Update DT_GamePass statuses to match the board.
**End**: PIE at `Camp`; packaged build hand-checked. **Record**: package task id, size, validator scores.
**Done 2026-09-27** — see the Day 13 execution plan + Outcome at the end of this file and the Day 13 log in `challenge-game-pass.md` (the game target had never been built; the Mesh Partition sections were persisted first; `build_package` %s).

### Day 14 — Fri 09-18 — 30 s wrap montage
1. Shot 1 valley orbit: `sequencer.render_sequence LS_ValleyOrbit {output_directory:"…/Saved/Renders/01_Orbit", resolution_x:1920, resolution_y:1080}` → poll async (serial with shot 4). Read `get_info.display_rate` first.
2. Shot 2 ability + HUD: `editor.capture_pie_movement_clip {duration:8, capture_interval:0.05, include_ui:true, output_path:".../02_Ability", input_events:[LMB press at 1.5 s, W 2–6 s]}` (MRP does not composite UMG).
3. Shot 3 bandit chase: same capture with `view_target_actor:"Cam_Chase"` + `actor_setup` spawning a BP_Bandit with `move_to` the player, or MRP `LS_Chase`.
4. Shot 4 cave: `render_sequence LS_CaveFly` → `.../04_Cave`.
5. Assemble headless: `"C:\Program Files\Blender Foundation\Blender 5.2\blender.exe" -b -P Scripts\montage_blender.py` (VSE `sequence_editor.strips.new_image` per PNG folder, 225 frames each, 1920×1080 H.264, no audio) → `Saved/Renders/Shovel_TwoWeeks_30s.mp4`.
6. Optional in-engine master `LS_Wrap` with `add_camera_cut` at 0/7.5/15/22.5 s.
**End**: `open_sequence LS_Wrap` + `play`, then PIE at `Camp` for the real playthrough. **Record**: render job ids, output paths, final mp4.
**Done 2026-09-27** — see the Day 14 execution plan + Outcome at the end of this file and the Day 14 log in `challenge-game-pass.md` (the montage `Saved/Renders/Shovel_TwoWeeks_30s.mp4`; the clip harness was broken, the clips came from a scripted PIE; `LS_CaveFly` was replaced by `LS_CaveApproach`; the Blender encode took four jobs).

## Risks

- Shovel licence date (today). `shovel_status` at every session start; stop and tell the user if it lapses.
- Landscape material / `LandscapeGrassOutput` literal and Substrate compile times (Day 1) — pre-flight it.
- `create_landscape` inside a WP world is undocumented — fallback to the OpenWorld template landscape.
- Engine source reindex duration unknown — start on Day 1; Day 3's rejection clip depends on it.
- Editor quit via Python may be gated — `CloseMainWindow()` fallback.
- Generator output locations (`bootstrap_gas_foundation`, `create_attribute_set`, `scaffold_save_*`) are undocumented — inspect and relocate before compiling.
- WP streaming vs `sample_spec` resolution — loading range / `bIsSpatiallyLoaded=false`; WP navmesh → Dynamic runtime generation + `test_path`.
- Day 5 crash classification: null deref inside project code, saved packages, `End PIE On Editor Exit` on, `known_issue` empty, Live Coding enabled.
- Blender addon offline until the user starts it (Day 12); text-to-3D needs a Hyper3D/Hunyuan key, else CC0 tier.
- No ffmpeg on PATH — Blender headless encode (Day 14).
- `UBTTask_TryActivateAbility` is editor-only — the C++ BT tasks keep packaging (Day 13) safe.

## Verification

Every day: `editor.validate_map` clean, one `run_pie_smoke` whose `expect` table is pasted into the day
log (`ok` must be true), `editor.start_pie` left running at the day's PlayerStart tag, and a viewport
screenshot compared against the calendar's described shot. Media days additionally satisfy the calendar
text literally (the claim ledger row is filled). Day 13 re-runs Days 3/4/7/8/11 smoke sessions as a
regression suite and hand-checks the packaged build.

## Kickoff (immediately after approval, this session)

1. Save a project memory note: sessions map 1:1 to calendar days; read `Docs/challenge-game-pass.md` first.
2. Create `Docs/challenge-game-pass.md` with the board (Day 1 🔄, 2–14 🔒), protocol, the 14 briefs, registry.
3. Execute Day 1 end to end (pre-flight → filmed sequence → orbit → PIE at `Camp`), then write the Day 1 log.

---

# Day 2 execution plan (session 2026-09-15, after Day 1)

## Context

Day 1 delivered the valley (`L_Valley`, landscape, sky, foliage, orbit) and left six carry-over ToDos in
`Docs/challenge-game-pass.md`. Day 2 is a media-free infrastructure day: it lays down the whole C++
framework every later day builds on (GAS, interaction, characters, the `challenge.StartTag` game mode),
brings in the Manny character + Enhanced Input, and fixes the Day 1 landscape bug (painted layers never
registered as target layers) with a tiny C++ helper. It ends, like every day, in PIE at `Camp` with a typed
smoke session proving the pawn spawned at the tagged start, walks, and carries live GAS attributes.

Everything below was verified this session (Shovel schemas via `shovel_discover`, engine declarations
read from the 5.8 headers, template packs inventoried, `verify_symbols` confirms the engine index is up).

**Session-start facts**
- `shovel_status`: editor up, licence `state:"valid"` but `expires_at: 2026-09-15T00:13:06Z` (already
  past; last check 03:48Z still valid). If any call starts returning a licence error → `shovel_reload_license`,
  then stop and tell the user.
- `L_Valley` is open; `PS_Camp` has `PlayerStartTag=None`, `is_spatially_loaded=False` (PlayerStarts
  are always loaded in WP → ToDo 6 "loading range" is moot for Day 2; the convention becomes: set
  `bIsSpatiallyLoaded=false` on every gameplay actor a smoke samples, e.g. the Day 4 dummy, Day 11 bandits).
- World Settings `DefaultGameMode=None`; 13 actors in the level; `Content/Shovel` holds only 4 helper assets.
- `source.verify_symbols` works (engine DB indexed) → Day 3's rejection clip is unblocked.
- Live Coding runs on engine defaults (enabled); no `RestartOnCrash` override in any ini.

## Verified API facts that shape the code (UE 5.8)

| Fact | Consequence |
|---|---|
| `ALandscapeProxy::AddTargetLayer(const FName&, const FLandscapeTargetLayerSettings&, bool)` and `ULandscapeInfo::CreateTargetLayerSettingsFor(ULandscapeLayerInfoObject*)` are `#if WITH_EDITOR`; so are `ALandscapeProxy::HasTargetLayer(const ULandscapeLayerInfoObject*)` and `ULandscapeInfo::UpdateLayerInfoMap()`. `ALandscape::GetTargetLayerNames(bool)` and `ALandscape::ForceLayersFullUpdate()` are BlueprintCallable (Python-visible). `ULandscapeLayerInfoObject::LayerName` is deprecated → `GetLayerName()` | helper lives in the game module as a `UBlueprintFunctionLibrary`; the UCLASS is unguarded, only the bodies are `#if WITH_EDITOR` (return empty otherwise); `Landscape` goes into `PrivateDependencyModuleNames` (runtime module, packaging-safe) |
| `AGameModeBase::ChoosePlayerStart` is `BlueprintNativeEvent` → override `ChoosePlayerStart_Implementation(AController*)`; `APlayerStart::PlayerStartTag` is `FName` | `challenge.StartTag` = `TAutoConsoleVariable<FString>` (supported; `GetValueOnGameThread()` returns `FString` by value); empty cvar → `Super` (keeps "Play From Here" working) |
| `UAbilitySystemGlobals::Get()` already calls `InitGlobalData()` on first access in 5.8; the class name is read from `UGameplayAbilitiesDeveloperSettings` | `DefaultGame.ini` section is `[/Script/GameplayAbilities.GameplayAbilitiesDeveloperSettings]` `AbilitySystemGlobalsClassName=/Script/Challenge.ChallengeAbilitySystemGlobals` — **not** the deprecated `AbilitySystemGlobals` section the generator may write; GameInstance `Init()` guards with `IsAbilitySystemGlobalsInitialized()` |
| `UGameplayAbility::AbilityTags` is `UE_DEPRECATED_FORGAME(5.5)` → `SetAssetTags()` in the constructor, `GetAssetTags()` at runtime; `ATTRIBUTE_ACCESSORS_BASIC(Class, Prop)` is engine-provided in `AttributeSet.h`; `PostGameplayEffectExecute(const FGameplayEffectModCallbackData&)` with `Data.Target` a **reference**; `ApplyGameplayEffectToSelf(const UGameplayEffect*, float, const FGameplayEffectContextHandle&)` has no default context | attribute set uses the engine macro; the melee sweep applies effects via `MakeOutgoingSpec` + `ApplyGameplayEffectSpecToTarget` |
| Native tags: `UE_DECLARE_GAMEPLAY_TAG_EXTERN` in the header (prefixed `CHALLENGE_API`), `UE_DEFINE_GAMEPLAY_TAG_COMMENT(Var, "A.B.C", "comment")` **.cpp only** | `ChallengeGameplayTags.h/.cpp` |
| `UAISense_Hearing::ReportNoiseEvent(WorldContext, Loc, Loudness, Instigator, MaxRange, Tag)`; `AActor::MakeNoise` is `BlueprintProtected`; `UAIPerceptionStimuliSourceComponent::RegisterForSense(TSubclassOf<UAISense>)` + `RegisterWithPerceptionSystem()` | `AIModule` public dep; the footstep timer calls both |
| 5.8 template: mapping contexts live on the **PlayerController** (`DefaultMappingContexts`, added in `SetupInputComponent` via `ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>`); the character binds `IA_Move`, `IA_Look` **and** `IA_MouseLook` (both → Look), `IA_Jump`; `DoMove(Right, Forward)` / `DoLook(Yaw, Pitch)` / `DoJumpStart` / `DoJumpEnd` are public `BlueprintCallable` | mirrored 1:1; `MouseLookAction` added to the action list |
| Template packs: `TemplateResources\High\{Characters (125 MB, 128 files), Input (0.3 MB, 9 files), LevelPrototyping (2.7 MB, 29 files)}\Content\*` → `/Game/Characters/...`, `/Game/Input/...`, `/Game/LevelPrototyping/...`. `ABP_Unarmed` references only `/Game/Characters/Mannequins/...` + ControlRig (no template C++). `SKM_Manny_Simple` at `/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple`; `ABP_Unarmed` at `/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed`; IAs at `/Game/Input/Actions/IA_{Move,Look,MouseLook,Jump}`; IMCs `/Game/Input/IMC_Default`, `/Game/Input/IMC_MouseLook` | verbatim `Copy-Item -Recurse` while the editor is down; never copy `TP_ThirdPerson\Content` or the legacy `Mannequin` pack |
| Shovel shapes: `blueprint.set_component_property {asset_path, component_name:"Mesh", property_name:"SkeletalMeshAsset", value}`, `blueprint.set_anim_class {bp_path, component:"Mesh", anim_bp_path}`, `blueprint.set_cdo_property {asset_path, property_name, value}` (ImportText), `input.create_action {save_path, value_type:"Digital"}`, `input.create_mapping_context {save_path}`, `input.add_key_mapping {imc, input_action, key}`, `editor.author_map_settings {game_mode_override, save}`, `editor.set_actor_uproperties {actor_name, properties}`, `foliage.remove_foliage_in_radius {center:[x,y,z], radius, foliage_type?}`, `landscape.clear_weight_layer {landscape_name, layer_info_path}`, `landscape.paint_weight_layer {landscape_name, layer_info_path, min_xy, max_xy, alpha, blend_mode}`, `foliage.scatter_foliage_on_layer {…, dry_run:true}`, `source.lint_header {file_path}`, `source.suggest_build_cs_deps {file_path}`, `mcp__shovel__build_run {}` (default target `ChallengeEditor`, Development, host platform; async → `build_status {task_id}`), `editor.trigger_build {wait}` | exact call shapes used below |

## Deliverables

### A. C++ (`Source/Challenge/`) — one batch, C++23, `TObjectPtr<>`, private functions last, keep every `// ToDo`

| File | Class | Content |
|---|---|---|
| `Challenge.h/.cpp` | — | `DECLARE_LOG_CATEGORY_EXTERN(LogChallenge, Log, All)` / `DEFINE_LOG_CATEGORY` |
| `ChallengeGameplayTags.h/.cpp` | `namespace ChallengeTags` | `Ability_Attack_Melee` (`Ability.Attack.Melee`), `Effect_Damage`, `Effect_Heal`, `State_Dead`, `Team_Player`, `Team_Bandit`, `GameplayCue_Attack_Impact` |
| `Core/ChallengeGameInstance.h/.cpp` | `UChallengeGameInstance` | `Init()` → guarded `InitGlobalData()`, log |
| `Core/ChallengeGameMode.h/.cpp` | `AChallengeGameMode : AGameModeBase` | ctor sets `DefaultPawnClass=AChallengePlayerCharacter`, `PlayerControllerClass=AChallengePlayerController`; static `TAutoConsoleVariable<FString> CVarStartTag("challenge.StartTag", "", …)`; `ChoosePlayerStart_Implementation`: cvar empty → Super; else `TActorIterator<APlayerStart>` match `PlayerStartTag`, warn + Super if none. `// ToDo Day 6: SetActiveCheckpoint / RespawnPlayer` |
| `Core/ChallengePlayerController.h/.cpp` | `AChallengePlayerController` | `TArray<TObjectPtr<UInputMappingContext>> DefaultMappingContexts` (EditAnywhere), `TSubclassOf<UUserWidget> HUDWidgetClass`, `TObjectPtr<UUserWidget> HUDWidget`; `SetupInputComponent` adds contexts (priority 0); `OnPossess` creates + adds the HUD once when the class is set; `UFUNCTION(BlueprintCallable) ToggleGamePassBoard()` stub with `// ToDo Day 6`; `// ToDo Day 9: AmbientMusic` |
| `GAS/ChallengeAbilitySystemGlobals.h/.cpp` | `UChallengeAbilitySystemGlobals` | from `gas.bootstrap_gas_foundation`, moved under `GAS/`, normalised |
| `GAS/ChallengeAbilitySystemComponent.h/.cpp` | `UChallengeAbilitySystemComponent` | `TArray<TSubclassOf<UGameplayAbility>> StartupAbilities`, `TArray<TSubclassOf<UGameplayEffect>> StartupEffects`, `GrantStartup()` (once, authority) |
| `GAS/ChallengeAttributeSet.h/.cpp` | `UChallengeAttributeSet` | from `gas.create_attribute_set {mode:"cpp"}` then normalised: Health 100 / MaxHealth 100 / Stamina 100 / MaxStamina 100 / AttackPower 25, `ATTRIBUTE_ACCESSORS_BASIC`, RepNotify + `GetLifetimeReplicatedProps`, clamps in `PreAttributeChange` and `PostGameplayEffectExecute` |
| `GAS/ChallengeMeleeAbility.h/.cpp` | `UChallengeMeleeAbility : UGameplayAbility` | ctor: InstancedPerActor, LocalPredicted, `SetAssetTags({Ability.Attack.Melee})`, `ActivationBlockedTags += State.Dead`; `DamageEffect`, `Range=300`, `Radius=80`, `Damage=25`; `ActivateAbility` = commit (else end cancelled) → avatar `PerformMeleeSweep` → `EndAbility` |
| `Interaction/ChallengeInteractable.h/.cpp` | `UChallengeInteractable` / `IChallengeInteractable` | `BlueprintNativeEvent` `Interact(AActor* InstigatorActor)`, `FText GetInteractPrompt() const` (param named `InstigatorActor`; `Instigator` would shadow `AActor::Instigator`) |
| `Interaction/ChallengeInteractableActor.h/.cpp` | `AChallengeInteractableActor : AActor, IChallengeInteractable` | `Mesh` (root, `UStaticMeshComponent`), `InteractionSphere` (250 cm, QueryOnly, overlaps Pawn only), `FText Prompt`, `FOnChallengeInteracted OnInteracted` (BlueprintAssignable, `AActor*`), `Interact_Implementation` broadcasts; `// ToDo Day 5: prompt via UChallengeInteractionComponent` |
| `Characters/ChallengeCharacterBase.h/.cpp` | `AChallengeCharacterBase : ACharacter, IAbilitySystemInterface` | ASC + AttributeSet subobjects; `InitAbilityActorInfo` in `PossessedBy` **and** `BeginPlay` (guarded once) + `GrantStartup` + bind `GetGameplayAttributeValueChangeDelegate(Health)` → `HandleHealthChanged` → `OnDeath` (adds `State.Dead`, disables movement/collision, `OnDied` assignable). Public `BlueprintCallable`: `ApplyHealth(float Delta)`, `GetHealth()`, `GetMaxHealth()`, `IsDead()`, `PerformMeleeSweep(float Range, float Radius, float Damage, TSubclassOf<UGameplayEffect> DamageEffect)` (sphere sweep on `ECC_Pawn`, hits `AChallengeCharacterBase` ≠ self, applies the GE spec or `ApplyHealth(-Damage)`, `MakeNoise` + `ReportNoiseEvent`). 0.4 s footstep timer (`MakeNoise 0.5` + `ReportNoiseEvent` range 1200 while `Velocity.Size2D() > 10`). **Never** declare `RestoreFullHealth` (Day 3 rejection demo) |
| `Characters/ChallengePlayerCharacter.h/.cpp` | `AChallengePlayerCharacter` | template constructor values (capsule 42/96, `bOrientRotationToMovement`, rotation rate 500, jump 500, air control 0.35, walk 500, braking 2000/1500); `CameraBoom` 400 cm `bUsePawnControlRotation`, `FollowCamera`; mesh offset `(0,0,-96)` yaw −90 set in C++; `UAIPerceptionStimuliSourceComponent` (Sight + Hearing, auto-register); `UInputAction` props `MoveAction, LookAction, MouseLookAction, JumpAction, InteractAction, AttackAction, ToggleBoardAction` (EditAnywhere); `SetupPlayerInputComponent` binds those that are set; public `BlueprintCallable` `DoMove(Right, Forward)`, `DoLook(Yaw, Pitch)`, `DoJumpStart()`, `DoJumpEnd()`, `DoInteract()` (nearest overlapping `IChallengeInteractable` → `Execute_Interact`), `DoAttack()` (`TryActivateAbilitiesByTag(Ability.Attack.Melee)`, fallback `PerformMeleeSweep(300, 80, 25, nullptr)`), `DoToggleBoard()` → PC `ToggleGamePassBoard`; `// ToDo Day 5: InteractionComponent prompt` |
| `Characters/ChallengeEnemyCharacter.h/.cpp` | `AChallengeEnemyCharacter` | `AutoPossessAI = PlacedInWorldOrSpawned`, `MeleeRange=200`, `MeleeDamage=10`, `TArray<TObjectPtr<AActor>> PatrolPoints` (EditInstanceOnly), `PatrolIndex`; `DoMeleeAttack()` (ability tag or fallback sweep), `AActor* GetNextPatrolPoint()`; `// ToDo Day 9: AIC / BT tasks` |
| `Editor/ChallengeLandscapeTools.h/.cpp` | `UChallengeLandscapeTools : UBlueprintFunctionLibrary` | `static TArray<FName> RegisterTargetLayers(ALandscapeProxy* Landscape, const TArray<ULandscapeLayerInfoObject*>& LayerInfos)` — body `#if WITH_EDITOR`: `GetLandscapeInfo()` → for each LI `if (!HasTargetLayer(LI)) Info->CreateTargetLayerSettingsFor(LI)` → `UpdateLayerInfoMap()` → returns registered names; `static TArray<FName> GetRegisteredTargetLayers(ALandscapeProxy*)`; `static bool ForceLayersFullUpdate(ALandscapeProxy*)` (casts to `ALandscape`) |

`Challenge.Build.cs`: Public `Core, CoreUObject, Engine, InputCore, EnhancedInput, GameplayAbilities,
GameplayTags, GameplayTasks, AIModule, UMG, NavigationSystem`; Private `Slate, SlateCore, Landscape`.
`Challenge.uproject`: add `{"Name":"GameplayAbilities","Enabled":true}` (keep `VRM4U`, `Shovel`, `ModelingToolsEditorMode`).
`Config/DefaultEngine.ini` `[/Script/EngineSettings.GameMapsSettings]`: `GlobalDefaultGameMode=/Script/Challenge.ChallengeGameMode`
(native, always resolvable; the map's World Settings override points at the BP) and `GameInstanceClass=/Script/Challenge.ChallengeGameInstance`.
`Config/DefaultGame.ini`: `[/Script/GameplayAbilities.GameplayAbilitiesDeveloperSettings]` `AbilitySystemGlobalsClassName=/Script/Challenge.ChallengeAbilitySystemGlobals`.

### B. Content (after the relaunch)
- `/Game/Challenge/Input/IA_Interact`, `IA_Attack`, `IA_ToggleBoard` (Digital) + `IMC_Challenge` (E, LeftMouseButton, Tab).
- `/Game/Challenge/Core/BP_ChallengeGameMode` (parent `ChallengeGameMode`; CDO `DefaultPawnClass` = BP_ChallengeCharacter_C, `PlayerControllerClass` = BP_ChallengePlayerController_C), `/Game/Challenge/Core/BP_ChallengePlayerController` (`DefaultMappingContexts` = IMC_Default, IMC_MouseLook, IMC_Challenge), `/Game/Challenge/Characters/Player/BP_ChallengeCharacter` (Mesh `SKM_Manny_Simple`, AnimClass `ABP_Unarmed`, the seven `*Action` refs).
- `L_Valley`: World Settings game-mode override → BP_ChallengeGameMode; `PS_Camp.PlayerStartTag=Camp`; camp + campfire pads cleared of foliage.
- Landscape: the four layer infos registered as target layers; Grass/Snow/Riverbed re-painted, test Rock rect gone.
- Copied packs: `Content/Characters`, `Content/Input`, `Content/LevelPrototyping`.
- Spec-vocabulary probe: `Saved/Generated/bp_spec_probe.json` (export of a scratch BP), scratch asset deleted afterwards.

### C. Docs / memory
- `Docs/challenge-game-pass.md`: Day 2 row ✅, Day 2 log (deliverables, actions per namespace, smoke table,
  build task id, spec vocabulary notes, blockers), ToDos 1/5/6 closed, registry rows (classes, packs, BPs, IA/IMC, config).
- Memory: update `shovel-environment-quirks.md` (paint bug fixed by the helper; ini section name; `set_cdo_property` array behaviour, whichever way it went).

## Steps (in order)

**0. Start protocol** — board row 2 → 🔄; `editor.stop_pie` (Day 1 left PIE running); `editor.list_dirty_packages` → `save_packages`.

**1. Generators** (before hand-writing, so their output can be inspected and moved)
- `gas_query bootstrap_gas_foundation {project_name:"Challenge"}` → note every file it wrote (globals class, ini, Build.cs, folders).
- `gas_query create_attribute_set {save_path:"UChallengeAttributeSet", mode:"cpp", attributes:[{name:"Health",default_value:100},{name:"MaxHealth",default_value:100},{name:"Stamina",default_value:100},{name:"MaxStamina",default_value:100},{name:"AttackPower",default_value:25}]}`.
- Move both outputs under `Source/Challenge/GAS/`, rewrite to project style; remove any stray folders/ini lines the generator added that conflict with §A.

**2. Write the rest of §A** (Write tool per file), then `source.lint_header` on every header and
`source.suggest_build_cs_deps` on `ChallengeCharacterBase.cpp`, `ChallengePlayerCharacter.cpp`,
`ChallengeLandscapeTools.cpp` — reconcile `Build.cs` with `missing[]`. Edit `.uproject` and both inis.

**3. C++ cycle**
1. `python_query execute_script` running `import unreal; unreal.SystemLibrary.quit_editor()` (a transport error means success); confirm `Get-Process UnrealEditor` is empty (fallback `CloseMainWindow()`; never force-kill unless hung).
2. While the editor is down: `Copy-Item -Recurse` the three packs → `Content\Characters`, `Content\Input`, `Content\LevelPrototyping` (verify 166 files, ~128 MB).
3. `mcp__shovel__build_run {}` → poll `build_status {task_id}` every ~15 s until `succeeded`; on `failed` read the log tail, fix, rebuild (editor stays down). Record the task id.
4. Relaunch detached from PowerShell: `Start-Process` on `C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe` with the quoted `.uproject` path as the only argument.
5. Poll `shovel_status` until `server_running` (cap ~4 min; a WP map load can be slow) → `source_query trigger_project_reindex` → `source_query verify_symbols ["AChallengeCharacterBase::ApplyHealth","AChallengeCharacterBase::RestoreFullHealth","UChallengeLandscapeTools::RegisterTargetLayers"]` (expect confirmed / class_only / confirmed — the Day 3 rejection is rehearsed here).
6. `editor.tail_log` for "Failed to load"/"Unknown class" after the packs mount (ABP_Unarmed needs ControlRig, which ships with the engine).

**4. Input + Blueprints**
- `input_query create_action` ×3, `create_mapping_context`, `add_key_mapping` ×3 → `get_context` → `validate_input_mappings`.
- `blueprint_query create_blueprint` ×3 (parents `ChallengeGameMode`, `ChallengePlayerController`, `ChallengePlayerCharacter`).
- BP_ChallengeCharacter: `set_component_property Mesh SkeletalMeshAsset "/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"`; `set_anim_class`; `set_cdo_property` for the seven action refs (`/Game/Input/Actions/IA_Move.IA_Move` …, `/Game/Challenge/Input/IA_Interact.IA_Interact` …); `compile_blueprint`; `get_cdo_properties` to confirm.
- BP_ChallengePlayerController: `set_cdo_property DefaultMappingContexts "(/Game/Input/IMC_Default.IMC_Default,/Game/Input/IMC_MouseLook.IMC_MouseLook,/Game/Challenge/Input/IMC_Challenge.IMC_Challenge)"`; if the array ImportText is rejected → Python `unreal.get_default_object(cls).set_editor_property('default_mapping_contexts', [loaded IMCs])` + `EditorAssetLibrary.save_asset`.
- BP_ChallengeGameMode: `set_cdo_property DefaultPawnClass` / `PlayerControllerClass` (BP `_C` paths); compile all three; `save_packages`.

**5. Map** — `editor_query author_map_settings {game_mode_override:"/Game/Challenge/Core/BP_ChallengeGameMode.BP_ChallengeGameMode_C", save:true}`;
`editor_query set_actor_uproperties {actor_name:"PS_Camp", properties:{PlayerStartTag:"Camp"}}`;
`foliage_query remove_foliage_in_radius {center:[0,-4000,0], radius:2000}` and `{center:[-3000,-3000,0], radius:1500}` (all types — the pads must be walkable).

**6. Landscape target-layer fix (Day 1 ToDo 1)** — PIE must be stopped.
1. Python: load the four `LI_*` assets, find the actor labelled `Landscape`, call `unreal.ChallengeLandscapeTools.register_target_layers(land, lis)` and print `land.get_target_layer_names(False)`.
2. `landscape_query get_landscape_info {landscape_name:"Landscape"}` → `weight_layers` now lists the four.
3. `clear_weight_layer LI_Rock` (removes the Day 1 test rect) → `paint_weight_layer` Grass `{min_xy:{x:0,y:830}, max_xy:{x:2016,y:1186}}`, Snow `{y 0–180}` and `{y 1836–2016}`, Riverbed `{y 992–1024}` (all `additive`, alpha 1, in that order so Riverbed wins on the strip).
4. Python `land.force_layers_full_update()`; then `foliage_query scatter_foliage_on_layer {foliage_type:"/Game/Challenge/Foliage/FT_Pine", landscape:"Landscape", layer_name:"Grass", dry_run:true}` must succeed (that was the failing call on Day 1).
5. Screenshot at the ford (`editor.move_camera [-1500,-2500,700]` + `look_at [0,0,-150]`) → gravel strip along the river; one ridge screenshot for the snow.

**7. Spec-vocabulary probe (for Day 3)** — `blueprint_query create_blueprint {save_path:"/Game/Tests/Monolith/BP_SpecProbe", parent_class:"Actor"}` → `add_node` CustomEvent `Ping`, `add_node` CallFunction `PrintString` (`KismetSystemLibrary`), a variable + `VariableSet` node, connect them → `export_graph` → save the JSON to `Saved/Generated/bp_spec_probe.json`, note the pin/field names (`Then`/`execute`, `self`, `InString`, variable-node keys) in the day log → `project_query cleanup_generated_assets {dry_run:false}`.

**8. End protocol**
1. `editor.save_packages` → `editor.validate_map` (no errors; nav warnings are expected until Day 9).
2. Smoke (`editor_query run_pie_smoke`, poll `poll_pie_smoke` every 2 s):
```json
{"map":"/Game/Challenge/Maps/L_Valley","marker":"CHALLENGE_DAY2","duration":6,"sample_vars":[],
 "pawn_class":"ChallengeCharacter",
 "stages":{"pre_pie":{"console":["challenge.StartTag Camp"]}},
 "sample_spec":[
  {"name":"vel","source":"property","root":"player_pawn","path":"CharacterMovement.Velocity"},
  {"name":"pos","source":"property","root":"player_pawn","path":"RootComponent.RelativeLocation"},
  {"name":"hp","source":"gas","root":"player_pawn","attribute":"UChallengeAttributeSet.Health"},
  {"name":"spd","source":"anim","root":"pawn","path":"GroundSpeed","required":false}],
 "input_events":[{"at_seconds":1.0,"event":"down","key":"W"},{"at_seconds":4.0,"event":"up","key":"W"}],
 "expect":[
  {"id":"spawned_at_camp_min","op":"gte","var":"pos.y","value":-4400,"when":"initial"},
  {"id":"spawned_at_camp_max","op":"lte","var":"pos.y","value":-3600,"when":"initial"},
  {"id":"walked","op":"gt","var":"vel.len","value":50,"when":"ever"},
  {"id":"moved_north","op":"gt","var":"pos.y","value":-3800,"when":"final"},
  {"id":"attributes_live","op":"eq","var":"hp","value":100,"when":"always"},
  {"id":"clean_log","op":"no_error"}]}
```
   (`spd` proves ABP_Unarmed is driving; `hp` proves the ASC + attribute set are live for Day 4; the `pos` pair proves the tagged start.)
3. `editor.run_console_command "challenge.StartTag Camp"` → `editor.start_pie` (leave running) → `editor.capture_viewport` → `Saved/Screenshots/Challenge/day2_*.png` (Manny at the camp, third-person camera).
4. Day 2 log + board ✅ + registry + memory update.

## Verification (what "done" means)
- `build_status` = succeeded; editor relaunched; `verify_symbols` confirms the new classes.
- `run_pie_smoke` report: `ok:true`, all six expectations PASS, `sample_resolution` has no unresolved required spec; the table is pasted into the day log.
- `get_landscape_info.weight_layers` lists Grass/Rock/Snow/Riverbed; the `scatter_foliage_on_layer` dry run returns candidates; the ford screenshot shows the gravel strip.
- `validate_map` clean; `list_errored_blueprints` empty; PIE running at `PS_Camp` with Manny visible in `day2_*_pie_camp.png`.

## Risks / fallbacks
- Licence lapses mid-session → `shovel_reload_license`; if still invalid, finish the file-only work (C++, packs, docs) and report.
- Generator output lands in unexpected paths or writes the deprecated ini section → inspect, move, fix by hand (the generators are run for the calendar claim, not trusted).
- UBT errors → iterate `build_run` with the editor down; the editor is only relaunched on a green build.
- Editor relaunch stalls on the WP map (Day 1 saw an 80 s stall) → keep polling `shovel_status`, never spawn a second editor.
- `set_cdo_property` cannot ImportText an object array → the Python CDO fallback above.
- Registration works but painted layers still do not render → `force_layers_full_update`, then re-run `paint_weight_layer`; last resort: note it and keep the auto-material (the game is not blocked).
- Manny loads but T-poses (AnimClass not applied) → re-run `set_anim_class` after compile; check `get_component_details Mesh`.

---

# Day 3 execution plan (session 2026-09-15, after Day 2)

## Context

Day 3 is the calendar's **Thread #1** media day ("Every domain, one plugin"): tweet 1 needs a 45 s clip
"prompt → Blueprint graph builds itself → auto-layout tidies it → PIE proof", tweet 3 the spec/auto-layout
close-up, tweet 4 "symbol check rejecting a hallucinated call". The game grows by its first Blueprint-only
gameplay object: **`BP_Campfire`**, a child of the Day 2 `AChallengeInteractableActor`, that heals the
overlapping player 10 HP/s, placed on the campfire pad at (−3000, −3000). Day 5 (crash), Day 12 (NPC,
music, concept board) and Day 14 (montage) all reuse this actor and location. No C++ changes today.

**Session-start facts**
- `shovel_status`: editor up, licence `valid` (`expires_at` 2026-09-15T00:13Z is past; the health endpoint
  reported `grace_until 2026-09-20` on Day 2). If a call returns a licence error → `shovel_reload_license`,
  then stop and tell the user.
- PIE is still running from Day 2's end protocol → `editor.stop_pie` first (Blueprint creation/compile
  must not happen during PIE).
- `Content/Challenge/` has no `Blueprints/` or `Materials/MI_*` yet; `BP_Campfire` does not exist.
- The engine index is up (`verify_symbols` rehearsed on Day 2: `ApplyHealth` confirmed,
  `RestoreFullHealth` class_only).

## Verified facts that shape the build (read from the Shovel 0.29.0 plugin source + UE 5.8 headers)

| Fact | Consequence |
|---|---|
| `build_blueprint_from_spec` delegates every `nodes[]` entry to `add_node` with `type` = `node_type`; the pass-through keys are `position, function_name, target_class, variable_name, event_name, macro_name, macro_blueprint, cast_class, actor_class, struct_type, enum_type, format, num_entries` (`MonolithBlueprintBuildActions.cpp:252-276`). Supported types: `CallFunction, VariableGet, VariableSet, CustomEvent, Branch, Sequence, MacroInstance, SpawnActorFromClass, DynamicCast, Self, Return, MakeStruct, …`; the alias `event` → **CustomEvent**; any other name falls to a generic `UK2Node_*` fallback that only calls `AllocateDefaultPins()` (no event binding) | **Native override events (`ReceiveActorBeginOverlap` / `EndOverlap`) cannot be produced by the spec.** Create them first with `blueprint.add_event_node {event_name:"BeginOverlap"}` / `"EndOverlap"` (alias table → `ReceiveActorBeginOverlap`/`ReceiveActorEndOverlap`, returns the real node id), build everything else from the spec, then bridge with one `connect_pins_bulk` (real ids from the spec's id map). Record this as a Shovel finding |
| Pin names are case-insensitive; a wrong name returns the available pins (`Skills/unreal-blueprints/SKILL.md` Rules). Exec pins are `execute` / `then` (Day 2 export) | spec uses lowercase; recovery = read the error's pin list, re-issue with `connect_pins` |
| `UK2Node_DynamicCast` names its result pin `PN_CastedValuePrefix ("As") + TargetType->GetDisplayNameText()`; `UField::GetDisplayNameText()` = `FName::NameToDisplayString(Name, false)` → spaces before capitals (`K2Node_DynamicCast.cpp:130`, `Class.cpp:313`) | the cast output pin is **`AsChallenge Player Character`** (with spaces); cast input pin `Object`; exec outs `then` / `CastFailed` |
| `UKismetSystemLibrary::K2_SetTimer(UObject* Object, FString FunctionName, float Time, bool bLooping, bool bMaxOncePerFrame=false, float InitialStartDelay=0, float InitialStartDelayVariance=0)` and `K2_ClearTimer(UObject* Object, FString FunctionName)` both carry `DefaultToSelf="Object"`, neither is deprecated in 5.8 (`KismetSystemLibrary.h:901-919`) | leave the `Object` pins unconnected (self); pin defaults `FunctionName="HealTick"`, `Time="1.0"`, `bLooping="true"` |
| `AChallengeCharacterBase::ApplyHealth(float Delta)` is `BlueprintCallable` (`ApplyModToAttribute` Additive; the attribute set clamps to `[0, MaxHealth]`); `GetHealth()` is `BlueprintPure` → Python `apply_health()` / `get_health()`; `AChallengePlayerCharacter` is the concrete player class | CallFunction `ApplyHealth` `target_class:"ChallengeCharacterBase"`, target pin `self`, input `Delta`. Cast to **`ChallengePlayerCharacter`** (not the base) so Day 11 bandits wandering into the sphere are not healed |
| `AChallengeInteractableActor`: `Mesh` (root `UStaticMeshComponent`), `InteractionSphere` 250 cm, `QueryOnly`, `WorldDynamic`, overlaps `ECC_Pawn` only, `SetGenerateOverlapEvents(true)`; `Prompt` is an `FText` UPROPERTY | the actor-level BeginOverlap fires when the Manny capsule enters the 250 cm sphere (≈ 292 cm from the actor origin); `OnInteracted` stays unbound today (E-key heal burst is a Day 5 follow-up with the prompt) |
| `add_variable` / spec `variables[]` type strings: `float`, `object:ChallengePlayerCharacter` (`add_variable` schema: "bool, int, float, string, struct:Vector, object:Actor, array:float") | as written in the spec below |
| Spec `components[]` = `{name, class, parent?}` only; properties go through `blueprint.set_component_property {asset_path, component_name, property_name, value}` (Details-panel ImportText, writes SCS + inherited native components) | one call per property after the spec |
| `mesh.place_blueprint_actor {blueprint, location, rotation?, scale?, properties?, label?, folder?}`; `editor.set_actor_uproperties {actor_name, properties}` (editor fallback) | place, then `bIsSpatiallyLoaded=false` (Day 2 convention for gameplay actors on the WP map) |
| Prop assets on disk: `/Game/LevelPrototyping/Meshes/SM_Cylinder`, `/Game/LevelPrototyping/Materials/MI_PrototypeGrid_TopDark`, `/Engine/BasicShapes/Cone`, `/Game/Imported/PolyHaven/moon_rock_02_2k/StaticMeshes/moon_rock_02_2k` (AABB 25 × 25 × 20 cm, pivot at the base), `/Game/LevelPrototyping/Interactable/JumpPad/Assets/Materials/M_SimpleGlow` (vector parameter `Color`) | campfire look = dark cylinder ash bed + orange glow cone + three scaled moon rocks + point light; `MI_CampfireGlow` from `M_SimpleGlow` |
| `run_pie_smoke`: `probe_scripts [{at_seconds, python}]` fire once against the live world; `settle` (default on) holds t=0 until WP streaming is idle; `expect` ops include `becomes_within {to, seconds, window}`; `log_patterns.must_present`; `duration` ≤ 120 | Day 2 quirks still apply: run **without** `map`, gas attribute `ChallengeAttributeSet.Health`, movement through a Python slate post-tick callback on the public `do_move` |
| `pie.set_control_rotation {yaw, pitch, hold_frames}` mutates the live PIE controller | end protocol turns the camera toward the campfire (yaw ≈ 162° from the camp) before the screenshot |

## Deliverables

### A. Content
| Asset / actor | Details |
|---|---|
| `/Game/Challenge/Materials/MI_CampfireGlow` | `material.create_material_instance {parent_material: M_SimpleGlow, vector_parameters:{Color:{R:5,G:1.6,B:0.2,A:1}}}` (HDR orange; raise R/G if the cone looks dull) |
| `/Game/Challenge/Blueprints/Interactables/BP_Campfire` | parent `ChallengeInteractableActor`. Variables `HealPerSecond` (float, 10, instance editable), `CurrentPlayer` (object:ChallengePlayerCharacter). Components (all under `Mesh`): `FlameMesh` (StaticMeshComponent, Cone, `MI_CampfireGlow`, scale (0.6, 0.6, 0.9), Z +6), `FireLight` (PointLightComponent, (0,0,90), colour (255,140,50), intensity 2500, attenuation 1500), `Stone_A/B/C` (StaticMeshComponent, moon rock, scale 3 / 2.6 / 2.8 at radius 80 cm, yaw 0 / 120 / 240). `Mesh` = `SM_Cylinder` scaled (1.2, 1.2, 0.08) with `MI_PrototypeGrid_TopDark`. CDO `Prompt` = "Rest by the fire". Graph: `BeginOverlap → Cast to ChallengePlayerCharacter → Set CurrentPlayer → K2_SetTimer("HealTick", 1.0, looping)`; `HealTick → CurrentPlayer.ApplyHealth(HealPerSecond) → PrintString "Campfire heals +10"`; `EndOverlap → K2_ClearTimer("HealTick")` |
| Actor `Campfire` in `L_Valley` | at (−3000, −3000, ground Z from `mesh.query_raycast`), folder `Challenge/Interactables`, `bIsSpatiallyLoaded=false` |
| `Saved/Generated/bp_campfire_spec.json`, `Saved/Generated/bp_campfire_export.json` | the spec as sent + `export_graph` after auto-layout (node count, positions → day log) |
| `Saved/Screenshots/Challenge/day3_01_campfire_editor.png`, `day3_02_pie_camp.png` | editor close-up of the placed campfire; PIE at `Camp` facing the campfire |

### B. Docs / memory
- `Docs/challenge-game-pass.md`: row 3 ✅ + session date + clip note; Day 3 log (deliverables, actions per
  namespace, `verify_symbols` verdict table, smoke expectations table, clip notes, carry-over ToDos incl. the
  spec-builder finding); claim-ledger rows 3 already point at `BP_Campfire` / the verdict — fill "proof"
  wording; registry rows (BP_Campfire, MI_CampfireGlow, actor `Campfire`, the two JSON files).
- Memory `shovel-environment-quirks.md`: spec builder has no native-event type (`add_event_node` +
  `connect_pins_bulk`), cast pin naming with spaces, pin names case-insensitive.
  `challenge-game-pass-sessions.md`: Day 3 done, next is Day 4.

## Steps (in order)

**0. Start protocol** — board row 3 → 🔄; `editor.stop_pie`; `editor.list_dirty_packages` → `save_packages`
if any; regression: re-run the Day 2 smoke (`marker CHALLENGE_DAY2`, 6 s, `pre_pie.console ["challenge.StartTag Camp"]`,
`sample_spec` vel/pos/hp/spd as in the Day 2 log, probe at 1.0 s registering a slate post-tick callback that calls
`do_move(0, 1)` for 3 s, the six Day 2 expectations) → `poll_pie_smoke` until `ok:true`. A failure here is a
regression to fix before Day 3 work.

**1. Material instance** — `material_query create_material_instance` (table A) → `get_instance_parameters` to confirm.

**2. Blueprint shell** — `blueprint_query create_blueprint {save_path:"/Game/Challenge/Blueprints/Interactables/BP_Campfire", parent_class:"ChallengeInteractableActor"}`
→ `get_parent_class` shows `ChallengeInteractableActor`.

**3. Native events (outside the spec, see facts)** — `blueprint_query add_event_node {asset_path, event_name:"BeginOverlap", position:[0,0]}`
→ note `node_id` **E1**; `add_event_node {event_name:"EndOverlap", position:[0,700]}` → **E2**.

**4. Build from spec (the filmed call)** — write the payload to `Saved/Generated/bp_campfire_spec.json` first, then
`blueprint_query build_blueprint_from_spec` with:
```json
{"asset_path":"/Game/Challenge/Blueprints/Interactables/BP_Campfire",
 "variables":[
   {"name":"HealPerSecond","type":"float","default_value":"10.0","instance_editable":true,"category":"Campfire"},
   {"name":"CurrentPlayer","type":"object:ChallengePlayerCharacter","instance_editable":false,"category":"Campfire"}],
 "components":[
   {"name":"FlameMesh","class":"StaticMeshComponent","parent":"Mesh"},
   {"name":"FireLight","class":"PointLightComponent","parent":"Mesh"},
   {"name":"Stone_A","class":"StaticMeshComponent","parent":"Mesh"},
   {"name":"Stone_B","class":"StaticMeshComponent","parent":"Mesh"},
   {"name":"Stone_C","class":"StaticMeshComponent","parent":"Mesh"}],
 "nodes":[
   {"id":"cast","type":"DynamicCast","cast_class":"ChallengePlayerCharacter","position":[400,0]},
   {"id":"setP","type":"VariableSet","variable_name":"CurrentPlayer","position":[800,0]},
   {"id":"timer","type":"CallFunction","function_name":"K2_SetTimer","target_class":"KismetSystemLibrary","position":[1200,0]},
   {"id":"tick","type":"CustomEvent","event_name":"HealTick","position":[0,350]},
   {"id":"getP","type":"VariableGet","variable_name":"CurrentPlayer","position":[200,500]},
   {"id":"getH","type":"VariableGet","variable_name":"HealPerSecond","position":[200,600]},
   {"id":"heal","type":"CallFunction","function_name":"ApplyHealth","target_class":"ChallengeCharacterBase","position":[500,350]},
   {"id":"print","type":"CallFunction","function_name":"PrintString","target_class":"KismetSystemLibrary","position":[900,350]},
   {"id":"clear","type":"CallFunction","function_name":"K2_ClearTimer","target_class":"KismetSystemLibrary","position":[400,700]}],
 "connections":[
   {"source":"cast","source_pin":"then","target":"setP","target_pin":"execute"},
   {"source":"cast","source_pin":"AsChallenge Player Character","target":"setP","target_pin":"CurrentPlayer"},
   {"source":"setP","source_pin":"then","target":"timer","target_pin":"execute"},
   {"source":"tick","source_pin":"then","target":"heal","target_pin":"execute"},
   {"source":"getP","source_pin":"CurrentPlayer","target":"heal","target_pin":"self"},
   {"source":"getH","source_pin":"HealPerSecond","target":"heal","target_pin":"Delta"},
   {"source":"heal","source_pin":"then","target":"print","target_pin":"execute"}],
 "pin_defaults":[
   {"node_id":"timer","pin_name":"FunctionName","value":"HealTick"},
   {"node_id":"timer","pin_name":"Time","value":"1.0"},
   {"node_id":"timer","pin_name":"bLooping","value":"true"},
   {"node_id":"clear","pin_name":"FunctionName","value":"HealTick"},
   {"node_id":"print","pin_name":"InString","value":"Campfire heals +10"},
   {"node_id":"print","pin_name":"Duration","value":"1.0"},
   {"node_id":"print","pin_name":"TextColor","value":"(R=1.0,G=0.55,B=0.2,A=1.0)"}],
 "auto_compile":false}
```
Read the response: `id_map` (spec id → real node id), per-connection results, `warnings`. Any failed connection →
the error lists the real pin names → `connect_pins` with the corrected name (most likely candidate: the cast pin).

**5. Bridge the native events** — `blueprint_query connect_pins_bulk {asset_path, connections:[
{source_node:E1, source_pin:"then", target_node:<cast>, target_pin:"execute"},
{source_node:E1, source_pin:"OtherActor", target_node:<cast>, target_pin:"Object"},
{source_node:E2, source_pin:"then", target_node:<clear>, target_pin:"execute"}]}` (real ids from steps 3–4).

**6. Component + CDO properties** — `blueprint_query set_component_property` (all on the BP path):
`Mesh StaticMesh "/Game/LevelPrototyping/Meshes/SM_Cylinder.SM_Cylinder"`, `Mesh RelativeScale3D "(X=1.2,Y=1.2,Z=0.08)"`,
`Mesh OverrideMaterials "(/Game/LevelPrototyping/Materials/MI_PrototypeGrid_TopDark.MI_PrototypeGrid_TopDark)"`;
`FlameMesh StaticMesh "/Engine/BasicShapes/Cone.Cone"`, `FlameMesh OverrideMaterials "(/Game/Challenge/Materials/MI_CampfireGlow.MI_CampfireGlow)"`,
`FlameMesh RelativeLocation "(X=0,Y=0,Z=6)"`, `FlameMesh RelativeScale3D "(X=0.6,Y=0.6,Z=0.9)"`;
`FireLight RelativeLocation "(X=0,Y=0,Z=90)"`, `FireLight Intensity 2500`, `FireLight LightColor "(R=255,G=140,B=50,A=255)"`, `FireLight AttenuationRadius 1500`;
`Stone_A StaticMesh <moon_rock>`, `Stone_A RelativeLocation "(X=80,Y=0,Z=0)"`, `Stone_A RelativeScale3D "(X=3,Y=3,Z=3)"`;
`Stone_B` at `(X=-40,Y=70,Z=0)` scale 2.6 `RelativeRotation "(Pitch=0,Yaw=120,Roll=0)"`; `Stone_C` at `(X=-40,Y=-70,Z=0)` scale 2.8 yaw 240.
CDO: `set_cdo_property {property_name:"Prompt", value:"Rest by the fire"}` (FText ImportText accepts a plain string; fallback
Python `unreal.get_default_object(cls).set_editor_property('prompt', unreal.Text('Rest by the fire'))`).
Check `SM_Cylinder` bounds with `mesh.get_mesh_bounds` first: if its pivot is centred, lift `Mesh` so the slab sits on the ground.

**7. Auto-layout + compile (filmed)** — `blueprint_query auto_layout {asset_path, formatter:"shovel"}` (record `formatter_used`,
moved-node count) → `compile_blueprint` → `validate_blueprint` → `export_graph` → save to `Saved/Generated/bp_campfire_export.json`
(node count + positions for the log) → `get_components` / `get_cdo_properties` to confirm the property writes.

**8. Symbol check (filmed)** — `source_query verify_symbols {symbols:["AChallengeCharacterBase::ApplyHealth",
"AChallengeCharacterBase::RestoreFullHealth","UKismetSystemLibrary::K2_SetTimer"]}` → expect confirmed / `class_only` (`exists:false`)
/ confirmed with signature + deprecation status; paste the three records into the day log.

**9. Place** — `mesh_query query_raycast {start:[-3000,-3000,800], end:[-3000,-3000,-800]}` → ground Z (pad was flattened to ≈ 0 on Day 1)
→ `mesh_query place_blueprint_actor {blueprint:"/Game/Challenge/Blueprints/Interactables/BP_Campfire", location:[-3000,-3000,<Z>], label:"Campfire", folder:"Challenge/Interactables", properties:{"bIsSpatiallyLoaded":false}}`
→ `editor_query set_actor_uproperties {actor_name:"Campfire", properties:{bIsSpatiallyLoaded:false}}` if the spawn property was ignored
→ `editor.move_camera [-3450,-3450,220]` + `look_at [-3000,-3000,40]` → `capture_viewport` → `Saved/Screenshots/Challenge/day3_01_campfire_editor.png`
(stones, dark bed, glowing cone, warm light on the grass). If pines re-appeared on the pad → `foliage.remove_foliage_in_radius {center:[-3000,-3000,0], radius:600}` (PIE stopped).

**10. Save + validate** — `editor.save_packages` (BP, MI) → `editor.save_level` (WP save can stall > 60 s and drop the proxy response:
re-poll `shovel_status`, never relaunch) → `editor.validate_map` → `list_errored_blueprints` (empty) → `list_dirty_packages` (empty).

**11. Smoke** (`editor_query run_pie_smoke`, then `poll_pie_smoke` every 3 s):
```json
{"marker":"CHALLENGE_DAY3","duration":14,"sample_vars":[],
 "stages":{"pre_pie":{"console":["challenge.StartTag Camp"]}},
 "sample_spec":[
   {"name":"player_hp","source":"gas","root":"player_pawn","attribute":"ChallengeAttributeSet.Health"},
   {"name":"pos","source":"property","root":"player_pawn","path":"RootComponent.RelativeLocation"},
   {"name":"vel","source":"property","root":"player_pawn","path":"CharacterMovement.Velocity"}],
 "probe_scripts":[
   {"at_seconds":1.0,"python":"<DAMAGE>"},
   {"at_seconds":1.5,"python":"<WALK>"}],
 "log_patterns":{"must_present":["CHALLENGE_DAMAGE applied hp=60","Campfire heals"]},
 "expect":[
   {"id":"starts_full","op":"eq","var":"player_hp","value":100,"when":"initial"},
   {"id":"damaged_to_60","op":"eq","var":"player_hp","value":60,"when":"ever"},
   {"id":"walked","op":"gt","var":"vel.len","value":50,"when":"ever"},
   {"id":"reached_campfire_x","op":"lt","var":"pos.x","value":-2500,"when":"final"},
   {"id":"reached_campfire_y","op":"gt","var":"pos.y","value":-3500,"when":"final"},
   {"id":"heal_started","op":"becomes_within","var":"player_hp","to":70,"seconds":10,"window":{"from":1.5,"to":14}},
   {"id":"healed","op":"gt","var":"player_hp","value":60,"when":"final"},
   {"id":"healed_two_ticks","op":"gte","var":"player_hp","value":80,"when":"final","severity":"warn"},
   {"id":"clean_log","op":"no_error"}]}
```
`<DAMAGE>`:
```python
import unreal
w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
p = unreal.GameplayStatics.get_player_pawn(w, 0)
p.apply_health(-40.0)
print('CHALLENGE_DAMAGE applied hp=%s' % p.get_health())
```
`<WALK>` (steers toward the campfire in the controller's frame, stops 150 cm short, self-unregisters after 9 s):
```python
import unreal, math
w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
p = unreal.GameplayStatics.get_player_pawn(w, 0)
pc = unreal.GameplayStatics.get_player_controller(w, 0)
tx, ty = -3000.0, -3000.0
st = {'t': 0.0, 'h': None}
def tick(dt):
    st['t'] += dt
    try:
        if st['t'] > 9.0:
            unreal.unregister_slate_post_tick_callback(st['h']); return
        loc = p.get_actor_location()
        dx, dy = tx - loc.x, ty - loc.y
        dist = math.hypot(dx, dy)
        if dist < 150.0:
            return
        dx, dy = dx / dist, dy / dist
        yaw = math.radians(pc.get_control_rotation().yaw)
        fx, fy = math.cos(yaw), math.sin(yaw)
        rx, ry = -math.sin(yaw), math.cos(yaw)
        p.do_move(dx * rx + dy * ry, dx * fx + dy * fy)
    except Exception as e:
        unreal.log_warning('CHALLENGE_WALK stopped: %s' % e)
        unreal.unregister_slate_post_tick_callback(st['h'])
st['h'] = unreal.register_slate_post_tick_callback(tick)
print('CHALLENGE_WALK registered')
```
Timeline: damage at 1 s (100 → 60), walk 1.5 → ≈ 8 s (2900 cm at 500 cm/s), overlap ≈ 8 s, heal ticks at ≈ 9, 10, 11, 12, 13 s
→ final 100 (clamped). `heal_started` proves the first tick, `healed_two_ticks` (warn) the loop, `reached_campfire_*` the geometry,
`must_present` the Blueprint's own `PrintString` line in the log.

**12. End protocol** — `editor.run_console_command "challenge.StartTag Camp"` → `editor.start_pie` (leave running)
→ `pie_query set_control_rotation {yaw:162, pitch:-8, hold_frames:30}` (camera toward the campfire, 31 m away)
→ `editor.capture_viewport {output_path:"Saved/Screenshots/Challenge/day3_02_pie_camp.png"}` (check `captured_ok`; the glow cone
and warm light should read through the fog) → for the clip, open the graph on screen:
`python_query execute_script` `unreal.get_editor_subsystem(unreal.AssetEditorSubsystem).open_editor_for_assets([unreal.load_asset('/Game/Challenge/Blueprints/Interactables/BP_Campfire')])`.

**13. Docs + memory** — Day 3 log, board ✅, registry, claim ledger, memory files (§B).

## Verification (what "done" means)
- `build_blueprint_from_spec` response: 9 nodes created, 7/7 connections ok (or fixed by `connect_pins` with the real pin name),
  no warnings other than informational; `connect_pins_bulk` 3/3 ok; `compile_blueprint` clean; `validate_blueprint` no errors.
- `auto_layout` reports `formatter_used:"shovel"` and moved every node; the export JSON shows events on the left, exec chains left→right.
- `verify_symbols`: `ApplyHealth` confirmed, `RestoreFullHealth` `exists:false, evidence:"class_only"`, `K2_SetTimer` confirmed + not deprecated.
- Smoke `ok:true` with all error-severity expectations PASS and `must_present` both matched; table pasted into the day log.
- `validate_map` clean, `list_errored_blueprints` empty, no dirty packages, PIE running at `PS_Camp` with the campfire visible in `day3_02_pie_camp.png`.

## Risks / fallbacks
- Cast pin name rejected → the error lists the pins; connect with `connect_pins` using the listed name (spaces are the expected form).
- Spec-built `K2_SetTimer` node's `Object` pin does not default to self → add `{"type":"Self"}` node and connect its `self` pin to `timer.Object` / `clear.Object`.
- `PrintString` without a resolvable class → keep `target_class:"KismetSystemLibrary"` (Day 2 used it); the hidden `WorldContextObject` pin needs nothing.
- Overlap never fires in PIE (no `Campfire heals` line) → check `mesh.query_overlap` at the actor, confirm the pawn capsule's `bGenerateOverlapEvents`;
  fallback: `add_node ComponentBoundEvent {component_name:"InteractionSphere", delegate_property_name:"OnComponentBeginOverlap"}` and re-bridge.
- `set_component_property` cannot write `OverrideMaterials` → Python on the SCS template (`set_material(0, mi)`) or `mesh.set_actor_material` on the placed instance.
- `place_blueprint_actor` ignores `bIsSpatiallyLoaded` → `set_actor_uproperties`; verify with Python `get_editor_property('is_spatially_loaded')`.
- WP `save_level` stall → wait, re-poll `shovel_status`, then `list_dirty_packages`.
- Smoke walk drifts (control yaw ≠ 90) → the probe computes the frame from the live control rotation, so it self-corrects; if the pawn is blocked by a stone, reduce the stop distance check to 200 cm.
- Licence lapses → `shovel_reload_license`; if still invalid, finish docs and report.

---

# Day 4 execution plan (session 2026-09-15, after Day 3)

## Context

Day 4 is the calendar's **PIE verification** media day: "One PIE session, typed assertions — did the ability
apply, did the enemy aggro, did the HUD show the right number — sampled every frame, deterministic pass/fail.
Assert on state, not screenshots." (media: assertion list left, PIE right, green pass/fail table at the end).
The game grows by its combat loop: the GAS melee ability `GA_MeleeAttack` (child of the Day 2
`UChallengeMeleeAbility`), its damage/cost effects, a hit cue, a training dummy (child of
`AChallengeEnemyCharacter`) 2.5 m north of the camp, and `WBP_HUD` whose bar and numbers are bound to the
live attributes. Everything is assets only — no C++ today. Day 5's crash take, Day 11's bandits
(`GE_Damage_Bandit`), Day 13's regression suite and Day 14's shot 2 (ability + HUD) all reuse today's work.

**Session-start facts (verified)**
- `shovel_status`: editor up, licence `valid` (`expires_at` still the past 2026-09-15T00:13Z date; a licence
  error → `shovel_reload_license`, then stop and tell the user). `is_pie_active` = false, no PIE to stop.
- `BP_ChallengePlayerController` CDO: `HUDWidgetClass = None`, `DefaultMappingContexts` = the three IMCs.
  `BP_ChallengeCharacter` has no SCS components; the inherited native ASC is `AbilitySystemComponent`
  (`ChallengeAbilitySystemComponent`), the mesh component is `CharacterMesh0`, capsule `CollisionCylinder`.
- Tags `GameplayCue.Attack`, `GameplayCue.Attack.Impact` are registered (native in `ChallengeGameplayTags`)
  → no `add_gameplay_tags` call needed.
- `Content/Challenge/` has no `GAS/`, `UI/` or `Characters/Enemies/` folders yet.
- `Saved/Generated/day3_smoke.json` still carries the failed `becomes_within {to:70}` form — the regression
  re-run must use `value:70` (rewrite the file).
- `editor.get_viewport_info` reports 0×0 outside PIE; the smoke's click coordinates are read from it during
  the regression PIE (any point inside the viewport works — Day 2's click fired `DoAttack`).

## Verified facts that shape the build (Shovel 0.29.0 source + project C++)

| Fact | Consequence |
|---|---|
| `gas.build_effect_from_spec {save_path, spec}`: `spec.duration_policy` ∈ `instant`/`has_duration`/`infinite` (required), `duration_magnitude?`, `period?`, `modifiers:[{attribute:"Class.Prop", operation, magnitude:{type:"scalable_float", value}}]` (shorthand `value` also accepted), `stacking?:{type,limit}`, `components?:[{type:"asset_tags", config:{tags:[…]}}]`. Operations: `Add`/`Additive`, `Multiply`, `MultiplyCompound`, `Divide`, `Override`, `AddFinal`. The attribute class is looked up as the bare name, then `U`+name, then name+`_C` (`MonolithGASEffectActions.cpp:128-172`, `2583-2760`); a bad attribute/op lands in `warnings[]`, not an error | spec attributes written as `ChallengeAttributeSet.Health`; **read `warnings` on every response** and confirm with `get_gameplay_effect` |
| `gas.build_ability_from_spec {save_path, spec}` = `create_ability` (parent resolved with or without `U`; asset-path parents via `/Game/...`) → `set_ability_policy` (exact strings `InstancedPerActor`, `LocalPredicted`) → `set_ability_tags` per key of `spec.tags` (containers `AbilityTags`, `ActivationBlockedTags`, `CancelAbilitiesWithTag`, …; mode `set`) → `set_ability_cost {cost_effect_class}` → cooldown → triggers → flags. **It generates no graph** (`MonolithGASAbilityActions.cpp:2129-2273`) | the native `UChallengeMeleeAbility::ActivateAbility` (commit → `PerformMeleeSweep` → end) stays in charge; `DamageEffect` is set afterwards with `blueprint.set_cdo_property`; `validate_ability` may flag "no CommitAbility/EndAbility in graph" — record it as expected for a native parent |
| `gas.grant_ability_to_pawn {pawn_bp_path, ability_class_path}`: SCS ASC first, else the native ASC on the CDO (`FindComponentByClass`), then the first `TArray<TSubclassOf<…>>` UPROPERTY whose name contains "Ability" and whose MetaClass accepts the class → appends, marks modified, **compiles but does not save** (`MonolithGASScaffoldActions.cpp:1773-1921`) | response `startup_array_property:"StartupAbilities"`; `save_packages` afterwards; `UChallengeAbilitySystemComponent::GrantStartup` gives the ability on `InitializeAbilitySystem` |
| `AChallengeCharacterBase::PerformMeleeSweep` sphere-sweeps `ECC_Pawn` from the actor location `Range` forward with `Radius`, applies the GE spec to every other `AChallengeCharacterBase`, logs `"<name> melee sweep: N victim(s)"`. `AChallengePlayerCharacter::DoAttack` → `TryActivateAbilitiesByTag(Ability.Attack.Melee)`; `IMC_Challenge` maps LeftMouseButton → `IA_Attack` | `PS_Camp` (0, −4000, 200) yaw 90 faces +Y; the dummy at (0, −3750) is 250 cm ahead, inside Range 300 + Radius 80; log pattern `melee sweep: 1 victim` proves the hit |
| `UChallengeMeleeAbility` ctor: InstancedPerActor, LocalPredicted, asset tag `Ability.Attack.Melee`, blocked by `State.Dead`; `CommitAbility` applies `CostGameplayEffectClass` (Stamina −10 → 90) | the spec repeats the tags/policies for the record; the cost GE must be Instant with a Stamina modifier |
| `AChallengeEnemyCharacter`: `AutoPossessAI = PlacedInWorldOrSpawned`, mesh offset (0, 0, −96) yaw −90 already set in C++, `MaxWalkSpeed 300`; default capsule is 34 × 88 | dummy: `set_cdo_property AutoPossessAI "Disabled"` (no AI controller until Day 9 — `BeginPlay` still runs `InitializeAbilitySystem`); capsule 42 × 96; with no controller `UCharacterMovementComponent` skips movement unless `bRunPhysicsWithNoController` → set it and place the capsule centre at ground + 97 |
| `gas.bind_widget_to_attribute {wbp_path, widget_name, target_property:"Percent"|"Text", attribute:"ChallengeAttributeSet.Health", max_attribute?, format:"percent_0_1"|"int_text", update_policy:"on_change", owner_resolver:"owning_player_pawn"}` installs `UMonolithGASAttributeBindingClassExtension` (a `UWidgetBlueprintGeneratedClassExtension`) that subscribes in `Construct` and **pushes the initial value** (`MonolithGASAttributeBindingClassExtension.cpp:302-316`); compiles + saves the WBP. The class lives in `MonolithGAS`, an **Editor** module (`Shovel.uplugin`) | works in PIE (today's claim); it cannot exist in a packaged game → carry-over for Day 6's C++ cycle: native `UChallengeHUDWidget` base (`BindWidget` + delegate subscription in `NativeConstruct`), reparent `WBP_HUD`, `clear_widget_attribute_bindings`; Day 13 depends on it |
| `ui.create_hud_element {asset_path, element_type:"health_bar"|"stamina_bar", widget_name_prefix}` builds `<prefix>_Container` (VerticalBox in a canvas slot anchored bottom_left: health at (20, −80) 300×60, stamina at (20, −150) 300×40), `<prefix>_Bar` (ProgressBar, percent 1.0), `<prefix>_Label` (TextBlock "HEALTH"/"STAMINA"); compiles, no save (`MonolithUITemplateActions.cpp:146-220`) | prefixes `Health` / `Stamina` → widget names `Health_Bar`, `Stamina_Bar` for the bindings |
| `ui.add_widget {asset_path, widget_class:"TextBlock", widget_name, anchor_preset, position:{x,y}, auto_size}` + `ui.set_slot_property {alignment:{x,y}}`, `ui.set_text`, `ui.set_font {font_size}`, `ui.set_widget_is_variable {wbp_path, widget_name, is_variable}` (compiles so the variable materialises), `ui.capture_widget {asset_path, width, height, output_path}` (offscreen PNG, no PIE) | number TextBlocks `HealthText` / `StaminaText` are variables → readable from Python via `get_editor_property('HealthText')` |
| `run_pie_smoke`: `root:"actor:<substr>"` matches the actor **label** first, then name/class (`MonolithPieSmokeSampling.cpp:90-120`); `input_events` `click` needs viewport-local `x`/`y`; `log_patterns` object supports `must_present` + `observe_only`; `expect` entries accept `window` and `severity`; `becomes_within` takes `value` (Day 3) | dummy label `TrainingDummy`; the cue line goes into `observe_only` (counted, never fails the run); `player_stood_still` gets `window.from 1.5` because the pawn falls 104 cm at spawn |
| `blueprint.override_parent_function {asset_path, parent_function_name:"OnExecute"}` authors a BP override with a return pin (returns `graph_name`, `entry_node_id`, `return_pin_*`); `UGameplayCueNotify_Static::OnExecute` is a `BlueprintNativeEvent` returning bool; `gas.link_cue_to_effect` adds the tag to `GameplayCues.Added` on the GE | the cue prints an on-screen/log line "GCN_Attack_Impact: hit" — the visible hit reaction for the clip and the `observe_only` log proof |
| `blueprint.set_cdo_property` writes enums by name and class refs by object path (Day 2 precedent `DefaultPawnClass`) | `AutoPossessAI:"Disabled"`, `DamageEffect:"/Game/Challenge/GAS/Effects/GE_Damage_Melee.GE_Damage_Melee_C"`, `HUDWidgetClass:"/Game/Challenge/UI/WBP_HUD.WBP_HUD_C"` |
| Mannequin packs on disk: `/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple`, `SKM_Quinn_Simple` (same skeleton, `ABP_Unarmed` drives both) | the dummy uses Quinn so it reads as a different character on camera (confirm the path with `project.search` first; fallback Manny) |

## Deliverables

### A. Content
| Asset / actor | Details |
|---|---|
| `/Game/Challenge/GAS/Effects/GE_Damage_Melee` | Instant, `ChallengeAttributeSet.Health` Add −25, asset tag `Effect.Damage`, cue `GameplayCue.Attack.Impact` |
| `/Game/Challenge/GAS/Effects/GE_Cost_Stamina` | Instant, `ChallengeAttributeSet.Stamina` Add −10 |
| `/Game/Challenge/GAS/Effects/GE_Damage_Bandit` | Instant, `ChallengeAttributeSet.Health` Add −10, asset tag `Effect.Damage` (Day 11) |
| `/Game/Challenge/GAS/Cues/GCN_Attack_Impact` | burst (`UGameplayCueNotify_Static`), tag `GameplayCue.Attack.Impact`; `OnExecute` override → `PrintString "GCN_Attack_Impact: hit"` (red, 1.5 s) → returns true |
| `/Game/Challenge/GAS/Abilities/GA_MeleeAttack` | parent `ChallengeMeleeAbility`; InstancedPerActor, LocalPredicted; `AbilityTags` `Ability.Attack.Melee`, `ActivationBlockedTags` `State.Dead`; cost `GE_Cost_Stamina`; CDO `DamageEffect = GE_Damage_Melee`; granted via `BP_ChallengeCharacter`'s ASC `StartupAbilities` |
| `/Game/Challenge/Characters/Enemies/BP_TrainingDummy` | parent `ChallengeEnemyCharacter`; `CharacterMesh0` = `SKM_Quinn_Simple` + `ABP_Unarmed`; capsule 42 × 96; `CharMoveComp.bRunPhysicsWithNoController = true`; CDO `AutoPossessAI = Disabled` |
| Actor `TrainingDummy` in `L_Valley` | (0, −3750, ground + 97) yaw −90 (faces the camp), folder `Challenge/Enemies`, `bIsSpatiallyLoaded=false` |
| `/Game/Challenge/UI/WBP_HUD` | root CanvasPanel; `Health_Container/_Bar/_Label` (bottom-left), `Stamina_Container/_Bar/_Label` above it, `HealthText` / `StaminaText` (font 24) to the right of each bar; bindings: `Health_Bar.Percent` = Health/MaxHealth (`percent_0_1`), `Stamina_Bar.Percent` = Stamina/MaxStamina, `HealthText.Text` = Health (`int_text`), `StaminaText.Text` = Stamina (`int_text`) |
| `BP_ChallengePlayerController` CDO | `HUDWidgetClass = WBP_HUD_C` (the C++ `EnsureHUD` creates it on possess, after the pawn's ASC is initialised) |
| Files | `Saved/Generated/day4_ge_specs.json` (the three effect specs as sent), `day4_ga_melee_spec.json`, `day4_smoke.json`, `day4_probe_hud.py`, `day3_smoke_regression.json` (Day 3 smoke with `value`), `day4_smoke_report_<session>.json` |
| Screenshots | `Saved/Screenshots/Challenge/day4_01_hud_offscreen.png` (capture_widget), `day4_02_dummy_editor.png`, `day4_03_pie_camp_hud.png` (PIE at `Camp`, HUD 100/100, dummy ahead), `day4_04_pie_after_hit.png` (after one click: stamina 90, cue text on screen) |

### B. Docs / memory
- `Docs/challenge-game-pass.md`: row 4 ✅ + session date + clip note; Day 4 log (deliverables, the filmed sequence,
  actions per namespace, the smoke expectations table + `ok`/`log_ok`/`sample_ok`/`expectations_ok`/`stable_ok`,
  `var_summary`, the HUD probe line, `validate_gas_setup` score, clip notes, carry-over ToDos incl. the editor-only
  binding extension and the native HUD base class for Day 6); claim ledger "Assert on state, not screenshots" →
  proof = the Day 4 table + session id; Day 6 brief gains "`UChallengeHUDWidget` native base for WBP_HUD"; registry
  rows (effects, cue, ability, dummy BP + actor, WBP_HUD, spec/smoke files).
- Memory `shovel-environment-quirks.md`: effect/ability spec vocabulary, `grant_ability_to_pawn` does not save,
  the binding extension is editor-module-only, `create_hud_element` naming, smoke `actor:` matches labels.
  `challenge-game-pass-sessions.md`: Day 4 done, next is Day 5 (crash prep needs a C++ cycle + rehearsal).

## Steps (in order)

**0. Start protocol** — board row 4 → 🔄; `editor.is_pie_active` (false) ; `editor.list_dirty_packages` → `save_packages` if any.
Regression: rewrite `Saved/Generated/day3_smoke.json` with `{"id":"heal_started","op":"becomes_within","var":"player_hp","value":70,…}`
and re-run it (`run_pie_smoke` without `map`, poll `poll_pie_smoke` every 3 s; during the run read `editor.get_viewport_info`
for the PIE viewport size → click point = its centre, default (400, 300)) → expect `ok:true` 9/9; a failure here is a
regression to fix before Day 4 work. Save the report to `Saved/Generated/day3_regression_report_<id>.json`.

**1. Effects (filmed)** — write `Saved/Generated/day4_ge_specs.json`, then three `gas_query build_effect_from_spec` calls:
```json
{"save_path":"/Game/Challenge/GAS/Effects/GE_Damage_Melee",
 "spec":{"duration_policy":"instant",
         "modifiers":[{"attribute":"ChallengeAttributeSet.Health","operation":"Add","magnitude":{"type":"scalable_float","value":-25}}],
         "components":[{"type":"asset_tags","config":{"tags":["Effect.Damage"]}}]}}
{"save_path":"/Game/Challenge/GAS/Effects/GE_Cost_Stamina",
 "spec":{"duration_policy":"instant",
         "modifiers":[{"attribute":"ChallengeAttributeSet.Stamina","operation":"Add","magnitude":{"type":"scalable_float","value":-10}}]}}
{"save_path":"/Game/Challenge/GAS/Effects/GE_Damage_Bandit",
 "spec":{"duration_policy":"instant",
         "modifiers":[{"attribute":"ChallengeAttributeSet.Health","operation":"Add","magnitude":{"type":"scalable_float","value":-10}}],
         "components":[{"type":"asset_tags","config":{"tags":["Effect.Damage"]}}]}}
```
Read `warnings[]` (an unresolved attribute is a warning, not an error) → `get_gameplay_effect` on GE_Damage_Melee
(modifier attribute `Health`, op `Add`, value −25) → `validate_effect` × 3.

**2. Cue** — `gas_query create_gameplay_cue_notify {save_path:"/Game/Challenge/GAS/Cues/GCN_Attack_Impact", cue_tag:"GameplayCue.Attack.Impact", type:"burst"}`
→ `link_cue_to_effect {effect_path:"/Game/Challenge/GAS/Effects/GE_Damage_Melee", cue_tag:"GameplayCue.Attack.Impact"}`
→ `blueprint_query override_parent_function {asset_path:<GCN>, parent_function_name:"OnExecute"}` (note `graph_name`, `entry_node_id`)
→ `get_graph_data {graph_name, node_class_filter:"FunctionResult"}` for the result node id
→ `add_node {graph_name, type:"CallFunction", function_name:"PrintString", target_class:"KismetSystemLibrary"}`
→ `connect_pins` entry `then` → print `execute`; print `then` → result `execute`
→ `set_pin_default` print `InString` = "GCN_Attack_Impact: hit", `Duration` 1.5, `TextColor` (R=1,G=0.2,B=0.2,A=1); result `ReturnValue` = true
→ `compile_blueprint` → `get_cue_info`. Fallback if the override tooling fails: keep the bare cue (tag on the GE proves the link; the log proof is dropped).

**3. Ability (filmed)** — write `Saved/Generated/day4_ga_melee_spec.json`, then `gas_query build_ability_from_spec`:
```json
{"save_path":"/Game/Challenge/GAS/Abilities/GA_MeleeAttack",
 "spec":{"parent_class":"ChallengeMeleeAbility","display_name":"Melee Attack",
         "instancing_policy":"InstancedPerActor","net_execution_policy":"LocalPredicted",
         "tags":{"AbilityTags":["Ability.Attack.Melee"],"ActivationBlockedTags":["State.Dead"]},
         "cost_effect_class":"/Game/Challenge/GAS/Effects/GE_Cost_Stamina"}}
```
→ `blueprint_query set_cdo_property {asset_path:<GA>, property_name:"DamageEffect", value:"/Game/Challenge/GAS/Effects/GE_Damage_Melee.GE_Damage_Melee_C"}`
→ `gas_query get_ability_info` / `get_ability_tags` (confirm tags, cost, `DamageEffect`) → `validate_ability` (record the verdict; a "no Commit/End in graph" note is expected — the native parent commits)
→ `gas_query grant_ability_to_pawn {pawn_bp_path:"/Game/Challenge/Characters/Player/BP_ChallengeCharacter", ability_class_path:"/Game/Challenge/GAS/Abilities/GA_MeleeAttack"}`
→ response `asc_class:"ChallengeAbilitySystemComponent"`, `startup_array_property:"StartupAbilities"` → `editor.save_packages` (the grant only compiles).

**4. Training dummy** — `project_query search {query:"SKM_Quinn_Simple"}` (path check) →
`blueprint_query create_blueprint {save_path:"/Game/Challenge/Characters/Enemies/BP_TrainingDummy", parent_class:"ChallengeEnemyCharacter"}`
→ `set_component_property CharacterMesh0 SkeletalMeshAsset "/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"` (Day 2 used the alias `Mesh`; `get_components` lists `CharacterMesh0` — use whichever resolves)
→ `set_anim_class {bp_path, component:"CharacterMesh0", anim_bp_path:"/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed"}`
→ `set_component_property CollisionCylinder CapsuleHalfHeight 96`, `CapsuleRadius 42`; `CharMoveComp bRunPhysicsWithNoController true`
→ `set_cdo_property AutoPossessAI "Disabled"` → `compile_blueprint` → `get_cdo_properties` (AutoPossessAI Disabled, MeleeDamage 10)
→ `mesh_query query_raycast {start:[0,-3750,800], end:[0,-3750,-800]}` → ground Z (≈ 0 on the camp pad)
→ `mesh_query place_blueprint_actor {blueprint:<BP>, location:[0,-3750,<Z+97>], rotation:[0,-90,0], label:"TrainingDummy", folder:"Challenge/Enemies", properties:{"bIsSpatiallyLoaded":false}}`
→ `editor_query set_actor_uproperties {actor_name:"TrainingDummy", properties:{bIsSpatiallyLoaded:false}}` if the spawn property was ignored
→ `editor.move_camera [350,-4350,260]` + `look_at [0,-3750,90]` → `capture_viewport` → `day4_02_dummy_editor.png`.

**5. HUD** — `ui_query create_widget_blueprint {save_path:"/Game/Challenge/UI/WBP_HUD"}` (UserWidget, CanvasPanel root)
→ `create_hud_element {asset_path, element_type:"health_bar", widget_name_prefix:"Health"}` → `create_hud_element {element_type:"stamina_bar", widget_name_prefix:"Stamina"}`
→ `get_widget_tree` (confirm `Health_Bar`, `Stamina_Bar`, labels)
→ `add_widget {widget_class:"TextBlock", widget_name:"HealthText", anchor_preset:"bottom_left", position:{x:330,y:-86}, auto_size:true}` → `set_slot_property {widget_name:"HealthText", alignment:{x:0,y:1}}`;
   same for `StaminaText` at (330, −156) (fallback if alignment is refused: `anchor_preset:"top_left"` at (40, 80) / (40, 110))
→ `set_text` "--" × 2 → `set_font {font_size:24}` × 2 → `set_widget_is_variable` × 4 (`Health_Bar`, `Stamina_Bar`, `HealthText`, `StaminaText`)
→ `gas_query bind_widget_to_attribute` × 4:
   `{wbp_path, widget_name:"Health_Bar", target_property:"Percent", attribute:"ChallengeAttributeSet.Health", max_attribute:"ChallengeAttributeSet.MaxHealth", format:"percent_0_1"}`,
   `{widget_name:"Stamina_Bar", target_property:"Percent", attribute:"ChallengeAttributeSet.Stamina", max_attribute:"ChallengeAttributeSet.MaxStamina", format:"percent_0_1"}`,
   `{widget_name:"HealthText", target_property:"Text", attribute:"ChallengeAttributeSet.Health", format:"int_text"}`,
   `{widget_name:"StaminaText", target_property:"Text", attribute:"ChallengeAttributeSet.Stamina", format:"int_text"}`
→ `list_attribute_bindings` (4 rows) → `ui_query compile_widget` → `capture_widget {width:1280, height:720, output_path:"Saved/Screenshots/Challenge/day4_01_hud_offscreen.png"}`
→ `blueprint_query set_cdo_property {asset_path:"/Game/Challenge/Core/BP_ChallengePlayerController", property_name:"HUDWidgetClass", value:"/Game/Challenge/UI/WBP_HUD.WBP_HUD_C"}` → `compile_blueprint`.

**6. Save + validate** — `editor.list_dirty_packages` → `save_packages` (GE × 3, GCN, GA, BP_ChallengeCharacter, BP_TrainingDummy, WBP_HUD,
BP_ChallengePlayerController, the WP external-actor package of the dummy) → `list_dirty_packages` empty → `editor.validate_map` → `list_errored_blueprints` (empty)
→ `gas_query validate_gas_setup` (readiness score for the log).

**7. Smoke (filmed)** — write `Saved/Generated/day4_probe_hud.py` and `day4_smoke.json`, then `editor_query run_pie_smoke` (no `map`), `poll_pie_smoke` every 2 s:
```json
{"marker":"CHALLENGE_DAY4","duration":5,"sample_vars":[],"dispatch_interval":0.05,"strict_specs":true,
 "stages":{"pre_pie":{"console":["challenge.StartTag Camp"]}},
 "sample_spec":[
  {"name":"dummy_hp","source":"gas","root":"actor:TrainingDummy","attribute":"ChallengeAttributeSet.Health"},
  {"name":"player_hp","source":"gas","root":"player_pawn","attribute":"ChallengeAttributeSet.Health"},
  {"name":"stamina","source":"gas","root":"player_pawn","attribute":"ChallengeAttributeSet.Stamina"},
  {"name":"vel","source":"property","root":"player_pawn","path":"CharacterMovement.Velocity"}],
 "input_events":[{"at_seconds":1.0,"event":"click","button":"left","x":<vx/2>,"y":<vy/2>}],
 "probe_scripts":[{"at_seconds":3.5,"python":"<HUD>"}],
 "log_patterns":{"must_present":["melee sweep: 1 victim","CHALLENGE_HUD health_text=100 stamina_text=90"],
                 "observe_only":["GCN_Attack_Impact: hit"]},
 "expect":[
  {"id":"dummy_starts_full","op":"eq","var":"dummy_hp","value":100,"when":"initial"},
  {"id":"stamina_starts_full","op":"eq","var":"stamina","value":100,"when":"initial"},
  {"id":"ability_applied_2s","op":"becomes_within","var":"dummy_hp","value":75,"seconds":2.0,"window":{"from":1.0,"to":5.0}},
  {"id":"dummy_final_75","op":"eq","var":"dummy_hp","value":75,"when":"final"},
  {"id":"player_untouched","op":"eq","var":"player_hp","value":100,"when":"always"},
  {"id":"cost_paid","op":"eq","var":"stamina","value":90,"when":"final"},
  {"id":"player_stood_still","op":"lt","var":"vel.len","value":5,"when":"always","window":{"from":1.5,"to":5.0},"severity":"warn"},
  {"id":"clean_log","op":"no_error"}]}
```
`<HUD>`:
```python
import unreal
w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
c = unreal.load_class(None, '/Game/Challenge/UI/WBP_HUD.WBP_HUD_C')
ws = unreal.WidgetBlueprintLibrary.get_all_widgets_of_class(w, c, True)
if not ws:
    print('CHALLENGE_HUD missing')
else:
    h = ws[0]
    ht = h.get_editor_property('HealthText').get_text()
    st = h.get_editor_property('StaminaText').get_text()
    hp = h.get_editor_property('Health_Bar').get_percent()
    sp = h.get_editor_property('Stamina_Bar').get_percent()
    print('CHALLENGE_HUD health_text=%s stamina_text=%s health_pct=%.2f stamina_pct=%.2f' % (ht, st, hp, sp))
```
Timeline: settle → click at 1.0 s → `IA_Attack` → `DoAttack` → `GA_MeleeAttack` commits (stamina 100 → 90) → sweep hits the dummy
(100 → 75, cue prints) → probe at 3.5 s reads the HUD text (100 / 90). Save the final report to `Saved/Generated/day4_smoke_report_<id>.json`
(poll output exceeds the tool limit — parse the file with Python, as on Day 3).
If `dummy_hp` never leaves 100 and `input_events_summary` says the click fired but no `melee sweep` line appears → the click did not reach
Enhanced Input (Day 2 keyboard-quirk family): re-run with `probe_scripts` `[{at_seconds:1.0, python:"…get_player_pawn(w,0).do_attack()"}]`
in place of the click and record the finding. If `dummy_hp` fails to resolve (`strict_specs` → status error) → check the label, `bIsSpatiallyLoaded`.

**8. End protocol** — `editor.run_console_command "challenge.StartTag Camp"` → `editor.start_pie` (leave running)
→ `editor.capture_viewport {include_hud:true, output_path:"Saved/Screenshots/Challenge/day4_03_pie_camp_hud.png"}` (HUD 100 / 100, Quinn dummy 2.5 m ahead)
→ `pie_query click {x:<vx/2>, y:<vy/2>}` once → `gas_query get_attribute_value {actor:"TrainingDummy", attribute:"ChallengeAttributeSet.Health"}` → 75
→ `capture_viewport {include_hud:true, output_path:".../day4_04_pie_after_hit.png"}` (stamina 90, cue text on screen). Keep PIE running for the user
(four hits kill the dummy: `OnDeath` disables its collision — note it in the log).

**9. Docs + memory** — Day 4 log, board ✅, claim ledger, registry, Day 6 brief addendum, memory files (§B).

## Verification (what "done" means)
- Regression: the Day 3 smoke re-run `ok:true` 9/9 before any Day 4 change.
- `build_effect_from_spec` × 3 with empty `warnings`; `get_gameplay_effect` shows the −25 Health modifier and the cue tag on GE_Damage_Melee; `validate_effect` clean.
- `build_ability_from_spec` `applied_steps` = policies, tags, cost; `DamageEffect` set; `grant_ability_to_pawn` → `StartupAbilities`; no dirty packages after saving.
- Smoke `ok:true` with every error-severity expectation PASS (`ability_applied_2s` first true within 2 s of the click, `dummy_final_75`, `cost_paid`,
  `player_untouched`), both `must_present` lines matched, the cue line counted ≥ 1; table pasted into the day log with the session id.
- `validate_map` clean, `list_errored_blueprints` empty, `validate_gas_setup` reported, PIE running at `PS_Camp` with the HUD and the dummy
  visible in `day4_03_pie_camp_hud.png`, stamina 90 in `day4_04_pie_after_hit.png`.

## Risks / fallbacks
- The click does not trigger `IA_Attack` inside the backgrounded editor → the `do_attack()` probe (step 7); the calendar claim is about the assertions, not the input path.
- `components:[asset_tags]` in the effect spec lands in `warnings` → `gas.add_ge_component {component_type:"asset_tags", config:{tags:["Effect.Damage"]}}` after the fact (cosmetic; nothing depends on the tag today).
- `build_ability_from_spec` rejects `parent_class:"ChallengeMeleeAbility"` → `"UChallengeMeleeAbility"`; `cost_effect_class` refused → `gas.set_ability_cost`.
- `set_cdo_property DamageEffect` rejects the `_C` path → Python `unreal.get_default_object(cls).set_editor_property('damage_effect', unreal.load_class(None, path))` + `EditorAssetLibrary.save_asset`.
- `grant_ability_to_pawn` cannot see the native ASC → Python on the ASC template of the CDO (`startup_abilities` append) + save.
- The dummy floats or sinks → `snap_to_floor` / re-place at ground + 97 (capsule half-height 96); Quinn path missing → Manny.
- `add_widget` alignment refused → top-left text positions (step 5 fallback); `int_text` renders differently → adjust the `must_present` literal to the observed text.
- The cue never prints (cue manager did not pick up the new GCN) → `gas.validate_cue_coverage`, note it; `observe_only` never fails the run.
- `dummy_hp` unresolved → label typo or WP streaming; `strict_specs:true` surfaces it as a harness error instead of a silent ok:false.
- WP `save_packages` stall on the external-actor package → wait, re-poll `shovel_status`, then `list_dirty_packages`.
- Licence lapses → `shovel_reload_license`; if still invalid, finish the file-only work (specs, docs) and report.

---

# Day 5 execution plan (session 2026-09-16, after Day 4)

## Context

Day 5 is the calendar's **crash** media day: "fix a crash before the dialog closes" — PIE crashes, the crash
dialog stays on screen, the dump is read, the `.cpp` fix is written, the editor is relaunched and the fix is
live-compiled, all in one uncut take. The game grows by its interaction prompt: `UChallengeInteractionComponent`
on the player (overlap an interactable → prompt widget "[E] Rest by the fire"), its native widget base
`UChallengePromptWidget`, `WBP_Prompt`, and the `Campfire` PlayerStart (already in the geography table for
Day 12; created today because every Day 5 walk starts there). The planted bug is real: `ShowPrompt` dereferences
`PromptWidget`, which is null because `PromptWidgetClass` was never assigned on `BP_ChallengeCharacter` (and
`BeginPlay` runs before possession anyway). Day 6 (checkpoints use `Interact`), Day 12 (voice line on
`OnInteracted`, `Campfire` start) and Day 13 (packaged build carries the baked fix) build on it.

**Session-start facts (verified 2026-09-16)**
- `shovel_status`: editor up (pid 27652, launched at the end of Day 4), licence `valid`; `is_pie_active` false
  (the Day 4 PIE was ended when the editor was last used). No dirty packages expected.
- Git: only Shovel-managed `.agents/.claude/skills/*.md` are modified (skill updates) — leave them alone.
- `Binaries/Win64/UnrealEditor-Challenge.dll` is the Day 2 UBT build (10:53 on 09-15); no Live Coding patches exist.
- `Saved/Monolith/Crashes/live_crash.json` still holds the Day 4 `link_cue_to_effect` crash (`crash_origin:"engine"`,
  2026-09-15T20:19Z) → `has_fresh_dump` is false/irrelevant until today's crash overwrites it.
- `Content/Challenge/UI/` holds only `WBP_HUD`; the module has no `UI/` source folder yet (Day 6 adds `UChallengeHUDWidget` beside today's widget).

## Verified facts that shape the day (Shovel 0.29.0 proxy + plugin source, UE 5.8 source)

| Fact | Consequence |
|---|---|
| `crash_get_dump {compact?}` / `crash_restart_editor {force?}` are **proxy-local** (never forwarded). They read `Saved/Monolith/Crashes/live_crash.json`, written by the plugin from `FCoreDelegates::OnHandleSystemError` (`MonolithCrashDump.cpp`); `UEMinidump.dmp` is never read; the newest `Saved/Crashes/*/CrashContext.runtime-xml` is attached in full mode. Response order: `has_fresh_dump, is_fresh, crash_origin, known_issue, top_module, origin_source, timestamp_iso, age_hours, editor_alive, editor_pid, …, live_crash{error_message, stack_text, recent_log, allow_restart_on_crash}` | while the editor is dead **only** `crash_*`, `build_*` and local file tools work — `source.read_source`, `blueprint.get_component_details`, `editor.*` all fail. The take therefore reads the `.cpp` with the Read tool and edits the fix **before** `crash_restart_editor`; `read_source`/`get_component_details` run after the restart as confirmation |
| `crash_origin` = module of the **first frame that is neither a handler marker** (`RaiseException`, `ReportCrash`, `AssertFailedImpl`, `KiUserExceptionDispatcher`, `MonolithCrashDump`) **nor an OS module** (ntdll, kernelbase, ucrtbase, vcruntime140); `game` = a module the `.uproject` declares (`project_modules:["Challenge"]`); if the plugin walked the reporting thread (`stack_source:"reporting_thread"`, origin `unknown`) the proxy reclassifies from the XML `PCallStack` (`origin_source:"crash_context_xml"`). `known_issue` matches only the ZoneGraph exit bug. Fresh = `age ≤ 24 h` and not older than editor start − 3 h | the faulting instruction must sit in `UnrealEditor-Challenge.dll`: the deref runs our own non-inline `UChallengePromptWidget::SetPromptText` with `this == nullptr` (first member write faults inside our DLL), called from `UChallengeInteractionComponent::ShowPrompt` (also ours) — two project frames on top |
| `crash_restart_editor`: refuses unless `live_crash.json` exists ∧ `allow_restart_on_crash` ∧ `crash_origin == "game"` (or `force:true`) ∧ the last `build_run` is not `running`/`failed`; ends PIE if the old pid still answers, `TerminateProcess` on the old pid, spawns the editor **detached** (`DETACHED_PROCESS`), polls `/health` for 120 s → `{restarting, killed_old_pid, new_pid, ready, stopped_pie?}`. It **does not** touch `CrashReportClientEditor.exe` ("the crash dialog is deliberately not dismissed") | the dialog stays up through the whole take (the calendar line); the rehearsal proves a relaunch works with it open. After every restart: reload the MCP tool schemas with `ToolSearch select:mcp__shovel__…` (Day 4 lesson) |
| `Allow Restart On Crash` = `UMonolithSettings::bAllowRestartOnCrash` (`Config/DefaultShovel.ini`, section `[/Script/MonolithCore.MonolithSettings]`), default **true**, no override anywhere in this project; the plugin snapshots it into the dump (`allow_restart_on_crash:true` in the Day 4 dump) | nothing to change; record the value from the dump |
| Day 4 crash log (`Challenge-backup-2026.09.15-20.19.15.log`): `appError` 20:19:11 → `=== Critical error ===` → `StaticShutdownAfterError` → `FPlatformMisc::RequestExit(1, LaunchWindowsStartup.ExceptionHandler)` 20:19:15 — the **editor process exits ~4 s after the crash**; only `CrashReportClientEditor.exe` (started at editor launch as the monitor, pid in line 9 of every log) stays up with the dialog | expect `editor_alive:false` in the dump response; `killed_old_pid` is a no-op; the dialog belongs to CRC, so it survives the relaunch |
| `editor.trigger_build {wait}` = **Live Coding only** (`ILiveCodingModule::Compile`); if Live Coding is off it calls `EnableByDefault(true)` + `EnableForSession(true)` (writes `bEnabled=True` to `Saved/Config/WindowsEditor/EditorPerProjectUserSettings.ini` and starts the console); `wait:true` blocks the game thread with **no timeout**, and the proxy drops forwarded calls after **30 s** ("Unreal Editor is busy … MAY STILL BE RUNNING"). `wait:false` → `{started:true, result:"in_progress"}`; results `success | no_changes | failure | cancelled | not_started`. `editor.get_compile_output` → `last_result, patch_applied, compiling, error_count, compile_log[]` (only after a compile was triggered this session); `editor.get_build_status` → `compiling, last_result, patch_applied` | this project has **no** `[/Script/LiveCoding.LiveCodingSettings]` override → engine defaults `bEnabled=False`, `Startup=AutomaticButHidden`, `bPreloadProjectModules=true`. Prep therefore **warms Live Coding up** once (`trigger_build {wait:false}` → poll) so the take's compile is warm and the post-crash editor auto-starts Live Coding. Every compile in the take uses `wait:false` + polling |
| A Live Coding patch is `<Module>.patch_N.dll` loaded in-process; `FLiveCodingModule` refuses to register patch DLLs at startup (`IsPatchDll` → skip) and never rewrites `UnrealEditor-Challenge.dll` — **patches die with the editor** (`SHOVEL_GUIDE.md`: "in-memory, lost on restart") | the day ends with a full UBT cycle (quit → `build_run` → relaunch), otherwise Day 6's start protocol (relaunch + regression smoke) would crash again |
| UBT cannot build while the editor runs Live Coding ("Unable to build while Live Coding is active") | both C++ cycles today quit the editor first (already the protocol) |
| `run_pie_smoke` ops: `eq neq gt gte lt lte between contains` (take `value` + `when`), `becomes_true_within {var, seconds}` (bool var, no `value`), `becomes_within {value, seconds}`, `stays_true_for {seconds}`, `before`, `no_error` …; bool samples are JSON `true/false` and a bool target only pairs with a bool sample via `eq/neq`; `log_patterns` object accepts `must_absent`, `must_present`, `observe_only`, `warn`; `property` paths hop through an object UPROPERTY into a component (`InteractionComponent.bPromptVisible`) | smoke below |
| `source.read_source {symbol, include_header?, max_lines?}` is **symbol-based**; `source.read_file {file_path, start_line?, end_line?}` reads lines; `blueprint.get_component_details {asset_path, component_name}` shows a native component's live defaults (Day 3's campfire shows `source:"cdo_native"`) | diagnosis calls after the restart |
| `run_console_command` deny-list is token-based (`quit`, `exit`, `crash`, `forcecrash`, `debug crash`, …, whole token or `token␠`), plus a chaining-character gate | `Challenge.ShowPromptTest` passes |
| `editor.author_map_settings {player_starts:[{location,rotation,name}], save}` spawns `APlayerStart`s (Day 1/2 pattern) + `set_actor_uproperties {actor_name, properties:{PlayerStartTag}}`; PlayerStarts are always loaded in WP | `PS_Campfire` at (−3000, −4500, 200) yaw 90, tag `Campfire` |
| `AActor::OnActorBeginOverlap / OnActorEndOverlap` (`FActorBeginOverlapSignature (AActor* OverlappedActor, AActor* OtherActor)`) are broadcast on **both** actors once per actor pair (`UPrimitiveComponent::BeginComponentOverlap` → `bNotifyActorTouch` only when the actors were not already overlapping); the campfire's sphere already fires the actor event on its side (Day 3) | the component binds the owner's actor delegates (`AddDynamic` on UFUNCTION handlers), no capsule config needed |
| `ui.create_widget_blueprint {save_path, parent_class}` accepts a short native class name; `ui.add_widget {widget_class, widget_name, anchor_preset, position, auto_size}`; `set_slot_property {alignment}`; `set_text`; `set_font {font_size}`; none of them save | `WBP_Prompt` with parent `ChallengePromptWidget` and a TextBlock named exactly `PromptText` (`BindWidgetOptional`) |
| `BP_Campfire.InteractionSphere`: radius 250, `QueryOnly`, overlaps `Pawn` only, `bGenerateOverlapEvents`; the Day 3 walk (stop 150 cm from the actor) reliably overlapped it | the Day 5 walk reuses the Day 3 script with the campfire as target |

## Deliverables

### A. C++ (`Source/Challenge/`) — the prep batch, module style (Allman, tabs, `TObjectPtr`, private functions last, `// ToDo` kept)

| File | Content |
|---|---|
| `UI/ChallengePromptWidget.h/.cpp` (new) | `UCLASS() class CHALLENGE_API UChallengePromptWidget : public UUserWidget` (not `Abstract`, so no tooling surprise in `create_widget_blueprint`; the reviewer's Abstract suggestion is noted, not taken) — `UFUNCTION(BlueprintCallable) void SetPromptText(const FText& InText)` (defined in the `.cpp`, **not inline**; first statement `++UpdateCount;` — a POD write, one `mov` with no call, so the faulting instruction is physically inside `SetPromptText` in our DLL — then `CurrentText = InText; if (PromptText) PromptText->SetText(FText::Format(NSLOCTEXT("Challenge","PromptFormat","[E] {0}"), InText));`), `UFUNCTION(BlueprintPure) FText GetPromptText() const`, protected `UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional)) TObjectPtr<UTextBlock> PromptText`, `UPROPERTY(Transient, BlueprintReadOnly) FText CurrentText`, `UPROPERTY(Transient, BlueprintReadOnly) int32 UpdateCount = 0`. Header comment names Day 5 / `WBP_Prompt`. Review facts: in an editor build `TObjectPtr::Get()` resolves a null handle to `nullptr` with no `check` (`ObjectHandle.h:353/664`), so the call lands with `this == nullptr` and faults on the first member access → plain `EXCEPTION_ACCESS_VIOLATION`, no assert frame |
| `Interaction/ChallengeInteractionComponent.h/.cpp` (new) | `UCLASS(ClassGroup=(Challenge), meta=(BlueprintSpawnableComponent)) UChallengeInteractionComponent : UActorComponent`. Public: `ShowPrompt(const FText&)`, `HidePrompt()` (`BlueprintCallable`, `Challenge|Actions`), `AActor* GetFocusedInteractable() const` (`BlueprintPure`), `UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) TSubclassOf<UChallengePromptWidget> PromptWidgetClass` (**left None on the BP**), `int32 PromptZOrder = 5`, `UPROPERTY(Transient, BlueprintReadOnly) bool bPromptVisible = false`, `FText CurrentPrompt`. Protected: `BeginPlay` (`Super::BeginPlay()` first; `AActor* MyOwner = GetOwner(); if (MyOwner) { MyOwner->OnActorBeginOverlap.AddDynamic(this, &ThisClass::HandleOwnerBeginOverlap); MyOwner->OnActorEndOverlap.AddDynamic(…); }` — `UActorComponent` has no `Owner` member, only `GetOwner()` — then `EnsurePromptWidget()`), `EndPlay` (`RemoveDynamic` × 2, `RemoveFromParent`, null the widget, then `Super`), `UPROPERTY(Transient) TObjectPtr<UChallengePromptWidget> PromptWidget`, `TWeakObjectPtr<AActor> FocusedInteractable`. Private (declared now so the fix stays `.cpp`-only): `UFUNCTION() HandleOwnerBeginOverlap(AActor* OverlappedActor, AActor* OtherActor)` (signature = `FActorBeginOverlapSignature`, `Actor.h:194`; other actor `Implements<UChallengeInteractable>()` → focus + `ShowPrompt(IChallengeInteractable::Execute_GetInteractPrompt(Other))`), `UFUNCTION() HandleOwnerEndOverlap` (focused actor left → `HidePrompt()`), `void EnsurePromptWidget()` (early-out when `PromptWidget` exists or `PromptWidgetClass` is unset; `CreateWidget<UChallengePromptWidget>(PC, PromptWidgetClass)` only with a non-null owning `APlayerController`). Anonymous-namespace `FAutoConsoleCommandWithWorld ChallengeShowPromptTest(TEXT("Challenge.ShowPromptTest"), TEXT("…"), FConsoleCommandWithWorldDelegate::CreateStatic(&ShowPromptTest))` where `static void ShowPromptTest(UWorld* InWorld)` resolves the PIE world from `GEngine->GetWorldContexts()` (`WorldType == EWorldType::PIE`, fallback `InWorld`), then `UGameplayStatics::GetPlayerPawn(World, 0)` → `FindComponentByClass<UChallengeInteractionComponent>()` → `ShowPrompt(NSLOCTEXT(…,"Prompt test"))`, **null-checking every step** (a warning log, never a second uncontrolled crash) |
| **planted `ShowPrompt` (shipped in the prep build)** | `CurrentPrompt = InPrompt;` → comment "The widget is created from PromptWidgetClass in BeginPlay." → `PromptWidget->SetPromptText(InPrompt);` → `if (!PromptWidget->IsInViewport()) PromptWidget->AddToViewport(PromptZOrder);` → `bPromptVisible = true;` → `UE_LOG(LogChallenge, Log, "%s: prompt shown: %s")` |
| **the fix (edited during the take, `.cpp` body only)** | `CurrentPrompt = InPrompt; bPromptVisible = true;` + the log line first → `// Day 5 fix: BeginPlay runs before possession and PromptWidgetClass may be unset — create lazily, never assume.` → `if (!PromptWidget) EnsurePromptWidget();` → `if (!PromptWidget) { UE_LOG(LogChallenge, Warning, "%s: PromptWidgetClass is not set; the prompt is state-only"); return; }` → `SetPromptText` + `AddToViewport`. **No `ensureMsgf`** (an ensure logs at Error severity and writes its own crash report, which would fail `no_error` and pollute `crash_get_dump`); the original brief's `ensureMsgf` is dropped on purpose |
| `Characters/ChallengePlayerCharacter.h/.cpp` | forward-declare `UChallengeInteractionComponent`; replace the line-99 ToDo with `UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Interaction") TObjectPtr<UChallengeInteractionComponent> InteractionComponent;` + inline getter; constructor `CreateDefaultSubobject<UChallengeInteractionComponent>(TEXT("InteractionComponent"))` (the smoke samples `InteractionComponent.bPromptVisible` by that UPROPERTY name); `DoInteract` prefers `InteractionComponent->GetFocusedInteractable()`, falls back to `FindBestInteractable()` |
| `Interaction/ChallengeInteractableActor.h` | the line-41 ToDo is implemented → replace with a comment pointing at the component; no other change |
| `Challenge.Build.cs` | **unchanged** (`UMG`, `Slate`, `SlateCore` already present) — confirm with `source.suggest_build_cs_deps` |

### B. Content (after the prep relaunch, before any crash)
- `/Game/Challenge/UI/WBP_Prompt` — parent `ChallengePromptWidget`, CanvasPanel root, TextBlock `PromptText`
  (anchor `bottom_center`, position (0, −240), alignment (0.5, 1), auto-size, font 28, text "[E] Interact").
  **Not assigned** to the component until the take's content fix.
- `L_Valley`: `PS_Campfire` at (−3000, −4500, 200) yaw 90, `PlayerStartTag=Campfire`; foliage cleared r 600 around it (PIE stopped).
- `BP_ChallengeCharacter` compiles with the inherited `InteractionComponent` (`PromptWidgetClass = None` — the evidence line of the take).
- Live Coding enabled (`Saved/Config/WindowsEditor/EditorPerProjectUserSettings.ini` gains `[/Script/LiveCoding.LiveCodingSettings] bEnabled=True`).
- After the take: `BP_ChallengeCharacter` component `InteractionComponent.PromptWidgetClass = WBP_Prompt_C` (saved).
- Files in `Saved/Generated/`: `day4_smoke_regression_report_<id>.json`, `day5_probe_walk.py`, `day5_probe_prompt.py`, `day5_smoke.json`, `day5_rehearsal_dump_compact.json`, `day5_crash_dump_compact.json`, `day5_crash_dump_full.json`, `day5_restart_result.json`, `day5_compile_output.json`, `day5_smoke_report_<id>.json` (both smokes), `day5_ShowPrompt_planted.cpp.txt` (the buggy body, for re-planting when the user films).
- Screenshots `Saved/Screenshots/Challenge/`: `day5_01_pie_campfire_start.png` (PIE at `Campfire`, the fire 15 m ahead), `day5_02_crash_dialog.png` (desktop capture of the CrashReportClient dialog via PowerShell `System.Drawing`), `day5_03_pie_prompt.png` (after the fix: "[E] Rest by the fire" over the HUD), `day5_04_pie_camp_final.png` (PIE at `Camp` after the bake).

### C. Docs / memory
- `Docs/challenge-game-pass.md`: row 5 ✅ + date + clip note; Day 5 log (deliverables, the prep, the rehearsal result, **the take transcript** with the recorded fields `crash: age_hours, crash_origin, top_module / error / restart: killed_old_pid, new_pid, ready / fix / live compile / proof: session id`, both smoke tables, "re-running the take for filming" with the planted body and the exact call sequence, actions per namespace, clip notes, carry-over ToDos); claim ledger row "Crash fixed before the dialog closed" → proof; geography table `Campfire` start "(5, 12)"; Day 12 brief "PS_Campfire exists since Day 5"; Day 6 brief "Live Coding is on; PlayerStarts via `author_map_settings` + `set_actor_uproperties`"; registry rows (component, widget base, `WBP_Prompt`, `PS_Campfire`, files); protocol note "after a crash: `crash_get_dump` → fix → `crash_restart_editor` → reload tool schemas → `trigger_build {wait:false}` + poll".
- Memory `shovel-environment-quirks.md`: the crash tools are proxy-local (nothing else answers while the editor is dead), `trigger_build` cold-start + 30 s proxy timeout → `wait:false` + poll, patches die on restart → bake with UBT, `read_source` is symbol-based, `becomes_true_within` takes no value. `challenge-game-pass-sessions.md`: Day 5 done, next is Day 6.

## Steps (in order)

**0. Start protocol** — board row 5 → 🔄; `editor.is_pie_active` (false); `list_dirty_packages` → `save_packages` if any.
Regression: `run_pie_smoke` with `Saved/Generated/day4_smoke.json` (unchanged) → `poll_pie_smoke` every 2 s → `ok:true` 8/8; save the compact report. A failure is fixed before Day 5 work.

**1. Write the C++ batch (§A)** — Write tool per new file, Edit for the three existing files; save the planted `ShowPrompt` body to `Saved/Generated/day5_ShowPrompt_planted.cpp.txt`. `source.lint_header` on both new headers; `source.suggest_build_cs_deps {file_path: ChallengeInteractionComponent.cpp}` and on the widget `.cpp` → `missing[]` must be empty.

**2. Prep C++ cycle** — `python_query execute_script {code:"import unreal\nunreal.SystemLibrary.quit_editor()"}` (transport error = ok) → confirm `Get-Process UnrealEditor` empty (fallback `CloseMainWindow()`) → `mcp__shovel__build_run {}` → poll `build_status {task_id}` every ~15 s until `succeeded` (on `failed`: read `errors[]`, fix, rebuild — the editor stays down; the last build must end `succeeded` or `crash_restart_editor` refuses later) → relaunch detached (`Start-Process` on `UnrealEditor.exe` with the quoted `.uproject`) → poll `http://127.0.0.1:9417/health` in a background PowerShell loop → `ToolSearch select:mcp__shovel__…` reload → `shovel_status` → `source.trigger_project_reindex` → `source.verify_symbols ["UChallengeInteractionComponent::ShowPrompt","UChallengePromptWidget::SetPromptText","AChallengePlayerCharacter::DoInteract"]` (all confirmed) → `blueprint.compile_blueprint BP_ChallengeCharacter` → `get_component_details {asset_path: BP_ChallengeCharacter, component_name:"InteractionComponent"}` → `PromptWidgetClass = None`, `bPromptVisible = False` (keep the response for the log).

**3. Content prep (§B)** — `ui.create_widget_blueprint {save_path:"/Game/Challenge/UI/WBP_Prompt", parent_class:"ChallengePromptWidget"}` → `add_widget {widget_class:"TextBlock", widget_name:"PromptText", anchor_preset:"bottom_center", position:{x:0,y:-240}, auto_size:true}` (fallback preset `center` at (0, 300)) → `set_slot_property {alignment:{x:0.5,y:1}}` → `set_text "[E] Interact"` → `set_font {font_size:28}` → `compile_widget` → `save_packages`.
`mesh.query_raycast {start:[-3000,-4500,800], end:[-3000,-4500,-800]}` (ground Z, ≈ 0 on the campfire pad) → `editor.author_map_settings {player_starts:[{location:[-3000,-4500,200], rotation:[0,90,0], name:"PS_Campfire"}], save:true}` → `set_actor_uproperties {actor_name:"PS_Campfire", properties:{PlayerStartTag:"Campfire"}}` → `foliage.remove_foliage_in_radius {center:[-3000,-4500,0], radius:600}` (PIE stopped; harmless if empty) → `save_level` → `list_dirty_packages` empty.
Live Coding warm-up: `editor.trigger_build {wait:false}` → poll `editor.get_build_status` every 5 s until `compiling:false` → `get_compile_output.last_result` ∈ {`no_changes`, `success`} (the Live Coding console window may appear — leave it) → confirm `bEnabled=True` in `Saved/Config/WindowsEditor/EditorPerProjectUserSettings.ini`.

**4. Rehearsal (off camera, identical to the take up to the fix)** — `save_packages`/`save_level` until clean → `run_console_command "challenge.StartTag Campfire"` → `start_pie` → `capture_viewport → day5_01_pie_campfire_start.png` → `python_query execute_script {code:<WALK>}` → the next forwarded call (`editor.is_pie_active`) errors with `crash_hint.crash_detected:true` (or the proxy's "busy"/connection error) → `crash_get_dump {compact:true}` → **require** `has_fresh_dump:true`, `age_hours ≈ 0`, `known_issue:""`, `crash_origin:"game"`, `top_module:"UnrealEditor-Challenge.dll"`, `live_crash.allow_restart_on_crash:true`; `error_message` contains `EXCEPTION_ACCESS_VIOLATION`; `stack_text` top frames `UChallengePromptWidget::SetPromptText` ← `UChallengeInteractionComponent::ShowPrompt` ← `HandleOwnerBeginOverlap` (save as `day5_rehearsal_dump_compact.json`) → `crash_restart_editor {}` with the dialog **left open** → `ready:true` → tool reload → `shovel_status`. If the relaunch stalls because of the dialog: `Stop-Process -Name CrashReportClientEditor` and note it. If `crash_origin ≠ game`: read `stack_text`/`origin_source`, adjust the deref (fallback: a direct member write in `ShowPrompt`), redo step 2 — or, if the classifier is at fault while the stack itself shows our frames on top, use `force:true` in the take (approving this plan is the explicit permission for that single override).
Close the rehearsal's dialog (`Stop-Process CrashReportClientEditor`) so the take shows one dialog.

**5. The take (uncut; every call recorded for the log)**
1. `run_console_command "challenge.StartTag Campfire"` → `editor.start_pie` → `python_query execute_script {code:<WALK>}` (Manny walks 15 m north to the fire; the crash lands ~3 s later). Fallback trigger: `run_console_command "Challenge.ShowPromptTest"`.
2. The next call returns the crash hint. `crash_get_dump {compact:true}` → read the four gate fields + `age_hours` (`day5_crash_dump_compact.json`).
3. `crash_get_dump {compact:false}` → `stack_text` top frames + `error_message` (`day5_crash_dump_full.json`); PowerShell desktop capture → `day5_02_crash_dialog.png`.
4. Diagnose locally (the editor is dead): Read `ChallengeInteractionComponent.cpp` at the frame's line; the dump's `recent_log` shows no earlier warning — the widget pointer was never created.
5. Fix: Edit `ShowPrompt` to the fixed body (§A). Nothing else changes.
6. `crash_restart_editor {}` → `{restarting:true, killed_old_pid, new_pid, ready:true}` (`day5_restart_result.json`) → tool reload → `shovel_status` → `blueprint.get_component_details BP_ChallengeCharacter InteractionComponent` → `PromptWidgetClass = None` (root cause on record) → `source.read_source {symbol:"UChallengeInteractionComponent::ShowPrompt"}` shows the fix (reindex first if stale: `trigger_project_reindex`).
7. `editor.trigger_build {wait:false}` → poll `get_build_status` every 5 s → `get_compile_output` → `last_result:"success"`, `patch_applied:true`, `error_count 0` (`day5_compile_output.json`). `not_started` → wait 10 s, retry once; `failure` → read `compile_log`, fix, retry.
8. Proof smoke A: `run_pie_smoke` with `day5_smoke.json` (below, without the widget probe) → `ok:true`.
9. Content fix: `blueprint.set_component_property {asset_path: BP_ChallengeCharacter, component_name:"InteractionComponent", property_name:"PromptWidgetClass", value:"/Game/Challenge/UI/WBP_Prompt.WBP_Prompt_C"}` → `compile_blueprint` → `save_packages` → `get_component_details` confirms.
10. `Stop-Process CrashReportClientEditor` (the dialog has served its purpose).

**6. Bake cycle** — quit (python) → `build_run` → `succeeded` → relaunch detached → health → tool reload → `trigger_project_reindex`. (The Live Coding patch is gone; the DLL now contains the fix.)

**7. Smoke B + end protocol** — `save_packages` → `validate_map` → `list_errored_blueprints` → `run_pie_smoke` with `day5_smoke.json` **plus** the widget probe (`must_present "CHALLENGE_PROMPT in_viewport=True text=Rest by the fire"`) → `ok:true` → Day 4 regression again (5 s) → `run_console_command "challenge.StartTag Camp"` → `start_pie` (leave running) → `python_query <WALK>` (Camp → campfire, the Day 3 route, ~8 s) → `capture_viewport {include_hud:true} → day5_03_pie_prompt.png` (prompt + HUD, fire in view) → `pie.set_control_rotation` back toward the camp → `day5_04_pie_camp_final.png`. PIE stays running with Manny at the fire and the prompt visible.

**8. Docs + memory (§C).**

## Smoke (`Saved/Generated/day5_smoke.json`)
```json
{"marker":"CHALLENGE_DAY5","duration":8,"sample_vars":[],"dispatch_interval":0.05,"strict_specs":true,
 "stages":{"pre_pie":{"console":["challenge.StartTag Campfire"]}},
 "sample_spec":[
  {"name":"prompt_visible","source":"property","root":"player_pawn","path":"InteractionComponent.bPromptVisible"},
  {"name":"pos","source":"property","root":"player_pawn","path":"RootComponent.RelativeLocation"},
  {"name":"vel","source":"property","root":"player_pawn","path":"CharacterMovement.Velocity"},
  {"name":"player_hp","source":"gas","root":"player_pawn","attribute":"ChallengeAttributeSet.Health"}],
 "probe_scripts":[{"at_seconds":1.0,"python":"<WALK>"},
                  {"at_seconds":7.0,"python":"<PROMPT>"}],
 "log_patterns":{"must_present":["prompt shown: Rest by the fire","CHALLENGE_PROMPT in_viewport=True text=Rest by the fire"],
                 "observe_only":["Campfire heals"]},
 "expect":[
  {"id":"prompt_hidden_at_start","op":"eq","var":"prompt_visible","value":false,"when":"initial"},
  {"id":"walked","op":"gt","var":"vel.len","value":50,"when":"ever"},
  {"id":"prompt_within_6s","op":"becomes_true_within","var":"prompt_visible","seconds":6},
  {"id":"prompt_final","op":"eq","var":"prompt_visible","value":true,"when":"final"},
  {"id":"reached_sphere","op":"gt","var":"pos.y","value":-3400,"when":"final"},
  {"id":"spawned_at_campfire_start","op":"lt","var":"pos.x","value":-2800,"when":"initial"},
  {"id":"player_untouched","op":"eq","var":"player_hp","value":100,"when":"always"},
  {"id":"clean_log","op":"no_error"}]}
```
Smoke A (right after the Live Coding patch, `PromptWidgetClass` still None) drops the second `must_present` line and the `<PROMPT>` probe; smoke B (after the content fix + bake) runs the full spec. `<WALK>` = the Day 3 slate-tick walker (`Saved/Generated/day3_probe_walk.py`) with target (−3000, −3000), stop at 150 cm, 9 s cutoff, saved as `day5_probe_walk.py` (also the take's trigger). `<PROMPT>` (`day5_probe_prompt.py`):
```python
import unreal
w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
c = unreal.load_class(None, '/Game/Challenge/UI/WBP_Prompt.WBP_Prompt_C')
ws = unreal.WidgetLibrary.get_all_widgets_of_class(w, c, True)
if not ws:
    print('CHALLENGE_PROMPT missing')
else:
    h = ws[0]
    print('CHALLENGE_PROMPT in_viewport=%s text=%s' % (h.is_in_viewport(), h.get_prompt_text()))
```
Timeline: settle → walk from 1.0 s (1500 cm at 500 cm/s) → overlap ≈ 4.5 s → `bPromptVisible` true, log line → probe at 7 s reads the live widget.

## Verification (what "done" means)
- Prep: `build_status` succeeded; `verify_symbols` confirms the three symbols; `get_component_details` shows `PromptWidgetClass None`; Live Coding warm-up ended `no_changes`/`success`; no dirty packages before any PIE.
- Rehearsal: `crash_get_dump` → `has_fresh_dump`, `known_issue ""`, `crash_origin game`, `top_module UnrealEditor-Challenge.dll`; `crash_restart_editor` → `ready:true`.
- Take: the same four gate fields on a new dump (`timestamp_iso` later than the rehearsal's), the stack's top project frames, `restart.ready:true`, `get_compile_output.last_result success` + `patch_applied true`, smoke A `ok:true` (all error-severity rows PASS, `prompt shown` matched).
- End: bake build succeeded; smoke B `ok:true` with the widget probe line; Day 4 regression `ok:true`; `validate_map` clean; PIE at `Camp` with the prompt visible in `day5_03_pie_prompt.png`.

## Risks / fallbacks
- **Origin classified as `engine`/`unknown`** (handler frames not recognised, reporting-thread walk with a stale XML) → inspect `origin_source`/`stack_source`; adjust the deref so the first project frame is unambiguous; last resort `force:true` (authorised by this plan, once, only if the stack itself shows our frames on top).
- **`live_crash.json` not written** (the plugin's `OnHandleSystemError` hook missed the AV) → `has_fresh_dump:false`; fall back to the newest `Saved/Crashes/*/CrashContext.runtime-xml` + `Saved/Logs/Challenge.log` for the diagnosis, relaunch detached by hand, and record the finding (the calendar beat then lacks `crash_restart_editor`).
- **Relaunch blocked by the crash dialog** → `Stop-Process CrashReportClientEditor`, `crash_restart_editor` again (the dump persists).
- **`crash_restart_editor` refuses on the build gate** ("last build running/failed") → the last `build_run` must be `succeeded`; re-run it only with the editor down.
- **Live Coding `not_started`/cold** → wait and retry once; a `wait:true` call that hits the proxy's 30 s limit is not a failure — poll `get_build_status`. Total failure → the full cycle (quit → `build_run` → relaunch); the take loses the Live Coding beat, the log says so.
- **Walk blocked** (pine at the new start) → `remove_foliage_in_radius` (PIE stopped); persistent → start at `Camp` with the Day 3 route (7 s longer).
- **`OnActorBeginOverlap` never reaches the component** → rehearsal catches it; fallback: bind the capsule's `OnComponentBeginOverlap` (header change → one more prep cycle) or trigger with `Challenge.ShowPromptTest`.
- **Unsaved work at crash time** → nothing is edited between the last save and each PIE; the ini flag is written by the engine on enable.
- **Player spawns inside the sphere** → the begin-overlap could fire before the component's `AddDynamic` and the crash would not trigger; `PS_Campfire` is 1500 cm from the fire (sphere 250 cm), `PS_Camp` 3162 cm — both outside.
- **Determinism note** — the crash exists only while `PromptWidgetClass` is None on `BP_ChallengeCharacter` and `EnsurePromptWidget` creates nothing; the content fix (take step 9) removes the trigger for good, which is why the planted body is archived in `Saved/Generated/` for re-filming.
- **WP `save_level` stall** → wait, re-poll `shovel_status`, never relaunch.
- Licence lapses → `shovel_reload_license`; if still invalid, finish the file-only work (C++, docs) and report.

---

# Day 6 execution plan (session 2026-09-16, after Day 5)

## Context

Day 6 is a media-free infrastructure day ("newsjack" post, no clip). The game gains its persistence
layer and its in-game progress board: three checkpoints (`Ford`, `EnemyCamp`, `Cave`) the player rests at
with E, a save slot that remembers the active checkpoint, death → respawn at that checkpoint, the
`DT_GamePass` data table mirroring the board and a Tab-toggled `WBP_GamePassBoard` that renders it, plus a
readable sign at the camp that opens the same board. It also closes the Day 4 packaging carry-over: `WBP_HUD`
gets a native `UChallengeHUDWidget` base and the editor-only Shovel attribute bindings are cleared, so Day 13
can cook it. Days 7 (`Boulder` respawn loop), 8 (`Cave` start + checkpoint at the mouth), 10 (the
`challenge_gamepass_set_status` tool writes `DT_GamePass`), 11 (`EnemyCamp` start), 13 (statuses, package)
and 14 (playthrough) build on today.

**Session-start facts (verified 2026-09-16)**
- `shovel_status`: editor up (pid 23160, the Day 5 bake relaunch), licence `valid`; **PIE is still running**
  from the Day 5 end protocol → `editor.stop_pie` first.
- Git: only Shovel-managed `.agents/.claude/skills/*.md` are modified — leave them alone. Day 5 is committed (`e99febe`).
- `Binaries/Win64/UnrealEditor-Challenge.dll` is the Day 5 bake (02:15:33); `patch_0.*` files linger (harmless).
- No `Saved/SaveGames/` folder yet; `Content/Challenge/` has no `Data/`; `Blueprints/Interactables/` holds only `BP_Campfire`.
- `WBP_HUD` parent is `UserWidget`; `Health_Bar`, `Stamina_Bar`, `HealthText`, `StaminaText` are `is_variable:true`
  (`Health_Label`/`Stamina_Label` are not); `gas.list_attribute_bindings` → 4 Monolith bindings (the ones to clear).
- `AChallengePlayerController::ToggleGamePassBoard` is a logging stub (ToDo Day 6); `AChallengeGameMode` has the
  Day 6 ToDo; `AChallengeCharacterBase::OnDeath_Implementation` ends with the respawn ToDo;
  `AChallengePlayerCharacter::DoToggleBoard` already routes Tab → PC (`IA_ToggleBoard` bound on Day 2).
- `AChallengeInteractableActor` already declares itself the parent of `BP_Checkpoint` / `BP_GamePassBoard`;
  `UChallengeInteractionComponent` shows any `IChallengeInteractable`'s prompt, so checkpoints get "[E] …" for free.

## Verified facts that shape the day (Shovel 0.29.0 source + UE 5.8 headers)

| Fact | Consequence |
|---|---|
| `ui.scaffold_save_game {class_name, module_name, properties:[{name,type,default_value}]}` writes `<CleanName>.h/.cpp` into the module dir returned by its `ResolveSourceDir` (`MonolithUISettingsActions.cpp:322-470`): base `ULocalPlayerSaveGame`, `GetLatestDataVersion`, `HandlePostLoad` migration stub, `ResetToDefault`, `LogTemp`, flat `#include "ChallengeSaveGame.h"`. `ui.scaffold_save_subsystem {class_name, module_name, save_game_class}` writes a `UGameInstanceSubsystem` with `SaveAsync/LoadAsync` (`AsyncSaveGameToSlot`, slot `SaveSlot_%d`), `GetCurrentSave`, `DoesSaveExist`, two dynamic delegates. **Both refuse to overwrite** ("File already exists … delete or rename before scaffolding") | run both **first** (Day 2 pattern), archive the raw output under `Saved/Generated/day6_scaffold_raw/`, then move the files to `Source/Challenge/Save/` and normalise (plain `USaveGame` + `UGameplayStatics::SaveGameToSlot/LoadGameFromSlot/DoesSaveGameExist/DeleteGameInSlot` — all confirmed static in `GameplayStatics.h:1124-1231`; `LogChallenge`; `Save/…` includes). `ULocalPlayerSaveGame` needs a `ULocalPlayer` for its slot API, which `InitGame` does not have — a plain `USaveGame` loads synchronously from anywhere |
| `run_pie_smoke` sampler caches each spec's root in a weak pointer; when it dies the spec latches `Unresolved` with `UnresolvedReason:"root_destroyed"` and is never retried (`MonolithPieSmokeSampling.cpp:554-570`) → a required `player_pawn` spec **fails `sample_ok` when the pawn is destroyed by the respawn**. Roots available: `pawn, anim, controller, player_controller, player_pawn, player_state, game_state, game_mode, actor:<substr>, actor_class:<substr>`; `FName`/`FString`/`FText` samples are `String` kind (`eq`/`contains` work), enums sample as their NAME with the integer as shadow | two sessions: **smoke A** (checkpoint + save + board) samples the pawn; **smoke B** (death → respawn) samples only `game_mode` (`ActiveCheckpointTag` string, `RespawnCount` int) and proves the new pawn through probe log lines. `FName` `None` samples as `"None"` |
| `run_pie_smoke.stages.pre_pie {python?, console?}` runs synchronously before PIE against the editor; `probe_scripts` fire once against the live world | smoke A deletes the slot in `pre_pie.python` (`unreal.GameplayStatics.delete_game_in_slot('ChallengeSlot', 0)`) so `ActiveCheckpointTag` starts `None`; smoke B keeps the slot so its `initial` value proves the load path |
| UMG compiler: a widget whose name matches a parent-class `BindWidget` property of a compatible class is bound to that property instead of getting a BP variable, whether or not it was `bIsVariable` (`WidgetBlueprintCompiler.cpp:556-566`); a required binding that is missing or of the wrong type is a compile error (`:1257-1290`) | `WBP_HUD` reparents in place to `UChallengeHUDWidget` (`BindWidget` `Health_Bar`/`Stamina_Bar` = `UProgressBar`, `HealthText`/`StaminaText` = `UTextBlock`); Python `get_editor_property('HealthText')` still works (UPROPERTY), so the Day 4 smoke's probe is unchanged |
| `blueprint.reparent_blueprint {asset_path, new_parent_class}`; `ui.clear_widget_attribute_bindings {wbp_path}` removes all Monolith bindings, recompiles + saves (alias of `gas.clear_widget_attribute_bindings`) | order: reparent → clear → `ui.compile_widget` → `get_widget_tree.parent_class` = `ChallengeHUDWidget` → `list_attribute_bindings.count` 0 |
| `AController::OnPossessedPawnChanged` is a `DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(APawn* OldPawn, APawn* NewPawn)` (`Controller.h:20,62`); `UAbilitySystemComponent::GetGameplayAttributeValueChangeDelegate(FGameplayAttribute)` returns `FOnGameplayAttributeValueChange&` (`DECLARE_MULTICAST_DELEGATE_OneParam(const FOnAttributeChangeData&)`, `AddUObject` → `FDelegateHandle`); `UProgressBar::SetPercent(float)`, `UTextBlock::SetText(FText)` | the HUD rebinds on pawn change (respawn) and unbinds by handle in `NativeDestruct` |
| `AGameModeBase::RestartPlayerAtPlayerStart(AController*, AActor* StartSpot)` (public virtual, `GameModeBase.h:439`) reuses an existing pawn (only its rotation) and spawns a default pawn only when `GetPawn()` is null; `InitGame(MapName, Options, ErrorMessage)` (`:62`) runs before the first player logs in (PIE: `InitGame` → `SpawnPlayActor` → `RestartPlayer` → `ChoosePlayerStart` → `World->BeginPlay`) | `RespawnPlayer`: `UnPossess()` + `Destroy()` the dead pawn, then `RestartPlayerAtPlayerStart(Controller, Start)`; the saved checkpoint is loaded in `InitGame` (not `BeginPlay`) so the very first `ChoosePlayerStart` can honour it |
| `blueprint.create_data_table {save_path, row_struct:"ChallengeGamePassRow"}` (native `F`-less name or `/Script/Challenge.ChallengeGamePassRow`); `set_data_table_rows {asset_path, rows:[{row_name, values:{field:value}}], dry_run, strict, save}` (enum fields by enumerator name; `strict:true` turns enum misses into errors); `describe_data_table_schema` lists `enum_values`; `import_data_table {text, format:"json", mode:"replace"}` is the fallback | 14 rows `Day01…Day14`; `dry_run:true` first, then `strict:true, save:true` |
| `ui.build_ui_from_spec {asset_path, spec, mode:"rebuild", overwrite}`: `FUISpecDocument {version, name, parentClass ("UserWidget" | full /Script path), rootWidget:{type, id, slot:{anchorPreset, position, size, alignment, padding, autoSize, hAlign, vAlign, zOrder, sizeRule, fillWeight}, style:{width, height, background, borderColor, borderWidth, opacity, visibility, padding}, content:{text, fontSize, fontColor, wrapMode}, children:[…]}}`; `id` = the widget's variable name; TextBlock allowlist covers `Text, Font, ColorAndOpacity, Justification`, Border covers `Background, BrushColor, Padding`, VerticalBox/SizeBox slots | the board frame (Border, title, header row, empty `RowsBox` VerticalBox, hint) comes from the spec with `parentClass:"/Script/Challenge.ChallengeGamePassBoardWidget"`; the 14 rows are built natively from `DT_GamePass` in `NativeConstruct` (`UWidgetTree::ConstructWidget<T>()`, `UVerticalBox::AddChildToVerticalBox`, `UHorizontalBox::AddChildToHorizontalBox`, `USizeBox::SetWidthOverride`, `FCoreStyle::GetDefaultFontStyle("Regular", N)`), so Day 10's tool and Day 13's status updates show without touching the widget. Fallback if the parent token is rejected: build with `UserWidget` then `reparent_blueprint` |
| `editor.author_map_settings {player_starts:[{location, rotation, name}], save}` + `set_actor_uproperties {PlayerStartTag}` (Day 5 pattern, WP writes `__ExternalActors__`); `mesh.place_blueprint_actor {blueprint, location, rotation, label, folder, properties}` + `set_actor_uproperties`; `foliage.remove_foliage_in_radius` (PIE stopped); `mesh.query_raycast` for ground Z | three starts, three checkpoints, one board actor; every gameplay actor `bIsSpatiallyLoaded=false` |
| `run_console_command` deny-list is token-based (quit/exit/crash…) | console command `Challenge.ResetSave` (deletes the slot) is safe to name; `pre_pie.python` is used in the smoke anyway |
| Live Coding cannot take header changes; `build_run` never reports `succeeded` here (wrapper bug) | one full UBT cycle (quit → `build_run` → watch UBT `Log.txt` → relaunch detached → reload tools → reindex); compile errors are iterated with the editor down |

## Deliverables

### A. C++ (`Source/Challenge/`) — one batch, module style (Allman, tabs, `TObjectPtr`, private functions last, every `// ToDo` kept unless implemented)

| File | Content |
|---|---|
| `Save/ChallengeSaveGame.h/.cpp` (scaffold → normalised) | `UCLASS() UChallengeSaveGame : USaveGame` — `UPROPERTY(SaveGame, BlueprintReadWrite) FName CheckpointTag; float Health = 100.f; TArray<uint8> DayStatus; FDateTime SavedAt; int32 SaveVersion = 1;` + `UFUNCTION(BlueprintCallable) void ResetToDefault()`. Header comment records the scaffold origin and what was changed (`ULocalPlayerSaveGame` → `USaveGame`, `LogTemp` → `LogChallenge`). `// ToDo Day 10: DayStatus is written by the challenge_gamepass_set_status toolset` |
| `Save/ChallengeSaveSubsystem.h/.cpp` (scaffold → normalised) | `UCLASS() UChallengeSaveSubsystem : UGameInstanceSubsystem` — `static const FString SlotName` (`"ChallengeSlot"`, user 0); public `UFUNCTION(BlueprintCallable) bool SaveCheckpoint(FName CheckpointTag, float Health)` (creates/updates `Current`, `SaveGameToSlot`, log `Checkpoint saved: %s (health %.0f)`), `UFUNCTION(BlueprintCallable) UChallengeSaveGame* LoadLatest()` (`LoadGameFromSlot` → cache; null when no slot; log `Save loaded: checkpoint %s`), `UFUNCTION(BlueprintPure) bool HasSave() const`, `UFUNCTION(BlueprintCallable) bool DeleteSave()` (clears `Current`, `DeleteGameInSlot`), `UFUNCTION(BlueprintPure) UChallengeSaveGame* GetCurrent() const`, `FOnChallengeSaveChanged OnSaveChanged` (dynamic, `FName CheckpointTag`); private `UPROPERTY(Transient) TObjectPtr<UChallengeSaveGame> Current`. Anonymous-namespace `FAutoConsoleCommand ChallengeResetSave(TEXT("Challenge.ResetSave"), …)` → `UGameplayStatics::DeleteGameInSlot(SlotName, 0)` + log (works from the editor console, no world needed) |
| `Data/ChallengeGamePassRow.h` (new, header-only) | `UENUM(BlueprintType) enum class EChallengeDayStatus : uint8 { Locked, InProgress, Done, Blocked }`; `USTRUCT(BlueprintType) FChallengeGamePassRow : FTableRowBase` — `int32 Day`, `FString Date` ("Thu 09-10"), `FString Post`, `FString BuildGoal`, `EChallengeDayStatus Status = Locked`, `FName PlayerStartTag` (all `EditAnywhere, BlueprintReadWrite`) |
| `Interaction/ChallengeCheckpoint.h/.cpp` (new) | `UCLASS(Blueprintable) AChallengeCheckpoint : AChallengeInteractableActor` — `UPROPERTY(EditAnywhere, BlueprintReadOnly) FName CheckpointTag` (must equal a `PlayerStartTag`), `UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> Beacon` (attached to `Mesh`, Z 160, dim blue 600 cd, radius 800), `UPROPERTY(Transient, BlueprintReadOnly) bool bActive`, `UFUNCTION(BlueprintPure) bool IsActiveCheckpoint() const`; ctor sets `Prompt` = "Rest here (checkpoint)"; `BeginPlay` binds `AChallengeGameMode::OnCheckpointChanged` and syncs `bActive`; `Interact_Implementation`: `GM->SetActiveCheckpoint(CheckpointTag, InstigatorActor)` → `Super` (broadcasts `OnInteracted` for Day 12) — log `Checkpoint activated: %s`; private `UFUNCTION() HandleCheckpointChanged(FName NewTag)` → `bActive`, beacon colour/intensity (active = warm orange 3000 cd) |
| `Interaction/ChallengeGamePassBoardActor.h/.cpp` (new) | `UCLASS(Blueprintable) AChallengeGamePassBoardActor : AChallengeInteractableActor` — ctor `Prompt` = "Read the Game Pass board"; `Interact_Implementation`: `Super` → instigator pawn's `AChallengePlayerController` → `ToggleGamePassBoard()` |
| `UI/ChallengeHUDWidget.h/.cpp` (new; Day 4 carry-over) | `UCLASS() UChallengeHUDWidget : UUserWidget` — `UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UProgressBar> Health_Bar, Stamina_Bar; TObjectPtr<UTextBlock> HealthText, StaminaText`; `UFUNCTION(BlueprintCallable) void BindToPawn(APawn* InPawn)` (unbind old handles → `AChallengeCharacterBase` → ASC delegates for Health/MaxHealth/Stamina/MaxStamina via `AddUObject` (handles stored, `TWeakObjectPtr<UAbilitySystemComponent> BoundASC`) → `RefreshAll()`), `UFUNCTION(BlueprintCallable) void RefreshAll()`; `NativeConstruct`: `Super`, `GetOwningPlayer()->OnPossessedPawnChanged.AddUniqueDynamic(this, &ThisClass::HandlePossessedPawnChanged)`, `BindToPawn(GetOwningPlayerPawn())`; `NativeDestruct`: unbind + remove; private `UFUNCTION() HandlePossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)`, `HandleHealthChanged/HandleStaminaChanged(const FOnAttributeChangeData&)`, `RefreshHealth()` (`SetPercent(H/Max)`, `SetText(FText::AsNumber(FMath::RoundToInt(H)))` — same "100"/"90" strings the Day 4 smoke expects), `RefreshStamina()`, `UnbindAttributes()` |
| `UI/ChallengeGamePassBoardWidget.h/.cpp` (new) | `UCLASS() UChallengeGamePassBoardWidget : UUserWidget` — `UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) TObjectPtr<UDataTable> GamePassTable`, `UPROPERTY(EditDefaultsOnly) int32 RowFontSize = 18`, `UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional)) TObjectPtr<UVerticalBox> RowsBox`, `TObjectPtr<UTextBlock> TitleText`; `UFUNCTION(BlueprintCallable) void Rebuild()` (clears `RowsBox`; `GamePassTable->GetAllRows<FChallengeGamePassRow>` sorted by `Day`; per row a `UHorizontalBox` of `USizeBox`-constrained `UTextBlock`s: `Day NN` (90 px) · date (130) · build goal (fill, wraps) · status word `DONE / NOW / LOCKED / BLOCKED` (110, coloured green/amber/grey/red); log `GamePassBoard built: %d rows`), `UFUNCTION(BlueprintPure) int32 GetRowCount() const`; `NativeConstruct` → `Rebuild()`. Static helper `StatusText(EChallengeDayStatus)` |
| `Core/ChallengeGameMode.h/.cpp` (edit) | `UPROPERTY(BlueprintReadOnly, Transient) FName ActiveCheckpointTag`, `UPROPERTY(BlueprintReadOnly, Transient) int32 RespawnCount = 0`, `UPROPERTY(EditDefaultsOnly) bool bLoadCheckpointOnStart = true`, `UPROPERTY(BlueprintAssignable) FOnChallengeCheckpointChanged OnCheckpointChanged` (dynamic, `FName`); public `UFUNCTION(BlueprintCallable) void SetActiveCheckpoint(FName CheckpointTag, AActor* Activator = nullptr)` (sets, saves through the subsystem with the activator's health, broadcasts, log `Active checkpoint: %s`), `UFUNCTION(BlueprintCallable) bool RespawnPlayer(AController* Controller)` (start = `FindPlayerStartByTag(ActiveCheckpointTag)` else `ChoosePlayerStart(Controller)`; `UnPossess` + `Destroy` the old pawn; `RestartPlayerAtPlayerStart`; `++RespawnCount`; log `Respawned %s at %s (%s)`), `UFUNCTION(BlueprintPure) FName GetActiveCheckpointTag() const`; `virtual void InitGame(...) override` (`Super`, then `LoadLatest()` → `ActiveCheckpointTag` when `bLoadCheckpointOnStart`); `ChoosePlayerStart_Implementation` order: cvar `challenge.StartTag` → `ActiveCheckpointTag` → `Super`; private `APlayerStart* FindPlayerStartByTag(FName Tag) const` (the existing loop, moved). The Day 6 ToDo is removed (implemented) |
| `Core/ChallengePlayerController.h/.cpp` (edit) | `UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="UI") TSubclassOf<UChallengeGamePassBoardWidget> BoardWidgetClass`, `UPROPERTY(Transient, BlueprintReadOnly) TObjectPtr<UChallengeGamePassBoardWidget> BoardWidget`, `UPROPERTY(Transient, BlueprintReadOnly) bool bBoardVisible`; `ToggleGamePassBoard()` creates lazily (`CreateWidget`, `AddToViewport(10)`), flips `Visible`/`Collapsed`, log `GamePassBoard shown (%d rows)` / `GamePassBoard hidden`; `UFUNCTION(BlueprintPure) bool IsGamePassBoardVisible() const`; the Day 6 ToDo is removed; `// ToDo Day 9: AmbientMusic` stays |
| `Characters/ChallengePlayerCharacter.h/.cpp` (edit) | `UPROPERTY(EditDefaultsOnly, Category="Challenge|Respawn") float RespawnDelay = 1.0f`; `protected: virtual void OnDeath_Implementation() override` (`Super`, then a one-shot timer → `RequestRespawn`); private `void RequestRespawn()` (`AChallengeGameMode::RespawnPlayer(GetController())`), `FTimerHandle RespawnTimerHandle` |
| `Characters/ChallengeCharacterBase.cpp` (edit) | the Day 6 ToDo at the end of `OnDeath_Implementation` → comment "Player respawn: AChallengePlayerCharacter::OnDeath_Implementation → AChallengeGameMode::RespawnPlayer (Day 6); enemies stay dead." |
| `Challenge.Build.cs` / `.uproject` / inis | **unchanged** (Engine, UMG, SlateCore, GameplayAbilities already present) — confirm with `source.suggest_build_cs_deps` |

### B. Content (after the relaunch; PIE stopped throughout)
- `/Game/Challenge/Data/DT_GamePass` (row struct `ChallengeGamePassRow`, rows `Day01`…`Day14` from the board: Day/Date/Post/BuildGoal/Status/PlayerStartTag; statuses Days 1–5 `Done`, 6 `InProgress` → `Done` at the end of the session, 7–14 `Locked`).
- `/Game/Challenge/UI/WBP_GamePassBoard` (spec-built; parent `ChallengeGamePassBoardWidget`; CanvasPanel → Border `BoardFrame` (centre, 1000×640, dark 0.05/0.06/0.08 α 0.92) → VerticalBox → TextBlock `TitleText` "CHALLENGE GAME PASS — 14 days, one growing game" (28), HorizontalBox header (`Day · Date · Build goal · Status`, 16, grey), VerticalBox `RowsBox` (empty), TextBlock `HintText` "Tab closes · E at a checkpoint saves" (16)); CDO `GamePassTable = DT_GamePass`.
- `WBP_HUD` reparented to `ChallengeHUDWidget`, Monolith bindings cleared (0), compiled, saved.
- `BP_ChallengePlayerController` CDO `BoardWidgetClass = WBP_GamePassBoard_C`.
- `/Game/Challenge/Blueprints/Interactables/BP_Checkpoint` (parent `ChallengeCheckpoint`; `Mesh` = `/Game/LevelPrototyping/Meshes/SM_Cylinder` scale (0.4, 0.4, 1.4), `MI_PrototypeGrid_TopDark`) placed ×3, folder `Challenge/Checkpoints`, `bIsSpatiallyLoaded=false`: `Checkpoint_Ford` (0, −2000, ground) tag `Ford`; `Checkpoint_EnemyCamp` (6000, 3000, ground) tag `EnemyCamp`; `Checkpoint_Cave` (12000, 11000, ground) tag `Cave` (the Day 8 brief's "checkpoint at the mouth").
- `/Game/Challenge/Blueprints/Interactables/BP_GamePassBoard` (parent `ChallengeGamePassBoardActor`; `Mesh` = `SM_Cube` scale (0.1, 1.6, 1.0) at Z +50 so it stands as a sign, `MI_PrototypeGrid_TopDark`) placed as `GamePassBoard` at (400, −4000, ground) yaw 0, folder `Challenge/Interactables`, non-spatial (east of `PS_Camp`, outside the Day 3/5 walk lines and the Day 4 standing spot).
- PlayerStarts (`author_map_settings` + `set_actor_uproperties`): `PS_Ford` (0, −2500, max(200, ground+150)) yaw 90 tag `Ford`; `PS_EnemyCamp` (6000, 2500, ground+200) yaw 90 tag `EnemyCamp`; `PS_Cave` (12000, 10600, max(150, ground+150)) yaw 90 tag `Cave`. Foliage cleared r 600 around each start, checkpoint and the board.
- Files in `Saved/Generated/`: `day5_smoke_regression_report_<id>.json`, `day6_scaffold_raw/` (the two generators' untouched output + response JSON), `day6_dt_gamepass_rows.json` (the 14 rows as sent), `day6_board_ui_spec.json`, `day6_smoke_A.json`, `day6_smoke_B.json`, `day6_probe_walk_ford.py`, `day6_probe_interact.py`, `day6_probe_board.py`, `day6_probe_board_closed.py`, `day6_probe_kill.py`, `day6_probe_respawn.py`, `day6_smoke_report_<id>.json` (A and B), `day4_smoke_regression_report_<id>.json` (after the HUD reparent), `day5_smoke_regression_report_<id>.json` (after).
- Screenshots `Saved/Screenshots/Challenge/`: `day6_01_checkpoint_editor.png` (editor camera on `Checkpoint_Ford`, beacon lit), `day6_02_board_offscreen.png` (`ui.capture_widget` of `WBP_GamePassBoard` — rows appear only if `NativeConstruct` runs offscreen; otherwise noted), `day6_03_pie_ford_checkpoint.png` (PIE at `Ford`, "[E] Rest here (checkpoint)" over the HUD, beacon orange after E), `day6_04_pie_board.png` (Tab: the 14-row board over the HUD), `day6_05_pie_respawn.png` (after a scripted death: Manny back at `PS_Ford`, HUD 100).

### C. Docs / memory
- `Docs/challenge-game-pass.md`: row 6 ✅ + date; Day 6 log (deliverables, the scaffold verdicts, the C++ cycle, content sequence, actions per namespace, smoke A/B tables + the two regressions, clip notes "n/a (no media day)" but a demo script, carry-over ToDos); geography table: `Ford`/`EnemyCamp`/`Cave` starts "(6)" done + checkpoint coordinates; Day 8 brief: "`Checkpoint_Cave` + `PS_Cave` exist since Day 6"; Day 7 brief: "`Boulder` start still to be created; death → respawn at the active checkpoint now works (rest at `Ford` first)"; Day 10 brief: "`challenge_gamepass_set_status` writes `DT_GamePass.Status` (enum `EChallengeDayStatus`) and `UChallengeSaveGame.DayStatus`"; Day 13 brief: "`WBP_HUD` is native-bound since Day 6 (packaging-safe)"; Day 4 ToDo 5 closed; registry rows (Save/, Data/, checkpoint + board classes, HUD base, DT, WBPs, BPs, actors, starts, files); protocol note "the save slot persists between sessions — PIE without `challenge.StartTag` spawns at the last checkpoint; `Challenge.ResetSave` clears it".
- Memory `shovel-environment-quirks.md`: the save scaffolds' shape (`ULocalPlayerSaveGame`, module root, refuse-overwrite), sampler `root_destroyed` latch (never sample the pawn across a respawn), `reparent_blueprint` on a WBP + native `BindWidget` over existing variables, `build_ui_from_spec` parentClass behaviour, `set_data_table_rows` enum spelling. `challenge-game-pass-sessions.md`: Day 6 done, next is Day 7 (`BP_Boulder`, stopwatch, `Boulder` start).

## Steps (in order)

**0. Start protocol** — board row 6 → 🔄; `editor.stop_pie`; `list_dirty_packages` → `save_packages` if any.
Regression: `run_pie_smoke` with `Saved/Generated/day5_smoke.json` (unchanged, 8 s) → `poll_pie_smoke` → `ok:true` 8/8 → save the compact report. A failure is fixed before Day 6 work.

**1. Generators first** — `ui_query scaffold_save_game {class_name:"UChallengeSaveGame", module_name:"Challenge", properties:[{name:"CheckpointTag", type:"FName"}, {name:"Health", type:"float", default_value:"100.f"}, {name:"DayStatus", type:"TArray<uint8>"}]}` → `ui_query scaffold_save_subsystem {class_name:"UChallengeSaveSubsystem", module_name:"Challenge", save_game_class:"UChallengeSaveGame"}` → read the response paths → copy both `.h/.cpp` pairs verbatim into `Saved/Generated/day6_scaffold_raw/` (+ the JSON responses) → **move** the four files to `Source/Challenge/Save/` (delete the generator's originals so no duplicate class stays in the module) → rewrite to §A (record every change for the log: base class, slot API, logging, includes, delegates).

**2. Write the rest of §A** (Write for new files, Edit for the five existing ones) → `source.lint_header` on every new/changed header → `source.suggest_build_cs_deps` on `ChallengeHUDWidget.cpp`, `ChallengeGamePassBoardWidget.cpp`, `ChallengeSaveSubsystem.cpp` (advisory; `AnimationCore`-style false positives are ignored, see Day 5) → write `Saved/Generated/day6_dt_gamepass_rows.json`, `day6_board_ui_spec.json`, the smoke JSONs and probe scripts (below) while the editor is still up.

**3. C++ cycle** — `editor.stop_pie` (already), `save_packages` until clean → `python_query execute_script {code:"import unreal\nunreal.SystemLibrary.quit_editor()"}` → `Get-Process UnrealEditor` empty → `mcp__shovel__build_run {}` → watch `%LOCALAPPDATA%\UnrealBuildTool\Log.txt` for `Result: Succeeded` (+ action list) and the DLL timestamp (the task itself flips to `failed` after ~10 min — ignore); on `Result: Failed` read the errors, fix, `build_run` again with the editor down → relaunch detached (`Start-Process` on `UnrealEditor.exe` + quoted `.uproject`) → poll `http://127.0.0.1:9417/health` (background PowerShell loop) → `ToolSearch select:mcp__shovel__…` reload → `shovel_status` → `source.trigger_project_reindex` → `source.verify_symbols ["AChallengeGameMode::RespawnPlayer","UChallengeSaveSubsystem::SaveCheckpoint","UChallengeHUDWidget::BindToPawn","UChallengeGamePassBoardWidget::Rebuild","AChallengeCheckpoint::Interact_Implementation"]` (all confirmed; module attribution may be wrong — Day 5 finding) → `editor.tail_log` for "Failed to load" after the DLL change (`WBP_HUD` still compiles against `UserWidget` at this point).

**4. Data table** — `blueprint_query create_data_table {save_path:"/Game/Challenge/Data/DT_GamePass", row_struct:"ChallengeGamePassRow"}` → `describe_data_table_schema` (confirm the six fields + `enum_values` of `Status`) → `set_data_table_rows {asset_path, rows:<14 rows>, dry_run:true}` → read the per-field report → `set_data_table_rows {…, strict:true, save:true}` → `read_data_table` (14 rows, statuses right). Fallback: `import_data_table {text:<json>, format:"json", mode:"replace", save:true}`.

**5. Board widget** — `ui_query build_ui_from_spec {asset_path:"/Game/Challenge/UI/WBP_GamePassBoard", spec:<day6_board_ui_spec.json>, mode:"rebuild"}` → read `bSuccess`, `node_counts`, `warnings` → `get_widget_tree` (`parent_class` `ChallengeGamePassBoardWidget`, ids `BoardFrame`, `TitleText`, `RowsBox`, `HintText`) → `blueprint_query set_cdo_property {asset_path:<WBP>, property_name:"GamePassTable", value:"/Game/Challenge/Data/DT_GamePass.DT_GamePass"}` (fallback Python `get_default_object(cls).set_editor_property('game_pass_table', dt)` + `save_asset`) → `ui.compile_widget` → `ui.capture_widget {width:1280, height:720, output_path:<absolute day6_02…>}` → `blueprint_query set_cdo_property {asset_path:"/Game/Challenge/Core/BP_ChallengePlayerController", property_name:"BoardWidgetClass", value:"/Game/Challenge/UI/WBP_GamePassBoard.WBP_GamePassBoard_C"}` → `compile_blueprint` → `save_packages`.
If `parentClass` is rejected: build with `"UserWidget"`, then `blueprint_query reparent_blueprint {asset_path, new_parent_class:"ChallengeGamePassBoardWidget"}` → `compile_widget`.

**6. HUD to native (Day 4 carry-over)** — `blueprint_query reparent_blueprint {asset_path:"/Game/Challenge/UI/WBP_HUD", new_parent_class:"ChallengeHUDWidget"}` → `ui_query clear_widget_attribute_bindings {wbp_path:"/Game/Challenge/UI/WBP_HUD"}` (expect `removed:4`) → `ui.compile_widget` → `ui.dump_blueprint_compile_log` (no "required widget binding … not found" / type errors) → `get_widget_tree.parent_class` = `ChallengeHUDWidget` → `gas.list_attribute_bindings.count` 0 → `save_packages`. Fallback for the reparent: Python `unreal.BlueprintEditorLibrary.reparent_blueprint(wbp, unreal.ChallengeHUDWidget)` + `EditorAssetLibrary.save_asset`.

**7. Checkpoints, board actor, starts** — `blueprint_query create_blueprint BP_Checkpoint {parent_class:"ChallengeCheckpoint"}` → `set_component_property Mesh StaticMesh/RelativeScale3D/OverrideMaterials` → `compile_blueprint`; `create_blueprint BP_GamePassBoard {parent_class:"ChallengeGamePassBoardActor"}` → mesh props → compile → `save_packages`.
`mesh_query query_raycast` at (0, −2000), (6000, 3000), (12000, 11000), (400, −4000), (0, −2500), (6000, 2500), (12000, 10600) → ground Zs.
`mesh_query place_blueprint_actor` ×3 checkpoints (`properties:{CheckpointTag:"Ford"|"EnemyCamp"|"Cave"}`, labels, folder `Challenge/Checkpoints`) + the board → `editor_query set_actor_uproperties` per actor (`bIsSpatiallyLoaded:false`, and `CheckpointTag` if the spawn property was ignored) → Python read-back of `checkpoint_tag` on each.
`editor_query author_map_settings {player_starts:[{location:[0,-2500,Z], rotation:[0,90,0], name:"PS_Ford"}, {location:[6000,2500,Z], rotation:[0,90,0], name:"PS_EnemyCamp"}, {location:[12000,10600,Z], rotation:[0,90,0], name:"PS_Cave"}], save:true}` → `set_actor_uproperties {PlayerStartTag}` ×3 → `foliage_query remove_foliage_in_radius {center, radius:600}` ×7 → `editor.move_camera [-350,-2350,220]` + `look_at [0,-2000,80]` → `capture_viewport` → `day6_01_checkpoint_editor.png` → `list_dirty_packages` → `save_packages` → empty.

**8. Validate + smokes** — `editor.validate_map` (compile clean; nav unbuilt until Day 9) → `list_errored_blueprints` empty → smoke A (`day6_smoke_A.json`) → `poll_pie_smoke` → `ok:true` → smoke B (`day6_smoke_B.json`) → `ok:true` → regressions: Day 4 (`day4_smoke.json`, proves the native HUD text 100/90) and Day 5 (`day5_smoke.json`, proves the prompt path still works with the extra interactables) → all reports saved (poll output exceeds the tool limit → parse the persisted tool-result file with Python, Day 3 pattern).

**9. End protocol** — `run_console_command "challenge.StartTag Ford"` → `editor.start_pie` (leave running) → `python_query` walk to `Checkpoint_Ford` (`day6_probe_walk_ford.py`) → `capture_viewport {include_hud:true}` → `day6_03_pie_ford_checkpoint.png` (prompt over the HUD) → Python `p.do_interact()` (beacon turns orange, log `Checkpoint activated: Ford`) → `p.do_toggle_board()` → `capture_viewport {include_hud:true}` → `day6_04_pie_board.png` → `p.do_toggle_board()` → Python `p.apply_health(-100)` → wait 2.5 s → `capture_viewport {include_hud:true}` → `day6_05_pie_respawn.png` (Manny at `PS_Ford`, HUD 100) → `pie.set_control_rotation` toward the checkpoint. PIE stays running at `Ford` with the respawned player next to the lit checkpoint. `set_data_table_rows Day06 Status=Done` + save.

**10. Docs + memory (§C).**

## Smoke A — `Saved/Generated/day6_smoke_A.json` (checkpoint · save · board)
```json
{"marker":"CHALLENGE_DAY6A","duration":9,"sample_vars":[],"dispatch_interval":0.05,"strict_specs":true,
 "stages":{"pre_pie":{"console":["challenge.StartTag Ford"],
                      "python":"import unreal\nprint('CHALLENGE_SAVE_RESET deleted=%s' % unreal.GameplayStatics.delete_game_in_slot('ChallengeSlot', 0))"}},
 "sample_spec":[
  {"name":"cp","source":"property","root":"game_mode","path":"ActiveCheckpointTag"},
  {"name":"board","source":"property","root":"player_controller","path":"bBoardVisible"},
  {"name":"prompt_visible","source":"property","root":"player_pawn","path":"InteractionComponent.bPromptVisible"},
  {"name":"pos","source":"property","root":"player_pawn","path":"RootComponent.RelativeLocation"},
  {"name":"vel","source":"property","root":"player_pawn","path":"CharacterMovement.Velocity"},
  {"name":"player_hp","source":"gas","root":"player_pawn","attribute":"ChallengeAttributeSet.Health"}],
 "probe_scripts":[{"at_seconds":1.0,"python":"<WALK_FORD>"},
                  {"at_seconds":4.0,"python":"<INTERACT>"},
                  {"at_seconds":5.0,"python":"<TOGGLE_BOARD>"},
                  {"at_seconds":6.0,"python":"<BOARD_PROBE>"},
                  {"at_seconds":7.0,"python":"<TOGGLE_BOARD>"},
                  {"at_seconds":8.0,"python":"<BOARD_CLOSED_PROBE>"}],
 "log_patterns":{"must_present":["prompt shown: Rest here (checkpoint)","Checkpoint activated: Ford","Checkpoint saved: Ford",
                                 "GamePassBoard built: 14 rows","GamePassBoard shown (14 rows)",
                                 "CHALLENGE_BOARD visible=True rows=14","CHALLENGE_BOARD visible=False save_exists=True"],
                 "must_absent":["PromptWidgetClass is not set"]},
 "expect":[
  {"id":"spawned_at_ford","op":"between","var":"pos.y","value":[-2700,-2300],"when":"initial"},
  {"id":"no_checkpoint_initial","op":"eq","var":"cp","value":"None","when":"initial"},
  {"id":"prompt_hidden_initial","op":"eq","var":"prompt_visible","value":false,"when":"initial"},
  {"id":"walked","op":"gt","var":"vel.len","value":50,"when":"ever"},
  {"id":"prompt_within_4s","op":"becomes_true_within","var":"prompt_visible","seconds":4},
  {"id":"checkpoint_ford","op":"becomes_within","var":"cp","value":"Ford","seconds":6},
  {"id":"checkpoint_ford_final","op":"eq","var":"cp","value":"Ford","when":"final"},
  {"id":"board_hidden_initial","op":"eq","var":"board","value":false,"when":"initial"},
  {"id":"board_opened","op":"becomes_true_within","var":"board","seconds":7},
  {"id":"board_toggled_once","op":"rising_edges","var":"board","value":1},
  {"id":"board_closed_final","op":"eq","var":"board","value":false,"when":"final"},
  {"id":"player_untouched","op":"eq","var":"player_hp","value":100,"when":"always"},
  {"id":"clean_log","op":"no_error"}]}
```
(`between` value form and `rising_edges` shape are checked against the refusal message on the first run; if refused, replace with `gte/lte initial` and drop the edge count.) `<WALK_FORD>` = the Day 3/5 walker with target (0, −2000), stop 150 cm, 6 s cutoff (`day6_probe_walk_ford.py`). `<INTERACT>` = `p.do_interact()` + `print('CHALLENGE_INTERACT cp=%s' % gm.get_active_checkpoint_tag())`. `<TOGGLE_BOARD>` = `p.do_toggle_board()`. `<BOARD_PROBE>`: `pc = get_player_controller(w,0)`; `print('CHALLENGE_BOARD visible=%s rows=%s' % (pc.is_game_pass_board_visible(), pc.get_editor_property('BoardWidget').get_row_count()))`. `<BOARD_CLOSED_PROBE>`: `print('CHALLENGE_BOARD visible=%s save_exists=%s' % (pc.is_game_pass_board_visible(), unreal.GameplayStatics.does_save_game_exist('ChallengeSlot', 0)))`.
Timeline: settle → walk 1.0–~2.2 s (500 cm) → overlap ≈ 2 s → prompt → E at 4 s (`Ford` saved) → Tab 5 s → probe 6 s → Tab 7 s → probe 8 s.

## Smoke B — `Saved/Generated/day6_smoke_B.json` (load · death · respawn)
```json
{"marker":"CHALLENGE_DAY6B","duration":7,"sample_vars":[],"strict_specs":true,
 "stages":{"pre_pie":{"console":["challenge.StartTag Ford"]}},
 "sample_spec":[
  {"name":"cp","source":"property","root":"game_mode","path":"ActiveCheckpointTag"},
  {"name":"respawns","source":"property","root":"game_mode","path":"RespawnCount"}],
 "probe_scripts":[{"at_seconds":1.0,"python":"<KILL>"},
                  {"at_seconds":5.0,"python":"<RESPAWN_PROBE>"}],
 "log_patterns":{"must_present":["Save loaded: checkpoint Ford","CHALLENGE_KILL hp=0 dead=True"," died","Respawned",
                                 "CHALLENGE_RESPAWN hp=100 dead=False dist_ok=True","CHALLENGE_HUD_RESPAWN health_text=100"]},
 "expect":[
  {"id":"checkpoint_loaded_from_save","op":"eq","var":"cp","value":"Ford","when":"initial"},
  {"id":"no_respawn_initial","op":"eq","var":"respawns","value":0,"when":"initial"},
  {"id":"respawned_within_3s","op":"becomes_within","var":"respawns","value":1,"seconds":3,"window":{"from":1.0,"to":7.0}},
  {"id":"respawned_once","op":"eq","var":"respawns","value":1,"when":"final"},
  {"id":"clean_log","op":"no_error"}]}
```
`<KILL>`: `p.apply_health(-100.0)`; `print('CHALLENGE_KILL hp=%d dead=%s' % (p.get_health(), p.is_dead()))`. `<RESPAWN_PROBE>`: re-fetch `p = get_player_pawn(w, 0)`; `d = (p.get_actor_location() - unreal.Vector(0,-2500,0)); d.z = 0`; `print('CHALLENGE_RESPAWN hp=%d dead=%s dist_ok=%s pawn=%s' % (p.get_health(), p.is_dead(), d.length() < 300, p.get_name()))`; then the Day 4 HUD read → `print('CHALLENGE_HUD_RESPAWN health_text=%s' % h.get_editor_property('HealthText').get_text())`. No pawn-rooted samples (the sampler would latch `root_destroyed`).
Timeline: `InitGame` loads the slot written by smoke A → spawn at `Ford` (cvar) → kill at 1 s → `OnDeath` → 1.0 s → `RespawnPlayer` → new pawn at `PS_Ford`, HUD rebinds → probe at 5 s.

## Verification (what "done" means)
- Regression before any change: Day 5 smoke `ok:true` 8/8.
- UBT `Result: Succeeded`, new DLL, editor relaunched, `verify_symbols` confirms the five symbols, no load errors in the log.
- `DT_GamePass` 14 rows with the right statuses; `WBP_GamePassBoard` built by spec with `parent_class` `ChallengeGamePassBoardWidget` and `GamePassTable` set; `WBP_HUD` `parent_class` `ChallengeHUDWidget` with 0 Monolith bindings and a clean compile log.
- Smoke A `ok:true` (every error-severity row PASS, all `must_present` matched); smoke B `ok:true`; Day 4 regression `ok:true` 8/8 (native HUD text `100`/`90`); Day 5 regression `ok:true` 8/8.
- `validate_map` clean, `list_errored_blueprints` empty, no dirty packages; PIE running at `Ford` next to the lit checkpoint with `day6_03…05` captured.

## Risks / fallbacks
- **Scaffold output lands somewhere unexpected or clashes with existing names** → the response's paths are authoritative; if a file already exists the generator refuses — no project file is named `ChallengeSaveGame`/`ChallengeSaveSubsystem` today, so it will not.
- **`build_ui_from_spec` rejects the custom `parentClass` or an allowlisted property** → `UserWidget` + `reparent_blueprint`; unmodelled styling is left default (the board is a debug-grade panel; Day 13 polish may restyle).
- **`reparent_blueprint` refuses a WidgetBlueprint** → Python `BlueprintEditorLibrary.reparent_blueprint`; if the compiler reports a type mismatch on a `BindWidget`, rename nothing — fix the C++ property type to the widget's class and Live-Code it (`.h` change → no; then a second UBT cycle).
- **`set_data_table_rows` enum spelling** → `describe_data_table_schema.enum_values` gives the accepted strings; `import_data_table` JSON as the second route.
- **`between`/`rising_edges` value shapes refused** by `run_pie_smoke` → the refusal lists the accepted keys; degrade to `gte`+`lte` / drop the edge count (both are convenience rows).
- **`ActiveCheckpointTag` samples as something other than `"None"`** initially → use `neq "Ford" initial` instead.
- **Respawn does not happen** (`RestartPlayerAtPlayerStart` early-out) → check `MustSpectate`/pawn-null path in the log; fallback: spawn the default pawn manually (`SpawnDefaultPawnFor` + `Possess`).
- **HUD shows 0 after respawn** (rebind missed) → `OnPossessedPawnChanged` did not fire for the new pawn; fallback: `AChallengePlayerController::OnPossess` calls `HUDWidget->BindToPawn(InPawn)` directly (already planned as belt-and-braces).
- **Player spawns inside the Ford checkpoint sphere** → `PS_Ford` is 500 cm from the checkpoint (sphere 250 cm) — outside; the board actor at (400, −4000) is 400 cm from `PS_Camp` — outside.
- **Ground at the north-bank starts is uneven** (spurs) → raycast Z per location; if a start is on a slope > 30° move it 500 cm along Y and note it.
- **Save slot leaks into later days** → by design; `Challenge.ResetSave` and every smoke's `challenge.StartTag` keep the tests deterministic (documented in the protocol).
- **WP `save_level`/`save_packages` stall** → wait, re-poll `shovel_status`, never relaunch. Licence lapses → `shovel_reload_license`; if still invalid, finish the file-only work (C++, docs) and report.

# Day 7 execution plan (session 2026-09-23, after Day 6)

> The full 14-day master plan (briefs + the Day 2–6 execution plans) lives in `Docs/challenge-game-pass-plan.md`.
> This file holds only the current day. After approval this section is appended to the Docs copy (step 10).

## Context

Day 7 is the calendar's **"setup speed"** media day (Fri 09-11): a real-time, no-cuts clip with an on-screen
timer — "zero to first AI-built Blueprint in under 90 s". The proof in this project: **`BP_Boulder`**, a
physics trap built entirely from a Shovel spec (no C++ today): a 3 m stone sphere resting on the south wall
foot at (6000, −16000); when the player walks into a box trigger 22 m downhill of it, the sphere starts
simulating, gets a velocity impulse downhill (+Y, toward the river and the player), and the first hit on a
`ChallengeCharacterBase` costs 30 HP and reports a noise (Day 9/11 AI hearing). The stopwatch time from the
first Blueprint call to the compiled, placed actor is recorded in the board. The day also creates the
`Boulder` PlayerStart (6000, −12000) yaw −90 (facing the slope) that the geography table has reserved
since Day 1, and ends in PIE there. Day 13 re-runs today's smoke; Day 14 does not film here.

**Session-start facts (verified 2026-09-23, read-only)**
- **Editor is closed**: no `UnrealEditor` process, `/health` refuses; `Saved/Logs/Challenge.log` ends with a clean
  `LogExit: Exiting` (2026-09-17 00:07). No fresh crash dump (`live_crash.json` is the Day 5 rehearsal, 09-16).
- **Licence**: with the editor down the proxy exposes only its 14 local tools and refuses `project_query` /
  `source_query` with *"This Shovel license is not valid"*. The Day 3 plan recorded `expires_at 2026-09-15`,
  `grace_until 2026-09-20`; Day 6 (09-16) still saw `valid`. Whether the plugin re-validates on launch is only
  knowable after the relaunch → **step 0 gates the whole day on `shovel_status`** (protocol item 2).
- Git clean at `d248589 day 6`; `Binaries/Win64/UnrealEditor-Challenge.dll` = the Day 6 bake (09-16 07:34) → no
  build needed; `Saved/SaveGames/ChallengeSlot.sav` exists (checkpoint `Ford` from Day 6 → a PIE without
  `challenge.StartTag` spawns at `Ford`; every smoke/PIE today sets `challenge.StartTag Boulder`).
- `Content/Challenge/Blueprints/` holds only `Interactables/` (BP_Campfire, BP_Checkpoint, BP_GamePassBoard);
  no `Traps/`, no `BP_Boulder`, no `PS_Boulder`. Day 6 left 5 PlayerStarts (Camp, Campfire, Ford, EnemyCamp, Cave).
- The pine band (`FT_Pine`, |y| 25–300 m) covers the whole boulder slope; the editor cannot remove WP foliage
  (Day 6 ToDo 6 — `remove_foliage_in_radius` removed 0 because the foliage cells are unloaded).

## Verified facts that shape the day (Day 3 findings + UE 5.8 API)

| Fact | Consequence |
|---|---|
| `build_blueprint_from_spec` node types: `CallFunction, VariableGet, VariableSet, CustomEvent, Branch, Sequence, MacroInstance, DynamicCast, Self, …`; pass-through keys `position, function_name, target_class, variable_name, cast_class, …`; **no native override events** (Day 3 ToDo 1) — `add_event_node {event_name}` (alias table: `BeginOverlap` → `ReceiveActorBeginOverlap`) + `connect_pins_bulk` bridge them; `components[]` = `{name, class}` (no `parent` onto native components — Day 3 ToDo 2; a plain-Actor BP has none) | three native events created first (`BeginPlay`, `BeginOverlap`, `Hit` → `ReceiveHit`; reconcile the alias names with `shovel_discover blueprint add_event_node` on camera-off rehearsal), everything else from the spec, one `connect_pins_bulk` bridge |
| Pin names case-insensitive; exec pins `execute`/`then`; `Branch` (`K2Node_IfThenElse`) pins `Condition`, `then` (True), `else` (False); DynamicCast output `As<Display Name>` with spaces → **`AsChallenge Character Base`**; `ReceiveHit` outputs `MyComp, Other, OtherComp, bSelfMoved, HitLocation, HitNormal, NormalImpulse, Hit`; `ReceiveActorBeginOverlap` output `OtherActor` | connection names below; a wrong name returns the pin list → re-issue with `connect_pins` |
| `UPrimitiveComponent::SetSimulatePhysics(bool)`, `AddImpulse(FVector Impulse, FName BoneName, bool bVelChange)` (`bVelChange=true` → a velocity change in cm/s, mass-independent), `SetConstraintMode(EDOFMode::Type)` (`YZPlane` = rail along world Y/Z, roll about X), `SetNotifyRigidBodyCollision(bool)` (required for hit events from a **simulating** body), `SetCollisionProfileName(FName)`; `AActor::MakeNoise(Loudness, NoiseInstigator, NoiseLocation, MaxRange, Tag)` is `BlueprintCallable, BlueprintProtected` (callable from the owner's own graph) — all BlueprintCallable, none deprecated (re-confirm with `verify_symbols` once the licence is back) | the whole trap is graph-only: collision setup at `BeginPlay`, release on overlap, damage on hit — no component struct properties (`BodyInstance.*`) to ImportText |
| `AActor::DispatchBlockingHit` notifies **both** actors, so a pawn walking into the resting sphere would fire `ReceiveHit` too | the hit path is gated by an `Armed` bool that only the release sets |
| A simulating child component detaches from its parent (keeps world) | `Mesh` and `Trigger` both sit under the BP's `DefaultSceneRoot`; the trigger stays put when the sphere rolls; the smoke samples `Mesh.RelativeLocation` (world after detach) |
| `AChallengeCharacterBase::ApplyHealth(float Delta)` BlueprintCallable; the attribute set clamps; the player has 100 HP; death → respawn at the active checkpoint (Day 6) | one hit = −30 → 70 HP; `Armed` prevents a rolling sphere from killing through repeated hits |
| `run_pie_smoke`: `between` fails silently (use `gte`+`lte`), `becomes_true_within {seconds}`, `becomes_within {value, seconds}`, `rising_edges {value}`; a sampled actor that dies latches `root_destroyed`; BP variables are UPROPERTYs on the generated class (samplable by name); roots `actor:<substr>` (label substring — `PS_Boulder` would also match "Boulder" → the trap's label is **`BoulderTrap`**); first PIE after a relaunch can miss overlaps while shaders compile | warm-up PIE before the Day 6 regression; smoke below |
| `editor.author_map_settings {player_starts:[{location, rotation, name}], save}` + `set_actor_uproperties {PlayerStartTag}` (Day 5/6 pattern, WP external actor); `mesh.place_blueprint_actor {blueprint, location, rotation, label, folder}` + `set_actor_uproperties {bIsSpatiallyLoaded:false}`; `mesh.query_raycast` for ground Z | `PS_Boulder`, `BoulderTrap` |
| `blueprint.set_data_table_rows {rows:[{row_name:"Day07", values:{Status:"InProgress"}}], strict, save}` (Day 6) | the in-game board shows Day 07 = NOW during the session, DONE at the end |

## Deliverables

### A. Content (no C++, no build, no editor restart)
| Asset / actor | Details |
|---|---|
| `/Game/Challenge/Blueprints/Traps/BP_Boulder` (parent `Actor`) | **Variables**: `Released` (bool, false), `Armed` (bool, false), `LaunchVelocity` (struct:Vector, `(X=0,Y=1500,Z=0)`, instance editable, category Boulder), `HealthDelta` (float, −30, instance editable, category Boulder). **Components**: `Mesh` (StaticMeshComponent — `/Engine/BasicShapes/Sphere`, scale (3, 3, 3), relative Z 160, rock material: the Day 1 Rock030 instance if `project.search Rock030` finds its MIC, else `MI_PrototypeGrid_TopDark`), `Trigger` (BoxComponent — relative (0, 2200, 100), extent (700, 300, 250)). **Graph** (3 native events + ~20 spec nodes): `BeginPlay → Trigger.SetCollisionProfileName("OverlapOnlyPawn") → Mesh.SetNotifyRigidBodyCollision(true)`; `ActorBeginOverlap → Branch(Released) [else] → Set Released=true → Set Armed=true → Mesh.SetConstraintMode(YZPlane) → Mesh.SetSimulatePhysics(true) → Mesh.AddImpulse(LaunchVelocity, bVelChange=true) → PrintString "Boulder released"`; `Hit → Cast Other to ChallengeCharacterBase → Branch(Armed) [then] → Set Armed=false → ApplyHealth(HealthDelta) → MakeNoise(1.0, NoiseInstigator=the cast pawn, NoiseLocation=HitLocation, MaxRange 3000, Tag "Boulder") → PrintString "Boulder hit -30"`. `auto_layout {formatter:"shovel"}`, compile clean, `validate_blueprint` clean |
| Actor `BoulderTrap` in `L_Valley` | `BP_Boulder` at (6000, −16000, ground Z from raycast), rotation 0, folder `Challenge/Traps`, `bIsSpatiallyLoaded=false` |
| PlayerStart `PS_Boulder` | (6000, −12000, max(200, ground+150)) yaw −90 (facing −Y, up the slope toward the trap), `PlayerStartTag=Boulder` |
| Foliage | pines cleared r 800 along the roll line (6000, −16500 → −11500) **if** the WP cells can be loaded from Python (`unreal.WorldPartitionBlueprintLibrary` load around the slope, then `foliage.remove_foliage_in_radius`); otherwise verified clear in PIE by the smoke (the sphere reaches the player) and documented (Day 6 ToDo 6) |
| `DT_GamePass` | `Day07.Status` `InProgress` at start → `Done` at the end |
| Files (`Saved/Generated/`) | `day6_regression_report_A_<id>.json`, `…_B_<id>.json`, `day7_bp_boulder_components_spec.json` (call 1), `day7_bp_boulder_graph_spec.json` (call 2), `day7_bp_boulder_export.json` (`export_graph` after layout), `day7_stopwatch.txt` (T0/T1 timestamps + per-call durations), `day7_smoke.json`, `day7_probe_walk_slope.py`, `day7_probe_state.py`, `day7_smoke_report_<id>.json` |
| Screenshots (`Saved/Screenshots/Challenge/`) | `day7_01_boulder_editor.png` (editor camera on the placed sphere + box gizmo, slope behind), `day7_02_pie_boulder_start.png` (PIE at `Boulder`, HUD, the sphere 40 m ahead), `day7_03_pie_boulder_hit.png` (after the roll: "Boulder hit -30" on screen, HUD 70) |

### B. Docs / memory
- `Docs/challenge-game-pass.md`: row 7 ✅ + date + clip note; Day 7 log (deliverables, **the stopwatch table**
  — T0 = first `create_blueprint` call, T1 = `compile_blueprint` OK, T2 = actor placed, plus each call's duration —,
  the filmed sequence, actions per namespace, the Day 6 regression + Day 7 smoke tables, clip notes, carry-over ToDos);
  geography row "Boulder slope" → `PS_Boulder` ✅ (7) + `BoulderTrap` coordinates; Day 13 brief: add `day7_smoke.json`
  to the regression suite; claim-ledger rows "Blueprints build from a JSON spec" / "Zero to first AI-built Blueprint
  in real time" → proof wording + the time; registry rows (BP_Boulder, actor, PlayerStart, files, screenshots).
- `Docs/challenge-game-pass-plan.md`: append this section as "# Day 7 execution plan"; mark the Day 7 brief
  "→ see the Day 7 execution plan".
- Memory `challenge-game-pass-sessions.md`: Day 7 done (date, time), next Day 8 (`Cave`; `MeshPartition` plugin +
  `editor.restart` pre-flight). `shovel-environment-quirks.md`: licence state observed today, `add_event_node`
  alias names for `Hit`/`BeginPlay`, component `VariableGet` timing (if a compile between the two spec calls was needed),
  WP foliage load result.

## Steps (in order)

**0. Start protocol / licence gate** — relaunch detached: `Start-Process "C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe" -ArgumentList '"<uproject>"'`
→ poll `http://127.0.0.1:9417/health` (background loop, ~60 s) → `ToolSearch` reload of the `mcp__shovel__*` schemas →
`shovel_status`. **If the licence is not `valid`: `shovel_reload_license` → still invalid → stop, write the
file-only deliverables (both spec JSONs, smoke JSON, probes, the Day 7 plan appended to the Docs copy) and tell the
user** (protocol item 2). Otherwise: board row 7 → 🔄, `set_data_table_rows Day07 InProgress`; `editor.stop_pie` if
active; `list_dirty_packages` → `save_packages`; warm-up PIE (`start_pie` → 5 s → `stop_pie`);
regression Day 6 **A then B** (`day6_smoke_A.json` deletes the slot, `day6_smoke_B.json` needs A's save) → both
`ok:true` → reports saved. A failure is fixed before Day 7 work.

**1. Rehearsal (off camera)** — `shovel_discover blueprint {action_name:"add_event_node"}` (accepted names for
`Hit`/`BeginPlay`), `{action_name:"build_blueprint_from_spec"}` (confirm `Branch`, `struct:Vector` variables, component
class names `BoxComponent`/`StaticMeshComponent`), `project.search Rock030` (material instance path), `source.verify_symbols`
on the six functions above. Build `BP_Boulder` once end-to-end (steps 2–4) to learn every refusal (pin names, alias
names, whether `VariableGet Mesh` needs a compile after call 1) → fix the payloads → `editor.delete_assets BP_Boulder`
→ confirm gone.

**2. The take (stopwatch on)** — write `day7_stopwatch.txt` line `T0 <Get-Date -Format o>` immediately before:
1. `blueprint.create_blueprint {save_path:"/Game/Challenge/Blueprints/Traps/BP_Boulder", parent_class:"Actor"}` → `remove_node` on the ghost `K2Node_Event_0/1/2` (Day 3: the Actor template ships three disabled events).
2. `add_event_node BeginPlay` → **E0**, `BeginOverlap` → **E1**, `Hit` → **E2** (ids recorded).
3. `build_blueprint_from_spec` **call 1** (`day7_bp_boulder_components_spec.json`: 4 variables + 2 components, `auto_compile:false`) → (compile only if the rehearsal showed component getters need it).
4. `build_blueprint_from_spec` **call 2** (`day7_bp_boulder_graph_spec.json`, below) → read `nodes_created`, `connections_made`, `pin_defaults_applied`, `warnings`.
5. `connect_pins_bulk`: `E0.then→setProfile.execute`, `E1.then→branchR.execute`, `E2.then→castHit.execute`, `E2.Other→castHit.Object`, `E2.HitLocation→noise.NoiseLocation`.
6. `set_component_property` ×5: `Mesh.StaticMesh`, `Mesh.RelativeScale3D (3,3,3)`, `Mesh.RelativeLocation (0,0,160)`, `Mesh.OverrideMaterials`, `Trigger.RelativeLocation (0,2200,100)`, `Trigger.BoxExtent (700,300,250)`.
7. `auto_layout {formatter:"shovel"}` → `compile_blueprint` → line `T1` → `validate_blueprint` → `export_graph` → `day7_bp_boulder_export.json`.
8. `mesh.query_raycast` (6000, −16000) → `place_blueprint_actor {label:"BoulderTrap", folder:"Challenge/Traps"}` → `set_actor_uproperties {bIsSpatiallyLoaded:false}` → line `T2`.
Every call's `duration_ms` (when returned) is appended to the stopwatch file; the log reports T1−T0 (the "Blueprint built" claim) and T2−T0.

**3. PlayerStart + foliage** — raycasts (6000, −12000), (6000, −14000) → `author_map_settings {player_starts:[{location:[6000,-12000,Z], rotation:[0,-90,0], name:"PS_Boulder"}], save:true}` → `set_actor_uproperties PS_Boulder {PlayerStartTag:"Boulder"}` → Python read-back. Foliage: Python `WorldPartitionBlueprintLibrary` (load the cells intersecting the box (5000..7000, −17000..−11000)) → `foliage.get_foliage_in_radius` (6000, −14000, r 2600) → `remove_foliage_in_radius` ×3 (r 800 at y −16000 / −14000 / −12000) → count → `save_packages`. If loading is impossible: leave it, the smoke decides (fallback: move the whole rig to a clear X found with `get_foliage_in_radius` in PIE, `world:"pie"`).

**4. Editor capture** — `editor.move_camera [6400, −16900, 450]` + `look_at [6000, −15800, 200]` → `capture_viewport` → `day7_01_boulder_editor.png`; `list_dirty_packages` → `save_packages` → `validate_map` clean, `list_errored_blueprints` empty.

**5. Smoke** — `run_pie_smoke` with `day7_smoke.json` (below) → `poll_pie_smoke` → parse with `scratchpad/summarize_smoke.py` → `ok:true` → report saved. If the sphere never reaches the pawn (pine, bump): read `boulder.y` timeline and `Boulder released` presence; adjust `LaunchVelocity` (instance property on `BoulderTrap`, no BP change) or the trigger offset; re-run.

**6. End protocol** — `run_console_command "challenge.StartTag Boulder"` → `start_pie` (leave running) → `capture_viewport {include_hud:true}` → `day7_02_pie_boulder_start.png` → Python `day7_probe_walk_slope.py` → wait ~6 s → `capture_viewport {include_hud:true}` → `day7_03_pie_boulder_hit.png` (HUD 70, "Boulder hit -30") → `set_data_table_rows Day07 Done` + save. PIE stays running at `Boulder`.

**7. Docs + memory (§B).**

## Spec call 2 — `Saved/Generated/day7_bp_boulder_graph_spec.json` (nodes; ids are spec-local)
```json
{"asset_path":"/Game/Challenge/Blueprints/Traps/BP_Boulder",
 "nodes":[
  {"id":"getTrigger","type":"VariableGet","variable_name":"Trigger","position":[200,-300]},
  {"id":"setProfile","type":"CallFunction","function_name":"SetCollisionProfileName","target_class":"PrimitiveComponent","position":[400,-400]},
  {"id":"getMesh","type":"VariableGet","variable_name":"Mesh","position":[200,-200]},
  {"id":"setNotify","type":"CallFunction","function_name":"SetNotifyRigidBodyCollision","target_class":"PrimitiveComponent","position":[800,-400]},
  {"id":"getReleased","type":"VariableGet","variable_name":"Released","position":[200,100]},
  {"id":"branchR","type":"Branch","position":[400,0]},
  {"id":"setReleased","type":"VariableSet","variable_name":"Released","position":[700,0]},
  {"id":"setArmed","type":"VariableSet","variable_name":"Armed","position":[1000,0]},
  {"id":"constrain","type":"CallFunction","function_name":"SetConstraintMode","target_class":"PrimitiveComponent","position":[1300,0]},
  {"id":"simulate","type":"CallFunction","function_name":"SetSimulatePhysics","target_class":"PrimitiveComponent","position":[1650,0]},
  {"id":"getLaunch","type":"VariableGet","variable_name":"LaunchVelocity","position":[1800,200]},
  {"id":"impulse","type":"CallFunction","function_name":"AddImpulse","target_class":"PrimitiveComponent","position":[2000,0]},
  {"id":"printR","type":"CallFunction","function_name":"PrintString","target_class":"KismetSystemLibrary","position":[2400,0]},
  {"id":"castHit","type":"DynamicCast","cast_class":"ChallengeCharacterBase","position":[400,600]},
  {"id":"getArmed","type":"VariableGet","variable_name":"Armed","position":[600,750]},
  {"id":"branchA","type":"Branch","position":[800,600]},
  {"id":"setArmed2","type":"VariableSet","variable_name":"Armed","position":[1100,600]},
  {"id":"getDelta","type":"VariableGet","variable_name":"HealthDelta","position":[1200,800]},
  {"id":"damage","type":"CallFunction","function_name":"ApplyHealth","target_class":"ChallengeCharacterBase","position":[1400,600]},
  {"id":"noise","type":"CallFunction","function_name":"MakeNoise","target_class":"Actor","position":[1800,600]},
  {"id":"printH","type":"CallFunction","function_name":"PrintString","target_class":"KismetSystemLibrary","position":[2200,600]}],
 "connections":[
  {"source":"getTrigger","source_pin":"Trigger","target":"setProfile","target_pin":"self"},
  {"source":"setProfile","source_pin":"then","target":"setNotify","target_pin":"execute"},
  {"source":"getMesh","source_pin":"Mesh","target":"setNotify","target_pin":"self"},
  {"source":"getReleased","source_pin":"Released","target":"branchR","target_pin":"Condition"},
  {"source":"branchR","source_pin":"else","target":"setReleased","target_pin":"execute"},
  {"source":"setReleased","source_pin":"then","target":"setArmed","target_pin":"execute"},
  {"source":"setArmed","source_pin":"then","target":"constrain","target_pin":"execute"},
  {"source":"getMesh","source_pin":"Mesh","target":"constrain","target_pin":"self"},
  {"source":"constrain","source_pin":"then","target":"simulate","target_pin":"execute"},
  {"source":"getMesh","source_pin":"Mesh","target":"simulate","target_pin":"self"},
  {"source":"simulate","source_pin":"then","target":"impulse","target_pin":"execute"},
  {"source":"getMesh","source_pin":"Mesh","target":"impulse","target_pin":"self"},
  {"source":"getLaunch","source_pin":"LaunchVelocity","target":"impulse","target_pin":"Impulse"},
  {"source":"impulse","source_pin":"then","target":"printR","target_pin":"execute"},
  {"source":"castHit","source_pin":"then","target":"branchA","target_pin":"execute"},
  {"source":"getArmed","source_pin":"Armed","target":"branchA","target_pin":"Condition"},
  {"source":"branchA","source_pin":"then","target":"setArmed2","target_pin":"execute"},
  {"source":"setArmed2","source_pin":"then","target":"damage","target_pin":"execute"},
  {"source":"castHit","source_pin":"AsChallenge Character Base","target":"damage","target_pin":"self"},
  {"source":"getDelta","source_pin":"HealthDelta","target":"damage","target_pin":"Delta"},
  {"source":"damage","source_pin":"then","target":"noise","target_pin":"execute"},
  {"source":"castHit","source_pin":"AsChallenge Character Base","target":"noise","target_pin":"NoiseInstigator"},
  {"source":"noise","source_pin":"then","target":"printH","target_pin":"execute"}],
 "pin_defaults":[
  {"node_id":"setProfile","pin_name":"InCollisionProfileName","value":"OverlapOnlyPawn"},
  {"node_id":"setNotify","pin_name":"bNewNotifyRigidBodyCollision","value":"true"},
  {"node_id":"setReleased","pin_name":"Released","value":"true"},
  {"node_id":"setArmed","pin_name":"Armed","value":"true"},
  {"node_id":"setArmed2","pin_name":"Armed","value":"false"},
  {"node_id":"constrain","pin_name":"ConstraintMode","value":"YZPlane"},
  {"node_id":"simulate","pin_name":"bSimulate","value":"true"},
  {"node_id":"impulse","pin_name":"bVelChange","value":"true"},
  {"node_id":"noise","pin_name":"Loudness","value":"1.0"},
  {"node_id":"noise","pin_name":"MaxRange","value":"3000.0"},
  {"node_id":"noise","pin_name":"Tag","value":"Boulder"},
  {"node_id":"printR","pin_name":"InString","value":"Boulder released"},
  {"node_id":"printR","pin_name":"Duration","value":"3.0"},
  {"node_id":"printH","pin_name":"InString","value":"Boulder hit -30"},
  {"node_id":"printH","pin_name":"Duration","value":"3.0"},
  {"node_id":"printH","pin_name":"TextColor","value":"(R=1.0,G=0.3,B=0.2,A=1.0)"}],
 "auto_compile":false}
```
Call 1 (`day7_bp_boulder_components_spec.json`): `variables` `Released` bool false, `Armed` bool false, `LaunchVelocity` `struct:Vector` `(X=0.0,Y=1500.0,Z=0.0)` (instance editable, category Boulder), `HealthDelta` float `-30.0` (instance editable, category Boulder); `components` `Mesh` StaticMeshComponent, `Trigger` BoxComponent; `auto_compile:false`.

## Smoke — `Saved/Generated/day7_smoke.json`
```json
{"marker":"CHALLENGE_DAY7","duration":10,"sample_vars":[],"dispatch_interval":0.05,"strict_specs":true,
 "stages":{"pre_pie":{"console":["challenge.StartTag Boulder"]}},
 "sample_spec":[
  {"name":"player_hp","source":"gas","root":"player_pawn","attribute":"ChallengeAttributeSet.Health"},
  {"name":"pos","source":"property","root":"player_pawn","path":"RootComponent.RelativeLocation"},
  {"name":"vel","source":"property","root":"player_pawn","path":"CharacterMovement.Velocity"},
  {"name":"released","source":"property","root":"actor:BoulderTrap","path":"Released"},
  {"name":"armed","source":"property","root":"actor:BoulderTrap","path":"Armed"},
  {"name":"boulder","source":"property","root":"actor:BoulderTrap","path":"Mesh.RelativeLocation"}],
 "probe_scripts":[{"at_seconds":1.0,"python":"<WALK_SLOPE>"},{"at_seconds":9.0,"python":"<STATE_PROBE>"}],
 "log_patterns":{"must_present":["Boulder released","Boulder hit -30","CHALLENGE_BOULDER hp=70 released=True armed=False"],
                 "must_absent":["Respawned"]},
 "expect":[
  {"id":"spawned_at_boulder_min","op":"gte","var":"pos.y","value":-12300,"when":"initial"},
  {"id":"spawned_at_boulder_max","op":"lte","var":"pos.y","value":-11700,"when":"initial"},
  {"id":"full_hp_initial","op":"eq","var":"player_hp","value":100,"when":"initial"},
  {"id":"trap_idle_initial","op":"eq","var":"released","value":false,"when":"initial"},
  {"id":"boulder_still_initial","op":"lte","var":"boulder.y","value":-15900,"when":"initial"},
  {"id":"walked","op":"gt","var":"vel.len","value":50,"when":"ever"},
  {"id":"released_within_7s","op":"becomes_true_within","var":"released","seconds":7},
  {"id":"boulder_rolled","op":"gt","var":"boulder.y","value":-15000,"when":"ever"},
  {"id":"hurt","op":"lt","var":"player_hp","value":100,"when":"ever"},
  {"id":"one_hit_only","op":"eq","var":"player_hp","value":70,"when":"final"},
  {"id":"disarmed_final","op":"eq","var":"armed","value":false,"when":"final"},
  {"id":"clean_log","op":"no_error"}]}
```
`<WALK_SLOPE>` = the Day 6 walker (`day6_probe_walk_ford.py`) with target (6000, −13800), stop 100 cm, 6 s cutoff.
`<STATE_PROBE>` = `cls = unreal.load_class(None, '/Game/Challenge/Blueprints/Traps/BP_Boulder.BP_Boulder_C')`; `a = get_all_actors_of_class(w, cls)[0]`; `print('CHALLENGE_BOULDER hp=%d released=%s armed=%s boulder_y=%.0f' % (p.get_health(), a.get_editor_property('Released'), a.get_editor_property('Armed'), a.get_editor_property('Mesh').get_world_location().y))`.
Timeline: spawn at −12000 facing −Y → walk 1.0–~4.6 s (1900 cm) → trigger edge (y −13500) ≈ 4.0 s → release → the sphere rolls ~21 m downhill at ≥ 15 m/s → hit ≈ 5.5–6.5 s → 70 HP → probe at 9 s.

## Verification (what "done" means)
- `shovel_status` licence `valid`; Day 6 regression A `ok:true` 14/14 and B `ok:true` 5/5 before any change.
- Stopwatch: T1−T0 (create → compiled) recorded; the claim holds only if ≤ 90 s — if not, the log says so and why (the honest number goes in the doc either way).
- `BP_Boulder` compiles with 0 errors / 0 warnings, `validate_blueprint` nothing disconnected, `export_graph` shows 3 events + the spec nodes; `BoulderTrap` and `PS_Boulder` (tag `Boulder`) exist, non-spatial; `validate_map` clean (6 PlayerStarts), no errored Blueprints, no dirty packages.
- Day 7 smoke `ok:true` (all rows PASS, the three `must_present` lines, no `Respawned`); PIE running at `Boulder` with `day7_01…03` captured; `DT_GamePass` Day07 = Done.

## Risks / fallbacks
- **Licence invalid after relaunch** → `shovel_reload_license`; still invalid → file-only work + report (the Rider MCP could drive the editor's Python, but the calendar claim is about Shovel's spec builder, so no substitute demo is attempted without asking).
- **`add_event_node` has no `Hit` alias** → try `ReceiveHit` / `ActorHit`; if none, fallback B: give `Mesh` the overlap-only profile at BeginPlay (`SetCollisionProfileName OverlapOnlyPawn` on Mesh, block landscape via `SetCollisionResponseToChannel WorldStatic Block`) and drive the damage from the same `ActorBeginOverlap` (Branch on `Released`: True → damage path) — the sphere rolls through Manny instead of bouncing off; documented as a finding.
- **`VariableGet Mesh/Trigger` refused before a compile** → `compile_blueprint` between call 1 and call 2 (counted in the stopwatch).
- **`Branch` or `struct:Vector` not accepted by the spec** → `add_node {type:"K2Node_IfThenElse"}` / pin default `(X=0,Y=1500,Z=0)` on `AddImpulse.Impulse` instead of the variable.
- **`BlueprintProtected` `MakeNoise` refused as a CallFunction** → drop `noise` (Day 9 can add `UAISense_Hearing::ReportNoiseEvent` from `AIModule`'s `AISense_Hearing` static instead) — noted, not blocking.
- **Sphere never reaches the pawn** (pine, deflection, too slow) → raise `LaunchVelocity` on the instance, shorten the trigger offset, or move the rig along X; the YZPlane constraint already removes lateral drift.
- **Sphere hits before the pawn is in the trigger / double release** → `Released` guard; the pawn cannot touch the resting sphere from the trigger (distance 2100 cm).
- **`set_component_property OverrideMaterials`** — Day 3 pattern (works on SCS templates); the placed instance copies template values, so place **after** the properties (Day 3 ToDo 5).
- **First PIE after the relaunch misses the overlap** → warm-up PIE first (Day 6 ToDo 4); if the smoke's release never fires, re-run once before touching the BP.
- **WP save stalls / dirty external actors** → wait, re-poll, never relaunch mid-save.

**Outcome (2026-09-23)** — executed as planned with three deviations: (1) the spec builder's `type:"event"` native overrides worked, so the whole graph (3 events + 21 nodes) plus the variables and components went through ONE `build_blueprint_from_spec` call — no `add_event_node` / `connect_pins_bulk`; (2) the first `components[]` entry becomes the SCS root, so the final spec declares `Root` (SceneComponent) first with `Mesh` / `Trigger` as its children (the rehearsal without it scaled the trigger ×3); (3) the smoke row `boulder_still_initial` was replaced by `boulder_stayed_down` (Day 7 log, finding 3). Stopwatch: create → compiled 72.9 s, create → placed 88.3 s. Smoke 12/12 on the first run; Day 6 regressions 14/14 (second run, after the shader batch) and 5/5. The licence re-validated at launch. Foliage could not be cleared (WP never loads it in the editor); the roll line was clear in PIE.

# Day 8 execution plan (session 2026-09-23, after Day 7)

> The full 14-day master plan (briefs + the Day 2–7 execution plans) lives in `Docs/challenge-game-pass-plan.md`.
> This file holds only the current day. After approval this section is appended to the Docs copy (step 10).

## Context

Day 8 is the calendar's **#screenshotsaturday "mesh terrain"** post (Sat 09-12): "Heightmaps can't do caves. UE 5.8's
Mesh Partition terrain can — Shovel drives all 13 of those actions, so your AI can dig." The proof in this project: a
Mesh Partition **crag** on the north floor at (12000, 14000) — a rock dome ~34 × 26 × 11 m — with a **boolean-carved
tunnel** from a south-facing mouth into a chamber, rock material `M_RockTriplanar`, an 8 s flythrough `LS_CaveFly`
(`Cam_Cave`, reused by Day 14), and PIE at the `Cave` PlayerStart that Day 6 created but nobody has walked yet. The
board's build goal says **all 13 `meshterrain` actions**, so `import_heightmap_terrain` and `convert_mesh_to_terrain`
are exercised too (on two small side terrains next to the crag). Pre-flight per the brief: `MeshPartition` (+
`MeshTerrainMode`, editor-only) into `Challenge.uproject` → `editor.restart` — the game target needs the plugin for
Day 13's package (Shovel's own dependency on it is `TargetAllowList: ["Editor"]`).

**Session-start facts (verified 2026-09-23, read-only)**
- **Editor is up** (pid 34476, launched by the user at 14:47 local, clean), **Shovel 0.30.0** now (was 0.29.0 on
  Day 7; 1696 actions, 34 namespaces), licence `valid` until 2026-10-15, no PIE, **0 dirty packages**. The log shows
  no `=== Material stats ===` batch yet (warm DDC) and the user opened the Plugins / Project Settings windows;
  `Challenge.uproject` is unchanged (mtime 09-15) — no `MeshPartition` entry yet. Git: Day 7 files uncommitted (expected).
- `MeshPartition`, `MeshTerrainMode`, `PCGMeshPartitionInterop` are already mounted (Shovel's editor-only
  dependency); `MonolithMeshTerrain: Loaded (13 actions)`. Python sees `unreal.MeshPartition`
  (`get_mesh_partition_definition`), `MeshPartitionCollisionComponent`, `MeshPartitionDefinition`
  (`get_modifier_type_priorities`), no modifier classes exposed.
- **Ground at the cave site is flat and low** (line traces): Z −34 at (12000, 10600) `PS_Cave`, −30 at y 11200, −24 at
  12000, −19 at 12800, −14 at 13500, −11 at 14000, −5 at 15000, +37 at 16000; −27 at (13000, 14100); +16 at
  (10500, 14000), −36 at (13500, 14000). The brief's tunnel heights (150–330) assumed a slope that is not there — the
  numbers below are re-derived for a floor at ≈ −20.
- Existing: `PS_Cave` (12000, 10600, 150) yaw 90, `Checkpoint_Cave` (12000, 11000, −31) (a 40 cm post **on the walk
  line**), `Cam_Orbit` + `LS_ValleyOrbit` (Day 1 pattern), `MI_Rock030` + the four Rock030 maps under
  `/Game/Imported/AmbientCG/`, engine functions `WorldAlignedTexture` / `WorldAlignedNormal` in
  `/Engine/Functions/Engine_MaterialFunctions01/Texturing/`. Nothing under `/Game/Challenge/Terrain/`, no `Cam_Cave`.
- **Foliage**: World Partition exposes exactly **one** `InstancedFoliageActor` desc with **empty bounds** (`spatial
  True`) — that is why region loads never bring the pines in (Day 6/7 finding). `WorldPartitionBlueprintLibrary.load_actors([guid])`
  by GUID is untested → step 2 tries it once (time-boxed) so the tunnel line and the dome footprint can be cleared.
- Host Python 3.13 has Pillow 12.3 → the 16-bit heightmap PNG for `import_heightmap_terrain` is generated on the host.

## Verified facts that shape the day

| Fact | Consequence |
|---|---|
| `meshterrain` (13): `list_terrains`, `list_modifiers {terrain?}`, `create_terrain {name, size_x, size_y, vertex_count_x/y, definition?, location{x,y,z}}` (flat rectangle base, WP only), `import_heightmap_terrain {heightmap_file (disk PNG/16-bit), size_x/y/z, vertex_count_x/y, sections_x/y}` (**no location param**), `convert_mesh_to_terrain {static_mesh, name?, definition?, location?}`, `create_definition {save_path, material?}`, `set_terrain_definition {definition, terrain?}`, `set_definition_material {material, definition?/terrain?}` (reflection), `add_modifier {modifier_type, terrain?, location, scale (host transform = coverage volume), priority (double), type (priority layer), static_mesh (boolean/mesh_project), params (reflected UPROPERTYs, snake_case or exact; unknown ones echoed in `unknown_params`)}`, `set_modifier_params {modifier (host label or component name), params}`, `set_modifier_priority {modifier, priority?, type?}`, `remove_modifier {modifier}` (destroys the host actor), `rebuild_terrain {terrain?}` (Nanite builds over later ticks) | the take below; `terrain` is passed explicitly everywhere once a second terrain exists; every `add_modifier` response is checked for `unknown_params` and re-issued with the echoed spelling |
| Skill doc: stack order = layer `type` then sub-`priority`; `boolean` `BooleanOp` Union / Subtract / Trim "carves caves from real mesh geometry"; `tessellate` cheap, `remesh` expensive (scope by `location`+`scale`); modifier id = host-actor label (`<Terrain>_boolean`) from `list_modifiers`; Nanite/VSM lag → move the camera | union dome on the flat base, tessellate under it, subtract the tunnel + chamber, noise, remesh scoped to the dome |
| `mesh.create_pipe_network {path_points [[x,y,z]…], radius, segments, ball_joints, joint_radius_scale, save_path, overwrite, use_cache, auto_save}`; `create_terrain_patch {size, resolution, amplitude, frequency, octaves, seed, save_path}`; `mesh.get_mesh_bounds {asset_path}`; `move_actor {actor_name, location, rotation, scale}`; `delete_actors {actor_names}`; `create_parametric_mesh` is furniture-only, `create_handle` takes an asset or `primitive:*` (no scale op) | tunnel and shelf meshes from the mesh namespace; the tunnel's pivot rule (absolute vs re-centred) is read from its bounds before the Subtract |
| `material.build_material_graph {asset_path, graph_spec:{nodes[{id,class,props,pos}], connections[{from,to,from_pin,to_pin}], outputs[{from,from_pin,to_property}]}, clear_existing}`; `get_expression_pin_info`, `list_expression_classes`, `recompile_material`, `validate_material`; Day 1 gotchas: `SamplerType:"SAMPLERTYPE_Normal"`, unnamed outputs need `from_pin` R/G/B or omit | `M_RockTriplanar` via two `MaterialFunctionCall` nodes (`WorldAlignedTexture` colour + roughness, `WorldAlignedNormal`) — the exact input/output pin names are read with `get_expression_pin_info` in step 1 before wiring; fallback = `MI_Rock030` as the MPD material |
| `sequencer.create_sequence {name, path, duration, camera_name}` spawns `Cam_Cave` if absent; `add_keyframe {sequence_path, actor_name, time}` **captures the actor's current transform**; `add_camera_cut {camera_name, time}`; `open_sequence` → `set_playback_position {frame}` / `play` / `stop`; `get_info` (display rate) | 5 waypoints = 5 × (`mesh.move_actor Cam_Cave` → `add_keyframe`) |
| `editor.restart {}` = save, quit, relaunch the same `.uproject` (spawned by the editor itself, not by a tool-owned process; "can be disabled in Plugin Settings"); Day 6: a clean quit drops the whole Shovel MCP server, Claude Code brings the proxy back ~1 min after `/health`; Day 7: reload schemas via `ToolSearch`, licence re-validates ~30 s after `/health`; overlap events wait for the shader batch | step 0; fallback = Python `quit_editor()` + detached `Start-Process` |
| `run_pie_smoke` (Days 4–7): `when` initial/ever/final (+ `always` per the Day 1 discovery — re-checked in the schema before use), `becomes_true_within`, `no_error`, `must_present`/`must_absent`, `probe_scripts` Python at `at_seconds`; keyboard events never reach Enhanced Input → the slate-tick walker (`day7_probe_walk_slope.py`) drives `do_move`; roots `player_pawn` / `actor:<label>`; run without `map`; `challenge.StartTag` cvar wins over the save slot | `day8_smoke.json` below; the walker gets waypoints to skirt the checkpoint post |
| WP/OFPA (Days 6–7): new actors dirty `__ExternalActors__` packages → `list_dirty_packages` + `save_packages`; a destroyed actor's package can be unsaveable → `save_level {force:true}`; gameplay/sampled actors get `bIsSpatiallyLoaded=false` (`set_actor_uproperties`); `editor.delete_assets` leaves the object in memory (use different names for retries) | the terrain, its modifier hosts and `Cam_Cave` are made non-spatial so the crag survives editor restarts and MRP renders without region loads |
| Geometry (engine sphere = 100 cm ⌀): dome host scale (34, 26, 15) → half-extents 1700 × 1300 × 750 at Z 350 → spans x 10300..13700, y 12700..15300, Z −400..1100 (≈ 11 m above the −15 floor); at Z 150 the south face is at y ≈ 12750; chamber sphere scale (10, 10, 6) at (13000, 14100, 150) → floor −150 (below the landscape → the landscape is the floor), ceiling 450, ≥ 2 m of rock to the dome's side and ≈ 5 m above; tunnel r 230 at Z 130–150 → floor −100..−80 (below the landscape), ceiling 360–380 (Manny is 192 cm) | the base sheet sits at Z −300 (buried 2.8 m, never visible, never touched by the tunnel/chamber); the walk is on the landscape all the way |

## Deliverables

### A. Content
| Item | Details |
|---|---|
| `Challenge.uproject` | `Plugins` += `{"Name":"MeshPartition","Enabled":true}`, `{"Name":"MeshTerrainMode","Enabled":true,"TargetAllowList":["Editor"]}` (VRM4U untouched) → `editor.restart` |
| `/Game/Challenge/Materials/M_RockTriplanar` | `create_material` → `build_material_graph`: `TexColor`/`TexRough`/`TexNormal` (`TextureObject`, Rock030 Color / Roughness / NormalGL, the normal with `SamplerType SAMPLERTYPE_Normal`), `TileSize` (`Constant` 400), `Contrast` (`Constant` 2.0), `WAT_Color` + `WAT_Rough` (`MaterialFunctionCall` `WorldAlignedTexture`), `WAN` (`MaterialFunctionCall` `WorldAlignedNormal`); outputs XYZ texture → BaseColor, R → Roughness, XYZ normal → Normal. Pin names confirmed with `get_expression_pin_info` first; `recompile_material` + `validate_material` clean |
| `/Game/Challenge/Terrain/SM_CaveTunnel` | `mesh.create_pipe_network {path_points:[[12000,12200,130],[12000,13300,140],[12600,13950,150],[13000,14100,150]], radius:230, segments:16, ball_joints:true, joint_radius_scale:1.6, save_path, overwrite:true, use_cache:false}` → `get_mesh_bounds` decides the host location of the Subtract (bounds ≈ the path → host at the origin; re-centred → host at the bounds centre) |
| `/Game/Challenge/Terrain/SM_CragShelf` | `mesh.create_terrain_patch {size:[1500,1500], resolution:24, amplitude:90, frequency:0.004, octaves:4, seed:8, save_path}` — the source for `convert_mesh_to_terrain` |
| `Scripts/gen_crag_heightmap.py` → `Saved/Generated/day8_scree_65.png` | host Python + Pillow: 65 × 65 16-bit greyscale cone/ridge (0..65535) — the source for `import_heightmap_terrain` |
| `/Game/Challenge/Terrain/MPD_Crag` | `create_definition` **without** material → `set_terrain_definition` → `set_definition_material M_RockTriplanar` (the swap is visible on camera) |
| Terrain `CragTerrain` (`AMeshPartition`) + modifier host actors | `create_terrain {size 6000 × 5000, 121 × 101 verts (50 cm), location (12000, 14000, −300)}`; modifiers: union dome (sphere, (12000, 14000, 350), scale (34, 26, 15), prio 0), tessellate (same volume ×1.06, `TessellationLevel 2`, prio 1), subtract `SM_CaveTunnel` (prio 2), subtract chamber sphere ((13000, 14100, 150), scale (10, 10, 6), prio 3), remesh (dome volume, `target_edge_length 50`, prio 4), noise (dome volume, `Intensity 70, FBMOctaves 5, FBMLacunarity 2.2, FBMGain 0.5, Falloff 0.3`, prio 5) → tuning on camera: `set_modifier_priority` noise → 3.5 (noise before the remesh so the remesh cleans the displaced surface), `set_modifier_params` noise `Intensity 90`, `remove_modifier` tessellate (redundant once the remesh runs), `rebuild_terrain`; all actors `bIsSpatiallyLoaded=false`, folder `Challenge/Terrain` |
| Side terrains | `ScreeTerrain` from `import_heightmap_terrain {day8_scree_65.png, 3000 × 3000 × 500, 65 × 65}` → `mesh.move_actor` to (14900, 15300, −60) (it has no location param; if it cannot be moved it is deleted and the log records the finding) → `set_terrain_definition MPD_Crag`; `ShelfTerrain` from `convert_mesh_to_terrain {SM_CragShelf, location (10200, 12300, −40), definition MPD_Crag}` + one `noise` modifier (Intensity 25) |
| Foliage | if the IFA loads by GUID: `remove_foliage_in_radius` (12000, 14000) r 2000 and (12000, 12000) r 700, `save_packages`; else documented, the smoke decides |
| `Cam_Cave` + `/Game/Challenge/Cinematics/LS_CaveFly` | 8 s, camera cut at 0, keys t 0 / 2.5 / 4.5 / 6.5 / 8 at (12000, 9600, 650) rot (−12, 90, 0) → (12000, 11900, 220) (−4, 90, 0) → (12000, 13250, 150) (0, 90, 0) → (12450, 13900, 160) (0, 55, 0) → (12850, 14060, 180) (4, 30, 0); `Cam_Cave` non-spatial |
| `DT_GamePass` | `Day08` `InProgress` at start → `Done` at the end |
| Files (`Saved/Generated/`) | `day7_regression_report_<id>.json`, `day8_material_spec.json`, `day8_meshterrain_calls.json` (every meshterrain request + response summary, in order), `day8_smoke.json`, `day8_probe_walk_cave.py`, `day8_probe_state.py`, `day8_smoke_report_<id>.json`, `day8_scree_65.png`, `day8_terrain_probe.json` (bounds / raycast / collision read-backs) |
| Screenshots (`Saved/Screenshots/Challenge/`) | `day8_01_crag_editor.png` (camera (8600, 10800, 900) → (12000, 13900, 350): the dome with the mouth), `day8_02_mouth_editor.png` ((12000, 11200, 140) → (12000, 13500, 160)), `day8_03_chamber_editor.png` ((12250, 13700, 120) → (13100, 14150, 200)), `day8_04_pie_cave_start.png` (PIE at `Cave`, HUD), `day8_05_pie_cave_inside.png` (inside the tunnel after the walk), `day8_06_cavefly_f135.png` (`LS_CaveFly` scrubbed to 4.5 s) |

### B. Docs / memory
- `Docs/challenge-game-pass.md`: row 8 ✅ + date + clip note; geography row "Cave crag" → the final numbers (dome,
  mouth y ≈ 12750, chamber, `Cam_Cave`); Day 8 brief "Done" sentence; Day 8 log (deliverables, the 13-action table with
  request/response per action, actions per namespace, the regression + Day 8 smoke tables, collision read-backs, clip
  notes, carry-over ToDos); Day 9 brief (nav bounds deferred to Day 9 as its own brief already lists them; the crag's
  `MeshPartitionCollisionComponent` must contribute to the navmesh; the IFA-by-GUID result); Day 13 brief (add
  `day8_smoke.json`; `MeshPartition` now in the `.uproject`); Day 14 brief (`LS_CaveFly` waypoints, display rate);
  protocol paragraph "**Plugin-list restart** (Day 8)" with the observed `editor.restart` behaviour; claim-ledger rows
  (mesh terrain / 13 actions / boolean caves); registry rows (material, meshes, MPD, terrains + modifier hosts with WP
  packages, `Cam_Cave`, `LS_CaveFly`, files, screenshots, `Scripts/gen_crag_heightmap.py`).
- `Docs/challenge-game-pass-plan.md`: append this section as "# Day 8 execution plan" (+ an Outcome paragraph at the
  end); mark the Day 8 brief "→ see the Day 8 execution plan".
- Memory: `challenge-game-pass-sessions.md` (Day 8 done, next Day 9 = C++ cycle: `AChallengeAIController`, BT tasks,
  navmesh via async job incl. nav bounds, audio); `shovel-environment-quirks.md` (meshterrain param spellings, union-on-sheet
  behaviour, tunnel pivot rule, `import_heightmap_terrain` placement, `editor.restart` behaviour, IFA-by-GUID result,
  `MaterialFunctionCall` pin names).

## Steps (in order)

**0. Pre-flight + start protocol (licence/restart gate)** — `set_data_table_rows Day08 InProgress`, board row 🔄 (docs
at the end). Edit `Challenge.uproject` (two plugin entries). `editor.restart {}` → poll `http://127.0.0.1:9417/health`
(background loop, up to 6 min) → `ToolSearch` reload of `mcp__shovel__*` → `shovel_status` (licence `valid`, else
`shovel_reload_license` → still invalid → stop and tell the user) → grep the new log for `Mounting Engine plugin
MeshPartition` + no "missing modules" prompt (`dialogs` in any response) → wait for `=== Material stats ===` only if
the log shows a shader batch → warm-up PIE (`start_pie` → 5 s → `stop_pie`) → **Day 7 regression** `day7_smoke.json`
→ `poll_pie_smoke` → `scratchpad/summarize_smoke.py` → 12/12 (a miss of the release row = shader batch → wait, re-run
once). If `editor.restart` is refused/disabled: Python `unreal.SystemLibrary.quit_editor()` + detached `Start-Process`
(never a process-owning script), same polling.

**1. Pre-flight assets (off camera)** — `material.list_expression_classes {filter:"Function"}` → `create_material
M_RockTriplanar` → add one `MaterialFunctionCall` (`WorldAlignedTexture`) → `get_expression_pin_info` (input/output
names) → write `day8_material_spec.json` with the confirmed names → `build_material_graph {clear_existing:true}` →
`recompile_material` → `validate_material` (fallback: `MI_Rock030`). `create_pipe_network` → `get_mesh_bounds` →
pivot rule. `create_terrain_patch SM_CragShelf` → bounds. Host `python Scripts/gen_crag_heightmap.py`. `shovel_discover
editor {action_name:"run_pie_smoke"}` → confirm the `when` enum (`always`) for the smoke rows. `shovel_discover
meshterrain {action_name:"add_modifier"}` is already captured above.

**2. Foliage (time-box 10 min)** — Python: `descs = WorldPartitionBlueprintLibrary.get_actor_descs()`; GUIDs of
`InstancedFoliageActor` descs → `load_actors(guids)` → `foliage.get_instance_count` → if actors > 0:
`get_foliage_in_radius (12000, 13600) r 2200` (count) → `remove_foliage_in_radius` ×2 → count again →
`save_packages`. If the IFA still does not load: note it, continue (the smoke and the PIE captures show the pines).

**3. The take — all 13 actions on `CragTerrain`** (every request/response appended to `day8_meshterrain_calls.json`;
`unknown_params` → re-issue with the echoed spelling; `dialogs` watched):
1. `list_terrains` (expect 0).
2. `create_terrain {name:"CragTerrain", size_x:6000, size_y:5000, vertex_count_x:121, vertex_count_y:101, location:{x:12000,y:14000,z:-300}}` → `mesh.get_actor_info CragTerrain` (bounds: centred or cornered? if cornered, `move_actor` so the sheet spans x 9000..15000, y 11500..16500).
3. `create_definition {save_path:"/Game/Challenge/Terrain/MPD_Crag"}` → `set_terrain_definition {terrain:"CragTerrain", definition}`.
4. `add_modifier` union dome → `add_modifier` tessellate → `rebuild_terrain` → `move_camera`/`capture_viewport` (the bare dome).
5. `add_modifier` subtract `SM_CaveTunnel` (host per the pivot rule) → `add_modifier` subtract chamber → `rebuild_terrain` → capture the mouth.
6. `add_modifier` remesh (prio 4) → `add_modifier` noise (prio 5) → `rebuild_terrain`.
7. `list_modifiers {terrain:"CragTerrain"}` (ids, layers, priorities) → `set_modifier_priority {modifier:<noise>, priority:3.5}` → `set_modifier_params {modifier:<noise>, params:{Intensity:90}}` → `remove_modifier {modifier:<tessellate>}` → `rebuild_terrain` → `list_modifiers` again.
8. `set_definition_material {definition:"/Game/Challenge/Terrain/MPD_Crag", material:"/Game/Challenge/Materials/M_RockTriplanar", terrain:"CragTerrain"}`.
9. `import_heightmap_terrain {heightmap_file:"<abs>\\Saved\\Generated\\day8_scree_65.png", size_x:3000, size_y:3000, size_z:500, vertex_count_x:65, vertex_count_y:65}` → `list_terrains` (label, location) → `mesh.move_actor` to (14900, 15300, −60) → `set_terrain_definition MPD_Crag` (or `delete_actors` if it cannot be moved).
10. `convert_mesh_to_terrain {static_mesh:"/Game/Challenge/Terrain/SM_CragShelf", name:"ShelfTerrain", definition:"/Game/Challenge/Terrain/MPD_Crag", location:{x:10200,y:12300,z:-40}}` → `add_modifier {terrain:"ShelfTerrain", modifier_type:"noise", params:{Intensity:25}}` → `rebuild_terrain {terrain:"ShelfTerrain"}`.
11. `list_terrains` (3 terrains, definitions, modifier counts).
Then: Python loop → `bIsSpatiallyLoaded=false` + folder `Challenge/Terrain` on the terrains and every modifier host
(`list_modifiers` gives the labels) → `list_dirty_packages` → `save_packages` → `validate_map`, `list_errored_blueprints`.
If the union on the sheet produces garbage (no dome, inverted faces): `remove_modifier` it and switch to plan B —
`SM_CragDome` (Python GeometryScript: copy `/Engine/BasicShapes/Sphere`, `scale_mesh` (34, 26, 15), save to
`/Game/Challenge/Terrain/SM_CragDome`) → `convert_mesh_to_terrain` becomes the crag itself (closed solid, booleans are
well-defined) and `create_terrain` makes a 2400 × 1600 stone apron at the mouth instead.

**4. Collision proof (editor)** — `mesh.query_raycast {start:[12600,14000,2000], end:[12600,14000,-500]}` → hits
`CragTerrain` at Z ≈ 900–1100; `{start:[12000,13300,60], end:[12000,13300,900]}` → the tunnel ceiling ≈ 350–520;
`{start:[12000,13300,60], end:[12000,13300,-400]}` → the landscape ≈ −15 (the floor). If nothing hits the terrain:
Python `MeshPartitionCollisionComponent.is_collision_enabled()` / `set_collision_enabled(QUERY_AND_PHYSICS)` on the
sections, note it. Save `day8_terrain_probe.json`.

**5. `LS_CaveFly`** — `sequencer.create_sequence {name:"LS_CaveFly", path:"/Game/Challenge/Cinematics", duration:8,
camera_name:"Cam_Cave"}` → 5 × (`mesh.move_actor Cam_Cave {location, rotation}` → `add_keyframe {time}`) →
`add_camera_cut {camera_name:"Cam_Cave", time:0}` → `get_info` → `set_actor_uproperties Cam_Cave {bIsSpatiallyLoaded:false}`
→ `open_sequence` → `set_playback_position {frame: 4.5 s × display rate}` → `capture_viewport` → `day8_06` → `play` →
`stop` → `save_packages`.

**6. Editor captures** — `day8_01…03` (camera positions above; `rebuild_terrain` + a camera move first so Nanite/VSM
catch up), `list_dirty_packages` → `save_packages` → `validate_map` clean, `list_errored_blueprints` empty.

**7. Smoke** — `run_pie_smoke` with `day8_smoke.json` (below) → `poll_pie_smoke` → `summarize_smoke.py` → `ok:true`
→ report saved. If the walker never passes y 12750: read `pos` (stuck against the checkpoint post → waypoint offset;
against rock → the mouth is too narrow/low → `set_modifier_params` on the tunnel host (scale 1.2) or lower the dome
host Z; a pine in the tunnel → step 2 again or shift the tunnel path in X), re-run.

**8. End protocol** — `run_console_command "challenge.StartTag Cave"` → `start_pie` (leave running) →
`capture_viewport {include_hud:true}` → `day8_04` → Python `day8_probe_walk_cave.py` → ~8 s → `capture_viewport
{include_hud:true}` → `day8_05` (Manny under the rock ceiling) → `set_data_table_rows Day08 Done` + save. PIE stays at `Cave`.

**9. Docs + memory (§B).** **10.** Append this plan + Outcome to `Docs/challenge-game-pass-plan.md`.

## Material spec — `Saved/Generated/day8_material_spec.json` (pin names to be confirmed in step 1)
```json
{"asset_path":"/Game/Challenge/Materials/M_RockTriplanar","clear_existing":true,
 "graph_spec":{"nodes":[
  {"id":"TexColor","class":"TextureObject","props":{"Texture":"/Game/Imported/AmbientCG/Rock030_2K-JPG_Color"},"pos":[-900,-200]},
  {"id":"TexRough","class":"TextureObject","props":{"Texture":"/Game/Imported/AmbientCG/Rock030_2K-JPG_Roughness"},"pos":[-900,100]},
  {"id":"TexNormal","class":"TextureObject","props":{"Texture":"/Game/Imported/AmbientCG/Rock030_2K-JPG_NormalGL","SamplerType":"SAMPLERTYPE_Normal"},"pos":[-900,400]},
  {"id":"TileSize","class":"Constant","props":{"R":400.0},"pos":[-900,650]},
  {"id":"Contrast","class":"Constant","props":{"R":2.0},"pos":[-900,750]},
  {"id":"WAT_Color","class":"MaterialFunctionCall","props":{"MaterialFunction":"/Engine/Functions/Engine_MaterialFunctions01/Texturing/WorldAlignedTexture"},"pos":[-450,-200]},
  {"id":"WAT_Rough","class":"MaterialFunctionCall","props":{"MaterialFunction":"/Engine/Functions/Engine_MaterialFunctions01/Texturing/WorldAlignedTexture"},"pos":[-450,100]},
  {"id":"WAN","class":"MaterialFunctionCall","props":{"MaterialFunction":"/Engine/Functions/Engine_MaterialFunctions01/Texturing/WorldAlignedNormal"},"pos":[-450,400]}],
 "connections":[
  {"from":"TexColor","to":"WAT_Color","to_pin":"TextureObject"},{"from":"TileSize","to":"WAT_Color","to_pin":"TextureSize"},{"from":"Contrast","to":"WAT_Color","to_pin":"ProjectionTransitionContrast"},
  {"from":"TexRough","to":"WAT_Rough","to_pin":"TextureObject"},{"from":"TileSize","to":"WAT_Rough","to_pin":"TextureSize"},{"from":"Contrast","to":"WAT_Rough","to_pin":"ProjectionTransitionContrast"},
  {"from":"TexNormal","to":"WAN","to_pin":"TextureObject"},{"from":"TileSize","to":"WAN","to_pin":"TextureSize"},{"from":"Contrast","to":"WAN","to_pin":"ProjectionTransitionContrast"}],
 "outputs":[
  {"from":"WAT_Color","from_pin":"XYZTexture","to_property":"BaseColor"},
  {"from":"WAT_Rough","from_pin":"XYZTexture","to_property":"Roughness"},
  {"from":"WAN","from_pin":"XYZ Normal","to_property":"Normal"}]}}
```

## Smoke — `Saved/Generated/day8_smoke.json` (generated by `scratchpad/make_day8_smoke.py`)
```json
{"marker":"CHALLENGE_DAY8","duration":12,"sample_vars":[],"dispatch_interval":0.05,"strict_specs":true,
 "stages":{"pre_pie":{"console":["challenge.StartTag Cave"]}},
 "sample_spec":[
  {"name":"player_hp","source":"gas","root":"player_pawn","attribute":"ChallengeAttributeSet.Health"},
  {"name":"pos","source":"property","root":"player_pawn","path":"RootComponent.RelativeLocation"},
  {"name":"vel","source":"property","root":"player_pawn","path":"CharacterMovement.Velocity"}],
 "probe_scripts":[{"at_seconds":1.0,"python":"<WALK_CAVE>"},{"at_seconds":10.5,"python":"<STATE_PROBE>"}],
 "log_patterns":{"must_present":["CHALLENGE_WALK registered","CHALLENGE_CAVE inside=True"],"must_absent":["Respawned"]},
 "expect":[
  {"id":"spawned_at_cave_x_min","op":"gte","var":"pos.x","value":11700,"when":"initial"},
  {"id":"spawned_at_cave_x_max","op":"lte","var":"pos.x","value":12300,"when":"initial"},
  {"id":"spawned_at_cave_y_min","op":"gte","var":"pos.y","value":10300,"when":"initial"},
  {"id":"spawned_at_cave_y_max","op":"lte","var":"pos.y","value":10900,"when":"initial"},
  {"id":"full_hp_initial","op":"eq","var":"player_hp","value":100,"when":"initial"},
  {"id":"walked","op":"gt","var":"vel.len","value":50,"when":"ever"},
  {"id":"never_fell","op":"gt","var":"pos.z","value":-150,"when":"always"},
  {"id":"never_climbed","op":"lt","var":"pos.z","value":250,"when":"always"},
  {"id":"reached_mouth","op":"gt","var":"pos.y","value":12750,"when":"ever"},
  {"id":"inside_final","op":"gt","var":"pos.y","value":13000,"when":"final"},
  {"id":"hp_full_final","op":"eq","var":"player_hp","value":100,"when":"final"},
  {"id":"clean_log","op":"no_error"}]}
```
`<WALK_CAVE>` = the Day 7 walker with **waypoints** `[(12200, 11250), (12000, 12500), (12000, 13400)]` (advance at
< 120 cm, stop at the last, 9.5 s cutoff) — the first skirts the `Checkpoint_Cave` post at (12000, 11000).
`<STATE_PROBE>` = game-world line traces from the pawn: up +800 (ceiling), down −300 (floor); prints
`CHALLENGE_CAVE inside=<up hit and hit actor is CragTerrain> ceiling_dz=<> floor_z=<> pos=(x, y, z)`.
Timeline: spawn at (12000, 10600) → drop to the floor (≈ Z 66 root) → walk 1.0 s → post skirted ≈ 2 s → mouth (y 12750)
≈ 5.5 s → target (12000, 13400) ≈ 7 s → probe at 10.5 s under the tunnel ceiling.
`always` is used only if the schema lists it; otherwise `never_fell`/`never_climbed` become probe-computed min/max lines
(`CHALLENGE_CAVE minz=… maxz=…`) checked as `must_present` with the expected buckets.

## Verification (what "done" means)
- `shovel_status` licence `valid` after the restart; the new log mounts `MeshPartition` with the project entry; Day 7
  regression 12/12 before any terrain work.
- `list_terrains` → `CragTerrain` (MPD `MPD_Crag`, material `M_RockTriplanar`, modifiers union/subtract ×2/remesh/noise),
  `ScreeTerrain` (or the documented deletion), `ShelfTerrain`; **all 13 actions answered without error** (the calls
  file); every `add_modifier` with empty `unknown_params` after the spelling pass.
- Editor raycasts: dome roof hit ≥ Z 800 at (12600, 14000); tunnel ceiling hit above (12000, 13300); landscape floor
  below it. `validate_map` clean (6 PlayerStarts), no errored Blueprints, no dirty packages.
- `M_RockTriplanar` compiles (`validate_material` clean) and shows on the crag (screenshot, not the grid material).
- Day 8 smoke `ok:true` (all rows PASS, `CHALLENGE_CAVE inside=True`, no `Respawned`); PIE running at `Cave` with
  Manny inside the tunnel (`day8_05`); `LS_CaveFly` opens, scrubs and plays; `DT_GamePass` Day08 = Done.

## Risks / fallbacks
- **`editor.restart` refused or the editor never returns** → Python quit + detached `Start-Process`; the MCP server
  drop and the schema reload are expected; a licence lapse stops the day (protocol item 2).
- **Union on the open base sheet misbehaves** → plan B (`SM_CragDome` → `convert_mesh_to_terrain` is the crag,
  `create_terrain` is the apron); still 13 actions.
- **Param spelling** (`BooleanOp`/`boolean_op`, `TessellationLevel`, `target_edge_length`, `Intensity`) →
  `unknown_params` echo → re-issue; values `Union`/`Subtract`.
- **Tunnel pivot / placement** → bounds check before the Subtract; wrong place → `set_modifier_params`/`move_actor`
  on the host, or `remove_modifier` + re-add.
- **`import_heightmap_terrain` lands at the origin (no location param) and cannot be moved** → `delete_actors`,
  finding logged (the action was still exercised); **it must never be left over the ford**.
- **No editor collision on the MegaMesh** → Python `set_collision_enabled` on `MeshPartitionCollisionComponent`; PIE
  proves the walk regardless.
- **Nanite rebuild lag** → `rebuild_terrain` + camera move before captures; a stale viewport is not a failure.
- **Pines inside the dome/tunnel** (the IFA-by-GUID load fails) → the smoke decides for the tunnel; visual pines
  through the roof are documented (Day 6 ToDo 6 stays open) — shifting the tunnel path in X is the only cheap fix.
- **Dark interior** (Lumen, no light) → screenshots may be dim; acceptable for the proof; no lights added today.
- **WP dirty/unsaveable packages** after deletions → `save_level {force:true}` (Day 7); never relaunch mid-save.
- **Scope**: nav bounds/rebuild stay on Day 9 (its brief lists them; a 180 × 200 m auto-rebuild on the game thread
  today would only add risk); no C++, no `git add/commit`; `.md` only under `Docs/`.

**Outcome (2026-09-23)** — executed as planned with these deviations: (1) the editor had already been restarted once by
Shovel's self-update before the session's `editor.restart` (0.30.0 → 0.31.0; `save_packages` now needs `packages`);
(2) `create_terrain` left the base provider actor at the origin (the sheet sat over the ford) and `create_definition`
made a definition without build variants, so nothing existed in PIE until the provider was moved and the variants were
copied from `MPD_Default` — the Day 8 log's findings 1 and 2; (3) the union on the open sheet worked (plan B not
needed), with "cracks" warnings in the log; (4) `import_heightmap_terrain` landed at the origin and was moved, the
converted shelf was raised to Z 40; (5) the foliage actor loaded by GUID and 24 pines were cleared (19 via Shovel,
5 via the HISM); (6) the sequencer/cinematic captures were black, the chamber capture used the unlit view mode;
(7) the first Day 8 smoke passed its 12 rows without a cave — the ceiling-trace `must_present` line caught it; the
second run passed 12/12 with `inside=True`. Day 7 regression 12/12. PIE left at `Cave` inside the tunnel.

# Day 9 execution plan (session 2026-09-24, after Day 8)

> The full 14-day master plan (briefs + the Day 2–8 execution plans) lives in `Docs/challenge-game-pass-plan.md`.
> This file holds only the current day. After approval this section is appended to the Docs copy (step 10).

## Context

Day 9 is the calendar's **builder's note** (Sun 09-13, no media): Shovel speaks the MCP `tasks` extension for its
long-running jobs; the reply makes the point that a job that *failed* is `completed` with `isError:true`, while
`failed` is reserved for a protocol error. The board's build goal: **`AChallengeAIController` + BT tasks, navmesh via
an async job, audio foundation**, ending in PIE at `Camp`. The proof in this project: the navmesh rebuild of the
180 × 200 m nav bounds runs as `editor.rebuild_navigation` → `async_job_id` → `shovel_get_async_job` polls (every
poll recorded — the status vocabulary is the story), the C++ AI controller turns perception into blackboard keys, the
two C++ BT tasks drive a probe bandit that patrols, hears, sees, chases and hits Manny at the camp (a typed smoke, not
a screenshot), and the audio foundation (classes, submixes, attenuation, wind + river MetaSounds, a whoosh bound to
AI hearing) plays from the first frame. Nav bounds were deferred here from Day 8.

**Session-start facts (verified 2026-09-24, read-only)**
- The editor is still the Day 8 instance (pid 20392, up since 09-23 16:44; Shovel 0.31.0, 1696 actions, licence
  `valid` until 2026-10-15), PIE stopped, **30 dirty ghost `__ExternalActors__` packages** (no files on disk — Day 8
  finding 5; `save_packages` cannot save them). `UUnrealEdEngine::CloseEditor()` (what Python `quit_editor()` calls)
  goes straight to `RequestEngineExit` — no save prompt — so the ghosts die with the process. The project DLL dates
  from the Day 6 build (09-16 07:34): no C++ since.
- `validate_map`: compile clean, 6 PlayerStarts, `nav_built:false`, `nav_bounds_volumes:0`, `pie_ready:false` ("add
  `ai.add_nav_bounds_volume`, then build"); no `RecastNavMesh` yet (`get_navmesh_config` errors); nav system
  `bAutoCreateNavigationData:true`, one supported agent `Default` r 35 / h 144; `DefaultEngine.ini` has no navigation
  section.
- No project audio (`search_audio_assets "/Game/"` → 0). Shovel's `MonolithAudioRuntime` is a **Runtime** module and
  `Shovel` is enabled for all targets in `Challenge.uproject`, so `bind_sound_to_perception`'s asset user data is
  packaging-safe; its `UMonolithAudioPerceptionSubsystem` hooks `UAudioComponent::OnAudioPlayStateChangedNative` and
  fires `MakeNoise` for **owner-attached** components only (`PlaySoundAtLocation` is not covered).
- 5.8 API confirmed by `verify_symbols`: `UBTTask_SetKeyValueName` / `…Bool` / `…Vector` / `…Object` exist
  (`BehaviorTree/Tasks/BTTask_SetKeyValue.h`) → Day 11's spec vocabulary holds; `AAIController::RunBehaviorTree`,
  `UseBlackboard`, `SetGenericTeamId` (`TeamID` member), `UAIPerceptionComponent::ConfigureSense` / `SetDominantSense`,
  `FAIStimulus::WasSuccessfullySensed`, `UAISense::GetSenseID`, `UBTTaskNode::ExecuteTask`,
  `FBlackboardKeySelector::AddVectorFilter`, `UNavigationSystemV1::K2_GetRandomReachablePointInRadius`,
  `UGameplayStatics::SpawnSound2D` / `SpawnSoundAttached`, `UAudioComponent::FadeIn`. `UAISense_Hearing` does **not**
  drop a listener's own noises (the instigator only sets the team id) → the controller filters self / friendly stimuli.
  `ARecastNavMesh::bIsWorldPartitioned` exists (config, edit-conditioned on `bAllowWorldPartitionedNavMesh`).
- Existing hooks: `AChallengeCharacterBase` footstep timer (`MakeNoise 0.5` + `ReportNoiseEvent` "Footstep" r 1200
  every 0.4 s) and `PerformMeleeSweep` "Attack" noise r 2500; `AChallengePlayerCharacter.StimuliSource` registered for
  Sight + Hearing; `AChallengeEnemyCharacter` (`AutoPossessAI PlacedInWorldOrSpawned`, `DoMeleeAttack`,
  `GetNextPatrolPoint`, `PatrolPoints`) carries the `// ToDo Day 9`; `AChallengePlayerController` carries
  `// ToDo Day 9: AmbientMusic`; `BP_TrainingDummy` stays `AutoPossessAI Disabled` (the Day 4 smoke must stay 8/8).
- Shovel shapes: `ai.set_navmesh_config` has **no runtime-generation param** (agent / cell / tile only) →
  `RuntimeGeneration` goes through `editor.set_actor_uproperties`; `ai.add_nav_bounds_volume {location, extent,
  folder_path}`; `editor.rebuild_navigation {force_rebuild}` → `{async_job_id}` → `shovel_get_async_job {job_id}`;
  `ai.rebuild_navigation {save_after, timeout_seconds}` (sync fallback); `ai.get_navmesh_stats`, `get_nav_build_status`,
  `test_path {start, end}` (bool), `find_path`, `project_point_to_navigation`, `navigation_raycast`;
  `ai.create_blackboard {save_path}`, `batch_add_bb_keys {asset_path, keys:[{name, type, base_class?}]}`,
  `build_behavior_tree_from_spec {save_path, spec:{root:{node_class, children:[{node_class, properties, decorators?}]}},
  strict_mode}` (`FBlackboardKeySelector` props resolve by key name), `create_bt_from_template {save_path, template:
  "patrol"}`, `export_bt_spec`, `get_bt_node_properties`, `set_pawn_ai_controller_class {blueprint_path,
  controller_class}`; `audio.create_sound_class {asset_path, parent_class, properties}`, `create_sound_submix
  {asset_path, parent_submix}`, `create_sound_attenuation {asset_path, settings}`, `create_looping_ambient_metasound
  {asset_path, sound_wave, lfo_frequency, pitch_range}`, `create_oneshot_sfx {asset_path, sound_wave}`,
  `bind_sound_to_perception {asset_path, loudness, max_range, tag}`, `apply_audio_template {asset_paths, template:
  {sound_class, attenuation, submix, looping}}`; `ui.import_sound_from_bytes {destination, bytes_b64, format_hint:"wav",
  settings:{loop}, save}` (`create_test_wave` is sine-only); `mesh.spawn_actor {class_or_mesh:"AmbientSound", location,
  name, folder, properties:{"Component.Field"}}`; `run_pie_smoke`: `sample_spec {source:"blackboard", root:
  "actor:<substr>", key}` and `actor_setup:[{class, count, locations}]` (reported with `spawned_count`).

## Deliverables

### A. C++ (`Source/Challenge/`, one batch, C++23, `TObjectPtr<>`, private functions last, every `// ToDo` kept unless implemented)

| File | Class | Content |
|---|---|---|
| `AI/ChallengeAIController.h/.cpp` (new) | `AChallengeAIController : AAIController` | ctor: `SetPerceptionComponent(*CreateDefaultSubobject<UAIPerceptionComponent>("AIPerception"))`, `UAISenseConfig_Sight` (radius 2500, lose 3000, angle 70°, `DetectionByAffiliation` enemies + neutrals, MaxAge 5) + `UAISenseConfig_Hearing` (range 2500, enemies + neutrals, MaxAge 4) default subobjects (editable per BP in the Perception component), dominant sense Sight, `TeamId 2`. Props (EditDefaultsOnly): `TObjectPtr<UBehaviorTree> BehaviorTree` (default tree; the pawn's `BehaviorTree` wins), `FName TargetActorKey="TargetActor"`, `LastKnownLocationKey`, `NoiseLocationKey`, `HasNoiseKey="bHasNoise"`, `CanSeePlayerKey="bCanSeePlayer"`, `float LoseTargetDelay=4`, `uint8 TeamId=2`. `OnPossess` → `SetGenericTeamId`, tree = pawn override ?: default → `StartBehavior(tree)` (`UseBlackboard` from the tree's BB + `RunBehaviorTree`) + log `ChallengeAIController %s possessed %s, running %s`; `OnUnPossess` stops the brain; `BeginPlay` binds `PerceptionComponent->OnTargetPerceptionUpdated` → `HandleTargetPerceptionUpdated(AActor*, FAIStimulus)` (UFUNCTION): drop `Actor == GetPawn()` and Friendly attitude (`FGenericTeamId::GetAttitude(GetPawn(), Actor)`); Sight sensed → `TargetActor` (object), `bCanSeePlayer=true`, `LastKnownLocation`; sight lost → `bCanSeePlayer=false`, `LastKnownLocation=stimulus`, `LoseTargetDelay` timer → `ClearTarget()`; Hearing → `NoiseLocation`, `bHasNoise=true`, log `%s heard %s (tag %s) at …`. Public `BlueprintCallable`: `StartBehavior(UBehaviorTree*)`, `ClearTarget()`, `ClearNoise()`; `BlueprintPure`: `GetTargetActor()`, `CanSeeTarget()`, `HasNoise()` |
| `AI/BTTask_ChallengeNextPatrolPoint.h/.cpp` (new) | `UBTTask_ChallengeNextPatrolPoint : UBTTask_BlackboardBase` | `BlackboardKey` Vector filter (default `PatrolLocation`), optional `PatrolIndexKey` (Int filter, default `PatrolIndex`), `WanderRadius 800`; `ExecuteTask`: pawn `AChallengeEnemyCharacter` → `GetNextPatrolPoint()` → its location; no points → `K2_GetRandomReachablePointInRadius` around `GetHomeLocation()`; writes the vector (+ index) → Succeeded, else Failed; `GetStaticDescription` |
| `AI/BTTask_ChallengeMeleeAttack.h/.cpp` (new) | `UBTTask_ChallengeMeleeAttack : UBTTask_BlackboardBase` | `BlackboardKey` Object filter (default `TargetActor`), `bFaceTarget=true` (yaw the pawn at the target before the swing); `ExecuteTask`: `AChallengeEnemyCharacter::DoMeleeAttack()` → Succeeded; no enemy pawn / dead → Failed |
| `Characters/ChallengeEnemyCharacter.h/.cpp` | `AChallengeEnemyCharacter` | ctor `AIControllerClass = AChallengeAIController::StaticClass()`; `TObjectPtr<UBehaviorTree> BehaviorTree` (EditAnywhere, overrides the controller default); `HomeLocation` (Transient, set in `BeginPlay`) + `BlueprintPure GetHomeLocation()`; the Day 9 ToDo becomes a pointer comment (implemented) |
| `Core/ChallengePlayerController.h/.cpp` | `AChallengePlayerController` | `TObjectPtr<USoundBase> AmbientMusic`, `AmbientMusicVolume 0.5`, `AmbientMusicFadeIn 3` (EditDefaultsOnly, Category `Audio`); `UFUNCTION(BlueprintCallable) StartAmbientMusic()` (once: `SpawnSound2D(bAutoDestroy=false)` + `FadeIn`, log `AmbientMusic started: %s`) / `StopAmbientMusic(float FadeOut)`; `BlueprintPure IsAmbientMusicPlaying()`; `bAmbientMusicPlaying` (Transient, BlueprintReadOnly — the smoke samples it); `AmbientMusicComponent` (Transient); `OnPossess` → `StartAmbientMusic()`; the Day 9 ToDo removed (implemented) |
| `Characters/ChallengeCharacterBase.h/.cpp` | `AChallengeCharacterBase` | `TObjectPtr<USoundBase> AttackSound` (EditDefaultsOnly, `Challenge|Audio`); `PerformMeleeSweep` → `SpawnSoundAttached(AttackSound, GetRootComponent())` (owner-attached so the Shovel perception binding fires) before the existing `MakeNoise` |

`Build.cs`: `AIModule`, `NavigationSystem`, `GameplayTasks` are already public; `suggest_build_cs_deps` on the three
new `.cpp` files decides (expect nothing). `.uproject` / inis unchanged. `lint_header` on the four touched headers.

### B. Content (after the relaunch)
| Item | Details |
|---|---|
| Nav | `NavMeshBoundsVolume` centre (6000, 5000, 0) extent (9000, 10000, 1500), folder `Challenge/AI`, non-spatial; auto-created `RecastNavMesh-Default` → `RuntimeGeneration=Dynamic`, non-spatial; tiles built by the async job |
| `/Game/Challenge/AI/BB_Bandit` | keys `TargetActor` (Object/Actor), `LastKnownLocation`, `NoiseLocation`, `PatrolLocation` (Vector), `bHasNoise`, `bCanSeePlayer` (Bool), `PatrolIndex` (Int), `State` (Name) — the Day 11 list, created now because the controller writes them |
| `/Game/Challenge/AI/BT_ProbePatrol` | from spec (strict): Selector → **Chase/Melee** [`BTDecorator_Blackboard TargetActor IsSet abort Both`]: `SetKeyValueName State=Chase` → `MoveTo TargetActor r 150 track` → `SetKeyValueName State=Melee` → `BTTask_ChallengeMeleeAttack` → `Wait 2.0`; **Investigate** [`bHasNoise IsSet abort Both`]: `State=Investigate` → `MoveTo NoiseLocation r 100` → `Wait 1` → `SetKeyValueBool bHasNoise=false`; **Patrol**: `State=Patrol` → `BTTask_ChallengeNextPatrolPoint` (PatrolLocation / PatrolIndex) → `MoveTo PatrolLocation r 80` → `Wait 1 ± 0.5`; blackboard `BB_Bandit`; `validate` / `lint` / `generate_bt_diagram` clean |
| `/Game/Challenge/AI/BP_ProbeBandit` | parent `ChallengeEnemyCharacter`; Mesh `SKM_Quinn_Simple` + `ABP_Unarmed` (Day 4 pattern); CDO `BehaviorTree=BT_ProbePatrol`; `AIControllerClass` = `ChallengeAIController` (C++ default, read back); **never placed in the level** — spawned by the smoke's `actor_setup` and by the end protocol only (the Day 3–8 smokes at `Camp` must not meet a hostile) |
| Audio (`/Game/Challenge/Audio/`) | waves from `Scripts/gen_ambient_waves.py` (host Python, stdlib `wave`): `Waves/SW_WindLoop` (8 s brown noise with a slow swell, seamless loop), `Waves/SW_RiverLoop` (6 s filtered noise, loop), `Waves/SW_AttackWhoosh` (0.35 s burst, pitch-down) via `import_sound_from_bytes`; classes `Classes/SC_Master` → `SC_SFX` (→ `SC_Ambient`), `SC_Music`, `SC_Voice`; submixes `Submixes/Submix_Ambient`, `Submix_Music`; `ATT_Default` (sphere, inner 600, falloff 1900 → silent at 2500, NaturalSound); MetaSounds `MS_WindLoop` (`create_looping_ambient_metasound`, LFO 0.15, pitch 0.92–1.06), `MS_RiverLoop` (LFO 0.4, pitch 0.97–1.03), `MS_AttackWhoosh` (`create_oneshot_sfx`); templates: wind → `SC_Music` + `Submix_Music`; river → `SC_Ambient` + `ATT_Default` + `Submix_Ambient`; whoosh → `SC_SFX` + `ATT_Default`; `bind_sound_to_perception MS_AttackWhoosh {loudness 1, max_range 2500, tag "AttackSound"}` (`create_synthesized_tone` is skipped on purpose: an oscillator patch may never finish, and an attached component would drone) |
| Placement / CDOs | `Ambient_River` (`AmbientSound`, (0, 0, −250) at the ford, `MS_RiverLoop`, folder `Challenge/Audio`, non-spatial); `BP_ChallengePlayerController.AmbientMusic = MS_WindLoop`; `BP_ChallengeCharacter.AttackSound = MS_AttackWhoosh` (the dummy never attacks — left unset) |
| `DT_GamePass` | `Day09` `InProgress` at the start → `Done` at the end |
| Files (`Saved/Generated/`) | `day8_regression_report_<id>.json`, `day4_regression_report_<id>.json`, `day9_build_log.txt` (UBT tail + DLL time), `day9_nav_job.json` (**every** `shovel_get_async_job` poll, verbatim), `day9_nav_probe.json` (config read-backs, stats, `test_path` ×3, `find_path`, projections, the crag raycast), `day9_bt_template_export.json`, `day9_bt_probe_spec.json`, `day9_bt_probe_export.json`, `day9_bb_bandit.json`, `day9_audio_manifest.json` (assets, read-backs, the binding), `day9_wind_loop.wav`, `day9_river_loop.wav`, `day9_attack_whoosh.wav`, `day9_smoke.json`, `day9_probe_walk_camp.py`, `day9_probe_ai_state.py`, `day9_smoke_report_<id>.json`; `Scripts/gen_ambient_waves.py` |
| Screenshots (`Saved/Screenshots/Challenge/`) | `day9_01_navmesh_editor.png` (`show Navigation` in the level viewport, camera (6000, 5000, 9000) looking down at the bounds), `day9_02_navmesh_camp.png` (camera (−1500, −6500, 700) → (0, −4000, 0): the green mesh on the camp pad, flag toggled back afterwards), `day9_03_pie_camp.png` (PIE at `Camp`, HUD), `day9_04_pie_probe.png` (the probe bandit spawned 30 m east, camera turned toward it) |

### C. Docs / memory
- `Docs/challenge-game-pass.md`: row 9 ✅ + date; geography rows (Nav bounds ✅, `RecastNavMesh-Default`,
  `Ambient_River`); Day 9 brief "Done" pointer; Day 9 log (deliverables, the async-job table with every poll's
  status / progress fields, the regression + smoke tables, nav read-backs incl. the crag answer, BT mermaid, audio
  manifest, actions per namespace, clip notes n/a, carry-over ToDos); Day 10 brief (`project_point_to_navigation` as an
  option for `challenge_snap_to_ground`); Day 11 brief (`BB_Bandit` exists; `BTTask_SetKeyValueName` confirmed; the
  controller's key names / sight + hearing defaults / `TeamId 2` (so `set_ai_team` is optional); `AIControllerClass`
  defaults to `ChallengeAIController`; `BT_ProbePatrol` + its export as the spec reference; `BP_ProbeBandit` as the
  `BP_Bandit` pattern; PIE nav = Dynamic runtime generation); Day 12 brief (`SC_*`, `Submix_*`, `ATT_Default`,
  `AmbientMusic` on the PC → `Music_Campfire` ducks or replaces it; `AttackSound` slot on the character base);
  Day 13 brief (add `day9_smoke.json`; nav packages; `MonolithAudioRuntime` ships in the package — check
  `pipeline.release_readiness`); Day 14 brief (`actor_setup` spawn pattern for the chase shot); protocol paragraph
  "**C++ cycle with ghost packages** (Day 9)"; claim-ledger row 9 (job id + status vocabulary); registry rows.
- `Docs/challenge-game-pass-plan.md`: append this section as "# Day 9 execution plan" (+ an Outcome paragraph at the
  end); mark the Day 9 brief "→ see the Day 9 execution plan".
- Memory: `challenge-game-pass-sessions.md` (Day 9 done, next Day 10 = custom tools: `toolset.register` ×2, asset
  census, `audit_orphan_assets`, camp props; PIE at `Camp`); `shovel-environment-quirks.md` (Day 9 findings: the
  async-job shape, `set_navmesh_config` without runtime generation, the quit with ghost packages, `import_sound_from_bytes`,
  BT spec property spellings, the blackboard sample shape — whichever turn out true).

## Steps (in order)

**0. Start protocol** — `set_data_table_rows Day09 InProgress` + `save_packages [DT]`; **Day 8 regression**
`day8_smoke.json` → `poll_pie_smoke` → `scratchpad/summarize_smoke.py` → 12/12 + `CHALLENGE_CAVE inside=True`
(the previous day's smoke, before anything changes). Board row 🔄 (docs at the end).

**1. C++ batch** — write §A (Write tool per file), `source.lint_header` ×4, `suggest_build_cs_deps` ×3 → reconcile
`Build.cs`. Host `python Scripts/gen_ambient_waves.py` (no editor needed) and check the three WAVs with the stdlib
`wave` reader (rate, frames, duration).

**2. C++ cycle** (Day 6 path; `build_run` is unavailable once the editor quits)
1. `is_pie_active` false → `list_dirty_packages` (the 30 ghosts have no files — nothing to save; anything else → `save_packages`).
2. Python `import unreal; unreal.SystemLibrary.quit_editor()` (a transport error means it worked) → poll `Get-Process UnrealEditor` gone (≤ 90 s; fallback `CloseMainWindow()`; a process still alive after 3 min is reported to the user, not killed).
3. Delete stale `Binaries/Win64/UnrealEditor-Challenge*.patch_*`; `Engine\Build\BatchFiles\Build.bat ChallengeEditor Win64 Development -Project="<uproject>" -WaitMutex` (Day 6: 38 s; expect ~60–90 s) → `Result: Succeeded` + the DLL timestamp → `day9_build_log.txt`. Errors → fix → rebuild (editor stays down).
4. Relaunch **detached**: `Start-Process "C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe" -ArgumentList '"<uproject>"'` → poll `http://127.0.0.1:9417/health` (background loop, ≤ 6 min) → `ToolSearch` reload of `mcp__shovel__*` → `shovel_status` (licence `checking` → `valid` ~30 s; still invalid → `shovel_reload_license` → stop and tell the user) → `dialogs` empty (an autosave-restore dialog would show here) → `trigger_project_reindex` → `verify_symbols` [`AChallengeAIController::StartBehavior`, `UBTTask_ChallengeMeleeAttack::ExecuteTask`, `UBTTask_ChallengeNextPatrolPoint::ExecuteTask`, `AChallengePlayerController::StartAmbientMusic`] → `ai.list_bt_node_classes` lists both `BTTask_Challenge*` tasks.
5. Warm-up PIE (`start_pie` → 5 s → `stop_pie`); if the log shows a shader batch, wait for `=== Material stats ===`. **Day 4 regression** `day4_smoke.json` (8/8 — `PerformMeleeSweep` changed; `AttackSound` unset → silent) and **Day 8 regression** again (12/12).

**3. Nav — the async-job take** (every request / response into `day9_nav_probe.json`, every poll into `day9_nav_job.json`)
1. `ai.add_nav_bounds_volume {location:{x:6000,y:5000,z:0}, extent:{x:9000,y:10000,z:1500}, folder_path:"Challenge/AI"}` → `list_nav_bounds_volumes` → `mesh.get_level_actors` finds `RecastNavMesh-Default` (auto-created) → `set_actor_uproperties` `NavMeshBoundsVolume {bIsSpatiallyLoaded:false}` and `RecastNavMesh-Default {RuntimeGeneration:"Dynamic", bIsSpatiallyLoaded:false}` → `ai.get_navmesh_config` + Python read-back (`runtime_generation`, `is_world_partitioned`, tile / cell size).
2. `editor.rebuild_navigation {}` → `{async_job_id}` → `shovel_get_async_job {job_id}` every 5 s until terminal (cap 5 min); record `status` / `progress` / `message` / `result` verbatim (the `completed` + `isError` vs `failed` vocabulary is the day's headline). Fallback if the action returns no job or the job never terminates: `ai.rebuild_navigation {timeout_seconds:120, save_after:true}` and record the finding.
3. `ai.get_navmesh_stats` (tiles > 0), `get_nav_build_status`, `validate_map` (`nav_built:true`, `nav_tiles`, `pie_ready:true`). If `bIsWorldPartitioned` is true and the editor built 0 tiles: set it false (`set_actor_uproperties`) and rebuild (Dynamic runtime generation needs no chunk actors).
4. `ai.test_path` Camp (0, −4000, 0) → EnemyCamp (6000, 2500, −47), EnemyCamp → Cave (12000, 10600, −34), Camp → Cave; `find_path` Camp → EnemyCamp (length); `project_point_to_navigation` at the tunnel floor (12000, 13300, −16) and the dome centre (12600, 14000, −15); `navigation_raycast` (12000, 12750, −15) → (12600, 14000, −15) — records whether the editor navmesh knows the crag (preview sections) at all; at runtime Dynamic generation sees the PIE-compiled collision.
5. `list_dirty_packages` → `save_packages` (bounds volume + nav data external packages + the map) → `validate_map` again → captures `day9_01` / `day9_02` (`run_console_command "show Navigation"` in the editor viewport → capture → toggle back).

**4. Audio foundation** (every request / response into `day9_audio_manifest.json`)
1. `ui.import_sound_from_bytes` ×3 (base64 from the WAVs; loops flagged `settings:{loop:true}`) → `get_sound_wave_info` ×3 (rate, duration, looping). Fallback for a refused payload: Python `unreal.AssetImportTask`.
2. `create_sound_class` ×5 (parents as in §B) → `get_sound_class_hierarchy`; `create_sound_submix` ×2 → `get_submix_hierarchy`; `create_sound_attenuation ATT_Default {settings}` → `get_attenuation_settings` (confirm the field spellings: `bAttenuate`, `AttenuationShape`, `AttenuationShapeExtents`, `FalloffDistance`, `DistanceAlgorithm`; wrong ones → `set_attenuation_settings` with the echoed names).
3. `create_looping_ambient_metasound` ×2, `create_oneshot_sfx` → `validate_metasound` ×3 → `apply_audio_template` ×3 (class / attenuation / submix per §B) → `find_sounds_without_class` = 0 under `/Game/Challenge/Audio`.
4. `bind_sound_to_perception MS_AttackWhoosh` → `get_sound_perception_binding` → `list_perception_bound_sounds`.
5. `mesh.spawn_actor {class_or_mesh:"AmbientSound", location:[0,0,-250], name:"Ambient_River", folder:"Challenge/Audio", properties:{"AudioComponent.Sound":"/Game/Challenge/Audio/MS_RiverLoop", "bIsSpatiallyLoaded":false}}` (fallback: Python `spawn_actor_from_class` + `audio_component.set_sound`) → `get_actor_info`; `set_cdo_property` `BP_ChallengePlayerController.AmbientMusic` and `BP_ChallengeCharacter.AttackSound` → `compile_blueprint` ×2 → `get_cdo_properties` read-backs → `save_packages`.

**5. AI probe assets**
1. `create_blackboard BB_Bandit` → `batch_add_bb_keys` (8 keys) → `get_blackboard` → `day9_bb_bandit.json`.
2. `create_bt_from_template {template:"patrol", save_path:"/Game/Tests/Monolith/BT_Template_Patrol"}` → `export_bt_spec` → `day9_bt_template_export.json` (decorator / MoveTo / key-selector spellings). A non-strict dry build of one `BTTask_SetKeyValueName` node into `/Game/Tests/Monolith/BT_ProbeDry` → `get_bt_node_properties` (the value property's name) → `project.cleanup_generated_assets {dry_run:false}`.
3. `build_behavior_tree_from_spec {save_path:"/Game/Challenge/AI/BT_ProbePatrol", strict_mode:true, spec}` (spec per §B, saved as `day9_bt_probe_spec.json`) → `set_bt_blackboard BB_Bandit` if the spec has no blackboard field → `validate_behavior_tree`, `lint_behavior_tree`, `auto_arrange_bt`, `generate_bt_diagram`, `export_bt_spec` → `day9_bt_probe_export.json`. A node that does not resolve → `add_bt_node` / `add_bt_decorator` / `set_bt_node_property` with GUIDs from `get_bt_graph`.
4. `blueprint.create_blueprint BP_ProbeBandit {parent_class:"ChallengeEnemyCharacter"}` → `set_component_property Mesh SkeletalMeshAsset SKM_Quinn_Simple` → `set_anim_class ABP_Unarmed` → `set_cdo_property BehaviorTree` → `get_cdo_properties` (`AIControllerClass` = `ChallengeAIController` from C++; else `set_pawn_ai_controller_class`) → `compile_blueprint` → `save_packages` → `list_errored_blueprints` empty.
5. Live check before the smoke: plain `start_pie` at `Camp` → Python spawns one `BP_ProbeBandit` at (1500, −3600, 120) → 6 s → `ai.runtime_get_all_bb_values {actor:"ProbeBandit"}`, `runtime_get_bt_state`, `runtime_get_perceived_actors` → the key names and the object-key sample shape for the smoke → `stop_pie`.

**6. Smoke** — `run_pie_smoke` with `day9_smoke.json` (below) → `poll_pie_smoke` → `summarize_smoke.py` → `ok:true`.
Failure triage: `spawned_count 0` → class path; `bandit_vel` never > 50 → nav (tiles, `test_path` from the spawn point);
`sees` never true → the sight cone never met Manny (the Investigate branch should have turned it; check the hearing
line) → move the spawn to (1200, −3800) or add a second walker leg; `player_hp` untouched → melee radius / `MoveTo`
acceptable radius (150 → 120).

**7. End protocol** — `save_packages` → `validate_map` (`pie_ready:true`) → `list_errored_blueprints` →
`run_console_command "challenge.StartTag Camp"` → `start_pie` (leave running) → `capture_viewport {include_hud:true}` →
`day9_03` → Python spawns one `BP_ProbeBandit` at (3000, −4000, 120) (30 m east, outside the sight radius: it wanders
until the human walks over) → `pie.set_control_rotation` yaw 0 (look east) → 3 s → `day9_04` → Python read-back line
`CHALLENGE_AI_END state=… music=… river=…` → `set_data_table_rows Day09 Done` + `save_packages [DT]`. PIE stays at `Camp`.

**8. Docs + memory (§C).** **9.** Append this plan + Outcome to `Docs/challenge-game-pass-plan.md`.

## Smoke — `Saved/Generated/day9_smoke.json` (generated by `scratchpad/make_day9_smoke.py`)
```json
{"marker":"CHALLENGE_DAY9","duration":16,"sample_vars":[],"dispatch_interval":0.1,"strict_specs":true,"settle_timeout":20,
 "stages":{"pre_pie":{"console":["challenge.StartTag Camp"]}},
 "actor_setup":[{"class":"/Game/Challenge/AI/BP_ProbeBandit","count":1,"locations":[[1500,-3600,120]]}],
 "sample_spec":[
  {"name":"sees","source":"blackboard","root":"actor:ProbeBandit","key":"bCanSeePlayer"},
  {"name":"noise","source":"blackboard","root":"actor:ProbeBandit","key":"bHasNoise"},
  {"name":"state","source":"blackboard","root":"actor:ProbeBandit","key":"State"},
  {"name":"target","source":"blackboard","root":"actor:ProbeBandit","key":"TargetActor","required":false},
  {"name":"bandit_vel","source":"property","root":"actor:ProbeBandit","path":"CharacterMovement.Velocity"},
  {"name":"player_hp","source":"gas","root":"player_pawn","attribute":"ChallengeAttributeSet.Health"},
  {"name":"vel","source":"property","root":"player_pawn","path":"CharacterMovement.Velocity"},
  {"name":"music","source":"property","root":"player_controller","path":"bAmbientMusicPlaying"},
  {"name":"respawns","source":"property","root":"game_mode","path":"RespawnCount"}],
 "probe_scripts":[{"at_seconds":1.0,"python":"<WALK_CAMP>"},{"at_seconds":14.5,"python":"<AI_STATE_PROBE>"}],
 "log_patterns":{"must_present":["ChallengeAIController","AmbientMusic started","CHALLENGE_AI sees=True","melee sweep: 1 victim"],
                 "must_absent":["Respawned"],"observe_only":["heard Footstep","heard AttackSound"]},
 "expect":[
  {"id":"music_on_final","op":"eq","var":"music","value":true,"when":"final"},
  {"id":"patrol_first","op":"becomes_within","var":"state","value":"Patrol","seconds":4},
  {"id":"bandit_moved","op":"gt","var":"bandit_vel.len","value":50,"when":"ever"},
  {"id":"player_walked","op":"gt","var":"vel.len","value":50,"when":"ever"},
  {"id":"sees_within_10s","op":"becomes_true_within","var":"sees","seconds":10},
  {"id":"chase_ever","op":"eq","var":"state","value":"Chase","when":"ever"},
  {"id":"melee_ever","op":"eq","var":"state","value":"Melee","when":"ever"},
  {"id":"sees_before_chase","op":"before","var":"sees","event":"true","other_var":"state","other_event":"Chase","max_gap":2.0},
  {"id":"player_hit","op":"lt","var":"player_hp","value":100,"when":"ever"},
  {"id":"player_alive","op":"gte","var":"player_hp","value":50,"when":"always"},
  {"id":"no_respawn","op":"eq","var":"respawns","value":0,"when":"always"},
  {"id":"noise_heard","op":"eq","var":"noise","value":true,"when":"ever","severity":"warn"},
  {"id":"clean_log","op":"no_error"}]}
```
`<WALK_CAMP>` = the Day 8 slate-tick walker with one leg: `do_move(1, 0)` (east, toward the probe) for 1.2 s from
t = 1 s, then stop — footsteps for the hearing sense, a short displacement for `player_walked`, and Manny stands
still for the melee. `<AI_STATE_PROBE>` = `AIBlueprintHelperLibrary.get_blackboard(probe)` → prints
`CHALLENGE_AI sees=… target=… noise=… state=… hp=… music=… river_playing=…`. The `target` spec is `required:false`
until the live check in step 5.5 shows the object-key sample shape; a `target_set` row is added then.
Timeline: settle → spawn at (1500, −3600) 15.5 m from Manny; Patrol (wander r 800) from ~0.5 s; footsteps 1–2.2 s →
Investigate walks the probe toward Manny → its 70° cone meets him → `bCanSeePlayer` by ~6 s → Chase 15 m at 3 m/s →
Melee from ~9 s, 2 s cadence → HP 70–80 at 16 s.

## Verification (what "done" means)
- Day 8 regression 12/12 before and after the build; Day 4 regression 8/8 after the build; `verify_symbols` confirms
  the four new symbols; both `BTTask_Challenge*` classes listed by `list_bt_node_classes`.
- `day9_nav_job.json` holds a job id and a terminal status with the fields Shovel actually returns; `validate_map`
  `nav_built:true`, `nav_tiles > 0`, `pie_ready:true`; `test_path` Camp → EnemyCamp → Cave all true; the crag
  answer recorded either way.
- `BB_Bandit` 8 keys; `BT_ProbePatrol` validates + lints clean; `BP_ProbeBandit` compiles, `AIControllerClass`
  read back as `ChallengeAIController`.
- Audio: three waves imported with the right durations / loop flags, five classes + two submixes in the hierarchies,
  `ATT_Default` read-back matches, three MetaSounds validate, the whoosh's perception binding reads back,
  `Ambient_River` placed, both CDOs set.
- Day 9 smoke `ok:true` (all rows PASS; `CHALLENGE_AI sees=True`; `melee sweep: 1 victim`; no `Respawned`);
  `validate_map` clean; no errored Blueprints; PIE running at `Camp` with the HUD, the wind loop playing and the probe
  bandit wandering 30 m east (`day9_03`, `day9_04`); `DT_GamePass` Day09 = Done.

## Risks / fallbacks
- **Quit with 30 ghost packages** → `CloseEditor` skips the save prompt (verified in source); an autosave-restore
  dialog on relaunch would show in `dialogs` (Shovel auto-closes slow-task modals; anything else is reported to the
  user before continuing). Never `crash_restart_editor`, never a process-owning launch.
- **Build errors in the new AI classes** (delegate signature, `FAISenseAffiliationFilter` bitfields, key filters) →
  fix and rebuild while the editor is down; `verify_symbols` / `read_source` on the engine headers first.
- **Nav**: `editor.rebuild_navigation` may return no job → `ai.rebuild_navigation` sync + finding; a WP navmesh with
  0 editor tiles → `bIsWorldPartitioned=false` + rebuild; runtime Dynamic generation rebuilds at PIE start anyway
  (the smoke's `bandit_moved` row is the runtime proof). The nav data actor may be spatially loaded → non-spatial.
- **Perception never fires** → live check in step 5.5 (`runtime_get_perceived_actors`); affiliation (`DetectNeutrals`
  because the player has no team), `StimuliSource` registration, the 70° cone (Investigate turns the probe); last
  resort: `bDetectFriendlies` off but `TeamId 255` (no team) for the probe.
- **BT spec spellings** (`BTTask_SetKeyValueName` value property, decorator `OperationType` / `FlowAbortMode`,
  `bTrackMovingGoal`) → the template export + the dry build tell; strict mode refuses rather than saves a broken tree.
- **Blackboard sampling** (`actor:ProbeBandit` root resolving the pawn vs the controller, object-key shape) → the
  live check; `resolve_grace_seconds` 4 for the late-spawned probe; `strict_specs` keeps a wrong spec loud.
- **`import_sound_from_bytes` payload limit** (~470 kB base64 for the wind loop) → shorter loops (4 s) or Python
  `AssetImportTask`.
- **Melee cadence kills Manny** → `Wait 2.0`, 16 s, `player_alive gte 50` row; `must_absent Respawned`.
- **Scope**: no `BP_Bandit`, no camp, no `BT_Bandit` (Day 11); no music at the campfire (Day 12); no `git add/commit`;
  `.md` only under `Docs/`; the probe pawn never lives in the level.

**Outcome (2026-09-24)** — executed as planned with these deviations: (1) the first build failed on seven C4458
errors (a local named `Blackboard` shadows `AAIController::Blackboard`) — renamed, rebuilt in 30 s; (2) the quit with
36 ghost packages showed no prompt but the process lingered 12+ minutes after `Editor shut down` and was stopped by
force; (3) `create_bt_from_template` failed internally and `build_behavior_tree_from_spec` (spec vocabulary `type` /
`decorators:[{class}]`, not `node_class`) could not import the four `BTTask_SetKeyValueName.Value` names even in
strict mode — written afterwards with `set_bt_node_property`; (4) the smoke's `actor_setup` needs the `_C` class
path, the `before` op refuses value events, `AIBlueprintHelperLibrary` is `unreal.AIHelperLibrary` in Python and
`GameplayStatics` has no actor spawn; (5) from 07:22 every PIE frame took 333 ms (environmental — AI, audio and
navmesh generation ruled out), so the probe's `MoveTo` radius went 150 → 100 and its `MeleeRange` 200 → 300 before
the smoke passed (`pie_smoke_7_072749` 13/14 + the hearing warn-row); (6) the whoosh went through
`import_sound_from_bytes`, the two loops through `AssetImportTask` (payload size); `create_synthesized_tone` was not
used. Day 8 regression 12/12 before and after the build, Day 4 8/8 after. The async job record: `completed`,
`progress 1`, `result {success:true, build_time_s:0.56}`, 1197 tiles. PIE left at `Camp` with the probe bandit
patrolling 28 m east.

# Day 10 execution plan (session 2026-09-24, after Day 9)

## Context

Day 10 is the calendar's **Thread #2** (Mon 09-14, "38 skills, and why your context window survives them"). Two tweets
need proof in this project: **5/** "your AI writes the missing tool itself: a Python function that registers as a live,
schema-validated MCP tool in the same session. No rebuild. No editor restart. The toolbox grows itself." and **6/** "one
passthrough action that runs Python straight in the editor's environment". The board's build goal: `toolset.register`
two custom Python MCP tools (`challenge_snap_to_ground`, `challenge_gamepass_set_status`, persisted under
`Content/Python/ShovelToolsets/`), an asset census through `python.execute_script`, `shovel_reindex` +
`project.audit_orphan_assets`, bandit-camp props placed with the new tool at (6000, 6000); end in PIE at `Camp`.
The proof: both tools exist as files + in `toolset.list` + in `shovel_discover toolset` with their schemas, both are
used on camera (11 floating props seated by one call; the board row flipped by one call and visible on the in-game
Tab board), invalid calls are refused by the schema, and `toolset.reload` re-reads them from disk (the restart-free
persistence proof — Day 11's launch confirms the auto-reload).

**Session-start facts (verified 2026-09-24, read-only)**
- The editor is a **fresh instance** (pid 20872, started 10:02:23; the Day 9 instance was shut down cleanly at 07:54 —
  `LogExit: Editor shut down`, no crash: `crash_get_dump` shows only the 8-day-old Day 5 dump). `/health` ok, Shovel
  0.31.0, 1696 actions, licence `valid` until 2026-10-15. The 54 Day 9 ghost packages are gone with the restart.
- **The Claude-side Shovel MCP server is in editor-down mode**: only 13 proxy-local / on-disk tools are registered
  (`project_query`, `source_query`, `cppreflect_query`, `decision`, `network`, `risk`, `build_*`, `crash_*`,
  `profile_analyze`); `shovel_status`, `shovel_discover`, `editor_query`, `python_query`, `toolset_query`, `ai_query`,
  `mesh_query`, `blueprint_query` are **not** available in this session yet (ToolSearch finds nothing). Step 0 reconnects;
  if the live tools still do not appear, the user has to reconnect the `shovel` server (`/mcp`) — the only blocking step.
- Engine symbols confirmed by `source.verify_symbols` (5.8): `UDataTableFunctionLibrary::ExportDataTableToJSONString`,
  `FillDataTableFromJSONString`, `GetDataTableRowNames`, `GetDataTableColumnAsString` (+ `AddDataTableRow` /
  `RemoveDataTableRow`, CustomThunk — assumed not callable from Python), `UGameplayStatics::BreakHitResult` /
  `LoadGameFromSlot` / `SaveGameToSlot` / `CreateSaveGameObject`, `UKismetSystemLibrary::LineTraceSingle`,
  `AActor::GetActorBounds`, `UEditorAssetLibrary::SaveLoadedAsset`, `UNavigationSystemV1::ProjectPointToNavigation`.
  The character-placement skill reads a 5.7/5.8 Python `HitResult` with `hit.to_tuple()` (`[4]` location, `[9]` actor).
- **Built-ins that already snap** (skills sweep): `mesh.snap_to_surface {actor_names, direction?}` (trace + normal
  alignment), `mesh.settle_props {actor_names, seed?}`, `mesh.fill_volume {settle_to_support}`, `mesh.query_raycast
  {start, end, channel?}`, `ai.project_point_to_navigation`. So `challenge_snap_to_ground` has to fill a documented gap:
  seat the **bottom of the actor's bounds** (the built-in moves the pivot — recorded first, `day10_builtin_probe.json`),
  **ground-only** hits (landscape / Mesh Partition — other props, foliage and the river plane are skipped), a **point
  mode** that reports trace Z and navmesh Z together, a batch over an outliner folder with a per-actor report, one undo
  transaction. Typed DataTable writes exist too (`blueprint.set_data_table_rows`, `add_data_table_row` with enum names)
  → `challenge_gamepass_set_status` is the project-vocabulary verb: validates day / status, writes the row from Python,
  mirrors it into the save slot (the `// ToDo Day 10` in `ChallengeSaveGame.h`), reads back.
- `Content/Python/` does not exist yet (the register action creates `Content/Python/ShovelToolsets/`); `Scripts/` holds
  three generator scripts; no `Tests/`. The on-disk project index is stale (`project.get_stats`: 354 assets,
  `datatable_rows 0`) → `shovel_reindex` gives a before / after table.
- Toolset contract (skill): `@shovel_tool(name, description, params={name:{type, required?, description?, default?,
  enum?}})` on ONE function `fn(p: dict) → JSON`; `register {code, persist:true, overwrite:true}` (exactly one tool per
  call; helpers in the same `code` are allowed), `list`, `get_source {name}`, `reload`, `unregister {name, delete_file}`;
  the action is freeform → confirm with `shovel_discover {namespace:"toolset", action_name}`; runs sync on the game
  thread; Python cannot call Shovel actions (only `unreal.*`).
- Board widget rows (`UChallengeGamePassBoardWidget::Rebuild`): `RowsBox` child *i* = Day *i+1* (sorted), a
  HorizontalBox with cells `SizeBox(Day)`, `SizeBox(Date)`, `TextBlock(BuildGoal)`, `SizeBox(Status "NOW"/"DONE"/
  "BLOCKED"/"LOCKED")` → the smoke probe reads `RowsBox[9]` → child 3 → child 0 → `get_text()`. The board is opened
  with `pawn.do_toggle_board()` (Day 6 probe) and `pc.get_editor_property('BoardWidget')` exposes the widget.
- Day 9 carry-overs: 333 ms PIE frames (new instance — record `determinism.dt` on the first smoke), hearing untested
  (Day 11), nav pocket under the dome (Day 13).

## Deliverables

### A. Custom tools (`toolset.register`, `persist:true` → `Content/Python/ShovelToolsets/<name>.py`)

**A1. `challenge_snap_to_ground`** — the exact `code` string is written to `Saved/Generated/day10_toolset_snap.py`
first (Write tool), then passed to `register`.
| Param | Type | Default | Meaning |
|---|---|---|---|
| `actors` | array of strings | — | actor labels or names to snap |
| `folder` | string | — | snap every actor in this outliner folder (e.g. `Challenge/EnemyCamp`) |
| `point` | array `[x, y]` / `[x, y, z]` | — | query mode: report the ground under a point, move nothing |
| (one of the three is required) | | | |
| `mode` | enum `trace` / `navmesh` / `both` | `trace` | Visibility line trace from +`trace_height` down; navmesh = `NavigationSystemV1.project_point_to_navigation` (extent 50 × 50 × `trace_height`); `both` reports both, moves by trace |
| `seat` | enum `bounds_bottom` / `pivot` | `bounds_bottom` | put the bottom of `get_actor_bounds` on the ground (the gap vs `mesh.snap_to_surface`) |
| `ground_only` | bool | `true` | accept only hits on `Landscape*` / `LandscapeStreamingProxy` / `MeshPartition*` actors; any other hit actor joins the ignore list and the trace repeats (max 8 hops) |
| `offset_z` | number | `0` | added after seating |
| `align_to_normal` | bool | `false` | pitch / roll from the hit normal, yaw kept |
| `trace_height` | number | `5000` | |
| `dry_run` | bool | `false` | compute, do not move |
| `transaction` | bool | `true` | wrap the moves in `unreal.ScopedEditorTransaction` |
Body: resolve the actor set (`EditorActorSubsystem.get_all_level_actors()` matched by label / name / `get_folder_path()`);
per actor: bounds (`get_actor_bounds(False)` → origin, extent → bottom offset = `loc.z − (origin.z − extent.z)`), trace
(`SystemLibrary.line_trace_single(world, start, end, TRACE_TYPE_QUERY1, False, ignore=[batch…], DrawDebugTrace.NONE,
True)` → `to_tuple()` / `GameplayStatics.break_hit_result`), ground filter, optional nav projection, target
`z = ground_z + bottom_offset + offset_z`, `set_actor_location(new, False, False)` (+ `set_actor_rotation` when
aligning); return `{count, moved, skipped, mode, seat, results:[{label, name, class, before, ground_z, nav_z, hit_actor,
hit_class, is_ground, bounds_bottom_offset, after, delta_z, moved, reason}]}`; no match → raise with the labels seen.
The code sketch from the design pass is kept in `day10_toolset_snap.py`; every `unreal.*` call it relies on is probed in
step 1 before registering.

**A2. `challenge_gamepass_set_status`** — `Saved/Generated/day10_toolset_status.py` → `register`.
| Param | Type | Default | Meaning |
|---|---|---|---|
| `day` | integer 1..14 | required | row `Day%02d` |
| `status` | enum `Locked` / `InProgress` / `Done` / `Blocked` | required | `EChallengeDayStatus` name |
| `table` | string | `/Game/Challenge/Data/DT_GamePass` | |
| `save` | bool | `true` | `EditorAssetLibrary.save_loaded_asset(table)` |
| `mirror_to_save_slot` | bool | `true` | `ChallengeSlot` / user 0: `DayStatus[day−1] = enum index`, array grown to 14 from the table's current statuses; slot created (`create_save_game_object(unreal.ChallengeSaveGame)`) when absent |
| `dry_run` | bool | `false` | report `previous` / `new`, write nothing |
Body: load the table → `DataTableFunctionLibrary.export_data_table_to_json_string(table)` → `json.loads` → the row with
`Name == "Day%02d"` → `previous = row["Status"]` → set → **refuse before writing** unless the list still has 14 rows and
the row was found → `fill_data_table_from_json_string(table, json)` → verify `get_data_table_column_as_string(table,
"Status")[day−1]` → save → mirror → return `{day, row_name, previous, status, status_index, table_written, saved,
slot_mirrored, day_status, table}`. Fallback when the JSON export is not exposed to Python: rebuild the rows from
`get_data_table_row_names` + `get_data_table_column_as_string` for the six columns (`Day`, `Date`, `Post`, `BuildGoal`,
`Status`, `PlayerStartTag`). Safety net (design pass): `fill_data_table_from_json_string` empties the table before
importing, so (i) before the first live write the table is duplicated to `/Game/Challenge/Data/DT_GamePass_Backup`
(`EditorAssetLibrary.duplicate_asset`, deleted in step 7) and the export saved to `Saved/Generated/day10_dt_backup.json`,
(ii) a failed read-back re-fills the exported JSON (rollback) and raises, (iii) enum spellings are compared
prefix-/case-insensitively (`EChallengeDayStatus::Done` / `Done` / `In progress`). Last resort (the fill path is
broken): the board flip goes through typed `blueprint.set_data_table_rows`, the finding is recorded — the tool is never
allowed to leave the table empty.
After the tool works: `Source/Challenge/Save/ChallengeSaveGame.h` line 28 `// ToDo Day 10` → pointer comment
"written by the challenge_gamepass_set_status toolset (Day 10, `Content/Python/ShovelToolsets/`)" — a comment-only edit,
no build (the DLL does not change; the next UBT cycle compiles it in).

**Tool bodies (sketch — every call marked ⓟ is confirmed by the step-1 probe before `register`)**
```python
# challenge_snap_to_ground (helpers live in the same code string)
GROUND = ("Landscape", "MeshPartition")
def _trace(world, x, y, z, h, ignore, ground_only):            # → (loc, normal, actor) | None
    for _ in range(8):
        hit = unreal.SystemLibrary.line_trace_single(world, unreal.Vector(x, y, z + h), unreal.Vector(x, y, z - h),
              unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, ignore, unreal.DrawDebugTrace.NONE, True)
        b = unreal.GameplayStatics.break_hit_result(hit)        # ⓟ (blocking, overlap, time, dist, loc[4], impact, normal[6], …, actor[9], …)
        if not b[0]: return None
        loc, normal, actor = b[4], b[6], b[9]
        if not ground_only or any(k in actor.get_class().get_name() for k in GROUND): return loc, normal, actor
        ignore = list(ignore) + [actor]                          # a prop / foliage / the river plane → skip it, trace again
    return None
def _nav_z(world, x, y, z, h):                                   # ⓟ project_point_to_navigation(world, point, nav_data, filter, extent)
    r = unreal.NavigationSystemV1.project_point_to_navigation(world, unreal.Vector(x, y, z), None, None, unreal.Vector(50, 50, h))
    return r.z if r else None
# per actor: origin, ext = actor.get_actor_bounds(False) ⓟ; bottom = loc.z - (origin.z - ext.z) (0 when seat == "pivot")
#   new_z = ground.z + bottom + offset_z; actor.set_actor_location(Vector(x, y, new_z), False, False) ⓟ inside
#   unreal.ScopedEditorTransaction("challenge_snap_to_ground") ⓟ; align_to_normal → set_actor_rotation(make_rot_from_zx(normal, fwd)) ⓟ
# actors resolved from EditorActorSubsystem.get_all_level_actors() by get_actor_label() / get_name() / get_folder_path() ⓟ

# challenge_gamepass_set_status
STATUSES = ["Locked", "InProgress", "Done", "Blocked"]           # EChallengeDayStatus order = index = TArray<uint8> value
ok, text = unreal.DataTableFunctionLibrary.export_data_table_to_json_string(table)   # ⓟ return shape (bool, str)
rows = json.loads(text); row = next(r for r in rows if r.get("Name") == "Day%02d" % day)   # ⓟ "Name" key, "Status": "Done"
# refuse (raise) unless ok and len(rows) == 14 and row found; previous = row["Status"]; row["Status"] = status
# table.modify(); fill_data_table_from_json_string(table, json.dumps(rows)) ⓟ → read back get_data_table_column_as_string(table, "Status")[day-1]
# save_loaded_asset(table, False) ⓟ; slot: load_game_from_slot("ChallengeSlot", 0) or create_save_game_object(unreal.ChallengeSaveGame) ⓟ
#   arr = list(sg.get_editor_property("DayStatus")) grown to 14 from the Status column → arr[day-1] = STATUSES.index(status)
#   sg.set_editor_property("DayStatus", arr) ⓟ (unreal.Array(int) if a plain list is refused) → save_game_to_slot(sg, "ChallengeSlot", 0)
```

**A3. Passthrough census** — `python.execute_script` (the tweet-6 proof), body kept as `Scripts/UE/asset_census.py`:
`AssetRegistryHelpers.get_asset_registry().get_assets_by_path('/Game', recursive)` → per top folder (`/Game/Challenge/*`
per sub-folder, `/Game/Characters`, `/Game/Input`, `/Game/LevelPrototyping`, `/Game/Imported/*`, `/Game/Tests`,
`/Game/__ExternalActors__`, `/Game/__ExternalObjects__`): asset count by class, disk bytes (`/Game/…` →
`Content/….uasset|.umap` via `Paths.project_content_dir()`), and the referencer-less assets (`AssetRegistry.get_referencers`)
→ `Saved/Generated/day10_asset_census.json` + a markdown table for the log.

**A4. Index + audit** — `project.get_stats` (before) → `shovel_reindex` (check `status: reindex_started`) → poll
`get_stats` until `indexing:false` (≤ 3 min) → after (`assets`, `datatable_rows`, `BehaviorTree`, `BlackboardData`,
`MetaSoundSource`, `SoundWave`, `SoundClass` deltas) → `day10_index_stats.json`; `project.audit_orphan_assets` (schema
from `shovel_discover`) → `day10_orphan_audit.json`, reconciled with the census's referencer-less list. **Nothing is
deleted** — `BP_ProbeBandit`, `BT_ProbePatrol`, the LevelPrototyping pack and the imports are orphans by design; the
list goes to the Day 13 polish brief.

**A5. Bandit-camp props** (folder `Challenge/EnemyCamp`, `bIsSpatiallyLoaded:false`, LevelPrototyping meshes, all
spawned at **Z 600** so they float, then seated by ONE `challenge_snap_to_ground {folder:"Challenge/EnemyCamp",
mode:"both"}` call — the on-camera moment). The patrol line y = 6000, x 5400..6600 (Day 11) stays clear; the fence
has a 10 m gap in the middle for the approach from `PS_EnemyCamp` (6000, 2500).
| Label | Mesh | (x, y) | Rotation / scale |
|---|---|---|---|
| `Camp_FireRing` | `SM_Cylinder` | (6000, 6350) | scale (1.6, 1.6, 0.25), `MI_PrototypeGrid_TopDark` |
| `Camp_Log_W` / `Camp_Log_E` | `SM_Cylinder` | (5750, 6250) / (6250, 6250) | roll 90, yaw ±20, scale (0.3, 0.3, 1.8) |
| `Camp_Crate_1/2/3` | `SM_Cube` | (5300, 6650) / (5400, 6710) / (5320, 6790) | yaw 10 / 35 / −15, scale 0.8 / 0.7 / 0.6 |
| `Camp_Tent` | `SM_Ramp` | (6000, 6950) | yaw 180 (slope toward the fire), scale (2.5, 3.0, 1.8) |
| `Camp_Barrel_1/2` | `SM_Cylinder` | (6650, 6700) / (6740, 6640) | scale (0.5, 0.5, 0.9) |
| `Camp_Fence_W` / `Camp_Fence_E` | `SM_ChamferCube` | (5350, 5600) / (6650, 5600) | scale (3.0, 0.15, 0.6) |
Then `editor.rebuild_navigation {}` → `shovel_get_async_job` polls (async job #2 for the ledger, `day10_nav_job.json`)
→ `ai.project_point_to_navigation` at (5400, 6000) / (6000, 6000) / (6600, 6000) and `ai.test_path` (5400, 6000) →
(6600, 6000) + Camp → EnemyCamp still true. Pines inside r 900 of (6000, 6000) that intersect a prop are removed (Day 8
HISM pattern) — only if they do.

**A6. `DT_GamePass`** — `Day10` `InProgress` at the start (typed `set_data_table_rows`, the last typed board write),
`InProgress` again through the new tool (idempotent, `previous == status`), a `Blocked` → `InProgress` round trip
for the read-back table, `Done` at the end through the tool.

### B. Verification runs
- **Day 9 regression** `day9_smoke.json` (14 rows; 13/14 + `noise_heard` warn expected) on the fresh instance;
  `determinism.dt` recorded (28 ms expected; 333 ms → the Day 9 finding-6 checklist: `get_viewport_info`, `t.MaxFPS`,
  `r.VSync`, RDP session state, before blaming anything).
- **Smoke A** `day10_smoke_camp.json` (marker `CHALLENGE_DAY10A`, 8 s, `StartTag Camp`, the save slot is kept — it
  carries the mirror): probe 1.5 s `pawn.do_toggle_board()`; probe 3 s prints `CHALLENGE_BOARD visible=True rows=14
  day10=NOW` (from `RowsBox[9]`) and `CHALLENGE_SLOT len=14 day10=1` (`load_game_from_slot('ChallengeSlot', 0)
  .get_editor_property('DayStatus')`); probe 4 s closes the board; walker east 4.5–5.5 s. Rows: `music_on_final`,
  `player_hp eq 100 always`, `vel.len gt 50 ever`, `respawns eq 0 always`, `must_present` [`CHALLENGE_BOARD … day10=NOW`,
  `CHALLENGE_SLOT len=14 day10=1`, `GamePassBoard built: 14 rows`], `must_absent` [`Respawned`], `no_error`.
- **Smoke B** `day10_smoke_enemycamp.json` (marker `CHALLENGE_DAY10B`, 10 s, `StartTag EnemyCamp`): probe 1 s traces
  down from every `Camp_*` actor's bounds bottom (ignoring itself) and prints `CHALLENGE_PROPS n=11 seated=11
  max_gap=… min_gap=…` (seated = |gap| ≤ 3 cm) and `CHALLENGE_NAV patrol_ok=3/3` (`project_point_to_navigation` on the
  patrol line in the PIE world = Dynamic runtime navmesh); walker north 1.5–5 s (Day 8 pattern: sample `pos` =
  `player_pawn` `RootComponent.RelativeLocation` → `pos.y gt 3200 final`, `vel.len gt 50 ever`); `player_hp eq 100
  always`; `must_present` [`seated=11`, `patrol_ok=3/3`]; `no_error`.
- Screenshots (`Saved/Screenshots/Challenge/`): `day10_01_props_floating.png` (editor camera (6000, 4700, 900) →
  `look_at` (6000, 6400, 100)), `day10_02_props_seated.png` (same camera after the tool), `day10_03_pie_enemycamp.png`
  (PIE at `EnemyCamp`, `set_control_rotation` yaw 90 — the camp 35 m north), `day10_04_pie_camp_board.png` (PIE at
  `Camp`, HUD, Tab board open — Day 10 DONE), `day10_05_pie_camp.png` (board closed; PIE stays running).

### C. Files (`Saved/Generated/` unless noted)
`day9_regression_report_<id>.json`, `day10_python_probe.json` (step 1 dry runs), `day10_toolset_snap.py`,
`day10_toolset_status.py`, `day10_toolset_list.json` (`toolset.list` + both `shovel_discover` schemas + `get_source`
read-backs + `reload`), `day10_builtin_probe.json`, `day10_snap_result.json`, `day10_status_calls.json` (every tool
call incl. the two refused ones + `get_data_table_rows` read-backs), `day10_dt_backup.json` (the export before the first
write), `day10_asset_census.json`, `day10_index_stats.json`, `day10_orphan_audit.json`, `day10_props.json` (spawn
manifest + `get_actor_info` read-backs), `day10_nav_job.json`, `day10_smoke_camp.json`, `day10_smoke_enemycamp.json`,
`day10_probe_board.py`, `day10_probe_props.py`, `day10_probe_walk_north.py`, `day10_smoke_report_<id>.json` ×2;
`Scripts/UE/asset_census.py`; `Content/Python/ShovelToolsets/{challenge_snap_to_ground,challenge_gamepass_set_status}.py`
(written by Shovel).

### D. Docs / memory
- `Docs/challenge-game-pass.md`: row 10 ✅ + date; geography row "Bandit camp props" (11 actors, the fence gap, the
  patrol line clear, ground Z at (6000, 6000)); Day 10 brief "Done" pointer; **Since Day 10** notes — Day 11 (props exist:
  keep the TargetPoints on y 6000; `challenge_snap_to_ground {point}` for the bandits' spawn Z; the tools auto-reload at
  launch → `toolset.list` is the first call = the persistence proof; the board flips go through
  `challenge_gamepass_set_status` from now on), Day 12 (`challenge_snap_to_ground` for `NPC_Ranger` / the concept board),
  Day 13 (`Content/Python/ShovelToolsets/*.py` vs the cook — check `pipeline.release_readiness`; the orphan list as the
  cleanup candidates; add both Day 10 smokes to the suite), Day 14 (the seated props in the chase shot); protocol
  paragraph "**Custom tools** (Day 10)"; Day 10 log (deliverables, how it went, actions per namespace, the built-in vs
  custom table, the census table, the index before / after table, the async-job #2 table, both smoke tables, carry-over
  findings); claim-ledger row 10 (files + `toolset.list` + the discover schemas); registry rows.
- `Docs/challenge-game-pass-plan.md`: append this section as "# Day 10 execution plan" + Outcome; Day 10 brief pointer.
- Memory: `challenge-game-pass-sessions.md` (Day 10 done; next Day 11 = `BP_Bandit`, `GA_BanditStrike`, `BT_Bandit`
  from spec, `AIC_Bandit`, TargetPoints + 3 bandits at the camp, PIE at `EnemyCamp`; the two tools), `shovel-environment-
  quirks.md` (Day 10 findings), `MEMORY.md` hooks.

## Steps (in order)

**0. Reconnect + start protocol** — ToolSearch reload of `shovel_status` / `shovel_discover` / `toolset_query` /
`editor_query` / `python_query` / `ai_query` / `mesh_query` / `blueprint_query` / `project_query` / `foliage_query` /
`pie_query` / `shovel_get_async_job` / `shovel_reindex`; still missing → tell the user to reconnect `shovel` in `/mcp`
and wait. `shovel_status` (0.31.0, licence valid, `server_running`) → `shovel_discover` for `toolset` (`register`, `list`,
`get_source`, `reload`), `project.audit_orphan_assets`, `mesh.snap_to_surface`, `mesh.spawn_actor`, `mesh.get_actor_info`,
`editor.rebuild_navigation`, `foliage` (instances in radius) → `list_dirty_packages` (expect 0) → `set_data_table_rows
Day10 InProgress` + `save_packages [DT]` → **Day 9 regression** → `summarize_smoke.py` → 13/14 + warn, `determinism.dt`.

**1. Passthrough dry runs** (`python.execute_script` ×3, results → `day10_python_probe.json`): (a) the `HitResult`
shape (`to_tuple()` index map, attribute access, `break_hit_result`), a Visibility trace at (6000, 6000, 3000) → the
ground Z + hit actor class, `project_point_to_navigation` there, `get_actor_bounds` on `Checkpoint_EnemyCamp`,
`unreal.ScopedEditorTransaction`, `EditorActorSubsystem` label / folder lookups; (b) `export_data_table_to_json_string
(DT_GamePass)` → the JSON shape (row `Name`, `Status` spelling) → a no-change `fill_data_table_from_json_string` round
trip → `get_data_table_rows` unchanged, `get_data_table_column_as_string(DT, "Status")`; (c) `load_game_from_slot
('ChallengeSlot', 0)` → `DayStatus` today, `unreal.ChallengeSaveGame` exposure, `unreal.Array(int)` assignment.

**2. Register** — Write `day10_toolset_snap.py` → `toolset.register {code, persist:true}` → `shovel_discover
{namespace:"toolset", action_name:"challenge_snap_to_ground"}` → `toolset.list` → Bash `ls Content/Python/ShovelToolsets`
→ `challenge_snap_to_ground {point:[6000, 6000], mode:"both"}` (query mode: ground Z + nav Z). Write
`day10_toolset_status.py` → `register` → discover → `{day:10, status:"InProgress", dry_run:true}` → `{day:10,
status:"InProgress"}` → `{day:10, status:"Blocked"}` → `{day:10, status:"InProgress"}` → `blueprint.get_data_table_rows
{row_name:"Day10"}` after each + the slot's `DayStatus` → the two refusals `{day:15}` and `{status:"Finished"}` →
`day10_status_calls.json`; `get_source` ×2 → `day10_toolset_list.json`.

**3. Built-in comparison** — `mesh.spawn_actor Probe_Cube` (`SM_Cube`, (6000, 5200, 600), folder `Challenge/EnemyCamp`)
→ `get_actor_info` (bounds) → `mesh.snap_to_surface {actor_names:["Probe_Cube"]}` → `get_actor_info` (where did the
pivot / the bounds bottom land?) → lift back to Z 600 → `challenge_snap_to_ground {actors:["Probe_Cube"]}` →
`get_actor_info` → `day10_builtin_probe.json` → delete the probe.

**4. Props** — `mesh.spawn_actor` ×11 (§A5) → `day10_props.json` → camera + `day10_01` → `challenge_snap_to_ground
{folder:"Challenge/EnemyCamp", mode:"both"}` → `day10_snap_result.json` → `day10_02` → `get_actor_info` ×3 spot checks
→ foliage check → `editor.rebuild_navigation {}` → polls → `day10_nav_job.json` → nav projections + `test_path` ×2
→ `list_dirty_packages` → `save_packages` (the props' external packages + the nav data + the map).

**5. Census + index** (§A3, §A4) → `day10_asset_census.json`, `day10_index_stats.json`, `day10_orphan_audit.json`;
`Scripts/UE/asset_census.py` saved.

**6. Smokes** — A then B (§B) → `poll_pie_smoke` → `summarize_smoke.py` → both `ok:true`; then `toolset.reload` →
`toolset.list` (both persisted tools back) → appended to `day10_toolset_list.json`.

**7. End protocol** — `save_packages` → `validate_map` (`pie_ready`, `nav_built`) → `list_errored_blueprints` →
`challenge.StartTag EnemyCamp` → `start_pie` → `set_control_rotation` yaw 90 → `day10_03` → `stop_pie` →
`challenge_gamepass_set_status {day:10, status:"Done"}` (+ read-back) → `challenge.StartTag Camp` → `start_pie` →
Python `do_toggle_board()` → `capture_viewport {include_hud:true}` `day10_04` → toggle back → `day10_05`; PIE stays.

**8. Docs + memory (§D).** **9.** Append this plan + Outcome to `Docs/challenge-game-pass-plan.md`.

## Verification (what "done" means)
- `toolset.list` shows both tools `persisted:true`; both files exist under `Content/Python/ShovelToolsets/`;
  `shovel_discover` returns each tool's param schema; `toolset.reload` brings both back; the two invalid calls are
  refused with schema errors.
- `challenge_snap_to_ground`: query mode returns ground + nav Z at (6000, 6000); all 11 props seated (|gap| ≤ 3 cm,
  `is_ground:true`, report saved); the built-in comparison recorded; navmesh rebuilt as async job #2; the patrol line
  projects and paths; Camp → EnemyCamp still reachable.
- `challenge_gamepass_set_status`: Day10 InProgress → Blocked → InProgress → Done with `get_data_table_rows` read-backs,
  `ChallengeSlot.sav` `DayStatus[9]` mirrors each write, the Tab board shows Day 10 NOW (smoke A) and DONE (`day10_04`).
- Census JSON + table; index after `shovel_reindex` counts the Day 9 assets (`datatable_rows` > 0); orphan audit saved,
  nothing deleted.
- Day 9 regression 13/14 + warn; smokes A and B `ok:true`; `validate_map` clean; no errored Blueprints; PIE running at
  `Camp` with the HUD; `DT_GamePass` Day10 = Done.

## Risks / fallbacks
- **Live tools never register in this session** → blocking; the user reconnects the server. Nothing else needs a restart
  (no C++ today; the header edit is a comment).
- **`toolset` namespace missing** (authoring disabled in Project Settings → Shovel → Modules) → report; a restart would
  be needed — the user decides.
- **`register` param vocabulary** (`array` / `object` types unsupported) → `actors` as a comma-separated string, `point`
  as `"x,y"`; the discover output decides.
- **`export_data_table_to_json_string` not exposed** → the column-rebuild fallback; **fill fails** → the tool refuses
  with the backup saved, typed `set_data_table_rows` does the board flip, finding recorded.
- **HitResult reading** → the step-1 probe settles `to_tuple()` vs `break_hit_result` (index map printed with types),
  whether a miss returns `None` or a struct with `blocking_hit=false`, the World Partition landscape's hit class
  (`LandscapeStreamingProxy`), `set_actor_location` returning a HitResult (read the location back), and whether
  `register` accepts `params=PARAMS` or needs the dict inline in the decorator; the landscape blocks Visibility (the
  boulder rolled on it on Day 7); `ground_only` keeps foliage / props / the river plane out. The crag's editor sections
  are "Missing" (Day 8) — a trace there may pass through; `mode:"navmesh"` is the fallback, irrelevant at the camp.
- **333 ms frames persist** → the finding-6 checklist, smokes stay probe-based (not frame-sensitive).
- **Foliage disagreement** (Day 8 finding 8) → remove pines only where a prop intersects one; otherwise leave them.
- **Scope**: no `BP_Bandit` / `BT_Bandit` (Day 11), no UBT cycle, no `git add/commit`, `.md` only under `Docs/`, no
  deletions from the orphan audit, the probe bandit stays runtime-only.

**Outcome (2026-09-24)** — executed as planned with these deviations: (1) the live tools only came back after the
user's `/mcp` reconnect (the server had booted in editor-down mode with the fresh editor; ToolSearch reloads never
refreshed it); (2) the three passthrough dry runs rewrote the tool sketches before registering — `HitResult` is
`to_tuple()`-only (no attributes, no `break_hit_result`), a miss is `None`, `k2_project_point_to_navigation` does not
exist and `project_point_to_navigation` echoes the query point on failure, `TRACE_TYPE_QUERY1` is deprecated,
`DateTime.utc_now` is missing; (3) the DataTable backup first ran while the regression PIE was still up
(`EditorAssetLibrary.load_asset` → None in play mode) and was re-taken; (4) the status tool's `enum` is not enforced by
the validator (both invalid calls were refused by the tool body; a missing `day` by the validator); (5) the built-in
`mesh.snap_to_surface` floats the base-pivot probe cube 50 cm (pivot = hit + half-height), the custom tool seats the
bounds bottom — the logs (−15) and fences (−30) show the same gap in the folder run; (6) smoke A's board probe was
swallowed by the harness's `.py`-token path heuristic (comment fixed, re-run 7/7); smoke B's walker stopped on the
`Checkpoint_EnemyCamp` pillar (angled to (6500, 3600), re-run 6/6); (7) `shovel_reindex` is incremental only and
`datatable_rows` stayed 0; the orphan audit's cursor overlaps and includes every plugin root — nothing deleted;
(8) foliage: 0 instances loaded near the camp in the editor, so no pine was removed. Day 9 regression 13/14 + warn at
29 ms frames. Async job #2 `job_50716656-4bbc-1014-962d-4c872a744386` completed in 0.26 s. PIE left at `Camp`,
`DT_GamePass` Day10 = Done through the tool, `DayStatus[9]` = 2. (9) `capture_viewport {include_hud:true}` at
1280×720 cropped the composited board — `day10_04` / `day10_05` were captured at the native 2529×2742.

# Day 11 execution plan (session 2026-09-24, after Day 10)

## Context

Day 11 is the calendar's **Tue 09-15 — Game AI** post: *"Give this enemy a patrol → investigate noise → chase → melee
behaviour tree." … 230 actions … Then it plays the game to check the enemy fights back.* The board's build goal:
`BT_Bandit` from spec (patrol → investigate → chase → melee), perception, the bandit camp, PIE proof; end in PIE at
`EnemyCamp`. Assets only — no C++ today (the controller, the two BT tasks, `BB_Bandit`, the navmesh and the camp props
exist since Days 9–10). The proof: the tree is built by ONE `build_behavior_tree_from_spec` call from a JSON spec, the
enemy is a real Blueprint (`BP_Bandit`, red Manny, its own controller `AIC_Bandit`, its own ability `GA_BanditStrike`),
three of them live at the camp, and a typed smoke shows the blackboard going Patrol → Investigate (a reported noise) →
Chase → Melee while the player's HP drops in −10 steps (the ability's effect, not the fallback sweep) and the player's
own melee hurts the bandit back.

**Session-start facts (verified 2026-09-24, read-only)**
- The editor is still the Day 10 instance (pid 20872), PIE stopped, 43 ghost dirty packages, licence valid until
  2026-10-15, Shovel 0.31.0 / 1698 actions; `toolset.list` shows both custom tools `persisted:true` (in memory since
  their Day 10 registration — **not** a launch proof). The Claude-side MCP server is live (all namespaces loaded).
- **User decision: restart the editor first** (`editor.restart {}`) so the auto-reload of `Content/Python/ShovelToolsets/`
  is actually observed at launch; it also drops the 43 ghosts. Day 8 precedent: the editor relaunched itself, `/health`
  answered with a new pid in ~31 s and the MCP server reconnected on its own (reload the tool schemas via ToolSearch).
  If the live namespaces do not come back within ~3 min the user has to reconnect `shovel` in `/mcp` (Day 10 finding 5).
- Foundation in place: `AChallengeAIController` (native perception: sight 2500 / lose 3000 / 70° / max age 5, hearing
  2500 / max age 4, enemies + neutrals; writes `TargetActor`, `bCanSeePlayer`, `LastKnownLocation`, `NoiseLocation`,
  `bHasNoise`; `LoseTargetDelay` 4 s; runs the pawn's `BehaviorTree`, else its own `BehaviorTree`; logs
  `ChallengeAIController <name> possessed <pawn> (team 2), running <tree>` / ` sees ` / `lost sight` / `heard tag <tag>`);
  `AChallengeEnemyCharacter` (`TeamId 2`, `BehaviorTree`, `MeleeRange 200` / `MeleeRadius 70` / `MeleeDamage 10`,
  `PatrolPoints` (`EditInstanceOnly` TArray<AActor*>), `DoMeleeAttack` = `TryActivateAbilitiesByTag(Ability.Attack.Melee)`
  else the plain sweep, `GetNextPatrolPoint` cycles the valid points, `AIControllerClass = ChallengeAIController`,
  `AutoPossessAI PlacedInWorldOrSpawned`, mesh offset (0, 0, −96) yaw −90 in the ctor); `UBTTask_ChallengeNextPatrolPoint`
  (Vector key, `PatrolIndexKey`, `WanderRadius 800` around home when no points); `UBTTask_ChallengeMeleeAttack` (Object
  key, `bFaceTarget`); `UChallengeMeleeAbility` (`DamageEffect`, `Range 300`, `Radius 80`, `Damage 25`; parent of
  `GA_MeleeAttack`); `GE_Damage_Bandit` (Instant, Health −10, `Effect.Damage`, unused so far); `BB_Bandit` (9 keys);
  `BT_ProbePatrol` + runtime-only `BP_ProbeBandit` (SKM_Quinn_Simple, `MeleeRange 300`, data-only BP: the mesh is the
  inherited `Mesh` component) = the working pattern; `MS_AttackWhoosh` is bound to hearing (loudness 1, range 2500).
- Player: `SKM_Manny_Simple` + `ABP_Unarmed` (`/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed`), `GA_MeleeAttack`
  (cost 10 stamina, `GE_Damage_Melee` −25), public `do_move` / `do_attack`; `FootstepMaxRange 1200`.
- `M_Mannequin` exposes the vector parameter `Paint Tint`; `MI_Manny_01_New` (parent `M_Mannequin`, Manny textures,
  tint 0.92 grey) is the right parent for `MI_Bandit_Red`.
- Camp geometry (Day 10): props `Camp_*` in folder `Challenge/EnemyCamp`; fences on y 5600 with the gap x 5650–6350;
  fire ring (6000, 6350); tent ramp (6000, 6950) spanning y ≈ 6800–7100; barrels (6650, 6700) / (6740, 6640); crates
  around (5300–5400, 6650–6790); ground −23.4 at the centre, nav −18.2 / −16.3 / −16.3 on the patrol line y 6000
  (x 5400 / 6000 / 6600); `PS_EnemyCamp` (6000, 2500, 153) yaw 90; the `Checkpoint_EnemyCamp` pillar at (6000, 3000)
  (walkers aim at (6500, 3600), Day 10). Foliage is unloaded in the editor (WP) — pines only show in PIE.
- Action schemas confirmed: `ai.set_ai_controller_bt {asset_path, bt_path, bb_path?}`, `set_pawn_ai_controller_class
  {blueprint_path, controller_class}`, `configure_sight_sense {asset_path, radius, lose_radius, peripheral_angle,
  affiliation{enemies,neutrals,friendlies}, max_age, …}` / `configure_hearing_sense {asset_path, range, affiliation,
  max_age}` ("creates if absent" — the C++ ctor already made both configs → check for duplicates), `set_ai_team
  {asset_path, team_id}`, `validate_perception_setup` / `validate_ai_controller` / `get_ai_controller` /
  `get_perception_config {asset_path}`, `batch_validate_ai_assets {path_filter | asset_paths}`, `generate_bt_diagram
  {asset_path, format:"mermaid"}`, `add_bt_service` / `add_bt_decorator {asset_path, node_id, *_class, properties}`,
  `set_bt_node_property {asset_path, node_id, property_name, value}`, `runtime_report_noise {location, loudness,
  instigator, tag}` (PIE), `runtime_get_all_bb_values {actor}`, `runtime_get_perceived_actors {actor, sense_filter}`,
  `runtime_check_perception {observer_actor, target_actor}`, `get_ai_actors {class_filter}`; `material.
  create_material_instance {asset_path, parent_material, vector_parameters{name:{R,G,B,A}}}`, `set_instance_parameter`;
  `gas.build_ability_from_spec {save_path, spec{parent_class, instancing_policy, net_execution_policy, tags{…}}}`,
  `grant_ability_to_pawn {pawn_bp_path, ability_class_path}` (Day 4: refused `StartupAbilities` — retry once, fall back);
  `blueprint.create_blueprint {save_path, parent_class}`, `set_component_property {asset_path, component_name:"Mesh",
  property_name, value}`, `set_anim_class {bp_path, component:"Mesh", anim_bp_path}`, `set_cdo_property`;
  `mesh.spawn_actor {class_or_mesh:"TargetPoint", location, name, folder, properties}`, `place_blueprint_actor
  {blueprint, location, rotation, label, folder, properties}`; `editor.set_actor_uproperties {actor_name, properties}`
  (arrays of object refs — untested; Python fallback). BT node classes available: `BTDecorator_IsAtLocation`,
  `BTDecorator_Blackboard`, `BTService_DefaultFocus`, `BTTask_RotateToFaceBBEntry`, `BTTask_MoveTo`, `BTTask_Wait`,
  `BTTask_SetKeyValueName/Bool`, `BTTask_ChallengeMeleeAttack`, `BTTask_ChallengeNextPatrolPoint`.
- Git: `Scripts/UE/__pycache__/asset_census.cpython-313.pyc` is staged (`A`) from the user's Day 10 commit prep — not
  touched today (no `git add/commit`); worth a `git rm --cached` + a `__pycache__/` ignore line, the user's call.

## Deliverables

### A. Assets (`/Game/Challenge/…`)

| Asset | How | Key values |
|---|---|---|
| `AI/MI_Bandit_Red` | `material.create_material_instance {parent_material:"/Game/Characters/Mannequins/Materials/Manny/MI_Manny_01_New", vector_parameters:{"Paint Tint":{R:0.55,G:0.07,B:0.05,A:1}}}` → `set_instance_parameter MetalPaintRoughness 0.35` (the on-camera tweak) → `get_instance_parameters` read-back | red Manny; if it renders white in the viewport → Python `MaterialEditingLibrary.update_material_instance` (Day 3 finding) |
| `GAS/Abilities/GA_BanditStrike` | `gas.build_ability_from_spec {spec:{parent_class:"ChallengeMeleeAbility", instancing_policy:"InstancedPerActor", net_execution_policy:"LocalPredicted", tags:{AbilityTags:["Ability.Attack.Melee"], ActivationBlockedTags:["State.Dead"]}}}` → `blueprint.set_cdo_property DamageEffect "/Game/Challenge/GAS/Effects/GE_Damage_Bandit.GE_Damage_Bandit_C"`, `Range 250` → save → `gas.get_ability_info` | no cost effect (bandits do not spend stamina); Range 250 / Radius 80 covers the MoveTo stop distance (≤ 190 centre-to-centre) with margin at 3 fps |
| `AI/BP_Bandit` | `blueprint.create_blueprint {parent_class:"ChallengeEnemyCharacter"}` → `set_component_property Mesh SkeletalMeshAsset "/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"` → `set_anim_class {component:"Mesh", anim_bp_path:".../ABP_Unarmed"}` → `set_component_property Mesh OverrideMaterials "(/Game/Challenge/AI/MI_Bandit_Red.MI_Bandit_Red)"` → `gas.grant_ability_to_pawn` (fallback `set_component_property AbilitySystemComponent StartupAbilities "(\"/Game/Challenge/GAS/Abilities/GA_BanditStrike.GA_BanditStrike_C\")"`) → CDO `BehaviorTree BT_Bandit`, `MeleeDamage 5`, `MeleeRange 250`, `AttackSound MS_AttackWhoosh` → `compile_blueprint` → save → `get_cdo_properties` read-back | `MeleeDamage 5` is deliberate: a −10 hit in PIE proves the ability path (`GE_Damage_Bandit`), a −5 hit would expose the fallback sweep |
| `AI/BT_Bandit` | spec written to `Saved/Generated/day11_bt_bandit_spec.json` first → non-strict dry build to `/Game/Tests/Monolith/BT_Bandit_Dry` (property-name warnings, Day 9 pattern) → fix → `ai.build_behavior_tree_from_spec {save_path:"/Game/Challenge/AI/BT_Bandit", strict_mode:true}` → `get_bt_graph` → 4× `set_bt_node_property {property_name:"Value", value:"(DefaultValue=<State>)"}` (Day 9 finding 2) → `validate_behavior_tree`, `lint_behavior_tree`, `auto_arrange_bt`, `export_bt_spec` → `day11_bt_bandit_export.json`, `generate_bt_diagram` ascii + mermaid → `project.cleanup_generated_assets {paths:[dry]}` | tree below |
| `AI/AIC_Bandit` | `blueprint.create_blueprint {parent_class:"ChallengeAIController"}` → `ai.set_ai_controller_bt {bt_path:BT_Bandit, bb_path:BB_Bandit}` (read back `get_cdo_properties`; if the C++ `BehaviorTree` is untouched → `set_cdo_property BehaviorTree`) → `get_perception_config` (baseline from the C++ ctor) → `configure_sight_sense {radius:2500, lose_radius:3000, peripheral_angle:70, affiliation:{enemies:true, neutrals:true, friendlies:false}, max_age:5}` + `configure_hearing_sense {range:2500, affiliation, max_age:4}` → `get_perception_config` again (a duplicate config → `remove_sense` the extra, finding) → `set_ai_team 2` → `validate_perception_setup`, `validate_ai_controller` → `ai.set_pawn_ai_controller_class {blueprint_path:BP_Bandit, controller_class:"/Game/Challenge/AI/AIC_Bandit"}` → `BP_Bandit` read-back `AIControllerClass = AIC_Bandit_C` | the same numbers as the C++ defaults — the calls are the "230 actions" proof, not a behaviour change |

**`BT_Bandit` spec** (vocabulary from `day9_bt_probe_spec.json`: `type` / `name` / `properties` / `decorators:[{class,
properties}]` / `services:[{class, properties}]` / `blackboard_path`; key selectors as plain strings; numbers and bools
import, Name values do not):
```
Selector "Bandit root"  (blackboard_path /Game/Challenge/AI/BB_Bandit)
├─ Sequence "Melee"       decorators: BTDecorator_Blackboard {TargetActor, Set, FlowAbortMode Both, NotifyObserver OnValueChange}
│                                     BTDecorator_IsAtLocation {BlackboardKey TargetActor, AcceptableRadius 200}   (no abort mode — the class allows none)
│                         services:   BTService_DefaultFocus {BlackboardKey TargetActor}
│   SetKeyValueName State=Melee → BTTask_RotateToFaceBBEntry {TargetActor, Precision 10} → BTTask_ChallengeMeleeAttack {TargetActor, bFaceTarget} → Wait 1.2
├─ Sequence "Chase"       decorators: BTDecorator_Blackboard {TargetActor, Set, Both}      services: DefaultFocus {TargetActor}
│   State=Chase → BTTask_MoveTo {TargetActor, AcceptableRadius 120, bTrackMovingGoal, bObserveBlackboardValue}
├─ Sequence "Investigate" decorators: BTDecorator_Blackboard {bHasNoise, Set, Both}
│   State=Investigate → MoveTo {NoiseLocation, 100} → Wait 2 → SetKeyValueBool {bHasNoise, false}
└─ Sequence "Patrol"
    State=Patrol → BTTask_ChallengeNextPatrolPoint {PatrolLocation, PatrolIndexKey PatrolIndex, WanderRadius 800} → MoveTo {PatrolLocation, 80} → Wait 1.5 ± 0.5
```
Flow: Chase's MoveTo ends when within 120 (+ agent radii) → the sequence succeeds → the root re-evaluates → Melee's
`IsAtLocation` (200 + radii) is true → Melee loops (attack every ~1.5 s) until the target steps out (→ Chase) or is
cleared after `LoseTargetDelay` (→ Investigate / Patrol). Fallback if `IsAtLocation` never turns true with an Actor key:
fold Melee into the Chase sequence (the Day 9 probe shape) — `State` still goes Chase → Melee.

### B. Level (folder `Challenge/EnemyCamp`, everything `bIsSpatiallyLoaded:false`)
- Ground: `challenge_snap_to_ground {point:[x, y], mode:"both"}` ×7 for the spots below → `ground_z` / `nav_z` (the
  Day 10 tool on camera; recorded in `day11_camp.json`).
- TargetPoints via `mesh.spawn_actor {class_or_mesh:"TargetPoint"}` at `nav_z`: `TP_Patrol_W` (5400, 6000), `TP_Patrol_E`
  (6600, 6000), `TP_Tent` (6000, 6700), `TP_Barrels` (6650, 6450).
- Bandits via `mesh.place_blueprint_actor` at `ground_z + 97` (capsule half-height 96): `Bandit_1` (5400, 6000) yaw 0
  → `PatrolPoints [TP_Patrol_W, TP_Patrol_E]` (the patrol line); `Bandit_2` (6000, 6700) yaw −90 → `[TP_Tent]` (a guard —
  one point = stand there, the tree idles on MoveTo-already-there + Wait); `Bandit_3` (6650, 6450) yaw −90 →
  `[TP_Barrels]`. `PatrolPoints` written with `editor.set_actor_uproperties {properties:{PatrolPoints:[<full object
  paths>]}}` (finding either way), fallback Python `actor.set_editor_property('patrol_points', [tp…])`; read back by
  Python. Editor capture `day11_01_camp_editor.png` (camera (6000, 4700, 900), rotation (−25, 90, 0) — three red bandits
  among the props).
- Pines: checked in the first PIE (Day 10 ToDo 7); a pine intersecting a bandit spot or the patrol line → load the
  foliage actor by GUID + `HISM.remove_instance` (Day 8 pattern) — only if it does.
- `list_dirty_packages` → `save_packages` (7 external actor packages + the BP/AI assets if still dirty).
- Why only Bandit_1 fights in the smoke: the probe noise at (5800, 4200) with `max_range 2000` reaches Bandit_1 anywhere
  on the patrol line (≤ 1970 cm) but not the guards (2508 / 2405 cm); the player at (6481, 3559) after the walk is
  ≥ 2900 cm from both guards (sight 2500, whoosh 2500, footsteps 1200) — the guards hold the camp, one bandit chases.
  Three bandits at once would kill Manny (3 × −10 per 1.5 s) before the 16 s smoke ends.

### C. Verification runs
- **Regressions** on the fresh instance (before the bandits exist): Day 9 `day9_smoke.json` (14 rows; the AI controller +
  probe bandit; 13/14 + `noise_heard` warn expected; `determinism.dt` recorded) and Day 10 B `day10_smoke_enemycamp.json`
  (6 rows; props seated, patrol line projects). Reports → `day9_regression_report_<id>.json`,
  `day10_regression_report_<id>.json` via `Saved/Generated/summarize_smoke.py`.
- **Live check** (plain PIE, `challenge.StartTag EnemyCamp`; the on-camera "then it plays the game" beat): `ai.get_ai_actors`
  (3 bandits, controllers `AIC_Bandit_C_*`), `search_logs "running BT_Bandit"`, `runtime_get_all_bb_values Bandit_1`
  (State Patrol, PatrolIndex cycling), `runtime_get_bt_state`, `ai.runtime_report_noise {location:{x:5800,y:4200,z:0},
  loudness:1, instigator:<player pawn>, tag:"Probe"}` → `runtime_get_all_bb_values` (bHasNoise true, State Investigate,
  log `heard tag Probe`) → `runtime_get_perceived_actors {sense_filter:"Hearing"}` → the pawn walks north (Python
  `do_move` walker, Day 10 script) → `runtime_check_perception {observer:"Bandit_1", target: player}` (Sight) →
  `runtime_get_all_bb_values` (Chase, then Melee) → HUD HP −10 steps → `capture_viewport {include_hud:true}` at native
  size: `day11_02_pie_investigate.png` (Bandit_1 walking toward the noise) and `day11_03_pie_melee.png` (adjacent, HP < 100)
  → Python `do_attack()` ×2 → `gas.get_attribute_value` / BB dump shows the bandit's Health < 100 → `stop_pie`.
  Everything → `day11_live_check.json` (timestamps of possess / heard / sees / Chase / Melee / first hit).
- **Smoke** `day11_smoke.json` (marker `CHALLENGE_DAY11`, 16 s, `settle_timeout 20`, `strict_specs`, `stages.pre_pie.console
  ["challenge.StartTag EnemyCamp"]`, save slot kept):
  - `sample_spec`: BB on `actor:Bandit_1` → `state` (`State`), `sees` (`bCanSeePlayer`), `noise` (`bHasNoise`), `target`
    (`TargetActor`, required:false); `bandit_vel` property `CharacterMovement.Velocity`; `bandit_hp` gas
    `ChallengeAttributeSet.Health`; `state2` BB `actor:Bandit_2` `State`; `player_hp` gas / `vel` / `pos`
    (`RootComponent.RelativeLocation`) on `player_pawn`; `respawns` `game_mode.RespawnCount`.
  - probes: 1.0 s noise (`unreal.AISense_Hearing.report_noise_event(w, Vector(5800, 4200, 0), 1.0, player, 2000.0,
    'Probe')`, fallback `player.make_noise(1.0, player, loc, 2000.0, 'Probe')` — the step-1 probe settles which exists);
    1.5 s walker to (6500, 3600) for 3.5 s (the Day 10 script, no `.py` token); 9.5 s duel (every 1.6 s: a 0.35 s
    `do_move` nudge toward Bandit_1 so the pawn faces it, then `do_attack()`; 4 swings; prints `CHALLENGE_DUEL swing n
    dist=…`); 15.5 s AI state line `CHALLENGE_AI sees=… target=… noise=… state=… state2=… state3=… dist=… bandit_hp=… hp=…
    controller=…` (Day 9 probe extended to all three bandits).
  - `log_patterns`: must_present [`running BT_Bandit`, `heard tag Probe`, `CHALLENGE_AI sees=`, `melee sweep: 1 victim`];
    must_absent [`Respawned`]; observe_only [` sees BP_ChallengeCharacter`, `lost sight`, `CHALLENGE_DUEL`, `AIC_Bandit`].
  - `expect`: `patrol_first` state becomes_within Patrol 4 s · `noise_heard` noise becomes_true_within 3 s ·
    `investigate_within_4s` state becomes_within Investigate 4 s · `bandit_moved` bandit_vel.len gt 50 ever ·
    `player_walked` vel.len gt 50 ever · `sees_within_10s` sees becomes_true_within 10 s · `chase_within_11s` state
    becomes_within Chase 11 s · `target_is_player` target contains "ChallengeCharacter" ever (warn) · `melee_within_14s`
    state becomes_within Melee 14 s · `player_hit` player_hp lt 100 ever · `hit_is_ability` player_hp neq 95 always (a
    −5 fallback hit would show 95) · `player_alive` player_hp gte 30 always · `bandit_hit` bandit_hp lt 100 ever (warn —
    depends on the duel facing) · `guard_holds` state2 neq Chase always + `guard_final` state2 eq Patrol final (warn) ·
    `no_respawn` respawns eq 0 always · `clean_log` no_error. The `before` op refuses value events (Day 9 finding 3) →
    the sees → Chase gap ("aggro inside 2 s") is read from the two `first_true_t` values and recorded.
  - Timeline sanity: noise at 1.0 → Investigate ≈ 1.1; Bandit_1 (300 cm/s) reaches sight range of the walking player at
    ≈ 4–6 s (cone 70°, the player ahead-right of its path) → Chase → adjacent at ≈ 8–9 s → Melee hits at ≈ 9.3 / 10.9 /
    12.5 / 14.1 / 15.7 → HP ≈ 50 at the end; the duel's 4 × −25 can kill Bandit_1 (100 HP) by ≈ 14.8 s.
- Screenshots (`Saved/Screenshots/Challenge/`): `day11_01_camp_editor.png`, `day11_02_pie_investigate.png`,
  `day11_03_pie_melee.png`, `day11_04_pie_enemycamp.png` (end protocol: PIE at `EnemyCamp`, HUD, yaw 90, native size).

### D. Files (`Saved/Generated/` unless noted)
`day9_regression_report_<id>.json`, `day10_regression_report_<id>.json`, `day11_launch_proof.json` (`toolset.list` +
`shovel_discover toolset` + the launch log lines after the restart, pid before / after), `day11_python_probe.json`
(step 1), `day11_bt_bandit_spec.json`, `day11_bt_bandit_dry.json` (the non-strict warnings), `day11_bt_bandit_export.json`
(+ node ids, ascii + mermaid), `day11_assets.json` (every asset call + read-back: MI parameters, `get_ability_info`,
`BP_Bandit` CDO subset, `get_ai_controller`, `get_perception_config` before / after, validators), `day11_camp.json`
(point queries, TargetPoints, bandits, `PatrolPoints` read-back, foliage check, saves), `day11_live_check.json`,
`day11_smoke.json`, `day11_probe_noise.py`, `day11_probe_walk.py`, `day11_probe_duel.py`, `day11_probe_ai_state.py`,
`day11_smoke_report_<id>.json` (×N runs).

### E. Docs / memory
- `Docs/challenge-game-pass.md`: board row 11 ✅ + date; geography row "Bandit camp AI (11)" (TargetPoints, the three
  bandits, who hears / sees what from where); Day 11 brief "Done" pointer; **Since Day 11** notes — Day 12 (bandits are
  hostile to `NPC_Ranger`? no: team-less non-pawns are not stimuli sources; the camp is 9 km from the campfire), Day 13
  (add `day11_smoke.json` to the suite; `batch_validate_ai_assets` result; the Day 10 smoke B walker ends 24 m from
  `TP_Patrol_E` — Bandit_1 may aggro it, make `player_unhurt` a warn row or shorten the walk; polish: a dead bandit stays
  upright and its tree keeps running (no death anim / ragdoll / `State.Dead` decorator) — `OnDeath` override in
  `BP_Bandit` or a C++ `StopBehavior` on death), Day 14 (the chase shot: `Bandit_1` + `Cam_Chase`; `runtime_report_noise`
  pulls it out of the camp on cue); protocol paragraph "**Game AI** (Day 11)" (how a bandit is wired: pawn tree wins,
  `PatrolPoints` per instance, hearing test via `runtime_report_noise`, the −10 vs −5 proof); Day 11 log (deliverables,
  how it went, actions per namespace, the launch-proof table, the BT mermaid diagram, the live-check timeline table, the
  regression + smoke tables with `first_true_t`, clip notes, carry-over findings); claim-ledger row 11 ("230 game-AI
  actions, enemy fights back"); registry rows (assets, level actors with their WP package GUIDs, spec + smoke files,
  screenshots).
- `Docs/challenge-game-pass-plan.md`: Day 11 brief pointer; append this section as "# Day 11 execution plan" + Outcome.
- Memory: `challenge-game-pass-sessions.md` (Day 11 done; next Day 12 = Blender concept render, rigged NPC, TTS voice,
  synthesized SFX + music, PIE at `Campfire`; needs Blender open with the MCP addon), `shovel-environment-quirks.md`
  (Day 11 findings bullet), `MEMORY.md` hooks.

## Steps (in order)

**0. Restart + start protocol** — `editor.restart {}` → poll `shovel_status` until a new pid answers (≤ 3 min; Day 8:
31 s) → ToolSearch reload of the live tools → **`toolset.list`** (2 tools `persisted:true` with NO register call this
session = the launch proof) + `shovel_discover {namespace:"toolset"}` + `editor.search_logs "ShovelToolsets"` →
`day11_launch_proof.json` → `list_dirty_packages` (expect 0 — the ghosts are gone) → `challenge_gamepass_set_status
{day:11, status:"InProgress"}` → wait for `=== Material stats ===` if a shader batch runs → Day 9 regression → Day 10 B
regression → `summarize_smoke.py` ×2 (`determinism.dt` noted). Live namespaces missing after 3 min → ask the user to
reconnect `shovel` in `/mcp` (the only blocking step).

**1. Passthrough probe** (`python.execute_script`, → `day11_python_probe.json`): `unreal.AISense_Hearing.report_noise_event`
signature (`help`), `AActor.make_noise`, `unreal.TargetPoint`, `unreal.BTDecorator_IsAtLocation` / `BTService_DefaultFocus`
/ `BTTask_RotateToFaceBBEntry` property names (`get_editor_property` on their CDOs / `dir()`), an actor-array write on
a throwaway (`Checkpoint_EnemyCamp` label lookup only, no write), the `Manny` capsule half-height from
`BP_ChallengeCharacter`'s CDO (`CapsuleComponent.CapsuleHalfHeight`).

**2. Assets A** — `MI_Bandit_Red` → `GA_BanditStrike` → `BP_Bandit` shell (mesh, anim, material, ability grant; the
`BehaviorTree` CDO write comes after step 3) → saves → `day11_assets.json`.

**3. `BT_Bandit` from spec** — Write `day11_bt_bandit_spec.json` → dry build (non-strict, `/Game/Tests/Monolith/BT_Bandit_Dry`)
→ fix property names → strict build → `get_bt_graph` → the 4 `State` values → validate / lint / arrange / export /
diagram → cleanup the dry asset → `BP_Bandit` CDO `BehaviorTree` → compile + save.

**4. `AIC_Bandit`** — create → `set_ai_controller_bt` → perception baseline → `configure_sight_sense` /
`configure_hearing_sense` → compare → `set_ai_team 2` → validators → `set_pawn_ai_controller_class` → read-backs → save
→ `ai.batch_validate_ai_assets {path_filter:"/Game/Challenge/AI"}`.

**5. Camp** — 7 point queries → 4 TargetPoints → 3 bandits → `PatrolPoints` → read-back → `day11_01` → saves →
`day11_camp.json`.

**6. Live check** (§C) → `day11_02`, `day11_03`, `day11_live_check.json` → `stop_pie`; pines handled if they intrude.

**7. Smoke** — Write the four probe scripts + `day11_smoke.json` (scratchpad generator, no `.py` token inside the inline
python) → `run_pie_smoke` → `poll_pie_smoke` → `summarize_smoke.py` → `ok:true` (re-tune radii / timings and re-run on a
failure; every run's report is kept).

**8. End protocol** — `list_dirty_packages` → `save_packages` → `validate_map` (`pie_ready`, `nav_built`) →
`list_errored_blueprints` → `challenge_gamepass_set_status {day:11, status:"Done"}` (+ `get_data_table_rows` read-back,
PIE stopped) → `challenge.StartTag EnemyCamp` → `start_pie` → `set_control_rotation` yaw 90 → ~3 s → `capture_viewport
{include_hud:true}` native → `day11_04`; PIE stays running for the on-camera fight.

**9. Docs + memory (§E)**; append this plan + Outcome to `Docs/challenge-game-pass-plan.md`.

## Verification (what "done" means)
- After the restart `toolset.list` shows both tools `persisted:true` without any `register` this session and the launch
  log names the folder; 0 dirty packages at the start; both regressions ok (Day 9 13/14 + warn, Day 10 B 6/6).
- Assets: `MI_Bandit_Red` parameters read back red; `GA_BanditStrike` parent `ChallengeMeleeAbility`, tag
  `Ability.Attack.Melee`, `DamageEffect GE_Damage_Bandit_C`, no cost; `BP_Bandit` CDO shows `AIControllerClass AIC_Bandit_C`,
  `BehaviorTree BT_Bandit`, `MeleeDamage 5`, `Mesh` = Manny + `ABP_Unarmed_C` + the red instance, ASC `StartupAbilities`
  = `[GA_BanditStrike_C]`; `BT_Bandit` `validate_behavior_tree` 0 issues, lint ≥ 90, 4 `State` names read back,
  `IsAtLocation` + `DefaultFocus` present in the export; `AIC_Bandit` `get_ai_controller` shows the tree + blackboard,
  `validate_perception_setup` / `validate_ai_controller` pass, exactly one sight + one hearing config;
  `batch_validate_ai_assets` clean.
- Level: 4 TargetPoints + 3 bandits saved, `PatrolPoints` read back by label, `day11_01` shows three red bandits.
- Live check: 3 `AIC_Bandit_C` possessions logged with `running BT_Bandit`; `runtime_report_noise` → `bHasNoise` true /
  `State Investigate` / `heard tag Probe`; sight → Chase → Melee; the HUD drops in −10 steps; the bandit's Health drops
  after `do_attack()`; the guards stay Patrol.
- Smoke `ok:true` with the rows above; `first_true_t` for `noise`, `sees`, Chase, Melee and the first hit recorded.
- `validate_map` clean; no errored Blueprints; PIE running at `EnemyCamp` with the HUD; `DT_GamePass` Day11 = Done and
  `ChallengeSlot.sav` `DayStatus[10]` = 2.

## Risks / fallbacks
- **Restart drops the MCP server** → the user reconnects in `/mcp`; nothing else in the day needs a restart.
- **`set_ai_controller_bt` writes an unknown property** → `set_cdo_property BehaviorTree`; **`configure_*_sense` appends a
  second config** → `remove_sense` / keep the C++ one, finding recorded; **`grant_ability_to_pawn` still refuses
  `StartupAbilities`** → `set_component_property` (Day 4 path).
- **Spec vocabulary**: `services` unsupported → `add_bt_service`; `IsAtLocation.AcceptableRadius` / `RotateToFaceBBEntry.
  Precision` refused → `set_bt_node_property` by node id; Name values → the Day 9 fix; the strict build "skips" silently
  → the export is the source of truth, every node checked.
- **`IsAtLocation` never true** (Actor-key semantics) → Melee folded into the Chase sequence (Day 9 shape).
- **`PatrolPoints` via reflection** → Python `set_editor_property('patrol_points', […])`.
- **No Python noise API** → `AActor.make_noise` (the Boulder's path); last resort the walker goes within the 1200 cm
  footstep range before sight (walk to (6300, 4300): 1700 from the line — no, sight would win; then the hearing row
  becomes a warn and the live check's `runtime_report_noise` is the hearing proof).
- **Manny dies in the smoke** (a guard joins) → move the guards 3 m north / longer Melee `Wait`; `player_alive` at 30.
- **Pines in the camp in PIE** → remove by GUID (Day 8); **333 ms frames** → the Day 9 checklist, the radii already
  survive 3 fps.
- **Scope**: no C++ (no death anim / ragdoll — Day 13 note), no `NPC_Ranger` (Day 12), no `git add/commit`, `.md` only
  under `Docs/`, `BP_ProbeBandit` / `BT_ProbePatrol` stay (the Day 9 regression uses them).

**Outcome (2026-09-24)** — every step ran; deviations: (1) the `editor.restart` race — the relaunched editor got the
restart's delayed `QUIT_EDITOR` 33 s after boot and exited cleanly; relaunched detached (pid 21908), the MCP server
reconnected on its own ~80 s later; the launch proof is in `day11_launch_proof.json` (`Toolset: loaded 2 persisted
tool(s)` at frame 1, `toolset.list` 2 persisted, 0 register calls). (2) `configure_sight_sense` / `configure_hearing_sense`
were NOT called on `AIC_Bandit`: the perception validators cannot see the C++-created component and the configure calls
would add a second one; the actions were demonstrated on a throwaway `AIC_PerceptionProbe` instead (2 senses, valid,
deleted). (3) `set_ai_controller_bt` did not write the C++ `BehaviorTree` → `set_cdo_property`. (4) `grant_ability_to_pawn`
worked (no fallback needed). (5) The tent guard stands at (6000, 6600), not (6000, 6700) (the ramp's footprint). (6)
`PatrolPoints` were written by Python; `set_actor_uproperties` works only with full object paths. (7) Live check take 1
used `ai.runtime_report_noise` (no `max_range`) so all three bandits came and killed Manny (respawn at Ford, friendly
fire recorded); take 2 with the Python noise gave the single-bandit screenshots. (8) Smoke run 1 failed only on the
pre-marker `running BT_Bandit` line; run 2 `pie_smoke_5_142143` ok 17/17. (9) Day 9 regression needed two runs (wander
luck). No pines intruded. PIE left at `EnemyCamp`, `DT_GamePass` Day11 = Done through the tool, `DayStatus[10]` = 2.

# Day 12 execution plan (session 2026-09-25, after Day 11)

## Context

Day 12 is the calendar's **Wed 09-16 — asset generation · the "whole team" post**: *"Generated concept art, an
auto-rigged 3D character, SFX, a voice line and a music track — imported straight into the content browser as project
assets, not files in a downloads folder."* Media: a montage — concept → rigged character walking → generated SFX firing
in engine. The board's build goal: Blender concept render, rigged NPC, TTS voice line, synthesized SFX + music — imported
and **used**; end in PIE at `Campfire`. The copy must say what really happened (no image model, no asset namespace, no
provider keys): the concept art is a real Blender render of the Day 1 heightmap, the character is Blender-built and
Rigify-auto-rigged with a scripted 24-frame walk, the SFX / theme are stdlib-synthesized WAVs, the voice line is Windows
TTS. Everything is imported as project assets and each one is used in the level the same day.

**What changed since the master plan was written**
- Shovel 0.31.0 (dev build) now ships the **`blender` namespace** (`MonolithBlender`, 55 actions, log: `Shovel — Blender
  module loaded (55 actions)`): a bridge (`Resources/Blender/shovel_bridge.py`) runs INSIDE Blender, no host uv/addon;
  two sessions — a headless **worker** (`auto_rig`, `run_script`, `analyze_mesh`, `render_preview`, `cleanup_mesh`, …;
  async jobs → `shovel_get_async_job`, outputs under `Saved/Shovel/Blender/jobs/`) and an interactive **GUI** session
  (`launch`, `execute_blender_code`, `get_scene_info`, `get_viewport_screenshot`, `export_scene`, Poly Haven /
  Sketchfab / Poly Pizza / Hyper3D parity actions, `pull_from_blender`). The user removed the separate `blender` MCP
  server from `.mcp.json` (`.mcp-old.json` keeps it). Skill: `.claude/skills/unreal-blender/SKILL.md`.
- Blender 5.2 is installed at `C:\Program Files\Blender Foundation\Blender 5.2` (OS probe finds it; nothing runs yet).
- No provider keys anywhere (`Config/`, `Saved/Config/` have no Shovel/Rodin/Sketchfab/PolyPizza entries) → **user
  decision: the keyless tier** — a Blender-built ranger, `blender.auto_rig`, a scripted walk. Poly Haven needs no key.
- Local TTS works: Windows PowerShell 5.1 `System.Speech` lists Microsoft David / Zira / Hedda Desktop (pwsh 7 loads the
  assembly too). No ffmpeg on PATH (Day 14 concern only).
- `Scripts/gen_ambient_waves.py` (Day 9, stdlib `wave`) is the synthesis pattern to reuse (`write_wav`, `normalize`,
  `crossfade_loop`, `RATE 22050`). Day 9 import findings: ≤ ~20 kB waves via `ui.import_sound_from_bytes`, bigger ones
  via Python `unreal.AssetImportTask`; MetaSound templates `audio.create_oneshot_sfx` / `create_looping_ambient_metasound`
  (pitch LFO — pass a flat `pitch:[1.0, 1.0]` for music), `apply_audio_template` (class / attenuation / submix),
  `Ambient_River` = `mesh.spawn_actor {class_or_mesh:"AmbientSound", properties:{"AudioComponent.Sound": …}}`.
- The Blueprint spec vocabulary (Day 3 `bp_campfire_spec.json`, Day 7 `day7_bp_boulder_spec.json`, the blueprints skill)
  covers everything the NPC needs: `type:"event"` native overrides (`ActorBeginOverlap`, `BeginPlay`), `CustomEvent`,
  `AddDelegate {delegate_property_name}` ("Bind Event to" a `BlueprintAssignable`), `DynamicCast`, `Branch`,
  `CallFunction {function_name, target_class}` (`K2_SetTimer`, `PrintString`, `ApplyHealth` proven), `VariableGet/Set`,
  variables `object:<Class>` / `bool` / `float`, `pin_defaults`, `auto_compile`.
- `AChallengeInteractableActor` (C++): `Mesh` root + 250 cm `InteractionSphere` (overlaps pawns), `Prompt`, and the
  `OnInteracted(InstigatorActor)` dispatcher fired after `Interact` ("Blueprints bind here instead of overriding") — the
  campfire's copy has been unbound since Day 3; the player's `do_interact()` is public (Day 6 probe).
- `GCN_Attack_Impact` (Day 4): a `GameplayCueNotify_Static` Blueprint whose `OnExecute` override prints
  "GCN_Attack_Impact: hit" — the hit SFX goes into that graph (`blueprint.add_node` + `connect_pins`).
- The Day 6 sign is `SM_Cube` scale (0.1, 1.6, 1.0) — the concept board reuses the mesh idea (a thin cube with an unlit
  texture material).
- `Saved/Generated/valley_2017_preview.png` (2017², 8-bit grey) is the Day 1 heightmap — the concept scene displaces a
  plane with it, so the render is literally the game's valley.

**Session-start facts (verified 2026-09-25 18:39 local, read-only)**
- The user launched a fresh editor at 18:36 local (log stamps are UTC 16:36): pid 19916, `/health` ok, 1753 tools /
  35 namespaces, licence valid (expires 2026-10-15), `Toolset: loaded 2 persisted tool(s)` at frame 1 (a second launch
  proof — record it: `toolset.list` already answered 2 persisted tools with no register call), no PIE yet, `L_Valley`
  loaded, 0 dirty packages, no `LogShaderCompilers` lines at all (warm DDC — the regressions confirm overlaps fire).
  The Claude-side proxy sat in editor-down mode for > 3 min after the launch (Day 10 finding 5 again) until the user
  reconnected `shovel` in `/mcp` — it is **online now**, every namespace loaded.
- `blender.status`: `found:true`, `C:/Program Files/Blender Foundation/Blender 5.2/blender.exe` 5.2.1 LTS
  (`source:"detected"`), `sessions:[]`, work dir `Saved/Shovel/Blender`, bridge dir in the plugin; nothing to download.
- `GCN_Attack_Impact`: parent `GameplayCueNotify_Static`, graphs `EventGraph` + `OnExecute`; `OnExecute` =
  `K2Node_FunctionEntry_0.then → K2Node_CallFunction_0 (PrintString "GCN_Attack_Impact: hit").then →
  K2Node_FunctionResult_0.execute` (the parent call feeds the return value) — the hit SFX slots in after the print.
- Ground at the campfire pad (`challenge_snap_to_ground {point}`): −0.01 at (−2700, −2650), (−3350, −2650) and
  (−2750, −2700); navmesh 0 — the pad is flat, no seating surprises.
- Git: `Scripts/UE/__pycache__/asset_census.cpython-313.pyc` is still staged by the user — untouched (no `git add/commit`).

**Schemas verified live (use these spellings)**
- `blender.launch {open?, factory_startup}`; `execute_blender_code {code, auto_launch, timeout_s}` (main thread;
  `outputs` dict returns values); `export_scene {filepath, format glb|fbx, object_names, selection_only, apply_modifiers}`;
  `analyze_mesh {input}` (sync); `auto_rig {input, rig_type, format, output, name, origin, move_to_origin, destination?,
  destination_name?, then_import?, timeout_s}` (async job); `run_script {code, inputs, input, clear_scene, timeout_s}`
  (globals `bpy, inputs, output_dir, outputs, progress`; async); `render_preview {input, views, resolution, engine,
  samples, background, elevation, start_angle}` (async); `search_polyhaven_assets {query, asset_type, category, limit}`;
  `download_polyhaven_asset {asset_id, asset_type, resolution, file_format}` (async, sets the world); `get_viewport_screenshot
  {max_size}` → `filepath`; `save_blend {filepath}`.
- `mesh.import_mesh {files, destination, destination_name, replace_existing (default FALSE), save, combine_meshes,
  material_import create_new|find_existing|skip, import_as_skeletal, import_animations}`.
- `editor.import_texture {source_path, destination, settings:{compression, srgb, max_size, lod_group}}` (not
  `source_file`/`dest_path` as the skill says).
- `ui.import_sound_from_bytes {destination, bytes_b64, format_hint, settings:{loop, sound_class}, save}` — no replace
  option (the whoosh replacement goes through `AssetImportTask`).
- `audio.create_oneshot_sfx {asset_path, sound_wave}`; `create_looping_ambient_metasound {asset_path, sound_wave,
  lfo_frequency, pitch_range:[min, max]}` (param is `pitch_range`); `apply_audio_template {asset_paths, template:{sound_class,
  attenuation, submix, looping, …}}`; no audio runtime actions exist → Python `AudioComponent.is_playing()` probes.
- `blueprint.add_component {asset_path, component_class, component_name, parent}` (param `component_name`); `add_node
  {asset_path, node_type, graph_name, function_name, target_class, event_name, delegate_property_name, position}`;
  `connect_pins {asset_path, source_node, source_pin, target_node, target_pin, graph_name}` (+ `disconnect_pins`);
  `set_pin_default {asset_path, node_id, pin_name, value, graph_name}` (object pins accept asset paths);
  `build_blueprint_from_spec` components carry only `{name, class, parent}` → component properties are set with
  `set_component_property` before the spec call.
- `mesh.set_actor_material {actor_name, material, slot}`; `editor.search_logs {pattern, category, verbosity, limit}`.
- `import` namespace (17): `search_polyhaven` / `from_polyhaven` (straight into `/Game`, an HDRI/texture alternative),
  `from_quaternius` only returns the itch.io URL (manual claim), `from_url`, `from_folder`, `from_zip`, Fab — not needed today.

## Deliverables

### A. Audio — synthesized SFX + theme, TTS voice (`/Game/Challenge/Audio/…`)

| File / asset | How | Notes |
|---|---|---|
| `Scripts/synth_audio.py` | stdlib only; imports `write_wav`, `normalize`, `crossfade_loop`, `RATE` from `gen_ambient_waves.py` (same folder); seeded | writes `Saved/Generated/Audio/day12_whoosh.wav` (0.6 s: band-passed noise sweep, pitch drop), `day12_hit.wav` (0.3 s: 90 Hz thump + click), `day12_chime.wav` (0.4 s: 880 + 1320 Hz partials, decay), `day12_theme_valley.wav` (24 s loop: Am–F–C–G additive pads, seeded pentatonic pluck melody, soft wind bed, crossfade loop; ≈ 1.06 MB) |
| `Scripts/tts_line.ps1` | Windows PowerShell 5.1, `System.Speech.Synthesis.SpeechSynthesizer`, voice `Microsoft David Desktop`, rate −1, `SetOutputToWaveFile` 22050 Hz 16-bit mono; params `-Text`, `-Out`, `-Voice` | line: *"Rest by the fire, traveller. Bandits hold the camp on the north bank — the pass beyond is yours once you clear it."* → `Saved/Generated/Audio/day12_vo_ranger.wav` (≈ 7 s; duration measured with `wave` → `StingDelay`) |
| `SW_AttackWhoosh` (replaced in place), `SW_Hit`, `SW_VO_Ranger`, `SW_ThemeValley` | ONE Python `unreal.AssetImportTask` batch (Day 9 pattern, `replace_existing`, `bLooping` on the theme) | replacing the wave keeps `MS_AttackWhoosh`, its hearing binding and both characters' `AttackSound` intact; `get_sound_wave_info` shows 0.35 → 0.6 s |
| `SW_Chime` | `ui.import_sound_from_bytes {bytes_b64, destination, format:"wav"}` (the typed-action proof; ≈ 18 kB) | |
| `MS_Hit`, `MS_Chime`, `MS_VO_Ranger` | `audio.create_oneshot_sfx {asset_path, sound_wave}` ×3 → `apply_audio_template`: SFX → `SC_SFX` + `ATT_Default`; VO → `SC_Voice` + `ATT_Default` | `validate_metasound` ×3 |
| `MS_ThemeValley` | `audio.create_looping_ambient_metasound {sound_wave, lfo_frequency:0.05, pitch_range:[1.0, 1.0]}` → template `SC_Music` + `Submix_Music` | fallback if the pitch range must be non-flat: `create_looping_ambient_cue` (Sound Cue Loop) |
| `ATT_Campfire` | `audio.create_sound_attenuation` Sphere 800 / falloff 2200, NaturalSound, −60 dB | audible faintly at `PS_Campfire` (1500 cm south), full at the fire — "fades in as you approach" |
| `Music_Campfire` | `mesh.spawn_actor {class_or_mesh:"AmbientSound", location:(−3000, −3000, 120), name:"Music_Campfire", folder:"Challenge/Audio", properties:{"AudioComponent.Sound": MS_ThemeValley, "AudioComponent.AttenuationSettings": ATT_Campfire, bIsSpatiallyLoaded:false}}` | the PC's wind bed keeps playing underneath (both `SC_Music`) |
| Hit SFX on the cue | `add_node {graph_name:"OnExecute", node_type:"CallFunction", function_name:"PlaySound2D", target_class:"GameplayStatics"}` + `add_node PrintString` → `disconnect_pins K2Node_CallFunction_0.then ↔ K2Node_FunctionResult_0.execute` → `connect_pins` Print.then → PlaySound2D.execute → Print2.execute; Print2.then → Return.execute → `set_pin_default {node_id:<PlaySound2D>, pin_name:"Sound", value:"/Game/Challenge/Audio/MS_Hit.MS_Hit"}`, Print2 `InString` "CHALLENGE_HIT_SFX", `bPrintToScreen` false → `compile_blueprint` → `get_graph_data OnExecute` read-back | 2D is right for the player's own hits; the log line is the smoke's proof |

### B. Character — Blender-built ranger, `auto_rig`, scripted walk (`/Game/Challenge/Generated/Characters/…`)

- `blender.status` (found 5.2, `sessions`) → `blender.launch {factory_startup:true}` (GUI, on camera) → `get_addon_status`,
  `get_scene_info` (record `backend`, ports).
- `Scripts/Blender/build_ranger.py` (kept as a dev tool; its text is the `code` of `execute_blender_code`): clears the
  scene, builds a 1.8 m low-poly ranger standing on Z 0 facing −Y in A-pose from primitives (torso, hips, head, neck, hat
  brim, upper/lower arms + hands, thighs/shins/boots, backpack) joined by exact Boolean unions into ONE shell, faces
  assigned to 4 materials by region (coat green, trousers brown, boots/hat dark, skin) — Principled BSDF found by node
  `type`, never by name; `get_viewport_screenshot` → `day12_01_blender_ranger.png`; `export_scene {filepath:
  Saved/Generated/Art/ranger_mesh.glb, format:"glb", object_names:["Ranger"]}`.
- `blender.analyze_mesh {input:[glb]}` (sync: tris, watertight, loose parts, dimensions_cm ≈ 180 tall) →
  `blender.auto_rig {input:[glb], rig_type:"basic_human", name:"Ranger", format:"fbx"}` (worker, async job; result
  `bone_names`, `weighting` automatic | envelope, `weighted_vertex_ratio`, `height_cm`, `output` = `SK_Ranger.fbx`).
- `Scripts/Blender/walk_cycle.py` via `blender.run_script {input:[SK_Ranger.fbx], code, inputs:{fps:24, frames:24}}`:
  imports the rigged FBX, keyframes the metarig deform bones (`thigh.L/R` ±25° swing, `shin.L/R` bend on the back
  swing, `upper_arm.L/R` counter-swing ±20°, `forearm.L/R` 15°, `spine` bob ±1.5 cm at 2×) over 24 frames, action
  `Walk`, exports FBX with `bake_anim=True` (Unreal preset: Face smoothing, deform bones only, no leaf bones) →
  `outputs.fbx` = `SK_Ranger_Walk.fbx`. Bone names come from the `auto_rig` result (the script resolves them by prefix).
- `blender.render_preview {input:[SK_Ranger_Walk.fbx], views:4, engine:"eevee", resolution:512}` → 4 PNGs → contact
  copy `day12_02_ranger_preview.png`.
- `mesh.import_mesh {files:[SK_Ranger_Walk.fbx], destination:"/Game/Challenge/Generated/Characters",
  destination_name:"SK_Ranger", import_as_skeletal:true, import_animations:true, material_import:true, save:true}` →
  `SK_Ranger`, `SK_Ranger_Skeleton`, `SK_Ranger_PhysicsAsset`, the walk sequence (renamed `AS_Ranger_Walk`), 4 materials
  → `animation.get_animation_info` (24 frames, 1 s), `get_skeleton_info` (bone count). Fallback: mesh first, then the
  animation FBX with the skeleton param; colours missing → `material.create_material_instance` ×4 from a flat colour
  material assigned by Python `set_material`.
- `BP_Ranger` (`/Game/Challenge/Blueprints/NPC/BP_Ranger`, parent `ChallengeInteractableActor`): `blueprint.
  create_blueprint` → `add_component {component_class:"SkeletalMeshComponent", component_name:"Body", parent:"Mesh"}` →
  `set_component_property Body SkeletalMeshAsset` / `AnimationMode AnimationSingleNode` / `AnimationData
  (AnimToPlay=AS_Ranger_Walk, bSavedLooping=True, bSavedPlaying=True)` (Python `SingleAnimationPlayData` fallback) →
  `build_blueprint_from_spec` (`day12_bp_ranger_spec.json`): variables `VoiceLine` (`object:SoundBase` = MS_VO_Ranger),
  `Sting` (`object:SoundBase` = MS_Chime), `bVoicePlayed` bool, `StingDelay` float (VO duration + 0.3); graph:
  `event ActorBeginOverlap` → `DynamicCast ChallengePlayerCharacter` → `Branch (NOT bVoicePlayed)` → `Speak`;
  `event BeginPlay` → `AddDelegate OnInteracted` ← `CustomEvent OnTalk(InstigatorActor)` → `Speak` (E replays the line —
  the dispatcher finally bound); `CustomEvent Speak` → `PlaySoundAtLocation (VoiceLine, GetActorLocation)` →
  `Set bVoicePlayed` → `PrintString "CHALLENGE_VOICE ranger line played"` → `K2_SetTimer (PlaySting, StingDelay)`;
  `CustomEvent PlaySting` → `PlaySound2D (Sting)` → `PrintString "CHALLENGE_STING"` → `compile_blueprint` →
  `auto_layout {formatter:"shovel"}` → CDO `Prompt` "Talk to the ranger" → save. `AddDelegate` refused → overlap-only
  trigger (finding).
- Placed as `NPC_Ranger` via `mesh.place_blueprint_actor` at (−2700, −2650) yaw −135 (NE of the fire, facing the fire
  and the approach), folder `Challenge/NPC`, non-spatial → `challenge_snap_to_ground {actors:["NPC_Ranger"],
  seat:"pivot"}` (bounds would include the 250 cm sphere) → editor capture to check the facing (rotate `Body` if the
  Blender −Y front lands wrong) → save.

### C. Concept art — Blender render → texture → board at the campfire

- GUI session: `get_polyhaven_status` → `search_polyhaven_assets {asset_type:"hdris", query:"alps" | "mountain"}` → pick
  an alpine sky → `download_polyhaven_asset {asset_id, asset_type:"hdris", resolution:"2k"}` (async, sets the world HDRI).
  Offline fallback: a Nishita sky texture.
- `Scripts/Blender/concept_scene.py` via `execute_blender_code {timeout_s:500}`: keeps the `Ranger`; a 2016 m ground
  plane (256² subdivisions) displaced by `valley_2017_preview.png` (strength 183 m — the real valley), material mixing
  grass (low) / rock (slope, from the geometry normal) / snow (> 100 m); a river strip |y| ≤ 12 m at Z −3 (glossy blue);
  ~500 pine instances (cone + trunk, linked data) placed by sampling the heightmap in the grass band; a campfire (orange
  point light + emissive sphere) with the ranger 4 m from the camera; a low fog layer (cube with Principled Volume) and a
  warm low sun; camera 35 mm at the campfire looking north-east across the river; Eevee 64 samples 1920×1080 →
  `Saved/Generated/Art/concept_valley.png` (`bpy.ops.render.render(write_still=True)`). `get_viewport_screenshot` before
  the render → `day12_03_blender_concept_scene.png`; the render copied to `day12_04_concept_valley.png`. Fallback:
  Cycles CPU 32 samples 1280×720.
- `editor.import_texture {source_path, destination:"/Game/Challenge/Generated/Art/T_Concept_Valley", settings:{srgb:true}}`
  → `material.build_material_graph` `/Game/Challenge/Materials/M_ConceptBoard` (Unlit: `TextureSample T_Concept_Valley`
  → EmissiveColor; spec `day12_m_conceptboard_spec.json`, Day 8 vocabulary) → `ConceptBoard` = `mesh.spawn_actor
  {class_or_mesh:"/Game/LevelPrototyping/Meshes/SM_Cube", location:(−3350, −2650), rotation yaw 45 pitch −8, scale
  (0.05, 1.92, 1.08), name, folder:"Challenge/Props", properties:{bIsSpatiallyLoaded:false}}` → `mesh.set_actor_material
  {actor_name:"ConceptBoard", material:M_ConceptBoard, slot:0}` → `challenge_snap_to_ground {actors:["ConceptBoard"],
  seat:"bounds_bottom"}` (NW of the fire, facing the approach). Stretched side faces are the "frame"; fallback
  `/Engine/BasicShapes/Plane` if the cube's UVs look wrong.
- `blender.save_blend {filepath: Saved/Generated/Art/day12_concept.blend}`; the GUI stays open for the camera.

### D. Verification runs
- **Regressions** on the fresh instance, BEFORE anything new exists: Day 11 `day11_smoke.json` (17 rows; bandit roots by
  UAID tails) and Day 5 `day5_smoke.json` (8 rows, `Campfire`: the prompt path this day extends) → reports via
  `Saved/Generated/summarize_smoke.py`; shader batch checked first (`=== Material stats ===`).
- **Geometry sanity**: the Day 5 / Day 3 walkers stop ~150 cm south of the fire (y ≈ −3150): 5.8 m from `NPC_Ranger` at
  (−2700, −2650) → outside its sphere → the old smokes keep their prompt lines. The Day 12 walker aims at (−2750, −2700)
  and stops within 100 cm → inside the ranger's sphere (≈ 1.5 m from him), outside the campfire's (≈ 3.4 m from the fire
  centre) → `do_interact()` picks the ranger.
- **Live check** (plain PIE, `challenge.StartTag Campfire`): `Music_Campfire` playing (Python `AudioComponent.is_playing()`
  by label), `NPC_Ranger` `Body.is_playing()` + `get_position()` advancing, `get_ai_actors` untouched, the Day 5-style
  walker to (−2750, −2700) → prompt "[E] Talk to the ranger" → the log `CHALLENGE_VOICE …` on overlap → `CHALLENGE_STING`
  after `StingDelay` → `do_interact()` → `interacted by` + a second `CHALLENGE_VOICE` (the bound dispatcher) → `do_attack()`
  near nothing (whoosh v2 audible on camera only; the hit line needs the dummy — smoke B) → `capture_viewport
  {include_hud:true}` native: `day12_05_pie_campfire_approach.png` (from `PS_Campfire`: fire, board, ranger walking),
  `day12_06_pie_ranger_talk.png` (prompt over the HUD, ranger adjacent, board behind). → `day12_live_check.json`.
- **Smoke A** `day12_smoke_campfire.json` (marker `CHALLENGE_DAY12`, 16 s, `settle_timeout 20`, `pre_pie.console
  ["challenge.StartTag Campfire"]`, slot kept): samples `voice` (property `bVoicePlayed` on `actor:BP_Ranger`), `prompt`
  (`InteractionComponent.bPromptVisible` on `player_pawn`), `player_hp` (gas), `vel`, `pos`; probes: 1.0 s walker to
  (−2750, −2700) stop 100; 2.0 s `CHALLENGE_MUSIC playing=… sound=…` (AmbientSound by label) + `CHALLENGE_NPC playing=…
  pos=…`; 4.0 s the NPC line again (position advanced → "anim=… advanced=True"); 12.0 s `do_interact()`; 15.0 s state
  line. `log_patterns` must_present [`CHALLENGE_MUSIC playing=True`, `CHALLENGE_NPC playing=True`, `advanced=True`,
  `CHALLENGE_VOICE`, `CHALLENGE_STING`, `interacted by`], must_absent [`Respawned`, `PromptWidgetClass is not set`],
  observe_only [`prompt shown: Talk to the ranger`, `prompt shown: Rest by the fire`, `Campfire heals`]. `expect`:
  `walked` vel.len gt 50 ever · `reached` pos.y gt −2900 final · `voice_within_8s` voice becomes_true_within 8 s ·
  `prompt_seen` prompt becomes_true_within 6 s · `healed_or_full` player_hp gte 100 final · `no_respawn` · `clean_log`.
- **Smoke B** `day12_smoke_hit.json` (marker `CHALLENGE_DAY12B`, 6 s, `StartTag Camp`): 1.0 s `do_attack()` at the training
  dummy (250 cm ahead of `PS_Camp`, Day 4 geometry); sample `dummy_hp` (gas on `actor:BP_TrainingDummy`); must_present
  [`GCN_Attack_Impact: hit`, `CHALLENGE_HIT_SFX`, `melee sweep: 1 victim`]; `expect` `dummy_hit` dummy_hp eq 75 final ·
  `clean_log`. (Editor-time proof for the whoosh: `get_sound_wave_info SW_AttackWhoosh` duration 0.6.)
- Screenshots (`Saved/Screenshots/Challenge/`): `day12_01_blender_ranger.png`, `day12_02_ranger_preview.png`,
  `day12_03_blender_concept_scene.png`, `day12_04_concept_valley.png`, `day12_05_pie_campfire_approach.png`,
  `day12_06_pie_ranger_talk.png`, `day12_07_pie_campfire_end.png` (end protocol, native, HUD).

### E. Files (`Saved/Generated/` unless noted)
`Scripts/synth_audio.py`, `Scripts/tts_line.ps1`, `Scripts/Blender/{build_ranger,walk_cycle,concept_scene}.py`;
`Audio/day12_{whoosh,hit,chime,theme_valley,vo_ranger}.wav`; `Art/{ranger_mesh.glb, concept_valley.png,
ranger_preview_*.png, day12_concept.blend}`; `day12_launch_proof.json` (health, `toolset.list`, the launch log lines),
`day12_schemas.json` (the discovered schemas that matter), `day12_regressions.json`, `day12_audio.json` (durations,
sizes, import routes, MetaSounds, templates, the cue edit), `day12_blender.json` (status / launch / HDRI / job ids),
`day12_character.json` (analyze_mesh, auto_rig result incl. bone names + weighting, run_script outputs, import result,
anim info), `day12_bp_ranger_spec.json`, `day12_concept.json` (render settings, import_texture, material), `day12_m_conceptboard_spec.json`,
`day12_live_check.json`, `day12_smoke_campfire.json`, `day12_smoke_hit.json`, `day12_probe_{walk,audio_state,interact,state}.py`,
`day12_smoke_report_<id>.json` ×N, `day11_regression_report_<id>.json`, `day5_regression_report_<id>.json`.

### F. Docs / memory
- `Docs/challenge-game-pass.md`: board row 12 ✅ + date; protocol paragraph "**Asset generation** (Day 12)" (the blender
  namespace: worker vs GUI, job polling, `run_script` contract, the FBX preset needs `bake_anim`; the two sound-import
  routes; `AddDelegate` in specs; `challenge_snap_to_ground seat:"pivot"` for actors with big overlap spheres); geography
  row "Campfire (12)" (`NPC_Ranger` (−2700, −2650), `ConceptBoard` (−3350, −2650), `Music_Campfire`, who overlaps what);
  Day 12 brief "Done" pointer; **Since Day 12** notes — Day 13 (add `day12_smoke_campfire.json` + `day12_smoke_hit.json`
  to the suite; `Content/Challenge/Generated/` cooks; `Scripts/Blender/` is a dev folder; polish: fire VFX / cave torch
  still open; the cue's `PlaySound2D` is 2D by design) and Day 14 (the campfire shot: `Cam_Campfire` frames the board,
  the walking ranger and the fire with the theme; the 1080p concept render is a ready still for the wrap; the Blender
  GUI/worker can encode the montage — `blender.run_script` instead of a manual `blender.exe -b`); Day 12 log
  (deliverables, provenance table — asset → tier/source → the honest copy line; how it went; actions per namespace; the
  blender job table; the audio table with durations/sizes/routes; the live-check timeline; both smoke tables; clip notes;
  ToDos); claim-ledger row 12; registry rows (Scripts, WAVs, `SW_*`/`MS_*`/`ATT_Campfire`, `SK_Ranger` + skeleton + anim +
  materials, `BP_Ranger`, `T_Concept_Valley`, `M_ConceptBoard`, level actors with WP packages, screenshots).
- `Docs/challenge-game-pass-plan.md`: Day 12 brief pointer; append this section as "# Day 12 execution plan" + Outcome.
- Memory: `challenge-game-pass-sessions.md` (Day 12 done; next Day 13 = validation + package; what Day 12 left in the
  level), `shovel-environment-quirks.md` (Day 12 findings bullet), `MEMORY.md` hooks.

## Steps (in order)

**0. Start protocol** (the `/mcp` gate, the schema discovery, `blender.status`, the cue graph read and the ground
queries were done in plan mode) — record them: `day12_launch_proof.json` (health, `toolset.list`, the launch log lines,
the proxy drop/reconnect timing) + `day12_schemas.json` → remaining discoveries as needed (`create_sound_attenuation`,
`disconnect_pins`, `place_blueprint_actor`) → `challenge_gamepass_set_status {day:12, status:"InProgress"}` → Day 11 +
Day 5 regressions → `summarize_smoke.py` ×2 → `day12_regressions.json`.

**1. Audio files + import (§A)** — Write `synth_audio.py`, `tts_line.ps1` → run both → `wave` read-back (durations,
sizes) → the AssetImportTask batch + `import_sound_from_bytes` (chime) → `get_sound_wave_info` ×5 → MetaSounds ×4 →
templates → `ATT_Campfire` → `Music_Campfire` → `validate_metasound` → saves → `day12_audio.json`.

**2. Blender up (§B/C)** — `status` → `launch` → `get_addon_status` / `get_scene_info` → `get_polyhaven_status` → HDRI
search + download (poll) → `day12_blender.json`.

**3. Ranger (§B)** — Write `Scripts/Blender/build_ranger.py` → `execute_blender_code` → viewport shot → `export_scene` glb →
`analyze_mesh` → `auto_rig` (poll) → Write `walk_cycle.py` with the returned bone names → `run_script` (poll) →
`render_preview` (poll) → `mesh.import_mesh` → anim/skeleton read-back → rename → `day12_character.json`.

**4. `BP_Ranger` + `NPC_Ranger` (§B)** — create → `add_component` → component props → spec build → compile → layout → CDO →
save → place → snap (pivot) → facing check → save.

**5. Concept (§C)** — Write `concept_scene.py` → `execute_blender_code` (viewport shot, render) → `import_texture` →
`M_ConceptBoard` → `ConceptBoard` + material → snap → editor capture `day12_04b_campfire_editor.png` (camera (−3000,
−4200, 350) toward the fire: board, ranger, fire) → `save_blend` → saves → `day12_concept.json`.

**6. Hit SFX on the cue (§A)** — graph edit → compile → export → record in `day12_audio.json`.

**7. Live check (§D)** → `day12_05`, `day12_06`, `day12_live_check.json` → `stop_pie`.

**8. Smokes A + B (§D)** — Write the probes + both JSONs (scratchpad generator; no `.py` token inside inline python) →
`run_pie_smoke` → `poll_pie_smoke` → `summarize_smoke.py` → `ok:true` each (re-tune and re-run on a failure; keep reports).

**9. End protocol** — `list_dirty_packages` → `save_packages` → `validate_map` → `list_errored_blueprints` →
`challenge_gamepass_set_status {day:12, status:"Done"}` + `get_data_table_rows` read-back (PIE stopped) →
`challenge.StartTag Campfire` → `start_pie` → `set_control_rotation` yaw 90 → ~3 s → `capture_viewport {include_hud:true}`
native → `day12_07`; PIE stays running with the theme playing and the ranger walking in place.

**10. Docs + memory (§F)**; append this plan + Outcome to `Docs/challenge-game-pass-plan.md`.

## Verification (what "done" means)
- Launch proof recorded (`toolset.list` 2 persisted tools, no register call); both regressions ok (Day 11 17/17, Day 5 8/8).
- Audio: five waves read back with the planned durations (`SW_AttackWhoosh` 0.6 s), four MetaSounds valid, templates
  applied (class / attenuation / submix read back), `Music_Campfire` placed with `MS_ThemeValley` + `ATT_Campfire`, the
  cue's `OnExecute` shows `PlaySound2D (MS_Hit)` + the print in its export.
- Character: `auto_rig` result recorded (rig type, weighting, bone count, height ≈ 180 cm); `SK_Ranger` + skeleton +
  `AS_Ranger_Walk` (24 frames) + materials in `/Game/Challenge/Generated/Characters`; `BP_Ranger` compiles clean with the
  bound dispatcher; `NPC_Ranger` seated at (−2700, −2650), facing the fire, walking in place in PIE.
- Concept: `concept_valley.png` 1920×1080 from Blender; `T_Concept_Valley` + `M_ConceptBoard`; `ConceptBoard` seated and
  visible from `PS_Campfire`; `day12_concept.blend` saved.
- Live check: music playing at spawn; prompt "Talk to the ranger"; `CHALLENGE_VOICE` on overlap and again on E;
  `CHALLENGE_STING` after the line; screenshots show the board, the ranger and the HUD.
- Smokes: A ok (voice within 8 s, prompt, music + NPC lines, interact line), B ok (`CHALLENGE_HIT_SFX`, dummy 75).
- `validate_map` clean; no errored Blueprints; `DT_GamePass` Day12 = Done and `ChallengeSlot.sav` `DayStatus[11]` = 2;
  PIE running at `Campfire`; docs / plan / memory updated; no git commit.

## Risks / fallbacks
- **The proxy drops again** (a Blender launch does not restart the editor, so unlikely) → the user reconnects in `/mcp`.
- **`blender.launch` fails on the RDP session** → `blender.set_path` / start Blender by hand with
  `"C:\Program Files\Blender Foundation\Blender 5.2\blender.exe" --python "<plugin>/Resources/Blender/shovel_bridge.py" --
  --mode gui` (the bridge finds a user-started Blender); worker-only fallback: build the ranger and the concept scene
  through `run_script` (headless Eevee/Cycles; `render_preview` for views) — the GUI is nice-to-have, not required.
- **Bone heat fails** on the union shell → `auto_rig` falls back to envelope weights (recorded, acceptable for a blocky
  ranger); a `remesh {mode:"voxel"}` pass first if the shell has loose parts.
- **The walk FBX imports without the clip** → import the mesh first, then the animation FBX onto `SK_Ranger_Skeleton`;
  bone names differ from the plan → the script resolves by prefix and the `auto_rig` result lists them.
- **Facing**: Blender −Y front may land as UE −Y or +X — checked with a capture, fixed on the `Body` component.
- **Eevee render fails** (no GPU context) → Cycles CPU 32 samples 1280×720; **Poly Haven offline** → Nishita sky.
- **`import_sound_from_bytes` refuses the replace** → AssetImportTask (already the route for the four bigger waves).
- **Flat pitch range refused** by the looping template → `create_looping_ambient_cue`.
- **`AddDelegate` unsupported in the spec** → overlap-only trigger; E still logs `interacted by` (the campfire's dispatcher
  stays unbound — ToDo).
- **`add_node` on the cue's `OnExecute` fails** → skip the hit SFX, keep the whoosh replacement, record the finding.
- **`SM_Cube` UVs** stretch the painting → `/Engine/BasicShapes/Plane` upright.
- **Time**: the concept render and three Blender jobs are the long poles (≈ 2 min each); the GUI freezes during
  `execute_blender_code` (main thread) — keep `timeout_s` ≤ 500 and never sleep inside.
- **Scope**: no C++ (the campfire's own `OnInteracted` stays unbound; the ranger owns the voice line), no fire VFX / cave
  torch (Day 13 polish), no `git add/commit`, `.md` only under `Docs/`, VRM4U untouched in the `.uproject`, the
  Day 11 bandits untouched (9 km away, nothing at the campfire is a stimulus).

**Outcome (2026-09-25)** — every deliverable landed, with these deviations: (1) the user relaunched the editor twice before the work started and the proxy needed the `/mcp` reconnect; (2) the concept scene's first take used the 8-bit preview PNG with a wrong height mapping and its `execute_blender_code` blocked the editor for two minutes — the final render came from the worker (`run_script`) with a 16-bit PNG written from the r16 and a Nishita sky; (3) `editor.import_texture` misnamed the texture twice, `AssetImportTask` did it; (4) the ranger's dispatcher binding could not be built (no CustomEvent parameters) — overlap trigger only; (5) `import_sound_from_bytes` (subagent) produced `SW_Chime1` next to the Python `SW_Chime`; (6) smoke A needed a second run after two probes shared a variable; (7) the walk clip collapsed the rig in PIE (root scale 100 from the FBX preset) — `FBX_SCALE_UNITS`, delete + re-import, which crashed the editor once (engine assertion on the rename) and was redone after a detached relaunch; (8) the `Body` yaw had to be set on the placed instance. Smokes A 8/8 and B 5/5, regressions Day 5 8/8 and Day 11 17/17 (log pattern index-brittle).

# Day 13 execution plan (session 2026-09-26, after Day 12)

> The full 14-day master plan (briefs + the Day 2–12 execution plans) lives in `Docs/challenge-game-pass-plan.md`.
> This file holds only the current day. After approval this section is appended to the Docs copy (step 9).

## Context

Day 13 is the calendar's **Thu 09-17 — objections, answered before they're asked** (no media: closed source, no
token metering, 7-day trial, "phones home only to check the licence", reply: "runs as a local HTTP server on
loopback — your project, source and prompts never leave your machine"). The board's build goal: **validators, the
regression smoke suite, a packaged Windows build**; end in PIE at `Camp`. The master plan adds: `+MapsToCook`,
`build_package Development` → run the staged exe, `DT_GamePass` statuses match the board, record the package task
id / size / validator scores. The Day 11/12 carry-overs name the C++ polish for today (`PerformMeleeSweep` team
filter, a dead bandit's tree keeps flipping Chase / Melee, `bCanSeePlayer` stays true after the target actor is
destroyed) and the Day 8 pre-flight (**Build Mesh Partition** before packaging — the three terrains' compiled
sections exist only per PIE session). The suite is the Day 2–12 smokes with the maintenance the notes ask for
(Day 11 controller index, Day 9 wander window, Day 10 B aggro warn).

**Session-start facts (verified 2026-09-26 15:30–16:10 local, read-only)**
- Editor pid 2920, launched 15:25 local by the user; `/health` ok; Shovel **0.32.0 dev** (self-updated since Day 12's
  0.31.0: 1768 actions / 35 namespaces — blueprint 131, animation 206, import 19, editor 76, mesh 212, ai 230; record
  the delta), licence valid to 2026-10-15 (`last_check_utc 2026-09-25T13:09:39Z`), PIE off, 0 dirty packages, the two
  persisted toolsets loaded (launch proof #3), `L_Valley` open, no shader batch in the log (warm DDC).
- `DT_GamePass`: Day01–12 `Done`, Day13/14 `Locked` (matches the board). Save slot `ChallengeSlot.sav` from 19:54 Day 12.
- `MeshPartition.ReportSectionStatus` (via `run_console_command`): `CragTerrain`, `ShelfTerrain`, `ScreeTerrain` — every
  variant (`Common_GameplayData`, `HighEndPlatform_RenderData`, `LowEndPlatform_RenderData`) **Missing**, 0 compiled
  sections. The engine's Build-menu path (`WorldPartitionMeshPartitionBuilder.cpp:571`) spawns
  `UnrealEditor-Cmd "<uproject>" <map> -run=WorldPartitionBuilderCommandlet -AllowCommandletRendering
  -Builder=WorldPartitionMeshPartitionBuilder -ReuseMode=<ForceRebuild|ByModifierHash|ByPackageHash|ValidateHashes>
  -log=WPMeshPartitionBuilderLog.txt -SCCProvider=<name>` and reloads the world package afterwards — so the commandlet
  is the supported route; run it with the editor closed (the C++ cycle closes it anyway) and let the relaunch reload.
- Packaging state: the game target `Challenge` (Type Game, V7, 5.8 include order) has **never been built**
  (`Binaries/Win64` holds only `UnrealEditor-Challenge.dll`); no `Saved/StagedBuilds`, no `Saved/Cooked`;
  `Config/DefaultGame.ini` has no `[/Script/UnrealEd.ProjectPackagingSettings]` section; `GameDefaultMap` =
  `L_Valley`; toolchain = VS 2026 Community (MSVC 14.50.35726) + Windows SDK 10.0.28000 (built the editor target on
  Day 9); `RunUAT.bat`, `UnrealEditor-Cmd.exe`, `UnrealPak.exe` present; 122 GB free on C:. UAT logs land in
  `%APPDATA%/Unreal Engine/AutomationTool/Logs/C+Program+Files+Epic+Games+UE_5.8/`.
- Runtime plugin modules in the package: VRM4U's `VRM4U`, `VRM4ULoader`, `VRM4UCapture`, `VRM4URender` (Runtime;
  `VRM4UCaptureEditor`/`VRM4UImporter` UncookedOnly, `VRM4UEditor`/`VRM4UMisc` Editor), Shovel's `MonolithAudioRuntime`
  (Runtime; deps Core/CoreUObject/Engine/AIModule), `MeshPartition` / `MeshPartitionCompute`, `GameplayAbilities` — all
  **precompiled for `UnrealGame` Development/Shipping** (`<plugin>/Intermediate/Build/Win64/x64/UnrealGame/…/<Module>.precompiled`;
  the engine is an Installed build), so the game target only compiles the `Challenge` module and links the rest.
  `Editor/ChallengeLandscapeTools.cpp` has `#else` stubs for non-editor builds; `Landscape` is a runtime module. The cook
  does NOT build Mesh Partition sections (`MeshPartition.cpp` is almost entirely `WITH_EDITOR`; `ACompiledSection::
  NeedsLoadForTargetPlatform` only filters variants) — the commandlet step is genuinely required. GAS globals are
  initialised by `ChallengeGameInstance` (`InitGlobalData`), `bUseIoStore` is on by default (asset data in `.utoc/.ucas`).
- `-ExecCmds` is queued as deferred commands (`UnrealEngine.cpp:2552`) — too late for the first spawn. The packaged
  exe is started with `-ini:Engine:[ConsoleVariables]:challenge.StartTag=Camp` instead: the override lands in the
  loaded ini hierarchy (`ConfigCacheIni.cpp:1716`), `FEngineLoop::PreInit` applies `[ConsoleVariables]`
  (`LaunchEngineLoop.cpp:2878` → `ApplyCVarSettingsFromIni`, `ConfigCacheIni.cpp:6969`), an unknown key becomes a dummy
  CVar flagged `ECVF_Unregistered|ECVF_CreatedFromIni` (`ConfigUtilities.cpp:419`, log `CVar [[challenge.StartTag:Camp]]
  deferred - dummy variable created`), and when the game module registers the real one (`LoadStartupModules`, before
  `GEngine->Start()`) `AddConsoleObject` copies the value across (`ConsoleManager.cpp:3323`) — so it is set long before
  `InitGame` / `ChoosePlayerStart`. Proof lines in the game log: the `deferred - dummy variable created` line and
  `challenge.StartTag=Camp -> spawning at PS_Camp`.
- Loopback proof for the calendar's reply: `netstat -ano` → `TCP 127.0.0.1:9417 LISTENING 2920` (bound to loopback
  only); a direct HTTP `tools/call` answers but carries `_monolith_warning: "Call Shovel through its MCP server (the
  stdio shovel_proxy), not this HTTP port directly"` — so the suite is driven through the proxy, not curl.
- `challenge_gamepass_set_status` pads a missing / short slot `DayStatus` from the table (all 14 rows) — the Day 6
  smoke A deletes the slot in `pre_pie`, so the Day 6 pair runs LAST in the suite and the Day 13 Done flip restores
  the array; the Day 10 smoke A (`CHALLENGE_SLOT len=14 day10=2`) runs before it.
- `BP_Ranger` EventGraph node ids (for the E-replay wiring): `K2Node_VariableGet_1` (Get VoiceLine),
  `K2Node_CallFunction_1` (GetActorLocation), `K2Node_CallFunction_2` (PlaySoundAtLocation), `K2Node_CallFunction_3`
  (PrintString). `BP_TrainingDummy` (`/Game/Challenge/Characters/Enemies/BP_TrainingDummy`) is a
  `ChallengeEnemyCharacter` (TeamId 2); the player implements no team interface (`NoTeam`, hostile to everyone).
- Schemas verified: `pipeline.release_readiness {target_release?}` (composes `shovel_status`, `decision.list_stale`,
  `risk.get_release_window_hotspots`, `risk.list_conditional_gates`, `source.audit_module_dep_reality`; risk mining is
  live: 67 churn rows, 483 co-change pairs); `editor.validate_map {map?, force_reload}` → `{pie_ready, compile_clean,
  blueprint_errors, nav_built, nav_tiles, player_starts, game_mode, warnings}`; `list_errored_blueprints {}` (loaded
  Blueprints only → Python-load `/Game/Challenge` first); `gas.validate_gas_setup {}` (score 0–10);
  `input.validate_input_mappings {path?, context_paths?}`; `ai.batch_validate_ai_assets {path_filter?, asset_paths?}`;
  `source.audit_module_dep_reality {scan_root?, limit, cursor}`; `build_package {configuration, platform, output_dir,
  skip_cook_if_possible, extra_args, skip_toolchain_check}` (proxy UAT `-build -cook -stage -package -archive`, async
  `task_id` → `build_status`); `editor.package_project {platform, configuration, output_dir, skip_cook_if_possible}`
  (in-editor UAT, `async_job_id`) as the fallback; `run_pie_smoke` takes the spec fields directly as params.

## Deliverables

### A. Start protocol + validators (`Saved/Generated/day13_launch_proof.json`, `day13_validators.json`)
- Launch proof #3 (`toolset.list` 2 persisted, `shovel_status` 0.32.0, the version delta vs Day 12, `dialogs:[]`).
- `challenge_gamepass_set_status {day:13, status:"InProgress"}` → read-back.
- Validators, each recorded verbatim (score / counts / warnings): `editor.validate_map` (nav 1197 tiles expected),
  Python `EditorAssetLibrary.list_assets('/Game/Challenge', recursive)` → `load_asset` every Blueprint / WBP / BT /
  GA / GE → `editor.list_errored_blueprints`, `gas.validate_gas_setup`, `input.validate_input_mappings {path:"/Game/Challenge"}`,
  `ai.batch_validate_ai_assets {path_filter:"/Game/Challenge/AI"}` (the `AIC_Bandit` "No AIPerceptionComponent" row
  is the known Day 11 false positive), `source.audit_module_dep_reality {scan_root:"<project>/Source"}`,
  `pipeline.release_readiness {target_release:"day13"}`, `mesh.validate_game_ready` if its schema is cheap
  (discover first; skip otherwise), `project.get_stats`.
- `day13_objections_proof.json`: the calendar's four objections + the reply, each with what this machine shows —
  loopback bind (`netstat`), licence fields (`shovel_status.license`: state / expires / last check — the only
  outbound check), no metering (no provider keys in `Config/`, `Saved/Config/`), closed source (the Marketplace plugin
  ships `Binaries/` + `Source/` on this dev build — say so plainly). Facts only; the post's copy stays the calendar's.

### B. Regression suite — 14 runs on the fresh instance, BEFORE any change (`day13_suite.json`)
Spec maintenance first (edits in `Saved/Generated/`, recorded as findings):
- `day11_smoke.json`: `must_present` `AIC_Bandit_C_0 sees BP_ChallengeCharacter` → `sees BP_ChallengeCharacter` (index-agnostic).
- `day9_smoke.json`: `duration` 16 → 22, `sees_within_10s` seconds 10 → 16, `chase_within_12s` 12 → 18, the 14.5 s
  state probe → 20.5 s (the probe bandit's random wander; Day 11 ToDo 9).
- `day10_smoke_enemycamp.json`: `player_unhurt` gets `severity:"warn"` (Bandit_1 may aggro the walker; Day 11 ToDo 10).
Run order (Camp first as the warm-up, the slot-resetting Day 6 pair last): `day2_smoke_regression` → `day3_smoke_regression`
→ `day4_smoke` → `day12_smoke_hit` → `day5_smoke` → `day12_smoke_campfire` → `day7_smoke` → `day8_smoke` → `day9_smoke`
→ `day10_smoke_camp` → `day10_smoke_enemycamp` → `day11_smoke` → `day6_smoke_A` → `day6_smoke_B`. Each: `run_pie_smoke`
(the file's JSON as params) → `poll_pie_smoke` until `complete` → `summarize_smoke.py` → `day13_suite_report_<spec>_<session>.json`.
A failing run is re-run once after reading `determinism` + the failed expectation; a second failure is recorded as a
regression (not re-tuned away) unless the cause is the spec. `Saved/Generated/day13_suite_summary.py` collates the
reports into `day13_suite.json` + the markdown table for the log (spec, session, ok, expectations n/n, log_ok, samples,
settle, notes).

### C. C++ polish (one batch, then ONE editor cycle that also builds the game target and the Mesh Partition sections)
- `Characters/ChallengeCharacterBase.cpp` `PerformMeleeSweep`: team filter — `FGenericTeamId::GetTeamIdentifier(this)`
  vs `GetTeamIdentifier(Victim)`; a victim on the attacker's own **valid** team is skipped (bandit ↔ bandit; the
  team-less player still hits the dummy / bandits, bandits still hit the player); the log line keeps its prefix
  (`%s melee sweep: %d victim(s)`, the smokes match `melee sweep: 1 victim`) and appends `, %d friendly skipped`.
  Header comment updated. Include `GenericTeamAgentInterface.h`.
- `AI/ChallengeAIController.{h,cpp}`: `ValidateTarget()` (private, file end) on a 0.5 s looping timer started in
  `OnPossess` — when `TargetActor` is invalid / pending kill / a dead `AChallengeCharacterBase`, `ClearTarget()`
  (clears `TargetActor` + `bCanSeePlayer`, logs `%s forgot %s (gone|dead)`); the timer cleared in `OnUnPossess()`;
  every blackboard write null-guards `GetBlackboardComponent()` (it survives a brain stop but is checked anyway).
  New public `MarkDead()`: stops the brain (`GetBrainComponent()->StopLogic(TEXT("dead"))` — a Safe stop, nothing
  restarts the tree; `StopMovement()`, `ClearFocus(EAIFocusPriority::Gameplay)`, `ClearTarget()`, the validity timer
  cleared) and writes the `State` key = `Dead` with the setter matching `BB_Bandit`'s key type (read with
  `ai.get_blackboard` before writing the code — Name vs String), log `%s: behaviour stopped (dead)`.
- `Characters/ChallengeEnemyCharacter.{h,cpp}`: `OnDeath_Implementation` override — `Super`, then the controller's
  `MarkDead()` when it is an `AChallengeAIController` (plain `AAIController`: `StopLogic` + `StopMovement`), ragdoll
  the mesh (`SetCollisionProfileName("Ragdoll")` — the engine profile ignores Pawn + Visibility, so the body no longer
  blocks the player or traces; `SetSimulatePhysics(true)`).
- `Interaction/ChallengeInteractableActor.{h,cpp}`: `UFUNCTION(BlueprintImplementableEvent) void
  ReceiveInteracted(AActor* InstigatorActor)` called from `Interact_Implementation` after the dispatcher broadcast —
  the E press reaches Blueprints without binding the parameterised dispatcher (Day 12 ToDo 8/11). `BP_Ranger` gets
  the replay after the relaunch: `add_event_node ReceiveInteracted` → `add_node CallFunction PlaySoundAtLocation
  (GameplayStatics)` ← `K2Node_VariableGet_1.VoiceLine`, `K2Node_CallFunction_1.ReturnValue` → `add_node PrintString`
  "CHALLENGE_VOICE replay (E)" → `compile_blueprint` → `save_asset`.
- `source.lint_header` ×3, `verify_symbols` on the new methods, `suggest_build_cs_deps` (no new deps expected).
- **The cycle**: `stop_pie` → `save_packages` clean → Python `unreal.SystemLibrary.quit_editor()` → wait for
  `LogExit: Editor shut down`, then up to 60 s for the process to exit (`Stop-Process` only if it lingers — Day 9) →
  `Engine\Build\BatchFiles\Build.bat ChallengeEditor Win64 Development -Project="<uproject>" -WaitMutex` (foreground,
  `Result: Succeeded`) → in parallel, both in the background with logs under `Saved/Generated/day13_*.log`:
  (a) `Build.bat Challenge Win64 Development -Project=… -WaitMutex` (the game target: pre-validates the package
  compile incl. VRM4U's four runtime modules + `MonolithAudioRuntime`; UBT reuses it during packaging) and
  (b) the Mesh Partition commandlet `UnrealEditor-Cmd.exe "<uproject>" /Game/Challenge/Maps/L_Valley
  -run=WorldPartitionBuilderCommandlet -AllowCommandletRendering -Builder=WorldPartitionMeshPartitionBuilder
  -ReuseMode=ByPackageHash -SCCProvider=None -log=WPMeshPartitionBuilderLog.txt -unattended` (`-AllowCommandletRendering`
  is not required — the builder overrides `RequiresCommandletRendering()` to false — kept because the Build menu passes
  it; `-SCCProvider=None` is a valid provider; poll `Saved/Logs/WPMeshPartitionBuilderLog.txt` for one
  `LogMegaMeshEditor: -- <guid> Build Mesh Partition <name> (3 Variants, 0 Existing Compiled Sections` line per terrain
  and the `[i / N]` progress; it saves the `ACompiledSection` actors as OFPA packages under
  `Content/__ExternalActors__/Challenge/Maps/L_Valley/` plus the `AMeshPartitionDataLayerContainer` package (and maybe
  `WorldDataLayers`) — count the new files before / after; budget 15 min, the WP load precedes the first build line)
  → relaunch detached (`Start-Process UnrealEditor.exe "<uproject>"`) → `/health`, licence `valid`, ToolSearch reload,
  `toolset.list` → `MeshPartition.ReportSectionStatus` → every variant **UpToDate** → `source.trigger_project_reindex`
  → `day13_cpp_cycle.json` (UBT times / action counts, the commandlet's section counts, the section status before / after).
  Fallbacks: the game target fails in VRM4U → read the error; if it is inside VRM4U, restrict the plugin entry in
  `Challenge.uproject` to `"TargetAllowList":["Editor"]` (the plugin stays enabled — never removed) and flag it in the
  log + reply; the commandlet fails → `-ReuseMode=ForceRebuild` once, then keep the PIE-per-session behaviour and
  record that the packaged crag is untested (Day 14 note).

### D. Post-cycle verification
- `validate_map` → `list_errored_blueprints`; a plain PIE at `EnemyCamp` (warm-up + `list_dirty_packages` after
  `stop_pie`: with persisted sections the ~6 ghost packages per session should be gone — record either way).
- `BP_Ranger` replay wiring (above) → save.
- Re-runs on the new code: `day11_smoke`, `day9_smoke`, `day12_smoke_campfire` (a second `CHALLENGE_VOICE` on E),
  `day12_smoke_hit`, `day8_smoke` (the cave on persisted sections), `day4_smoke`.
- **Day 13 smoke** `day13_smoke_team.json` (marker `CHALLENGE_DAY13`, 30 s, `StartTag EnemyCamp`, `settle_timeout 20`,
  `pre_pie.python` deletes `ChallengeSlot` so the respawn is deterministic — `RespawnPlayer` falls back to
  `ChoosePlayerStart`, which honours `challenge.StartTag=EnemyCamp`, so Manny respawns beside the mob): samples
  `state1` / `sees1` / `hp1` (Bandit_1 by its Day 11 UAID tail root), `state2` / `sees2` (Bandit_2), `player_hp` (gas),
  `respawns` (game_mode `RespawnCount`); probes: 1.0 s Python noise `max_range 2000` at the Day 11 spot (pulls Bandit_1
  only), 5–9 s the Day 11 duel (`do_attack()` ×4 as Bandit_1 closes → it dies), 11.5 s `apply_health(35 − hp)` (Manny
  to 35 HP so two bandits kill him in ~6 s), 12.0 s noise `max_range 6000` (Bandit_2 + Bandit_3 mob Manny → he dies →
  respawn), 29.0 s state line. `must_present`: `melee sweep: 1 victim`, `friendly skipped`, `behaviour stopped (dead)`,
  `forgot`, `Respawned`; `must_absent`: `3 victim(s)` (a `2 victim(s)` line is legitimate — the team-less player's own
  sweep can catch two bandits; the filter is proven by `friendly skipped`). `expect`: `bandit1_dies` hp1 becomes_within
  0 in 12 s · `dead_state` state1 becomes_within `Dead` in 12 s · `dead_tree_silent` state1 eq `Dead` always, window
  13–30 s · `mob_hits` player_hp lt 100 ever · `no_respawn_before_mob` respawns eq 0 always, window 0–12 · `respawned_once`
  respawns eq 1 final · `sees2_drops` sees2 `falling_edges` value 1, `severity:"warn"` (the op's exact semantics are
  undocumented — a refused shape costs one call, not a run; no `sees2_final`, a re-acquire after the respawn is
  legitimate) · `clean_log`. Tune ranges on the live run; keep every report.
- Screenshots: `day13_01_pie_mob.png` (three bandits, the HUD dropping, native + HUD), `day13_02_pie_ragdoll.png`.

### E. Package (`day13_package.json`)
- `Config/DefaultGame.ini` += `[/Script/UnrealEd.ProjectPackagingSettings]` with `BuildConfiguration=PPBC_Development`
  and `+MapsToCook=(FilePath="/Game/Challenge/Maps/L_Valley")` (Bash; the `config` namespace is read-only).
- `build_package {configuration:"Development"}` → `task_id` → `build_status` every few minutes. The Day 5 wrapper bug
  (`.rc` never written → `failed` after ~10 min) may hit this task too: the truth is the UAT `Log.txt` (`BUILD SUCCESSFUL`
  / `AutomationTool exiting with ExitCode=0`), `tasklist` (`AutomationTool`, `UnrealEditor-Cmd` cooking) and
  `Saved/StagedBuilds/Windows/Challenge.exe`. Fallback if the proxy refuses (toolchain preflight / lock): `editor.package_project
  {configuration:"Development"}` (async job); last resort `RunUAT.bat BuildCookRun -project=… -platform=Win64
  -clientconfig=Development -build -cook -stage -package -archive -archivedirectory=… -pak -unattended -utf8output`
  from a background Bash. Docs are written while the cook runs.
- Record: task id, wall time per phase (UBT / cook / stage / pak), archive size (`du -sh`), the file list, and the
  "what was cooked" oracle = `Saved/Cooked/Windows/Challenge/Content/**` (greps: `L_Valley`, `SK_Ranger`,
  `MS_ThemeValley`, `BT_Bandit`, `MPD_Crag`, the `__ExternalActors__` compiled sections; NO `ShovelToolsets` / `Python`);
  `UnrealPak.exe <.pak> -List` shows only the loose files under IoStore (try `-List` on the `.utoc`, record either way);
  cook warnings count (`LogCook: Warning`), the cooked WP cells.
- `Scripts/run_packaged.ps1` (kept dev tool): `Start-Process Saved/StagedBuilds/Windows/Challenge.exe -ArgumentList
  '-windowed -ResX=1280 -ResY=720 -log -ini:Engine:[ConsoleVariables]:challenge.StartTag=Camp' -PassThru` → 45 s →
  GDI screen capture (`System.Windows.Forms` / `System.Drawing`, tested: pwsh 7.6.6, 4384×3172) →
  `Saved/Screenshots/Challenge/day13_03_packaged_camp.png` → optional `AppActivate` + `SendKeys "{TAB}"` → 3 s →
  `day13_04_packaged_board.png` (focus on an RDP session may fail silently — the board proof is the log line, the
  second capture is a bonus) → `Stop-Process` → copy `Saved/StagedBuilds/Windows/Challenge/Saved/Logs/Challenge.log` →
  `Saved/Generated/day13_packaged_run.log`. Checks: `LoadMap … L_Valley`, `CVar [[challenge.StartTag:Camp]] deferred`,
  `challenge.StartTag=Camp -> spawning at PS_Camp`, `ChallengeAIController … possessed BP_Bandit` ×3, `GamePassBoard
  built: 14 rows` (if Tab landed), `MonolithAudioRuntime` loaded, no `Failed to load` / `LogStreaming: Error` /
  `MeshPartition` errors, the crag sections loaded; the HUD visible in the capture.

### F. End protocol
`list_dirty_packages` → `save_packages` → `validate_map` → `list_errored_blueprints` → `challenge_gamepass_set_status
{day:13, status:"Done"}` + `get_data_table_rows` + Python slot read (`DayStatus` = 12×2, 2, 0) → `challenge.StartTag Camp`
→ `start_pie` → ~3 s → `capture_viewport {include_hud:true}` → `day13_05_pie_camp_end.png`; PIE stays running at `Camp`.

### G. Docs / memory
- `Docs/challenge-game-pass.md`: board row 13 ✅ + date + the proof summary; protocol paragraph "**Validation +
  packaging** (Day 13)" (the suite order + slot rule, the Mesh Partition commandlet line, the game-target pre-build,
  the `build_status` truth sources, the `-ini:` launch line, `run_packaged.ps1`); Day 13 brief "Done" pointer; "Since
  Day 13" notes for Day 14 (the packaged exe + launch line for filming, persisted sections for `LS_CaveFly`, the
  ragdoll death for the chase shot, `day13_smoke_team.json` in the suite); Day 13 log (deliverables, validators table,
  the suite table, C++ polish, the cycle, package table, the packaged run, actions per namespace, findings / ToDos);
  claim-ledger row 13; registry rows; the Day 11 ToDo 8 / Day 8 packaging ToDo closed.
- `Docs/challenge-game-pass-plan.md`: Day 13 brief pointer; append this section as "# Day 13 execution plan" + Outcome.
- Memory: `challenge-game-pass-sessions.md` (Day 13 done; next Day 14 = the montage; what Day 13 left: the package,
  the launch line, persisted sections, the suite), `shovel-environment-quirks.md` (0.32.0 findings: `build_package`
  status behaviour, direct-HTTP warning, the commandlet route, anything new), `MEMORY.md` hooks.

## Steps (in order)
0. Start protocol (§A first half) → `day13_launch_proof.json`.
1. Validators (§A) → `day13_validators.json`, `day13_objections_proof.json`.
2. Spec maintenance + the 14-run suite (§B) → `day13_suite.json`.
3. C++ batch + lint (§C) → the cycle (quit → UBT editor → UBT game ‖ Mesh Partition commandlet → relaunch → status) →
   `day13_cpp_cycle.json`.
4. Post-cycle checks, the ranger replay wiring, the re-runs, the Day 13 smoke (§D).
5. `DefaultGame.ini` + `build_package` (§E) — while it cooks: the Day 13 log draft, the memory drafts.
6. The packaged run (§E) → screenshots + `day13_packaged_run.log` → `day13_package.json`.
7. End protocol (§F).
8. Docs + memory (§G); append this plan + Outcome to `Docs/challenge-game-pass-plan.md`.

## Verification (what "done" means)
- Launch proof recorded; validators recorded with their scores (`validate_map pie_ready`, GAS score, 0 errored
  Blueprints after loading `/Game/Challenge`, input mappings clean, AI validators = the one known false positive,
  `audit_module_dep_reality` 0 real misses, `release_readiness` envelope).
- Suite: 14 reports, each `ok:true` (or a documented regression with a re-run); the three spec edits recorded.
- C++: UBT `Result: Succeeded` for `ChallengeEditor` AND `Challenge` (game); `ReportSectionStatus` UpToDate for the
  three terrains; the re-runs green; the Day 13 smoke proves `friendly skipped`, a silent dead tree and the dropped
  sight after the respawn; the ranger replays the line on E.
- Package: `Saved/StagedBuilds/Windows/Challenge.exe` + containers; the container list has the level, the generated
  assets and the compiled sections and no `ShovelToolsets`; the packaged game boots to `L_Valley` at `PS_Camp` with the
  HUD (capture) and a clean log; sizes / times / task id in `day13_package.json`.
- `validate_map` clean; `DT_GamePass` Day13 = Done and the slot `DayStatus` restored; PIE running at `Camp`;
  docs / plan / memory updated; no git commit.

## Risks / fallbacks
- **The proxy drops** during the quit / relaunch (expected — editor-down mode): reconnects on its own or via `/mcp`;
  everything editor-side waits for `/health` + licence `valid`; the UBT / commandlet / UAT steps run from Bash.
- **The quit lingers** (Day 9): `Stop-Process` after `LogExit`; never `taskkill` a live editor.
- **Game-target compile** breaks in our code (editor-only include unguarded) → fix + rebuild; a link failure in a
  precompiled plugin module (VRM4U / `MonolithAudioRuntime`, unlikely — both ship `UnrealGame` precompiled objects) →
  read the error; VRM4U → the `TargetAllowList` fallback above, flagged; `MonolithAudioRuntime` → a Shovel finding,
  package without it only if the user decides (stop and report).
- **Ghost packages**: the post-cycle "no ghost dirty packages after PIE" check only means something if all three
  variants of all three terrains report UpToDate — a partial build leaves PIE creating the rest.
- **The commandlet** needs the GPU (`-AllowCommandletRendering`; the editor renders on this RDP session, so should it);
  it could take long on the crag's booleans — 15 min budget, log tail polled.
- **`build_package` status lies** (wrapper bug) → the UAT log is the oracle; a real failure → `errors[]` / the cook log;
  the cook may take 20–40 min on first run (shaders for SM6 + the WP cells) — budgeted.
- **Save slot** semantics: the Day 6 pair resets it; the Done flip pads it; the Day 10 A expectation is honoured by
  order.
- **The packaged spawn tag**: if `-ini:` does not reach the CVar, the log tells (`matched no PlayerStart` absent and
  no `spawning at` line) → record and accept the default PlayerStart for the capture (the checkpoint / URL option
  becomes a Day 14 ToDo).
- **Scope**: no new content beyond the ranger replay; no landscape / foliage / terrain edits; no `git add/commit`;
  `.md` only under `Docs/`; VRM4U never removed from the `.uproject`; `QUIT_EDITOR` never through the console;
  the deny-listed GAS cue actions never called; `crash_restart_editor {force}` never used.

**Outcome (2026-09-27)** — every deliverable landed, with these deviations: (1) two suite specs needed fixes before they were green (the Day 2 walker into the Day 4 dummy, the Day 9 HP floor after the lengthening — later a warning) and the Day 13 team smoke needed a second C++ pass (a dead bandit's perception kept writing `bCanSeePlayer`) plus two spec fixes (no `player_pawn` sample across a respawn, a probe typo); (2) the game target had never been built — `ALandscape::ForceLayersFullUpdate` needed a `WITH_EDITOR` guard and two C4458 shadowing errors were fixed; (3) the Mesh Partition commandlet took four launches (Git Bash path conversion, a PowerShell token problem) and 23 s to build; (4) `build_package` needed four calls: the default archive dir deletes the staged exe, the default layout is a Zen store, `-pak -iostore` gave the self-contained 1.3 GB archive, a fourth run after resaving `M_Valley` / `BP_Campfire`; (5) the packaged launcher had to learn that the archive-root exe is a bootstrap; (6) `search_logs` alternation and `verify_symbols` on private methods did not work (known). The suite ended 14 + 1 specs green on the final code (the Day 9 floor recorded as a warning), the package boots at the camp and at the cave, `validate_map` clean, Day13 Done, PIE at `Camp`.

# Day 14 execution plan (session 2026-09-27, after Day 13)

> The full 14-day master plan (briefs + the Day 2–13 execution plans) lives in `Docs/challenge-game-pass-plan.md`.
> This file holds only the current day. After approval this section is appended to the Docs copy (step 8).

## Context

Day 14 is the calendar's **Fri 09-18 — two-week wrap + forward CTA**: *"30-second cut of the fortnight's best 4
clips, back to back, no narration"* (post: "terrain from a sentence, an AI that plays the game to prove its own
work, a crash fixed before the dialog closed"; reply = the hard CTA). The board's build goal: **`render_sequence
LS_ValleyOrbit` + `LS_CaveFly` (MRP PNGs), `capture_pie_movement_clip` for ability + HUD and the chase
(`include_ui`), a headless Blender VSE encode → `Saved/Renders/Shovel_TwoWeeks_30s.mp4`; end: `LS_Wrap` play, then
PIE at `Camp` for the real playthrough**. Record render job ids, output paths, the final mp4. The master plan's four
shots: (1) valley orbit — Day 1's terrain, (2) ability + HUD — the Day 4 GAS / smoke proof, driven by the harness
itself, (3) bandit chase ending on the Day 13 ragdoll kill — Day 11's AI, (4) cave flythrough — Day 8's mesh terrain.
The claim ledger's row 14 ("Two weeks in 30 seconds") and the Day 9 row's open receipt (a *failing* async job) are
closed today. This is the last calendar day: afterwards every board row is ✅.

**Session-start facts (verified 2026-09-27 ~14:30 local, read-only)**
- Same editor instance as the end of Day 13 (log `Saved/Logs/Challenge.log`, started 11:14): Shovel **0.32.0**
  (1768 actions / 35 namespaces), licence valid to 2026-10-15, **PIE off** (the user stopped it), 0 dirty packages,
  `dialogs:[]`. `DT_GamePass` Day01–13 `Done`, Day14 `Locked`.
- **Movie Render Pipeline is loaded**: the plugin is not in `Challenge.uproject` (`EnabledByDefault:false`) but
  `Shovel.uplugin` depends on `MovieRenderPipeline` + `LevelSequenceEditor`, so `unreal.MoviePipelineQueueSubsystem`
  exists in this editor (checked from Python) and `sequencer.render_sequence {sequence_path, output_directory,
  resolution_x, resolution_y}` ("via Movie Render Pipeline, async, PNG frames") can run. No MRP settings are exposed by
  the action (no UI pass — UMG is not composited, hence the PIE captures for shots 2/3).
- Sequences on disk: `LS_ValleyOrbit` (12 s, 30 fps, `Cam_Orbit` bound, one camera-cut section; 360 frames) and
  `LS_CaveFly` (8 s, 30 fps, `Cam_Cave`; 240 frames) — display rate read via `get_info` (`display_rate 30/1`,
  `tick_resolution 24000`). Cameras: `Cam_Orbit` at (−7794, −6500, 3500) and `Cam_Cave` parked at (12850, 14060,
  180), both 35 mm on the 23.76 × 13.365 (16:9) filmback, non-spatial. **`Cam_Chase` and `Cam_Campfire` do not exist**
  (the geography table lists them for today). **No lights in the level** besides the sky rig (0 point/spot lights) —
  the cave interior is unlit (Day 8 finding 9).
- Nothing rendered yet: no `Saved/Renders/`, no montage script; `Scripts/Blender/` holds `build_ranger.py`,
  `concept_scene.py`, `walk_cycle.py` (the `run_script` contract: globals `bpy, inputs, output_dir, outputs,
  progress`; jobs land in `Saved/Shovel/Blender/jobs/run_script_<stamp>/`). Blender 5.2.1 detected at `C:/Program
  Files/Blender Foundation/Blender 5.2/blender.exe`, no session open (the worker starts on demand). No ffmpeg on PATH
  (Blender's bundled one does the H.264). Host Python 3.13 has PIL (no numpy). 114 GB free.
- `editor.capture_pie_movement_clip` (schema read): same model as `run_pie_smoke` + a viewport frame every
  `capture_interval` (**clamped 0.05–5 s**, i.e. ≤ 20 fps on the game clock), `include_ui` (offscreen Slate composite
  — the HUD lands in every frame), `view_target_actor` (`SetViewTarget` by label — `Cam_Chase`), `probe_scripts`,
  `input_events`, `stages.pre_pie`, `actor_setup`, `time_dilation` (0.01–10, "slowing time yields MORE frames across
  the same motion"), `clock: game|wall` (governs `duration`, `capture_interval` and every `at_seconds` together),
  `settle` (default on), `unthrottle` (default on — load-bearing for a backgrounded editor), `discard_first_frames`
  (default 1), `output_path`, `max_samples`; frames are **viewport-native** — the docked PIE viewport is 2620 × 2684
  (`day13_05_pie_camp_end.png`), with the HUD bottom-left (STAMINA / HEALTH bars at x 20–340, y 2360–2560).
  `capture_viewport` has a `resolution` override, the clip capture does not. `start_pie` is in-viewport by definition;
  `LevelEditorPlaySettings` is not exposed to Python (`unreal.LevelEditorPlaySettings` missing) — see Route A below.
- Day 13 team-smoke building blocks reusable for shot 3 (`Saved/Generated/day13_probe_{noise1,walk1,duel}.py`):
  `pre_pie` = `challenge.StartTag EnemyCamp` + slot delete; 1.0 s noise at (5800, 4200) `max_range 2000` (pulls
  `Bandit_1` only), 1.5 s walker to (6500, 3600) for 3.5 s, 8.0 s duel (a 0.35 s step + `do_attack()` every 1.6 s, 5
  swings max, the bandit dies within 12 s → `MarkDead` + ragdoll). Bandit roots by UAID tail `actor:1853479443`.
- Shot 2 building blocks: `PS_Camp` (0, −4000, 200) yaw 90 faces the dummy at (0, −3750) 2.5 m ahead; a `do_attack()`
  from the spawn hits it (Day 4/12 smokes: −25 per hit, stamina −10); four hits → `OnDeath` → since Day 13 the
  controller-less dummy **ragdolls**. Day 4 clip note: yaw the camera ~30° off the dummy so it is not hidden behind
  Manny (`set_control_rotation yaw 58`).
- Day 12 note for the wrap: `StopAmbientMusic` silences the wind (no audio in the montage anyway); the campfire shot
  content (`NPC_Ranger` walking at (−2700, −2650), `ConceptBoard` at (−3350, −2650) yaw 45, `Campfire` at (−3000,
  −3000)) is the in-engine stand-in for the HUD shot in `LS_Wrap`.
- Blender 5.x VSE API: `scene.sequence_editor_create()`, `se.strips.new_image(name, filepath, channel, frame_start,
  fit_method='FILL'|'FIT'|'STRETCH'|'ORIGINAL')` + `strip.elements.append(basename)` for the rest of an image
  sequence, `strip.frame_final_duration`, `strip.crop.min_x/max_x/min_y/max_y`, `strip.transform.offset_x/offset_y/
  scale_x/scale_y`, `blend_type='ALPHA_OVER'`; output `image_settings.file_format='FFMPEG'`, `ffmpeg.format='MPEG4'`,
  `codec='H264'`, `constant_rate_factor='HIGH'`, `audio_codec='NONE'`, `bpy.ops.render.render(animation=True)`;
  self-check `bpy.data.movieclips.load(mp4).frame_duration / size / fps`.

## Deliverables

### A. Start protocol + pre-flight (`Saved/Generated/day14_launch_proof.json`)
- `toolset.list` (2 persisted), `shovel_status`, `is_pie_active`, `list_dirty_packages`, `validate_map` →
  `challenge_gamepass_set_status {day:14, status:"InProgress"}` → read-back.
- Failing-job receipt for the claim ledger (Day 9 row): `sequencer.render_sequence {sequence_path:
  "/Game/Challenge/Cinematics/LS_DoesNotExist", output_directory:"<project>/Saved/Renders/00_BadPath", 1920, 1080}` —
  record whether it refuses synchronously or returns a job that ends `completed` + `isError` (`shovel_get_async_job`);
  no side effects either way. → `day14_render_jobs.json` (all jobs of the day).
- Cave light (the Day 8/12/14 carry-over): Python spawns two Movable `PointLight` actors, `Torch_CaveChamber` at
  (13000, 14100, 330) and `Torch_CaveBend` at (12400, 13500, 250) (warm 2800 K-ish colour (255, 190, 120), intensity
  ~6000 cd, attenuation 2500, cast shadows on, `bIsSpatiallyLoaded=false`, folder `Challenge/Cave`); proof =
  `capture_viewport` from inside the chamber (editor camera at (12450, 13900, 200) looking at (13000, 14100, 150)) →
  `day14_01_cave_lit.png` (must not be black: `capture_validity.mean_luma` recorded).
- Cameras (Python `spawn_actor_from_class(CineCameraActor)` + label + `bIsSpatiallyLoaded=false`; framing chosen
  first with `editor.move_camera` / `look_at` + `capture_viewport` — two candidates each, the winner recorded):
  `Cam_Chase` ≈ (7400, 2300, 400) looking at (6300, 3700, 100) (yaw ≈ 128°, pitch ≈ −10°, 24 mm — the bandit runs at
  Manny with the camp props in the background; alternative: the side view from (8000, 3800, 420) yaw 180);
  `Cam_Campfire` ≈ (−3600, −3750, 260) looking at (−3000, −2850, 90) (the board, the ranger and the fire, 28 mm).
  Sequences for `LS_Wrap`: `sequencer.create_sequence LS_Chase {duration:7.5, camera_name:"Cam_Chase"}` +
  `add_camera_cut` at 0 (static); `create_sequence LS_Campfire {duration:7.5, camera_name:"Cam_Campfire"}` + a 2 m
  push-in (`add_keyframe` at 0 and 7.5 after `mesh.move_actor`) + `add_camera_cut`. `save_packages`.

### B. Shots 1 + 4 — MRP renders (`day14_render_jobs.json`)
- `run_console_command "challenge.StartTag Camp"` → `render_sequence LS_ValleyOrbit {output_directory:
  "<project>/Saved/Renders/01_Orbit", 1920, 1080}` → `async_job_id` → `shovel_get_async_job` every ~60 s until
  `completed` (MRP runs its own PIE session — nothing else touches PIE meanwhile; docs are drafted in between) →
  count the PNGs (expect 360), view frame 0 / 180 / 359 with the Read tool, record the wall time.
- `challenge.StartTag EnemyCamp` (keeps Manny out of the cave frames; the crag cells sit inside the default WP loading
  range from there) → `render_sequence LS_CaveFly` → `04_Cave` (expect 240 frames); view frames 0 / 135 / 239 — the
  chamber frames must show rock, not black (the torch + Lumen through the mouth). If still dark: raise the torch
  intensity ×3 and re-render (one retry, recorded).
- Failure fallback for either render: `editor.capture_sequence_frames` is Niagara-only, so the fallback is
  `open_sequence` + `set_playback_position` + `capture_viewport {resolution:[1920,1080]}` at 30 fps via a host-side
  loop only if MRP is broken (recorded as a finding); expected not to be needed.

### C. Shots 2 + 3 — PIE captures (`day14_clip_ability.json`, `day14_clip_chase.json`, reports `day14_clip_report_*.json`)
**Frame geometry — Route A first, Route C as the fallback (decided by one 3 s probe clip):**
- Route A (1920 × 1080 native frames): from Python `s = unreal.load_object(None,
  "/Script/UnrealEd.Default__LevelEditorPlaySettings")` → `set_editor_property("new_window_width", 1920)`, `…height
  1080` (read back). Run a 3 s `capture_pie_movement_clip` and read the frame size: if the harness honours a
  new-window PIE the frames are 1920 × 1080 and the VSE uses them 1:1. (If `set_editor_property` refuses or the
  frames stay 2620 × 2684 → Route C; the probe result is a finding either way.)
- Route C (viewport-native frames, near-square): the VSE script takes each frame twice — the scene strip
  `fit_method='FILL'` (a centred 16:9 crop: Manny's head to feet stay in frame; the HUD region is lost) plus, for the
  HUD shot only, a second strip of the same files on channel 2 cropped to the HUD rectangle (source px x 0–420,
  y 2330–2600) and placed bottom-left (`transform.offset`, `ALPHA_OVER`) at the same scale — the HUD reads as native.
- Frame pacing (both routes): the game-clock cap is 20 fps, so the clips run on `clock:"wall"` with
  `time_dilation:0.25` and `capture_interval:0.1333` wall s = 1/30 game s (30 game-fps at ≥ 7.5 ticks/s wall — the
  10 MB native PNGs cost ~150 ms each; 1080p far less); `duration` and every `at_seconds` are wall seconds (game × 4);
  `settle:true`, `settle_timeout 20`, `unthrottle:true`, `discard_first_frames:1`, `max_samples:5`. The frame count
  over the wanted window is what the VSE uses (a 26–30 fps capture plays ≤ 13 % fast — accepted and recorded).
  Check `determinism.dt` on the probe clip (the Day 9 333 ms case).
- **Shot 2 — ability + HUD** (`marker CHALLENGE_DAY14A`, `include_ui:true`, `output_path Saved/Renders/02_Ability`,
  9 game s = 36 wall s): `pre_pie` console `challenge.StartTag Camp` (+ slot delete); probes (game s → wall s ×4):
  0.3 s `pc.set_control_rotation(Rotator(0, 58, 0))`; `do_attack()` at 1.5 / 3.0 / 4.5 / 6.0 s (each −25 → the
  dummy ragdolls on the fourth, stamina 100 → 60 on the HUD); `sample_spec` `dummy_hp` (gas, root
  `actor:BP_TrainingDummy`), `stamina` (player, gas); `expect` `dummy_hp eq 0 final`, `stamina lt 100 ever`;
  `must_present` `melee sweep: 1 victim` ×4, `BP_TrainingDummy_C_… died`; `clean_log`.
- **Shot 3 — chase** (`marker CHALLENGE_DAY14B`, `view_target_actor:"Cam_Chase"`, `include_ui:false`, `output_path
  Saved/Renders/03_Chase`, 14 game s = 56 wall s): `pre_pie` = the Day 13 team-smoke stage (StartTag `EnemyCamp` +
  slot delete); probes = `day13_probe_noise1` at 1.0 s, `day13_probe_walk1` at 1.5 s, `day13_probe_duel` at 7.5 s
  (5 swings max; the bandit dies ≈ 11–12 s and ragdolls; the Day 13 state/`forgot` lines follow); samples `state1` /
  `hp1` of `actor:1853479443`; `expect` `hp1 becomes_within 0 in 13 s`, `state1 eq Dead final`; `must_present`
  `behaviour stopped (dead)`, `friendly skipped` absent is fine (one bandit); `must_absent` `BP_ChallengeCharacter_C_0
  died` (Manny survives one bandit). The `view_target` block of the report proves `Cam_Chase` was the view.
- Each clip: `capture_pie_movement_clip` → `poll_pie_smoke` until complete → `summarize_smoke.py` → the report file;
  view 3 frames per clip with the Read tool; pick the 225-frame windows (shot 2 ≈ frames 30–255; shot 3 = the 7.5 s
  ending ~1 s after the kill) and record them in `day14_montage.json`. A bad take (bandit never seen, uniform frames,
  `captured_ok:false`) is re-run once after reading `determinism` + `capture_validity`; the second result stands.
- Stills for the log: `day14_02_orbit_f180.png`, `day14_03_ability_kill.png` (the ragdolled dummy + HUD),
  `day14_04_chase_kill.png`, `day14_05_cave_chamber.png` — copies of the chosen frames into `Saved/Screenshots/Challenge/`.

### D. Montage (`Scripts/Blender/montage_vse.py`, `day14_montage.json`)
- New kept script (the Day 12 folder convention; the brief's `Scripts/montage_blender.py` name is recorded as
  renamed): runs under `blender.run_script` (globals) **or** `blender.exe -b -P … -- <json>` (argv fallback). Inputs:
  `fps 30`, `size [1920,1080]`, `clips:[{name, dir, pattern, start, count, fit, hud:{crop, offset}?}]` (4 × 225
  frames in order orbit → ability → chase → cave; frame windows from C), `out_path` (absolute
  `Saved/Renders/Shovel_TwoWeeks_30s.mp4`), `contact_frames [1, 226, 451, 676, 900]`. Steps: fresh scene → VSE image
  strips (`FILL`, HUD overlay strip when Route C) → H.264 MPEG-4, CRF high, no audio → render animation → copy the
  mp4 into `output_dir` too → self-check by `bpy.data.movieclips.load` (frame_duration 900, size 1920 × 1080, fps 30)
  → contact PNGs (`Shovel_TwoWeeks_30s_f####.png`, one render per contact frame with the mp4 loaded as a movie strip)
  → `outputs {mp4, frames, size, fps, bytes, contact_pngs}`; `progress()` per clip.
- Call: `blender.run_script {code:"exec(open(r'<project>/Scripts/Blender/montage_vse.py').read(), globals())",
  inputs:{…}, clear_scene:true, timeout_s:900}` → `shovel_get_async_job` until complete (the editor stays free; a
  `run_script` job record with `outputs` is the montage receipt). Verify: the mp4 exists (size), the five contact
  PNGs viewed with the Read tool (orbit / HUD kill / chase / cave / last frame), the self-check numbers. Fallback:
  the same script headless from Bash (`"…/blender.exe" -b -P Scripts/Blender/montage_vse.py -- <json>` → the
  console output is the receipt).

### E. `LS_Wrap` (in-engine master) + end protocol
- `sequencer.create_sequence LS_Wrap {duration:30, path:/Game/Challenge/Cinematics}` → Python adds a
  `MovieSceneCinematicShotTrack` with four shot sections: `LS_ValleyOrbit` 0–7.5 s, `LS_Campfire` 7.5–15,
  `LS_Chase` 15–22.5, `LS_CaveFly` 22.5–30 (`add_section` → `set_sequence` → `set_start_frame_seconds` /
  `set_end_frame_seconds`); fallback if the shot track fights back: `add_camera_cut` ×4 (`Cam_Orbit` 0, `Cam_Campfire`
  7.5, `Cam_Chase` 15, `Cam_Cave` 22.5) — recorded which one landed. `get_info` → `save_packages`.
- End: `list_dirty_packages` → `save_packages` → `validate_map` → `list_errored_blueprints` →
  `challenge_gamepass_set_status {day:14, status:"Done"}` + `get_data_table_rows` (all 14 `Done`) + the slot read
  (`DayStatus` = 14 × 2) → `open_sequence LS_Wrap` → `play` → ~3 s → `capture_viewport` → `day14_06_wrap_play.png`
  (black is the Day 8 finding — recorded either way) → `stop` → `challenge.StartTag Camp` → `start_pie` → ~3 s →
  `capture_viewport {include_hud:true}` → `day14_07_pie_camp_end.png`; **PIE stays running at `Camp`** (the real
  playthrough is the user's).

### F. Docs / memory
- `Docs/challenge-game-pass.md`: board row 14 ✅ + date + proof summary (the mp4 path, the four job/session ids) and
  a one-line "all 14 rows done" note under the board; protocol paragraph "**Montage** (Day 14)" (MRP through
  `render_sequence`, the PIE-clip pacing rule, the frame-geometry route, the VSE script + `run_script` call, the
  failing-job shape); Day 14 brief "Done" pointer; Day 14 log (deliverables, how it went, actions per namespace,
  the render table — job id / frames / wall time / output dir, the clip tables — session id / frames / dt / window,
  the montage table, `LS_Wrap`, clip notes = the calendar's post mapped to the four shots, findings / ToDos, the
  carry-over roll-up); claim ledger rows 9 (failing job) and 14 filled; registry rows (cameras, lights, sequences,
  `Scripts/Blender/montage_vse.py`, `Saved/Renders/`); the geography table's cine-camera row updated.
- `Docs/challenge-game-pass-plan.md`: Day 14 brief "Done" pointer; append this section as "# Day 14 execution plan"
  + "**Outcome (2026-09-27)**".
- Memory: `challenge-game-pass-sessions.md` (Days 1–14 done — the calendar is complete; what a follow-up session
  would pick up: the open ToDo roll-up, the Shovel bug reports, a Shipping build), `shovel-environment-quirks.md`
  (Day 14 bullet: `render_sequence` facts, the clip-capture pacing / geometry facts, the VSE encode, the failing-job
  shape), `MEMORY.md` hooks.

## Steps (in order)
0. Start protocol + the failing-job receipt (§A) → `day14_launch_proof.json`, `day14_render_jobs.json` (started).
1. Cave torches + `Cam_Chase` / `Cam_Campfire` + `LS_Chase` / `LS_Campfire` (§A) → `day14_01_cave_lit.png`, save.
2. Render `LS_ValleyOrbit` (§B) — while it runs: write `Scripts/Blender/montage_vse.py` and the two clip specs.
3. Render `LS_CaveFly` (§B) — while it runs: the Day 14 log draft.
4. The Route A/C probe clip, then shots 2 and 3 (§C) → frame windows → the four stills.
5. `blender.run_script` montage (§D) → the mp4 + contact PNGs verified.
6. `LS_Wrap` (§E first half) → save.
7. End protocol (§E) → Day14 Done → `LS_Wrap` play → PIE at `Camp`.
8. Docs + memory (§F); append this plan + Outcome to `Docs/challenge-game-pass-plan.md`.

## Verification (what "done" means)
- `day14_render_jobs.json` holds three job records: the bad-path job (refused or `completed` + `isError`), the orbit
  (360 PNGs in `Saved/Renders/01_Orbit`) and the cave (240 PNGs in `04_Cave`, chamber frames not black — viewed).
- Two clip reports with `captured_ok:true`, ≥ 225 usable frames each in the chosen windows, the ability report with
  `dummy_hp 0 final` and the ragdoll visible in a still, the chase report with `view_target` = `Cam_Chase`, `hp1 0`
  and `state1 Dead` (viewed still of the ragdolled bandit).
- `Saved/Renders/Shovel_TwoWeeks_30s.mp4`: 900 frames, 1920 × 1080, 30 fps, H.264, no audio — the Blender self-check
  numbers + five contact frames viewed; the `run_script` job record.
- `LS_Wrap` exists with four shots (or four cuts) and plays; `validate_map` clean; `DT_GamePass` all 14 `Done` and the
  slot mirrored; PIE running at `Camp`; docs / plan / memory updated; no git commit.

## Risks / fallbacks
- **MRP inside the editor**: `render_sequence` starts its own PIE — never call `start_pie` / a clip capture while a
  render job is `running`; if a job hangs (> 15 min, no new PNGs) record it, `stop_pie`, and fall back to the
  `capture_viewport` loop for that shot (finding). The PIE executor spawns Manny at the StartTag PlayerStart — set
  the tag per shot (Camp / EnemyCamp) so he is out of frame.
- **Dark cave**: the torches are the fix; a second retry raises intensity; if the chamber stays black the cave clip
  uses the outside/mouth frames (0–4.5 s) plus the lit-mouth approach, recorded as a finding.
- **Clip geometry**: Route A may not apply (in-viewport harness) — Route C is fully under the script's control; the
  HUD overlay rectangle is measured on the actual frames before the encode.
- **Clip pacing**: if the capture yields < 20 fps game-time (heavy native PNGs), drop `time_dilation` to 0.125 and
  double the wall interval; the report's `frames`/`dt` decide; never sample `player_pawn` across a death (Day 6/13).
- **Blender worker**: `run_script` has no host Python; a bridge failure → the headless `-b -P` fallback from Bash (it
  does not block the editor either). H.264 through Blender's ffmpeg is standard; if the container check fails the
  script also writes a PNG contact sheet and the failure is recorded.
- **`LS_Wrap` shot track**: Python `add_track(MovieSceneCinematicShotTrack)` is the documented API; the camera-cut
  fallback keeps the end protocol intact.
- **Scope**: no C++ changes; no landscape / foliage / AI edits; the two torches + two cameras + three sequences are
  the only level/content additions; no `git add/commit`; `.md` only under `Docs/`; VRM4U never removed; `QUIT_EDITOR`
  never through the console; the deny-listed GAS cue actions never called; `crash_restart_editor {force}` never
  used; `execute_blender_code` (blocks the editor) not used — worker only.

**Outcome (2026-09-27)** — the montage landed with these deviations from the plan: (1) `LS_CaveFly` as built (Day 8) rendered walls, not the cave — a new `LS_CaveApproach` was keyed from Python and rendered three times (35 mm → 16 mm) before it read; the cine cameras' default depth of field had to be disabled; (2) `capture_pie_movement_clip` never produced a frame (its watchdog ends every session at tick 1 — six attempts, `run_pie_smoke` fine), so Route A/C were moot and the clips came from a scripted plain PIE at 0.1× time with Python directors, a per-tick game-time log (the engine clamps a tick's delta to 0.4 s under the editor's background throttle) and `capture_viewport` frames pulled over the loopback `/mcp` endpoint; the editor window was resized from Python to make the viewport 1961×1080 because the `resolution` override stretches and the play settings are not reflected; (3) the ability clip needed two takes (the native 2620×2684 + HUD capture ran at 0.64/s), the chase two takes (the first window closed 0.1 s after the kill); (4) the Blender encode needed four `run_script` jobs — the `strips` collection, Blender 5's `media_type`, and the AgX view transform washing the frames out — the final mp4 matches the source frames' colour exactly; the two failing jobs closed the Day 9 ledger row; (5) `LS_Wrap` was built as a shot track but the level viewport does not follow its cuts on `play`. Delivered: `Saved/Renders/Shovel_TwoWeeks_30s.mp4` (900 frames / 30 s / 1920×1080 / 37.4 MB), the four render / capture folders with records, `Cam_Chase` / `Cam_Campfire` / the cave torches / four sequences saved, `DT_GamePass` all 14 rows Done, `validate_map` clean, PIE at `Camp`; the post's "crash fixed before the dialog closed" line has no clip (Day 5 was never filmed) — flagged in the clip notes.

# Follow-up 1 execution plan (session 2026-09-27, after Day 14)

> The 14-day master plan (briefs + the Day 2–14 execution plans) lives in `Docs/challenge-game-pass-plan.md`.
> This file holds only the current session. After approval this section is appended to the Docs copy (step 9).

## Context

The calendar is complete (all 14 board rows ✅), but the Day 14 roll-up left two items the deliverables talk
about and do not have: (1) the wrap post's line *"a crash fixed before the dialog closed"* has **no clip** —
Day 5 (the ★ crash-fix post, "uncut, one take: editor crashes → crash dialog still on screen → agent reads the
dump over MCP → diagnoses → fixes → restarts the editor → PIE runs clean") was executed but never filmed; (2) the
packaged game is the **Development** binary (354 MB exe + 400 MB pdb) — Day 13 finding 9f: *a Shipping
configuration was not built*. The user chose: recut the 30 s montage with a 7.5 s crash excerpt **replacing the
cave shot** (`Shovel_TwoWeeks_30s_v2.mp4`, v1 kept), record the **editor window only** with captions built from
the real records, and enable **logging in Shipping** (`bUseLoggingInShipping`) — **that last choice cannot be honoured on
this engine** (see the Shipping facts below): the build is pure Shipping and is verified visually. Raw renders are kept.

**Session-start facts (verified 2026-09-27 ~18:00 local, read-only)**
- Editor pid 10972 up (same instance as Day 14), Shovel 0.32.0, licence valid, `dialogs:[]`, **PIE off**, Source/
  and Config/ clean in git; the user committed Day 14 (`7e08893`) — two `__pycache__` .pyc files are staged.
- `crash_get_dump`: the last dump is the Day 12 re-import crash (46 h old, `crash_origin engine`, not fresh);
  `allow_restart_on_crash true`. The proxy's newest build task is Day 13's `bld_ec15f23241caa6f877f129ea18a4ac07`
  (**succeeded**, its `.rc` exists) → `crash_restart_editor {}`'s build-health gate should pass this time (Day 5 was
  refused only because the old wrapper never wrote the `.rc`). `force:true` stays off the table (auto-mode block).
- Day 5 recipe on file: `Saved/Generated/day5_ShowPrompt_planted.cpp.txt` (the crashing body: `PromptWidget->
  SetPromptText()` on a null widget), `day5_ShowPrompt_fixed.cpp.txt` (= the current `ShowPrompt` in
  `Source/Challenge/Interaction/ChallengeInteractionComponent.cpp:59-81`), `day5_probe_walk.py` (walker to
  (−3000, −3000)), `day5_smoke_A.json` (marker `CHALLENGE_DAY5`, 8 s, no widget probe) and `day5_smoke.json`
  (widget probe). The crash is deterministic while `BP_ChallengeCharacter.InteractionComponent.PromptWidgetClass`
  is None: `PS_Campfire` (−3000, −4500) → the fire's 250 cm sphere ≈ 3–4 s into the walk →
  `EXCEPTION_ACCESS_VIOLATION` in `UChallengePromptWidget::SetPromptText` ← `ShowPrompt` ← `HandleOwnerBeginOverlap`.
- Shipping facts from the engine source: `ALLOW_INI_OVERRIDE_FROM_COMMANDLINE = !UE_BUILD_SHIPPING` — the Day 13
  launch flag `-ini:Engine:[ConsoleVariables]:challenge.StartTag=Camp` is inert in Shipping; the map URL portal
  (`/Game/Challenge/Maps/L_Valley#Camp`) reaches `AGameModeBase::InitNewPlayer → FindPlayerStart(Portal)` → the
  PlayerStart whose `PlayerStartTag` is `Camp` (before our `ChoosePlayerStart` override runs; `AChallengeGameMode`
  derives from `AGameModeBase`). **No log in Shipping**: `bUseLoggingInShipping` is `[RequiresUniqueBuildEnvironment]`
  (UBT `TargetRules.cs:1610`) and *"Targets with a unique build environment cannot be built with an installed
  engine"* (`RulesAssembly.cs:712`); `bOverrideBuildEnvironment` would only push the define into the project module
  while the precompiled `Launch` module (built with `NO_LOGGING`) never opens a log file — so the Shipping run is
  verified by the screenshot, the Tab board and process survival, and a log-bearing package would be the `Test`
  configuration (not asked for; noted as a ToDo). `Source/Challenge.Target.cs` stays untouched. `FApp::IsInstalled()`
  is true for every desktop Shipping build → it saves under `%LOCALAPPDATA%\Challenge\Saved\` (a fresh user dir: no
  save slot, so the portal decides the spawn). Shipping compile hazards in `Source/Challenge`: none found (no
  `check`/`ensure` locals; the three `WITH_EDITOR` gates in `Editor/ChallengeLandscapeTools.cpp` already compile in
  the Development game target).
- Proxy locks: `%LOCALAPPDATA%\Shovel\instances\` still holds `compile-lock-599c2eb93e9b6f30.json` (holder
  `build.package`, Day 13 pid 22396, ttl 1800 s — expired) and `restart-lock-9944.json` (the Day 13 editor pid). If
  the proxy does not honour the TTL, `build_package` answers "retry in N sec" and `crash_restart_editor {}` may
  refuse on "a build is still running".
- `build_package` schema: `configuration` (→ `-clientconfig`), `output_dir`, `skip_cook_if_possible` (`-iterate`),
  `extra_args`; Day 13's working shape: `output_dir` + `["-pak","-iostore"]` (1.3 GB self-contained archive; the
  default archive dir deletes the staged exe; without `-pak` a Zen-store layout).
- Host: screen 4296×3120, PIL present (`ImageGrab` works), 109 GB free. `Scripts/Blender/montage_vse.py` takes
  `clips:[{name, dir, pattern, start, count, fit}]` folders only (no per-frame hold, no captions).
- `Scripts/run_packaged.ps1` launches `<archive>\Windows\Challenge.exe` with `-windowed -ResX=1280 -ResY=720 -log
  -nosplash` + the `-ini:` StartTag, waits, captures the primary screen, optional Tab, stops the bootstrap + child,
  copies the game log from the archive's `Challenge/Saved/Logs`.

## Deliverables

### A. Pre-flight + the planted-bug bake (off camera) — `Saved/Generated/followup1_launch_proof.json`
- Start protocol: `shovel_status`, `is_pie_active`, `list_dirty_packages`, `validate_map`, `toolset.list`,
  `get_component_details BP_ChallengeCharacter InteractionComponent` (→ `PromptWidgetClass WBP_Prompt_C`, the
  before-state); read + record the two stale proxy lock files (they are only deleted if a later call is refused
  on them — see §D).
- No `Target.cs` edit (see the Shipping facts).
- New `Saved/Generated/followup1_plant.py` (`--planted | --fixed`): replaces the `ShowPrompt` body in
  `ChallengeInteractionComponent.cpp` with the Day 5 `.txt` body (asserts the anchor, prints the git diff stat).
  Run `--planted`.
- Content half of the bug: `blueprint.set_component_property {asset_path:"/Game/Challenge/Characters/Player/
  BP_ChallengeCharacter", component_name:"InteractionComponent", property_name:"PromptWidgetClass", value:"None"}`
  (text import on the native component; "None" for a `TSubclassOf` was suggested on Day 5 but never executed —
  if it is refused, editor Python `get_default_object(BP_ChallengeCharacter_C).get_interaction_component().
  set_editor_property('prompt_widget_class', None)`) → `compile_blueprint` → `save_packages` →
  `get_component_details` read-back (`None`) either way.
- Bake: Python `unreal.SystemLibrary.quit_editor()` (the MCP server drops) → delete `Binaries/Win64/
  UnrealEditor-Challenge.patch_*` → PowerShell `Engine\Build\BatchFiles\Build.bat -Target="ChallengeEditor Win64
  Development" -Target="Challenge Win64 Development" -Project="<uproject>" -WaitMutex` (~50 s, `Result: Succeeded`,
  log → `followup1_ubt_bake1.log`) → relaunch detached (`Start-Process UnrealEditor.exe "<uproject>"`), poll
  `/health` (≤ 180 s), ToolSearch reload; if the Claude-side server stays editor-down > 2 min → ask the user for
  `/mcp` reconnect (Day 10 finding). `challenge.StartTag Campfire` set; `dialogs:[]`.
- New `Saved/Generated/followup1_record.py` (host, PIL): `--bbox 0 0 3456 1944 --fps 5 --out Saved/Renders/
  05_CrashFix_raw --stop-file Saved/Generated/followup1_record.stop --max-seconds 1800`; grabs the region, scales
  to 1920×1080, writes `rec_%05d.jpg` (q 90) + `frames.json {t0_wall, frames:[{i, wall, file}]}`; started with
  Bash `run_in_background` (it owns no UE process; it exits on the stop file).
- Editor window → the recorded region: editor Python `ctypes` `EnumWindows` (visible, own pid, title contains
  "Unreal Editor") → `ShowWindow(hwnd, 9)` (SW_RESTORE — `MoveWindow` is a no-op on a maximized window) →
  `user32.MoveWindow(hwnd, 0, 0, 3456, 1944, True)` (the Day 14 trick; `ShowWindow(hwnd, 3)` re-maximizes at the
  end); the same two calls again on the relaunched editor (it comes up maximized from its saved layout). The
  CrashReportClient dialog centres on the screen (≈ 2148, 1560) → inside the region.
- Beat log: `Saved/Generated/followup1_take.json` — after every on-camera MCP call a Bash one-liner appends
  `{beat, wall, note}` (`followup1_beat.py`), the timestamps place the captions.

### B. The take (recorded, uncut) — `followup1_crash_dump_compact.json`, `followup1_crash_dump_full.json`, `followup1_restart_result.json`, `followup1_compile_output.json`, `followup1_smoke_A_report.json`
1. Recorder running (beat `rec_start`) → `start_pie` → 2 s → `python.execute_script` (`day5_probe_walk.py`) →
   the overlap → the crash (beat `crash`: the first `shovel_status` that fails). The dialog stays up all take.
2. `crash_get_dump {compact:true}` → expect `has_fresh_dump true`, `crash_origin "game"`, `top_module
   "UnrealEditor-Challenge.dll"`, `editor_alive false`, the three project frames (`SetPromptText :7` ← `ShowPrompt
   :65` ← `HandleOwnerBeginOverlap :129`) → file; `{compact:false}` → the XML `ErrorMessage`
   (`EXCEPTION_ACCESS_VIOLATION writing address …`) → file (beat `dump`).
3. Diagnosis with the editor dead: `sed -n` around frame 2's line in the `.cpp`; the fix = `followup1_plant.py
   --fixed` (the Day 5 body: state + log first, `EnsurePromptWidget()` lazily, warn + return when no class) →
   `git diff --stat` (beat `fix`).
4. `crash_restart_editor {}` (no `force`) → expected `restarting true`, `killed_old_pid`, `new_pid`, `ready` →
   file (beat `restart`). **If refused** (gate text recorded) → detached `Start-Process` relaunch (the Day 5
   fallback), finding.
5. Poll `/health` → ToolSearch reload → (user `/mcp` if needed) → MoveWindow the new editor into the region
   (beat `editor_up`).
6. `editor.trigger_build {wait:false}` → `get_compile_output` until `last_result "success"`, `patch_applied
   true` (~15 s) → file (beat `patch`).
7. Smoke A: `run_pie_smoke` (`day5_smoke_A.json` + `max_samples:5`) → `poll_pie_smoke` → `ok:true` 8/8,
   `prompt shown: Rest by the fire`, `PromptWidgetClass is not set` observe-only → file (beat `smoke`).
8. Content half of the fix: `set_component_property {asset_path:"/Game/Challenge/Characters/Player/
   BP_ChallengeCharacter", component_name:"InteractionComponent", property_name:"PromptWidgetClass",
   value:"/Game/Challenge/UI/WBP_Prompt.WBP_Prompt_C"}` (the Day 5 call) → `compile_blueprint` → `save_packages`
   → `get_component_details` read-back (beat `content_fix`).
9. `start_pie` → the walk → "[E] Rest by the fire" over the HUD → `capture_viewport {include_hud:true}` →
   `Saved/Screenshots/Challenge/followup1_02_pie_prompt.png` → hold ~3 s (beat `prompt`) → close the dialog
   (`Stop-Process -Name CrashReportClientEditor`, beat `dialog_closed`) → 3 s → stop file (beat `rec_stop`) →
   `stop_pie`. One take; a bad take (no crash, a refused dump) is re-run once into `05_CrashFix_raw_take2`, both
   recorded.

### C. Restore + bake + regressions (off camera) — `followup1_cpp_cycle.json`
- Python quit → delete `patch_*` → the same two-target `Build.bat` call (`followup1_ubt_bake2.log`,
  `Result: Succeeded`; `UnrealEditor-Challenge.dll` + `Challenge.exe` timestamps) → relaunch detached → `/health`
  → reconnect. `git diff --stat Source/` must be **empty** (the planted body is gone, nothing else changed).
- Smoke B (`day5_smoke.json` + `max_samples:5`, the widget probe) → 8/8; the Day 4 regression (spec path from
  `day13_suite.json`) → 8/8; `validate_map` clean, `list_errored_blueprints` 0, `list_dirty_packages` 0.

### D. Shipping package + run — `followup1_package.json`, `followup1_package.log`, `followup1_container_list.txt`, `followup1_shipping_run.log`
- `build_package {configuration:"Shipping", platform:"Win64", output_dir:"<project>/Saved/PackagedShipping",
  skip_cook_if_possible:true, extra_args:["-pak","-iostore"]}` → `build_status {task_id}` every ~60 s (the
  editor stays open; UAT builds `Challenge Win64 Shipping` from scratch ≈ 3–5 min, `-iterate` cook ≈ 30–60 s,
  pak + stage + archive ≈ 30 s) → copy `%LOCALAPPDATA%\Shovel\instances\build-<task>.log`. If the call is refused
  on the expired Day 13 compile lock ("retry in N sec"), delete that lock file (its TTL passed hours ago; recorded)
  and retry once. A Shipping compile error (warnings-as-errors on a `check`-only local, an editor-only call) is
  fixed with the smallest guard and the task re-run (recorded); `Config/DefaultGame.ini` stays `PPBC_Development`
  (the UAT `-clientconfig` wins — noted).
- Archive check: `Saved/PackagedShipping/Windows/Challenge/Binaries/Win64/Challenge.exe` size (expect far below
  the 354 MB Development exe), `Content/Paks/Challenge-Windows.{pak,utoc,ucas}` + `global.utoc/ucas`,
  `UnrealPak <utoc> -List` line count vs Day 13's 2493 → `followup1_container_list.txt`; total archive size.
- `Scripts/run_packaged.ps1` gains `-Portal <tag>` (prepends `/Game/Challenge/Maps/L_Valley#<tag>` as the map URL
  and omits the inert `-ini:` flag) and looks for a log in both `<archive>/Challenge/Saved/Logs` and
  `%LOCALAPPDATA%\Challenge\Saved\Logs` (none is expected from Shipping — the lookup records that fact and keeps
  the script correct for a later `Test` package). Run: `pwsh -File Scripts/run_packaged.ps1 -ExePath
  Saved/PackagedShipping/Windows/Challenge.exe -Portal Camp -Shot followup1_03_shipping_camp -LogName
  followup1_shipping_run.log -Tab -WaitSeconds 45` → `followup1_03_shipping_camp.png` (the 1280×720 window at the
  camp meadow with the HUD 100 / 100 — the portal spawn is proven by the picture: `PS_Camp` faces the dummy and
  the camp props), `followup1_03_shipping_board.png` (Tab → the 14-row board, all Done), process alive at 45 s,
  `%LOCALAPPDATA%\Challenge\Saved\` created by the run (the user-dir proof), the exe's PE header / file size
  (a Shipping monolithic exe, no pdb needed). If the portal misses (spawn elsewhere) the fallback is the default
  spawn + a finding — the run still proves the build. The CommonUI `LogUIActionRouter` error cannot be observed
  without a log and stays a Day 13 ToDo.

### E. Clips — `Saved/Renders/Shovel_CrashFix_Uncut.mp4`, `Saved/Renders/Shovel_TwoWeeks_30s_v2.mp4`, `followup1_clips.json`, `followup1_montage_v2.json`
- New `Saved/Generated/followup1_clip_finish.py` (host, PIL): reads `frames.json` + `followup1_take.json`;
  (1) **uncut**: every recorder frame between `rec_start` and `rec_stop` re-sampled to exactly 5 fps by nearest
  wall time, captions burned bottom-left (Consolas 40 px on a dark box; one caption per beat with the real values:
  the dump gate fields, `ShowPrompt` `:65`, the fix in one line, the `crash_restart_editor` reply, the patch time,
  the 8/8 smoke, the prompt text) → `Saved/Renders/05_CrashFix_uncut/u_%05d.jpg`; (2) **excerpt** (225 frames at
  30 fps → `Saved/Renders/05_CrashFix/frame_%04d.png`): 0–2.0 s the dialog over the dead editor, 2.0–4.0 s the
  same frame + the dump caption, 4.0–5.5 s the relaunched editor + the fix / restart / patch caption, 5.5–7.5 s
  the PIE prompt frame + the smoke caption (held stills — a documentary beat, recorded as such).
- `Scripts/Blender/montage_vse.py` gains one optional clip key `hold` (`new_image` already holds the first file
  once, so the first file is appended `hold − 1` more times and every later file `hold` times → a 5 fps source plays
  at 30 fps; the strip length is asserted = files × hold) — backwards compatible.
- `blender.run_script` ×2 (the Day 14 call shape, `clear_scene:true`): uncut = one clip `{dir 05_CrashFix_uncut,
  pattern *.jpg, hold 6}` with `timeout_s:3600` (a 5–10 min take = 9 000–18 000 output frames at Day 14's
  ~15 frames/s ≈ 10–20 min; the window is trimmed to `rec_start`…`rec_stop` first) → `Shovel_CrashFix_Uncut.mp4` +
  3 contact stills; v2 (`timeout_s:900`) = orbit
  (60–284), ability, chase, `05_CrashFix` → `Shovel_TwoWeeks_30s_v2.mp4` (900 frames) + `_v2_f{0001,0226,0451,
  0676,0900}.png`. Verify: the self-check numbers (frames, 1920×1080, 30 fps), sizes, the stills viewed. `LS_Wrap`
  keeps the cave as its shot 4 (an in-engine master cannot hold a desktop clip — noted in the log). v1 untouched.
- Stills for the log: `followup1_01_crash_dialog.png` (the recorder frame at beat `dump`),
  `followup1_02_pie_prompt.png`, `followup1_03_shipping_camp.png`, `followup1_03_shipping_board.png`,
  `followup1_04_pie_campfire_end.png`.

### F. End + docs / memory
- End protocol: `validate_map`, `list_errored_blueprints`, `list_dirty_packages` → `ShowWindow(hwnd, 3)` →
  `challenge.StartTag Campfire` → `start_pie` → the walk → the prompt on screen → `capture_viewport` →
  `followup1_04_pie_campfire_end.png`; **PIE stays running at `Campfire`** with the prompt visible (the location
  of the fixed crash). The board table is not changed (Day 5 and Day 13 stay ✅; no new day).
- `Docs/challenge-game-pass.md`: a new "### Follow-up 1 — crash clip + Shipping build (2026-09-27)" log after the
  Day 14 log (deliverables, how it went, the take table with beat timestamps, the restart-gate outcome, the
  package table, the run table, the clip tables, findings / ToDos); the Day 14 clip notes' "no clip" sentence →
  a pointer to v2; the claim ledger row 5 receipt → the clip; the protocol paragraphs "**After a crash**" (the
  `crash_restart_editor {}` outcome under the fixed wrapper) and "**Packaging**" (Shipping: `-ini:` inert, the
  portal, `bUseLoggingInShipping`, the user-dir saves); Day 13 ToDo 9f marked closed; registry rows (the two mp4s,
  the Shipping archive, `run_packaged.ps1 -Portal`, `Challenge.Target.cs`, the recorder / finish scripts); the
  Day 14 ToDo 7 line updated.
- `Docs/challenge-game-pass-plan.md`: append this section as "# Follow-up 1 execution plan" + "**Outcome**".
- Memory: `challenge-game-pass-sessions.md` (follow-up 1 done, the remaining roll-up), `shovel-environment-quirks.md`
  (Shipping facts, the crash-restart gate outcome, the host recorder recipe), `MEMORY.md` hooks.

## Steps (in order)
0. Pre-flight + plant + `PromptWidgetClass None` + bake 1 + relaunch (§A); recorder script + finish
   script + `montage_vse.py hold` + `run_packaged.ps1 -Portal` written while the bake runs.
1. Recorder on, editor resized → the take (§B).
2. Restore check + bake 2 + regressions (§C).
3. `build_package` Shipping (§D) — while it runs: `followup1_clip_finish.py` on the take → the uncut frames + the
   excerpt frames; the `blender.run_script` uncut encode (the Blender worker does not touch UAT).
4. Shipping archive check + the packaged run (§D).
5. Montage v2 encode + stills (§E).
6. End protocol → PIE at `Campfire` (§F).
7. Docs + memory (§F); append this plan + Outcome to `Docs/challenge-game-pass-plan.md`.

## Verification (what "done" means)
- `followup1_crash_dump_compact.json` fresh / `game` / `UnrealEditor-Challenge.dll`; `followup1_restart_result.json`
  (the tool relaunched, or the recorded refusal + fallback); `followup1_compile_output.json` `patch_applied true`;
  smoke A and B 8/8; the Day 4 regression 8/8; `git diff --stat Source/` empty; the fixed `ShowPrompt` body is what
  `Binaries/Win64/UnrealEditor-Challenge.dll` was built from (bake 2 log).
- `Saved/Renders/Shovel_CrashFix_Uncut.mp4` plays the whole take at 30 fps with captions (self-check frames =
  5 × seconds × 6); `Shovel_TwoWeeks_30s_v2.mp4` 900 frames / 1920×1080 / 30 fps with the crash excerpt as shot 4
  (contact stills viewed); v1 intact.
- `Saved/PackagedShipping/Windows/`: a Shipping `Challenge.exe` + pak / IoStore containers; the run screenshot at
  the camp with the HUD, the Tab board, the process alive at 45 s, the user-dir `Saved` created (no log file — by
  construction); `followup1_package.json` + the UAT log with `Shipping` in its build line.
- `validate_map` clean, 0 errored Blueprints, 0 dirty packages; PIE running at `Campfire` with the prompt; docs /
  plan / memory updated; no git commit.

## Risks / fallbacks
- **MCP reconnect after each relaunch** (three relaunches: bake 1, the on-camera restart, bake 2): Day 11/13
  reconnected alone in ~10–80 s, Day 10 needed the user's `/mcp`. The recorder keeps running through the wait (the
  uncut clip is honest about it; the caption says so if it exceeds a minute).
- **`crash_restart_editor {}` refused** (gate text differs from Day 5) → detached relaunch, never `force:true`.
- **The crash does not fire** (an overlap order change since Day 5) → `run_console_command "Challenge.ShowPromptTest"`
  is the second trigger (same null widget); still nothing → take 2 with the console trigger.
- **Shipping compile** fails → smallest guard, re-run; the UAT log names the file:line.
- **Shipping run**: no `-ini:`, no log, no console; the portal picks the start; saves live in the user dir; no
  firewall prompt is expected (no trace listener in Shipping) — the script's Escape is harmless. A log-bearing
  package = a `Test` configuration (a follow-up, not this session).
- **Stale proxy locks** (Day 13's expired compile lock, the old restart lock): a refusal naming them → delete the
  expired compile lock once, retry; the restart fallback stays the detached `Start-Process`.
- **Recorder pacing**: 5 fps of a 3456×1944 grab scaled to 1080p ≈ 150 ms per frame; if it falls below 3 fps the
  finish step still resamples by wall time (held frames).
- **Scope**: C++ edits = the planted/fixed `ShowPrompt` swap (net zero) + any Shipping guard; no
  level / content changes beyond `PromptWidgetClass` None → back to `WBP_Prompt_C`; no `git add/commit`; `.md`
  only under `Docs/`; VRM4U untouched; `QUIT_EDITOR` never through the console; the deny-listed GAS cue actions
  never called; `crash_restart_editor {force:true}` never used; `x-content-calendar.md` never edited. Disk:
  ≈ +1.5 GB (archive) + ≈ 0.5 GB (frames); raw renders kept as asked.

**Outcome (2026-09-27)** — both items landed; the deviations from the plan: (1) the recording could not be a screen-region grab (the IDE covered the editor), so the recorder captures the editor window and the Crash Reporter window by handle with `PrintWindow` — cleaner than planned (nothing else is ever in frame) and it showed two things: the Crash Reporter's 96-DPI bitmap sits in a quarter of its window rect (reconstructed in the finish step) and the `[E]` prompt widget is absent from those frames although the HUD is (the excerpt uses the `capture_viewport` still); (2) `crash_restart_editor {}` **worked** — no fallback, no `force`; (3) `build_package` failed twice on UBT's Live Coding gate with the editor open and needed `-skipbuildeditor`; the logging choice was already withdrawn at planning time (unique build environment refused on an installed engine), so the Shipping run is verified by the screenshot, the Tab board and process survival; (4) the montage script's `hold` and the run script's `-Portal` landed as planned; the two-target UBT bake now yields a 3.7 MB Development `Challenge.exe` (unexplained, recorded). Delivered: `Saved/Renders/Shovel_CrashFix_Uncut.mp4` (352 s) and `Shovel_TwoWeeks_30s_v2.mp4` (shot 4 = the crash fix; v1 kept), `Saved/PackagedShipping/Windows` (914 MB, `Challenge-Win64-Shipping.exe` 180 MB), smokes A / B / Day 4 8/8, `git diff Source/` empty, `validate_map` clean, PIE at `Campfire` with the prompt; no commit.
