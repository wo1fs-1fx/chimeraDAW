# BRONTES: thunder. One of the three brothers with a single round eye who forged the bolt for the god of the sky; here he holds it between his teeth, half done and still hot. An iron band is riveted round his skull because the bone has cracked at the anvil, and the jaw is one he made himself.
# Eight drums, eight tongues of the bolt: the one that is struck burns and leaps outward. With the kick his skull comes down on the bolt, his jaw drops and his pupil opens
from beasts3 import *

FIT, UP = .985, -13.0                                             # it is drawn round the root of his nose, and moved to the middle of its room at the end
EYE, BITE = A(0, 47, 0), A(66, -46, 57)                          # the middle of the eye; where the bolt parts into its tongues, on the right
front = lambda p, k=-.45: p.keep(p.normals().mean(1)[:, 2] > k)          # what looks away from you is left out: nothing here turns but like the hands of a clock
TOOTH = ((5.8, 19, 5.3), (17.2, 17, 4.9), (27.6, 35, 6.6), (36.2, 13, 4.0)); LOW = ((6.2, 21, 5.1), (17.6, 18, 4.6), (28.2, 24, 5.6))          # teeth: how far from the middle, how long, how thick
gum = lambda x: A(x, -17 + .008 * x * x, 65 - .019 * x * x); lip = lambda x: A(x, -80 + .013 * x * x, 65 - .021 * x * x)


def wire(p, lines):                                             # how far from some lines of straight pieces, seen from the front
    d = FAR
    for P, w in lines:
        for (x0, y0), (x1, y1), r0, r1 in zip(P, P[1:], w, w[1:]): ax, ay = x1 - x0, y1 - y0; l = ax * ax + ay * ay; t = np.clip(((p.x - F4(x0)) * F4(ax) + (p.y - F4(y0)) * F4(ay)) / F4(l), 0, 1); d = np.minimum(d, np.sqrt((p.x - F4(x0) - t * F4(ax)) ** 2 + (p.y - F4(y0) - t * F4(ay)) ** 2) - (F4(r0) + t * F4(r1 - r0)))
    return d


# ================================================================== the skull
brow = Worm([(0, 69.5, 74), (14, 75.5, 73.5), (34, 87, 65), (52, 95, 49), (65, 97, 29), (69, 96, 12)], [8, 10.5, 12, 11, 8, 2.0], up=(0, .30, .95), n=80); cheek = Worm([(14, 13, 62), (29, 7.5, 62), (45, 9, 54), (56, 19, 38), (57, 32, 18)], [1.6, 7.4, 9.6, 8.6, 5.0], up=(.2, -.1, .97), n=70); bag = Worm([(8, 14.5, 69), (22, 17.5, 66), (34, 27, 58), (40, 40, 49)], [.8, 3.4, 3.6, 1.6], up=(.3, -.3, .9), n=40); nasal = Worm([(0, 25, 66), (0, 15, 73), (0, 5, 73), (0, -7, 67)], [6.5, 4.6, 2.6, 2.2], up=(0, 0, 1), n=40)
snarl = [Worm(l, w, up=(.1, .1, 1), n=30) for l, w in (([(11, 15.5, 68), (17, 4, 67), (23, -7, 62), (31, -17, 53)], [.9, 3.6, 3.4, .8]), ([(23, 7, 65), (30, -3, 57), (37, -13, 44)], [.8, 3.0, .7]), ([(5, 80, 71), (7.5, 90, 61.5), (12, 103, 51)], [.9, 3.6, .8]), ([(18, 85, 69), (23, 95, 57), (31, 104, 45)], [.8, 3.0, .7]))]
CRACKS = (((19, 144), (12, 131), (21, 123), (15, 112), (20, 101)), (1.9, 1.6, 1.4, 1.2, .5)), (((-33, 135), (-25, 126), (-34, 119), (-29, 108)), (1.5, 1.4, 1.2, .9)), (((12, 131), (2, 126)), (1.2, .4)), (((29, 31), (37, 22), (33, 13), (41, 3)), (1.3, 1.2, 1.0, .4)), (((-25, 25), (-33, 17), (-30, 9)), (1.2, 1.1, .4)), (((-52, 72), (-59, 63), (-54, 54)), (1.3, 1.2, .4)), (((-29, 100), (-36, 90), (-31, 79)), (1.4, 1.5, .5)), (((24, 92), (28, 82), (23, 73)), (1.4, 1.4, .5)), (((41, 100), (45, 90), (42, 83)), (1.2, 1.2, .4))
def skull(p):
    q = p.both(.7); d = egg(q.to((0, 84, 12)), 64, 58, 46); d = smin(d, egg(q.to((0, 34, 22)), 53, 46, 36), 10); d = smin(d, egg(q.to((0, 0, 32)), 43, 24, 32), 8)
    d = cut(d, egg(q.to((71, 57, 44)), 14, 25, 24), 4); d = cut(d, egg(q.to((53, -11, 52)), 13, 16, 20), 3); d = smin(d, hoop(q.to((0, 47, 52)), 31, 6.6, 1.15), 4)
    for x, l, r in TOOTH: o = gum(x); d = smin(d, rod(q, o + (0, 1, -2), o + (0, 5 + 2 * r, -5), r + 1.9, r * .6), 2.4)
    d = cut(d, drum(q.to((0, 47, 64)), 26.4, 27, 2.5), 1.4); d = smin(d, cheek(q, RIDGE(.8)), 2); d = smin(d, bag(q, RIDGE(.9)), 1.6); d = smin(d, nasal(q, RIDGE(.9)), 2)
    d = cut(d, egg(q.to((6.0, 6.5, 74), rot((0, 0, 1), 19)), 4.6, 9.0, 19), .9)
    for w in snarl: d = smin(d, w(q, RIDGE(.9)), 1.7)
    d = smin(d, brow(q, RIDGE(.8)), 1.8); d = cut(d, egg(p.to((0, -43, 22)), 62, 22, 38), 2)
    for x, l, r in TOOTH: d = cut(d, egg(q.to(gum(x) + (0, -5, 5)), r + 1.8, 9, r + 8), 1.2)
    d = cut(d, np.maximum(wire(p, CRACKS), -(d + 2.4)), .25); return smax(d, -(p.z + 1), .5)


def band():                                                     # the band he wears across his forehead, and the strap that goes over the crown: bent to the bone, with a rim along either edge
    a = np.radians(np.linspace(-84, 84, 25)); y = 111 - 6 * np.sin(a) ** 2; s = np.sqrt(1 - ((y - 84) / 58) ** 2); P = np.stack([64 * np.sin(a) * s, y, 12 + 46 * np.cos(a) * s], 1); U = unit(np.stack([P[:, 0] / 64 ** 2, (y - 84) / 58 ** 2, (P[:, 2] - 12) / 46 ** 2], 1))
    def sec(w): return lambda t, r: np.array([(w, -4), (w, 3.4), (w - 1.3, 5.2), (w - 3.4, 5.2), (w - 4.4, 3.2), (-w + 4.4, 3.2), (-w + 3.4, 5.2), (-w + 1.3, 5.2), (-w, 3.4), (-w, -4)])
    def made(pts, up, w, n): p = sweep(pts, [1] * len(pts), sec(w), n, up, IRON, ends=(True, True)); j = p.F % 10; lo, hi = j.min(1), j.max(1); p.mat[(p.F.max(1) < n * 10) & (((lo == 1) & (hi <= 3)) | ((lo >= 6) & (hi == 8)) | ((lo == 7) & (hi == 8)))] = CHROME; return front(p, -.3)
    e = np.radians(np.linspace(24, 92, 8)); Q = np.stack([0 * e, 84 + 58 * np.sin(e), 12 + 46 * np.cos(e)], 1); V = unit(np.stack([0 * e, np.sin(e) / 58, np.cos(e) / 46], 1)); o = [made(Q, V, 8.5, 9), made(P, U, 11.5, 27)]
    def stud(x, y, k=1.0): s = math.sqrt(1 - ((y - 84) / 58) ** 2 - (x / 64) ** 2); c = A(x, y, 12 + 46 * s); n = unit(A(x / 64 ** 2, (y - 84) / 58 ** 2, s * 46 / 46 ** 2)); return front(turned([(3.7, 2), (3.7, 4.2), (2.9, 6.0), (1.4, 7.0), (.01, 7.2)], 9, CHROME, ease=0).move(c, facing(n), 1.0) if k == 1 else turned([(3.7, 2), (3.7, 4.2), (2.9, 6.0), (1.4, 7.0), (.01, 7.2)], 9, CHROME, ease=0).move(c, facing(n), k))
    for x, y in ((14.5, 111), (30, 110), (44, 108.4), (55, 106.6)): o += [stud(x, y), stud(-x, y)]
    o += [stud(0, 123), stud(0, 133)]; n = unit(A(0, 27 / 58 ** 2, .0193)); c = A(0, 111, 12 + 46 * math.sqrt(1 - (27 / 58) ** 2))          # where the two cross: a plate, turned on its corner, and a spike on it
    o.append(front(turned([(13.5, 3), (13.5, 6.4), (11.6, 8.0), (6.0, 8.6), (5.2, 11.5), (2.6, 17), (.01, 24)], 4, IRON, of=lambda r, z: CHROME if z > 8.4 or 6.4 < z < 7.9 else IRON, ease=0).move(c, facing(n) @ rot((0, 0, 1), 0)), -.3)); return o


# ================================================================== the jaw, forged
ram = Worm([(62, 14, 22), (62.5, -14, 25), (57, -46, 31), (46, -76, 42), (28, -96, 54), (0, -103, 60)], [6.5, 9, 10.5, 12, 12.5, 12.5], up=[(.5, 0, .86)] * 3 + [(.3, -.1, .95)] * 2 + [(0, -.1, 1)], n=80); rail = Worm([(51, -52, 40), (42, -66, 50), (24, -77.5, 60), (0, -81, 64)], [2.4, 5.2, 6.0, 6.0], up=[(.4, .3, .86)] * 2 + [(.1, .3, .95), (0, .3, .95)], n=50); spur = [Worm(l, w, up=u, n=26) for l, w, u in (([(8, -106, 65), (11.5, -121, 63), (18, -134, 54)], [7, 5.2, .4], (0, 0, 1)), ([(43, -80, 45), (56, -91, 43), (68, -105, 34)], [7, 5.2, .4], (0, 0, 1)), ([(25, -98, 57), (33, -111, 55), (43, -121, 46)], [5.6, 4.2, .4], (0, 0, 1)))]; strap = [Worm(l, [4.2] * 4, up=u, n=26) for l, u in (([(53, -48, 45), (61, -52, 42), (66, -58, 33), (66, -62, 24)], (.6, 0, .8)), ([(31.5, -70, 60), (39, -82, 60), (42, -93, 52), (41, -99, 42)], (.35, -.2, .9)), ([(9, -78, 72), (10.5, -92, 75), (11, -106, 73), (11, -114, 64)], (0, -.1, 1)))]
def jaw_(p):
    q = p.both(.7); d = ram(q, RIDGE(.9)); d = smin(d, rail(q, OVAL(.9)), 3)
    for w in spur: d = smin(d, w(q, RIDGE(.85)), 1.8)
    for w in strap: d = smin(d, w(q, lambda u, v, t, r: np.maximum(np.abs(u) - r, np.abs(v) - F4(2.0))), .6)
    for x, l, r in LOW: o = lip(x); d = smin(d, rod(q, o + (0, -1, -1), o + (0, -9, 1), r + 1.7, r * .7), 1.8)
    for x, l, r in LOW: d = cut(d, egg(q.to(lip(x) + (0, 5, 5)), r + 1.6, 7, r + 7), 1.0)
    return smax(d, -(p.z - 4), .5)


# ================================================================== the bolt
def tongue(path, wide, high=.62, deep=6.0, mat=BLACK, glow=0):   # a tongue of it: two ridges and a groove between them that burns when it is struck. path: every corner is a corner; a bend needs many points
    P, w = np.array(path, float), np.array(wide, float); d = unit(np.diff(P[:, :2], axis=0)); s = np.stack([-d[:, 1], d[:, 0]], 1); m = unit(np.concatenate([s[:1], s[:-1] + s[1:], s[-1:]])); c = np.r_[1, np.maximum((m[1:-1] * s[1:]).sum(1), .5), 1]; m = np.c_[m / c[:, None], np.zeros(len(m))]
    at = lambda u, z: P + m * (w * u)[:, None] + A(0, 0, 1) * (w * z)[:, None]; low = lambda u: np.c_[(P + m * (w * u)[:, None])[:, :2], P[:, 2] - deep * np.minimum(1, w / 4)]
    p = loft(np.stack([low(1), at(1, 0), at(.80, high * .55), at(.52, high), at(.26, high * .52), at(-.26, high * .52), at(-.52, high), at(-.80, high * .55), at(-1, 0), low(-1)], 1), mat, close=False); j = p.F % 10; lo, hi = j.min(1), j.max(1); p.mat[((lo == 1) & (hi == 2)) | ((lo == 7) & (hi == 8)) | ((lo == 3) & (hi == 4)) | ((lo == 5) & (hi == 6))] = CHROME; k = (lo == 4) & (hi == 5); p.mat[k] = LIGHT; p.glow[k] = glow; return p
def bent(pts, wide, n): c = line(pts, n, wide); return c[0], c[2]
def head(e, g, long, wide, high=.34):                            # the point of an arrow with two barbs: a flat, a bevel, an edge down its middle
    g = unit(A(*g)); s = A(-g[1], g[0], 0); O = [(1, 0), (.30, .42), (-.36, 1.0), (-.08, .22), (-.08, -.22), (-.36, -1.0), (.30, -.42)]; ring = lambda k, z: np.array([e + g * long * (a * k + .12 * (1 - k)) + s * wide * b * k + A(0, 0, z) for a, b in O]); h = wide * high
    p = loft(np.array([ring(1, -5), ring(1, 0), ring(.80, h * .55), ring(.12, h * 1.25)]), BLACK, ends=(False, True)); r = p.F.min(1) // 7; p.mat[(r == 1)] = CHROME; return p
def spark(e, way, long, w, bend=0.0, z=0.0): d = A(math.cos(rad(way)), math.sin(rad(way)), 0); s = A(-d[1], d[0], 0); return front(blade([A(*e), A(*e) + d * long * .5 + s * long * bend, A(*e) + d * long + A(0, 0, z)], [w, w * .72, .2], .55, n=6, mat=CHROME))          # what leaps off its side


@piece
def brontes():
    pc = Piece(262, 312, 96); sk = pc.bone('skull', 'move', (0, 0, 0), (0, 1, 0), -7, 0); jaw = pc.bone('jaw', 'turn', (0, 6, 20), (1, 0, 0), 0, 8); pup = pc.bone('pupil', 'scale', EYE + (0, 0, 54), (1, 1, 0), .45, 1); pc.bones[pup]['parent'] = sk; pr = [pc.bone(f'prong {i + 1}', 'turn', BITE * ((1 if i % 2 else -1), 1, 1), (0, 0, 1), -REACH[i // 2], REACH[i // 2]) for i in range(8)]; pc.bake = [(None, None)]
    pc.add(sk, kept('skull', lambda: front(cast(skull, (-84, -40, -2), (84, 146, 90), 7000, mat=BONE))), *band()); pc.add(jaw, kept('jaw', lambda: front(cast(jaw_, (-78, -138, 2), (78, 24, 86), 2700, both=True, mat=IRON))))
    for x, l, r in TOOTH: o = gum(x); pc.add(sk, twin(front(fang(o + (0, 4, -3), o + (.03 * x, -l, 7.0 + .34 * x), r, (0, 0, 3.4), 10, 7, blunt=.03, root=True))))
    for x, l, r in LOW: o = lip(x); pc.add(jaw, twin(front(fang(o + (0, -5, -2), o + (.02 * x, l, 8.0 + .30 * x), r, (0, 0, 3.0), 10, 7, blunt=.03, root=True))))
    # the eye: black glass, a ring of steel, and in it the iris that burns, with dark threads over it
    pc.add(sk, turned([(26.2, 35), (26.0, 45), (24.6, 49.4), (21.4, 53.2)], 40, GLASS, loc=EYE, ease=0), turned([(21.4, 53.0), (21.0, 56.2), (19.6, 57.2), (18.2, 56.4), (17.8, 53.2)], 40, CHROME, loc=EYE, ease=0), lit(turned([(17.9, 53.4), (13.5, 52.4), (8, 52.0), (.01, 52.2)], 36, LIGHT, loc=EYE, ease=0), 0))
    for r in (14.4, 11.2): pc.add(sk, turned([(r + .9, 52.2), (r + .4, 53.9), (r - .4, 53.9), (r - .9, 52.0)], 32, BLACK, loc=EYE, ease=0))
    for i in range(28): a = i * 360 / 28; e = lambda a, r, h: EYE + (r * math.cos(rad(a)), r * math.sin(rad(a)), h); w = 2.2 if i % 2 else 3.2; pc.add(sk, Part(np.array([e(a - w, 17.8, 53.2), e(a + w, 17.8, 53.2), e(a, 17.8, 55.0), e(a + 7, 10.4 if i % 2 else 7.8, 52.4), e(a + 5, 13, 53.8)]), np.array([(0, 1, 2), (0, 2, 4), (2, 1, 4), (0, 4, 3), (4, 1, 3)]), BLACK))
    pc.add(pup, turned([(10.4, 52.6), (9.8, 55.4), (7.4, 57.6), (3.6, 58.7), (.01, 59)], 30, GLASS, loc=EYE, ease=0))
    # what his jaw hangs on, and the fire behind his teeth
    hinge = turned([(12.4, -4), (12.6, 1, .8), (11.4, 3.2, .8), (9.0, 3.2, .5), (8.2, 1.8, .5), (5.4, 1.8, .4), (5.0, 5.0, 1), (.01, 6.4)], 22, CHROME, of=lambda r, z: IRON if 5.2 < r < 12.2 and z < 3.1 else CHROME); pc.add(jaw, twin(front(hinge.move((62, 8, 30), facing((.62, .05, .8))))))
    fire = turned([(1, -.4), (.96, .1), (.7, .6), (.36, .9), (.01, 1)], 26, LIGHT, ease=0); fire.V *= (47, 38, 9); pc.add(0, lit(fire.move((0, -44, 27)), 1))
    for x in (6.5, 20, 33): pc.add(0, twin(front(blade([(x, -6, 40), (x * 1.04, -44, 45), (x * .92, -88, 41)], [1.9, 2.3, 1.9], .9, n=5, mat=IRON), -.2)))          # his mouth is a forge: the bars of its grate
    # the bolt itself: three rods twisted into a grip, a collar at either end, and out of it four tongues, two bent like flames, two struck like lightning
    for k in range(3):
        t = np.linspace(0, 1, 41); a = t * 15.5 + k * 2 * math.pi / 3; r = 4.6 + 1.0 * np.sin(math.pi * t); pc.add(0, front(sweep(list(np.stack([-66 + 132 * t, -46 + r * np.cos(a), 57 - 5 * np.sin(math.pi * t) + r * np.sin(a)], 1)), list(4.4 + 1.3 * np.sin(math.pi * t)), lambda t, r: circle(7, r), 40, (0, 0, 1), CHROME), -.35))
    collar = turned([(6.4, -10), (9.6, -8.6), (10.4, -6.4), (8.2, -4.6), (8.4, -2.6), (11.8, 0), (14.4, 3.6), (14.4, 6.0), (10, 7.4), (.01, 7.4)], 20, IRON, of=lambda r, z: CHROME if r > 10 and (z > 2 or z < -5) else IRON); pc.add(0, twin(front(collar.move(BITE + (-1, 0, 0), rot((0, 1, 0), 90)))))
    A_ = bent([(64, -40, 57), (82, -20, 61), (95, 12, 59), (98, 48, 54), (95, 80, 48), (101, 104, 42), (116, 119, 34)], [6.4, 8.6, 9.6, 8.8, 7.4, 5.0, .5], 20); D_ = bent([(64, -52, 57), (80, -68, 60), (92, -94, 56), (96, -120, 48), (110, -138, 38)], [6.4, 8.4, 7.8, 5.4, .5], 15)
    B_ = np.array([(62, -42, 57), (88, -37.5, 60), (83, -26, 60), (108, -20.5, 56)]), (6.4, 6.6, 6.0, 4.6); C_ = np.array([(62, -50, 57), (87, -55, 60), (82, -66.5, 60), (107, -72, 56)]), (6.4, 6.6, 6.0, 4.6)
    for i in range(8):
        k, sg = i // 2, 1 if i % 2 else -1; P, w = (A_, B_, C_, D_)[k]; o = [tongue(P, w, glow=2 + i)]
        if k == 0: o += [spark((103, 30, 55), 62, 26, 5.4, -.10, -5), spark((102.5, 62, 50), 58, 23, 4.8, -.10, -5), spark((87, 66, 50), 108, 20, 4.4, .12, -5), spark((88, 0, 59), 118, 17, 4.2, .10, -4)]
        elif k == 3: o += [spark((97, -86, 55), -52, 22, 5.0, .10, -5), spark((86, -96, 53), -112, 19, 4.4, -.12, -5), spark((101, -112, 48), -38, 15, 4.0, .10, -4)]
        else: e, g = P[-1], P[-1] - P[-2]; o += [head(e + unit(g) * 1.0 + A(0, 0, .8), g, 21, 11.5)]
        for q in o: pc.add(pr[i], q if sg > 0 else q.flip())
    for ps in pc.parts.values():
        for p in ps: p.V = (p.V + (0, UP, 0)) * FIT
    for b in pc.bones[1:]: b['pivot'] = [round((v + u) * FIT, 3) for v, u in zip(b['pivot'], (0, UP, 0))]
    return pc
REACH = (6, 9, 9, 7)                                            # how far the tongues swing, from the top down
