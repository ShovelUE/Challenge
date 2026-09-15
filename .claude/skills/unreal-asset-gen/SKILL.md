---
name: unreal-asset-gen
description: Use when generating 2D reference images, general 2D images / concept art / icons (multi-model fan-out across fal or direct OpenAI gpt-image-2), rigged+animated 3D characters, OR videos from text prompts via external AI providers (Meshy AI for image+3D pipeline, fal.ai for fan-out image & video, OpenAI for gpt-image-2 direct) and importing them into Unreal Engine via Shovel MCP. Triggers on text to image, generate image, concept art, mood board, AI icon, icon pack, fan out across models, generate texture, AI image, reference image, gpt-image-2, Nano Banana, Flux Schnell, Flux Dev; text to 3D, generate 3D, generate character, generate model, rigged character, animated character, auto-rig, Meshy, Tripo, AI mesh, AI 3D, generate mesh from prompt, image to 3D, character pipeline, T-pose character, humanoid generator, skeletal mesh from prompt; text to video, image to video, generate video, AI video, animatic, cutscene mockup, motion clip, fal.ai, Wan, Kling, Veo, video reference image.
---

# Unreal Asset Generation (image · 3D · video)

**8 Actions** in the `asset` namespace, dispatched via `asset_query({ action, params })`:

| Action | Backend | Returns immediately | Final asset |
|--------|---------|--------------------|-------------|
| `generate_image` | Meshy | `job_id` | ONE `UTexture2D` under `/Game/Generated/Images/` — tuned for the 3D-asset pipeline (clean props on neutral backgrounds) |
| `generate_images` | fal fan-out OR direct OpenAI gpt-image-2 | `job_id` | N `UTexture2D`s under `destination` — general-purpose 2D (concept art, mood boards, scene refs, icons). **Not** for 3D-pipeline inputs. |
| `edit_image` | fal `nano-banana/edit` OR OpenAI `/images/edits` | `job_id` | N `UTexture2D`s (`T_EditImg_<NN>`) — edit/inpaint an existing image + reference panel |
| `generate_vfx_texture` | fal/OpenAI (via `generate_images`) | `job_id` | `UTexture2D` + a particle `UMaterial` (RGB→Emissive, A→Opacity); optionally assigns it to a Niagara renderer (`niagara_system`+`emitter`+`renderer_index`) |
| `generate_animated_3d` | Meshy | `job_id` | `USkeletalMesh` + `USkeleton` + `UAnimSequence` under `/Game/Generated/Characters/` |
| `rig_mesh` | Meshy (humanoid) OR UE-native (rigid) | `job_id` (meshy) / sync (native) | `USkeletalMesh` + `USkeleton` from an existing StaticMesh |
| `generate_video_reference_images` | fal.ai (Flux Schnell) | `job_id` | 1–4 PNG files at `<Project>/Intermediate/MonolithAssetGen/fal/<jobid>/ref_*.png` + their fal CDN URLs |
| `generate_video` | fal.ai (multi-model) | `job_id` | N MP4 files at `<Project>/Intermediate/MonolithAssetGen/fal/<jobid>/video_<i>.mp4` (no UE asset auto-import — drag into Sequencer manually) |

**`generate_image` vs `generate_images` — pick by goal:**

- `generate_image` (Meshy) — output will be **rigged or converted to 3D**. Tuned for clean isolated subjects on neutral backgrounds (canonical `generate_animated_3d` input).
- `generate_images` (fal/OpenAI) — **general 2D**: concept art, mood boards, scene/UI/icon refs, marketing shots. Multi-model fan-out for stylistic variety; gpt-image-2-only is one backend.

All actions queue async; return `job_id` instantly. Image/3D land UE asset on game thread when vendor reports success; video returns host-side file paths. **Poll `shovel.get_async_job(job_id)` every 2–5 s** for image/3D, **every 5–10 s** for video (60–180 s per sub-item).

> Client-resolved tasks: if a call comes back with no `job_id`/`async_job_id`, your MCP client
> negotiated `io.modelcontextprotocol/tasks` and already polled the task to completion — use the
> result as-is, there is nothing to poll.

## Precondition — Project Settings

### For `generate_image` and `generate_animated_3d`

Project Settings → Plugins → Shovel → **Asset Generation**:

1. **Enable Asset Generation** → `true`
2. **Active Provider** → `Meshy AI` (Tripo slot reserved, no provider registered)
3. **Meshy API Key** → `msy_...` bearer token (Meshy free tier has NO API access — paid plan required)
4. **Session Credit Cap** → per-session credit ceiling (default 100; resets on restart). Also covers `generate_images` (fal/OpenAI same credit unit).
5. **Default Content Root** → `/Game/Generated`

### For `generate_images`

Asset Generation must be enabled. At least one key depending on `backend`:

- **fal.ai API Key** (Video Generation section) — for `backend:"fal"` or `"auto"`; fans out across `FalImageModelsMask`.
- **OpenAI API Key** (Asset Generation → OpenAI) — for `backend:"openai"` (gpt-image-2 via `https://api.openai.com/v1/images/generations`). Keys at `https://platform.openai.com/api-keys`.

Configure **fal.ai Image → Image Models (multi-select)** to override default fan-out (Nano Banana 2 + Flux Schnell + GPT-Image-2 + Flux Dev).

### For `generate_video` and `generate_video_reference_images`

Project Settings → Plugins → Shovel → **Video Generation** (separate enable flag + cap from Asset Generation):

1. **Enable Video Generation** → `true`
2. **Active Provider** → `fal.ai` (only one implemented)
3. **fal.ai API Key** — https://fal.ai/dashboard/keys ($20 free credit on new accounts, business email, no card)
4. **Video Model** — `Wan 2.5 preview` (default, $0.05–$0.15/s, cheapest) | `Kling 2.5 Turbo Pro` ($0.35 floor + $0.07/s above 5s) | `Veo 3 Fast` ($0.10/s, $0.15/s w/ audio — SOTA + audio)
5. **Session Credit Cap (USD cents)** — default 500 (=$5); resets on restart. Atomic batch check covers SUM of all N sub-job costs.

Disabled gen domain → clear error pointing at relevant Project Settings.

## Discovery

```
shovel_discover({ namespace: "asset" })
```

---

## Video workflow — image+text → video, TWO DISTINCT prompts

Video pipeline is **two-step with two distinct prompts**:

### Step 1 — reference image

Either:

- **User supplies images** — skip this step. Public HTTPS URLs or absolute local paths; plugin handles fal CDN upload for local files.
- **Generate candidates** — call `asset.generate_video_reference_images` with an **appearance prompt** for N (1–4) Flux Schnell candidates. Returns local PNG paths + public fal CDN URLs. **User picks** — agent must NOT auto-pick; surface candidates and wait. **Always state absolute folder path (e.g. `<Project>/Intermediate/MonolithAssetGen/fal/<jobid>/`).**

### Step 2 — video

`asset.generate_video` with selected image(s) + a **motion prompt** (different from Step 1). Batch: 1 prompt × N images = N videos in one job.

### Two prompts describe DIFFERENT things

| Prompt | Describes | Goes in |
|--------|-----------|---------|
| Image (Step 1) | APPEARANCE — subject, materials, lighting, composition, framing | `generate_video_reference_images.prompt` |
| Video (Step 2) | MOTION — camera moves, subject action, timing, pacing | `generate_video.prompt` |

### Anti-patterns

- **❌ Same prompt for both.** "Dolly-in shot of a red apple" → Flux renders motion blur into the still. Image = one static moment; video = what changes.
- **❌ Motion in image prompt.** "Walking knight" → blurry knight. Use "knight standing in T-pose" for image; "walks forward steady" for video.
- **❌ Appearance in video prompt.** Redundant — image already encodes it. Video prompt is small budget; use for motion.

### Worked example — "apple dolly-in"

**Image prompt** (Step 1, ~500 chars):
> Photoreal studio product photograph of a single ripe red apple resting on a clean unfinished white wooden tabletop. Stem pointing straight up, one small green leaf attached at the base. Camera is a front-facing three-quarter hero angle at roughly 50mm focal length equivalent, eye-level with the apple. Key light is a large soft diffused box from the upper left at 5600K daylight, subtle warm fill from the right. Background is a clean neutral light grey seamless paper, softly defocused. AAA game-ready PBR with crisp scanned material fidelity, fine waxy skin highlights, visible micro-pores.

**Video prompt** (Step 2, ~120 chars):
> Camera slowly dollies forward toward the apple, no other motion, subject completely still, gentle parallax on the background, 5 seconds.

---

## Video Model selection — multi-select, per-model constraints and cost

Selected via the **multi-select checkbox grid** `Video Models (multi-select)` in Project Settings → Plugins → Shovel → Video Generation → fal.ai. One `generate_video` call fans out across every checked model, producing **N images × M models = N×M videos** in a single job. Default selection mirrors fal.ai's homepage featured set (**Seedance 2.0 + Kling 3 Pro + PixVerse V6**) for quality-first side-by-side comparison; deselect for cost.

| Model | Wire slug | Duration | Resolution | Audio | Per-clip cost example |
|---|---|---|---|---|---|
| **Wan 2.5 preview** | `fal-ai/wan-25-preview/image-to-video` | `5` or `10` s | 480p / 720p / 1080p | No | 5 s × 720p = $0.50; 10 s × 1080p = $1.50 |
| **Kling 2.5 Turbo Pro** | `fal-ai/kling-video/v2.5-turbo/pro/image-to-video` | `5` or `10` s | (model-fixed) | No | Floor $0.35 for 5 s; 10 s = $0.70 |
| **Veo 3 Fast** | `fal-ai/veo3/fast/image-to-video` | `4`, `6`, or `8` s | 720p / 1080p | **Yes** (`enable_audio: true`) | 8 s no-audio = $0.80; 8 s with audio = $1.20 |
| **Seedance 2.0** *(default on)* | `bytedance/seedance-2.0/image-to-video` | `4`–`15` s (any whole second) | 480p / 720p / 1080p | Native (no toggle) | ~$0.10/s → $0.50 / 5 s, $1.50 / 15 s |
| **Kling 3 Pro** *(default on)* | `fal-ai/kling-video/v3/pro/image-to-video` | `5` or `10` s | model-default | Native (no toggle) | ~$0.45 / 5 s |
| **PixVerse V6** *(default on)* | `fal-ai/pixverse/v6/image-to-video` | `5` or `10` s | 720p / 1080p | No | ~$0.20 / 5 s |
| **Kling 3 4K** | `fal-ai/kling-video/v3/4k/image-to-video` | `5` or `10` s | 4K | Native | ~$0.95 / 5 s |
| **Happy Horse** | `fal-ai/alibaba/happy-horse/image-to-video` | `5` or `10` s | 720p / 1080p | Native (lip-sync) | ~$0.40 / 5 s |

Pricing verified for the original 3 against fal.ai 2026-05-18; the newer five are best-effort and may drift — **the action's response carries the actual `total_cost_cents`** computed per-item; don't trust hand-math.

> **Sum-aware cost gate:** with M models selected and N images, the session cap pre-flight sums `cost(model) × N` for every selected model **before any HTTP traffic**. Selecting all 8 with a low `VideoGenSessionCreditCap` will refuse the call up-front with a clear total in the error message.

### fal-specific quirks to know (handled by the provider; surfaced for context)

- fal's queue protocol returns ONLY 3 status values: `IN_QUEUE`, `IN_PROGRESS`, `COMPLETED`. There is **no `FAILED` status** — failures arrive as `COMPLETED` with an `error` field in the response payload. The provider checks for this and translates to per-item `success: false` automatically.
- `status_url` and `response_url` are distinct endpoints. The provider polls status, then fetches the response payload separately.
- Veo 3 Fast image inputs must be ≥720p in 16:9 or 9:16. Mismatched aspect inputs are **cropped server-side** — frame your reference images intentionally.
- Wan 2.5 image inputs must be 360–2000 px per dim, ≤10 MB.

---

## Prompt Guidance — read before calling

Prompt = biggest quality lever. **Target 750–800 chars; hard cap 800.** Short prompts (<500) produce generic output. Schema rejects >800.

Well-formed prompt covers **in order**:

1. **Subject** — exact character/object: species, age, build, role, clothing/material w/ named fabrics ("worn brown leather pauldrons over chainmail"), distinguishing marks (scars, weathering, jewellery, logos).
2. **Pose & action** — explicit. **For `generate_animated_3d` MUST include**: `humanoid, T-pose, both arms extended horizontally, both feet planted, facing camera`. Rigging fails on non-humanoid topology or occluded limbs.
3. **Scene context** — environment, lighting (key direction + colour temp — "rim light upper-left, 5600K daylight, soft fill"), time, mood.
4. **Camera** — angle (front orthographic for `generate_animated_3d` rigging, 3/4 hero, low-angle), focal length feel ("wide 24mm" vs "compressed 85mm telephoto"), distance. Camera spec materially changes proportions in image-conditioned 3D.
5. **Realism axis (MANDATORY — state explicitly)** — Meshy picks wildly without an anchor.
   - `photorealistic` — PBR, scanned-material fidelity. Name tier: `AAA game-ready PBR`, `film-VFX photoreal`, `scanned realism`.
   - `stylised / cartoon` — hand-painted, exaggerated, flat/toon-shaded. Name sub-style: `Pixar-soft 3D`, `cel-shaded anime`, `low-poly flat-shaded`, `Disney-Infinity chibi`, `Borderlands ink outlines`.
6. **Style anchors** — refs reinforcing realism choice: artists/franchises, lighting model, material library ("Quixel Megascans", "Studio Ghibli palette", "Arcane S2 painterly").
7. **Negatives** (via `negative_prompt`, NOT main prompt) — exclusions + reinforce realism by negating opposite axis:
   - Cartoon? Add `photorealistic, scanned textures, skin pores, harsh real-world shadows`.
   - Photoreal? Add `cel-shaded, toon outlines, flat colours, exaggerated proportions, low-poly`.
   - For `generate_animated_3d` always include: `extra limbs, missing limbs, blurry, watermark, text, multiple subjects, occluded limbs`.

**Authoring workflow:** caller may pass elaborate prompt verbatim OR short brief that agent expands to 750–800 chars. **Never call with user's raw 20-word brief** — expand first.

---

## `asset.generate_image` — parameters

| Param | Type | Required | Notes |
|-------|------|----------|-------|
| `prompt` | string | yes | 750–800 chars target, ≤ 800 hard cap. See Prompt Guidance. |
| `negative_prompt` | string | no | Exclusions + opposite realism axis reinforcement. |
| `destination` | string | no | `/Game/Generated/Images` default. Long-package path. |
| `resolution` | int | no | 512 \| 1024 (default) \| 2048. |
| `style_preset` | string | no | Optional vendor-specific style hint. |

**Returns** (after polling completion): `{ asset_path, width, height, size_bytes, vendor, prompt, credits_spent }`

## `asset.generate_images` — parameters

General-purpose 2D image batch. **Not** for 3D-pipeline inputs — use `asset.generate_image` for that.

| Param | Type | Required | Notes |
|-------|------|----------|-------|
| `prompt` | string | yes | ≤ 800 chars. Describes appearance/composition/style. Concept art / icon / scene-ref framing — not 3D-pipeline subjects. |
| `backend` | string | no | `auto` (default) \| `fal` \| `openai`. `auto` prefers fal if `FalApiKey` is set, else falls back to openai. Explicit values never silently fall back — they error if their key is missing. |
| `count` | int | no | 1–32. Default `0` → **selected-fal-model count** (backend-parity rule: `backend:"openai"` with default `count` produces the same image count fal would have, all from gpt-image-2). |
| `aspect_ratio` | string | no | `1:1` (default) \| `16:9` \| `9:16` \| `4:3` \| `3:4`. |
| `transparent` | bool | no | Best-effort transparent background. OpenAI: `background:"transparent"`. fal: `transparent_background:true` (forwarded to models that accept it — Nano Banana / Flux Pro; silently ignored elsewhere). |
| `negative_prompt` | string | no | Honored by fal Flux models. Ignored by gpt-image-2 and Nano Banana (no negative-prompt param). |
| `seed` | int | no | fal backend: per-item seed = `seed + index`. OpenAI backend: ignored (gpt-image-2 has no `seed` param). |
| `destination` | string | no | `/Game/Generated/Images` default. Long-package **folder**; per-item assets auto-named `T_GenImg_<NN>_<model>` (dots/hyphens in model id sanitised to `_`). |

**Returns** (after polling completion): `{ backend, prompt, count, imported, credits_spent, items: [...] }` where each `items[i]` is `{ index, model, success, local_image_path, fal_url (fal backend only), credits_spent, seed?, asset_path (if imported), width, height, size_bytes, error? }`.

### Backend selection — what gets called

| `backend` | Wire calls | Cost (per image, approx) |
|---|---|---|
| `fal` | One queue submit per selected model at `https://queue.fal.run/<slug>` per image. Round-robins images across selected models. | Per fal pricing: Flux Schnell ~$0.003, Flux Dev ~$0.012, Flux 2 Pro $0.03, Flux Pro v1.1 $0.04, gpt-image-2 ~$0.05 (medium), Nano Banana 2 $0.08, Nano Banana Pro $0.15. |
| `openai` | One `POST https://api.openai.com/v1/images/generations` per chunk of 10 images (OpenAI's `n` cap), `model:"gpt-image-2"`, returns `data[i].b64_json`. | gpt-image-2 medium 1024² ~$0.05/image (low ~$0.006, high ~$0.21). |
| `auto` | `fal` if `FalApiKey` is set, else `openai` if `OpenAiApiKey` is set, else error. | — |

### fal Image Models — multi-select bitmask

Selected via the **multi-select checkbox grid** `Image Models (multi-select)` in Project Settings → Plugins → Shovel → Asset Generation → fal.ai Image. Default = the four homepage-featured models (vendor diversity across Google / BFL fast / OpenAI / BFL dev).

| Model | Wire slug | Notes |
|---|---|---|
| **Nano Banana 2** *(default)* | `fal-ai/nano-banana-2` | Google SOTA fast; ~$0.08/image at 1K. |
| **Flux Schnell** *(default)* | `fal-ai/flux/schnell` | BFL 12B, 1–4 steps. Cheapest in the set. |
| **GPT-Image-2** *(default)* | `openai/gpt-image-2` | OpenAI, fine typography. **Note the `openai/` prefix — no `fal-ai/`.** |
| **Flux Dev** *(default)* | `fal-ai/flux/dev` | BFL 12B, commercial-friendly. |
| **Nano Banana Pro** | `fal-ai/nano-banana-pro` | Google quality tier; ~$0.15/image. |
| **Flux 2 Pro** | `fal-ai/flux-2-pro` | Premium, style transfer; $0.03 floor. |
| **Flux Pro v1.1** | `fal-ai/flux-pro/v1.1` | Professional; $0.04/MP. |

Slugs verified 2026-05 against the fal model browser; pricing best-effort and may drift — `items[i].credits_spent` is the authoritative actual.

### Anti-patterns

- **❌ Don't call `generate_images` to feed `generate_animated_3d`.** Use `generate_image` (Meshy) — its output is tuned for the rig pipeline (clean subject, neutral background, no scene composition).
- **❌ Don't expect transparent backgrounds from gpt-image-2.** Per OpenAI docs `background:"transparent"` is accepted for GPT image models, but third-party reports flag silent rejection by gpt-image-2 specifically. The action forwards the flag and surfaces the per-item error if OpenAI rejects it — use a fal model (e.g. Nano Banana, Flux Pro) for guaranteed transparency, or post-process with a background-removal step.
- **❌ Don't put a `seed` on the OpenAI backend expecting reproducibility.** gpt-image-2 has no seed parameter; the value is silently ignored.

## `asset.generate_animated_3d` — parameters

**Generate cheap preview images first** — call `asset.generate_image` (Meshy backend) for 1–4 candidates and wait for the user to pick one to validate the look before firing the expensive `generate_animated_3d` rig pipeline; never auto-pick.

| Param | Type | Required | Notes |
|-------|------|----------|-------|
| `prompt` | string | yes | Must include humanoid + T-pose lines. See Prompt Guidance. |
| `negative_prompt` | string | no | Required reinforcement for opposite realism axis. |
| `destination` | string | no | `/Game/Generated/Characters` default. **One character per SUBFOLDER** — the FBX's embedded `Material_1`/`texture_0` aren't namespaced and import with `bReplaceExisting`, so multiple characters in the SAME folder clobber each other's texture/material → all render washed-**grey**. Pass a distinct subfolder per character. |
| `size_class` | string | no | `hand_prop` \| `character` (default) \| `vehicle` \| `building`. Also drives the rigging `height_meters` default (0.2 / 1.7 / 4 / 20m) when `target_height_cm` is unset. |
| `target_height_cm` | number | no | Override size-class default (e.g. 175 for adult human). Wins over the `size_class`-derived default. |
| `animation_preset` | string | no | Curated label → action_id. Accepted: `idle` (default), `walk`, `jog`, `run`, `crouch`, `turn_left`, `wave`, `sit_stand`, `talk`, `combat_idle`, `punch`, `kick`, `sword`, `hit`, `death`, `jump`, `stand_up`. Unknown values fall back to `idle`. |
| `action_id` | integer | no | Raw Meshy Animation Library id (0–585+). Wins over `animation_preset` when set; unlocks the full 500+ library. See [docs.meshy.ai/en/api/animation-library](https://docs.meshy.ai/en/api/animation-library). |
| `pose_mode` | string | no | Pose for image-to-3d — strongly affects rigging quality. `t-pose` (default), `a-pose`, or `""` to let Meshy choose. Per Meshy docs T-pose doesn't always succeed; retry with `a-pose` if a rig comes out bad. |
| `auto_rig` | boolean | no | `true` default. Set `false` for a refined static mesh only. **Quadrupeds / non-bipeds**: Meshy's animation library is biped-only — auto-rig will technically succeed but motion will look broken. For non-bipeds set `auto_rig: false` and animate in UE. |

> **❌ Don't import N characters into one folder.** Every Meshy FBX names its material `Material_1` + texture `texture_0`; same-folder imports clobber (each `texture_0` overwrites the last) → all characters share ONE material and render uniform grey. Give each character its **own `destination` subfolder**.

### Rigging quality — "barely moving skeleton" diagnosis

If `UAnimSequence` looks barely moving, check what you requested:

- **`animation_preset: "idle"` (default) is subtle by design** — low-amplitude breathing loop. Retry `animation_preset: "walk"` to verify rig.
- **Unknown preset strings silently fall back to Idle.** "running"/"sneak" not in the curated list → Idle. Use accepted labels or pass `action_id` directly.
- **Non-character objects** (hand-props, vehicles, buildings) rig better when `size_class` matches real-world (drives `height_meters` to Meshy; default 1.7m mis-places joints for non-human sizes). Set `target_height_cm` for tighter control.
- **Quadruped / non-humanoid**: no API fix — Meshy is biped-only. `auto_rig: false` and animate in UE.
- **Still bad?** Try `pose_mode: "a-pose"` — T-pose doesn't always succeed per Meshy docs.

**Pipeline stages** (via `shovel.get_async_job` progress):

1. text → image (0–15%)
2. download intermediate image
3. image → 3D (16–70%) — single Meshy task; v2 preview/refine split collapsed in 2026. Sends `topology: "quad"` + `pose_mode` for rig-friendly output.
4. rigging (72–88%) — skipped if `auto_rig: false` (ends at stage 3 w/ static mesh). Always sends `height_meters` (from `target_height_cm` or `size_class` default).
5. animation preset (89–96%) — curated label → Meshy Animation Library action_id, or raw `action_id`.

Download + UE import runs to 100%.

**Returns** (after polling completion): `{ skeletal_mesh_path, skeleton_path, animation_paths[], preview_image_path, local_fbx_path, vendor, prompt, size_class, animation_preset, credits_spent }`

---

## `asset.generate_video_reference_images` — parameters

| Param | Type | Required | Notes |
|-------|------|----------|-------|
| `prompt` | string | yes | Appearance prompt (≤800 chars). Subject/materials/lighting/composition. DO NOT describe motion — that's the video prompt's job. |
| `count` | int | no | 1–4 (default 4). Cost is ~1 cent total regardless of count. |
| `aspect_ratio` | string | no | 16:9 (default) \| 9:16 \| 1:1 \| 4:3 \| 3:4. Match the planned video aspect. |
| `seed` | int | no | 0 = random (default). |

**Returns** (after polling completion): `{ vendor: "fal_ai", model: "flux/schnell", prompt, count, local_image_paths: [], fal_urls: [], cost_cents }`. Pass any of the `fal_urls` straight into `generate_video`'s `image_urls` without re-uploading.

## `asset.generate_video` — parameters (MULTI-MODEL BATCH: 1 prompt × N images × M models = N×M videos)

| Param | Type | Required | Notes |
|-------|------|----------|-------|
| `prompt` | string | yes | Motion prompt (≤800 chars). Camera moves + subject action + timing. DIFFERENT from the image prompt. |
| `image_urls` | array | one of these | 1–8 public HTTPS URLs. |
| `image_url` | string | one of these | Convenience: single URL auto-promoted to 1-element array. |
| `local_image_paths` | array | one of these | 1–8 absolute local file paths. Plugin uploads each to fal CDN. |
| `local_image_path` | string | one of these | Convenience: single local path. |
| `negative_prompt` | string | no | Exclusions. |
| `duration_seconds` | int | no | 8 default. Wan / Kling / PixVerse / Happy Horse clamp to 5 or 10. Veo: 4/6/8. Seedance 2.0: any whole second 4–15. |
| `aspect_ratio` | string | no | 16:9 (default) \| 9:16 \| 1:1. |
| `resolution` | string | no | 720p (default). Wan / Seedance 2.0: 480p/720p/1080p. Veo / PixVerse / Happy Horse: 720p/1080p. Kling V3 4K: 4k. Kling 2.5: ignored. |
| `seed` | int | no | 0 = random. Same seed reused across ALL batch inputs AND all selected models — gives a stable cross-model comparison row. |
| `enable_audio` | bool | no | Veo 3 Fast only. Seedance 2.0 / Kling 3 / Happy Horse produce audio natively but have no toggle. |

There is no `models` param in v1 — selection is settings-driven via the multi-select checkbox grid. Combined N (image_urls.length + local_image_paths.length + singular aliases) must be 1–8.

**Returns** (after polling completion):

```json
{
  "vendor": "fal_ai",
  "prompt": "...",
  "duration_seconds": 5,
  "resolution": "720p",
  "input_image_count": 2,
  "model_count": 3,
  "batch_size": 6,
  "success_count": 6,
  "failure_count": 0,
  "total_cost_cents": 285,
  "per_model": [
    {
      "model": "seedance-2",
      "success": true,
      "success_count": 2, "failure_count": 0, "total_cost_cents": 100,
      "items": [
        { "model": "seedance-2", "image_index": 0, "success": true, "local_video_path": "<abs>", "file_size_bytes": 4823109, "cost_cents": 50, "source_image_url": "..." },
        { "model": "seedance-2", "image_index": 1, "success": true, "local_video_path": "<abs>", "file_size_bytes": 5102934, "cost_cents": 50, "source_image_url": "..." }
      ]
    },
    { "model": "kling-3-pro", "success": true, "success_count": 2, "failure_count": 0, "total_cost_cents": 145, "items": [ /* ... */ ] },
    { "model": "pixverse-v6", "success": true, "success_count": 2, "failure_count": 0, "total_cost_cents":  40, "items": [ /* ... */ ] }
  ],
  "results": [ /* flattened per-(model,image) items for callers that want a single list */ ]
}
```

Per-item failures appear as `{ "success": false, "error": "...", "cost_cents": 0 }` — they don't abort the rest of the batch. A whole-model failure (e.g. fal payload reject affecting all images) marks every item in that `per_model[k].items[]` as failed but other models continue. The outer job is marked failed only when EVERY (model, image) pair failed.

---

## `asset.edit_image` — parameters

Edit/inpaint an existing image. Each image arg is a **public URL OR absolute local path**.

| Param | Req | Notes |
|---|---|---|
| `prompt` | ✓ | edit instruction ("make it night", "add a red scarf") ≤800 chars |
| `source_image` | ✓ | base image to edit. Iterative: pass a prior result's `local_image_path` back in |
| `reference_images` | | array, 0–6 style/subject refs (the reference panel) |
| `mask` | | PNG mask; edits land where transparent → forces `openai` |
| `backend` | | `auto` (openai if mask, else fal, else openai) \| `fal` (nano-banana, no mask) \| `openai` (`/images/edits`, mask ok) |
| `count` | | 1–8 variations (def 1) |
| `aspect_ratio` | | `auto` (preserve source, def) \| 1:1 \| 16:9 \| 9:16 \| 4:3 \| 3:4 |
| `destination` | | def `/Game/Generated/Images`; named `T_EditImg_<NN>` |

fal needs URLs (locals auto-uploaded to fal CDN, needs FalApiKey). OpenAI reads locals/URLs direct (no fal key needed). Same credit cap pool. Poll `get_async_job`.

## `asset.rig_mesh` — parameters

Rig an existing StaticMesh → SkeletalMesh.

| Param | Req | Notes |
|---|---|---|
| `asset_path` | ✓ | StaticMesh (or SkeletalMesh) to rig |
| `method` | | `auto` (meshy if Meshy active+configured, else native) \| `meshy` \| `native` |
| `height_meters` | | [meshy] rig scale, def 1.7 |
| `animate` | | [meshy] run an animation pass, return animated FBX (def false) |
| `animation_preset` / `action_id` | | [meshy] preset label / raw Meshy action id (when animate) |
| `root_bone_name` | | [native] advisory; engine makes one root bone |
| `destination` | | def `/Game/Generated/Characters`; creates `SK_<name>` + `SK_<name>_Skeleton` |

- **meshy**: exports→GLB→uploads (fal CDN)→Meshy `/rigging`→imports SkeletalMesh. REQUIRES textured **humanoid** `.glb`, ≤300k faces, facing +Z. Async `job_id`.
- **native** (= `animation.rig_static_mesh`): UE single-root-bone **rigid** rig (props/doors/wheels/weapons). Any mesh, offline, **synchronous**. Not deformable skinning.
- `mesh.export_mesh` now also writes `.glb`/`.gltf` (`.glb` = self-contained binary).

---

## Cost & failure semantics

### Image + 3D (Meshy)

- **Every successful call spends real credits**. `AssetGenSessionCreditCap` enforced **before** any HTTP — over-cap fails fast with running total.
- **Failures surface vendor error verbatim** in job's `error`. No silent retries. Stage failure aborts pipeline — partial credits spent reported but not refunded.
- **`generate_animated_3d` editor-only** — `WITH_EDITOR` gates FBX import. Cooked builds fail import w/ clear message.

### Video (fal.ai)

- **Cost in USD cents** (1 cent = 1 unit) — separate from Meshy. `VideoGenSessionCreditCap` default 500 (=$5), resets on restart.
- **Atomic sum-aware pre-flight** — N images × M models: SUM of `cost(model) × N` checked vs cap before HTTP. Over-cap rejects whole batch w/ explicit total.
- **Per-item AND per-model failures don't abort the batch** — bad URL, fal payload reject, download timeout, NSFW filter, slug rename — other pairs continue. Result has `success_count` + `failure_count` + `per_model[]` breakdown. Credit charged only for successful items.
- **fal error-as-COMPLETED quirk** — fal queue has no `FAILED`; errors arrive as `error`/`error_type` in `COMPLETED` payload. Provider detects + reports per-item failure.

## Post-import: skeleton, grounding & walking

Meshy auto-rig = its **own 24-bone humanoid skeleton** — won't match Manny/Quinn/Mixamo. And each character gets a **different `Hips` bind rotation**, so sharing one walk clip via `add_compatible_skeleton` (matches by bone NAME, not bind pose) **tips the mesh ~68°** (lies down) — diagnose with `animation.get_bone_ref_pose`. Fix = per-character **IK retarget + bake** (no typed action — `python_query` via `unreal.IKRetargeterController`).

Read on demand when taking a generated character to grounded + upright + walking:

| File | Content |
|------|---------|
| `character-pipeline.md` | Meshy 24-bone map; grounding off toe bones; IKRig + IKRetargeter Python recipe (3 API traps) + bake; editor-tick walk driving; `Rotator` keyword trap; bone-data verification |

## Related

- `shovel.get_async_job({ job_id })` — poll any async job
- `ui.import_texture_from_bytes` — the underlying texture-import primitive that `generate_image` ultimately calls
- `mesh.scale_actor` / mesh batch tools — for post-import scale fixes if `size_class` heuristics don't match your scene unit conventions
