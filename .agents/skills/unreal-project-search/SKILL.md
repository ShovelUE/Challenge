---
name: unreal-project-search
description: Use when searching for assets, references, or dependencies across an Unreal project via Shovel MCP — FTS5 full-text search, asset discovery, reference tracing, type filtering. Triggers on find asset, search project, asset references, where is, dependencies.
---

# Unreal Project Search Workflows

Project-wide index via `project_query()`. Discover: `shovel_discover({ namespace: "project" })`.

## Asset Path Conventions

Content browser format, no `.uasset`:

| Location | Path Format | Example |
|----------|------------|--------|
| Project Content/ | `/Game/Path/To/Asset` | `/Game/Materials/M_Rock` |
| Project Plugins/ | `/PluginName/Path/To/Asset` | `/MassProjectile/Materials/M_Example` |
| Engine Plugins | `/PluginName/Path/To/Asset` | `/Niagara/DefaultAssets/SystemAssets/NS_Default` |

Project plugins use the `.uplugin` MountPoint (defaults to `/<PluginName>/`). Most plugins mount `Content/` there directly.

## Action Reference

| Action | Params | Purpose |
|--------|--------|---------|
| `search` | `query`, `limit`?, `asset_class`? | FTS5 across asset metadata and graph-node metadata. `asset_class` filters to one or more classes (string or array), case-insensitive, applied INSIDE the SQL so `limit` counts matching rows |
| `find_references` | `asset_path` | All assets referencing |
| `find_by_type` | `asset_type`, `path_prefix`? (`/Game/Megascans` — folder-bounded, no `/Game/FooBar` bleed), `module`?, `limit`? (100), `offset`? | List by type, sorted by path; filters applied in SQL so paging is exact |
| `add_feature_pack` | `list:true` (+`details`) OR `pack` (stem `TP_ThirdPersonBP`, template folder, ident, or abs `.upack`/`manifest.json`), `install_path`? (`/Game`) | = Content Browser "Add Feature or Content Pack" (e.g. Third Person into an existing project). `list` first. Returns `imported_packages[]`, `new_files[]` (Config/Source copies — C++ packs need a rebuild), `warnings`. |
| `get_asset_details` | `asset_path` | Metadata |
| `get_stats` | — | Counts by type, module_breakdown, freshness |
| `export_asset_text` | `asset_path`, `object_filter`?, `grep_pattern`?, `context_lines`?, `max_bytes`? | Whole-asset T3D dump + grep. Escape hatch when no typed read exposes the surface you need. `grep_pattern` returns matches with context; `max_bytes` is a hard budget |

## FTS5 Search Syntax

The `search` action uses SQLite FTS5 under the hood. Key syntax:

| Pattern | Meaning |
|---------|---------|
| `BP_Enemy` | Match exact token |
| `BP_*` | Prefix match |
| `"BP_Enemy Health"` | Exact phrase |
| `BP_Enemy OR BP_Ally` | Either term |
| `BP_Enemy NOT Health` | Exclude term |
| `NEAR(BP_Enemy Health, 3)` | Terms within 3 tokens |
| `asset_name:BP_Enemy` | Match only that column |
| `{asset_name description}:Enemy` | Match either listed column |

`NEAR/3` is **not** FTS5 syntax — only the `NEAR(a b, N)` form parses.

## What `search` Actually Indexes

Two FTS5 tables, merged:

| Table | Indexed columns |
|-------|-----------------|
| assets | `asset_name`, `asset_class`, `description`, `package_path`, `module_name` |
| graph nodes | `node_name`, `node_class`, `node_type` |

Variables and parameters are **not** in the full-text index — they are indexed as
structured rows, so reach them via `get_asset_details`, not `search`.

A column filter must name columns from **one** table. `node_name:Branch` and
`asset_name:BP_Enemy` each work; `asset_name:X OR node_name:Y` names columns from
both tables, so no single table can answer it and it is rejected as an invalid query.

## Errors and Limits

- `limit` defaults to 50, clamped 1-1000. `query` is capped at 4096 characters.
  `asset_class` takes at most 32 classes.
- Malformed FTS5 syntax, or a column no table exposes, is a **caller** error
  (`-32602`). It no longer comes back as a successful empty result set, so an empty
  `results[]` now genuinely means "nothing matched".
- A storage or schema failure is reported separately (`-32603`) — "your query was
  wrong" and "the index is broken" are no longer the same answer.

## Common Workflows

### Find any asset by name
```
project_query({ action: "search", params: { query: "BP_Player*" } })
```

### Find all Blueprints in the project
```
project_query({ action: "find_by_type", params: { asset_type: "Blueprint" } })
```

### Find all assets referencing a material
```
project_query({ action: "find_references", params: { asset_path: "/Game/Materials/M_Skin" } })
```

### Find references to a plugin asset
```
project_query({ action: "find_references", params: { asset_path: "/MassProjectile/Materials/M_Example" } })
```

### Get detailed metadata for an asset
```
project_query({ action: "get_asset_details", params: { asset_path: "/Game/Blueprints/BP_Player" } })
```

### Check index health
```
project_query({ action: "get_stats", params: {} })
```

### Find all Niagara systems
```
project_query({ action: "find_by_type", params: { asset_type: "NiagaraSystem" } })
```

### Find assets by variable or parameter name
```
project_query({ action: "search", params: { query: "Health" } })
```

## Supported Asset Types

`find_by_type` covers:
- `Blueprint`, `WidgetBlueprint`, `AnimBlueprint`
- `Material`, `MaterialInstance`, `MaterialFunction`
- `NiagaraSystem`, `NiagaraEmitter`
- `AnimSequence`, `AnimMontage`, `BlendSpace`
- `Texture2D`, `StaticMesh`, `SkeletalMesh`
- `DataTable`, `CurveTable`, `SoundWave`

## Tips

- Index builds on first launch, auto-updates — `shovel_reindex()` = incremental delta, `shovel_reindex({force:true})` = full wipe + rebuild
- FTS5 covers asset and graph-node metadata only — variables and parameters are structured rows, read them with `get_asset_details`
- `find_references` for dep chains before delete/rename
- Combine w/ domain tools: search → inspect w/ `blueprint_query`, `material_query`, etc.
- `get_stats` shows last index time; trigger `shovel_reindex()` if stale
- `shovel_discover('namespace')` lists action names + one-line descriptions (terse). Add `action_name` for one action's required/optional params

## Reflection Intelligence (v0.17)

New read-only query namespaces (mine project artifacts via EngineSource.db, $0 LLM cost). Need an index — run `source_query('trigger_reindex')` first.
- `decision_query` (5) — architectural decisions from project markdown
- `risk_query` (6) — hotspot / co-change / churn / release-window / conditional-gate risk, mined from git history. Paths are project-relative, incl. nested plugin repos and a project inside a larger repo.
  - Empty `get_hotspot_score` / `get_cochange_pairs` / `get_file_churn` / `get_release_window_hotspots` → read `diagnostics {repos_scanned[], repos_skipped[{path,reason}], hint?}` — empty data vs no repo mined.
  - `get_mining_status` — resolved repos, skipped candidates + reason, settings in force, table row counts, `stamps{stored/current code version, stored_config_fingerprint, current_config_fingerprint, config_matches}`. Start here when risk comes back empty.
  - Editing a risk setting (`GitRepoRoots`, noise filter, window sizes) re-mines on the next risk query — no restart.
- `cppreflect_query` (6) — UHT C++ reflection edges + asset-graph joins
- `network_query` (4) — replication + RPC reflection
- `pipeline_query` (2) — composer pipelines (PR review, release readiness)
- `reflect_query` (1) — force reflection-index rebuild

Audit actions added to existing ns: `material/audit_orphan_materials`, `niagara/audit_cross_asset_refs`, `blueprint/audit_cdo_drift`, `project/audit_orphan_assets` (pages over a name-sorted list, so `cursor` pages don't overlap; default scope = `/Game` + project's own plugin mounts (`<Project>/Plugins`, Shovel excluded) — engine plugin mounts like `/Niagara`, `/MeshPartition` skipped; opt `root` e.g. `"/Game/Props"` or `"/Niagara"` → only that subtree, trailing `/` + case ignored, echoed as `root`; `root:"*"` (or `"/"`) = every mount; response `scope` project\|root\|all + `roots` list; changing `root`/`asset_class_filter` invalidates a `cursor`), `source/audit_module_dep_reality` (a source reindex after upgrading fixes project symbols mis-attributed to engine modules).

Offline (editor closed): same query surface via `Tools/MonolithQuery` exe / `Scripts/shovel_offline.py`.
