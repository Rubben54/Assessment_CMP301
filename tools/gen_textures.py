"""Generates three tileable 512x512 ground textures: grass, rock, mud.

Run:  python gen_textures.py [output_folder]
Needs: numpy, pillow
"""
import sys, os
import numpy as np
from PIL import Image

SIZE = 512
rng = np.random.default_rng(5)


def pvalue_noise(cells, sx=1, sy=1):
    """Periodic (tileable) value noise in [0,1]; sx, sy stretch the cells."""
    cx, cy = max(1, int(cells * sx)), max(1, int(cells * sy))
    grid = rng.random((cy, cx))
    xs = np.linspace(0, cx, SIZE, endpoint=False)
    ys = np.linspace(0, cy, SIZE, endpoint=False)
    xi, yi = xs.astype(int), ys.astype(int)
    fx, fy = xs - xi, ys - yi
    fx, fy = fx * fx * (3 - 2 * fx), fy * fy * (3 - 2 * fy)
    x1, y1 = (xi + 1) % cx, (yi + 1) % cy
    a = grid[yi][:, xi] * (1 - fx)[None, :] + grid[yi][:, x1] * fx[None, :]
    b = grid[y1][:, xi] * (1 - fx)[None, :] + grid[y1][:, x1] * fx[None, :]
    return a * (1 - fy)[:, None] + b * fy[:, None]


def fbm(cells, octaves, gain=0.5, sx=1, sy=1):
    out, amp, tot = np.zeros((SIZE, SIZE)), 1.0, 0.0
    for o in range(octaves):
        out += amp * pvalue_noise(cells * 2 ** o, sx, sy)
        tot += amp
        amp *= gain
    return out / tot


def mix(c0, c1, t):
    return np.array(c0)[None, None, :] * (1 - t[..., None]) + np.array(c1)[None, None, :] * t[..., None]


def save(img, name, out):
    a = (np.clip(img, 0, 1) * 255 + 0.5).astype(np.uint8)
    a = np.concatenate([a, np.full(a.shape[:2] + (1,), 255, np.uint8)], axis=-1)
    Image.fromarray(a, "RGBA").save(os.path.join(out, name))
    print("saved", name)


out = sys.argv[1] if len(sys.argv) > 1 else "."

# ---- grass: green with patches and fine vertical blades ----
patch = fbm(4, 4)
blades = fbm(48, 2, 0.5, 1.0, 0.18)           # stretched along Y: blade-like streaks
fine = fbm(96, 2)
t = np.clip(0.55 * patch + 0.45 * blades, 0, 1)
grass = mix((0.12, 0.26, 0.07), (0.38, 0.55, 0.16), t)
grass *= (0.85 + 0.30 * fine)[..., None]
save(grass, "grass.png", out)

# ---- rock: grey, cracked (ridged noise), grainy ----
ridge = 1.0 - np.abs(fbm(5, 5, 0.55) * 2 - 1)
cracks = np.clip((ridge - 0.78) / 0.22, 0, 1) ** 1.5      # thin bright lines
base = fbm(3, 5, 0.55)
grain = fbm(128, 2)
tone = 0.30 + 0.34 * base
tone = tone * (1.0 - 0.55 * cracks) * (0.88 + 0.24 * grain)
warm = fbm(2, 3)
rock = np.stack([tone * (0.97 + 0.06 * warm), tone * 0.98, tone * (1.03 - 0.06 * warm)], axis=-1)
save(rock, "rock.png", out)

# ---- mud: brown, wet dark blotches, small pebbles ----
blot = fbm(3, 5, 0.55)
wet = np.clip((fbm(6, 3) - 0.45) * 2.2, 0, 1)
mudc = mix((0.30, 0.20, 0.12), (0.18, 0.12, 0.07), np.clip(blot * 1.2 - 0.1, 0, 1))
mudc = mix_arr = mudc * (1.0 - 0.35 * wet)[..., None]
peb = fbm(110, 1)
pebbles = np.clip((peb - 0.82) / 0.18, 0, 1)
mudc = mudc * (1 - 0.5 * pebbles[..., None]) + 0.18 * pebbles[..., None] * np.array([0.7, 0.62, 0.5])
mudc *= (0.9 + 0.2 * fbm(64, 2))[..., None]
save(mudc, "mud.png", out)
