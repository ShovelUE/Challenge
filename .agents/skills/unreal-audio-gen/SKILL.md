---
name: unreal-audio-gen
description: Use when generating short sound effects, dialogue voiceover, or music tracks from text prompts via external AI providers (ElevenLabs, future Stable Audio / Fish Audio) and importing them into Unreal Engine as USoundWave assets via Shovel MCP. Triggers on generate sfx, sound effect, gunshot, footsteps, UI sound, ambient loop, ElevenLabs SFX; text to speech, TTS, generate voice, NPC dialogue, voiceover, voice acting, ElevenLabs voice, narrator, voice cloning, clone voice, custom voice, reference clip, voice library, list voices, delete voice; generate music, background music, BGM, music loop, soundtrack, score, cinematic music, ElevenLabs music, AI music, stinger.
---

# Unreal Audio Generation (text → SFX, text → voice, text → music + voice library)

**6 Actions** in the `asset` namespace, dispatched via `asset_query({ action, params })`:

| Action | Returns immediately | Final asset / payload |
|--------|--------------------|-----------------------|
| `generate_sfx`   | `job_id`          | `USoundWave` under `/Game/Generated/Audio/` |
| `generate_voice` | `job_id`          | `USoundWave` under `/Game/Generated/Audio/` |
| `generate_music` | `job_id`          | `USoundWave` under `/Game/Generated/Audio/` |
| `clone_voice`    | `job_id`          | new `voice_id` (reusable across many `generate_voice` calls) |
| `list_voices`    | `job_id`          | `{voices, …}` (+ slots/tier on ElevenLabs) |
| `delete_voice`   | `job_id`          | `{status:"deleted"}` — frees one cloned-voice slot |

All 6 actions are async: return `job_id` instantly, vendor HTTP runs background. **Poll `shovel.get_async_job(job_id)`** until `status: "completed"`/`"failed"` — every 1–3 s for SFX/voice/list_voices/delete_voice, 2–5 s for music. (list_voices/delete_voice are async because ElevenLabs HTTP completes on the game thread — a blocking wait would deadlock/freeze the editor.)

> Client-resolved tasks: if a call comes back with no `job_id`/`async_job_id`, your MCP client
> negotiated `io.modelcontextprotocol/tasks` and already polled the task to completion — use the
> result as-is, there is nothing to poll.

## Precondition — Project Settings

Project Settings → Plugins → Shovel → **Audio Generation**:

1. **Enable Audio Generation** → `true`
2. **Active Provider** → `ElevenLabs` (Stable Audio + Fish Audio slots reserved, no providers yet)
3. **ElevenLabs API Key** → `sk_...`. **Free tier rejected** — provider probes `/v1/user/subscription` and refuses `tier == "free"` (ElevenLabs free is non-commercial). Paid plan required.
4. **Session Credit Cap** — per-session ceiling (default 100; shares pool with visual cap)
5. **Default Content Root** → `/Game/Generated/Audio`

Disabled → clear error pointing at Project Settings. Discover: `shovel_discover({ namespace: "asset" })`.

---

## `asset.generate_sfx` — parameters

| Param | Type | Required | Notes |
|-------|------|----------|-------|
| `prompt` | string | yes | Short, concrete description (≤500 chars). |
| `destination` | string | no | `/Game/Generated/Audio` default. |
| `duration_seconds` | number | no | 1–22 clamp, default 5. |
| `loop` | boolean | no | Sets `bLooping=true` on the imported `USoundWave`. **No zero-crossing crossfade applied** — seam may click. |
| `sample_rate_hz` | int | no | 22050 \| 44100 (default) \| 48000. |

### Prompt guidance — SFX

Short, concrete, foley-style. Name source object/action, surface/medium, 1-2 qualifiers.

**Good**: `wet stone footsteps, medium pace`, `sci-fi door slide with hydraulic hiss`, `glass shatter on tile floor`, `medieval sword unsheathe`, `metallic UI confirm tick, short and crisp`.

**Bad**: `cool fight sound`, `something for the menu`, `epic action`.

**Returns**: `{ asset_path, sample_rate, num_channels, bits_per_sample, duration_seconds, size_bytes, vendor, prompt, local_audio_path, credits_spent }`

---

## `asset.generate_voice` — parameters

| Param | Type | Required | Notes |
|-------|------|----------|-------|
| `text` | string | yes | Dialogue line to speak (≤5000 chars). Plain text — no SSML in v1. |
| `voice_id` | string | yes | Either a built-in voice id (e.g. `21m00Tcm4TlvDq8ikWAM` for Adam) or one returned by `clone_voice`. Enumerate via `list_voices`. |
| `destination` | string | no | `/Game/Generated/Audio` default. |
| `model_id` | string | no | `eleven_multilingual_v2` (default), or any other ElevenLabs model id. |
| `language` | string | no | Language code hint (`en`, `de`, `fr`, ...). |
| `emotion` | string | no | Optional emotion tag (vendor-specific). |
| `sample_rate_hz` | int | no | 22050 \| 44100 (default) \| 48000. |

### Voice ids

Two routes:

1. **In-editor** — `asset.list_voices` for built-in + cloned. Filter `category: "premade" | "cloned" | "all"`.
2. **Web** — <https://elevenlabs.io/app/voice-lab>; each "Voice ID" is the 20-char string. Built-in like `21m00Tcm4TlvDq8ikWAM` (Adam) works without setup.

**Reference-clip cloning** via `asset.clone_voice` (see below). Gated by `Voice Cloning Consent` setting — confirm rights first.

**Returns**: `{ asset_path, sample_rate, num_channels, bits_per_sample, duration_seconds, size_bytes, vendor, voice_id, text, local_audio_path, credits_spent }`

---

## Voice cloning — `clone_voice` + `list_voices` + `delete_voice`

ElevenLabs IVC uploads 1–25 reference clips, returns stable `voice_id` reusable across `generate_voice` calls — clone once, generate many. Slot limits per tier: Free=3, Starter=10, Creator=30, Pro=160.

### Typical sequence

```jsonc
// 1) Discover what's already uploaded (avoid wasting a slot)
asset.list_voices({ category: "cloned" })
// → { job_id, status:"queued" }, poll get_async_job
// → on completion: { voices: [{voice_id, name, category, labels, ...}], count, has_more }

// 2) Clone a new voice from a 1–3 minute reference clip
asset.clone_voice({
  name: "NarratorVO",
  local_audio_path: "/path/to/sample.wav",     // or local_audio_paths: ["a.wav","b.wav"]
  description: "Mid-range male narrator, calm",
  labels: { "accent": "british", "gender": "male", "age": "adult" }
})
// → returns { job_id, status:"queued" }, poll get_async_job
// → on completion: { voice_id, name, requires_verification, vendor }

// 3) Use the cloned voice_id with generate_voice (reuse across many lines)
asset.generate_voice({ text: "The keep stands silent…", voice_id: "<from step 2>" })

// 4) Free a slot when no longer needed
asset.delete_voice({ voice_id: "<from step 2>" })
// → { job_id, status:"queued" }, poll get_async_job
// → on completion: { status: "deleted", voice_id, vendor }
```

### `clone_voice` parameters

| Param | Type | Required | Notes |
|-------|------|----------|-------|
| `name` | string | yes | Dashboard label and your reuse handle. |
| `local_audio_path` | string | one of | Single absolute path. |
| `local_audio_paths` | array | one of | 1–25 absolute paths. |
| `description` | string | no | Free-text. |
| `labels` | object | no | String-to-string, e.g. `{"accent":"british","gender":"female","age":"adult"}`. |
| `remove_background_noise` | boolean | no | Vendor-side audio isolation before training (default false). |

Reference clip guidance: combined 1–3 min, mono, –23 to –18 dB RMS. Formats: `.wav`/`.mp3`/`.m4a`/`.flac`/`.ogg`/`.webm`.

### Gating

`clone_voice` needs **both** `Enable Audio Generation` AND `Voice Cloning Consent` in Project Settings. Consent off → clear error.

### Errors

- `voice_limit_reached` → "Voice slot quota reached… free via asset.delete_voice." Call `list_voices {category:"cloned"}` then `delete_voice` on oldest. Pre-flight catches this *before* upload (progress 0.02, slot counts populated).
- `can_not_use_instant_voice_cloning` → **3 causes**: (1) Free/Pay-as-you-go tier (IVC needs Starter+ at $6/mo — https://elevenlabs.io/app/subscription/creative; PAYG returns `can_use_instant_voice_cloning=false` like Free); (2) restricted-scope API key (re-issue with `Voices: Create` at https://elevenlabs.io/app/settings/api-keys); (3) dashboard verification gate (https://elevenlabs.io/app/voice-library "Add Voice" modal surfaces blocker). Pre-2025 "Profile → Voice Cloning" toggle is gone.
- File not found / unreadable → check path; absolute is safest.

### Pre-flight + slot accounting

`clone_voice` runs IVC entitlement check **before** upload — sub-1s refusal at progress 0.02 instead of 15 MB POST erroring at 0.40. Shares `/v1/user/subscription` cache with paid-tier probe.

`list_voices` job result carries two extra top-level fields (ElevenLabs only):

```jsonc
{
  "voices": [...],
  "slots":  { "limit": 10, "used": 4, "remaining": 6 },
  "tier":   "starter"
}
```

Use these to decide deletion of stale clone before `clone_voice` — no separate subscription roundtrip.

### `list_voices` parameters

| Param | Type | Required | Notes |
|-------|------|----------|-------|
| `category` | string | no | `all` (default) \| `premade` \| `cloned`. |
| `search` | string | no | Name substring (vendor-side filter). |
| `page_size` | int | no | 1–100, default 100. |
| `next_page_token` | string | no | Pagination cursor. |

Returns `job_id`; poll `get_async_job`. Completed result: `{ voices: [{voice_id, name, category, description, labels, preview_url, is_owner}], count, has_more, next_page_token, vendor }` (+ `slots`/`tier` on ElevenLabs).

### `delete_voice` parameters

| Param | Type | Required | Notes |
|-------|------|----------|-------|
| `voice_id` | string | yes | Must be a voice you own. Built-in (premade) voices cannot be deleted and the action refuses with a clear error.|

Returns `job_id`; poll `get_async_job`. Completed result: `{ status:"deleted", voice_id, vendor }`.

---

## `asset.generate_music` — parameters

| Param | Type | Required | Notes |
|-------|------|----------|-------|
| `prompt` | string | yes | Genre / mood / instrumentation / tempo keywords (≤800 chars). |
| `destination` | string | no | `/Game/Generated/Audio` default. |
| `duration_seconds` | number | no | 3–300 clamp, default 30. **Per-second pricing — long tracks cost materially more.** |
| `loop` | boolean | no | Sets `bLooping=true`. **NOT crossfaded** — seam will click. |
| `composition_plan` | string | no | Optional ElevenLabs composition-plan JSON for section-level control. |
| `sample_rate_hz` | int | no | 22050 \| 44100 (default) \| 48000. |

### Prompt guidance — music

Order: genre → mood → instrumentation → tempo. Sub-style anchors and named-influence refs help.

**Good**: `cinematic orchestral, hopeful, soaring strings + brass + timpani, 120 BPM, builds to a climax`, `lo-fi hip-hop, mellow, dusty piano + vinyl crackle, 75 BPM, late-night study vibe`, `dark synthwave stinger, 8 seconds, aggressive arpeggio drop`.

**Bad**: `cool boss music`, `epic`, `something atmospheric`.

**Returns**: `{ asset_path, sample_rate, num_channels, bits_per_sample, duration_seconds, size_bytes, vendor, prompt, loop_points_clean, local_audio_path, credits_spent }`

---

## Cost & failure semantics

- **Every successful call spends real credits**. Shared session cap enforced **before** HTTP — over-cap fails fast with running total.
- **Failures surface vendor error verbatim** in job's `error`. No silent retries.
- **Music is spendiest** — per-second billing. 5-min track ≈ 10× cost of 30s.
- **Free-tier rejection** — provider probes `/v1/user/subscription` on first call per session. Free tier refused before generation, no credits spent. Upgrade to Starter+.
- **Editor-only** — `USoundFactory` is `WITH_EDITOR`-gated. Cooked builds fail w/ clear message.

## Output-format guarantees

Provider requests `pcm_44100`, wraps in 44-byte RIFF/WAV before `ui.import_sound_from_bytes`. WAV over MP3 for deterministic bytes (same PCM in → same `.uasset` out for diff regression). MP3 imports go via "externally-sourced audio" path below:
- SFX + Voice: 16-bit mono WAV at 44.1 kHz
- Music: 16-bit stereo WAV at 44.1 kHz

Different runtime sample rate? Resample on cook via project audio settings.

## Loop seams

ElevenLabs Music does NOT guarantee zero-crossing loops. v1 sets `bLooping=true` but does NOT crossfade. Click on percussive seams; ambient pads mask it. Crossfade-on-import not yet implemented.

## Tier gating & `output_format`

ElevenLabs gates `pcm_*` to **Pro+**; Free/Starter/Creator/PAYG only consume `mp3_*`. Wrong one → HTTP 403 `output_format_not_allowed`. Provider derives `output_format` from `(sample_rate_hz, account tier)`:

| Tier (cached from `/v1/user/subscription`) | Default for `sample_rate_hz=22050` | `=44100` | `=48000` |
|---|---|---|---|
| Free / Starter / Creator / Pay-as-you-go | `mp3_22050_32` | `mp3_44100_128` | `mp3_44100_128` (rounded — ElevenLabs has no 48 kHz MP3) |
| Pro / Scale / Business / Enterprise | `pcm_22050` | `pcm_44100` | `pcm_48000` |

Job result `format_hint` (`mp3`/`wav`) and on-disk `LocalAudioPath` extension match actual bytes — `ui.import_sound_from_bytes` auto-routes to correct USoundFactory branch.

### `output_format` override

Pass `output_format` (string) on any `generate_*` to bypass:

- `mp3_44100_192` — Creator+ richer narration (vs 128 kbps default)
- `pcm_48000` — Pro+ lossless 48 kHz
- `ulaw_8000` — Pro+ telephony/VOIP

HTTP 403 verbatim if tier doesn't allow — vendor message surfaced via `MapElevenError`.

## Importing externally-sourced audio

Already-have-a-file path — no Python conversion needed:

| Source | Action | Notes |
|---|---|---|
| Local file (WAV/MP3/OGG/FLAC) | `ui.import_sound_from_bytes` | Read bytes, base64-encode, pass `format_hint`. Returns `asset_path`, `format`, `sample_rate`, `num_channels`, `duration_seconds`. |
| Direct URL (WAV/MP3/OGG/FLAC) | `import.from_url` | Marketplace-aware (Sketchfab/PolyHaven/AmbientCG). Audio URLs auto-route via `ui.import_sound_from_bytes`; returns `route: "generic_url_audio"`. |

**Formats:** WAV/MP3/OGG/FLAC. WAV always works; MP3 depends on engine per-platform codec (UE 5.x desktop ships it). M4A/AAC NOT supported — pre-convert: `ffmpeg -i in.m4a out.wav`.

**MP3-on-codecless-build:** rare on desktop, common on stripped console builds — error string says so explicitly, points at WAV/OGG/FLAC fallbacks.

## Related

- `shovel.get_async_job({ job_id })` — poll any async job
- `ui.import_sound_from_bytes` — underlying primitive (wav/mp3/ogg/flac)
- `import.from_url` — direct audio URL; same factory + format support
- `unreal-asset-gen` — visual sibling (text→image, text→animated-3D via Meshy)
