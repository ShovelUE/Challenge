---
name: unreal-toolset
description: Use when you want to author a NEW reusable MCP tool at runtime — wrap a repeated Python/unreal automation into a named, schema-validated tool callable via toolset_query, instead of re-sending the same python.execute_script every time. Covers registering, discovering, invoking, persisting, and removing agent-authored Python tools via Shovel's `toolset` namespace. Triggers on author a tool, register a tool, create custom MCP tool, make a reusable tool, add my own action, toolset_query, shovel_tool, runtime tool, custom command, save this script as a tool, persist a tool.
---

# Runtime Toolset Authoring (`toolset` namespace)

Register a Python function as a live MCP tool callable via `toolset_query({action:"<name>", params:{...}})`. No rebuild, no restart. Shovel-native (not Epic's ToolsetRegistry). Use it to turn a repeated `python.execute_script` into a named, validated, discoverable tool.

## Availability (on by default)
**Enable Toolset Authoring** (default on) + **Enable Python Module** in Project Settings → Plugins → Shovel → Modules (restart to change). If `toolset_query` is missing / `shovel_discover({namespace:"toolset"})` errors → it was disabled. Grants arbitrary-Python trust (same as `python.execute_script`); disable to remove the namespace, or `bAllowToolsetInvoke=false` to freeze invocation.

## Author contract
A tool = a Python fn taking ONE dict (`params`), returning JSON-serializable value. Decorate with `@shovel_tool`:

```python
@shovel_tool(
    name="grid_spawn",                       # ^[a-z][a-z0-9_]*$, not a mgmt verb
    description="Spawn N cubes in a row.",
    params={"count": {"type":"integer","required":True,"description":"how many"},
            "spacing": {"type":"number","default":200,"description":"cm between"}},
)
def grid_spawn(p):
    import unreal
    sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    for i in range(p["count"]):
        sub.spawn_actor_from_class(unreal.StaticMeshActor,
            unreal.Vector(i*p.get("spacing",200),0,0), unreal.Rotator())
    return {"spawned": p["count"]}
```

- `shovel_tool` + `register` are pre-injected — no import needed (`import shovel_toolsets` also works). Helpers/imports in the same `code` stay bound to the tool.
- `params` = dict `name -> {type, required?, description?, default?, enum?, aliases?}`. Stored verbatim → drives `shovel_discover` AND required/unknown-key/`STRICT_PARAMS` validation like a built-in. **Declare every param.**
- Runs **sync on the game thread** — no blocking loops/sleeps (hangs editor, no timeout).
- Python **can't** call back into C++ — use `unreal.*` for engine access.

## Actions (`toolset_query({action, params})`)
| action | params | note |
|---|---|---|
| `register` | `code`*, `persist`=true, `overwrite`=true | exactly ONE tool per call |
| `unregister` | `name`*, `delete_file`=false | single-action removal |
| `list` | — | name, description, persisted, path, param_keys |
| `get_source` | `name`* | code + description + params_schema |
| `reload` | — | re-scan persisted dir, re-register all |

## Loop
1. `toolset_query({action:"register", params:{code:"<@shovel_tool ...>"}})`
2. `shovel_discover({namespace:"toolset", action_name:"<name>"})` → confirm it + its param schema (freeform action, so discover is the source of truth, not tools/list). Bare `shovel_discover({namespace:"toolset"})` is terse — names only
3. `toolset_query({action:"grid_spawn", params:{count:5}})`

## Persistence
- **`persist:true` (default):** saves `code` → `<Project>/Content/Python/ShovelToolsets/<name>.py`; auto-reloads every launch (while authoring stays enabled). Remove with `unregister delete_file:true`.
- **`persist:false`:** session-only; gone on editor restart.

## Return / errors
Non-object return is wrapped `{"result": <value>}`. A raised exception → MCP error with `error_type` + `traceback` in `error.data`. Non-JSON return → `NonSerializableResult` error.

## Gotchas
- New tool not callable via a hardcoded `toolset_query` enum? There is none — action is freeform; discover, don't rely on `tools/list`.
- `register` rejects code that registers 0 or >1 tools; split multi-tool code.
- `overwrite:false` + existing name → rejected (edit = re-register, default overwrite).
- `bAllowToolsetInvoke` (Action Gates) freezes invocation without unregistering.
- Per-editor: in-memory tools don't cross editors; share via `persist` + `reload` in the other editor.
