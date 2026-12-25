# OMEN: the strix. A girl who was turned into a bird that cries in the night, neither eats nor drinks, hangs by its feet with its head down, and means war to whoever hears it. An owl's skull with the fourteen plates of bone that every bird has round its eyes, wrapped in its wings, under a bar of iron
# It hangs like the pendulum of a clock and counts the beats to the hit on those plates, one after the other. When the hit lands it lets go, turns over, spreads its wings and looks at you
from beasts3 import *

FIT = .915
MID = -4.0                                                       # it is built standing on its feet, and turned over round this height at the end: `hang`
HANG = rot((0, 0, 1), 180); hang = lambda *p: [q.move((0, MID, 0), HANG) for q in p]; there = lambda x, y, z: (-x, MID - y, z)
E, SEE = A(25.5, 50, 33), facing((.17, -.03, 1)); N = 14       # an eye, and which way it looks
S = A(39, 6, 0); LONG = (92, 89, 76, 69, 67, 70, 76); FOLD = (-12, -8.5, -5, -1.5, 2, 4.6, 6.6); WING, FAN = 43, 14.2          # a shoulder; the feathers of a wing from the breast outwards: how long, which way they hang (0 is down); how far the arm opens, and how much further each feather than the one before
CHIPS = (((4.6, 66, 64), 1.4), ((14, 86, 55), 1.7), ((9, 92, 47.5), 1.3), ((56.5, 58, 26), 1.8), ((52, 71, 27), 1.5), ((3, 47, 79), 1.2), ((38, 21.5, 35), 1.6))
mirror = lambda T: np.diag([-1, 1, 1]) @ T @ np.diag([-1, 1, 1])


def right(p): q = p.V[p.F] - p.V.mean(0); return p if (np.cross(q[:, 0], q[:, 1]) * q[:, 2]).sum() > 0 else Part(p.V, p.F[:, ::-1].copy(), p.mat, p.glow)          # a closed thing whose faces look inwards is turned inside out
def shown(p): return p.keep(p.normals().mean(1)[:, 2] > -.45)          # what turns only like the hands of a clock never shows its back


def quill(L, w, cuts, bend, h=2.4, dark=True):                  # a long feather, from the origin down: a shaft, a narrow vane and a wide one that is torn, and a bright bevel along both
    t, kind = [0, .08, .20], [0, 0, 0]
    for i in range(cuts): u, v = .30 + .60 * i / cuts, .60 / cuts; t += [u + v * .5, u + v * .97, u + v]; kind += [2, 3, 1]
    t += [.95, 1.0]; kind += [1, 4]; R = []
    for x, k in zip(t, kind):
        f = max(.03, 1 - x ** 6); up = w * .56 * min(1, .5 + 2.4 * x) * (1 - x ** 6) ** .8 * (1, .84, 1, 1.08, 1)[k]; dn = w * min(1, .45 + 2.4 * x) * (1 - x ** 7) * (1, .74, .97, 1.12, 1)[k]; dx = L * .60 / max(cuts, 1) * (.34 if k == 3 else .08 if k == 2 else 0); up, dn = max(up, .06), max(dn, .06); b = min(1.4, up * .4); mid = bend * L * (x - x * x) * 4; s = .06 * w * f + .03
        R.append([(mid + up, x * L, -.1), (mid + up - b, x * L, .75 * f + .1), (mid + s, x * L, h * f), (mid - s, x * L, h * f), (mid - dn + b, x * L + dx * .8, .85 * f + .1), (mid - dn, x * L + dx, -.1), (mid, x * L, -h * .4 * f)])
    R = np.array(R) * (1, -1, 1); p = loft(R, BLACK if dark else CHROME, ends=(True, True)); k = R.shape[1]; j = p.F % k; lo, hi = j.min(1), j.max(1); full = p.F.max(1) < len(R) * k; p.mat[full & (((lo == 4) & (hi == 5)) | ((lo == 0) & (hi == 1)) | ((lo == 2) & (hi == 3)))] = CHROME; return right(p)


def leaf(P, up, w, h=.42, n=4, mat=BLACK, trim=CHROME, wide=(.74, 1, .74, .03)):          # a small feather that lies on the breast: a ridge, a bright bevel, no more
    def sec(t, r): r = max(r, .08); e = min(.6, r * .3); return np.array([(r, 0), (r - e, r * h * .5), (0, r * h), (-r + e, r * h * .5), (-r, 0)])
    p = sweep(P, [w * q for q in wide], sec, n, up, mat, ends=(False, True), at=np.linspace(0, 1, n) ** .85); j = p.F % 5; lo, hi = j.min(1), j.max(1); p.mat[(p.F.max(1) < n * 5) & (((lo == 0) & (hi == 1)) | ((lo == 3) & (hi == 4)))] = trim; return p


@piece
def omen():
    pc = Piece(244, 250, 90); sway = pc.bone('sway', 'turn', (0, 104, 15), (0, 0, 1), -5, 5); bird = pc.bone('bird', 'turn', (0, MID, 30), (0, 0, 1), -8, 190); head = pc.bone('head', 'turn', there(0, 30, 20), (0, 0, 1), -13, 13); beak = pc.bone('beak', 'turn', there(0, 36, 44), (-1, 0, 0), 0, 24)
    wings = [pc.bone(f'{n} wing', 'turn', there(sg * S[0], S[1], 20), (0, 0, sg), -3, WING + 4) for n, sg in (('left', -1), ('right', 1))]; talons = pc.bone('talons', 'turn', there(0, -97, 24), (1, 0, 0), 0, 36); pupils = [pc.bone(f'{n} pupil', 'scale', there(sg * E[0], E[1], E[2]), (1, 1, 0), .5, 1.6) for n, sg in (('left', -1), ('right', 1))]
    pens = [[pc.bone(f'{n} feather {i}', 'turn', there(sg * S[0], S[1], 20), (0, 0, sg), -2, round(FAN * i + 3, 1)) for i in range(1, 7)] for n, sg in (('left', -1), ('right', 1))]; toes = [pc.bone(f'{n} {k} toe', 'turn', there(sg * 17.5, -95, 24), (0, 0, sg * way), -2, 28 if way > 0 else 16) for n, sg in (('left', -1), ('right', 1)) for k, way in (('inner', -1), ('outer', 1))]; pc.bones[bird]['parent'] = sway; pc.bones[beak]['parent'] = head
    for b in (*wings, head, talons): pc.bones[b]['parent'] = bird
    for b in pupils: pc.bones[b]['parent'] = head
    for b in toes: pc.bones[b]['parent'] = talons
    for w, l in zip(wings, pens):
        for b in l: pc.bones[b]['parent'] = w
    fan = (*wings, *pens[0], *pens[1]); pc.bake = [(None, None), ({b: .5 for b in fan}, fan)]
    # ---------------------------------------------------------------- the skull: two shells of bone round the eyes, a brow of plates that runs out into the ears, thorns all round
    def quills_(P, R, n, over, flare, rise):                    # bone that grows like feathers: each lies on the next and lifts its point off it. flare: which way the points stand away, of a place on the line
        C, _, r = line(P, 201, R); o = []
        for i in range(n): t = np.linspace(i / n, min(1.0, (i + over) / n), 6); u = np.linspace(0, 1, 6); k = (t * 200).astype(int); o.append(Worm([C[j] + flare(C[j]) * v ** 1.8 + A(0, 0, rise) * (v ** 1.5 - .45) for j, v in zip(k, u)], list(r[k[0]] * np.array([.55, .95, 1, .84, .52, .05])), up=(-.05, .25, .97), n=30))
        return o
    brow = quills_([(1, 57, 59), (9, 69, 61), (22, 80, 57), (37, 88, 46), (52, 95, 35), (60, 101, 29)], [4.4, 7.8, 9.4, 9.0, 7.6, 6], 5, 1.75, lambda c: A(-1.5, 6.5, 0), 4.5); jowl = quills_([(7, 32, 57), (17, 20.5, 53), (33, 15.5, 44), (49, 21, 33), (60, 34, 24), (66, 48, 17)], [4, 6.0, 6.8, 6.4, 5.4, 4.4], 5, 1.7, lambda c: unit(A(c[0] - E[0], c[1] - E[1], 0)) * 7, 4)
    vane = lambda x, y, t, r: (lambda k: RIDGE(.8)(x / (F4(.80) + F4(.28) * k * k), y, t, r))((t * 2.6 + F4(.45) * (x > 0) + F4(.35)) % 1)          # a feather splits at its edges, and every barb ends in a corner
    nose = Worm([(0, 86, 36), (0, 74, 50), (0, 62, 61), (0, 51, 69), (0, 41, 71), (0, 34, 67)], [2, 4.4, 6.4, 8.6, 8.4, 7.0], up=(0, .3, 1), n=40); folds = [Worm(l, w, up=(0, .3, .95), n=30) for l, w in (([(0, 71, 56), (12, 83, 50), (24, 94, 38), (31, 101, 29)], [3.6, 4.8, 3.8, .4]), ([(0, 81, 49), (9, 91, 43), (16, 101, 31)], [3.4, 4, .4]))]
    def skull(p):
        q = p.both(.7); m = q.to(E, SEE); d = egg(q.to((0, 58, 0)), 48, 34, 38); d = smin(d, egg(q.to((0, 33, 13)), 32, 17, 32), 8); d = smin(d, egg(m.to((0, 0, -13)), 33, 33, 18), 5); d = smin(d, hoop(m, 28.4, 4.6, 1.2), 4); rr = np.sqrt(m.x * m.x + m.y * m.y); d = d - F4(1.1) * np.abs(np.cos(np.arctan2(m.y, m.x) * F4(14))) * step(rr, 24.5, 29)
        d = cut(d, egg(m.to((0, 0, 11)), 25.4, 25.4, 14.5), 1.2)
        for f in folds: d = smin(d, f(q, RIDGE(.9)), 1.2)
        for f in (*jowl, *brow): d = smin(d, f(q, vane), .7)
        d = smin(d, nose(q, RIDGE(1.0)), 2); d = cut(d, rod(q, (5.2, 56, 72), (6.6, 47, 73), 1.1, 1.9), .5)
        for c, r in CHIPS: d = cut(d, egg(q.to(c, rot((0, 0, 1), c[0] * 17)), r * 1.7, r, r * 1.3), .25)          # and something is missing here and there
        return smax(d, -(p.z + 1), .5)
    pc.add(head, *hang(kept('skull', lambda: cast(skull, (-72, 8, -2), (72, 106, 76), 4600, both=True, mat=BONE))))
    for i, a in enumerate((-108, -92, -76, -60, -44, -28, -12, 4, 20)):          # thorns round the face, where an owl has its ruff
        c, s, l = math.cos(rad(a)), math.sin(rad(a)), (45, 49)[i & 1] - (6 if i == 0 else 0); pc.add(head, *hang(twin(shown(fang((E[0] + 28 * c, E[1] + 28 * s, 22), (E[0] + l * c, E[1] + l * s - 1.5, 11), 4.1, (1.6 * s, -1.6 * c, 3), 6, 4, (BONE, IRON)[i & 1], edge=.1, up=(0, 0, 1), blunt=.03)))))
    # ---------------------------------------------------------------- the eyes: a tube of fourteen plates, each with a window that lights up, and in it an eye like a lens
    eye = [turned([(22.4, -4), (22.0, 1.6), (12.2, 11.4), (12.2, 9)], 42, GUN, ease=0), turned([(12.9, 10.6), (12.8, 13.2), (11.8, 14.6), (10.8, 14.4), (10.3, 12.8)], 42, CHROME, ease=0), lit(turned([(10.4, 12.9), (7.0, 13.5), (.01, 13.8)], 28, LIGHT, ease=0), 0)]
    for i in range(18): a = i * 20; c = lambda r, a, z: (r * math.cos(rad(a)), r * math.sin(rad(a)), z); eye.append(Part([c(10.4, a - 3.6, 13.0), c(10.4, a + 3.6, 13.0), c(10.3, a, 13.9), c(6.3 + i % 2 * 1.4, a + 5, 14.2)], [(0, 1, 2), (0, 2, 3), (2, 1, 3)], BLACK))
    def plate_(i):                                               # one plate: a wedge with a bright rim, a little askew, so that each lies on the edge of the next. The first stands at the top while it hangs, and they go round like the hand of a clock
        g = 360 / N; a0 = -90 - (i + .5) * g; r0, r1 = 12.9, 21.6; w0, w1 = r0 * math.sin(rad(g / 2)) - .38, r1 * math.sin(rad(g / 2)) - .42; O = np.array([(r0, -w0), (r1 - 1.6, -w1 + .3), (r1, -w1 * .55), (r1 + .5, 0), (r1, w1 * .55), (r1 - 1.6, w1 - .3), (r0, w0)]); f = loft(np.array([np.c_[inset(O, k), np.full(7, z)] for k, z in ((0, -1.2), (0, .7), (.7, 1.5), (1.25, 1.5), (1.45, .9))]), CHROME); T = inset(O, 1.45); T2 = inset(O, 2.5); k = 7
        w = fuse(loft(np.array([np.c_[T, np.full(k, .9)], np.c_[T2, np.full(k, 1.5)]]), LIGHT), Part(np.concatenate([np.c_[T2, np.full(k, 1.5)], A(*T.mean(0), 1.9)[None]]), [(j, (j + 1) % k, k) for j in range(k)], LIGHT)); m = (r0 + r1) / 2; return join(f, lit(w, i + 2)).move((-m, 0, 0)).move(R=rot((1, 0, 0), 7)).move((m, 0, 7.0), rot((0, 1, 0), math.degrees(math.atan2(9.8, 9.0)) * .92)).move(R=rot((0, 0, 1), a0))
    eye += [plate_(i) for i in range(N)]; pupil = turned([(4.6, 13.0), (4.4, 14.6), (3.0, 15.8), (.01, 16.3)], 22, GLASS, ease=0)
    for sg, b in zip((-1, 1), pupils): R = SEE if sg > 0 else mirror(SEE); pc.add(head, *hang(*(o.copy().move(E * (sg, 1, 1), R) for o in eye))); pc.add(b, *hang(pupil.copy().move(E * (sg, 1, 1), R)))
    # ---------------------------------------------------------------- beak and ears
    hook = sweep([(0, 43, 69), (0, 34.5, 75), (0, 25, 75), (0, 16, 68.5), (0, 9, 57)], [7.8, 7.6, 5.8, 3.3, .1], lambda t, r: np.array([(1, -.7), (.95, .08), (.52, .66), (0, 1.22), (-.52, .66), (-.95, .08), (-1, -.7), (0, -.9)]) * max(r, .1), 11, (0, 0, 1), CHROME, ends=(True, True))
    pc.add(head, *hang(hook, lit(gem((8.5, 6, 5), (0, 31, 45), glow=1), 1))); pc.add(beak, *hang(fang((0, 36, 47), (0, 15.5, 54), 6.8, (0, 0, 3.5), 9, 6, BLACK, edge=.1, up=(0, 0, 1), root=True)))
    for P, w, m in (([(34, 78, 38), (46, 91, 41), (53, 105, 36), (54, 118, 26)], [9, 10, 6, .2], CHROME), ([(46, 74, 31), (61, 86, 32), (68, 97, 27), (71, 108, 19)], [7, 8, 5, .2], BLACK), ([(26, 82, 38), (33, 94, 37), (36, 103, 32), (36, 112, 24)], [6, 6.6, 4, .2], BLACK)): pc.add(head, *hang(twin(shown(blade(P, w, .5, (.1, 0, 1), 10, m)))))
    # ---------------------------------------------------------------- the body, and the feathers on it, row under row
    on = lambda x, y, h=0.0: (lambda k: A(x, y, 3 + 29 * math.sqrt(max(k, .02)) + h))(1 - (x / 34) ** 2 - ((y + 14) / 56) ** 2); out = lambda x, y: unit(A(x / 34 ** 2, (y + 14) / 56 ** 2, (on(x, y)[2] - 3) / 29 ** 2)); a = np.radians(np.linspace(-98, 98, 13)); pc.add(bird, *hang(loft(np.array([[(32 * math.sqrt(1 - v * v) * math.sin(b), -14 + 56 * v, 3 + 29 * math.sqrt(1 - v * v) * math.cos(b)) for b in a] for v in np.linspace(-.985, .9, 11)]), BLACK, close=False)))
    for j in range(7):
        y = 20 - j * 12.5; W = 33 * math.sqrt(max(.1, 1 - ((y - 4 + 14) / 56) ** 2)); n = 6 + (j & 1) if j < 5 else 10 - j
        for x in (np.arange(n) - (n - 1) / 2) * (2 * W / 6.7): y0 = y + abs(x) * .10; pc.add(bird, *hang(leaf([on(x * .96, y0 + 6, -.6), on(x, y0 - 5, 2.6), on(x * 1.02, y0 - 15, 4.4), on(x * 1.02, y0 - 25, 4.0)], out(x, y0 - 6), 6.6)))
    for x in (-20.5, 20.5, -12.4, 12.4, -4.2, 4.2): pc.add(bird, *hang(shown(leaf([(x * .92, -36, on(x * .92, -36)[2] - .5), (x, -46, 32.5), (x * 1.03, -56, 36), (x * 1.05, -67 + abs(x) * .16, 36.5)], (x * .012, -.1, 1), 6.7))))          # the last row falls over the thighs
    # ---------------------------------------------------------------- the wings: seven long feathers a side, folded like a fan
    for s, sg in enumerate((-1, 1)):
        for i in range(7):
            put = lambda p, y=0.0: (p if sg > 0 else p.flip()).move((sg * S[0], S[1], 33 - i * 3.1), rot((0, 0, 1), sg * FOLD[i]) @ rot((1, 0, 0), 5)); pc.add(wings[s] if i == 0 else pens[s][i - 1], *hang(shown(put(quill(LONG[i], 12.6, 3, .04, dark=i % 2 == 0))), shown(put(leaf([(0, -10, 1.6), (0, -28, 4.4), (0, -44, 5.6), (0, -60, 4.6)], (0, 0, 1), 8.6))), shown(put(leaf([(0, 8, 3), (0, -10, 6.8), (0, -24, 8.6), (0, -39, 8.8)], (0, 0, 1), 7.6, mat=IRON, trim=IRON)))))
        pc.add(wings[s], *hang(turned([(11.5, 4), (11.5, 34), (9.4, 38), (7.6, 38), (7.2, 40), (4, 42), (.01, 42.6)], 27, IRON, of=lambda r, z: CHROME if r < 7.4 else IRON, shape=lambda a, r, z: r * (1 + .07 * np.cos(9 * a) * (r > 8)), loc=(sg * S[0], S[1] + 1, 0))))
    # ---------------------------------------------------------------- the legs, the claws round the bar, the tail behind it
    ringed = lambda k, d: lambda t, r: circle(9, r * (1 + d * (1 - (t * k) % 1)))
    for sg in (-1, 1):
        pc.add(bird, *hang(shown(sweep([(sg * 13, -48, 10), (sg * 16, -66, 20), (sg * 17.5, -98, 22)], [8, 7.4, 5], ringed(7, .24), 15, mat=IRON, at=np.sort(np.r_[np.arange(8) / 7, np.arange(1, 8) / 7 - .012])))))
        for x, w, y in ((8.5, 6, -70), (19.5, 6.4, -72), (14, 7.4, -80)): pc.add(bird, *hang(shown(leaf([(sg * x * .8, -34, 20), (sg * x * .92, -48, 28.5), (sg * x, -62, 32.5), (sg * x * 1.06, y, 31.5)], (sg * .1, -.15, 1), w))))
        for dx, l in ((-7.4, 0), (0, 2), (7.4, 0)): x = sg * 17.5 + dx; pc.add(talons if dx == 0 else toes[(sg > 0) * 2 + (dx * sg > 0)], *hang(round_(sweep([(sg * 17.5 + dx * .4, -95, 24), (x, -103, 28.5), (x + dx * .1, -113, 27)], [4, 4.4, 3.5], lambda t, r: circle(8, r * (1 + .12 * math.cos(t * 15))), 6, mat=IRON, ends=(False, True))), fang((x + dx * .1, -111.5, 27), (x + dx * .16, -119 - l, 11), 3.5, (0, -4, 2.5), 8, 6)))
        pc.add(bird, *hang(fang((sg * 17.5, -97, 20), (sg * 18, -113, 5), 3.6, (0, 2, -3), 8, 5)))
    for i in (-2, 2, -1, 1, 0): pc.add(bird, *hang(shown(blade([(i * 3, -50, 9), (i * 5.4, -76, 9 - abs(i)), (i * 8, -99 + abs(i) * 4, 5 - abs(i))], [5, 7.4, .3], .35, n=7, mat=BLACK))))
    # ---------------------------------------------------------------- the bar, and a weight that hangs from its middle and shows where straight down is
    bar_ = lambda t, r: np.stack([np.cos(q := np.arange(4) * math.pi / 2 + t * 22), np.sin(q)], 1) * r; pc.add(0, shown(sweep([(-84, 104, 15), (0, 104, 15), (84, 104, 15)], [7, 7, 7], bar_, 64, mat=IRON, ends=(True, True))))
    for sg in (-1, 1): pc.add(0, turned([(6.4, -5), (9, -4), (9.6, 0), (9, 4), (6.4, 5)], 18, CHROME).move((sg * 60, 104, 15), rot((0, 1, 0), 90)), blade([(sg * 82, 104, 15), (sg * 90, 104, 15), (sg * 102, 104, 14)], [3, 6, .2], .8, n=7, mat=IRON), plate(box(15, 26, 3, 3), [(0, 0), (0, 4), (1.4, 5.4)], IRON, cap=IRON, loc=(sg * 60, 104, 0)))
    pc.add(sway, turned([(6.6, -3), (8.6, -2.6), (9.8, 0), (8.6, 2.6), (6.6, 3)], 18, CHROME).move((0, 104, 15), rot((0, 1, 0), 90)), fang((0, 95.5, 15), (0, 81, 14), 3.4, (0, 0, 1), 8, 5, CHROME))
    for ps in pc.parts.values():                                 # a little smaller than it was drawn, so that it keeps to its room with its wings open; only while it turns over, a third of a second, its feet and ears swing past it
        for p in ps: p.V = p.V * FIT
    for b in pc.bones[1:]: b['pivot'] = [round(v * FIT, 3) for v in b['pivot']]
    return pc
