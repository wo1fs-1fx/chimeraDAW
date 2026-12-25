# Faces and mouths: ONI (a demon's mask), SCREAMER, LAMPREY (a mouth and nothing else), MASK (against gas), JANUS (one skull that looks both ways)
from shop import *
from human import Human, Jaw, UPPER, LOWER, swing, arc_teeth, eyeball
from wild import gore, tip

UP, FORE = (0, 1, 0), (0, 0, 1)


@piece
def oni(M):
    brow = [B.Worm([(2.5, 7 + k * 6.5, 38 - k * 1.2), (11, 11 + k * 7.0, 39 - k * 1.6), (23, 21 + k * 5.6, 31 - k * 2), (33, 27 + k * 3.6, 17 - k * 3)], [4.6 - k * .7, 6.4 - k * 1.3, 5.4 - k * 1.2, 1.2]) for k in range(3)]; nose = B.Worm([(0, 15, 34), (0, 3, 41), (0, -6, 47)], [6.0, 6.8, 7.0], up=FORE); wing = B.egg; fold = B.Worm([(10, -6, 40), (18, -13, 38), (25, -25, 31), (26, -40, 23)], [3.4, 4.2, 3.6, 1.4]); under = B.Worm([(7, 0, 37), (16, -3.5, 37), (26, 2, 27)], [2.0, 2.8, 1.2]); under2 = B.Worm([(9, -4, 38), (19, -8.5, 36), (29, -2, 25)], [1.4, 2.0, .8])
    lipu = B.Worm([(0, -16, 44), (10, -16.5, 43), (22, -18, 34), (31, -15, 22)], [3.6, 4.0, 3.6, 1.6]); lipd = B.Worm([(0, -43, 41), (11, -41, 39), (23, -33, 31), (31, -18, 22)], [4.2, 4.2, 3.6, 1.6]); hornw = [(16, 38, 18), (22, 52, 24), (33, 72, 24), (38, 96, 10)]; cheek = V3(23, -10, 25)
    tU = [fang((13.5, -17, 40), (14.6, -36, 45), 3.9, (.8, 0, 2.8)), fang((22, -17.5, 33), (23.6, -29, 36), 3.0, (.6, 0, 1.4))]; tD = [fang((17.5, -40, 35), (20.0, -10, 45), 4.6, (1.8, 0, 4.4)), fang((9.8, -42, 39), (10.4, -30, 43), 2.6, (.4, 0, 1.4))]; row = [(x, z) for x, z in ((2.4, 42.5), (7.0, 41.5), (18.2, 35.8))]; R = random.Random(2)
    def f(p):
        q = p.both(.4); d = B.egg(q.to((0, 10, -2)), 36, 41, 36); d = B.smin(d, B.egg(q.to((0, -32, 11)), 25, 23, 24), 12); d = B.smin(d, B.egg(q.to((0, -53, 24)), 13, 8, 12), 7)
        for w in brow: d = B.smin(d, w(q), 3.6)
        d = B.smin(d, nose(q, oval(.8)), 4.5); d = B.smin(d, B.egg(q.to((8.6, -7.4, 41.5)), 6.0, 5.0, 6.6), 3); d = B.cut(d, B.egg(q.to((5.6, -11.0, 47), B.rot((0, 0, 1), -20)), 3.6, 2.2, 7), 1.2); d = B.smin(d, B.egg(q.to(cheek), 9.5, 9.0, 11), 6); d = B.smin(d, fold(q), 3); d = B.smin(d, under(q), 2.4); d = B.smin(d, under2(q), 2.0)
        d = B.cut(d, B.egg(q.to((15.6, 5.2, 36), B.rot((0, 0, 1), 24)), 9.6, 5.8, 10), 1.8); d = B.smin(d, B.smax(B.egg(q.to((15.2, 4.8, 26.5)), 9.6, 8.0, 9.6), -B.egg(q.to((15.4, 4.6, 37), B.rot((0, 0, 1), 24)), 9.2, 5.0, 12), .8), 1.0)
        d = B.smin(d, lipu(q), 3); d = B.smin(d, lipd(q), 3); mouth = B.smax(B.egg(q.to((0, -26, 38)), 28, 12.5, 30), -(q.y + F4(39) - q.x * F4(.30)), 3); d = B.cut(d, mouth, 2.0); d = B.smin(d, B.egg(q.to((39, 6, -4), B.rot((0, 0, 1), -20)), 5, 13, 7), 4)
        for x, z in row: d = B.smin(d, B.smax(B.egg(q.to((x, -18.5, z)), 2.7, 7.4, 2.6), -(q.y + 25), .8), .9); d = B.smin(d, B.smax(B.egg(q.to((x * .92, -40.5, z - 1.6)), 2.5, 7.0, 2.4), q.y + 34.2, .8), .9)
        for w in tU + tD: d = B.smin(d, w(q), .9)
        return B.smax(d, -(p.z + 14), 2)
    a = carve('Oni Mask', f, (-56, -70, -18), (56, 60, 62), M['black'], .55); hn = G.horns(M['mirror'], ((17, 34, 20), (23, 47, 27), (34, 66, 30), (43, 88, 20), (43, 110, 4)), (9.5, 9.6, 7.8, 4.6, .3), 13, .22); eyes = [globe('Oni Eye', (x * 15.4, 4.9, 26.8), 8.0, bpy.data.materials.get('Mask Eye') or glare(), 64) for x in (-1, 1)]; back = globe('Oni Throat', (0, -28, 8), 1, M['ember'], 48); back.scale = (22, 9, 6)
    I = Pile(.6)                                                      # hair of blades, a beard, whiskers
    for i in range(30):
        t = i / 29 * 2 - 1; an = math.radians(90 - t * 108); L = (62 - 20 * abs(t)) * R.uniform(.75, 1.2); c, s = math.cos(an), math.sin(an); at = V3(33 * c, 10 + 38 * s, -8 - 5 * (i % 3)); w = R.uniform(-.16, .16); I.worm([at, at + L * V3(c * .36, s * .36, -.05), at + L * V3(c * .7 - s * w * .4, s * .7 + c * w * .4, -.20), at + L * V3(c - s * w * 1.1, s + c * w * 1.1, -.42)], [4.4, 5.4, 3.6, .2], spine_(1.1, .46, .34), up=FORE, n=22)
    for i in range(13): t = i / 12 * 2 - 1; L = 30 + 30 * (1 - abs(t)) ** .8 + (4 if i % 2 else 0); at = V3(t * 15, -54 - 5 * (1 - t * t), 27 - 7 * t * t); I.worm([at, at + V3(t * 1.0, -L * .30, 3), at + V3(-t * 4.5, -L * .66, 1), at + V3(-t * 11, -L, -4)], [3.4, 3.8, 2.6, .2], spine_(1.0, .7, .34), up=FORE, n=24)
    return [a, hn, *eyes, back, carve('Oni Hair', I, (-108, -128, -48), (108, 126, 42), M['dark'], .6)]


def glare():                                                        # a white-hot eye with a small black pupil
    m = bpy.data.materials.new('Mask Eye'); m.use_nodes = True; n, l = m.node_tree.nodes, m.node_tree.links; b = n['Principled BSDF']; tc = n.new('ShaderNodeTexCoord'); v = n.new('ShaderNodeVectorMath'); v.operation = 'DISTANCE'; l.new(tc.outputs['Object'], v.inputs[0]); v.inputs[1].default_value = (0, 0, 8.0); r = n.new('ShaderNodeValToRGB'); mr = n.new('ShaderNodeMapRange'); mr.inputs[2].default_value = 9; l.new(v.outputs['Value'], mr.inputs[0]); l.new(mr.outputs[0], r.inputs[0]); e = r.color_ramp.elements; e[0].position, e[0].color = .20, (0, 0, 0, 1); e[1].position, e[1].color = .27, (1.0, .10, .025, 1); z = e.new(.85); z.color = (.5, .012, .003, 1); b.inputs['Base Color'].default_value = (.02, .004, .003, 1); b.inputs['Roughness'].default_value = .08; l.new(r.outputs[0], b.inputs['Emission Color']); b.inputs['Emission Strength'].default_value = 1.7; return m


def on_face(x, y, up=.8): return max(cz + rz * math.sqrt(max(0, 1 - (x / rx) ** 2 - ((y - cy) / ry) ** 2)) for cy, cz, rx, ry, rz in ((-4, 10, 28, 30, 27), (-46, 8, 27.5, 35, 25), (26, -8, 33, 38, 42))) + up


@piece
def screamer(M):                                                    # skin drawn over a face until it tears: no eyes, and a mouth as large as a speaker
    R = random.Random(8); brow = B.Worm([(2, 24, 35), (11, 28, 34), (23, 25, 24), (30, 17, 12)], [4.0, 4.4, 4.0, 2.0]); nose = B.Worm([(0, 25, 34), (0, 12, 39), (0, 2, 44)], [4.4, 4.2, 5.0], up=FORE); cheek = B.Worm([(8, 1, 37), (18, 1, 32), (27, 5, 19), (31, 10, 2)], [3.4, 5.4, 4.6, 2.0]); strain = [B.Worm([(a, b, on_face(a, b)), ((a + d) / 2, (b + e) / 2, on_face((a + d) / 2, (b + e) / 2)), (d, e, on_face(d, e)), ((d + h) / 2, (e + i) / 2, on_face((d + h) / 2, (e + i) / 2)), (h, i, on_face(h, i, 0))], [1.5, 2.0, 2.2, 1.9, .5]) for a, b, c, d, e, g, h, i, j in ((17, 0, 36, 21, -16, 35, 21.5, -36, 28), (22, 2, 36, 25, -16, 29, 24.5, -42, 21), (27, 4, 30, 27.5, -14, 20, 26, -48, 12), (6, 31, 34, 10, 41, 31, 11, 55, 20), (14, 30, 31, 17, 40, 24, 18, 51, 10), (21, 27, 23, 24, 35, 11, 24.5, 44, -2), (13, 2, 38, 9, 7, 39, 4, 14, 38.5))]; lip = B.Worm([(0, -5, 44), (10, -8, 42), (18.5, -21, 36), (20, -42, 31), (15, -62, 31), (6, -72, 33), (0, -74, 34)], [3.0, 3.2, 3.2, 3.2, 3.4, 3.6, 3.6], n=50)
    teeth = [(fang((x, -7.5 - x * .16, 42 - x * x * .035), (x, -15.5 - x * .16, 43 - x * x * .035), 2.0 if k != 2 else 2.5)) for k, x in enumerate((2.1, 6.2, 10.4))] + [fang((x, -71 + x * .22, 33 - x * x * .03), (x, -64 + x * .22, 34.5 - x * x * .03), 1.9) for x in (1.9, 5.7, 9.6)]; tar = Pile(1.4)
    for x, z0, z1, r in ((-12, 36, 32, 1.2), (-6.5, 40, 33, .9), (3.6, 41, 34, 1.5), (9.0, 39, 33, 1.0), (14.2, 34, 31, 1.3), (-15.2, 33, 30, .9)): top, bot = -9.5 - abs(x) * .45, -70 + abs(x) * .42; k = R.uniform(-1.6, 1.6); tar.worm([(x, top + 2, z0), (x + k * .4, top * .7 + bot * .3, z0 - 1.5), (x + k, (top + bot) / 2, (z0 + z1) / 2 - 2), (x + k * .5, top * .25 + bot * .75, z1 - .5), (x * .96, bot - 2, z1)], [r * 3.4, r * 1.2, r * .62, r * 1.1, r * 3.2], n=40)
    neck = [B.Worm([(x, -66, 8), (x * 1.05, -88, 4), (x * .8, -112, 6)], [r, r * .9, r]) for x, r in ((5, 3.2), (13, 4.6), (22, 5.2))]
    def f(p):
        q = p.both(.4); d = B.egg(q.to((0, 26, -8)), 33, 38, 42); d = B.smin(d, B.egg(q.to((0, -4, 10)), 28, 30, 27), 14); d = B.smin(d, B.egg(q.to((0, -46, 8)), 27.5, 35, 25), 14); d = B.cut(d, B.egg(q.to((26.5, -24, 24), B.rot((0, 0, 1), 6)), 5.6, 17, 13), 3); d = B.smin(d, B.rod(q, (0, -62, -6), (0, -116, -10), 19, 23), 10); d = B.smin(d, brow(q), 5); d = B.smin(d, nose(q, oval(.7)), 5); d = B.smin(d, B.egg(q.to((5.2, 2.0, 41)), 3.6, 3.0, 4.2), 2.4); d = B.smin(d, cheek(q), 5)
        for w in neck: d = B.smin(d, w(q), 4)
        for w in strain: d = B.smin(d, w(q), 3.0)
        d = B.cut(d, B.egg(q.to((14.6, 14.5, 36), B.rot((0, 0, 1), -14)), 9.6, 8.6, 17), 3.4); d = B.cut(d, B.egg(q.to((3.6, -1.2, 47)), 1.9, 1.7, 5), .9); d = B.smin(d, lip(q), 3.6); d = B.cut(d, B.egg(q.to((0, -40, 38)), 16.8, 32, 34), 2.8)
        for w in teeth: d = B.smin(d, w(q), 1.0)
        d = B.smin(d, tar(p), 1.6); return B.smax(d, -(p.y + 104 + F4(4) * np.sin(p.x * F4(.35)) + F4(3) * np.sin(p.x * F4(.9) + p.z * F4(.5))), 1.5)
    a = carve('Screamer', f, (-44, -112, -56), (44, 70, 56), M['chrome'], .55); deep = globe('Screamer Throat', (0, -42, 3), 1, M['ember'], 48); deep.scale = (12, 24, 4); return [a, deep, *[globe('Screamer Eye', (x * 12.6, 14, 19), 2.4, M['red'], 24) for x in (-1, 1)]]


@piece
def lamprey(M):                                                     # rings of hooked teeth round a throat: whatever is round can live in it (a speaker, a gauge)
    R = random.Random(6); T = Pile(.9); folds = 30
    for ring, (n, r, z, L, w) in enumerate(((26, 60, 21, 18, 3.4), (24, 50, 18, 17, 3.2), (21, 40.5, 10, 15, 2.9), (17, 32, -1, 13, 2.6), (13, 25, -13, 11, 2.2))):
        for i in range(n): a = 2 * math.pi * (i + .5 * (ring % 2)) / n; c, s = math.cos(a), math.sin(a); l = L * R.uniform(.86, 1.12); T.worm([(c * (r + 3), s * (r + 3), z - 5), (c * (r - .5), s * (r - .5), z + l * .42), (c * (r - l * .34), s * (r - l * .34), z + l * .78), (c * (r - l * .92), s * (r - l * .92), z + l * .80)], [w * 1.25, w, w * .60, .12], n=18)
    Z = B.even
    prof = [(74, -22), (77, -6), (74, 10), (66, 20), (57, 19), (48, 12), (38, 0), (30, -14), (24, -30)]; P2 = np.array(prof, float); C, _ = B.line([(x, y, 0) for x, y in prof], 90); C = C[:, :2].astype(F4)
    def body(p):
        r = np.sqrt(p.x * p.x + p.y * p.y); a = np.arctan2(p.y, p.x); k = r / 77; w = F4(1.8) * np.cos(a * folds) * np.clip((r - 52) / 20, 0, 1) + F4(1.0) * np.cos(a * folds * 2 + F4(1)) * np.clip((66 - r) / 20, 0, 1)
        e = np.sqrt(((r[:, None] - C[:, 0]) ** 2 + (p.z[:, None] - C[:, 1]) ** 2).min(1)); return (e - F4(4.6) + w * F4(.55)) * F4(.86)
    def f(p):
        if np.linalg.norm(p.c) - p.r > 116: return B.FAR
        return body(p)
    a = carve('Lamprey', f, (-86, -86, -40), (86, 86, 46), M['black'], .6); hooks = carve('Lamprey Teeth', T, (-76, -76, -34), (76, 76, 46), M['mirror'], .5); I = Pile(.5); L = Pile(2.2)
    for i in range(20): a_ = 2 * math.pi * (i + .5) / 20; c, s = math.cos(a_), math.sin(a_); I.spike((75 * c, 75 * s, 2), (c, s, .28), 24 if i % 2 else 36, 4.6 if i % 2 else 5.6, (-s * 4, c * 4, 5), spine_(1.0, .8, .15), up=FORE)
    b = carve('Lamprey Thorns', I, (-118, -118, -22), (118, 118, 34), M['mirror'], .6); deep = lathe('Lamprey Throat', [(27, -32), (.001, -32)], M['ember'], 64); return [a, hooks, b, deep]


@piece
def mask(M):                                                        # two round windows (they fit two meters), a filter to breathe through
    noseb = B.Worm([(0, 30, 34), (0, 14, 40), (0, 0, 42)], [8, 8.5, 12], up=FORE); seam = [B.Worm([(0, 62, 8), (0, 48, 27), (0, 33, 35), (0, 18, 40)], [2.0, 2.2, 2.2, 1.6]), B.Worm([(34, 34, 8), (41, 14, 2), (38, -14, 4), (27, -36, 12), (10, -50, 20), (0, -53, 22)], [2.6, 3.0, 3.0, 3.0, 2.8, 2.8])]; fold = [B.Worm([(26 - k, -10 - k * 6, 27 - k * 2), (31 - k * 1.5, -14 - k * 6.5, 19 - k * 2), (34 - k * 2.2, -13 - k * 7, 9)], [1.5, 2.0, 1.0]) for k in range(4)]
    def f(p):
        q = p.both(.5); d = B.egg(q.to((0, 16, -10)), 39, 47, 45); d = B.smin(d, B.egg(q.to((0, -22, 8)), 30, 29, 27), 14); d = B.smin(d, noseb(q), 9); d = B.smin(d, B.rod(q, (0, -19, 16), (0, -21.5, 29), 18.5, 17.5), 7); d = B.smin(d, B.rod(q, (17.5, 14, 14), (20.5, 14.5, 29), 17.5, 17.5), 5); d = B.smin(d, B.rod(q, (24, -23, 14), (40, -30, 26), 11, 10.5), 6)
        for w in seam: d = B.smin(d, w(q), 1.8)
        for w in fold: d = B.smin(d, w(q), 2.0)
        return B.smax(d, -(p.z + 34), 2)
    a = carve('Mask Rubber', f, (-58, -66, -40), (58, 70, 60), bpy.data.materials.get('Hide') or hide(), .6); out = [a]
    def turned(name, prof, m, at, look, seg=128, **k): o = lathe(name, prof, m, seg, **k); z = Vector(look).normalized(); o.matrix_world = Matrix.Translation(at) @ z.to_track_quat('Z', 'Y').to_matrix().to_4x4(); out.append(o); return o
    for s in (-1, 1):
        at, look = Vector((s * 21.4, 14.6, 45)), Vector((s * .19, .02, 1)).normalized(); turned('Window Ring', [(12.4, 1), (12.6, 4.6), (13.8, 6.6), (15.8, 7.2), (17.8, 6.2), (18.8, 3.6), (19.0, 0), (19.0, -5)], M['chrome'], at, look); turned('Window Glass', [(12.8, 2.6), (10, 4.4), (6, 5.7), (.001, 6.3)], bpy.data.materials.get('Red Glass') or redglass(), at, look); x, y = look.orthogonal().normalized(), None; y = look.cross(x)
        for i in range(8): t = 2 * math.pi * i / 8 + .39; turned('Window Bolt', [(1.6, 0), (1.6, 1.0), (1.1, 1.7), (.001, 1.8)], M['iron'], at + look * 6.4 + (x * math.cos(t) + y * math.sin(t)) * 16.2, look, 6)
        p0, ax = Vector((s * 41, -30.5, 27)), Vector((s * .82, -.28, .50)).normalized(); turned('Can', [(12.5, -4), (13.6, -3), (13.6, 2), (15.4, 3.4), (15.8, 6), (15.8, 11), (14.6, 12.6), (15.8, 14.2), (15.8, 19), (14.6, 20.6), (15.8, 22.2), (15.8, 26), (14.8, 28), (13.0, 28.4), (12.4, 27.0), (.001, 27.0)], M['iron'], p0, ax)
        x, y = ax.orthogonal().normalized(), None; y = ax.cross(x)
        for r, n in ((3.6, 6), (7.4, 12), (10.6, 16)):
            for i in range(n): t = 2 * math.pi * i / n; turned('Can Hole', [(1.15, 0), (.001, .02)], M['ember'], p0 + ax * 27.15 + (x * math.cos(t) + y * math.sin(t)) * r, ax, 16)
    def straps(p):                                                   # two bands that lie on the head, each with a buckle
        q = p.both(.5); d = B.smin(B.egg(q.to((0, 16, -10)), 39, 47, 45), B.egg(q.to((0, -22, 8)), 30, 29, 27), 14); s = np.abs(d - F4(1.4)) - F4(1.5); e = None
        for y, z, n, far in ((30, 10, (0, .97, -.24), 20), (-5, 6, (0, .99, .10), 17)): w = np.abs((q.y - F4(y)) * F4(n[1]) + (q.z - F4(z)) * F4(n[2])) - F4(4.4); k = B.smax(B.smax(s, w, 1.0), q.z - F4(far), 1.0); e = k if e is None else np.minimum(e, k)
        for c, n in (((31.4, 31.0, 14), (.82, .24, .52)), ((36.2, -5.2, 10), (.93, -.10, .36))): b = q.to(c, B.facing(n)); e = np.minimum(e, B.smax(B.brick(b, 6.6, 6.8, 2.6, 1.4), -B.brick(b, 3.8, 4.2, 9, .8), .5))
        return B.smax(e, -(p.z + 33), 1)
    out.append(carve('Mask Straps', straps, (-56, -26, -38), (56, 62, 30), M['dark'], .5))
    look = Vector((0, -.16, 1)).normalized(); at = Vector((0, -23, 44)); turned('Valve', [(16.6, -2), (17.4, 0), (17.4, 5), (16.0, 7.4), (13.4, 8.2), (12.6, 7.0), (12.4, 4.0), (.001, 4.0)], M['chrome'], at, look)
    for i in range(-3, 4): t = i * 3.4; w = math.sqrt(12.2 ** 2 - t * t); y = Vector((0, 1, 0)) - look * look.y; y.normalize(); c = at + look * 6.2 + y * t; bpy.ops.mesh.primitive_cylinder_add(vertices=16, radius=.95, depth=2 * w, location=c, rotation=(0, math.radians(90), 0)); o = bpy.context.active_object; o.name = 'Valve Bar'; o.data.materials.append(M['mirror']); [setattr(q, 'use_smooth', True) for q in o.data.polygons]; out.append(o)
    glow = turned('Valve Light', [(12.0, 4.3), (.001, 4.4)], M['ember'], at, look); I = Pile(.6)
    for i in range(9): t = i / 8; I.spike((0, 63 - 20 * t * t + 2 * t, 6 - 44 * t), (0, 1 - .35 * t, .30 - 1.1 * t), 27 - 7 * abs(t - .35), 4.0, (0, 0, -7), spine_(.62, 1.3, .15), up=(1, 0, 0))
    out.append(carve('Mask Crest', I, (-8, 30, -70), (8, 104, 30), M['mirror'], .5)); return out


flat_ = lambda a, b: (lambda u, v, t, r: B.brick(B.At(u, v, u * 0, (0, 0, 0), 1e3), 1, 1, 1) if False else np.maximum(np.abs(u) - r * F4(a), np.abs(v) - r * F4(b)))


def hide():                                                         # old rubber: dull, dusty in the folds, cracked where it bends
    return iron('Hide', paint=(.020, .019, .018), bare=(.060, .055, .050), rough=.50, wear=.22, rust=.0, dirt=.5, scratch=.25, relief=.55, spots=.25, stain=.4)


def redglass(name='Red Glass', hot=1.05, fall=.62):                  # brightest where one looks straight into it, nearly black towards its edge
    m = mat(name, (.05, .001, .0005), 0, .05, emit=RED, power=.55, coat=1.0, coat_rough=.02); n, l = m.node_tree.nodes, m.node_tree.links; b = next(q for q in n if q.type == 'BSDF_PRINCIPLED'); w = n.new('ShaderNodeLayerWeight'); w.inputs[0].default_value = .5; r = n.new('ShaderNodeMapRange'); r.interpolation_type = 'SMOOTHSTEP'; r.inputs[1].default_value = .0; r.inputs[2].default_value = fall; r.inputs[3].default_value = hot; r.inputs[4].default_value = .035; l.new(w.outputs['Facing'], r.inputs[0]); l.new(r.outputs[0], b.inputs['Emission Strength']); return m


@piece
def janus(M):                                                       # one skull with two faces: whatever hangs between them is watched from both sides
    h, j = Human(cracks=1), Jaw(); out = []
    for s in (-1, 1):
        R = Matrix.Translation((s * 27, 0, 0)) @ Matrix.Rotation(math.radians(s * 68), 4, 'Y')
        f = lambda p, s=s: B.smax(h(p), -(p.z * F4(math.cos(math.radians(68))) + p.x * F4(s * math.sin(math.radians(68))) + 27 + 0), 1.0)
        a = carve('Janus Skull', h, (-50, -56, -66), (50, 70, 66), M['mirror' if s > 0 else 'black'], .6); b = swing(carve('Janus Jaw', j, (-50, -90, -30), (50, 0, 60), M['mirror' if s > 0 else 'black'], .6), 10); e = [globe('Janus Eye', (x * 14.4, -4, 24), 3.2, M['red'], 32) for x in (-1, 1)]
        for o in (a, b, *e): o.matrix_world = R @ o.matrix_world; out.append(o)
    ring = G.ring('Janus Crown', 20, 27, M['mirror'], 9, 24, wide=.34, high=8, turn=math.pi / 2, loc=(0, 42, 46)); em = globe('Janus Gem', (0, 42, 45), 19.5, bpy.data.materials.get('Red Glass') or redglass(), 96); em.scale = (1, 1, .30); return out + [ring, em]


# ------------------------------------------------------------------ the five that came with 0.13: JESTER, KRAKEN, DOCTOR, MINOTAUR, HELM. What they share is small hardware, laid on a skin wherever that happens to be
def hit(f, O, D, lift=0.0):                                          # where rays from O along D meet the skin of f, lifted off it by so much, and which way the skin faces there. What would pass it by lands on its rim
    O, D = np.broadcast_arrays(np.asarray(O, float).reshape(-1, 3), B.unit(np.asarray(D, float).reshape(-1, 3))); s = np.zeros(len(O)); at, best = s.copy(), np.full(len(O), 1e9)
    for _ in range(110): d = B.measure(f, O + D * s[:, None]).astype(float); k = np.abs(d) < best; at[k] = s[k]; best = np.minimum(best, np.abs(d)); s += np.clip(d, -4, 9) * .7
    P = O + D * at[:, None]; N = B.unit(B.slope(f, P)); return P + N * (lift - B.measure(f, P).astype(float)[:, None]), N


def onto(f, l, lift=0.0, far=100.0): l = np.asarray(l, float).reshape(-1, 2); return hit(f, np.c_[l, np.full(len(l), float(far))], (0, 0, -1), lift)          # the same, looked at from the front: at (x, y)


def lathed(P, N, prof, seg):                                          # the same small turned thing at every P (x, y, z, how large), its axis along N: its points and its triangles. prof: (radius, height), a radius of 0 is one point
    X = np.cross(N, np.where(np.abs(N[:, 1:2]) > .95, (0.0, 0.0, 1.0), (0.0, 1.0, 0.0))); X = B.unit(X); Y = np.cross(N, X); a = 2 * np.pi * np.arange(seg) / seg; V, F, at, old = [], [], 0, None; n = np.arange(len(P))[:, None]; j, j2 = np.arange(seg), (np.arange(seg) + 1) % seg
    for r, h in prof:
        c, k = P[:, None, :3] + P[:, 3, None, None] * h * N[:, None], P[:, 3, None, None] * r; ring = c + k * (np.cos(a)[None, :, None] * X[:, None] + np.sin(a)[None, :, None] * Y[:, None]) if r > 0 else c; m = ring.shape[1]; V.append(ring.reshape(-1, 3)); new = at + n * m + np.arange(m); at += len(P) * m
        if old is not None: F += [np.stack([old[:, j], old[:, j2], new[:, j2 % m]], -1).reshape(-1, 3)] if old.shape[1] > 1 else []; F += [np.stack([old[:, j % old.shape[1]], new[:, j2], new[:, j]], -1).reshape(-1, 3)] if m > 1 else []
        old = new
    return np.concatenate(V), np.concatenate(F)


def studs(name, P, N, prof, m, seg=10, crease=50, low=None, least=0.0):          # small turned things at many places, all of them one object: rivets, buttons, suckers. P: (x, y, z, how large). low: their shape where they are drawn live, with six sides, and least: how large one has to be for that (live.py)
    P, N = np.asarray(P, float).reshape(len(P), -1), B.unit(np.asarray(N, float)); P = P if P.shape[1] > 3 else np.c_[P, np.ones(len(P))]; V, F = lathed(P, N, prof, seg); me = bpy.data.meshes.new(name); me.from_pydata(V.tolist(), [], F.tolist()); o = put(me, name, m, True); me.set_sharp_from_angle(angle=math.radians(crease))
    o['P'], o['N'], o['low'], o['least'] = P.ravel().tolist(), N.ravel().tolist(), [float(x) for q in (low or [(prof[0][0], .05), (0, prof[-1][1] * .85)]) for x in q], float(least); return o


def maw(name='Maw', seen=1.05, edge=.05, cast=3.6):                   # a throat: hot in the middle, dying away towards its rim, and it lights what is round it like any other lamp of theirs
    m = bpy.data.materials.new(name); m.use_nodes = True; n, l = m.node_tree.nodes, m.node_tree.links; n.clear(); o, e, p, r, w, g = (n.new('ShaderNode' + k) for k in ('OutputMaterial', 'Emission', 'LightPath', 'MapRange', 'LayerWeight', 'MapRange')); e.inputs[0].default_value = (*RED, 1); w.inputs[0].default_value = .5; g.interpolation_type = 'SMOOTHSTEP'; g.inputs[1].default_value = .0; g.inputs[2].default_value = .62; g.inputs[3].default_value = seen; g.inputs[4].default_value = edge; r.inputs[3].default_value = cast
    l.new(w.outputs['Facing'], g.inputs[0]); l.new(g.outputs[0], r.inputs[4]); l.new(p.outputs['Is Camera Ray'], r.inputs[0]); l.new(r.outputs[0], e.inputs[1]); l.new(e.outputs[0], o.inputs[0]); return m


class Local:                                                       # where a spot is on the thing itself, so many units to one: x, y, how far from its middle, and round which way
    def __init__(s, T, R=1.0): q, w = T.n.new('ShaderNodeSeparateXYZ'), T.n.new('ShaderNodeTexCoord'); T.t.links.new(w.outputs['Object'], q.inputs[0]); s.T = T; s.x, s.y = (X(T.t, q.outputs[i]) / R for i in (0, 1)); s.r = (s.x * s.x + s.y * s.y) ** .5; s.a = s.y._n('ARCTAN2', s.x)
    def threads(s, round_, out, seed, detail=4): q = s.T.n.new('ShaderNodeTexNoise'); q.noise_dimensions = '4D'; q.inputs['Scale'].default_value = 1; q.inputs['Detail'].default_value = detail; q.inputs['Roughness'].default_value = .62; q.inputs['W'].default_value = seed; put_in(s.T.t, s.T.vec(s.a.cos() * round_, s.a.sin() * round_, s.r * out), q.inputs['Vector']); return X(s.T.t, q.outputs[0])          # noise that runs from the middle outwards


def shine(T, glow, white, cast, **k): c = X(T.t, T.n.new('ShaderNodeLightPath').outputs['Is Camera Ray']); return T.into(Metallic=0, Emission_Color=T.mix(white, RED, (1, .20, .09)), Emission_Strength=glow * c + (1 - c) * cast, **k)          # one light for the eye that looks at it, so bright here and that dark there, and white where it is hottest. Another, even one for whatever stands round it


def stare(name, R, pupil=.22, rim=.70, cast=5.0, seed=0.0, lie=None):  # an eye that burns: a black hole, a white-hot thread round it, an iris of embers that ends in a dark rim, and veins in what is left. lie: half as wide and half as high as that its pupil is, and pointed at both ends
    m = bpy.data.materials.new(name); T = Tree(m, None, seed); q = Local(T, R); r = q.r; ember = ((q.threads(6.5, 2.4, 1.0) - .5) * 2.6 + .5).sat(); vein = (1 - ((q.threads(2.6, 1.3, 7.0, 3) - .5) * 7).abs()).sat() ** 3; inside = 1 - r.step(rim - .09, rim + .02)
    if lie: k = (lie[0] ** 2 + lie[1] ** 2) / (2 * lie[1]); away = (q.x * q.x + (q.y.abs() + (k - lie[1])) ** 2) ** .5 - k
    else: away = r - pupil
    hole = away.step(0, .035); thread = (1 - ((away - .085) / .085).abs()).sat() ** 1.3
    return shine(T, hole * (inside * (thread * 1.55 + (1 - (r / rim) ** 2).sat() ** .7 * (.26 + ember * ember * 1.10) + .05) + (1 - inside) * (.030 + vein * .16)), thread * hole * .85, cast, Base_Color=(.030, .004, .003), Roughness=.05)


def coals(name='Coals', wide=.42, high=.40, down=.30, hot=1.5, base=.70, cast=3.6, seed=0.0):          # a fire deep in a throat: coals that glow unevenly and go out towards its rim, white-hot low in the middle. wide, high, down: where, on a ball of size 1
    m = bpy.data.materials.new(name); T = Tree(m, None, seed); q = Local(T); k = (1 - (q.x / wide) ** 2 - ((q.y + down) / high) ** 2).sat() ** 1.5
    return shine(T, (1 - q.x * q.x * .92 - q.y * q.y).sat() ** .8 * (.22 + ((T.noise(.085, 5, .62, seed=4) - .38) * 3.2).sat() * .95) * base + k * hot + .02, k * min(1.0, hot), cast, Base_Color=(0, 0, 0), Roughness=1)


def signal(name='Signal Glass', R=12.3, bulb_=.34, ribs=(.835, .610, .385), cast=2.6):          # glass cut like that of a signal lamp, so thick that only its ribs catch the light: deep red, dirty towards its rim, and behind the middle of it a bulb that is white hot
    m = bpy.data.materials.new(name); T = Tree(m); q = Local(T, R); r = q.r; hot = (1 - (r / bulb_) ** 2).sat() ** 1.5; edge = sum(((1 - ((r - k) / .040).abs()).sat() ** 1.6 * w for k, w in zip(ribs, (.50, .80, 1.1))), hot * 0); dirt = 1 - ((T.noise(.35, 5, .65, seed=2) - .46) * 3.4).sat() * r * .75
    return shine(T, ((1 - r * r).sat() ** .8 * .42 + edge + .03) * dirt + hot * 1.7, hot, cast, Base_Color=(.05, .004, .003), Roughness=.07)


def bead(name='Bead', hot=1.35, cast=1.6):                           # small lamps, too many to have a middle each that one could ask for: they are hot where one looks straight into them
    m = bpy.data.materials.new(name); T = Tree(m); w = T.n.new('ShaderNodeLayerWeight'); w.inputs[0].default_value = .5; k = 1 - X(T.t, w.outputs['Facing']); core = k.step(.80, .97); return shine(T, k.sat() ** 1.7 * .62 + .02 + core * hot, core * .9, cast, Base_Color=(.05, .004, .003), Roughness=.07)


# ------------------------------------------------------------------ what they are drawn as where they are live (live.py). Most of it is the fine shape thinned, and that is well for a cheek. A blade, a plate, a pipe or a brim is better made of few triangles from the start: its edges stay edges
def alive(o, *l, **k):                                               # o is drawn as these parts. Where they lie is where they are in the room. ribs: they carry ribs that the page draws (1 wound like a rope, 2 one ring after the other; pipe and drum say how many), 3 seams, 4 the dents of a hammer, 5 a skin between rays. As: a metal of the page's own
    p = B.join(*l); N, V, U = p.normals().reshape(-1, 3), p.V[p.F].reshape(-1, 3), (p.UV if p.UV is not None else np.zeros((len(p.F), 3, 2))).reshape(-1, 2); m = np.repeat(p.mat > 0, 3); _, i, j = np.unique(np.round(np.c_[V, N, U, m], 3), axis=0, return_index=True, return_inverse=True)
    o['V'], o['W'], o['U'], o['F'], o['M'] = V[i].ravel().tolist(), N[i].ravel().tolist(), U[i].ravel().tolist(), j.ravel().tolist(), m[i].astype(int).tolist(); [o.__setitem__(a, b) for a, b in k.items()]; return o
def solid_(name, m, *l, **k): p = B.join(*l); me = bpy.data.meshes.new(name); me.from_pydata(p.V.tolist(), [], p.F.tolist()); o = alive(put(me, name, m, False), p, **k); o['live'] = 1; o.hide_render = True; return o          # something that is there only where it is live
def piece_(o, name, which): me = o.data; F = np.array([p.vertices[:] for p in me.polygons]); V = np.empty(len(me.vertices) * 3); me.vertices.foreach_get('co', V); V, F = B.tidy(V.reshape(-1, 3), F[which(V.reshape(-1, 3)[F].mean(1))]); n = bpy.data.meshes.new(name); n.from_pydata(V.tolist(), [], F.tolist()); q = put(n, name, me.materials[0], True); q['live'] = 1; q.hide_render = True; return q          # those of its triangles, to be thinned by themselves
def still(o): o['still'] = 1; return o                                # and something that is only in the pictures


def leaf(a, way, long, r, bend, w=1.30, h=.70, n=6, hollow=.40):
    a = V3(*a); d = B.unit(V3(*way)); q = V3(*bend); p = B.sweep([a - d * r * .6, a + d * long * .35 + q * .10, a + d * long * .7 + q * .42, a + d * long + q], [r * 1.1, r * .84, r * .46, .12], lambda t, r: np.array([(r * w, 0), (0, r * h), (-r * w, 0), (0, -r * h)]), n, FORE, ends=(False, True))          # a blade with a spine, along the line of Pile.spike
    C, e = p.V[p.F], (p.F % 4 % 2 == 0)[..., None]; k = (C * e).sum(1) / np.maximum(e.sum(1), 1) - (C * ~e).sum(1) / np.maximum((~e).sum(1), 1); k = B.unit(k - (k @ d)[:, None] * d)[:, None]; p.N = B.unit(p.normals() + hollow * np.where(e, -k, k)); return p          # its two sides ground hollow: each of them mirrors a whole sweep of the room, not one grey spot of it


def pipe(W, n=24, seg=8, ribs=None, wound=False, ends=(0, 1), flat=1.0):          # a pipe along W, with more rings where it bends. ribs(t): how many of them there are up to t, and how high they stand there
    c = np.linalg.norm(np.diff(W.C, axis=0), axis=1); k = np.arccos(np.clip((W.T[1:] * W.T[:-1]).sum(1), -1, 1)); w = np.r_[0, np.cumsum(c / c.sum() + .8 * k / max(k.sum(), 1e-6) + 1e-6)]; m = len(W.C) - 1; e = np.interp(ends, np.linspace(0, 1, m + 1), w); x = np.interp(np.linspace(e[0], e[1], n), w, np.arange(m + 1)); i = np.minimum(x.astype(int), m - 1); f = (x - i)[:, None]; at = lambda Q: Q[i] * (1 - f) + Q[i + 1] * f; C, B_, N_, T_, r = at(W.C), at(W.B), at(W.N), at(W.T), at(W.R[:, None])
    a = 2 * np.pi * np.arange(seg + 1) / seg; D = np.cos(a)[None, :, None] * B_[:, None] + flat * np.sin(a)[None, :, None] * N_[:, None]; s = np.interp(x, np.arange(m + 1), np.r_[0, np.cumsum(c)]); V = C[:, None] + r[:, :, None] * D; O = B.unit(np.cos(a)[None, :, None] * B_[:, None] + np.sin(a)[None, :, None] * N_[:, None] / flat - T_[:, None] * np.gradient(r[:, 0], s)[:, None, None])
    j, k = np.meshgrid(np.arange(n - 1), np.arange(seg), indexing='ij'); q = (j * (seg + 1) + k).ravel(); F = np.concatenate([np.stack([q, q + 1, q + seg + 2], 1), np.stack([q, q + seg + 2, q + seg + 1], 1)]); g = np.array([ribs(t) if ribs else (0, 0) for t in x / m], float); U = np.stack([np.repeat(g[:, :1] / 64, seg + 1, 1), np.repeat(a[None] / (2 * np.pi), n, 0) if wound else np.repeat(g[:, 1:], seg + 1, 1)], -1).reshape(-1, 2); return B.Part(V.reshape(-1, 3), F, 0, N=O.reshape(-1, 3)[F], UV=U[F])


def drum(at, axis, prof, seg=24, ribs=None): R = B.facing(B.unit(V3(*axis)), (0, 0, 1)); a = 2 * np.pi * np.arange(seg) / seg; p = B.loft(np.array([np.stack([r * np.cos(a), r * np.sin(a), np.full(seg, h)], 1) @ R.T + V3(*at) for r, h in prof])); p.N = B.shade(p.V, p.F, 50); p.UV = None if ribs is None else np.stack([np.interp((p.V[p.F] - V3(*at)) @ R[:, 2], [prof[0][1], prof[-1][1]] if prof[0][1] < prof[-1][1] else [prof[-1][1], prof[0][1]], [0, ribs / 64]), np.ones((len(p.F), 3))], -1); return p          # turned on the lathe: (radius, height) along its axis


def dome(f, at, n=(28, 14), far=90.0, sewn=0):                        # a skin over what is round: every point of a globe drops towards `at` until it meets f. sewn: of how many pieces, from the top down
    a, b = 2 * np.pi * np.arange(n[0]) / n[0], np.pi * np.arange(1, n[1]) / n[1]; D = np.concatenate([[(0, 1, 0)], np.stack([np.outer(np.sin(b), np.sin(a)), np.repeat(np.cos(b)[:, None], n[0], 1), np.outer(np.sin(b), np.cos(a))], -1).reshape(-1, 3), [(0, -1, 0)]]); V, N = hit(f, V3(*at) + D * far, -D); k = np.arange(n[0]); l = (k + 1) % n[0]; at_ = lambda r: 1 + r * n[0]
    F = [np.stack([0 * k, at_(0) + k, at_(0) + l], 1)] + [q for r in range(n[1] - 2) for q in (np.stack([at_(r) + k, at_(r + 1) + k, at_(r + 1) + l], 1), np.stack([at_(r) + k, at_(r + 1) + l, at_(r) + l], 1))] + [np.stack([at_(n[1] - 2) + k, 0 * k + len(V) - 1, at_(n[1] - 2) + l], 1)]; F = np.concatenate(F); o = D[F]; q = np.arctan2(o[..., 0], o[..., 2]) / (2 * np.pi) * sewn % max(1, sewn); q = np.where(q < q.max(1, keepdims=True) - sewn / 2, q + sewn, q); p = np.abs(o[..., 1]) > .9999; q = np.where(p, (q * ~p).sum(1, keepdims=True) / 2, q); return B.Part(V, F, 0, N=N[F], UV=np.stack([q / 64, 0 * q], -1) if sewn else None)


RIVET, HEX = [(1.0, -.5), (1.0, .10), (.86, .46), (.52, .72), (0, .80)], [(1.0, -.5), (1.0, .55), (.82, .74), (.40, .78), (.34, .60), (0, .60)]
NUT = [(1.0, -.5), (1.0, .42), (.76, .56), (.68, .95), (.38, 1.24), (0, 1.32)]          # a nut with a cap
SPIKE, HOOP = [(1.0, -.5), (1.10, .0), (1.02, .26), (.60, .52), (.34, 1.35), (.14, 2.1), (0, 2.5)], [(.90, -.34), (1.12, -.26), (1.22, 0), (1.12, .26), (.90, .34)]          # a pointed stud, and a ring on a thing as thick as 1


class Quilt:                                                        # the section of something stuffed and sewn: diamonds with a seam between them, as many round it as n, and each `long` times as long as it is wide, however thick the thing is there. From `calm` on it is smooth: small diamonds are nothing but noise
    def __init__(s, W, n=6, long=1.4, deep=.2, calm=9.0): s.calm = calm; l = np.r_[0, np.cumsum(np.linalg.norm(np.diff(W.C, axis=0), axis=1))]; k = n / (2 * math.pi * np.maximum(W.R, .8) * long); s.W, s.n, s.deep = W, n, deep; s.at = np.linspace(0, 1, len(W.C)); s.ph = np.r_[0, np.cumsum((k[1:] + k[:-1]) / 2 * np.diff(l))]
    def __call__(s, u, v, t, r): a = np.arctan2(v, u) * F4(s.n / 2); h = np.interp(t, s.at, s.ph).astype(F4) * F4(math.pi); k = F4(s.deep) * (1 - B.step(t, s.calm - .12, s.calm + .04)); return np.sqrt(u * u + v * v) - r * (1 - k + k * np.sqrt(np.abs(np.sin(a + h) * np.sin(a - h))))
    def buttons(s, t0=.06, t1=.94):                                   # where its seams cross: a place, a size and a direction for every button
        P, N = [], []
        for d in range(1, int(2 * s.ph[-1])):
            t = float(np.interp(d / 2, s.ph, s.at)); j = min(t * (len(s.at) - 1), len(s.at) - 1.001); i = int(j); f = j - i; c, b, u, r = (q[i] * (1 - f) + q[i + 1] * f for q in (s.W.C, s.W.B, s.W.N, s.W.R))
            for e in range(2 * s.n):
                if t0 < t < t1 and (e - d) % 2 == 0: a = e * math.pi / s.n; o = math.cos(a) * b + math.sin(a) * u; P.append((*(c + o * r * (1 - s.deep)), .40 + .075 * r)); N.append(o)
        return P, N
    def two(s, o, m):                                                  # a fool wears two colours: every other diamond of o is of the metal m
        me = o.data; C = np.empty(len(me.polygons) * 3); me.polygons.foreach_get('center', C); C = C.reshape(-1, 3); W, best, sign = s.W, np.full(len(C), 1e9), np.zeros(len(C), bool)
        for i, (a, d, l2) in enumerate(zip(W.a, W.d, W.l2)): t = np.clip((C - a) @ d / l2, 0, 1); v = C - a - t[:, None] * d; e = np.linalg.norm(v, axis=1); k = e < best; best[k] = e[k]; g = np.arctan2(v @ W.N[i], v @ W.B[i]) * s.n / 2; h = np.interp((i + t) / len(W.d), s.at, s.ph) * math.pi; sign[k] = (np.sin(g + h) * np.sin(g - h) < 0)[k]
        return dye(o, m, sign)


def dye(o, m, which): me = o.data; me.materials.append(m); me.polygons.foreach_set('material_index', which.astype(np.int32)); me.update(); return o          # those of its faces are of the metal m


def rope(n, twist, deep=.16): return lambda u, v, t, r: np.sqrt(u * u + v * v) - r * (F4(1 - deep) + F4(deep) * np.abs(np.cos(np.arctan2(v, u) * F4(n / 2) + t * F4(twist * math.pi))))


@piece
def jester(M):                                                      # for whatever bounces: a grin from ear to ear on a puppet's jaw, and a cap of three horns with a bell on each
    yu, yl = (lambda x: F4(-23) + F4(15) * (x / F4(29)) ** 2), (lambda x: F4(-45) + F4(37) * (x / F4(29)) ** 2)
    nose = B.Worm([(0, 14, 32), (0, 6, 41), (0, -4, 51), (0, -13, 58), (0, -19, 57)], [4.4, 5.2, 6.0, 5.6, 2.2], up=FORE); brow = B.Worm([(3, 15, 37), (11, 25, 35), (23, 27, 27), (31.5, 16, 15)], [3.4, 4.6, 4.2, 1.4]); brow2 = B.Worm([(3, 13, 37.5), (11, 19.5, 36.5), (23, 24, 28), (32.5, 20, 14)], [3.8, 5.0, 4.4, 1.4]); chin = B.Worm([(0, -44, 30), (0, -55, 35), (0, -65, 44), (0, -69, 54)], [13, 11, 7.0, 2.4], up=FORE); fold = B.Worm([(8, -9, 42), (19, -6, 37), (29, -5, 26), (34.5, -12, 13), (32, -28, 8)], [2.0, 3.2, 3.4, 3.0, 1.0])
    def whole(p):                                                    # his face before it is cut: skull, cheeks, brows, one of them raised, a nose with a hook in it
        q = p.both(.5); d = B.egg(q.to((0, 6, -2)), 33, 42, 34); d = B.smin(d, B.egg(q.to((0, -24, 9)), 27, 25, 25), 12); d = B.smin(d, B.egg(q.to((19.5, -2.5, 25)), 10.5, 7.8, 10), 5); d = B.smin(d, chin(q), 7); d = B.smin(d, nose(q, oval(.82)), 4); d = B.smin(d, B.egg(q.to((5.8, -7.5, 45)), 5.0, 4.2, 6.0), 3); d = B.cut(d, B.egg(q.to((4.2, -10.5, 48), B.rot((0, 0, 1), -20)), 2.0, 1.5, 6), .9); d = B.smin(d, fold(q), 3.4)
        return B.smin(d, brow(p.to((0, 0, 0), np.diag((-1.0, 1, 1)))), 3.2) if p.c[0] < -p.r - 6 else B.smin(d, brow2(p), 3.2) if p.c[0] > p.r + 6 else B.smin(B.smin(d, brow(p.to((0, 0, 0), np.diag((-1.0, 1, 1)))), 3.2), brow2(p), 3.2)
    xs = np.linspace(0, 28.4, 9); up_, lo_ = (onto(whole, np.c_[xs, w(xs)], -1.0)[0] for w in (lambda x: yu(x) + 1.4, lambda x: yl(x) - 1.0)); lipu, lipl = B.Worm(up_, np.linspace(3.3, 2.0, 9), n=50), B.Worm(lo_, np.linspace(3.5, 2.0, 9), n=50); T = []
    x = 0.0
    for i, w in enumerate((3.8, 3.3, 3.0, 2.5, 1.7)): x += w; z = 1 + 30.5 * math.sqrt(1 - (x / 30.5) ** 2); a = math.degrees(math.atan2(x / 30.5 ** 2, (z - 1) / 30.5 ** 2)); a_, b_ = float(yu(x)), float(yl(x)); m = (a_ + b_) / 2; T.append((V3(x, a_ + 2.5, z), B.rot((0, 1, 0), a * .8), tooth(w * .93, a_ + 2.5 - m, 3.2, .9), V3(x, b_ - 2.5, z - .6), B.rot((0, 1, 0), a * .8) @ B.rot((0, 0, 1), 180), tooth(w * .93, m - b_ + 2.5, 3.0, .9))); x += w
    def mouth(q): return B.smax(B.smax((q.y - yu(q.x)) * F4(.86), (yl(q.x) - q.y) * F4(.80), 1.6), B.smax(q.x - F4(29.5), F4(4) - q.z, 2), 1.6)
    def jawed_(q, g): return B.smax(B.smax((q.x - F4(23.6) - (q.y + F4(24)) * F4(.20)) * F4(.98), (q.y - (yu(q.x) + yl(q.x)) * F4(.5)) * F4(.8), .8), F4(-4) - q.z, .8) + F4(g)
    eye = lambda q: B.egg(q.to((14.8, 9.4, 38), B.rot((0, 0, 1), 6)), 10.8, 8.6, 14); lids = lambda q: B.smax(B.egg(q.to((14.9, 8.8, 24.6)), 9.5, 9.3, 9.5), -B.smax(B.egg(q.to((15.2, 9.6, 34), B.rot((0, 0, 1), 9)), 9.0, 6.3, 12), -B.egg(q.to((14.8, -.4, 36)), 12.5, 6.6, 16), .8), .7)
    def f(p):
        q = p.both(.5); d = B.smin(B.smin(whole(p), lipu(q), 2.6), lipl(q), 2.6); d = B.smin(B.cut(d, eye(q), 1.6), lids(q), .9); d = B.cut(d, mouth(q), 1.4)
        for i, (at, R, t, *_) in enumerate(T): e = t(q.to(at, R)) if i != 1 else t(p.to(at, R)); d = B.smin(d, e, .8)          # one is missing
        return B.cut(d, jawed_(q, -.5), .7)
    def g(p):
        q = p.both(.5); d = B.smin(B.smin(whole(p), lipu(q), 2.6), lipl(q), 2.6); d = B.cut(d, mouth(q), 1.4)
        for *_, at, R, t in T[:4]: d = B.smin(d, t(q.to(at, R)), .8)
        return B.smax(d, jawed_(q, .5), .7)
    a = carve('Jester Face', f, (-44, -76, -42), (44, 56, 66), M['chrome'], .5); b = swing(carve('Jester Jaw', g, (-32, -78, -10), (32, -6, 66), M['chrome'], .5), 7, (0, -10, -8)); eyes = [globe('Jester Eye', (s * 14.9, 9.0, 24.4), 8.0, bpy.data.materials.get('Fool Eye') or stare('Fool Eye', 8.0), 64) for s in (-1, 1)]; deep = globe('Jester Throat', (0, -27, 0), 1, bpy.data.materials.get('Coals') or coals(), 64); deep.scale = (27, 17, 15); out = [a, b, *eyes, deep]
    # the cap: a hood with a heart cut into it for the face, a cord along its edge, and out of the hood three stuffed horns. A fool wears two colours: one half of him is black and the other bright, whatever is on it the other way round, and the horn in the middle has both
    fire = bpy.data.materials.get('Bell Fire') or maw('Bell Fire', 1.15, .06, 3.0); HORN = [('Left', 'black', [(-12, 20, -8), (-29, 44, -7), (-50, 52, -3), (-67, 40, 4), (-75, 18, 10), (-79, 1, 13)], [22, 21, 16.5, 11.0, 6.8, 3.4]), ('Right', 'mirror', [(12, 20, -8), (29, 45, -7), (51, 55, -3), (70, 45, 4), (79, 24, 10), (84, 8, 13)], [22, 21, 16.5, 11.0, 6.8, 3.4]), ('Middle', 'black', [(0, 30, -10), (-9, 58, -8), (-11, 84, -4), (-1, 102, 2), (15, 106, 8), (28, 98, 12)], [21, 19.0, 14.6, 9.8, 6.4, 3.4])]; cuff = []
    def bell(p):                                                     # hollow, with a slit from side to side and a hole at either end of it
        r = np.sqrt(p.x * p.x + p.y * p.y + p.z * p.z); d = np.abs(r - F4(10.2)) - F4(.8); d = B.smin(d, B.hoop(p.to((0, .6, 0), B.rot((1, 0, 0), 90)), 10.9, .9, 1.3), 1.0); e = np.minimum(B.brick(p.to((0, -8, 0)), .85, 6.6, 14, .3), np.minimum(B.rod(p, (0, -2.2, -14), (0, -2.2, 14), 2.0), B.rod(p, (0, -9.5, -9), (0, -9.5, 9), .9))); return B.smin(B.cut(d, e, .5), B.rod(p, (0, 10, 0), (0, 13.5, 0), 3.4, 2.6), 1.2)
    for side, mt, pts_, rad in HORN:
        W = B.Worm(pts_, rad, up=FORE, n=90); sew = Quilt(W, 4, 1.45, .22, .66); lo, hi = W.C.min(0) - 24, W.C.max(0) + 24; o = carve(f'Jester Horn {side}', lambda p, W=W, sew=sew: W(p, sew), lo, hi, M[mt], .5); out.append(sew.two(o, M['mirror']) if side == 'Middle' else o); other = M['black' if side == 'Right' else 'mirror']; out.append(studs(f'Jester Buttons {side}', *sew.buttons(.20, .62), RIVET, other, low=[(1, .1), (0, .9)], least=.8)); i = [int(t * 89) for t in (.72, .79, .86, .93)]; o = studs(f'Jester Rings {side}', np.c_[W.C[i], W.R[i] + .25], W.T[i], HOOP, other, 48, 60, [(.95, -.32), (1.22, 0), (.95, .32)]); o['sides'] = 10; out.append(o); j = 27; cuff.append((B.Worm(W.C[:j:3], W.R[:j:3] * 1.03, n=20), W.C[j - 1], B.facing(W.T[j - 1]), W.R[j - 1]))
        way = W.T[-1] * .55 + V3(0, -.45, 0); at = W.C[-1] + B.unit(way) * 13.6; R = np.eye(4); R[:3, :3] = B.facing(B.unit(np.cross((1, 0, 0), -B.unit(way))) if abs(way[0]) < .9 else FORE, -way); R[:3, :3] *= 1.2; R[:3, 3] = at; o = carve(f'Jester Bell {side}', bell, (-13, -13, -13), (13, 18, 13), M['mirror'], .3); o.matrix_world = Matrix(R.tolist()); out.append(o); out.append(globe(f'Jester Light {side}', tuple(at), 9.0, fire, 32))
    def hood(p): q = p.both(.5); d = B.egg(q.to((0, 8, -9)), 41.5, 49, 42); d = B.smin(d, B.egg(q.to((0, -34, -8)), 34, 26, 30), 12); o = B.smin(np.sqrt((q.x - F4(16.5)) ** 2 + (q.y - F4(12)) ** 2) - F4(22.5), B.smax(q.x - F4(37), q.y - F4(10), 4), 6); return d, B.smax(o, F4(2) - q.z, 2)
    skin_ = lambda p: hood(p)[0]; edge = B.line([(0, 27.6), (4, 30.6), (10, 33.6), (17, 34.5), (25, 32.8), (32, 27.6), (36.6, 19), (38.2, 9), (37.8, -3), (35, -17), (31.6, -30), (27.6, -42), (21, -52)], 40)[0]; hem = B.Worm(np.concatenate([(onto(skin_, edge * (-1, 1), .2)[0])[:0:-1], onto(skin_, edge, .2)[0]]), [2.2] + [3.2] * 77 + [2.2], up=FORE, n=260)
    way = np.gradient(edge, axis=0); row = (edge + B.unit(np.stack([-way[:, 1], way[:, 0]], 1)) * 7.4)[4:21:4]; P, N = onto(skin_, np.concatenate([row, row * (-1, 1)]))
    def cap(p):
        d, o = hood(p)
        for w, c, R, r in cuff: d = B.smin(d, w(p), 6)
        return B.cut(d, o, 1.5)
    def rings_(p):
        d = B.FAR
        for w, c, R, r in cuff: e = B.hoop(p.to(c, R), r * 1.03, 2.9, 1.3); d = e if d is B.FAR else d if e is B.FAR else np.minimum(d, e)
        return d
    down = np.array([(0, 29.5), (-.5, 35), (-1.6, 41), (-3.4, 47), (-6, 53), (-9, 60)], float); seam = B.Worm(onto(cap, down, .5)[0], [1.0, 1.9, 2.1, 2.1, 2.1, 2.0], up=FORE, n=60)          # where the two halves are sewn together
    robe = carve('Jester Hood', lambda p: B.smin(cap(p), rings_(p), 1.4), (-46, -66, -54), (46, 74, 40), M['black'], .5); C = np.empty(len(robe.data.polygons) * 3); robe.data.polygons.foreach_get('center', C); C = C.reshape(-1, 3); dye(robe, M['mirror'], (C[:, 0] > np.interp(C[:, 1], down[:, 1], down[:, 0])) ^ (B.measure(rings_, C) < .4))
    ruff, few_, P2, N2 = (Pile(.5), Pile(.5)), ([], []), [], []
    for i, a in enumerate((24, 53, 82)):                              # a collar of six leaves of steel
        for s in (-1, 1): d = B.unit(V3(s * math.sin(math.radians(a)), -math.cos(math.radians(a)), .16)); p0 = V3(0, -36, -6) + d * V3(18, 12, 10); LF = (p0, d, (50, 50, 44)[i], 9.4, (s * 3, 6 * i - 4, 24 - 4 * i)); few_[i % 2].append(leaf(*LF)); ruff[i % 2].spike(*LF, spine_(1.30, .70, .15), up=FORE)
    out += [robe, alive(carve('Jester Collar', ruff[0], (-80, -104, -40), (80, 10, 50), M['black'], .55), *few_[0], ribs=4), alive(carve('Jester Collar Middle', ruff[1], (-80, -104, -40), (80, 10, 50), M['chrome'], .55), *few_[1], ribs=4), alive(carve('Jester Hem', lambda p: hem(p, rope(3, 44)), (-44, -54, -20), (44, 42, 44), M['mirror'], .45), pipe(hem, 56, 6, lambda t: (44 * t, 1), True), ribs=1), alive(carve('Jester Seam', lambda p: seam(p, rope(3, 16)), seam.C.min(0) - 4, seam.C.max(0) + 4, M['mirror'], .4), pipe(seam, 7, 6, lambda t: (16 * t, 1), True), ribs=1), studs('Jester Studs', np.c_[P, np.full(len(P), 2.1)], N, SPIKE, M['mirror'], 20, 50, [(1.05, 0), (.45, .8), (0, 2.4)])]; return out


def curl(at, way, long, turn, p=2.2, z=(0, 0), wave=0.0, n=26):       # a line that rolls itself up: from `at` towards `way` (degrees, 0 to the right, 90 up), by `turn` degrees in all and most of it near its end. z: how far it comes forward on its way, and how that bends
    t = np.linspace(0, 1, n); a = np.radians(way + turn * t ** p + wave * np.sin(t * 9)); s = long / (n - 1); return np.stack([at[0] + np.r_[0, np.cumsum(np.cos(a[1:]) * s)], at[1] + np.r_[0, np.cumsum(np.sin(a[1:]) * s)], at[2] + z[0] * t + z[1] * t * t], 1)


@piece
def kraken(M):                                                      # for whatever flows: a wet dome with a fin like a spade, eyes whose pupils lie, a beak, and arms that roll themselves up, with a lamp in every sucker
    wet = bpy.data.materials.get('Wet Chrome') or chrome('Wet Chrome', v=.44, rough=.055, dirt=.55, rust=.0, pits=.3, beaten=.20)
    brow = B.Worm([(3, 9, 39), (13, 16, 38), (27, 18, 28), (39, 9, 11), (43, -7, -5)], [4.0, 7.0, 7.2, 5.4, 1.8], n=170); crease = B.Worm([(1, 20, 38), (13, 26, 35), (27, 28, 23), (37, 20, 6)], [1.6, 3.8, 3.6, 1.2], n=150); ray = [((7, 92, -16), (27, 97, -16)), ((13, 82, -16), (42, 84, -16)), ((16, 70, -16), (54, 68, -16)), ((16, 58, -16), (59, 50, -15))]; RAY = [B.Worm([a, tuple((V3(*a) + V3(*b)) / 2 + V3(0, 2.5, 0)), b], [3.0, 2.0, .2]) for a, b in ray]
    def fin(q): d = B.egg(q.to((18, 77, -16), B.rot((0, 0, 1), -48)), 41, 20, 3.2); return B.smax(d, -B.egg(q.to((58, 27, -16)), 33, 31, 30), 1.2)
    def dome(q): d = B.egg(q.to((0, 26, -8)), 36, 46, 40); d = B.smin(d, B.egg(q.to((0, 70, -16)), 16, 40, 17), 18); return B.smin(d, B.egg(q.to((0, -14, 2)), 31, 27, 34), 14)
    def flow(q, d):                                                  # water has run down him for so long that he is made of it: thin ridges with wide valleys between
        a = np.arctan2(q.x, q.z + F4(26)); y = q.y; w = .5 + .5 * np.sin(a * F4(13) + np.sin(y * F4(.055) + F4(.6)) * F4(1.7) + F4(1.57)); w2 = .5 + .5 * np.sin(a * F4(31) - np.sin(y * F4(.083)) * F4(2.3) + y * F4(.03)); k = np.clip((y - 14) / 24, 0, 1); return d - (F4(3.0) * w ** 3 * k + F4(.7) * w2 ** 2 * (F4(.4) + F4(.6) * k)).astype(F4) + F4(.8) * k
    beak = B.Worm([(0, -20, 26), (0, -21, 39), (0, -30, 47), (0, -42, 44)], [9.5, 10, 7.0, .4], up=FORE, n=130); under = B.Worm([(0, -48, 26), (0, -48, 37), (0, -41, 42), (0, -35, 40.5)], [8.5, 8.2, 5.2, .4], up=FORE, n=110); peak = B.Worm([(0, 86, -16), (0, 107, -17), (0, 127, -22)], [13, 7.5, .3], n=110); MO = (0, -34, 33)
    def f(p):
        q = p.both(.5); d = flow(q, dome(q)); d = B.smin(B.smin(d, fin(q), 5), peak(q), 5)
        for r in RAY: d = B.smin(d, r(q), 2)
        d = B.smin(B.smin(d, crease(q), 4), brow(q), 4); d = B.cut(d, B.egg(q.to((20.5, 3, 34)), 12.4, 9.8, 15), 2.2); d = B.smin(d, B.smax(B.egg(q.to((20.5, 1.5, 20.5)), 14.4, 13.8, 14.2), -B.smax(B.egg(q.to((20.5, 2.4, 32), B.rot((0, 0, 1), 12)), 12.4, 8.6, 17), -B.egg(q.to((19, 15.5, 34), B.rot((0, 0, 1), 20)), 16, 7.6, 20), 1), 1), 1.6)          # an eye, and the heavy lids over it
        v = q.to(MO); a = np.arctan2(v.x, v.y); d = B.smin(d, B.hoop(v, 13.5, 5.2, 1.0) - F4(1.3) * np.abs(np.cos(a * F4(9))) + F4(.6), 3.5); return B.cut(d, B.egg(q.to((0, -34, 38)), 11.5, 11.5, 16), 2)          # a ring of folds, and in it his beak
    out = [still(carve('Kraken Skin', f, (-68, -56, -60), (68, 131, 48), wet, .45))]; out.append(piece_(out[0], 'Kraken Face', lambda C: C[:, 1] < np.interp(np.abs(C[:, 0]), (0, 13, 27, 37, 45), (24, 29, 31.5, 26, 24)))); a = np.radians(np.r_[np.linspace(-108, 108, 53), 135, 165, 195, 225, 252]); Y_ = np.r_[23, np.linspace(35, 84, 14), 90, 96, 102, 108, 114, 120, 125.8]; bare = lambda p: (lambda q: B.smin(flow(q, dome(q)), peak(q), 5))(p.both(.5)); L = []; NL = []
    for y in Y_: z = -16 - 6 * max(0, y - 107) / 20; d = np.stack([np.sin(a), 0 * a, np.cos(a)], 1); q, w = hit(bare, V3(0, y, z) + d * 70, -d); L.append(q); NL.append(w)
    e = B.loft(np.array(L)); u = {tuple(np.round(v, 5)): n for v, n in zip(np.concatenate(L), np.concatenate(NL))}; e.N = np.array([u[tuple(np.round(v, 5))] for v in e.V])[e.F]; out.append(solid_('Kraken Mantle', wet, e, B.Part([*L[-1], (0, 127, -22)], [(i, (i + 1) % len(a), len(a)) for i in range(len(a))])))
    def spade(p):
        q = p.both(.3); d = fin(q)
        for r in RAY: d = B.smin(d, r(q), 2)
        return d
    fins = B.cast(lambda p: spade(p.to((0, 0, 22))), (-68, 28, -2), (68, 108, 14), 620, .6, True, 0, bevel=0).move((0, 0, -22)); x, y = np.abs(fins.V[fins.F][..., 0]), fins.V[fins.F][..., 1]; h = [a[1] + (b[1] - a[1]) * (x - a[0]) / (b[0] - a[0]) for a, b in ray]; h = [h[0] + 12, *h, h[3] - 12]; q = sum(np.clip((a - y) / (a - b), 0, 1) for a, b in zip(h, h[1:])); fins.UV = np.stack([q / 8, 0 * q + 1], -1)          # how many of its rays lie above a point
    out.append(solid_('Kraken Fins', wet, fins, ribs=5)); iris = bpy.data.materials.get('Deep Eye') or stare('Deep Eye', 13.0, rim=.68, lie=(.58, .165), seed=5.0)
    for s in (-1, 1): o = globe('Kraken Eye', (s * 20.5, 1.8, 20.5), 13.0, iris, 64); o.matrix_world = Matrix.Translation(o.location) @ Matrix.Rotation(math.radians(-6 * s), 4, 'Y') @ Matrix.Rotation(math.radians(7 * s), 4, 'Z'); out.append(o)
    out.append(carve('Kraken Beak', lambda p: B.smax(beak(p, spine_(1.05, 1.0, .5)), B.egg(p.to((0, -31, 36)), 12.5, 17, 24), 1), (-16, -46, 10), (16, -6, 60), M['black'], .3, 5000)); out.append(swing(carve('Kraken Jaw', lambda p: B.smax(under(p, spine_(1.05, 1.0, .5)), B.egg(p.to((0, -44, 34)), 11.5, 13, 22), 1), (-14, -62, 10), (14, -30, 56), M['black'], .3, 4000), 9, (0, -44, 22))); out.append(globe('Kraken Throat', (0, -35, 27), 1, bpy.data.materials.get('Gullet') or coals('Gullet', .80, .80, 0, .22, .95), 64)); out[-1].scale = (12, 12, 12)
    # drops of water on him, and the large ones where it collects
    R_ = random.Random(5); l = [(R_.uniform(-33, 33), R_.uniform(32, 74)) for _ in range(60)]; l = [q for q in l if abs(q[0]) < 34 - max(0, q[1] - 32) * .56]; A_, N_ = onto(f, l, -.1); k = [R_.choice((.7, .9, 1.2, 1.7, 2.3)) for _ in l]; out.append(studs('Kraken Drops', np.c_[A_, k], N_, [(1, -.3), (1, .02), (.94, .22), (.78, .42), (.5, .56), (0, .62)], M['mirror'], 14, 80, [(1, -.1), (0, .62)], 1.0))
    # his arms: where they begin, where to, how long, how far they roll up
    ARM = [((11, -17, 0), -14, 142, 330, 2.8, (14, 20), 12.0), ((-11, -17, 0), 197, 146, -350, 2.7, (14, 22), 12.0), ((9, -22, 6), -44, 127, 300, 2.5, (30, 0), 11.0), ((-9, -22, 6), 226, 123, -335, 2.7, (28, 2), 11.0), ((7, -24, 8), -69, 119, 285, 2.9, (36, -8), 10.0), ((-7, -24, 8), 251, 127, -270, 2.6, (38, -8), 10.0), ((3, -28, 6), -86, 95, -330, 2.7, (44, -8), 9.0), ((-4, -28, 6), 268, 89, 345, 2.8, (46, -6), 9.0)]
    for side, own in (('Right', (0,)), ('Left', (1,)), ('Lower Right', (2, 4)), ('Lower Left', (3, 5)), ('Middle', (6, 7))):          # in five groups: live, they sway one after the other
        P, N, arms = [], [], []
        for at, way, long, turn, pw, z, r in (ARM[i] for i in own):
            L = curl(at, way, long, turn, pw, z, 5); t = np.linspace(0, 1, len(L)); W = B.Worm(L, r * (1 - t) ** .85 + 1.1, up=FORE, n=90); arms.append(W); e = np.r_[0, np.cumsum(np.linalg.norm(np.diff(W.C, axis=0), axis=1))]; x, k = 21.0, 0
            while x < e[-1] - 3:
                i = min(int(np.searchsorted(e, x)), len(W.C) - 2); T_ = W.T[i]; inside = np.cross((0, 0, 1), T_) * np.sign(turn); a = math.radians(34 if k % 2 else 66); o = B.unit(inside * math.cos(a) + V3(0, 0, 1) * math.sin(a)); r_ = W.R[i]; P.append((*(W.C[i] + o * r_ * .93), max(.9, r_ * .40))); N.append(o); x += max(1.7, r_ * .52); k += 1
        def g(p, arms=arms):
            d = B.FAR
            for W in arms: e = W(p, lambda u, v, t, r: np.sqrt(u * u + v * v * F4(1.18)) - r); d = e if d is B.FAR else d if e is B.FAR else B.smin(d, e, .9)
            return d
        lo, hi = np.min([W.C.min(0) for W in arms], 0) - 15, np.max([W.C.max(0) for W in arms], 0) + 15; out.append(alive(carve(f'Kraken Arms {side}', g, lo, hi, M['mirror'], .55), *(pipe(W, 25, 8, flat=.92) for W in arms))); out.append(studs(f'Kraken Suckers {side}', P, N, [(1.05, -.5), (1.12, .18), (1.0, .40), (.80, .42), (.62, .22), (.55, -.05), (0, -.08)], M['black'], 14, low=[(1.16, -.15), (.86, .44), (0, .22)], least=1.8)); out[-1]['sides'] = 8; out.append(studs(f'Kraken Lamps {side}', P, N, [(.57, -.04), (.53, .12), (.40, .26), (.20, .34), (0, .36)], bpy.data.materials.get('Bead') or bead(), 14, 80, [(.56, .30), (0, .62)], 1.8)); out[-1]['sides'] = 8
    return out



def rings(o, W, at, seg=12):                                          # a pipe along W the way it is drawn live: rings of so many points at these places (which point of W, how much thicker there), and the same on the other side
    i = np.array([q[0] for q in at]); r = W.R[i] + np.array([q[1] for q in at]); a = 2 * np.pi * np.arange(seg) / seg; V = (W.C[i][:, None] + r[:, None, None] * (np.cos(a)[None, :, None] * W.B[i][:, None] + np.sin(a)[None, :, None] * W.N[i][:, None])).reshape(-1, 3); j, k = np.meshgrid(np.arange(len(i) - 1) * seg, np.arange(seg), indexing='ij'); l = (k + 1) % seg
    F = np.concatenate([np.stack([j + k, j + l, j + l + seg], -1).reshape(-1, 3), np.stack([j + k, j + l + seg, j + k + seg], -1).reshape(-1, 3)]); n = np.cross(V[F[:, 1]] - V[F[:, 0]], V[F[:, 2]] - V[F[:, 0]]); F = F if (n * (V[F[:, 0]] - W.C[i][F[:, 0] // seg])).sum() > 0 else F[:, ::-1]; o['V'], o['F'] = np.concatenate([V, V * (-1, 1, 1)]).ravel().tolist(), np.concatenate([F, F[:, ::-1] + len(V)]).ravel().tolist(); return o


def solid_ring(name, at, look, R, r, m): bpy.ops.mesh.primitive_torus_add(major_segments=56, minor_segments=14, major_radius=R, minor_radius=r); o = bpy.context.active_object; o.name = name; o.data.materials.append(m); o.matrix_world = Matrix.Translation(Vector(at)) @ Vector(look).normalized().to_track_quat('Z', 'Y').to_matrix().to_4x4(); [setattr(p, 'use_smooth', True) for p in o.data.polygons]; return o


def turned(out, name, prof, m, at, look, seg=96): o = lathe(name, prof, m, seg); o.matrix_world = Matrix.Translation(Vector(at)) @ Vector(look).normalized().to_track_quat('Z', 'Y').to_matrix().to_4x4(); out.append(o); return o          # something turned on a lathe, standing at `at` and looking along `look`


@piece
def doctor(M):                                                      # for half the time and twice the bass: he came when everybody else had gone. A steel hat with thorns for a band, glasses like two lamps, and a beak of riveted plates with his breath glowing in it
    rubber = bpy.data.materials.get('Hide') or hide(); glass = bpy.data.materials.get('Signal Glass') or signal(); out = []; NP = 8
    beak = B.Worm([(0, 0, 18), (0, -11, 43), (0, -33, 60), (0, -62, 69), (0, -89, 68), (0, -109, 58)], [21.5, 20, 16, 10.8, 5.8, .5], up=FORE, n=161); keel = lambda u, v, t, r: B.smin(np.sqrt(u * u * F4(1.22) + v * v) - r, np.sqrt(u * u + (v - r * F4(1.0)) ** 2) - r * F4(.13), .22 * 8)
    cutt = np.array([0, .17, .31, .44, .56, .67, .77, .86, 1.0]); LAME = []          # the plates it is made of, each a little wider at its end than the next one where that begins
    for k in range(NP): i0, i1 = int(max(0, cutt[k] - .02) * 160), int(cutt[k + 1] * 160); LAME.append(B.Worm(beak.C[i0:i1 + 1], beak.R[i0:i1 + 1] * np.linspace(1.0, 1.0 if k == NP - 1 else 1.10, i1 - i0 + 1), up=FORE, n=24))
    def around(t, deg, off=1.0): j = min(int(t * 160), 160); a = math.radians(deg); o = math.sin(a) * beak.B[j] + math.cos(a) * beak.N[j]; k = 1 / math.sqrt(1.22 * math.sin(a) ** 2 + math.cos(a) ** 2); return beak.C[j] + o * beak.R[j] * k * off, B.unit(math.sin(a) * 1.15 * beak.B[j] + math.cos(a) * beak.N[j])
    SIEVE = ((.215, 2.0, (22, 37, 52, 67)), (.258, 1.8, (29.5, 44.5, 59.5)), (.355, 1.7, (24, 41, 58)), (.397, 1.5, (32, 49))); HOLE = [(around(t, s * d, .55)[0], around(t, s * d, 1.5)[0], r) for s in (-1, 1) for t, r, dd in SIEVE for d in dd]
    def plates(p):
        d = B.FAR
        for W in LAME: e = W(p, keel); d = e if d is B.FAR else d if e is B.FAR else np.minimum(d, e)
        if d is not B.FAR:
            for a, b, r in HOLE: d = B.cut(d, B.rod(p, a, b, r), .5)
        return d
    WAY_ = np.radians([140, 105, 75, 50, 28, 11, 7, 0, -7, -11, -28, -50, -75, -105, -140, -180]); OUT_ = (1 / np.sqrt(1.22 * np.sin(WAY_) ** 2 + np.cos(WAY_) ** 2) + np.interp(np.abs(np.degrees(WAY_)), (0, 7, 11), (.13, .085, 0)))[:, None]; lame = lambda W, l: B.loft(np.array([W.C[i] + W.R[i] * k * OUT_ * (np.sin(WAY_)[:, None] * W.B[i] + np.cos(WAY_)[:, None] * W.N[i]) for i, k in l]))
    out.append(alive(carve('Doctor Beak', plates, (-28, -116, 0), (28, 26, 88), M['chrome'], .4), *(lame(W, [(0, 1), (8, 1), (16, 1), (23, 1)] + [(23, .86)] * (k < NP - 1)) for k, W in enumerate(LAME)))); P, N = [], []
    for t, r, dd in SIEVE:
        k = int(np.searchsorted(cutt, t)) - 1; a = max(0, cutt[k] - .02); P += [(*(q + n * .25), r) for s in (-1, 1) for d in dd for q, n in [around(t, s * d, 1 + .10 * (t - a) / (cutt[k + 1] - a))]]; N += [around(t, s * d)[1] for s in (-1, 1) for d in dd]
    P, N = np.array(P), np.array(N); V, F = lathed(P, N, [(1, 0), (0, 0)], 8); k = np.linalg.norm(V[:, None] - P[None, :, :3], axis=2).argmin(1); out.append(solid_('Doctor Holes', M['ember'], B.Part(V, F, N=B.unit(N[k] + 2.2 * (V - P[k, :3]) / P[k, 3:])[F]), As='Embers')); P, N = [], []          # darker towards their rims: one looks into them
    for k in range(NP - 1):
        t = cutt[k + 1] - .022; n = 5 if k < 5 else 4
        for i in range(-n, n + 1): q, w = around(t, i * 78 / n, 1.10); P.append((*q, .62 + .085 * beak.R[int(t * 160)])); N.append(w)
    out.append(studs('Doctor Rivets', P, N, RIVET, M['mirror'], 12)); i = int(.47 * 160); core = B.Worm(beak.C[8:i:4], beak.R[8:i:4] * .80, up=FORE, n=30); out.append(still(carve('Doctor Breath', lambda p: core(p, oval(1)), (-24, -80, 6), (24, 10, 86), M['ember'], .9)))
    # the mask it is fixed to, of steel, with a seam down the middle, and the leather of his hood behind it
    seam = B.Worm([(0, 46, 8), (0, 36, 25), (0, 22, 34), (0, 12, 39)], [1.8, 2.2, 2.2, 1.8]); cheek = B.Worm([(12, -10, 34), (23, -13, 28), (31, -8, 16), (35, 2, 4)], [2.0, 3.2, 3.0, 1.6])
    def face_(q): d = B.egg(q.to((0, 5, -1)), 33, 43, 36); d = B.smin(d, B.rod(q, (16, 9, 12), (19, 9.3, 30), 16.5, 16.5), 5); d = B.smin(d, B.egg(q.to((0, -4, 20)), 22.5, 22, 24), 6); return d
    def f(p): q = p.both(.5); d = B.smin(B.smin(face_(q), seam(q), 1.6), cheek(q), 3); return B.smax(d, -(p.z + F4(6)), 1.5)
    out.append(carve('Doctor Mask', f, (-44, -50, -10), (44, 54, 52), M['dark'], .5))
    fold = [B.Worm([(30 - 3 * k, 6 - 9 * k, 14 - 2 * k), (37 - 3 * k, -4 - 10 * k, 0), (34 - 4 * k, -10 - 11 * k, -20)], [1.2, 2.4, 1.4]) for k in range(4)]
    def g(p):
        q = p.both(.5); d = B.egg(q.to((0, 4, -13)), 40, 52, 41); d = B.smin(d, B.egg(q.to((0, -26, -6)), 32, 24, 31), 12)
        for w in fold: d = B.smin(d, w(q), 3)
        return d
    out.append(alive(carve('Doctor Hood', g, (-46, -58, -60), (46, 62, 36), rubber, .6), dome(g, (0, -2, -13), (36, 15), sewn=12), ribs=3))
    def strap(p):                                                    # two bands over the hood, each with a buckle
        q = p.both(.5); d = B.smin(B.egg(q.to((0, 4, -13)), 40, 52, 41), B.egg(q.to((0, -26, -6)), 32, 24, 31), 12); s = np.abs(d - F4(1.6)) - F4(1.4); e = None
        for y, z, n in ((14, 6, (0, .98, -.18)), (-15, 6, (0, .97, .22))): w = np.abs((q.y - F4(y)) * F4(n[1]) + (q.z - F4(z)) * F4(n[2])) - F4(4.0); k = B.smax(B.smax(s, w, 1.0), q.z - F4(17), 1.0); e = k if e is None else np.minimum(e, k)
        return e
    out.append(carve('Doctor Straps', strap, (-50, -40, -58), (50, 40, 24), M['iron'], .5)); P, N = [], []
    for y, z, n in ((14, 6, (0, .98, -.18)), (-15, 6, (0, .97, .22))):
        for deg in range(76, 176, 11): d = V3(math.sin(math.radians(deg)), 0, math.cos(math.radians(deg))); d[1] = -d[2] * n[2] / n[1]; q, w = hit(g, V3(0, y + (13 + z) * n[2] / n[1], -13) + d * 80, -d, 2.9); P += [(*q[0], 1.7), (-q[0][0], *q[0][1:], 1.7)]; N += [w[0], w[0] * (-1, 1, 1)]
    out.append(studs('Doctor Strap Rivets', P, N, RIVET, M['mirror'], 12))
    for s in (-1, 1):
        at, look = Vector((s * 19.2, 9.2, 40)), Vector((s * .20, -.03, 1)).normalized(); turned(out, 'Doctor Ring', [(17.4, -10), (18.0, -2), (18.0, 2), (16.9, 3.4), (15.4, 3.8), (15.0, 5.0), (15.0, 8.6), (14.2, 9.8), (12.9, 10.2), (12.0, 9.4), (11.7, 7.6)], M['mirror'], at, look, 128); alive(out[-1], drum(at, look, [(17.4, -10), (18.0, -2), (18.0, 2), (15.4, 3.8), (15.0, 8.6), (12.9, 10.2), (11.7, 7.0)], 30)); turned(out, 'Doctor Window', [(12.3, 1.0), (12.0, 4.4), (11.2, 6.3), (10.2, 7.1), (9.9, 5.6), (9.4, 8.2), (8.6, 9.6), (7.6, 10.2), (7.3, 8.6), (6.8, 10.4), (5.8, 11.6), (4.9, 12.0), (4.6, 10.6), (3.9, 11.7), (2.7, 12.5), (1.4, 12.9), (.001, 13.0)], glass, at, look, 128); alive(out[-1], drum(at, look, [(12.3, 1.0), (11.8, 5.0), (10.2, 7.8), (7.0, 10.6), (3.4, 12.4), (.05, 13.0)], 24)); x = look.orthogonal().normalized(); y = look.cross(x); P = [at + look * 3.7 + (x * math.cos(t) + y * math.sin(t)) * 16.5 for t in np.arange(14) * 2 * math.pi / 14]; out.append(studs('Doctor Bolts', [(*q, 1.2) for q in P], [tuple(look)] * 14, RIVET, M['mirror'], 12))          # their glass is cut like that of a signal lamp
    # the hat, in its own room: Y is up through its crown. It leans forward over his eyes
    H0, HR = V3(0, 60, -10), B.rot((1, 0, 0), 18); RIM = 90; place_ = lambda o: (setattr(o, 'matrix_world', Matrix.Translation(Vector(H0)) @ Matrix(HR.tolist()).to_4x4()), out.append(o), o)[2]
    wave = lambda a, r: -F4(6.5) * np.cos(2 * a) * (r / F4(RIM)) ** 2 + F4(1.3) * np.sin(5 * a + F4(1.0)) * (r / F4(RIM)) ** 3
    def hat(p):
        r = np.sqrt(p.x * p.x + p.z * p.z); a = np.arctan2(p.x, p.z); y = p.y - wave(a, r).astype(F4); rim = F4(RIM) - F4(2.2) * np.clip(np.sin(a * F4(17) + np.sin(a * 5) * 3) - F4(.72), 0, 1) * F4(3); line = np.abs(np.sin(a * F4(8))) * r / F4(8); d = B.smax(np.abs(y) - (F4(1.5) + (F4(RIM) - r) * F4(.016)) + F4(.55) * np.clip(1 - line / F4(.8), 0, 1), r - rim, 1.0); d = B.smin(d, np.sqrt((r - rim + F4(1.6)) ** 2 + y * y) - F4(2.5), 1.0)
        c = B.smax(r - (F4(38) - F4(.09) * p.y) + F4(.7) * np.clip(1 - np.abs(np.sin(a * F4(8))) * F4(38 / 8) / F4(.8), 0, 1), np.abs(p.y - F4(16)) - F4(19), 9); c = B.cut(c, B.egg(p.to((0, 41, 2)), 27, 10, 15), 5); return B.smin(d, c, 4)
    def spun(prof, n, high): a = 2 * np.pi * np.arange(n + 1) / n; p = B.loft(np.array([[(r * math.sin(q), high(r, h, q), r * math.cos(q)) for r, h in prof] for q in a]), close=False); o = p.V[p.F]; f = np.arctan2(o[..., 0], o[..., 2]) * 8 / math.pi % 16; f = np.where(f < f.max(1, keepdims=True) - 8, f + 16, f); r = np.hypot(o[..., 0], o[..., 2]); p.UV = np.stack([f / 64, np.maximum(np.interp(r, (74, 88), (0, 1)), .72 * np.interp(r, (24, 31), (0, 1)) * np.interp(o[..., 1], (20, 31), (0, 1)))], -1); return p.move(H0, HR)          # the hat again, of few triangles: from the middle of its top outwards and down, and from its band along the brim, round the rim and back. And where hands have worn it
    top = lambda r, h, q: h if r > 25 else float(hit(hat, V3(r * math.sin(q), 80, r * math.cos(q)), V3(0, -1, 0))[0][0][1]); brim = lambda r, h, q: float(wave(np.float64(q), np.float64(r))) + h
    place_(alive(carve('Doctor Hat', hat, (-96, -14, -96), (96, 42, 96), bpy.data.materials.get('Black Iron') or blackiron(), .55), spun([(.05, 0), (9, 0), (17, 0), (25.2, 35), (30, 34.5), (33, 32.6), (34.9, 29), (36, 22), (37.1, 10), (37.7, 3)], 32, top), spun([(37, 2.3), (54, 2.1), (72, 1.8), (85.3, 1.7), (87, 2.35), (89.4, 2.2), (90.9, 0), (89.4, -2.2), (87, -2.35), (85.3, -1.5), (58, -2.0), (36, -2.4)], 48, brim), ribs=3)); t = np.arange(16) * math.pi / 8 + math.pi / 16; P, N = [], []
    for r, k, lift in ((80, 1.7, 1.75), (50, 1.7, 2.2)):
        for a in t:
            for e in (-1, 1): a2 = a + e * 3.4 / r; P.append((r * math.sin(a2), float(wave(np.float64(a2), np.float64(r))) + lift, r * math.cos(a2), k)); N.append((0, 1, 0))
    for y, k in ((14.5, 1.3), (24.5, 1.3)):
        for a in t:
            for e in (-1, 1): a2 = a + e * 3.2 / 36; P.append((math.sin(a2) * (38 - .09 * y), y, math.cos(a2) * (38 - .09 * y), k)); N.append((math.sin(a2), .1, math.cos(a2)))
    place_(studs('Doctor Brim Rivets', P[:64], N[:64], RIVET, M['mirror'], 12, low=[(1.0, .05), (.72, .58), (0, .80)])); place_(studs('Doctor Hat Rivets', P[64:], N[64:], RIVET, M['mirror'], 12)); place_(carve('Doctor Buckle', lambda p: B.smin(B.smax(B.brick(p.to((0, 8, 42.6)), 11, 8.6, 1.9, 1.6), -B.brick(p.to((0, 8, 42.6)), 7.2, 5.0, 9, 1.0), .6), B.rod(p, (-9, 8, 43), (6.8, 8, 45.4), 1.3, .9), .6), (-14, -4, 36), (14, 20, 50), M['mirror'], .4)); a = np.linspace(0, 2 * math.pi, 73); band = B.Worm([(39.4 * math.sin(q), 6.4 + .8 * math.sin(3 * q), 39.4 * math.cos(q)) for q in a], [3.1] * 73, up=UP, n=220); TH = Pile(.8)
    for i in range(18): q = i * math.pi / 9 + .12; o = V3(math.sin(q), 0, math.cos(q)); w = V3(math.cos(q), 0, -math.sin(q)); TH.spike(o * 40.5 + V3(0, 6.4, 0), o * .82 + V3(0, .62 if i % 2 else -.05, 0) + w * (.35 if i % 3 else -.4), 15, 2.0, tip=.1)
    place_(carve('Doctor Thorns', lambda p: B.smin(band(p, rope(2, 34, .34)), TH(p), 1.2), (-62, -6, -62), (62, 26, 62), M['mirror'], .45)); return out


def blackiron(): return chrome('Black Iron', v=.15, rough=.15, dirt=.85, rust=.08, pits=.7, beaten=.45)


def cinder(name='Brand', hot=1.15, low=.07):                          # what was burnt in and has not gone cold yet: hot here, nearly black there
    m = bpy.data.materials.new(name); T = Tree(m, None, 2.0); h = ((T.noise(.060, 5, .62, seed=1) - .37) * 3.6).sat(); c = X(T.t, T.n.new('ShaderNodeLightPath').outputs['Is Camera Ray']); T.n['Principled BSDF'].inputs['Emission Color'].default_value = (*RED, 1); return T.into(Base_Color=(.012, .009, .008), Metallic=0, Roughness=.8, Emission_Strength=(h * hot + low) * c + (1 - c) * 3.6)


def maze(x, y, R=16.0, n=4, wide=1.0, gate=2.6):                      # how far (x, y) is from the lines of a round labyrinth: n rings with a gate in each, and a wall beside every gate
    r = np.sqrt(x * x + y * y); a = np.arctan2(x, y); d = r - F4(1.5)
    for k in range(1, n + 1): q = R * k / n; g = math.radians((-90, 100, -35, 180)[k % 4]); off = np.abs(np.arctan2(np.sin(a - g), np.cos(a - g))) * F4(q); ring = np.maximum(np.abs(r - F4(q)) - F4(wide), F4(gate) - off); u, v = x * F4(math.sin(g)) + y * F4(math.cos(g)), x * F4(math.cos(g)) - y * F4(math.sin(g)); wall = np.maximum(np.maximum(np.abs(v - F4(gate + .4)) - F4(wide), u - F4(q)), F4(q - R / n) - u); d = np.minimum(d, np.minimum(ring, wall))
    return d


@piece
def minotaur(M):                                                    # for everything at once, at half the speed: a bull who tore his chain. Horns from wall to wall in bands of iron, a ring through his nose, and on his forehead an iron plate with the labyrinth cut through it
    deep = bpy.data.materials.get('Coals') or coals(); HX = B.Worm([(17, 40, -8), (41, 52, -10), (70, 51, -5), (95, 60, 5), (107, 82, 14), (103, 106, 19)], [19.5, 18.6, 16.0, 12.0, 6.8, .5], up=FORE, n=120)
    brow = B.Worm([(3, 14, 45), (13, 17, 45), (25, 25, 36), (36, 27, 18), (41, 20, 2)], [4.2, 6.4, 6.8, 5.4, 2.4]); snout = B.Worm([(0, 34, 26), (0, 14, 38), (0, -14, 47), (0, -38, 53), (0, -50, 54)], [22, 20, 18.5, 20, 21], up=FORE); lip = B.Worm([(0, -63, 64), (11, -62, 63), (22, -57, 53), (29, -45, 38), (31, -32, 22)], [4.6, 5.0, 5.0, 4.0, 2.0]); wing = B.Worm([(3.5, -47, 71), (8, -39.5, 70), (16.5, -39, 65), (21.5, -46, 60), (18, -54, 62)], [2.4, 3.6, 4.0, 3.6, 2.0])
    fold = [B.Worm([(1, 4 - 9.5 * k, 57 + 2.4 * k), (9, 7.5 - 9.5 * k, 54 + 2.3 * k), (17, 6 - 9.5 * k, 45 + 2.6 * k), (23, -2 - 9 * k, 33 + 2.6 * k)], [1.6, 3.0 - .3 * k, 2.7, .8]) for k in range(3)]; bag = B.Worm([(12, -1, 43), (21, -7, 37), (31, -5, 26), (35, 4, 15)], [1.6, 2.8, 2.8, 1.2]); cheekb = B.Worm([(36, 14, 6), (37, -6, 6), (32, -28, 12), (26, -44, 26)], [6, 7.5, 7, 4])
    def skull(p):
        q = p.both(.5); d = B.egg(q.to((0, 26, -4)), 36, 37, 38); d = B.smin(d, B.egg(q.to((0, 40, 16)), 26, 20, 22), 10); d = B.smin(d, B.egg(q.to((27, -10, 2)), 16, 28, 30), 10); d = B.smin(d, snout(q, oval(.80)), 9); d = B.smin(d, B.egg(q.to((0, -49, 50)), 25, 15.5, 19), 6); d = B.smin(d, cheekb(q), 6); return d
    def whole(p):
        q = p.both(.5); d = skull(p); d = B.smin(d, brow(q), 4)
        for w in fold: d = B.smin(d, w(q), 2.6)
        d = B.smin(d, bag(q), 3); d = B.smin(d, lip(q), 3); d = B.cut(d, B.egg(q.to((12.5, -46.5, 71), B.rot((0, 0, 1), -28)), 5.6, 3.8, 14), 1.6); d = B.smin(d, wing(q), 2.4); d = B.cut(d, B.egg(q.to((21.5, 9.5, 40), B.rot((0, 0, 1), 20)), 10.4, 6.6, 14), 2)
        d = B.smin(d, B.smax(B.egg(q.to((21.4, 8.4, 28.8)), 9.4, 9.4, 9.6), -B.smax(B.egg(q.to((21.6, 7.6, 40), B.rot((0, 0, 1), 24)), 9.0, 5.0, 13), -B.egg(q.to((18.5, 17.6, 40), B.rot((0, 0, 1), 26)), 15, 7.4, 18), .8), .8), 1.2)          # heavy lids, and the brow comes down on them
        return d
    PL, PR = V3(0, 42.5, 34), B.facing(B.unit(V3(0, .34, .94)))          # where the plate lies, and which way it looks
    def plate(p): q = p.to(PL, PR); r = np.sqrt(q.x * q.x + q.y * q.y); s = skull(p); return B.smax(B.smax(B.smax(s - F4(1.9) - F4(1.5) * np.clip(1 - ((r - F4(18.6)) / F4(1.7)) ** 2, 0, 1), r - F4(20.3), .8), -(s - F4(.1)), .3), F4(-16) - q.z, .5)
    out = [carve('Minotaur Skull', lambda p: B.cut(whole(p), B.rod(p, (0, -56, 58), (0, -56, 76), 1), .5), (-58, -74, -48), (58, 72, 82), M['chrome'], .5), carve('Minotaur Plate', lambda p: (lambda q: B.cut(plate(p), maze(q.x, q.y, R=15.6, wide=.95, gate=2.4), .35))(p.to(PL, PR)), (-23, 18, -4), (23, 68, 54), bpy.data.materials.get('Black Iron') or blackiron(), .27), carve('Minotaur Brand', lambda p: (lambda q: B.smax(B.smax(skull(p) - F4(.75), np.sqrt(q.x * q.x + q.y * q.y) - F4(17.5), .4), F4(-14) - q.z, .4))(p.to(PL, PR)), (-20, 20, -4), (20, 64, 50), cinder(), .5)]
    still(out[2]); a = np.arange(28) * math.pi / 14; c = np.stack([np.cos(a), np.sin(a), 0 * a], 1); lie = lambda r, back=0: hit(plate, PL + c * r @ PR.T + PR[:, 2] * 60, -PR[:, 2])[0] - PR[:, 2] * back; alive(out[1], B.loft(np.array([lie(20, 4)] + [lie(r) for r in (20, 19.4, 18.6, 17.8, 17.1, 13.5, 9, 4.5, .05)])), As='Maze'); out += [globe('Minotaur Eye', (s * 21.2, 8.6, 29.5), 7.6, bpy.data.materials.get('Bull Eye') or stare('Bull Eye', 7.6, .24, .74, seed=3.0), 48) for s in (-1, 1)]; a = np.arange(12) * math.pi / 6 + math.pi / 12; q, w = hit(plate, PL + (np.stack([np.sin(a), np.cos(a), 0 * a], 1) * 18.6) @ PR.T + PR[:, 2] * 60, -PR[:, 2]); out.append(studs('Minotaur Plate Rivets', np.c_[q, np.full(12, 1.25)], w, RIVET, M['mirror'], 12))
    for s in (-1, 1): out.append(globe('Minotaur Breath', (s * 11.8, -46.4, 55), 1, bpy.data.materials.get('Snort') or coals('Snort', .52, .52, .12, .85, .62, seed=2.0), 32)); out[-1].scale = (5.6, 5.6, 5.6)
    def horn(u, v, t, r): a = np.arctan2(v, u); w = (F4(.5) + F4(.5) * np.sin(np.minimum(t, F4(.56)) * F4(104))) ** 2 * np.clip(1 - t * F4(1.75), 0, 1); return np.sqrt(u * u + v * v) - r * (1 + F4(.075) * w + F4(.012) * np.sin(a * F4(17) + t * 9))
    out.append(alive(carve('Minotaur Horns', lambda p: HX(p.both(0), horn), (-124, 16, -36), (124, 112, 40), bpy.data.materials.get('Horn') or chrome('Horn', v=.36, rough=.15, dirt=1.0, rust=.12, pits=.8, beaten=.45), .5), *(lambda q: (q, q.flip()))(pipe(HX, 27, 16, lambda t: (min(t, .56) * 104 / (2 * math.pi) - .25, max(0, 1 - 1.75 * t)))), ribs=2)); BAND, P, N = [], [], []
    for t in (.24, .30, .55, .585): i = int(t * 119); BAND.append((HX.C[i], B.facing(HX.T[i]), HX.R[i], 2.2 if t in (.24, .55) else 1.7))
    for i in (int(.27 * 119), int(.5675 * 119)):
        for k in range(10): a = k * math.pi / 5; o = math.cos(a) * HX.B[i] + math.sin(a) * HX.N[i]; q = HX.C[i] + o * (HX.R[i] + 1.9); P += [(*q, 1.5), (-q[0], *q[1:], 1.5)]; N += [o, o * (-1, 1, 1)]
    def band(p):
        q = p.both(0); d = B.FAR
        for c, R, r, w in BAND: e = B.hoop(q.to(c, R), r + .6, w, 1.0); d = e if d is B.FAR else d if e is B.FAR else np.minimum(d, e)
        for i0, i1 in ((.24, .30), (.55, .585)):
            j = [int(i0 * 119), int(i1 * 119)]; e = B.rod(q, HX.C[j[0]], HX.C[j[1]], HX.R[j[0]] + 1.5, HX.R[j[1]] + 1.5)
            if e is not B.FAR: m = (HX.C[j[0]] + HX.C[j[1]]) / 2; v = q.to(m, B.facing(HX.T[(j[0] + j[1]) // 2])); e = np.maximum(e, np.abs(v.z) - F4(np.linalg.norm(HX.C[j[1]] - HX.C[j[0]]) / 2)); d = e if d is B.FAR else np.minimum(d, e)
        return d
    out += [carve('Minotaur Bands', band, (-112, 22, -36), (112, 88, 30), M['iron'], .45), studs('Minotaur Rivets', P, N, RIVET, M['mirror'], 12)]
    ear = B.Worm([(34, 24, -4), (48, 25, 0), (66, 20, 4), (84, 8, 6)], [7, 10.5, 9.4, .5], up=FORE); inner = B.Worm([(38, 25, 5), (50, 26, 8), (65, 21, 11), (79, 12, 11)], [4, 7.6, 6.4, .5], up=FORE); lock = Pile(.7)
    out.append(carve('Minotaur Ears', lambda p: (lambda q: B.cut(ear(q, blade(1.05, .62, .3)), inner(q, blade(1.0, .75, .3)), 1.0))(p.both(0)), (-92, -4, -20), (92, 44, 28), M['chrome'], .5))
    for i, (x, y, z, wx, wy, wz, l, r) in enumerate(((0, 60, 4, 0, 1, .25, 34, 5.4), (7, 60, 0, .30, 1, .1, 30, 5), (-7, 60, 0, -.26, 1, .16, 31, 5), (13, 57, -5, .62, 1, -.1, 25, 4.6), (-13, 57, -5, -.58, 1, -.05, 26, 4.6), (3, 58, -10, .12, 1, -.5, 34, 5), (-5, 58, -12, -.2, 1, -.6, 32, 5), (18, 53, -12, .8, .8, -.5, 22, 4.4), (-18, 53, -12, -.85, .8, -.4, 21, 4.4))): lock.spike((x, y, z), (wx, wy, wz), l, r, (0, -5, 7), blade(1.25, .5, .2), up=FORE)
    out.append(carve('Minotaur Crest', lock, (-50, 40, -50), (50, 100, 34), M['dark'], .5))
    # an iron halter with studs, and the cords of his cheeks
    AT, WAY = V3(0, -27, 50), B.unit(V3(0, -1, .20)); FACE_ = B.unit(np.cross(V3(1, 0, 0), WAY)) * -1; HAL = B.facing(WAY); P, N, P2, N2 = [], [], [], []
    def halter(p): s = skull(p); z = np.abs(p.to(AT, HAL).z); return np.minimum(B.smax(B.smax(s - F4(2.0), z - F4(5.6), .6), F4(25) - p.z, .6), B.smax(B.smax(s - F4(3.1), np.abs(z - F4(5.0)) - F4(.9), .5), F4(25) - p.z, .5))
    a = np.linspace(-1.32, 1.32, 67)[:, None]; d = np.sin(a) * V3(1, 0, 0) + np.cos(a) * FACE_; q, w = hit(skull, AT + d * 60, -d, 2.0); l = np.r_[0, np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))]
    for k in range(9): i = int(np.argmin(np.abs(l - l[-1] * k / 8))); P.append((*q[i], 3.5)); N.append(w[i])          # as far from each other all the way round
    out += [carve('Minotaur Halter', halter, (-30, -40, 22), (30, -14, 74), M['iron'], .4), studs('Minotaur Studs', P, N, [(1.0, -.3), (1.0, .10), (0, .92)], M['mirror'], 4, 20, [(1.0, .05), (0, .92)])]
    for s in (-1, 1):
        L, U = onto(whole, [(s * x, y) for x, y in ((22.5, -23), (27, -15), (32, -5), (36, 7), (38.5, 17))], .7); W = B.Worm(L, [1] * 5, up=[tuple(u) for u in U], n=40); out.append(carve('Minotaur Strap', lambda p, W=W: W(p, lambda u, v, t, r: B.smax(np.abs(u) - F4(2.7), np.abs(v) - F4(.9), .5)), L.min(0) - 6, L.max(0) + 6, M['iron'], .4)); i = np.arange(4, 38, 6); P2 += [(*q, 1.15) for q in W.C[i] + W.N[i] * .8]; N2 += list(W.N[i])
        out.append(solid_ring('Minotaur Buckle', (s * 23, -29, 41), (s * .75, .1, .66), 5.0, 1.25, M['mirror']))
    out.append(studs('Minotaur Strap Rivets', P2, N2, RIVET, M['mirror'], 10)); cord = Pile(1.0)
    for k in range(6): cord.worm([(19 + 2.7 * k, -10 - 1.0 * k, 38 - 6.5 * k), (22.5 + 1.9 * k, -24, 37 - 6.2 * k), (23.5 + 1.6 * k, -38 + 1.4 * k, 38 - 6.4 * k), (24 + 1.4 * k, -52 + 3.4 * k, 41 - 7.4 * k)], [2.6, 1.5, 1.4, 2.6], n=22)
    out.append(carve('Minotaur Cords', lambda p: cord(p.both(0)), (-40, -62, -4), (40, 0, 48), M['dark'], .4)); out += [solid_ring('Minotaur Earring', at, look, r, .95, M['mirror']) for at, look, r in (((66, 8.5, 9), (.25, .05, 1), 4.6), ((73.5, 6.5, 9), (.2, .05, 1), 4.0), ((79.5, 3.6, 8.5), (.15, .1, 1), 3.4))]
    # the ring, and what is left of the chain
    def link(p): return B.smin(B.hoop(p.to((0, -71, 72)), 15.5, 3.4), B.egg(p.to((0, -86.5, 72)), 5.0, 4.2, 4.6), 1.5)
    def loop(p, c, deg, L=5.5, R=6.4, r=2.5): q = p.to(c, B.rot((0, 1, 0), deg)); y = np.abs(q.y) - F4(L); e = np.sqrt(q.x * q.x + np.maximum(y, 0) ** 2) - F4(R); return np.sqrt(e * e + q.z * q.z) - F4(r), q
    torn = B.Worm([(3.2, -104.4, 73), (-2.4, -103.6, 72.4), (-6.6, -108, 71.6), (-6.9, -115, 71.2), (-2.8, -121.6, 71.6), (4.2, -122.2, 73.2), (9.4, -117.6, 75.6), (12.4, -110.6, 78)], [2.3, 2.6, 2.6, 2.6, 2.6, 2.5, 2.1, .9], up=FORE, n=70)          # the last link is torn open
    def chain(p): d, _ = loop(p, (0, -96.5, 72), 80); return np.minimum(d, torn(p))
    out += [carve('Minotaur Ring', link, (-22, -96, 64), (22, -50, 80), M['mirror'], .4), carve('Minotaur Chain', chain, (-12, -128, 58), (17, -82, 88), M['chrome'], .35)]
    # his jaw, with the teeth a bull has, and the heat behind them
    bone = B.Worm([(0, -73, 57), (12, -71, 54), (22, -62, 40), (29, -44, 20), (31, -24, 4)], [7.0, 7.4, 6.6, 6.4, 6.0]); T = []
    for i, w in enumerate((3.5, 3.5, 3.3, 3.0)): x = 3.6 + i * 6.8; a = x / 25; T.append((V3(25 * math.sin(a), -68, 36 + 25 * math.cos(a)), B.rot((0, 1, 0), math.degrees(a)) @ B.rot((0, 0, 1), 180), tooth(w, 11.5, 2.6, 1.0)))
    def jaw_(p):
        q = p.both(.5); d = bone(q); d = B.smin(d, B.egg(q.to((0, -75, 44)), 17, 8.5, 17), 5)
        for at, R, t in T: d = B.smin(d, t(q.to(at, R)), .8)
        return d
    out.append(swing(carve('Minotaur Jaw', jaw_, (-42, -90, -8), (42, -14, 70), M['chrome'], .5), 14, (0, -18, 0))); out.append(globe('Minotaur Throat', (0, -57, 33), 1, deep, 48)); out[-1].scale = (20, 19, 19); return out


def tube(name='Slit'):                                                # a long lamp behind a slit, of many short ones: hot in the middle, going out towards both ends
    m = bpy.data.materials.new(name); T = Tree(m, None, 3.0); k = (1 - T.x.abs() / 42).sat() ** 1.7 * ((T.x * (2 * math.pi / 2.3)).cos() * 1.6 + 1.7).sat(); c = X(T.t, T.n.new('ShaderNodeLightPath').outputs['Is Camera Ray']); T.n['Principled BSDF'].inputs['Emission Color'].default_value = (*RED, 1); return T.into(Base_Color=(.05, .006, .004), Metallic=0, Roughness=.25, Emission_Strength=(k * .95 + .03) * c + (1 - c) * (k * 6 + .4))


def spark(name, x, y, a, b):                                          # a lamp so wide and so high round (x, y): white hot in its middle, red where it ends
    m = bpy.data.materials.new(name); T = Tree(m); k = (1 - ((T.x - x) / a) ** 2 - ((T.y - y) / b) ** 2).sat() ** 1.4; c = X(T.t, T.n.new('ShaderNodeLightPath').outputs['Is Camera Ray']); return T.into(Base_Color=(0, 0, 0), Metallic=0, Roughness=1, Emission_Color=T.mix(k, RED, (1, .24, .12)), Emission_Strength=(k ** 1.7 * 3.0 + k * .7 + .5) * c + (1 - c) * 9)


def gauge(name='Level'):                                              # the light in seven glasses that stand side by side: full so high, and dark above
    m = bpy.data.materials.new(name); T = Tree(m, None, 4.0); x = T.x.abs(); top = 63 + (33.5 - x * .42 - x * x * .0082) * .60 + (T.x * .33 + 1.1).sin() * 3.4; k = ((top - T.y).step(-.4, .4) * .62 + .05) * ((T.y * (2 * math.pi / 2.3)).cos() * 1.6 + 1.6).sat(); c = X(T.t, T.n.new('ShaderNodeLightPath').outputs['Is Camera Ray']); T.n['Principled BSDF'].inputs['Emission Color'].default_value = (*RED, 1)
    return T.into(Base_Color=(.05, .006, .004), Metallic=0, Roughness=.25, Emission_Strength=k * c + (1 - c) * k * 4)


@piece
def helm(M):                                                        # for a machine in a hall at four in the morning: nobody is in there. Two plates that meet in an edge, one slit with a lamp that walks along it, an engine on either side, and organ pipes on top that stand as high as the music is loud
    steel = bpy.data.materials.get('Worn Steel') or iron('Worn Steel', paint=(.017, .019, .021), bare=(.44, .46, .48), rough=.30, wear=1.05, rust=.26, dirt=.8, scratch=1.0, reach=2.0, relief=.8); breath = bpy.data.materials.get('Breath') or maw('Breath', .30, .03, 2.0); out = []; GILL = [-19.3 - 7.5 * k for k in range(6)]
    level = bpy.data.materials.get('Level') or gauge()
    def shell(p): t = F4(.05) * np.sqrt((p.y + F4(6)) ** 2 + F4(150)); r = np.sqrt(p.x * p.x + (p.z + F4(6)) ** 2); return B.smax(r - F4(47.6) + t, np.sqrt(p.x * p.x + F4(1.4)) * F4(.5) + p.z * F4(.866) - F4(41.6) + t, 2.5)          # how far from the smooth helmet
    def ways(p): ax = np.abs(p.x); return ax, p.y - F4(5) - F4(.17) * ax, p.y - F4(52) + F4(.10) * p.z, -(p.y + F4(62) + F4(.26) * p.z)          # from its middle, above its slit, above its top, below its rim
    def bands(p, s): ax, c, top, low = ways(p); return [(v, h, s - lift - F4(more) * np.clip(1 - (v / F4(h)) ** 2, 0, 1), own) for v, h, lift, more, own in ((c - F4(13.6), 6.0, F4(2.0), 3.4, None), (c + F4(9.8), 3.1, F4(2.0), 1.8, None), (ax, 6.2, F4(2.0), 1.4, c + F4(10)), (low + F4(5.5), 5.0, F4(2.0), 2.4, None), (ax, 3.4, F4(1.6), 1.2, F4(14) - c))]          # where a second plate lies on the first, round like the bars of a bumper
    def raised(p):
        d = None
        for v, h, _, own in bands(p, F4(0)): e = np.abs(v) - F4(h); e = e if own is None else np.maximum(e, own); d = e if d is None else np.minimum(d, e)
        return d
    def plates(p, gills=GILL):
        s = shell(p); ax, c, top, low = ways(p); end = np.maximum(top, low); d = B.smax(s, end, 2.5); deep = -(s + F4(8))
        for v, h, over, own in bands(p, s): e = B.smax(over, np.abs(v) - F4(h), 1.3); e = e if own is None else B.smax(e, own, .6); d = np.minimum(d, B.smax(e, end - F4(.4), 1.6))
        for k, g in enumerate(gills): v = c - F4(g); w = np.abs(ax - F4(23.4 - 1.4 * k)) - F4(12.8 - 1.4 * k); d = np.minimum(d, B.smax(B.smax(s - F4(3.6) * np.clip((F4(6.0) - v) / F4(4.6), 0, 1), np.abs(v - F4(3.5)) - F4(2.2), .6), w - F4(1.2), .8)); d = B.cut(d, B.smax(B.smax(np.abs(v) - F4(1.35), w, 1.0), deep, .5), .4)          # gills, each under its own little roof
        return B.cut(d, B.smax(B.smax(np.abs(c) - F4(6.2) + F4(3.7) * (ax / F4(43)) ** 2, F4(39.4) - np.sqrt(p.x * p.x + (p.z + F4(6)) ** 2), .5), -p.z - F4(2), .5), .8)
    o = carve('Helm Plates', plates, (-54, -84, -58), (54, 62, 58), steel, .5); C = np.empty(len(o.data.polygons) * 3); o.data.polygons.foreach_get('center', C); C = C.reshape(-1, 3); bright = lambda X: (B.measure(shell, X) > .8) & (B.measure(raised, X) < .3); out.append(alive(dye(o, M['chrome'], bright(C)), B.cast(lambda p: plates(p, []), (-54, -84, -58), (54, 62, 58), 3000, .7, True, lambda X: bright(X).astype(int), bevel=.35))); LV, GL = [], []
    for k, g in enumerate(GILL): xs = np.linspace(9.6, 37.2 - 2.8 * k, 4); at = lambda v, l: onto(shell, np.c_[xs, 5 + .17 * xs + g + v], l)[0]; q = [at(1.2, .1), at(1.5, 3.4), at(5.9, -.1)]; e = B.Part([q[0][0], q[1][0], q[2][0], q[0][-1], q[2][-1], q[1][-1]], [(0, 1, 2), (3, 4, 5)]); r = B.loft(np.array(q), close=False); w = B.loft(np.array([at(-1.5, .12), at(1.4, .12)]), close=False); LV += [e, e.flip(), r, r.flip()]; GL += [w, w.flip()]
    out.append(solid_('Helm Gills', steel, *LV)); out.append(solid_('Helm Glow', bpy.data.materials.get('Furnace') or cinder('Furnace', .62, .02), *GL))
    out.append(carve('Helm Slit', lambda p: B.smax(B.smax(np.abs(np.sqrt(p.x * p.x + (p.z + F4(6)) ** 2) - F4(38.4)) - F4(1.5), np.abs(ways(p)[1]) - F4(8), .5), -p.z - F4(1), .5), (-42, -5, -4), (42, 23, 36), tube(), .6)); e = lambda p: B.egg(p.to((0, 5.6, 34.8)), 9.0, 3.5, 1.9); out.append(carve('Helm Eye', e, (-16, -2, 26), (16, 14, 42), bpy.data.materials.get('Hot') or spark('Hot', 0, 5.6, 9.6, 3.8), .4))
    out.append(still(carve('Helm Furnace', lambda p: B.smax(B.smax(shell(p) + F4(6.2), ways(p)[1] + F4(14.5), .5), B.smax(-ways(p)[1] - F4(60), np.abs(p.x) - F4(39), .5), .5), (-42, -66, -2), (42, 6, 46), bpy.data.materials.get('Furnace') or cinder('Furnace', .62, .02), .7)))
    # small hardware. a: how far round it, from the front. high: how high, for a point of it
    LINE = lambda c: (lambda q: c + 5 + .17 * np.abs(q[:, 0])); RIM = lambda q: -56.5 - .26 * q[:, 2]
    def spot(a, high, lift):
        a = np.atleast_1d(np.asarray(a, float)); d = np.c_[np.sin(a), 0 * a, np.cos(a)]; q = d * 47
        for _ in range(3): q, w = hit(lambda p: shell(p) - F4(lift), np.c_[0 * a, high(q), 0 * a - 6] + d * 90, -d)
        return q, w
    def row(P, N, a, high, lift, k): q, w = spot(np.r_[-np.asarray(a, float)[::-1], a], high, lift); P += [(*x, k) for x in q]; N += list(w)
    P, N = [], []; row(P, N, .085 + .15 * np.arange(9), LINE(13.6), 5.2, 1.75); row(P, N, .16 + .115 * np.arange(10), LINE(-9.8), 3.6, 1.05); [row(P, N, [.088], LINE(-17 - 7.4 * k), 2.6, 1.35) for k in range(7)]; [row(P, N, [.135], LINE(24 + 6.4 * k), 0, 1.25) for k in range(3)]; row(P, N, .30 + .16 * np.arange(6), LINE(37), 0, 1.25)
    out.append(studs('Helm Rivets', P, N, RIVET, M['mirror'], 12)); P, N = [], []; row(P, N, .13 + .19 * np.arange(8), RIM, 4.5, 2.3); out.append(studs('Helm Bolts', P, N, NUT, M['mirror'], 6, 20))
    a = np.array([.17, .36, .55, .74, .93, 1.12]); q, w = spot(a, LINE(18.6), 2.0); TH = Pile(.6); [TH.spike(x, n * .75 + V3(.30, .95, 0), 7.5 + 1.5 * i, 1.9 + .12 * i, tip=.1) for i, (x, n) in enumerate(zip(q, w))]; out.append(carve('Helm Thorns', lambda p: TH(p.both(0)), (-66, 10, -20), (66, 52, 62), M['mirror'], .4))
    # its two engines, leaning out: fins all the way up, a head with nuts, a plug and the cable to it
    AX = B.unit(V3(.26, .97, 0)); MID = V3(49.5, -5, -7); FIN = [(20.5 + 7.5 * math.sin(math.pi * (.16 + .72 * i / 12)), -31.5 + 5.15 * i) for i in range(13)]; two = lambda v: [tuple(v), (-v[0], *v[1:])]
    prof = [(15, -40), (20, -40), (20, -36), (15.5, -35)] + [z for r, h in FIN for z in ((15.5, h - 1.15), (r - .5, h - .72), (r, h - .25), (r, h + .25), (r - .5, h + .72), (15.5, h + 1.15))] + [(15.5, 33.5), (20.5, 34.5), (21, 36), (21, 40), (19.5, 41.6), (12, 42.2), (10.5, 44.5), (0, 44.8)]
    low = [(20, -40), (20, -36), (15.5, -34.1)] + [z for r, h in FIN for z in ((15.5, h - 1.0), (r, h), (15.5, h + 1.0))] + [(21, 35), (21, 40.5), (11.5, 43), (0, 44.8)]; e = studs('Helm Engines', two(MID), two(AX), prof, M['chrome'], 96, 30, low); e['sides'] = 16; out.append(e)
    X_, Y_ = B.unit(np.cross(AX, FORE)), V3(0, 0, 1); P = [q for k in range(6) for q in two(MID + AX * 41.2 + 15.6 * (math.cos(k * math.pi / 3) * X_ + math.sin(k * math.pi / 3) * Y_))]; out.append(studs('Helm Nuts', [(*q, 2.5) for q in P], two(AX) * 6, [(1, 0), (1, .9), (.8, 1.15), (.45, 1.15), (.42, 1.7), (0, 1.75)], M['mirror'], 6, 20)); out.append(studs('Helm Plugs', two(MID + AX * 44), two(AX), [(3.2, 0), (3.2, 2.6), (2.0, 3.0), (2.0, 7), (2.7, 7.6), (2.7, 11), (1.6, 12.4), (0, 12.6)], M['mirror'], 20, 40))
    t = MID + AX * 55; cable = B.Worm([tuple(t), tuple(t + AX * 9 + V3(1, 0, -2)), (63, 67, -16), (52, 67, -20), (42, 56, -20), (37, 44, -20)], [1.9] * 6, n=40); out.append(carve('Helm Cables', lambda p: cable(p.both(0)), (-74, 40, -30), (74, 82, 0), bpy.data.materials.get('Hide') or hide(), .45))
    # what they blow out goes round his jaw
    HD = B.Worm([(44, -38, 2), (55, -50, 9), (55, -70, 22), (38, -87, 37), (17, -94, 46), (0, -95.5, 48)], [6.0] * 6, up=FORE, n=80); WELD = [(i, w, r) for i, w, r in ((9, 1.3, 1.0), (12, 1.3, 1.0), (33, 1.0, .7), (52, 1.6, 1.3), (57, 1.6, 1.3))]
    def header(p):
        q = p.both(.4); d = HD(q)
        for i, w, r in WELD: e = B.hoop(q.to(HD.C[i], B.facing(HD.T[i])), 6.0, r, w / r); d = B.smin(d, e, .5)
        return d
    def joint(p):
        q = p.both(.4); d = B.brick(q.to((0, -94.5, 46.5)), 9.5, 8.6, 7.6, 1.6); d = B.cut(d, B.smax(B.brick(q.to((0, -94.5, 54.1)), 7.6, 6.7, 1.0, .6), -np.sqrt(q.x * q.x + (q.y + F4(94.5)) ** 2) + F4(4.4), .4), .3); v = q.to((0, -106, 46)); r = np.sqrt(v.x * v.x + v.z * v.z); t = -v.y * F4(.80) + v.z * F4(.60)
        e = B.smax(B.smax(r - F4(6.4), t - F4(4), .4), v.y - F4(6), .4); e = np.minimum(e, np.sqrt((r - F4(6.4)) ** 2 + (t - F4(3.7)) ** 2) - F4(1.1)); return np.minimum(d, B.cut(e, B.smax(r - F4(5.1), -t - F4(4), .4), .3))
    bump = {i: r for i, _, r in WELD}; at = sorted([(i, 0) for i in (0, 5, 17, 22, 27, 39, 45, 64, 71, 79)] + [(i + e, bump[i] if e == 0 else 0) for i in bump for e in (-1, 0, 1)]); out.append(rings(carve('Helm Headers', header, (-66, -122, -8), (66, -26, 60), M['mirror'], .5), HD, at)); out.append(carve('Helm Manifold', joint, (-14, -122, 32), (14, -80, 60), M['mirror'], .4)); out.append(studs('Helm Joint', [(x, y - 94.5, 53.2, 1.5) for x in (-6, 6) for y in (-5.1, 5.1)], [(0, 0, 1)] * 4, HEX, M['chrome'], 6, 20)); out.append(globe('Helm Exhaust', (0, -106.6, 45.6), 4.9, breath, 32)); wave = [z for i in range(8) for z in ((31, -58 - 5.2 * i), (34.5, -59.4 - 5.2 * i), (34.5, -61.4 - 5.2 * i), (31, -62.8 - 5.2 * i))]; o = studs('Helm Neck', [(0, 0, -8)], [(0, 1, 0)], wave[::-1], M['dark'], 72, 60, [z for i in range(8) for z in ((31, -57.6 - 5.2 * i), (34.8, -60.4 - 5.2 * i))][::-1]); out.append(alive(o, drum((0, 0, -8), UP, [(33.4, -100.5), (33.4, -57.5)], 28, 8), ribs=2))
    # the organ on top of him. Seven pipes, a mouth low in each with a lip over it, cut off towards you at their ends, and hot inside
    chest = lambda p: B.smin(B.brick(p.to((0, 52, -3)), 45, 6.5, 12.5, 2.5), B.brick(p.to((0, 57.4, -3)), 46.2, 1.5, 13.7, 1.0), .6); out.append(alive(carve('Helm Chest', chest, (-50, 42, -20), (50, 62, 14), steel, .5), B.cast(chest, (-50, 42, -20), (50, 62, 14), 260, .7, True, 0, bevel=0))); out.append(studs('Helm Chest Rivets', [(x, 53.6, 9.4, 1.35) for x in np.arange(-42, 43, 6)], [(0, 0, 1)] * 15, RIVET, M['mirror'], 12)); P = []
    for who, x0, R, y1 in (('A', 0, 6.3, 110), ('B', 13.7, 5.8, 103), ('C', 26.2, 5.2, 94), ('D', 37.4, 4.6, 83)):
        lo, hi = 63, y1 - 13.5
        def parts(p, x0=x0, y1=y1): q = p.both(0).to((x0, 0, -3)); return q, np.sqrt(q.x * q.x + q.z * q.z), (q.y - F4(y1)) * F4(.80) + q.z * F4(.60)
        def glass(q, w, lo=lo, hi=hi): y = q.y - np.clip(q.y, F4(lo), F4(hi)); return np.sqrt(q.x * q.x + y * y) - F4(w)          # a slot with round ends
        def pipe(p, R=R):
            q, r, t = parts(p); d = B.smax(B.smax(r - F4(R), t, .4), F4(46) - q.y, .4); d = np.minimum(d, np.sqrt((r - F4(R)) ** 2 + (t + F4(.3)) ** 2) - F4(1.1)); d = B.cut(d, B.smax(r - F4(R - 1.2), -t - F4(7), .4), .3); g = glass(q, R * .34); d = np.minimum(d, B.smax(B.smax(r - F4(R + .75), np.abs(g - F4(.55)) - F4(.6), .4), -q.z, .3)); return B.cut(d, B.smax(g, F4(R * .30) - q.z, .3), .3)
        def heat(p, R=R): q, r, t = parts(p); return B.smax(r - F4(R - .7), np.abs(t + F4(6)) - F4(1.2), .3)
        def full(p, R=R): q, r, t = parts(p); return B.smax(glass(q, R * .34 + .7), np.abs(q.z - F4(R * .40)) - F4(R * .16), .3)
        s_ = x0 + R + 3; out.append(carve(f'Helm Pipe {who}', pipe, (-s_, 44, -13), (s_, y1 + 8, 7), M['mirror'], .4)); out += [carve(f'Helm Breath {who}', heat, (-s_, 54, -13), (s_, y1 + 4, 7), breath, .45, 20), carve(f'Helm Level {who}', full, (-s_, 54, -13), (s_, y1 + 4, 7), level, .45, 20)]; P += [(x, 58.6, -3, R / 6) for x in ({x0, -x0})]
    o = studs('Helm Sockets', P, [(0, 1, 0)] * len(P), [(8.0, -1), (8.0, 1.6), (7.4, 2.4), (6.3, 2.4), (6.2, 0)], M['chrome'], 40, 35, [(8.0, -.5), (7.6, 2.4), (6.2, 2.4)]); o['sides'] = 12; out.append(o); return out
