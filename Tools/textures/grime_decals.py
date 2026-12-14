"""Paint the house's grime decals procedurally (original, no source images): RGBA PNGs whose alpha is the mask.

  stain   a damp patch with a brown tide-mark rim and a few runs below it (walls and ceilings)
  streak  dirty runs falling from a top edge, under sills and from ceiling corners
  smudge  greasy hand marks, around light switches and door edges
  dirt    a band of grime strongest at the bottom edge, along floors and in corners

Images are authored in wall space (row 0 at the top) and then turned so that an Unreal deferred decal rotated to face
the wall (yaw only, X into the wall) shows them upright: decal U follows local Z and V follows -Y.

Run with any Python that has numpy (for example Blender's): python grime_decals.py <out dir>
"""
import os
import struct
import sys
import zlib

import numpy as np

N = 1024
rng = np.random.default_rng(1218)
yy, xx = np.mgrid[0:N, 0:N] / N  # wall space: yy down, xx across


def fractal(beta=2.2, seed=None):
    """1/f^beta noise in 0..1."""
    r = np.random.default_rng(seed) if seed is not None else rng
    f = np.fft.fftfreq(N)
    k = np.sqrt(f[:, None] ** 2 + f[None, :] ** 2)
    k[0, 0] = 1
    spec = (r.normal(size=(N, N)) + 1j * r.normal(size=(N, N))) / k ** (beta / 2)
    spec[0, 0] = 0
    n = np.real(np.fft.ifft2(spec))
    return (n - n.min()) / (n.max() - n.min())


def smooth(t, a, b):
    t = np.clip((t - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def stain():
    warp = fractal(3.4) - 0.5
    d = np.sqrt((xx - 0.5) ** 2 + ((yy - 0.42) * 1.15) ** 2) + warp * 0.3
    inside = 1 - smooth(d, 0.22, 0.30)
    rim = np.exp(-((d - 0.28) / 0.022) ** 2) * (0.6 + 0.4 * fractal(2.4))
    rings = np.exp(-((d - 0.2) / 0.014) ** 2) * 0.45 + np.exp(-((d - 0.12) / 0.012) ** 2) * 0.25
    runs = np.zeros((N, N))
    for x0 in rng.uniform(0.3, 0.7, 5):
        width = rng.uniform(0.006, 0.016)
        end = rng.uniform(0.75, 0.97)
        wob = x0 + (fractal(3.0)[:, 0] - 0.5) * 0.03
        col = np.exp(-((xx - wob[:, None]) / width) ** 2)
        runs = np.maximum(runs, col * smooth(yy, 0.55, 0.62) * (1 - smooth(yy, end - 0.12, end)))
    mottled = 0.6 + 0.4 * fractal(1.6)
    alpha = np.clip(inside * 0.32 * mottled + rim * 0.75 + rings * inside + runs * 0.4, 0, 1)
    tone = np.clip(rim + rings, 0, 1)
    rgb = np.stack([0.42 - 0.2 * tone, 0.33 - 0.17 * tone, 0.2 - 0.1 * tone], -1)
    return rgb, alpha


def streak():
    alpha = np.zeros((N, N))
    for x0 in np.linspace(0.08, 0.92, 9) + rng.normal(0, 0.03, 9):
        width = rng.uniform(0.02, 0.06)
        length = rng.uniform(0.45, 0.95)
        wob = x0 + (fractal(3.0)[:, 0] - 0.5) * 0.06
        col = np.exp(-((xx - wob[:, None]) / width) ** 2)
        alpha = np.maximum(alpha, col * (1 - smooth(yy, length * 0.4, length)) * rng.uniform(0.4, 0.8))
    alpha *= 0.55 + 0.45 * fractal(1.4)
    alpha = np.maximum(alpha, (1 - smooth(yy, 0.0, 0.12)) * 0.5 * fractal(2.0))
    alpha *= smooth(xx, 0.0, 0.06) * (1 - smooth(xx, 0.94, 1.0))
    rgb = np.stack([0.16 + 0 * xx, 0.13 + 0 * xx, 0.1 + 0 * xx], -1)
    return rgb, np.clip(alpha, 0, 1)


def smudge():
    alpha = np.zeros((N, N))
    # Years of hands: overlapping greasy smears, each dragged a little sideways and down.
    for _ in range(14):
        cx, cy = rng.normal(0.5, 0.1), rng.normal(0.5, 0.12)
        ang = rng.uniform(-0.5, 0.5)
        rx, ry = rng.uniform(0.05, 0.11), rng.uniform(0.025, 0.05)
        u = (xx - cx) * np.cos(ang) + (yy - cy) * np.sin(ang)
        v = -(xx - cx) * np.sin(ang) + (yy - cy) * np.cos(ang)
        alpha = alpha + np.exp(-((u / rx) ** 2 + (v / ry) ** 2) * 1.5) * rng.uniform(0.08, 0.18)
    alpha *= 0.45 + 0.55 * fractal(1.3)
    vignette = 1 - smooth(np.sqrt((xx - 0.5) ** 2 + (yy - 0.5) ** 2), 0.3, 0.5)
    rgb = np.stack([0.2 + 0 * xx, 0.17 + 0 * xx, 0.14 + 0 * xx], -1)
    return rgb, np.clip(alpha * vignette, 0, 1)


def dirt():
    n = fractal(1.8)
    height = smooth(yy, 0.15 + 0.35 * fractal(2.8), 1.0)
    alpha = np.clip(height * (0.35 + 0.65 * n) * 0.85, 0, 1)
    alpha *= smooth(xx, 0.0, 0.08) * (1 - smooth(xx, 0.92, 1.0))
    rgb = np.stack([0.2 + 0.08 * n, 0.17 + 0.06 * n, 0.12 + 0.04 * n], -1)
    return rgb, alpha


def write_png(path, rgb, alpha):
    img = np.concatenate([rgb, alpha[..., None]], -1)
    img = img[::-1, ::-1].transpose(1, 0, 2)  # wall space -> decal UV (U up the wall, V along -Y)
    data = (np.clip(img, 0, 1) * 255 + 0.5).astype(np.uint8)
    raw = b"".join(b"\x00" + row.tobytes() for row in data)
    def chunk(tag, body):
        return struct.pack(">I", len(body)) + tag + body + struct.pack(">I", zlib.crc32(tag + body) & 0xFFFFFFFF)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", N, N, 8, 6, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))
    print("HSII grime", path, f"coverage={alpha.mean():.3f} max={alpha.max():.2f}")


if __name__ == "__main__":
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    for name, make in (("T_GrimeStain", stain), ("T_GrimeStreak", streak), ("T_GrimeSmudge", smudge), ("T_GrimeDirt", dirt)):
        write_png(os.path.join(out, name + ".png"), *make())
