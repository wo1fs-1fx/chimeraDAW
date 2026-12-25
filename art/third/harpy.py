# HARPY: the snatcher. Two of them had names, Aello, the storm, and Ocypete, the swift one; they come with the wind, take what they want and are gone. A woman's skull under a crest of blades, a burning heart in a cage of ribs, and arms that carry feathers like the strings of a harp.
# Seven saws, seven feathers on each side. While nothing sounds she has them folded round her like a coat; when it gets loud she throws her wings open and screams, and every feather trembles as fast as its saw beats against the middle one
from beasts3 import *

SH, EL, WR, IN, OUT = A(17, 6, 16), A(31, 33, 20), A(50, 61, 28), 13, 70          # shoulder, elbow and wrist of the right wing as it stands open, and how far either half of it folds
def about(o, deg): R = rot((0, 0, 1), deg); return o - R @ o, R          # a turn round a point, in the plane
def at(P, *turns):                                               # where a point goes by such turns
    P = A(*P)
    for o, d in turns: P = about(o, d)[1] @ P + about(o, d)[0]
    return P
arm_in, wing_in = (lambda p: p.move(*about(SH, IN))), (lambda p: p.move(*about(WR, -OUT)).move(*about(SH, IN))); W0 = at(WR, (SH, IN))          # the wings are thought out open, and folded before they go onto their bones
front = lambda p, z=-.45: p.keep(p.normals().mean(1)[:, 2] > z)          # nearly nothing here ever turns its back: what looks away from you is left out
head = lambda p: p.move((0, -2, 0), k=.95)


# ---------------------------------------------------------------- the skull
BROW = Worm([(1.4, 35, 53), (6.5, 40.5, 52), (14, 44, 46), (21.5, 47.5, 35), (30, 57, 21)], [2.0, 3.8, 4.4, 3.6, .3], up=[(-.25, .35, .9), (-.15, .4, .9), (.1, .5, .85), (.35, .5, .78), (.4, .4, .8)], n=50)
CHEEK = Worm([(6.4, 25.5, 48.5), (11.5, 24.2, 45.8), (17.5, 27.5, 38.5), (22.5, 33.5, 27), (28.5, 43, 14)], [1.0, 3.2, 4.0, 3.2, .3], up=[(.1, .1, 1), (.25, -.05, .95), (.5, -.1, .85), (.7, 0, .7), (.7, 0, .7)], n=50)
SIDE = Worm([(18.6, 45, 39.5), (19.6, 37.5, 37.5), (17.4, 30, 38)], [2.8, 2.2, 2.6], up=(.5, 0, .85), n=24)
NOSE = Worm([(0, 53, 39), (0, 45, 46.6), (0, 38, 51.6), (0, 31, 58), (0, 25.5, 61), (0, 20.2, 58.4)], [.3, 3.4, 3.3, 3.7, 3.0, .3], up=[(0, .6, .8), (0, .5, .85), (0, .45, .9), (0, .45, .9), (0, .1, 1), (0, -.5, .85)], n=46)
ROOTS = [Worm([(x, 15, z), (x * 1.04, 19, z - .2), (x * 1.08, 24, z - 1.6)], [1.9, 1.5, .4], n=12) for x, z in ((1.8, 48.8), (5.1, 47.6))] + [Worm([(8.4, 14.6, 45.4), (8.9, 20, 45.2), (9.6, 27, 44.6)], [3.0, 2.4, .5], n=14)]


GASH = Worm([(-9.6, 36, 52), (-13.2, 42.6, 50), (-15.4, 48.6, 45), (-13.4, 55, 39.4), (-15.6, 62, 33)], [.6, 1.7, 1.8, 1.2, .2], up=(-.3, .5, .8), n=40)
def skull(p):
    q = p.both(.5); d = egg(q.to((0, 47, 20)), 23, 21.5, 21); d = smin(d, egg(q.to((0, 40, 31)), 18.8, 14.5, 17.5), 6); d = smin(d, egg(q.to((0, 24, 33)), 12.4, 11, 13.8), 5)
    d = smin(d, CHEEK(q, RIDGE(.75)), 2.6); d = smin(d, SIDE(q, OVAL(.8)), 3); d = cut(d, egg(q.to((20.5, 15, 33), rot((0, 0, 1), -20)), 7.6, 11, 17), 2.5); d = cut(d, egg(q.to((29.5, 41, 25), rot((0, 0, 1), -12)), 6.6, 11, 13), 3)
    for w in ROOTS: d = smin(d, w(q), 1.6)
    d = cut(d, egg(q.to((3.9, 27.4, 54), rot((0, 0, 1), 22)), 2.4, 4.6, 9.5), .7)
    d = cut(d, egg(q.to((10.4, 35.4, 49), rot((0, 0, 1), 17)), 7.7, 6.2, 14.5), 1.1); d = smin(d, NOSE(q, RIDGE(.9)), 1.6); d = smin(d, BROW(q, RIDGE(.78)), 1.4); d = cut(d, egg(p.to((0, 6.4, 32)), 9.8, 8.8, 15.5), 1.2)
    d = cut(d, GASH(p, OVAL(1.9)), .3); d = cut(d, egg(p.to((19.6, 34.6, 40.5), rot((0, 0, 1), -35)), 1.5, 3.4, 4), .4); return smax(d, -(p.z - 4), .5)


JAW = Worm([(19.8, 28, 15), (17.4, 15.4, 21.5), (11.2, 7.4, 33), (5.0, 4.2, 41.5), (0, 3.4, 44)], [2.2, 3.8, 3.7, 3.7, 3.9], up=[(.9, 0, .4), (.8, .2, .6), (.5, .5, .7), (.2, .6, .75), (0, .6, .8)], n=50); SPUR = Worm([(21.6, 21, 15), (18.6, 10.8, 23), (11.6, 2.8, 35), (4.6, -1.2, 43.4), (0, -5.6, 46.4)], [.5, 2.4, 2.6, 2.8, .8], up=[(.9, -.3, .3), (.8, -.4, .4), (.5, -.6, .6), (.2, -.7, .7), (0, -.6, .8)], n=50)
def mandible(p):
    q = p.both(.5); d = JAW(q, OVAL(.74)); d = smin(d, SPUR(q, RIDGE(.8)), 2.2); d = smin(d, egg(q.to((0, 1.2, 43.2)), 5.6, 4.6, 5), 2.4); return smax(d, -(p.z - 4), .5)


# ---------------------------------------------------------------- the cage: a breastbone like a dagger, ribs that hang from it and end behind her, two pairs that end in points, a spine, a hip
KEEL = Worm([(0, 6, 19), (0, -1, 24), (0, -13, 27.5), (0, -27, 26), (0, -45, 19)], [6.4, 5.4, 4.2, 3.6, .2], up=(0, .1, 1), n=60)
RIBS = [Worm([(1.6, y, z - .6), (7.5, y - 2.2, z - 1), (w * .80, y - .6, z - 6), (w, y + 4.6, z - 13), (w * .76, y + 9.4, z - 21)], [1.7, 2.6, 3.1, 2.8, .8], up=[(0, 0, 1), (.15, -.1, 1), (.6, 0, .75), (1, 0, .1), (1, 0, 0)], n=36) for y, z, w in ((-4, 24, 16), (-11.7, 26.2, 20), (-19.4, 26.6, 22), (-27.1, 25.4, 22), (-34.8, 22.6, 20))]
FREE = [Worm([(w * .55, y + 9.5, 6), (w, y + 5.5, 10), (w * .92, y - 1.5, 17), (w * .46, y - 9, 22.5)], [1.0, 2.5, 2.7, .2], up=[(1, 0, 0), (1, 0, .2), (.7, 0, .7), (.3, 0, 1)], n=30) for y, w in ((-42, 18.4), (-49, 14.6))]
CLAV = Worm([(2, 5, 22), (8, 8.6, 22), (13, 10, 19), (19, 9, 16)], [2.6, 2.2, 2.0, 2.4], up=(0, 0, 1), n=30)
HIP = Worm([(1, -56, 13), (6, -53.5, 15.4), (12.5, -48.5, 13.6), (18, -40, 7)], [3.4, 4.8, 4.6, .3], up=[(0, .2, 1), (.1, .2, 1), (.4, 0, .9), (.5, 0, .8)], n=30); COCC = Worm([(0, -54, 13), (0, -61, 16.4), (0, -68, 16), (0, -78, 10)], [5.4, 5.0, 3.9, .2], up=(0, 0, 1), n=30)
def heart(p): d = egg(p.to((-2.6, -16, 9), rot((0, 0, 1), 28)), 9.4, 12.4, 8); d = smin(d, egg(p.to((5, -13, 9), rot((0, 0, 1), -16)), 7.4, 9.4, 7), 1.2); d = smin(d, rod(p, (1, -6, 10), (3.4, 1.5, 10), 3.4, 2.8), 1.5); return smin(d, rod(p, (-3.4, -5, 9), (-8, 0, 8), 2.6, 2.0), 1.2)
def cage(p):
    q = p.both(.5); d = KEEL(q, RIDGE(1.0))
    for r in RIBS: d = smin(d, r(q, RIDGE(.85)), 1.2)
    for r in FREE: d = np.minimum(d, r(q, RIDGE(.85)))
    d = smin(d, CLAV(q, OVAL(.9)), 2); s = rod(p, (0, 20, 11), (0, -58, 8), 3.0)
    for y in (-38, -44.5, -51): s = smin(s, egg(q.to((0, y, 9)), 4.4, 2.4, 5), 1.2); s = smin(s, egg(q.to((5.2, y + .6, 7.5), rot((0, 0, 1), 18)), 4.2, 1.2, 2), 1.0)
    s = smin(s, HIP(q, RIDGE(.8)), 2); s = smin(s, COCC(q, RIDGE(.8)), 2)
    return smax(smin(d, s, 1.2), -(p.z - 1), .5)


# ---------------------------------------------------------------- the wings
HUM = Worm([SH, (23, 20, 16.5), EL], [5.6, 4.0, 4.8], n=24); ULNA = Worm([EL + (0, -1, 0), (42.6, 43.6, 25), WR + (0, -2, 0)], [4.8, 3.9, 3.8], up=(0, 0, 1), n=24); RAD_ = Worm([EL + (-1, 2, -.6), (37.6, 48.4, 24), WR + (-3, 1, -.5)], [3.8, 3.3, 3.6], up=(0, 0, 1), n=24)
HAND = Worm([WR, (56, 65, 30), (63, 67, 30.8), (73, 65.6, 32), (84, 57, 31), (91, 45.4, 29), (94.5, 31, 24)], [3, 4.2, 4.3, 5.2, 4.1, 3.7, .2], up=(0, 0, 1), n=50)
def bones(p):                                                    # the inner half: one bone to the elbow, two from there to the wrist
    d = HUM(p, OVAL(.9)); d = smin(d, ball(p.to(tuple(SH)), 6.6), 3); d = smin(d, egg(p.to(tuple(EL)), 5.8, 6.2, 5.6), 3); d = smin(d, ULNA(p, RIDGE(.95)), 1.4); d = smin(d, RAD_(p, RIDGE(.95)), 1.4); d = smin(d, ball(p.to(tuple(WR)), 7.0), 2); return smax(d, -(p.z - 6), .5)
def hand(p): d = HAND(p, RIDGE(.95)); d = smin(d, egg(p.to((73.4, 65.2, 31)), 6.0, 5.6, 5.8), 2); d = smin(d, egg(p.to((87, 52.6, 30)), 4.8, 4.8, 4.8), 2); d = smin(d, ball(p.to(tuple(WR)), 6.6), 2); return smax(d, -(p.z - 6), .5)


def plume(root, tip, wide, barbs=3, mat=CHROME, high=.48, bow=(1.6, 0, 2.5), leaf=False):          # a feather of steel from root to tip: a sharp quill, a narrow side and a broad one that breaks into barbs, a bright bevel round it. Both sides fall away in two steps, so that the red of the room runs down the right one and the white of it down the left. leaf: a short one, narrow where it grows
    root, tip = A(*root), A(*tip); L = np.linalg.norm(tip - root); b_ = A(*bow); C = line([root, root * .7 + tip * .3 + b_ * .85, root * .3 + tip * .7 + b_ * .7, tip], 200)[0]; T, B, N = frames(C, (0, 0, 1)); t, kind, a0, a1 = [0, .05, .12, .22], [0] * 4, .34, .84
    for i in range(barbs): u, v = a0 + (a1 - a0) * i / barbs, (a1 - a0) / barbs; t += [u, u + v * .62, u + v * .74]; kind += [0, 1, 2]
    t, kind = ([0, .16, .38, .60, .82, 1.0], [0] * 6) if leaf else (t + [.90, .96, 1.0], kind + [0] * 3); R = []
    for x, k in zip(t, kind):
        j = min(199, int(round(x * 199))); w = max(wide * (max(0, math.sin(math.pi * x ** .82)) ** .8 if leaf else min(1, .22 + 3.6 * x) * (1 - max(0, x - .5) ** 2.2 / .5 ** 2.2) ** .9), .1); o, i_ = w * (.9 if leaf else .76), w * (1.0, 1.08, .60)[k]; h = max(w * high, .08); bv = min(1.05, w * .22); low = -(.13 * L / max(barbs, 1)) if k == 1 else 0
        R.append([C[j] + B[j] * a + N[j] * b + (0, c, 0) for a, b, c in [(o, 0, 0), (o - bv, bv * .7, 0), (o * .46, h * .71, 0), (0, h, 0), (-i_ * .46, h * .67, low * .4), (-i_ + bv, bv * .7, low), (-i_, 0, low)]])
    p = loft(np.array(R), mat, close=False); p = p if p.normals()[..., 2].mean() > 0 else loft(np.array(R)[:, ::-1], mat, close=False); j = p.F % 7; p.mat[(j.max(1) <= 1) | (j.min(1) >= 5)] = CHROME; return p


# ---------------------------------------------------------------- the feet: they are what she snatches with
HEEL, TOES = A(16, -67.5, 21), [(-140, (-11.6, -21), (-4.8, 2, 4)), (-92, (.6, -21.8), (0, 0, 7)), (-34, (14.8, -20.4), (4.6, 3, 4))]; toe = lambda a: A(math.cos(rad(a)), math.sin(rad(a)), 0)
LEG = [Worm([(7, -50, 11), (13.5, -52.6, 18), (19, -58, 23)], [5.6, 6.0, 4.0], n=24), Worm([(19, -58, 23), (18.6, -63, 24), HEEL], [4.0, 2.9, 3.4], n=20)] + [Worm([HEEL, HEEL + toe(a) * 4.6 + (0, 0, 5.4), HEEL + toe(a) * 8.4 + (0, 0, 6.6), HEEL + toe(a) * 11.4 + (0, 0, 5.4)], [3.2, 2.9, 2.5, 2.9], n=24) for a, *_ in TOES]
def leg(p):
    d = LEG[0](p, OVAL(.95)); d = smin(d, LEG[1](p, OVAL(.95)), 1.5); d = smin(d, ball(p.to((19, -58.4, 23.4)), 4.7), 1.5); d = smin(d, ball(p.to(tuple(HEEL)), 4.2), 2)
    for w, (a, *_) in zip(LEG[2:], TOES): d = smin(d, smin(w(p, OVAL(.95)), ball(p.to(tuple(HEEL + toe(a) * 7 + (0, 0, 6.2))), 3.3), 1), 1.2)
    return smax(d, -(p.z - 3), .5)


@piece
def harpy():
    pc = Piece(240, 184, 90); arm = [pc.bone(f'{n} arm', 'turn', SH * (sg, 1, 1), (0, 0, -sg), 0, IN) for n, sg in (('left', -1), ('right', 1))]; wing = [pc.bone(f'{n} wing', 'turn', W0 * (sg, 1, 1), (0, 0, sg), 0, OUT) for n, sg in (('left', -1), ('right', 1))]
    for w, a in zip(wing, arm): pc.bones[w]['parent'] = a
    # where the feathers hang from, open and folded; where their tips are while she is quiet; how high over the plate each, the short one on it and the bone they grow from are
    Li, Lo = line([SH, EL, WR], 200)[0], line([WR, (61, 67, 30.4), (73, 65.6, 31), (84, 57, 30), (91, 45.4, 28)], 200)[0]; FE = [at(Li[int(k * 199)], (SH, IN)) for k in (.24, .56, .88)] + [at(Lo[int(k * 199)], (WR, -OUT), (SH, IN)) for k in (.12, .41, .70, .985)]
    TIP = [A(*q, 0) for q in ((20, -42), (19, -48), (21, -57), (25, -65), (30, -72), (35.5, -78), (41, -82))]; WIDE = (5.8, 6.2, 6.6, 7.0, 7.0, 6.8, 6.4); LOW, MID, TOP = (5, 7.5, 10, 10, 12.5, 15, 17.5), (10, 13, 16.5, 17.5, 20, 22.5, 24.5), (15.5, 18.5, 23.5, 27.5, 29.5, 29, 27.5); fe = {}
    for n, sg, (a, w) in (('left', -1, (arm[0], wing[0])), ('right', 1, (arm[1], wing[1]))):
        for i in range(7): b = pc.bone(f'{n} feather {i + 1}', 'turn', FE[i] * (sg, 1, 0) + (0, 0, LOW[i]), (0, 0, sg), *((-5, 36) if i < 3 else (-64, 8))); pc.bones[b]['parent'] = a if i < 3 else w; fe[sg, i] = b
    jaw = pc.bone('jaw', 'turn', (0, 23.6, 12.4), (1, 0, 0), 0, 24); pc.bake = [(None, None)]; both = lambda b, *ps: [pc.add(b[1], p) and pc.add(b[0], p.flip()) for p in ps]

    pc.add(0, head(kept('skull', lambda: front(cast(skull, (-34, 10, 2), (34, 72, 64), 3400, mat=BONE))))); pc.add(jaw, head(kept('mandible', lambda: front(cast(mandible, (-26, -12, 2), (26, 34, 54), 960, both=True, mat=BONE), -.8))))
    E = facing((.16, .06, 1), (-.34, 1, 0)); pc.add(0, twin(head(lit(gem((5.4, 3.7, 3.0), (10.4, 35, 38), E, seg=14), 0))), twin(head(gem((1.5, 1.5, 1.2), (10.0, 35, 41), E, GLASS, seg=10))), lit(gem((8, 6, 4), (0, 11, 26), facing((0, -.2, 1)), seg=10), 1))
    for x, z, l, r in ((1.8, 49.2, 6.4, 1.7), (5.0, 48, 5.8, 1.55)): pc.add(0, twin(head(front(fang((x, 16.6, z - .8), (x * .98, 16.6 - l, z), r, (0, 0, .6), 7, 4, mat=BONE, edge=.1, blunt=.35, root=True)))))
    pc.add(0, twin(head(front(fang((8.6, 16.4, 45.2), (8.2, 1.4, 46.8), 2.5, (.3, 0, 1.6), 9, 6, root=True)))))
    for x, z, l, r in ((1.6, 45, 5.4, 1.4), (4.5, 44, 5.8, 1.4)): pc.add(jaw, twin(head(front(fang((x, 5.0, z - .6), (x * 1.0, 5.0 + l, z + .8), r, (0, 0, .5), 7, 4, mat=BONE, edge=.1, blunt=.35, root=True), -.8))))
    pc.add(jaw, twin(head(front(fang((7.4, 5.6, 42), (7.6, 14.0, 44), 1.8, (.2, 0, .9), 8, 5, root=True), -.8))))
    # blades for hair, swept up and back in two rows
    for x, y, a, l, w in ((0, 60, 90, 27, 4.4), (6, 60, 82, 33, 4.8), (12, 58, 70, 31, 4.8), (17, 54, 56, 27, 4.4), (21, 48, 40, 23, 4.0)): d = A(math.cos(rad(a)), math.sin(rad(a)), 0); s = A(d[1], -d[0], 0); b = A(x, y, 14); f = head(front(blade([b, b + d * l * .5 + s * -1.5 + (0, 0, 3), b + d * l + s * 3 + (0, 0, -4)], [w * .8, w, .2], .5, n=5, mat=BLACK))); pc.add(0, f if x == 0 else twin(f))
    for x, y, z, a, l, w in ((3.2, 63, 30, 86, 20, 3.4), (9, 61, 29, 74, 19, 3.4), (14.6, 57.5, 27, 60, 17, 3.2), (19, 53, 24, 46, 15, 2.8)): d = A(math.cos(rad(a)), math.sin(rad(a)), 0); s = A(d[1], -d[0], 0); b = A(x, y, z) - d * 4; pc.add(0, twin(head(front(blade([b, b + d * l * .5 + s * -1 + (0, 0, 4), b + d * l + s * 2.4], [w * .7, w, .2], .55, n=7, mat=CHROME)))))

    pc.add(0, kept('cage', lambda: front(cast(cage, (-26, -80, 0), (26, 24, 36), 2700, both=True, mat=BONE))), lit(kept('heart', lambda: front(cast(heart, (-16, -32, 0), (16, 6, 20), 320, mat=LIGHT))), 1))
    both(arm, arm_in(kept('bones', lambda: front(cast(bones, (6, -4, 5), (62, 72, 38), 800, mat=IRON))))); both(wing, wing_in(kept('hand', lambda: front(cast(hand, (42, 24, 5), (102, 74, 40), 560, mat=IRON)))))
    both(arm, arm_in(front(fang(WR + (0, 0, -.5), WR + (-1.5, 23.4, 3), 5.4, (5.5, 0, 0), 11, 7, root=True))))
    both(wing, wing_in(front(turned([(8.2, 0), (8.2, 5), (7.2, 6.6), (5.4, 6.6), (4.6, 5.4), (3.6, 5.4), (3.6, 7.6), (2.6, 8.6), (.01, 9.2)], 16, IRON, lambda r, z: CHROME if r < 3.7 or r > 7.1 and z > 4.9 else IRON, loc=WR + (0, 0, 1.5)))))
    for P, l, a, r in (((62.4, 67.6, 30.4), 9, 80, 2.4), ((74.4, 66.4, 31), 11, 58, 2.7), ((87.4, 53.6, 30), 9, 36, 2.3)): o, d = A(*P), A(math.cos(rad(a)), math.sin(rad(a)), 0); both(wing, wing_in(front(fang(o, o + d * (l + 3), r, A(-d[1], d[0], 0) * 1.6, 7, 4, root=True))))
    for i in range(7):                                           # each feather has a short one and a shorter one lying on it, and all three hang from under the bone
        o = FE[i] * (1, 1, 0); d = unit(TIP[i] - o); m = CHROME if i % 2 else BLACK; g = [plume(o + (0, 0, LOW[i]), TIP[i] + (0, 0, LOW[i] - 2), WIDE[i], 3, m), plume(o - d * 3 + (0, 0, MID[i]), o + d * 36 + (0, 0, MID[i] - .5), WIDE[i] * 1.16, 0, BLACK, leaf=True), plume(o - d * 3 + (0, 0, TOP[i]), o + d * 23 + (0, 0, TOP[i] - 1.5), WIDE[i] * 1.0, 0, CHROME if i % 2 == 0 else BLACK, leaf=True)]
        for f in g: pc.add(fe[1, i], f); pc.add(fe[-1, i], f.flip())
    for k, l in ((.10, 22), (.40, 24), (.72, 26)): o = Li[int(k * 199)] - (0, 0, 1); both(arm, arm_in(plume(o, o + (2, -l, 0), 7.0, 0, BLACK, leaf=True)))
    pc.add(0, twin(kept('leg', lambda: front(cast(leg, (-2, -88, 2), (34, -40, 34), 640, mat=IRON)))))
    for a, to, bow in TOES: pc.add(0, twin(front(fang(HEEL + toe(a) * 9 + (0, 0, 6), HEEL + (*to, -2), 3.0, bow, 9, 7, root=True))))
    return pc
