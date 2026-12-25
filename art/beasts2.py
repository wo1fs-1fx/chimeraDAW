# The sculptures on SPASM, RIBCAGE, SPIRE, CHOIR, TRIPTYCH and CATACOMB. Everything beasts.py says about how a thing is made is true here as well:
#   /Applications/Blender.app/Contents/MacOS/Blender -b --factory-startup -P art/beasts2.py -- web/art/gear2.bin [--only spasm] [--look DIR]
# They are in a file of their own, which the page reads after the first one, so that neither has to be made anew when the other changes.
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import beasts
from beasts import *

MAKE.clear()                                                    # only what is made here


def posed(e, r, pose):                                           # as in beasts.py, but a bone may hang on one that hangs on another: a tail
    V, N = places(e, r), unocta(r['n']); at = lambda b: pose.get(b) if isinstance(pose, dict) else pose
    for b, bone in enumerate(e['bones']):
        k = r['bone'] == b
        if not b or not k.any(): continue
        while True:
            if at(b) is not None: V[k], N[k] = swing(bone, V[k], at(b), N[k])
            if 'parent' not in bone: break
            b = bone['parent']; bone = e['bones'][b]
    return V, N


beasts.posed = posed
rad = math.radians
lit = lambda p, glow: (p.glow.__setitem__(p.mat == LIGHT, glow), p)[1]          # which of the lights it is


# ================================================================== SPASM: a sting's tail. The same piece again and again, each a little smaller
@piece
def spasm():
    pc = Piece(230, 240, 80); n = 7; long, thick = (50, 47, 43.5, 39.5, 35.5, 31.5, 27.5), (24, 22.6, 21, 19.2, 17.2, 15.2, 13.2); head = (164, 136, 106, 76, 44, 10, -26); J, last = [A(50, -84, 34)], None
    for l, h in zip(long, head): J.append(J[-1] + A(math.cos(rad(h)), math.sin(rad(h)), 0) * l)
    near = lambda a, w: (a - w + math.pi) % (2 * math.pi) - math.pi; keels = ((0, .10, .16), (rad(50), .13, .12), (rad(-50), .13, .12), (rad(94), .15, .11), (rad(-94), .13, .12), (rad(136), .12, .12), (rad(-136), .12, .12), (rad(180), .06, .2))          # the edges that run along every piece: where, how high, how wide
    flat_ = lambda a, q: q * (1 - .08 * np.sin(a) ** 2); edges = lambda a, k: 1 + k * sum(q * np.exp(-(near(a, w) / s_) ** 2) for w, q, s_ in keels)
    for i in range(n):
        l, r, h = long[i], thick[i], rad(head[i]); e1, e2 = A(math.cos(h), math.sin(h), 0), A(-math.sin(h), math.cos(h), 0); R = np.stack([e2, A(0, 0, 1), e1], 1); o = J[i]; b = pc.bone(f'piece {i + 1}', 'turn', o, (0, 0, 1), -8, 8)
        if last: pc.bones[b]['parent'] = last
        last = b; at = lambda x, u, w: o + e1 * x + e2 * u + A(0, 0, w)
        swell = lambda x: float(even([0, .06, .14, .24, .40, .60, .78, .88], [.50, .56, .60, .82, .98, 1.0, .93, .90], np.array([x]))[0]); prof = [(r * swell(x), l * x) for x in (0, .06, .13, .17, .22, .29, .38, .50, .62, .74, .86)]
        body = turned(prof, 40, BLACK, lambda q, z: GUN if z < l * .17 else BLACK, lambda a, q, z: flat_(a, q) * edges(a, float(np.clip((z / l - .17) / .10, 0, 1) * np.clip((.9 - z / l) / .06, .4, 1))))
        lip = turned([(r * .88, l * .85), (r * 1.02, l * .86), (r * 1.08, l * .885), (r * 1.08, l * .925), (r * 1.0, l * .95), (r * .90, l * .94)], 40, CHROME, None, lambda a, q, z: flat_(a, q) * edges(a, .35))
        ring = turned([(r * .91, l * .93), (r * .78, l * .985), (r * .60, l * 1.0)], 32, LIGHT, glow=i); pc.add(b, body.move(o, R), lip.move(o, R), ring.move(o, R))
        for sg in (1, -1): pc.add(b, fang(at(l * .62, r * .66, sg * r * .60), at(l * 1.02, r * 1.22, sg * r * .92), r * .19, e1 * l * .02 - e2 * r * .16, 8, 6, edge=.2))          # two thorns on the back of each
        pc.add(b, blade([at(l * .24, r * .84, 0), at(l * .52, r * 1.12, 0), at(l * .82, r * 1.38, 0), at(l * 1.06, r * 1.80, 0)], [r * .10, r * .25, r * .19, .3], .7, e2 * .6 - e1 * .8, 8, CHROME))
        for x in (.34, .52, .70): q = swell(x) * r * .92; c, s_ = math.cos(rad(72)), math.sin(rad(72)); pc.add(b, gem((r * .055, r * .055, r * .05), at(l * x, q * c * 1.02, q * s_ * .99), facing((c * e2 + A(0, 0, s_)), e1), CHROME, seg=8))          # and a row of rivets
    # the sting: a bulb with a light in it, and the needle that comes out of it
    h = rad(-62); e1, e2 = A(math.cos(h), math.sin(h), 0), A(-math.sin(h), math.cos(h), 0); R = np.stack([e2, A(0, 0, 1), e1], 1); o = J[n]; b = pc.bone('sting', 'turn', o, (0, 0, 1), -14, 14); pc.bones[b]['parent'] = last; at = lambda x, u, w: o + e1 * x + e2 * u + A(0, 0, w)
    pc.add(b, turned([(5, -2), (8.4, 1.5), (13.6, 7), (16.4, 14.5), (15.4, 22), (11.0, 28.5), (6.6, 32.5)], 40, BLACK, lambda q, z: GUN if z < 2 else BLACK, lambda a, q, z: q * (1 - .06 * np.sin(a) ** 2) * edges(a, .5), every=5).move(o, R), turned([(6.6, 32), (8.2, 32.4), (8.6, 34.0), (7.2, 35.4)], 28, CHROME).move(o, R))
    F = np.stack([e1, e2, A(0, 0, 1)], 1); eye = turned([(1.02, -.4), (1.30, .1), (1.30, .5), (1.12, .8), (1.0, .55)], 24, CHROME); eye.V *= (7.6, 4.3, 3.4); pc.add(b, gem((7.6, 4.3, 3.6), at(14, 0, 14.4), F, glow=7), eye.move(at(14, 0, 14.0), F))
    needle = np.arange(12) * 2 * math.pi / 12; pc.add(b, sweep([at(31, 0, 0), at(44, -3, 0), at(57, -13, -2), at(66, -29, -5), at(68, -46, -9)], [6.6, 6.0, 4.5, 2.5, .2], lambda t, q: circle(12, q) * (1 + .3 * np.exp(-(near(needle, 0) / .45) ** 2))[:, None], 13, up=e2, mat=CHROME))
    # what it turns on
    P = J[0] * (1, 1, 0); pc.add(0, turned([(32, 0), (32, 3.4), (30.6, 5.4), (27, 5.4), (25, 4.4), (22, 8), (21, 48), (22, 50), (22.6, 53), (22, 56), (20.4, 57.6), (17.6, 58), (16.6, 56.6), (16.2, 55), (.01, 55)], 40, GUN, lambda r, z: CHROME if 29 < r < 31.9 or 49.5 < z and r > 16.4 else BLACK if z > 5 and r > 20 and z < 49 else GUN, every=12).move(P))
    pc.add(0, *[plate(f, [(0, 54.8), (0, 56.4), (.7, 57.2)], CHROME, cap=CHROME, apex=58.8).move(P) for f in mark(22, seg=3)])
    for a in range(20, 380, 60): c = A(math.cos(rad(a)), math.sin(rad(a)), 0) * 27.4; pc.add(0, nut(2.8, .01, 4, 7.6, 12, CHROME).move(P + c, rot((0, 0, 1), a)))
    return pc


# ================================================================== RIBCAGE: a heart behind ribs that open like two doors
def heart(at, k=1.0):                                            # what is cast of it, the veins on it that burn, and the ends of what it is fed by
    body = Worm([(-7, 20, 0), (-3, 4, 2), (6, -18, 3), (15, -36, 1)], [21, 30, 21, 6.5], up=(0, 0, 1)); aorta = Worm([(-3, 14, 4), (-4, 36, 6), (4, 50, 5), (18, 53, 0), (27, 44, -7)], [9, 8.8, 8.4, 8, 7.6]); lung_ = Worm([(9, 12, 12), (4, 28, 16), (-9, 40, 13), (-24, 45, 5)], [8.6, 8.2, 7.6, 7]); vein = Worm([(-23, 16, 2), (-25, 34, 1), (-24, 52, -1)], [7.6, 6.8, 6.6]); cleft = Worm([(12, 22, 18), (7, 6, 25), (8, -12, 23), (15, -30, 14), (18, -38, 4)], [1.6, 2.6, 2.4, 1.8, 1])
    def f(p):
        d = body(p, lambda u, v, t, r: oval(u, v, r, r * .84)); d = smin(d, egg(p.to((-20, 17, 3)), 14, 15, 14), 6); d = smin(d, egg(p.to((16, 20, 2)), 14, 13, 14), 6); d = cut(d, cleft(p), 5)
        for w in (aorta, lung_, vein): d = smin(d, w(p), 3)
        for a, b in (((27, 44, -7), (31, 39, -11)), ((-24, 45, 5), (-31, 46, 2)), ((-24, 52, -1), (-24, 60, -2))): d = cut(d, rod(p, a, b, 5.0), .8)
        return d
    o = [cast(f, (-40, -46, -34), (38, 66, 34), 2700, .5, bevel=0)]; lines = []
    def grow(x, y, a, ln, r, deep, bend):
        n = max(5, int(ln / 3.4)); t = np.linspace(0, 1, n); q = np.radians(a + bend * t + 16 * np.sin(t * 6 + x)); st = ln / (n - 1); X, Y = x + np.r_[0, np.cumsum(np.cos(q[:-1]) * st)], y + np.r_[0, np.cumsum(np.sin(q[:-1]) * st)]; z = drop(f, X, Y, 60.0); ok = np.isfinite(z) & (z > 3); n = len(ok) if ok.all() else int(np.argmin(ok))
        if n < 4: return
        X, Y, z = X[:n], Y[:n], z[:n]; P = np.stack([X, Y, z + .1 * r], 1); up = unit(slope(f, np.stack([X, Y, z], 1))); rr = r * (1 - .75 * np.linspace(0, 1, n)); lines.append(round_(sweep(P, rr, lambda t, q: circle(6, q, .3), n, up=up, mat=LIGHT)))
        if deep < 2:
            for j, q_ in enumerate((.25, .5, .74) if deep == 0 else (.5,)): i = int(q_ * (n - 1)); sg = 1 if (j + deep) % 2 else -1; grow(X[i], Y[i], math.degrees(q[i]) + sg * 48, ln * (.46 - .06 * j), rr[i] * .8, deep + 1, -sg * 30)
    for x, y, a, ln, b in ((3, 22, -84, 56, 22), (-9, 14, -112, 44, 34), (17, 16, -66, 40, -28), (-24, 8, -84, 30, 40)): grow(x, y, a, ln, 1.9, 0, b)
    ends = [turned([(5.2, -1), (7.6, -1), (8.2, 0), (7.8, 1.2), (6, 1.6), (5.2, .8)], 22, CHROME).move(c, facing(d, (0, 0, 1))) for c, d in (((28, 43, -8), (.62, -.70, -.35)), ((-26.5, 45.4, 4.2), (-.95, .12, -.28)), ((-24, 54, -1), (0, 1, -.05)))]
    return join(*o, *lines, *ends).move(at, None, k)


@piece
def ribcage():
    pc = Piece(232, 238, 112); beat = pc.bone('heart', 'scale', (0, 4, 30), (1, 1, 1), .90, 1.06); H = 78; doors = [pc.bone(n, 'turn', (sg * H, 0, 15), (0, sg, 0), 0, 64) for n, sg in (('left ribs', -1), ('right ribs', 1))]; pc.bake = [({1: .5, 2: .32, 3: .32}, None)]
    # the wall behind: dark, so that what burns in front of it is seen
    wall = lambda k: rrect(150 - 2 * k, 196 - 2 * k, 30 - k, 6); pc.add(0, plate(wall, [(0, 0), (0, 2.2), (1.4, 3.4), (3.4, 3.4), (4.6, 2.2), (4.8, .6)], CHROME, mats=[BLACK, CHROME, CHROME, BLACK, RUBBER], cap=None), sheet(wall(4.8), inner=[(x, y) for x in range(-60, 61, 20) for y in range(-84, 85, 21)], z=lambda x, y: 0 * x + .6, mat=RUBBER))
    for i in range(11):                                          # the spine
        y = 88 - i * 17.6; v = turned([(5, -7.4), (8.6, -7.0), (9.4, -5.4), (7.6, -2.4), (7.4, 2.4), (9.4, 5.4), (8.6, 7.0), (5, 7.4)], 22, GUN, lambda r, z: CHROME if r > 8.2 else GUN).move((0, y, 13), UPRIGHT); pc.add(0, v, twin(blade([(6, y, 15), (17, y + 2, 13), (27, y - 3, 6)], [3.4, 3.6, .3], .7, (0, .3, .95), 6)))
    pc.add(beat, heart((-1, -2, 31), 1.04))
    # two doors of six ribs, whose tips cross in front of the heart
    wide = (.70, .84, .94, 1.0, .98, .90); door = []
    for i in range(6):
        y, w = 74 - i * 28.5, wide[i]; x0 = H + (w - 1) * 46
        pts = [(x0 + 4, y + 9, 13), (x0 + 5 * w, y + 7, 36), (x0 - 18 * w, y + 1, 58), (x0 - 44 * w, y - 9, 67), (x0 - 62 * w, y - 18, 66), (-3 - 3 * (i % 2), y - 27, 60)]; up = [(1, 0, .1), (.9, .1, .5), (.55, .2, .85), (.2, .25, .97), (0, .2, 1), (-.2, .1, 1)]; k = 13
        sec = lambda t, r: np.array([(1, -.12), (1.02, .16), (.62, .52), (.10, .74), (-.62, .52), (-1.02, .16), (-1, -.12), (-.5, -.42), (.5, -.42)]) * max(r, .1)
        at_ = 1 - (1 - np.linspace(0, 1, k)) ** 1.2; door.append(sweep(pts, [6.4, 8.2, 8.8, 7.6, 5.6, .3], sec, k, up, ends=(True, True), at=at_, mats=[CHROME if a > .80 else BLACK for a in at_[1:]]))
        door.append(turned([(6.2, -8), (8.8, -8), (9.6, -6.8), (9.6, 6.8), (8.8, 8), (6.2, 8)], 22, CHROME, lambda r, z: GUN if r > 9.5 else CHROME).move((x0 + 3, y + 9, 13), UPRIGHT))
    rail = [(H + (wide[i] - 1) * 46 + 3, 83 - i * 28.5, 13) for i in range(6)]; door.append(round_(sweep([(rail[0][0] - 4, 103, 13)] + rail + [(rail[-1][0] - 5, -83, 13)], [4.4] * 8, lambda t, r: circle(12, r), 30, up=(0, 0, 1), mat=STEEL, ends=(True, True))))
    d = join(*door); pc.add(doors[1], d); pc.add(doors[0], d.flip().move((0, -14.2, 0)))          # the left one a little lower, so that they mesh
    # what holds them: a yoke above and one below, with a thorn in the middle
    def yoke(p, sg):
        q = At(np.sqrt(p.x * p.x + F4(.5)), p.y * F4(sg), p.z, A(abs(p.c[0]), p.c[1] * sg, p.c[2]), p.r + .7); return smax(smin(smin(bow(q, lambda u, v, t, r: ridge(u, v, r, r * .9, .3)), egg(q.to((0, 104, 18)), 16, 12, 17), 5), thorn(q, lambda u, v, t, r: ridge(u, v, r, r * .7)), 2), -(p.z + 2), .5)
    bow = Worm([(0, 104, 16), (26, 104, 17), (50, 99, 15), (66, 88, 9), (76, 72, 1)], [9, 9.5, 9, 7, .6], up=(0, .2, 1)); thorn = Worm([(0, 92, 24), (0, 106, 31), (0, 119, 22)], [3, 8, .5], up=(0, .3, .95))
    for sg in (1, -1): pc.add(0, cast(lambda p: yoke(p, sg), (-90, 60 if sg > 0 else -124, -2), (90, 124 if sg > 0 else -60, 40), 1300, .55))
    for sg in (1, -1):
        for x in (-1, 1): pc.add(0, nut(4.2, .01, 20, 25.5, 12, CHROME).move((x * 34, sg * 103.4, 0)))
    return pc


# ================================================================== what is built of stone: pointed windows, gables, pinnacles
def lancet(x, y, w, h, n=7):                                     # a window with a pointed top: its middle, its sill, half its width, how high it is. Anticlockwise from the lower left
    r = h - math.sqrt(3) * w; a = np.radians(np.linspace(0, 60, n)); R = [(x - w + 2 * w * math.cos(q), y + r + 2 * w * math.sin(q)) for q in a]; return [(x - w, y), (x + w, y)] + R + [(2 * x - u, v) for u, v in R[-2::-1]]


def rim(P, t, z0, z1, b=.7, mat=CHROME, side=BLACK):             # a frame that follows an outline, t wide
    P = np.asarray(P, float); ring = lambda k, z: np.c_[inset(P, k) if k else P, np.full(len(P), z)]; return loft(np.array([ring(0, z0), ring(0, z1 - b), ring(b, z1), ring(t - b, z1), ring(t, z1 - b), ring(t, z0)]), mats=[side, mat, mat, mat, side])


def side_of(P, a, b):                                            # what of an outline lies to the left of the line from a to b
    P = [A(*q) for q in P]; a, b = A(*a), A(*b); n = A(a[1] - b[1], b[0] - a[0]); o = []
    for p, q in zip(P, P[1:] + P[:1]):
        u, v = float((p - a) @ n), float((q - a) @ n)
        if u >= 0: o.append(tuple(p))
        if (u > 0 > v) or (u < 0 < v): o.append(tuple(p + (q - p) * u / (u - v)))
    return [p for i, p in enumerate(o) if math.dist(p, o[i - 1]) > 1e-3]


def within(P, x0, y0, x1, y1):                                   # and what of it lies in a box
    for a, b in (((x0, y0), (x1, y0)), ((x1, y0), (x1, y1)), ((x1, y1), (x0, y1)), ((x0, y1), (x0, y0))): P = side_of(P, a, b) if len(P) > 2 else []
    return P


def glass(P, cell, z, shades, glow, seed=1, lead=1.5):           # a window of small panes in lead: some burn brighter than others. shades: how many kinds of them, whose lights are glow, glow + 3, glow + 6
    P = [tuple(q) for q in P]; x0, y0 = np.min(P, 0); x1, y1 = np.max(P, 0); nx, ny = max(1, round((x1 - x0) / cell[0])), max(1, round((y1 - y0) / cell[1])); dx, dy = (x1 - x0) / nx, (y1 - y0) / ny; rnd = np.random.RandomState(seed); o = []
    for i in range(nx):
        for j in range(ny):
            q = within(P, x0 + i * dx, y0 + j * dy, x0 + (i + 1) * dx, y0 + (j + 1) * dy)
            if len(q) < 3: continue
            c = np.mean(q, 0); k = len(q); q = np.array(q); V = np.concatenate([np.c_[q, np.full(k, z)], [(*c, z)]]); t = np.arange(k); o.append(Part(V, np.stack([t, (t + 1) % k, np.full(k, k)], 1), LIGHT, glow + 3 * int(rnd.randint(shades))))
    for i in range(1, nx): o.append(plate(box(lead, y1 - y0, .3, 1), [(0, z), (0, z + 1.6), (.5, z + 2.2)], BLACK, cap=BLACK).move((x0 + i * dx, (y0 + y1) / 2, 0)))
    for j in range(1, ny): o.append(plate(box(x1 - x0, lead, .3, 1), [(0, z), (0, z + 1.4), (.5, z + 2.0)], BLACK, cap=BLACK).move(((x0 + x1) / 2, y0 + j * dy, 0)))
    return o


def frame_(P, Q, z0, z1, b=1.0, mat=BLACK, trim=CHROME):         # what lies between two outlines with as many points, one round the other
    P, Q = np.asarray(P, float), np.asarray(Q, float); q = lambda a, k, z: np.c_[inset(a, k) if k else a, np.full(len(a), z)]; return loft(np.array([q(P, 0, z0), q(P, 0, z1 - b), q(P, b, z1), q(Q, -b, z1), q(Q, 0, z1 - b), q(Q, 0, z0)]), mats=[mat, trim, mat, trim, mat])


def pinnacle(x, y0, y1, w, z, crockets=4, mat=BLACK):            # a small tower with a needle on it, and leaves of iron up its edges
    m = y0 + (y1 - y0) * .42; sq = lambda q, y: [(x + a * q, y, z + b * q) for a, b in ((-1, -1), (-1, 1), (1, 1), (1, -1))]; o = [loft(np.array([sq(w, y0), sq(w, m - 2), sq(w * 1.24, m - 1), sq(w * 1.24, m + 1), sq(w * .92, m + 1.6)]), mats=[mat, CHROME, CHROME, mat]), loft(np.array([sq(w * .92, m + 1.4), sq(w * .5, m + (y1 - m) * .46), sq(.2, y1)]), mat, ends=(False, True))]
    for i in range(crockets):
        q = (i + .5) / crockets * .82; y = m + 2 + (y1 - m) * q; u = w * .92 * (1 - q); k = w * .30 * (1 - .5 * q)
        for sg in (-1, 1): o.append(fang((x + sg * u * .8, y - k * .5, z + u * .8), (x + sg * (u + k * 1.9), y + k * 2.7, z + u + k * .6), k * 1.1, (sg * k * .9, -k * .2, 0), 6, 4, edge=.1))
    o.append(gem((w * .42, w * .42, w * .42), (x, y1, z), facing((0, 0, 1)), CHROME, seg=8)); return join(*o)


def gable(x, y, w, h, z0, z1, t=2.2, crockets=3):                # a steep roof's edge over a window, with leaves up its sides and a bud on its tip
    T = [(x - w, y), (x + w, y), (x, y + h)]; o = [rim(T, t, z0, z1, .6)]
    for sg in (-1, 1):
        for i in range(crockets): q = (i + .6) / (crockets + .3); a = A(x + sg * w * (1 - q), y + h * q, (z0 + z1) / 2 + 1); d = unit(A(sg * h, w, 0)); o.append(fang(a - d * .6, a + d * (4.4 - 1.2 * q) + A(0, 2.4, 1), 1.5 - .4 * q, d * .7 - A(0, .8, 0), 6, 4, edge=.1))
    o.append(blade([(x, y + h - 3, z1 - 1), (x, y + h + 3, z1), (x, y + h + 9, z1 - 2)], [1.4, 2.6, .3], .8, (0, 0, 1), 6, CHROME)); return join(*o)


# ================================================================== SPIRE: a tower that grows out of itself, floor by floor
@piece
def spire():
    pc = Piece(170, 310, 70); up = (0, 1, 0); fl = [pc.bone(f'floor {i + 1}', 'move', (0, 0, 0), up, 0, 9) for i in range(4)]
    for a, b in zip(fl, fl[1:]): pc.bones[b]['parent'] = a
    pc.bake = [(.5, None)]
    # the foot, which stands still: a rose window between two buttresses
    foot = block([(-54, -128), (54, -128), (54, -66), (50, -62), (-50, -62), (-54, -66)], 0, 46, 1.2, BLACK, holes=[(circle(28, 21.5) + (0, -95), 9, LIGHT)], step=14); pc.add(0, lit(foot, 0), block(bar(-66, -134, 66, -126), 0, 52, 1.4, GUN, step=18), block(bar(-60, -126.4, 60, -121), 0, 49, 1.1, step=18))
    pc.add(0, turned([(25.4, 45.6), (25.4, 47.6), (24.4, 49), (22.4, 49), (21.4, 47.6), (21.4, 40)], 40, CHROME, loc=(0, -95, 0)), turned([(7.6, 38), (7.6, 44.6), (6.8, 45.6), (5.4, 45.6), (4.8, 44.6), (4.8, 38)], 24, CHROME, loc=(0, -95, 0)))
    for a in range(0, 360, 45): d = A(math.cos(rad(a)), math.sin(rad(a)), 0); pc.add(0, blade([A(0, -95, 42) + d * 6.6, A(0, -95, 44) + d * 14, A(0, -95, 42) + d * 22.4], [1.3, 1.7, 1.2], .9, (0, 0, 1), 5)); e = A(math.cos(rad(a + 22.5)), math.sin(rad(a + 22.5)), 0); pc.add(0, turned([(3.6, 42), (3.6, 44.4), (3.1, 44.9), (2.4, 44.4), (2.4, 42)], 12, CHROME).move(A(0, -95, 0) + e * 17.0))
    for sg in (-1, 1): pc.add(0, pinnacle(sg * 62, -126, -14, 7.4, 26, 5), lit(block(lancet(sg * 39, -118, 7, 44), 40, 47.4, .8, BLACK, holes=[(lancet(sg * 39, -116, 4.6, 39), 1.0, LIGHT)], step=16), 0), pinnacle(sg * 48, -66, -22, 3.6, 36, 3))
    # four floors, each narrower, each behind the one it comes out of
    for i, (w, y0, y1, z, lights, lw) in enumerate(((40, -84, -10, 39, (-20, 0, 20), 7.4), (27.5, -34, 34, 33, (-10.5, 10.5), 7.4), (17, 12, 70, 27, (0,), 8.6))):
        sill, h = y0 + 26 + (2 - i) * 1.5, y1 - y0 - 34; win = [(lancet(x, sill, lw, h * (1 if x == 0 or i else .86)), 6, LIGHT) for x in lights]
        pc.add(fl[i], lit(block([(-w, y0), (w, y0), (w, y1 - 3), (w - 3, y1), (-w + 3, y1), (-w, y1 - 3)], 1, z, 1.1, BLACK, holes=win, step=13), i + 1), block(bar(-w - 3, y1 - 7, w + 3, y1 - 2.6), 1, z + 2.4, 1.0, step=18))
        for (x, (P, _, _)) in zip(lights, win): pc.add(fl[i], rim(np.array(P) * 1.0, 1.1, z - 1, z + 1.5, .45), plate(box(1.3, h * (.70 if x == 0 or i else .6), .3, 1), [(0, z - 5), (0, z - .4), (.3, z)], BLACK, cap=BLACK).move((x, sill + h * (.35 if x == 0 or i else .3), 0)))
        g = (2 * w / len(lights)) / 2 - .8
        for x in lights: pc.add(fl[i], gable(x, y1 - 12, g * .92, 17 + 3 * i, z - 2, z + 3.4, 1.9, 2))
        for sg in (-1, 1): pc.add(fl[i], pinnacle(sg * (w + 1.4), y0 + 18, y1 + 20 - 2 * i, 4.4 - .6 * i, z - 5, 4))
    # the needle, eight-sided, with a light under it and thorns up its edges
    top = fl[3]; oct_ = lambda r, y: [(r * math.sin(rad(a)), y, 14 + r * math.cos(rad(a))) for a in range(202, 562, 45)]
    pc.add(top, loft(np.array([oct_(12.4, 44), oct_(12.4, 66), oct_(14.6, 67.4), oct_(14.6, 70), oct_(12.0, 71)]), mats=[BLACK, CHROME, CHROME, BLACK]), loft(np.array([oct_(12.0, 70.8), oct_(7.6, 92), oct_(3.6, 112), oct_(1.1, 124)]), BLACK, ends=(False, True)), post([(2.0, 121), (3.4, 122.4), (3.4, 124.4), (1.6, 126), (.9, 128)], 0, 14, 14))
    for i in range(6):
        y = 74 + i * 8.0; r = float(np.interp(y, [70.8, 92, 112, 124], [12.0, 7.6, 3.6, 1.1]))
        for sg in (-1, 1): pc.add(top, fang((sg * r * .86, y - 1, 14 + r * .38), (sg * (r + 5.4 - i * .5), y + 6.2 - i * .4, 14 + r * .5), 1.6 - i * .12, (sg * 1.0, -1.2, 0), 7, 5, edge=.15))
    for y, k in ((76, 1.0), (88, .8)): r = float(np.interp(y, [70.8, 92], [12.0, 7.6])); pc.add(top, lit(block(lancet(0, 0, 2.5 * k, 10 * k, 4), 0, 1.4, .4, CHROME, holes=[(lancet(0, .9, 1.7 * k, 7.8 * k, 4), .9, LIGHT)], step=20), 4).move((0, y - 4, 14 + r * .925 + .4), rot((1, 0, 0), -12)))
    pc.add(top, *[blade([(0, 133, 14), (sg * 3.6, 133 + q, 14), (sg * 7, 133 + 2 * q, 14)], [1.1, 1.6, .2], .9, (0, 0, 1), 5, CHROME) for sg, q in ((-1, .3), (1, .3))], blade([(0, 126, 14), (0, 134, 14.4), (0, 144, 14)], [.9, 1.8, .2], .9, (0, 0, 1), 7, CHROME), gem((2.4, 2.4, 2.0), (0, 133, 15.4), glow=4, seg=12))
    return pc


# ================================================================== CHOIR: ten who sing, a mouth for every band
def monk():                                                      # a skull in a hood: what is still, and what hangs. The mouth is lit from inside
    fold = [Worm(p, r, up=(.5, .3, .8)) for p, r in (([(7, 34, 38), (19, 23, 38), (27, 6, 32), (30, -14, 24), (36, -34, 12)], [1, 3.0, 3.4, 3.4, .5]), ([(4, 41, 24), (20, 31, 22), (31, 10, 16), (36, -14, 10)], [1, 2.6, 2.6, .5]))]; peak = Worm([(0, 27, 45), (0, 37, 41), (0, 44, 28), (0, 44, 10)], [1.5, 5.0, 6.0, 5], up=(0, .6, .8))
    def hood(p):
        q = p.both(.5); d = egg(q.to((0, 2, 12)), 29, 38, 32); d = smin(d, peak(q, lambda u, v, t, r: ridge(u, v, r, r * .8)), 7); d = smin(d, egg(q.to((0, -44, 6)), 43, 20, 24), 12)
        for f in fold: d = smin(d, f(q, lambda u, v, t, r: ridge(u, v, r, r * .7)), 2.4)
        open_ = smin(egg(q.to((0, -4, 40)), 19.5, 24, 34), egg(q.to((0, 14, 44)), 11, 20, 30), 5); return smax(smax(cut(d, open_, .8), -(p.y + F4(48)), .4), -(p.z + 2), .5)
    cheek = Worm([(5, -3.5, 38.5), (11, -2.5, 35), (16, 2, 26), (17, 6, 16)], [1.4, 3.0, 2.8, 1], up=(.4, .2, .9)); brow = Worm([(1, 6.5, 40.5), (6.5, 9.8, 39.5), (12.5, 9.5, 34), (17, 4, 25)], [1.2, 2.6, 2.6, .8], up=(.2, .5, .85))
    holes_ = lambda p: np.minimum(egg(p.both(0).to((7.2, 3.2, 40), rot((0, 0, 1), -14)), 5.0, 4.5, 11), egg(p.both(0).to((1.5, -4.6, 41), rot((0, 0, 1), -16)), 1.6, 3.4, 7)) + F4(0) * p.x
    def skull(p):
        q = p.both(.3); d = egg(q.to((0, 9, 18)), 18, 20, 21); d = smin(d, egg(q.to((0, -5, 27)), 10.6, 9.6, 12), 6); d = smin(d, cheek(q, lambda u, v, t, r: ridge(u, v, r, r * .7)), 2.4); d = cut(d, egg(q.to((7.2, 3.2, 40), rot((0, 0, 1), -14)), 5.0, 4.5, 11), .9); d = smin(d, brow(q, lambda u, v, t, r: ridge(u, v, r, r * .6)), 1.4)
        d = cut(d, egg(q.to((1.5, -4.6, 41), rot((0, 0, 1), -16)), 1.6, 3.4, 7), .6); d = cut(d, egg(q.to((0, -22, 24)), 8.0, 13, 14.4), 1.2); return cut(d, egg(q.to((17, -9, 30)), 6.5, 9, 14), 3)
    still = [cast(hood, (-46, -49, -2), (46, 48, 48), 640, .8, both=True, trim=CHROME, bevel=.75), cast(skull, (-20, -18, 4), (20, 32, 46), 760, .5, both=True, mat=lambda Q: np.where(measure(holes_, Q) < .55, RUBBER, STEEL), bevel=.25)]
    still += [twin(fang((1.5 + 2.7 * i, -11.6 + i * .3, 38.0 - i * 1.5), (1.4 + 2.6 * i, -16.4 + i * .7, 38.6 - i * 1.7), 1.45, (0, 0, .3), 6, 3, blunt=.45, edge=.1)) for i in range(3)]
    side = Worm([(15.6, -3, 14), (14.6, -13, 20), (9.6, -23, 31), (4, -27.5, 36.5), (0, -28.4, 37.6)], [3.4, 3.8, 3.4, 3.6, 3.8], up=(0, .6, .8)); jaw = [cast(lambda p: side(p.both(.4), lambda u, v, t, r: oval(u, v, r * .7, r)), (-20, -34, 8), (20, 2, 44), 280, .55, both=True, mat=STEEL, bevel=.25)]
    jaw += [twin(fang((1.5 + 2.6 * i, -25.6 + i * 1.5, 36.6 - i * 2.0), (1.5 + 2.6 * i, -20.8 + i * 1.3, 37.4 - i * 1.8), 1.35, (0, 0, .2), 6, 3, blunt=.45, edge=.1)) for i in range(3)]
    return join(*still), join(*jaw), gem((11.5, 13, 3), (0, -15, 13), seg=16)


@piece
def choir():
    pc = Piece(232, 236, 80); still, jaw, throat = monk(); k, n = .80, 0; pc.bake = [(.35, None)]
    for row, (many, y, z) in enumerate(((4, -76, 20), (3, -25, 13), (2, 26, 6), (1, 77, 0))):
        for j in range(many):
            x = (j - (many - 1) / 2) * 56; R = rot((0, 0, 1), -x * .05 + (3, -2, 2, -3)[(j + row) % 4] * (many > 1)) @ rot((0, 1, 0), x * .10); o = A(x, y, z); place = lambda p: p.copy().move(o, R, k); b = pc.bone(f'jaw {n + 1}', 'turn', o + R @ (A(0, -5, 15) * k), R @ A(1, 0, 0), -11, 22)
            pc.add(0, place(still), lit(place(throat), n)); pc.add(b, place(jaw)); n += 1
    pc.add(0, block([(-116, -120), (116, -120), (116, -112), (112, -108), (-112, -108), (-116, -112)], 0, 44, 1.3, GUN, step=20), plate(box(206, 1.6, .5, 1), [(0, 43.8), (0, 44.8), (.4, 45.1)], CHROME, cap=CHROME).move((0, -114, 0)))          # what they stand on
    return pc


# ================================================================== TRIPTYCH: three panels of an altar. A window that burns as high as its band is loud, and a blade that comes down as hard as it is pressed
@piece
def triptych():
    pc = Piece(226, 200, 80); names = ('left', 'middle', 'right'); at_ = (A(-48, 0, 8), A(0, 0, 0), A(48, 0, 8)); turn = (rot((0, 1, 0), 17), None, rot((0, 1, 0), -17)); size = ((27, 118), (40, 152), (27, 118)); foot = -66
    light = [pc.bone(f'{n} window', 'scale', (0, foot + 8.4, 0), (0, 1, 0), .04, 1) for n in names]; fall = [pc.bone(f'{n} blade', 'move', (0, 0, 0), (0, -1, 0), 0, 58 if n == 'middle' else 44) for n in names]
    for i, (w, h) in enumerate(size):
        cx = (-w - 1.5, 0, w + 1.5)[i]; z1 = 40 if i == 1 else 32; o, R = at_[i], turn[i]; place = lambda p: p.move(o, R); outer, win = lancet(cx, foot, w, h, 9), lancet(cx, foot + 8, w - 7.4, h - 20, 9)
        pc.add(0, place(block(outer, 0, z1, 1.5, BLACK, holes=[(win, z1 - 4, RUBBER)], step=13)), place(rim(np.array(lancet(cx, foot + 6.6, w - 6.0, h - 17.2, 9)), 1.7, z1 - .6, z1 + 2.2, .7)))
        q = glass(lancet(cx, foot + 8.4, w - 7.6, h - 20.6, 9), (11.4, 12.4), 6, 3, i, 4 + i); pc.add(light[i], *[place(p) for p in q if (p.mat == LIGHT).all()]); pc.add(0, *[place(p) for p in q if not (p.mat == LIGHT).all()])
        # the blade hangs over the window on a bar, as pointed as the window is, and shows as much of itself as it is down
        e, top = w - 5.4, foot + h - (62 if i == 1 else 46); edge = side_of(lancet(cx, foot, e, h - 11, 9), (cx - e, top), (cx + e, top + (13 if i == 1 else 9))); m = top + (29 if i == 1 else 21); band_ = within(edge, cx - e, m, cx + e, m + 8)
        pc.add(fall[i], place(block(edge, 18, 22.6, 2.6, GUN, step=12)), place(block(band_, 17, 25, 1.1, step=14)), *[place(nut(2.1, .01, 24.6, 27.2, 10).move((cx + x, m + 4, 0))) for x in (-e * .5, 0, e * .5)], *[place(blade([(cx, m + 9, 22.4), (cx, m + 14, 23.4), (cx, foot + h - 15, 22.4)], [1.4, 2.6, .3], .7, (0, 0, 1), 6, CHROME))])
        # its roof: leaves up both sides, a cross of thorns on the tip
        r = 2 * w; ys = foot + h - math.sqrt(3) * w; n = 6 if i == 1 else 5
        for sg in (-1, 1):
            for j in range(n): a = rad(4 + 50 * (j + .4) / n); q = A(cx + sg * (-w + r * math.cos(a)), ys + r * math.sin(a), z1 * .72); d = A(sg * math.cos(a), math.sin(a), 0); pc.add(0, place(fang(q - d * 1.2, q + d * 5.2 + A(0, 3.6, 1.5), 2.3, d * 1.0 - A(0, 1.4, 0), 7, 5, edge=.12)))
        y = foot + h; k = 1.0 if i == 1 else .8; pc.add(0, place(post([(3.6 * k, y - 5), (3.6 * k, y - 1), (4.6 * k, y), (4.6 * k, y + 2), (2.4 * k, y + 3.4)], cx, z1 * .6, 14)), place(blade([(cx, y + 2, z1 * .6), (cx, y + 11 * k, z1 * .6 + .6), (cx, y + 23 * k, z1 * .6)], [1.2, 2.7 * k, .2], .9, (0, 0, 1), 7, CHROME)), *[place(blade([(cx, y + 10.5 * k, z1 * .6), (cx + sg * 4.6 * k, y + 10.9 * k, z1 * .6), (cx + sg * 8.6 * k, y + 12.4 * k, z1 * .6)], [1.2, 2.0 * k, .2], .9, (0, 0, 1), 5, CHROME)) for sg in (-1, 1)])
    for x, y1, w, z in ((-46, 60, 4.8, 30), (46, 60, 4.8, 30), (-103, 26, 4.2, 38), (103, 26, 4.2, 38)): pc.add(0, pinnacle(x, foot - 4, y1, w, z, 4))
    # what it stands on
    pc.add(0, block([(-112, -90), (112, -90), (112, -76), (108, -72), (-108, -72), (-112, -76)], 0, 52, 1.4, GUN, step=18), block(bar(-108, -73, 108, -65), 0, 48, 1.2, step=18), plate(box(150, 1.6, .5, 1), [(0, 51.8), (0, 52.8), (.4, 53.1)], CHROME, cap=CHROME).move((0, -84, 0)), *[nut(3.2, .01, 50, 55, 12).move((x, -81, 0)) for x in (-100, 100)])
    return pc


# ================================================================== CATACOMB: a door in a wall of skulls, and behind it one arch after another
def arch(w, y0, ys, n=11, half=False):                           # an opening with a round top: half its width, its sill, where the round begins. half: only its right side
    a = np.radians(np.linspace(0, 90 if half else 180, n if half else 2 * n - 1)); R = [(w * math.cos(q), ys + w * math.sin(q)) for q in a]; return ([(.7, y0), (w, y0)] + R[:-1] + [(.7, ys + w)]) if half else [(-w, y0), (w, y0)] + R


def dead():                                                      # one of those in the wall
    cheek = Worm([(5, -3.5, 26.5), (11, -2.5, 23), (16, 2, 14), (17, 6, 4)], [1.4, 3.2, 3.0, 1], up=(.4, .2, .9)); brow = Worm([(1, 6.5, 28.5), (6.5, 9.8, 27.5), (12.5, 9.5, 22), (17, 4, 13)], [1.2, 2.8, 2.8, .8], up=(.2, .5, .85)); chin = Worm([(14.6, -6, 6), (13, -14, 12), (8, -20, 19), (0, -22, 23)], [3, 3.6, 3.8, 4.2], up=(0, .6, .8))
    hollow = lambda p: np.minimum(egg(p.both(0).to((7.4, 3.0, 28), rot((0, 0, 1), -14)), 5.4, 5.0, 12), egg(p.both(0).to((1.6, -5.0, 29), rot((0, 0, 1), -16)), 1.8, 3.8, 8)) + F4(0) * p.x
    def f(p):
        q = p.both(.3); d = egg(q.to((0, 10, 6)), 19, 19, 21); d = smin(d, egg(q.to((0, -6, 14)), 10.6, 10, 12.6), 6); d = smin(d, cheek(q, lambda u, v, t, r: ridge(u, v, r, r * .7)), 2.4); d = smin(d, chin(q, lambda u, v, t, r: oval(u, v, r, r)), 1.6); d = cut(d, hollow(p), .8); d = smin(d, brow(q, lambda u, v, t, r: ridge(u, v, r, r * .6)), 1.4); return smax(cut(d, egg(q.to((17, -8, 18)), 6, 8, 13), 3), -(p.z + 2), .5)
    k = cast(f, (-22, -30, -2), (22, 32, 34), 520, .6, both=True, mat=lambda Q: np.where(measure(hollow, Q) < .6, RUBBER, STEEL), bevel=.25); teeth = [twin(fang((1.5 + 2.7 * i, -11.4 + i * .3, 26.4 - i * 1.5), (1.45 + 2.6 * i, -18.6 + i * .8, 26.6 - i * 1.7), 1.5, (0, 0, .5), 6, 3, blunt=.6, edge=.1)) for i in range(3)]; return join(k, *teeth)


@piece
def catacomb():
    pc = Piece(200, 250, 110); W, sill, ys = 50, -98, 0; doors = [pc.bone(n, 'turn', (sg * (W + 1), 0, 52), (0, sg, 0), 0, 78) for n, sg in (('left door', -1), ('right door', 1))]; pc.bake = [({1: .72, 2: .72}, None)]
    # the wall, with a niche for every skull, and two bright lines round it
    wall = [(-94, sill), (94, sill)] + arch(94, sill, ys, 13)[2:]; pc.add(0, block(wall, 0, 34, 1.6, BLACK, holes=[(arch(W, sill + 1.8, ys), 32, RUBBER)], step=13)); line_ = lambda w, t, z0, z1: rim(np.array(arch(w, sill + (1.0 if w < 80 else 0), ys, 15)), t, z0, z1, .9); pc.add(0, line_(94.6, 3.4, 30, 38.5), line_(W + 5.4, 5.6, 30, 53, ))
    skull = dead(); r = 72.6
    for j in range(9): a = 180 * (j + .18) / 8.36; c = A(r * math.cos(rad(a)), ys + r * math.sin(rad(a)), 32.5); pc.add(0, skull.copy().move(c, rot((0, 0, 1), (a - 90) * .62 + (3, -4, 2)[j % 3]) @ rot((0, 1, 0), (90 - a) * .12), .68))
    for sg in (-1, 1):
        for j in range(3): pc.add(0, skull.copy().move((sg * r, -21 - j * 28.5, 32.5), rot((0, 0, 1), sg * (4, -5, 3)[j]) @ rot((0, 1, 0), sg * 9), .68))
    knuckle = [(2.0, -11), (3.1, -11.6), (3.4, -10.2), (2.0, -8.4), (1.5, -6), (1.4, 0), (1.5, 6), (2.0, 8.4), (3.4, 10.2), (3.1, 11.6), (2.0, 11)]; bone_ = lambda c, R, k=1.0: turned(knuckle, 10, STEEL).move(c, R, k)
    for sg in (-1, 1):
        for j in range(3): pc.add(0, *[bone_((sg * r + x, -35.2 - j * 28.5, 35 + z), LYING, .92) for x, z in ((-9, 0), (9, 1.4))])
    # one arch behind the other, a line of light under each, and at the end nothing but light
    for i, (w, z) in enumerate(((43, 40), (36, 30), (29.5, 21), (23.5, 13))):
        big = W + .5 if i == 0 else (43, 36, 29.5)[i - 1] + .5; y = sill + 2 + i * 3.4; pc.add(0, block(arch(big, y - 3.4, ys - i * 1.5, 9), z - 14 if i < 3 else 0, z, 1.1, (BLACK, GUN)[i % 2], holes=[(arch(w, y, ys - i * 1.5 - 1.5, 9), 13.6 if i < 3 else 10, RUBBER)], step=16) if i == 3 else frame_(arch(big, y - 3.4, ys - i * 1.5, 9), arch(w, y, ys - i * 1.5 - 1.5, 9), z - 11, z, 1.0, (BLACK, GUN)[i % 2]), lit(rim(np.array(arch(w - .2, y + .2, ys - i * 1.5 - 1.5, 9)), 1.7, z - 12, z - 5, .5, LIGHT, LIGHT), i + 1))
    pc.add(0, sheet(arch(22.6, sill + 13, ys - 6, 9), z=lambda x, y: 0 * x + 4.6, mat=LIGHT, glow=0))
    # the doors: iron, with bands across and studs, and a ring to pull
    leaf = arch(W - 1.4, sill + 3, ys, 9, True); parts = [block(within(leaf, x0, sill, x1, 99), 46, 53, 1.3, BLACK, step=12) for x0, x1 in ((.6, 16.2), (16.4, 32.4), (32.6, 60))]
    for y in (-78, -36, 6): parts += [blade([(W - 1, y, 53.4), (W - 14, y, 54), (12, y, 54), (4.5, y, 53.4)], [3.2, 3.2, 3.4, .3], .45, (0, 0, 1), 9, STEEL)] + [gem((1.5, 1.5, 1.3), (x, y, 54.6), None, CHROME, seg=8) for x in (42, 31, 20)] + [post([(3.4, y - 6), (4.2, y - 6), (4.6, y - 5), (4.6, y + 5), (4.2, y + 6), (3.4, y + 6)], W + 1, 52, 14)]
    parts += [turned([(3.4, 52.8), (3.4, 54.4), (2.4, 56), (.01, 56.2)], 12, CHROME, loc=(8, -14, 0)), turned([(q, 55.4 + v) for q, v in ((5.0, 0), (5.5, 1.1), (6.6, 1.1), (7.1, 0), (6.6, -1.1), (5.5, -1.1), (5.0, 0))], 20, CHROME, loc=(8, -20, 0))]; door = join(*parts); pc.add(doors[1], door); pc.add(doors[0], door.flip())
    pc.add(0, block([(-98, -120), (98, -120), (98, -110), (-98, -110)], 0, 62, 1.4, GUN, step=18), block([(-96, -110.6), (96, -110.6), (96, sill + 1), (-96, sill + 1)], 0, 54, 1.4, step=18), post([(4.6, 92), (4.6, 97), (5.8, 98.4), (5.8, 101), (2.8, 102.6)], 0, 22, 14), blade([(0, 100, 22), (0, 111, 22.6), (0, 127, 22)], [1.4, 3.0, .2], .9, (0, 0, 1), 7, CHROME), *[blade([(0, 111, 22), (sg * 5.4, 111.4, 22), (sg * 10, 113.4, 22)], [1.3, 2.2, .2], .9, (0, 0, 1), 5, CHROME) for sg in (-1, 1)])
    robe = Worm([(0, sill + 10, 9), (0, sill + 34, 9), (0, sill + 56, 9)], [12.6, 9.6, 7.0], up=(0, 0, 1)); cowl = Worm([(0, sill + 58, 14), (0, sill + 76, 12), (1.5, sill + 82, 7)], [6.4, 4.4, .4], up=(0, .3, .95))
    def who(p): d = robe(p, lambda u, v, t, r: oval(u, v, r, r * .55)); d = smin(d, egg(p.to((0, sill + 66, 9)), 7.6, 10, 7), 4); d = smin(d, cowl(p, lambda u, v, t, r: ridge(u, v, r, r * .7)), 3); d = cut(d, egg(p.to((0, sill + 65, 18)), 4.2, 6.6, 7), .6); return smax(smax(d, F4(sill + 12) - p.y, .4), -(p.z - 5), .4)
    pc.add(0, cast(who, (-16, sill + 8, 3), (16, sill + 86, 24), 420, .5))
    return pc


if __name__ == '__main__':
    a = sys.argv[sys.argv.index('--') + 1:]; path = a[0]; only = a[a.index('--only') + 1].split(',') if '--only' in a else list(MAKE); out = a[a.index('--look') + 1] if '--look' in a else None; fresh(); have = load(path) if os.path.exists(path) and '--only' in a else {}
    if '--keep' not in a:
        for n in only: have[n] = build(n)
        save(path, have)
    if out: look(path, out, only)
