---
name: unreal-blender
description: Use when an Unreal task needs Blender via Shovel MCP — mesh cleanup/repair, quad or voxel remesh/retopo, decimate, UV unwrap/lightmap UVs, Cycles baking high->low (normal/AO), auto-rigging an unrigged mesh (Rigify), converting .blend/.obj/.usd/.stl/.ply/.abc to FBX/GLB, splitting kitbash .blend files, Geometry Nodes variants, turntable previews, round-tripping UE assets through Blender, running bpy code, or mcp-for-blender features (scene info, viewport screenshot, Poly Haven, Sketchfab, Poly Pizza, Hyper3D Rodin, Hunyuan3D). Also: finding/installing Blender. Triggers on blender, bpy, .blend, remesh, retopology, quadriflow, decimate, bake normal map, bake AO, high poly to low poly, auto rig, rigify, UV unwrap, lightmap UV, convert blend, geometry nodes, turntable, send to blender, mcp-for-blender, blender-mcp, execute_blender_code, install blender.
---

# Blender via Shovel (`blender_query`)

**55 actions** via `blender_query({ action, params })`. Discover: `shovel_discover({ namespace: "blender" })`, one schema: `shovel_discover({ namespace: "blender", action_name: "<a>" })`.

What it is: Unreal editor (C++ module `MonolithBlender`) ↔ TCP 127.0.0.1 ↔ `shovel_bridge.py` running INSIDE Blender (`blender --python shovel_bridge.py`). Bridge also loads the vendored mcp-for-blender addon (MIT) and serves its commands. No host Python / uv / uvx / add-on install needed — Blender's bundled Python runs everything. Nothing added to `.mcp.json`.

Two sessions:
- **worker** — `blender -b --factory-startup`, headless, spawned lazily by pipeline actions, quits after idle (Project Settings → Shovel → Blender → Worker Idle Timeout, 300 s). One job at a time; jobs queue.
- **gui** — interactive Blender for scene work + parity actions. Auto-launched (`auto_launch` default true) or `launch`. A Blender the user started is used too if it runs the Shovel add-on (`install_addon`) or upstream mcp-for-blender on :9876 (reduced feature set; `backend` field says which).

## Setup flow (always first)

1. `status` → `found`, `blender{executable,version,source}`, `sessions`, `download{version,size_mb,url,destination}`.
2. `found:false` →
   - **ask the user in chat** whether Shovel may download Blender `<version>` (~350-400 MB, official download.blender.org, sha256-verified, per-user cache `~/.shovel/blender/<ver>` / `%LOCALAPPDATA%\Shovel\blender\<ver>`), or whether they have Blender somewhere (`set_path`).
   - yes → `install` → returns `job_id`, `status:"awaiting_user_confirmation"`. **Nothing downloads yet.** Tell user: "click **Download** in the Unreal Editor notification (bottom-right)". Poll `shovel_get_async_job(job_id)` every 5-10 s.
   - job fails `user_declined` → stop, don't retry. `confirmation_timeout` → ask again first.
   - unattended editor → install refuses; use `set_path`.
3. Resolution order: `BlenderExecutablePath` setting → env `SHOVEL_BLENDER`/`BLENDER_PATH` → Shovel cache → OS probes (mac /Applications + ~/Applications + Steam + Spotlight; win registry .blend assoc + Program Files + Steam + PATH; linux PATH, /snap, /opt, ~/blender-*; Flatpak ignored). Min version 4.2 (setting). Pinned download: 5.2 LTS (Intel mac: 4.5 LTS).
4. `detect` lists every candidate + why others were rejected. `set_path {path}` validates + persists (mac: `.app` ok).

User can also: Tools → Shovel → Blender → Download Blender LTS… / Launch Blender.

## Actions

### Lifecycle (7)
| Action | Params | Notes |
|---|---|---|
| `status` | `rescan?` | cheap, starts nothing |
| `detect` | — | all candidates |
| `install` | — | user must click Download; async job |
| `set_path` | `path` (empty = clear) | |
| `launch` | `open?` .blend, `factory_startup?` | GUI session |
| `stop` | `which` gui\|worker\|all, `force?` | GUI unsaved work lost → `save_blend` first; user-started Blender only disconnected |
| `install_addon` | `uninstall?` | persistent add-on in user's Blender profile; user clicks Install; async job. Rarely needed |

### Pipeline — headless worker (12 + round trip 2)
All take `input`: mesh file(s) **or** UE asset path(s) `/Game/...` (exported to GLB automatically). Async jobs (except `analyze_mesh`) → poll `shovel_get_async_job`. Output files land in `job_dir` (`<Project>/Saved/Shovel/Blender/jobs/...`). Common output opts: `format` (fbx default = Unreal preset: Smoothing=Face, rot/scale applied, no leaf bones, deform bones only), `output`, `name`, `origin` keep|bottom|center, `move_to_origin`. Import into UE: pass `destination:"/Game/..."` (+ `destination_name`, `replace_existing` default true, `material_import`) or `then_import:{...mesh.import_mesh opts}`; result gets `imported`.

| Action | Key params |
|---|---|
| `analyze_mesh` (sync) | → per-object tris/ngons/loose_parts/non_manifold/boundary/zero_area/inconsistent normals/watertight/uv islands/dimensions_cm/transforms_applied + `issues[]` |
| `cleanup_mesh` | `merge_distance` 0.0001 m, `delete_loose`, `dissolve_degenerate`, `recalc_normals` outside\|inside\|none, `fill_holes` N, `triangulate`, `join`, `shade` smooth_by_angle\|smooth\|flat\|keep, `smooth_angle` |
| `remesh` | `mode` quadriflow\|voxel, `target_faces` 5000, `voxel_size`, `shrinkwrap` true, `uv_unwrap` smart\|lightmap\|cube\|none, `preserve_sharp`, `symmetry` |
| `decimate` | `mode` collapse\|planar\|unsubdiv, `ratio` or `target_tris`, `planar_angle`, `iterations` |
| `uv_unwrap` | `method` smart\|lightmap\|cube\|seams\|sharp, `uv_channel` (1 = lightmap ch), `island_margin`, `angle_limit`, `seam_angle` |
| `bake_maps` | `input`=low, `high`=high (optional → self-bake), `maps` [normal, ao, base_color, roughness, emission, combined], `resolution` 2048, `normal_convention` directx (UE, default)\|opengl, `cage_extrusion` 0.02 m, `samples`, `device` CPU\|GPU. Auto-unwraps UV-less low. With destination: low mesh + `T_*` textures (normal→TC_Normalmap, ao/roughness linear masks) |
| `auto_rig` | `rig_type` basic_human\|human\|basic_quadruped\|cat\|horse\|wolf\|bird\|shark\|chain, `bones` (chain). Imports as SkeletalMesh |
| `convert` | many inputs → many outputs; `apply_transforms`, `join` |
| `split_blend` | `by` object\|collection, `filter`, `recenter` true, `limit` |
| `geometry_nodes` | `library` .blend, `node_group`, `inputs{name:value}`, optional base `input`, `list_inputs:true` to inspect |
| `render_preview` | `views` 4, `resolution` 512, `engine` eevee\|workbench\|cycles, `background` transparent\|#rrggbb → `images[]` PNG paths (open to view) |
| `run_script` | `code`, `inputs{}`, `input` files; script globals `bpy, inputs, output_dir, outputs, progress(f,msg)`; fill `outputs` |
| `send_to_blender` (sync, gui) | `assets` /Game paths or files → imported into GUI Blender collection `Unreal` |
| `pull_from_blender` (sync, gui) | `destination` required, `object_names`\|`collection`\|selection, `destination_name`, `replace_existing` → exported (copies, scene untouched) + imported; armature ⇒ SkeletalMesh |

### mcp-for-blender parity — GUI session (34)
Same names/params as upstream MCP tools. Screenshot/previews return `filepath` PNG (not inline image) → open file to look.
- Scene: `get_addon_status`, `get_scene_info`, `get_object_info {object_name}`, `get_world_state_snapshot`, `get_viewport_screenshot {max_size}`, `export_scene {filepath, format glb|fbx, object_names?, selection_only?, apply_modifiers?}`, `open_blend {filepath}`, `save_blend {filepath?}`, `disable_telemetry` (no-op)
- Code/API: `execute_blender_code {code, timeout_s?}` (async → `job_id`), `describe_node_type {bl_idname, property_overrides?}`, `bpy_api_lookup {query}`
- Poly Haven: `get_polyhaven_status`, `get_polyhaven_categories {asset_type}`, `search_polyhaven_assets {query?, asset_type, category?, attributes?, min_size_m?, limit}`, `get_polyhaven_asset_preview {asset_id}`, `download_polyhaven_asset {asset_id, asset_type hdris|textures|models, resolution, file_format?}` (async), `set_texture {object_name, texture_id}` (async)
- Sketchfab (key = Asset Import → Sketchfab API Token): `get_sketchfab_status`, `search_sketchfab_models {query, categories?, count, downloadable}`, `get_sketchfab_model_preview {uid}`, `download_sketchfab_model {uid, target_size m}` (async)
- Poly Pizza (key: Blender → Poly Pizza API Key): `get_polypizza_status`, `search_polypizza_models {query?, category?, licence CC0|CC-BY, animated?, limit}`, `download_polypizza_model {model_id, normalize_size?, target_size?}` (async)
- Hyper3D Rodin (key+mode in settings; costs credits): `get_hyper3d_status`, `generate_hyper3d_model_via_text {text_prompt, bbox_condition?}`, `generate_hyper3d_model_via_images {input_image_paths | input_image_urls}`, `poll_rodin_job_status {subscription_key | request_id}`, `import_generated_asset {name, task_uuid | request_id}` (async)
- Hunyuan3D: `get_hunyuan3d_status`, `generate_hunyuan3d_model {text_prompt?, input_image_url?}`, `poll_hunyuan_job_status {job_id}`, `import_generated_asset_hunyuan {name, zip_file_url}` (async)
- Provider knobs (env vars read by the vendored addon per call; not in UE settings yet → set in the editor's env, or at runtime via `execute_blender_code {code:"import os; os.environ['SHOVEL_BLENDER_HYPER3D_TIER']='Gen-2.5-Medium'"}`):
  - Rodin: `SHOVEL_BLENDER_HYPER3D_TIER` (`Gen-2.5-Minimum|Extreme-Low|Low|Medium|High|Extreme-High`; default `Gen-2.5-Low`, free-trial key → `Sketch`), `_QUALITY` (main site), `_MESH_OPTION` (fal `quality_mesh_option`, e.g. `4K Quad`), `_HOST` (default `api.hyper3d.com`). FAL_AI mode = `fal-ai/hyper3d/rodin/v2.5` (~$0.40/gen), PBR glb.
  - Hunyuan: `SHOVEL_BLENDER_HUNYUAN3D_MODEL` (`3.1` default; `3.0` auto when LowPoly/Sketch), `_GENERATE_TYPE` (`Normal|LowPoly|Geometry|Sketch`), `_FACE_COUNT` (3000–1500000), `_POLYGON_TYPE` (`triangle|quadrilateral`, LowPoly only), `_HOST` (International accounts: `hunyuan.intl.tencentcloudapi.com` if the default host fails auth).
  - Upstream Premium / Tripo: not available (forced off).

These put assets into the **Blender** scene. To get them into Unreal: `pull_from_blender`. For catalog assets straight into UE prefer `import_query` (Poly Haven/Sketchfab) — no Blender needed.

## execute_blender_code / run_script result contract
Same as `python.execute_script`: read `had_python_error` first. On error: `error_type`, `error_line` (1-indexed into `code`), `error_message`, `error_frame`, `traceback`. `output` = stdout+stderr. Return values: assign `outputs = {...}` / `outputs['k'] = v` (JSON-serialisable). Both are async jobs: call → `job_id` → poll `shovel_get_async_job` every 1-3 s → contract fields under `result`. Job `failed` = transport/busy/timeout, NOT a script error (that's `completed` + `had_python_error:true`). `execute_blender_code` runs on Blender's main thread (Blender GUI freezes, Unreal doesn't; `timeout_s` default 120, max 600); one request per session at a time → poll to completion before the next GUI call (e.g. `pull_from_blender`). Cold `auto_launch` of the GUI still blocks Unreal until Blender is up (≤120 s) → `launch` first. Long/heavy work → `run_script` (headless worker).

## Recipes

**AI mesh → clean game asset**
```
asset_query generate_3d … → glb path
blender_query cleanup_mesh {input:<glb>, join:true, origin:"bottom"}                 → job → output fbx
blender_query remesh {input:<clean fbx>, target_faces:8000, uv_unwrap:"smart"}       → low
blender_query bake_maps {input:<low>, high:<glb>, maps:["normal","ao","base_color"],
                         destination:"/Game/Props/Lantern", destination_name:"SM_Lantern"}
```
Check first with `analyze_mesh`; render with `render_preview` before importing if unsure.

**LODs / budget**: `decimate {input:"/Game/Props/SM_Rock", target_tris:2000, destination:"/Game/Props", destination_name:"SM_Rock_LOD1"}`.

**Lightmap UVs**: `uv_unwrap {input, method:"lightmap", uv_channel:1, destination}`.

**Rig a creature/prop**: `analyze_mesh` (want watertight, 1 part, facing -Y, on ground) → `cleanup_mesh {join:true}` → `auto_rig {rig_type:"basic_quadruped", destination:"/Game/Creatures"}` → SkeletalMesh + Skeleton. Humanoid needing UE mannequin retarget → prefer Meshy auto-rig (asset namespace); Rigify bone names ≠ UE mannequin.

**Kitbash .blend → assets**: `split_blend {input:"kit.blend", by:"object", destination:"/Game/Kit"}`.

**Edit a UE mesh by hand/script**: `send_to_blender {assets:["/Game/Props/SM_Crate"]}` → `execute_blender_code` (poll job until done) / user edits → `get_viewport_screenshot` → `pull_from_blender {object_names:["SM_Crate"], destination:"/Game/Props", destination_name:"SM_Crate", replace_existing:true}`.

**Procedural variants**: `geometry_nodes {library, node_group, list_inputs:true}` → loop `geometry_nodes {inputs:{Seed:n}, destination, destination_name:"SM_Fence_0n"}`.

## Asset-creation strategy in the GUI (from upstream)
- Start with `get_scene_info`; `get_viewport_screenshot` before and after changes.
- Check `get_*_status` before using a provider. Poly Haven = HDRIs/textures/CC0 models; Sketchfab = realistic, wide variety (license per model); Poly Pizza = stylised low-poly, 69% CC-BY → tell user the attribution (`polypizza_attribution` custom prop), `licence:"CC0"` to avoid; Hyper3D/Hunyuan = generate ONE object per job (not whole scenes, not ground, not parts).
- Generated/downloaded objects: check `world_bounding_box` via `get_object_info`, fix location/scale so nothing clips.
- Scripting fallback: `execute_blender_code`; look up names with `bpy_api_lookup` / `describe_node_type` instead of guessing.

## Gotchas
- Blender units = meters; UE = cm. FBX preset handles scale (1 m → 100 uu). With an armature the export bakes cm into the rig (rest pose, pose, location keys) and restores the scene after → root bone scale 1, bones in cm. `analyze_mesh` reports `dimensions_cm`.
- Blender front = -Y, up = Z. Rigify fit is bounds-based: model standing on ground, facing -Y.
- Remesh drops UVs (re-unwrapped by default) and multi-material assignment (first material kept on all faces).
- Quadriflow wants a single manifold shell → auto voxel pre-pass when not watertight / multiple parts.
- Worker has no viewport: `get_viewport_screenshot` is GUI-only; use `render_preview` headless.
- One worker = one job; parallel pipeline calls queue. GUI busy with an async download → other GUI calls error "busy", retry after the job.
- Session crash → error names the log file (`Saved/Shovel/Blender/logs/*.log`); next call respawns.
- `stop {which:"gui"}` discards unsaved Blender work. `save_blend` first.
- Security: bridge binds 127.0.0.1, per-user token (`~/.shovel/blender_token`, env `SHOVEL_BLENDER_TOKEN`); `execute_blender_code`/`run_script` = arbitrary code, same trust as `python.execute_script`.

## Source
- `Source/MonolithBlender/Private/` — `BlenderLocator` (detection), `BlenderPinTable.h` (pinned LTS + sha256), `BlenderDownloader` (consent toast, streamed download), `BlenderSession` (spawn/READY/idle reaper/external probe), `BlenderSocketClient` (NDJSON `shovel/1` + upstream framing), `Blender*Actions.cpp`.
- `Resources/Blender/shovel_bridge.py` (transport, execute_code), `parity.py` (upstream tool names), `ops/*.py` (pipeline), `third_party/blender_mcp/addon.py` (vendored upstream).
- Wire: `{"id","token","type","params"}\n` → `{"id","progress","message"}\n`* → `{"id","status":"success","result"}` | `{"id","status":"error","message"}`. Pipeline ops: `type:"op"`, `params:{name, params, job_dir}`.
