# Challenge — a game built in 14 days by Claude Code + Shovel

A small third-person action game in Unreal Engine 5.8, built over 14 one-a-day sessions by
[Claude Code](https://claude.com/claude-code) driving the editor through **[Shovel](https://shovel.to)**,
an MCP server plugin that gives an AI agent typed access to the Unreal Editor (Blueprints, GAS, AI,
landscape, Mesh Terrain, Sequencer, builds, crash dumps, PIE smoke tests and more).

Each day added one feature to a single growing game, and each feature was checked in Play-In-Editor
before it counted as done. The full day-by-day log, including what broke and how it was fixed, is in
[`Docs/challenge-game-pass.md`](Docs/challenge-game-pass.md).

| | | | |
|---|---|---|---|
| <img src="Docs/screens/day14_02_orbit_f180.jpg" alt="Valley orbit from the final trailer"> | <img src="Docs/screens/day11_03_pie_melee.jpg" alt="Bandit melee"> | <img src="Docs/screens/day8_05_pie_cave_inside.jpg" alt="Inside the cave"> | <img src="Docs/screens/day12_07_pie_ranger_talk.jpg" alt="Ranger at the campfire"> |

Screenshots from every day of development are in [`Docs/screens/`](Docs/screens/README.md).

## What's in the game

- **Foggy alpine valley.** A 2 km World Partition landscape (`L_Valley`) that was sculpted, eroded and
  painted, with grass, a river, a shallow ford, fog and sky.
- **Player.** A C++ character with Enhanced Input, a GAS melee ability (`GA_MeleeAttack`), health
  attributes and a UMG HUD.
- **Bandit camp AI.** `AChallengeAIController` plus custom BT tasks. `BT_Bandit` runs
  patrol → investigate → chase → melee, using perception and a runtime navmesh.
- **Checkpoints and saves.** Checkpoints feed a save subsystem, and an in-game **Game Pass board**
  (`DT_GamePass`) tracks the 14 days.
- **Blueprints built from JSON specs.** `BP_Campfire`, and a `BP_Boulder` physics trap that went from
  spec to placed actor in under 90 s.
- **Mesh Partition cave.** A crag with a boolean-carved cave, made with UE 5.8 Mesh Terrain.
- **Generated assets.** A Blender concept render, an auto-rigged ranger NPC, a TTS voice line, and
  synthesized SFX and music.
- **Tooling.** Custom Python MCP tools registered at runtime (`Content/Python/ShovelToolsets/`), a
  14-spec PIE regression smoke suite, and packaged Development and Shipping builds.

## Requirements

- Unreal Engine **5.8**, Windows (Win64)
- Visual Studio 2022 with the C++ game development workload (see `.vsconfig`)
- Plugins: **Shovel** (installed to the engine's `Marketplace` folder), **VRM4U** (editor only),
  GameplayAbilities, MeshPartition / MeshTerrainMode

## Getting started

1. Clone the repo and right-click `Challenge.uproject` → *Generate Visual Studio project files*.
2. Build the `ChallengeEditor` target (Development Editor, Win64), or just open the `.uproject` and
   let it compile.
3. Open `/Game/Challenge/Maps/L_Valley` and press Play.

To spawn at a specific landmark, set the console variable `challenge.StartTag` before entering PIE.
The tags are `Camp`, `Campfire`, `Ford`, `Boulder`, `EnemyCamp` and `Cave`.

```
challenge.StartTag EnemyCamp
```

### Driving it with Claude Code

`.mcp.json` registers the Shovel MCP proxy. The Claude Code skills that come with Shovel are in
`.claude/skills/`, and project rules are in `.claude/CLAUDE.md`. Open the project in the editor, start
Claude Code in the repo root, and the `shovel` tools connect to the running editor.

## Repository layout

| Path | Contents |
|---|---|
| `Source/Challenge/` | C++ game module: `AI`, `Characters`, `Core`, `GAS`, `Interaction`, `Save`, `UI`, `Data`, `Editor` |
| `Content/Challenge/` | Game assets: maps, Blueprints, AI, GAS, UI, terrain, cinematics, audio, generated assets |
| `Scripts/` | Heightmap generators, audio synthesis, TTS, Blender and UE helper scripts, packaged-build runner |
| `Docs/` | Day-by-day log, the master plan, the consolidated Shovel findings, and `screens/` (dev screenshots) |

## Docs

- [`Docs/challenge-game-pass.md`](Docs/challenge-game-pass.md) is the progress board and session logs.
- [`Docs/challenge-game-pass-plan.md`](Docs/challenge-game-pass-plan.md) is the 14-day master plan.
- [`Docs/shovel-findings-upstream.md`](Docs/shovel-findings-upstream.md) lists every Shovel defect and
  workaround hit along the way.
- [`Docs/screens/`](Docs/screens/README.md) has 2–4 screenshots per dev day, taken in the editor and in PIE.

---

Built with **[Shovel](https://shovel.to)**, the MCP bridge between AI agents and the Unreal Editor.
