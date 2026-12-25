# Chrome: pieces to build an interface from. Each says what it could be for
from shop import *
from wild import gore
from faces import redglass

UP, FORE = (0, 1, 0), (0, 0, 1)
P2 = lambda l, z=0.0: [(x, y, (z[i] if hasattr(z, '__len__') else z)) for i, (x, y) in enumerate(l)]


def blades(l, k=1.2, sec=None):                                     # l: (points, widths[, section])
    I = Pile(k)
    for pts, rad, *s in l: I.worm(pts, rad, s[0] if s else sec or spine_(1.0, .34, .2), up=FORE, n=44)
    return I


@piece
def bezel(M):                                                       # round a gauge, a speaker or a knob
    ring = G.ring('Bezel', 50, 63, M['mirror'], 12, 26, wide=.26, high=11, turn=math.pi / 12); I = Pile(1.4); N = 140
    for ph in (0, math.pi): I.worm([((51.5 + 1.9 * math.cos(22 * 2 * math.pi * i / N + ph)) * math.cos(2 * math.pi * i / N), (51.5 + 1.9 * math.cos(22 * 2 * math.pi * i / N + ph)) * math.sin(2 * math.pi * i / N), 9.5 + 1.9 * math.sin(22 * 2 * math.pi * i / N + ph)) for i in range(N + 1)], [1.9] * (N + 1), n=420)
    R = random.Random(1)
    for i in range(24): a = 2 * math.pi * i / 24; I.spike((60 * math.cos(a), 60 * math.sin(a), 6), (math.cos(a + .5 * (-1) ** i), math.sin(a + .5 * (-1) ** i), .5), R.uniform(9, 15), 2.4, (0, 0, 2))
    out = [ring, carve('Bezel Thorns', I, (-82, -82, -2), (82, 82, 26), M['black'], .5)]
    for i in range(12): a = 2 * math.pi * i / 12; o = lathe('Bezel Bolt', [(3.6, 6), (3.6, 11.4), (2.6, 13.0), (1.2, 13.2), (1.0, 12.4), (.001, 12.4)], M['iron'], 6 if i % 2 else 32, loc=(57.2 * math.cos(a), 57.2 * math.sin(a), 0)); out.append(o)
    return out


@piece
def tribal(M):                                                      # on both sides of a title, over a panel, behind the song's name
    l = [([(5, 6, 5), (30, 26, 9), (66, 36, 7), (104, 28, 3), (138, 8, 0)], [5, 11, 9.5, 6, .2]), ([(6, 2, 6), (34, 8, 11), (66, 8, 8), (98, -6, 4), (120, -28, 0)], [6, 10.5, 8.5, 5, .2]), ([(6, -5, 5), (28, -12, 9), (52, -18, 7), (74, -36, 3), (84, -58, 0)], [5, 9, 7.0, 4.2, .2]), ([(24, 22, 6), (32, 42, 7), (52, 58, 4), (82, 66, 0)], [6, 7.5, 5, .2]), ([(60, 33, 6), (74, 48, 5), (98, 56, 2), (122, 52, 0)], [5, 6, 3.6, .2]), ([(62, 7, 6), (78, 20, 6), (98, 22, 3), (114, 15, 0)], [4, 4.8, 3.0, .2]), ([(44, -16, 5), (60, -14, 5), (80, -20, 2), (100, -40, 0)], [4, 4.4, 3.0, .2]), ([(14, -10, 5), (20, -28, 6), (34, -48, 3), (40, -74, 0)], [5, 6.4, 4.2, .2]), ([(20, 16, 5), (12, 34, 6), (16, 56, 3), (30, 78, 0)], [4.5, 5.4, 3.6, .2])]
    I = blades(l, 2.4, spine_(1.05, .62, .5)); mid = blades([([(0, -92, 0), (0, -50, 6), (0, -12, 11), (0, 14, 12), (0, 46, 7), (0, 96, 0)], [.2, 6.5, 12, 11, 7, .2])], 1, spine_(1.0, .72, .5))
    a = carve('Tribal', lambda p: B.smin(I(p.both(.3)), mid(p.both(.2)), 3.0), (-142, -98, -10), (142, 100, 24), M['mirror'], .6); seat = lathe('Tribal Seat', [(7.0, 0), (12.6, 1), (13.2, 3.6), (11.6, 5.6), (9.6, 5.2), (9.0, 3.4), (.001, 3.4)], M['black'], 6, loc=(0, 1, 15.5)); gem = lathe('Tribal Gem', [(8.4, 0), (8.6, 1.6), (6.8, 5.0), (3.6, 7.2), (.001, 7.8)], redglass(), 6, loc=(0, 1, 19)); return [a, seat, gem]


@piece
def spine(M):                                                       # a rail for a fader, the edge of a scrolling list, an arm
    n = 11; I, D = Pile(1.8), Pile(1.8); W = lambda i: V3(5 * math.sin(i * .55), 88 - i * 17.6, 4 * math.cos(i * .5))
    for i in range(n):
        c, t = W(i), i / (n - 1); k = .74 + .34 * math.sin(math.pi * (.18 + .72 * t)); tilt = 5 * .55 * math.cos(i * .55) / 17.6; I.worm([c + V3(0, 5.2 * k, 0), c + V3(0, 2.6, 1), c - V3(0, 2.6, -1), c - V3(0, 5.2 * k, 0)], [11.4 * k, 9.0 * k, 9.0 * k, 11.4 * k], flat(1.0, .72), up=FORE, n=14); I.spike(c + V3(0, 1, 6 * k), (0, -.34, 1), 21 * k, 5.4 * k, (0, -7 * k, 0), blade(.62, 1.1), up=UP)
        for s in (-1, 1): I.spike(c + V3(s * 6 * k, 1, 3), (s, .20, .30), 27 * k, 4.8 * k, (0, -11 * k, -3), blade(1.0, .7), up=FORE); I.worm([c + V3(s * 6.4 * k, 5 * k, 5), c + V3(s * 7.4 * k, 9.6 * k, 6), c + V3(s * 6.6 * k, 13 * k, 5)], [3.0 * k, 3.2 * k, 1.4 * k], n=10)
        if i < n - 1: d = (c + W(i + 1)) / 2; D.worm([d + V3(0, 2.4, 0), d - V3(0, 2.4, 0)], [12.2 * k, 12.2 * k], flat(1.0, .80), up=FORE, n=8)
    return [carve('Spine', I, (-50, -108, -18), (50, 108, 44), M['chrome'], .5), carve('Spine Discs', D, (-20, -100, -16), (20, 100, 20), M['ember'], .7)]


flat = lambda a, b: (lambda u, v, t, r: B.oval(u, v, r * a, r * b))


@piece
def claw(M):                                                        # holds a knob, an orb, or whatever you turn
    I, N_ = Pile(1.6), Pile(.8)
    def bone(a, b, r, bulb=1.5): a, b = V3(*a), V3(*b); d = B.unit(b - a); I.worm([a, a + d * r * 1.5, (a + b) / 2, b - d * r * 1.5, b], [r * bulb, r * 1.12, r * .80, r * 1.05, r * bulb * .92], n=20)
    F = [((-19, -44, 2), (-44, -26, 6), (-52, -4, 22), (-43, 12, 38), (-29, 17, 47)), ((-13, -38, 0), (-27, 6, -4), (-31, 40, 8), (-24, 51, 30), (-13, 44, 45)), ((-3, -36, -1), (-5, 12, -7), (-6, 51, 6), (-4, 61, 29), (-1, 50, 47)), ((7, -37, 0), (16, 8, -5), (20, 44, 8), (16, 55, 30), (9, 46, 46)), ((15, -41, 2), (34, -4, 0), (43, 24, 12), (37, 38, 31), (26, 35, 44))]
    for k, f in enumerate(F):
        for j in range(3): bone(f[j], f[j + 1], (5.0, 4.3, 3.6)[j] * (1.08 if k == 2 else .92 if k == 4 else 1.0))
        a, b = V3(*f[3]), V3(*f[4]); d = b - a; N_.worm([a - d * .10, a + d * .45 + V3(0, 3.5, 3.0), b + d * .45 - V3(0, 4, 0), b + d * .85 - V3(0, 13, 3)], [4.4, 4.2, 2.4, .12], blade(1.0, .8), up=UP, n=26)
    R = random.Random(2)
    for i in range(8): I.worm([(-14 + (i % 4) * 9.4 + R.uniform(-1, 1), -46 - (i // 4) * 9.6, 1 + R.uniform(-2, 3)), (-12 + (i % 4) * 9.2, -49 - (i // 4) * 9.4, 3)], [6.4, 5.8], n=6)
    bone((-8, -62, 0), (-13, -118, -4), 6.8, 1.35); bone((9, -62, 0), (8, -118, -6), 5.6, 1.4)
    orb = globe('Claw Orb', (-4, 6, 26), 27, bpy.data.materials.get('Red Glass') or redglass(), 128); return [carve('Claw Bones', I, (-68, -132, -24), (60, 76, 60), M['chrome'], .5), carve('Claw Nails', N_, (-68, -20, 8), (60, 80, 76), M['black'], .5), orb]


@piece
def chain(M):                                                       # a border that repeats, or what a panel hangs from
    I, T = Pile(.4), Pile(1.6); R = random.Random(5); out = []; pitch = 37
    for i in range(5):
        x = (i - 2) * pitch; N = 40; e = i % 2; pts = []
        for j in range(N + 1): a = 2 * math.pi * j / N; u = 13.5 * math.copysign(1, math.cos(a)) * (abs(math.cos(a)) ** .85) + 13.5 * math.copysign(1, math.cos(a)) * (1 if abs(math.cos(a)) > .02 else 0) * .55; v = 13.0 * math.sin(a); pts.append((x + u, v if not e else 0, 0 if not e else v))
        J = Pile(1.4); J.worm(pts, [4.7] * (N + 1), n=90)
        for k in range(4 if not e else 3): a = R.uniform(.5, 2.6) + math.pi * (k % 2); c = V3(x + 15 * math.cos(a), 13 * math.sin(a), 0) if not e else V3(x + 15 * math.cos(a), 0, abs(13 * math.sin(a))); J.spike(c, (.5 * math.cos(a) + R.uniform(-.3, .3), math.sin(a) if not e else R.uniform(-.7, .7), .25 if not e else 1), R.uniform(13, 21), 3.4, (R.uniform(-4, 4), 0, 0))
        out.append(carve(f'Chain Link {i + 1}', J, (x - 44, -46, -26), (x + 44, 46, 44), M['chrome' if not e else 'black'], .5))
    return out


@piece
def dagger(M):                                                      # a fader, a needle, the line that shows where the song is
    edge = B.Worm([(4.6 * math.sin(t * 6.6 * math.pi) * (1 - .62 * t) * min(1, t * 7), -20 - 148 * t, 0) for t in np.linspace(0, 1, 34)], [11.0 * (1 - .42 * t) * (1 - t ** 5) + .15 for t in np.linspace(0, 1, 34)], up=FORE, n=150); g = Pile(2.2)
    for w in (([(0, -14, 1), (16, -11, 1), (32, -17, 0), (45, -31, -1), (47, -46, -2)], [8.6, 7.4, 6.0, 4.0, .2]), ([(7, -15, 1), (17, -25, 1), (22, -40, 0)], [5.0, 4.2, .2]), ([(18, -12, 1), (30, 0, 1), (46, 4, 0)], [4.8, 3.8, .2]), ([(6, -9, 1), (12, 4, 1), (21, 13, 0)], [4.4, 3.4, .2])): g.worm(w[0], w[1], spine_(1.0, .72, .4), up=FORE)
    grip = Pile(.8); N = 60
    for ph in range(3): grip.worm([(4.0 * math.cos(i / N * 5.2 * math.pi + ph * 2.094), -8 + 54 * i / N, 4.0 * math.sin(i / N * 5.2 * math.pi + ph * 2.094)) for i in range(N + 1)], [4.2 + 1.2 * math.sin(math.pi * i / N) for i in range(N + 1)], n=110)
    a = carve('Dagger Blade', lambda p: edge(p, lambda u, v, t, r: B.ridge(u, v, r, r * .42, .15)), (-19, -172, -9), (19, -12, 9), chrome('Blade Steel', v=.60, rough=.19, dirt=.45, rust=.04, pits=.25, beaten=.07), .4); b = carve('Dagger Guard', lambda p: B.smin(g(p.both(.3)), B.egg(p.to((0, -13, 0)), 9.5, 9, 7.5), 3), (-52, -52, -12), (52, 18, 12), M['dark'], .5); c = carve('Dagger Grip', grip, (-14, -14, -14), (14, 52, 14), M['black'], .5)
    from human import Human, Jaw, swing
    s = carve('Dagger Skull', Human(cracks=0), (-50, -56, -66), (50, 70, 66), M['dark'], 1.1); j = swing(carve('Dagger Jaw', Jaw(), (-50, -90, -30), (50, 0, 60), M['dark'], 1.1), 5); es = [globe('Dagger Eye', (x * 14.4, -4, 24), 4.0, M['red'], 24) for x in (-1, 1)]; R = Matrix.Translation((0, 68, 1)) @ Matrix.Scale(.27, 4)
    for o in (s, j, *es): o.matrix_world = R @ o.matrix_world
    gem = lathe('Dagger Gem', [(4.4, 6), (4.6, 7.6), (3.2, 9.4), (.001, 10.2)], redglass(), 40, loc=(0, -13, 0)); return [a, b, c, s, j, *es, gem]


@piece
def heart(M):                                                       # the beat: it can swell with the kick
    lobes = B.Worm([(3, 14, 2), (18, 27, 3), (34, 20, 2), (33, -2, 1), (18, -28, 0), (0, -52, -1)], [17, 21, 20, 21, 17, 2.4], up=FORE); vein = [B.Worm(p, r) for p, r in (([(8, 30, 22), (17, 10, 25), (11, -10, 24), (17, -27, 17)], [2.6, 2.3, 1.8, .5]), ([(17, 10, 25), (31, 5, 20), (41, -9, 10)], [1.9, 1.5, .4]), ([(-22, 36, 18), (-27, 14, 23), (-14, -5, 26), (-10, -30, 18)], [2.4, 2.2, 1.7, .4]), ([(-27, 14, 23), (-42, 6, 12)], [1.7, .4]))]
    def f(p):
        q = p.both(1.2); d = lobes(q, flat(1.0, .92)); d = B.smin(d, B.egg(p.to((0, -8, 3)), 24, 32, 21), 8)
        for w in vein: d = B.smin(d, w(p), 2.6)
        return d
    a = carve('Heart', f, (-62, -60, -26), (62, 56, 34), bpy.data.materials.get('Gore Metal') or bloodchrome(), .55); I = Pile(1.2); turn = 2.35; N = 70
    N = 150; turn = 2.75; t = np.arange(N + 1) / N; an = turn * 2 * math.pi * t + .35; ys = 25 - 62 * t + 5 * np.sin(an * 1.0); lo_, hi_ = np.zeros(N + 1), np.full(N + 1, 80.0)      # the vine is laid on the heart: along every direction, look for its skin
    for _ in range(18): m = (lo_ + hi_) / 2; v = B.measure(f, np.stack([m * np.cos(an), ys, 3 + m * np.sin(an)], 1)); lo_, hi_ = np.where(v < 1.7, m, lo_), np.where(v < 1.7, hi_, m)
    m = np.convolve(np.pad(lo_, 3, 'edge'), np.ones(7) / 7, 'valid'); pts = [(float(r * math.cos(a)), float(y), float(3 + r * math.sin(a))) for r, a, y in zip(m, an, ys)]
    I.worm(pts, [2.5] * (N + 1), n=400); I.worm([(x * 1.0 + 2.6 * math.cos(i * .9), y + 2.6 * math.sin(i * .9), z + 1.5 * math.sin(i * .9)) for i, (x, y, z) in enumerate(pts)], [1.4] * (N + 1), n=460); R = random.Random(12)
    for i in range(2, N - 1, 4): c, d = V3(*pts[i]), V3(*pts[i + 1]) - V3(*pts[i - 1]); o = V3(pts[i][0], 0, pts[i][2] * 1.6); o = B.unit(o + V3(0, R.uniform(-22, 22), 0)); I.spike(c, o + B.unit(d) * R.uniform(-.7, .7), R.uniform(8, 15), 1.9)
    b = carve('Heart Thorns', I, (-76, -56, -50), (76, 60, 52), M['black'], .5); F = Pile(1.8)
    for x, y, h, w, bend in ((0, 34, 72, 8.5, 0), (-11, 34, 52, 7, -9), (12, 34, 56, 7, 9), (-22, 33, 36, 6, -13), (23, 33, 38, 6, 12), (-5, 34, 60, 6, 7), (6, 34, 44, 5.5, -6)): F.worm([(x, y, 0), (x + bend * .7, y + h * .34, 3), (x - bend * .4, y + h * .68, 2), (x + bend * .5, y + h, 0)], [w * .9, w, w * .6, .15], spine_(1.0, .55, .3), up=FORE, n=40)
    c = carve('Heart Fire', F, (-50, 8, -10), (50, 112, 14), M['mirror'], .5); return [a, b, c]


def bloodchrome():                                                  # metal the red of a car in 2003
    m = bpy.data.materials.new('Gore Metal'); T = Tree(m, None, 2.0); fine, mid = T.noise(.45, 6, .7, seed=3), T.noise(.08, 6, .62, seed=2); c = T.cave(8, 12); soot = (c * 1.7 + (mid - .5) * .8).step(.45, 1.1); return T.into(Base_Color=T.mix(soot, (.36, .010, .006), (.02, .002, .002)), Metallic=1 - soot * .5, Roughness=(.13 + soot * .4 + (fine - .5) * .10).hi(.05).lo(1.0), Normal=T.bump(fine * .10 + T.noise(.13, 3, .5, seed=9) * .8, .8, .8), Coat_Weight=.8, Coat_Roughness=.04)


@piece
def star(M):                                                        # the mark on a button, a cursor, where a section ends
    I = Pile(3.4)
    for i in range(8): a = math.radians(45 * i + 90); L = 92 if i % 4 == 0 else 66 if i % 2 == 0 else 47; w = 12.5 if i % 2 == 0 else 9.0; c, s = math.cos(a), math.sin(a); I.worm([(0, 0, 4), (c * L * .22, s * L * .22, 4), (c * L * .55, s * L * .55, 2), (c * L, s * L, 0)], [w, w * .80, w * .26, .15], spine_(1.0, .85, .3), up=FORE, n=40)
    a = carve('Star', I, (-72, -98, -14), (72, 98, 22), M['mirror'], .5); r = G.ring('Star Ring', 21, 26.5, M['black'], 16, 5.5, wide=.3, high=6, turn=math.pi / 16, loc=(0, 0, 7)); g = lathe('Star Gem', [(10.6, 6), (11.2, 9), (9.6, 13.4), (5.4, 16.2), (.001, 17)], redglass(), 8, loc=(0, 0, 4)); return [a, r, g]


@piece
def drip(M):                                                        # along the edge of a panel: the metal has begun to run
    R = random.Random(21); I = Pile(9.0); E = []; x = -128; I.worm([(-150, 30, 0), (-60, 31, 1), (40, 29.5, 1), (150, 30, 0)], [13, 14, 13, 14], flat(1.0, .8), up=UP, n=60)
    while x < 130:
        L = R.choice((14, 22, 34, 48, 66, 84)) * R.uniform(.85, 1.15); w = R.uniform(4.2, 7.4); b = w * R.uniform(1.05, 1.35) * (1 + L / 260); I.worm([(x, 26, 2), (x + R.uniform(-1, 1), 16, 3), (x, 14 - L * .5, 3.5), (x, 14 - L, 4)], [w * 2.0, w * 1.25, w * .52, w * .42], n=36); E.append(((x, 13 - L, 4), b, b * 1.25)); x += w * 2 + R.uniform(6, 17)
    for px, py, r in ((-74, -92, 4.6), (17, -99, 5.6), (88, -80, 3.8)): E.append(((px, py, 4), r, r * 1.45))
    def f(p):
        d = I(p)
        for at, r, h in E: d = B.smin(d, B.egg(p.to(at), r, h, r), 5.0)
        return B.smax(d, np.abs(p.x) - F4(138), 1.0)
    return [carve('Drip', f, (-140, -112, -20), (140, 48, 26), M['mirror'], .55)]


@piece
def gate(M):                                                        # a frame for a display: the window of a cathedral nobody goes to any more
    r_ = 74; cx = 22; arch = lambda r, y0=20, n=22: [(cx - r * math.cos(t), y0 + r * math.sin(t)) for t in np.linspace(0, math.acos(cx / r), n)]; I, Tn = Pile(1.6), Pile(1.4)
    def rib(r, w, z, sec=None): a = arch(r); I.worm(P2([(cx - r, -104), (cx - r, -50)] + a, z), [w] * (len(a) + 2), sec or flat(1, 1), up=FORE, n=130)
    rib(80, 5.0, 4); rib(72, 3.0, 8); rib(65, 2.2, 5); rib(88, 2.6, 1)
    I.worm(P2([(0, -106), (-28, -106), (-68, -106)], 5), [6.0, 6.0, 6.6], n=20); I.worm(P2([(0, -96), (-28, -96), (-60, -96)], 7), [2.4] * 3, n=20)
    top = 20 + math.sqrt(80 ** 2 - cx ** 2)
    for k, t in enumerate(np.linspace(.10, .92, 8)): a_ = t * math.acos(cx / 80); c = (cx - 88 * math.cos(a_), 20 + 88 * math.sin(a_)); Tn.spike((*c, 2), (-math.cos(a_ - .25), math.sin(a_ - .25) + .25, .15), 15 + 3 * (k % 2), 3.8, (2, 7, 1), spine_(.9, .8, .2), up=FORE)
    for y in (-88, -66, -44, -22, 0): Tn.spike((cx - 88, y, 2), (-1, .45, .15), 14, 3.6, (3, 8, 1), spine_(.9, .8, .2), up=FORE)
    for y, l in ((-104, 26), (22, 18)): Tn.spike((cx - 90, y, 3), (-.35, 1 if y > 0 else -1, .1), l, 5.0, (0, 0, 0), spine_(.9, .8, .2), up=FORE)
    spire = blades([([(0, top - 8, 4), (0, top + 16, 6), (0, top + 34, 4), (0, top + 70, 0)], [6, 9, 4.6, .2]), ([(0, top + 18, 4), (-10, top + 24, 4), (-21, top + 38, 1)], [5, 4.4, .2]), ([(0, top + 32, 3), (-7, top + 38, 3), (-13, top + 50, 1)], [3.6, 3.0, .2])], 2.0, spine_(1.0, .7, .3)); rose = Pile(1.2); ry = 47
    for j in range(8): a_ = 2 * math.pi * j / 8; c, s = math.cos(a_), math.sin(a_); rose.worm([(20 * math.cos(a_ - .39), ry + 20 * math.sin(a_ - .39), 5), (12.4 * c, ry + 12.4 * s, 6), (20 * math.cos(a_ + .39), ry + 20 * math.sin(a_ + .39), 5)], [1.6, 1.4, 1.6], n=16); rose.spike((12 * c, ry + 12 * s, 6), (-c, -s, 0), 8, 1.6)
    N = 60; rose.worm([(22 * math.cos(2 * math.pi * i / N), ry + 22 * math.sin(2 * math.pi * i / N), 5) for i in range(N + 1)], [2.8] * (N + 1), n=120); rose.worm(P2([(-22, ry - 6), (-36, 31), (-43, 16)], 4), [2.6, 2.4, 2.6], n=20); rose.worm(P2([(0, ry - 22), (0, 18), (-14, 14), (-28, 17), (-43, 14)], 4), [2.4, 2.0, 1.8, 1.8, 2.2], n=30)
    a = carve('Gate', lambda p: B.smin(B.smin(I(q := p.to((0, 0, 0)).both(.3).to((0, 0, 0)) if False else mirrored(p)), Tn(q), 2.6), B.smin(spire(q), rose(q), 1.5), 2.0), (-100, -140, -10), (100, 172, 22), M['dark'], .55); back = lathe('Gate Light', [(18.5, 0), (.001, 0)], M['ember'], 48, loc=(0, ry, -2)); return [a, back]


def mirrored(p): return B.At(-np.sqrt(p.x * p.x + F4(.05)), p.y, p.z, V3(-abs(p.c[0]), p.c[1], p.c[2]), p.r + .3)


@piece
def talon(M):                                                       # the corner of a screen: something holds it
    I, N_ = Pile(2.4), Pile(1.0)
    I.worm(P2([(-62, 54), (-46, 48), (-30, 34), (-20, 20)], [6, 12, 15, 12]), [7, 14, 15, 9], flat(1, .8), up=FORE)
    for k, (pts, rad) in enumerate((([(-30, 38, 16), (0, 46, 24), (30, 42, 24), (54, 34, 16)], [10, 7.4, 6.6, 5.2]), ([(-28, 28, 18), (2, 22, 28), (28, 8, 28), (44, -12, 18)], [10, 7.8, 7.0, 5.4]), ([(-38, 24, 16), (-34, -4, 26), (-26, -32, 26), (-22, -58, 16)], [10, 7.4, 6.6, 5.2]), ([(-52, 58, 8), (-66, 74, 12), (-84, 80, 8)], [8, 6.0, 4.4]))):
        I.worm(pts, rad); C, _ = B.line(pts, 9)
        for j in (2, 4, 6): I.worm([C[j] - (C[j + 1] - C[j]) * .3, C[j] + (C[j + 1] - C[j]) * .3], [rad[1] * 1.28] * 2, n=5)
        d = B.unit(V3(*pts[-1]) - V3(*pts[-2])); e = V3(*pts[-1]); N_.worm([e - d * 5, e + d * 12 + V3(0, 0, 5), e + d * 27 + V3(0, 0, -3), e + d * 38 + V3(0, 0, -20)], [6.6, 6.0, 3.8, .15], blade(.95, 1.15), up=FORE)
    scale_ = lambda p: F4(.42) * np.sin(p.x * F4(.9)) * np.sin(p.y * F4(.9) + p.x * F4(.35)); bar = blades([([(-96, 62, 0), (-40, 62, 0), (30, 62, 0), (112, 62, 0)], [5, 5, 5, 5]), ([(-70, 96, 0), (-70, 40, 0), (-70, -30, 0), (-70, -112, 0)], [5, 5, 5, 5])], .6, lambda u, v, t, r: B.brick(B.At(u, v, u * 0, V3(0, 0, 0), 1e3), 5, 3.4, 50, 1.2))
    return [carve('Talon', lambda p: (lambda d: d if np.isscalar(d) else d + scale_(p))(I(p)), (-100, -76, -10), (76, 98, 48), M['dark'], .5), carve('Talon Nails', N_, (-136, -116, -22), (108, 116, 44), M['mirror'], .5), carve('Talon Bar', bar, (-100, -116, -8), (116, 100, 8), M['iron'], .7)]


@piece
def cage(M):                                                        # in front of a speaker: ribs that open when it is loud
    I = Pile(2.2); I.worm([(0, 62, 26), (0, 40, 33), (0, 6, 37), (0, -26, 34), (0, -46, 27)], [7.6, 6.6, 5.8, 5.4, 2.4], flat(1.25, .6), up=FORE); I.spike((0, -44, 28), (0, -1, -.15), 24, 4.4, (0, 0, -4), blade(1.2, .5), up=FORE)
    for k in range(8):
        y = 58 - k * 13.6; w = 44 + 26 * math.sin(math.pi * (.16 + .62 * k / 7)); drop = 9 + k * 2.4; yb = y + 18; fy = y - drop * .35 + (2 if k < 5 else -2 + (k - 5) * 7); r = 4.4 - .16 * k
        for s in (-1, 1): I.worm([(s * 3.5, fy, 33 - .5 * k), (s * w * .46, y - drop, 34 - k * .6), (s * w * .90, y - drop * .5, 16), (s * w, y + 5, -8), (s * w * .72, yb, -30), (s * 7, yb + 6, -38)] if k < 6 else [(s * w * (.34 + .16 * (k - 5)), y - drop - 2, 32), (s * w * .82, y - drop * .5, 17), (s * w * .98, y + 5, -8), (s * w * .70, yb, -30), (s * 7, yb + 6, -38)], [r * .95, r, r * 1.05, r, r * .9, r] if k < 6 else [.4, r, r, r * .9, r], flat(1.18, .72), up=[(0, 0, 1), (0, 0, 1), (s, 0, .4), (s, 0, 0), (s * .4, 0, -1), (0, 0, -1)] if k < 6 else [(0, 0, 1), (s * .7, 0, .7), (s, 0, 0), (s * .4, 0, -1), (0, 0, -1)], n=60)
    a = carve('Cage Ribs', I, (-82, -84, -50), (82, 84, 46), M['chrome'], .55); V = Pile(1.6)
    for i in range(10): y = 82 - i * 14.6; V.worm([(0, y + 5, -40), (0, y, -39), (0, y - 5, -40)], [8.4, 6.6, 8.4], n=8); V.spike((0, y, -34), (0, -.3, 1), 9, 2.6)
    b = carve('Cage Spine', V, (-14, -66, -54), (14, 96, -20), M['dark'], .6); lobes = B.Worm([(2, 16, 0), (11, 24, 0), (21, 18, 0), (20, 4, 0), (11, -12, 0), (0, -28, 0)], [10, 13, 12, 13, 10, 1.6], up=FORE); glow = carve('Cage Heart', lambda p: B.smin(lobes(p.both(.8), flat(1.0, .9)), B.egg(p.to((0, 2, 0)), 14, 19, 12), 6), (-40, -34, -16), (40, 42, 16), bpy.data.materials.get('Red Glass') or redglass(), .55); glow.location = (0, 4, -2); return [a, b, glow]


@piece
def valve(M):                                                       # a lamp for a level: an old glass tube in a grip of bone
    m = mat('Tube Glass', (1, 1, 1), 0, .02, trans=1.0, ior=1.30); glass = lathe('Tube Glass', [(21, -44), (23.5, -38), (24, -20), (24, 24), (22.5, 40), (17, 52), (9.5, 60), (5, 66), (3.2, 72), (1.0, 77), (.001, 78)], m, 128); glass.rotation_euler = (math.radians(-90), 0, 0); bpy.context.view_layer.update(); out = [glass]
    def up(name, prof, mt, at=(0, 0, 0), seg=96, **k): o = lathe(name, prof, mt, seg, **k); o.rotation_euler = (math.radians(-90), 0, 0); o.location = at; out.append(o); return o
    up('Tube Base', [(27, -78), (27.5, -76), (27.5, -52), (26, -49), (24.4, -48), (24.4, -43), (22, -42), (.001, -42)], M['black']); up('Tube Band', [(28.0, -70), (28.8, -69), (28.8, -61), (28.0, -60)], M['mirror']); out.append(carve('Tube Plate', lambda p: B.smax(np.abs(np.sqrt(p.x * p.x + p.z * p.z) - F4(14.2)) - F4(.7), B.smax(np.abs(p.y) - F4(27), -B.smin(B.brick(p.both(.1).to((0, 13.5, 0)), 9.6, 10.5, 40, 3), B.brick(p.both(.1).to((0, -13.5, 0)), 9.6, 10.5, 40, 3), .2), .6), .5), (-17, -30, -17), (17, 30, 17), M['iron'], .45)); up('Tube Heat', [(4.6, -30), (4.6, 32), (.001, 32)], M['red']); coil = B.Worm([(8.4 * math.cos(i * .5), -29 + 58 * i / 180, 8.4 * math.sin(i * .5)) for i in range(181)], [.55] * 181, n=900); out.append(carve('Tube Grid', lambda p: coil(p), (-10, -31, -10), (10, 31, 10), M['mirror'], .4)); up('Tube Getter', [(9, 44), (9.6, 45), (9, 46)], M['iron'])
    for a_ in (0, 1, 2, 3): t = a_ * math.pi / 2 + .5; bpy.ops.mesh.primitive_cylinder_add(vertices=16, radius=1.0, depth=78, location=(10.6 * math.cos(t), -3, 10.6 * math.sin(t)), rotation=(math.radians(90), 0, 0)); o = bpy.context.active_object; o.name = 'Tube Wire'; o.data.materials.append(M['mirror']); out.append(o)
    for y in (-30, 30): up('Tube Mica', [(17, y - .5), (17.4, y), (17, y + .5), (.001, y + .5)], M['iron'])
    I = Pile(2.0)
    for i in range(6):
        t = 2 * math.pi * i / 6 + math.pi / 6; c, s = math.cos(t), math.sin(t); P = lambda r, y: (r * c, y, r * s); I.worm([P(27, -76), P(32, -52), P(29.5, -20), P(31, 14), P(28.5, 44), P(19, 66), P(9, 84), P(5, 97)], [6.0, 5.2, 3.4, 3.8, 3.2, 3.6, 2.4, .15], n=70)
        for y, l in ((-50, 13), (-18, 9), (14, 12), (44, 9)): r = 32 if y < -40 else 30; I.spike(P(r, y), (c, .35, s), l, 2.9, (0, 5, 0))
    out.append(carve('Tube Grip', I, (-52, -88, -52), (52, 102, 52), M['dark'], .55)); I2 = Pile(1.4); N = 80
    for y in (-52, 46): I2.worm([((30 if y < 0 else 27) * math.cos(2 * math.pi * i / N), y + 1.6 * math.sin(8 * 2 * math.pi * i / N), (30 if y < 0 else 27) * math.sin(2 * math.pi * i / N)) for i in range(N + 1)], [2.4] * (N + 1), n=140)
    out.append(carve('Tube Rings', I2, (-40, -60, -40), (40, 56, 40), M['chrome'], .55)); return out


@piece
def sigil(M):                                                       # behind a title, over the whole width of a page: roots, thorns, and no word anybody can read
    R = random.Random(33); I = Pile(1.6); stems = [([(0, 0), (26, 11), (62, 14), (104, 6), (150, 14), (186, 34)], 8.4), ([(4, -4), (30, -14), (70, -12), (112, -24), (150, -20)], 7.4), ([(0, 8), (8, 34), (26, 56), (54, 66), (86, 58)], 7.0), ([(0, -8), (10, -34), (30, -52), (60, -58), (86, -78)], 6.8), ([(40, 12), (56, 34), (84, 38), (118, 30), (140, 44)], 5.2), ([(48, -12), (66, -34), (96, -40), (126, -54)], 5.0), ([(0, 10), (3, 40), (0, 78), (2, 112)], 7.6), ([(0, -10), (-2, -44), (2, -84), (0, -128)], 8.0)]
    for k, (l, w) in enumerate(stems):
        n = 60; C, ln = B.line([(x, y, 4 + 2 * math.sin(k + i)) for i, (x, y) in enumerate(l)], n); T = B.unit(np.gradient(C, axis=0)); S = np.stack([-T[:, 1], T[:, 0], T[:, 2] * 0], 1); I.worm(C[::4].tolist() + [C[-1].tolist()], [w * (1 - .94 * (i / 15) ** 1.7) for i in range(len(C[::4]) + 1)], spine_(1.0, .72, .3), up=FORE, n=70); I.worm([(C[i] + S[i] * math.sin(i * .42 + k) * w * 1.1 + V3(0, 0, math.cos(i * .42 + k) * w * .7)).tolist() for i in range(0, n, 3)], [w * .42 * (1 - .8 * i / n) for i in range(0, n, 3)], n=110)
        m = int(ln / 8.5)
        for j in range(1, m): i = int(j / m * (n - 3)); sd = 1 if j % 2 else -1; L = (31 - 15 * i / n) * R.uniform(.55, 1.4); I.spike(C[i] + S[i] * sd * w * .3, S[i] * sd + T[i] * R.uniform(.2, 1.0), L, w * .55 * (1 - .5 * i / n), T[i] * L * R.uniform(.1, .5) + V3(0, 0, R.uniform(-2, 4)), spine_(1.0, .7, .2), up=FORE)
    a = carve('Sigil', lambda p: I(p.both(.3)), (-196, -136, -12), (196, 120, 26), M['chrome'], .7); return [a]


@piece
def watcher(M):                                                     # an eye that follows the pointer, with blades for lashes
    from human import eyeball
    lid = lambda s: B.Worm([(-62, -4, 4), (-34, s * 19 - 2, 25), (0, s * 28 - (0 if s > 0 else -4), 34), (34, s * 19 - 2, 25), (62, -4, 4)], [3.0, 7.0, 8.4, 7.0, 3.0], up=FORE, n=50); u, l = lid(1), lid(-1); folds = [B.Worm([(-66, -2 + k * 3, 0), (-34, 28 + k * 8, 20 - k * 3), (0, 39 + k * 9, 27 - k * 4), (34, 28 + k * 8, 20 - k * 3), (66, -2 + k * 3, 0)], [1.2, 4.0 - k * .7, 4.8 - k * .8, 4.0 - k * .7, 1.2], n=50) for k in range(3)] + [B.Worm([(-60, -8, 0), (-32, -29 - k * 7, 17 - k * 4), (0, -36 - k * 8, 23 - k * 5), (32, -29 - k * 7, 17 - k * 4), (60, -8, 0)], [1.0, 3.2 - k * .6, 3.8 - k * .7, 3.2 - k * .6, 1.0], n=50) for k in range(2)]; I = Pile(1.4)
    for i in range(17): t = i / 16 * 2 - 1; x = 58 * t; y = 26 * (1 - t * t) ** .6 + 1; I.spike((x, y + 3, 30 * (1 - t * t) + 6), (t * .8, 1, .55), 40 - 16 * abs(t), 3.8, (t * 12, 4, -14), blade(1.0, .6), up=FORE)
    for i in range(13): t = i / 12 * 2 - 1; x = 54 * t; y = -23 * (1 - t * t) ** .6 - 2; I.spike((x, y - 3, 28 * (1 - t * t) + 5), (t * .8, -1, .5), 25 - 10 * abs(t), 3.0, (t * 8, -3, -8), blade(1.0, .6), up=FORE)
    def f(p):
        d = B.smin(u(p, flat(1, .9)), l(p, flat(1, .9)), 3)
        for w in folds: d = B.smin(d, w(p), 2.4)
        return B.cut(d, B.ball(p.to((0, 0, 2)), 30.4), .8)
    a = carve('Watcher Lids', f, (-74, -62, -8), (74, 74, 48), M['chrome'], .55); b = carve('Watcher Lashes', I, (-84, -66, -6), (84, 88, 62), M['black'], .5); e = globe('Watcher Eye', (0, 0, 0), 13.2, eyeball(), 128); e.scale = (2.24, 2.24, 2.24); e.location = (0, 0, 2); return [a, b, e]


def boxpath(w, h, r, n=16): return [(sx * (w - r) + r * math.cos(a), sy * (h - r) + r * math.sin(a)) for sx, sy, a0 in ((1, 1, 0), (-1, 1, 90), (-1, -1, 180), (1, -1, 270)) for a in np.radians(np.linspace(a0, a0 + 90, n // 4 + 1))]


@piece
def thornframe(M):                                                  # round a long display: a frame that brambles have taken over
    R = random.Random(17); I, V_, N_ = Pile(1.6), Pile(.9), Pile(3.0); W, H, pi = 104, 44, math.pi; l = boxpath(W, H, 12, 24); C, ln = B.line([(x, y, 0) for x, y in l + [l[0]]], 720); T = B.unit(np.gradient(C, axis=0)); S = np.stack([T[:, 1], -T[:, 0], T[:, 2] * 0], 1); Z = V3(0, 0, 1); loop = lambda pile, w, h, r, rad, z, sec=None: pile.worm([(x, y, z) for x, y in (lambda q: q + [q[0]])([(a[0] + (b[0] - a[0]) * k / m, a[1] + (b[1] - a[1]) * k / m) for q in (boxpath(w, h, r, 24),) for a, b in zip(q, q[1:] + q[:1]) for m in (max(1, int(math.dist(a, b) / 7)),) for k in range(m)])], [rad] * (1 + sum(max(1, int(math.dist(a, b) / 7)) for q in (boxpath(w, h, r, 24),) for a, b in zip(q, q[1:] + q[:1]))), sec, FORE, 460)
    loop(I, W, H, 12, 7.0, 0, flat(1.0, .8)); loop(I, W - 9.5, H - 9.5, 6, 2.2, 3.0); loop(I, W - 13.6, H - 13.6, 4, 1.2, 1.2)
    for ph, turns, rad in ((0, 13, 2.5), (pi, 13, 2.2)):             # the vines
        n = 360; j = (np.arange(n + 1) * 719 // n); an = np.arange(n + 1) / n * turns * 2 * pi + ph; o = S[j] * np.cos(an)[:, None] + Z * np.sin(an)[:, None]; P = C[j] + o * 9.0 * (1 + .06 * np.sin(np.arange(n + 1) * .7))[:, None]; V_.worm(P.tolist(), [rad * (1 + .16 * math.sin(i * 1.9)) for i in range(n + 1)], n=900)
        for i in range(3, n - 2, 5):
            if o[i][2] > -.25 and float(o[i] @ S[j[i]]) > -.62: V_.spike(P[i], o[i] + T[j[i]] * R.choice((-.6, .6)), R.uniform(8, 13), 2.3, T[j[i]] * R.uniform(-3, 3))
    def crest(x, y, way, big, n, lean=.36, gap=.19):                 # a fan of thorns, each bent further out than the one before
        c, s = math.cos(way), math.sin(way); side = V3(-s, c, 0); N_.spike((x, y, 3), (c, s, .28), big, big * .125, (0, 0, 2))
        for k in range(1, n + 1):
            for m in (1, -1): a = way + m * k * lean; L = big * (1 - .185 * k); N_.spike(V3(x, y, 2.5) + side * m * big * gap * k, (math.cos(a), math.sin(a), .22), L, big * .118 * (1 - .10 * k), side * m * L * .34)
    crest(0, H + 4, pi / 2, 44, 4, .30, .17); crest(0, -H - 4, -pi / 2, 31, 3, .32, .20)
    for s in (0, 1): k = -1 if s else 1; crest(k * (W + 4), 0, pi if s else 0, 27, 2, .36, .24); [crest(k * (W - 1), v * (H - 1), math.atan2(v, k), 38, 2, .52, .20) for v in (1, -1)]
    a = carve('Frame', I, (-116, -56, -12), (116, 56, 16), M['iron'], .5); b = carve('Frame Vines', V_, (-134, -74, -28), (134, 74, 30), M['dark'], .5); c = carve('Frame Thorns', N_, (-150, -92, -14), (150, 100, 40), M['chrome'], .5); out = [a, b, c]; me = bpy.data.meshes.new('Glass'); pts = boxpath(W - 12, H - 12, 5, 24); me.from_pydata([(x, y, -1.0) for x, y in pts], [], [list(range(len(pts)))]); out.append(put(me, 'Frame Glass', mat('Screen', (.010, .002, .0015), 0, .16, coat=.5, coat_rough=.05), False)); n = 84; V, F = [], []
    for i in range(n):                                               # what could be on it
        x = (i / (n - 1) * 2 - 1) * (W - 20); h = 1.6 + 22 * abs(math.sin(i * .62) * math.sin(i * .117 + .4) * math.cos(i * 1.7 + 1) ** 2) ** .75; w = .62; b_ = len(V); V += [(x - w, -h, -.6), (x + w, -h, -.6), (x + w, h, -.6), (x - w, h, -.6)]; F.append((b_, b_ + 1, b_ + 2, b_ + 3))
    me = bpy.data.meshes.new('Wave'); me.from_pydata(V, [], F); out.append(put(me, 'Frame Wave', M['ember'], False)); return out


@piece
def grille(M):                                                      # somebody is behind the loudspeaker
    from human import Human, Jaw
    h, j = Human(cracks=0, frown=.45), Jaw(); K, DEEP = .80, .56; n = 420; g = np.linspace(-66, 66, n); X, Y = np.meshgrid(g, g, indexing='ij'); x, y = (X / K).ravel(), (Y / K - 10).ravel(); z = np.full(x.shape, 76.0)
    f = lambda P: np.minimum(h(P), j(P))
    for _ in range(46): d = np.broadcast_to(f(B.At(x.astype(F4), y.astype(F4), z.astype(F4), V3(0, -10, 0), 400.0)), x.shape); z = np.maximum(z - np.clip(d, -2, 12) * .9, -60)
    base = 3 * (1 - (X * X + Y * Y) / 66 ** 2); Z = np.maximum(z.reshape(n, n) * K * DEEP - 5, base); Z = Z + 0
    for _ in range(5): Z[1:-1, 1:-1] = (Z[1:-1, 1:-1] * 4 + Z[:-2, 1:-1] + Z[2:, 1:-1] + Z[1:-1, :-2] + Z[1:-1, 2:]) / 8
    Zx, Zy = np.gradient(Z, g[1] - g[0]); S = np.sqrt(1 + Zx ** 2 + Zy ** 2); look = B.rot((0, 0, 1), -8 + .45 * 24); PIT = 5.0
    def at(A_, u, v): a, b = np.clip((u + 66) / 132 * (n - 1), 0, n - 1.001), np.clip((v + 66) / 132 * (n - 1), 0, n - 1.001); i, k = a.astype(int), b.astype(int); fa, fb = a - i, b - k; return ((A_[i, k] * (1 - fa) + A_[i + 1, k] * fa) * (1 - fb) + (A_[i, k + 1] * (1 - fa) + A_[i + 1, k + 1] * fa) * fb).astype(F4)
    def mesh(p):
        r = np.sqrt(p.x * p.x + p.y * p.y); q = p.both(.3)
        if np.linalg.norm(p.c[:2]) - p.r > 66: return B.FAR
        s = at(S, p.x, p.y); d = (np.abs(p.z - at(Z, p.x, p.y)) - F4(1.25)) / np.minimum(s, F4(2.6)); a, b = F4(4.7), F4(4.7 * math.sqrt(3)); u1, v1 = p.x - a * np.round(p.x / a), p.y - b * np.round(p.y / b); u2, v2 = p.x - a * (np.floor(p.x / a) + F4(.5)), p.y - b * (np.floor(p.y / b) + F4(.5)); hole = np.sqrt(np.minimum(u1 * u1 + v1 * v1, u2 * u2 + v2 * v2)) - F4(1.62)
        eye = B.egg(q.to((16.6 * K, (-3.4 + 10) * K, 20), look), 9.4 * K, 8.0 * K, 60); nose = B.egg(q.to((3.6 * K, (-21 + 10) * K, 20), B.rot((0, 0, 1), 11)), 3.4 * K, 7.6 * K, 60); return B.smax(B.smax(B.smax(d, -hole, .5), -np.minimum(eye, nose), .6), r - F4(63), .5)
    a = carve('Grille Mesh', mesh, (-66, -66, -6), (66, 66, 40), M['dark'], .42, 200); ring = G.ring('Grille Ring', 61, 74, M['iron'], 18, 9, wide=.30, high=9, turn=math.pi / 18, loc=(0, 0, 0)); out = [a, ring]
    for i in range(9): t = 2 * math.pi * i / 9 + math.pi / 18; out.append(lathe('Grille Bolt', [(3.4, 6), (3.4, 10.8), (2.5, 12.2), (1.2, 12.4), (1.0, 11.6), (.001, 11.6)], M['mirror'], 6, loc=(68 * math.cos(t), 68 * math.sin(t), 0)))
    out.append(lathe('Grille Light', [(60, -7), (.001, -7)], M['ember'], 96)); return out


@piece
def knob(M):                                                        # the thing one turns most
    from human import Human, Jaw
    body = lathe('Knob', [(47, 0), (48, 1.5), (47, 4.5), (41, 8), (39.5, 10), (39.5, 33), (38, 36.5), (34.5, 38), (31.5, 37.2), (30, 35), (29.4, 32.4), (.001, 32.0)], M['black'], 480, teeth=40, depth=2.2, zone=lambda r, z: 1.0 if 11 < z < 34 and r > 36 else 0.0); ring = lathe('Knob Light', [(50.6, .2), (52.2, 1.4), (53.8, .2)], M['ember'], 160); dish = lathe('Knob Dish', [(29.6, 34.4)] + [(r, 33.5 + .34 * math.sin(r * 2.6)) for r in np.linspace(29, .4, 150)] + [(.001, 33.5)], M['satin'], 160); seat = lathe('Knob Seat', [(56, 0), (57.5, 2.4), (61, 3.6), (66, 2.6), (68, 0)], M['iron'], 160); I, N_ = Pile(2.2), Pile(1.0)
    for i in range(6):
        t = 2 * math.pi * i / 6 + math.pi / 6; c, s = math.cos(t), math.sin(t); P = lambda r, z, o=0: (r * c - s * o, r * s + c * o, z); I.worm([P(70, 0), P(63, 12), P(52, 27), P(45, 38)], [8.5, 7.2, 5.8, 4.8], flat(1, .9), up=(c, s, .6)); I.worm([P(60, 14.5), P(57, 19.5)], [8.6, 8.2], n=6); I.worm([P(50, 29), P(47.6, 32.6)], [6.8, 6.4], n=6); N_.worm([P(47, 35.5), P(40, 45), P(31, 45), P(24, 37.5)], [4.8, 4.4, 2.8, .15], blade(.9, 1.0), up=(-s, c, 0)); I.spike(P(69, 3), (c, s, .25), 15, 5.0, (0, 0, 5))
    a = carve('Knob Fingers', I, (-98, -98, -4), (98, 98, 48), M['chrome'], .5); b = carve('Knob Nails', N_, (-56, -56, 28), (56, 56, 54), M['mirror'], .45); ptr = B.Worm([(0, 6, 34.6), (0, 14, 35.2), (0, 27, 35.6)], [1.0, 2.6, .4], up=FORE); c_ = carve('Knob Pointer', lambda p: ptr(p, blade(1.0, .6)), (-6, 0, 30), (6, 30, 40), M['red'], .3); out = [body, ring, dish, seat, a, b, c_]; R_ = Matrix.Translation((0, -6.5, 33)) @ Matrix.Scale(.15, 4)
    for o in (carve('Knob Skull', Human(cracks=0), (-50, -56, -66), (50, 70, 66), M['chrome'], 1.1), carve('Knob Jaw', Jaw(), (-50, -90, -30), (50, 0, 60), M['chrome'], 1.1)): o.matrix_world = R_; out.append(o)
    return out


@piece
def fader(M):                                                       # a cap to push up and down, on its rail
    from human import Human, Jaw
    P_ = [(15, -46), (20, -34), (31, 14), (17, 42), (0, 45), (-17, 42), (-31, 14), (-20, -34), (-15, -46)]
    def coffin(p, k=0.0):
        d = None
        for (x0, y0), (x1, y1) in zip(P_, P_[1:] + P_[:1]): nx, ny = (y1 - y0), -(x1 - x0); l = math.hypot(nx, ny); nx, ny = nx / l, ny / l; s = 1 if nx * x0 + ny * y0 > 0 else -1; e = (p.x * F4(nx) + p.y * F4(ny)) * F4(s) - F4(abs(nx * x0 + ny * y0) - k); d = e if d is None else B.smax(d, e, 1.5)
        return d
    def cap(p):
        d = coffin(p); z = p.z; lid = B.smax(B.smax(d + np.maximum(0, z - F4(20)) * F4(.62), z - F4(30), 2.2), F4(6) - z, 1.4); groove = B.smax(np.abs(d + F4(5.0) + np.maximum(0, z - F4(20)) * F4(.62)) - F4(.8), F4(27.6) - z, .5); d = B.smax(lid, -groove, .7)
        for i in range(5): d = B.smin(d, B.rod(p, (-13 + i * .6, -18 - i * 5.2, 29.0), (13 - i * .6, -18 - i * 5.2, 29.0), 1.45), 1.2)
        return d
    a = carve('Fader Cap', cap, (-36, -50, 2), (36, 50, 36), M['black'], .45); out = [a]; R_ = Matrix.Translation((0, 14, 27)) @ Matrix.Scale(.245, 4)
    for o in (carve('Fader Skull', Human(cracks=0, frown=.3), (-50, -56, -66), (50, 70, 66), M['chrome'], .9), carve('Fader Jaw', Jaw(), (-50, -90, -30), (50, 0, 60), M['chrome'], .9)): o.matrix_world = R_; out.append(o)
    for x in (-1, 1): e = globe('Fader Eye', (x * 14.4 * .245, 14 - 4 * .245, 27 + 24 * .245), .95, M['red'], 24); out.append(e)
    I = Pile(1.2)
    for x in (-1, 1): I.worm([(x * 9, -118, 0), (x * 9, -40, 0), (x * 9, 40, 0), (x * 9, 118, 0)], [3.4] * 4, flat(1, 1), n=30)
    for y in (-1, 1): I.worm([(-13, y * 118, 0), (0, y * 121, 0), (13, y * 118, 0)], [5.0, 6.4, 5.0], n=12); I.spike((0, y * 120, 1), (0, y, .1), 26, 5.4, (0, 0, 0), spine_(1.0, .7, .2), up=FORE); [I.spike((x * 10, y * 119, 1), (x * .8, y, .1), 17, 4.0, (x * 5, 0, 0), spine_(1.0, .7, .2), up=FORE) for x in (-1, 1)]
    out.append(carve('Fader Rail', I, (-36, -152, -10), (36, 152, 12), M['iron'], .5)); slot = bpy.data.meshes.new('Slot'); slot.from_pydata([(-6, -116, -2), (6, -116, -2), (6, 116, -2), (-6, 116, -2)], [], [(0, 1, 2, 3)]); out.append(put(slot, 'Fader Light', M['ember'], False)); return out


@piece
def key(M):                                                         # for the key of the song
    I = Pile(1.6); N = 48; bow = lambda cx, cy, r, w: I.worm([(cx + r * math.cos(2 * math.pi * i / N), cy + r * math.sin(2 * math.pi * i / N), 0) for i in range(N + 1)], [w] * (N + 1), flat(1, .9), n=110); bow(0, 62, 15, 4.2); bow(-19, 46, 12, 3.6); bow(19, 46, 12, 3.6)
    for a in (90, 50, 130, 10, 170, 215, -35): c, s = math.cos(math.radians(a)), math.sin(math.radians(a)); big = a in (90, 10, 170); x, y = (0, 62) if 40 < a < 140 else ((19 if c > 0 else -19), 46); r = 15 if 40 < a < 140 else 12; I.spike((x + r * c, y + r * s, 0), (c, s, .12), 24 if big else 14, 4.0 if big else 3.0, (0, 4 if s >= 0 else -4, 0), spine_(1.0, .75, .2), up=FORE)
    I.worm([(0, 47, 0), (0, 30, 0), (0, -30, 0), (0, -92, 0)], [5.6, 4.2, 4.0, 4.0], n=40); I.spike((0, -90, 0), (0, -1, 0), 14, 4.2)
    for y, r in ((34, 7.4), (27, 6.4), (20, 5.8), (-46, 5.8), (-84, 5.6)): I.worm([(0, y + 1.3, 0), (0, y - 1.3, 0)], [r, r], n=6)
    twist = Pile(.5)
    for ph in (0, math.pi): twist.worm([(3.6 * math.cos(i * .42 + ph), 16 - i * 1.0, 3.6 * math.sin(i * .42 + ph)) for i in range(59)], [1.7] * 59, n=150)
    def bit(p):
        d = B.brick(p.to((17, -65, 0)), 14.5, 15, 2.6, 1.0)
        for x, y, w, h in ((17.5, -65, 3.0, 9.2), (25, -73.5, 3.2, 3.2), (25, -56.5, 3.2, 3.2), (32, -65, 4.0, 2.6), (12, -51, 2.6, 4.4), (12, -79, 2.6, 4.4)): d = B.cut(d, B.brick(p.to((x, y, 0)), w, h, 9, .8), .7)
        return d
    a = carve('Key', lambda p: B.smin(B.smin(I(p), twist(p), 1.0), bit(p), 1.4), (-54, -110, -10), (54, 108, 12), M['dark'], .45); gem = lathe('Key Gem', [(9.6, -2), (10.2, 0), (8.4, 4), (4.6, 6.4), (.001, 7.0)], bpy.data.materials.get('Red Glass') or redglass(), 8, loc=(0, 62, 0)); return [a, gem]
