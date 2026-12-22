# What the Remix page is made of: the mouth a song is fed to, the jars its stems are kept in, an organ for every one of them, the pipe between them, the
# keys of the recipes and the fader between the song and our band. And the black goo that hangs from things. Sculpted as distance fields and photographed like
# everything in iron.py.
#   /Applications/Blender.app/Contents/MacOS/Blender -b --factory-startup -P art/flesh.py -- OUTDIR mouth jar heart guts tongue brain hand ribs eye pipe goo rkey xcap crt
# `zsh art/make.sh` renders them with everything else and packs them into web/art. One unit is one point on the screen, seen from straight above.
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from works import *
import numpy as np
F = np.float32
R3 = B.rot


class Iron(Iron):                                               # a line is felt out in steps. In polished metal every one of them shows, so here they are shorter than a point
    def worm(s, pts, rad, sec=None, n=26, up=(0, 0, 1)): P = np.asarray(pts, float); return super().worm(pts, rad, sec, max(n, int(np.linalg.norm(np.diff(P, axis=0), axis=1).sum() / .45)), up)


def raw(name='raw', dark=(.016, .0010, .0009), wet=(.16, .0060, .0040), rough=.20, seed=0.0):          # wet meat, nearly black: red where it is thin, with a skin of water over it
    m = bpy.data.materials.new(name); T = Tree(m, None, seed); mid, fine, dust = T.noise(.055, 7, .62, seed=2), T.noise(.38, 6, .7, seed=3), T.noise(1.6, 3, .6, seed=4); e, c = T.edge(2.4), T.cave(8, 12)
    k = ((mid - .5) * 2.4 + (fine - .5) * 1.3 + e * .55 - c * .9 + .42).sat(); col = T.mix(k, dark, wet); col = T.mix((c * 1.5).sat(), col, (.002, .0008, .0008))
    m = T.into(Base_Color=col, Metallic=(.30 + e * .3).sat(), Roughness=(rough + (dust - .5) * .16 + (mid - .5) * .10).hi(.05).lo(1.0), Normal=T.bump(fine * .55 + dust * .08 + mid * 1.1, .9, .9)); b = m.node_tree.nodes['Principled BSDF']; b.inputs['Coat Weight'].default_value = .9; b.inputs['Coat Roughness'].default_value = .07; return m


def on(f, pts, lift=0.0, top=92.0):                             # the points of a line in the plane, laid onto whatever is highest there
    P = np.asarray(pts, float); z = np.arange(0, top, .5); X = np.concatenate([np.stack([np.full(len(z), x), np.full(len(z), y), z], 1) for x, y in P[:, :2]]); d = B.measure(f, X).reshape(len(P), -1); h = np.array([z[np.nonzero(q < 0)[0][-1]] if (q < 0).any() else 0 for q in d]); return [(x, y, k + lift) for (x, y), k in zip(P[:, :2], h)]


def branch(R, x, y, a, l, bend, n=7):                           # a line that wanders off: for veins
    P = [(x, y)]
    for i in range(n): a += bend * R.uniform(.2, 1.8) / n + R.uniform(-.16, .16); x += math.cos(a) * l / n; y += math.sin(a) * l / n; P.append((x, y))
    return P


def veins_on(f, name, roots, seed, m, r=1.7, lift=-.25, vox=.36, box=70, kids=3):       # raised veins that fork twice
    R = random.Random(seed); I = Iron(1.1)
    def lay(P, r0, r1):                                         # as far as there is something to lie on
        Q = on(f, P, 0); n = next((i for i in range(1, len(Q)) if Q[i][2] < 13 or Q[i - 1][2] - Q[i][2] > 7), len(Q)); Q = Q[:n]
        if n >= 4: I.worm([(x, y, z + (r0 + (r1 - r0) * i / (n - 1)) * lift) for i, (x, y, z) in enumerate(Q)], [r0 + (r1 - r0) * (i / (n - 1)) ** .8 for i in range(n)], n=48)
    for x, y, a, l, bend in roots:
        P = branch(R, x, y, a, l, bend, 14); lay(P, r, r * .22)
        for k in range(kids):
            j = 2 + int(k * 9 / max(1, kids)) + R.randint(0, 2); q = P[min(j, len(P) - 2)]; sd = R.choice((-1, 1)); b = a + bend * j / 14 + sd * R.uniform(.45, .85); Q = branch(R, *q, b, l * R.uniform(.30, .52), sd * R.uniform(-.9, .3), 10); lay(Q, r * .60, .16)
            if R.random() < .8: q2 = Q[R.randint(3, 6)]; lay(branch(R, *q2, b - sd * R.uniform(.5, .9), l * R.uniform(.16, .28), R.uniform(-.5, .5), 7), r * .36, .14)
    return carved(name, I, (-box, -box - 12, 0), (box, box + 12, 92), m, vox, least=20)


def organ(out, name, w, h, glow, power, cy=0, cx=0, samples=96):       # its picture, and the light in its veins alone
    shot(out, name, w, h, 3, cx, cy, samples, normals=False, shade=False); plain(); only((glow, power)); shot(out, name + '_lit', w, h, 3, cx, cy, 64, normals=False, shade=False)


def body(key=1.0, red=.9, reach=1.1): night(key, red, reach, fill=1.2)
def vein_mat(): return mat('vein', (.085, .0026, .0016), .2, .22, emit=(1, .030, .009), power=.10, coat=1, coat_rough=.05)
def tube(I, pts, r, n=40): I.worm(pts, r, n=n); return I


# ================================================================== the heart: the drums
def heart(out):
    body(); K, V = raw('k'), vein_mat(); tl = R3((0, 0, 1), 24); tr = R3((0, 0, 1), -10)
    aorta = B.Worm([(4, 4, 30), (0, 26, 36), (4, 42, 34), (18, 49, 29), (31, 42, 20), (35, 26, 12)], [10, 9.6, 9.0, 8.4, 7.6, 7], n=50); pulm = B.Worm([(-9, 8, 46), (-8, 24, 50), (-20, 36, 42), (-38, 40, 30), (-48, 38, 22)], [9.4, 8.8, 8, 7, 6.4], n=40); cava = B.Worm([(-27, 14, 24), (-29, 34, 22), (-27, 58, 20)], [7.4, 7, 6.6], n=20); heads = [B.Worm([(x, 44, 33), (x + d, 56, 32), (x + d * 1.8, 68, 30)], [4.2, 3.8, 3.7], n=16) for x, d in ((0, -2.5), (9.5, 0), (19, 2.6))]
    cut_ = [B.Worm([a, b], [r, r], n=4) for a, b, r in (((-27, 53, 20), (-27, 66, 20), 4.7), ((-44, 38.6, 25.5), (-56, 36, 17), 4.4), ((-4.0, 62, 31), (-6.0, 76, 29), 2.4), ((9.5, 62, 31), (9.5, 76, 29), 2.4), ((23, 62, 31), (25.4, 76, 29), 2.4), ((35.4, 30, 13), (36.5, 16, 9), 4.6))]
    seam_ = B.Worm([(14, 16, 50), (2, -2, 57), (-3, -20, 55), (4, -40, 42), (12, -52, 28)], [1.5, 1.7, 1.7, 1.4, .8], n=40)
    def f(p):
        d = B.egg(p.to((9, -15, 25), tl), 28, 40, 27); d = B.smin(d, B.egg(p.to((-11, -8, 29), tr), 26, 33, 25), 9); d = B.smin(d, B.egg(p.to((-24, 16, 26)), 14.5, 13.5, 15), 6); d = B.smin(d, B.egg(p.to((24, 14, 22)), 14, 13, 14), 6); d = B.smax(d, -seam_(p), 3.4)
        for w in (aorta, pulm, cava, *heads): d = B.smin(d, w(p), 4.2 if w is not aorta else 5.5)
        for w in cut_: d = B.smax(d, -w(p), 1.0)
        n = np.sin(p.x * F(.42) + F(1.7) * np.sin(p.y * F(.19))) * np.sin(p.y * F(.36) + F(1.3) * np.sin(p.x * F(.21) + 2)) * F(.42); return d + n if d is not B.FAR else d
    carved('heart', f, (-62, -66, -2), (52, 78, 68), K, .40); veins_on(f, 'veins', [(14, 10, -1.9, 62, .3), (-14, 4, -1.4, 52, -.5), (28, 4, -1.7, 46, .4), (-30, 10, -1.2, 44, -.2)], 5, V, 1.5, kids=4); ch = chrome('c', v=.62, rough=.12, dirt=.5)
    P = on(f, [(9, 9), (3, 0), (-1, -9), (-2.4, -18), (0, -27), (4, -36)], 0); I = Iron(.6)          # it has been opened before
    for i, (x, y, z) in enumerate(P): s = (-1) ** i * .5; I.worm([(x - 6.4, y + s, z - 1.5), (x - 5.0, y + s, z + 3.4), (x, y, z + 5.2), (x + 5.0, y - s, z + 3.4), (x + 6.4, y - s, z - 1.5)], [1.05] * 5, n=22)
    carved('staples', I, (-20, -46, 20), (24, 20, 74), ch, .3, least=20); organ(out, 'org_heart', 132, 156, V, 2.6, 5)


# ================================================================== the guts: the bass
def guts(out):
    body(); K, V = raw('k', rough=.16), vein_mat(); R = random.Random(4); rows = 6; small = []
    for i in range(rows):
        y = 24 - i * 13.6; w = (29, 33, 35, 34, 29, 18)[i]; s = 1 if i % 2 else -1
        for k in range(6): t = k / 5; small.append((s * (-w + 2 * w * t) + R.uniform(-1.5, 1.5), y + 2.6 * math.sin(t * 7 + i * 2) - (t - .5) * 3, 24 + 9 * math.sin(math.pi * t) + 3 * math.sin(t * 9 + i) + (i % 2) * 2))
    N = 260; sm = B.Worm(small, [7.3 + .5 * math.sin(i * 1.7) for i in range(len(small))], n=N); big = B.Worm([(-44, -58, 16), (-50, -40, 18), (-51, -10, 20), (-50, 20, 22), (-40, 42, 26), (-18, 47, 30), (4, 44, 32), (26, 48, 30), (43, 41, 25), (51, 18, 21), (51, -12, 19), (47, -40, 18), (32, -58, 20), (14, -62, 22), (2, -70, 20)], [9.6, 10, 10, 10.4, 10.6, 10.4, 10.2, 10.4, 10.4, 10, 9.8, 9.4, 8.8, 8, 6], n=150)
    pouch = lambda u, v, t, r: B.oval(u, v, r * (F(1) - F(.16) * np.abs(np.cos(t * F(math.pi * 21))) ** 5), r * (F(1) - F(.16) * np.abs(np.cos(t * F(math.pi * 21))) ** 5)); ringed = lambda u, v, t, r: B.oval(u, v, r + F(.35) * np.sin(t * F(150)), r + F(.35) * np.sin(t * F(150)))
    f = lambda p: B.smin(sm(p, ringed), big(p, pouch), 1.4)
    carved('guts', f, (-66, -82, -2), (66, 66, 56), K, .42); veins_on(f, 'veins', [(-50, 34, -1.6, 70, .1), (50, 30, -1.5, 66, -.1), (-30, 47, 0, 58, 0), (-20, 16, -1.2, 58, .8), (18, 20, -1.9, 60, -.6)], 9, V, 1.2, kids=3); I = Iron(1.0); ch = chrome('c', v=.6, rough=.12, dirt=.5)
    for t in (.06, .94): i = int(t * 150); c, tn = big.C[i], big.T[i]; o = lathe('clamp', [(10.6, -3), (11.8, -2.4), (11.8, 2.4), (10.6, 3)], ch, 48, cap=False); o.rotation_euler = Vector(tn).to_track_quat('Z', 'Y').to_euler(); o.location = tuple(c)
    organ(out, 'org_guts', 136, 156, V, 2.6, -8)


# ================================================================== the tongue: the voice
def tongue(out):
    body(1.0, .8); K, V, W = raw('k', wet=(.20, .0085, .0055)), vein_mat(), iron('t', paint=(.36, .33, .26), bare=(.30, .26, .20), rough=.28, wear=.4, rust=.30, scratch=.3, spots=.2, relief=.35, rusty=((.16, .030, .010), (.05, .012, .006))); a, b = 45, 35; lip = []
    for i in range(25):
        t = 2 * math.pi * i / 24 + math.pi / 2; x, y = a * math.cos(t), b * math.sin(t); bow = 5.0 * math.exp(-(x / 7) ** 2) if y > 0 else 0; lip.append((x, y - bow + 14, 20 + 10 * abs(math.sin(t)) ** .8 - (0 if y > 0 else -4)))
    L = B.Worm(lip, [(9.6 if y > 14 else 11.4) * (.42 + .58 * abs(math.sin(2 * math.pi * i / 24 + math.pi / 2)) ** .7) for i, (x, y, z) in enumerate(lip)], n=90); T = B.Worm([(0, 6, 8), (1, -2, 26), (2, -20, 42), (-1, -38, 46), (-6, -54, 40), (-2, -68, 32), (10, -77, 27), (20, -74, 26)], [15, 17, 16.5, 15, 12.5, 9.5, 6.0, 1.6], up=(0, .3, 1), n=90)
    flesh = lambda u, v, t, r: B.smax(B.oval(u, v, r, r * F(.56)), F(.9) - np.sqrt(u * u * F(1.0) + (v - r * F(.62)) ** 2 + F(.01)) + F(0), 2.0) + F(.16) * np.sin(u * F(2.1)) * np.sin(t * F(170))
    def f(p):
        d = L(p); d = d + np.sin(np.arctan2(p.y - F(14), p.x) * F(46)) * F(.28) if d is not B.FAR else d; return B.smin(d, T(p, flesh), 1.2)
    def teeth(p):
        q = p.both(.3); d = B.FAR
        for k, (w, h, dp) in enumerate(((5.1, 9.6, 3.4), (4.6, 8.6, 3.3), (4.3, 13.5, 3.8), (3.9, 8.0, 3.4), (3.7, 7.0, 3.2), (3.5, 6.0, 3.0))):
            an = (.044, .128, .208, .284, .352, .414)[k] * math.pi; x = 36.5 * math.sin(an); y = 14 + 28 * math.cos(an) - h * .55 * math.cos(an); d1 = tooth(w, h, dp, 1.2)(q.to((x - h * .5 * math.sin(an), y, 23 - x * .10), R3((0, 0, 1), -math.degrees(an) * .80))); d = d1 if d is B.FAR else (d if d1 is B.FAR else B.smin(d, d1, .5))
        for k, (w, h, dp) in enumerate(((3.9, 7.4, 3.0), (3.9, 7.4, 3.0), (3.9, 10.8, 3.4), (3.7, 7.0, 3.1), (3.5, 6.0, 3.0))):
            an = (.036, .108, .180, .250, .318)[k] * math.pi; x = 36 * math.sin(an); y = 14 - 28 * math.cos(an) + h * .55 * math.cos(an); d1 = tooth(w, h, dp, 1.2)(q.to((x - h * .5 * math.sin(an), y, 21 - x * .08), R3((0, 0, 1), math.degrees(an) * .80))); d = d1 if d is B.FAR else (d if d1 is B.FAR else B.smin(d, d1, .5))
        return d
    slab('throat', [(39 * math.cos(q * math.pi / 32), 14 + 30 * math.sin(q * math.pi / 32)) for q in range(64)], [(0, 1), (0, 4)], mat('dark', (.003, .0004, .0004), 0, .5), smooth=False); carved('mouth', f, (-62, -88, -2), (62, 64, 66), K, .40); carved('teeth', teeth, (-46, -24, 2), (46, 48, 40), W, .34, least=20); veins_on(f, 'veins', [(-7, -8, -1.5, 56, .1), (8, -10, -1.65, 52, -.1), (1, -2, -1.55, 40, 0)], 3, V, 1.15, kids=4)
    ch = chrome('c', v=.7, rough=.08, dirt=.3); c = T.C[int(.62 * 90)]; o = lathe('stud', [(5.2, -2)] + [(5.2 * math.cos(t), 4.6 * math.sin(t)) for t in (.1, .4, .7, 1.0, 1.3)] + [(.001, 4.6)], ch, 48, loc=(c[0], c[1], on(f, [(c[0], c[1])], 0)[0][2] + .4)); organ(out, 'org_tongue', 132, 156, V, 2.8, -12)


# ================================================================== the brain: the music. Its folds grow by themselves, the way corals and zebras do
def folds(n=256, steps=5200, seed=2):
    r = np.random.default_rng(seed); U = np.ones((n, n * 2), F); W = np.zeros_like(U); W += (r.random(W.shape) < .02) * F(.9); f_, k_ = F(.0545), F(.0620); lap = lambda a: (np.roll(a, 1, 0) + np.roll(a, -1, 0) + np.roll(a, 1, 1) + np.roll(a, -1, 1)) * F(.2) + (np.roll(np.roll(a, 1, 0), 1, 1) + np.roll(np.roll(a, 1, 0), -1, 1) + np.roll(np.roll(a, -1, 0), 1, 1) + np.roll(np.roll(a, -1, 0), -1, 1)) * F(.05) - a
    for _ in range(steps): uvv = U * W * W; U += F(1.0) * lap(U) - uvv + f_ * (1 - U); W += F(.5) * lap(W) + uvv - (f_ + k_) * W
    W = (W - W.min()) / (W.max() - W.min())
    for _ in range(3): W = W + F(.6) * lap(W)
    return W
def brain(out):
    body(1.5, 1.6, 1.25); K, V = raw('k', wet=(.21, .0085, .0056), rough=.19), vein_mat(); W = folds(); n, m = W.shape
    def fold(p, sc):                                            # read off the grown sheet, wrapped round from three sides
        def at(a, b): i, j = (a * F(sc)) % n, (b * F(sc)) % m; i0, j0 = np.floor(i).astype(int), np.floor(j).astype(int); u, v = i - i0, j - j0; i0 %= n; j0 %= m; i1, j1 = (i0 + 1) % n, (j0 + 1) % m; return (W[i0, j0] * (1 - u) + W[i1, j0] * u) * (1 - v) + (W[i0, j1] * (1 - u) + W[i1, j1] * u) * v
        return at(p.y + p.z * F(.55) + 200, np.abs(p.x) + p.z * F(.55) + 90)
    stem = B.Worm([(0, -26, 22), (1, -42, 26), (-1, -58, 24), (1, -74, 20)], [9, 7.6, 6.2, 5.2], n=40)
    def f(p):
        q = p.both(.2); d = B.egg(q.to((24, 10, 22)), 27.5, 45, 33); d = B.smin(d, B.egg(q.to((30, -14, 18)), 22, 24, 24), 7); 
        if d is not B.FAR: d = d - (fold(p, 2.35) - F(.42)) * F(6.2) * B.step(d, 12, 2)
        c = B.egg(q.to((16, -34, 18)), 17, 13.5, 17); c = c + np.sin((p.y + np.abs(p.x) * F(.35)) * F(2.4)) * F(.55) if c is not B.FAR else c; d = B.smin(d, c, 2.2); s = stem(p, lambda u, v, t, r: B.oval(u, v, r + F(.6) * np.sin(t * F(62)), r + F(.6) * np.sin(t * F(62)))); d = B.smin(d, s, 2.4); return B.smax(d, F(2.2) - np.abs(p.x) - F(30) * B.step(-p.y, 22, 26), 2.6)
    carved('brain', f, (-60, -80, -2), (60, 62, 66), K, .40); veins_on(f, 'veins', [(-6, 52, -2.2, 58, .5), (7, 50, -.9, 58, -.5), (-8, 20, 3.5, 50, .5), (9, 14, -.4, 50, -.4), (-10, -8, 3.6, 44, .3), (10, -10, -.5, 44, -.3)], 8, V, 1.25, kids=4); ch = chrome('c', v=.62, rough=.12, dirt=.5)
    for x, y in ((-33, 30), (34, 26), (-20, -2), (22, -4)): z = on(f, [(x, y)], 0)[0][2]; o = lathe('pin', [(3.4, -4), (3.4, 1.4), (2.6, 2.2), (1.5, 2.4), (1.5, 9), (2.2, 9.6), (2.2, 11), (.001, 11.6)], ch, 32, loc=(x, y, z)); o.rotation_euler = (math.radians(-y * .5), math.radians(x * .7), 0)
    organ(out, 'org_brain', 132, 156, V, 2.6, -9)


# ================================================================== the hand: a guitar. The bones of one, and wires for sinews
def hand(out):
    body(1.1, .7); K, V = chrome('k', v=.40, rough=.20, dirt=1.0, rust=.24, pits=1.0, beaten=.5), vein_mat(); BN = Iron(1.1); fingers = [((-15, -22), 118, (30, 20, 13.5, 10)), ((-6, -17), 101, (33, 23.5, 16, 11)), ((4, -17), 86, (32, 22.5, 15, 10.5)), ((13, -21), 68, (29, 18.5, 12, 9.5))]; tips = []
    def bone_(p, q, r): p, q = V3(*p), V3(*q); BN.worm([p, p + (q - p) * .16, p + (q - p) * .5, p + (q - p) * .84, q], [r * 1.28, r * 1.02, r * .70, r * .96, r * 1.20], n=18)
    for (x, y), a, L in fingers:
        P = (x, y, 24); t = math.radians(a); z = 24; pts = [P]; curl = -.02 if a > 90 else .02
        for i, l in enumerate(L): z += (3.0, 6.0, 1.0, -6.0)[i]; t += (0, .05, .10, .14)[i] * (-1 if a > 93 else 1 if a < 85 else .2); Q = (P[0] + l * math.cos(t), P[1] + l * math.sin(t), z); d = V3(Q[0] - P[0], Q[1] - P[1], Q[2] - P[2]); d /= np.linalg.norm(d); bone_(tuple(V3(*P) + d * 1.3), tuple(V3(*Q) - d * 1.3), (4.3, 3.9, 3.4, 2.6)[i]); P = Q; pts.append(Q)
        tips.append(pts); BN.thorn(P, (math.cos(t), math.sin(t)), 9, 2.4, 0, -.5)
    P = (-21, -30, 27); t = math.radians(155); pts = [P]
    for i, l in enumerate((22, 16, 13)): t -= (.0, .34, .36)[i]; Q = (P[0] + l * math.cos(t), P[1] + l * math.sin(t), P[2] + (4, 5, -2)[i]); d = V3(Q[0] - P[0], Q[1] - P[1], Q[2] - P[2]); d /= np.linalg.norm(d); bone_(tuple(V3(*P) + d * 1.2), tuple(V3(*Q) - d * 1.2), (4.8, 4.0, 3.2)[i]); P = Q; pts.append(Q)
    BN.thorn(P, (math.cos(t), math.sin(t)), 9, 2.8, 0, -.5); tips.append(pts); wrist = [((x, y, z), (a, b, c)) for x, y, z, a, b, c in ((-17, -28, 23, 6.5, 5.6, 7), (-7, -26, 24, 6, 6, 7.5), (3, -26, 24, 6, 5.8, 7.5), (12, -29, 23, 6, 5.6, 7), (-13, -37, 22, 6.6, 5.4, 7), (-2, -36.5, 23, 6.6, 5.8, 7.5), (9, -38, 22, 6.2, 5.2, 7))]; arm = [B.Worm([(-9.5, -43, 21), (-9, -52, 21), (-8, -70, 20), (-7.6, -84, 19)], [7.4, 5.6, 4.4, 4.6], n=20), B.Worm([(8, -44, 20), (8, -52, 20), (7, -70, 19), (6.4, -84, 18)], [5.4, 4.2, 3.6, 3.9], n=20)]
    def f(p):
        d = BN(p)
        for at, r in wrist: e = B.egg(p.to(at), *r); d = e if d is B.FAR else (d if e is B.FAR else B.smin(d, e, .8))
        for w in arm: e = w(p); d = e if d is B.FAR else (d if e is B.FAR else B.smin(d, e, .8))
        return d
    carved('hand', f, (-68, -88, -2), (66, 84, 52), K, .36, least=30); I = Iron(.6)
    for k, pts in enumerate(tips):                              # red wires pulled through the joints, down to the wrist
        Q = [(x + 1.6, y, z + 4.6) for x, y, z in pts]; I.worm([(-3 + k * 1.6, -80, 27), (-5 + k * 2.4, -46, 31), *Q], [1.05] * (len(Q) + 2), n=70)
    carved('wires', I, (-68, -88, 0), (66, 84, 60), V, .30, least=20); ch = chrome('c', v=.62, rough=.12, dirt=.5); along_y(lathe('cuff', [(15, 0), (16.4, .8), (16.4, 8), (15, 8.8)], ch, 80, cap=False), -76, 20); organ(out, 'org_hand', 136, 172, V, 2.6, 0)


# ================================================================== the ribs: a piano
def ribs(out):
    body(1.1, .9); K, V = chrome('k', v=.38, rough=.20, dirt=1.0, rust=.24, pits=1.0, beaten=.5), vein_mat(); I = Iron(1.3); N = 9
    for i in range(N):
        t = i / (N - 1); y = 46 - 92 * t; w = 22 + 32 * math.sin(math.pi * min(1, .16 + t * .66)) ** .9; front = 50 - 6 * abs(t - .4); r = 3.3 - .5 * t; end = i < 7
        for s in (-1, 1): I.worm([(s * 4, y + 5, 9), (s * w * .62, y + 8, 11), (s * w, y - 1, 24), (s * w * .84, y - 10, 38), (s * w * (.44 if end else .62), y - (13 if end else 16), front - 3)] + ([(s * 5.5, y - 9 + t * 7, front)] if end else []), [r, r * 1.08, r * 1.14, r * 1.05, r * .92] + ([r * .8] if end else []), sec=lambda u, v, t, r: B.oval(u, v, r * F(1.25), r * F(.80)), n=44, up=(0, .2, 1))
    spine = [((0, 58 - k * 11.6, 9 + 2 * math.sin(k * .5)), k) for k in range(13)]; cord = B.Worm([(0, 62, 9), (0, 20, 9), (0, -40, 9), (0, -88, 9)], [4.6, 4.6, 4.4, 3.6], n=30); st = B.Worm([(0, 42, 50), (0, 22, 53), (0, 0, 52), (0, -14, 49), (0, -28, 44)], [6.4, 5.0, 5.6, 4.6, 1.0], up=(0, 0, 1), n=40)
    def f(p):
        d = I(p); e = st(p, lambda u, v, t, r: B.oval(u, v, r * F(1.12), r * F(.55))); d = e if d is B.FAR else (d if e is B.FAR else B.smin(d, e, 2.4)); e = cord(p); d = e if d is B.FAR else (d if e is B.FAR else B.smin(d, e, 1.4))
        for at, k in spine:
            q = p.to(at); e = B.brick(q, 7.4, 4.2, 6.0, 2.2); g_ = B.rod(q, (-13, 1.5, -1), (13, 1.5, -1), 1.7); h_ = B.rod(q, (0, 1, 4), (0, -4, 10), 2.0, 1.1)
            for x in (e, g_, h_): d = x if d is B.FAR else (d if x is B.FAR else B.smin(d, x, 1.3))
        return d
    carved('ribs', f, (-66, -96, -2), (66, 70, 60), K, .38, least=30); g_ = Iron(3.0)          # and something still alive in it
    for s in (-1, 1): g_.worm([(s * 7, 34, 24), (s * 17, 14, 24), (s * 19, -10, 23), (s * 14, -28, 22)], [9, 13.5, 14.5, 8], n=30)
    carved('lungs', g_, (-44, -50, 2), (44, 50, 44), V, .5); organ(out, 'org_ribs', 136, 172, V, 1.1, -10)


# ================================================================== the eye: anything else, or a whole song that nobody has taken apart
def eye(out):
    body(1.0, .9); K, V = raw('k'), vein_mat(); W = mat('white', (.30, .22, .19), 0, .16, grain=.08, scale=.8, coat=1, coat_rough=.03); r = 41; c = V3(0, 12, 26)
    o = lathe('ball', [(.001, -r)] + [(r * math.sin(t), -r * math.cos(t)) for t in [math.pi * i / 60 for i in range(1, 60)]] + [(.001, r)], W, 160, loc=tuple(c)); m = bpy.data.materials.new('iris'); T = Tree(m); x, y = T.x, T.y - 12; rr = (x * x + y * y) ** .5
    sph = lambda q: float(np.sqrt(max(0, r * r - q * q))); lathe('ring', [(20.4, sph(20.4) + .1), (19.2, sph(19.2) + 1.2), (17.4, sph(17.4) + .7)], mat('lim', (.010, .003, .003), 0, .2, coat=1, coat_rough=.03), 120, loc=tuple(c), cap=False); hot = lit('hot', (1, .040, .012), 1.0); dk = mat('pup', (.001, .001, .001), 0, .08, coat=1, coat_rough=.02); R = random.Random(3); mb = []
    for i in range(150): a = 2 * math.pi * (i + R.uniform(-.4, .4)) / 150; r0, r1 = R.uniform(5.5, 9), R.uniform(15, 18); bar(c[0] + r0 * math.cos(a), c[1] + r0 * math.sin(a), c[0] + r1 * math.cos(a), c[1] + r1 * math.sin(a), R.uniform(.5, .9), hot, z=c[2] + sph(r1) + 1.2 + R.uniform(0, .3), w1=.25)
    slab('back', outline(36, 36, 18, 32, cx=c[0], cy=c[1]), [(0, c[2] + sph(18) + .4), (0, c[2] + sph(18) + .6)], mat('bk', (.02, .001, .001), 0, .3), smooth=False); slab('pupil', [(5.4 * math.cos(q * math.pi / 32) * abs(math.cos(q * math.pi / 32)) ** .4, 12 + 16.5 * math.sin(q * math.pi / 32)) for q in range(64)], [(0, c[2] + sph(16) + 1.6), (0, c[2] + sph(16) + 3.6)], dk, smooth=False); lathe('cornea', [(q, c[2] + sph(20) + 1 + 7.5 * math.sqrt(max(0, 1 - (q / 20) ** 2))) for q in (20, 19, 17, 14, 10, 6, 3, .001)], glass_('co', (1, 1, 1), .02, 1.45, .03), 96, loc=(c[0], c[1], 0), cap=False)
    I = Iron(3.0)                                               # the nerve and the muscles that held it
    for x0, x1, x2, x3, w in ((0, 3, -4, 5, 7.5), (-24, -22, -14, -10, 4.4), (24, 24, 15, 9, 4.6), (-11, -14, -9, -12, 3.4), (13, 12, 6, 14, 3.4)): I.worm([(x0, -14, 14), (x1, -34, 16), (x2, -54, 18), (x3, -74 + abs(x0) * .5, 15)], [w * 1.5, w, w * .8, w * .55], n=40)
    carved('nerve', I, (-46, -86, -2), (46, 0, 40), K, .4); ball = lambda p: B.ball(p.to(tuple(c)), r + .1); veins_on(ball, 'veins', [(-34, 30, -.4, 26, .5), (33, 32, -2.6, 26, -.5), (-36, -4, .3, 24, -.4), (36, -2, 2.8, 24, .4), (-8, 48, -1.4, 18, .3), (10, -26, 1.7, 18, .4), (-14, -24, 1.2, 18, -.4)], 6, V, .85, lift=-.1, vox=.3, kids=3)
    shot(out, 'org_eye', 132, 156, 3, 0, -8, 96, normals=False, shade=False); plain(); only((V, 2.4), (hot, 1.3)); shot(out, 'org_eye_lit', 132, 156, 3, 0, -8, 64, normals=False, shade=False)


# ================================================================== the mouth. What a song is fed to: a lip held open by claws, and behind it three rings of fangs that turn against each other when it chews
def ivory(name='t'): return iron(name, paint=(.36, .33, .26), bare=(.30, .26, .20), rough=.26, wear=.4, rust=.34, scratch=.3, spots=.2, relief=.35, rusty=((.16, .030, .010), (.05, .012, .006)))
def mouth(out):
    night(1.0, .42, 2.3, fill=1.2); K = raw('k', wet=(.19, .0078, .0050)); ch = chrome('c', v=.58, rough=.12, dirt=.75, rust=.10, beaten=.35); lathe('shell', [(144, 0), (144, 7), (141, 12), (134, 15), (125, 15.4), (120, 12), (118, 4), (118, 0)], iron('i', paint=(.026, .027, .028), bare=(.46, .48, .48), wear=1.0, rust=.42, reach=2.0), 360, cap=False); R = random.Random(7)
    def lip(p):
        d = B.hoop(p.to((0, 0, 11)), 112, 12.0, .92)
        return d if d is B.FAR else d + np.sin(np.arctan2(p.y, p.x) * F(84)) * F(.62) * B.step(np.sqrt(p.x * p.x + p.y * p.y), 126, 104) + np.sin(np.arctan2(p.y, p.x) * F(19) + 1) * F(.45)
    carved('lip', lip, (-128, -128, -4), (128, 128, 27), K, .55); I = Iron(1.2)
    for i in range(14):                                         # claws, over the lip
        a = 2 * math.pi * (i + .5) / 14; c, s_ = math.cos(a), math.sin(a); t = R.uniform(-.05, .05); q = lambda r_, z, da=0.0: (r_ * math.cos(a + da), r_ * math.sin(a + da), z); I.worm([q(141, 14), q(130, 22), q(116, 27, t * .5), q(104, 23, t), q(97, 14, t * 1.5)], [6.6, 6.2, 4.9, 2.9, .3], n=34)
    for i in range(28):                                         # and thorns all round it, like fur
        a = 2 * math.pi * (i + R.uniform(-.22, .22)) / 28; big = i % 4 == 2; I.thorn((139 * math.cos(a), 139 * math.sin(a), 9), (math.cos(a), math.sin(a)), (44 if big else R.uniform(16, 27)) * 1.0, 8.4 if big else R.uniform(4.2, 5.8), (1.0 if math.cos(a) * math.sin(a) > 0 else -1.0) * (1.0 if big else R.uniform(.2, .8)), R.uniform(-.05, .25))
    carved('claws', I, (-190, -190, -3), (190, 190, 34), ch, .55)
    for i in range(14): a = 2 * math.pi * i / 14; screw_(131.5 * math.cos(a), 131.5 * math.sin(a), 14.6, 3.5, ch, i * 47, 1)
    shot(out, 'mouth', 376, 376, 2.5)
    for name, R0, r, n, long, w, seed in (('mouth_a', 100, 10, 16, 46, 7.4, 1), ('mouth_b', 74, 9, 13, 35, 6.6, 2), ('mouth_c', 48, 8, 11, 24, 5.2, 3)):
        night(1.0, .55, 1.7, fill=1.2); K = raw('k', wet=(.21, .0085, .0055)); R = random.Random(seed); T = Iron(.5); at = []
        for i in range(n): a = 2 * math.pi * (i + R.uniform(-.09, .09)) / n; c, s_ = math.cos(a), math.sin(a); g = w * R.uniform(.88, 1.1); at.append((c * (R0 - r * .55), s_ * (R0 - r * .55), g)); T.thorn((c * (R0 - r * .3), s_ * (R0 - r * .3), 9), (-c, -s_), long * R.uniform(.80, 1.08), g, R.uniform(-.35, .35), .30)
        def gum(p):
            d = B.hoop(p.to((0, 0, 6)), R0, r, .9); d = d if d is B.FAR else d + np.sin(np.arctan2(p.y, p.x) * F(n * 5)) * F(.30)
            for x, y, g in at: e = B.egg(p.to((x, y, 9)), g * 1.55, g * 1.55, g * 1.25); d = e if d is B.FAR else (d if e is B.FAR else B.smin(d, e, 3.0))
            return d
        m = R0 + r + 4; carved('gum', gum, (-m, -m, -6), (m, m, 24), K, .5); carved('fangs', T, (-m, -m, -2), (m, m, 40), ivory(), .42, least=30); shot(out, name, 2 * m + 12, 2 * m + 12, 3, normals=False, shade=False)


# ================================================================== a specimen jar: iron foot and lid, two tie rods, claws over the glass. The glass is a picture of its own, and what is in it is the page's business
def flat_(o, k): o.scale.y = k; return o                       # a turned part, laid down, would stand as high as it is wide
def jar(out):
    night(1.0, .34, 1.8, fill=1.1); Z, k = 32, .44; ir = iron('i', paint=(.070, .072, .073), bare=(.56, .57, .57), wear=1.25, rust=.52, reach=1.8); ch = chrome('c', v=.56, rough=.13, dirt=.75, rust=.12, beaten=.3); lay = lambda name, prof, m, y, seg=192, **q: flat_(along_y(lathe(name, prof, m, seg, **q), y, Z), k); GL = []
    lay('foot', [(.001, 0), (62, 0), (67, 2.0), (69, 5), (69, 9), (66.6, 10.2), (66.6, 12.4), (69, 13.6), (69, 17), (66, 20), (62, 21), (62, 25), (60, 26), (.001, 26)], ir, -114); lay('band', [(62.4, 21.4), (63.6, 22), (63.6, 25.4), (62.4, 26)], ch, -114, cap=False)
    lay('lid', [(.001, 0), (60, 0), (62, 1), (62, 5), (66, 6), (68.6, 8.5), (68.6, 19), (66, 22), (58, 25), (43, 27.4), (26, 28.6), (20, 29.4), (.001, 29.4)], ir, 70, 74 * 8, teeth=74, depth=1.5, zone=lambda r_, z: r_ > 67.5); lay('collar', [(62.4, .6), (63.6, 1.2), (63.6, 4.6), (62.4, 5.2)], ch, 70, cap=False)
    along_y(lathe('neck', [(13, 0), (13, 5), (17, 6), (17, 11), (15.4, 12), (12, 12.4), (12, 18)], ch, 96, cap=False), 98, Z)
    for sx in (-1, 1):
        x = sx * 66.5; along_y(lathe('rod', [(2.7, 0), (2.7, 206)], ch, 32), -106, Z + 21, x); along_y(lathe('nut', [(.001, 0), (5.8, 0), (6.2, .8), (6.2, 5.2), (5.8, 6), (.001, 6)], ch, 6), 92.6, Z + 21, x); along_y(lathe('dome', [(3.4, 0), (3.4, 4), (2.4, 6.4), (.001, 7.4)], ch, 32), 98.6, Z + 21, x)
        for y in (-100, 79): slab('lug', outline(13, 15, 3, cx=x, cy=y), [(0, Z + 6), (0, Z + 23), (1.2, Z + 25)], ir)
    I = Iron(1.6); R = random.Random(3)
    for x in (-47, -17, 17, 47): t = x / 60; z = Z + 62 * k * math.sqrt(max(.05, 1 - t * t)); I.worm([(x * 1.05, -92, z - 1), (x * 1.06, -80, z + 4.5), (x * .98, -66, z + 5), (x * .86, -52 - abs(x) * .16, z + 2.6)], [6.2, 5.0, 3.1, .3], n=30)
    for x in (-32, 0, 32): t = x / 60; z = Z + 62 * k * math.sqrt(1 - t * t); I.worm([(x * 1.05, 76, z - 1), (x * 1.05, 66, z + 4), (x, 55, z + 4.4), (x * .92, 44 + abs(x) * .1, z + 2.4)], [5.6, 4.4, 2.7, .3], n=30)
    carved('claws', I, (-66, -100, 6), (66, 84, 72), ch, .40); slab('label', outline(78, 13.5, 2.6, cy=-103.6), [(0, Z + 26), (0, Z + 31), (.7, Z + 31.8), (1.6, Z + 31.4), (2.0, Z + 30.9)], iron('lb', paint=(.014, .0145, .015), bare=(.45, .46, .47), wear=.8, rust=.2, reach=1.2, scratch=.3), smooth=False)
    shot(out, 'jar', 170, 256, 3, 0, 1); iron_ = [o for o in bpy.data.objects if o.type == 'MESH']
    lay('glass', [(58.5, 0), (60, 3), (60, 150), (58.6, 156), (56, 159)], glass_('g', (.90, .93, .94), .035, 1.52, .05), -89, 256, cap=False)
    for o in iron_: o.is_holdout = True
    shot(out, 'jar_glass', 170, 256, 3, 0, 1, normals=False, shade=False)


# ================================================================== the pipe from the mouth to the jars, 256 long, with four windows you can see it run through; and what lets it down into a jar
def along_x(o, x, z, y=0.0): o.rotation_euler = (0, math.pi / 2, 0); o.location = (x, y, z); return o
def pipe(out):
    night(1.0, .3, 1.8); ir = iron('i', paint=(.045, .047, .048), bare=(.50, .51, .51), wear=1.1, rust=.52, reach=1.6); ch = chrome('c', v=.54, rough=.14, dirt=.8, rust=.14, beaten=.3); Z = 16; g = glass_('g', (.90, .93, .94), .03, 1.46, .02)
    for q in range(-3, 4):
        x = q * 64; along_x(lathe('flange', [(9, -12), (11.4, -11.2), (11.4, -6), (14.6, -5.2), (14.6, -.6), (13.6, -.2), (13.6, .2), (14.6, .6), (14.6, 5.2), (11.4, 6), (11.4, 11.2), (9, 12)], ir if q % 2 else ch, 96, cap=False), x, Z); along_x(lathe('glass', [(8.4, 11), (8.4, 53)], g, 96, cap=False), x, Z)
        for a in (50, 90, 130): a = math.radians(a); along_x(lathe('stay', [(1.25, 5), (1.25, 59)], ch, 16), x, Z + 12.6 * math.sin(a), 12.6 * math.cos(a))
        for i in range(3): a = math.radians((55, 90, 125)[i]); o = lathe('bolt', [(2.6, 0), (2.6, 2.0), (1.8, 2.8), (.001, 3)], ch, 6); along_x(o, x + 5.2, Z + 12.6 * math.sin(a), 12.6 * math.cos(a))
    shot(out, 'pipe', 280, 44, 3)
    night(1.0, .3, 1.6); I = Iron(4.5); I.worm([(-17, 0, Z), (17, 0, Z)], [11.5, 11.5]); I.worm([(0, 0, Z), (0, -20, Z)], [11, 10.5]); f = lambda p: B.smin(I(p), B.ball(p.to((0, 0, Z)), 14.6), 4)
    carved('knee', f, (-15.5, -16, 0), (15.5, 17, 34), ir2 := iron('i', paint=(.045, .047, .048), bare=(.50, .51, .51), wear=1.1, rust=.52, reach=1.6), .3); ch = chrome('c', v=.54, rough=.14, dirt=.8, rust=.14, beaten=.3)
    for sx in (-1, 1): along_x(lathe('fl', [(9, -2.6), (14.8, -2.4), (14.8, 2.4), (9, 2.6)], ch, 96, cap=False), sx * 16.4, Z)
    along_y(lathe('fl', [(9, 0), (14.6, .2), (14.6, 5), (9, 5.2)], ch, 96, cap=False), -21, Z); lathe('eye', [(7.4, 28), (7.4, 31), (6.4, 32), (5.4, 31.4), (5, 29.5)], ch, 64, cap=False); lathe('lens', [(5.2, 29.5)] + [(5.2 * math.cos(a), 29.5 + 2.4 * math.sin(a)) for a in (.3, .6, .9, 1.2)] + [(.001, 31.9)], mat('gl', (.06, .0018, .0010), 0, .06, coat=1, coat_rough=.02), 64); shot(out, 'tee', 56, 56, 3, 0, -2)


# ================================================================== what hangs from the edge of things: black, wet, and in no hurry. 256 wide, repeats
def goo(out):
    night(1.15, .9, 2.0, fill=1.5); R = random.Random(21); n = 15; D = [((i + .5 + R.uniform(-.30, .30)) * 256 / n - 128, (7, 21, 11, 36, 9, 15, 27, 6, 18, 42, 10, 24, 8, 31, 13)[i], R.uniform(3.0, 5.4)) for i in range(n)]; I = Iron(6.5)
    for q in (-1, 0, 1):
        for x, l, r_ in D: x += q * 256; I.worm([(x, 27, 5), (x + .4, 22, 6), (x, 20 - l * .45, 5.2), (x - .3, 20 - l * .86, 5.4), (x, 20 - l, 5.0)], [r_ * 1.9, r_ * 1.25, r_ * .60, r_ * .74, r_ * .60], n=30)
    def f(p):
        d = I(p); e = B.brick(p.to((0, 31, 3)), 420, 7.5 + 0, 6.5, 4.5); e = e if e is B.FAR else e + np.sin(p.x * F(2 * math.pi * 7 / 256) + 1) * F(1.1) + np.sin(p.x * F(2 * math.pi * 11 / 256)) * F(.8); return e if d is B.FAR else (d if e is B.FAR else B.smin(d, e, 6.5))
    carved('goo', f, (-150, -34, -3), (150, 30, 17), chrome('g', v=.17, rough=.045, dirt=.12, rust=0, pits=0, beaten=.05), .42, least=30); shot(out, 'goo', 280, 64, 3)


# ================================================================== the key of a recipe: a slab of red glass held down by claws. Its middle is stretched to any size
def rkey(out):
    for name in ('rkey', 'rkey_on'):
        night(1.0, .22, 1.5); on_ = name == 'rkey_on'; W2, H2 = 140, 76; ir = iron('w', paint=(.034, .036, .037), bare=(.50, .51, .51), wear=1.1, rust=.36, reach=1.5); slab('frame', cutr(W2, H2, 9), [(0, 0), (0, 5.4), (.9, 6.8), (2.0, 7.2), (6.4, 7.2), (7.4, 6.4), (8.0, 2.0)], ir, cap=False, smooth=False); w, h = W2 - 17, H2 - 17
        if on_: m = bpy.data.materials.new('lens'); T = Tree(m); dx, dy = (T.x.abs() - w / 2 + 12).hi(0), (T.y.abs() - h / 2 + 12).hi(0); c = ((dx * dx + dy * dy) ** .5 / 12).sat(); g = 1 - c * .74; T.into(Base_Color=(.10, .003, .001), Roughness=.22, Emission_Color=T.mix(g, (1, .003, .001), (1, .034, .011)), Emission_Strength=g ** 1.4 * .80 + .05, Coat_Weight=.6, Coat_Roughness=.05)
        else: m = bpy.data.materials.new('lens'); T = Tree(m); v = (1 - ((T.y + h * .62) / (h * 1.05)) ** 2).sat(); T.into(Base_Color=(.030, .0014, .0011), Roughness=.17, Emission_Color=(1, .010, .004), Emission_Strength=v ** 2 * .030 + .006, Coat_Weight=1.0, Coat_Roughness=.05)
        slab('lens', outline(w, h, 6), [(0, 0), (0, 4.6), (.5, 6.4), (1.8, 8.0), (4.0, 9.0), (7.0, 9.4), (8.0, 9.4)], m, cap=False); slab('flat', outline(w - 15.8, h - 15.8, .2), [(0, 9.2), (0, 9.4)], m, smooth=False); ch = chrome('c', v=.60, rough=.12, dirt=.7, rust=.08, beaten=.3); I = Iron(1.4)
        for sx in (-1, 1):
            for sy in (-1, 1): x, y = sx * (W2 / 2 - 6), sy * (H2 / 2 - 6); I.worm([(x + sx * 6, y + sy * 6, 5), (x, y, 10.5), (x - sx * 7, y - sy * 6, 13.5), (x - sx * 15, y - sy * 9, 11.4)], [4.6, 5.0, 3.2, .3], n=26); I.thorn((x + sx * 1, y, 8), (sx * .25, sy), 11, 3.6, -sx * sy * .6, .1); I.thorn((x, y + sy * 1, 8), (sx, sy * .25), 11, 3.6, sx * sy * .6, .1)
        carved('claws', I, (-86, -54, -2), (86, 54, 20), ch, .30, least=20)
        for sx in (-1, 1):
            for sy in (-1, 1): screw_(sx * (W2 / 2 - 6), sy * (H2 / 2 - 6), 13.6, 2.0, ch, sx * 33 + sy * 20)
        shot(out, name, 172, 108, 3, normals=not on_)


# ================================================================== the fader between the song and our band: what you take hold of, a thing with wings
def xcap(out):
    night(1.05, .5, 1.2, fill=1.3); ch = chrome('c', v=.64, rough=.085, dirt=.45, rust=.03, beaten=.22); l = lit('lit', RED, 0); I = Iron(4.0)
    for sx in (-1, 1):
        for sy in (-1, 1): I.worm([(sx * 6, sy * 8, 9), (sx * 15, sy * 17, 10), (sx * 20, sy * 27, 9), (sx * 14, sy * 36, 8)], [6.6, 5.6, 3.6, .3], n=30); I.worm([(sx * 10, sy * 4, 8), (sx * 22, sy * 9, 8), (sx * 33, sy * 8, 6.5), (sx * 41, sy * 1.5, 5)], [5.6, 4.6, 2.9, .3], n=30); I.thorn((sx * 15, sy * 13, 9), (sx, sy * .7), 14, 3.4, sx * sy * -.5, .05)
    def f(p):
        d = I(p); e = B.egg(p.to((0, 0, 6)), 17, 24, 11.5); d = e if d is B.FAR else (d if e is B.FAR else B.smin(d, e, 5)); s_ = B.brick(p.to((0, 0, 17)), 2.1, 17, 5.5, 1.4); return d if s_ is B.FAR or d is B.FAR else B.smax(d, -s_, 1.6)
    carved('cap', f, (-46, -42, -2), (46, 42, 22), ch, .26); slab('slit', outline(3.4, 33, 1.6), [(0, 8), (0, 12.6), (.5, 13.2)], l); shot(out, 'xcap', 112, 100, 4, normals=False); plain(); only((l, 1.5)); shot(out, 'xcap_lit', 112, 100, 4, normals=False, shade=False)


# ================================================================== a tube's bezel, for any size: cast iron with its corners cut, a chrome lip round the glass
def crt(out):
    night(1.0, .26, 2.0); W2, H2, b, r_ = 260, 200, 25, 24; ir = iron('i', paint=(.036, .038, .039), bare=(.50, .52, .52), wear=1.05, rust=.48, reach=2.2); ch = chrome('c', v=.52, rough=.14, dirt=.8, rust=.12, beaten=.25); w, h = W2 - 2 * b, H2 - 2 * b
    o = closed(slab('body', cutr(W2, H2, 17), [(0, 0), (0, 9.0), (1.2, 11.4), (3.0, 12.4), (9.0, 12.8)], ir, smooth=False)); t = closed(slab('hole', outline(w + 9, h + 9, r_ + 4.5, 14), [(0, -4), (0, 30)], ir, smooth=False)); carve(o, [t])
    slab('slope', outline(w + 9.6, h + 9.6, r_ + 4.8, 18), [(0, 0), (0, 12.4), (.8, 13.2), (1.8, 13.0), (3.0, 10.2), (4.0, 7.4), (4.8, 6.6)], iron('d', paint=(.012, .0125, .013), bare=(.42, .43, .44), wear=.8, rust=.22, reach=1.6), cap=False); slab('lip', outline(w + 1.0, h + 1.0, r_ + .5, 18), [(0, 5.6), (0, 7.6), (.9, 8.7), (2.0, 8.6), (2.9, 7.2), (3.2, 4.0)], ch, cap=False)
    for sx in (-1, 1):
        for sy in (-1, 1): screw_(sx * (W2 / 2 - 15), sy * (H2 / 2 - 15), 12.4, 4.6, ch, sx * 40 + sy * 15, 1); I = Iron(1.6); c = (sx * (W2 / 2 - 2), sy * (H2 / 2 - 2), 8); I.thorn(c, (sx, sy), 17, 5.2, 0, .1); I.thorn(c, (sx * .3, sy), 13, 4.0, -.6 * sx * sy, .1); I.thorn(c, (sx, sy * .3), 13, 4.0, .6 * sx * sy, .1); carved('th', I, (min(c[0] - 16, c[0] + 26), min(c[1] - 16, c[1] + 26), -2) if 0 else (c[0] - 26, c[1] - 26, -2), (c[0] + 26, c[1] + 26, 20), ch, .34, least=20)
    shot(out, 'crt', W2 + 44, H2 + 44, 3)


if __name__ == '__main__':
    import time
    a = sys.argv[sys.argv.index('--') + 1:]; out = a[0].rstrip('/') + '/'; os.makedirs(out, exist_ok=True)
    for n in a[1:]: t = time.time(); globals()[n](out); print('made', n, round(time.time() - t, 1), flush=True)
