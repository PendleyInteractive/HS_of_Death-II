"""Paint the house's framed pictures procedurally (original, no source images): three dark, aged oil paintings.

  T_Painting_Dusk        a field at dusk, a lone house on the rise, one lit window
  T_Painting_Lighthouse  a night sea under heavy cloud, a lighthouse beam across the water
  T_Painting_Path        a path into a dark wood, a pale gap of sky at its end

Each is layered paint (fractal noise shaped into skies, hills, water and trees), then brush strokes, a canvas weave,
yellowed varnish, craquelure and a darkened edge where the frame has kept the light off.

Run with any Python that has numpy (for example Blender's): python paintings.py <out dir>
"""
import os
import struct
import sys
import zlib

import numpy as np

W, H = 1024, 768
OUT = sys.argv[1] if len(sys.argv) > 1 else "."
os.makedirs(OUT, exist_ok=True)
yy, xx = np.mgrid[0:H, 0:W]
yy, xx = yy / H, xx / W


def fractal(beta, seed, aspect=1.0):
    r = np.random.default_rng(seed)
    fy, fx = np.fft.fftfreq(H)[:, None], np.fft.fftfreq(W)[None, :] * aspect
    k = np.sqrt(fy ** 2 + fx ** 2)
    k[0, 0] = 1
    spec = (r.normal(size=(H, W)) + 1j * r.normal(size=(H, W))) / k ** beta
    n = np.real(np.fft.ifft2(spec))
    return (n - n.min()) / (n.max() - n.min())


def mix(a, b, t):
    t = np.clip(t, 0, 1)[..., None]
    return a * (1 - t) + b * t


def col(*rgb):
    return np.array(rgb, np.float64)[None, None, :]


def smooth(e0, e1, x):
    t = np.clip((x - e0) / (e1 - e0), 0, 1)
    return t * t * (3 - 2 * t)


def strokes(img, seed, length=18, strength=0.06):
    """Directional brush marks: smear the image along short random strokes and add a little ridged texture."""
    r = np.random.default_rng(seed)
    ang = fractal(2.6, seed + 1) * np.pi
    dx, dy = np.cos(ang), np.sin(ang) * 0.35
    acc = np.zeros_like(img)
    for k in range(-length // 2, length // 2 + 1, 3):
        sx = np.clip((xx * W + dx * k).astype(int), 0, W - 1)
        sy = np.clip((yy * H + dy * k).astype(int), 0, H - 1)
        acc += img[sy, sx]
    acc /= len(range(-length // 2, length // 2 + 1, 3))
    ridge = fractal(0.9, seed + 2)[..., None] - 0.5
    hue = (fractal(2.3, seed + 6)[..., None] - 0.5) * col(0.12, 0.05, -0.08)
    return acc * (1 + ridge * strength * 2) + hue * acc.mean(axis=2, keepdims=True) * 2


def age(img, seed):
    r = np.random.default_rng(seed)
    # Canvas weave.
    weave = (np.sin(xx * W * 1.9) * np.sin(yy * H * 1.9)) * 0.025
    img = img * (1 + weave[..., None])
    # Yellowed, darkened varnish, heavier toward the edges.
    edge = np.minimum(np.minimum(xx, 1 - xx) * W / H, np.minimum(yy, 1 - yy))
    vign = smooth(0.0, 0.28, edge)
    img = img * col(1.0, 0.9, 0.68) * (0.7 + 0.3 * vign[..., None])
    # Craquelure: thin dark lines along the contours of a smooth field, only in patches.
    cells = fractal(2.6, seed + 3)
    fine = fractal(1.5, seed + 7)
    cracks = np.abs(np.sin(cells * 60 + fine * 25)) < 0.05
    cracks &= fractal(2.2, seed + 4) > 0.62
    img = np.where(cracks[..., None], img * 0.86, img)
    # Uneven grime and a very few lifted flecks.
    img *= (0.9 + 0.1 * fractal(2.2, seed + 5))[..., None]
    fleck = r.random((H, W)) > 0.99997
    img = np.where(fleck[..., None], col(0.55, 0.5, 0.38), img)
    return img


def dusk():
    sky = mix(col(0.42, 0.26, 0.17), col(0.09, 0.1, 0.16), smooth(0.15, 0.62, 1 - yy) * 1.0 + 0 * yy)
    sky = mix(sky, col(0.6, 0.38, 0.2), smooth(0.45, 0.62, yy) * 0.7)
    clouds = fractal(2.1, 11, aspect=0.4)
    sky = mix(sky, col(0.07, 0.07, 0.09), smooth(0.55, 0.8, clouds) * smooth(0.6, 0.1, yy))
    ridge = 0.62 + 0.06 * np.sin(xx * 5 + 1) + 0.04 * (fractal(2.6, 12)[0:1, :] - 0.5)
    land = yy > ridge
    ground = mix(col(0.1, 0.09, 0.05), col(0.03, 0.03, 0.02), smooth(0.6, 1.0, yy)) * (0.8 + 0.4 * fractal(1.5, 13)[..., None])
    img = np.where(land[..., None], ground, sky)
    # The house: a dark gabled block on the rise, one lit window.
    hx, hy = 0.66, 0.6
    body = (np.abs(xx - hx) < 0.05) & (yy > hy - 0.02) & (yy < hy + 0.05)
    roof = (yy < hy - 0.02) & (yy > hy - 0.02 - (0.05 - np.abs(xx - hx)) * 0.8 * H / W * W / H) & (np.abs(xx - hx) < 0.055)
    img = np.where((body | roof)[..., None], col(0.02, 0.02, 0.025), img)
    win = (np.abs(xx - (hx + 0.018)) < 0.007) & (np.abs(yy - (hy + 0.015)) < 0.01)
    glow = np.exp(-(((xx - hx - 0.018) * W) ** 2 + ((yy - hy - 0.015) * H) ** 2) / 900)
    img = img + col(0.5, 0.32, 0.1) * glow[..., None] * 0.35
    img = np.where(win[..., None], col(0.85, 0.6, 0.25), img)
    return img


def lighthouse():
    sky = mix(col(0.05, 0.06, 0.09), col(0.14, 0.15, 0.17), smooth(0.0, 0.55, yy))
    clouds = fractal(2.0, 21, aspect=0.35)
    sky = mix(sky, col(0.2, 0.2, 0.21), smooth(0.5, 0.85, clouds) * 0.8)
    horizon = 0.58
    sea = mix(col(0.07, 0.09, 0.1), col(0.02, 0.03, 0.035), smooth(horizon, 1.0, yy))
    waves = fractal(1.6, 22, aspect=4.0)
    sea = sea * (0.7 + 0.6 * waves[..., None])
    img = np.where((yy > horizon)[..., None], sea, sky)
    # Headland and tower on the left.
    cliff = 0.5 + 0.35 * smooth(0.18, 0.42, xx) + 0.05 * (fractal(1.9, 23)[0:1, :] - 0.5)
    land = (yy > cliff) & (xx < 0.46)
    img = np.where(land[..., None], col(0.025, 0.025, 0.03), img)
    tx = 0.2
    tower = (np.abs(xx - tx) < 0.012 + (yy - 0.3) * 0.02) & (yy > 0.3) & (yy < 0.52)
    img = np.where(tower[..., None], col(0.32, 0.3, 0.28), img)
    # Beam: a pale wedge sweeping right across sky and water.
    ang = np.arctan2(yy - 0.31, xx - tx)
    beam = np.exp(-((ang - 0.12) / 0.05) ** 2) * (xx > tx) * smooth(0.0, 0.5, xx - tx)
    img = img + col(0.55, 0.52, 0.38) * beam[..., None] * 0.45
    lamp = np.exp(-(((xx - tx) * W) ** 2 + ((yy - 0.31) * H) ** 2) / 120)
    img = img + col(1.0, 0.85, 0.5) * lamp[..., None]
    # Light on the water below the beam.
    glint = (yy > horizon) * np.exp(-((xx - 0.6) / 0.18) ** 2) * (waves > 0.6)
    img = img + col(0.35, 0.33, 0.25) * glint[..., None] * 0.5
    return img


def path():
    gap = np.exp(-(((xx - 0.5) / 0.09) ** 2) - (((yy - 0.42) / 0.16) ** 2))
    img = mix(col(0.03, 0.04, 0.03), col(0.42, 0.42, 0.36), gap)
    trunks = fractal(2.4, 31, aspect=12.0)
    for k, (x0, w) in enumerate([(0.08, 0.05), (0.22, 0.03), (0.33, 0.02), (0.66, 0.025), (0.78, 0.035), (0.92, 0.06)]):
        wob = 0.01 * np.sin(yy * 9 + k)
        t = np.abs(xx - x0 - wob) < w * (1 + 0.6 * yy)
        img = np.where(t[..., None], col(0.02, 0.018, 0.015) * (1 + trunks[..., None]), img)
    canopy = fractal(2.0, 32) * smooth(0.45, 0.0, yy)
    img = mix(img, col(0.015, 0.025, 0.015), smooth(0.3, 0.6, canopy) * (1 - gap * 0.8))
    road = np.abs(xx - 0.5 + 0.03 * (fractal(1.8, 33) - 0.5)) < (yy - 0.45) * 0.55 * (0.85 + 0.3 * fractal(2.0, 34))
    img = np.where((road & (yy > 0.45))[..., None], mix(col(0.13, 0.12, 0.09), col(0.025, 0.022, 0.02), smooth(0.45, 0.9, yy)) * (0.7 + 0.6 * fractal(1.7, 35)[..., None]), img)
    img = mix(img, col(0.03, 0.035, 0.03), smooth(0.7, 1.0, yy) * smooth(0.1, 0.4, np.abs(xx - 0.5)))
    return img


def save(name, img):
    a = (np.clip(img, 0, 1) ** (1 / 1.0) * 255).astype(np.uint8)
    raw = b"".join(b"\x00" + a[y].tobytes() for y in range(H))

    def chunk(t, c):
        return struct.pack(">I", len(c)) + t + c + struct.pack(">I", zlib.crc32(t + c) & 0xFFFFFFFF)

    with open(os.path.join(OUT, name + ".png"), "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", W, H, 8, 2, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))
    print("HSII_PAINTING", name)


for name, fn, seed in (("T_Painting_Dusk", dusk, 101), ("T_Painting_Lighthouse", lighthouse, 202), ("T_Painting_Path", path, 303)):
    save(name, age(strokes(fn() * 1.9, seed, length=30, strength=0.14), seed))
