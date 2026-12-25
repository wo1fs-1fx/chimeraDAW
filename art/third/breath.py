# BREATH: the wind that carries a bag. Aeolus tied the winds into one for Odysseus, Boreas stole a king's daughter out of a dance, and in the east one of them runs over the clouds with his sack across his shoulders. A skull that blows, its hair full of storm, and over it a double bag of leather, tied in the middle, held by both ends
# Two gusts, two bellies: each swells by itself, and what is in it shines through the lacing that holds it shut
from beasts3 import *
import beasts3

FIT, SHIFT = .96, A(0, 8.5, 0)                                   # drawn a little wider than its room, and brought to its middle at the end

HIDE = 23                                                        # leather. The page knows bone, and bone that lies as deep as the bottom of a groove is dark brown with a grain, and turns tan where it is rubbed. So the bag is of that, and is told to lie that deep once it has been found out where it is rubbed
def tanned(worn): return lambda e, r, i: (k := r['mat'] == HIDE, r['mat'].__setitem__(k, BONE), worn(e, r, i), r['uv'][:, 0].__setitem__(k, np.clip(HUE + (r['uv'][k, 0].astype(float) - 128) * 1.1, 0, 74)))
HUE = 6; beasts3.worn = tanned(beasts3.worn)

C = A(55, 70, 22); TIE, GRIP = unit(A(-55, 15, 0)), unit(A(24, -58, 0)); F = C + GRIP * 64          # the middle of a belly. Both its necks run straight towards it, so when it swells they slide through the cord and through the fist, and no end of them is ever seen. F: the middle of a fist
FLAT = .84; BAG = Worm([C + TIE * 57.5, C + TIE * 44, (31, 84.5, 22), (52, 80.5, 22), (69, 64, 22), (77.5, 42, 22), C + GRIP * 50, C + GRIP * 70], [9, 10.5, 20, 29, 30, 22, 11, 8], up=(0, 0, 1), n=110)
mirror = lambda T: np.diag([-1, 1, 1]) @ T @ np.diag([-1, 1, 1])
def right(p): q = p.V[p.F] - p.V.mean(0); return p if (np.cross(q[:, 0], q[:, 1]) * q[:, 2]).sum() > 0 else Part(p.V, p.F[:, ::-1].copy(), p.mat, p.glow)          # a closed thing whose faces look inwards is turned inside out
def right_(p): q = p.V[p.F]; return p if np.cross(q[:, 1] - q[:, 0], q[:, 2] - q[:, 0])[:, 2].sum() > 0 else Part(p.V, p.F[:, ::-1].copy(), p.mat, p.glow)          # an open thing that looks away from you is turned round
def shown(p): q = p.V[p.F]; return p.keep(unit(np.cross(q[:, 1] - q[:, 0], q[:, 2] - q[:, 0]))[:, 2] > -.5)          # what never turns doesn't need a back
rope = lambda n, twist, deep=.2: lambda x, y, t, r: np.sqrt(x * x + y * y) - r * (F4(1 - deep) + F4(deep) * np.abs(np.cos(np.arctan2(y, x) * F4(n / 2) + t * F4(twist * math.pi))))
slit = lambda t: step(t, .17, .32) * (1 - step(t, .70, .85))      # how far the lacing stands open along a belly


def hide(x, y, t, r):                                            # leather full of wind: gathered into pleats at both ends, which run out into long soft folds; creased on the inside of the bend; a welt on either side of the lacing
    y = y / F4(FLAT); a = np.arctan2(y, x); b = np.abs(a); e = np.sqrt(x * x + y * y); o = F4(.5) + F4(.5) * np.sin(b * 4 + F4(.6)); g = np.exp(-(t / (F4(.12) + F4(.12) * o)) ** 2) + np.exp(-((1 - t) / (F4(.14) + F4(.12) * (1 - o))) ** 2); far = np.exp(-(t / F4(.36)) ** 2) + np.exp(-((1 - t) / F4(.36)) ** 2); s = step(-x / np.maximum(r, 1), .25, .95); m = 1 - np.clip(g, 0, 1)
    k = 1 - F4(.32) * np.minimum(g, 1) * (1 - np.abs(np.sin(b * F4(6)))) - F4(.095) * np.minimum(far, 1) * m * (1 - np.abs(np.sin(b * F4(2.6) + F4(.5) + t * F4(2.2)))) - F4(.10) * s * m * (1 - np.abs(np.sin(t * F4(27) + b * F4(.6)))) ** 1.5
    return (e - r * k) * F4(FLAT) - slit(t) * (y > 0) * F4(1.7) * np.exp(-((np.abs(x) - F4(4.2)) / F4(1.6)) ** 2)

def tongue(path, wide, high=.62, deep=6.0, mat=CHROME, glow=0):   # a ribbon of steel: two ridges and a groove between them that burns
    P, w = np.array(path, float), np.array(wide, float); d = unit(np.diff(P[:, :2], axis=0)); s = np.stack([-d[:, 1], d[:, 0]], 1); m = unit(np.concatenate([s[:1], s[:-1] + s[1:], s[-1:]])); c = np.r_[1, np.maximum((m[1:-1] * s[1:]).sum(1), .5), 1]; m = np.c_[m / c[:, None], np.zeros(len(m))]
    at = lambda u, z: P + m * (w * u)[:, None] + A(0, 0, 1) * (w * z)[:, None]; low = lambda u: np.c_[(P + m * (w * u)[:, None])[:, :2], P[:, 2] - deep * np.minimum(1, w / 4)]
    p = loft(np.stack([low(1), at(1, 0), at(.80, high * .55), at(.52, high), at(.12, high * .40), at(-.12, high * .40), at(-.52, high), at(-.80, high * .55), at(-1, 0), low(-1)], 1), mat, close=False); j = p.F % 10; lo, hi = j.min(1), j.max(1); p.mat[(hi <= 1) | (lo >= 8)] = BLACK; k = (lo == 4) & (hi == 5); p.mat[k] = LIGHT; p.glow[k] = glow; return p


@piece
def breath():
    pc = Piece(216, 236, 80); bellies = [pc.bone(f'{n} belly', 'scale', C * (sg, 1, 1), (1, 1, 1), .86, 1.08) for n, sg in (('left', -1), ('right', 1))]; jaw = pc.bone('jaw', 'move', (0, 0, 0), (0, -1, -.12), -2, 10); ribbons = [pc.bone(f'ribbon {i + 1}', 'move', (0, 0, 0), (1, 0, 0), -9, 9) for i in range(4)]; pc.bake = [(None, None)]
    # ---------------------------------------------------------------- the bag: one half of it, and its mirror image
    bag = lambda p: smax(cut(BAG(p, hide), BAG(p, lambda x, y, t, r: np.maximum(np.abs(x) - (F4(3.2) * slit(t) - F4(.8)), r * F4(FLAT) - F4(5) - y)), .5), -(p.z + 1), .5)
    half = [shown(kept('bag', lambda: cast(bag, (-4, -8, -2), (106, 116, 52), 2200, mat=HIDE, crease=60)))]; T = np.linspace(0, 1, 110); at = lambda t: int(round(t * 109)); on = lambda t, side, h: (lambda i: BAG.C[i] + BAG.B[i] * side + BAG.N[i] * (BAG.R[i] * FLAT + h))(at(t))
    W2 = lambda t: slit(t); strip = np.array([[on(t, k * W2(t) + e, -4.4 + 1.8 * (1 - abs(k) / 2.9)) for k, e in ((2.9, .1), (1.5, .05), (0, 0), (-1.5, -.05), (-2.9, -.1))] for t in np.linspace(.18, .84, 22)]); core, rim = [lit(loft(strip[:, a:a + 2], LIGHT, close=False), g) for a, g in ((0, 6), (1, 2), (2, 2), (3, 6))][1:3], [lit(loft(strip[:, a:a + 2], LIGHT, close=False), 6) for a in (0, 3)]; out = lambda q: q if q.normals().mean((0, 1))[2] > 0 else Part(q.V, q.F[:, ::-1].copy(), q.mat, q.glow)
    for i in range(9): t = .235 + i * .067; half += [round_(sweep([on(t - .008, -6.6, -.8), on(t - .004, -3.6, 1.9), on(t + .004, 3.6, 1.9), on(t + .008, 6.6, -.8)], [1.25] * 4, lambda t, r: circle(4, r), 6, mat=CHROME, ends=(False, False)))]
    for q in (*core, *rim): q = out(q); g = q.flip(); k = 0 if q.glow[0] == 2 else 2; q.glow[:] = 3 + k * 2; g.glow[:] = 2 + k * 2; pc.add(bellies[1], q); pc.add(bellies[0], g)
    pc.add(bellies[1], *half); pc.add(bellies[0], *[q.flip() for q in half])
    # ---------------------------------------------------------------- the cord in the middle: five turns of rope, a knot, two ends with weights on them
    for i in range(5): x = (i - 2) * 4.9; pc.add(0, shown(turned([(9.8 * .9, -2.7), (12.2, -2.0), (13.0, 0), (12.2, 2.0), (9.8 * .9, 2.7)], 22, (IRON, CHROME)[i & 1], shape=lambda a, r, z: r * (1 + .02 * np.cos(13 * a))).move((x, 84.7 - abs(x) * .12, 22), rot((0, 1, 0), 90))))
    thong = lambda t, r: np.array([(r, 0), (r * .7, r * .5), (-r * .7, r * .5), (-r, 0), (-r * .7, -r * .5), (r * .7, -r * .5)])
    for sg, l in ((-1, 0), (1, 5)): pc.add(0, round_(shown(sweep([(sg * -7.5, 96, 24), (sg * -4, 90, 35.5), (sg * 1.5, 83, 37.8), (sg * 6, 77, 36.4), (sg * 7.6, 71 - l, 36)], [2.6, 3.0, 3.0, 2.8, 2.6], thong, 13, mat=HIDE, ends=(True, True)))), turned([(.01, -10), (2.6, -2), (2.1, 0), (3.2, 1.8), (2.8, 4), (1.6, 5.4)], 9, CHROME, ease=0).move((sg * 7.7, 67.5 - l, 36), facing((0, 1, 0), (0, 0, 1))))
    # ---------------------------------------------------------------- the skull
    # the bones are MEMENTO's (art/heads/human.py): what holds a face up is the same in all of them. Here they are smaller, the brow is drawn down, and the jaw is for howling
    K, O = .74, A(0, 7, 11); P = lambda l: [A(*q) * K + O for q in l]; W_ = lambda l, w, up=(0, .3, 1), n=44: Worm(P(l), [r * K for r in w], up=up, n=n); E = A(16.6, -4, 40) * K + O; LOOK = rot((0, 0, 1), 12) @ rot((0, 1, 0), 15)
    brow = W_([(1, -1, 46), (9, 3.5, 49), (20, 11.5, 45), (30, 14, 34), (38, 23, 22), (45, 35, 12)], [4.6, 6.6, 7.4, 6.6, 4.6, .5]); zyg = W_([(8, -18, 41.5), (18, -21.5, 40.5), (28.5, -18.5, 32), (37, -11, 14), (40, -6, -4)], [4.6, 7.4, 8.0, 5.4, 4]); side = W_([(29.5, -15, 31.5), (32.5, -4, 28.5), (32, 9, 28)], [6.6, 5.4, 6.0], (.5, 0, 1)); nose = W_([(0, 6, 46), (0, -5, 51), (0, -13, 56)], [5.0, 4.4, 2.4]); gum = W_([(17.2 * math.sin(rad(a)), -37 + 2.4 * (1 - math.cos(rad(a))), 24 + 21 * math.cos(rad(a))) for a in (0, 22, 45, 68, 92)], [4.2, 4.2, 4.2, 4.2, 3.8], (0, 1, 0)); line_ = W_([(34, 12, 27), (38, 24, 13), (38, 40, -4)], [2.4, 2.0, .8], (1, 0, 0))
    roots = [W_([(x, -34, z), (x * .98, -28, z - .6), (x * .94, -20, z - 3)], [2.6, 2.2, .5]) for x, z in ((3.6, 45), (10.2, 43), (15.6, 38.6))]
    LIP = lambda a, k=1.0, f=0: A(18.5 * k * math.sin(rad(a)), -51 + 17 * k * math.cos(rad(a)), 50 + f - 13 * math.sin(rad(a)) ** 2); above = W_([LIP(a) for a in (0, 25, 50, 75, 100, 121)], [5.2, 5.2, 4.8, 4.3, 3.6, 1.4], (0, 0, 1)); below = W_([LIP(a) for a in (180, 155, 130, 105, 84, 66)], [5.6, 5.4, 5.0, 4.4, 3.4, 1.2], (0, 0, 1)); purse = lambda x, y, t, r: np.sqrt(x * x + y * y) - r * (1 - F4(.20) * (1 - np.abs(np.sin(t * F4(6.5 * math.pi) + F4(.5 * math.pi)))) ** 2)          # the rim of the mouth: 0 at the top, 180 at the chin, wrinkled all round like lips that blow
    def skull(p):
        q = p.both(.5); g = lambda o, a, b, c, R=None: egg(q.to(A(*o) * K + O, R), a * K, b * K, c * K); d = g((0, 27, -9), 42, 37.5, 49); d = smin(d, g((0, 22, 15), 35, 29, 31), 8); d = smin(d, g((22, -2, 21), 13, 14, 13), 5); d = cut(d, g((54, 10, 22), 17.5, 27, 26), 5); d = smin(d, g((0, -15, 22), 25.5, 25, 23.5), 6); d = smin(d, g((0, -32, 25.5), 19.6, 14, 20.4), 6); d = smin(d, zyg(q, OVAL(.8)), 3.4); d = smin(d, g((24, -17.5, 29), 11.5, 8.5, 9.5), 5); d = smin(d, side(q, OVAL(.8)), 4); d = smin(d, nose(q, RIDGE(1.1)), 2.4); d = smin(d, line_(q), 2); d = smin(d, gum(q), 3.4)
        for f in roots: d = smin(d, f(q), 2.2)
        d = cut(d, g((36, -40, 31), 12.5, 16, 18), 5); d = smin(d, above(q, purse), 3.4); d = cut(d, g((0, -51, 30), 13.6, 12.4, 60), 1.2); e = q.to(E, LOOK); d = cut(d, smax(egg(e, 14 * K, 12.4 * K, 19 * K), brick(e, 12 * K, 10.6 * K, 40, 6.4 * K), 1.6), 1.8); d = smin(d, brow(q, RIDGE(.9)), 2.2)
        d = cut(d, g((3.7, -21, 52), 4.5, 9.4, 16, rot((0, 0, 1), 12)), .9); d = smin(d, brick(q.to(A(0, -21, 33) * K + O), .5, 6.6, 7.4, .3), .5)
        return smax(d, -(p.z + 1), .5)
    def front(l): z = np.arange(62, 10, -.5); V = np.array([(x, y, h) for x, y in l for h in z], float); d = beasts.measure(skull, V).reshape(len(l), -1) < 0; return [(x, y, float(z[d[k].argmax()])) for k, (x, y) in enumerate(l)]          # where the bone lies behind these places
    sign = [(2.1 * math.cos(q) * (1 + q * .60), 37.5 + 2.1 * math.sin(q) * (1 + q * .60)) for q in np.linspace(.4, 4.35 * math.pi, 40)]; wind = Worm(front(sign), [1.0] * 6 + [1.25] * 28 + [.9, .8, .7, .5, .3, .1], n=120); nicks = [Worm(front(l), w, n=40) for l, w in (([(-22, 47), (-17, 43), (-18, 38), (-12.5, 34), (-13, 29)], [1.0, .9, .9, .6, .1]), ([(-17, 43), (-13, 45), (-10, 49)], [.8, .5, .1]), ([(21, 8), (24, 5), (22.5, 0), (25, -4)], [.8, .8, .6, .1]))]          # what is cut into his forehead: the wind, as people have always drawn it
    def carved(p):
        d = cut(skull(p), wind(p), .35)
        for f in nicks: d = cut(d, f(p), .3)
        return d
    pc.add(0, shown(kept('skull', lambda: cast(carved, (-38, -36, -2), (38, 56, 60), 3300, mat=BONE))))
    bow = Worm(P([(35, -8, -8), (36.5, -26, -7), (34, -45, 0), (27, -58.5, 13), (15, -67, 28), (0, -70, 35)]), [q * K for q in (5, 7.4, 8.8, 7.8, 7.4, 7.6)], up=np.array([(0, .15, 1), (0, .15, 1), (0, .6, .8), (0, 1, .1), (0, 1, 0), (0, 1, 0)], float), n=60); alv = W_([(26.5, -53, 4), (22, -56, 20), (12, -58, 34), (0, -58.5, 39)], [3.8, 4.2, 4.4, 4.2], (0, 1, 0)); thorns = [W_(l, w) for l, w in (([(0, -74, 37), (0, -88, 39), (0, -106, 28)], [6.6, 5.4, .5]), ([(9, -73, 35), (11, -84, 35), (12, -97, 25)], [5.2, 4.2, .5]), ([(18, -68, 26), (22, -77, 25), (25, -87, 16)], [4.8, 3.6, .5]), ([(33, -50, 4), (41, -56, 2), (50, -58, -5)], [5.4, 4.0, .5]))]
    def mandible(p):
        q = p.both(.5); g = lambda o, a, b, c: egg(q.to(A(*o) * K + O), a * K, b * K, c * K); d = bow(q, lambda x, y, t, r: LENS(.62)(x, y / F4(1.05), t, r)); d = smin(d, alv(q, OVAL(1.4)), 2.6); d = smin(d, g((0, -72, 35), 13.5, 8.6, 8.6), 5); d = smin(d, below(q, purse), 3); d = cut(d, g((0, -51, 30), 13.6, 12.4, 60), 1.2)
        for f in thorns: d = smin(d, f(q, RIDGE(.9)), 1.8)
        return smax(d, -(p.z + 1), .5)
    pc.add(jaw, shown(kept('jaw', lambda: cast(mandible, (-40, -74, -2), (40, 6, 48), 1300, both=True, mat=BONE))))
    for a, l, r, b in [(q * sg, l, r, 0) for q, l, r in ((23, 9.0, 3.4), (46, 6.2, 2.8), (68, 5.0, 2.5)) for sg in (-1, 1)] + [(0, 5.6, 2.7, 0)] + [(180 + q * sg, l, r, jaw) for q, l, r in ((11.5, 6.0, 2.8), (35, 8.6, 3.2), (58, 5.6, 2.6)) for sg in (-1, 1)]: at_, to = LIP(a, .84, 1.5), LIP(a, .84 - l / 17.5, 3.5); pc.add(b, fang(at_ * K + O, to * K + O, r * K, (0, 0, 1.2), 6, 4, flat=.9, up=(0, 0, 1), blunt=.10))          # teeth of chrome, long and short by turns, all round
    bowl = lambda r, a, h=0.0: A(16.0 * r * math.cos(a), -36.5 + 21.5 * r * math.sin(a), 25 + 9 * r * r + h); disc = lambda R, n=26: Part(np.array([bowl(r, 2 * math.pi * k / n) for r in R for k in range(n)]), np.array([t for i in range(len(R) - 1) for k in range(n) for t in ((i * n + k, (i + 1) * n + k, (i + 1) * n + (k + 1) % n), (i * n + k, (i + 1) * n + (k + 1) % n, i * n + (k + 1) % n))]), LIGHT)
    pc.add(0, lit(right_(disc((.01, .30, .62))), 1), lit(right_(disc((.62, .82, 1.0))), 5))
    for k in range(7):                                          # the breath: vanes that turn into the middle, as the sign on his forehead does
        t = np.linspace(0, 1, 8); a0 = 2 * math.pi * k / 7; r = .93 - .73 * t; a = a0 + 2.5 * t ** 1.2; pc.add(0, shown(sweep([bowl(x, y, .3) for x, y in zip(r, a)], list(np.interp(t, [0, .28, .5, 1], [.5, 2.4, 2.1, .35])), lambda t, q: np.array([(q, 0), (0, q * 1.1), (-q, 0)]), 8, (0, 0, 1), BLACK)))
    for sg in (-1, 1): R = facing((sg * .10, .02, 1)); o = E * (sg, 1, 1) - (0, 0, 9); pc.add(0, turned([(8.8, -5), (8.8, 0), (7.8, 3.8), (6.0, 5.8)], 16, GLASS, ease=0).move(o, R), lit(turned([(6.0, 5.8), (3.7, 7.3)], 16, LIGHT, ease=0), 4).move(o, R), lit(turned([(3.7, 7.3), (1.6, 8.1)], 14, LIGHT, ease=0), 0).move(o, R), turned([(1.6, 8.1), (1.1, 7.6), (.01, 7.4)], 10, GLASS, ease=0).move(o, R)); pc.add(0, horn([(sg * 19, 43, 20), (sg * 30, 50, 31), (sg * 36, 63, 37), (sg * 31, 76, 34)], [7.8, 6.8, 4.4, .3], 6, k=8, tip=3))
    # ---------------------------------------------------------------- hair full of storm
    def lock(a, long, w, way, z, m, bend=44, n=9):              # it sets out one way, the storm takes it up, and its tip flies off again
        P = [O + A(0, 13, 0) + A(math.cos(rad(a)), math.sin(rad(a)), 0) * 21 + (0, 0, z)]
        for k in range(7): t = (k + .5) / 7; h = rad(way + bend * math.sin(math.pi * (1.5 * t - .5))); P.append(P[-1] + A(math.cos(h), math.sin(h), 0) * long / 7 + (0, 0, 2.6 * math.cos(t * 4.4)))
        return twin(shown(blade(P, even([0, .3, .5, .75, 1], [w * .7, w, w * .92, w * .66, .2], np.linspace(0, 1, 8)), .46, (0, 0, 1), n, m)))
    for a, long, w, way, z, m in ((84, 38, 6.2, 84, 2, BLACK), (62, 50, 7.4, 64, -1, BLACK), (42, 56, 8.0, 46, 2, BLACK), (22, 58, 8.0, 30, -1, BLACK), (2, 54, 7.6, 15, 2, BLACK), (-18, 46, 6.8, 0, -1, BLACK), (-37, 36, 5.6, -14, 2, BLACK)): pc.add(0, lock(a, long, w, way, z, m))
    # ---------------------------------------------------------------- chest and arms
    W = F - A(3.5, 21, 3); L = A(58, -66, 22); S = A(26, -57, 17); ribs = [Worm([(3, -56 - 8.4 * i, 33 - i), (15, -54 - 8.4 * i, 33 - 1.5 * i), (25 - 2.4 * i, -61 - 8.6 * i, 23 - i), (21 - 2.6 * i, -69 - 8.6 * i, 10)], [2.6, 3.0, 2.7, 2.0], up=(0, .2, 1), n=30) for i in range(4)]; breast = Worm([(0, -50, 33), (0, -64, 35), (0, -80, 32), (0, -95, 27)], [5.4, 4.6, 4.2, .4], up=(0, 0, 1), n=30); collar = Worm([(4, -52, 34), (15, -52, 33), (27, -54, 20)], [3.2, 3, 4.2], up=(0, 0, 1), n=30); arm = [Worm([S, S + (L - S) * .16, S + (L - S) * .5, S + (L - S) * .86, L], [6.4, 4.4, 3.5, 4.4, 6.4], n=30), Worm([L + (3, 3, 2), L + (W - L) * .5 + (4.4, 0, 3), W + (3, 0, 1)], [4.6, 2.9, 3.8], n=30), Worm([L + (-3, 4, 0), L + (W - L) * .5 + (-3.4, 0, 0), W + (-3, 0, 0)], [4.2, 2.6, 3.6], n=30)]
    def chest(p):
        q = p.both(.7); d = breast(q, OVAL(.7))
        for r in (*ribs, collar, *arm): d = smin(d, r(q), 1.6)
        return smax(d, -(p.z + 1), .5)
    pc.add(0, shown(kept('chest', lambda: cast(chest, (-90, -104, -2), (90, 0, 46), 2400, both=True, mat=BONE)))); pc.add(0, *(lit(gem((13, 20, 4), (0, -71, 12), glow=1), 1),))
    # ---------------------------------------------------------------- the fists, and what sticks out of them
    u = A(-GRIP[1], GRIP[0], 0); ring = lambda s, a, k=1.0: F + GRIP * s + (u * math.cos(rad(a)) + A(0, 0, 1) * math.sin(rad(a))) * 11.4 * k
    for sg in (-1, 1):
        grip = lambda P, w, n: round_(sweep(P, w, lambda t, r: circle(6, r), n, mat=BONE, ends=(True, True))); hand = []
        for s, m in ((-9.4, 1), (-3.1, 1.05), (3.1, 1.03), (9.2, .95)): hand += [grip([ring(s, a, k * 1.02) for a, k in ((-75, 1), (-38, 1.04), (0, 1.12), (38, 1.06), (76, 1.12), (112, 1.05))], [v * m for v in (2.9, 1.9, 3.6, 2.0, 3.5, 2.4)], 11), fang(ring(s, 108, 1.10), ring(s + 1, 172, 1.0), 2.7 * m, (-.6, 0, 2.6), 6, 5)]
        hand += [grip([ring(13, 215, 1.0), ring(9, 180, 1.28), ring(2, 150, 1.42), ring(-4, 128, 1.44)], [3.4, 3.0, 4.0, 2.8], 10), fang(ring(-3, 131, 1.44), ring(-15, 108, 1.42), 3.1, (0, 0, 2.4), 6, 5), grip([W + (0, -3, 2), W + (3, 7, 3), F + u * 7 + GRIP * 4, F + u * 10 - GRIP * 6], [5.6, 6.4, 7.4, 5], 8)]
        n = 12; frill = turned([(6.5, 0), (8.0, 9), (14, 24), (12.4, 25), (.01, 17)], n * 3, HIDE, shape=lambda a, r, z: r * (1 + min(.22, z * .012) * np.cos(n * a / 2)), ease=0).move(F + GRIP * 9 - (0, 0, 0), facing(GRIP, (0, 0, 1))); brace = turned([(3.4, -7.6), (7.6, -9), (8.8, -8), (7.5, -1), (7.5, 1), (8.8, 8), (7.6, 9), (3.4, 7.6)], 14, IRON, of=lambda r, z: CHROME if abs(z) > 7.7 else IRON).move(L + (W - L) * .62 + (0, 0, 2), facing(W - L, (0, 0, 1))); sp = [fang(L + (W - L) * (.62 + k) + (6, -2, 4), L + (W - L) * (.62 + k) + (17, -8, 7), 2.8, (0, 2, 0), 6, 5) for k in (-.13, .02, .17)]
        pc.add(0, *(o if sg > 0 else o.flip() for o in (*hand, frill, brace, *sp)))
    # ---------------------------------------------------------------- the wind itself
    def gust(b, long, turn, wave, w, dz, n, late=.42, glow=2):    # it runs along in a wave, and rolls itself up at its end
        m = 240; t = (np.arange(m) + .5) / m; u = np.maximum(0, (t - late) / max(1 - late, 1e-6)); h = np.radians(wave * np.sin(t * 8 + .4) * (1 - u) + turn * u ** 1.8); d = np.stack([np.cos(h), np.sin(h), 0 * h], 1) * (long / m * (1 - .55 * u))[:, None]; d[:, 2] = dz * np.sin(t * 6) * 24 / m; P = np.concatenate([[A(*b)], A(*b) + np.cumsum(d, 0)]); q = np.r_[0, np.cumsum(np.hypot(d[:, 0], d[:, 1]) / long + np.r_[0, np.abs(np.diff(h))] / 5.2)]; at = np.interp(np.linspace(0, q[-1], n), q, np.linspace(0, 1, m + 1)); X = np.stack([np.interp(at, np.linspace(0, 1, m + 1), P[:, k]) for k in range(3)], 1)
        return tongue(X, np.interp(at, [0, .10, .30, .55, .75, .90, 1], [.25, w * .55, w, w, w * .9, w * .62, .25]), glow=glow)
    for i, (b, long, turn, wave, w, dz, n, late, flip) in enumerate((((-96, -95, 40), 262, 415, 11, 7.2, -.3, 36, .46, 0), ((-94, -108, 28), 250, 415, -10, 6.6, -.3, 36, .46, 1), ((-20, -120, 18), 112, 0, 15, 4.2, 0, 13, 1, 0), ((-16, -122, 14), 112, 0, -15, 4.0, 0, 13, 1, 1))): q = gust(b, long, turn, wave, w, dz, n, late, 2 + (i & 1) if flip == 0 else 2); g = q.flip() if flip else q; g.glow[:] = np.where(g.mat == LIGHT, 2 + (i & 1), 0); pc.add(ribbons[i], g)
    for ps in pc.parts.values():
        for p in ps: p.V = (p.V + SHIFT) * FIT
    for b in pc.bones[1:]: b['pivot'] = [round((v + u) * FIT, 3) for v, u in zip(b['pivot'], SHIFT)]
    return pc
