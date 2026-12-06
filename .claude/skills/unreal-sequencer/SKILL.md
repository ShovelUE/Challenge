---
name: unreal-sequencer
description: Use when authoring cinematics via Shovel MCP — level sequences, actor bindings, transform/visibility/camera-cut tracks, keyframes, playback control, and Movie Render Pipeline output. Triggers on level sequence, cinematic, sequencer, keyframe, camera cut, track, render, MRP.
---

# Unreal Sequencer Workflows

**14 actions** via `sequencer_query()`. Discover: `shovel_discover({ namespace: "sequencer" })`.

## Key Parameters

- `sequence_path` — Level Sequence asset (e.g. `/Game/Cinematics/MySeq`, no `.uasset`)
- `path` + `name` — destination folder + asset name when creating
- `actor_name` — level actor label (from outliner)
- `camera_name` — `ACineCameraActor` or `ACameraActor` label
- `time` — **seconds** (float) for keyframes and camera cuts
- `frame` — **display-rate frames** (int) for scrubbing

## Action Reference

### Creation & Binding (4)
| Action | Key Params | Purpose |
|--------|-----------|---------|
| `create_sequence` | `name`, `path`, `duration?` (sec, default 5.0), `camera_name?` | Create Level Sequence; optionally spawn+bind a CineCameraActor |
| `add_binding` | `sequence_path`, `actor_name` | Bind a level actor as possessable; idempotent |
| `add_track` | `sequence_path`, `actor_name`, `track_type` (`transform` \| `visibility` \| `camera_cut`) | Add per-binding track or master track (camera_cut is always master) |
| `open_sequence` | `sequence_path`, `lock_camera_cut`? | Open in Sequencer editor — **required before play/pause/stop/scrub**. `lock_camera_cut:true` = viewport looks through cut camera (false unlocks). Returns `camera_cut_locked` |
| `close_sequence` | — | Close current sequence (restores viewport camera). `closed:false` if none open |

### Keyframing (2)
| Action | Key Params | Purpose |
|--------|-----------|---------|
| `add_keyframe` | `sequence_path`, `actor_name`, `time` (sec) | Snapshot actor's **current** world transform; auto-creates track/section if missing |
| `add_camera_cut` | `sequence_path`, `camera_name`, `time` (sec) | Add camera cut; auto-creates binding + master track |

### Inspection (2)
| Action | Key Params | Purpose |
|--------|-----------|---------|
| `get_info` | `sequence_path` | Metadata: frame rate, tick resolution, display rate, playback range, bindings, master tracks |
| `get_playback_position` | — | Current frame + play status of the open sequence |

### Playback (4)
All require a sequence opened via `open_sequence`; editor-only, no standalone game playback. The level viewport follows camera cuts only with `lock_camera_cut:true` (on `open_sequence` or `play`; else captures show the editor camera). The Sequencer tab halves the viewport — `close_sequence` before `capture_viewport`; render final shots with `render_sequence`.

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `play` | `lock_camera_cut`? | Start playback; optional camera-cut lock first. Returns `camera_cut_locked` |
| `pause` | — | Pause |
| `stop` | — | Stop and rewind to start |
| `set_playback_position` | `frame` (int, display-rate) | Scrub playhead |

### Rendering (1)
| Action | Key Params | Purpose |
|--------|-----------|---------|
| `render_sequence` | `sequence_path`, `output_directory` (absolute fs path), `resolution_x`, `resolution_y`; opt `start_frame`/`end_frame` (display-rate frames, end **exclusive**; missing bound = playback range), `format` png\|exr\|jpg\|bmp (def png), `spatial_samples`/`temporal_samples` (AA, >=1; temporal = motion blur quality), `include_ui` (UI Renderer pass = separate overlay layer), `file_name_format` (def `{sequence_name}.{frame_number}`; MRP auto-appends missing frame/pass tokens), `console_variables` `{cvar: number}`, `frame_rate` (24, 29.97 or `"30000/1001"`), `motion_blur` (false=off, true=180°, or shutter angle deg 0-360), `exposure` (manual exposure comp, EV -15..15), `depth_of_field` (false=DOF off) | **Async**; returns `async_job_id` + `settings` echo (+ `warnings`) — poll `shovel_get_async_job`; `progress` 0-1 + message `Rendering n/m frames (x%)`; result has `frames_total`, `settings`. Bad opt param → sync error, nothing launched. MRP (PIE executor). Serial: one render at a time. |

> Client-resolved tasks: if a call comes back with no `job_id`/`async_job_id`, your MCP client
> negotiated `io.modelcontextprotocol/tasks` and already polled the task to completion — use the
> result as-is, there is nothing to poll.

## Common Workflows

### A. Basic cinematic with keyframed actor
```js
// 1. Create sequence with a camera
sequencer_query({ action: "create_sequence", params: {
  name: "Shot_A", path: "/Game/Cinematics", duration: 10.0, camera_name: "MainCamera"
}})

// 2. Bind existing actor and add transform track
sequencer_query({ action: "add_binding", params: { sequence_path: "/Game/Cinematics/Shot_A", actor_name: "Hero" } })
sequencer_query({ action: "add_track",   params: { sequence_path: "/Game/Cinematics/Shot_A", actor_name: "Hero", track_type: "transform" } })

// 3. Position Hero in editor, then keyframe at t=0
sequencer_query({ action: "add_keyframe", params: { sequence_path: "/Game/Cinematics/Shot_A", actor_name: "Hero", time: 0.0 } })

// 4. Move Hero, keyframe at t=5
sequencer_query({ action: "add_keyframe", params: { sequence_path: "/Game/Cinematics/Shot_A", actor_name: "Hero", time: 5.0 } })

// 5. Open + preview
sequencer_query({ action: "open_sequence", params: { sequence_path: "/Game/Cinematics/Shot_A" } })
sequencer_query({ action: "play", params: {} })
```

### B. Multi-camera cuts
```js
sequencer_query({ action: "create_sequence", params: { name: "MultiCam", path: "/Game/Cinematics", duration: 15.0 } })
sequencer_query({ action: "add_track", params: { sequence_path: "/Game/Cinematics/MultiCam", actor_name: "unused", track_type: "camera_cut" } })
sequencer_query({ action: "add_camera_cut", params: { sequence_path: "/Game/Cinematics/MultiCam", camera_name: "CamWide",  time: 0.0 } })
sequencer_query({ action: "add_camera_cut", params: { sequence_path: "/Game/Cinematics/MultiCam", camera_name: "CamClose", time: 7.5 } })
sequencer_query({ action: "get_info", params: { sequence_path: "/Game/Cinematics/MultiCam" } })
```

### C. Render image sequence (async)
```js
const job = sequencer_query({ action: "render_sequence", params: {
  sequence_path:    "/Game/Cinematics/Shot_A",
  output_directory: "/Users/daniel/renders/shotA",
  resolution_x: 1920, resolution_y: 1080,
  // optional:
  start_frame: 0, end_frame: 48,            // [0,48) → 48 frames
  format: "jpg",                             // png | exr | jpg | bmp
  spatial_samples: 1, temporal_samples: 8,   // motion blur quality
  console_variables: { "r.MotionBlurQuality": 4 },
  include_ui: false,
  motion_blur: 90,                           // shutter angle deg; false = off
  exposure: -1.5,                            // manual exposure, EV comp
  depth_of_field: false                      // → r.DepthOfFieldQuality 0
}})
// job.settings echoes what was applied; job.warnings e.g. unknown cvar / range past playback range
shovel_get_async_job({ job_id: job.async_job_id })
// status: "Running" (progress 0-1, message "Rendering 12/48 frames (25%)") → "Completed" (result.output_directory, frames_total, settings) or "Failed"
```

### D. Inspect + scrub existing sequence
```js
sequencer_query({ action: "get_info", params: { sequence_path: "/Game/Cinematics/Existing" } })
sequencer_query({ action: "open_sequence", params: { sequence_path: "/Game/Cinematics/Existing" } })
sequencer_query({ action: "set_playback_position", params: { frame: 120 } })
sequencer_query({ action: "get_playback_position", params: {} })
```

## Gotchas

- **Seconds vs frames**: `add_keyframe`/`add_camera_cut` take **seconds** (float); `set_playback_position`/`get_playback_position` use **display-rate frames** (int).
- **Playback needs `open_sequence` first** — `play`/`pause`/`stop`/`set_playback_position`/`get_playback_position` check `GetCurrentLevelSequence()`. Editor-only; not in running game.
- **`render_sequence` is serial** — Movie Render Pipeline allows one render at a time. Concurrent request fails cleanly. Poll via `shovel_get_async_job`.
- **`render_sequence` range**: `end_frame` exclusive, display-rate frames (same units as `get_playback_position`), even when `frame_rate` overrides output rate. `end_frame <= start_frame` → sync error.
- **`include_ui`** adds MRP's UI Renderer pass → widgets land in a separate overlay image per frame (render-pass name appended to filename), not composited into the main frames.
- **`motion_blur`/`exposure`** = transient unbound top-priority PostProcessVolume spawned in the render (PIE) world only — editor level untouched. MRQ reads shutter angle from post-process MotionBlurAmount; a camera whose own PP overrides MotionBlurAmount/exposure still wins. `exposure` forces Manual metering (physical camera exposure still applies). Echo: `settings.motion_blur`+`shutter_angle`, `exposure_method:"manual"`+`exposure`, `depth_of_field` (false also shows `console_variables["r.DepthOfFieldQuality"]:0`). Wrong type/out of range → sync error.
- **exr** writes linear HDR (no tonemapped look in plain viewers); jpg is 8-bit lossy and MRP names the files `*.jpeg`.
- **`add_keyframe` snapshots current world transform** — move/rotate actor in-editor before calling. Cubic interp on 9 channels (loc/rot/scale).
- **`camera_cut` is always master** — `add_track` with `track_type: "camera_cut"` ignores `actor_name`. `add_camera_cut` auto-creates binding + master track.
- **`add_binding` is idempotent** — returns existing binding if one exists.
- **Asset paths**: UE content format no `.uasset` (`/Game/Cinematics/MySeq`). Loader auto-appends `.ObjectName`.
- **`render_sequence` output** = absolute fs path, not UE content path.
- **Camera type**: `add_camera_cut` expects `ACineCameraActor`/`ACameraActor`; others error.
- **`duration`**: seconds → playback range. Frame rate defaults ~24fps — check `get_info` → `display_rate` before frame-based scrubbing.
