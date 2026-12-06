---
name: unreal-pak-inspect
description: Use when checking what a packaged/cooked Unreal build actually ships via Shovel MCP — listing files and sizes inside .pak / .utoc / .ucas (IoStore) containers, finding what bloats a build, and auditing ship-readiness (dev/test/demo content leaked into the cook, editor utilities shipped, stale MapsToCook, too many CulturesToStage, pak compression not taking effect, Steam test AppId 480). Works editor-closed, also on third-party UE4/UE5 builds. Triggers on pak, .pak, utoc, ucas, IoStore, packaged build, shipped content, cook audit, what's in my build, build size, package size, dev content leak, StarterContent shipped, MapsToCook, CulturesToStage, pak compression, extract from pak.
---

# Pak inspect — audit a packaged build

`pak.inspect` — proxy-local tool (never forwarded, editor may be closed). Reads container **indexes only**: no decompression, no Oodle/zlib, no AES key. 7 GB pak ≈ 1 s.

## What's a pak
- Packaged game = cooked assets bundled into containers in `<Build>/<Project>/Content/Paks/` (Mac: inside `.app/Contents/UE/...`).
- `.pak` — one archive + index at EOF (footer → index → full directory index). Versions 10–12 supported (UE 4.26 … 5.x). UE4 builds put everything here.
- `.utoc` + `.ucas` — IoStore (UE5 default). `.ucas` = chunk data, `.utoc` = table of contents + directory index. UE5 still ships a small `.pak` with ini/AssetRegistry beside it. `global.utoc` has no file names (reported as chunk-only, not an error).

## Call
```
pak.inspect({})                                   // newest build under <Project>/Saved/Packaged or Saved/StagedBuilds
pak.inspect({path: "<dir or .pak/.utoc>"})        // any build, incl. third-party
pak.inspect({path, mode: "list", filter: "/Game/Maps/*", limit: 50})
pak.inspect({path, mode: "audit", project: "<.uproject>"})
pak.inspect({path, extract: ["Proj/Proj.uproject"], out_dir: "/tmp/x"})
```
| param | default | notes |
|---|---|---|
| `path` | Paks dir of newest container in `Saved/Packaged` or `Saved/StagedBuilds` | file or dir (recursive, skips `._*`; identical copies e.g. Mac `.app` duplicate counted once → `notes`) |
| `project` | resolved project | enables ini rules (reads `Config/DefaultGame.ini`, `DefaultEngine.ini`) |
| `mode` | `summary` | `summary` / `list` (+`files[]`) / `audit` (containers+totals+findings) |
| `filter` | — | case-insensitive substring, or `*`/`?` glob over whole path; narrows files/by_folder/largest, never findings |
| `group_depth` | 2 | `by_folder` depth below mount root (`/Game/A/B`) |
| `limit` | 200 | cap for `files[]`, `largest[]`; `truncated` flag |
| `extract` / `out_dir` | — / `<Project>/Saved/Shovel/PakExtract` | only **stored + unencrypted .pak** entries; else `extract_skipped[{path,reason}]` |

## Output
- `containers[]`: `file, kind (pak|iostore), version, mount_point, file_count, chunk_count (utoc), index_encrypted, compression_methods, file_bytes (on disk, utoc incl .ucas), stored_bytes, uncompressed_bytes, note?, error?` — one bad container doesn't fail the call.
- `totals`, `by_folder[{folder,files,bytes,stored_bytes}]` (bytes desc), `largest[{path,bytes,stored_bytes,compression,container}]`, `matched_files`, `files[]` (list mode).
- Unnamed IoStore chunks (no file name; not in by_folder/largest): per container + `totals` `unnamed_chunks/unnamed_bytes/unnamed_stored_bytes`, and `unnamed_by_type[{type,chunks,bytes,stored_bytes}]` (stored desc, ignores `filter`). UE5: `ShaderCode` is often the single biggest item (a 5.8 build had 304 MB of shader code next to 138 MB of assets). To shrink it, cut shader permutations: disable unused `r.*` project features (e.g. ray tracing, Lumen, VSM, and each Shading Path you don't use) and Material usage flags. utoc < v4 labels = `type<N>`.
- Paths normalized: `<Proj>/Content/X` → `/Game/X`, `Engine/Content/X` → `/Engine/X`, `…/Plugins/…/<P>/Content/X` → `/<P>/X`; non-content stays raw (`Proj/Config/DefaultEngine.ini`).
- `findings[{rule, severity, message, evidence[≤10], evidence_total}]`, `notes[]` (e.g. ini rules skipped).

## Rules → fix
| rule | fires when | fix |
|---|---|---|
| `dev_content` | non-engine folder segment ~ `ThirdPerson*`, `FirstPerson*`, `StarterContent`, `Test(s)`, `Trash`, `Temp`, `Debug*`, `*Tutorial*`, `*Demo*`, `*Example*`, `Developers`, `Sandbox` | `+DirectoriesToNeverCook=(Path="/Game/X")` in DefaultGame.ini; or remove the hard reference pulling it in (`project_query({action:"find_references", params:{asset_path:"/Game/X/Asset"}})`) |
| `editor_only_assets` | `EditorUtilities/`, `EUW_`/`EUB_`/`EUT_` shipped | move under an editor-only folder in NeverCook |
| `maps_to_cook_missing` | `+MapsToCook` map has no `.umap` in build | delete/rename entry (Project Settings → Packaging) |
| `cultures_overstaged` | >20 `+CulturesToStage` and >4× shipped localized cultures | list only translated cultures |
| `compression_mismatch` | ini `PakFileCompressionFormats`/`Method` (Kraken/Mermaid/… = Oodle) not among containers' methods | set `PakFileCompressionFormats=Oodle`, check platform ini overrides |
| `steam_test_appid` | `SteamDevAppId=480` + Shipping/ForDistribution | real AppId or disable OnlineSubsystemSteam |
| `index_encrypted` (info) | AES-encrypted index | no listing possible; audit your own unencrypted build |

## Workflow
1. `build.package({configuration: "Shipping"})` → poll `build.status` → on success it carries `output_dir`.
2. `pak.inspect({path: output_dir, mode: "audit"})` → fix findings → `mode: "summary"` → shrink biggest `by_folder`/`largest`.
3. Re-package, re-inspect; compare `totals.stored_bytes`.

## Limits
- Index only: can't read compressed file contents (most ini in UE4 paks are Zlib; UE5 default Oodle) → extract works for stored entries only; IoStore chunks never.
- `.pak` < v10 (UE ≤ 4.25) unsupported (container `error`). utoc TOC versions 2–8 (UE 5.x); newer → container `error`.
- Sizes: `bytes` = uncompressed, `stored_bytes` = on disk (IoStore: sum of compression blocks).
