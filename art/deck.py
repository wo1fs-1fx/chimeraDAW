# What the Deck on the Visuals page is made of: a saw blade for a platter with a tooth for every sixteenth of the bar, the record that lies on it, its label of
# three skulls, the arm (a spine, and a raven's skull whose beak is the needle), what the arm stands on, and two buttons with claws.
#   /Applications/Blender.app/Contents/MacOS/Blender -b --factory-startup -P art/deck.py -- OUTDIR base saw record label arm turret claw
# One unit is one point at k = 1, seen from straight above. The distances are those of a real one, in millimetres: the arm turns round a point 222 from the
# middle of the record, and its needle is 237 from there.
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from flesh import *
D_, L_ = 222.0, 237.0; MID = 225 + 24.7                          # which way the arm points in its picture, in degrees; the page turns it from there


def small(o, k, x, y, z, turn): o.scale = (k, k, k); o.location = (x, y, z); o.rotation_euler = (0, 0, turn); return o
def copy_(o): q = o.copy(); bpy.context.collection.objects.link(q); return q


# ================================================================== the platter turns, so its light comes from straight above. Tooth 0 is the one, at the top; the others follow against the clock, since it turns with it
def saw(out):
    overhead(2.5, .22); ir = iron('i', paint=(.022, .023, .025), bare=(.40, .41, .42), wear=1.05, rust=.50, reach=2.0); ch = chrome('c', v=.56, rough=.15, dirt=.8, rust=.14, beaten=.35); st = chrome('st', v=.27, rough=.27, dirt=1.0, rust=.34, pits=1.0, beaten=.6); red = mat('red', (.34, .0052, .0030), .1, .30, grain=.12, scale=1.2, coat=.9, coat_rough=.08)
    lathe('rim', [(145, 0), (145, 5.4), (146.2, 7.6), (148.5, 8.2), (156, 8.2), (158.4, 7.0), (159.2, 4.6), (159.2, 0)], ir, 512, cap=False); lathe('lip', [(143.6, 0), (143.6, 7.0), (144.5, 8.8), (146.2, 8.6), (147.0, 7.0)], ch, 512, cap=False)
    def tooth_(i, m, name):
        a = math.pi / 2 + 2 * math.pi * i / 16; big = i % 4 == 0; tip = (200 if i == 0 else 192) if big else 177; w = 12.5 if big else 8.6; q = lambda r, da, z: (r * math.cos(a + da), r * math.sin(a + da), z); I = Iron(2.2); s = 1.0 if big else .72
        I.worm([q(150, .050 * s, 4.6), q(150 + (tip - 150) * .36, .036 * s, 6.0), q(150 + (tip - 150) * .70, -.026 * s, 6.4), q(tip, -.142 * s, 4.4)], [w, w * .80, w * .44, .3], sec=lambda u, v, t, r: B.lens(u, v, r * F(1.35), r * F(.52), .12), n=60); return carved(name, I, (min(q(143, .09, 0)[0], q(tip + 6, -.2, 0)[0]) - 22, min(q(143, .09, 0)[1], q(tip + 6, -.2, 0)[1]) - 22, -2), (max(q(143, .09, 0)[0], q(tip + 6, -.2, 0)[0]) + 22, max(q(143, .09, 0)[1], q(tip + 6, -.2, 0)[1]) + 22, 18), m, .34, least=20)
    for i in range(16): tooth_(i, red if i == 0 else st, f't{i}')
    for i in range(16): a = math.pi / 2 + 2 * math.pi * (i + .5) / 16; screw_(152.4 * math.cos(a), 152.4 * math.sin(a), 8.0, 2.7, ch, i * 41, 1)
    shot(out, 'deck_saw', 412, 412, 3.1, normals=False)


# ================================================================== the record: the light stands still on it while it turns
def record(out):
    night(1.35, .85, 2.0, fill=1.35); m = mat('vinyl', (.105, .109, .117), 1.0, .30, aniso=.93, aniso_rot=.25, radial=True); T = m.node_tree; n, l = T.nodes, T.links; b = n['Principled BSDF']; tc = n.new('ShaderNodeTexCoord'); ln = n.new('ShaderNodeVectorMath'); ln.operation = 'LENGTH'; l.new(tc.outputs['Object'], ln.inputs[0])
    z = n.new('ShaderNodeTexNoise'); z.noise_dimensions = '1D'; z.inputs['Scale'].default_value = .55; z.inputs['Detail'].default_value = 9; z.inputs['Roughness'].default_value = .78; l.new(ln.outputs['Value'], z.inputs['W']); r = n.new('ShaderNodeMapRange'); l.new(z.outputs[0], r.inputs[0]); r.inputs[1].default_value = .30; r.inputs[2].default_value = .70; r.inputs[3].default_value = .20; r.inputs[4].default_value = .46; l.new(r.outputs[0], b.inputs['Roughness'])
    lathe('disc', [(4.0, 0), (4.0, 3.2), (47, 3.2), (48.4, 2.7), (56, 2.7), (57, 3.0), (141.6, 3.0), (142.6, 3.5), (143.6, 3.3), (144.0, 2.2), (144.0, 0)], m, 720, cap=False); shot(out, 'deck_rec', 296, 296, 3.4, normals=False, shade=False)


# ================================================================== the label: three skulls, chins together
def label(out):
    overhead(3.0, .26); K = chrome('k', v=.50, rough=.19, dirt=1.0, rust=.18, pits=1.0, beaten=.5); H = chrome('h', v=.34, rough=.22, dirt=.95, rust=.2, beaten=.5); base = iron('b', paint=(.13, .0035, .0022), bare=(.36, .33, .30), wear=.8, rust=.34, scratch=.9, reach=1.6); ch = chrome('c', v=.56, rough=.14, dirt=.7, rust=.1)
    lathe('disc', [(4.2, 0), (4.2, 3.6), (45.6, 3.6), (46.4, 3.0), (46.8, 0)], base, 256, cap=False); lathe('ring', [(44.0, 3.2), (44.0, 4.8), (44.8, 5.8), (46.0, 5.5), (46.8, 3.6)], ch, 256, cap=False)
    sk, jw, hn = carved('skull', skull_top(), (-62, -74, -2), (62, 76, 74), K, .62), carved('jaw', skull_jaw(), (-56, -100, -2), (56, 2, 66), K, .62), horns(H); k = .222
    for i in range(3):
        a = math.pi / 2 + 2 * math.pi * i / 3; t = a - math.pi / 2
        for o in (sk, jw, hn): small(o if i == 0 else copy_(o), k, 27.6 * math.cos(a), 27.6 * math.sin(a), 1.0, t)
    I = Iron(1.0)
    for i in range(9): a = 2 * math.pi * i / 9; I.thorn((8.6 * math.cos(a), 8.6 * math.sin(a), 4.6), (-math.cos(a), -math.sin(a)), 5.4, 1.5, 0, .5)          # teeth round the hole
    carved('teeth', I, (-12, -12, 0), (12, 12, 12), chrome('t', v=.62, rough=.12), .16, least=8); shot(out, 'deck_label', 100, 100, 5, normals=False)


# ================================================================== the arm. s: how far along it from where it turns, u: to its left, z: up
def at_(s, u=0.0, z=0.0): a = math.radians(MID); c, n = math.cos(a), math.sin(a); return (s * c - u * n, s * n + u * c, z)
def sway(s): t = min(1, max(0, (s - 26) / 148)); return 12.5 * math.sin(math.pi * t) * (1 - .35 * t) - 15.5 * t ** 2.6
def arm(out):
    night(1.05, .34, 1.7, fill=1.2); K = iron('k', paint=(.34, .31, .245), bare=(.26, .23, .18), rough=.30, wear=.5, rust=.36, scratch=.35, spots=.25, relief=.4, rusty=((.15, .028, .010), (.045, .011, .006))); ch = chrome('c', v=.55, rough=.13, dirt=.8, rust=.12, beaten=.3); ir = iron('i', paint=(.024, .025, .027), bare=(.44, .45, .45), wear=1.0, rust=.4); R = B.rot((0, 0, 1), MID - 90)
    N = 16; V = []; G = 1.42          # G: how much larger the head is than a real one
    for i in range(N): t = i / (N - 1); s = 30 + 146 * t; V.append((at_(s, sway(s), 20 - 3 * t), R @ B.rot((0, 0, 1), math.degrees(math.atan2(sway(s + 1) - sway(s - 1), 2))), 1.18 - .52 * t))
    cord = B.Worm([at_(s, sway(s), 19 - 3 * (s - 30) / 160) for s in (14, 40, 70, 100, 130, 156, 174, 188)], [4.4, 4.2, 4.0, 3.7, 3.4, 3.0, 2.7, 2.4], n=90)
    def bones(p):
        d = cord(p)
        for c, r, k in V:
            q = p.to(c, r)
            if q.off(17 * k): continue
            e = B.brick(q, 6.2 * k, 3.5 * k, 5.0 * k, 2.0 * k); w = B.rod(q, (-13.5 * k, 2.6 * k, -1), (13.5 * k, 2.6 * k, -1), 1.7 * k, 1.7 * k); w2 = B.rod(q, (-6 * k, -2.0 * k, 2), (-12 * k, -5.5 * k, 1), 1.9 * k, .7 * k); w3 = B.rod(q, (6 * k, -2.0 * k, 2), (12 * k, -5.5 * k, 1), 1.9 * k, .7 * k); h = B.rod(q, (0, 1.6 * k, 4 * k), (0, -5.4 * k, 10.5 * k), 2.3 * k, 1.0 * k)
            for x in (e, w, w2, w3, h): d = x if d is B.FAR else (d if x is B.FAR else B.smin(d, x, 1.5 * k))
        return d
    lo, hi = np.array([at_(10), at_(206), at_(100, 30), at_(100, -20)]).min(0) - 18, np.array([at_(10), at_(206), at_(100, 30), at_(100, -20)]).max(0) + 18; carved('bones', bones, (lo[0], lo[1], 0), (hi[0], hi[1], 42), K, .34, least=30)
    # the raven: the tip of its beak is the needle, 237 from where the arm turns. The whole of it is turned inwards, the way the head of an arm is
    M_ = B.rot((0, 0, 1), MID - 90 + 13) @ R3((0, 0, 1), 180); c0 = at_(237 - 37 * G * math.cos(math.radians(13)), -37 * G * math.sin(math.radians(13)), 17); eye = mat('eye', (.075, .0016, .0010), 0, .10, emit=RED, power=0, coat=1)
    beak = B.Worm([(0, -8 * G, 3 * G), (0, -19 * G, 4 * G), (0, -30 * G, 1 * G), (0, -37 * G, -8 * G)], [7.6 * G, 5.2 * G, 3.1 * G, .35], up=(0, 0, 1), n=80); low = B.Worm([(0, -6 * G, -3.5 * G), (0, -18 * G, -4.5 * G), (0, -28 * G, -6 * G)], [4.6 * G, 3 * G, .5], up=(0, 0, 1), n=50)
    def raven(p):
        q = p.to(c0, M_); d = B.egg(q.to((0, 2 * G, 0)), 11.2 * G, 13.2 * G, 9.2 * G)
        for x, k in ((beak(q, lambda u, v, t, r: B.oval(u, v, r * F(.86), r * F(1.05))), 4.0 * G), (low(q), 1.0 * G), (B.egg(q.to((0, 13 * G, -1 * G)), 6.5 * G, 7 * G, 6.5 * G), 4.5 * G)): d = x if d is B.FAR else (d if x is B.FAR else B.smin(d, x, k))
        if d is B.FAR: return d
        for sx in (-1, 1):
            for at, r, k in (((sx * 8.6, -3.2, 5.4), (5.1, 5.3, 5.4), 1.4), ((sx * 2.4, -15.2, 8.6), (1.3, 3.0, 2.0), .8)): e = B.egg(q.to(tuple(v * G for v in at)), *(v * G for v in r)); d = d if e is B.FAR else B.smax(d, -e, k * G)
        # cracks over the skull, a brow over each eye, and a seam down the middle
        for sx in (-1, 1): e = B.rod(q, (sx * 3.2 * G, 2.6 * G, 9.4 * G), (sx * 11.2 * G, -5.6 * G, 8.0 * G), 1.5 * G, .8 * G); d = d if e is B.FAR else B.smin(d, e, 1.6 * G)
        e = B.rod(q, (0, 14 * G, 8.4 * G), (.6 * G, -6 * G, 9.9 * G), .42 * G, .30 * G); d = d if e is B.FAR else B.smax(d, -e, .5 * G); return d
    lo, hi = np.array(at_(160, 30)), np.array(at_(246, -30)); carved('raven', raven, (min(lo[0], hi[0]) - 18, min(lo[1], hi[1]) - 14, -4), (max(lo[0], hi[0]) + 26, max(lo[1], hi[1]) + 16, 40), K, .26, least=20)
    for sx in (-1, 1): e = np.array(c0) + M_ @ (np.array((sx * 6.8, -3.2, 3.7)) * G); R_ = 3.1 * G; lathe('eye', [(R_, -1.0)] + [(R_ * math.cos(a), R_ * math.sin(a)) for a in (0, .25, .5, .75, 1.0, 1.25)] + [(.001, R_)], eye, 48, loc=tuple(float(v) for v in e))
    # where it turns, and the weight behind it: iron, with a crown of thorns
    lathe('pivot', [(15.5, 9), (15.5, 25), (14.4, 27.4), (11.0, 28.6), (10.6, 30.2), (6.0, 31.4), (.001, 31.6)], ir, 128); lathe('cap', [(8.2, 29.6), (8.2, 32.4), (7.0, 33.8), (.001, 34.4)], ch, 96); screw_(0, 0, 34.0, 4.2, ch, 20)
    for u in (-1, 1): lathe('gimbal', [(3.6, 0), (3.6, 4), (2.6, 5), (.001, 5.2)], ch, 48, loc=at_(0, u * 15.2, 25.0))
    a = math.radians(MID)
    def along(o, s): o.rotation_euler = (0, math.pi / 2, a); o.location = at_(s, 0, 20); return o
    along(lathe('rod', [(3.4, -56), (3.4, 20)], ch, 48, cap=False), 0); along(lathe('weight', [(.001, -58), (11.0, -58), (13.6, -56), (14.2, -53), (14.2, -40), (13.0, -37.4), (15.4, -35.6), (15.4, -31.4), (13.4, -29.4), (.001, -29.4)], ir, 128), 0); I = Iron(1.0)
    for i in range(12): t = 2 * math.pi * i / 12; c = np.array(at_(-46.5, 13.6 * math.cos(t), 20 + 13.6 * math.sin(t))); e = np.array(at_(-50, 23 * math.cos(t), 20 + 23 * math.sin(t))); I.worm([tuple(c), tuple((c + e) / 2), tuple(e)], [3.0, 1.9, .15], n=20)
    q = at_(-46.5); carved('crown', I, (q[0] - 27, q[1] - 27, 0), (q[0] + 27, q[1] + 27, 48), ch, .30, least=10)
    shot(out, 'deck_arm', 180, 336, 3.4, -36, -92, normals=False); plain(); only((eye, 14.0)); shot(out, 'deck_arm_lit', 180, 336, 3.4, -36, -92, 64, normals=False, shade=False)


# ================================================================== what the arm stands on
def turret(out):
    night(1.0, .30, 1.7); ir = iron('i', paint=(.028, .029, .031), bare=(.45, .46, .46), wear=1.05, rust=.44, reach=2.0); ch = chrome('c', v=.54, rough=.14, dirt=.85, rust=.14, beaten=.35); ring('crown', 24, 33.5, ch, spikes=8, long=13, wide=.34, high=8.5, turn=math.pi / 8, sharp=2.0)
    lathe('foot', [(28, 0), (28, 8), (26.6, 10.4), (22.4, 11.2), (21.4, 13.6), (18.6, 14.6), (18.0, 17.5), (.001, 17.5)], ir, 192)
    for i in range(8): a = 2 * math.pi * i / 8; screw_(24.4 * math.cos(a), 24.4 * math.sin(a), 11.0, 2.2, ch, i * 37, 1)
    shot(out, 'deck_turret', 104, 104, 3.4, normals=False)


# ================================================================== the body: as large as a real one, so the blade's teeth reach over its edges. Under the blade is a trench with light in it (deck_base_lit), on the right the slot for the tempo
BW, BH, BX, BY = 474, 376, 20, 0; SLOT = (223, -80, 148)                 # its size and its middle; where the slot is, and how long
def base(out):
    night(1.05, .42, 1.8, fill=1.1); ir = iron('i', paint=(.021, .022, .024), bare=(.40, .41, .41), wear=1.0, rust=.52, scratch=.30, reach=2.6); ed = iron('e', paint=(.030, .031, .033), bare=(.46, .47, .47), wear=1.25, rust=.40, reach=2.2); ch = chrome('c', v=.50, rough=.16, dirt=.9, rust=.18, beaten=.4); dk = mat('dk', (.006, .006, .006), .2, .7); glow = lit('glow', RED, 0); T = Tree(glow); T.into(Emission_Color=T.mix(((T.noise(.085, 7, .68) - .40) * 3.6).sat(), (.045, .0006, .0003), (1, .055, .013)))          # embers
    pts = cutr(BW, BH, 30); P = lambda q: [(x + BX, y + BY) for x, y in q]; slab('foot', P(pts), [(-2, 0), (-2, 5), (0, 7.5)], ed); slab('body', P(cutr(BW - 7, BH - 7, 28)), [(0, 5), (0, 9.4), (1.6, 11.2)], ir)
    for x, y, w, h in ((BX, BY + BH / 2 - 9, BW - 84, 7), (BX, BY - BH / 2 + 9, BW - 84, 7), (BX - BW / 2 + 9, BY, 7, BH - 84), (BX + BW / 2 - 9, BY, 7, BH - 84)): slab('rail', [(x + a, y + b) for a, b in cutr(w, h, 2.4)], [(0, 10.6), (0, 13.6), (1.2, 14.8)], ed)
    lathe('trench', [(166.4, 11.0), (166.4, 13.6), (167.6, 15.2), (170.6, 15.0), (172.4, 13.2), (173.2, 11.0)], ed, 384, cap=False); lathe('pit', [(150, 11.6), (166.4, 11.6)], glow, 256, cap=False); lathe('hub', [(.001, 11.9), (151, 11.9)], dk, 128); gh = lathe('ghost', [(.001, 15), (158, 15), (158, 23), (.001, 23)], dk, 192); gh.visible_camera = False          # what lies on it, not in the picture, only its shadow
    for i in range(24): a = 2 * math.pi * (i + .5) / 24; screw_(177 * math.cos(a), 177 * math.sin(a), 11.2, 2.1, ch, i * 53, 1) if abs(177 * math.cos(a) - BX) < BW / 2 - 16 and abs(177 * math.sin(a)) < BH / 2 - 19 else None
    # the slot, its scale, and the plate they are in
    sx, sy, sl = SLOT; slab('plate', [(sx + a, sy + b) for a, b in cutr(33, sl + 22, 5)], [(0, 11), (0, 12.8), (.9, 13.6)], ed); slab('slot', [(sx + a, sy + b) for a, b in cutr(6.4, sl, 2.6)], [(0, 13.0), (0, 13.9)], dk)
    for i in range(17): y = sy - sl / 2 + 8 + (sl - 16) * i / 16; w = 6.4 if i % 8 == 0 else 4.2 if i % 4 == 0 else 2.6; [slab('tick', [(sx + s * (5.4 + w / 2) + a, y + b) for a, b in cutr(w, .9, .1)], [(0, 13.4), (0, 14.0)], ch) for s in (-1, 1)]
    for x, y in ((-201, 176), (-201, -176), (241, 176), (241, -176)): x0, y0 = x - 14 * (1 if x > 0 else -1), y - 8 * (1 if y > 0 else -1); lathe('wash', [(9.2, 10.8), (9.2, 12.2), (8.0, 13.2), (6.0, 13.2)], ed, 64, loc=(x0, y0, 0), cap=False); screw_(x0, y0, 12.4, 6.0, ch, 25 + x, 0)
    # vents over the slot
    for i in range(5): slab('vent', [(sx + a, 18 + i * 9 + b) for a, b in cutr(26, 4.2, 1.6)], [(0, 11.0), (0, 11.5)], dk)
    # briars: they come out from under it at two corners and hold on to it
    I = Iron(2.0); rng = random.Random(7)
    def briar(pts, r0, n):
        r = [r0 * (1 - .86 * i / (len(pts) - 1)) for i in range(len(pts))]; I.worm(pts, r, n=70); L = np.array(pts, float); d = np.linalg.norm(np.diff(L, axis=0), axis=1); T = np.concatenate([[0], np.cumsum(d)])
        for j in range(n):
            u = T[-1] * (j + .6) / (n + .4); q = np.array([np.interp(u, T, L[:, c]) for c in range(3)]); e = np.array([np.interp(min(u + 2, T[-1]), T, L[:, c]) for c in range(3)]) - q; e /= np.linalg.norm(e) + 1e-6; s = 1 if j % 2 else -1; k = r0 * (1 - .7 * u / T[-1]); w = np.array((-e[1] * s + e[0] * .5, e[0] * s + e[1] * .5)); w /= np.linalg.norm(w); I.thorn((q[0], q[1], q[2] + k * .3), tuple(w), k * (2.9 + rng.random()), k * .95, .25 * s, .35)
    briar([(266, 150, 4), (250, 128, 14), (257, 96, 17), (246, 66, 16), (254, 34, 16), (245, 8, 15), (251, -14, 14)], 5.2, 11); briar([(236, 196, 4), (206, 184, 15), (176, 190, 17), (148, 180, 16), (118, 186, 16), (92, 179, 14)], 4.8, 9)
    briar([(-226, -120, 4), (-210, -92, 14), (-216, -58, 16), (-204, -26, 16), (-212, 6, 15), (-204, 30, 14)], 5.0, 10); briar([(-168, -196, 4), (-140, -183, 15), (-108, -188, 16), (-78, -180, 16), (-46, -185, 14)], 4.6, 8)
    for i, (x, y, a) in enumerate([(-217, 60, 180), (-217, 96, 180), (257, -40, 0), (257, -76, 0), (257, -112, 0), (60, -188, -90), (96, -188, -90), (132, -188, -90), (-60, 188, 90), (-24, 188, 90), (12, 188, 90)]): t = math.radians(a); I.thorn((x - 4 * math.cos(t), y - 4 * math.sin(t), 8), (math.cos(t), math.sin(t)), 19, 5.6, 0, .1)
    lo, hi = (-262, -226, -1), (300, 226, 27); carved('briars', I, lo, hi, ch, .62, least=30); shot(out, 'deck_base', 560, 452, 2.9, 20, 0, normals=False); plain(); only((glow, .95)); shot(out, 'deck_base_lit', 560, 452, 1.4, 20, 0, 64, normals=False, shade=False)


# ================================================================== the face that is on the air: the horned skull from the front, its jaw by itself. Only how light it is gets used, so the light is hard and comes from one side
def face(out):
    for name in ('tv_skull', 'tv_jaw'):
        night(1.9, .0, 1.2, fill=.55); K = chrome('k', v=.72, rough=.30, dirt=1.0, rust=0, pits=1.0, beaten=.5)
        if name == 'tv_skull': carved('skull', skull_top(), (-62, -74, -2), (62, 76, 74), K, .5); horns(chrome('h', v=.62, rough=.26, dirt=1.0, rust=0, beaten=.5))
        else: carved('jaw', skull_jaw(), (-56, -100, -2), (56, 2, 66), K, .5)
        shot(out, name, 280, 240, 3, 0, 6, 64, normals=False)


# ================================================================== a round button held by six claws, dark and alight
def claw(out):
    for name in ('deck_btn', 'deck_btn_on'):
        on_ = name == 'deck_btn_on'; night(1.05, .35, 1.5); ir = iron('i', paint=(.026, .027, .029), bare=(.45, .46, .46), wear=1.05, rust=.42, reach=1.8); ch = chrome('c', v=.58, rough=.12, dirt=.75, rust=.1, beaten=.3); lathe('collar', [(33.5, 0), (33.5, 5.6), (32.0, 8.0), (28.6, 8.8), (26.2, 7.4), (25.4, 3.0)], ir, 192, cap=False); m = bpy.data.materials.new('lens'); T = Tree(m); rr = ((T.x * T.x + T.y * T.y) ** .5 / 25).sat()
        if on_: gl = 1 - rr * .72; T.into(Base_Color=(.10, .003, .001), Roughness=.22, Emission_Color=T.mix(gl, (1, .003, .001), (1, .034, .011)), Emission_Strength=gl ** 1.4 * .86 + .05, Coat_Weight=.6, Coat_Roughness=.05)
        else: T.into(Base_Color=(.030, .0014, .0011), Roughness=.17, Emission_Color=(1, .010, .004), Emission_Strength=(1 - rr) ** 2 * .030 + .006, Coat_Weight=1.0, Coat_Roughness=.05)
        lathe('lens', [(25.2, 0), (25.2, 4.6), (24.0, 7.4), (21.4, 9.2), (17.4, 10.4), (11.0, 11.4), (.001, 11.8)], m, 192); I = Iron(1.3)
        for i in range(6):
            a = math.radians(30 + 60 * i); q = lambda r, z, da=0.0: (r * math.cos(a + da), r * math.sin(a + da), z); I.worm([q(39, 4), q(34, 11.5), q(27, 15.0, .05), q(20.5, 12.6, .14)], [5.0, 5.4, 3.4, .3], n=40); I.thorn(q(35, 7), (math.cos(a + .9), math.sin(a + .9)), 12, 3.4, -.5, .1); I.thorn(q(35, 7), (math.cos(a - .9), math.sin(a - .9)), 12, 3.4, .5, .1)
        carved('claws', I, (-52, -52, -2), (52, 52, 22), ch, .28, least=20); shot(out, name, 104, 104, 4, normals=False)


if __name__ == '__main__':
    import time
    a = sys.argv[sys.argv.index('--') + 1:]; out = a[0].rstrip('/') + '/'; os.makedirs(out, exist_ok=True)
    for n in a[1:]: t = time.time(); globals()[n](out); print('made', n, round(time.time() - t, 1), flush=True)
