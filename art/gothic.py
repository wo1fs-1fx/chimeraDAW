# The ironwork of the interface: thorned vines, frames grown round the displays, spiked rings, horns and skulls. Carved as distance fields with the tools
# of beasts.py, but finely, because these are photographed here and not drawn live. One unit is one point on the screen, seen from straight above.
import os, sys, random
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from rust import *
import numpy as np
import beasts as B
V3 = lambda *v: np.array(v, float)


def carved(name, f, lo, hi, m, vox=.4, loc=(0, 0, 0), least=80, mirror=False):              # a field as a fine mesh, polished onto the true surface
    V, F = B.skin(f, lo, hi, vox); V = B.settle(f, V, 2); n = B.islands(F, len(V)); c = np.bincount(n[F[:, 0]], minlength=len(V)); F = F[c[n[F[:, 0]]] >= least]; V, F = B.tidy(V, F); me = bpy.data.meshes.new(name); me.from_pydata(V.tolist(), [], F.tolist()); return put(me, name, m, True, loc)


class Iron:                                                     # many pieces that melt into each other where they touch: only the ones near a place are asked about it
    def __init__(s, k=2.2): s.w, s.k = [], k
    def worm(s, pts, rad, sec=None, n=26, up=(0, 0, 1)): s.w.append((B.Worm(pts, rad, up=up, n=n), sec)); return s
    def thorn(s, at, way, long, r, bend=0.0, z=0.0, flat=None):     # grows out of `at` towards `way`, curving to its left by `bend`
        a = V3(*at); d = V3(way[0], way[1], z); d /= np.linalg.norm(d); side = np.cross((0, 0, 1), d); P = [a - d * r * .8, a + d * long * .34 + side * bend * long * .10, a + d * long * .70 + side * bend * long * .34, a + d * long + side * bend * long * .72]
        return s.worm(P, [r * 1.25, r * .78, r * .36, .06], None if flat is None else (lambda u, v, t, q: B.lens(u, v, q * 1.5, q * flat, .12)))
    def __call__(s, p):
        d = B.FAR
        for w, sec in s.w: e = w(p, sec); d = e if d is B.FAR else (d if e is B.FAR else B.smin(d, e, s.k))
        return d


def vine(I, line, r, seed, gap=15.0, big=13.0, sides=(1, -1), twist=2, small=1.0, lean=None):              # a stem along line(t) -> (x, y), t from 0 to 1, with a thinner one wound round it, and thorns. twist: how many turns the thin one makes
    R = random.Random(seed); N = 60; C = np.array([line(i / N) for i in range(N + 1)], float); T = np.gradient(C, axis=0); T /= np.linalg.norm(T, axis=1, keepdims=True); S = np.stack([-T[:, 1], T[:, 0]], 1); ln = float(np.linalg.norm(np.diff(C, axis=0), axis=1).sum()); wob = [1 + .16 * math.sin(2 * math.pi * (i / N) * 3 + seed) for i in range(N + 1)]
    z0 = r * .9; a = [(*(C[i]), z0) for i in range(N + 1)]; I.worm(a, [r * w for w in wob], n=max(40, int(ln / 2.2))); ph = lambda t: 2 * math.pi * twist * t + seed
    b = [(*(C[i] + S[i] * math.sin(ph(i / N)) * r * 1.15), z0 + math.cos(ph(i / N)) * r * .95) for i in range(N + 1)]; I.worm(b, [r * .50 * (1 + .2 * math.sin(7 * i / N * math.pi)) for i in range(N + 1)], n=max(60, int(ln / 1.6)))
    n = max(2, round(ln / gap))
    for i in range(n):
        t = (i + .5 + R.uniform(-.22, .22)) / n; j = min(N, round(t * N)); sd = sides[i % len(sides)]; L = big * R.uniform(.55, 1.12); lz = R.choice((-1, 1)) if lean is None else lean; d = S[j] * sd + T[j] * lz * R.uniform(.25, .85); I.thorn((*(C[j] + S[j] * sd * r * .5), z0 + R.uniform(-.1, .5) * r), d, L, r * R.uniform(.62, .86), -sd * lz * R.uniform(.4, 1.1), R.uniform(-.1, .35))
        if R.random() < .75 * small: k = min(N, max(0, j + R.choice((-2, 2)))); q = S[k] * -sd + T[k] * R.uniform(-.8, .8); I.thorn((*(C[k] - S[k] * sd * r * .4), z0 + r * .4), q, big * R.uniform(.22, .42), r * .5, R.uniform(-1, 1), R.uniform(0, .5))
    return I


def ring(name, r0, r1, m, spikes=8, long=20.0, wide=.30, high=9.0, turn=0.0, seg=1440, low=0.0, sharp=1.9, loc=(0, 0, 0)):     # a ring of polished metal drawn out into spikes, hollow between them like something stretched
    prof = 26; v, f = [], []
    for i in range(seg):
        a = 2 * math.pi * i / seg; q = ((a - turn) * spikes / (2 * math.pi)) % 1; q = min(q, 1 - q) * 2; s = max(0.0, 1 - q / (wide * 2)) ** sharp; sag = .10 * (r1 - r0) * math.cos(math.pi * min(1, q)) ; ro = r1 - sag * (1 - s) + long * s
        for j in range(prof):
            u = j / (prof - 1); w = u ** (1 + .5 * s); r = r0 + (ro - r0) * w; z = low + high * (1 - .35 * s) * (max(0.0, 1 - (2 * min(1, w * (1 + .25 * s)) - 1) ** 2) ** .62) * (1 - s * max(0, w - .35) / .65) ** .8; v.append((r * math.cos(a), r * math.sin(a), z))
    for i in range(seg):
        for j in range(prof - 1): f.append((i * prof + j, i * prof + j + 1, ((i + 1) % seg) * prof + j + 1, ((i + 1) % seg) * prof + j))
    me = bpy.data.meshes.new(name); me.from_pydata(v, [], f); return put(me, name, m, True, loc)


def part(p, name, m, crease=40):                                # something built directly by beasts.py, as an object here
    me = bpy.data.meshes.new(name); me.from_pydata(np.asarray(p.V, float).tolist(), [], np.asarray(p.F).tolist()); o = put(me, name, m, True); bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-4); bm.to_mesh(me); bm.free(); me.set_sharp_from_angle(angle=math.radians(crease)); return o


# ------------------------------------------------------------------ the skull: what holds the big gauge. Its jaw is a piece of its own, because it opens with the bass
def tooth(w, h, d, e=1.0): return lambda p: B.smax(B.egg(p, w, h * 1.25, d), B.brick(p, w, h, d, e), 1.2)


def skull_top():
    eye = V3(18.6, -1.5, 49); look = B.rot((0, 0, 1), 17) @ B.rot((1, 0, 0), 8)
    brow = B.Worm([(2.5, -4, 57), (8, 2, 59), (18, 10.5, 56.5), (31, 14.5, 46), (43, 15, 32), (53, 21, 24)], [3.4, 6.4, 7.8, 7.4, 5.0, .3], up=(.2, .3, .9)); vein = B.Worm([(15, 14, 53), (21, 27, 47), (19, 41, 39), (27, 52, 27)], [3.2, 2.5, 2.2, 1.2], up=(.3, .3, .9)); vein2 = B.Worm([(34, 16, 43), (40, 27, 33), (36, 40, 27)], [3.0, 2.2, 1.0], up=(.6, .3, .7)); cracks = [B.Worm([(7, 62, 33), (9.5, 52, 42), (6.5, 45, 47), (10, 37, 49.5), (8, 31, 51.5)], [1.1, 1.0, .9, .7, .2]), B.Worm([(9.5, 52, 42), (16, 47, 42), (18, 40, 43)], [.8, .7, .2]), B.Worm([(30, 30, 41), (27, 22, 47), (30, 18, 47)], [.8, .8, .2])]; cheek = B.Worm([(42.5, 0, 20), (40.5, -13, 33), (30, -22.5, 44), (17, -25, 49.5), (9, -31, 51)], [3.4, 5.4, 6.6, 5.4, 3.0], up=(.4, .2, .9)); nose = B.Worm([(0, 6, 54.5), (0, -3, 58.5), (0, -8.5, 61)], [5.2, 4.0, 1.7], up=(0, .3, 1)); ridge_ = B.Worm([(0, 12, 55), (0, 34, 50), (0, 56, 36), (0, 66, 16)], [4.4, 3.4, 3.0, 2.0], up=(0, .3, 1)); temple = B.Worm([(31, 17, 46), (39, 30, 36), (36, 46, 24)], [2.2, 2.4, 1.4], up=(.6, .3, .7))
    T = []
    for i, (an, w, h, y) in enumerate(((7.2, 3.35, 8.4, -50.5), (21.5, 3.1, 8.0, -50.2), (37, 3.0, 10.8, -51.8), (53, 3.1, 7.2, -48.6), (69, 3.1, 6.2, -46.8), (84, 3.0, 5.4, -45.4))):
        a = math.radians(an); T.append((V3(21.5 * math.sin(a), y, 23 + 31 * math.cos(a)), B.rot((0, 1, 0), an * .86), tooth(w, h, 2.9 if i != 2 else 3.4), i))
    fangs = [B.Worm([(13.1, -47, 48.5), (13.5, -56, 50), (12.9, -67, 49.4)], [3.4, 2.7, .25]), B.Worm([(18.6, -45, 41.5), (19.6, -51, 42.5), (19.4, -58.5, 42)], [2.6, 1.9, .25])]
    def f(p):
        q = p.both(.6); d = B.egg(q.to((0, 30, 12)), 45.5, 39.5, 43); d = B.smin(d, B.egg(q.to((0, 10, 22)), 38, 30, 31), 12); d = B.cut(d, B.egg(q.to((55, 14, 30)), 16, 34, 26), 9); d = B.smin(d, B.egg(q.to((0, -27, 30)), 22.5, 19, 22), 8); d = B.smin(d, cheek(q, lambda u, v, t, r: B.oval(u, v, r, r * .9)), 5); d = B.smin(d, nose(q), 3.5); d = B.smin(d, ridge_(q, lambda u, v, t, r: B.ridge(u, v, r * 1.5, r * .8)), 5)
        d = B.cut(d, B.egg(q.to((31, -36, 40)), 11, 13, 20), 7); d = B.cut(d, B.egg(q.to(eye, look), 12.6, 9.9, 17), 3.0); d = B.smin(d, vein(q), 4.0); d = B.smin(d, vein2(q), 3.5); d = B.smin(d, brow(q, lambda u, v, t, r: B.oval(u, v, r, r * .86)), 4.2); d = B.cut(d, B.hoop(q.to((0, 34, 55.5), B.rot((1, 0, 0), -8)), 12.2, 1.5, 2.6), 1.4); d = B.smin(d, temple(q), 3.5); d = B.cut(d, B.egg(q.to((4.4, -17.5, 58), B.rot((0, 0, 1), 13)), 4.3, 8.8, 15), 1.6)
        for k in range(3): d = B.cut(d, B.rod(q, (9.5 + k * 6.4, -33, 60 - k * 5.4), (8.8 + k * 6.2, -42, 58 - k * 5.2), 1.0), 2.4)          # furrows over the teeth
        for w in cracks: d = B.cut(d, w(q), .9)
        for at, R, t, i in T: d = B.smin(d, t(q.to(at, R)), .9 if i != 2 else 1.1)
        for w in fangs: d = B.smin(d, w(q), 1.0)
        return B.smax(d, -(p.z + 2), .5)
    return f


def skull_jaw():
    bone = B.Worm([(35, -12, 12), (36.5, -30, 14), (33.5, -50, 20), (22, -67, 34), (8, -75, 42), (0, -76, 43)], [2.6, 4.0, 6.0, 8.0, 8.4, 8.2], up=(0, .45, .9)); T = []
    for i, (an, w, h) in enumerate(((6.4, 2.8, 6.4), (19.5, 2.8, 6.6), (33, 2.8, 8.6), (48, 2.9, 6.2), (63, 3.0, 5.6), (79, 3.0, 5.0))): a = math.radians(an); T.append((V3(20 * math.sin(a), -65 + i * .9, 18.5 + 29 * math.cos(a)), B.rot((0, 1, 0), an * .86), tooth(w, h, 2.7), i))
    fang = B.Worm([(11.2, -66, 43.5), (11.6, -58, 46), (11.0, -49.5, 46.2)], [3.1, 2.3, .2]); spike = [B.Worm([(x, y, z), (x * 1.06, y - l * .5, z + 3.5), (x * 1.04, y - l, z + 5)], [r, r * .62, .1]) for x, y, z, l, r in ((0, -80, 43, 13, 4.2), (10, -78, 41, 10.5, 3.4), (20, -71.5, 35, 9, 3.0), (29, -62, 27, 8, 2.8))]
    def f(p):
        q = p.both(.6); d = bone(q, lambda u, v, t, r: B.oval(u, v, r, r * .92)); d = B.smin(d, B.egg(q.to((0, -74, 40)), 13.5, 8.2, 9.5), 5); d = B.smin(d, B.egg(q.to((0, -68, 33)), 25, 11.5, 18), 6); d = B.cut(d, B.egg(q.to((24, -58, 44)), 7, 9, 10), 4)
        for at, R, t, i in T: d = B.smin(d, t(q.to(at, R)), .9)
        for w in (fang, *spike): d = B.smin(d, w(q), 1.6)
        return B.smax(d, -(p.z + 2), .5)
    return f


def horns(m, pts=((26, 43, 20), (46, 44, 22), (74, 33, 26), (100, 38, 28), (113, 66, 24), (108, 100, 16)), rad=(15.5, 15, 13, 10, 6, .4), rings=17, deep=.20):
    h = B.horn([tuple(p) for p in pts], list(rad), rings=rings, deep=deep, k=40, tip=10, bright=2.0, up=[(0, .5, .9)] * len(pts)); return part(B.twin(h), 'horns', m, 60)
