---
name: unreal-verification
description: Use when verifying whether an in-game feature actually works in Unreal via Shovel MCP — assert on typed runtime state (UPROPERTYs, GAS attributes, AI/blackboard, animation vars, UMG widget text+geometry, live spatial queries) instead of screenshotting the viewport and eyeballing it. Covers editor.run_pie_smoke as a functional-test harness (sample_spec sampling + declarative expect assertions), the live-world query path (world:"pie", get_actor_runtime_state, get_live_widget_tree), run_console_command showdebug/stat probes, and when a screenshot is actually the right tool. Triggers on verify, verification, did it work, is it working, check the feature, assert, prove it, confirm behavior, test in game, run_pie_smoke, sample_spec, expect, live widget tree, get_actor_runtime_state, showdebug, screenshot request, show me a screenshot, take screenshots, open in Preview.
---

# In-Game Verification — assert on state, not pixels

**Thesis:** discrete runtime facts (did the ability apply, is the AI aggroed, did the montage blend, is the HUD label showing the right number, did the door open) exist as typed data one MCP call away. A screenshot forces you to *infer* them from a lossy 2D projection — slower (vision) and probabilistic (wrong). Read the state. Reserve pixels for genuinely visual questions (lighting, material look, layout, VFX).

Two failure modes of screenshot verification, both fixed here:
- **Wrong** — vision inference of discrete state. Fix: read the typed value.
- **Slow** — the cost is PIE start/stop, not the capture. Fix: amortize ONE PIE start over MANY assertions with `run_pie_smoke`.

## Verification tiers — try cheapest first

| Tier | Cost | Use for |
|------|------|---------|
| 1. No-PIE reads | ms, no PIE | asset/actor state at edit time: `mesh.get_actor_runtime_state world:"editor"`, `editor.get_actor_uproperties`, `ui.get_widget_tree` (design), `blueprint.*` inspect |
| 2. ONE PIE session, many assertions | one PIE start (~1–3 s) + duration | anything runtime: `run_pie_smoke` with `sample_spec`+`expect`; live queries with `world:"pie"`; `get_live_widget_tree`; GAS/AI snapshots |
| 3. Pixels | PIE start + ~100 ms/frame + your eyes | visual-only: lighting, material, VFX, framing, layout |

Never open PIE to check something Tier 1 answers. Never take a screenshot to check something Tier 2 answers.

## editor.run_pie_smoke — the assertion harness

Async functional-test harness: loads a map (optional; omit `map` for the current level; a `map` that is already open is NOT reloaded unless `force_reload:true` — a real map switch blocks the editor for the whole load, and past 30 s the proxy answers "editor busy, may still be running" instead of the result), starts PIE, advances the REAL frame loop for `duration` s sampling typed state each tick, then auto-completes. Returns `{session_id, started:true}` immediately — poll `editor.poll_pie_smoke({session_id})` for the report; `editor.stop_pie_smoke` force-ends. One session verifies many things at once — batch every assertion you have into it.

### `sample_spec` — what to sample (superset of legacy `sample_vars`)

Array of `{name, source?, root?, path?/attribute?/key?, interval?, required?, retain_json?, reresolve_on_destroy?}`.

- `source` (inferred if omitted): `anim` (AnimInstance var) · `property` (any UPROPERTY, walks `Component.Field` + struct + object hops) · `gas` (attribute) · `blackboard` (BB key). Inference: `attribute`→gas, `key`→blackboard, dotted `path`/`root`→property, else anim.
- `root` grammar: `pawn` (default) · `anim` · `controller` · `player_controller` · `player_pawn` · `player_state` · `game_state` · `game_mode` · `actor:<label-or-name-substr>` · `actor_class:<class-substr>`.
- **Blueprint struct members are addressed by their AUTHORED name** — `path:"Movement.Speed"` where `Movement` is a variable of a UserDefinedStruct. UDS fields carry a `_<index>_<GUID>` suffix on their internal name, so this is the one read editor Python cannot do. Same for `mesh.get_actor_runtime_state`'s `properties` and `blueprint.set_property_at_path`.
- Anim-instance vars are reachable from a non-`anim` root too: `path:"Mesh.AnimScriptInstance.<Var>"` walks the component then the object hop.
- Typed & canonical: bool / number / string(enum name + numeric shadow) / vector / rotator. Address vector parts by selector suffix in `expect`: `vel.x`, `vel.len`; GAS base value: `hp.base`.
- Destroyed root (pawn dies) → latches `unresolved`, `reason:"root_destroyed"` for the rest of the run (fails `sample_ok`; `strict_specs` → error). Respawn tests: `reresolve_on_destroy:true` → re-resolves from the `root` token instead (ticks before respawn hold last value, no latch); for `pawn`/`anim`/`controller`/`player_pawn` also follows re-possession onto a new pawn. `sample_resolution[]` then carries `reresolve_count` (+ `root_lost:true` if still dead at report time).
- `required` defaults **true** for `sample_spec` entries, **false** for legacy `sample_vars` (back-compat).
- The three legacy anim defaults (`GroundSpeed`/`bShouldMove`/`DesiredYawDelta`) are injected ONLY when `sample_vars` is absent AND no `sample_spec` is given. Supplying `sample_spec`, or `sample_vars:[]`, suppresses them — on a pawn with no AnimInstance they latch `unresolved` and clutter `sample_resolution` with entries you never asked for.

Every spec gets a resolution verdict in `sample_resolution[]` — `state: resolved | unresolved`, `read_ok`, `error`, `reason`. An unresolvable/typo'd path **latches unresolved with a concrete error and fails `sample_ok`** — it never silently vanishes (the whole reason this exists). `var_summary` keeps legacy fields (`type`/`min`/`max`/`last`) plus `duty_cycle`/`transitions`/`ever_true`/`first_true_t`/…

Cadence: `sample_interval` (native anim/property, default `0` = every tick) · `dispatch_interval` (gas/blackboard JSON-marshalled, default `0.1` = 10 Hz, held values still time-integrated). `max_samples` caps retained rows (accumulators stay authoritative). `poll_pie_smoke`/`stop_pie_smoke` `report:"compact"` omits the `samples` rows entirely (default `"full"`) — keeps a ~450-sample report inline instead of >80 kB. `resolve_grace_seconds` (default 2) lets late-spawned actors resolve before latching.

### `expect` — declarative assertions (harness is the oracle)

Flat array, implicit AND, one operator per entry. The harness returns pass/fail **plus the violating sample** — not a time series for you to interpret.

| Family | Ops |
|--------|-----|
| Compare | `eq` `neq` `gt` `gte` `lt` `lte` `between` `contains` (+ `tolerance`, `when`: `always`(default)`/ever/never/final/initial`). `between` takes `min`+`max` (or `value:[min,max]`); a row missing both is refused up front. `initial` = the FIRST evaluated sample only |
| Temporal | `becomes_true_within` `becomes_within` `stays_true_for` `stays_within_for` `time_in_state` |
| Structural | `transitions` `rising_edges` `falling_edges` `duty_cycle` `monotonic` `stable` |
| Ordering | `before` `before_or_same` (cross-var first-occurrence, `min_gap`/`max_gap`). `event`/`other_event`: `true` `false` `change` `reaches` (+ `value`/`other_value`). Any other token = reaches that value: `{op:"before",var:"state",event:"Patrol",other_var:"state",other_event:"Chase"}`. `value`/`other_value` alone imply reaches. Numbers match within `tolerance`; enums by name or int; bools by true/false |
| Log | `no_error` |

Per-entry modifiers: `id` (auto `e0`…, echoed in `expectations_failed`) · `severity` (`error` feeds `ok`; `warn` reports only) · `window:{from,to}` (skip settle time) · `describe`.

Report: `expectations[]` (each `{id,op,passed,reason,message,value,value_kind,selector,tolerance,first_violation,observed}`), `expectations_summary:{total,passed,failed,warned}`, `expectations_failed:[ids]`, and four sibling verdicts — `log_ok` · `sample_ok` · `expectations_ok` · `ok` (= all of them AND status complete). A failure `message` always names the actual value, the sample index + timestamp, and accumulator context — actionable without a second poll. `value`/`value_kind`/`selector` echo what was ACTUALLY compared against, so a wrong threshold is visible without re-running.

**Comparison is strict on kind.** The JSON kind of `value` must match the sampled kind:

| Sampled | Compare with | Ops |
|---------|--------------|-----|
| bool | `true`/`false` | `eq` `neq` |
| number, or any `.x/.y/.z/.len/.base` selector | a number | all compare ops |
| string / **enum** | the enumerator NAME as a string (`"MOVE_Walking"`) | `eq` `neq` `contains` |
| enum, ordered | its integer (`2`) — enums carry a numeric shadow | all compare ops |

A pair that can't be evaluated fails with `reason:"type_mismatch"` and a message naming both kinds plus the observed values — it is an authoring fault, not a verdict about the game, and is never reported as `out_of_bounds`/`never_satisfied`.

**Pre-flight refuses the unsatisfiable before PIE starts** (~1 ms): an `expect` var with no matching spec, `seconds > duration`, an ordering op (`gt`/`lt`/…) against a string value, or `contains` against a non-string, return "…can never be satisfied — refusing to start PIE". A typo costs 1 ms, not a wasted 5 s session ending in an unattributable `false`.

Flags: `strict_specs` (unresolved required spec → `status:error`, a harness fault, not just `ok:false`) · `fail_fast` (end as soon as an error-severity expectation is terminally violated).

### `input_events` — drive the pawn IN-session

`[{at_seconds, event:"down"|"up"|"press"|"mouse_move"|"click", key?, button?, x?, y?, hold_ms?, modifiers?, route?}]`, fired against the live PIE from the frame observer.

Key events default `route:"auto"` = game input via the viewport client (reaches Enhanced Input even though the MCP-driven editor is backgrounded) unless the PIE viewport holds Slate focus. `route:"slate"` only for UMG key handling. An `up` releases through its `down`'s route.

**Use this, not external `pie.*` calls, for "drive it then assert it reacted".** The smoke PIE starts and ends inside the session, so an outside call races the observer and a short session finishes inside a single poll.

- **A hold needs separate `down` and `up` events.** They span real frames, so the pawn moves in between. `press` blocks the game thread for `hold_ms` — PIE does not advance at all while it sleeps, so a "2 s hold" moves the pawn exactly nowhere. `press` is for taps only (`hold_ms` clamped ≤500).
- Refused pre-flight: `at_seconds > duration`, unknown `event`, a key event with no `key`, a mouse event with no `x`/`y`.
- A key still down at session end is auto-released.
- Report: `input_events[]` (`fired`, `ok`, `error`) + `input_events_summary`. `fired:false` ("never ran") is distinguishable from `ok:true` but no effect ("ran, game ignored it").

```
input_events: [ {at_seconds:1.0, event:"down", key:"W"},
                {at_seconds:3.0, event:"up",   key:"W"} ],
expect: [ {op:"gt", var:"spd.len", value:50, when:"ever"} ]
```

### The session clock — `at_seconds` is GAME time

`duration`, every `at_seconds`, every `expect` `window` and every sample `t` run on **`UWorld::TimeSeconds`**, not the wall clock. It stops when PIE pauses, scales with time dilation, and is hitch-clamped. Report carries both: `elapsed_seconds` (session) and `wall_seconds` (real).

- `time_dilation:<0.01-10>` — `SetGlobalTimeDilation` on the first ready tick. `duration` still means what it says; the run just takes proportionally more wall time (`0.25` → 4×). Use `<1` to give a fast phenomenon more samples, `>1` to reach a slow one sooner.
- `settle` (default on) — clock held at 0 until async loading / streaming / shader + asset compilation / WP cell streaming are all idle for 3 ticks. **On a World-Partition map PIE begins play with cells still streaming**, so without it t=0 holds a different actor set every run and a spec pointed at a not-yet-streamed actor latches unresolved. `settle_timeout` (default 10 s) caps it; on expiry the clock starts anyway with `settled:false` + `blocked_by`.
- `max_wall_seconds` — wall-clock watchdog, required because the game clock **stops dead** on a paused PIE. A stalled session ends `status:"error"` naming the stall, never as a silent completion over a frozen world. Raise it if you are deliberately pausing/step-debugging.
- `clock:"wall"` — legacy escape hatch, restores pre-2026-07 behaviour.

### `determinism` — read this before blaming a flake

Every report carries `determinism:{clock, settle:{settled,waited_seconds,blocked_by}, session_seconds, wall_seconds, clock_ratio, time_dilation, frames, ticks, dt:{min,mean,max}, hitch_ticks, stalled_ticks, focus_lost, unthrottled, watchdog_fired, stable, notes[]}`.

`notes[]` is the payload — plain-language lines naming what perturbed the run. `stable:false` means the run was not reproducible; the assertion result is suspect before the game is. `require_stable:true` folds it into `ok` (published as `stable_ok`) — worth setting in CI.

- `unthrottle` (default on) suppresses `bThrottleCPUWhenNotForeground`. **Leave it on.** An MCP-driven session is backgrounded by construction, and the throttle drops the editor to ~3 FPS with rendering off — a 3 s run then samples ~10 times instead of ~180, and every sub-second assertion has one sample to work with. It still "passes"; it just answers a much coarser question.
- Hitches are advisory, never fail `stable` — game time is hitch-clamped, so a hitch costs samples but cannot stretch the timeline.
- Sample rows carry `frame` (`GFrameCounter`) beside `t`.

## editor.validate_map — pre-flight the map (no PIE)

`editor.validate_map({map?})` → `{pie_ready, compile_clean, blueprint_errors[], nav_built, nav_tiles, nav_bounds_volumes, player_starts, game_mode, default_pawn, warnings[]}` in milliseconds, without starting PIE.

Run it before the first `run_pie_smoke` on an unfamiliar map. A map with unbuilt navigation or no PlayerStart still runs a full session and still returns numbers — they are just meaningless (**AI reports `is_moving:true` and produces ~zero velocity on an unbuilt navmesh**), so the wasted 5–15 s is followed by debugging a game bug that isn't there. `warnings[]` names the actionable join, e.g. "nav bounds exist but were never built → run `ai.build_navigation`".

## Reading live state without pixels

All require an active PIE session unless noted.

| Action | Reads |
|--------|-------|
| `mesh.get_actor_runtime_state` | transform, velocity/speed, angular velocity, physics+lifecycle flags, per-component transforms, UPROPERTYs by dotted path. `world:"auto"`(default, PIE else editor)`/"editor"/"pie"` — works at edit time too |
| `mesh.query_*` + `world:"pie"` | live raycast / overlap / nearest / line-of-sight / `get_scene_statistics` against the running world (real transforms, spawned actors). Echoes which world answered; `world:"pie"` with no PIE → PIE-required error, never a silent editor answer |
| `ui.get_live_widget_tree` | widgets ACTUALLY on screen — live `text` (runtime `SetText`), cached `geometry` (absolute pos+size+scale), ancestor-walked `is_effectively_visible`. Distinct from `ui.get_widget_tree` (the design-time asset). `include_runtime_fields:false` diffs design vs runtime |
| `gas.snapshot_gas_state` / `gas.get_asc_snapshot` | live attributes, active effects, granted tags on an actor's ASC |
| `gas.compare_gas_states` | diff two ASC snapshots (before/after an ability) — the typed answer to "did the ability apply?" |
| `gas.get_attribute_value` | one attribute by name (what `sample_spec source:"gas"` dispatches to) |
| `ai.runtime_get_bt_state` | active Behavior Tree node, running tasks |
| `ai.runtime_get_bb_value` / `ai.runtime_get_all_bb_values` | blackboard keys (what `sample_spec source:"blackboard"` dispatches to) |
| `ai.get_ai_actors` | live AI-controlled pawns + their controllers |
| `animation.runtime_get_state` | resolved AnimInstance vars / montage state on a live pawn |

## run_console_command probes — showdebug / stat / exec

With PIE active, `editor.run_console_command` routes through the PIE PlayerController (`target:"auto"` default, or `"pie"`), so gameplay `exec` UFUNCTIONs + debug HUDs fire, not just editor CVars. Read their output back with `editor.search_logs`.

| Command | Surfaces |
|---------|----------|
| `showdebug abilitysystem` | attributes, active abilities, effects, tags — into the log |
| `showdebug ai` | perception, BT/blackboard, path |
| `stat unit` / `stat fps` / `stat game` | frame timing (or bracket a `run_pie_smoke` with `csv_profile:true` → `profile.analyze`) |
| custom `exec` UFUNCTIONs / cheats (`God`, `Fly`, game verbs) | fire directly; confirm effect via a state read |

These make debug data that normally only paints on screen **agent-readable as text**.

## When a screenshot IS the right tool

Only for questions with no typed answer: is the lighting right, does the material read correctly, is the VFX playing, is the layout/framing right. Keep it cheap and honest:

- `editor.capture_viewport` with `include_hud:false` ≈ 100 ms (bare SceneColor, no Slate wait). `true` composites UMG/HUD. Fixed-size frame from an odd-aspect docked viewport: `resolution:[1280,720], fit:"letterbox"|"crop"` (default `stretch` distorts — except with `include_hud`, where omitted `fit` = `letterbox`; see `fit`/`content_rect` in the result). It returns `capture_validity:{captured_ok, uniform_frame, mean_luma}` — a hidden editor / no active level viewport still writes a perfectly valid ALL-BLACK png, so check `captured_ok` before reading anything into the image.
- **Confirm the frame is real.** In PIE, check `viewport_type:"pie"` (an `"editor"` fallback is a different frame — see `unreal-debugging`). The PIE capture paths (`run_pie_smoke` / `capture_pie_movement_clip`) roll up `capture_validity.captured_ok` — a uniform/all-black (unrendered) frame flips it false; so does a clip missing frames (`frame_shortfall`, `shortfall_reason`). An unchecked black frame "passes" silently.
- To frame the subject, use `run_pie_smoke`'s `view_target_actor` / `capture_pie_movement_clip`, not `move_camera` (editor-only, ignored in PIE).
- UMG in a clip: `capture_pie_movement_clip` frames are scene-only by default — UI work comes back as an empty scene. Pass `include_ui:true` to composite PIE Slate/UMG + debug HUD into every frame (validity verdict still applies). Fixed-size clip frames: `resolution:[w,h]` + `fit` (same modes as `capture_viewport`; default `letterbox` with `include_ui`).

### When the user ASKS for screenshots

**"Open PIE" is not a screenshot request** — don't capture unasked. And when screenshots *are* asked for, capturing isn't finishing:

1. Capture in **PIE**, not the editor viewport — the ask is about the game. `run_pie_smoke` (`view_target_actor`) or start PIE → `editor.capture_viewport({ include_hud: true })`. Check `viewport_type:"pie"` + `capture_validity.captured_ok` before showing anything.
2. Open them: the response's `output_file` is the absolute PNG path.
   - macOS: `open -a Preview "<output_file>"` — pass every path in ONE call for a batch.
   - Windows `start "" "<path>"` · Linux `xdg-open "<path>"`.

## Common Workflows

### A. Verify a gameplay behavior end-to-end (one PIE session)
```
editor.run_pie_smoke({ duration: 4,
  sample_spec: [
    { name:"hp",   source:"gas", root:"actor:BP_Enemy", attribute:"UMyAttrSet.Health" },
    { name:"aggro",source:"blackboard", root:"actor:BP_Enemy", key:"bHasTarget" },   // bool key
    { name:"spd",  source:"property", root:"player_pawn", path:"CharacterMovement.Velocity" }
  ],
  input_events: [                                    // drive the pawn IN-session
    { at_seconds:1.0, event:"down", key:"W" },       // hold spans real frames...
    { at_seconds:3.0, event:"up",   key:"W" }        // ...so the pawn actually moves
  ],
  expect: [
    { op:"lt", var:"hp", value:100, when:"final", describe:"enemy took damage" },
    { op:"becomes_within", var:"aggro", value:true, seconds:2.0 }, // aggroed within 2s — target is `value`, never `to`
    { op:"gt", var:"spd.len", value:50, when:"ever" }              // player actually moved
  ]})
// poll_pie_smoke -> read ok / expectations_failed / each message
```
One start, three unrelated facts, deterministic pass/fail, zero vision.

### B. Did the ability apply? (typed diff, no pixels)
```
editor.start_play                                  // poll is_pie_active
gas.snapshot_gas_state({ actor:"BP_Hero" })        // before  -> snapshot A
// ... trigger the ability (pie input / exec / run_console_command) ...
gas.snapshot_gas_state({ actor:"BP_Hero" })        // after   -> snapshot B
gas.compare_gas_states({ before:A, after:B })      // typed delta: attrs/effects/tags
```

### C. Verify a HUD without screenshotting it
```
// runtime SetText / bound values are invisible to the design-time asset tree:
ui.get_live_widget_tree({ root_widget_name:"WBP_HUD", include_runtime_fields:true })
// assert node.text == "Score: 1200", node.is_effectively_visible == true,
// node.geometry.absolute_x/y for placement. Screenshot only if you must judge the look.
```

### D. Live spatial check (did the door open / actor move)
```
mesh.get_actor_runtime_state({ actor_name:"BP_Door", world:"pie", properties:["DoorAngle"] })
mesh.query_raycast({ start:[...], end:[...], world:"pie" })   // hits the LIVE geometry
```

## Gotchas

- **The SCHEDULE is reproducible; the frames are not.** Two runs see the same game-time timeline (settled start, game clock, dilation) but a different frame delta each tick — there is no fixed timestep, and `step_pie` counts ticks rather than stepping a fixed `dt`. So assert on time-integrated accumulators (`duty_cycle`, `time_in_state`, `becomes_*_within`), NOT on an exact sample count or an exact frame index.
- **Zero-order hold on cadence.** A 10 Hz (`dispatch_interval`) var is *held* between reads and still time-integrated — don't read duty cycle off raw row counts.
- **`world:"pie"` needs PIE; it never falls back to editor.** No PIE → PIE-required error. That is the point: a silent editor answer to a live question is the bug.
- **Live ≠ asset.** `get_live_widget_tree` (runtime) vs `get_widget_tree` (design asset); `get_actor_runtime_state world:"pie"` (running) vs `"editor"` (edit-time). Pick deliberately.
- **`ok` is five booleans.** `log_ok`/`sample_ok`/`expectations_ok`/`stable_ok` make a `false` attributable — read them, not just `ok`. (`stable_ok` is always true unless you passed `require_stable`.)
- **A paused PIE no longer fakes a pass.** It used to: elapsed time accrued on the wall clock, scheduled input fired, and the session completed on schedule reporting plausible numbers about a frozen world. Now the game clock stops with it and the wall watchdog ends the run as an error.
- **Vacuous truth guarded.** A zero-sample session FAILS an `always` error-expectation (`no_samples`), it does not pass on nothing. An empty `window` fails the same way.
- **`severity:"warn"` never fails `ok`** — it reports under `warned`. Use it for report-only observations; use `error` (default) for gates.
- **The smoke PIE is not yours to drive from outside.** `editor.is_pie_active` reports `owner:"smoke"` + `session_id` when a session owns it; that PIE ends when the session's `duration` elapses. Put in-session actions in `input_events` / `probe_scripts` / `stages`. Probe/stage python shares `__main__` unless the entry sets `isolated_namespace:true`.
- **Thresholds are strict on kind and echoed back.** If an assertion's verdict surprises you, read the entry's `value`/`value_kind`/`selector` — that is what it actually compared against.

## See also

- **unreal-debugging** — PIE control (`start_play`/`step_pie`), `run_console_command` routing, `crash.*`, `profile.analyze`, `capture_viewport` validity.
- **unreal-pie-input** — synthesize the input that triggers the behavior you're asserting on (`pie.press_key`/`widget_click`).
- **unreal-gas** / **unreal-ai** / **unreal-animation** — the domain snapshot/runtime actions `sample_spec` dispatches to.
- **unreal-hud-calibration** — HUD placement discipline; verify it numerically with `get_live_widget_tree` geometry, not pixels.
- **unreal-character-placement** — spawning/placing the actors a `sample_spec` `root:"actor:…"` then samples.
