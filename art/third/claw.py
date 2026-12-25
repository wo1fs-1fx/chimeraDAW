# CLAW, the griffin: he lies on the gold in the far north, and the one-eyed Arimaspians come to steal it from him. What is left of him here was kept in a treasury: an eagle's skull, his feathers of steel, and one foot in a mount of chrome, as churches kept a griffin's claw.
# He is the only one who looks to the right, at the devices behind him in the rack. The foot is raised and open. Every note strikes with the next of its four claws, and the beak opens with how loud it is.
import beasts, beasts3
from beasts3 import *

FIT, SHIFT = .93, A(4.5, 4.5, 0)                                  # drawn a little larger than its room, and brought to its middle at the end
EYE, LOOK = A(-5, 61, 21), rot((0, 0, 1), -3) @ rot((0, 1, 0), 78)          # where his eye is, and how the skull is turned: carved with the beak along Z, he looks to the right and a little out of the picture
PALM, FOOT = A(1, -54, 31), A(-39, -106, 15)                      # where the toes meet, and where the leg stands in its mount


# ================================================================== the skull. x: sideways, y: up, z: forward, the middle of the eye at 0
def track(x, y, C):                                              # how far from a line of straight pieces, in the plane
    C = np.asarray(C, float); best = np.full(x.shape, 1e9, F4)
    for a, b in zip(C, C[1:]): d = (b - a).astype(F4); u, v = x - F4(a[0]), y - F4(a[1]); t = np.clip((u * d[0] + v * d[1]) / F4((d * d).sum()), 0, 1); best = np.minimum(best, np.sqrt((u - t * d[0]) ** 2 + (v - t * d[1]) ** 2))
    return best
def wedge(p, corners, deep, r=.8):                               # a hole with three or more sides, seen from the side: corners (forward, up), anticlockwise as you look at it with the beak to the left
    C = np.asarray(corners, float); d = np.abs(p.x) - F4(deep)
    for a, b in zip(C, np.roll(C, -1, 0)): e = unit(b - a); n = A(e[1], -e[0]); d = smax(d, (p.z - F4(a[0])) * F4(n[0]) + (p.y - F4(a[1])) * F4(n[1]), r)
    return d
UPS = (0, .75, .66)
BEAK = Worm([(0, 5, 8), (0, 3.5, 28), (0, -1, 44), (0, -11, 56), (0, -26, 63), (0, -42, 66), (0, -58, 65)], [17, 18.5, 17, 12.5, 7.8, 4.4, .4], up=UPS, n=60)
JAW = Worm([(16.5, -25, -42), (16.5, -25, -30), (15.4, -24.5, -8), (12.8, -22.5, 14), (8, -23, 34), (2.6, -26, 47), (0, -29, 54)], [2.0, 5.4, 6.4, 6.2, 5.0, 3.6, .5], up=(0, 1, 0), n=60)
CRACKS = [([(-34, 31), (-31, 23), (-36, 17), (-30, 11), (-33, 4)], 1.1), ([(-31, 23), (-23, 20), (-19, 23)], .8), ([(-36, 17), (-45, 14), (-50, 17)], .8), ([(47, 20), (45, 13), (49, 7), (46, 1), (50, -5)], .8)]
SEAMS = [[(30, 24), (28, 20), (31, 17), (28, 13), (31.5, 9), (29, 5), (32, 1), (29.5, -4), (32, -9)], [(-22, 27), (-25, 24), (-22, 21)]]


AWAY = 80.0                                                      # nothing is carved below the plate, so both are carved that far in front of it
def bill(u, v, t, r): w = r * F4(.72) * (1 - F4(.20) * np.clip(-v / r, 0, 1)); d = oval(u, np.maximum(v, 0), w, r); d = smax(d, np.abs(u) * F4(.62) + v * F4(.785) - r * F4(.79), 1.0); return smax(d, -(v + r * F4(.84)), .5)
def skull():
    roof = Worm([(0, 9, -50), (0, 13, -24), (0, 12.5, 2), (0, 9, 20), (0, 5, 34)], [15, 14, 13.4, 13.6, 13], up=(0, 1, 0)); rim = Worm([(15, -9, 17), (15.2, 2, 20), (16, 13, 15.5), (17.5, 20, 2), (19, 17, -13), (19.4, 6, -18.5), (19, -6, -15)], [1.6, 2.4, 2.6, 2.8, 3.0, 3.0, 1.0], up=(1, 0, .1)); brow = Worm([(11.5, 9.5, 28), (17, 15.5, 16), (21, 21.5, 0), (21.5, 25.5, -17), (18, 27.5, -33)], [1.2, 4.6, 6.2, 5.0, .8], up=(-.42, .9, 0))
    bar = Worm([(12, -11.5, 29), (15.4, -14, 13), (17.8, -16.5, -8), (18.5, -19, -28), (16.6, -21.5, -39)], [3.2, 2.5, 2.3, 3.2, 4.6], up=(1, 0, 0)); post = Worm([(19.6, 11, -20), (20.6, 1, -19.5), (19.6, -9.5, -13.5)], [4.4, 3.2, .4], up=(1, 0, 0)); nape = Worm([(1, 29, -55), (12, 26, -58), (20.5, 14, -60), (21.5, 0, -58), (17, -13, -51)], [3.2, 3.4, 3.6, 3.4, 1.4], up=(0, 0, -1)); temple = Worm([(19.5, 25, -26), (24, 16, -35), (24.4, 5, -44), (20, -6, -48)], [1.0, 2.6, 2.6, .8], up=(1, 0, 0))
    def f(p):
        q = p.both(.3); d = egg(q.to((0, 4, -40)), 23.5, 25, 27); d = smin(d, roof(q, lambda u, v, t, r: oval(u, v, r * F4(1.25), r)), 9); d = smin(d, BEAK(q, bill), 6)
        d = cut(d, egg(q.to((25, 4, 0)), 21.5, 15.5, 17), 1.0); d = smin(d, rim(q, OVAL(.8)), 1.8); d = cut(d, egg(q.to((25, 5, -34)), 9.5, 9, 8), 1.6); d = smin(d, temple(q, RIDGE(.8)), 1.6); d = smin(d, post(q, RIDGE(.8)), 1.4); d = smin(d, bar(q, OVAL(.8)), 1.2); d = smin(d, rod(q, (15, -4, -36), (16.6, -21, -38), 5.4, 4.6), 2.5); d = smin(d, brow(q, lambda u, v, t, r: ridge(u, v, r, r * F4(.46))), 1.6)
        d = cut(d, wedge(q, [(20.5, 10.5), (31, 5.5), (22.5, -7.5)][::-1], 60), .7); n = q.to((12, 9.5, 43), rot((1, 0, 0), 27)); d = smin(d, egg(n, 5, 4.6, 8.6), 2.4); d = cut(d, egg(n, 14, 2.5, 6.0), .7); d = smin(d, nape(q, RIDGE(.7)), 3)
        e = F4(0)
        for C, w in CRACKS: e = e + F4(1.5) * np.maximum(0, 1 - track(p.z, p.y, C) / F4(w))
        for C in SEAMS: e = e + F4(.8) * np.maximum(0, 1 - track(p.z, p.y, C) / F4(.7))
        e = e + F4(.9) * np.maximum(0, 1 - track(p.z, p.y, [(24, -8.5), (38, -10), (50, -14.5), (57, -23)]) / F4(1.1))
        return d + e
    return cast(lambda p: f(p.to((0, 0, AWAY))), (-30, -62, AWAY - 72), (30, 36, AWAY + 74), 7600, mat=BONE, both=True, bevel=.35).move((0, 0, -AWAY))


def jaw():
    def f(p):
        q = p.both(.4); d = JAW(q, lambda u, v, t, r: oval(u, v, r * F4(.52), r)); d = smin(d, egg(q.to((16.5, -20.5, -26)), 2.6, 5, 6), 2); d = cut(d, egg(q.to((15.4, -24, -6), rot((0, 1, 0), -7)), 14, 2.4, 7.5), .6); return smin(d, rod(q, (16.5, -26, -40), (14, -30, -50), 2.6, .6), 2)
    return cast(lambda p: f(p.to((0, 0, AWAY))), (-24, -38, AWAY - 54), (24, -10, AWAY + 58), 2200, mat=BONE, both=True, bevel=.3).move((0, 0, -AWAY))


def biter(way, tall, teeth, first, last, up, n=5, thick=1.0, sink=2.6):          # the edge of a beak, of steel: a strip let into the bone, and teeth on it that lean back
    a = np.linspace(first, last, teeth + 1); t = [0.0, first * .5]; h = [.4, .8]
    for x, y in zip(a, a[1:]): t += [x, x + (y - x) * .62, x + (y - x) * .80]; h += [1.0, 2.1, 1.15]
    s = np.linspace(last, 1, n); t += list(s); h += list(np.linspace(1.0, .12, n)); t, h = np.array(t), np.array(h)
    def sec(q, r): k = float(np.interp(q, t, h)) * r; e = thick * min(1, r); return np.array([(-e, sink), (-e, -.3 * r), (-.12, -k), (.12, -k), (e, -.3 * r), (e, sink)])
    return sweep(way, tall, sec, len(t), up, CHROME, ends=(True, True), at=t)


def eye():                                                       # hawks have a ring of little bones in the eye. Behind it something burns
    R = facing((1, .02, .16)); o = A(12.2, 4.6, 0); n = 13; out = []
    for i in range(n):
        a = np.radians([i * 360 / n - 2.5, (i + 1) * 360 / n + 3.5]); c = lambda r, k=0: [(r * math.cos(x), r * math.sin(x)) for x in (a[0] + k / r, a[1] - k / r)]; (p0, p1), (q0, q1) = c(7.4), c(13.4); (P0, P1), (Q0, Q1) = c(7.9, .45), c(12.9, .45); lay = lambda pts, z: np.array([(x, y, w + dz) for (x, y), w, dz in zip(pts, (.0, .9, .9, .0), z)])          # each lies on the next one's edge
        out.append(loft(np.array([lay([p0, p1, q1, q0], (.6, .6, -2.4, -2.4)), lay([p0, p1, q1, q0], (2.4, 2.4, -.6, -.6)), lay([P0, P1, Q1, Q0], (3.0, 3.0, 0, 0)), lay([((x + y) / 2, (u + v) / 2) for (x, u), (y, v) in ((P0, P1), (P0, P1), (Q0, Q1), (Q0, Q1))], (3.3, 3.3, .3, .3))])[:, ::-1], BONE))
    cup = turned([(17.5, -7.5), (15.2, -3.4), (12.4, -2.0), (6.4, -1.6)], 22, GLASS, ease=0); ball_ = gem((7.6, 7.6, 4.4), (0, 0, -1.2), glow=0, seg=18); pupil = gem((2.5, 2.5, 1.0), (0, 0, 2.5), mat=GLOSS, seg=10); return join(*out, cup, ball_, pupil).move(o, R)


# ================================================================== iron, steel and feathers
def wear(p, k, by, along=None): n = len(p.V) // k; w = np.r_[(np.tile(np.asarray(by, float), n) + np.repeat(np.zeros(n) if along is None else np.asarray(along, float), k)), np.full(len(p.V) - n * k, .5)]; p.UV = np.zeros((len(p.F), 3, 2)); p.UV[:, :, 0] = 128 + 127 * np.clip(w[p.F], -1, 1); return p
def scutes(way, wide, n, up=(0, 0, 1), k=12, keel=.12, ends=(False, False), seed=0):          # plate over plate, as a bird has them on its leg: each flares to a lip, and the next one comes out from under it
    g = np.random.default_rng(seed); at, f, w = [], [], []
    for i in range(n): j = g.uniform(-.03, .03); at += [(i + q) / n for q in (0, .55, .88, .97)]; f += [.93, 1.04 + j, 1.13 + j, 1.02 + j]; w += [-.7, -.05 + g.uniform(-.2, .2), .75, .2]
    at += [1.0]; f += [.93]; w += [-.7]; at, f = np.array(at), np.array(f); a = np.arange(k) * 2 * math.pi / k; h = 1 + keel * np.exp(-(((a - math.pi / 2 + math.pi) % (2 * math.pi) - math.pi) / .42) ** 2)
    return wear(sweep(way, wide, lambda t, r: np.stack([np.cos(a), np.sin(a)], 1) * (r * h * f[int(np.argmin(np.abs(at - t)))])[:, None], len(at), up, IRON, ends=ends, at=at), k, .35 * np.exp(-((a - math.pi / 2) / .5) ** 2), w)
def thorn(at_, way, long, r=2.6, bow=.22, along=None, mat=CHROME):
    a, w = A(*at_), unit(way); side = unit(np.cross(w, (0, 0, 1))) if along is None else unit(along); P = [a - w * 1.5, a + w * long * .35 + side * long * bow * .1, a + w * long * .72 + side * long * bow * .45, a + w * long + side * long * bow]; return sweep(P, [r, r * .62, r * .32, .1], lambda t, q: np.array([(q * 1.0, 0), (q * .5, q * .8), (-q * .5, q * .8), (-q, 0), (-q * .5, -q * .8), (q * .5, -q * .8)]), 6, side, mat, ends=(False, True))
def rivet(o, way, r=1.5, mat=CHROME): return turned([(r * 1.1, -.4), (r, .3), (r * .62, .9), (.01, 1.15)], 8, mat).move(o, facing(way, (.3, 1, .2)))


def talon(o, way, hook, long, r, glow, z=0.0):                   # a claw: round on its back, sharp on its inside, and a groove along its flank that burns when it strikes. way: where it sets out; hook: to which side it bends
    d = A(math.cos(rad(way)), math.sin(rad(way)), 0); n = A(d[1], -d[0], 0) * hook; L = long; P = [o + d * 2, o + d * L * .36 + n * L * .005 + (0, 0, z * .5), o + d * L * .68 + n * L * .16 + (0, 0, z), o + d * L * .86 + n * L * .42 + (0, 0, z * .6), o + d * L * .86 + n * L * .70 + (0, 0, z * .2)]
    t = np.array([0, .07, .16, .28, .40, .52, .62, .70, .78, .86, .93, 1.0]); g = np.interp(t, [0, .05, .12, .5, .66, .74, 1], [0, 0, 1, 1, .35, 0, 0]); s = -hook          # the sweep's side points to the left of the way
    def sec(q, w):
        k = float(np.interp(q, t, g)); S = np.array([(-1.06, .02), (-.62, .52), (-.12 - .05 * k, .80 - .02 * k), (-.08 - .04 * k, .80 - .34 * k), (.17 + .04 * k, .84 - .34 * k), (.22 + .05 * k, .86 - .02 * k), (.66, .66), (1.0, .08), (.62, -.62), (-.45, -.55)]) * w; S[:, 0] *= s; return S if s < 0 else S[::-1]
    p = sweep(P, [r, r * 1.02, r * .84, r * .50, .12], sec, len(t), (0, 0, 1), CHROME, at=t, ends=(False, True)); k = 10; ok = (p.F < len(t) * k).all(1); c, row = p.F % k, p.F // k; a, b = (3, 4) if s < 0 else (5, 6); m = ok & (c.min(1) == a) & (c.max(1) == b) & (row.min(1) >= 1) & (row.max(1) <= 7); p.mat[m] = LIGHT; p.glow[m] = glow; return p


def plume(way, wide, up, nicks=(), mat=BLACK, n=7, thick=.30):   # a feather of steel: a shaft down its middle, two vanes that fall away from it, and nicks where the vane has split
    t = [0, .16, .36, .56, .74, .88, 1.0]; F = [[1, 1] for _ in t]
    for q, side in nicks: i = int(np.searchsorted(t, q)); t[i:i] = [q, q + .03, q + .045]; F[i:i] = [[1.10 if s_ == side else 1 for s_ in (0, 1)], [.50 if s_ == side else 1 for s_ in (0, 1)], [1, 1]]
    t, F = np.array(t), np.array(F)
    def sec(q, w): l, r_ = F[int(np.argmin(np.abs(t - q)))]; w = max(w, .08); h = max(w * thick, .06); e = min(.35, w * .3); return np.array([(w * r_, -e), (w * r_, e * .3), (w * .55 * r_, h * .62), (.09 * w, h * .72), (0, h * 1.2), (-.09 * w, h * .72), (-w * .55 * l, h * .62), (-w * l, e * .3), (-w * l, -e), (0, -.2)])
    p = sweep(way, wide, sec, len(t), up, mat, ends=(False, False), at=t); c = p.F % 10; lo, hi = c.min(1), c.max(1); p.mat[((lo == 0) & (hi == 1)) | ((lo == 7) & (hi == 8)) | ((lo >= 3) & (hi <= 5))] = CHROME; return p


def ear():                                                       # one pointed ear, as a leaf beaten hollow: a bright rim, dark inside, and two veins
    C, w, t = [(-46, 82, 16), (-54, 94, 20), (-61, 107, 20), (-67, 120.5, 14)], [8.5, 11, 7.6, .25], np.array([0, .12, .28, .46, .64, .80, .92, 1.0])
    def sec(q, r): d = r * .62; return np.array([(r, .2), (r * .93, 1.1), (r * .80, .5), (r * .42, -d * .72), (r * .30, -d * .52), (r * .18, -d * .92), (-r * .10, -d), (-r * .22, -d * .62), (-r * .34, -d * .86), (-r * .80, .3), (-r * .93, 1.1), (-r, .2), (-r * .6, -d - 1.4), (r * .6, -d - 1.4)])
    p = sweep(C, w, sec, len(t), (.30, .16, .94), CHROME, ends=(False, True), at=t); c = p.F % 14; lo, hi = c.min(1), c.max(1); ok = (p.F < len(t) * 14).all(1); p.mat[ok & (lo >= 2) & (hi <= 9) & ~(((lo == 3) & (hi == 4)) | ((lo == 6) & (hi == 7)))] = RUBBER; return p


sky, rubbed = beasts.shadows, beasts3.worn
def worn(e, r, i, *a):                                           # a plate on his leg is round all over: what is bare of it, it says itself
    own = r['uv'][:, 0].copy(); rubbed(e, r, i, *a)
    if len(e['bones']) > 2 and e['bones'][2]['name'] == 'lower beak': m = (r['mat'] == IRON) & (own > 0); r['uv'][m, 0] = own[m]
beasts3.worn = worn


def seen(pc):                                                    # what lies under something else of the same bone, or behind it, and is not to be seen from any side the rack can be turned to, is left out
    views = [rot((1, 0, 0), p) @ rot((0, 1, 0), y) for y in (-26, -13, 0, 13, 26) for p in (-24, -8, 8, 24)]
    for b in list(pc.parts):
        S, who, n, st = [], [], 0, range(len(pc.parts[b]))
        for i in st:
            P = pc.parts[b][i].V[pc.parts[b][i].F]; L = np.maximum(np.linalg.norm(P - P[:, [1, 2, 0]], axis=2).max(1), .1); K = np.clip(np.ceil(L / .34), 1, 90).astype(int)
            for k in np.unique(K): t = np.nonzero(K == k)[0]; u, v = np.meshgrid(np.arange(k), np.arange(k), indexing='ij'); m = u + v < k; w = np.stack([u[m] + 1 / 3, v[m] + 1 / 3], 1) / k; w = np.c_[1 - w.sum(1), w]; S.append(np.einsum('sj,tjk->tsk', w, P[t]).reshape(-1, 3)); who.append(np.repeat(t + n, len(w)))
            n += len(P)
        if not n: continue
        S, who = np.concatenate(S), np.concatenate(who); ok = np.zeros(n, bool)
        for M in views: X = S @ M.T; q = np.floor((X[:, :2] + 170) / .36).astype(np.int64); q = q[:, 0] * 1000 + q[:, 1]; z = np.full(1000000, -1e9); np.maximum.at(z, q, X[:, 2]); ok[who[X[:, 2] > z[q] - 1.1]] = True
        n = 0
        for i in st:
            p = pc.parts[b][i]; P = p.V[p.F]; N = unit(np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0])); k = ok[n:n + len(P)]; n += len(P); q = p.normals()
            if b in (1, 2): w = np.unique(np.round(p.V, 3), axis=0, return_inverse=True)[1].reshape(-1)[p.F]; near = np.zeros(w.max() + 1, bool); near[w[k].ravel()] = True; k = k | near[w].any(1)          # and what touches it, so that no gap opens along the steel let into the bone
            pc.parts[b][i] = Part(p.V, p.F, p.mat, p.glow, q, p.UV).keep(k & (N[:, 2] > -.55))
    return pc


@piece
def claw():
    pc = Piece(202, 243, 90); at_ = lambda p: EYE + LOOK @ A(*p); joint = at_((-16.5, -24, -36)); down = (0, 0, -1)
    head = pc.bone('skull', 'turn', at_((0, -4, -58)), (0, 0, 1), -3, 3); lower = pc.bone('lower beak', 'turn', joint, down, 0, 16); pc.bones[lower]['parent'] = head; foot = pc.bone('foot', 'turn', FOOT, down, 0, 5)
    TOES = [(56, 26, 9, 1, 58, 7.6), (25, 28, 4, 1, 64, 7.8), (-6, 27, 10, 1, 60, 7.6), (-76, 24, 5, -1, 50, 7.4)]; K = [PALM + A(math.cos(rad(a)), math.sin(rad(a)), 0) * r + (0, 0, z) for a, r, z, *_ in TOES]; claws = [pc.bone(f'claw {i + 1}', 'turn', K[i], (0, 0, -TOES[i][3]), 0, 30) for i in range(4)]
    for c in claws: pc.bones[c]['parent'] = foot
    pc.bake = [(None, None)]
    place = lambda p: p.move(EYE, LOOK); far = lambda p: join(p, p.flip())
    # the skull, the edge of its beak, and the eye
    C, N, B, R = BEAK.C, BEAK.N, BEAK.B, BEAK.R; i = np.arange(9, 59, 7); way = C[i] - N[i] * R[i][:, None] * .82 + B[i] * R[i][:, None] * .60; tall = np.interp(i / 59, [0, .3, .6, .85, 1], [2.0, 2.6, 2.4, 1.6, .5]); steel = biter(way, tall, 6, .06, .56, N[i])
    pc.add(head, place(far(steel)), place(kept('skull', skull)), place(eye().flip()))
    C, N, B, R = JAW.C, JAW.N, JAW.B, JAW.R; i = np.array([24, 30, 36, 42, 48, 53, 58]); way = C[i] + N[i] * R[i][:, None] * .78 + B[i] * R[i][:, None] * .16; pc.add(lower, place(far(biter(way, np.interp(np.arange(7) / 6, [0, .4, .8, 1], [1.8, 2.3, 1.8, .5]), 5, .05, .8, -N[i], 3))), place(kept('jaw', jaw)))
    pc.add(head, ear())
    # the neck: rows of feathers, each over the next
    pc.add(0, *neck())
    # the foot
    leg = [tuple(FOOT + (-2, -3, 0)), tuple(FOOT + (12, 21, 7)), tuple(FOOT + (26, 40, 12)), tuple(PALM + (0, 0, 0))]; pc.add(foot, scutes(leg, [12.6, 11.0, 10.2, 11.4], 11, seed=3), thorn(FOOT + (6, 28, 12), (-1, .75, .1), 17, 3.6, .3, (0, 1, 0)), thorn(FOOT + (17, 45, 14), (-1, .8, .1), 11, 2.8, .3, (0, 1, 0)))
    for i, (a, r, z, s, long, w) in enumerate(TOES):
        d = A(math.cos(rad(a)), math.sin(rad(a)), 0); o = K[i]; pc.add(foot, scutes([PALM + d * 2 + (0, 0, z * .5), PALM + d * r * .6 + (0, 0, z + 2), o - d * 3], [8.4, 9.4, 8.8], 3, k=11, seed=10 + i), turned([(8.0, -4.5), (10.2, -3.8), (10.9, -2.4), (10.5, -.6), (10.9, .8), (10.1, 1.9), (8.4, 2.2)], 20, CHROME, ease=1).move(o, facing(d, (0, 0, 1))), turned([(8.4, 1.6), (9.7, 2.2), (9.9, 3.5), (8.6, 4.4)], 20, LIGHT, glow=1 + i).move(o, facing(d, (0, 0, 1))), thorn(o - d * 1.5 + A(d[1], -d[0], 0) * -s * 9.5, d * .45 + A(d[1], -d[0], 0) * -s, 9, 2.4, .3, d))
        pc.add(claws[i], turned([(.01, -8.4), (5, -7), (8.2, -2), (8.3, 2), (7.4, 4.4), (5.6, 6.4), (.01, 8)], 14, BLACK).move(o, facing(d, (0, 0, 1))), talon(o + d * 2, a, s, long, w, 1 + i, 4 if i & 1 else 6))
    # what holds the toes together, and the mount the leg stands in
    pc.add(foot, turned([(13.2, -9), (13.6, -2), (12.8, 1.2), (10.8, 2.6), (10.2, 1.8), (9.6, 3.2), (6.2, 5.4), (5.6, 4.6), (4.6, 5.2), (.01, 6.0)], 24, IRON, lambda r, z: CHROME if 10.4 < r < 12.6 or r < 5.2 else IRON).move(PALM + (0, 0, 15), facing((.1, .08, 1))))
    u = unit(PALM - FOOT + (0, 0, -6)); M = facing(u, (0, 0, 1)); pc.add(0, turned([(12.4, -9), (14.6, -8.6), (15.4, -7), (14.4, -5.4), (13.9, -1.6), (15.4, -.4), (16.0, 1.2), (15.2, 2.8), (13.6, 3.2), (12.0, 2.4)], 26, CHROME).move(FOOT, M), turned([(.01, -20), (3, -14.6), (7, -14), (12.2, -11.5), (13.4, -8)], 18, BLACK).move(FOOT, M))
    pc = seen(pc)
    for ps in pc.parts.values():
        for p in ps: p.V = (p.V + SHIFT) * FIT
    for b in pc.bones[1:]: b['pivot'] = [round((v + u) * FIT, 3) for v, u in zip(b['pivot'], SHIFT)]
    return pc


def neck():
    N_, wide = [(-55, 58, 16), (-71, 40, 17), (-79, 12, 16), (-77, -18, 14), (-70, -44, 11)], [17, 18, 19, 17, 13]; C, L, W = line(N_, 200, wide); T, B, N = frames(C, (0, 0, 1)); out = [sweep(N_, [w * .72 for w in wide], lambda t, r: circle(9, r) * (1, .8), 9, mat=RUBBER, ends=(True, True))]; g = np.random.default_rng(8); rows = 9
    for r in range(rows):
        s = r / (rows - 1); i = int(s * 188); m = 5 - (r & 1); long = 30 + 15 * s ** 1.5
        for c in range(m):
            a = rad((c - (m - 1) / 2) * 37); o = C[i] + B[i] * math.sin(a) * W[i] * .92 + N[i] * math.cos(a) * W[i] * .60; out_ = unit(B[i] * math.sin(a) + N[i] * math.cos(a) * .9); d = unit(T[i] + B[i] * math.sin(a) * .30); l = long * g.uniform(.9, 1.12) * (1 - .10 * abs(c - (m - 1) / 2)); k = (r * 5 + c) % 3 == 0
            out.append(plume([o - d * 4, o + d * l * .35 + out_ * 4.6, o + d * l * .72 + out_ * 5.4, o + d * l + out_ * 1.5], [4.6, 6.8 + s, 5.6 + s, .15], out_, [(float(g.uniform(.44, .53) if g.random() < .5 else g.uniform(.60, .69)), int(g.integers(0, 2)))], CHROME if k else BLACK))
    return out
