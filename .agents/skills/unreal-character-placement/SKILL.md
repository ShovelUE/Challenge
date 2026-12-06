---
name: unreal-character-placement
description: Use when placing or posing characters / skeletal actors in a level and verifying they rest naturally on furniture or terrain — measuring bone-to-surface contact, fixing floating / clipping / sinking bodies, keeping AI pawns from walking through furniture or posed characters, carving navmesh boundaries, verifying placements with PIE screenshots and cold-load checks. Triggers on character placement, floating above, sinking into, clipping through, lying on bed, sitting on chair, bone measurement, contact clearance, collision avoidance, pawn walks through furniture, navmesh boundary, nav modifier volume, blocking volume, seat on surface, pose fix, ref pose, bind pose, PIE measurement, save verification, cold load.
---

# Character Placement, Measurement & Collision Boundaries

Cross-namespace workflow: `mesh_query` + `ai_query` + `animation_query` + `editor_query` + `python_query`. Battle-tested on archviz interiors (UE 5.7, shovel 0.21).

**Core loop: measure in PIE → adjust editor-time → screenshot in PIE → save → cold-load verify.** Never trust editor-time visuals, editor-time bone numbers, or a single "success" response — every one of these can lie (details below).

## Measure (PIE only)

**Ref-pose trap:** editor-time skeletal probes return the **bind pose**. Spawning a SkeletalMeshActor + `play_animation()` + `get_socket_location()` in one script = A-pose numbers that look plausible and are wrong (anim never ticks). Long-lived level actors return a stale last-evaluated frame. Only PIE bones are real:

```python
w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
actor = [a for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.SkeletalMeshActor)
         if 'SW2' in a.get_actor_label()][0]
p = actor.skeletal_mesh_component.get_socket_location('pelvis')
```

**Surface heights** — top-down complex trace per (x,y). UE 5.7 python HitResult has no `get_editor_property` → use `to_tuple()`: index `[4]`=location, `[9]`=actor:

```python
hit = unreal.SystemLibrary.line_trace_single(w, unreal.Vector(x,y,300), unreal.Vector(x,y,50),
      unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, [actor], unreal.DrawDebugTrace.NONE, True)
surf_z = hit.to_tuple()[4].z   # [9] = hit actor (which mesh)
```

- **Bone center ≠ skin.** Subtract flesh radius before judging contact. Working set (adult female): head 9, neck 6, spine 9–9.5, pelvis 10, thigh 7, calf 5, foot 5, upperarm 6, lowerarm/elbow 4.5, hand 3, toe ball 3. Contact target: skin within **−2…+2 cm** of surface (soft bedding: heavier parts −2, light parts +2 ok).
- **Grid-trace uneven surfaces** (bedding, cushions, sofas) before picking a spot — duvets vary 10+ cm, pillow fronts jump 10 cm per 5 cm of travel. Pick the flattest lane, keep face/head clear of steep walls.
- **Visual ≠ collision surface.** Complex (visual) trace ≈ what screenshots show; simple-collision surface can sit 5–8 cm off. Pose against COMPLEX; pawns move against SIMPLE.
- **AABB traps:** world-bounds max Z may be a headboard, not the mattress; posed-AABB min may be one dangling limb. Seating "AABB min on surface" floats the whole body. Seat by measured per-bone contact profile.
- **Python output from threads/tick callbacks is not captured** — an exception raised after the script returns is invisible to `had_python_error`. For those, write results to a temp file inside the script and read the file back. (Exceptions on the script's own stack ARE reported reliably: `had_python_error` is the Python plugin's verdict.)

## Place

- Scale reference: UE5 Manny/Quinn ≈ 180 cm tall (capsule half-height 88-96, radius 34-42). Door ≥ 220 cm, step ≤ 45 cm (`MaxStepHeight`), seat ≈ 45 cm. Import a mannequin into blockouts to sanity-check props.
- Rigid transform iteration: move actor → re-measure bones vs surface → repeat. Numbers first, screenshots second.
- UE python `Rotator(a,b,c)` positional = **(roll, pitch, yaw)**; keyword args safer. Actor-info rotation arrays read [Pitch, Yaw, Roll].
- A rotated stand-in anim (standing idle rolled −90 = "lying") is **not planar** — bent knees / tilted pelvis / staggered feet make float+bury unfixable by transform alone. Fix the POSE, not the placement.

## Pose edits (`animation_query`)

- **Track removal = ref pose.** `remove_bone_track` (+`include_children`) → bone evaluates at ref-pose local. Fastest way to flatten limbs (mannequin ref pose is planar).
- **`set_bone_track_keys`**: params `asset_path`, `bone_name`, `positions_json` / `rotations_json` / `scales_json` — JSON **strings** of `[[x,y,z],…]` / `[[x,y,z,w],…]`. Key count MUST equal the sequence key count (e.g. 79) — a shorter write returns success and does **nothing**. Quats get re-normalized on save → byte-grepping the .uasset for your values fails; verify via PIE bones instead.
- **Derive locals live from PIE**, not from ref data or notes:

```python
t = comp.get_socket_transform('clavicle_l', unreal.RelativeTransformSpace.RTS_COMPONENT)
# cs = parent ⊗ local  →  q_local = inv(q_cs_parent) ⊗ q_cs_bone
# rotate a chain by component-space delta about its joint:
# q_local' = inv(q_cs_parent) ⊗ q_delta ⊗ q_cs_parent ⊗ q_local
# world→component: q_delta_comp = inv(q_comp) ⊗ q_delta_world ⊗ q_comp
```

  `q_comp` from `get_socket_transform('root', RTS_WORLD)` ⊗ inv(root RTS_COMPONENT). `Quat` has `.inversed` not `.inverse()`; hand-rolled qmul/qrot is safest.
- **Respect anatomy.** Elbow hinge = lowerarm local Z; a free-axis forearm delta bends about local Y = sideways dislocation. Arms-at-side trick: shoulder-to-hip ≈ arm length → single shoulder rotation aims the straight arm at a hand-rest target, then a **twist about the arm chord** (keeps hand fixed) swings the natural elbow bow outward instead of into the mattress.
- **Stale-evaluation trap:** sequences created / duplicated **in the current editor session** don't evaluate track edits (PIE, fresh spawns, even duplicates stay stale) until an editor restart. Sequences from earlier sessions evaluate immediately after asset save. Model reads (`unreal.AnimationLibrary.get_bone_pose_for_time(seq, bone, t, False)`) always show the edit — only PIE bone positions prove runtime picked it up.

## Collision avoidance & boundaries

- **Sweeps test SIMPLE collision only.** CharacterMovement moves by capsule sweep; profile `BlockAll` with **0 simple prims** (archviz imports, `CTF_USE_DEFAULT`) = pawns walk straight through while raycasts (complex) hit fine and deceive you. Check `get_simple_collision_count` / StaticMeshEditorSubsystem; fix with a box simple prim via `mesh_query set_mesh_collision` (edits + saves the mesh asset).
- **Posed characters don't block pawns.** SkeletalMeshActor bodies won't stop a walker — drop an invisible `BlockingVolume` over the lying/sitting body, move it whenever the character moves.
- **Navmesh bakes furniture tops.** Any blocking surface within step-up height of walkable geo gets polys → AI paths across chairs/beds. Carve holes: `ai_query add_nav_modifier_volume` with `location`/`extent` objects + `area_class` `NavArea_Null` (grid-snaps to 10, auto-names NavModifierVolumeN, `name` param ignored) over each footprint + ~10 margin, then `editor_query rebuild_navigation`.
- **Verify boundaries 3 ways:** `project_point_to_navigation` inside each footprint fails / projects far; floor↔floor `test_path` still routes (test points NOT inside a carved hole — a failing path may be your test point, not the mesh); sample the AI pawn's position over time in PIE — steady floor Z, never inside footprints. Carving can orphan narrow strips → whole regions silently unreachable; check reachability of every zone you care about.

## Screenshot verification (PIE)

- Editor viewport captures are stale / black indoors — capture in PIE: `editor_query run_console_command` `{command:"BugItGo X Y Z Pitch Yaw Roll", target:"pie"}` then `capture_viewport` with `output_path`.
- **BugItGo aims from the pawn, camera eye ≈ pawn Z + 64.** View pitch clamped ≈ ±45°. Ultrawide viewports leave ~±20° vertical half-FOV. Compute pitch/yaw from the **eye** (Z+64) to the subject and keep it inside the clamp, else subject silently drops out of frame: `pitch = atan2(subj_z - (z+64), horiz_dist)`.
- Minimum set: the user's reported camera angle, one grazing shot along the contact plane (float/bury check), one close-up per problem area. Re-shoot after cold load.

## Persist & verify saves

- `actor.modify(True)` **before** mutating; save via `unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)`.
- **Saves lie.** `saved:true` + updated mtime + 0 dirty packages can still write stale content (a whole round of fixes was lost this way). In-session `open_level` re-serves a cached world, so save→reopen proves nothing.
- Verify bytes: transforms serialize as **doubles** → `data.find(struct.pack('<d', -110.4))` on the .umap; asset names via `strings <map>.umap | grep -c <Name>`. Quats renormalize — skip byte checks for anim assets.
- **Cold load is the only real proof:** save first (bullet above) — `quit_editor()` neither saves nor suppresses UE's save prompt, so a dirty package blocks shutdown on a modal. `editor.restart` force-saves and is the safe swap when you don't need a hand-relaunch. Then `unreal.SystemLibrary.quit_editor()` → relaunch UnrealEditor detached (nohup) → poll `shovel_status` until responding (never curl a hardcoded port) → editor boots into untitled map → `open_level` target map → re-read actors + PIE-measure + screenshot.
- If cold load shows old state: re-apply, save, verify — but NEVER save from a session currently showing stale state (overwrites the good file).

## Gotchas recap

- Editor bone probes = bind pose; measure in PIE.
- Same-session-created anim sequences need one editor restart to evaluate edits.
- `set_bone_track_keys` short key array = silent no-op; key count == sequence keys.
- BlockAll ≠ blocks pawns; 0 simple prims = walk-through. Raycasts deceive.
- Navmesh loves furniture tops; NavArea_Null volumes + rebuild + 3-way verify.
- AABB min/max ≠ contact surface; use per-bone skin offsets.
- Saves report success while writing stale bytes; cold load or it didn't happen.
- `quit_editor()` doesn't save and hangs on the save modal — save first, or use `editor.restart`.
- BugItGo eye = Z+64, pitch clamp ±45°; aim from the eye.
- HitResult via `to_tuple()`: `[4]` location, `[9]` actor. `Rotator` positional = (roll, pitch, yaw).
