#!/usr/bin/env python3
"""qml/scenes/*.png: the five landscapes behind the numbers, 640 x 480, painted here from nothing. Needs numpy and pillow.
python tools/make-scenes.py [NAME ...]

What is behind the numbers stays dark: the sky's upper middle and the lowest third. The dials cover the sides."""
import os
import sys
import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
K = 2
W, H = 640 * K, 480 * K
Y, X = np.mgrid[0:H, 0:W].astype(np.float32)
Y /= K; X /= K
rgb = lambda h: np.array([int(h[i:i + 2], 16) for i in (1, 3, 5)], np.float32) / 255


def noise(rng, n, rough=0.5, first=3, octaves=8):
    """a line of n heights, about -1..1, rougher the nearer `rough` is to 1"""
    out, amp, x = np.zeros(n), 1.0, np.linspace(0, 1, n)
    for o in range(octaves):
        m = first * 2 ** o + 1
        out += amp * np.interp(x, np.linspace(0, 1, m), rng.uniform(-1, 1, m)); amp *= rough
    return out


def cloud(rng, sx, sy, octaves=5, rough=0.55):
    """a field of soft noise, 0..1; sx, sy: its first grid"""
    out, amp, tot = np.zeros((H, W), np.float32), 1.0, 0
    for o in range(octaves):
        g = Image.fromarray(rng.uniform(0, 1, (sy * 2 ** o + 2, sx * 2 ** o + 2)).astype(np.float32), "F").resize((W, H), Image.BICUBIC)
        out += amp * np.asarray(g); tot += amp; amp *= rough
    return np.clip(out / tot, 0, 1)


def sky(*stops):
    ys = [s[0] for s in stops]; cs = np.array([rgb(s[1]) for s in stops])
    return np.stack([np.interp(Y[:, 0], ys, cs[:, i]) for i in range(3)], 1)[:, None, :].repeat(W, 1).astype(np.float32)


def lay(im, mask, c): m = mask[..., None]; return im * (1 - m) + (c if c.ndim == 3 else c[None, None, :]) * m
def add(im, mask, c): return im + mask[..., None] * c[None, None, :]
def soft(a, r):
    """a blur of r points: three boxes one after the other are as good as a bell"""
    n = max(1, int(round(r * K * 1.0))); a = a.astype(np.float64)
    for _ in range(3):
        for ax in (0, 1):
            p = np.concatenate([np.repeat(np.take(a, [0], ax), n + 1, ax), a, np.repeat(np.take(a, [-1], ax), n, ax)], ax).cumsum(ax); m = a.shape[ax]
            a = (np.take(p, range(2 * n + 1, 2 * n + 1 + m), ax) - np.take(p, range(0, m), ax)) / (2 * n + 1)
    return a.astype(np.float32)


def stars(im, rng, n, low, c="#dfeaff", most=1.0):
    s = np.zeros((H, W), np.float32)
    for _ in range(n):
        x, y, b = rng.integers(2, W - 2), int(rng.uniform(0, low * K)), rng.uniform(0, 1) ** 5 * most
        s[y, x] += 0.25 + b
        if b > 0.45: s[y - 1:y + 2, x - 1:x + 2] += b * 0.5
    fade = np.clip(1 - Y / low, 0, 1) ** 0.6
    return add(im, (s + soft(s, 1.2) * 3) * fade, rgb(c))


def ridge(rng, y, high, rough, first, seed_peak=None):
    h = noise(rng, W, rough, first)
    if seed_peak is not None:
        for px, ph, pw in seed_peak: h += ph * np.clip(1 - np.abs(X[0] - px) / pw, 0, 1) ** 1.25
    return y - high * h


def under(line, edge=0.7): return np.clip((Y - line[None, :]) / edge + 0.5, 0, 1)


def range_(im, line, far, near, deep):
    """a ridge, paler at its foot where the haze lies"""
    k = np.clip((Y - line[None, :]) / deep, 0, 1)[..., None]
    return lay(im, under(line), rgb(far)[None, None] * (1 - k) + rgb(near)[None, None] * k)


def snow(im, rng, line, lit, dark, deep):
    """faces that catch the light from one side: the slope of the ridge, pulled down by a broken noise"""
    d = Y - line[None, :]
    slope = np.gradient(line) * K
    n = cloud(rng, 26, 20, 5, 0.62)
    shift = (n - 0.5) * 60 + d * 0.55
    xi = np.clip((X + shift) * K, 0, W - 1).astype(int)
    face = 1 / (1 + np.exp(-(slope[xi] * 2.2 + (n - 0.5) * 7)))
    k = under(line) * np.clip(1 - d / deep, 0, 1) ** 0.8
    return lay(lay(im, k, rgb(dark)), k * face * 0.9, rgb(lit))


def pines(rng, line, size, step, lean=0.35):
    """a mask of spruces that stand on a line"""
    m = Image.new("L", (W, H), 0); d = ImageDraw.Draw(m); x = -10.0
    while x < 650:
        h = size * rng.uniform(0.55, 1.15); y = line[int(np.clip(x * K, 0, W - 1))] + 2 + size * 0.16
        w = h * rng.uniform(0.17, 0.24); tiers = max(5, int(h / 4)); pts = [(x, y - h)]
        side = []
        for t in range(1, tiers + 1):
            f = t / tiers; r = w * f ** 0.85 * rng.uniform(0.8, 1.12)
            side.append((r, y - h + h * f)); side.append((r * 0.66, y - h + h * (f - 0.012)))
        pts += [(x + r, yy) for r, yy in side] + [(x - r * rng.uniform(0.85, 1.1), yy) for r, yy in side[::-1]]
        d.polygon([(a * K, b * K) for a, b in pts], fill=255); x += step * rng.uniform(0.5, 1.4)
    a = np.asarray(m, np.float32) / 255
    return np.maximum(a, under(line))


def water(im, rng, shore, dim, tint, ripple=1.0):
    """everything above the shore once more, upside down, broken by ripples that grow towards us"""
    d = np.clip(Y - shore, 0, None); wave = cloud(rng, 5, 90, 4, 0.6) - 0.5
    xi = np.clip((X + wave * d * 0.55 * ripple) * K, 0, W - 1).astype(int)
    yi = np.clip((shore - d * 0.86 + wave * 9 * ripple) * K, 0, shore * K - 1).astype(int)
    r = im[yi, xi] * dim; k = np.clip(d / (480 - shore), 0, 1)[..., None]
    r = r * (1 - 0.72 * k) + rgb(tint)[None, None] * 0.5 * k
    r += (np.clip(wave - 0.12, 0, 1) * 0.16 * np.exp(-d / 60))[..., None] * im[int((shore - 14) * K)].mean(0)
    return np.where((Y >= shore)[..., None], r, im)


def north():
    rng = np.random.default_rng(11)
    im = sky((0, "#03070f"), (120, "#071a2b"), (220, "#0f3a4f"), (270, "#2a6a78"))
    im = stars(im, rng, 620, 260)
    for base, amp, c, top, strength, s in ((178, 34, "#3ff0b0", "#3b6fe0", 0.62, 3), (120, 26, "#4fe3c8", "#7a56d8", 0.34, 5)):
        foot = base + amp * np.sin(X[0] / 74 + s) + amp * 0.5 * np.sin(X[0] / 31 + 2 * s) + noise(rng, W, 0.5, 5) * 7
        rays = 0.45 + 0.55 * np.interp(X[0], np.linspace(0, 640, 190), np.convolve(rng.uniform(0, 1, 190), [0.25, 0.5, 0.25], "same"))
        big = 0.35 + 0.65 * np.interp(X[0], np.linspace(0, 640, 9), rng.uniform(0, 1, 9))
        u = foot[None, :] - Y
        v = np.where(u > 0, np.exp(-u / (78 * (0.6 + 0.6 * rays))), np.exp(u / 5)) * rays * big
        v = soft(v.astype(np.float32), 0.9); k = np.clip(u / 110, 0, 1)[..., None]
        im = im + (v * strength)[..., None] * (rgb(c)[None, None] * (1 - k) + rgb(top)[None, None] * k)
        im = add(im, soft(v, 16) * strength * 0.5, rgb(c))
    far = ridge(rng, 262, 15, 0.55, 5, ((150, 1.6, 120), (520, 2.3, 130)))
    im = range_(im, far, "#1d4c5e", "#4a8a95", 46)
    near = ridge(rng, 276, 11, 0.56, 7, ((60, 4.6, 120), (250, 1.5, 70), (585, 4.9, 120), (430, 1.2, 80)))
    im = snow(range_(im, near, "#0c2533", "#1a4150", 50), rng, near, "#b9e6e2", "#0e2a3a", 62)
    shore = ridge(rng, 291, 1.6, 0.6, 9); im = lay(im, pines(rng, shore, 15, 5.5), rgb("#04101a"))
    return water(im, rng, 296, 0.74, "#04121c")


def amber():
    rng = np.random.default_rng(5)
    im = sky((0, "#150a1c"), (90, "#3a1626"), (180, "#8c3a22"), (240, "#e08a2e"), (272, "#ffd27a"))
    sun = np.hypot(X - 516, (Y - 266) * 1.05)
    im = add(im, np.exp(-sun / 88) * 0.42, rgb("#ffb347"))
    n = cloud(rng, 3, 17, 6, 0.6); band = np.clip((n - 0.5) * 5.5, 0, 1) * np.clip((Y - 20) / 120, 0, 1) * np.clip((262 - Y) / 30, 0, 1)
    lit = np.clip((cloud(rng, 4, 26, 5) - 0.42) * 3, 0, 1)[..., None] * np.clip(1.25 - sun / 260, 0.1, 1)[..., None]
    im = lay(im, band * 0.82, rgb("#3a1524")[None, None] * (1 - lit) + rgb("#ff9a4a")[None, None] * lit)
    im = lay(im, np.clip(23.5 - sun, 0, 1), rgb("#ffcf7a") * 1.08); im = add(im, np.exp(-np.clip(sun - 23, 0, None) / 11) * (sun > 23) * 0.34, rgb("#ffb04a"))
    im = water(im, rng, 274, 0.8, "#120710", 1.5)
    d = np.clip(Y - 274, 0, None); g = cloud(rng, 24, 130, 3, 0.7)
    path = np.exp(-((X - 516) / (15 + d * 0.5)) ** 2) * np.clip((g - 0.5) * 9, 0, 1) * np.exp(-d / 75) * (d > 0)
    im = add(im, path * 0.7, rgb("#ffcf7d"))
    dune = 404 - 70 * np.clip((330 - X[0]) / 330, 0, 1) ** 1.6 - 12 * np.clip((X[0] - 420) / 220, 0, 1) + noise(rng, W, 0.45, 3) * 4
    im = range_(im, dune, "#2a1217", "#0c0508", 50)
    blades = Image.new("L", (W, H), 0); dr = ImageDraw.Draw(blades)
    for _ in range(330):
        x = rng.uniform(0, 1) ** 1.5 * 330; y = dune[int(x * K)] + 2; h = rng.uniform(9, 34) * (1.15 - x / 420); b = rng.uniform(-3, 13)
        dr.line([((x + b * t * t) * K, (y - h * t) * K) for t in np.linspace(0, 1, 7)], fill=255, width=2)
    return lay(im, np.asarray(blades, np.float32) / 255, rgb("#14080c")) * (0.66 + 0.34 * np.clip((X - 330) / 150, 0, 1))[..., None]


def forest():
    rng = np.random.default_rng(23)
    im = sky((0, "#06130f"), (130, "#14362c"), (230, "#4b8068"), (300, "#9cc7a0"))
    glow = np.hypot(X - 250, (Y - 232) * 1.3); im = add(im, np.exp(-glow / 95) * 0.34, rgb("#e6f2b8"))
    fog = cloud(rng, 4, 12, 5)
    for y, high, size, step, c, hz in ((232, 12, 22, 5, "#6da187", 0.50), (254, 13, 34, 7, "#447a63", 0.46), (283, 15, 52, 10, "#235443", 0.40), (322, 14, 80, 15, "#0f3429", 0.26)):
        line = ridge(rng, y, high, 0.5, 3)
        im = lay(im, pines(rng, line, size, step), rgb(c))
        mist = np.clip((Y - line[None, :] + size * 0.25) / (size * 0.9), 0, 1) * (0.55 + 0.9 * (fog - 0.3)) * 1.25
        im = lay(im, np.clip(mist, 0, 1) * hz, rgb("#a8cfae"))
    rays = np.clip(np.sin(np.arctan2(X - 250, Y - 150) * 34) * 0.5 + 0.2 + (cloud(rng, 9, 3, 3) - 0.5), 0, 1) * np.clip((Y - 190) / 60, 0, 1) * np.clip((345 - Y) / 90, 0, 1) * np.exp(-np.abs(X - 260) / 150)
    im = add(im, soft(rays, 3) * 0.13, rgb("#e9f5c0"))
    line = 386 - 62 * np.clip(np.abs(X[0] - 320) / 320 - 0.28, 0, 1) ** 1.2 + noise(rng, W, 0.5, 4) * 5
    return lay(im, pines(rng, line, 132, 46), rgb("#04110d"))


def red():
    rng = np.random.default_rng(31)
    im = sky((0, "#0a0409"), (110, "#2a0a14"), (205, "#8a1d1f"), (258, "#f0603c"), (280, "#ffb07a"))
    n = cloud(rng, 3, 20, 6, 0.6); band = np.clip((n - 0.52) * 6, 0, 1) * np.clip((Y - 30) / 120, 0, 1)
    im = lay(im, band * 0.75, rgb("#2a0810")[None, None] * (1 - np.clip((Y - 130) / 130, 0, 1))[..., None] + rgb("#c43a2c")[None, None] * np.clip((Y - 130) / 130, 0, 1)[..., None])
    im = range_(im, ridge(rng, 262, 15, 0.52, 5, ((470, 1.9, 130), (120, 1.4, 120))), "#7a2026", "#c04a3c", 50)
    im = range_(im, ridge(rng, 280, 13, 0.56, 6, ((70, 3.9, 130), (600, 3.7, 130))), "#2c0a12", "#571820", 54)
    ground = 296 + noise(rng, W, 0.5, 5) * 2.5; im = range_(im, ground, "#14060a", "#070203", 70)
    t = np.clip((Y - 296) / 184, 1e-4, 1); mid = 352 - 66 * np.sin((1 - t) ** 1.7 * 3.6) * (1 - t) ** 0.55 - 32 * t; wide = 3 + 215 * t ** 1.35
    u = (X - mid) / wide; on = (Y > 297)
    im = lay(im, np.clip((1 - np.abs(u)) * wide * 0.9, 0, 1) * on, rgb("#170c10"))
    def trail(at, c, w, k):
        d = np.abs(u - at) * wide; core = np.exp(-(d / (0.5 + w * t * 5)) ** 2); halo = np.exp(-d / (2 + 24 * t))
        return (core * k)[..., None] * (rgb(c) * 0.5 + 0.5)[None, None] * on[..., None] + (halo * k * 0.34)[..., None] * rgb(c)[None, None] * on[..., None]
    for a, k in ((0.30, 0.9), (0.38, 0.55), (0.55, 0.9), (0.62, 0.5)): im = im + trail(a, "#ff2e22", 0.55, k)
    for a, k in ((-0.34, 0.5), (-0.56, 0.5)): im = im + trail(a, "#ffe2b8", 0.45, k)
    return lay(im, np.clip((np.abs(np.abs(u) - 0.96) < 0.018) * 1.0, 0, 1) * on * 0.35, rgb("#d9c9c4"))


def night():
    rng = np.random.default_rng(8)
    im = sky((0, "#020306"), (160, "#080d16"), (270, "#1a2636"), (300, "#31435a"))
    a = (X - 320) * 0.50 + (Y - 130) * 0.87; b = (X - 320) * 0.87 - (Y - 130) * 0.50
    n = cloud(rng, 9, 7, 6, 0.62); dust = cloud(rng, 12, 9, 6, 0.65)
    way = np.exp(-(a / (46 + 15 * n)) ** 2) * (0.35 + 1.1 * n); rift = np.exp(-((a + 7 + 26 * (n - 0.5)) / 13) ** 2) * np.clip((dust - 0.34) * 3, 0, 1)
    way = way * (1 - 0.82 * rift) * (0.75 + 0.25 * np.cos(b / 210))
    im = add(im, way * 0.25, rgb("#aebfe0")); im = add(im, way ** 3 * 0.24, rgb("#ffe7cf"))
    im = stars(im, rng, 1500, 300)
    s = np.zeros((H, W), np.float32); p = rng.uniform(0, 1, (H, W)); s[p < way * 0.035] = 0.55; im = add(im, s + soft(s, 0.8), rgb("#e8eeff"))
    im = range_(im, ridge(rng, 290, 12, 0.55, 5, ((210, 1.5, 120), (470, 2.0, 120))), "#1b2737", "#3a4c62", 40)
    near = ridge(rng, 306, 11, 0.57, 7, ((60, 5.2, 140), (330, 1.4, 100), (600, 5.4, 140)))
    im = snow(range_(im, near, "#0d141d", "#131c27", 60), rng, near, "#a9bbd0", "#0b121b", 80)
    line = 372 + noise(rng, W, 0.5, 4) * 6 - 26 * (np.abs(X[0] - 320) / 320) ** 2
    return lay(im, pines(rng, line, 34, 9), rgb("#020407"))


def finish(im):
    im = np.clip(im, 0, None); im = im / (1 + 0.18 * im) * 1.12                  # the brightest places do not burn out
    calm = np.exp(-((X - 320) / 210) ** 2 - ((Y - 128) / 76) ** 2); low = np.clip((Y - 300) / 80, 0, 1)
    im = im * (1 - 0.42 * calm - 0.55 * low)[..., None]
    side = np.clip((np.abs(X - 320) - 205) / 115, 0, 1); im = im * ((1 - side ** 1.5) * np.clip(Y / 46, 0, 1) ** 0.7 * np.clip((480 - Y) / 60, 0, 1))[..., None]
    a = np.clip(im, 0, 1).reshape(480, K, 640, K, 3).mean((1, 3)); g = np.random.default_rng(1).uniform(-0.5, 0.5, (480, 640, 1))
    return Image.fromarray(np.clip(a * 255 + g + 0.5, 0, 255).astype(np.uint8), "RGB")


SCENES = [("north", north), ("amber", amber), ("forest", forest), ("red", red), ("night", night)]
if __name__ == "__main__":
    to = os.path.join(HERE, "qml", "scenes"); os.makedirs(to, exist_ok=True)
    for name, paint in SCENES:
        if len(sys.argv) < 2 or name in sys.argv[1:]: finish(paint()).save(os.path.join(to, name + ".png"), optimize=True)
