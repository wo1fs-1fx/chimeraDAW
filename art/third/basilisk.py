# BASILISK: the little king. It is a span long, and the grass dies where it creeps; it wears a crown, and whoever meets its eye is dead. So here is that eye, as large as the rest of the animal, under a crown of iron with four points, over a beak of bone; the snake it hangs on comes round from the right.
# GAZE opens its lids. Four sines, four points of the crown: each grows and glows in its grooves as loud as its sine is
from beasts3 import *

FIT, C, K = .95, A(-8, 9, 8), .70                                        # the middle of the eye, and how much smaller it is than the one this animal had before: the lids, the iris and its threads are the old ones
eye = lambda p: p.move(C, k=K)
on = lambda r, t, f: np.stack([r * np.sin(t), r * np.cos(t) * np.sin(f), r * np.cos(t) * np.cos(f)], -1)          # on a ball round the middle of the eye: t from corner to corner, f up from the middle
front = lambda p, z=-.45: p.keep(p.normals().mean(1)[:, 2] > z)
TAIL = [(40, 18, 8), (56, 12, 14), (70, -4, 18), (74, -28, 20), (62, -52, 20), (36, -68, 20), (4, -72, 20), (-26, -66, 20), (-50, -64, 19), (-72, -73, 16)]; THICK = [15, 15.5, 15, 14, 12.8, 11.4, 9.8, 8.0, 6.0, 3.4]


def lids(pc, up, lo):
    rad_ = np.radians; T, U = rad_(np.linspace(-84, 84, 22)), np.arange(22.0)
    for b, sg, f0, folds in ((up, 1, -1.5, ((0, 57.6), (4, 60.0), (17, 60.6), (18.5, 58.8), (34, 60.2), (35.5, 58.4), (54, 59.4), (93, 58))), (lo, -1, 4.5, ((0, 57.0), (4, 59.2), (15, 59.8), (16.5, 58.0), (31, 59.2), (32.5, 57.4), (76, 57.4)))):
        fs, rs = [], []
        for (a, r), (c, q) in zip(folds, folds[1:]): n = max(1, int((c - a) / 8)); fs += list(np.linspace(a, c, n, endpoint=False)); rs += list(np.linspace(r, q, n, endpoint=False))
        fs, rs = np.array(fs + [folds[-1][0]]), np.array(rs + [folds[-1][1]]); P = np.stack([[on(r, t, sg * rad_(f0 + f)) for f, r in zip(fs, rs)] for t in T]); pc.add(b, eye(hide(P, U, 20 + fs * 2.0, flip=sg < 0)))
        B = np.stack([[on(54.6, t, sg * rad_(f0 + f)) for f in np.linspace(0, folds[-1][0], 7)] for t in T[::3]]); k = B.shape[1]; F_ = np.array([t for i in range(len(B) - 1) for j in range(k - 1) for t in ((i * k + j, i * k + j + 1, (i + 1) * k + j + 1), (i * k + j, (i + 1) * k + j + 1, (i + 1) * k + j))]); pc.add(b, eye(Part(B.reshape(-1, 3), F_ if sg > 0 else F_[:, ::-1], BLACK)))          # what one sees of them from within
        rim = [on(56.2, t, sg * rad_(f0 + .4)) for t in rad_(np.linspace(-84, 84, 13))]; pc.add(b, eye(sweep(rim, [1] * 13, lambda t, r: np.array([(2.1, -1.8), (2.1, .6), (.6, 3.4), (-.6, 3.4), (-2.1, .6), (-2.1, -1.8)]), 24, up=[unit(p) for p in rim], mat=CHROME, ends=(False, False))))          # a bright lip along the edge
        if sg > 0:
            for t in (-48, -29, -9.7, 9.7, 29, 48): pc.add(b, eye(fang(on(59, rad(t), rad(f0 + 7)), on(69 - abs(t) * .06, rad(t * 1.04), rad(f0 - 2)), 3.6 - abs(t) * .018, (0, 1.6, 1.0), 7, 4, edge=.2, mat=BLACK)))


def ball_(pc, ball, pup):
    pc.add(0, eye(turned([(60, -9.6), (52, -9.8), (43, -10)], 40, GLASS)))          # the dark behind it, for when the lids draw back from its corners
    R = 50.0; z = lambda r: math.sqrt(R * R - r * r); pc.add(ball, eye(turned([(49.8, -4), (49.9, 4), (48, z(48)), (44, z(44)), (39, z(39)), (34.5, z(34.5)), (33.4, z(33.4) + .9), (31.6, z(31.6) + .9), (30.6, z(30.6) - 1.4), (30.6, 36)], 40, GLASS, lambda r, q: CHROME if 30.7 < r < 34.4 else GLASS)))
    dish = lambda r: 36.6 - 4.6 * (1 - r / 30.6) + 4 * (1 - r / 30.6) ** 3; pc.add(ball, eye(turned([(30.6, dish(30.6) - .5), (24, dish(24)), (17, dish(17)), (10, dish(10)), (.01, dish(0))], 32, LIGHT)))
    for r in (25.4, 19.4, 13.6): pc.add(ball, eye(turned([(r + 1.1, dish(r) - .6), (r + .5, dish(r) + 1.5), (r - .5, dish(r) + 1.5), (r - 1.1, dish(r) - .6)], 32, CHROME if r > 25 else BLACK)))
    for i in range(32):                                          # the threads of the iris, each leaning a little
        a = i * 11.25; e = lambda a, r, h: A(r * math.cos(rad(a)), r * math.sin(rad(a)), dish(r) + h); w = 1.8 + .7 * (i % 2); q = [e(a - w, 30.4, -.4), e(a + w, 30.4, -.4), e(a, 30.4, 2.4), e(a + 7, 12 + 3 * (i % 2), -.3), e(a + 5.5, 17, 1.5)]; pc.add(ball, eye(Part(q, [(0, 1, 2), (0, 2, 4), (2, 1, 4), (0, 4, 3), (4, 1, 3)], BLACK)))
    y = np.linspace(-1, 1, 13); w = 7.6 * (1 - np.abs(y) ** 1.9) + .12; H = 27.5; dome = lambda X, Y, h: np.stack([X, Y, np.sqrt(np.maximum(45.5 ** 2 - X * X - Y * Y, 0)) + h - 3.4 * (np.abs(Y) / H) ** 2], -1); pc.add(pup, eye(loft(np.stack([dome(w * q, y * H, h) for q, h in ((1, -3), (1, -.3), (.55, .5), (0, .8), (-.55, .5), (-1, -.3), (-1, -3))]), GLASS, close=False)))


def face(pc):                                                    # the hide round the eye: corners drawn out to the sides, high under the brow, and below it runs together into the root of the beak
    n = 70; a = np.linspace(0, 2 * math.pi, n + 1); ca, sa = np.cos(a), np.sin(a); low = np.clip(-sa, 0, 1); inner = np.stack([57.5 * ca, 45.5 * sa], 1); outer = np.stack([np.sign(ca) * (72 * np.abs(ca) + 20 * np.abs(ca) ** 9) * (1 - .34 * low ** 1.2), np.where(sa > 0, 76, 80) * np.sign(sa) * np.abs(sa) ** 1.04], 1); zi = np.sqrt(61.4 ** 2 - (inner ** 2).sum(1))
    P = np.stack([np.c_[inner * (1 - q) + outer * q, zi * (1 - f) + h - 11 * f] for q, f, h in ((.0, .0, -9), (.0, .0, 1.4), (.025, 0, 4.4), (.10, .02, 6.6), (.26, .06, 6.4), (.45, .16, 5.0), (.66, .40, 3.5), (.86, .75, 1.6), (1, 1, -1))], 1); v = np.r_[0, np.cumsum(np.linalg.norm(np.diff(P[n // 4], axis=0), axis=1))] * 2.2; pc.add(0, eye(hide(P, np.arange(n + 1) * 1.0, np.minimum(v, 255), flip=True)))
    m = 48; b = np.linspace(0, 2 * math.pi, m, endpoint=False); q = np.stack([57.5 * np.cos(b) * 1.012, 45.5 * np.sin(b) * 1.012, np.sqrt(61.4 ** 2 - (57.5 * np.cos(b)) ** 2 - (45.5 * np.sin(b)) ** 2) + 3.2], 1); o = unit(q * (1, 1, 0)); R = np.array([[q[i % m] + o[i % m] * u + A(0, 0, w) for u, w in ((-1.5, -1.5), (-1.2, 1.5), (.2, 2.6), (1.8, 2.0), (2.4, -1))] for i in range(m + 1)]); pc.add(0, eye(loft(R, BLACK, close=False)))


# ---------------------------------------------------------------- the crown
BROW = Worm([(-7, 22, 43), (0, 26, 45), (11, 32.5, 43), (26, 38, 36), (43, 33, 24), (58, 20, 10), (67, 4, 1)], [3.0, 5.0, 6.2, 7.6, 7.0, 5.0, .3], up=(0, .3, .95), n=60)
def crown(p): return smax(BROW(p.both(.5), RIDGE(.6)), -(p.z + 2), .5)
def jewel(p):                                                    # the jewel of the crown: the skull of one who looked
    q = p.both(.25); d = egg(q.to((0, 50, 41.4)), 7.9, 7.8, 8.8); d = smin(d, egg(q.to((0, 40.6, 45.0)), 5.5, 5.6, 5.8), 1.6); d = cut(d, egg(q.to((9.0, 46.6, 44.6)), 2.4, 3.8, 5.6), 1.2); d = smin(d, rod(q, (4.0, 41.8, 49.0), (7.6, 45.8, 43.4), 1.7, 1.2), .7)
    d = cut(d, egg(q.to((3.3, 45.1, 52), rot((0, 0, 1), -16)), 2.7, 2.1, 6.2), .3); d = smin(d, rod(q, (.5, 46.8, 50.6), (6.6, 49.4, 46.6), 1.25, 1.0), .5); d = cut(d, egg(q.to((.75, 41.5, 52), rot((0, 0, 1), 17)), .95, 1.9, 4.2), .25); return smax(d, -(p.y - 38), .3)
BAND = [(-41, 38.4, 18), (-32, 43, 25), (-14, 48, 32), (0, 49, 33), (14, 48, 32), (32, 43, 25), (41, 38.4, 18)]


def point(foot, top, bend, r, n):                                # one point of the crown: a horn in sheaths, and light in the grooves between them
    foot, top = A(*foot), A(*top); at, dip, m = [0.0], [.9], []
    for i in range(n): a, b = (.10 + .58 * ((i + q) / n) ** .92 for q in (0, 1)); at += [a, a + (b - a) * .17, a + (b - a) * .26, a + (b - a) * .84, a + (b - a) * .95]; dip += [1.0, 1.0, .5, 0, .12]; m += [BLACK, LIGHT, BLACK, BLACK, CHROME]
    at += list(.68 + .32 * np.linspace(0, 1, 5) ** .9); dip += [.9, .25, 0, 0, 0]; m += [BLACK, CHROME, CHROME, CHROME, CHROME]; at, dip = np.array(at), np.array(dip); k = 12
    def sec(t, q): j = int(np.argmin(np.abs(at - t))); a = math.pi / 2 + np.arange(k) * 2 * math.pi / k; f = 1 + .16 * np.exp(-(((a - math.pi / 2 + math.pi) % (2 * math.pi) - math.pi) / .36) ** 2) * (1 - t * .6) - .20 * dip[j] * (1 - .5 * t * t); return np.stack([np.cos(a), np.sin(a)], 1) * (max(q, .12) * f)[:, None]
    return front(sweep([foot, foot * .62 + top * .38 + A(*bend), foot * .3 + top * .7 + A(*bend) * .9, top], [r, r * .84, r * .54, .22], sec, up=(0, .1, 1), at=at, mats=m, ends=(True, True)), -.5)


# ---------------------------------------------------------------- the beak
BACK = lambda u, v, t, r: smax(OVAL(1.0)(u, v, t, r), RIDGE(1.22)(u, v, t, r), 1.6)          # round, and yet with a keel
CULM = Worm([(0, -20, 31), (0, -28, 42), (0, -40, 49), (0, -51, 49), (0, -60, 43), (0, -66.5, 33)], [7.4, 10.6, 9.8, 5.4, 2.6, .3], up=[(0, .5, .85), (0, .35, .95), (0, .1, 1), (0, -.35, .95), (0, -.7, .7), (0, -.8, .6)], n=60); GAPE = Worm([(20.5, -17, 15), (18, -26, 26), (13.6, -37, 35), (8.8, -47, 40), (3.4, -56, 41)], [.6, 3.4, 3.8, 3.2, .5], up=(.55, -.15, .8), n=40); CERE = Worm([(18.5, -16, 20), (11, -20.6, 35), (0, -24, 44)], [1.4, 3.4, 4.0], up=(0, .2, 1), n=30)
FOLD = Worm([(1.2, -25.5, 52.5), (5.0, -27.4, 51.5), (9.4, -31.5, 46), (11.4, -37, 40)], [.5, 2.3, 2.2, .6], up=(.2, .3, .9), n=30); FLUTE = Worm([(5.4, -39, 55.5), (5.2, -44, 55), (3.8, -51, 54)], [.3, 1.9, .8], n=24)          # the brow of the nostril, and a groove from below it down to the steel
def beak(p):
    q = p.both(.4); d = CULM(q, BACK); d = smin(d, egg(q.to((0, -31, 28)), 13.5, 11, 12), 3); d = smin(d, GAPE(q, RIDGE(.85)), 1.4); d = smin(d, CERE(q, OVAL(.8)), 1.2); d = smin(d, FOLD(q, RIDGE(.9)), 1.6); d = cut(d, egg(q.to((6.4, -33.6, 50.5), rot((0, 0, 1), 24)), 2.3, 4.6, 6.5), .7); d = cut(d, FLUTE(q), .8); return smax(cut(d, egg(p.to((0, -49, 20)), 8, 13, 9), .8), -(p.z - 6), .5)
def shoe():                                                      # its hook is shod with steel, like the spur of a fighting cock
    at = [0, .05, .12, .17, .34, .52, .70, .86, 1.0]; f = [1.02, 1.20, 1.20, 1.04, 1.02, 1.0, 1.0, 1.0, 1.0]
    def sec(t, r): r = max(r * float(np.interp(t, at, f)), .12); return np.array([(1, -.5), (1, .02), (.52, .66), (0, .98), (-.52, .66), (-1, .02), (-1, -.5)]) * r
    return sweep([(0, -45, 47.5), (0, -54, 47.6), (0, -62, 42.6), (0, -70, 31)], [9.6, 8.0, 5.2, .12], sec, up=[(0, .1, 1), (0, -.35, .95), (0, -.7, .7), (0, -.85, .5)], at=np.array(at), mat=CHROME, ends=(False, False))
UNDER = Worm([(16, -22, 14), (12.6, -34, 24), (7, -46, 31), (0, -53, 34)], [3.4, 4.4, 4.4, 4.6], up=(.3, -.4, .85), n=40); SPIKE = Worm([(0, -47, 32), (0, -55, 35), (0, -61, 33)], [3, 4, .3], up=(0, -.4, .9), n=24)
def chap(p): q = p.both(.4); d = smin(UNDER(q, OVAL(.8)), egg(q.to((0, -36, 18)), 12, 13, 6), 2); return smax(smin(d, SPIKE(q, RIDGE(.8)), 1.5), -(p.z - 4), .5)


def tail(pc, b):
    n = 1400; L, _, r, up_ = (lambda q: (q[0], None, q[2], None))(line(TAIL, n, THICK)); S = np.r_[0, np.cumsum(np.linalg.norm(np.diff(L, axis=0), axis=1))]; T, B, N = frames(L, (0, 0, 1)); size = 1.5 + .22 * r; U = np.r_[0, np.cumsum((1 / size[1:] + 1 / size[:-1]) / 2 * np.diff(S))]; rows = np.unique(np.round(np.r_[np.arange(0, U[-1], .80), np.arange(0, U[-1], 14), U[-1]], 4)); rows = rows[np.r_[True, np.diff(rows) > .2]]
    J = np.interp(rows, U, np.arange(n)); pick = lambda X, j: X[np.clip(np.round(j).astype(int), 0, n - 1)]; g = np.radians(np.linspace(-112, 112, 14)); c, bb, nn, rr = pick(L, J), pick(B, J), pick(N, J), pick(r, J); P = c[:, None] + rr[:, None, None] * (np.sin(g)[None, :, None] * bb[:, None] + np.cos(g)[None, :, None] * nn[:, None] * .92); pc.add(b, hide(P, rows, 40 + np.degrees(g + 2) * 256 / 360, flip=False))
    return L, T, B, N, r, S


def ring_(f, g, r):                                               # the collar a point stands in
    p = turned([(r + 2.6, -5), (r + 2.6, 2.4), (r + 1.4, 3.8), (r + .2, 3.8), (r - .4, 1.8)], 16, IRON, lambda q, z: CHROME if z > 2.3 else IRON); return p.move(f - (0, .5, 0), facing(unit(A(*(g - f)[:2], 0) + (0, 40, 4)), (0, 0, 1)))


@piece
def basilisk():
    pc = Piece(196, 190, 90); up, lo = pc.bone('upper lid', 'turn', C, (-1, 0, 0), 12, 38), pc.bone('lower lid', 'turn', C, (1, 0, 0), 12, 38); ball = pc.bone('eyeball', 'turn', C, (0, 1, 0), -11, 11); pup = pc.bone('pupil', 'scale', C + (0, 0, 50 * K), (1, 0, 0), .2, 1); pc.bones[pup]['parent'] = ball
    FEET, TOPS, BEND, RAD_ = [(-34.5, 40.5), (-15, 46.5), (15, 46.5), (34.5, 40.5)], [(-57, 73), (-23.5, 91), (23.5, 91), (57, 73)], [(-5, -1, 3), (-3.4, 0, 3), (3.4, 0, 3), (5, -1, 3)], (6.8, 7.8, 7.8, 6.8); O = A(C[0], 0, 0); pts = [pc.bone(f'point {i + 1}', 'scale', O + (*FEET[i], 28), (0, 1, 0), .72, 1.12) for i in range(4)]; tl = pc.bone('tail', 'turn', (46, 14, 0), (0, 0, 1), -4, 4); jaw = pc.bone('lower beak', 'turn', (C[0], -22, 14), (1, 0, 0), 0, 20)
    pc.bake = [({1: .06, 2: .06}, (0, 1, 2, *pts, tl, jaw)), ({1: .85, 2: .85}, (3, 4))]; head = lambda p: p.move(O); lids(pc, up, lo); ball_(pc, ball, pup); face(pc)
    pc.add(0, head(kept('crown', lambda: front(cast(crown, (-72, -2, -2), (72, 56, 56), 1500, both=True, mat=IRON)))))
    pc.add(0, head(kept('jewel', lambda: front(cast(jewel, (-10, 36, 32), (10, 60, 54), 900, both=True, mat=BONE))))); pc.add(0, head(twin(lit(gem((1.15, 1.0, .9), (3.3, 45.0, 47.2), None, seg=8), 0))))
    for x, z, l in ((.95, 50.4, 3.0), (2.75, 49.6, 2.8), (4.3, 47.6, 2.2)): pc.add(0, head(twin(front(fang((x, 39.4, z - .5), (x * .98, 38.4 - l, z - .1), 1.12, (0, 0, .4), 5, 4, mat=BONE, edge=.1, blunt=.6)))))
    pc.add(0, head(front(blade([(0, 39.5, 43), (0, 30.5, 49.6), (0, 20.5, 47)], [5.4, 5.6, .2], .8, n=8, mat=BLACK))))          # and under it a spike, over the middle of the eye
    sec = lambda t, r: np.array([(-1.5, -5), (3, -5.6), (4.4, -4.4), (3.4, -3.2), (3.4, 3.2), (4.4, 4.4), (3, 5.6), (-1.5, 5)])[::-1, ::-1]; band = sweep(BAND, [1] * 7, sec, 26, up=(0, 0, 1), mat=IRON, ends=(True, True)); j = band.F % 8; band.mat[(band.F.max(1) < 26 * 8) & (((j.min(1) >= 1) & (j.max(1) <= 3)) | ((j.min(1) >= 4) & (j.max(1) <= 6)))] = CHROME; pc.add(0, head(band))
    for i in range(4): f, g = A(*FEET[i], (25, 32, 32, 25)[i]), A(*TOPS[i], 18); pc.add(0, head(front(ring_(f, g, RAD_[i]))))
    for i, b in enumerate(pts): pc.add(b, head(lit(point((*FEET[i], (25, 32, 32, 25)[i]), (*TOPS[i], 18), BEND[i], RAD_[i], 5 if i in (1, 2) else 4), i + 1)))
    pc.add(0, head(kept('beak', lambda: front(cast(beak, (-24, -68, 4), (24, -8, 60), 1700, both=True, mat=BONE))))); pc.add(jaw, head(kept('chap', lambda: front(cast(chap, (-19, -68, 3), (19, -16, 42), 420, both=True, mat=BONE), -.7)))); pc.add(0, head(front(shoe()))); pc.add(0, head(twin(front(forged([(13.5, -22, 10), (18.4, -33, 20), (20.4, -45, 21), (15.6, -62, 14)], [3.4, 5.8, 7.4, .3], .62, (.35, 0, .93), 10)))))
    pc.add(0, head(lit(gem((8, 11, 4), (0, -38, 22), None, seg=12), 0)))
    for a, l in ((-9, 12), (-20, 13.5), (-31, 12.5), (-41, 11)): c, s_ = math.cos(rad(a)), math.sin(rad(a)); q = A(72 * c + 20 * c ** 9, 0, 0)[0] * (1 - .34 * (-s_) ** 1.2) * K, -80 * abs(s_) ** 1.04 * K; o = A(q[0] * .90, q[1] * .90, 12) + (0, C[1], 0); d = unit(A(c * 1.15, s_ - .28, 0)); pc.add(0, head(twin(front(fang(o, o + d * (l + 6) + (0, 0, -3), 3.6, (0, 2.0, 1.5), 7, 5, mat=BLACK, root=True)))))
    L, T, B, N, r, S = tail(pc, tl)
    for s in np.arange(16, S[-1] - 14, 15.5): j = int(np.searchsorted(S, s)); o = L[j] + B[j] * r[j] * .80 + N[j] * r[j] * .35; pc.add(tl, front(fang(o, o + B[j] * (5 + r[j] * .62) + T[j] * (2 + r[j] * .4), 1.0 + r[j] * .19, T[j] * -1.5, 7, 5, root=True)))
    e, d = L[-1], T[-1]; s = A(-d[1], d[0], 0); O_ = [(-9.5, 9.6, 1.2), (-4.6, 7.7, 3.6), (0, 7.0, 5.0), (7, 5.1, 4.6), (14, 2.7, 3.0), (21, .1, .1)]          # the sting: an arrowhead with two barbs that point back, and a ridge down its middle; it falls away in two steps, so that the white of the room is a line on it
    pc.add(tl, front(loft(np.array([[e + d * (x if abs(q) > .6 else max(x, -5.5)) + s * w * q + A(0, 0, z * h - .8) for q, z in ((1, 0), (.8, .40), (.34, .84), (0, 1), (-.34, .84), (-.8, .40), (-1, 0))] for x, w, h in O_]), CHROME, close=False)))
    for ps in pc.parts.values():                                 # a little smaller than it was drawn: its room is 176 by 168
        for p in ps: p.V = p.V * FIT
    for b in pc.bones[1:]: b['pivot'] = [round(v * FIT, 3) for v in b['pivot']]
    return pc
