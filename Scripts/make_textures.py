# all the wall/floor/blood textures, made from noise -> RawTextures/
# needs numpy + pillow so run it with normal python, not the unreal one. then setup_surfaces.py
# fft noise tiles for free so pretty much everything starts from that
import os
import numpy as np
from PIL import Image

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "RawTextures")
os.makedirs(OUT, exist_ok=True)
rng = np.random.default_rng(1307)


def noise(n, beta=2.0, ax=1.0, ay=1.0, m=None):
    # tileable 1/f noise, 0..1. ax/ay stretch it (wood grain etc)
    m = m or n
    w = rng.standard_normal((m, n))
    fx = np.fft.fftfreq(n)[None, :] * ax
    fy = np.fft.fftfreq(m)[:, None] * ay
    f = np.sqrt(fx * fx + fy * fy)
    f[0, 0] = 1
    spec = np.fft.fft2(w) / f ** (beta / 2)
    spec[0, 0] = 0
    r = np.real(np.fft.ifft2(spec))
    return (r - r.min()) / (r.max() - r.min())


def smooth(x, lo, hi):
    t = np.clip((x - lo) / (hi - lo), 0, 1)
    return t * t * (3 - 2 * t)


def mix(a, b, t):
    t = t[..., None] if t.ndim == 2 and a.ndim == 3 else t
    return a * (1 - t) + b * t


def col(*c):
    return np.array(c, dtype=np.float32) / 255.0


def normal_from(h, strength):
    dx = np.roll(h, -1, 1) - np.roll(h, 1, 1)
    dy = np.roll(h, -1, 0) - np.roll(h, 1, 0)
    nx, ny, nz = -dx * strength, dy * strength, np.ones_like(h)  # unreal wants DirectX style green
    l = np.sqrt(nx * nx + ny * ny + nz * nz)
    return np.stack([nx / l, ny / l, nz / l], -1) * 0.5 + 0.5


def save(name, img, mode="RGB"):
    a = (np.clip(img, 0, 1) * 255 + 0.5).astype(np.uint8)
    Image.fromarray(a, mode if a.ndim == 3 else "L").save(os.path.join(OUT, name + ".png"))
    print("wrote", name)


def grid(n):
    y, x = np.mgrid[0:n, 0:n].astype(np.float32) / n
    return x, y


def age(base, n, amount=1.0):
    # stains, drips, mould. returns (color, height bits, roughness bits)
    x, y = grid(n)
    blotch = noise(n, 2.4)
    stain = smooth(noise(n, 2.2), 0.62, 0.8) * amount  # yellow-brown water stains
    drips = smooth(noise(n, 2.0, ax=0.35, ay=6), 0.66, 0.86) * amount  # streaks running down
    mould = smooth(noise(n, 1.6), 0.78, 0.86) * smooth(noise(n, 2.5), 0.5, 0.7) * amount
    c = base * (0.82 + 0.3 * blotch[..., None])
    c = mix(c, c * col(150, 120, 70) * 1.2, stain * 0.8)
    c = mix(c, c * col(120, 95, 70), drips * 0.6)
    c = mix(c, col(25, 30, 18), mould * 0.85)
    return c, stain, drips, mould


# ---- wallpaper
def wallpaper(n=1024):
    x, y = grid(n)
    base = np.zeros((n, n, 3), np.float32) + col(176, 168, 128)  # sick yellow-green
    ink = col(120, 112, 80)
    # vertical stripes
    s = (np.sin(x * np.pi * 2 * 6) * 0.5 + 0.5)
    stripe = smooth(s, 0.82, 0.88)
    # flower motif on a staggered grid, 3x3 per tile
    k = 3
    gx, gy = x * k, y * k
    cy = np.floor(gy)
    gx = gx + (cy % 2) * 0.5
    fx, fy = gx - np.floor(gx) - 0.5, gy - np.floor(gy) - 0.5
    r = np.sqrt(fx * fx + fy * fy)
    th = np.arctan2(fy, fx)
    petals = 0.22 * (0.55 + 0.45 * np.cos(th * 5))
    flower = smooth(petals - r, 0.0, 0.012) - smooth(petals * 0.55 - r, 0.0, 0.01) * 0.6
    stem = smooth(0.012 - np.abs(fx + 0.04 * np.sin(fy * 14)), 0, 0.006) * (fy > 0.12)
    leaf = smooth(0.06 - np.sqrt((fx - 0.09) ** 2 * 4 + (fy - 0.3) ** 2 * 18), 0, 0.01)
    motif = np.clip(flower + stem + leaf, 0, 1)
    c = mix(base, ink, np.clip(motif * 0.75 + stripe * 0.35, 0, 1))
    c, stain, drips, mould = age(c, n)
    # torn bits where the paper's peeled and the plaster shows
    peel = smooth(noise(n, 2.0), 0.86, 0.88)
    c = mix(c, col(150, 140, 125), peel)
    h = motif * 0.15 + noise(n, 1.2) * 0.25 - peel * 0.6 + mould * 0.3
    rough = 0.86 - stain * 0.15 - drips * 0.2 + mould * 0.1
    save("T_Wallpaper_D", c)
    save("T_Wallpaper_N", normal_from(h, 3.0))
    save("T_Wallpaper_R", rough)


def kidswall(n=1024):
    x, y = grid(n)
    base = np.zeros((n, n, 3), np.float32) + col(150, 172, 190)  # faded baby blue
    # little stars, jittered grid
    k = 6
    gx, gy = x * k, y * k
    ix, iy = np.floor(gx), np.floor(gy)
    jit = rng.random((k, k, 2)) * 0.4 - 0.2
    jx = jit[iy.astype(int) % k, ix.astype(int) % k, 0]
    jy = jit[iy.astype(int) % k, ix.astype(int) % k, 1]
    fx, fy = gx - ix - 0.5 - jx, gy - iy - 0.5 - jy
    r = np.sqrt(fx * fx + fy * fy)
    th = np.arctan2(fy, fx)
    star = smooth(0.09 * (0.6 + 0.4 * np.cos(th * 5)) - r, 0, 0.01)
    c = mix(base, col(225, 205, 120), star * 0.8)
    # crayon scribbles low down... someone drew on the wall
    scrib = smooth(np.abs(np.sin(x * 90 + noise(n, 2) * 25)), 0.97, 1.0) * smooth(noise(n, 2.4), 0.7, 0.8)
    c = mix(c, col(60, 40, 40), scrib * 0.7)
    c, stain, drips, mould = age(c, n, 0.8)
    h = star * 0.1 + noise(n, 1.3) * 0.2
    save("T_KidsWall_D", c)
    save("T_KidsWall_N", normal_from(h, 2.0))
    save("T_KidsWall_R", 0.8 - drips * 0.2)


def planks(n, count, horizontal, dark, light, gap_px=3, seed_len=(0.35, 0.8)):
    # wood planks. returns color, height, roughness
    x, y = grid(n)
    u, v = (x, y) if horizontal else (y, x)  # u along the plank
    row = np.floor(v * count).astype(int)
    vl = v * count - row  # 0..1 across the plank
    # random joints per row
    joint = np.zeros((n, n), np.float32)
    pid = np.zeros((n, n), np.float32)
    for r_ in range(count):
        sel = row == r_
        cuts = np.sort(rng.random(rng.integers(1, 3)))
        uu = u[sel]
        d = np.min(np.abs(((uu[:, None] - cuts[None, :]) + 0.5) % 1.0 - 0.5), axis=1)
        joint[sel] = d
        pid[sel] = np.searchsorted(cuts, uu) % len(cuts) + r_ * 7.31
    tone = (np.sin(pid * 12.9898) * 43758.5453) % 1.0
    grain = noise(n, 2.2, ax=(16 if horizontal else 1), ay=(1 if horizontal else 16))
    rings = np.sin((vl * 9 + grain * 14 + tone * 6) * np.pi) * 0.5 + 0.5
    g = 0.55 * grain + 0.25 * rings + 0.2 * tone
    c = mix(np.zeros((n, n, 3), np.float32) + dark, np.zeros((n, n, 3), np.float32) + light, g)
    gap = np.maximum(smooth(gap_px / n * count - np.minimum(vl, 1 - vl) / 1.0 * 1, -0.0005, 0.002),
                     smooth(gap_px * 0.7 / n - joint, -0.0005, 0.001))
    c = mix(c, col(12, 8, 6), gap)
    bevel = smooth(np.minimum(vl, 1 - vl), 0, 0.08)
    h = bevel * 0.5 + grain * 0.2 - gap * 0.5
    return c, h, gap, grain


def floor(n=1024):
    c, h, gap, grain = planks(n, 12, True, col(48, 30, 18), col(120, 82, 50))
    x, y = grid(n)
    # scratches + worn varnish
    scr = smooth(np.abs(np.sin((x * 3 + y * 0.4) * 160 + noise(n, 2) * 40)), 0.995, 1.0) * noise(n, 2.0)
    wear = noise(n, 2.4)
    c = mix(c, c * 1.35, scr * 0.6)
    c, stain, drips, mould = age(c, n, 0.5)
    rough = 0.42 + wear * 0.35 + gap * 0.4 + scr * 0.2
    save("T_Floor_D", c)
    save("T_Floor_N", normal_from(h + scr * 0.05, 4.0))
    save("T_Floor_R", rough)


def woodwall(n=1024):
    c, h, gap, grain = planks(n, 8, False, col(40, 26, 16), col(95, 64, 40), gap_px=4)
    c, stain, drips, mould = age(c, n, 0.7)
    save("T_WoodWall_D", c)
    save("T_WoodWall_N", normal_from(h, 4.0))
    save("T_WoodWall_R", 0.6 + grain * 0.2 + mould * 0.2)


def ceiling(n=1024):
    x, y = grid(n)
    base = np.zeros((n, n, 3), np.float32) + col(185, 180, 168)
    c = base * (0.9 + 0.12 * noise(n, 1.0)[..., None])
    # water stain rings, brown at the edge
    st = noise(n, 2.6)
    ring = smooth(st, 0.7, 0.72) - smooth(st, 0.73, 0.76)
    inner = smooth(st, 0.72, 0.8)
    c = mix(c, c * col(200, 160, 100) * 1.1, inner * 0.6)
    c = mix(c, col(110, 80, 45), np.clip(ring, 0, 1) * 0.7)
    # cracks
    cr = noise(n, 1.8)
    crack = smooth(0.006 - np.abs(cr - 0.5), 0, 0.004) * smooth(noise(n, 2.2), 0.55, 0.7)
    c = mix(c, col(50, 45, 40), crack)
    c, stain, drips, mould = age(c, n, 0.4)
    h = noise(n, 1.0) * 0.3 - crack * 0.5
    save("T_Ceiling_D", c)
    save("T_Ceiling_N", normal_from(h, 2.5))
    save("T_Ceiling_R", 0.9 - inner * 0.1)


def grime(n=512):
    save("T_Grime", noise(n, 2.6) * 0.6 + noise(n, 1.6) * 0.4)


# ---- blood (decals, rgba)
BLOOD_FRESH = col(105, 6, 6)
BLOOD_DRY = col(45, 6, 4)


def blood_rgba(a, n):
    # color from the mask: thick = fresh and dark-red, thin edges = brown and dried
    var = noise(n, 2.0)
    c = mix(np.zeros((n, n, 3), np.float32) + BLOOD_DRY, np.zeros((n, n, 3), np.float32) + BLOOD_FRESH,
            smooth(a, 0.3, 0.95) * (0.6 + 0.4 * var))
    return np.concatenate([c, a[..., None]], -1)


def blob_field(n, centers, edge_noise=0.12):
    x, y = grid(n)
    f = np.zeros((n, n), np.float32)
    for cx, cy, r in centers:
        d2 = ((x - cx) ** 2 + (y - cy) ** 2) / (r * r)
        f += np.exp(-d2 * 2.2)
    return f + (noise(n, 1.8) - 0.5) * edge_noise


def droplets(n, cx, cy, count, rmin, rmax, spread):
    x, y = grid(n)
    a = np.zeros((n, n), np.float32)
    for _ in range(count):
        ang = rng.random() * np.pi * 2
        dist = rng.random() ** 0.6 * spread
        px, py = cx + np.cos(ang) * dist, cy + np.sin(ang) * dist
        r = rng.uniform(rmin, rmax) * (1 - dist / spread * 0.6)
        # stretched away from the center like it actually flew there
        dx, dy = x - px, y - py
        along = dx * np.cos(ang) + dy * np.sin(ang)
        across = -dx * np.sin(ang) + dy * np.cos(ang)
        d = np.sqrt((along / 2.2) ** 2 + across ** 2)
        a = np.maximum(a, smooth(r - d, -0.002, 0.003))
    return a


def blood_pool(n=1024):
    cs = [(0.5 + rng.normal() * 0.07, 0.5 + rng.normal() * 0.07, rng.uniform(0.08, 0.18)) for _ in range(7)]
    a = smooth(blob_field(n, cs), 0.45, 0.55)
    a = np.maximum(a, droplets(n, 0.5, 0.5, 70, 0.004, 0.02, 0.45))
    save("T_Blood_Pool", blood_rgba(a, n), "RGBA")


def blood_smear(n=1024):
    x, y = grid(n)
    # something dragged along x. starts at a puddle, wobbly width, streaky,
    # thins out and breaks up toward the end. (ay big = only changes along x)
    cen = 0.5 + (noise(n, 3.6, ax=1, ay=80) - 0.5) * 0.14
    half = (0.05 + 0.1 * noise(n, 3.4, ax=1, ay=80)) * (0.45 + 0.55 * smooth(1 - x, 0.0, 0.9))
    edge = (noise(n, 2.4, ax=7, ay=1) - 0.5) * 0.04
    band = smooth(half + edge - np.abs(y - cen), 0, 0.01)
    fade = smooth(1 - x, 0.05, 0.85)
    streak = noise(n, 2.6, ax=30, ay=0.7)  # long streaks along the drag
    a = band * smooth(streak * 0.9 + fade * 0.6 - 0.3, 0.05, 0.3)
    a *= smooth(noise(n, 2.2, ax=3, ay=1) + fade * 0.7, 0.42, 0.58)  # breaks up near the end
    a *= 0.55 + 0.45 * noise(n, 1.6, ax=12, ay=1)  # thin bits you can see the floor through
    a *= smooth(x, 0.02, 0.13) * smooth(0.99 - x, 0, 0.06)
    a = np.maximum(a, smooth(blob_field(n, [(0.09, 0.5, 0.09), (0.15, 0.47, 0.06)]), 0.5, 0.6))
    a = np.maximum(a, droplets(n, 0.1, 0.5, 30, 0.003, 0.009, 0.2))
    save("T_Blood_Smear", blood_rgba(a, n), "RGBA")


def blood_spatter(n=1024):
    a = droplets(n, 0.35, 0.5, 260, 0.002, 0.016, 0.6)
    a = np.maximum(a, smooth(blob_field(n, [(0.33, 0.5, 0.07), (0.38, 0.52, 0.05)]), 0.5, 0.6))
    # a few drips running down from the big bits (down = +v)
    x, y = grid(n)
    for _ in range(9):
        px, py = 0.3 + rng.random() * 0.15, 0.45 + rng.random() * 0.1
        ln = rng.uniform(0.1, 0.4)
        w = rng.uniform(0.003, 0.007)
        a = np.maximum(a, smooth(w - np.abs(x - px), 0, 0.002) * (y > py) * smooth(py + ln - y, 0, 0.04))
    save("T_Blood_Spatter", blood_rgba(a, n), "RGBA")


def blood_hand(n=512):
    x, y = grid(n)
    a = np.zeros((n, n), np.float32)

    def caps(ax_, ay_, bx, by, r):
        px, py = x - ax_, y - ay_
        dx, dy = bx - ax_, by - ay_
        t = np.clip((px * dx + py * dy) / (dx * dx + dy * dy), 0, 1)
        d = np.sqrt((px - dx * t) ** 2 + (py - dy * t) ** 2)
        return smooth(r - d, -0.004, 0.006)
    a = np.maximum(a, caps(0.5, 0.62, 0.5, 0.72, 0.13))  # palm
    for fx, ln, ang in [(0.39, 0.22, -0.18), (0.46, 0.27, -0.05), (0.54, 0.28, 0.04), (0.61, 0.23, 0.15)]:
        a = np.maximum(a, caps(fx, 0.52, fx + np.sin(ang) * ln, 0.52 - np.cos(ang) * ln, 0.03))
    a = np.maximum(a, caps(0.36, 0.7, 0.24, 0.55, 0.035))  # thumb
    a *= smooth(noise(n, 1.5), 0.2, 0.5)  # patchy print
    # dragged down a bit
    for i in range(6):
        px = 0.4 + i * 0.045
        a = np.maximum(a, smooth(0.006 - np.abs(x - px), 0, 0.003) * (y > 0.75) * smooth(0.98 - y, 0, 0.1) * 0.8)
    save("T_Blood_Hand", blood_rgba(a, n), "RGBA")


# ---- eyeball (lat-long, row 0 = front pole)
def eyeball(w=1024, h=512):
    v = np.linspace(0, 1, h, dtype=np.float32)[:, None] * np.ones((1, w), np.float32)
    u = np.linspace(0, 1, w, dtype=np.float32)[None, :] * np.ones((h, 1), np.float32)
    ang = v * 180.0  # degrees from the front
    pupil = smooth(6.5 - ang, 0, 0.8)
    iris = smooth(17 - ang, 0, 1.2)
    limbal = smooth(17.5 - ang, 0, 1) * smooth(ang - 13, 0, 3)
    fib = noise(w, 2.0, ax=1.0, ay=20, m=h)  # radial iris fibres
    sclera = np.zeros((h, w, 3), np.float32) + col(222, 210, 180)  # yellowed
    sclera *= (0.9 + 0.1 * noise(w, 1.5, m=h))[..., None]
    # bloodshot veins creeping in from the back toward the iris
    vn = noise(w, 1.9, ax=1.0, ay=4, m=h)
    vein = smooth(0.012 - np.abs(vn - 0.5), 0, 0.008) * smooth(ang, 20, 70)
    vn2 = noise(w, 1.7, ax=1.0, ay=3, m=h)
    vein = np.maximum(vein, smooth(0.008 - np.abs(vn2 - 0.5), 0, 0.006) * smooth(ang, 25, 90) * 0.8)
    c = mix(sclera, col(150, 20, 20), vein)
    c = mix(c, c * col(255, 190, 170), smooth(ang, 60, 140) * 0.25)  # redder toward the back
    irisc = mix(np.zeros((h, w, 3), np.float32) + col(150, 140, 70), np.zeros((h, w, 3), np.float32) + col(210, 200, 120), fib)
    c = mix(c, irisc, iris)
    c = mix(c, col(30, 26, 12), limbal * 0.9)
    c = mix(c, col(3, 3, 3), pupil)
    save("T_EyeBall", c)


if __name__ == "__main__":
    wallpaper(); kidswall(); floor(); woodwall(); ceiling(); grime()
    blood_pool(); blood_smear(); blood_spatter(); blood_hand()
    eyeball()
