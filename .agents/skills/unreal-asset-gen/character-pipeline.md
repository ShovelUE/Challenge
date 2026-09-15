# Meshy character post-import: ground, upright, walk

After `asset.generate_animated_3d`. Takes the imported `USkeletalMesh` to a grounded, upright, **walking** actor in UE 5.7. Execution-side is mostly `python_query` — IK-retargeter create / align / bake have **no typed MCP action** (use `unreal.IKRigController` / `unreal.IKRetargeterController` / `unreal.IKRetargetBatchOperation`). PIE must be **stopped** for asset create/save.

## Job hygiene
Don't restart the editor mid-job — drops the Shovel async-job tracker and any spent Meshy credits are unrecoverable. Let it finish or fail first.

## Import warnings
Smoothing-group warning (`"No smoothing group information…"`) is cosmetic — the action uses UE FBX defaults for normals/smoothing (doesn't expose `normal_import_method`). Ignore it. On a hand re-import wanting clean normals: `skeletal_mesh_import_data.normal_import_method = FBXNIM_IMPORT_NORMALS_AND_TANGENTS`.

## Meshy auto-rig skeleton (24-bone humanoid)
Mesh forward = **+X**. Bone names:

| Region | Bones |
|--------|-------|
| Root/legs | `Hips` → `LeftUpLeg`/`LeftLeg`/`LeftFoot`/`LeftToeBase` (+ `Right*` mirror) |
| Spine | `Spine02` → `Spine01` → `Spine` (**numbering reversed** — `Spine02` is lowest) |
| Arms | `LeftShoulder`/`LeftArm`/`LeftForeArm`/`LeftHand` (+ `Right*` mirror) |
| Head | `Neck` → `Head` |

## Grounding (feet on the floor)
- **Floor is NOT at Z=0** — measure it (floor mesh world-bounds top, or raycast down). A guessed feet-Z floats them.
- **Pivot is NOT at the feet**, and differs per character — don't pin it.
- ❌ `get_actor_info` / `get_mesh_bounds` return the **static asset bounds**, not the live animated pose — a box-bottom snap leaves feet off once an anim plays.
- **Robust:** each frame nudge actor Z so the lower toe bone `min(LeftToeBase, RightToeBase)` world Z sits on the floor Z. Grounds the planted foot for idle and walk.

## Compatible-skeleton trap
`add_compatible_skeleton` / `compare_skeletons` share a clip across skeletons by bone **name + hierarchy** — NOT bind-pose orientation (`compare_skeletons` `hierarchy_matches:true` only checks names/parenting). Meshy gives **every character a different `Hips` bind rotation/scale**, so playing one character's clip on another via compatibility **tips the mesh ~68°** (lies down) even with an upright actor transform. Diagnose with `get_bone_ref_pose` (component-space): differing `Hips` local rotation between source/target → compatibility playback **will** deform. Fix = per-character IK retarget.

## IK retarget recipe (Python)
UE 5.7 IK Rig plugin (default-enabled, editor-only). **PIE stopped.** Reuse ONE source rig; fresh target rig + retargeter + bake **per character** (bind poses differ — a single shared bake won't upright/ground them all).

1. **Source rig (once):** `rig = IKRigDefinitionFactory.create_new_ik_rig_asset(dir, name)` → `c = IKRigController.get_controller(rig)` → `c.set_skeletal_mesh(src_mesh)` → `c.apply_auto_generated_retarget_definition()` (auto root=`Hips` + spine/legs/arms/head chains).
2. **Target rig (per char):** same 3 calls on the character mesh.
3. **Retargeter (per char):** `rtg = AssetToolsHelpers.get_asset_tools().create_asset(name, dir, unreal.IKRetargeter, unreal.IKRetargetFactory())` → `rc = IKRetargeterController.get_controller(rtg)` → `rc.set_ik_rig(RetargetSourceOrTarget.SOURCE, src_rig)` + `…TARGET, tgt_rig` → `rc.set_preview_mesh(...)` → `rc.add_default_ops()` → `rc.auto_map_chains(AutoMapChainType.EXACT, True)` → `rc.auto_align_all_bones(RetargetSourceOrTarget.TARGET, RetargetAutoAlignMethod.CHAIN_TO_CHAIN)` ← **the bind-pose correction**.
4. **Bake (per char):** `IKRetargetBatchOperation.duplicate_and_retarget([EditorAssetLibrary.find_asset_data(src_anim)], src_mesh, tgt_mesh, rtg, search, replace, prefix, suffix, include_referenced=False, overwrite=True)` → clip rebound to target skeleton.

Pick a source clip with **`has_root_motion=false`** (`get_sequence_info`) if you drive position yourself.

### Three API traps
- ❌ **Python enums DROP the leading `E`:** `RetargetSourceOrTarget.SOURCE`/`TARGET`, `AutoMapChainType.EXACT`, `RetargetAutoAlignMethod.CHAIN_TO_CHAIN`. The `E*` spellings are `hasattr`-False.
- ❌ **Factory is `IKRetargetFactory`, NOT `IKRetargeterFactory`** (latter doesn't exist).
- ❌ **`duplicate_and_retarget` only renames the asset NAME + dumps to `/Game/` root** — ignores folder path. Give a unique `suffix`, capture the returned `FAssetData.package_name`, then `EditorAssetLibrary.rename_asset(created, dest)` into the real folder.

## Driving motion without C++/nav (editor-only, throwaway placement)
- `unreal.register_slate_pre_tick_callback(cb)`.
- Spawn `SkeletalMeshActor`s in the **EDITOR** world (`EditorActorSubsystem.spawn_actor_from_class` is editor-side; PIE inherits them).
- Each frame: `set_actor_location(pos, sweep=False)` along your path + keyword `Rotator` facing; play the loop — `skmc.set_animation_mode(ANIMATION_SINGLE_NODE)`; `skmc.set_animation(walk)`; `skmc.play(True)` (**`True` = loop**). Walk-in-place clip + your own translation = locomotion.
- Tune `play_rate ≈ ground_speed × (refScale/scale) / refSpeed` so feet don't skate.
- Reach the PIE world via `UnrealEditorSubsystem.get_game_world()`.
- ❌ **NEVER use `ObjectIterator` / `is_play_in_editor()`** — crashes UE 5.7 on World-Partition stub worlds.

## Python gotchas
- ❌ **`unreal.Rotator` positional args are `(roll, pitch, yaw)` — NOT `(pitch, yaw, roll)`.** Passing positionally shoves the heading into pitch → renders upside-down / lying flat. ALWAYS keyword: `unreal.Rotator(pitch=P, yaw=Y, roll=R)`. (`unreal.Vector` is fine positionally.)
- ❌ **A bone read in the SAME call as `set_animation` is STALE** — the new pose evaluates a later tick. Re-read a few frames/seconds later (a stale read of the previous clip once faked a 68° lean).

## Verify with bone data (not just the eye)
Sample each character in PIE:
- **Upright?** angle of `(Head − Hips)` from vertical < ~20° (idle ~5–15°; broken share ≈ 68°).
- **Grounded?** `min(LeftToeBase, RightToeBase)` world Z ≈ floor Z.
- **Striding?** the two toe Z values **alternate** across successive samples (one plants while the other lifts) — a frozen/idle pose won't.
