"""Generates the island height map for The Floating Island.

Image convention (matches PlaneMesh): u = column = world X, v = row = world Z.
Row 0 (top of the image) is the FRONT of the island (z = 0, near the default camera),
the bottom rows are the BACK, where the three mountains stand.

Run:  python gen_heightmap.py [output.png]
Needs: numpy, pillow
"""
import sys
import numpy as np
from PIL import Image

SIZE = 1024
SEED = 11

# ---- tweakable parameters (image space 0..1, heights 0..1) ----
PLATEAU = 0.11           # base height of the island ground
ROLL = 0.025             # amplitude of the rolling hills on the ground
MOUNTAINS = [            # (u, v, relative peak height, radius)
    (0.22, 0.70, 0.66, 0.20),
    (0.50, 0.83, 1.00, 0.23),   # the big one in the middle
    (0.78, 0.70, 0.60, 0.20),
]
RIVER_BED = 0.06         # constant height of the river floor
RIVER_BED_HALF = 0.011   # half width of the flat floor
RIVER_BANK_HALF = 0.032  # half width where the banks blend back to the terrain
RIVER_SOURCE_V = 0.66    # the river starts here, at the foot of the middle mountain
RIVER_END_V = 0.085      # the river ends here with a round end; between it and the island's front edge there is land
MEANDER_AMP = 0.045
MEANDER_FREQ = 2.0       # sine periods along the river

rng = np.random.default_rng(SEED)


def value_noise(cells):
    grid = rng.random((cells + 2, cells + 2))
    t = np.linspace(0, cells, SIZE, endpoint=False)
    i = t.astype(int)
    f = t - i
    f = f * f * (3 - 2 * f)
    i1 = i + 1
    top = grid[i][:, i] * (1 - f)[None, :] + grid[i][:, i1] * f[None, :]
    bot = grid[i1][:, i] * (1 - f)[None, :] + grid[i1][:, i1] * f[None, :]
    return top * (1 - f)[:, None] + bot * f[:, None]


def fbm(base_cells, octaves, gain=0.5):
    out = np.zeros((SIZE, SIZE))
    amp, total = 1.0, 0.0
    for o in range(octaves):
        out += amp * value_noise(base_cells * 2 ** o)
        total += amp
        amp *= gain
    return out / total


def smoothstep(a, b, x):
    t = np.clip((x - a) / (b - a), 0.0, 1.0)
    return t * t * (3 - 2 * t)


u = np.linspace(0, 1, SIZE)[None, :].repeat(SIZE, 0)
v = np.linspace(0, 1, SIZE)[:, None].repeat(SIZE, 1)

# ---- round island: circle inscribed in the image, edge wobbled a little ----
wob = fbm(4, 4) - 0.5
r = np.sqrt(((u - 0.5) / 0.5) ** 2 + ((v - 0.5) / 0.5) ** 2) + 0.06 * wob
fade = 1.0 - smoothstep(0.93, 0.965, r)   # short, steep drop: a cliff; reaches 0 before the circle the pixel shader clips at (r = 1)

# ---- ground: plateau + hills + fine detail ----
ground = (PLATEAU + ROLL * (fbm(4, 5) - 0.5) * 2 + 0.010 * (fbm(24, 3) - 0.5)) * fade

# ---- mountains: warped cones with ridged detail ----
wu = u + 0.05 * (fbm(5, 3) - 0.5)
wv = v + 0.05 * (fbm(5, 3) - 0.5)
ridge = 1.0 - np.abs(fbm(7, 6, 0.55) * 2 - 1)    # ridged noise, 0..1
ridge = ridge ** 1.6
h = ground.copy()
for (mu, mv, peak, rad) in MOUNTAINS:
    d = np.sqrt((wu - mu) ** 2 + (wv - mv) ** 2) / rad
    cone = np.clip(1.0 - d, 0.0, 1.0)
    cone = cone * cone * (3 - 2 * cone)          # smooth edges, steep middle
    h += peak * cone * (0.40 + 0.60 * ridge) * fade

# ---- river: meandering centre line, round source, flat bed, soft banks ----
centre = 0.5 + MEANDER_AMP * np.sin(v * MEANDER_FREQ * 2 * np.pi + 0.8) * smoothstep(0.0, 0.12, v)
dv = np.maximum(0.0, v - RIVER_SOURCE_V)
dv_end = np.maximum(0.0, RIVER_END_V - v)
dist = np.sqrt((u - centre) ** 2 + dv ** 2 + dv_end ** 2)   # round ends at the source and at the front
widen = 1.0 + 0.30 * (1.0 - v)                    # a bit wider toward the front
mask = 1.0 - smoothstep(RIVER_BED_HALF * widen, RIVER_BANK_HALF * widen, dist)
bed = np.minimum(h, RIVER_BED)                    # never raise terrain that is already lower
h = h * (1 - mask) + bed * mask

# mud mask (written to the G channel): the river bed and a wider band around it
mud = (1.0 - smoothstep(RIVER_BED_HALF * widen, RIVER_BANK_HALF * widen * 1.7, dist))
mud = mud * (h > 0.0)

h = h / h.max()                                   # tallest peak = 1.0, so heightScale = its world height
h = np.clip(h, 0.0, 1.0)
img8 = (h * 255.0 + 0.5).astype(np.uint8)
mud8 = (np.clip(mud, 0.0, 1.0) * 255.0 + 0.5).astype(np.uint8)
# R = height (read by the vertex shader), G = mud mask (read by the pixel shader), B = unused
rgba = np.stack([img8, mud8, np.zeros_like(img8), np.full_like(img8, 255)], axis=-1)

out = sys.argv[1] if len(sys.argv) > 1 else "height_island.png"
Image.fromarray(rgba, "RGBA").save(out)
print("saved", out, "min", img8.min(), "max", img8.max())
