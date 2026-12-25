# Animals: WOLF, RAM and RAVEN skulls, a COBRA of bone, and heads with their flesh on: BAT, LION, HORNET. Skulls are carved with the nose along Z, then tilted
from shop import *

UP, FORE = (0, 1, 0), (0, 0, 1)
flat = lambda a, b: (lambda u, v, t, r: B.oval(u, v, r * a, r * b))


def tip(objs, deg, at=(0, 0, 0), turn=0.0, k=1.0):                    # the whole figure tilted forward
    R = Matrix.Translation(at) @ Matrix.Rotation(math.radians(turn), 4, 'Y') @ Matrix.Rotation(math.radians(deg), 4, 'X') @ Matrix.Scale(k, 4)
    for o in objs: o.matrix_world = R @ o.matrix_world
    return objs


def jawed(o, deg, at): o.matrix_world = Matrix.Translation(at) @ Matrix.Rotation(math.radians(deg), 4, 'X') @ Matrix.Translation(-Vector(at)); return o


def carnassial(l, way):                                             # the cheek teeth of what eats meat: a high point with a lower one on either side. way: -1 hangs down
    T = []
    for (x, y, z), w, h, n in l:
        for dz, k, r in ((0, 1.0, .60), (-.60, .54, .40), (.60, .46, .38)): b = V3(x, y - way * h * .28, z + dz * n); t = V3(x, y + way * h * k, z + dz * n * 1.12 - .14 * n); T.append((B.Worm([tuple(b), tuple(b * .6 + t * .4), tuple(b * .25 + t * .75), tuple(t)], [n * r, n * r * .84, n * r * .42, .16], up=FORE, n=16), w / (n * .60)))
    return lambda q, d: union(d, *[(W(q, (lambda k: lambda u, v, t, r: B.oval(u, v, r * k, r))(k)), .9) for W, k in T])


@piece
def wolf(M):
    muz = B.Worm([(0, 13, -22), (0, 10, 8), (0, 4.5, 40), (0, 0, 70), (0, -2, 84)], [21, 16.5, 12.6, 10.8, 7.5], up=UP); crest = B.Worm([(0, 14, -84), (0, 27, -78), (0, 35, -62), (0, 33, -40), (0, 25, -16)], [.4, 3.0, 4.6, 3.8, 1.4], up=UP); post = B.Worm([(8, 23, -10), (18, 24.5, -11), (27, 18.5, -13)], [6.4, 5.0, 1.0], up=UP)
    zyg = B.Worm([(12, -1, 22), (25, -1, 9), (36.5, 1.5, -9), (41, 4, -28), (36.5, 6, -46), (24, 8, -58)], [6, 6.8, 5.8, 5.2, 5.4, 5.6], up=UP); root = B.Worm([(9, -5, 72), (10, 4, 61), (9.4, 8.5, 48)], [4.6, 4.0, 1.0]); ridge_ = B.Worm([(0, 27, -14), (0, 22, 16), (0, 14.5, 46), (0, 10, 72)], [3.2, 2.2, 2.0, 1.4], up=UP); lac = B.Worm([(13, 20, -6), (13.5, 16, 8), (12.5, 8, 22)], [3.4, 3.2, 1.0]); gum = B.Worm([(8.6, -2.5, 74), (11.6, -3.2, 58), (12.6, -3.4, 45), (13.8, -3.2, 32), (17.0, -2.4, 16.5), (19.6, -1.0, 2)], [4.6, 5.0, 5.2, 5.6, 6.2, 5.4], up=UP); gum2 = B.Worm([(11.0, -10.5, 60), (12.4, -11.0, 45), (14.2, -11.0, 32), (17.0, -12, 16.5), (20.5, -12, 2)], [3.4, 3.8, 4.2, 4.8, 4.6], up=UP)
    can = fang((9.4, -5, 70.5), (12.2, -33, 74.5), 4.9, (1.4, 0, 4.4)); inc = [fang((x, -8.5, z), (x * 1.04, -16.5 + abs(x) * .3, z + 1.6), 1.9, (0, 0, .8)) for x, z in ((1.9, 84.5), (5.4, 82.0))]; cheek = carnassial([((12.4, -7.0, 57.5), 2.0, 7.5, 5.2), ((13.0, -7.4, 45), 2.3, 9.5, 6.4), ((14.2, -7.6, 31.5), 2.6, 11.5, 7.2), ((17.4, -7.2, 15.5), 3.2, 14.0, 9.2), ((19.6, -5.4, 1), 3.4, 7.0, 5.4)], -1)
    def f(p):
        q = p.both(.4); d = B.egg(q.to((0, 13, -42)), 23.5, 21, 32); d = B.smin(d, muz(q, oval(.94)), 10); d = B.smin(d, crest(q, flat(.42, 1.3)), 6); d = B.smin(d, B.egg(q.to((0, 21, -9)), 18, 9.5, 15), 7); d = B.smin(d, post(q), 5)
        d = B.cut(d, B.egg(q.to((27, 12, -31)), 12.5, 19, 17.5), 6); d = B.smin(d, zyg(q, flat(.62, 1.16)), 4.5); d = B.cut(d, B.egg(q.to((21.5, 11.5, 1), B.facing((.70, .42, .62))), 9.8, 10.4, 15), 2.6); d = B.smin(d, lac(q), 3); d = B.smin(d, gum(q), 6); d = B.smin(d, root(q), 3.5); d = B.smin(d, ridge_(q), 3)
        d = B.cut(d, B.egg(q.to((3.4, 4.0, 86)), 4.4, 6.6, 15), 2.0); d = B.smin(d, B.brick(q.to((0, 3, 74)), .5, 6, 9, .3), .8); d = B.cut(d, B.egg(q.to((14, .5, 34)), 3.6, 2.6, 4.6), 1.4); d = B.cut(d, B.rod(q, (0, 24, -20), (0, 9.5, 78), .8), 1.6)
        d = B.smin(d, can(q), 1.2)
        for w in inc: d = B.smin(d, w(q), .8)
        return cheek(q, d)
    a = carve('Wolf Skull', f, (-50, -36, -96), (50, 44, 96), M['satin'], .6)
    body = B.Worm([(33, -1, -44), (30.5, -11, -31), (23.5, -18, -8), (16, -17, 24), (11, -14.5, 54), (6.4, -13, 71), (0, -12.5, 77)], [4.4, 8.6, 9.0, 7.6, 6.8, 6.2, 5.8], up=UP); cor = B.Worm([(29.5, -8, -25), (31, 8, -33), (32, 24, -40)], [9.4, 7.4, 1.6], up=FORE); ang = B.Worm([(31, -10, -38), (32, -15, -47), (32, -17, -55)], [4.4, 3.0, .3]); low = fang((7.8, -9, 69), (10.4, 15, 74), 4.4, (1.6, 0, 3.0)); li = [fang((x, -8, z), (x * 1.04, 0, z + 1.4), 1.6) for x, z in ((1.7, 79), (4.8, 77))]; lc = carnassial([((11.0, -8, 57.5), 1.9, 7.5, 5.0), ((12.2, -8, 45), 2.2, 9.5, 6.2), ((14.0, -8, 32), 2.5, 11.0, 7.0), ((16.8, -9, 16), 3.0, 14.0, 9.0), ((20, -10, 1), 3.0, 8.0, 5.4)], 1)
    def g(p):
        q = p.both(.4); d = body(q, flat(.52, 1.0)); d = B.smin(d, cor(q, flat(.30, 1.0)), 5); d = B.smin(d, ang(q), 3); d = B.smin(d, gum2(q), 4); d = B.smin(d, B.rod(q, (27, -1, -45), (38, -1, -45), 3.4), 3); d = B.smin(d, low(q), 1.2)
        for w in li: d = B.smin(d, w(q), .8)
        d = lc(q, d); return B.cut(d, B.egg(q.to((15.5, -18, 36)), 3, 1.8, 2.4), .8)
    b = jawed(carve('Wolf Jaw', g, (-46, -36, -62), (46, 32, 92), M['satin'], .6), 29, (0, -1, -45)); eyes = [globe('Wolf Eye', (x * 14.5, 11, -3), 4.4, M['red'], 32) for x in (-1, 1)]; return tip([a, b, *eyes], 22)


@piece
def ram(M):
    muz = B.Worm([(0, 17, -16), (0, 13, 14), (0, 5, 46), (0, -5, 76), (0, -9, 90)], [23, 18, 13, 9.4, 6.2], up=UP); nb = B.Worm([(3.2, 18, 20), (3.3, 12.5, 46), (3.0, 4.5, 68), (1.9, -1.5, 84)], [6.2, 5.0, 3.8, .7], up=UP); pre = B.Worm([(8, -7, 56), (6.6, -13, 80), (5.4, -16.5, 98), (2.4, -17, 105)], [4.8, 3.6, 3.0, 1.8], up=UP); zyg = B.Worm([(14, 0, 22), (24, 2, 5), (28, 6, -14), (23, 9, -34)], [6, 5.0, 4.2, 4.2], up=UP); gum = B.Worm([(10.4, -3, 50), (12.4, -3.6, 34), (14.6, -3.2, 18), (16.6, -2, 0)], [4.4, 5.0, 5.4, 5.0], up=UP); look = B.facing((.92, .12, .36)); eye = V3(24.5, 14.5, -5); crack = B.Worm([(2, 40, -12), (4, 34, 2), (1.5, 27, 12), (5, 22, 24)], [.9, .8, .6, .12])
    def f(p):
        q = p.both(.4); d = B.egg(q.to((0, 12, -38)), 22, 20, 25); d = B.smin(d, B.egg(q.to((0, 23, -18)), 25.5, 15, 20), 9); d = B.smin(d, muz(q, flat(.92, 1.0)), 10); d = B.smin(d, zyg(q, flat(.7, 1.1)), 5); d = B.smin(d, nb(q, flat(.8, .7)), 3)
        d = B.cut(d, B.egg(q.to(eye, look), 10.6, 10.6, 15), 2.0); d = B.smin(d, B.hoop(q.to(eye + look[:, 2] * 1.5, look), 11.4, 2.6, 1.2), 3.0); d = B.cut(d, B.egg(q.to((0, -4.5, 84), B.rot((1, 0, 0), 17)), 6.0, 5.6, 27), 1.8); d = B.smin(d, pre(q, flat(.8, 1)), 2.4); d = B.cut(d, B.egg(q.to((15, 1, 40)), 3.4, 2.4, 5), 1.4); d = B.cut(d, B.rod(q, (0, 38, -16), (0, 9, 60), .7), 1.6); d = B.smin(d, B.egg(q.to((15.5, 35, -24)), 13, 12, 13), 6)
        d = B.smin(d, gum(q), 6)
        for k in range(6): z = 46 - k * 9.0; w = 11.4 + k * 1.15; d = B.smin(d, B.egg(q.to((w, -9.5 + k * .55, z)), 3.2, 7.2, 4.8), 1.2)
        return B.cut(d, crack(p), .7)
    a = carve('Ram Skull', f, (-46, -32, -68), (46, 50, 110), M['iron'], .6); pts = ((13, 36, -24), (27, 49, -36), (52, 50, -50), (79, 32, -50), (90, 2, -34), (80, -24, -8), (60, -32, 14), (47, -20, 32), (50, -2, 44)); hn = G.horns(M['black'], pts, (14, 15, 15, 13.6, 11.6, 9.0, 6.4, 3.6, .3), 40, .15); eyes = [globe('Ram Eye', (x * 18, 13, -6), 4.6, M['red'], 32) for x in (-1, 1)]; return tip([a, hn, *eyes], 50)


@piece
def raven(M):
    top = B.Worm([(0, 10, -12), (0, 10.5, 18), (0, 7, 54), (0, -3, 88), (0, -16, 108)], [16, 14, 10.6, 6.0, .3], up=UP); jug = B.Worm([(18, -7, -24), (17, -7.5, -4), (11.5, -4, 18)], [3.0, 1.9, 2.4], up=UP); look = B.facing((.90, .12, .42)); eye = V3(17.5, 12.5, -10)
    def f(p):
        q = p.both(.4); d = B.egg(q.to((0, 10, -32)), 22, 20.5, 24); d = B.smin(d, B.egg(q.to((0, 21, -14)), 15, 9, 16), 7); d = B.smin(d, top(q, lambda u, v, t, r: B.smax(B.oval(u, v, r * .74, r * 1.02), -(v + r * .62), 1.6)), 7); d = B.cut(d, B.egg(q.to(eye, look), 12.6, 12.6, 17), 1.8); d = B.smin(d, B.hoop(q.to(eye + look[:, 2] * 2, look), 13.2, 1.8, 1.2), 2.6); d = B.cut(d, B.egg(q.to((8.5, 9.5, 24), B.rot((0, 1, 0), 14)), 4.6, 3.6, 10.5), 1.4); d = B.smin(d, jug(q), 2.0); d = B.cut(d, B.rod(q, (13, -.5, 18), (3.0, -9, 92), .6), 1.4); return B.smin(d, B.egg(q.to((18, -7, -25)), 4.4, 6.5, 5), 3)
    a = carve('Raven Skull', f, (-32, -28, -62), (32, 40, 114), M['black'], .55); lowb = B.Worm([(16.5, -12, -26), (13, -12.5, 0), (8, -11, 30), (3.5, -11, 58), (0, -13, 82), (0, -16.5, 95)], [4.6, 5.0, 4.8, 4.6, 3.6, .3], up=UP)
    b = jawed(carve('Raven Bill', lambda p: lowb(p.both(1.4), flat(.72, 1.0)), (-26, -28, -36), (26, 0, 100), M['black'], .55), 15, (0, -12, -26)); out = [a, b]
    for x in (-1, 1):
        for prof, m in (([(6.8, 0), (7.4, 1.8), (9.6, 2.6), (11.4, 1.4), (11.8, -1)], M['mirror']),): o = lathe('Raven Eye Ring', prof, m, 72); z = Vector((x * look[0, 2], look[1, 2], look[2, 2])); o.matrix_world = Matrix.Translation((x * (eye[0] - 2.5), eye[1] - .5, eye[2] - 1.5)) @ z.to_track_quat('Z', 'Y').to_matrix().to_4x4(); out.append(o)
        out.append(globe('Raven Eye', (x * (eye[0] - 6.5), eye[1] - .8, eye[2] - 3.6), 7.2, M['red'], 48))
    R = random.Random(9); I = Pile(.6)                                # a ruff of iron feathers
    for ring, (n, r0, L, z0, lift) in enumerate(((22, 15, 47, -30, .50), (25, 17, 66, -40, .22), (28, 17, 84, -50, .02))):
        for i in range(n):
            a_ = math.radians(-62 + 304 * (i + .5 * (ring % 2)) / (n - 1)); c, s = math.cos(a_), math.sin(a_); l = L * R.uniform(.86, 1.1) * (1 - .22 * max(0, -s)); at = (r0 * c, 8 + r0 * s, z0); I.worm([at, (c * (r0 + l * .36), 8 + s * (r0 + l * .36), z0 + l * lift * .30 - 2), (c * (r0 + l * .72) - s * l * .03, 8 + s * (r0 + l * .72) + c * l * .03, z0 + l * lift * .38 - 5), (c * (r0 + l) - s * l * .10, 8 + s * (r0 + l) + c * l * .10, z0 + l * lift * .32 - 13)], [3.4, 5.6, 4.4, .15], spine_(1.0, .42, .12), up=(0, 0, 1), n=26)
    out.append(carve('Raven Ruff', I, (-108, -96, -76), (108, 114, 16), M['dark'], .6)); return tip(out, 16)


@piece
def cobra(M):                                                       # all of it bone: ribs spread into a hood, and jaws that open until they are out of joint
    h1 = B.Worm([(0, 8, -28), (0, 11, -10), (0, 9, 10), (0, 4, 26)], [11.5, 13.5, 11.5, 6.5], up=UP); max_ = B.Worm([(3, 1, 30), (12, .5, 18), (18, -1, -2), (22, -4, -26), (23, -9, -42)], [3.4, 4.4, 4.0, 3.4, 3.0], up=UP); pal = B.Worm([(5, -2, 20), (8, -4, 0), (12, -6, -22)], [2.4, 2.4, 1.8]); horn_ = B.Worm([(9, 17, 6), (13, 25, 3), (15, 35, -5)], [4.4, 3.2, .2]); fg = fang((9.0, 0, 23.5), (10.4, -27, 17), 2.9, (.8, 0, 7.5)); fg2 = fang((6.0, 0, 24.5), (6.2, -13, 21), 1.8, (0, 0, 3.4)); need = [fang((8 + k * .9, -4, 10 - k * 7), (8.6 + k, -11.5, 7 - k * 7), 1.5, (0, 0, 1.4)) for k in range(4)]
    def f(p):
        q = p.both(.4); d = h1(q, flat(1.0, .78)); d = B.smin(d, max_(q, flat(.8, 1.1)), 3); d = B.smin(d, pal(q), 2.4); d = B.cut(d, B.egg(q.to((13, 12.5, 2), B.facing((.80, .22, .56))), 7.0, 6.6, 10), 1.8); d = B.smin(d, B.hoop(q.to((12.6, 12.8, 2.6), B.facing((.80, .22, .56))), 7.6, 1.7, 1.2), 1.8); d = B.smin(d, horn_(q), 2.6); d = B.cut(d, B.egg(q.to((4.6, 7.5, 31)), 2.3, 2.6, 6), 1.2); d = B.cut(d, B.rod(q, (0, 22, -22), (0, 14, 20), .6), 1.4); d = B.smin(d, B.rod(q, (13, 4, -32), (23, -8, -42), 3.0), 3); d = B.smin(d, fg(q), 1.2); d = B.smin(d, fg2(q), 1.0)
        for w in need: d = B.smin(d, w(q), .7)
        return d
    a = carve('Cobra Skull', f, (-32, -50, -52), (32, 42, 44), M['chrome'], .5); lowj = B.Worm([(23, -9, -42), (22, -12, -24), (17.5, -13, -2), (10, -12, 18), (3.0, -11, 31)], [3.0, 5.0, 4.4, 3.6, 2.6], up=UP); teeth = [fang((21.4 - k * 2.2, -11 + .1 * k, -14 + k * 6.6), (21.0 - k * 2.3, -1.5, -17 + k * 6.6), 1.5, (0, 0, -1.4)) for k in range(7)]
    def g(p):
        q = p.both(.3); d = lowj(q, flat(.62, 1.05))
        for w in teeth: d = B.smin(d, w(q), .7)
        return d
    b = jawed(carve('Cobra Jaw', g, (-32, -24, -50), (32, 6, 40), M['chrome'], .5), 58, (0, -9, -42)); eyes = [globe('Cobra Eye', (x * 9.5, 11.5, .5), 4.4, M['red'], 32) for x in (-1, 1)]
    back = [(0, 4, -40), (0, -12, -60), (0, -44, -70), (0, -84, -66), (0, -122, -46), (0, -140, -22)]; C, ln = B.line(back, 27); S, V = Pile(.9), Pile(1.6)
    for i in range(27):
        c = C[i]; t = i / 26; d = B.unit(C[min(26, i + 1)] - C[max(0, i - 1)]); n = B.unit(np.cross((1, 0, 0), d)); n = n if n[2] > 0 else -n; V.spike(c - n * 1, -n, 9.5 - 3 * t, 2.6, (0, -3, 0)); V.worm([c - d * 2.3, c, c + d * 2.3], [4.9 - 1.6 * t, 3.7 - 1.2 * t, 4.9 - 1.6 * t], n=10)
        if i in (0, 26): continue
        w = 10 + 62 * math.sin(math.pi * min(1, t * 1.10)) ** .80 * (1 - .42 * t); drop = 5 + 9 * t
        for x in (-1, 1): S.worm([c + V3(x * 2, 0, 1), c + V3(x * w * .34, 7 - 3 * t, 0) - n * 1.5, c + V3(x * w * .74, 4 - 5 * t, 0) + n * 4, c + V3(x * w, -drop, 0) + n * 13, c + V3(x * w * .90, -drop - 9, 0) + n * 21], [3.0, 2.6, 2.3, 1.7, .12], n=30)
    r = carve('Cobra Ribs', S, (-90, -150, -90), (90, 24, 30), M['dark'], .55); v = carve('Cobra Spine', V, (-20, -152, -90), (20, 20, 0), M['chrome'], .5); tg = B.Worm([(.5, -11, -14), (.5, -13, 8), (.7, -17, 28), (2.4, -22, 41), (7.2, -29, 52), (9.0, -28, 63)], [1.7, 1.5, 1.35, 1.25, 1.0, .12], up=UP, n=60); tongue = carve('Cobra Tongue', lambda p: tg(p.both(.3), flat(1.0, .62)), (-14, -36, -18), (14, -4, 68), M['red'], .4); return tip([a, b, tongue, *eyes], 15, (0, 8, 6), 0, 1.92) + [r, v]


@piece
def bat(M):
    def cup(u, v, t, r): c = F4(.50) * r * (u / r) ** 2; d = (np.abs(v - c) - F4(1.1) - F4(.55) * np.maximum(0, np.cos(t * F4(66))) * (np.abs(u) < r * .8)) / np.sqrt(1 + (u / r) ** 2); return B.smax(d, np.abs(u) - r, 1.6)
    W = B.Worm([(19, 16, -4), (29, 30, -3), (44, 48, -4), (59, 66, -7), (71, 82, -10)], [12, 21, 22, 12, .3], up=(-.35, -.1, 1), n=60); edge = [B.Worm([tuple(W.C[j] + k * W.B[j] * W.R[j] * .97 + W.N[j] * W.R[j] * .5) for j in np.linspace(0, len(W.C) - 1, 12).astype(int)], [3.4 - 2.9 * t for t in np.linspace(0, 1, 12) ** 1.6], n=60) for k in (1, -1)]; trag = B.Worm([(21, 22, 6), (26, 34, 10), (32, 46, 9)], [4.6, 3.6, .2], up=FORE)
    leaf = B.Worm([(0, -2, 37.5), (0, 6, 39), (0, 18, 37), (0, 35, 31)], [3.6, 7.0, 5.6, .2], up=FORE); shoe = B.Worm([(0, -11.5, 38.5), (5, -10.5, 38), (8.4, -5, 35.5), (7.4, 1, 35.5), (4, 4, 37)], [1.9, 2.0, 2.0, 1.9, 1.6]); brow = B.Worm([(4, 5.5, 35.5), (12, 11.2, 33.5), (22, 16.5, 24), (30, 21, 10)], [3.4, 5.0, 4.6, 2.2]); fold = [B.Worm([(9 + k * 2, -2 - k * 4, 34 - k * 1.5), (17 + k * 2, -6 - k * 4.5, 28 - k * 1.5), (24 + k, -14 - k * 4, 17)], [1.7, 1.9, .5]) for k in range(3)]; lip = B.Worm([(0, -16.5, 37.5), (5.5, -19, 36.8), (12, -18.5, 33), (21.5, -15.5, 22), (19, -31, 19.5), (9, -43, 27), (0, -46, 31)], [2.4, 3.0, 2.8, 2.2, 2.4, 3.0, 3.4], n=60); up_ = [fang((7.0, -20, 33.5), (7.8, -37, 35.5), 2.6, (.6, 0, 2)), fang((2.0, -20, 36), (1.8, -28, 37.5), 1.7), fang((12.6, -21, 29.5), (13.2, -29, 30), 1.7)]; dn = [fang((5.6, -45, 31), (6.4, -33.5, 33.5), 2.1, (.5, 0, 1)), fang((1.6, -46, 33), (1.6, -41, 34), 1.2)]; R = random.Random(5); fur = Pile(1.2)
    for ring, (n, r, L, z) in enumerate(((26, 29, 15, 2), (32, 31, 21, -8), (36, 31, 27, -18))):
        for i in range(n):
            a = 2 * math.pi * (i + .5 * ring) / n; c, s = math.cos(a), math.sin(a); x, y = r * c, -4 + (r - 2) * s
            if 24 < math.degrees(a) % 180 < 78 and s > 0 or 102 < math.degrees(a) < 156 or 24 < math.degrees(a) < 78: continue
            fur.spike((x, y, z), (c, s - .15, -.45), L * R.uniform(.7, 1.2), 3.0, (c * 1.5, -5, -4), up=FORE)
    def f(p):
        q = p.both(.4); d = B.egg(q.to((0, 2, 0)), 30, 27, 29); d = B.smin(d, B.egg(q.to((0, -15, 19)), 18, 15, 17), 8); d = B.smin(d, B.egg(q.to((0, -40, 17)), 13, 8.5, 15), 6); d = B.smin(d, B.egg(q.to((17, -13, 15)), 11, 11, 13), 6); d = B.smin(d, brow(q), 4)
        for w in fold: d = B.smin(d, w(q), 2.2)
        d = B.smin(d, lip(q), 3.0); d = B.cut(d, B.smax(B.egg(q.to((0, -29, 31)), 19.5, 12.5, 21), q.y - q.x * F4(.24) + F4(19.5), 2), 2.2); d = B.cut(d, B.egg(q.to((15.5, 5.5, 29), B.rot((0, 0, 1), 16)), 6.6, 5.2, 9), 1.6); d = B.smin(d, shoe(q), 3.2); d = B.cut(d, B.egg(q.to((3.4, -7, 40), B.rot((0, 0, 1), -18)), 1.8, 3.4, 8), 1.0); d = B.smin(d, leaf(q, spine_(1.0, .34, .2)), 1.6)
        for w in up_ + dn: d = B.smin(d, w(q), .8)
        return d
    def ears(p):
        q = p.both(.4); d = W(q, cup)
        for w in edge: d = B.smin(d, w(q), 2.2)
        return B.smin(d, trag(q, blade(1.0, .4)), 1.6)
    from faces import glare
    a = carve('Bat Head', f, (-66, -66, -52), (66, 114, 52), M['satin'], .5); e = carve('Bat Ears', ears, (-98, -4, -40), (98, 98, 40), M['dark'], .5); h = carve('Bat Fur', fur, (-76, -80, -60), (76, 70, 30), M['black'], .5); eyes = [globe('Bat Eye', (x * 15.2, 5.2, 23.0), 8.0, bpy.data.materials.get('Mask Eye') or glare(), 48) for x in (-1, 1)]
    for o in eyes: o.scale = (.68, .68, .68)
    return [a, e, h, *eyes]


@piece
def lion(M):                                                        # the front of a chimera: a roar in a mane of blades
    brow = B.Worm([(3.5, 10, 36), (13, 15.5, 36), (25, 17, 25), (30, 11, 16)], [5.2, 6.4, 5.2, 2.4]); nose = B.Worm([(0, 24, 29), (0, 8, 36), (0, -3, 42)], [8.5, 8.0, 8.6], up=FORE); bag = B.Worm([(8, 1, 34), (17, 0, 32), (25, 5, 23)], [2.0, 2.4, 1.2]); snarl = [B.Worm([(6.5, 6 - k * 4.6, 40 - k * .2), (13, 3 - k * 5.0, 37.5), (20.5, -4 - k * 5.2, 30)], [1.7, 2.0, .6]) for k in range(3)]; lip = B.Worm([(0, -17, 45), (8, -20.5, 44), (16.5, -27, 34), (19.5, -39, 25), (15, -53, 25), (6, -59, 31), (0, -60, 33)], [3.4, 4.0, 4.0, 3.6, 3.8, 4.2, 4.4])
    up_ = [fang((9.6, -20, 42), (10.8, -43, 45), 4.0, (.9, 0, 3)), *[fang((x, -20, 45.5 - x * .25), (x, -26.5, 46.5 - x * .25), 1.5) for x in (1.6, 4.6)], *[B.Worm([(14.5 + k * 1.6, -26 - k * 2, 32 - k * 5), (14.8 + k * 1.5, -34 - k, 32 - k * 5)], [2.6, .3]) for k in range(2)]]; dn = [fang((8.4, -57, 34), (9.6, -37.5, 38), 3.5, (.9, 0, 2)), *[fang((x, -57, 37), (x, -51.5, 38), 1.3) for x in (1.4, 4.2)]]; tongue = B.Worm([(0, -48, 6), (0, -44, 20), (0, -46, 32), (0, -52, 42)], [8.5, 8.0, 7.0, 4.0], up=UP); ear = B.Worm([(27, 27, 4), (34, 38, 4), (38, 46, 2)], [9, 9, 4], up=FORE)
    def f(p):
        q = p.both(.4); d = B.egg(q.to((0, 6, -2)), 33, 33, 32); d = B.smin(d, B.egg(q.to((0, -46, 8)), 21, 18, 23), 10); d = B.smin(d, B.egg(q.to((22, -8, 14)), 13.5, 15, 16), 8); d = B.smin(d, nose(q, oval(.72)), 6); d = B.smin(d, brow(q), 4.5); d = B.smin(d, B.egg(q.to((8.8, -14.5, 34)), 11, 9.0, 13), 4); d = B.smin(d, bag(q), 2.6)
        for w in snarl: d = B.smin(d, w(q), 2.2)
        d = B.smin(d, B.egg(q.to((0, -5, 46)), 9.6, 5.0, 6), 2.2); d = B.smin(d, lip(q), 3.2); d = B.cut(d, B.egg(q.to((0, -38, 40)), 14.4, 15.2, 27), 2.4); d = B.cut(d, B.egg(q.to((16.2, 6.8, 34), B.rot((0, 0, 1), 20)), 7.6, 4.6, 9), 1.6); d = B.cut(d, B.egg(q.to((4.8, -6.6, 52), B.rot((0, 0, 1), -24)), 2.7, 1.7, 7), .9); d = B.cut(d, B.rod(q, (0, -9, 53), (0, -18, 50), .7), 1.2)
        d = B.smin(d, B.cut(ear(q, oval(.7)), B.egg(q.to((33, 38, 10)), 6, 9, 7), 1.2), 3)
        for k in range(3):
            for j in range(3): d = B.cut(d, B.egg(q.to((8 + j * 4.2, -11 - k * 3.4 - j * .8, 46.5 - j * 2.8 - k * .4)), .7, .7, 2.2), .5)
        for w in up_ + dn: d = B.smin(d, w(q), .9)
        return d
    a = carve('Lion Head', f, (-52, -72, -42), (52, 56, 64), M['satin'], .55); tg = carve('Lion Tongue', lambda p: B.cut(tongue(p.both(.6), oval(.45)), B.rod(p, (0, -40, 20), (0, -48, 46), 1.0), 1.6), (-12, -62, -4), (12, -34, 50), bpy.data.materials.get('Gore') or gore(), .55); eyes = [globe('Lion Eye', (x * 15.8, 6.2, 28.5), 5.6, M['red'], 40) for x in (-1, 1)]; R = random.Random(11); I = Pile(.7)
    for ring, (n, rx, ry, L, z, out) in enumerate(((23, 31, 33, 36, 8, -.10), (27, 34, 37, 56, -6, -.22), (31, 35, 38, 74, -20, -.40), (24, 30, 32, 88, -30, -.55))):
        for i in range(n):
            a_ = 2 * math.pi * (i + .5 * (ring % 2)) / n + math.pi / 2; c, s = math.cos(a_), math.sin(a_); l = L * R.uniform(.80, 1.16) * (1.05 if s > .2 else .92); w = R.choice((-1, 1)) * R.uniform(.05, .22); at = V3(rx * c, -8 + ry * 1.12 * s, z); I.worm([at, at + l * V3(c * .34, s * .34, .06 + out * .1) + l * w * .10 * V3(-s, c, 0), at + l * V3(c * .70, s * .70, out * .4) + l * w * .55 * V3(-s, c, 0), at + l * V3(c, s, out) + l * w * 1.3 * V3(-s, c, 0)], [4.6, 5.6, 4.0, .15], spine_(1.15, .50, .15), up=(0, 0, 1), n=26)
    m = carve('Lion Mane', I, (-128, -142, -86), (128, 128, 24), M['black'], .65); return [a, tg, m, *eyes]


def gore(): return mat('Gore', (.060, .004, .003), 0, .18, grain=.10, scale=.5, coat=.6, coat_rough=.10)


@piece
def hornet(M):
    ant = B.Worm([(8, 16, 26), (13, 34, 38), (20, 52, 40)], [3.4, 2.7, 3.0], n=30); fl = B.Worm([(20, 52, 40), (38, 72, 44), (62, 70, 46), (82, 48, 42), (92, 24, 34)], [3.2, 3.2, 3.0, 2.6, .8], n=140); mand = B.Worm([(20, -28, 14), (31, -44, 22), (28, -62, 28), (12, -73, 30), (1.5, -72, 30)], [10.5, 10.5, 8.0, 5.0, .4], up=FORE); nib = [B.Worm([a, b], [3.4, .2], n=8) for a, b in (((22, -57, 28), (11, -54, 30)), ((18, -65, 29), (8, -61, 31)))]; palp = B.Worm([(9, -40, 18), (11, -54, 24), (7, -66, 18)], [2.2, 1.7, .5]); clyp = [B.Worm([(0, -3, 31), (12, -6, 29), (19, -18, 23), (14, -32, 20), (0, -36, 22)], [.9] * 5), B.Worm([(0, 46, 22), (0, 24, 32), (0, 4, 32)], [1.0] * 3), B.Worm([(10, 24, 29), (17, 6, 27), (20, -12, 23)], [.9] * 3)]; crown_ = B.Worm([(0, 45, 16), (17, 44, 10), (32, 34, 0)], [4.0, 3.6, 1.6]); R = random.Random(3); hair = Pile(.5)
    for _ in range(46): a = R.uniform(0, math.pi); y = R.uniform(-22, 46); r = 30 * math.sqrt(max(.05, 1 - ((y - 8) / 40) ** 2)); x = r * abs(math.cos(a)) * .9; hair.spike((x, y, 26 * math.sqrt(max(.03, 1 - (x / 36) ** 2 - ((y - 8) / 42) ** 2)) - 1), (x / 50 + R.uniform(-.2, .2), (y - 8) / 60 + R.uniform(-.1, .4), 1), R.uniform(8, 15), .75)
    def f(p):
        q = p.both(.4); d = B.egg(q.to((0, 10, 0)), 33, 36, 27); d = B.smin(d, B.egg(q.to((0, -20, 7)), 23, 20, 18), 10); d = B.smin(d, crown_(q), 5); d = B.smin(d, B.egg(q.to((0, -18, 18)), 15, 16, 9), 4); d = B.smin(d, B.hoop(q.to((8, 15, 25), B.rot((0, 1, 0), 16)), 5.0, 1.8), 2.0)
        for w in clyp: d = B.cut(d, w(q), .9)
        d = B.cut(d, B.egg(q.to((33.5, 12, 6), B.rot((0, 0, 1), -10)), 14.5, 27, 20), 1.6); d = B.smin(d, B.egg(q.to((20, -29, 13)), 9, 8, 9), 4); d = B.smin(d, palp(q), 1.5); return B.smin(d, hair(q), 1.0)
    a = carve('Hornet Head', f, (-60, -76, -34), (60, 62, 54), M['dark'], .55)
    def g(p):
        q = p.both(.05); d = mand(q, lambda u, v, t, r: B.oval(u, v, r, r * .58))
        for w in nib: d = B.smin(d, w(q), 2.4)
        return d
    b = carve('Hornet Mandibles', g, (-48, -84, 0), (48, -14, 48), M['mirror'], .5); c = carve('Hornet Antennae', lambda p: B.smin(ant(p.both(.0)), fl(p.both(.0), lambda u, v, t, r: np.sqrt(u * u + v * v) - r * (1 - F4(.26) * np.abs(np.sin(t * F4(math.pi * 13))) ** 6)), 1.6), (-100, 8, 14), (100, 84, 60), M['black'], .5); out = [a, b, c]
    for x in (-1, 1): e = globe('Hornet Eye', (x * 32.5, 12, 4), 1, bpy.data.materials.get('Facets') or facets(), 128); e.scale = (13, 25.5, 18.5); e.rotation_euler = (0, 0, math.radians(-10 * x)); out.append(e)
    for x, y, z in ((0, 33, 25.5), (-6.4, 41, 19.8), (6.4, 41, 19.8)): out.append(globe('Ocellus', (x, y, z), 2.7, M['red'], 32))
    return out


def facets():                                                       # an eye of a thousand eyes
    m = bpy.data.materials.new('Facets'); T = Tree(m, None, 1.0); c = T.cells(.95, seed=2); col = T.mix((T.noise(.12, 4, .6, seed=3) - .4) * 2, (.050, .004, .002), (.012, .003, .003)); g = (.36 - c).step(.0, .30) * (T.noise(.045, 3, .5, seed=5) - .34).step(.0, .30); T.into(Emission_Strength=g * .85); T.n['Principled BSDF'].inputs['Emission Color'].default_value = (*RED, 1); return T.into(Base_Color=col, Metallic=T.noise(.1, 1, .5, seed=1) * 0 + .35, Roughness=T.noise(.1, 1, .5, seed=1) * 0 + .12, Normal=T.bump(c * 1.2, .9, .8))
