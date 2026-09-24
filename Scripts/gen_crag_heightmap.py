"""Day 8: write a 65x65 16-bit greyscale heightmap (scree cone + ridge) for meshterrain.import_heightmap_terrain.

Usage: python Scripts/gen_crag_heightmap.py [out.png]   (host Python with Pillow)
"""
import math
import os
import sys

from PIL import Image

N = 65
out = sys.argv[1] if len(sys.argv) > 1 else os.path.join('Saved', 'Generated', 'day8_scree_65.png')
img = Image.new('I;16', (N, N))
px = img.load()
for y in range(N):
    for x in range(N):
        u, v = (x - 32) / 32.0, (y - 32) / 32.0
        cone = max(0.0, 1.0 - math.hypot(u, v))
        ridge = max(0.0, 1.0 - abs(u + 0.35 * v) * 3.0) * max(0.0, 1.0 - abs(v) * 1.2) * 0.6
        h = min(1.0, cone * 0.8 + ridge + 0.05 * math.sin(x * 0.9) * math.cos(y * 1.1))
        px[x, y] = int(max(0.0, h) * 65535)
os.makedirs(os.path.dirname(out) or '.', exist_ok=True)
img.save(out)
print('wrote', out, img.mode, img.size)
