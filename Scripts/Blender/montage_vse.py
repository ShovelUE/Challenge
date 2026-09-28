"""Day 14 montage: four PNG image sequences -> one 1920x1080 30 fps H.264 mp4 through Blender's VSE.

Runs in two ways:
  * blender.run_script (Shovel's headless worker): the globals `inputs` (dict), `output_dir`, `outputs` (dict to
    fill) and `progress(fraction, msg)` are pre-injected; send it as
    exec(open(r"<project>/Scripts/Blender/montage_vse.py").read(), globals())
  * headless from a shell:  blender.exe -b -P Scripts/Blender/montage_vse.py -- <inputs.json>

inputs:
  fps            30
  size           [1920, 1080]
  clips          [{name, dir, pattern ("*.png"), start (index into the sorted file list), count, fit ("FILL"|"FIT")}]
  out_path       absolute path of the final mp4 (the folder is created)
  contact_frames [1, 226, ...] frame numbers rendered as PNG stills from the finished mp4 (proof it plays)
outputs: {mp4, bytes, frames, size, fps, clips:[{name, files, first, last, frame_start}], contact_pngs, blender}
"""
import bpy
import glob
import json
import os
import shutil
import sys


def _load_inputs():
    g = globals()
    if isinstance(g.get("inputs"), dict) and g["inputs"]:
        outs = g.get("outputs")
        if not isinstance(outs, dict):
            outs = {}
            g["outputs"] = outs
        return g["inputs"], g.get("output_dir"), outs, g.get("progress")
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    if not argv:
        raise RuntimeError("no inputs: pass -- <inputs.json> when running headless")
    with open(argv[0], encoding="utf-8") as fh:
        inp = json.load(fh)
    return inp, os.path.dirname(os.path.abspath(inp["out_path"])), {}, None


def _report(progress, frac, msg):
    print("MONTAGE %3d%% %s" % (int(frac * 100), msg))
    if callable(progress):
        try:
            progress(frac, msg)
        except Exception:
            pass


def _strips(se):
    # Blender 4.4+ names the collection `strips` (an EMPTY collection is falsy - never use `or` here); older: `sequences`
    if hasattr(se, "strips"):
        return se.strips
    return se.sequences


def build_and_render():
    inp, out_dir, outs, progress = _load_inputs()
    fps = int(inp.get("fps", 30))
    width, height = [int(v) for v in inp.get("size", [1920, 1080])]
    out_path = os.path.abspath(inp["out_path"])
    os.makedirs(os.path.dirname(out_path), exist_ok=True)
    if out_dir:
        os.makedirs(out_dir, exist_ok=True)

    scene = bpy.context.scene
    scene.render.resolution_x = width
    scene.render.resolution_y = height
    scene.render.resolution_percentage = 100
    scene.render.fps = fps
    scene.render.fps_base = 1.0
    scene.render.use_sequencer = True
    scene.render.use_compositing = False
    # the frames are display-referred sRGB PNGs: pass them through untouched (the default AgX view transform
    # would tone-map them a second time and wash the montage out)
    try:
        scene.display_settings.display_device = "sRGB"
        scene.view_settings.view_transform = "Standard"
        scene.view_settings.look = "None"
        scene.view_settings.exposure = 0.0
        scene.view_settings.gamma = 1.0
        scene.sequencer_colorspace_settings.name = "sRGB"
    except Exception as e:
        print("MONTAGE colour management not applied: %s" % e)
    se = scene.sequence_editor or scene.sequence_editor_create()
    strips = _strips(se)
    for s in list(strips):
        strips.remove(s)

    frame = 1
    clip_records = []
    for i, clip in enumerate(inp["clips"]):
        files = sorted(glob.glob(os.path.join(clip["dir"], clip.get("pattern", "*.png"))))
        start = int(clip.get("start", 0))
        count = int(clip.get("count", len(files) - start))
        files = files[start:start + count]
        if not files:
            raise RuntimeError("clip %s: no frames in %s" % (clip["name"], clip["dir"]))
        strip = strips.new_image(name=clip["name"], filepath=files[0], channel=1, frame_start=frame,
                                 fit_method=clip.get("fit", "FILL"))
        # optional `hold`: every source image is held for `hold` output frames (a 5 fps screen recording played at
        # 30 fps = 6); new_image() already holds the first file once, so it gets hold-1 extra elements
        hold = max(1, int(clip.get("hold", 1)))
        for _ in range(hold - 1):
            strip.elements.append(os.path.basename(files[0]))
        for f in files[1:]:
            for _ in range(hold):
                strip.elements.append(os.path.basename(f))
        length = len(files) * hold
        if len(strip.elements) != length:
            raise RuntimeError("clip %s: %d strip elements, expected %d (%d files x hold %d)" % (
                clip["name"], len(strip.elements), length, len(files), hold))
        strip.frame_final_duration = length
        clip_records.append({"name": clip["name"], "files": len(files), "hold": hold, "frames": length,
                             "first": os.path.basename(files[0]), "last": os.path.basename(files[-1]), "frame_start": frame})
        frame += length
        _report(progress, 0.1 + 0.2 * (i + 1) / max(1, len(inp["clips"])), "strip %s: %d frames (%d files x hold %d) from %d" % (clip["name"], length, len(files), hold, clip_records[-1]["frame_start"]))

    total = frame - 1
    scene.frame_start = 1
    scene.frame_end = total
    scene.frame_current = 1

    r = scene.render
    if hasattr(r.image_settings, "media_type"):
        r.image_settings.media_type = "VIDEO"      # Blender 5.0+: the file_format enum depends on the media type
    r.image_settings.file_format = "FFMPEG"
    r.ffmpeg.format = "MPEG4"
    r.ffmpeg.codec = "H264"
    r.ffmpeg.constant_rate_factor = "HIGH"
    r.ffmpeg.ffmpeg_preset = "GOOD"
    r.ffmpeg.gopsize = fps
    r.ffmpeg.audio_codec = "NONE"
    r.use_file_extension = True
    stem = os.path.splitext(out_path)[0]
    r.filepath = stem
    _report(progress, 0.35, "encoding %d frames at %d fps -> %s" % (total, fps, out_path))
    bpy.ops.render.render(animation=True)

    produced = sorted(glob.glob(stem + "*.mp4"), key=os.path.getmtime)
    if not produced:
        raise RuntimeError("Blender wrote no mp4 next to %s" % stem)
    if os.path.abspath(produced[-1]) != out_path:
        shutil.move(produced[-1], out_path)
    size_bytes = os.path.getsize(out_path)
    _report(progress, 0.8, "mp4 written: %d bytes" % size_bytes)

    # self-check: read the container back
    clip = bpy.data.movieclips.load(out_path)
    check = {"frames": int(clip.frame_duration), "size": [int(clip.size[0]), int(clip.size[1])], "fps": float(clip.fps)}

    # contact stills from the finished mp4
    contact = []
    contact_frames = [int(f) for f in inp.get("contact_frames", [])]
    if contact_frames:
        for s in list(strips):
            strips.remove(s)
        mov = strips.new_movie(name="montage", filepath=out_path, channel=1, frame_start=1)
        if hasattr(r.image_settings, "media_type"):
            r.image_settings.media_type = "IMAGE"
        r.image_settings.file_format = "PNG"
        r.image_settings.color_mode = "RGB"
        for f in contact_frames:
            f = max(1, min(f, total))
            scene.frame_set(f)
            r.filepath = "%s_f%04d" % (stem, f)
            bpy.ops.render.render(write_still=True)
            contact.append(r.filepath + ".png")
        strips.remove(mov)

    if out_dir and os.path.abspath(out_dir) != os.path.dirname(out_path):
        shutil.copy2(out_path, os.path.join(out_dir, os.path.basename(out_path)))
        for c in contact:
            if os.path.exists(c):
                shutil.copy2(c, os.path.join(out_dir, os.path.basename(c)))

    outs.update({"mp4": out_path, "bytes": size_bytes, "frames": check["frames"], "size": check["size"],
                 "fps": check["fps"], "timeline_frames": total, "clips": clip_records, "contact_pngs": contact,
                 "blender": bpy.app.version_string})
    _report(progress, 1.0, "done: %s" % json.dumps(outs))
    return outs


build_and_render()
