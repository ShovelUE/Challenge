---
name: unreal-editor-utility
description: Use when you need to invoke team-authored in-editor tooling built from Editor Utility Blueprints (EUB), Editor Utility Widgets (EUW), or Editor Utility Tasks (EUT) via Shovel MCP. Covers run-once utilities, docked UMG tool panels, and async long-running editor jobs. Triggers on editor utility, EUB, EUW, EUT, Blutility, run utility, spawn utility tab, run editor task.
---

# Unreal Editor Utility

**14 actions** in `editor_utility`. Wraps `UEditorUtilitySubsystem` to launch pre-authored editor tooling instead of reimplementing in Python. Discover: `shovel_discover({ namespace: "editor_utility" })`.

## When to use

Reach for `editor_utility.*` when project already ships an EUB/EUW/EUT for the job. For one-off w/o existing asset, prefer `python.execute_script`. Need a new EUW asset to spawn? `ui.create_widget_blueprint {save_path, editor_utility:true}`.

Typical:
- Run team-authored "reset to defaults" EUB before save.
- Open docked EUW inspector panel with scripted actions.
- Kick off long-running rebake/reimport EUT and poll.

## Asset types

| Type | Asset class | Lives in | Runner |
|------|-------------|----------|--------|
| **EUB** — Editor Utility Blueprint | `UEditorUtilityBlueprint` / `UBlutilityFunctionLibrary` | BP with `CallInEditor` functions | `editor_utility.run` |
| **EUW** — Editor Utility Widget | `UEditorUtilityWidgetBlueprint` | UMG widget docked as editor tab | `editor_utility.spawn_tab` |
| **EUT** — Editor Utility Task | `UEditorUtilityTask` blueprint | Async job with `FinishExecutingTask` | `editor_utility.run_task` |

## Actions

### Generic runnable (EUB / BFL)
| Action | Purpose |
|--------|---------|
| `run` | Load asset by `asset_path`, call `UEditorUtilitySubsystem::TryRun`. Returns `{ ok }`. |
| `run_class` | Load `UClass` by `class_path` (BP class needs `_C` suffix), call `TryRunClass`. |
| `can_run` | Probe whether the subsystem will accept `asset_path`. |
| `release_instance` | Drop the subsystem's retained instance of `asset_path` so it can be GC'd. |

### Widget tabs (EUW)
| Action | Purpose |
|--------|---------|
| `spawn_tab` | Spawn an EUW as a docked tab. Returns server-assigned `tab_id`. |
| `spawn_tab_with_id` | Spawn with a caller-supplied `tab_id` — idempotent re-open. |
| `spawn_registered_tab` | Re-open a tab previously registered in this session by `tab_id`. |
| `tab_exists` | `{ exists: bool }` for the given `tab_id`. |
| `close_tab` | Close the tab. `{ closed: bool }`. |
| `unregister_tab` | Close *and* unregister so the ID is free to reassign. |
| `find_widget_for_blueprint` | Return the currently-tabbed widget for an EUW path (null if not tabbed). |

### Async tasks (EUT)
| Action | Purpose |
|--------|---------|
| `run_task` | Instantiate a `UEditorUtilityTask` from a BP path and execute. Returns `async_job_id`; poll via `shovel.get_async_job`. Completion carries `was_canceled`. |
| `cancel_task` | Request cancel for a task by its `async_job_id`. Task observes via `WasCancelRequested()`. |

> Client-resolved tasks: if a call comes back with no `job_id`/`async_job_id`, your MCP client
> negotiated `io.modelcontextprotocol/tasks` and already polled the task to completion — use the
> result as-is, there is nothing to poll.

### Introspection
| Action | Purpose |
|--------|---------|
| `list_registered_tabs` | Snapshot of currently-registered tab IDs. |

## Parameter cheat sheet

| Name | Shape | Used by |
|------|-------|---------|
| `asset_path` | `/Game/...` asset path (no extension needed) | `run`, `can_run`, `release_instance` |
| `class_path` | `/Game/.../BP_Foo.BP_Foo_C` | `run_class` |
| `widget_path` | EUW BP path | `spawn_tab`, `spawn_tab_with_id`, `find_widget_for_blueprint` |
| `task_path` | EUT BP path | `run_task` |
| `tab_id` | string (FName on the engine side) | tab lifecycle actions |
| `async_job_id` | job id from `run_task` | `cancel_task` |

## Async pattern

`run_task` returns immediately with:

```json
{ "async_job_id": "...", "poll_with": "shovel.get_async_job", "task_path": "..." }
```

Poll `shovel.get_async_job({ job_id })` until `status` is `completed`, `failed`, or `canceled`. The `result` payload on completion includes `was_canceled`.

## Gotchas

- **BP class paths need `_C`.** `run_class` takes class not asset — `/Game/.../EUB_Foo.EUB_Foo_C`, not `/Game/.../EUB_Foo`.
- **EUWs must be `UEditorUtilityWidgetBlueprint`**, not plain `UWidgetBlueprint`. Wrong kind rejected. `ui.create_widget_blueprint editor_utility:true` makes the right kind.
- **Tabs survive the call.** `spawn_tab` docks a panel; call `close_tab`/`unregister_tab` to clean up.
- **No UPROPERTY injection.** Set spawned widget/BP props via `python.execute_script` after spawn.
- **Editor-only.** Errors if `GEditor` null (commandlet/headless).
- **EUT test fixture.** `run_task` happy-path test (`Tests/test_editor_utility.py`, env `SHOVEL_TEST_EUT_PATH`) needs BP subclassing `UEditorUtilityTask` wiring `ReceiveBeginExecution` → `FinishExecutingTask(bSuccess=true)`. EUB+EUW auto-built by `test_editor_utility_fixture.py`; EUT graph is user-authored (fiddly from Python).
