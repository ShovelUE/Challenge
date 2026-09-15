---
name: unreal-sequencer
description: Use when authoring cinematics via Shovel MCP — level sequences, actor bindings, transform/visibility/camera-cut tracks, keyframes, playback control, and Movie Render Pipeline output. Triggers on level sequence, cinematic, sequencer, keyframe, camera cut, track, render, MRP.
---

# Unreal Sequencer Workflows

**13 actions** via `sequencer_query()`. Discover: `shovel_discover({ namespace: "sequencer" })`.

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
| `open_sequence` | `sequence_path` | Open in Sequencer editor — **required before play/pause/stop/scrub** |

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
All require a sequence opened via `open_sequence`; editor-only, no standalone game playback.

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `play` | — | Start playback |
| `pause` | — | Pause |
| `stop` | — | Stop and rewind to start |
| `set_playback_position` | `frame` (int, display-rate) | Scrub playhead |

### Rendering (1)
| Action | Key Params | Purpose |
|--------|-----------|---------|
| `render_sequence` | `sequence_path`, `output_directory` (absolute fs path), `resolution_x`, `resolution_y` | **Async**; returns `async_job_id` — poll `shovel_get_async_job`. Renders PNG frames via Movie Render Pipeline (PIE executor). Serial: one render at a time. |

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

### C. Render to PNG sequence (async)
```js
const job = sequencer_query({ action: "render_sequence", params: {
  sequence_path:    "/Game/Cinematics/Shot_A",
  output_directory: "/Users/daniel/renders/shotA",
  resolution_x: 1920, resolution_y: 1080
}})
// poll until done
shovel_get_async_job({ job_id: job.async_job_id })
// status: "Running" → "Completed" (result.output_directory) or "Failed" (error)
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
- **`add_keyframe` snapshots current world transform** — move/rotate actor in-editor before calling. Cubic interp on 9 channels (loc/rot/scale).
- **`camera_cut` is always master** — `add_track` with `track_type: "camera_cut"` ignores `actor_name`. `add_camera_cut` auto-creates binding + master track.
- **`add_binding` is idempotent** — returns existing binding if one exists.
- **Asset paths**: UE content format no `.uasset` (`/Game/Cinematics/MySeq`). Loader auto-appends `.ObjectName`.
- **`render_sequence` output** = absolute fs path, not UE content path.
- **Camera type**: `add_camera_cut` expects `ACineCameraActor`/`ACameraActor`; others error.
- **`duration`**: seconds → playback range. Frame rate defaults ~24fps — check `get_info` → `display_rate` before frame-based scrubbing.
