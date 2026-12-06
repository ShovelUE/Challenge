---
name: unreal-asset-import
description: Use when importing ready-made third-party assets into Unreal via Shovel MCP — Fab / Megascans (owned library), Sketchfab models, Poly Haven CC0 models/textures/HDRIs, ambientCG CC0 PBR materials/HDRIs, Quaternius CC0 low-poly packs, VRoid Hub VRM avatars, or any direct URL / local ZIP / local folder. Covers Fab Epic login, search vs owned library, engine-version build fallback, license tagging, destination paths, dry runs. Triggers on fab, fab.com, megascans, quixel, marketplace, my library, sketchfab, polyhaven, poly haven, ambientcg, quaternius, kenney, vroid, vrm, hdri download, free asset, cc0, import from url, import zip, import folder, asset pack, download model.
---

# Unreal Asset Import

**19 actions** via `import_query({ action, params })`. All gated on Project Settings → Plugins → Shovel → Asset Import (`bAssetImportEnabled`) + per-provider enable toggles (Poly Haven / ambientCG / Quaternius / VRoid Hub / Fab).

Nearly everything is **async**: returns `{job_id, status:"queued", poll_hint}` → poll `shovel.get_async_job({ job_id })` every 2–5 s until `completed` / `failed`. Exceptions (sync): `fab_auth_status`, `fab_logout`, `fab_login` without code.

Source: `Source/MonolithCore/Private/AssetImport/MonolithAssetImportActions.cpp`, providers in `.../AssetImport/Providers/`, Epic OAuth in `.../AssetImport/Fab/FabAuth.cpp`.

## Actions

| Action | Params (default) | Notes |
|---|---|---|
| `search_sketchfab` | `query?`, `rigged?`(false), `animated?`(false), `limit?`(24, 1–100) | hits: uid, name, author, license, thumbnail_url, viewer_url, vertex_count, rigged, animated. No license filter. |
| `from_sketchfab` | **`model_uid`** (32-hex), `destination?`(/Game/Imported/Sketchfab), `format?`(auto\|glb\|gltf\|usdz\|source) | auto prefers glTF > USDZ > source archive |
| `search_polyhaven` | `query?`, `asset_type?`(models\|textures\|hdris, def models), `category?`, `limit?`(24) | uid = slug, e.g. `ArmChair_01` |
| `from_polyhaven` | **`model_uid`** (slug), `destination?`(/Game/Imported/PolyHaven), `allow_any_license?`(false) | model→StaticMesh, texture→MIC, HDRI→TextureCube. Alpha map merged → result `alpha_merged` / `masked` |
| `search_ambientcg` | `query?`, `asset_type?`(materials\|hdris, def materials), `limit?`(24) | uid = assetId, e.g. `Wood026` |
| `from_ambientcg` | **`model_uid`**, `destination?`(/Game/Imported/AmbientCG), `allow_any_license?` | material→MIC (BaseColor/Normal/Roughness/Metalness/AO/Displacement), HDRI→TextureCube |
| `search_quaternius` | `query?` (name/uid/tags), `limit?`(24) | bundled offline catalog; viewer_url = pack page |
| `from_quaternius` | **`pack_uid`** | ALWAYS fails by design — error carries manual-download instructions |
| `pack_zip` | **`zip_url`**, `destination?`(/Game/Imported/Packs), `license?`(CC0), `source_tag?`(pack_zip) | download + extract + bulk import |
| `from_folder` | **`folder_path`** (absolute dir or single file), `destination?`(/Game/Imported/Local), `license?`(CC0), `source_tag?`(local_folder), `dry_run?`(false) | dir walked recursively |
| `from_zip` | **`zip_path`** (absolute, .zip), `destination?`(/Game/Imported/LocalZips), `license?`(CC0), `source_tag?`(local_zip), `dry_run?`(false) | local zip |
| `from_url` | **`url`**, `destination?`(/Game/Imported), `replace_existing?`(false, audio only) | routes Sketchfab/PolyHaven/ambientCG/Quaternius/VRoid URLs to provider (appends vendor subfolder); else URL must end .glb/.gltf/.fbx/.usdz/.usd/.obj or .wav/.mp3/.ogg/.flac (→ USoundWave). Result `route` |
| `fab_login` | `authorization_code?` | no code → sync `{logged_in, login_url, instructions}`; with code → async job `{logged_in, account_id, display_name}` |
| `fab_auth_status` | — | sync `{logged_in, account_file, account_id?, display_name?, access_token_expires_utc?}`, no network |
| `fab_logout` | — | deletes `Saved/Monolith/Fab/account.json` → `{logged_out:true}` |
| `search_fab` | `query?` (name/category, case-insens.), `limit?`(24) | **OWNED library only**. hits: uid, name, author, thumbnail_url, viewer_url, asset_type, price?, listing_id, legacy_item_id, distribution_method, artifact_id |
| `from_fab` | **`model_uid`**, `destination?`(/Game), `resolve_only?`(false), `platform?`(Windows\|Mac) | resolve_only → `{download_size, build_size, num_files}` no download |
| `search_vroid` | **`query`**, `limit?`(24), `downloadable_only?`(true) | public VRoid Hub, no sign-in |
| `list_vroid_models` | `scope?`(mine\|hearts), `limit?`(24), `downloadable_only?`(false) | needs VRoid sign-in |

Import result (completed job): `{source, original_id, original_url, license, author, chosen_format, local_file, imported_paths[], warnings[]?, warning?, <provider flags>}`. Every asset gets UMetaData provenance: `MonolithImport.Source` / `.OriginalId` / `.OriginalUrl` / `.License` / `.Author`.

## Which provider

- **Poly Haven** — CC0 models + PBR texture sets + HDRIs. First stop for props, ground textures, sky HDRIs. No key.
- **ambientCG** — CC0 PBR materials (~2000) + HDRIs. Best for tiling surface materials. No key.
- **Quaternius** — CC0 stylized low-poly packs (characters, nature, medieval kits). Manual download → `pack_zip`/`from_zip`.
- **Sketchfab** — huge catalog, mixed licenses (CC-BY needs attribution, paid Store models must be bought first). Needs **Sketchfab API Token** in settings (`SketchfabApiToken`, from sketchfab.com/settings/api).
- **Fab** — Megascans + Marketplace packs you own; ships native .uasset (no conversion). Needs Epic login.
- **VRoid Hub** — anime VRM avatars; needs VRM4U plugin + VRoid sign-in (Tools → Shovel → VRoid Hub → Sign in).
- Kenney / GitHub releases / any direct ZIP → `pack_zip`; already on disk → `from_zip` / `from_folder`.

Resolution ("quality") for Poly Haven / ambientCG is **Project Settings only** (`PolyHavenModelResolution`/`TextureResolution`/`HDRIResolution`, `AmbientCGTextureResolution`/`HDRIResolution`, default 2k) — no per-call param.

## Fab flow

1. `fab_auth_status` → `logged_in`?
2. If not: `fab_login({})` → give user `login_url`. User signs in in browser, lands on JSON page, copies `authorizationCode`.
3. `fab_login({ authorization_code })` → poll job. Code single-use, expires fast. Tokens persist + auto-refresh (`bFabKeepAlive`).
4. `search_fab({ query })` — searches **your owned library only** (storefront is Cloudflare-gated, no open-marketplace search). Free items (incl. Megascans) must be claimed on fab.com first: listing → **Add to My Library**. Just-claimed items may take a while to appear.
5. Optional `from_fab({ model_uid, resolve_only:true })` → check download size.
6. `from_fab({ model_uid })` → poll (large packs: minutes). `model_uid` accepts search uid (assetId), legacy catalog_item_id, or the UUID from a `fab.com/listings/<uuid>` URL of an owned listing.

Engine-version pick (`PickFabArtifact`, FabAssetImportProvider.cpp): exact `UE_<maj>.<min>` build of running engine, else **newest older** engine build, else last listed. Older builds usually load fine (assets upgrade on load); never picks a newer build when an older exists.

Content copied as .uasset/.umap into `/Game/<Pack>/` = pack's authored layout (same as launcher "Add to Project"), then rescanned. No quality/tier param: you get whatever the chosen artifact ships.

## Licenses

- `allow_any_license` exists only on `from_polyhaven` / `from_ambientcg`; effectively no-op (both all-CC0; hidden whitelist = CC0, CC-BY).
- Sketchfab: no filter; check `license` per hit yourself. Paid models → /download refuses until purchased with the token's account.
- `pack_zip` / `from_zip` / `from_folder`: `license` just tags metadata (default CC0) — set real license for non-CC0 sources.
- `from_url` generic route: no license metadata (unknown source).

## dry_run (from_folder / from_zip)

`dry_run:true` → `{dry_run:true, count, skipped_files, cap, cap_exceeded, planned_files[{path, role}]}`, no editor changes, cap not applied. Do this before large imports. Recognised: .fbx/.glb/.gltf/.obj + .png/.jpg/.jpeg/.bmp/.tga/.dds/.exr/.hdr/.psd/.tif/.tiff; others skipped (dir) or rejected (single file).

## Destinations

- Default root `AssetImportContentRoot` = `/Game/Imported` + vendor subfolder (Sketchfab, PolyHaven, AmbientCG, Packs, Local, LocalZips). `destination` overrides; must be valid long package path (`/Game/...`, no `//`) — validated up-front.
- `from_url`: provider routes append vendor subfolder unless destination already ends with it.
- `from_fab`: keep default `/Game`. Any other destination re-roots under `<destination>/<AssetName>/` and **breaks** the pack's hard refs (result `warning`).

## Gotchas

- Forgot to poll: actions return immediately; assets aren't there until the job completes.
- `search_fab` empty / item missing → not claimed on fab.com, or claim not propagated yet. Can't search the open store.
- UEFN-only Fab listings (Fortnite/UEFN distribution, no UE project build) can't be imported. `distribution_method` ENGINE (engine installs) refused too.
- `from_fab` never overwrites existing files — re-import of same pack keeps old copies (result `existing_skipped`). Delete first to refresh.
- `platform` matters only for code plugins / projects; content packs → keep Windows.
- Bulk import cap: Settings → Asset Import → Quaternius → **Max Files Per Pack** (default 200, max 500), shared by `pack_zip`/`from_zip`/`from_folder`. Over cap → job fails `error_code:"asset_import_cap_exceeded"` (no truncation). Raise cap or split.
- Quaternius pack pages link itch.io / Google Drive — need a **direct** ZIP URL for `pack_zip`, else download manually + `from_zip`.
- Sketchfab without token → clean "not configured" error. `model_uid` is the 32-hex tail of the model URL.
- VRoid: `search_vroid` needs no login but importing (`from_url(url=viewer_url)`) does, and only author-enabled downloads work. MCP can't drive VRoid OAuth — user must sign in via editor menu.
- `from_folder`/`from_zip` paths are on the **editor host**, absolute.
- Poly Haven `Mask` maps = region masks, not alpha — ignored.
- Fab endpoints are undocumented Epic APIs (EXPERIMENTAL) — may break without notice.
