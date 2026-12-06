---
name: unreal-animation
description: Use when inspecting or editing Unreal animation assets via Shovel MCP — sequences, montages, blend spaces, animation blueprints, notifies, curves, sync markers, skeletons, IKRig, IK Retargeter, Control Rig. Triggers on animation, montage, ABP, blend space, notify, anim sequence, skeleton, IKRig, retargeter, control rig.
---

# Unreal Animation Workflows

**230 actions** via `animation_query()`. Discover: `shovel_discover({ namespace: "animation" })`. Motion-matching + IK-retarget + state-machine authoring pack added (upstream v0.18.1). Chooser tables live in the separate `chooser` namespace (`chooser_query`).

## Key Parameters

- `asset_path` -- animation asset path (e.g. `/Game/Animations/ABP_Player`)
- `machine_name` -- state machine name (from `get_state_machines`)
- `state_name` -- state within a machine
- `graph_name` -- optional graph filter for `get_nodes`

## Action Reference

| Action | Key Params | Purpose |
|--------|-----------|---------|
| **Montage** | | |
| `add_montage_section` | `asset_path`, `name`, `time` | Add named section |
| `delete_montage_section` | `asset_path`, `name` | Remove section |
| `set_section_next` | `asset_path`, `section`, `next` | Set section playback order |
| `set_section_time` | `asset_path`, `section`, `time` | Move section to specific time |
| **Blend Space** | | |
| `add_blendspace_sample` | `asset_path`, `animation`, `x`, `y` | Add animation at X/Y. Auto-bakes triangulation |
| `edit_blendspace_sample` | `asset_path`, `index`, `x`, `y` | Move existing sample. Auto-bakes |
| `delete_blendspace_sample` | `asset_path`, `index` | Remove sample point. Auto-bakes |
| `set_blend_space_axis` | `asset_path`, `axis` (X/Y), `name`?, `min`?, `max`?, `grid_divisions`?, `snap_to_grid`?, `wrap_input`? | Configure an axis. Auto-bakes |
| **ABP Reading** | | |
| `get_state_machines` | `asset_path` | List all state machines |
| `get_state_info` | `asset_path`, `machine_name`, `state_name` | State details |
| `get_transitions` | `asset_path`, `machine_name` | Transition rules |
| `get_blend_nodes` | `asset_path` | Blend node trees |
| `get_linked_layers` | `asset_path` | Linked anim layers |
| `get_graphs` | `asset_path` | All graphs in ABP |
| `get_nodes` | `asset_path`, `graph_name`? | Nodes in graph(s) |
| `get_abp_variables` | `asset_path` | Variables with types and defaults |
| `get_abp_linked_assets` | `asset_path` | Referenced anim assets via Asset Registry |
| **ABP Writing (EXPERIMENTAL)** | | |
| `add_state_to_machine` | `asset_path`, `machine_name`, `state_name`, `position_x/y`? | Add state |
| `add_transition` | `asset_path`, `machine_name`, `from_state`, `to_state` | Add transition |
| `set_transition_rule` | `asset_path`, `machine_name`, `from_state`, `to_state`, `variable_name` | Wire boolean condition |
| **Notifies** | | |
| `set_notify_time` | `asset_path`, `notify`, `time` | Move notify |
| `set_notify_duration` | `asset_path`, `notify`, `duration` | Set notify state duration |
| **Bone Tracks** | | |
| `set_bone_track_keys` | `asset_path`, `bone`, `keys` | Set keyframes |
| `add_bone_track` | `asset_path`, `bone` | Add track |
| `remove_bone_track` | `asset_path`, `bone` | Remove track |
| `list_bone_tracks` | `asset_path` | List bone names with animated tracks (drives `get_bone_track_keys` without guessing names) |
| `copy_bone_pose_between_sequences` | `source_path`, `dest_path`, `source_time`, `dest_time`, `bone_names`? | Sample bones from source at source_time → write to dest at dest_time. `bone_names[]` limits which; omit for all. `source_time` clamped to `[0, GetPlayLength()]`; response has `original_source_time`/`clamped_source_time` when adjusted. One transaction — partial failure doesn't half-poke. |
| **Skeleton** | | |
| `add_virtual_bone` | `asset_path`, `source`, `target` | Create virtual bone |
| `remove_virtual_bones` | `asset_path`, `bones` | Remove virtual bones |
| `get_skeleton_info` | `asset_path` | Bone hierarchy, sockets, virtual bones |
| `get_skeletal_mesh_info` | `asset_path` | Mesh details, LODs, materials |
| `rig_static_mesh` | `asset_path`, `destination`?, `asset_name`?, `root_bone_name`? | StaticMesh → SkeletalMesh + single-root-bone Skeleton (UE-native, **rigid** rig for props/doors/wheels; not deformable skinning). Offline, synchronous, idempotent. Creates `SK_<name>` + `SK_<name>_Skeleton`. For humanoid deformable auto-rig use `asset.rig_mesh method=meshy`. |
| `get_bone_ref_pose` | `asset_path`, `bone_names`? | Reference (bind) pose transforms — parent-relative + component-space, no actor spawn |
| `get_skeleton_preview_attached_assets` | `asset_path` | Persona [Preview Only] attached assets (socket + asset path per pair) |
| `get_compatible_skeletons` | `asset_path` | List skeletons declared compatible (`USkeleton::CompatibleSkeletons`) |
| `add_compatible_skeleton` | `asset_path`, `compatible_with`, `save`? | Declare another skeleton compatible (play its anims without retargeting) |
| `remove_compatible_skeleton` | `asset_path`, `compatible_with`, `save`? | Remove from the compatibility list |
| **Skeleton slots / blend profiles / curve metadata** (all take `skeleton_path`, writes take `save`?) | | |
| `get_skeleton_slots` | `skeleton_path` | Slot groups + slots |
| `add_skeleton_slot` / `remove_skeleton_slot` | `slot_name`, `group_name`? | Add slot (group optional, created if new) / remove slot or a whole empty group |
| `set_slot_group` | `slot_name`, `group_name` | Move slot to group |
| `get_blend_profiles` | `profile`? | Profiles + per-bone scales |
| `create_blend_profile` | `name`, `mode`? | `mode`: `time_factor` / `weight_factor` (default) / `blend_mask` |
| `set_blend_profile_bones` | `profile`, `bones`?, `clear`?, `mode`? | `bones[]` = `{bone, scale, recurse?, remove?}` |
| `remove_blend_profile` | `profile` | Delete profile |
| `get_skeleton_curve_metadata` | `curve`? / `curves`? | Material/morph flags, linked bones, max LOD (names-only list: `get_skeleton_curves`) |
| `add_skeleton_curve` / `remove_skeleton_curve` | `curve` or `curves[]`, `material`?, `morph_target`? | Register/unregister curve names on the skeleton |
| `set_skeleton_curve_metadata` | `curve`, `material`?, `morph_target`?, `linked_bones`?, `max_lod`?, `create_if_missing`? | Edit metadata |
| **Sequence curves (bulk)** | | |
| `copy_sequence_curves` | `source`, `targets`? / `target_folder`?, `curves`?, `overwrite`?, `retime`?(`none`/`scale`), `dry_run`?, `save`? | Copy float curves from one AnimSequence to many; existing curves kept unless `overwrite` |
| `audit_sequence_curves` | `assets`? / `folder`?, `recursive`?, `required_curves`?, `reference`?, `only_failing`? | Missing/empty required float curves per sequence (`reference` seq's curve set = required) |
| **Physics asset building** (`asset_path` = PhysicsAsset) | | |
| `create_physics_asset` | `skeletal_mesh`, `asset_path`, `geom_type`?, `body_params`?, `assign_to_mesh`? | Auto-generate bodies+constraints like editor Create Physics Asset. Not assigned to mesh unless `assign_to_mesh` |
| `add_physics_body` | `bone`, `geom_type`?(capsule/sphere/box/single_convex_hull/multi_convex_hull), `body_params`?, `skeletal_mesh`? | Body fitted to verts skinned to bone; constraint to nearest physical ancestor, re-parents descendants' constraints |
| `remove_physics_body` | `bone` | Removes body + its constraints |
| `add_physics_constraint` | `bone_a`(child), `bone_b`(parent), `constraint_name`?, `disable_collision`?(true) | Joint frame snaps to child |
| `remove_physics_constraint` | `constraint_index` / `constraint_name` / `bone_a`+`bone_b` | Pair collision left as is |
| `set_body_collision` | `body_a`, `body_b`, `enabled` | Collision-disable table |
| **IKRig** | | |
| `get_ikrig_info` | `asset_path` | Solvers, goals, chains, skeleton |
| `add_ik_solver` | `asset_path`, `solver_type`, `root_bone`?, `goals`? | Add solver + goals. `solver_type`: alias (`fbik`/`fullbodyik`, `limb`, `pole`, `bodymover`, `settransform`, `stretchlimb`) or exact struct name (`IKRigFullBodyIKSolver`). Solvers are STRUCTS -- no `/Script/IKRig.` path. Unknown value returns the available list |
| `get_retargeter_info` | `asset_path` | Source/target rigs, chain mappings |
| `set_retarget_chain_mapping` | `asset_path`, `auto_map`? OR `source_chain`+`target_chain` | Map chains |
| **Control Rig** | | |
| `get_control_rig_info` | `asset_path`, `element_type`? | Hierarchy -- bones, controls, nulls |
| `get_control_rig_variables` | `asset_path` | Animatable controls and BP variables |
| `add_control_rig_element` | `asset_path`, `element_type`, `name`, `parent`?, `control_type`?, `animatable`?, `transform`? | Add bone/control/null |
| `get_control_rig_graph` | `asset_path`, `graph_name`? | RigVM nodes, pins, links |
| `add_control_rig_node` | `asset_path`, `struct_path`, `node_name`?, `method_name`?, `position_x`?/`position_y`?, `pin_defaults`? | Rig unit node (e.g. `RigUnit_SetTransform`) |
| `connect_control_rig_pins` | `asset_path`, `source_pin`, `target_pin` | Dot paths `Node.Pin` |
| `remove_control_rig_node` | `asset_path`, `node_name`, `graph_name`? | Node + its links |
| `break_control_rig_link` | `asset_path`, `source_pin`+`target_pin` OR `pin`, `graph_name`? | One link, or every link on `pin` |
| `set_control_rig_pin_default` | `asset_path`, `pin_path`, `value`, `graph_name`?, `resize_arrays`? | UE text import format: `1.5`, `(X=1,Y=2,Z=3)`, `(Type=Bone,Name="root")` |
| `add_control_rig_variable` | `asset_path`, `name`, `type`, `default`?, `is_public`?, `is_read_only`? | Member var; compiles rig. `type`: bool/float/double/int32/FString/FName/FText/vector/vector2d/rotator/quat/transform/linearcolor/rigelementkey/struct-or-enum path |
| **State Machine Authoring (v0.18.1)** | | |
| `create_state_machine` / `build_state_machine` | `asset_path`, `machine_name`, ... | New SM in AnimGraph; `build_` does states+transitions from one spec |
| `get_transition_rule` | `asset_path`, `machine_name`, `from_state`, `to_state` | Read transition rule (complements `set_transition_rule`) |
| `get_anim_graph_output_connection` | `asset_path` | Read what feeds the Output Pose |
| `find_node_slice` / `remove_node_slice` | `asset_path`, ... | Locate/remove an AnimGraph node sub-tree |
| `assign_post_process_anim_rig` | `asset_path`, `anim_bp` | Set skel-mesh post-process ABP |
| **Anim-graph Chooser readback (v0.18.1)** | | |
| `get_anim_graph_choosers` | `asset_path` | EvaluateChooser nodes in the AnimGraph |
| `add_evaluate_chooser_node` / `rebuild_evaluate_chooser_node` / `replace_evaluate_chooser_nodes` | `asset_path`, ... | Author/repair EvaluateChooser nodes (reflective, MinimalAPI) |
| **Motion Matching pack (v0.18.1)** | | |
| `build_motion_matching_node` / `configure_motion_matching_node` | `asset_path`, ... | MM node in AnimGraph + its database/schema wiring |
| `configure_pose_history_node` | `asset_path`, ... | Pose History node config |
| `create_normalization_set` / `add_database_to_normalization_set` / `set_database_normalization_set` | ... | PoseSearch normalization sets |
| `add_database_entry` / `set_database_entry_tags` / `validate_pose_search_database` | `asset_path`, ... | Populate + validate a PoseSearchDatabase |
| `configure_schema_channel` / `derive_schema_channels_from_skeleton` / `set_schema_mirror_data_table` | ... | PoseSearchSchema channels + mirroring |
| `create_mirror_data_table` | ... | UMirrorDataTable from skeleton |
| `add_pose_search_notify` | `asset_path`, ... | PoseSearch notify on a sequence |
| `build_foot_ik_pass` | `asset_path`, ... | Foot-IK pass in the locomotion graph |
| `wire_chooser_to_motion_matching` / `bind_chooser_database_via_threadsafe` | ... | Bridge a chooser result into the MM node (thread-safe variant) |
| **IK Retarget create/run (v0.18.1)** | | |
| `create_ik_rig` / `create_ik_retargeter` | `asset_path`, `skeletal_mesh`, ... | Author IKRig / IKRetargeter assets (no longer python-only) |
| `set_retargeter_rigs` | `asset_path`, `source`, `target` | Set source/target IKRigs on a retargeter |
| `batch_retarget_animations` | `retargeter`, `animations`, `dest_path` | Bake-retarget a batch of sequences |
| `duplicate_reparent_and_sanitize` | `source`, `dest`, `skeleton` | Duplicate+reparent a skel mesh/anim to a new skeleton |
| **AnimGraph node authoring** | | |
| `add_anim_layer_graph` | `asset_path` (root ABP), `layer_name`, `input_poses`? (names or `{name}`, ≤16), `compile`? (default true) | ABP-native anim layer graph (My Blueprint → + → Animation Layer) — no `UAnimLayerInterface` needed; Output Pose created. Populate with the authoring actions below, then place it with `add_linked_anim_layer` (auto-detects native layers). Refuses duplicate name, `AnimGraph`, child ABPs, macro libs, interface BPs. Not `blueprint.add_function` — that makes an inert K2 graph |
| `set_anim_graph_node_property` | `asset_path`, `node_id`, `property_path` (inside the FAnimNode, no `Node.`), `value` (ImportText), `graph_name`?, `state_name`? | Edit a node's inner FAnimNode; persists across compile. **Scope is binding**: a supplied `graph_name`/`state_name` that resolves to 0 or >1 graphs errors — never falls back to all graphs (node ids repeat across graphs). Returns `resolved_graph_path` + `old_value`/`new_value` — assert where it landed |
| `add_apply_additive` / `add_apply_mesh_space_additive` | `asset_path`, `base_node`?, `additive_node`?, `alpha`?, `graph_name`?/`state_name`?, `position_x/y`? | Apply-additive node; wires base+additive if given. Mesh-space variant for mesh-space additives |
| `add_slot_node` | `asset_path`, `slot_name`, `source_node`?, `validate_slot`? | Slot node (montage playback point). `validate_slot` checks the slot exists on the skeleton |
| `add_save_cached_pose` | `asset_path`, `cache_name`, `source_node`? | Save cached pose |
| `add_use_cached_pose` | `asset_path`, `cache_name`, `validate_pair`? | Use cached pose. `validate_pair` errors if no matching save |
| `set_output_pose_source` | `asset_path`, `source_node`, `source_pin`?, `break_existing`? | Wire a node into the Output Pose |
| `set_state_result_source` | `asset_path`, `machine_name`, `state_name`, `source_node` | Wire a node into a state's result pose |
| `add_blend_by_int` | `asset_path`, `num_poses` | BlendListByInt with N pose inputs |
| `add_blend_by_enum` | `asset_path`, `enum_path`, `enumerators`? | BlendListByEnum. `enum_path` is a UENUM path; `enumerators` picks which values get pins |
| `set_sync_group` | `asset_path`, `node_id`, `group_name`, `group_role`?, `sync_method`? | Sync group on a player node |
| `set_layered_blend_bones` | `asset_path`, `node_id`, `layers` | LayeredBoneBlend per-bone layers |
| `add_anim_control_rig_node` | `asset_path`, `control_rig_class`, `source_node`? | Control Rig node in the AnimGraph |
| `add_linked_anim_layer` | `asset_path`, `layer_name`, `interface_class`?, `instance_class`? | Linked anim layer node |
| `add_conduit` | `asset_path`, `machine_name`, `conduit_name` | Conduit node in a state machine |
| **State machine editing** | | |
| `remove_anim_state` | `asset_path`, `machine_name`, `state_name`, `remove_dependent_transitions`? (default true) | Remove a state + its inner graph. **Refuses to remove the entry state** — re-point with `set_anim_entry_state` first |
| `set_anim_entry_state` | `asset_path`, `machine_name`, `state_name` | Re-point the Entry node. Returns the previous target |
| `remove_anim_transition` | `asset_path`, `machine_name`, `from_state`, `to_state` | Remove one transition |
| **Blend space baking** | | |
| `bake_blend_space` | `asset_path` | Rebuild triangulation on an externally-authored blend space. Warns if a 2D space has <3 samples |
| `set_blend_space_interpolation` | `asset_path`, `use_grid`?, `preferred_triangulation_direction`? | Grid vs triangulation mode. In grid mode `has_blendspace_data` is `false` — correct, not a failure |
| **Anim-node bindings** | | |
| `get_anim_node_function_bindings` | `asset_path`, `node_id`?, `graph_name`? | Read On Initial Update / Become Relevant / Update bindings. Omit `node_id` to list every bound node |
| `set_anim_node_function_binding` | `asset_path`, `node_id`, `binding` (`initial_update`/`become_relevant`/`update`), `function_name`?, `function_class`?, `allow_non_thread_safe`?, `recompile`? | Bind/clear. Signature-checked; **non-thread-safe is a hard reject** unless overridden. Empty `function_name` clears |
| `get_anim_node_pin_bindings` | `asset_path`, `node_id`?, `graph_name`? | Read per-pin property-access bindings; each has `array_index` (-1 whole property, >=0 element) |
| `set_anim_node_pin_binding` | `asset_path`, `node_id`, `pin`, `path`?, `array_index`?, `recompile`? | Bind a pin to a property-access path (string array). Empty `path` clears. Bootstraps the binding object on previously-unbound nodes. Array-element pins (`BlendWeights_2`) get `array_index` from pin suffix (`_2`→2); explicit `array_index` must match it (mismatch or `-1` on an element pin = error). Whole-array pin: `array_index` param > existing binding; `-1` = whole array. Element and whole-array bindings of one property are exclusive (`removed_conflicting_bindings`). Response: `array_index`, `array_index_source` (param/preserved/pin_name/none) |
| **Sync markers** | | |
| `derive_foot_sync_markers` | `asset_path`, `method`?, `foot_bones`?, `speed_threshold`?, `clear_existing`?, `dry_run`? | Derive L/R foot-plant sync markers via a 5-signal cascade. `dry_run` first — it reports what it would place |
| **Retargeting** (param is `retargeter_path`, not `asset_path`) | | |
| `align_retarget_pose` | `retargeter_path`, `mode`?, `side`?, `method`?, `chain_names`?, `snap_to_ground_bone`? | Auto-align the retarget pose |
| `get_retarget_pose` / `set_retarget_pose` | `retargeter_path`, `side`?, `mode`?, `bone_deltas`?, `root_translation_delta`? | Read/write the retarget pose. `from_reference` + explicit `bone_deltas`; `from_animation` not supported |
| `get_retarget_chain_settings` / `set_retarget_chain_settings` | `retargeter_path`, `chain_name`, `fk_rotation_mode`?, `translation_mode`?, `rotation_alpha`?, `ik_enabled`?, `pole_vector`?, ... | Per-chain FK/IK op settings |
| `set_retarget_root_settings` | `retargeter_path`, `scale_horizontal`?, `scale_vertical`?, `floor_constraint_weight`?, `source_pelvis_bone`?, ... | Root/pelvis op settings |
| `enable_foot_ground_lock` | `retargeter_path`, `chains`, `speed_threshold`?, `stiffness`?, `critical_damping`? | SpeedPlanting op for foot locking |
| `set_bone_translation_retargeting` / `get_bone_translation_retargeting` | `skeleton_path` (**not** `asset_path`), `entries`?/`bones`?, `preset`?, `recursive`? | Per-bone `USkeleton` translation-retarget modes. `preset: "biped_locomotion"` for the usual setup |
| **Locomotion authoring** (param is `anim_path`) | | |
| `get_root_motion_speed` | `anim_path`, `mode`?, `sample_rate`? | Root-motion speed; root-locked-aware |
| `bake_distance_curve` | `anim_path`, `curve_name`?, `axis`?, `sign`?, `stop_speed_threshold`? | Bake a distance-matching curve. Removes an existing curve of the same name first |
| `bind_threadsafe_update_function` | `abp_path` (**not** `asset_path`), `function`, `result_target`, `arg_bindings`? | Wire a thread-safe update function into the ABP |
| **IK Rig bone settings** (param is `ik_rig_path`) | | |
| `set_ik_rig_bone_settings` | `ik_rig_path`, `bone_name`, `settings`, `solver_index`? | Per-bone solver settings (stiffness, limits) |
| `get_ik_rig_bone_settings` | `ik_rig_path`, `bone_name`?, `solver_index`? | Read them back |
| `remove_ik_solver` | `asset_path`, `solver_index` | Remove a solver by index (from `get_ikrig_info`) |
| `get_animated_bone_transform` | `asset_path`, `bone_name`, `frame`? or `time`?, `space`? | Sample an animated bone transform without spawning an actor |

## Common Workflows

### Inspect ABP state machines
```
animation_query({ action: "get_state_machines", params: { asset_path: "/Game/Animations/ABP_Player" } })
animation_query({ action: "get_transitions", params: { asset_path: "/Game/Animations/ABP_Player", machine_name: "Locomotion" } })
```

### Set up montage section flow (intro -> loop -> outro)
```
animation_query({ action: "add_montage_section", params: { asset_path: "/Game/Animations/AM_Attack", name: "Intro", time: 0.0 } })
animation_query({ action: "add_montage_section", params: { asset_path: "/Game/Animations/AM_Attack", name: "Loop", time: 0.5 } })
animation_query({ action: "set_section_next", params: { asset_path: "/Game/Animations/AM_Attack", section: "Intro", next: "Loop" } })
```

### Ragdoll on death (BP)
On the Character BP's `Mesh` (SkeletalMeshComponent): `SetCollisionProfileName("Ragdoll")` → `SetSimulatePhysics(true)` (needs a Physics Asset on the mesh) → optional `SetAllBodiesBelowSimulatePhysics` for partial ragdoll. Then on `CapsuleComponent` `SetCollisionEnabled(NoCollision)` + `CharacterMovement.DisableMovement()` so the capsule doesn't fight the body. Order matters: profile before simulate, else the body falls through the floor (`QueryAndPhysics` needed). Author with `blueprint.add_node` CallFunction; verify in PIE (`run_pie_smoke`), not by screenshot alone.

## Rules

- Edits are **live in editor** — immediate
- Primary param is `asset_path` (not `asset`)
- `get_nodes` accepts optional `graph_name` filter
- `project_query("search", { query: "AM_*" })` to find animation assets
- ABP write actions are **EXPERIMENTAL** — compile after and check errors
- `set_retarget_chain_mapping`: `auto_map: true` OR explicit `source_chain`+`target_chain`
- IK retarget now has typed actions (v0.18.1): `create_ik_rig`, `create_ik_retargeter`, `set_retargeter_rigs`, `batch_retarget_animations`, `duplicate_reparent_and_sanitize`. `auto_align_all_bones` still python-only (`unreal.IKRetargeterController`). For the Meshy / auto-rigged character → walk recipe see the `unreal-asset-gen` skill's `character-pipeline.md`
- Chooser tables (`create_chooser_table`, `add_chooser_column/row`, `set_chooser_cell`, `inspect_chooser`, `validate_chooser`, ...) are in the **`chooser` namespace** — `chooser_query()`, discover `{ namespace: "chooser" }`. Wire a chooser into an MM node with `wire_chooser_to_motion_matching`. Bounded read-only pack (never compiles/saves/dirties; paginated, reports `has_more`/truncation):
  - `list_chooser_tables` (`path_filter`?, `offset`?, `limit`?) — works even with the Chooser plugin off (`available:false`)
  - `get_chooser_table` (`asset_path`, `include_rows`?, `row_limit`?) — counts, column summaries, fallback result, reference scan
  - `list_chooser_columns` (`asset_path`) — per-column type/role, ACTIVE row-value array + count
  - `list_chooser_rows` (`asset_path`, `start_row`?, `limit`?) — rows + cells; `row_cells_per_row` vs `column_count`
  - `list_chooser_references` (`asset_path`, `offset`?, `limit`?) — hard/soft refs with exact `exists`; `scan_complete`
  - **`validate_chooser_table` vs `validate_chooser`**: `_table` = structural preflight, read-only, check `complete`. `validate_chooser` runs `Compile(true)` — rebuilds and can dirty the asset. Preflight with `_table`; use `validate_chooser` only when a compile is wanted
- `add_control_rig_element`: `animatable` uses `IsAnimatable()` internally — not raw bool
- **`auto_layout` has a built-in formatter**: `formatter: "shovel"` lays out anim graphs with no Blueprint Assist needed (BA is compiled out of release builds, so this is the only path there). `auto` prefers BA and falls back to it. Tune with `column_spacing` / `row_spacing`. One vocabulary across every namespace — `auto` / `blueprint_assist` / `shovel`, returning `formatter_used`. Upstream's `builtin`, the old `monolith` alias, and ai/logicdriver's old `default` are **all rejected everywhere**
- **Retarget/locomotion actions do not take `asset_path`.** They use `retargeter_path`, `anim_path`, `skeleton_path`, `abp_path` or `ik_rig_path` — see the table. Passing `asset_path` gets you a missing-required-param error
- `remove_anim_state` refuses to remove a machine's entry state. Re-point with `set_anim_entry_state`, then remove
- `set_anim_node_function_binding` rejects a non-thread-safe function outright (`allow_non_thread_safe` overrides). This mirrors the engine's own `ValidateFunctionRef` — a non-thread-safe binding on a thread-safe update path is a runtime crash, not a warning
- Blend-space mutators auto-bake: `add_`/`edit_`/`delete_blendspace_sample` and `set_blend_space_axis` all re-run validation + triangulation. Only reach for `bake_blend_space` on blend spaces authored outside MCP
- **Verify runtime anim state, don't screenshot it**: `runtime_get_state` on a live pawn, or sample AnimInstance vars across ONE `editor.run_pie_smoke` session (`sample_spec` `source:"anim"`, `expect` e.g. `becomes_true_within`/`duty_cycle` on `bShouldMove`). See the **unreal-verification** skill
