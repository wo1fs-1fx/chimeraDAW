# The human skull, and what can become of it: MEMENTO (as it is), KING (crowned with thorns), CYCLOPS (one eye, tusks), MACHINE (rebuilt)
from shop import *

UP, OUT, FORE = (0, 1, 0), (1, 0, 0), (0, 0, 1)


def arc_teeth(l, rx, rz, zc, y, down=1, lift=0.0, sharp=(), big=1.0):               # teeth on the arch of a jaw. l: (angle, half width, length); down: 1 for the upper row, -1 for the lower
    T = []
    for i, (an, w, h) in enumerate(l):
        a = math.radians(an); at = V3(rx * math.sin(a), y + lift * (1 - math.cos(a)), zc + rz * math.cos(a)); R = B.rot((0, 1, 0), an * .9) @ (np.eye(3) if down > 0 else B.rot((0, 0, 1), 180)); T.append((at, R, tooth(w * big * .92, h * big, (2.6 if an < 45 else 3.6) * big, .9, i in sharp), h * big))
    return T


UPPER = [(6.6, 3.55, 9.2), (20, 3.05, 8.2), (33.5, 3.2, 10.2), (47.5, 3.3, 8.0), (61, 3.3, 7.4), (75, 4.0, 6.8), (90, 3.9, 6.2)]
LOWER = [(5.4, 2.6, 7.6), (16.5, 2.7, 7.8), (28.5, 3.0, 9.0), (42, 3.2, 7.4), (56.5, 3.3, 7.0), (72, 4.0, 6.4), (88, 3.9, 6.0)]


def onbone(x, y): return max(cz + rz * math.sqrt(max(0, 1 - (x / rx) ** 2 - ((y - cy) / ry) ** 2)) for cy, cz, rx, ry, rz in ((27, -9, 42, 37.5, 49), (22, 15, 35, 29, 30.5))) + .7


class Human:                                                        # the upper part of it, with what may be different from one to the next
    def __init__(s, eye=(16.6, -3.8, 46), socket=(11.8, 10.4, 17.5), brow=1.0, frown=0.0, teeth=UPPER, sharp=(), nose=True, cracks=1, eyes=True, wide=1.0):
        s.eye, s.sock, s.nose_, s.eyes = V3(*eye), socket, nose, eyes; s.look = B.rot((0, 0, 1), -15 + frown * 34) @ B.rot((0, 1, 0), 15)
        s.brow = B.Worm([(1, 1 - 5 * frown, 45), (9, 6 - 3 * frown, 46.5), (19.5, 9.4 + 2 * frown, 42.5), (28.5, 7 + 5 * frown, 33.5), (32.5, 0 + 4 * frown, 26.5)], [4.6, 5.6 * brow, 5.9 * brow, 5.2, 4.6], up=(0, .3, 1))
        s.zyg = B.Worm([(8, -18, 41.5), (18, -21.5, 39.5), (28.5, -18.5, 31), (36, -12, 13), (39.5, -8, -6), (38, -4, -20)], [4.6, 7.2, 7.8, 4.8, 3.4, 3.6], up=(0, 1, .2)); s.side = B.Worm([(29.5, -15, 31.5), (32, -4, 28.5), (31.5, 7, 28)], [6.6, 5.4, 6.2], up=(.5, 0, 1)); s.nose = B.Worm([(0, 5, 46.5), (0, -5, 50.5), (0, -13, 55)], [5.0, 4.0, 2.3], up=(0, .3, 1))
        s.line = B.Worm([(32.5, 6, 27), (37, 17, 15), (39.5, 32, -2), (32.5, 43, -20)], [1.9, 1.7, 1.4, .8], up=(1, 0, 0)); s.T = arc_teeth(teeth, 17.4, 21.0, 24.5, -41, 1, 2.2, sharp); s.gum = B.Worm([(17.2 * math.sin(math.radians(a)), -37.2 + 1.6 * (1 - math.cos(math.radians(a))), 24.2 + 20.4 * math.cos(math.radians(a))) for a in (0, 22, 45, 68, 92, 108)], [3.7, 3.7, 3.8, 4.2, 4.4, 2.2], up=UP)
        s.root = [B.Worm([tuple(at + V3(0, 1, -.4)), tuple(at + V3(-at[0] * .03, 7, -.9)), tuple(at + V3(-at[0] * .08, 14, -3))], [2.3, 1.9, .5]) for at, R, t, h in s.T[:5]]
        s.crack = [B.Worm([(x, y, onbone(x, y)) for x, y in l], [r * w for w in w_], n=60) for l, r, w_ in (([(24, 44), (19, 39.5), (18, 34), (11.5, 32), (9.5, 26), (3.5, 23.5), (1.5, 17)], 1.5, (1, .95, .8, .7, .55, .4, .1)), ([(24, 44), (24.5, 49), (19.5, 52.5), (20, 57)], 1.4, (1, .8, .6, .1)), ([(24, 44), (28, 39.5), (28.5, 33), (32, 29)], 1.4, (1, .8, .6, .1)), ([(18, 34), (22, 29), (21, 24)], 1.0, (1, .7, .1)), ([(11.5, 32), (6, 36), (5, 41)], .9, (1, .7, .1)))] if cracks else []
        s.sut = B.Worm([(38, 30, 0), (26, 52, 2), (0, 64, 4)], [.55, .6, .55]); s.sut2 = B.Worm([(0, 64, 2), (0, 62, -26), (0, 44, -50)], [.5, .6, .5])

    def body(s, q):
        d = B.egg(q.to((0, 27, -9)), 42, 37.5, 49); d = B.smin(d, B.egg(q.to((0, 22, 15)), 35, 29, 30.5), 12); d = B.smin(d, B.egg(q.to((0, 6, -32)), 33, 27, 29), 12); d = B.smin(d, B.egg(q.to((22, -2, 21)), 13, 14, 13), 7); d = B.cut(d, B.egg(q.to((54, 8, 20)), 17.5, 27, 26), 9)
        d = B.smin(d, B.egg(q.to((0, -15, 22)), 25.5, 25, 23.5), 8); d = B.smin(d, B.egg(q.to((0, -32, 25.5)), 19.6, 14, 20.4), 8); d = B.smin(d, s.zyg(q, lambda u, v, t, r: B.oval(u, v, r * .74, r)), 7.5); d = B.smin(d, B.egg(q.to((24, -17.5, 29)), 11.5, 8.5, 9.5), 8); d = B.smin(d, s.side(q, oval(.8)), 7); d = B.smin(d, s.nose(q), 4.5); d = B.smin(d, s.brow(q, oval(.86)), 9); d = B.smin(d, s.line(q), 3)
        d = B.smin(d, s.gum(q), 7)
        for w in s.root: d = B.smin(d, w(q), 3.2)
        return d

    def holes(s, d, q):
        d = B.cut(d, B.egg(q.to((35.5, -40, 30)), 12.5, 15, 18), 9)
        if s.eyes: e = q.to(s.eye, s.look); a, b, c = s.sock; d = B.cut(d, B.smax(B.egg(e, a * 1.16, b * 1.18, c * 1.06), B.brick(e, a, b, 40, b * .62), 2.4), 3.4); d = B.cut(d, B.egg(q.to(s.eye + V3(-2.4, -.4, -16)), 7.5, 7.0, 13), 5)
        if s.nose_: d = B.cut(d, B.egg(q.to((3.5, -21, 51), B.rot((0, 0, 1), 11)), 4.3, 9.0, 16), 1.7); d = B.smin(d, B.brick(q.to((0, -21, 33)), .55, 9, 10, .4), .9); d = B.smin(d, B.egg(q.to((0, -30.5, 46.5)), 1.6, 2.4, 3.4), 1.6)
        return d

    def __call__(s, p):
        q = p.both(.5); d = s.holes(s.body(q), q)
        for at, R, t, h in s.T: d = B.smin(d, t(q.to(at, R)), .5)
        for w in s.crack: d = B.cut(d, w(p), .5)
        d = B.cut(d, s.sut(q), .8); d = B.cut(d, s.sut2(q), .8); return d


class Jaw:
    def __init__(s, teeth=LOWER, sharp=(), chin=1.0, spikes=(), tusk=None):
        up = np.array([(0, .15, 1), (0, .15, 1), (0, .6, .8), (0, 1, .1), (0, 1, 0), (0, 1, 0)], float); s.bone = B.Worm([(35, -14, -15), (36.5, -29, -12), (34, -46, -5), (26.5, -58.5, 12), (15, -67, 28), (0, -70, 34.5)], [5.4, 7.6, 8.8, 7.8, 7.4, 7.6], up=up)
        s.cor = B.Worm([(35, -36, -3), (34, -22, 3), (32.5, -11, 5)], [5.4, 3.6, 1.2], up=(0, .2, 1)); s.head = B.Worm([(30.5, -12, -15), (38, -11, -15.5)], [3.6, 3.6]); s.alv = B.Worm([(26.5, -53, 4), (22, -56, 20), (12, -58, 33), (0, -58.5, 38)], [3.6, 3.8, 3.8, 3.6], up=UP); s.T = arc_teeth(teeth, 16.6, 19.2, 21.5, -56.0, -1, 1.5, sharp); s.chin = chin; s.sp, s.tusk = Pile(2.4), tusk
        for a, w, l, r in spikes: s.sp.spike(a, w, l, r)

    def __call__(s, p):
        q = p.both(.5); d = s.bone(q, lambda u, v, t, r: B.oval(u, v, r * .56, r * 1.05)); d = B.smin(d, s.cor(q, lambda u, v, t, r: B.oval(u, v, r * .5, r)), 4); d = B.smin(d, s.head(q), 3); d = B.smin(d, s.alv(q, oval(1.5)), 4); d = B.smin(d, B.egg(q.to((0, -72.5, 34.0)), 13.5 * s.chin, 8.6, 8.6), 12); d = B.smin(d, B.egg(q.to((8.0 * s.chin, -75.5, 32.0)), 6.4, 4.8, 6.4), 9); d = B.cut(d, B.egg(q.to((0, -66.5, 46)), 9, 3.2, 5), 5)
        for at, R, t, h in s.T: d = B.smin(d, t(q.to(at, R)), .5)
        if s.sp.w: d = B.smin(d, s.sp(q), 2.6)
        if s.tusk: d = B.smin(d, s.tusk(q), 1.8)
        return d


def swing(o, deg, at=(0, -12, -15)): o.matrix_world = Matrix.Translation(at) @ Matrix.Rotation(math.radians(deg), 4, 'X') @ Matrix.Translation(-Vector(at)); return o


@piece
def memento(M):                                                     # the clean one: polished like a mirror, soot in every hollow
    h = Human(); a = carve('Memento Skull', h, (-50, -56, -66), (50, 70, 66), M['chrome'], .55); b = swing(carve('Memento Jaw', Jaw(), (-50, -90, -30), (50, 0, 60), M['chrome'], .55), 7); eyes = [globe('Memento Eye', (x * 14.2, -4.4, 21), 3.6, M['ember'], 32) for x in (-1, 1)]; return [a, b, *eyes]


@piece
def king(M):                                                        # crowned with iron thorns, a third eye, fangs, and a beard of blades
    long = [(a, w, h * (1.55 if i == 2 else 1)) for i, (a, w, h) in enumerate(UPPER)]; h = Human(frown=.55, brow=1.25, teeth=long, sharp=(2,), cracks=1)
    def f(p): d = h(p); q = p.both(.5); d = B.smin(d, B.smax(B.hoop(q.to((0, 24, 44.5), B.rot((1, 0, 0), -12)), 8.4, 2.0, 1.3), -(p.z - 20), 1), 2.2); return B.cut(d, B.egg(q.to((0, 24, 46), B.rot((1, 0, 0), -12)), 7.0, 8.6, 8), 1.5)
    a = carve('King Skull', f, (-50, -60, -66), (50, 70, 66), M['dark'], .55); beard = [((0, -76, 38), (0, -1, .10), 34, 5.0), ((8, -76, 36), (.13, -1, .05), 27, 4.2), ((15.5, -72, 31), (.22, -1, 0), 22, 3.7), ((22.5, -66, 23), (.33, -1, -.05), 18, 3.3), ((29, -59, 13), (.45, -1, -.1), 15, 3.0)]
    b = swing(carve('King Jaw', Jaw(sharp=(2,), spikes=beard, chin=.9), (-50, -128, -30), (50, 0, 62), M['dark'], .55), 9)
    R = random.Random(4); I = Pile(2.0); N = 72; ring = [(43.5 * math.sin(2 * math.pi * i / N), 40 + 5.0 * math.cos(2 * math.pi * i / N), -8 + 52.5 * math.cos(2 * math.pi * i / N)) for i in range(N + 1)]
    for k, (r, w) in enumerate(((2.9, 0), (1.7, 2.6), (1.7, 2.6))): ph = k * math.pi; I.worm([(x * (1 + w * math.cos(9 * 2 * math.pi * i / N + ph) / 48), y + w * math.sin(9 * 2 * math.pi * i / N + ph), 0 + z * (1 + w * math.cos(9 * 2 * math.pi * i / N + ph) / 48)) for i, (x, y, z) in enumerate(ring)], [r] * (N + 1), n=160)
    for i in range(15):
        a_ = 2 * math.pi * i / 15; x, z = math.sin(a_), math.cos(a_); big = 46 if i % 3 == 0 else 27 if i % 3 == 1 else 31; I.spike((43.5 * x, 41 + 5 * z, -8 + 52.5 * z), (x * .30, 1, z * .30), big, 3.9 if i % 3 == 0 else 2.9, (x * (5 if i % 3 else 2), 0, z * (5 if i % 3 else 2)))
        for _ in range(2): b_ = a_ + R.uniform(-.2, .2); I.spike((43.5 * math.sin(b_), 40 + 5 * math.cos(b_), -8 + 52.5 * math.cos(b_)), (math.sin(b_) * R.uniform(.5, 1.2), R.uniform(-1, .3), math.cos(b_) * R.uniform(.5, 1.2)), R.uniform(8, 15), 1.7)
    c = carve('King Crown', I, (-62, 20, -76), (62, 98, 66), M['black'], .5); from faces import redglass
    gem = lathe('King Gem', [(6.0, 0), (6.9, 1.6), (5.8, 4.8), (3.2, 6.6), (.001, 7.1)], bpy.data.materials.get('Red Glass') or redglass(), 8); gem.matrix_world = Matrix.Translation((0, 24, 42.6)) @ Matrix.Rotation(math.radians(-12), 4, 'X') @ Matrix.Diagonal((1, 1.26, 1, 1)) @ Matrix.Rotation(math.radians(22.5), 4, 'Z'); eyes = [globe('King Pupil', (x * 14.8, -4, 25), 3.4, M['red'], 32) for x in (-1, 1)]; return [a, b, c, gem, *eyes]


@piece
def cyclops(M):                                                     # one eye as large as a gauge, and tusks
    h = Human(eyes=False, nose=False, cracks=1, brow=0.6, sharp=(2,)); lid = B.Worm([(0, 21, 52), (11, 18.5, 51), (21, 8, 43), (24, -6, 37), (16, -19, 41), (0, -23, 46)], [6.2, 6.0, 5.2, 4.6, 4.2, 4.0], up=(0, 0, 1)); furrow = [B.Worm([(0, 30 + k * 7, 50 - k * 3.2), (12, 31 + k * 7, 47 - k * 3.4), (24, 24 + k * 7, 38 - k * 3)], [2.3 - .3 * k, 2.2 - .3 * k, .5]) for k in range(3)]; nub = Pile(3)
    for i in range(6): t = i / 5; nub.spike((0, 44 + 19 * math.sin(t * 1.5), 36 - 62 * t), (0, .75 + .2 * t, .75 - 1.5 * t), 17 - 1.2 * i, 4.4 - .3 * i, (0, 3, -3))
    horns_ = Pile(3); horns_.worm([(33, 34, 10), (46, 40, 12), (57, 50, 18), (60, 64, 27)], [8, 6.6, 4.2, .2], up=(0, 0, 1)); horns_.worm([(39, 14, 0), (50, 13, 3), (58, 19, 10)], [5.6, 4.0, .2])
    def f(p):
        q = p.both(.5); d = h.body(q); d = B.smin(d, B.egg(q.to((0, -2, 30)), 27, 25, 22), 8); d = B.smin(d, lid(q, oval(.9)), 5); d = B.cut(d, B.egg(q.to((33, -38, 31)), 11.5, 15, 18), 7); d = B.cut(d, B.egg(q.to((0, -1, 52)), 17.2, 17.2, 27), 2.4)
        for k in (0, 1): d = B.cut(d, B.egg(q.to((3.0, -29.5, 50), B.rot((0, 0, 1), 24)), 2.1, 4.6, 12), 1.3)
        for w in furrow: d = B.smin(d, w(q), 3.0)
        for at, R, t, k in h.T: d = B.smin(d, t(q.to(at, R)), .8)
        d = B.smin(d, nub(q), 3.4); d = B.smin(d, horns_(q), 3.6)
        for w in h.crack: d = B.cut(d, w(p.to((12, 2, 0))), .7)
        return d
    a = carve('Cyclops Skull', f, (-68, -58, -70), (68, 86, 70), M['dark'], .55); tusk = Pile(1.5); tusk.worm([(13.5, -60, 34), (17, -49, 42), (20.5, -34, 46), (19.5, -20, 47)], [5.0, 4.6, 3.2, .2]); tusk.worm([(23, -58, 24), (28, -48, 30), (31.5, -38, 33)], [3.8, 3.0, .2])
    b = swing(carve('Cyclops Jaw', Jaw(tusk=tusk, chin=1.15), (-52, -90, -30), (52, 0, 64), M['dark'], .55), 8); ball = globe('Cyclops Eye', (0, -1, 28), 14.6, bpy.data.materials.get('Eyeball') or eyeball(), 96); return [a, b, ball]


def eyeball(name='Eyeball', at=(0, 0, 1)):                          # a wet eye that glows: a slit, an iris of threads, veins
    m = bpy.data.materials.new(name); m.use_nodes = True; T = Tree(m, None, 3.0) if False else None; n, l = m.node_tree.nodes, m.node_tree.links; b = n['Principled BSDF']; tc = n.new('ShaderNodeTexCoord'); sp = n.new('ShaderNodeSeparateXYZ'); l.new(tc.outputs['Object'], sp.inputs[0])
    def op(k, a, c=None, clamp_=False): q = n.new('ShaderNodeMath'); q.operation = k; q.use_clamp = clamp_; [(l.new(v, q.inputs[i]) if hasattr(v, 'node') else setattr(q.inputs[i], 'default_value', v)) for i, v in enumerate((a, c)) if v is not None]; return q.outputs[0]
    x, y = sp.outputs['X'], sp.outputs['Y']; r = op('SQRT', op('ADD', op('MULTIPLY', x, x), op('MULTIPLY', y, y))); ang = op('ARCTAN2', y, x); z = n.new('ShaderNodeTexNoise'); z.inputs['Scale'].default_value = 5; z.inputs['Detail'].default_value = 5; cb = n.new('ShaderNodeCombineXYZ'); l.new(op('MULTIPLY', ang, 5.0), cb.inputs[0]); l.new(op('MULTIPLY', r, .22), cb.inputs[1]); l.new(cb.outputs[0], z.inputs[0])
    slit = op('ADD', op('MULTIPLY', op('ABSOLUTE', x), 3.4), op('MULTIPLY', op('ABSOLUTE', y), .42)); iris = op('SUBTRACT', 1.0, op('DIVIDE', r, 8.6), True); glow = op('MULTIPLY', op('MULTIPLY', op('POWER', iris, .7), op('POWER', z.outputs[0], 2.2)), op('SUBTRACT', slit, 2.6, True)); b.inputs['Base Color'].default_value = (.030, .006, .004, 1); b.inputs['Roughness'].default_value = .06; b.inputs['Emission Color'].default_value = (*RED, 1); lp = n.new('ShaderNodeLightPath'); l.new(op('MULTIPLY', glow, op('SUBTRACT', 26.0, op('MULTIPLY', lp.outputs['Is Camera Ray'], 19.5))), b.inputs['Emission Strength']); return m


@piece
def machine(M):                                                     # what is left of him, rebuilt: a lens for an eye, headphones for ears, a grille for teeth, pistons for a jaw
    h = Human(cracks=0, teeth=[], frown=.2); G0 = lambda p: h.holes(h.body(p.both(.5)), p.both(.5)); cutl = [B.Worm([(0, 63, 12), (8, 55, 26), (8, 36, 41), (0.5, 26, 45)], [.9] * 4), B.Worm([(8, 36, 41), (22, 32, 36), (34, 26, 20)], [.9] * 3), B.Worm([(22, 32, 36), (25, 46, 24), (20, 58, 8)], [.9] * 3), B.Worm([(-34, 20, 22), (-20, 27, 38), (0.5, 26, 45)], [.9] * 3)]
    def f(p):
        q = p.both(.5); d = h.body(q); lid = B.smax(d - 1.7, B.brick(p.to((-19, 44, 30), B.rot((0, 1, 0), -24) @ B.rot((1, 0, 0), -36)), 11, 12, 22, 2), 1.0); d = h.holes(d, q)
        d = B.cut(d, B.egg(p.to((16.8, -3.4, 46)), 14.5, 14.5, 17), 1.2); d = np.minimum(d, lid) if not np.isscalar(lid) else d
        for w in cutl: d = B.cut(d, w(p), .6)
        mouth = B.brick(q.to((0, -39.5, 30)), 21, 6.5, 24, 3); d = B.cut(d, mouth, 1.2); return d
    a = carve('Machine Skull', f, (-52, -60, -66), (52, 70, 66), M['chrome'], .55); out = [a]; dark, steel = M['black'], M['iron']
    def turned(name, prof, m, at, look, seg=96): o = lathe(name, prof, m, seg); z = Vector(look).normalized(); o.matrix_world = Matrix.Translation(at) @ z.to_track_quat('Z', 'Y').to_matrix().to_4x4(); out.append(o); return o
    e, look = (17.6, -3.4, 33), (.20, .02, 1); turned('Lens Ring', [(9.4, -4), (9.6, 5), (10.6, 9.5), (12.6, 10.4), (14.4, 9.4), (15.0, 6), (15.2, 0), (15.2, -6)], M['mirror'], e, look); turned('Lens Ring 2', [(5.8, 3), (6.0, 6.0), (7.6, 7.4), (9.4, 6.2), (9.6, 2)], dark, e, look); turned('Lens', [(6.6, 2.6), (6.0, 4.4), (4.2, 6.0), (2.0, 6.9), (.001, 7.2)], M['red'], e, look); turned('Lens Back', [(9.8, -3), (.001, -3)], M['pit'], e, look)
    for i in range(6): t = math.radians(60 * i + 20); turned('Lens Screw', [(1.15, 0), (1.15, .8), (.8, 1.25), (.001, 1.3)], steel, Vector(e) + Vector((12.6 * math.cos(t), 12.6 * math.sin(t), 10.0 - .20 * 12.6 * math.cos(t))), look, 24)
    globe('Machine Pupil', (-14.6, -4, 24), 3.4, M['red'], 32); out.append(bpy.context.active_object)
    for i in range(-7, 8): x = i * 2.75; z = 24.5 + 22.0 * math.sqrt(max(0, 1 - (x / 23) ** 2)); bpy.ops.mesh.primitive_cylinder_add(vertices=20, radius=.95, depth=13.4, location=(x, -39.5, z - 1.5), rotation=(math.radians(90), 0, 0)); o = bpy.context.active_object; o.name = 'Grille'; o.data.materials.append(M['mirror']); [setattr(q, 'use_smooth', len(q.vertices) == 4) for q in o.data.polygons]; out.append(o)
    for y in (-32.6, -46.6):
        rail = B.Worm([(-22.5, y, 21), (-19, y, 34), (-10, y, 43.5), (0, y, 46.6), (10, y, 43.5), (19, y, 34), (22.5, y, 21)], [1.9, 2.3, 2.3, 2.3, 2.3, 2.3, 1.9], up=UP); out.append(carve('Grille Rail', lambda p, r=rail: r(p), (-30, y - 6, 10), (30, y + 6, 54), dark, .5))
    glow = globe('Throat', (0, -39.5, 27), 9, M['ember'], 32); glow.scale = (1.7, .5, .8); out.append(glow)
    jaw = Jaw(teeth=[], chin=1.05); gaps = [B.Worm([(17, -74, 34), (17.5, -62, 33), (17, -50, 32)], [1.0] * 3), B.Worm([(30, -70, 12), (31, -58, 12), (31, -46, 12)], [1.0] * 3)]
    def g(p):
        q = p.both(.5); d = jaw(p)
        for w in gaps: d = B.cut(d, w(q), .6)
        return d
    out.append(swing(carve('Machine Jaw', g, (-50, -90, -30), (50, 0, 60), M['dark'], .55), 4))
    for s in (-1, 1):
        def tube(name, pts, r, m, n=60, ribs=0): W = B.Worm([(s * x, y, z) for x, y, z in pts], [r] * len(pts), n=max(n, ribs * 6)); out.append(carve(name, lambda p, W=W: W(p, None if not ribs else (lambda u, v, t, q: np.sqrt(u * u + v * v) - q * (1 + .16 * np.sin(t * F4(ribs * 2 * math.pi))))), (-90, -90, -60), (90, 90, 70), m, .5)); return out[-1]
        rod_ = lambda name, a, b, r, m: tube(name, [a, tuple((V3(*a) + V3(*b)) / 2), b], r, m, 12); rod_('Piston', (33, -20, 22), (30, -42, 18), 2.6, steel); rod_('Piston Rod', (30.6, -38, 18.6), (28, -60, 14), 1.45, M['mirror']); tube('Cable', [(36, -2, -30), (47, -24, -22), (44, -50, -2), (30, -66, 14), (18, -72, 26)], 2.1, M['black'], 80, 46); tube('Cable 2', [(33, 6, -36), (50, -20, -30), (49, -48, -10), (34, -64, 6)], 1.4, M['iron'], 80)
        side = (s, 0, .06); at = (s * 40, 4, -6); turned('Cup', [(9, -7), (15.5, -5), (18.5, -1), (19.5, 4), (19.2, 8), (17.4, 11.2), (15.0, 12.0), (14.2, 11.0), (13.6, 8.6)], dark, at, side); turned('Cup Ring', [(14.6, 11.2), (15.4, 12.9), (16.8, 13.2), (17.9, 12.0), (18.2, 10.6)], M['mirror'], at, side); turned('Cone', [(14.0, 8.9), (11, 6.4), (6.6, 4.6), (6.2, 5.4), (4.4, 7.4), (.001, 8.2)], M['iron'], at, side)
        for i in range(12): t = 2 * math.pi * i / 12; c = Vector(at) + Vector((s * 6.5, 19 * math.cos(t), 19 * math.sin(t))); turned('Cup Spike', [(2.3, -1), (2.2, 0), (1.2, 3.8), (.001, 8.4)], M['mirror'], c, (s * .32, math.cos(t), math.sin(t)), 24)
    band = B.Worm([(40, 18, -7), (43, 44, -8), (30, 68, -9), (0, 77, -10)], [6.4, 6.0, 6.2, 6.6], up=(0, 0, 1)); out.append(carve('Headband', lambda p: band(p.both(.4), lambda u, v, t, r: B.smax(B.oval(u, v, r * .34, r), -(np.abs(np.abs(v) - F4(3.4)) - F4(.5)) * F4(1), .4)), (-56, 10, -24), (56, 86, 8), M['dark'], .5)); return out
