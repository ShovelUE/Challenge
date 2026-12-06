---
name: unreal-mcp-prompts
description: Use when you want a reusable workflow template for common Unreal Engine tasks — building a level, reviewing a blueprint, debugging performance, designing a UI layout, scaffolding a Niagara effect or GAS ability. Triggers on prompts/list, prompts/get, /mcp__shovel__, mcp prompts, workflow template, slash command.
---

# Shovel MCP Prompts

**15 parameterized workflow templates** via MCP `prompts/list` + `prompts/get`. Clients with prompt support (Claude Code surfaces as `/mcp__shovel__<name>` slash commands) fetch fully-substituted markdown checklists naming Shovel's actual tool surface (`blueprint.create_blueprint`, `editor.capture_viewport`, `niagara.*`, `gas.*`).

## The 15 templates

| Prompt | Arguments (defaults) | What it delivers |
|---|---|---|
| `world_builder` | `style=realistic`, `scale=room` | Environment-building conventions: cm scale, axis orientation, folder layout, tagging, lighting rules, blockout workflow. |
| `blueprint_architect` | `blueprint_type=actor` | Blueprint naming conventions, component hierarchy, variable best practices, create → configure → compile → spawn flow. |
| `debug_scene` | *(none)* | Systematic scene debug: level overview, actor audit, viewport capture, transform/property check, log review. |
| `create_game_level` | `genre=fps`, `theme=industrial`, `size=medium` | 6-step level workflow: foundation → structure → lighting → environment → gameplay → verify. |
| `setup_character` | `type=tps` | Character Blueprint scaffold: parent class, components, variables, event graph, compile/spawn. |
| `debug_performance` | `target_fps=60` | Baseline → identify bottleneck → common fixes → actor audit → verify. Derives frame budget ms from target FPS. |
| `review_blueprint` | **`blueprint_path`** *(required)* | Code-review checklist: structure, naming, components, variables, graph, compile. |
| `setup_multiplayer` | `topology=listen_server`, `max_players=4` | Game mode + player framework + replication + authority + PIE testing. |
| `optimize_materials` | `target=desktop` | Audit → reduce instructions → texture optimization → instances → verify. |
| `design_ui_layout` | `screen_type=hud`, `style=modern` | UMG widget-tree workflow: plan → create → build → position → style → verify. Names Shovel's `ui.*` surface end to end. |
| `design_full_ui` | `screen_type=hud`, `game_style=modern`, `color_scheme=blue_gold` | StraySpark-parity full pipeline: plan → create blueprint → build → position → style → optional textures → verify. Drops StraySpark's `generate_ui_image` step (Shovel doesn't ship AI image generation); Step 6 points at existing project textures instead. |
| `create_niagara_effect` | `effect_type=burst`, `target=cpu` | **Shovel-exclusive.** System → emitter → module stack → renderer → exposed params → compile across our 108 `niagara.*` actions. |
| `create_gameplay_ability` | `ability_type=instant`, `cost=mana` | **Shovel-exclusive.** Tag hierarchy → attribute set → cost/cooldown GEs → activation tasks → validation across our 130 `gas.*` actions. |
| `cinematic_shot_authoring` | `subject_actor=MyActor`, `camera_name=ShotCam`, `sequence_path=/Game/Cinematics`, `duration_seconds=5`, `output_directory`, `resolution_x/y=1920/1080` | Sequencer walkthrough: create_sequence → add_binding → add_track → add_keyframe → add_camera_cut → render_sequence → poll the async job. |
| `session_handoff` | `goal` (optional, inferred from history), `doc_path=Docs/Handoff.md` | Reads `unreal://editor/history`, `editor/messages`, `editor/open_assets`, `level/current`, `editor/selection` → writes a short handoff doc (Goal / Done / In progress / Open issues / Touched assets / Next steps) for the next session or teammate. |

11 of the original 13 templates are drop-in schema-compatible with StraySpark's MCP server — same argument names, same defaults — so prompt invocations migrate across the two servers without rewriting call sites. `design_full_ui` matches StraySpark's argument schema (`screen_type`, `game_style`, `color_scheme`) exactly but drops the `generate_ui_image` pipeline step; Step 6 explicitly tells the agent to point `ui.set_image` at existing project assets instead.

## Invoking a prompt

### In Claude Code (the normal path)

Shovel's prompts appear as slash commands. Type `/mcp__shovel__debug_scene` — Claude Code calls `prompts/get`, receives the substituted body as a `user`-role message, and injects it as the next user turn. Arguments are collected via the slash-command UI.

### Inspecting prompts

Use your client's **MCP prompts interface** — the Shovel MCP server (the stdio
`shovel_proxy`) exposes `prompts/list` and `prompts/get` natively over the protocol.
Don't curl a hardcoded HTTP port: it bypasses the proxy and ports are per-editor /
dynamic. In Claude Code, `/mcp` shows the connected server and its prompts; other MCP
clients have an equivalent prompts browser.

- `prompts/list` → names + which arguments are `required`.
- `prompts/get` with `name` + `arguments` → the fully substituted `user`-role body
  (e.g. `create_game_level` with `{genre, theme, size}`).

## Response shape

`prompts/get` returns a single `user`-role message with `content.type == "text"` — the fully substituted template body. `{argument}` tokens are replaced using the client-supplied `arguments` object, falling back to the schema's `DefaultValue` on any optional arg that's absent.

Missing required argument → JSON-RPC `-32602` `Missing required argument: <name>`.
Unknown prompt name → JSON-RPC `-32602` `Unknown prompt: <name>`.

## When to reach for a prompt

- **You're starting a multi-step task** and want the right Shovel tool calls to chain (e.g. `setup_character`, `create_niagara_effect`). Saves the agent from guessing tool names or missing steps.
- **You need domain-specific conventions** baked in — cm-scale placement rules, blueprint naming, GAS tag layout, UMG anchor patterns.
- **You want parameterized guidance** — the same skeleton works across FPS/TPS, small/large levels, CPU/GPU Niagara sims, etc.

For everything else — a single tool call, a simple query, a one-off script — call the typed action directly. Prompts are for *workflows*, not point ops.
