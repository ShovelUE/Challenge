---
name: unreal-hud-calibration
description: Use when aligning/measuring/verifying UMG against PIE screenshots — pixel-perfect HUD placement, DPI math, CanvasPanelSlot offset semantics, clock/dial/radial pivots, calibration poses. Triggers on HUD calibration, pixel-perfect HUD, capture_viewport include_hud, UMG DPI, anchor/offset math, CanvasPanelSlot offsets, rotation pivot, clock hands, align widget, calibration pose.
---

# Unreal HUD Calibration & Pixel-Level Verification

Aligning UMG widgets to a known pixel target — clock hands on a face, dials on a panel, radial elements on art-baked anchors. Pairs `editor.capture_viewport` + texture export + analytical UMG math so you measure against ground truth, not eyeball screenshots.

Siblings: `unreal-ui` (widget CRUD, slot APIs), `unreal-debugging` (`editor_query`, PIE lifecycle), `unreal-python` (UE Python from MCP), `unreal-pie-input` (drive inputs during verification).

## 1. Capture viewport with HUD composited

`editor.capture_viewport` — reliable on macOS UE 5.7. **`include_hud:true` required** to get UMG in the PNG; without → bare 3D buffer.

**macOS / new-window PIE:** this is the only path that works. `HighResShot`, `AutomationLibrary.TakeHighResScreenshot`, `SystemLibrary` screenshot helpers all grab the editor viewport, not PIE. Don't burn cycles — `editor.capture_viewport` routes through `GetPIEViewport()` (then PIE `GameViewport` fallback), no "Selected Viewport" toggle needed on macOS. See §12.

**Windows / separate-window or Standalone PIE:** `GetPIEViewport()` may not resolve the window you see. Capture falls back to the PIE `GameViewport`, else to the level-editor viewport with `viewport_type:"editor"` + a `warning` — that PNG is NOT the game, always check `warning`. Prefer PIE as 'Selected Viewport', or run the MCP inside the editor that owns the PIE window. (A different editor/machine than the one you're watching will never match — same root cause.)

Call the `editor_query` MCP tool (through the Shovel MCP server — don't curl the HTTP
port directly):

```json
{ "action": "capture_viewport", "include_hud": true, "output_path": "<TMP>/pie_capture.png" }
```

`<TMP>` = absolute writable dir: `/tmp` mac/Linux, `%TEMP%` Windows (no `/tmp` there). Python below: `TMP = tempfile.gettempdir()`.

Response `viewport_type` = `pie` / `sie` / `editor`.

**Resolution:** measure at NATIVE size (omit `resolution`) — HUD px = game px. Need a fixed size? `resolution:[w,h]` + `fit`:
- `stretch` (default) — legacy; with `include_hud` UMG is laid out at `[w,h]` → different DPI scale, wide widgets clip. Useless for calibration.
- `letterbox` — UMG laid out at native size, then uniformly scaled + black bars. Map output px → native: `native = (px - content_rect.xy) * source_rect.w / content_rect.w`.
- `crop` — same but uniform cover + centre crop; `source_rect` = native region kept.
Result echoes `fit`, `content_rect{x,y,w,h}`, `source_rect{x,y,w,h}`, `original_resolution`.

## 2. Export textures as PNG (ground truth)

`blueprint_get_size_x/y` only gives native dims, not slot stretch. Export → read pixels → DPI-agnostic, viewport-independent.

```python
import tempfile, unreal
TMP = tempfile.gettempdir()
for ap, op in [("/Game/UI/HUD/Textures/T_Panel", f"{TMP}/panel.png"), ...]:
    tex = unreal.EditorAssetLibrary.load_asset(ap)
    task = unreal.AssetExportTask()
    task.object = tex; task.filename = op
    task.replace_identical = True; task.prompt = False
    task.automated = True; task.use_file_archive = True
    task.exporter = unreal.TextureExporterPNG()
    unreal.Exporter.run_asset_export_task(task)
```

## 3. UMG ↔ screen pixels — DPI varies

Default UE5 DPI curve: 1.0 @ 1080-tall → 2.0 @ 2160-tall. Field: editor-PIE 1460-tall ≈ DPI 1.0; standalone 1424-tall ≈ DPI 1.34. **Never trust one viewport's screen px math to predict another's.**

Fix: anchor in UMG normalized space. Both viewports compute own screen px from own DPI.

Face baked at tex (90, 40) in 144×864 panel; panel slot `anchors min=(1,0)/max=(1,1), offsets=(-280, 0, 280, 0)` (point X, stretch Y):

```
face_umg_x_fromR  = -280 + (90/144) * 280   # = -105
face_normalized_y = 40 / 864                # = 0.0463  (anchor Y, NOT a px)
```

Hand slot:
```
anchors: min=(1, 0.0463), max=(1, 0.0463)
offsets: left = face_umg_x_fromR - W/2, top = -H/2, right = W, bottom = H
alignment: (0, 0)
```

Y scales with viewport height (matches panel Y stretch); X stays in UMG.

## 4. CanvasPanelSlot offset semantics — bites hard

| Anchor on axis | `offsets.left/top` | `offsets.right/bottom` |
|---|---|---|
| Point (`min == max`) | position from anchor | **size** along axis |
| Stretch (`min != max`) | dist from min-edge anchor | dist from max-edge anchor |

**Trap:** point anchor — growing `R` while `L` held constant moves canvas center right by `(R_new - R_old)/2`. Looks like translation, actually coupled.

Preserve center while resizing:
```python
W, H = 80, 80
center_x_fromR, center_y = -112, 0
L = center_x_fromR - W/2   # -152
T = center_y       - H/2   # -40
R, B = W, H
```

Apply:
```bash
ui_query({action:"set_slot_property", asset_path:"/Game/UI/HUD/WBP_MGHUD",
          widget_name:"HourHand",
          offsets:{left:-152, top:-40, right:80, bottom:80}})
```

## 5. Crop + zoom for inspection

```python
import tempfile
from PIL import Image
TMP = tempfile.gettempdir()
im = Image.open(f'{TMP}/pie_capture.png').convert('RGB')
w, h = im.size
crop = im.crop((w-200, 0, w, 200))

crop.resize((crop.size[0]*4, crop.size[1]*4), Image.NEAREST) \
    .save(f'{TMP}/clock_4x_pixels.png')   # measurement
crop.resize((crop.size[0]*4, crop.size[1]*4), Image.LANCZOS) \
    .save(f'{TMP}/clock_4x.png')          # human eye
```

`NEAREST` for pixel computation, `LANCZOS` for visual review only.

## 6. Connected-component feature detection

```python
import numpy as np
from PIL import Image
from scipy import ndimage

W, H = Image.open(f'{TMP}/pie_capture.png').size   # TMP = tempfile.gettempdir()
crop = np.array(Image.open(f'{TMP}/pie_capture.png').convert('RGB').crop((W-200, 20, W-20, 180)))
gs  = crop.mean(axis=2)
sat = (np.max(crop, axis=2) - np.min(crop, axis=2)).astype(float)

mask = (gs > 200) & (sat < 18)        # bright + grayscale-ish
lbl, n = ndimage.label(mask)

best = None
for i in range(1, n+1):
    ys, xs = np.where(lbl == i)
    if len(xs) < 100: continue
    cx_b, cy_b = xs.mean(), ys.mean()
    if cx_b < crop.shape[1]*0.4: continue   # restrict by expected region
    if cy_b > crop.shape[0]*0.6: continue
    if best is None or len(xs) > best[2]:
        best = (cx_b, cy_b, len(xs), (xs.min(), ys.min(), xs.max(), ys.max()))
```

**Trap 1:** bright+low-sat latches onto cobblestones / metallic accents. Restrict by region.
**Trap 2:** bbox centroid ≠ geometric center. Asymmetric darkening (Roman numerals, gradient edges) biases bbox. Fit ellipse or compute analytically from texture (§3) — texture is ground truth.

## 7. Hand-pixel median ≠ rotation pivot

Long thin hand centered horizontally in texture → pixel-median Y offset from pivot along hand's long axis. e.g. hand pixels y=28–68 in 128×128 with pivot (64,64): median y=48, **16 px above pivot**. `median(hand_pixels)` = a point on hand, not pivot.

Recovery:
- closest hand pixel to face center (if hand emerges from pivot)
- PCA principal axis + perpendicular
- **best**: compute pivot analytically from canvas you placed

## 8. Calibrate at verifiable poses

| Pose | Geometry | Use for |
|---|---|---|
| **6:00** | minute @ 0°, hour @ 180° → vertical line through pivot | horizontal centering — line bisects face vertically |
| **9:15** | minute @ 90°, hour @ ~277° → nearly horizontal | vertical centering check |
| **12:00** | both @ 0°, stacked | single-hand visual checks |

Override source value to a known pose for one frame. Can't? Capture a sequence and pick the closest match (§9).

## 9. When you can't programmatically set state

Field traps: plain C++ member (no UPROPERTY) → reflection can't write. `protected` widget refs → `set_render_transform_angle` blocked. Live Coding Windows-only → macOS = close editor to rebuild.

Fallback: capture sequence, pick best frame via PCA on dark pixels inside face circle.

```python
import numpy as np
from PIL import Image

best, best_score = None, 1e9
for i in range(1, 13):
    im = Image.open(f'{TMP}/pie_seq_{i}.png').convert('RGB')
    w, h = im.size
    crop = np.array(im.crop((w-200, 20, w-20, 180)))
    gs = crop.mean(axis=2)
    # ... face detect (§6) → cx, cy, face_radius ...
    yy, xx = np.indices(crop.shape[:2])
    in_face = ((xx-cx)**2 + (yy-cy)**2) < face_radius**2
    hand = (gs < np.median(gs[in_face]) - 80) & in_face
    ys2, xs2 = np.where(hand)
    if len(xs2) < 10: continue
    cov = np.cov(xs2 - cx, ys2 - cy)
    _, evecs = np.linalg.eigh(cov)
    score = abs(evecs[:, -1][0])   # 0 = perfect vertical
    if score < best_score:
        best_score, best = score, i
```

Permanent fix: add `UFUNCTION(BlueprintCallable) DebugSetHandAngles(float h, float m)` that sets values + suppresses tick updates. One rebuild → every future calibration session saved.

## 10. Find live UObjects during PIE

`unreal.ObjectIterator(SomeClass)` — macOS stand-in for `TObjectIterator<>` when `SubsystemBlueprintLibrary` missing.

```python
for obj in unreal.ObjectIterator(unreal.MGHUDWidget):
    print(obj.get_name(), obj.get_outer().get_name())
# WBP_MGHUD_C_0  GameInstance_3   <-- live PIE instance
# Default__WBP_MGHUD_C  /Game/UI/HUD/WBP_MGHUD
```

Filter by `get_outer()` — live instance outers to `GameInstance_*`; CDOs outer to package paths.

**Reflection privacy still applies.** `set_editor_property` on `protected` UPROPERTY → "protected and cannot be read". Make it `public` (`BlueprintReadOnly` for safety) or expose `UFUNCTION`.

## 11. Save is blocked during PIE

```python
unreal.EditorAssetLibrary.save_asset("/Game/UI/HUD/WBP_MGHUD")
# False, log: "The Editor is currently in a play mode."
```

Flow:
```bash
editor_query({action:"stop_play"})

# poll until off (see feedback_mcp_poll_grep_escape — easy to hang)
until curl ... '{"action":"is_pie_active"}' \
    | jq -r '.result.content[0].text' | grep -q '"active":false'; do sleep 1; done

ui_query({action:"set_slot_property", ...})
ui_query({action:"compile_widget", ...})
python_query.execute_script -d 'unreal.EditorAssetLibrary.save_asset(...)'

editor_query({action:"start_play"})   # restart for verify
# then DebugOpen<Foo>HUD() if target needs gameplay context (§12)
```

**Already-running PIE / standalone do NOT auto-reload WBP changes.** Restart that window.

## 12. PIE verification discipline

UMG designer preview = fixed DPI, no runtime bindings / MVVM / HUD lifecycle. Only PIE counts. Editor-preview screenshots aren't verification.

**Dead-end alternatives** (all hit editor viewport, not PIE — esp. macOS new-window PIE):
- `HighResShot` console — async via `FScreenshotRequest`, races state, wrong viewport
- `AutomationLibrary.TakeHighResScreenshot` / `SystemLibrary` Python bindings — same
- "Editor Preferences → Play in Selected Viewport, restart PIE, retry HighResShot" — on macOS, don't: `capture_viewport` already reads PIE, so it's a round-trip + setting change for no gain. (Windows separate-window PIE differs — see below.)

Use `editor.capture_viewport include_hud:true` (§1). Done.

**Windows exception:** if `capture_viewport` returns `viewport_type:"editor"` + a `warning` while PIE is running, it couldn't resolve the separate PIE window. There, 'Play in Selected Viewport' (or running the MCP inside the editor that owns the PIE window) is a genuine fix. A different editor/machine than the one you're watching never matches.

**Write openers, not just state setters.** §9 baked `DebugSetHandAngles` for pose; do the same to reach the widget. If the target needs gameplay context (inventory, death screen, modal), bake a helper — don't drive there manually each iteration:

- **C++ (preferred):** `UFUNCTION(BlueprintCallable, CallInEditor) void DebugOpen<Foo>HUD()` on PC/HUD — `CreateWidget` + `AddToViewport`, or flip a viewmodel flag. Call via `unreal.GameplayStatics.get_player_controller(world,0).debug_open_foo_hud()`.
- **Python stop-gap:** `ObjectIterator` (§10) + `CreateWidget` + `AddToViewport` in `<TMP>/mg_open_<widget>.py`. Promote to UFUNCTION after the second iteration.

One rebuild → every future session reaps it (§9 logic).

## 13. Iteration discipline

- **Overcorrecting.** "Tiny bit too far right" = shift 5–10 UMG, not 30. One careful pass + verify beats several aggressive passes.
- **Confusing direction.** User reports "too left" after leftward shift → may mean "the size also changed and the visible element extends further left," not "go right." Pause, check if you changed two things at once. §4's `R 64→80` while `L` barely budged shifted center **right** even though "L decreased" looked left.

## Geometry helpers

```python
def slot_center_from_offsets(L, T, R, B):
    # Point anchor (min == max), alignment (0,0). Returns center in UMG units
    # relative to anchor. Anchor (1, n): negative cx = left of viewport right.
    return (L + R/2, T + B/2)

def offsets_for_center(cx, cy, W, H):
    return {"left": cx - W/2, "top": cy - H/2, "right": W, "bottom": H}

def umg_x_fromR_for_texture_x(tex_x, tex_w, panel_umg_w, panel_left_fromR):
    # tex px X → UMG X for panel slot with point anchor on X.
    return panel_left_fromR + (tex_x / tex_w) * panel_umg_w

def normalized_y_for_texture_y(tex_y, tex_h):
    # tex px Y → normalized [0,1] anchor Y, when panel slot stretches Y.
    return tex_y / tex_h
```

## Canonical workflow

1. Export source textures (§2) — pixel coords = ground truth.
2. Compute target UMG analytically (§3) — DPI/viewport-independent.
3. Stop PIE, edit + compile + save WBP (§11).
4. Restart PIE, capture with `include_hud:true` (§1).
5. Crop + 4× NEAREST for measurement, LANCZOS for inspection (§5).
6. Calibrate at verifiable pose (§8) — 6:00 horizontal, 9:15 vertical.
7. Iterate by small delta (§13). Can't drive state? Sequence + PCA pick (§9).

## Closing principle

Known-pose calibration > measuring rotating elements. **Verifiability beats cleverness.** Once §9's permanent fix is baked, every future session reaps it.
