# Day 12 - build the low-poly ranger in Blender (bpy). Sent as the `code` of blender.execute_blender_code (GUI session).
# Standing on Z 0, facing -Y (Blender front), A-pose, ~1.85 m tall incl. the hat: what blender.auto_rig's bounds fit wants.
# Every part is a primitive with its own material; exact Boolean unions (material TRANSFER) fuse them into ONE shell
# so bone-heat weighting sees a single watertight mesh and the per-face materials survive.
import math

import bpy

# --- clean slate (factory-startup scene: Cube / Light / Camera) ------------------------------------------------------
for o in [o for o in bpy.context.scene.objects if o.type == "MESH"]:
    bpy.data.objects.remove(o, do_unlink=True)
for m in [m for m in bpy.data.meshes if m.users == 0]:
    bpy.data.meshes.remove(m)


def material(name, rgb, rough=0.85):
    mat = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    mat.use_nodes = True
    bsdf = next((n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED"), None)
    if bsdf is None:
        bsdf = mat.node_tree.nodes.new("ShaderNodeBsdfPrincipled")
        out = next(n for n in mat.node_tree.nodes if n.type == "OUTPUT_MATERIAL")
        mat.node_tree.links.new(bsdf.outputs[0], out.inputs[0])
    bsdf.inputs["Base Color"].default_value = (rgb[0], rgb[1], rgb[2], 1.0)
    bsdf.inputs["Roughness"].default_value = rough
    mat.diffuse_color = (rgb[0], rgb[1], rgb[2], 1.0)  # viewport solid colour only
    return mat


M_COAT = material("M_RangerCoat", (0.14, 0.30, 0.13))
M_TROUSERS = material("M_RangerTrousers", (0.32, 0.22, 0.13))
M_LEATHER = material("M_RangerLeather", (0.09, 0.06, 0.045), 0.7)
M_SKIN = material("M_RangerSkin", (0.80, 0.58, 0.45), 0.6)

parts = []


def finish(obj, name, mat):
    obj.name = name
    obj.data.name = name
    obj.data.materials.clear()
    obj.data.materials.append(mat)
    parts.append(obj)
    return obj


def cube(name, loc, size, mat, rot=(0.0, 0.0, 0.0)):
    bpy.ops.mesh.primitive_cube_add(size=1.0, location=loc)
    o = bpy.context.active_object
    o.scale = size
    o.rotation_euler = rot
    return finish(o, name, mat)


def cyl(name, loc, radius, depth, mat, rot=(0.0, 0.0, 0.0), verts=12):
    bpy.ops.mesh.primitive_cylinder_add(vertices=verts, radius=radius, depth=depth, location=loc)
    o = bpy.context.active_object
    o.rotation_euler = rot
    return finish(o, name, mat)


def ball(name, loc, radius, mat, scale=(1.0, 1.0, 1.0)):
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=2, radius=radius, location=loc)
    o = bpy.context.active_object
    o.scale = scale
    return finish(o, name, mat)


def limb(name, a, b, radius, mat):
    """Cylinder from point a to point b (metres)."""
    ax, ay, az = a
    bx, by, bz = b
    dx, dy, dz = bx - ax, by - ay, bz - az
    length = math.sqrt(dx * dx + dy * dy + dz * dz)
    mid = ((ax + bx) / 2.0, (ay + by) / 2.0, (az + bz) / 2.0)
    # rotate the cylinder's Z axis onto the segment direction: tilt about Y by the polar angle, then spin about Z
    polar = math.acos(max(-1.0, min(1.0, dz / length)))
    azim = math.atan2(dy, dx)
    return cyl(name, mid, radius, length, mat, rot=(0.0, polar, azim))


# --- body (metres) -----------------------------------------------------------------------------------------------------
X = 0.115  # leg spacing
for side, sx in (("L", -1.0), ("R", 1.0)):
    cube("Boot." + side, (sx * X, -0.04, 0.075), (0.15, 0.31, 0.15), M_LEATHER)
    limb("Shin." + side, (sx * X, 0.0, 0.10), (sx * X, 0.0, 0.54), 0.075, M_TROUSERS)
    ball("Knee." + side, (sx * X, 0.0, 0.54), 0.08, M_TROUSERS)
    limb("Thigh." + side, (sx * X, 0.0, 0.52), (sx * X, 0.0, 1.00), 0.09, M_TROUSERS)
cube("Hips", (0.0, 0.0, 1.03), (0.37, 0.25, 0.21), M_TROUSERS)
cube("CoatHem", (0.0, 0.0, 0.93), (0.43, 0.285, 0.19), M_COAT)
cube("Belt", (0.0, 0.0, 1.075), (0.405, 0.275, 0.065), M_LEATHER)
cube("Torso", (0.0, 0.0, 1.335), (0.42, 0.265, 0.47), M_COAT)
cube("Backpack", (0.0, 0.205, 1.31), (0.30, 0.17, 0.35), M_LEATHER)
cube("Satchel", (0.17, -0.155, 1.02), (0.13, 0.07, 0.15), M_LEATHER)
for side, sx in (("L", -1.0), ("R", 1.0)):
    shoulder = (sx * 0.245, 0.0, 1.52)
    elbow = (sx * 0.50, 0.0, 1.355)
    wrist = (sx * 0.70, 0.0, 1.17)
    ball("Shoulder." + side, shoulder, 0.095, M_COAT)
    limb("UpperArm." + side, shoulder, elbow, 0.068, M_COAT)
    ball("Elbow." + side, elbow, 0.072, M_COAT)
    limb("Forearm." + side, elbow, wrist, 0.058, M_COAT)
    ball("Hand." + side, (sx * 0.735, 0.0, 1.135), 0.07, M_SKIN, scale=(1.0, 0.75, 1.3))
cyl("Neck", (0.0, 0.0, 1.605), 0.062, 0.13, M_SKIN)
ball("Head", (0.0, 0.0, 1.70), 0.125, M_SKIN, scale=(1.0, 1.05, 1.12))
cyl("HatBrim", (0.0, 0.0, 1.755), 0.20, 0.025, M_LEATHER, verts=16)
cyl("HatCrown", (0.0, 0.0, 1.83), 0.115, 0.14, M_LEATHER, verts=16)

# apply every transform so the booleans work in world space
bpy.ops.object.select_all(action="DESELECT")
for o in parts:
    o.select_set(True)
bpy.context.view_layer.objects.active = parts[0]
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)

# --- fuse: exact Boolean unions onto the torso, materials transferred --------------------------------------------------
base = bpy.data.objects["Torso"]
operands = [o for o in parts if o is not base]
bpy.ops.object.select_all(action="DESELECT")
base.select_set(True)
bpy.context.view_layer.objects.active = base
fused = 0
for o in operands:
    mod = base.modifiers.new(name="union", type="BOOLEAN")
    mod.operation = "UNION"
    mod.solver = "EXACT"
    mod.object = o
    try:
        mod.material_mode = "TRANSFER"
    except Exception:
        pass
    bpy.ops.object.modifier_apply(modifier=mod.name)
    bpy.data.objects.remove(o, do_unlink=True)
    fused += 1
for m in [m for m in bpy.data.meshes if m.users == 0]:
    bpy.data.meshes.remove(m)
base.name = "Ranger"
base.data.name = "Ranger"
base.location = (0.0, 0.0, 0.0)

# tidy the shell: merge doubles, recalc normals, smooth by angle
bpy.ops.object.mode_set(mode="EDIT")
bpy.ops.mesh.select_all(action="SELECT")
bpy.ops.mesh.remove_doubles(threshold=0.0005)
bpy.ops.mesh.normals_make_consistent(inside=False)
bpy.ops.object.mode_set(mode="OBJECT")
try:
    bpy.ops.object.shade_smooth_by_angle(angle=math.radians(35.0))
except Exception:
    try:
        bpy.ops.object.shade_smooth()
    except Exception:
        pass

# frame the viewport on the ranger for the screenshot
try:
    for area in bpy.context.screen.areas:
        if area.type == "VIEW_3D":
            region = next(r for r in area.regions if r.type == "WINDOW")
            with bpy.context.temp_override(area=area, region=region):
                bpy.ops.view3d.view_selected(use_all_regions=False)
            break
except Exception as e:
    print("viewport framing skipped:", e)

me = base.data
dims = base.dimensions
outputs = {
    "object": base.name,
    "parts_fused": fused,
    "verts": len(me.vertices),
    "faces": len(me.polygons),
    "tris": sum(len(p.vertices) - 2 for p in me.polygons),
    "dimensions_m": [round(dims.x, 3), round(dims.y, 3), round(dims.z, 3)],
    "materials": [m.name for m in me.materials],
    "faces_per_material": {m.name: sum(1 for p in me.polygons if p.material_index == i) for i, m in enumerate(me.materials)},
}
print("RANGER", outputs)
