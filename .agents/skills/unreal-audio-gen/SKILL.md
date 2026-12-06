---
name: unreal-audio-gen
description: Use when generating short sound effects, dialogue voiceover, multi-speaker dialogue scenes, music tracks, designed voices, voice conversion or music stems from text/audio via external AI providers (ElevenLabs, future Stable Audio / Fish Audio) and importing them into Unreal Engine as USoundWave assets via Shovel MCP. Triggers on generate sfx, sound effect, gunshot, footsteps, UI sound, ambient loop, seamless loop, ElevenLabs SFX; text to speech, TTS, generate voice, NPC dialogue, voiceover, voice acting, lip-sync timings, subtitles timing, word timestamps, ElevenLabs voice, narrator, multi-speaker dialogue, conversation scene, audio tags, eleven_v3, voice design, design a voice, voice from description, voice cloning, clone voice, custom voice, reference clip, voice changer, speech to speech, re-voice, voice library, list voices, delete voice; generate music, background music, BGM, music loop, soundtrack, score, cinematic music, ElevenLabs music, AI music, stinger, instrumental, stem separation, split stems, vocals removal.
---

# Unreal Audio Generation (text → SFX / voice / dialogue / music, voice design + library, voice changer, stems)

**11 Actions** in the `asset` namespace, dispatched via `asset_query({ action, params })`:

| Action | Final asset / payload |
|--------|-----------------------|
| `generate_sfx`          | `USoundWave` |
| `generate_voice`        | `USoundWave` (+ optional word timings) |
| `generate_dialogue`     | ONE `USoundWave` with several speakers |
| `generate_music`        | `USoundWave` |
| `design_voice`          | ~3 preview `USoundWave`s + `generated_voice_id`s |
| `create_designed_voice` | new `voice_id` from a preview |
| `speech_to_speech`      | `USoundWave` (source performance re-voiced) |
| `separate_music_stems`  | one `USoundWave` per stem |
| `clone_voice`           | new `voice_id` from reference clips |
| `list_voices`           | `{voices, …}` (+ slots/tier on ElevenLabs) |
| `delete_voice`          | `{status:"deleted"}` — frees one voice slot |

All async: return `job_id` instantly. **Poll `shovel.get_async_job(job_id)`** until `completed`/`failed` — every 1–3 s (SFX/voice/list/delete), 2–5 s (music, dialogue, design, STS, stems). list/delete are async because ElevenLabs HTTP completes on the game thread — a blocking wait would freeze the editor.

> Client-resolved tasks: if a call comes back with no `job_id`/`async_job_id`, your MCP client
> negotiated `io.modelcontextprotocol/tasks` and already polled the task to completion — use the
> result as-is, there is nothing to poll.

Every generate result also carries `output_format` (vendor format actually used), `model_id`, and `warnings[]` when something was ignored/fell back (e.g. emotion on a non-v3 model, deprecated model, 403 format fallback).

## Precondition — Project Settings

Project Settings → Plugins → Shovel → **Audio Generation**:

1. **Enable Audio Generation** → `true`
2. **Active Provider** → `ElevenLabs` (Stable Audio + Fish Audio slots reserved, no providers yet)
3. **ElevenLabs API Key** → `sk_...`. **Free tier rejected** — provider probes `/v1/user/subscription` and refuses `tier == "free"` (non-commercial). Paid plan required.
4. **Session Credit Cap** — per-session ceiling (default 5000 audio credits)
5. **Default Content Root** → `/Game/Generated/Audio`

`asset` namespace is HIDDEN (not in `shovel_discover`/`tools/list`) until one of the Enable Asset/Audio/Video Gen settings is on; with audio off but another on → clear error naming the setting. Discover: `shovel_discover({ namespace: "asset" })`.

`destination` everywhere = full package path of the new asset (unique suffix `_1`, `_2` … appended if taken, unless `replace_existing:true` → overwrites an existing SoundWave in place, refs stay valid; result `replaced`). Multi-asset actions append `_Preview1..N` / `_<stem>`.

---

## `asset.generate_sfx`

| Param | Type | Req | Notes |
|-------|------|-----|-------|
| `prompt` | string | yes | Short, concrete (≤500 chars). |
| `vendor` | string | no | `elevenlabs` (default) \| `fal` → MMAudio v2 text-to-audio ($0.001/s, 1–30 s, `negative_prompt` + `seed`; needs fal.ai key, cap = Asset Generation credits). |
| `destination` | string | no | default `/Game/Generated/Audio`. |
| `duration_seconds` | number | no | 0.5–30. **Omit = auto length** (model picks). |
| `loop` | bool | no | Vendor generates a **seamless loop** (`loop`, v3 + v2) AND sets `bLooping`. Use for ambiences/engine hums. |
| `prompt_influence` | number | no | 0–1 (default 0.3). Higher = more literal, less variation. |
| `model_id` | string | no | `eleven_text_to_sound_v3` (default) \| `eleven_text_to_sound_v2` (deprecated, removed 2027-03-01 → warning). |
| `sample_rate_hz` / `output_format` | | no | See Output formats. |

Prompt guidance — foley-style: source object/action, surface/medium, 1–2 qualifiers.
**Good**: `wet stone footsteps, medium pace`, `sci-fi door slide with hydraulic hiss`, `glass shatter on tile floor`, `metallic UI confirm tick, short and crisp`. **Bad**: `cool fight sound`, `epic action`.

Returns `{ asset_path, sample_rate, num_channels, bits_per_sample, duration_seconds, size_bytes, vendor, prompt, local_audio_path, credits_spent, output_format, model_id }`.

---

## `asset.generate_voice`

| Param | Type | Req | Notes |
|-------|------|-----|-------|
| `text` | string | yes | Line to speak. Ceiling per model: `eleven_v4` / `eleven_v4_turbo` 100000, `eleven_v3` 5000, `eleven_multilingual_v2` 10000, `eleven_flash_v2_5` 40000 chars. |
| `voice_id` | string | yes | Built-in (e.g. `pNInz6obpgDQGcFmaJgB` Adam, `EXAVITQu4vr4xnSDxMaL` Sarah, `JBFqnCBsd6RMkjVDRZzb` George) or from `clone_voice` / `create_designed_voice`. |
| `model_id` | string | no | `eleven_multilingual_v2` (default) · `eleven_v4` (newest/best, 90+ langs, audio tags; no style/speed/SSML) · `eleven_v4_turbo` (~100 ms) · `eleven_v3` (expressive, audio tags) · `eleven_flash_v2_5` (fast, ~half price). `eleven_turbo_*` deprecated → warning. |
| `emotion` | string | no | **eleven_v3 / eleven_v4 only**: prepended as audio tag (`whispers`, `angry`, `sad`, `excited`, `laughs` → `[whispers] …`). Other models: ignored + warning. You can also write tags inline in `text` with v3/v4. |
| `with_timestamps` | bool | no | Adds `words[] {word,start,end}` (seconds) + `alignment_path` (raw char alignment JSON) — lip-sync / subtitles. |
| `voice_settings` | object | no | `{stability 0–1, similarity_boost 0–1, style 0–1, speed 0.7–1.2, use_speaker_boost}`. Omit = voice's stored settings. |
| `seed` | int | no | Mostly-deterministic reruns. |
| `previous_text` / `next_text` | string | no | Surrounding lines (not voiced) → consistent prosody when a speech is split into many assets. |
| `language` | string | no | ISO 639-1 hint. |
| `destination`, `sample_rate_hz`, `output_format` | | no | |

Voice ids: `asset.list_voices` (filters below) or <https://elevenlabs.io/app/voice-library>. Note: the legacy id `21m00Tcm4TlvDq8ikWAM` ("Rachel") is no longer a default voice.

Returns `{ asset_path, …, voice_id, text, local_audio_path, credits_spent, output_format, model_id, warnings?, words?, alignment_path? }`.

---

## `asset.generate_dialogue` — multi-speaker scene as ONE clip

ElevenLabs text-to-dialogue (`eleven_v3`): natural turn-taking, interruptions, audio tags. For one asset per line use `generate_voice` per line (+ `previous_text`/`next_text`).

| Param | Type | Req | Notes |
|-------|------|-----|-------|
| `inputs` | array | yes | `[{"text":"[whispers] Did you hear that?","voice_id":"…"}, {"text":"Stay behind me.","voice_id":"…"}]`. ≤10 unique voices, ≤2000 chars total. |
| `model_id` | string | no | `eleven_v3` default. |
| `stability` | number | no | 0–1; lower = more expressive. |
| `seed`, `language`, `destination`, `sample_rate_hz`, `output_format` | | no | |

Returns `{ asset_path, …, lines, local_audio_path, credits_spent, output_format, model_id }`.

---

## Voice design — `design_voice` → `create_designed_voice`

Make a new voice from a description (no reference audio, no cloning consent).

```jsonc
asset.design_voice({ description: "gravelly old sea captain, thick Irish accent, slow and warm", destination: "/Game/Audio/VO/Captain" })
// → previews: [{ asset_path: ".../Captain_Preview1", generated_voice_id, local_audio_path }, ...×3], preview_text
// audition the preview assets, then:
asset.create_designed_voice({ generated_voice_id: "<chosen>", name: "Captain", description: "<same description>" })
// → { voice_id }  (uses one voice slot; free via delete_voice)
```

`design_voice` params: `description` (req, 20–1000 chars), `text` (preview line 100–1000 chars; omit = auto), `model_id` (`eleven_multilingual_ttv_v2` | `eleven_ttv_v3`), `loudness` (-1..1), `guidance_scale` (default 5; high = artificial), `enhance` (bool, expand short descriptions), `seed`, `destination`, `sample_rate_hz`, `output_format`.
`create_designed_voice` params: `generated_voice_id`, `name`, `description` (all req), `labels` (object).

---

## `asset.speech_to_speech` — voice changer (`POST /v1/voice-changer/{voice_id}`)

Re-voice a recorded performance in a target voice, keeping timing/emotion. Only convert performances you have rights to.

| Param | Type | Req | Notes |
|-------|------|-----|-------|
| `voice_id` | string | yes | Target voice. |
| `source_audio_path` | string | one of | Absolute local file (.wav/.mp3/.flac/.ogg/.m4a). |
| `source_sound` | string | one of | Imported `USoundWave` object path — its source PCM is exported to a temp WAV. |
| `model_id` | string | no | `eleven_multilingual_sts_v2` (default) \| `eleven_english_sts_v2`. |
| `remove_background_noise` | bool | no | Isolate voice first. |
| `voice_settings`, `seed`, `destination`, `sample_rate_hz`, `output_format` | | no | |

---

## `asset.separate_music_stems`

Split a mixed track → one `USoundWave` per stem (`<destination>_<stem>`).

| Param | Type | Req | Notes |
|-------|------|-----|-------|
| `source_audio_path` / `source_sound` | string | one of | As above; min 1 s. |
| `variation` | string | no | `six_stems_v1` (default, 6 stems — vocals, drums, bass, …; names come from the vendor zip) \| `two_stems_v1` (vocals + instrumental — e.g. instrumental bed from a generated song). |
| `destination`, `sample_rate_hz`, `output_format` | | no | Default lossless PCM when source layout known (WAV / `source_sound`), else MP3. |

Returns `{ stems: [{stem, asset_path, local_audio_path, …}], output_format, credits_spent }`.

---

## Voice cloning — `clone_voice` + `list_voices` + `delete_voice`

ElevenLabs IVC uploads 1–25 reference clips, returns stable `voice_id` reusable across `generate_voice` calls — clone once, generate many. Slot limits per tier: Free=3, Starter=10, Creator=30, Pro=160 (designed voices use slots too).

```jsonc
asset.list_voices({ category: "cloned" })          // avoid wasting a slot
asset.clone_voice({ name: "NarratorVO", local_audio_path: "/path/to/sample.wav",   // or local_audio_paths: [...]
                    description: "Mid-range male narrator, calm", labels: { accent: "british", gender: "male" } })
// → { voice_id, name, requires_verification, vendor }
asset.generate_voice({ text: "The keep stands silent…", voice_id: "<voice_id>" })
asset.delete_voice({ voice_id: "<voice_id>" })     // free the slot
```

`clone_voice` params: `name` (req), `local_audio_path` | `local_audio_paths` (1–25), `description`, `labels`, `remove_background_noise`. Reference clips: 1–3 min combined, mono, –23 to –18 dB RMS; `.wav/.mp3/.m4a/.flac/.ogg/.webm`.

**Gating**: needs `Enable Audio Generation` AND `Voice Cloning Consent`.

**Errors**
- `voice_limit_reached` → delete an old voice (`list_voices {category:"cloned"}` → `delete_voice`). Pre-flight catches this before upload (progress 0.02).
- `can_not_use_instant_voice_cloning` → (1) Free/Pay-as-you-go tier (IVC needs Starter+, https://elevenlabs.io/app/subscription/creative); (2) API key lacks `Voices: Create` scope (https://elevenlabs.io/app/settings/api-keys); (3) dashboard verification gate (https://elevenlabs.io/app/voice-library "Add Voice" surfaces it).

`list_voices` params:

| Param | Notes |
|-------|-------|
| `category` | `all` (default) \| `premade` \| `cloned` \| `generated` (designed) \| `professional` |
| `search` | name / description / labels |
| `voice_type` | `personal` \| `community` \| `default` \| `workspace` \| `non-default` \| `non-community` \| `saved` |
| `gender` / `age` / `accent` / `language` | label filters, e.g. `male`, `old`, `british`, `en` |
| `sort` | `name` \| `created_at_unix` |
| `page_size` (1–100, default 100), `next_page_token` | pagination |

Completed result: `{ voices: [{voice_id, name, category, description, labels, preview_url, is_owner}], count, has_more, next_page_token, vendor, slots:{limit,used,remaining}, tier }`.

`delete_voice` params: `voice_id` (must be yours; premade refused).

---

## `asset.generate_music`

| Param | Type | Req | Notes |
|-------|------|-----|-------|
| `prompt` | string | yes | Genre → mood → instrumentation → tempo (≤800 chars). |
| `duration_seconds` | number | no | 3–600, default 30. **Per-second pricing.** >120 s returns MP3 48 kHz (keeps import small). |
| `model_id` | string | no | `music_v2_5` (default) \| `music_v2`. `music_v1` deprecated (removed 2027-01-31 → warning). `composition_plan` shape: v2/v2_5 `{chunks:[{text,duration_ms,positive_styles,negative_styles}]}`, v1 `{positive_global_styles,negative_global_styles,sections:[…]}`. |
| `force_instrumental` | bool | no | Guarantee no vocals. |
| `composition_plan` | string | no | ElevenLabs composition-plan JSON (section-level control). **Replaces the prompt** — prompt/duration/force_instrumental ignored. |
| `seed` | int | no | composition_plan mode only. |
| `loop` | bool | no | Sets `bLooping`. **NOT crossfaded** — seam may click. |
| `destination`, `sample_rate_hz`, `output_format` | | no | |

**Good**: `cinematic orchestral, hopeful, soaring strings + brass + timpani, 120 BPM, builds to a climax`, `lo-fi hip-hop, mellow, dusty piano + vinyl crackle, 75 BPM`. **Bad**: `cool boss music`, `epic`.

Returns `{ asset_path, …, prompt, duration_seconds, loop_points_clean, local_audio_path, credits_spent, output_format, model_id }`.

Need an instrumental of a vocal track? `separate_music_stems { variation: "two_stems_v1" }`.

---

## Output formats (`sample_rate_hz`, `output_format`)

Default is **lossless**: `wav_<rate>` where the endpoint has WAV (voice, dialogue, STS), else raw `pcm_<rate>` wrapped into a RIFF/WAV here (SFX mono, music stereo). Rates: 16000 | 22050 | 24000 | 32000 | 44100 (default) | 48000.

Tier gating (verified live 2026-09): ElevenLabs gates **only 44.1 kHz** PCM/WAV to **Pro+**. Starter/Creator requesting 44100 get **48 kHz** lossless instead; any other rate is served as asked. MP3 192 kbps needs Creator+.

`output_format` override (any generate action) bypasses the pick: e.g. `mp3_44100_192`, `mp3_48000_192` (music), `wav_48000`, `pcm_24000`, `pcm_44100` (Pro+). An **auto-picked** format refused with 403 `output_format_not_allowed` is retried once as `mp3_44100_128` (+ warning); an explicit override that's refused fails with the vendor message. µ-law/a-law/opus can't be imported (bytes still in `local_audio_path`).

Imported `format`/`LocalAudioPath` extension always match the real bytes (`wav`/`mp3`).

## Cost & failure semantics

- **Every successful call spends real credits.** Session cap checked **before** HTTP with a conservative estimate; `credits_spent` is the vendor's actual `character-cost` when returned.
- Rough costs: TTS ≈ 1 credit/char (flash ½, cloned up to 2×); SFX per second (auto ≈ flat); music ≈ 35/s; STS + stems per minute of source; design ≈ preview text × 3.
- **Errors surface humanised vendor messages** (`detail.status` mapped, 422 validation `msg` shown). No silent retries except the single 403-format fallback.
- **Free-tier rejection** before any generation.
- **Editor-only** — `USoundFactory` is `WITH_EDITOR`-gated.

## Loop seams

Music: ElevenLabs does NOT guarantee zero-crossing loops; `loop` only sets `bLooping`, no crossfade (percussive seams click, pads mask it). SFX: `loop:true` asks the model for a seamless loop — prefer it for ambiences.

## Importing externally-sourced audio

| Source | Action | Notes |
|---|---|---|
| Local file (WAV/MP3/OGG/FLAC) | `ui.import_sound_from_bytes` | base64 bytes + `format_hint`, `replace_existing`? (default false = unique suffix; true = re-import in place, errors if the name holds a non-SoundWave). Returns `asset_path`, `replaced`, `format`, `sample_rate`, `num_channels`, `duration_seconds`. |
| Direct URL (WAV/MP3/OGG/FLAC) | `import.from_url` | Audio URLs route via `ui.import_sound_from_bytes`; `route: "generic_url_audio"`; `replace_existing`? forwarded. |

WAV always works; MP3 depends on the engine codec (UE 5.x desktop ships it). M4A/AAC NOT supported — `ffmpeg -i in.m4a out.wav`.

## Related

- `shovel.get_async_job({ job_id })` — poll any async job
- `ui.import_sound_from_bytes` — underlying primitive (wav/mp3/ogg/flac)
- `unreal-asset-gen` — visual sibling (text→image, text→3D, video)
