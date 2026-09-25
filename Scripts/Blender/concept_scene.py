# Day 12 - the concept-art plate: the Day 1 valley heightmap displaced in Blender, river, pines, fog, the ranger at a
# campfire, the Poly Haven "kiara_1_dawn" sky (already the world), Eevee 1920x1080 -> Saved/Generated/Art/concept_valley.png.
# Sent as the `code` of blender.execute_blender_code (GUI session, exec of this file). Honest copy: a Blender render, no image model.
import math
import os
import random
import time

import bpy
import numpy as np
from mathutils import Vector

ROOT = r"C:\Users\Daniel\Documents\Unreal Projects\Challenge"
HEIGHT_PNG = os.path.join(ROOT, "Saved", "Generated", "valley_2017_16bit.png")   # uint16 = 32768 + Z_cm * 1.28 (Day 1 encoding)
OUT_PNG = os.path.join(ROOT, "Saved", "Generated", "Art", "concept_valley.png")
SIZE_M = 2016.0          # the landscape is 2016 x 2016 m
H_SCALE_M = 65535.0 / 128.0      # metres per unit of the 0..1 pixel value
H_MID = 32768.0 / 65535.0        # pixel value of Z = 0
CAMP = Vector((-30.0, -30.0, 0.0))   # the campfire pad, metres
SEED = 1212

t0 = time.time()
scene = bpy.context.scene
rng = random.Random(SEED)


def principled(mat):
    mat.use_nodes = True
    n = next((n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED"), None)
    if n is None:
        n = mat.node_tree.nodes.new("ShaderNodeBsdfPrincipled")
        out = next(x for x in mat.node_tree.nodes if x.type == "OUTPUT_MATERIAL")
        mat.node_tree.links.new(n.outputs[0], out.inputs[0])
    return n


# --- clear everything except the ranger -------------------------------------------------------------------------------
for o in list(scene.objects):
    if o.name != "Ranger":
        bpy.data.objects.remove(o, do_unlink=True)
for coll in (bpy.data.meshes, bpy.data.lights, bpy.data.cameras):
    for d in [d for d in coll if d.users == 0]:
        coll.remove(d)

# --- heightmap -> numpy (foreach_get: no Python list of 16 M floats) ---------------------------------------------------
img = bpy.data.images.load(HEIGHT_PNG, check_existing=True)
img.colorspace_settings.name = "Non-Color"   # keep the 16-bit values linear
W, H = img.size
px = np.empty(W * H * 4, dtype=np.float32)
img.pixels.foreach_get(px)
hm = px.reshape(H, W, 4)[:, :, 0]          # rows: v = 0 is the BOTTOM row of the image in Blender


def height_at(x, y):
    """Metres at world (x, y) m: the plane's UV (0,0) sits at (-1008, -1008); row 0 of `hm` is v = 0."""
    u = (x + SIZE_M / 2.0) / SIZE_M
    v = (y + SIZE_M / 2.0) / SIZE_M
    c = min(W - 1, max(0, int(u * (W - 1))))
    r = min(H - 1, max(0, int(v * (H - 1))))
    return (float(hm[r, c]) - H_MID) * H_SCALE_M


# --- ground: plane, subdivided, displaced by the image, then baked to real geometry + vertex colours -------------------
bpy.ops.mesh.primitive_plane_add(size=SIZE_M, location=(0.0, 0.0, 0.0))
ground = bpy.context.active_object
ground.name = "Valley"
sub = ground.modifiers.new("subd", "SUBSURF")
sub.subdivision_type = "SIMPLE"
sub.levels = 8
sub.render_levels = 8
tex = bpy.data.textures.new("ValleyHeight", "IMAGE")
tex.image = img
disp = ground.modifiers.new("disp", "DISPLACE")
disp.texture = tex
disp.texture_coords = "UV"
disp.direction = "Z"
disp.strength = H_SCALE_M
disp.mid_level = H_MID
bpy.context.view_layer.objects.active = ground
bpy.ops.object.modifier_apply(modifier="subd")
bpy.ops.object.modifier_apply(modifier="disp")
me = ground.data
me.shade_smooth()
# vertex colours: grass low, rock on slopes, snow high
col = me.color_attributes.new(name="Col", type="FLOAT_COLOR", domain="POINT")
grass, rock, snow, gravel = Vector((0.11, 0.24, 0.07)), Vector((0.33, 0.31, 0.28)), Vector((0.86, 0.88, 0.92)), Vector((0.42, 0.40, 0.36))
for i, v in enumerate(me.vertices):
    z = v.co.z
    nz = v.normal.z
    c = grass
    if abs(v.co.y) < 12.0 and z < 0.5:
        c = gravel
    if nz < 0.80:
        c = rock
    if z > 95.0:
        c = snow if nz > 0.72 else rock * 0.9 + snow * 0.1
    elif z > 70.0:
        k = (z - 70.0) / 25.0
        c = c * (1.0 - k) + snow * k * 0.6
    col.data[i].color = (c.x, c.y, c.z, 1.0)
mat_g = bpy.data.materials.new("M_ValleyGround")
bsdf = principled(mat_g)
vc = mat_g.node_tree.nodes.new("ShaderNodeVertexColor")
vc.layer_name = "Col"
mat_g.node_tree.links.new(vc.outputs[0], bsdf.inputs["Base Color"])
bsdf.inputs["Roughness"].default_value = 0.95
me.materials.append(mat_g)

# --- river ----------------------------------------------------------------------------------------------------------
bpy.ops.mesh.primitive_plane_add(size=1.0, location=(0.0, 0.0, -3.0))
river = bpy.context.active_object
river.name = "River"
river.scale = (SIZE_M, 24.0, 1.0)
mat_w = bpy.data.materials.new("M_RiverWater")
b = principled(mat_w)
b.inputs["Base Color"].default_value = (0.05, 0.11, 0.17, 1.0)
b.inputs["Roughness"].default_value = 0.06
b.inputs["Metallic"].default_value = 0.15
river.data.materials.append(mat_w)

# --- pines: one mesh, ~520 linked instances on the grass band, sampled from the heightmap --------------------------
bpy.ops.mesh.primitive_cone_add(vertices=8, radius1=2.3, radius2=0.15, depth=7.5, location=(0.0, 0.0, 6.0))
crown = bpy.context.active_object
mat_p = bpy.data.materials.new("M_Pine")
bp = principled(mat_p)
bp.inputs["Base Color"].default_value = (0.05, 0.13, 0.05, 1.0)
crown.data.materials.append(mat_p)
bpy.ops.mesh.primitive_cylinder_add(vertices=6, radius=0.35, depth=3.0, location=(0.0, 0.0, 1.5))
trunk = bpy.context.active_object
mat_t = bpy.data.materials.new("M_Trunk")
bt = principled(mat_t)
bt.inputs["Base Color"].default_value = (0.16, 0.10, 0.05, 1.0)
trunk.data.materials.append(mat_t)
bpy.ops.object.select_all(action="DESELECT")
crown.select_set(True)
trunk.select_set(True)
bpy.context.view_layer.objects.active = crown
bpy.ops.object.join()
pine = bpy.context.active_object
pine.name = "Pine"
pines_coll = bpy.data.collections.new("Pines")
scene.collection.children.link(pines_coll)
placed = 0
tries = 0
while placed < 520 and tries < 6000:
    tries += 1
    x = rng.uniform(-420.0, 420.0)
    y = rng.uniform(-190.0, 190.0)
    if abs(y) < 26.0:                       # keep the river banks and the pads clear
        continue
    if (Vector((x, y, 0.0)) - CAMP).length < 14.0:
        continue
    z = height_at(x, y)
    if z > 60.0:
        continue
    inst = pine.copy()                      # linked mesh data
    inst.location = (x, y, z - 0.3)
    s = rng.uniform(0.7, 1.35)
    inst.scale = (s, s, s * rng.uniform(0.9, 1.3))
    inst.rotation_euler = (0.0, 0.0, rng.uniform(0.0, 6.28))
    pines_coll.objects.link(inst)
    placed += 1
pine.location = (-38.0, -44.0, height_at(-38.0, -44.0) - 0.3)

# --- campfire + ranger --------------------------------------------------------------------------------------------------
camp_z = height_at(CAMP.x, CAMP.y)
bpy.ops.mesh.primitive_uv_sphere_add(segments=12, ring_count=8, radius=0.45, location=(CAMP.x, CAMP.y, camp_z + 0.35))
ember = bpy.context.active_object
ember.name = "Fire"
mat_f = bpy.data.materials.new("M_Fire")
bf = principled(mat_f)
bf.inputs["Base Color"].default_value = (1.0, 0.45, 0.08, 1.0)
bf.inputs["Emission Color"].default_value = (1.0, 0.45, 0.08, 1.0)
bf.inputs["Emission Strength"].default_value = 12.0
ember.data.materials.append(mat_f)
for i in range(8):
    a = i / 8.0 * 6.283
    bpy.ops.mesh.primitive_cube_add(size=0.5, location=(CAMP.x + 0.95 * math.cos(a), CAMP.y + 0.95 * math.sin(a), camp_z + 0.2))
    st = bpy.context.active_object
    st.name = "Stone.%d" % i
    st.rotation_euler = (0.2, 0.1, a)
    st.data.materials.append(bpy.data.materials.get("M_RangerLeather") or mat_t)
light_data = bpy.data.lights.new("FireLight", "POINT")
light_data.energy = 2500.0
light_data.color = (1.0, 0.55, 0.2)
light_data.shadow_soft_size = 0.6
fire_light = bpy.data.objects.new("FireLight", light_data)
fire_light.location = (CAMP.x, CAMP.y, camp_z + 1.2)
scene.collection.objects.link(fire_light)
ranger = bpy.data.objects.get("Ranger")
if ranger is not None:
    ranger.location = (CAMP.x + 2.6, CAMP.y + 1.4, height_at(CAMP.x + 2.6, CAMP.y + 1.4))
    ranger.rotation_euler = (0.0, 0.0, math.radians(-40.0))    # turned toward the fire / the camera

# --- fog layer + sun + world ---------------------------------------------------------------------------------------------
bpy.ops.mesh.primitive_cube_add(size=1.0, location=(0.0, 0.0, 9.0))
fog = bpy.context.active_object
fog.name = "FogLayer"
fog.scale = (1400.0, 1400.0, 22.0)
fog.display_type = "WIRE"
mat_fog = bpy.data.materials.new("M_Fog")
mat_fog.use_nodes = True
nodes = mat_fog.node_tree.nodes
for n in [n for n in nodes if n.type == "BSDF_PRINCIPLED"]:
    nodes.remove(n)
vol = nodes.new("ShaderNodeVolumePrincipled")
vol.inputs["Density"].default_value = 0.0028
vol.inputs["Anisotropy"].default_value = 0.55
vol.inputs["Color"].default_value = (0.75, 0.80, 0.88, 1.0)
out = next(x for x in nodes if x.type == "OUTPUT_MATERIAL")
mat_fog.node_tree.links.new(vol.outputs[0], out.inputs["Volume"])
fog.data.materials.append(mat_fog)
sun_data = bpy.data.lights.new("Sun", "SUN")
sun_data.energy = 5.0
sun_data.color = (1.0, 0.86, 0.70)
sun_data.angle = math.radians(1.5)
sun = bpy.data.objects.new("Sun", sun_data)
sun.rotation_euler = (math.radians(62.0), 0.0, math.radians(150.0))
scene.collection.objects.link(sun)
world = scene.world
if world is None:
    world = bpy.data.worlds.new("ConceptWorld")
    scene.world = world
world.use_nodes = True
wn = world.node_tree.nodes
bg = next((n for n in wn if n.type == "BACKGROUND"), None)
if bg is None:
    bg = wn.new("ShaderNodeBackground")
    wout = next((n for n in wn if n.type == "OUTPUT_WORLD"), None) or wn.new("ShaderNodeOutputWorld")
    world.node_tree.links.new(bg.outputs[0], wout.inputs[0])
has_hdri = any(n.type == "TEX_ENVIRONMENT" and n.image for n in wn)
if not has_hdri:                       # headless worker: no Poly Haven world -> a Nishita dawn sky
    sky = wn.new("ShaderNodeTexSky")
    try:
        sky.sky_type = "NISHITA"
        sky.sun_elevation = math.radians(14.0)
        sky.sun_rotation = math.radians(150.0)
        sky.sun_intensity = 0.6
        sky.altitude = 900.0
    except Exception:
        pass
    world.node_tree.links.new(sky.outputs[0], bg.inputs["Color"])
bg.inputs["Strength"].default_value = 1.1 if has_hdri else 0.7
sky_used = "PolyHaven HDRI" if has_hdri else "Nishita sky"

# --- camera: at the campfire looking north-east across the river toward the bandit-camp bank ---------------------------
cam_data = bpy.data.cameras.new("ConceptCam")
cam_data.lens = 30.0
cam_data.clip_end = 5000.0
cam = bpy.data.objects.new("ConceptCam", cam_data)
cam.location = (CAMP.x - 4.5, CAMP.y - 7.0, camp_z + 2.6)
scene.collection.objects.link(cam)
target = bpy.data.objects.new("CamTarget", None)
target.location = (CAMP.x + 40.0, CAMP.y + 90.0, camp_z + 2.0)
scene.collection.objects.link(target)
track = cam.constraints.new("TRACK_TO")
track.target = target
track.track_axis = "TRACK_NEGATIVE_Z"
track.up_axis = "UP_Y"
scene.camera = cam

# --- render settings ---------------------------------------------------------------------------------------------------
engine_used = None
for ident in ("BLENDER_EEVEE_NEXT", "BLENDER_EEVEE", "CYCLES"):
    try:
        scene.render.engine = ident
        engine_used = ident
        break
    except TypeError:
        continue
scene.render.resolution_x = 1920
scene.render.resolution_y = 1080
scene.render.resolution_percentage = 100
scene.render.film_transparent = False
scene.render.image_settings.file_format = "PNG"
scene.render.image_settings.color_mode = "RGB"
scene.render.filepath = OUT_PNG
if engine_used and engine_used.startswith("BLENDER_EEVEE"):
    try:
        scene.eevee.taa_render_samples = 48
    except Exception:
        pass
    try:
        scene.eevee.use_volumetric_shadows = True
        scene.eevee.volumetric_tile_size = "8"
    except Exception:
        pass
elif engine_used == "CYCLES":
    scene.cycles.samples = 32
    scene.cycles.device = "CPU"
try:
    scene.view_settings.view_transform = "AgX"
    scene.view_settings.look = "AgX - Medium High Contrast"
except Exception:
    pass

# frame the viewport on the camera for the screenshot
try:
    for area in bpy.context.screen.areas:
        if area.type == "VIEW_3D":
            region = next(r for r in area.regions if r.type == "WINDOW")
            with bpy.context.temp_override(area=area, region=region):
                bpy.ops.view3d.view_camera()
            area.spaces.active.shading.type = "MATERIAL"
            break
except Exception as e:
    print("viewport framing skipped:", e)

t1 = time.time()
do_render = bool(inputs.get("render", True)) if "inputs" in globals() else True
if do_render:
    os.makedirs(os.path.dirname(OUT_PNG), exist_ok=True)
    bpy.ops.render.render(write_still=True)
t2 = time.time()
outputs = {
    "engine": engine_used,
    "resolution": [1920, 1080],
    "render_png": OUT_PNG if os.path.exists(OUT_PNG) else None,
    "render_bytes": os.path.getsize(OUT_PNG) if os.path.exists(OUT_PNG) else 0,
    "ground_verts": len(me.vertices),
    "pines": placed,
    "camp_z": round(camp_z, 2),
    "ranger_present": ranger is not None,
    "build_seconds": round(t1 - t0, 1),
    "render_seconds": round(t2 - t1, 1),
    "world": scene.world.name if scene.world else None,
    "sky": sky_used,
}
print("CONCEPT", outputs)
