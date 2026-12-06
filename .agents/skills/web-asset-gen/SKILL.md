---
name: web-asset-gen
description: Use when generating a coherent SET of web or presentation media from text prompts only — landing-page hero video, card grids, slide backgrounds, OG/social cards, icon and spot-art families — via the Shovel `asset` namespace (fal.ai / OpenAI), delivered as files on disk rather than Unreal assets. Covers format measurement, one style spec reused across the set, multi-model fan-out with per-slot pick, the two-stage image-to-video pipeline, silent-video model selection, and ffmpeg post-processing to exact spec. Triggers on web assets, website assets, landing page, hero video, hero image, marketing assets, mockup assets, card grid, feature cards, OG image, open graph, social card, link preview, thumbnail, email banner, presentation, slide deck, slide background, pitch deck, section divider, icon set, spot illustration, empty state, srcset, poster frame, seamless loop, silent video, contact sheet, preview page.
---

# Web & Presentation Asset Generation (prompts → files)

Produce a **whole media set** — hero clip, card rows, slide art, OG cards, icons — from prompts only.
Same `asset` namespace as `unreal-asset-gen`, **opposite target**: the deliverables are files on disk
that a website / deck consumes. `/Game` assets are a side-effect to ignore, not the goal.

**6 Actions**, dispatched via `asset_query({ action, params })`:

| Action | Backend | Deliverable |
|---|---|---|
| `generate_images` | fal fan-out or OpenAI | N images, `items[].local_image_path` (+ `fal_url`). Also imports a UTexture2D — ignore it |
| `edit_image` | fal (nano-banana / -pro) or OpenAI | variations / inpaint / style-match against a reference panel |
| `generate_video_reference_images` | fal (Flux Schnell, hard-coded) | 1–4 candidate stills, **disk-only**, ~1¢ total |
| `generate_video` | fal (multi-model) | N images × M models MP4s, **disk-only** |
| `remove_background` | fal BiRefNet v2 / Bria | RGBA PNG cutout (`local_image_path`; also imports a texture) — icons/spot art |
| `generate_video_audio` | fal MMAudio v2 | adds a soundtrack to a silent clip (`<video>_audio.mp4`) — only when the brief wants sound |

All async → returns `job_id` instantly. **Poll `shovel_get_async_job({ job_id })`** every 2–5 s
(images) / 5–10 s (video, 60–180 s per item).

> Client-resolved tasks: if a call comes back with no `job_id`/`async_job_id`, your MCP client
> negotiated `io.modelcontextprotocol/tasks` and already polled the task to completion — use the
> result as-is, there is nothing to poll.

Everything lands under `<Project>/Intermediate/MonolithAssetGen/{fal,openai}/<job_id>/`.

For 3D / rigging / getting textures *into* the content browser → `unreal-asset-gen`.

## Precondition — Project Settings

Project Settings → Plugins → Shovel. Both master switches default **off**:

| Setting | For | Default |
|---|---|---|
| **Enable Asset Generation** (`bAssetGenEnabled`) | `generate_images`, `edit_image` | `false` |
| **Enable Video Generation** (`bVideoGenEnabled`) | `generate_video*` | `false` |
| **fal.ai API Key** (`FalApiKey`) | both (header is `Key <token>`, not `Bearer`) | — |
| **OpenAI API Key** (`OpenAiApiKey`) | `backend:"openai"` only | — |

**No env vars.** `FAL_KEY` / `OPENAI_API_KEY` are read nowhere — keys come only from settings,
persisted to `<Project>/Config/DefaultShovel.ini`, section `[/Script/MonolithCore.MonolithSettings]`.

## Discovery

```
shovel_discover({ namespace: "asset" })
```

While both switches are off the `asset` namespace is hidden — absent from `shovel_discover` and `tools/list`, not an auth/licence error. Turn a switch on, then rediscover.

---

## The method

### 0. Measure the target format BEFORE prompting

Derive aspect / pixel size / crop behaviour / **text safe-zone** from the real thing — the CSS, the
slide master, the platform's OG spec. Never guess, never letterbox. Write the slot table first:

| Slot | Aspect | Final px | Crop | Text over image? |
|---|---|---|---|---|
| hero | 16:9 | 1280×720 | `object-fit: cover` | no (overlaid in DOM) |
| feature card ×5 | 16:9 | 590×332 | cover, bottom scrim | **yes — bottom-left** |
| tile card ×5 | 1:1 | 400×400 (+@2x) | inset | no (title below) |

Then **generate at or above final size and crop down** (`recipes.md`). A source that's already the
exact size gives the crop no room to fix a bad centre.

### 1. Write the style spec once, repeat it verbatim

The single lever that makes N images read as one family. Fix and reuse, word for word, in every slot
prompt: **palette** (name the hexes), **lighting** (key direction + colour temp), **lens** (24mm wide
vs 85mm compressed), **realism axis** (photoreal tier or named stylisation), **mood**.

Vary only the subject sentence per slot. Prompt discipline from `unreal-asset-gen` applies: target
750–800 chars, **≤800 hard cap** (schema rejects over).

When prompt-repetition isn't enough, `asset.edit_image` with `reference_images` (0–6) pulls a stray
slot back onto the family style.

**Dark page? Say so in the prompt.** "Clean studio product render" on a `#101014` page yields sterile
white-on-white that looks dead in situ. Prompt vivid, subject-filling, background-matched.

### 2. Fan out, then pick per slot

One `generate_images` call per slot; default `count` = number of selected fal models. Review as a
contact sheet, **pick per slot** — the best model differs slot to slot, and the prettiest variant is
often the one with baked-in junk in the title safe-zone.

### 3. Video: image-to-video ONLY, two stages

There is **no text-to-video**. Every fal video slug is `.../image-to-video`.

1. `asset.generate_video_reference_images` → 4 candidates, ~1¢ **total**. Appearance prompt only.
2. Pick one. **Surface candidates to the user; don't auto-pick.**
3. `asset.generate_video` on its `fal_urls[i]` (no re-upload) with a **motion prompt** — camera move
   + subject action + timing. A *different* prompt from step 1.

**Settle all art direction at the ~1¢ stage.** Every re-roll after this costs 20–140¢.

### 4. Post-process to exact spec → `recipes.md`

### 5. Review in layout, then assert

Eyeball a contact sheet, then lay the real set out in a preview page (publish as an Artifact) — a card
only fails *in situ*. Finish with machine assertions: exact px, fps, and **zero audio streams**.

---

## Use-case presets

| Family | Slots | Aspect / px | Watch |
|---|---|---|---|
| **Website media set** | hero video + poster + loop; full-bleed feature cards; inset tile cards | 16:9 hero 1280×720 @30fps; cards 16:9 ~590×332; tiles 1:1 400×400 + @2x 1200² | Hero is usually a rounded card in a split hero, not a full-bleed showreel — measure it. Card titles sit **on** the image over a bottom scrim → keep that band clean. Tile titles sit **below** → the image can fill |
| **Presentation / deck** | slide backgrounds, title art, section dividers, per-slide spot art | 16:9 1920×1080 | The recurring failure is a busy image under the text box. Prompt an **off-centre subject with negative space on the text side**, or generate the background dark/low-contrast and let type carry |
| **Social / OG** | link preview, thumbnails, email banner, store frames | OG 1200×630; plus whatever each platform demands | Crop the whole family from **one 1920×1080 master per slot** so one art direction survives every aspect. Centre the subject or every crop loses it |
| **Icons / spot art / empty states** | icon set, illustration family | 1:1, transparent | `transparent:true` is best-effort (see traps). Subject-filling, one style spec, generous margin — icons get scaled down hard |

**Never make the model render text, logos or UI.** Diffusion text is unreliable and un-editable, and
it can't be translated. Overlay real text in the DOM / the slide. Prompt for the *space* it goes in.

---

## Traps

### Model selection is a project SETTING, not a call param

There is **no `models` param** on any action. Selection is a bitmask in Project Settings — so "use the
cheap silent model" is a settings change, not an argument.

**`FalImageModelsMask`** — default **15** (bits 0-3):

| Bit | Model | Credits/img | Notes |
|---|---|---|---|
| 0 | Nano Banana 2 | 15 | sized via `aspect_ratio` + `resolution:1K` (fixed 2026-09 — it has no `image_size`, which is why 1:1 used to come back 16:9); still ignores `negative_prompt` |
| 1 | Flux Schnell | 1 | cheapest; honours aspect + negatives |
| 2 | GPT-Image-2 (via fal) | 9 | pinned to `quality:"medium"` (fal default = high); transparency (preview) |
| 3 | Flux Dev | 2 | |
| 4 | Nano Banana Pro | 28 | |
| 5 | Flux 2 Pro | 5 | strong for polished marketing stills |
| 6 | Flux Pro v1.1 | 7 | |
| 7 | Seedream 5 Pro | 14 | no seed |
| 8 | FLUX.2 Max | 14 | |
| 9 | FLUX.2 Flex | 10 | |
| 10 | Qwen Image 2 | 7 | best in-image text; honours `negative_prompt` |
| 11 | GPT Image 2.5 Flare | 3 | cheap, full transparency support |
| 12 | GPT Image 2.5 Sunburst | 3 | quality tier, full transparency |

Icon sets with alpha: bits 11|12 = **6144** (GPT 2.5, real transparency) — or any model + `remove_background`.

**`FalVideoModelsMask`** — default **56** (Seedance2 + KlingV3Pro + PixVerseV6):

| Bit | Model | Audio | ~cost / 5 s |
|---|---|---|---|
| 0 | Wan 2.5 preview | **silent** | $0.50 |
| 1 | Kling 2.5 Turbo Pro | **silent** | $0.35 |
| 2 | Veo 3.1 Fast | silent *unless* `enable_audio` | ~$0.50 (unverified) |
| 3 | Seedance 2 | **on** (toggle not forwarded by Shovel) | $1.51 |
| 4 | Kling 3 Pro | **on** (toggle not forwarded by Shovel) | $0.84 |
| 5 | PixVerse V6 | **silent** | $0.20 |
| 6 | Kling 3 4K | **on** | ~$0.95 (unverified) |
| 7 | Happy Horse | **native, lip-sync** | $0.70 (720p) / $1.40 (1080p) |
| 8 | Seedance 2.0 Fast | toggle | $1.21 (720p) |
| 9 | Seedance 2.5 | toggle | $2.37 (720p) |
| 10 | Kling O3 Pro | toggle (def off) | $0.56 |
| 11 | Kling 3 Standard | toggle | $0.42 |
| 12 | Wan 3.0 | toggle (`audio`) | $0.50 (720p) |
| 13 | MiniMax H3 | **silent** | $0.30 (768P) |
| 14 | Veo 3.1 | toggle | $1.00 |
| 15 | Happy Horse v1.1 | **native** | $0.70 / $0.90 |

`enable_audio` (default **false**) is now sent explicitly to every model with an audio toggle
(Veo, Seedance, Kling 3 / O3, PixVerse, Wan 3.0), so the **default mask is silent** unless you ask
for sound. Always-audio models: Happy Horse (both). Cheapest silent pair: PixVerse + MiniMax H3 =
bits 5|13 = **8224**. Seamless loop: `loop:true` on an end-frame model (Kling 2.5/3/O3, Seedance,
Wan 3.0, MiniMax H3).

Flip it for the session via `python_query` (verified 2026-07-13, UE 5.8):

```python
import unreal
# NOTE: `unreal.MonolithSettings` does NOT exist — the class has no Python glue.
# Reach the CDO by object path, and use PascalCase (NOT snake_case) property names.
cdo = unreal.find_object(None, "/Script/MonolithCore.Default__MonolithSettings")
prev = cdo.get_editor_property("FalVideoModelsMask")
cdo.set_editor_property("FalVideoModelsMask", 33)     # Wan 2.5 + PixVerse V6 — the silent pair
print(f"was {prev}, now {cdo.get_editor_property('FalVideoModelsMask')}")
```

Both traps are real: `unreal.MonolithSettings` raises `AttributeError`, and `fal_video_models_mask`
raises *"Failed to find property"* — the snake_case mapping only exists for Python-exposed classes.

The write is **in-memory only** — providers read the CDO per call, so it takes effect immediately, but
`save_config` is **not exposed to Python**, so nothing is written to disk. **Restore the previous
value when done**, or it silently changes every later call this session. To persist: Project Settings
UI, or edit `DefaultShovel.ini` and restart. `config.*` actions are read-only — there is no MCP setter.

### The rest

| Trap | Detail |
|---|---|
| **`duration_seconds` default 8 is clamped per model** | Wan 2.5 / Kling 2.5 accept only **5 or 10** (8 → 5). Veo 4/6/8. Kling 3/O3 3–15, Seedance 4–15 (2.5: –30), Wan 3.0 2–30, PixVerse 1–15, Happy Horse 3–15, MiniMax 5–15. **Pass it explicitly** |
| **`aspect_ratio` only reaches Veo / Seedance 2.0 / Wan 3.0** | Every other model follows the input image → **frame the reference image at the target aspect.** `resolution` is mapped onto each model's set (dropped where the model has none) |
| **Cost gate is sum-aware and pre-flight** | Default video mask at `duration_seconds:8` ≈ **345¢ per input image** (Seedance runs the full 8 s at $0.30/s). A 2-image batch (690¢) already exceeds the 500¢ default cap and is refused **before any HTTP** |
| **90 s image poll deadline** | gpt-image-2 via fal used to miss it at fal's default `high` quality; now pinned to `medium`. Still budget **M−1** usable variants from an M-model fan-out. Failed items cost nothing |
| **`negative_prompt` can't protect a safe-zone** | Nano Banana ignores it outright — it will bake a HUD / caption into the exact corner your title sits in, despite an explicit exclusion. **Pick a clean variant or crop.** Never make it a load-bearing constraint |
| **`transparent: true` needs a GPT model** | Only GPT-Image 2 (preview) / 2.5 (full) honour `background:"transparent"`; the rest ignore it. For icon sets: `backend:"openai"` (default model gpt-image-2.5-flare), mask **6144**, or post-process with `remove_background` |
| **2D always imports a UTexture2D** | No `skip_import` / `output_dir` param exists. Read `items[].local_image_path`; point `destination` at a scratch folder (e.g. `/Game/Generated/WebScratch`) and delete after. Video + reference images are **disk-only** — no `/Game` side-effect at all |
| **WebP** | Flux can return `.webp`. Fatal for UE import — **fine, even preferable, for web.** The one place this skill inverts `unreal-asset-gen` |
| **Content filters differ per model** | One model can 422 `content_policy_violation` on imagery a sibling accepts (violence/weapons especially). Keep a fallback model; rejected items aren't charged |

---

## Parameters

### `asset.generate_images`

| Param | Type | Req | Notes |
|---|---|---|---|
| `prompt` | string | ✓ | ≤800 chars |
| `backend` | string | | `auto` (def, fal if keyed) \| `fal` \| `openai`. Explicit never falls back |
| `count` | int | | 1–32. Default `0` → number of selected fal models |
| `aspect_ratio` | string | | `1:1` (def) \| `16:9` \| `9:16` \| `4:3` \| `3:4` |
| `transparent` | bool | | GPT models only, see traps |
| `quality` / `size` / `output_format` / `moderation` | | | [openai] low…max · explicit `WxH` up to 3840 (e.g. `3840x2160` hero master) · png\|jpeg · auto\|low |
| `negative_prompt` | string | | fal Flux only |
| `seed` | int | | fal: per-item `seed + index`. OpenAI: ignored |
| `destination` | string | | def `/Game/Generated/Images` |

Returns `{ backend, count, imported, credits_spent, items: [{ index, model, success, local_image_path, fal_url?, width, height, credits_spent, error? }] }`

### `asset.edit_image`

`prompt` ✓ · `source_image` ✓ (URL or abs local) · `reference_images` (0–6) · `mask` (PNG → forces
openai) · `backend` · `count` fal 1–4 / openai 1–10 (def 1) · `model` (fal: nano-banana \| nano-banana-pro) ·
`quality` / `transparent` (openai) · `aspect_ratio` `auto` (def, preserves source) ·
`negative_prompt` · `seed` · `destination`. Iterate by feeding a prior `local_image_path` back in.

### `asset.generate_video_reference_images`

`prompt` ✓ (appearance only) · `count` 1–4 (def 4, ~1¢ regardless) · `aspect_ratio` `16:9` (def) ·
`seed`. Returns `{ local_image_paths[], fal_urls[], cost_cents }` — `fal_urls` feed straight into
`generate_video`.

### `asset.generate_video`

`prompt` ✓ (**motion** — camera + action + timing, different from the image prompt) · one of
`image_urls[]` / `image_url` / `local_image_paths[]` / `local_image_path` (1–8 total) ·
`negative_prompt` · `duration_seconds` (def 8 — **pass explicitly**) · `aspect_ratio` (def `16:9`) ·
`resolution` (def `720p`) · `seed` · `enable_audio` (def false, sent to every audio-capable model) ·
`loop` (end frame = start frame) · `end_image` (URL/path, A→B transition).

### `asset.remove_background` / `asset.generate_video_audio`

`remove_background`: `image` (path/URL) or `texture_path` · `model` birefnet (def, ~free) \| bria ($0.018) → RGBA PNG `local_image_path`.
`generate_video_audio`: `video` (local mp4/URL) ✓ · `prompt` ✓ · `negative_prompt` · `duration_seconds` 1–30 · `seed` → `local_video_path` (`…_audio.mp4`), $0.001/s.

Batch = **N images × M selected models**. Returns `{ success_count, failure_count, total_cost_cents,
per_model[], results: [{ model, image_index, success, local_video_path, cost_cents, error? }] }`.
Per-item failures don't abort the batch.

## Cost

Two independent, pre-flight-enforced session caps, both reset on editor restart:

| Pool | Setting | Default |
|---|---|---|
| Images (+ audio) | `AssetGenSessionCreditCap` | 100 credits (1 credit ≈ $0.005) |
| Video | `VideoGenSessionCreditCap` | 500¢ = $5.00 |

Images: `slots × selected_models × credits/model`. A 10-slot set × 3 models ≈ $1–2. Video: the
two-stage pipeline keeps it at ~1¢ until you commit; each committed clip is 20–140¢.

Trust the **`credits_spent` / `total_cost_cents` in the response**, not hand-math.

## Recipes

Read on demand when cutting the generated masters to spec:

| File | Content |
|---|---|
| `recipes.md` | ffmpeg/sips: exact centre crop, srcset ladder, one-master-many-aspects, poster frame, seamless loop (tail→head crossfade), unconditional audio strip, low-bitrate preview, contact sheet, HTML preview page, verification assertions |

## Related

- `unreal-asset-gen` — same namespace, 3D / rigging / UE-import path; full prompt-authoring guidance
- `shovel_get_async_job({ job_id })` — poll any async job
- `python_query` — the only way to change a model mask in-session
