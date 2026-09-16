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

### Day 9 — Sun 09-13 — infrastructure: AI controller, navmesh (async jobs), audio foundation
1. C++: `AChallengeAIController`, `BTTask_ChallengeMeleeAttack`, `BTTask_ChallengeNextPatrolPoint`, PC `AmbientMusic`. C++ cycle.
2. Nav: `ai.set_navmesh_config {RuntimeGeneration:"Dynamic"}` (WP-safe), nav bounds volume from geography, `editor.rebuild_navigation` → poll `shovel_get_async_job` (the tasks-extension story), `ai.test_path Camp→EnemyCamp→Cave`, `editor.validate_map` nav tiles > 0.
3. Audio: `audio.create_sound_class` Master/SFX/Music/Voice, `create_sound_submix`, `create_sound_attenuation ATT_Default` (600–2500 cm), wind + river ambient via `audio.create_looping_ambient_metasound` / `create_synthesized_tone`, `audio.bind_sound_to_perception` on the attack sound.
**End**: smoke — `validate_map.nav_built`, ambient actor present; PIE at `Camp`.

### Day 10 — Mon 09-14 — Thread #2: the toolbox grows itself
1. `toolset.register` `challenge_snap_to_ground` (line-trace placement) and `challenge_gamepass_set_status` (writes a DT_GamePass row) → persisted under `Content/Python/ShovelToolsets/`; `toolset.list`.
2. `python.execute_script` asset census per folder (→ doc), `shovel_reindex`, `project.audit_orphan_assets`.
3. Use the new tool on camera to place bandit-camp props (LevelPrototyping meshes) at (6000, 6000).
**End**: PIE at `Camp`. **Record**: tool names/paths, `toolset.list` output.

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

### Day 12 — Wed 09-16 — "the whole team": assets without the asset namespace
Honesty note for the copy: concept art is a real Blender render, the character is Hyper3D-generated (if a key exists) or CC0, and it is script-auto-rigged. Adjust the tweet wording to what actually happened. Requires Blender open with the MCP addon started.
**A. Concept art**: Blender MCP `download_polyhaven_asset` (alpine HDRI) + `execute_blender_code` plate (displaced ground, character from B, volumetric fog, Eevee 1920×1080) → `Saved/Generated/Art/concept_valley.png` → `editor.import_texture {destination:"/Game/Challenge/Generated/Art/T_Concept_Valley"}` → unlit `M_ConceptBoard` on a plane "painting" prop at the campfire.
**B. Rigged character** (pick the first available tier): (1) `generate_hyper3d_model_via_text` → `poll_rodin_job_status` → `import_generated_asset`; (2) `search_polypizza_models {animated:true}` / Sketchfab (`import.from_sketchfab` lands as SkeletalMesh + anims if the user sets the free token); (3) a `.vrm` through VRM4U. Auto-rig unrigged tiers in Blender: bounding-box 15-bone humanoid armature, `parent_set(type='ARMATURE_AUTO')`, bake a 24-frame procedural walk, `export_scene.fbx` → `mesh.import_mesh {import_as_skeletal:true, import_animations:true}` → `/Game/Challenge/Generated/Characters/SK_Ranger`. Retarget only if needed (`create_ik_rig` ×2, `create_ik_retargeter {auto_map:"fuzzy"}`, `batch_retarget_animations`). Place `NPC_Ranger` (`SkeletalMeshActor`, AnimationSingleNode looping) at (−3000, −2700). (`animation.rig_static_mesh` is a single-bone rigid rig — not usable for a walker.)
**C. SFX / voice / music**: `Scripts/tts_line.ps1` (`System.Speech`, voice David → `vo_campfire.wav`); `Scripts/synth_audio.py` (stdlib `wave`: whoosh 0.6 s, hit 0.3 s, chime 0.4 s, 24 s looping valley theme); import small files via `ui.import_sound_from_bytes {bytes_b64, format_hint:"wav"}`, the theme via python `unreal.AssetImportTask`; wrap with `audio.create_oneshot_sfx`, `create_looping_ambient_metasound`, attenuation. Use them the same day: `AmbientSound` `Music_Campfire` at the campfire (attenuated = fades in as you approach), trigger volume + voice line at the campfire, whoosh on `GCN_Attack_Impact`.
**End**: PIE at `Campfire`: music fades in, NPC walks in place, voice line fires, concept board visible. **Record**: asset paths + provenance (tier used).

### Day 13 — Thu 09-17 — polish, validation, packaged build
`editor.validate_map`, `list_errored_blueprints`, `gas.validate_gas_setup`, `input.validate_input_mappings`, `ai.batch_validate_ai_assets`, `source.audit_module_dep_reality {module_name:"Challenge"}`, `pipeline.release_readiness`, re-run the Day 3/4/7/8/11 smoke sessions as a regression suite, `DefaultGame.ini +MapsToCook`, `mcp__shovel__build_package {configuration:"Development"}` → `build_status`, launch `Saved/StagedBuilds/Windows/Challenge.exe` via `Start-Process`. Update DT_GamePass statuses to match the board.
**End**: PIE at `Camp`; packaged build hand-checked. **Record**: package task id, size, validator scores.

### Day 14 — Fri 09-18 — 30 s wrap montage
1. Shot 1 valley orbit: `sequencer.render_sequence LS_ValleyOrbit {output_directory:"…/Saved/Renders/01_Orbit", resolution_x:1920, resolution_y:1080}` → poll async (serial with shot 4). Read `get_info.display_rate` first.
2. Shot 2 ability + HUD: `editor.capture_pie_movement_clip {duration:8, capture_interval:0.05, include_ui:true, output_path:".../02_Ability", input_events:[LMB press at 1.5 s, W 2–6 s]}` (MRP does not composite UMG).
3. Shot 3 bandit chase: same capture with `view_target_actor:"Cam_Chase"` + `actor_setup` spawning a BP_Bandit with `move_to` the player, or MRP `LS_Chase`.
4. Shot 4 cave: `render_sequence LS_CaveFly` → `.../04_Cave`.
5. Assemble headless: `"C:\Program Files\Blender Foundation\Blender 5.2\blender.exe" -b -P Scripts\montage_blender.py` (VSE `sequence_editor.strips.new_image` per PNG folder, 225 frames each, 1920×1080 H.264, no audio) → `Saved/Renders/Shovel_TwoWeeks_30s.mp4`.
6. Optional in-engine master `LS_Wrap` with `add_camera_cut` at 0/7.5/15/22.5 s.
**End**: `open_sequence LS_Wrap` + `play`, then PIE at `Camp` for the real playthrough. **Record**: render job ids, output paths, final mp4.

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
