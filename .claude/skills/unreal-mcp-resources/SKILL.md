---
name: unreal-mcp-resources
description: Use when you need cheap, read-only context from the running Unreal Editor via Shovel's MCP Resources channel — project info, current level, editor selection, viewport, log tail, performance stats, plugins, modules, asset summary, etc. Triggers on resources/list, resources/read, unreal://, mcp resources, read resource.
---

# Shovel MCP Resources

**21 read-only `unreal://…` URIs** via MCP `resources/list` + `resources/read`. Cheaper to poll than tool calls (only `{ uri, name, description, mimeType }` metadata, no schema).

## Always go through the MCP server (the stdio proxy) — never curl a port

Read resources and call tools through your MCP client / the stdio `shovel_proxy`, not
a raw `curl 127.0.0.1:9417/mcp`. The editor's HTTP port is per-editor and **dynamic**
(first editor 9417, second 9418, …), so a hardcoded port may hit the wrong editor or
miss yours after a restart, and it bypasses instance selection + session/restart
coordination (see `unreal-debugging`). Calling directly also makes the editor stamp a
`_monolith_warning` onto every response.

## Response shape

Every `tools/call` and JSON `resources/read` result wraps the payload as a **stringified
JSON blob** — `result.content[0].text` (tools) or `result.contents[0].text` (resources):
JSON inside a JSON string, so parse that inner string before drilling into fields.

Exceptions:
- `unreal://editor/log` returns `text/plain` — newline-delimited log lines, not JSON.
- `prompts/get` returns body in `result.messages[0].content.text` as plain text.

## Polling: repeat the MCP tool call, don't shell-loop

There's no port to `until`-loop against. To wait on a condition, call the tool again
each turn and inspect the result:

- **Wait for PIE to start:** call the `editor_query` tool with
  `{ "action": "is_pie_active" }`; if `active != true` (or the result is `isError`),
  wait ~1s and call it again; stop when `active == true`.
- **Wait for editor readiness after restart:** call `shovel_status` until
  `server_running == true` — see [unreal-build](../unreal-build/SKILL.md).

While the editor is down the proxy returns a normal `isError:true` tool result (bounded
at 30s), so a retry loop is safe and survives transient errors — just keep retrying.

## Editor down / restarting

Resources stay **available for the whole session** regardless of editor state — the proxy
always advertises the capability, so a client that starts while the editor is down still
offers `resources/read`. (Before, a cold start printed
`Server "shovel" does not support resources` and stayed broken until the client restarted.)

Editor down:
- `resources/list`, `prompts/list`, `resources/templates/list` → **empty list**, not an error.
- `resources/read`, `prompts/get` → JSON-RPC error **-32002**, "Unreal Editor is not running".

The proxy pushes `notifications/{tools,resources,prompts}/list_changed` when the editor
actually goes down or comes back, so the client re-lists on its own — **no client restart
needed** after starting the editor. Just retry the read. If that first refresh is missed
(client not listening yet, or re-list hit a busy editor) the proxy re-announces every 30s→120s
until the client re-lists a live list — no `/mcp` reconnect needed.

A stalled editor is not a down editor: during a Live Coding compile, a shader batch, GC or
a PIE map load the HTTP server (game-thread ticked) misses its health probe while the
process is alive. The proxy holds `online` and stays silent there, so a `resources/read`
during a compile blocks up to 30s and then errors rather than the list going empty.

## Content type

Most return **`application/json`** — body lands in `result.contents[0].text` as **stringified JSON blob** (JSON in a JSON string — call `fromjson` before drilling).

**Exception:** `unreal://editor/log` returns **`text/plain`** — newline-delimited `[timestamp][verbosity][category] message` lines. Do NOT `fromjson`.

## The 21 URIs

| URI | Returns |
|---|---|
| `unreal://project/info` | Project name, engine version, paths, platform, CPU cores, company, version. |
| `unreal://project/plugins` | Enabled plugins with versions, categories, load source. |
| `unreal://project/settings` | Default/startup maps, game mode, input counts, UI design res. |
| `unreal://project/modules` | Loaded C++ modules (name, path, loaded state, game-module flag). |
| `unreal://project/capabilities` | Shovel module toggles, registered tool namespaces, engine features (Nanite/Lumen/Chaos), engine version. |
| `unreal://level/current` | World/map name, actor count, top-20 class histogram. |
| `unreal://level/bounds` | World AABB — min/max/center/extent/size. |
| `unreal://level/lighting` | Per-light class/intensity/color/mobility + count-by-type. |
| `unreal://level/analysis` | Scene health: null meshes, missing materials, out-of-bounds actors, shadow caster count, high-polycount meshes, warnings. |
| `unreal://editor/selection` | Currently selected actors with name/label/class/folder/hidden/location. |
| `unreal://editor/viewport` | Camera location/rotation, FOV, resolution, realtime flag, exposure `{mode,ev100}`. |
| `unreal://editor/log` | Last 200 editor log entries as newline-delimited `[timestamp][verbosity][category] message` lines. (`text/plain`) |
| `unreal://editor/messages` | Message Log listings (MapCheck, PIE, LoadErrors, BlueprintLog, ...) warnings+errors, non-empty listings only: `listings[{listing,label,counts,messages[{severity,text}]}]`. Check before asking user for a warnings screenshot. |
| `unreal://editor/open_assets` | Assets open in asset editors (most recent first: `path,class,editor,last_activated`) + `content_browser{selected,current_path}`. |
| `unreal://editor/performance` | Instantaneous FPS, frame time ms, memory MB, actor count. |
| `unreal://editor/build` | Live Coding compile status + last result + errors-since-compile. |
| `unreal://editor/crash` | Last crash/ensure context. |
| `unreal://editor/history` | Last 50 MCP tool calls (tool/action/success/timestamp) + top-of-stack undo/redo transaction titles. |
| `unreal://assets/summary` | Total asset count, top-20 class + folder histograms. |
| `unreal://assets/recent` | 20 most recently modified `.uasset` files with mtime + package name. |
| `unreal://sequencer/current` | Level Sequence focused in Sequencer: path, current/start/end frame, playing flag, binding + track counts. |

## Reading a resource in the MCP client

`ReadMcpResource` injects entire `contents[0].text` body into conversation as text. Good for small/medium bodies (project info, viewport, selection, performance). **Can't `grep`/`sed`/pipe over it** — it's in context, not on disk.

## Filtering: read the resource, or use a typed action (prefer #2)

### 1. Read the resource via the MCP client

`resources/read` a URI through your MCP client (the stdio proxy) — e.g. read
`unreal://editor/log` (`text/plain`) or `unreal://level/analysis` (JSON-in-a-string,
parse the inner blob first). The body lands in context; you can't `grep`/`pipe` over it,
so for anything but small bodies prefer a typed action that filters server-side (#2).

### 2. Prefer typed action when filters exist

For "find X in Y," the underlying `*_query` almost always takes filter params doing server-side work. Cheaper, doesn't burn context.

| Instead of `resources/read` on… | Use tool… | With filter params |
|---|---|---|
| `unreal://editor/log` + grep for pattern | `editor.search_logs` | `pattern`, `category`, `verbosity`, `limit` |
| `unreal://editor/messages` for one listing / infos | `editor.get_message_log` | `listing`, `severity_min`, `limit` |
| `unreal://assets/summary` + grep for asset | `project.search` / `project.find_by_type` | `pattern`, `type`, `path_prefix` |
| `unreal://level/current` + filter actors | `mesh.query_nearest` / `query_overlap` / `get_actors_in_volume` / `select_actors` | class filter, tag filter, distance |
| `unreal://editor/build` + grep for errors | `editor.get_build_errors` / `editor.search_build_output` | `pattern`, `category`, `since` |
| `unreal://project/modules` + filter | `source.get_module_info` | `module_name` |

## Rule of thumb

- **Resources** — small-to-medium context dump cheaply (selection, viewport, performance, plugins, project info).
- **Typed actions** — "find X in Y" on large surfaces (logs, assets, actors, source). Server filters; small targeted answer.
- **Bash + jq + curl** — escape hatch for Unix tooling on a body w/o typed-action filter, or to save raw JSON to disk.