# Day 12 - bake a 24-frame walk-in-place cycle onto the auto-rigged ranger and export an Unreal FBX with the animation.
# Runs in Shovel's headless Blender worker via blender.run_script {input:[SK_Ranger.fbx], code:<this file>, inputs:{...}}:
# globals available there are `bpy`, `inputs` (dict), `output_dir`, `outputs` (dict to fill), `progress(fraction, msg)`.
# The rigged FBX from blender.auto_rig is already imported into the scene when this runs.
import math
import os

import bpy
from mathutils import Matrix, Vector

FPS = int(inputs.get("fps", 24))
FRAMES = int(inputs.get("frames", 24))
OUT_NAME = inputs.get("out_name", "SK_Ranger_Walk")
LEG_SWING = math.radians(float(inputs.get("leg_swing_deg", 25.0)))
KNEE_BEND = math.radians(float(inputs.get("knee_bend_deg", 38.0)))
ARM_SWING = math.radians(float(inputs.get("arm_swing_deg", 22.0)))
ELBOW_BEND = math.radians(float(inputs.get("elbow_bend_deg", 18.0)))
BOB_M = float(inputs.get("bob_m", 0.015))

scene = bpy.context.scene
scene.render.fps = FPS
scene.frame_start = 1
scene.frame_end = FRAMES

arm = next((o for o in scene.objects if o.type == "ARMATURE"), None)
if arm is None:
    raise RuntimeError("no armature in the scene (expected the auto_rig FBX)")
meshes = [o for o in scene.objects if o.type == "MESH"]
progress(0.1, "armature %s, %d bones, %d meshes" % (arm.name, len(arm.data.bones), len(meshes)))
# The FBX round trip (auto_rig export -> import here) leaves the armature object with an import scale / rotation;
# bake it into the bones and the mesh so the bind matrices and the baked animation share one scale (else UE skins
# the mesh onto zero-sized bones and the character collapses to a point).
import_xform = {"arm_scale": [round(v, 4) for v in arm.scale], "arm_rot_deg": [round(math.degrees(v), 2) for v in arm.rotation_euler],
                "mesh_scale": [round(v, 4) for v in meshes[0].scale] if meshes else None}
bpy.ops.object.mode_set(mode="OBJECT")
bpy.ops.object.select_all(action="DESELECT")
arm.select_set(True)
for m in meshes:
    m.select_set(True)
bpy.context.view_layer.objects.active = arm
bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)


def find_bone(prefix, side=None):
    """First bone whose name starts with prefix (case-insensitive) and ends with the side suffix (.L/.R or _L/_R)."""
    cands = []
    for b in arm.data.bones:
        n = b.name.lower()
        if not n.startswith(prefix.lower()):
            continue
        if side is not None:
            if not (n.endswith("." + side.lower()) or n.endswith("_" + side.lower())):
                continue
        cands.append(b.name)
    cands.sort(key=len)
    return cands[0] if cands else None


names = {
    "thigh.L": find_bone("thigh", "L"), "thigh.R": find_bone("thigh", "R"),
    "shin.L": find_bone("shin", "L"), "shin.R": find_bone("shin", "R"),
    "upper_arm.L": find_bone("upper_arm", "L"), "upper_arm.R": find_bone("upper_arm", "R"),
    "forearm.L": find_bone("forearm", "L"), "forearm.R": find_bone("forearm", "R"),
    "spine": find_bone("spine"),
}
missing = [k for k, v in names.items() if v is None]
if missing:
    raise RuntimeError("bones not found: %s; have %s" % (missing, [b.name for b in arm.data.bones]))

bpy.ops.object.select_all(action="DESELECT")
arm.select_set(True)
bpy.context.view_layer.objects.active = arm
bpy.ops.object.mode_set(mode="POSE")
rest = {b.name: b.matrix_local.to_3x3() for b in arm.data.bones}   # armature space, armature at identity


def set_world_rotation(pb, axis, angle):
    """Pose the bone by a rotation about a WORLD axis, expressed in the bone's local (basis) frame."""
    r = rest[pb.name]
    world = Matrix.Rotation(angle, 3, axis)
    local = r.inverted() @ world @ r
    pb.rotation_mode = "XYZ"
    pb.rotation_euler = local.to_euler("XYZ")


def set_world_translation(pb, vec):
    pb.location = rest[pb.name].inverted() @ Vector(vec)


pbs = {k: arm.pose.bones[v] for k, v in names.items()}
for pb in pbs.values():
    pb.rotation_mode = "XYZ"

for f in range(1, FRAMES + 1):
    phase = 2.0 * math.pi * (f - 1) / FRAMES
    scene.frame_set(f)
    # legs: forward = -Y in Blender; a bone pointing down (-Z) swings forward with a NEGATIVE rotation about world X
    for side, sgn in (("L", 1.0), ("R", -1.0)):
        fwd = LEG_SWING * math.sin(phase) * sgn
        set_world_rotation(pbs["thigh." + side], "X", -fwd)
        # the knee bends while that leg swings forward (foot lifts and trails)
        lift = max(0.0, math.sin(phase + 0.6) * sgn)
        set_world_rotation(pbs["shin." + side], "X", KNEE_BEND * lift * lift)
    # arms counter-swing: right arm (+X) swings forward with a NEGATIVE rotation about world Z, left arm (-X) with a positive one
    for side, sgn, zsgn in (("L", 1.0, 1.0), ("R", -1.0, -1.0)):
        fwd = -ARM_SWING * math.sin(phase) * sgn            # opposite to the same-side leg
        set_world_rotation(pbs["upper_arm." + side], "Z", zsgn * fwd)
        bend = ELBOW_BEND * (0.6 + 0.4 * math.sin(phase) * -sgn)
        set_world_rotation(pbs["forearm." + side], "Z", zsgn * bend)
    # hip bob twice per cycle
    set_world_translation(pbs["spine"], (0.0, 0.0, BOB_M * (0.5 - 0.5 * math.cos(2.0 * phase))))
    for pb in pbs.values():
        pb.keyframe_insert("rotation_euler", frame=f)
    pbs["spine"].keyframe_insert("location", frame=f)

action = arm.animation_data.action
action.name = "Walk"
try:
    action.use_frame_range = True
    action.frame_start = 1
    action.frame_end = FRAMES
except Exception:
    pass
def all_fcurves(act):
    """Blender 5.x layered actions keep F-curves in layer strips' channelbags; older builds expose action.fcurves."""
    if hasattr(act, "fcurves"):
        return list(act.fcurves)
    fcs = []
    for layer in getattr(act, "layers", []):
        for strip in getattr(layer, "strips", []):
            for cb in getattr(strip, "channelbags", []):
                fcs.extend(cb.fcurves)
    return fcs


fcurves = all_fcurves(action)
for fc in fcurves:
    for kp in fc.keyframe_points:
        kp.interpolation = "LINEAR"
bpy.ops.object.mode_set(mode="OBJECT")
progress(0.7, "keyed %d frames on %d bones" % (FRAMES, len(pbs)))

# export: Unreal preset + baked animation
bpy.ops.object.select_all(action="DESELECT")
arm.select_set(True)
for m in meshes:
    m.select_set(True)
bpy.context.view_layer.objects.active = arm
out_path = os.path.join(output_dir, OUT_NAME + ".fbx")
bpy.ops.export_scene.fbx(
    filepath=out_path, use_selection=True, object_types={"ARMATURE", "MESH"},
    global_scale=1.0, apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS",   # unit scale into the FBX file, not the Armature node (else UE folds x100 into the root bone and the clip collapses the rig)
    mesh_smooth_type="FACE", use_mesh_modifiers=True, add_leaf_bones=False, use_armature_deform_only=True,
    bake_anim=True, bake_anim_use_all_bones=True, bake_anim_use_nla_strips=False, bake_anim_use_all_actions=False,
    bake_anim_force_startend_keying=True, bake_anim_step=1.0, bake_anim_simplify_factor=0.0,
    path_mode="COPY", embed_textures=False)
progress(1.0, "exported")
outputs["fbx"] = out_path
outputs["frames"] = FRAMES
outputs["fps"] = FPS
outputs["action"] = action.name
outputs["bones_animated"] = names
outputs["bone_count"] = len(arm.data.bones)
outputs["fcurves"] = len(fcurves)
outputs["bytes"] = os.path.getsize(out_path)
outputs["import_transform_before_apply"] = import_xform
