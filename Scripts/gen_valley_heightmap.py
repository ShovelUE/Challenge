"""Generate the 2017x2017 16-bit heightmap for L_Valley (Challenge game pass, Day 1).

World mapping (landscape placed at -100800,-100800 with 100 cm quads):
    world_cm = -100800 + 100 * quad
Height encoding (default landscape Z scale 100):
    uint16 = 32768 + Z_cm * 1.28        (range -256 m .. +256 m)
Output: Saved/Generated/valley_2017.r16 (raw little-endian uint16, row-major, y then x)
plus an 8-bit PNG preview when Pillow is available.

Layout: valley axis along X, river along the X axis (|y| < 12 m, 6 m deep), flat floor |y| < 150 m,
walls rising to ~200 m by |y| = 800 m, both valley ends closed except for the river notch.
"""
from array import array
import math
import os
import sys
import time

N = 2017            # vertices per side (2016 quads)
S = 8               # coarse noise sampling step in quads
SEED = 7
OUT_DIR = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "Saved", "Generated")


def hash2(ix: int, iy: int) -> float:
    h = (ix * 374761393 + iy * 668265263 + SEED * 1442695041) & 0xFFFFFFFF
    h = ((h ^ (h >> 13)) * 1274126177) & 0xFFFFFFFF
    h ^= h >> 16
    return h / 0xFFFFFFFF


def smooth(t: float) -> float:
    return t * t * (3.0 - 2.0 * t)


def smoothstep01(v: float) -> float:
    v = 0.0 if v < 0.0 else 1.0 if v > 1.0 else v
    return v * v * (3.0 - 2.0 * v)


def value_noise(x: float, y: float) -> float:
    ix, iy = math.floor(x), math.floor(y)
    sx, sy = smooth(x - ix), smooth(y - iy)
    a, b = hash2(ix, iy), hash2(ix + 1, iy)
    c, d = hash2(ix, iy + 1), hash2(ix + 1, iy + 1)
    return (a + (b - a) * sx) * (1.0 - sy) + (c + (d - c) * sx) * sy


def fbm2(x: float, y: float, freq: float) -> float:
    n = value_noise(x * freq, y * freq) + 0.5 * value_noise(x * freq * 2.1 + 17.3, y * freq * 2.1 + 9.1)
    return (n / 1.5) * 2.0 - 1.0


def coarse_field(fn):
    m = N // S + 2
    grid = []
    for cy in range(m):
        y = (cy * S - 1008) * 100.0
        grid.append([fn((cx * S - 1008) * 100.0, y) for cx in range(m)])
    return grid


def sample(grid, qx: int, qy: int) -> float:
    fx, fy = qx / S, qy / S
    ix, iy = int(fx), int(fy)
    tx, ty = fx - ix, fy - iy
    r0, r1 = grid[iy], grid[iy + 1]
    return (r0[ix] * (1.0 - tx) + r0[ix + 1] * tx) * (1.0 - ty) + (r1[ix] * (1.0 - tx) + r1[ix + 1] * tx) * ty


def main() -> int:
    t0 = time.time()
    spurs = coarse_field(lambda x, y: 3500.0 * fbm2(x, y, 1 / 40000) + 1400.0 * fbm2(x + 5000, y, 1 / 9000))
    floor = coarse_field(lambda x, y: 250.0 * fbm2(x, y, 1 / 20000))
    data = array("H")
    zmin, zmax = 1e9, -1e9
    for qy in range(N):
        y = (qy - 1008) * 100.0
        ay = abs(y)
        t = smoothstep01((ay - 15000.0) / 35000.0)          # 0 on the floor (|y| < 150 m), 1 on the plateau (|y| > 500 m)
        wall = 15000.0 * t                                   # 150 m walls (keeps the peak under the 256 m encoding cap)
        notch = smoothstep01((ay - 1500.0) / 1500.0)         # 0 inside the river notch
        river = -600.0 * (1.0 - (ay / 1200.0) ** 2) if ay < 1200.0 else 0.0
        row = array("H")
        for qx in range(N):
            x = (qx - 1008) * 100.0
            ends = 6000.0 * smoothstep01((abs(x) - 80000.0) / 20000.0) * notch * (1.0 - t)
            z = wall + sample(spurs, qx, qy) * t + sample(floor, qx, qy) * (1.0 - t) + ends + river
            if z < zmin:
                zmin = z
            if z > zmax:
                zmax = z
            v = int(32768.0 + z * 1.28)
            row.append(0 if v < 0 else 65535 if v > 65535 else v)
        data.extend(row)
    os.makedirs(OUT_DIR, exist_ok=True)
    out = os.path.join(OUT_DIR, "valley_2017.r16")
    with open(out, "wb") as f:
        data.tofile(f)
    print(f"wrote {out} ({len(data)} samples, {os.path.getsize(out)} bytes) in {time.time() - t0:.1f}s")
    print(f"Z range: {zmin / 100:.1f} m .. {zmax / 100:.1f} m")
    try:
        from PIL import Image
        img = Image.frombytes("I;16", (N, N), data.tobytes())
        img8 = img.point(lambda p: p / 256).convert("L")
        preview = os.path.join(OUT_DIR, "valley_2017_preview.png")
        img8.save(preview)
        print(f"preview {preview}")
    except Exception as exc:  # Pillow is optional
        print(f"no preview ({exc})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
