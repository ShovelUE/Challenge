---
name: unreal-asset-gen
description: Use when generating 2D reference images, general 2D images / concept art / icons (multi-model fan-out across fal or direct OpenAI gpt-image-2), rigged+animated 3D characters, OR videos from text prompts via external AI providers (Meshy AI for image+3D pipeline, fal.ai for fan-out image & video, OpenAI for gpt-image-2 direct) and importing them into Unreal Engine via Shovel MCP. Also static 3D (text/image/multi-view → StaticMesh via Meshy or fal Hunyuan3D / Trellis 2 / Rodin / Tripo), Meshy remesh / UV unwrap / retexture, text-to-motion, animation library, background removal, video soundtrack (MMAudio). Triggers on text to image, generate image, concept art, mood board, AI icon, icon pack, fan out across models, generate texture, AI image, reference image, gpt-image-2, Nano Banana, Flux Schnell, Flux Dev, gpt-image-2.5, Seedream, FLUX.2, Qwen Image, remove background, cutout, transparent PNG; text to 3D, image to 3D, multi-view to 3D, static mesh from image, prop generator, remesh, retopology, UV unwrap, retexture, reskin, text to motion, mocap from text, Meshy animation library, Hunyuan3D, Trellis, Rodin, Tripo, generate 3D, generate character, generate model, rigged character, animated character, auto-rig, Meshy, Tripo, AI mesh, AI 3D, generate mesh from prompt, image to 3D, character pipeline, T-pose character, humanoid generator, skeletal mesh from prompt; text to video, image to video, generate video, AI video, animatic, cutscene mockup, motion clip, fal.ai, Wan, Kling, Veo, Seedance, MiniMax, Happy Horse, video reference image, seamless loop video, video soundtrack, video to audio.
---

# Unreal Asset Generation (image · 3D · video)

**16 Actions** in the `asset` namespace, dispatched via `asset_query({ action, params })`:

| Action | Backend | Returns immediately | Final asset |
|--------|---------|--------------------|-------------|
| `generate_image` | Meshy | `job_id` | ONE `UTexture2D` under `/Game/Generated/Images/` — tuned for the 3D-asset pipeline (clean props on neutral backgrounds) |
| `generate_images` | fal fan-out OR direct OpenAI gpt-image-2.5 / 2 | `job_id` | N `UTexture2D`s under `destination` — general-purpose 2D (concept art, mood boards, scene refs, icons). **Not** for 3D-pipeline inputs. |
| `edit_image` | fal `nano-banana(-pro)/edit` OR OpenAI `/images/edits` | `job_id` | N `UTexture2D`s (`T_EditImg_<NN>`) — edit/inpaint an existing image + reference panel |
| `remove_background` | fal BiRefNet v2 / Bria RMBG 2.0 | `job_id` | RGBA `UTexture2D` (`<name>_NoBG`) |
| `generate_vfx_texture` | fal/OpenAI (via `generate_images`) | `job_id` | `UTexture2D` + a particle `UMaterial` (RGB→Emissive, A→Opacity); optionally assigns it to a Niagara renderer (`niagara_system`+`emitter`+`renderer_index`) |
| `generate_3d` | Meshy OR fal (Hunyuan3D 3.1 / Trellis 2 / Rodin v2.5 / Tripo H3.1) | `job_id` | textured `UStaticMesh` (+ PBR materials/textures) under `/Game/Generated/Meshes/` |
| `remesh_mesh` / `uv_unwrap_mesh` / `retexture_mesh` | Meshy | `job_id` | new `UStaticMesh` (new topology / UVs / textures) |
| `generate_animated_3d` | Meshy | `job_id` | `USkeletalMesh` + `USkeleton` + `UAnimSequence`s under `/Game/Generated/Characters/` |
| `generate_motion` | Meshy (text-to-motion / library) | `job_id` | `UAnimSequence`s on an existing skeleton, or a new animated SkeletalMesh |
| `list_meshy_animations` | Meshy (free) | `job_id` | JSON list of library clips (`action_id`, name, category, preview_url) |
| `rig_mesh` | Meshy (humanoid) OR UE-native (rigid) | `job_id` (meshy) / sync (native) | `USkeletalMesh` + `USkeleton` from an existing StaticMesh |
| `generate_video_reference_images` | fal.ai (Flux Schnell) | `job_id` | 1–4 PNG files at `<Project>/Intermediate/MonolithAssetGen/fal/<jobid>/ref_*.png` + their fal CDN URLs |
| `generate_video` | fal.ai (multi-model) | `job_id` | N MP4 files at `<Project>/Intermediate/MonolithAssetGen/fal/<jobid>/video_<model>_img<i>.mp4` (no UE asset auto-import — drag into Sequencer manually) |
| `generate_video_audio` | fal MMAudio v2 | `job_id` | `<video>_audio.mp4` next to the input (soundtrack muxed in) |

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
6. **Meshy → Image Model** (text-to-image: nano-banana 3 / nano-banana-2-lite 3 / nano-banana-2-1 4 / nano-banana-2 6 / nano-banana-pro 9 / gpt-image-2 / gpt-image-2-5-* / gpt-image-2-6-flare / -sunburst 9 credits; with `pose_mode` nano-banana runs as nano-banana-pro = 9 credits + Pro plan), **3D Model** (meshy-6-lite default 15 credits textured, meshy-6 / meshy-7.1 30, meshy-t2 / meshy-t2.5 15 = game topology 100–15k / 100–30k polys), **Target Polycount** (30000), **Topology** (quad).

Same settings drive `generate_3d` / `remesh_mesh` / `uv_unwrap_mesh` / `retexture_mesh` / `generate_motion` / `list_meshy_animations`. `generate_3d vendor:"fal"`, `remove_background`, `generate_video_audio` need the **fal.ai API Key** (Video Generation section) + Enable Asset Generation.

### For `generate_images`

Asset Generation must be enabled. At least one key depending on `backend`:

- **fal.ai API Key** (Video Generation section) — for `backend:"fal"` or `"auto"`; fans out across `FalImageModelsMask`.
- **OpenAI API Key** (Asset Generation → OpenAI) — for `backend:"openai"` (`https://api.openai.com/v1/images/generations`). Keys: developers.openai.com → API keys. **OpenAI Image Model**: `gpt-image-2.6-flare` (default, fast) | `gpt-image-2.6-sunburst` (quality/precision edits) | `gpt-image-2.5-flare` / `-sunburst` | `gpt-image-2` (**deprecated, shuts down 2027-02-10** — log warning). `xhigh`/`max` quality not on gpt-image-2. Calls can take up to ~2 min (timeout 300 s).

Configure **fal.ai Image → Image Models (multi-select)** to override default fan-out (Nano Banana 2 + Flux Schnell + GPT Image 2.5 Flare + Flux Dev).

### For `generate_video` and `generate_video_reference_images`

Project Settings → Plugins → Shovel → **Video Generation** (separate enable flag + cap from Asset Generation):

1. **Enable Video Generation** → `true`
2. **Active Provider** → `fal.ai` (only one implemented)
3. **fal.ai API Key** — https://fal.ai/dashboard/keys ($20 free credit on new accounts, business email, no card)
4. **Video Models (multi-select)** — 16 fal models, see the model table below.
5. **Session Credit Cap (USD cents)** — default 500 (=$5); resets on restart. Atomic batch check covers SUM of all N sub-job costs.

The `asset` namespace is HIDDEN (absent from `shovel_discover` and `tools/list`, not an error) until at least one of Enable Asset Gen / Audio Gen / Video Gen is on in Project Settings → Shovel. A domain that's off while another is on → clear error naming its setting.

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

| Model | Wire slug | Duration | Resolution (`resolution`) | Audio toggle | End frame (`loop`/`end_image`) | Price |
|---|---|---|---|---|---|---|
| Wan 2.5 preview | `fal-ai/wan-25-preview/image-to-video` | 5 / 10 | 480p / 720p / 1080p | – | – | 5 / 10 / 15 ¢/s |
| Kling 2.5 Turbo Pro | `fal-ai/kling-video/v2.5-turbo/pro/image-to-video` | 5 / 10 | – | – | ✓ (`tail_image_url`) | $0.35 per 5 s + 7 ¢/s |
| Veo 3.1 Fast | `fal-ai/veo3.1/fast/image-to-video` | 4 / 6 / 8 | 720p / 1080p / 4k | ✓ | – | 10 ¢/s (15 w/ audio); 4k 30/35 |
| Veo 3.1 | `fal-ai/veo3.1/image-to-video` | 4 / 6 / 8 | 720p / 1080p / 4k | ✓ | – | 20 ¢/s (40 w/ audio); 4k 40/60 |
| **Seedance 2.0** *(default on)* | `bytedance/seedance-2.0/image-to-video` | 4–15 | 480p–4k | ✓ | ✓ | 720p 30 ¢/s, 1080p 68 ¢/s |
| Seedance 2.0 Fast | `bytedance/seedance-2.0/fast/image-to-video` | 4–15 | 480p / 720p | ✓ | ✓ | 720p 24 ¢/s |
| Seedance 2.5 | `bytedance/seedance-2.5/image-to-video` | 4–30 | 480p / 720p / 1080p | ✓ | ✓ | 22 / 47 / 116 ¢/s |
| **Kling 3 Pro** *(default on)* | `fal-ai/kling-video/v3/pro/image-to-video` | 3–15 | – | ✓ | ✓ | 11.2 ¢/s (16.8 w/ audio) |
| Kling 3 Standard | `fal-ai/kling-video/v3/standard/image-to-video` | 3–15 | – | ✓ | ✓ | 8.4 ¢/s (12.6 w/ audio) |
| Kling 3 4K | `fal-ai/kling-video/v3/4k/image-to-video` | 3–15 | 4K fixed | ✓ | ✓ | 42 ¢/s |
| Kling O3 Pro | `fal-ai/kling-video/o3/pro/image-to-video` | 3–15 | – | ✓ (default off) | ✓ | 11.2 ¢/s (14 w/ audio) |
| **PixVerse V6** *(default on)* | `fal-ai/pixverse/v6/image-to-video` | 1–15 (int) | 360p–1080p | ✓ | – | 720p 4.5 ¢/s (6 w/ audio) |
| Happy Horse | `alibaba/happy-horse/image-to-video` | 3–15 (int) | 720p / 1080p | – (native lip-sync) | – | 14 / 28 ¢/s |
| Happy Horse v1.1 | `alibaba/happy-horse/v1.1/image-to-video` | 3–15 (int) | 720p / 1080p | – | – | 14 / 18 ¢/s |
| Wan 3.0 | `alibaba/wan-3.0/image-to-video` | 2–30 (int) | 480p / 720p / 1080p | ✓ (`audio`) | ✓ | 5 / 10 / 20 ¢/s |
| MiniMax H3 | `minimax/h3/image-to-video` | 5–15 (int) | 480P / 768P / 2K / 4K (720p→768P, 1080p→2K) | – | ✓ | 5 / 6 / 13 / 16 ¢/s |
| Kling 4 | `kling/v4/image-to-video` | 3–30 (int) | 720p / 1080p / 4k | – | ✓ | 15.7 / 23.5 / 54.9 ¢/s |
| FLUX 3 | `blackforestlabs/flux-3/image-to-video` | 5–20 (int) | 720p / 1080p / 1440p / 2160p (4k→2160p) | ✓ | – | 17 / 29 / 32 / 47 ¢/s |
| FLUX 3 Max | `blackforestlabs/flux-3-max/image-to-video` | 5–20 (int) | 720p / 1080p / 2K / 4K | ✓ | ✓ | 17 / 29 / 40 / 80 ¢/s |
| MiniMax H3 Max | `minimax/h3-max/image-to-video` | 1–15 | 480P / 768P / 1080P | – | ✓ | 5 / 8 / 16 ¢/s |
| MiniMax H3 Max Turbo | `minimax/h3-max-turbo/image-to-video` | 1–15 | 480P / 768P / 1080P | – | ✓ | 2.5 / 4 / 8 ¢/s |
| Wan 3.0 Prime | `alibaba/wan-3.0-prime/image-to-video` | 2–30 (int) | 480p / 720p / 1080p | ✓ (`audio`) | ✓ | 6.8 / 14 / 28 ¢/s |

The provider sends only fields a model's schema declares (per-model table in `FalVideoGenProvider.cpp`), so `aspect_ratio`, `seed`, `negative_prompt`, `resolution` are silently skipped where unsupported. `resolution` matches case-insensitively (aliases 4k↔2160p, 2k↔1440p, 720p↔768P); a request below a model's lowest tier (e.g. 480p on Kling 4) uses that lowest tier. MiniMax H3 Max always gets `prompt_expansion_mode:"balanced"` (required field). `enable_audio` is sent **explicitly** (default false) to every model with a toggle — several default audio ON and bill more.

Pricing re-verified against fal model pages 2026-09-26 (Veo 3.1 Fast + Kling 3 4K unpublished → estimates); may drift — **the action's response carries the actual `total_cost_cents`** computed per-item; don't trust hand-math.

> **Sum-aware cost gate:** with M models selected and N images, the session cap pre-flight sums `cost(model) × N` for every selected model **before any HTTP traffic**. Selecting all 8 with a low `VideoGenSessionCreditCap` will refuse the call up-front with a clear total in the error message.

### fal-specific quirks to know (handled by the provider; surfaced for context)

- fal's queue protocol returns ONLY 3 status values: `IN_QUEUE`, `IN_PROGRESS`, `COMPLETED`. There is **no `FAILED` status** — failures arrive as `COMPLETED` + `error`/`error_type` (status or response payload) or a FastAPI `detail[]` (422). The provider parses all shapes (`loc: msg`) into per-item `success: false`.
- Polling uses `?logs=1` (latest runner log line shows in the job message), retries 429/5xx with backoff, sends `X-Fal-Request-Timeout: 300` on submit, and `PUT …/cancel`s a request that passes the poll deadline (900 s video).
- `status_url` and `response_url` are distinct endpoints. The provider polls status, then fetches the response payload separately.
- Veo 3.1 Fast image inputs must be ≥720p in 16:9 or 9:16. Mismatched aspect inputs are **cropped server-side** — frame your reference images intentionally.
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
| `negative_prompt` | string | no | Meshy has no negative field → appended as `Avoid: …`. |
| `aspect_ratio` | string | no | 1:1 (default) \| 16:9 \| 9:16 \| 4:3 \| 3:4 \| 3:2 \| 2:3. |
| `pose_mode` | string | no | `""` \| `t-pose` \| `a-pose` — character sheets destined for rigging. |
| `remove_background` | bool | no | Clean background (better image-to-3d input). |
| `destination` | string | no | `/Game/Generated/Images` default. Long-package path. |
| `resolution` | int | no | **Ignored** — Meshy has no resolution param (result carries a `note`). |
| `style_preset` | string | no | Appended to the prompt as `Style: …`. |

**Returns** (after polling completion): `{ asset_path, width, height, size_bytes, vendor, prompt, local_image_path, credits_spent, note? }` — `credits_spent` is Meshy's `consumed_credits`.

## `asset.generate_images` — parameters

General-purpose 2D image batch. **Not** for 3D-pipeline inputs — use `asset.generate_image` for that.

| Param | Type | Required | Notes |
|-------|------|----------|-------|
| `prompt` | string | yes | ≤ 800 chars. Describes appearance/composition/style. Concept art / icon / scene-ref framing — not 3D-pipeline subjects. |
| `backend` | string | no | `auto` (default) \| `fal` \| `openai`. `auto` prefers fal if `FalApiKey` is set, else falls back to openai. Explicit values never silently fall back — they error if their key is missing. |
| `count` | int | no | 1–32. Default `0` → **selected-fal-model count** (backend-parity rule: `backend:"openai"` with default `count` produces the same image count fal would have, all from the OpenAI Image Model). |
| `aspect_ratio` | string | no | `1:1` (default) \| `16:9` \| `9:16` \| `4:3` \| `3:4`. |
| `transparent` | bool | no | OpenAI and fal GPT-Image 2 / 2.5: `background:"transparent"`. Other fal models have no transparency param → run `remove_background` afterwards. |
| `quality` | string | no | [openai] `low` \| `medium` (default) \| `high` \| `xhigh` \| `max` (xhigh/max: gpt-image-2.5 / 2.6 only). |
| `size` | string | no | [openai] explicit `WxH` — multiples of 16, max edge 3840, ≤3:1, 655k–8.3M px (e.g. `3840x2160`). Overrides `aspect_ratio`; cost scales with area. |
| `output_format` / `output_compression` | string / int | no | [openai] `png` (default) \| `jpeg` + 0–100. webp rejected (UE can't import it). |
| `moderation` | string | no | [openai] `auto` \| `low`. |
| `negative_prompt` | string | no | Honored by fal Flux models. Ignored by gpt-image-2 and Nano Banana (no negative-prompt param). |
| `seed` | int | no | fal backend: per-item seed = `seed + index` (Seedream / GPT models have none). OpenAI backend: ignored (no `seed` param). |
| `destination` | string | no | `/Game/Generated/Images` default. Long-package **folder**; per-item assets auto-named `T_GenImg_<NN>_<model>` (dots/hyphens in model id sanitised to `_`). |

**Returns** (after polling completion): `{ backend, prompt, count, imported, credits_spent, items: [...] }` where each `items[i]` is `{ index, model, success, local_image_path, fal_url (fal backend only), credits_spent, seed?, asset_path (if imported), width, height, size_bytes, error? }`.

### Backend selection — what gets called

| `backend` | Wire calls | Cost (per image, approx) |
|---|---|---|
| `fal` | One queue submit per selected model at `https://queue.fal.run/<slug>` per image. Round-robins images across selected models. | Flux Schnell ~$0.003, GPT Image 2.5 ~$0.013 (medium), FLUX 3.1 Fast $0.015, Flux Dev ~$0.025, FLUX 3.1 $0.03, Nano Banana 2.1 ~$0.04, Flux 2 Pro $0.03, Qwen Image 3 $0.04, Flux Pro v1.1 $0.04, gpt-image-2 ~$0.05 (medium), FLUX.2 Flex ~$0.05, Seedream 5 $0.0675, FLUX.2 Max $0.07, Nano Banana 2 $0.08, Nano Banana Pro $0.15. |
| `openai` | One `POST https://api.openai.com/v1/images/generations` per chunk of 10 images (`n` cap), `model` = OpenAI Image Model setting, explicit `quality` (default medium), returns `data[i].b64_json`. | Token-billed. 1024² ≈ 2.5/2.6 (same token rates): low $0.006 / medium $0.013 / high $0.053; gpt-image-2: medium ~$0.05, high ~$0.21. |
| `auto` | `fal` if `FalApiKey` is set, else `openai` if `OpenAiApiKey` is set, else error. | — |

### fal Image Models — multi-select bitmask

Selected via the **multi-select checkbox grid** `Image Models (multi-select)` in Project Settings → Plugins → Shovel → Asset Generation → fal.ai Image. Default = the four homepage-featured models (vendor diversity across Google / BFL fast / OpenAI / BFL dev).

| Model | Wire slug | Notes |
|---|---|---|
| **Nano Banana 2** *(default)* | `fal-ai/nano-banana-2` | Google SOTA fast; ~$0.08/image at 1K. |
| **Flux Schnell** *(default)* | `fal-ai/flux/schnell` | BFL 12B, 1–4 steps. Cheapest in the set. |
| **GPT-Image-2** *(deprecated — OpenAI shutdown 2027-02-10)* | `openai/gpt-image-2` | OpenAI, fine typography. **Note the `openai/` prefix — no `fal-ai/`.** |
| **Flux Dev** *(default)* | `fal-ai/flux/dev` | BFL 12B, commercial-friendly. |
| **Nano Banana Pro** | `fal-ai/nano-banana-pro` | Google quality tier; ~$0.15/image. |
| **Flux 2 Pro** | `fal-ai/flux-2-pro` | Premium, style transfer; $0.03 floor. |
| **Flux Pro v1.1** | `fal-ai/flux-pro/v1.1` | Professional; $0.04/MP. |
| **Seedream 5 Pro** | `bytedance/seedream/v5/pro/text-to-image` | ByteDance; $0.0675/image; no seed. |
| **FLUX.2 Max** | `fal-ai/flux-2-max` | BFL top tier; $0.07 first MP (no `num_images`). |
| **FLUX.2 Flex** | `fal-ai/flux-2-flex` | BFL tunable; ~$0.05/MP. |
| **Qwen Image 3** | `alibaba/qwen-image-3/text-to-image` | Alibaba; $0.04; strong in-image text; honours `negative_prompt`. Short id `qwen-image-3` (setting entry still `QwenImage2`; Qwen Image 2 deprecated on fal). |
| **GPT Image 2.5 Flare / Sunburst** | `openai/gpt-image-2.5/{flare,sunburst}/text-to-image` | Flare *(default)*. OpenAI via fal; ~$0.013 at medium; transparency supported. |
| **Nano Banana 2.1** | `google/nano-banana-2.1` | Google; token-billed ≈ $0.04 at 1K; sized like Nano Banana 2. Short id `nano-banana-2.1`. |
| **FLUX 3.1** | `blackforestlabs/flux-3.1/text-to-image` | BFL; $0.03 1K. `aspect_ratio` + `resolution:"1k"`; no seed / num_images; `negative_prompt` folded into prompt ("Avoid: …"). |
| **FLUX 3.1 Fast** | `blackforestlabs/flux-3.1/fast/text-to-image` | BFL; $0.015 1K; same shape as FLUX 3.1. |

Nano Banana 2 / Pro are sized via `aspect_ratio` + `resolution: "1K"` (they have no `image_size`); the rest via `image_size` presets. Slugs verified 2026-09-26 against fal's model pages; pricing best-effort and may drift — `items[i].credits_spent` is the authoritative actual.

### Anti-patterns

- **❌ Don't call `generate_images` to feed `generate_animated_3d`.** Use `generate_image` (Meshy) — its output is tuned for the rig pipeline (clean subject, neutral background, no scene composition).
- **❌ Don't expect transparency from non-GPT models.** Only GPT-Image (2.5 fully, 2 in preview) supports `background:"transparent"`; for anything else call `asset.remove_background` on the result.
- **❌ Don't put a `seed` on the OpenAI backend expecting reproducibility.** GPT image models have no seed parameter; the value is silently ignored.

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
| `animations` | array | no | ≤10 preset labels and/or library ids → Meshy `action_ids`: ONE FBX with one clip per action (3 credits each). Wins over `animation_preset`/`action_id`. Unknown label = error (not silent Idle). Browse ids with `list_meshy_animations`. |
| `motion_prompt` | string | no | Text-to-motion (≤400 chars) instead of a library clip: `motion_duration` 2–10 s, `motion_mode` `prime` (10 credits) \| `swift` (3). Biped rigs only. |
| `import_basic_animations` | bool | no | Default `true` — the rig result's free walking + running clips import as extra AnimSequences on the new skeleton (`basic_animation_paths`). |
| `remove_background` | bool | no | Default `true` — stage-1 image with clean background. |
| `ai_model` / `topology` / `target_polycount` | | no | Image-to-3d model (meshy-6-lite \| meshy-6 \| meshy-7.1 \| meshy-t2 \| meshy-t2.5 \| latest) / quad\|triangle / 100–300k (t2: ≤15k, t2.5: ≤30k). t2/t2.5 send `model_type: smart-topology`, ignore topology. Defaults: Project Settings. |
| `auto_polycount` | boolean | no | meshy-t2.5 only — Meshy picks the polycount (no target_polycount). |
| `texture_model` | string | no | `meshy-7` \| `meshy-n1` (2k, no PBR/texture_prompt) \| `meshy-6-lite` (2k). Default per ai_model; meshy-6-lite at 4k/8k auto-sends `meshy-7`. Same cost. Multi-image rejects `meshy-6-lite`. |
| `enable_pbr` / `texture_resolution` / `texture_prompt` / `geometry_resolution` | | no | PBR maps; 2k\|4k\|8k (6-lite 4k/8k via auto texture_model meshy-7: 15/20 credits); texture guidance; standard\|2k\|4k (7.1/latest, +5 credits). |
| `auto_rig` | boolean | no | `true` default. Set `false` for a refined static mesh only (prefer `generate_3d` for props). **Quadrupeds / non-bipeds**: Meshy's animation library is biped-only — auto-rig will technically succeed but motion will look broken. For non-bipeds set `auto_rig: false` and animate in UE. |

> **❌ Don't import N characters into one folder.** Every Meshy FBX names its material `Material_1` + texture `texture_0`; same-folder imports clobber (each `texture_0` overwrites the last) → all characters share ONE material and render uniform grey. Give each character its **own `destination` subfolder**.

### Rigging quality — "barely moving skeleton" diagnosis

If `UAnimSequence` looks barely moving, check what you requested:

- **`animation_preset: "idle"` (default) is subtle by design** — low-amplitude breathing loop. Retry `animation_preset: "walk"` to verify rig.
- **Unknown preset strings silently fall back to Idle.** "running"/"sneak" not in the curated list → Idle. Use accepted labels or pass `action_id` directly.
- **Non-character objects** (hand-props, vehicles, buildings) rig better when `size_class` matches real-world (drives `height_meters` to Meshy; default 1.7m mis-places joints for non-human sizes). Set `target_height_cm` for tighter control.
- **Quadruped / non-humanoid**: no API fix — Meshy is biped-only. `auto_rig: false` and animate in UE.
- **Still bad?** Try `pose_mode: "a-pose"` — T-pose doesn't always succeed per Meshy docs.

**Pipeline stages** (via `shovel.get_async_job` progress):

1. text → image (0–15%) — `pose_mode` + `remove_background` sent; negatives folded into the prompt.
2. download intermediate image (kept as `preview_image_path`)
3. image → 3D (16–70%) — chained via `input_task_id` (no re-hosting; falls back to `image_url` once if rejected). `ai_model` / topology / polycount from params or settings; `target_formats: [glb, fbx]`.
4. rigging (72–86%) — skipped if `auto_rig: false`. Chains via `input_task_id`; always sends `height_meters`. Captures `basic_animations`.
5. (optional) text-to-motion (86–89%) then animation (89–96%) — `motion_task_id` | `action_ids` | `action_id`.

Download + UE import runs to 100%. HTTP 429 / `NoMoreConcurrentTasks` / 5xx are retried with exponential backoff (Retry-After honoured); a task that stays PENDING >30 min fails.

**Returns** (after polling completion): `{ skeletal_mesh_path, skeleton_path, animation_paths[], basic_animation_paths[], image_to_3d_task_id, rig_task_id, preview_image_path, local_fbx_path, vendor, prompt, size_class, animation_preset, credits_spent }`. `rig_task_id` / `image_to_3d_task_id` stay valid ~3 days for `generate_motion` / `remesh_mesh` / `retexture_mesh`.

## `asset.generate_3d` — parameters (static mesh)

| Param | Notes |
|---|---|
| `prompt` | text → Meshy text-to-image → image-to-3d (describe ONE object, full view, neutral bg). One of prompt / images. |
| `images` | 1–4 local paths or URLs of the same object. 1 → image-to-3d, 2–4 → multi-image-to-3d (not meshy-t2 / t2.5). Locals: data URI (Meshy) / fal CDN upload (fal). |
| `vendor` | `meshy` (default) \| `fal` (image input required) |
| `fal_model` | `hunyuan3d-3.1` (default; $0.375 +$0.15 PBR / multi-view / face count, up to 4 views) \| `hunyuan3d-3.6` ($1.40 textured / $0.60 `texture:false`; multi-view $2.00 / $0.80; ≤4 views = front + back/left/right; `target_polycount` → `face_count` 1k–2M) \| `trellis-2` ($0.30) \| `rodin-v2.5` ($0.40, ≤5 views) \| `tripo-h3.1` ($0.30; `topology:"quad"` +$0.05) |
| `ai_model`, `topology`, `target_polycount`, `auto_polycount`, `texture`, `enable_pbr`, `texture_resolution`, `texture_model`, `texture_prompt`, `geometry_resolution`, `auto_size`, `origin_at`, `pose_mode` | Meshy image-to-3d knobs (see generate_animated_3d). `target_polycount` / `enable_pbr` / `texture` also map onto fal models. |
| `destination` / `asset_name` | default `/Game/Generated/Meshes`, `SM_Meshy_<job>` / `SM_Fal_<job>` |

GLB imported via Interchange → `UStaticMesh` + materials + textures. **Returns** `{ static_mesh_path, created_assets[], meshy_task_id (reuse!), image_task_id?, mode, thumbnail_url?, local_model_path, credits_spent }` (fal: `fal_model`, `cost_cents`). Meshy credits: text-to-image 3–9 + image-to-3d 5–35 (mesh-only 5/20, textured 15/30, 8k 20/35 by model).

## `asset.remesh_mesh` / `asset.uv_unwrap_mesh` / `asset.retexture_mesh`

Input — exactly one of: `asset_path` (UE Static/SkeletalMesh → exported GLB → data URI), `input_task_id` (e.g. `meshy_task_id` from generate_3d), `model_url`, `local_file`.

| Action | Extra params | Cost |
|---|---|---|
| `remesh_mesh` | `target_polycount` 100–300k (default 30000), `topology` quad\|triangle, `decimation_mode` 1–4 | 5 |
| `uv_unwrap_mesh` | — (≤40k faces; output triangulated, **untextured** — follow with `retexture_mesh enable_original_uv:true`) | 5 |
| `retexture_mesh` | `text_style_prompt` OR `style_image` (path/URL), `ai_model` (meshy-6-lite\|meshy-6\|meshy-7\|meshy-n1 (2k, no PBR)\|latest=meshy-7), `enable_original_uv`, `enable_pbr`, `texture_resolution` 2k\|4k\|8k, `remove_lighting` (not sent for 6-lite / n1 — Meshy 400s) | 10 (8k: 15) |

Each imports a NEW StaticMesh (`SM_Remesh_/SM_UV_/SM_Retex_<job>` or `asset_name`) and returns `meshy_task_id` for chaining (e.g. generate_3d → remesh → retexture).

## `asset.generate_motion` / `asset.list_meshy_animations`

- `generate_motion`: `rig_task_id` (required) + EITHER `prompt` (text-to-motion, `duration` 2–10, `mode` prime\|swift) OR `animations` (≤10 ids/labels). With `skeleton_path` (e.g. the skeleton generate_animated_3d made) clips import as AnimSequences onto it; otherwise a new animated SkeletalMesh. Cost: motion 10/3 + animation 3 per action.
- `list_meshy_animations`: free; `search` (name/key substring), `category` (WalkAndRun, BodyMovements, DailyActions, Fighting, Dancing, or a sub_category), `limit`. Returns `{ total_matches, animations[{action_id,name,key,category,sub_category,preview_url}] }`. Cached per session.

## `asset.remove_background`

`texture_path` (UE Texture2D, exported to PNG) OR `image` (path/URL); `model` `birefnet` (BiRefNet v2, default, near-free; `birefnet_variant` e.g. `"General Use (Heavy)"`, `"Portrait"`, `"Matting"`) \| `bria` (RMBG 2.0, $0.018, best hair/edges) \| `rmbg-3` (Bria RMBG 3, $0.018; optional `prompt` naming the subject to keep, rmbg-3 only); `destination` (default `/Game/Generated/Images/<name>_NoBG`). Imports RGBA PNG → `UTexture2D`.

## `asset.generate_video_audio`

`video` (local .mp4, e.g. a `generate_video` `local_video_path`, or URL) + `prompt` (sounds) [+ `negative_prompt`, `duration_seconds` 1–30, `seed`] → fal MMAudio v2 ($0.001/s). Writes `<video>_audio.mp4`; returns `{ local_video_path, fal_url }`.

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
| `duration_seconds` | int | no | 8 default, clamped per model (see table: Wan 2.5/Kling 2.5 5\|10, Veo 4/6/8, Kling 3/O3 3–15, Seedance 4–15 (2.5: 4–30), Wan 3.0 2–30, …). |
| `aspect_ratio` | string | no | 16:9 default. Sent only to Veo / Seedance 2.0 / Wan 3.0; others follow the input image. |
| `resolution` | string | no | 720p default; `480p`/`720p`/`1080p`/`4k` mapped onto each model's set (MiniMax 768P/2K); drives cost. |
| `seed` | int | no | 0 = random. Sent to models with a seed field. Same seed across inputs + models. |
| `enable_audio` | bool | no | Default false, sent explicitly to every model with a toggle (`generate_audio` / `generate_audio_switch` / `audio`). |
| `loop` | bool | no | Seamless loop — end frame = start frame (end-frame models only: Kling 2.5/3/O3, Seedance, Wan 3.0, MiniMax H3). |
| `end_image` | string | no | Last-frame image (URL or local path) for A→B transitions; same model set. Not with `loop`. |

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
| `count` | | variations: fal 1–4, openai 1–10 (def 1) |
| `model` | | [fal] `nano-banana` ($0.039) \| `nano-banana-pro` ($0.15, higher fidelity) |
| `quality` / `transparent` | | [openai] low…max / transparent background (png) |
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
| `animations` | | [meshy] ≤10 labels/ids → one file with one clip each (implies animate) |
| `import_basic_animations` | | [meshy] also import the free walking/running clips (def true) |
| `root_bone_name` | | [native] advisory; engine makes one root bone |
| `destination` | | def `/Game/Generated/Characters`; creates `SK_<name>` + `SK_<name>_Skeleton` |

- **meshy**: exports→GLB→uploads (fal CDN)→Meshy `/rigging`→imports SkeletalMesh. REQUIRES textured **humanoid** `.glb`, ≤300k faces, facing +Z. Async `job_id`. Result adds `rig_task_id` (→ `generate_motion`) + `basic_animation_paths`.
- **native** (= `animation.rig_static_mesh`): UE single-root-bone **rigid** rig (props/doors/wheels/weapons). Any mesh, offline, **synchronous**. Not deformable skinning.
- `mesh.export_mesh` now also writes `.glb`/`.gltf` (`.glb` = self-contained binary).

---

## Cost & failure semantics

### Image + 3D (Meshy)

- **Every successful call spends real credits**. `AssetGenSessionCreditCap` enforced **before** any HTTP — over-cap fails fast with running total.
- **Failures surface vendor error verbatim** in job's `error`. Only transport-level retries (429 / NoMoreConcurrentTasks / 502-504, exponential backoff); a failed TASK is never re-submitted. Stage failure aborts pipeline — Meshy refunds the failed task itself (`consumed_credits: 0`); credits of earlier successful stages stay spent. `credits_spent` = sum of real `consumed_credits`.
- fal-backed asset actions (`generate_3d vendor:fal`, `remove_background`, `generate_video_audio`, fal images) count against the same Asset Generation cap (1 credit ≈ 0.5 ¢).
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
- **unreal-asset-import** skill — all 19 `import.*` actions (Fab/Megascans, Sketchfab, Poly Haven, ambientCG, Quaternius, VRoid, URL/ZIP/folder)
- `import_query("from_polyhaven", { model_uid, destination?, allow_any_license? })` — CC0 Poly Haven asset by slug, async (`job_id` → poll). Model → StaticMesh (glTF preferred); texture → `MI_<slug>` on `/Game/Shovel/Materials/M_Shovel_PBR_Standard`; HDRI → TextureCube. **Alpha / cut-outs:** Poly Haven glTFs declare `alphaMode:MASK` but ship an RGB diffuse JPG — the alpha is a separate `Alpha` map. Shovel downloads it, writes `<diffuse>_alpha_<res>.png` (RGBA) and repoints the glTF image → Interchange builds a masked two-sided MI (parent `MI_Default_Mask_DS`). Result: `alpha_merged` (true/false, only present when the asset has an Alpha map) + `warnings[]` on a failed merge (import still succeeds, material opaque). Texture sets with an `Alpha` map → `opacity` role, MI parented to `M_Shovel_PBR_Masked` (Masked + TwoSided, `Opacity` param → OpacityMask); result `masked`. Poly Haven `Mask` maps are region masks, not alpha — ignored.
- `ui.import_texture_from_bytes` — the underlying texture-import primitive that `generate_image` ultimately calls
- `mesh.scale_actor` / mesh batch tools — for post-import scale fixes if `size_class` heuristics don't match your scene unit conventions
