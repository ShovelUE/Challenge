---
name: unreal-python
description: Use when you need to execute arbitrary Python inside the running Unreal Editor via Shovel MCP — for gap-filling an API not covered by typed actions, ad-hoc inspection, or one-off automation. Also covers where a kept script belongs on disk (Scripts/ tooling vs the test dir). Triggers on python, unreal.py, py command, execute python, run script, save script, keep script, where to put script, Scripts dir, Tests dir.
---

# Unreal Python Execution

**1 action** via `python_query()`. Discover with `shovel_discover({ namespace: "python" })`.

## When to use this (vs typed actions)

Shovel has 1226 typed actions across 16 domains. **Prefer typed** — validated, schema-checked, rollback-aware, no Python required. Reach for `python_query` only when:

- No typed action exists for the `unreal.*` API.
- Prototyping/one-off inspection.
- Combining many engine calls in one atomic flow (else many MCP round-trips).

Wrong uses: BP edit (use `blueprint_query`), material (use `material_query`), asset search (use `project_query`), log read (use `editor_query`).

## Action

| Action | Purpose |
|--------|---------|
| `execute_script` | Write a script to `Saved/Monolith/PythonScripts/<unix>_script.py` and run it via `py "<path>"`. Returns captured output + parsed traceback on exception. |

### Parameters

| Name | Type | Required | Notes |
|------|------|----------|-------|
| `code` | string | yes | Python source. UTF-8 safe. Multi-line via `\n`. |
| `description` | string | no | Short note; slugified into the script filename. Not injected into the script. |

### Return shape

```
{
  "output":            "<stdout + stderr, as captured by the Python plugin>",
  "script_path":       "<abs path under Saved/Monolith/PythonScripts/>",
  "had_python_error":  <bool>,
  "description":       "<echo, if provided>",

  // only present when had_python_error is true:
  "error_type":        "NameError",
  "error_message":     "name 'foo' is not defined",
  "error_line":        7,
  "error_frame":       "my_function",  // from `, in <name>` — may be absent
  "traceback":         "<the raw trace on its own; also appended to output>"
}
```

`had_python_error` is the Python plugin's own verdict (`ExecPythonCommandEx`), not a text scan: **true iff the script raised an UNCAUGHT exception**. A script that catches its own exception is a success — the text still shows up in `output`/`errors[]`. Printing the word `TypeError` no longer trips it.

Structured `error_*` needs the traceback parser to read frame/exception; unparseable cases still give `had_python_error: true`, with the raw trace in `traceback` (read that, or `output`).

## How to read errors

1. **Check `had_python_error` first.** `false` → script succeeded; `output` = `print`/`unreal.log` text.
2. **`true` + `error_type` present** → jump to that line in submitted `code` (1-indexed).
   ```
   had_python_error: true
   error_type:    "NameError"
   error_message: "name 'foo' is not defined"
   error_line:    3
   error_frame:   "do_work"
   ```
   → edit line 3 of previous `code` (in `do_work`) and retry.
3. **`true` w/o structured fields** (unparseable traceback or false-positive keyword match like `print("Exception:")`) — scan `output` for `Traceback (most recent call last):`.
4. **`SyntaxError`** — `error_line` pinpoints offending line; `error_frame` empty (no frame for SyntaxErrors).
5. **Categories:**
   - `NameError`/`AttributeError` → typo, missing `import`, or attribute not on this UE's `unreal.*`. Cross-check via `source_query`.
   - `ImportError`/`ModuleNotFoundError` → not in UE embedded Python. UE ships stripped interpreter — `numpy`/`pandas`/most pip NOT available. Install manually if needed.
   - `TypeError` → wrong arg type to `unreal.*` call. Traceback names expected type.
   - `RuntimeError` → explicit `raise` or engine-side failure (invalid path, disallowed in current state).
   - `IndentationError`/`SyntaxError` → source malformed. `error_line` pinpoints.

## Inspecting saved script

`script_path` is real file under `<Project>/Saved/Monolith/PythonScripts/`. Contains exact `code` submitted — no wrapping. If `output` looks mangled (encoding, line endings), open the file. Re-run via UE console `py "<path>"` for debug without MCP roundtrip.

## Keeping a script — `Scripts/` vs the test dir

`Saved/Monolith/PythonScripts/` is scratch (pruned). A script worth keeping goes in exactly one of two project dirs — mixing these up is the common mistake:

| Dir | Holds | Litmus |
|---|---|---|
| `Scripts/` | Python run as a dev **tool**: build/cook wrappers, codegen, in-editor automation that *makes* content (build a map, spawn+pose characters, screenshot pass). Role sub-dirs fine — `Scripts/UE/` for the ones that `import unreal`. | It DOES something. No assertions; output = assets/levels/files. |
| `Tests/` (some projects use `Test/` — follow what's already there) | Unit + integration tests plus their fixtures / golden data. | It ASSERTS. Can fail CI. |

One-way dependency: nothing under the test dir may need what `Scripts/` produces — check fixtures in beside the tests instead. Neither dir is `Content/Python/` (that ships/cooks) or `/tmp` (evaporates).

## Gotchas

- **Requires `PythonScriptPlugin`** in target project. If missing/uninitialized, `execute_script` now returns an explicit error instead of silently succeeding with empty output.
- **Game thread** — long scripts block editor UI. Don't `time.sleep(60)`.
- Threads/async inside the script don't capture output, and an exception raised there is invisible to `had_python_error` — only what happens before the script returns is captured. Same for tick/Slate callbacks the script registers. Write results to a file and read it back if you need those.
- Both `unreal.log_error()` and `print()` captured.
- `HitResult` has no attribute access and no `break_hit_result`: use `hit.to_tuple()` (18 slots; `[4]` location, `[5]` impact point, `[7]` impact normal, `[9]` hit actor). `line_trace_single` returns `None` on a miss.
- `NavigationSystemV1.project_point_to_navigation` returns the QUERY point unchanged when nothing projects (no failure flag) — compare to the input; `k2_project_point_to_navigation` doesn't exist.
- `EditorAssetLibrary.load_asset` / `duplicate_asset` return `None` while PIE runs.
- AI helpers: `unreal.AIHelperLibrary` (not `AIBlueprintHelperLibrary`).
- One file per call, named `<slug>_<unix>_<counter>.py`. Auto-pruned to the newest 1000.

## Example

```
python_query({ action: "execute_script", params: {
  code: "import unreal\nprint(unreal.SystemLibrary.get_engine_version())"
}})
// → { output: "5.7.0-...", had_python_error: false, ... }
```

Error path:
```
python_query({ action: "execute_script", params: {
  code: "import unreal\nunreal.log(\"start\")\nraise RuntimeError(\"oops\")"
}})
// → {
//     output: "start\nTraceback (most recent call last):\n  File \"...\", line 3, in <module>\nRuntimeError: oops",
//     had_python_error: true,
//     error_type: "RuntimeError",
//     error_message: "oops",
//     error_line: 3
//   }
```
