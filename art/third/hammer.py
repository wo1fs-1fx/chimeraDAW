# HAMMER: the thunder god in the ring of his eight drums, one for every lane, the first on top and on by the clock. Bolts of lightning, forged of iron, hold them together: each ends in two claws, and what they hold is a drum.
# A drum that is struck burns from inside and leaps out of its place; one of his two hammers has turned to it, under his skull. He was hit himself once: from the crown to one eye the bone is split, and what is inside shines out
from beasts3 import *

O = A(0, -11, 0); R0 = 74.6                                      # the middle of the ring, and how far from it the drums hang
way = lambda i: A(math.sin(i * math.pi / 4), math.cos(i * math.pi / 4), 0)          # towards lane i


def flash(path, wide, high=.55, foot=0.0, mat=IRON):             # lightning, forged: sharp corners, a ridge along the middle, sides that go down to `foot`
    P = np.array(path, float); w = np.array(wide, float); d = unit(np.diff(P[:, :2], axis=0)); s = np.stack([-d[:, 1], d[:, 0]], 1); m = unit(np.concatenate([s[:1], s[:-1] + s[1:], s[-1:]])); c = np.r_[1, np.maximum((m[1:-1] * s[1:]).sum(1), .45), 1]; m = np.c_[m / c[:, None], np.zeros(len(m))]
    e = P - (0, 0, 1) * (w * high)[:, None]; f = e.copy(); f[:, 2] = foot; return loft(np.stack([f + m * w[:, None], e + m * w[:, None], P, e - m * w[:, None], f - m * w[:, None]], 1), mat, close=False)


def talon(pts, wide, n=6, mat=IRON):                            # a claw with an edge down its back
    return sweep(pts, wide, lambda t, r: np.array([(0, r * 1.05), (-r * .9, r * .15), (-r * .55, -r * .7), (r * .55, -r * .7), (r * .9, r * .15)]), n, (0, 0, 1), mat)


def whirl(r1=11.6, z=18.6, foot=16.8, m=3, mat=BONE):                     # what is left of the hide between three flames that chase each other: for every distance from the middle, from the back of one flame to the belly of the next
    rr = A(1.7, 2.4, 3.7, 5.3, 6.8, 8.0, 9.2, 10.3, r1); back, belly = np.radians([90, 56, 46, 44, 34, 17, -8, -38, -76]), np.radians([-30, 4, 11, 4, -14, -37, -72, -112, -168]); o = []
    for k in range(3):
        a = np.linspace(back, belly, m + 1, axis=1) + k * 2 * math.pi / 3; T = np.stack([np.cos(a) * rr[:, None], np.sin(a) * rr[:, None], z + rr[:, None] ** 2 * .006 + .35 * np.sin(np.linspace(0, math.pi, m + 1))[None]], 2); low = T[:, [0, -1]].copy(); low[:, :, 2] = foot; o.append(loft(np.concatenate([low[:, 1:], T[:, ::-1], low[:, :1]], 1)[::-1], mat, close=False))
    a = (np.radians(90) - np.arange(3 * m) * 2 * math.pi / (3 * m))[::-1]; c = np.c_[np.cos(a) * 1.7, np.sin(a) * 1.7, np.full(3 * m, z + .1)]; o.append(Part(np.concatenate([c, [(0, 0, z + .5)]]), np.stack([np.arange(3 * m), (np.arange(3 * m) + 1) % (3 * m), np.full(3 * m, 3 * m)], 1), mat)); return fuse(*o)
def drum_(mat=BONE):
    pins = [turned([(1.8, 0), (1.3, 1.3), (.01, 2.0)], 4, IRON, ease=0).move((math.cos(a) * 19.2, math.sin(a) * 19.2, 22.3)) for a in (np.arange(8) + .5) * math.pi / 4]
    return [turned([(15, -1), (18.6, 9), (18.2, 16)], 12, BLACK, ease=0), turned([(18.0, 15.8), (21.4, 17.2), (21.7, 20.2), (20.0, 22.5), (17.8, 22.6), (16.6, 20.8), (16.5, 17.6)], 24, CHROME, ease=0), turned([(16.6, 17.6), (12.8, 17.0)], 24, LIGHT, ease=0), turned([(12.8, 17.0), (.01, 16.9)], 12, LIGHT, ease=0),
            turned([(13.5, 16.8), (13.2, 19.7), (11.5, 19.7), (11.2, 16.8)], 24, BONE, ease=0), whirl(mat=mat), *pins]


brow = Worm([(1.5, 3, 63), (8, 7, 64), (18, 14, 60), (28, 22, 50), (38, 32, 36)], [3.0, 6.2, 7.0, 5.4, .6], up=(-.1, .4, .9), n=60); arch = Worm([(8, -10, 61), (17, -10.5, 58.5), (27.5, -6.5, 50), (34.5, 1, 39), (38, 12, 30)], [1.6, 4.8, 6.0, 4.6, .6], up=(.35, .1, .9), n=50); rimo = Worm([(28, 22, 48), (30.2, 12, 46), (29, 0, 47)], [2.6, 3.0, 3.6], up=(.4, 0, .9), n=30); nasal = Worm([(0, 13, 56), (0, 4, 64), (0, -5, 70)], [4.5, 4.0, 3.0], up=(0, .3, .95), n=30)
small = [Worm(l, w, up=u, n=30) for l, w, u in (([(4.0, 1, 62), (8.4, -5.5, 60.2), (12.6, -11.5, 57.6), (16.5, -17.5, 52)], [.7, 2.2, 2.4, .6], (.35, .2, .9)), ([(8.5, 16, 61.5), (17, 22.5, 57), (26, 31, 46)], [.7, 2.9, .4], (-.1, .5, .85)), ([(5, 21, 59.5), (12, 27.5, 54.5), (17.5, 32, 48)], [.5, 2.1, .3], (-.1, .6, .8)))]
SPLIT = (((5.5, 42), (-2.0, 34), (3.0, 29.5), (-5.5, 21.5), (-1.8, 17.5), (-10.5, 7.5), (-8.5, 4.5), (-13, -1)), (4.2, 3.4, 3.1, 2.9, 2.6, 2.3, 2.0, 1.8)), (((-3, 24), (-9.5, 26.5), (-11, 22.5), (-20, 25)), (2.0, 1.9, 1.5, .5)), (((1.5, 30.5), (8, 29), (9.5, 32.5), (15.5, 31)), (2.0, 1.8, 1.4, .5))
TOOTH = ((2.9, 7.4, 2.6), (8.2, 8.0, 2.8), (13.4, 16.0, 3.5), (17.6, 7.0, 2.4)); LOW = ((5.2, 7.6, 2.8), (10.8, 7.4, 2.8)); gum = lambda x: A(x, -23 + .010 * x * x, 63.5 - .055 * x * x); lip = lambda x: A(x, -34.0 + .018 * x * x, 60.5 - .058 * x * x)


NOTCH = (((22.5, 21.5), (24.5, 17.5), 1.5), ((31, 28.5), (31.5, 24.5), 1.2), ((-30.5, 28), (-27.5, 24), 1.7), ((-20.5, 21), (-19, 17.5), 1.0), ((27, -10.5), (26, -7), 1.2), ((-22, -14), (-20, -10.5), 1.2))          # from, to, how wide
def crack(p, more=0.0):                                         # how far from the split, seen from the front: sharp corners, as lightning has them
    d = FAR
    for P, w in SPLIT:
        for (x0, y0), (x1, y1), r0, r1 in zip(P, P[1:], w, w[1:]): ax, ay = x1 - x0, y1 - y0; l = ax * ax + ay * ay; t = np.clip(((p.x - F4(x0)) * F4(ax) + (p.y - F4(y0)) * F4(ay)) / F4(l), 0, 1); d = np.minimum(d, np.sqrt((p.x - F4(x0) - t * F4(ax)) ** 2 + (p.y - F4(y0) - t * F4(ay)) ** 2) - (F4(r0) + t * F4(r1 - r0)) - F4(more))
    return d
def whole(p):                                                   # the skull before it was hit
    q = p.both(.7); d = egg(q.to((0, 13, 33)), 29.5, 24, 25); d = smin(d, egg(q.to((0, -9, 42)), 21.5, 16, 20), 8); d = smin(d, egg(q.to((0, -18, 46)), 17, 8, 17.5), 4)
    d = cut(d, egg(q.to((33, 7, 47)), 6.5, 10, 9), 3); d = smin(d, arch(q, RIDGE(.8)), 1.6); d = cut(d, egg(q.to((22.5, -20, 54)), 6, 6.5, 11), 1.8)
    for x, l, r in TOOTH: o = gum(x); d = smin(d, rod(q, o + (0, 1, -1.5), o + (0, 5 + r, -3.5), r + 1.1, r * .5), 1.6)
    d = cut(d, egg(q.to((14, -2, 60), rot((0, 0, 1), 24)), 9.8, 6.8, 16), 1.0); d = smin(d, nasal(q, RIDGE(.8)), 2); d = smin(d, rimo(q, RIDGE(.9)), 2)
    d = cut(d, egg(q.to((3.2, -11, 68), rot((0, 0, 1), 15)), 2.9, 5.4, 12), .7); d = smin(d, brow(q, RIDGE(.8)), 1.6)
    for w in small: d = smin(d, w(q, RIDGE(.9)), 1.3)
    d = smin(d, hoop(q.to((20.6, 25.5, 42), facing((.36, .72, .60))), 9.6, 2.7), 1.8)
    return smax(d, 27 - p.z, 1.5)
def nick(p):                                                    # wedges struck out of an edge
    d = FAR
    for (x0, y0), (x1, y1), r in NOTCH: ax, ay = x1 - x0, y1 - y0; l = ax * ax + ay * ay; t = np.clip(((p.x - F4(x0)) * F4(ax) + (p.y - F4(y0)) * F4(ay)) / F4(l), -1.5, 1); d = np.minimum(d, np.sqrt((p.x - F4(x0) - t * F4(ax)) ** 2 + (p.y - F4(y0) - t * F4(ay)) ** 2) - F4(r) * (1 - t))
    return d
def skull(p): d = whole(p); d = cut(d, np.maximum(nick(p), -(d + 2.6)), .2); return cut(d, np.maximum(np.maximum(crack(p) - np.minimum(d, 0) * F4(.36), -(d + 8)), 34 - p.z), .25)
def inside(p): return np.maximum(np.maximum(whole(p) + 3.4, crack(p, .6)), 37 - p.z)          # what burns in the split: the same skull, a little further in, and only there
jawl = Worm([(25.5, 1, 33), (26.5, -9, 36), (25.6, -18.5, 41), (22.6, -26.5, 46.5), (16.5, -34, 53), (10, -40.5, 58.5), (5, -42.5, 60.5), (0, -42.5, 61)], [2.6, 4.2, 5.8, 6.5, 6.4, 6.9, 7.0, 6.6], up=(.12, 0, 1), n=80); spur = [Worm(l, w, up=(.2, .1, 1), n=24) for l, w in (([(22, -22, 45), (28.5, -28, 42), (35.5, -38.5, 35)], [4.8, 3.8, .4]), ([(4.6, -42, 61), (6.4, -46.5, 60), (9.4, -52, 56)], [3.4, 2.8, .4]))]
def jaw_(p):
    q = p.both(.7); d = jawl(q, RIDGE(1.0)); d = smin(d, spur[0](q, RIDGE(.85)), 1.5); d = smin(d, spur[1](q, RIDGE(.9)), 1.2)
    for x, l, r in LOW: o = lip(x); d = smin(d, rod(q, o + (0, -.5, -.6), o + (0, -7, 1.4), r + 1.0, r * .5), 1.4)
    d = smin(d, rod(q, (20.4, -31, 53.5), (17, -38, 53.5), 5.8, 2.6), 1.6); d = smin(d, egg(q.to((5.4, -43.5, 64.5)), 4.4, 3.4, 4.2), 1.6); d = cut(d, rod(q, (0, -39.5, 69), (0, -52, 66), 1.5, 2.2), 1.2); d = cut(d, ball(q.to((13.6, -36.6, 61.8)), 1.5), .6)          # what the tusk stands in, the chin and its cleft, and the hole a nerve came out of
    return cut(d, np.maximum(-(d + 2.4), np.minimum(rod(p, (-29, -14, 60), (-24, -16.5, 42), 2.6, 1.0), rod(p, (24, -36, 60), (20, -33, 52), 2.2, .8))), .2)


def nail(at, way_, long=11.0, deep=7.0, k=1.0):                 # a big old nail, square, its head beaten flat by hand
    T = facing(unit(A(*way_)), (0, .2, 1))
    return turned([(1.3, -deep), (2.0, long - 1.4), (4.1, long - .5), (4.3, long + .5), (.01, long + 2.4)], 4, IRON, ease=0).move(at, T @ rot((0, 0, 1), 20), k)
NAILS = (((11.0, 35.5, 41), (.20, .95, .24), 8.6), ((9.5, 25.5, 55), (.34, .52, .78), 7.5), ((-9.0, 36, 41), (-.26, .92, .30), 8.0))


@piece
def hammer():
    pc = Piece(204, 246, 78); pin = [unit(way(i) * .7 - (0, 0, .7)) for i in range(8)]; drums = [pc.bone(f'drum {i + 1}', 'move', (0, 0, 0), pin[i], 0, 6) for i in range(8)]; mallets = [pc.bone(f'{n} mallet', 'turn', O, (0, 0, 1), -180, 180) for n in ('left', 'right')]; jaw = pc.bone('jaw', 'turn', O + (0, -5, 32), (1, 0, 0), 0, 10); rest = {mallets[0]: .5 + 68 / 360, mallets[1]: .5 - 68 / 360}; up, down = ({m: v for m in mallets} for v in (.5, 0)); pc.bake = [(rest, None), (up, drums[2:7]), (down, [drums[7], *drums[:2]])]          # no hammer throws its shadow on a drum for good
    put = lambda b, *ps: pc.add(b, *(p.move(O) for q in ps for p in (q if isinstance(q, (list, tuple)) else [q])))
    for i in range(8): c = way(i); T = facing(unit(A(c[0] * .12, c[1] * .12, 1))) @ rot((0, 0, 1), -45 * i); put(drums[i], [lit(p, i + 1).move(c * R0, T) for p in drum_()])
    for i in range(8):                                          # from one drum to the next
        T = rot((0, 0, 1), -45 * i - 22.5); on = lambda q: (q.move((0, 70.6, 0)), q.move((0, 0, 0), T))[1]; put(0, on(flash([(-21, 1, 8), (-6, .5, 11), (3.4, 6.2, 13), (-3.4, -4.4, 13), (6, 1.2, 11), (21, 1, 8)], [3.0, 3.2, 3.4, 3.4, 3.2, 3.0])))
        for sg in (-1, 1): put(0, on(talon([(sg * 5.5, -1, 8), (sg * 5.0, -.5, 18), (sg * 9, -1, 26.2), (sg * 14.5, -2.2, 24.6)], [3.6, 3.3, 2.4, .2])))
        if i not in (0, 7): put(0, on(flash([(0, 0, 11), (4.5, 11, 13), (-2.5, 14.5, 13), (3.5, 26, 11), (-.5, 28, 10), (1, 38, 4)], [5.4, 4.6, 4.0, 3.0, 2.4, .1])))
    for m in mallets:                                           # a hammer: a bone for its handle, rising from under the skull, and a head that lies across, over the rim of a drum
        D = unit(A(0, 39, 22)); T = facing(D, (0, 0, 1)); put(m, turned([(2.9, 0), (2.5, 14), (2.4, 24), (2.8, 31), (3.9, 34.5), (3.4, 37), (3.4, 43.5)], 9, BONE).move((0, 18, 12), T), turned([(.01, -13.4), (4.4, -13.0), (7.0, -11.6), (7.4, -9.6), (6.9, -7.6), (5.6, -6.4), (5.3, 0), (5.6, 6.4), (6.9, 7.6), (7.4, 9.6), (7.0, 11.6), (4.4, 13.0), (.01, 13.4)], 18, CHROME, of=lambda r, z: IRON if abs(z) < 6.4 else CHROME, ease=0).move((0, 57, 34), rot((0, 1, 0), 90)))
    put(0, turned([(27, -1), (27, 5), (25, 7), (22.5, 8), (21.5, 27)], 24, IRON, ease=0))          # what they turn round
    put(0, kept('skull', lambda: cast(skull, (-42, -32, 24), (42, 42, 76), 3800, mat=BONE)), kept('fire', lambda: cast(inside, (-26, -6, 34), (22, 44, 68), 240, mat=LIGHT, bevel=0)))
    put(jaw, kept('jaw', lambda: cast(jaw_, (-42, -52, 24), (42, 6, 70), 1000, both=True, mat=BONE)))
    put(0, *(nail(a, w, l) for a, w, l in NAILS))
    for x, l, r in TOOTH: put(0, twin(fang(gum(x) + (0, 3, -1.5), gum(x) + (.04 * x, -l, 1.0), r, (0, 0, 1.4 if l < 10 else 3), 8, 6, blunt=.03, root=True)))
    for x, l, r in LOW: put(jaw, twin(fang(lip(x) + (0, -3, -1), lip(x) + (.05 * x, l, -.6), r, (0, 0, 1.2 if l < 10 else 3), 8, 6, blunt=.03, root=True)))
    put(jaw, twin(fang((20.4, -32, 54.5), (28.6, -7.5, 62.5), 4.5, (3.6, 0, 3.6), 10, 9, flat=1.0, blunt=.03, root=True)))
    put(0, lit(blade([(-18, -26, 42), (0, -27, 48), (18, -26, 42)], [9, 11, 9], .2, n=7, mat=LIGHT), 0))
    put(0, twin(horn([(20, 22, 38), (24.2, 34, 49), (25.6, 50, 53), (26.8, 68, 50), (30, 91, 42), (44, 126, 24)], [9.4, 8.4, 6.9, 5.3, 3.8, .3], rings=9, k=12, tip=5)))
    put(0, twin(lit(turned([(6.4, -4), (6.2, 0), (4.6, 3.2), (1.9, 4.9)], 16, LIGHT, ease=0).move((14, -3, 47)), 0)), twin(turned([(1.9, 4.9), (1.7, 4.4), (.01, 4.3)], 10, GLASS, ease=0).move((14, -3, 47))))
    return pc
