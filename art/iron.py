# The interface's parts: worn steel plates, thorned frames, the gauge with the skull, meters, a speaker, knobs, keys. Modelled, lit and photographed here from
# nothing but this file, rust.py (what they are made of) and gothic.py (the ironwork).
#   /Applications/Blender.app/Contents/MacOS/Blender -b --factory-startup -P art/iron.py -- OUTDIR steel plate thorns ...
# `zsh art/make.sh` renders them with everything else and packs them into web/art. One unit is one point on the screen. Next to most pictures lies a second
# one, name_n.png: which way every spot of it faces, so that the interface can throw its own red light on it while the music plays.
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gothic import *
HERE = os.path.dirname(os.path.abspath(__file__)); FONTS = os.path.join(HERE, '..', 'web', 'fonts')


FINE = None                                                     # for pictures finer than usual: ({name: pixels to a point}, what to call them)
def shot(out, name, w, h, px=3, cx=0, cy=0, samples=96, floor=0, normals=True, shade=True):       # w by h points round cx, cy. Its shadow falls on a floor that isn't there, and the second picture knows nothing of it
    if FINE:
        if name not in FINE: return
        px, normals, name = FINE[name], False, name + '_hi'
    sc = bpy.context.scene; sc.render.film_transparent = True; cam = camera(w, h, px, cx, cy, 500); fl = catcher(900, floor) if shade else None; take(out + name + '.png', samples, False)
    if normals:
        if fl: fl.hide_render = True
        keep = out + name + '.png'; tmp = out + name + '_t.png'; take(tmp, 20, True); os.replace(out + name + '_t_n.png', out + name + '_n.png'); os.remove(tmp); sc.compositing_node_group = None
        if fl: fl.hide_render = False
    bpy.data.objects.remove(cam); (bpy.data.objects.remove(fl) if fl else None)


def only(*lights):                                              # everything dark but these: light to be added on top of the picture
    for o in bpy.data.objects:
        if o.type == 'LIGHT': o.hide_render = True
    n = bpy.context.scene.world.node_tree.nodes['Background']
    for l in list(n.inputs[0].links): bpy.context.scene.world.node_tree.links.remove(l)
    n.inputs[0].default_value = (0, 0, 0, 1)
    for m, p in lights: m.node_tree.nodes['Principled BSDF'].inputs['Emission Strength'].default_value = p


def write_(s, size, x, y, m, face='chrome.ttf', turn=0.0, z=.5, deep=.05, align='CENTER', shear=0.0):           # words, as flat shapes of light or paint
    c = bpy.data.curves.new('t', 'FONT'); c.body = s; c.size = size; c.extrude = deep; c.align_x = align; c.align_y = 'CENTER'; c.shear = shear; p = os.path.join(FONTS, face); c.font = bpy.data.fonts.load(p, check_existing=True); o = bpy.data.objects.new('t', c); bpy.context.collection.objects.link(o); o.location = (x, y, z); o.rotation_euler = (0, 0, turn); c.materials.append(m); return o


def bar(x0, y0, x1, y1, w, m, z=.5, w1=None):                      # a flat stroke
    d = Vector((x1 - x0, y1 - y0)); d.normalize(); n = Vector((-d.y, d.x)); a, b = w / 2, (w if w1 is None else w1) / 2; me = bpy.data.meshes.new('b'); me.from_pydata([(x0 + n.x * a, y0 + n.y * a, z), (x0 - n.x * a, y0 - n.y * a, z), (x1 - n.x * b, y1 - n.y * b, z), (x1 + n.x * b, y1 + n.y * b, z)], [], [(0, 1, 2, 3)]); return put(me, 'b', m, False)


def arc(cx, cy, r0, r1, a0, a1, m, z=.5, n=90, r2=None, r3=None):    # a band of a circle, degrees. r2, r3: what it has grown or shrunk to at its end
    v, f = [], []
    for i in range(n + 1): t = i / n; a = math.radians(a0 + (a1 - a0) * t); p, q = r0 + ((r2 if r2 is not None else r0) - r0) * t, r1 + ((r3 if r3 is not None else r1) - r1) * t; v += [(cx + p * math.cos(a), cy + p * math.sin(a), z), (cx + q * math.cos(a), cy + q * math.sin(a), z)]
    for i in range(n): f.append((2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2))
    me = bpy.data.meshes.new('a'); me.from_pydata(v, [], f); return put(me, 'a', m, False)


def screw_(x, y, z, r, m, turn=0.0, kind=0): lathe('s', [(r, z - 1), (r, z + r * .34), (r * .90, z + r * .55), (r * .62, z + r * .70), (.001, z + r * .74)], m, 48, loc=(x, y, 0)); a = math.radians(turn); (slab('sl', [(x + px * math.cos(a) - py * math.sin(a), y + px * math.sin(a) + py * math.cos(a)) for px, py in outline(r * 1.75, r * .34, r * .05)], [(0, z + r * .30), (0, z + r * .80)], pit(), smooth=False) if kind == 0 else slab('hx', [(x + r * .52 * math.cos(a + k * math.pi / 3), y + r * .52 * math.sin(a + k * math.pi / 3)) for k in range(6)], [(0, z + r * .2), (0, z + r * .80)], pit(), smooth=False))


# ================================================================== sheets of metal that repeat without a seam: what everything is cut from
def sheet_(out, name, N, m, sun=3.0):
    sunny(sun); me = bpy.data.meshes.new('p'); k = 64; v = [(N * (i / k - .5), N * (j / k - .5), 0) for j in range(k + 1) for i in range(k + 1)]; me.from_pydata(v, [], [(j * (k + 1) + i, j * (k + 1) + i + 1, (j + 1) * (k + 1) + i + 1, (j + 1) * (k + 1) + i) for j in range(k) for i in range(k)]); put(me, 'p', m(), True); bpy.context.scene.render.film_transparent = False; camera(N, N, 2, z=500); take(out + name + '.png', 160, True); bpy.context.scene.compositing_node_group = None
def steel(out): sheet_(out, 'steel', 640, lambda: iron('a', N=640, edges=False, rust=.14, wear=.42, scratch=.75, spots=.45, stain=.55), 4.4)
def bone(out): sheet_(out, 'bone', 384, lambda: cream('c', N=384, edges=False, rust=.22, wear=.46, scratch=.6, stain=.7))


# ================================================================== plates: their edges, where the paint has come off and the rust has got in. The middle is cut from the sheets
def plate(out):
    for name, m, kw in (('plate', iron, dict(rust=.98, wear=.85, reach=6.5, rusty=((.185, .052, .013), (.042, .013, .005)))), ('plate2', cream, dict(rust=1.05, wear=1.0, reach=5.0)), ('rail', iron, dict(paint=(.085, .090, .088), bare=(.42, .44, .44), rust=.98, wear=1.0, scratch=.8, reach=6.0, rusty=((.200, .058, .014), (.048, .015, .006))))):
        night(1.0, 0, 2.0); W, H = 384, 256; slab('p', outline(W, H, 2.4, 5), [(0, 0), (0, 2.6), (.35, 3.3), (1.0, 3.6)], m('m', rim=(W, H, 0, 0), **kw), smooth=False); shot(out, name, W + 20, H + 20, 2)


# ================================================================== the frame of thorns round a display. It repeats every 128 points, so it fits one of any size
P = 128
def vine_on(I, a, b, r, seed, gap=15.0, big=13.0, sides=(1, 1, -1), twist=3, amp=1.4, skip=None):          # from a to b, a whole number of periods: every period is the same
    a, b = V3(*a), V3(*b); L = np.linalg.norm(b - a); n = (b - a) / L; s = V3(-n[1], n[0]); k = round(L / P); R = random.Random(seed); step_ = 2.0; N = int(L / step_); C = [a + n * step_ * i + s * amp * math.sin(2 * math.pi * 2 * step_ * i / P + seed) for i in range(N + 1)]; z0 = r * .9; w = lambda i, f, p: 1 + .15 * math.sin(2 * math.pi * f * step_ * i / P + p)
    I.worm([(*C[i], z0) for i in range(0, N + 1, 2)], [r * w(i, 3, seed) for i in range(0, N + 1, 2)], n=N + 1); ph = lambda i: 2 * math.pi * twist * step_ * i / P + seed
    I.worm([(*(C[i] + s * math.sin(ph(i)) * r * 1.15), z0 + math.cos(ph(i)) * r * .95) for i in range(0, N + 1, 2)], [r * .52 * w(i, 2, seed + 1) for i in range(0, N + 1, 2)], n=int(N * 1.3)); T = []
    m = round(P / gap)
    for j in range(m): t = (j + .5 + R.uniform(-.25, .25)) / m * P; sd = sides[j % len(sides)]; lz = R.choice((-1, 1)); T.append((t, sd, lz, big * R.uniform(.5, 1.12), R.uniform(.25, .9), R.uniform(.62, .88), R.uniform(.4, 1.15), R.uniform(-.1, .35), R.random(), R.uniform(-.8, .8), R.uniform(.22, .45)))
    for q in range(k):
        for t, sd, lz, ln, tilt, rr_, bend, up, two, tl, sh in T:
            d = q * P + t; i = min(N, round(d / step_)); at = C[i]
            if skip and skip(d, L): continue
            I.thorn((*(at + s * sd * r * .5), z0 + .2 * r), s * sd + n * lz * tilt, ln, r * rr_, -sd * lz * bend, up)
            if two < .7: I.thorn((*(at - s * sd * r * .4), z0 + r * .4), s * -sd + n * tl, big * sh, r * .5, bend * lz, .25)
    return I


def thorns(out):
    night(1.0, 0, 2.2); W, H, r = 384, 256, 3.5; w, h = W / 2, H / 2; I = Iron(2.3); near = lambda d, L: d < 20 or d > L - 20
    vine_on(I, (-w, h), (w, h), r, 1, 15, 13, (1, 1, -1), skip=near); vine_on(I, (w, h), (w, -h), r, 5, 16, 12, (1, -1, 1), skip=near); vine_on(I, (w, -h), (-w, -h), r, 3, 15, 12, (1, 1, -1), skip=near); vine_on(I, (-w, -h), (-w, h), r, 8, 16, 12, (1, 1, -1), skip=near)
    for x, y in ((-1, 1), (1, 1), (-1, -1), (1, -1)):
        c = V3(x * w, y * h); s = x * y
        for d, L, r_, b, z in (((x, y), 33, 5.6, .35 * s, .16), ((x * .22, y), 27, 4.6, -.85 * s, .12), ((x, y * .22), 27, 4.6, .85 * s, .12), ((-x, y * .42), 24, 3.6, .75 * s, .25), ((x * .42, -y), 24, 3.6, -.75 * s, .25), ((-x * .5, -y * .5), 13, 3.2, .3 * s, .5), ((x * .62, y), 17, 3.0, -.4 * s, .5), ((x, y * .62), 17, 3.0, .4 * s, .5)): I.thorn((*c, 3.4), d, L, r_, b, z)
    carved('t', I, (-w - 44, -h - 44, -2), (w + 44, h + 44, 18), chrome('k', v=.46, rough=.16, dirt=.95, rust=.16, beaten=.4), .40); shot(out, 'thorns', W + 80, H + 80, 3)


# ================================================================== what divides the window: a rail with a vine wound round it, and a boss where two of them cross
def vines(out):
    for name, flip in (('vine_h', False), ('vine_v', True)):
        night(1.0, 0, 2.2); q = (lambda x, y: (y, x)) if flip else (lambda x, y: (x, y)); L = 4 * P; rail_ = iron('r', paint=(.05, .052, .052), bare=(.40, .42, .42), wear=1.1, rust=.34); me = slab('r', [q(*p) for p in outline(L, 7.6, .4, 2)][::(-1 if flip else 1)], [(0, 0), (0, 3.2), (.9, 4.4), (1.6, 4.7)], rail_, smooth=False)
        for i in range(int(L / 32)): x = -L / 2 + 16 + i * 32; slab('j', [q(*p) for p in outline(3.4, 10.4, .8, 3, cx=x)][::(-1 if flip else 1)], [(0, 0), (0, 5.0), (.7, 5.9)], rail_, smooth=False)
        I = Iron(2.0); vine_on(I, q(-L / 2, 0), q(L / 2, 0), 2.7, 11 if flip else 4, 15, 14, (1, -1), 2, 3.0); carved('v', I, (*[v - 3 for v in q(-L / 2, -24)], -2), (*[v + 3 for v in q(L / 2, 24)], 18), chrome('k', v=.42, rough=.17, dirt=.95, rust=.2, beaten=.4), .40); shot(out, name, *q(2 * P + 24, 48), 3)
def boss(out):
    night(1.0, 0, 2.0); ring('ring', 7.5, 14.5, chrome('k', v=.58, rough=.12, dirt=.8, rust=.1), 8, 11, .30, 8, math.pi / 2); lathe('dome', [(8.2, 0), (8.2, 4.4)] + [(8.2 * math.cos(a), 4.4 + 5.6 * math.sin(a)) for a in (.2, .4, .6, .8, 1.0, 1.2, 1.4)] + [(.001, 10)], chrome('d', v=.34, rough=.12, dirt=.5), 72); shot(out, 'boss', 56, 56, 4)


# ================================================================== the gauge: a dial, its ring, and the skull that holds it. The dial turns round (0, 38); -36 LUFS stands at 169 degrees, 0 at 11
DX, DY, D0, D1 = 0, 38, 169, 11
def skull_(out):
    night(1.0, .30, 2.2); K = chrome('k', v=.46, rough=.17, dirt=1.0, rust=.14, pits=1.0, beaten=.55); C = chrome('c', v=.6, rough=.12); sk = carved('skull', skull_top(), (-62, -74, -2), (62, 76, 74), K, .40); hn = horns(chrome('h', v=.30, rough=.22, dirt=.95, rust=.2, beaten=.5)); tl = math.radians(-8)
    cl = lathe('claw', [(11.4, 0), (11.6, 2.6), (10.2, 4.2), (8.6, 3.6), (8.2, 1.4)], C, 72, loc=(0, 34, 53), cap=False); cl.rotation_euler = (tl, 0, 0); gm = mat('gem', (.20, .003, .0015), 0, .05, coat=1, coat_rough=.02, emit=RED, power=.10); ge = lathe('gem', [(8.4, 1)] + [(8.4 * math.cos(a), 1 + 5.4 * math.sin(a)) for a in (.25, .5, .75, 1, 1.25)] + [(.001, 6.4)], gm, 72, loc=(0, 34, 53)); ge.rotation_euler = (tl, 0, 0)
    em = lit('eye', RED, .0); eyes = [lathe('eye', [(5.4, 0)] + [(5.4 * math.cos(a), 5.4 * math.sin(a)) for a in (.3, .6, .9, 1.2)] + [(.001, 5.4)], em, 48, loc=(x * 18.6, -1.2, 37)) for x in (-1, 1)]; shot(out, 'skull', 244, 180, 3, 0, 22)          # from y -68 to 112
    jaw = carved('jaw', skull_jaw(), (-56, -100, -2), (56, 2, 66), K, .40); [setattr(o, 'hide_render', True) for o in (sk, hn, cl, ge, *eyes)]; shot(out, 'jaw', 96, 100, 3, 0, -48, normals=False)                                                  # from y -98 to 2
    for o in (sk, hn, cl, ge, *eyes): o.hide_render = False
    sc = bpy.context.scene; only((em, 26.0), (gm, 0)); shot(out, 'skull_eyes', 244, 208, 3, 0, 8, normals=False, shade=False); only((em, 0), (gm, 9.0)); shot(out, 'skull_gem', 244, 208, 3, 0, 8, normals=False, shade=False)          # what the eyes and the jewel throw on it, jaw and all. From y -96 to 112
    gw = lit('dial', RED, 2.4); a_ = arc(DX, DY, 46, 90, 178, 2, gw, 2.0); a_.visible_camera = False; only((em, 0), (gm, 0)); shot(out, 'skull_dial', 244, 208, 3, 0, 8, normals=False, shade=False)                                                          # and what the dial behind it does
def gring(out):                                                # from x -122 to 122, y -70 to 148
    night(1.0, .25, 2.2); seg = 360; rb = rubber('rb'); lathe('tyre', [(91, 0), (91, 5), (92.5, 10), (95.5, 12.6), (99, 13), (102, 11), (104.4, 6.5), (105, 0)], iron('t', paint=(.020, .021, .022), bare=(.4, .4, .4), wear=.9, rust=.36), seg, loc=(DX, DY, 0), cap=False); lathe('lip', [(89.5, 0), (89.5, 6.6), (90.4, 8.4), (92.0, 8.2), (92.8, 6)], chrome('l', v=.6, rough=.12, dirt=.7), seg, loc=(DX, DY, 0), cap=False); sm = chrome('s', v=.5, rough=.2)
    for i in range(16): a = math.radians(11.25 + 22.5 * i); screw_(DX + 98.6 * math.cos(a), DY + 98.6 * math.sin(a), 12.2, 2.4, sm, i * 37, 1)
    I = Iron(2.0)
    for a, l in ((118, 21), (62, 21), (104, 13), (76, 13), (134, 12), (46, 12)): t = math.radians(a); I.thorn((DX + 101 * math.cos(t), DY + 101 * math.sin(t), 8), (math.cos(t), math.sin(t)), l, 5.2 if l > 15 else 3.6, .5 if a > 90 else -.5, .1)
    carved('sp', I, (-80, 100, -2), (80, 172, 20), chrome('k', v=.5, rough=.14, dirt=.9), .4); shot(out, 'gring', 244, 236, 3, 0, 42)          # y from -76 to 160
def dial(out):                                                 # the dial itself, alight. From x -92 to 92, y -54 to 130
    sc = fresh(); plain(); cx, cy = DX, DY; at = lambda v: math.radians(D0 + (D1 - D0) * (v + 36) / 36); hot, red, dimr = lit('h', (1, .135, .048), 2.3), lit('r', (1, .032, .010), 1.5), lit('d', (1, .018, .006), .38); w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[1].default_value = 0
    m = bpy.data.materials.new('back'); T = Tree(m); b = T.n['Principled BSDF']; x, y = T.x - cx, T.y - cy; rr = (x * x + y * y) ** .5; cloud = (T.noise(.035, 8, .62, seed=3) - .5) * 5 + .5; fine = (T.noise(.2, 6, .7, seed=4) - .5) * 5 + .5; gl = ((rr - 79).abs() / 15).step(1, 0) * .9 + ((rr - 70) / 40).abs().step(1, 0) * .34 + .02; gl = gl * (cloud * .62 + fine * .28 + .12).sat() ** 1.2 * (T.y - cy).step(-30, 34); lp = T.n.new('ShaderNodeCombineColor'); put_in(T.t, gl * 1.05, lp.inputs[0]); put_in(T.t, gl * gl * .050, lp.inputs[1]); put_in(T.t, gl * gl * .014, lp.inputs[2]); T.into(Base_Color=(.001, .001, .001), Roughness=.6); T.t.links.new(lp.outputs[0], b.inputs['Emission Color']); b.inputs['Emission Strength'].default_value = .62
    slab('f', outline(184, 184, 92, 64, cx=cx, cy=cy), [(0, 0), (0, .1)], m, smooth=False)
    for v in range(-36, 1):
        a = at(v); big = v % 6 == 0; mid = v % 3 == 0; r0 = 72 if big else 76.5 if mid else 79.5; bar(cx + r0 * math.cos(a), cy + r0 * math.sin(a), cx + 85 * math.cos(a), cy + 85 * math.sin(a), 2.0 if big else 1.1 if mid else .8, hot if big or v >= -6 else red)
        if big: write_(str(-v), 11.5 if v > -10 else 10.5, cx + 61.5 * math.cos(a), cy + 61.5 * math.sin(a), hot if v >= -12 else red, shear=.12)
    arc(cx, cy, 85.4, 86.4, D0, D1, red); arc(cx, cy, 79.2, 85.2, math.degrees(at(-6)), D1, hot, n=60, r2=75.5, r3=85.2); arc(cx, cy, 52, 52.5, D0, D1, dimr); write_('LOUDNESS', 4.6, cx, cy + 46.5, red); write_('LUFS', 4.2, cx + 44, cy + 22, dimr, turn=0)
    sc.cycles.samples = 48; shot(out, 'dial', 184, 184, 3, cx, cy, 64, normals=False, shade=False)


# ================================================================== two meters behind one glass: left and right, as a VU meter reads them. -20 stands at 126 degrees, +3 at 54, round (x, -50)
VU = (-20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3); VA = (126, 113.2, 105.4, 98.8, 90.4, 85.6, 80.6, 75.4, 68.9, 61.8, 54)
def vu(out):                                                  # the box: 250 by 100, its window 2 by 110 by 72
    night(1.0, .25, 2.0); W, H = 244, 92; body = slab('b', cut_(W, H, 7), [(0, 0), (0, 7), (.5, 8.4), (1.6, 9.2)], iron('i', paint=(.022, .023, .024), wear=.85, rust=.40, rim=(W, H, 0, 0)), smooth=False); holes = []; ch = chrome('c', v=.5, rough=.15, dirt=.8)
    for x in (-58.5, 58.5):
        holes.append(slab('h', outline(110, 72, 5, 8, cx=x, cy=1), [(0, 1), (0, 12)], pit(), smooth=False)); pr = [(-3.4, 8.6), (-3.4, 10.4), (-2.2, 11.6), (-.6, 11.4), (.4, 9.6), (.8, 3)]; slab('lip', outline(110, 72, 5, 8, cx=x, cy=1), pr, ch, cap=False)
    md = body.modifiers.new('h', 'BOOLEAN'); md.operation = 'DIFFERENCE'; col = bpy.data.collections.new('holes'); bpy.context.scene.collection.children.link(col); md.operand_type = 'COLLECTION'; md.collection = col; md.solver = 'EXACT'
    for o in holes: [c.objects.unlink(o) for c in list(o.users_collection)]; col.objects.link(o); o.hide_render = True
    bm = bmesh.new(); bm.from_mesh(body.data); bmesh.ops.holes_fill(bm, edges=[e for e in bm.edges if e.is_boundary]); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(body.data); bm.free()
    for x, y in ((-116, 39), (116, 39), (-116, -39), (116, -39), (0, 39), (0, -39)): screw_(x, y, 9, 3.2, ch, x * 3 + y)
    shot(out, 'vu', 256, 104, 3)
def vuface(out):                                                # one face, alight: 110 by 72
    sc = fresh(); plain(); hot, red, dimr = lit('h', (1, .135, .048), 2.3), lit('r', (1, .034, .010), 1.7), lit('d', (1, .018, .006), .5); w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[1].default_value = 0; m = bpy.data.materials.new('back'); T = Tree(m); b = T.n['Principled BSDF']; cloud = (T.noise(.045, 8, .62, seed=9) - .5) * 5 + .5; fine = (T.noise(.3, 6, .7, seed=2) - .5) * 5 + .5
    top_ = ((T.y - 36) / -78).sat(); spot = (((T.x / 46) ** 2 + ((T.y - 40) / 30) ** 2) ** .5).step(1.25, 0); gl = ((1 - top_) ** 1.7 * .50 + spot * .62 + .05) * (cloud * .45 + fine * .18 + .38).sat(); lp = T.n.new('ShaderNodeCombineColor'); put_in(T.t, gl * 1.0, lp.inputs[0]); put_in(T.t, gl * gl * .075, lp.inputs[1]); put_in(T.t, gl * gl * .020, lp.inputs[2]); T.into(Base_Color=(.001, .001, .001), Roughness=.6); T.t.links.new(lp.outputs[0], b.inputs['Emission Color']); b.inputs['Emission Strength'].default_value = .85; slab('f', outline(118, 80, 2), [(0, 0), (0, .1)], m, smooth=False); cy = -50
    blk = lit('k', (0, 0, 0), 0)
    for v, a in zip(VU, VA): q = math.radians(a); mj = v in (-20, -10, -5, 0, 3); c = hot if v >= 0 else red; bar(66 * math.cos(q), cy + 66 * math.sin(q), (74.5 if mj else 72) * math.cos(q), cy + (74.5 if mj else 72) * math.sin(q), 1.6 if mj else .95, c); write_(str(abs(v)), 5.6, 80 * math.cos(q), cy + 80 * math.sin(q), c, turn=q - math.pi / 2, shear=.1)
    arc(0, cy, 65.5, 66.4, VA[0], VA[7], red); arc(0, cy, 63.4, 67.4, VA[7], VA[-1], hot); write_('VU', 9, 0, -14, red, shear=.15); shot(out, 'vuface', 110, 72, 4, 0, 0, 64, normals=False, shade=False)


# ================================================================== the speaker
def speaker(out):
    night(1.0, .25, 2.2); lathe('basket', [(62, 0), (62, 3), (64, 8), (70, 10.5), (77, 10), (80, 6), (81, 0)], iron('i', paint=(.018, .019, .020), wear=.9, rust=.38), 256, cap=False); ring('ring', 74, 87, chrome('k', v=.56, rough=.12, dirt=.75, rust=.08), 8, 15, .26, 12, math.pi / 2); sm = chrome('s', v=.5, rough=.18)
    for i in range(8): a = math.radians(22.5 + 45 * i); screw_(69.5 * math.cos(a), 69.5 * math.sin(a), 10, 3.2, sm, i * 51, 1)
    shot(out, 'spk', 212, 212, 3)
def cone(out):                                                  # eight pictures of it, from drawn in to pushed out
    for f in range(8):
        night(1.0, .12, 2.0); e = (f / 7 - .35) * 9; rub = rubber('rb'); pap = mat('paper', (.012, .012, .0125), 0, .55, grain=.2, scale=1.1, bump=.3); lathe('surround', [(64, 0), (63.4, 1.5), (61, 4.6 + e * .15), (57.5, 5.4 + e * .35), (54, 4.2 + e * .6), (51.5, 1.4 + e)], rub, 256, cap=False); lathe('cone', [(51.8, 1.4 + e)] + [(51.8 - 33 * t - .5 * math.sin(t * 40), 1.4 + e - 17 * t ** .8) for t in [i / 44 for i in range(1, 45)]], pap, 256, cap=False); lathe('cap', [(19, -15.6 + e)] + [(19 * math.cos(a), -15.6 + e + 9.5 * math.sin(a)) for a in (.15, .3, .45, .6, .75, .9, 1.05, 1.2, 1.35)] + [(.001, -6.1 + e)], mat('cap', (.010, .010, .0105), 0, .28, coat=.6, coat_rough=.15, grain=.08), 160); slab('bk', outline(128, 128, 64, 32), [(0, -24), (0, -23)], pit(), smooth=False); shot(out, 'cone_%d' % f, 130, 130, 3, samples=64, normals=False, shade=False)


# ================================================================== what you turn, push and press
def knob(out):                                                  # black, fluted, with a line of light let into it: ten pictures of one flute's turn are enough for ever. R 20, the picture 64
    night(1.0, .20, 1.0); R = 20; sk = lathe('skirt', [(R, 0), (R, 3.4), (R - .5, 4.6), (R - 1.6, 5.4), (R - 4.0, 5.9), (R - 5.0, 6.0)], iron('i', paint=(.016, .0165, .017), bare=(.45, .46, .47), wear=.7, rust=.12, scratch=.3), 30 * 20, teeth=30, depth=1.5, zone=lambda r, z: r > R - 1.2)
    bodym = mat('bake', (.0075, .0075, .0078), 0, .34, grain=.12, scale=.9, coat=.35, coat_rough=.25); lathe('body', [(R - 4.6, 5.0), (R - 4.9, 13.2), (R - 5.5, 14.8), (R - 7.0, 15.6), (R - 7.6, 15.65), (R - 8.4, 15.4), (R - 8.6, 15.4), (4, 15.4), (.001, 15.4)], bodym, 240); rimm = chrome('r', v=.5, rough=.16, dirt=.5); lathe('rim', [(R - 4.7, 13.6), (R - 4.75, 14.6), (R - 5.5, 15.8), (R - 6.8, 16.3), (R - 7.4, 16.0)], rimm, 200, cap=False)
    l = lit('lit', (1, .9, .8), 0); s = slab('slot', outline(2.6, 9.4, 1.0), [(0, 15.0), (0, 15.5)], pit(), loc=(0, R - 10.2, 0), smooth=False); p = slab('pointer', outline(1.9, 8.8, .8), bevel(.4, 15.1, 15.9), l, loc=(0, R - 10.2, 0)); s.hide_render = p.hide_render = True
    for f in range(10): sk.rotation_euler = (0, 0, -math.radians(12 * f / 10)); shot(out, f'knob_{f:02d}', 64, 64, 4, normals=False)
    plain(); only((l, 1.0)); p.hide_render = False; [setattr(o, 'visible_camera', False) for o in bpy.data.objects if o.name in ('skirt', 'body', 'rim')]; shot(out, 'pointer', 64, 64, 4, normals=False, shade=False)
def bigknob(out):                                               # for the volume of everything: a chrome cap on a black skirt with a ring of teeth. R 40, the picture 112. It has no mark of its own, so it can stand still; the pointer turns
    night(1.0, .25, 1.6); R = 40; lathe('skirt', [(R, 0), (R, 5), (R - 1, 7.5), (R - 4, 9.5), (R - 9, 10.5)], iron('i', paint=(.015, .0155, .016), bare=(.45, .46, .47), wear=.8, rust=.2, scratch=.3), 48 * 16, teeth=48, depth=1.8, zone=lambda r, z: r > R - 2); lathe('waist', [(R - 9, 9), (R - 10.5, 11), (R - 10.5, 15)], pit(), 200); lathe('cap', [(R - 10.2, 12), (R - 10.2, 20), (R - 10.9, 22.4), (R - 13, 24.2), (R - 16, 24.9), (R - 18.5, 24.4), (R - 20, 23.2)] + [((R - 20) * math.cos(a), 23.2 + 3.4 * math.sin(a)) for a in (.25, .5, .75, 1, 1.25)] + [(.001, 26.6)], chrome('k', v=.66, rough=.11, dirt=.5, rust=.05, beaten=.18), 256); shot(out, 'bigknob', 112, 112, 4)
def caps(out):                                                  # what you take hold of on a fader: chrome ends, a ribbed black waist, a red line
    night(1.0, .2, 1.0); W2, H2 = 30, 18; l = lit('lit', RED, 0); ch = chrome('c', v=.62, rough=.12, dirt=.7, beaten=.15)
    for sx in (-1, 1): slab('end', outline(6.6, H2, 1.8, cx=sx * (W2 / 2 - 3.3)), [(0, 0), (0, 5.4), (.6, 6.6), (1.6, 7.2)], ch)
    me = bpy.data.meshes.new('saddle'); n, w2, h2 = 90, W2 / 2 - 6, H2 / 2 - .5; v, f = [], []
    for i in range(n + 1): y = -h2 + 2 * h2 * i / n; u = y / h2; z = 3.4 + 3.0 * abs(u) ** 2.2 + (.55 * math.sin(abs(u) * 24) if .22 < abs(u) < .95 else 0) - (.9 if abs(u) < .12 else 0); v += [(-w2, y, z), (w2, y, z)]
    for i in range(n): f.append((2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2))
    me.from_pydata(v, [], f); put(me, 'saddle', black('b', .012, .30)); slab('side', outline(W2 - 11, H2 - 1, .5), [(0, 0), (0, 3.0)], black('b2'), smooth=False); slab('bar', outline(W2 - 12.4, 1.5, .4), [(0, 2.4), (.1, 3.3)], l); shot(out, 'cap', 48, 36, 5, normals=False); plain(); only((l, 1.6)); shot(out, 'cap_lit', 48, 36, 5, normals=False, shade=False)
def keys(out):
    for name in ('key', 'keydown', 'keyon', 'keywait'):
        night(1.0, .15, 1.0); on = name in ('keyon', 'keywait'); down = name == 'keydown'; W2, H2 = 48, 32; slab('well', outline(W2, H2, 3.4), [(0, 0), (0, 1.2), (.5, 1.8), (1.1, 1.5), (1.4, .2)], iron('w', paint=(.06, .062, .062), bare=(.5, .5, .5), wear=1.2, rust=.16, reach=1.2), cap=False); slab('pit', outline(W2 - 2, H2 - 2, 2.6), [(0, 0), (0, .15)], pit(), smooth=False); z = .6 if down else 2.2; w, h, r = W2 - 4.4, H2 - 4.4, 2.2
        if on: m = bpy.data.materials.new('lens'); T = Tree(m); c = ((T.x / (w * .62)) ** 2 + ((T.y - 1) / (h * .78)) ** 2) ** .5; g = (1 - c * .62).sat() ** 1.1; hot = name == 'keyon'; T.into(Base_Color=(.10, .003, .001) if hot else (.12, .04, .002), Roughness=.30, Emission_Color=T.mix(g, (1, .004, .001) if hot else (1, .12, .003), (1, .060, .022) if hot else (1, .28, .03)), Emission_Strength=g ** 1.5 * .92 + .13, Coat_Weight=.25, Coat_Roughness=.2); plain()
        else: m = iron('k', paint=(.013, .0135, .014) if down else (.034, .0355, .036), bare=(.36, .37, .37), rough=.40, wear=.55, rust=.0, scratch=.35, spots=.2, stain=.15, reach=1.2, rim=(w, h, 0, 0), dirt=.3)
        slab('cap', outline(w, h, r), [(0, 0), (0, z - .9), (.35, z - .25), (1.0, z)], m, smooth=False); shot(out, name, 64, 48, 4, normals=False, samples=128)
def frames_(out):
    night(1.0, .2, 1.2); W2, H2, b = 112, 80, 8; m = iron('i', paint=(.050, .052, .053), bare=(.52, .53, .54), wear=1.0, rust=.36, reach=2.0); o = cut_(W2, H2, 7); pr = [(0, 0), (0, 5.0), (.6, 6.2), (1.4, 6.6), (b - 2.6, 6.6), (b - 1.6, 5.8), (b - .8, 4.0), (b, .4)]; slab('frame', o, pr, m, cap=False, smooth=False)                          # round a display: machined steel, a step down to the glass
    for x, y in ((-1, 1), (1, 1), (-1, -1), (1, -1)): screw_(x * (W2 / 2 - 5.2), y * (H2 / 2 - 5.2), 6.2, 2.0, chrome('s', v=.5, rough=.2), x * 40 + y * 15)
    shot(out, 'bezel', W2 + 16, H2 + 16, 4); night(1.0, .2, 1.0); slab('lip', outline(64, 48, 3.0), [(0, 0), (0, .9), (.4, 1.5), (1.2, 1.3), (1.8, .1)], iron('i', paint=(.085, .088, .088), bare=(.6, .6, .6), wear=1.1, rust=.2, reach=1.2), cap=False); shot(out, 'lip', 76, 60, 4)
def cut_(w, h, c): return [(w / 2, h / 2 - c), (w / 2 - c, h / 2), (-w / 2 + c, h / 2), (-w / 2, h / 2 - c), (-w / 2, -h / 2 + c), (-w / 2 + c, -h / 2), (w / 2 - c, -h / 2), (w / 2, -h / 2 + c)]


def bits(out):
    night(1.0, .2, .8); sm = chrome('s', v=.46, rough=.2, dirt=.8, rust=.22); screw_(0, 0, .8, 5, sm, 35); lathe('w', [(7, 0), (7, .8), (6.4, 1.1), (4.5, 1.1)], iron('w', paint=(.04, .04, .04), wear=1, rust=.5), 64); shot(out, 'screw', 20, 20, 6)
    night(1.0, .2, .8); lathe('n', [(7, 0), (7, .8), (6.4, 1.1), (4.5, 1.1)], iron('w', paint=(.04, .04, .04), wear=1, rust=.5), 64); slab('hexn', [(6.0 * math.cos(k * math.pi / 3 + .3), 6.0 * math.sin(k * math.pi / 3 + .3)) for k in range(6)], [(0, 0), (0, 3.8), (.7, 4.6)], chrome('s', v=.42, rough=.22, dirt=.8, rust=.25), smooth=False); lathe('bt', [(3.2, 4), (3.2, 6), (2.6, 6.8), (.001, 7)], chrome('s2', v=.5, rough=.2), 40); shot(out, 'hex', 20, 20, 6)
    night(1.0, .2, .8); lathe('ring', [(4.8, 0), (4.8, 1.6), (4.2, 2.3), (3.5, 2.0), (3.3, 1.0)], chrome('r', v=.5, rough=.15), 64); lathe('lens', [(3.3, .6)] + [(3.3 * math.cos(a), .6 + 2.0 * math.sin(a)) for a in (.3, .6, .9, 1.2)] + [(.001, 2.6)], mat('gl', (.05, .0015, .0008), 0, .06, coat=1, coat_rough=.02), 64); shot(out, 'lens', 14, 14, 8, normals=False)
    night(1.0, .2, 1.0); slab('lip', outline(64, 22, 2.4), [(0, 0), (0, 1.4), (.5, 2.0), (1.3, 1.8), (1.7, .2)], iron('i', paint=(.04, .042, .042), bare=(.5, .5, .5), wear=1.1, rust=.3, reach=1.3), cap=False); slab('bed', outline(61, 19, 1.6), [(0, 0), (0, .15)], pit(), smooth=False)
    for i in range(10): o = slab('fin', outline(2.6, 17.6, .8), [(0, 0), (0, 1.2), (.6, 2.0)], iron('f', paint=(.02, .021, .021), wear=1.0, rust=.3, reach=1.0), loc=(-26.1 + i * 5.8, 0, 0), smooth=False)
    shot(out, 'vent', 76, 34, 4)
def spikes(out):                                                # a row of them, every one a little different: along the top of things. 256 wide, repeats
    night(1.0, .25, 1.6); R = random.Random(5); K = chrome('k', v=.55, rough=.13, dirt=.85, rust=.12, beaten=.3); n = 14; S = [(i + .5 + R.uniform(-.2, .2), R.choice((13, 17, 24, 30, 11, 20)), R.uniform(-.14, .14), R.uniform(2.6, 4.2)) for i in range(n)]
    for k in (-1, 0, 1):
        for i, h, t, r in S: o = lathe('s', [(r * 1.35, 0), (r * 1.2, 1.6), (r, 2.6), (r * .80, h * .32), (r * .40, h * .70), (.04, h)], K, 40, loc=(-128 + i * 256 / n + k * 256, -14, 3)); o.rotation_euler = (math.radians(-83), 0, t)
    shot(out, 'spikes', 280, 44, 3, 0, 2)
def grips(out):                                                 # where to take hold of a rail: a knurled sleeve with collars
    for name, w, h in (('grip_h', 72, 22), ('grip_v', 22, 72)):
        night(1.0, .25, 1.2); L2 = 30; prof = [(3.6, -L2), (6.2, -L2 + .8), (7.4, -L2 + 2), (7.4, -L2 + 5), (6.4, -L2 + 6)] + [(6.2 + (.8 if i % 2 else 0), -L2 + 6.6 + i * (2 * L2 - 13.2) / 40) for i in range(41)] + [(6.4, L2 - 6), (7.4, L2 - 5), (7.4, L2 - 2), (6.2, L2 - .8), (3.6, L2)]; o = lathe('grip', prof, chrome('k', v=.40, rough=.18, dirt=.95, rust=.2, beaten=.1), 96); o.rotation_euler = (0, math.pi / 2, 0) if w > h else (math.pi / 2, 0, 0); o.location.z = 2; shot(out, name, w, h, 4)


# ================================================================== a glass tube full of red light in iron clasps, for the bottom of the window. 256 wide, repeats. tube_lit is what it throws
def neon(out):
    night(1.0, .1, 1.4); g = mat('gl', (.06, .0016, .0008), 0, .05, coat=1, coat_rough=.02); l = lit('l', (1, .05, .014), 0); ir = iron('i', paint=(.04, .042, .042), bare=(.45, .46, .46), wear=1.0, rust=.36, reach=1.2); bed = slab('bed', outline(560, 15, 1), [(0, 0), (0, .2)], pit(), smooth=False); [slab('e', outline(560, 2.6, .5, cy=s * 8.4), [(0, 0), (0, 4.4), (.6, 5.2)], ir, smooth=False) for s in (-1, 1)]
    t = lathe('t', [(3.7, -280), (3.7, 280)], g, 64); t.rotation_euler = (0, math.pi / 2, 0); t.location.z = 3.4; c = lathe('c', [(1.5, -280), (1.5, 280)], l, 32); c.rotation_euler = (0, math.pi / 2, 0); c.location.z = 5.2
    for i in range(-4, 5): x = i * 64 + 32; slab('cl', outline(5, 19, 1.4, cx=x), [(0, 0), (0, 7.2), (.8, 8.4)], ir, smooth=False); screw_(x, 0, 8.2, 1.7, chrome('s', v=.5, rough=.2), i * 40)
    c.hide_render = True; shot(out, 'tube', 280, 26, 4); c.hide_render = False; t.hide_render = True; c.scale = (2.0, 2.0, 1); plain(); only((l, 1.15)); shot(out, 'tube_lit', 280, 60, 3, normals=False, shade=False)


def closed(o):
    me = o.data; b = bmesh.new(); b.from_mesh(me); bmesh.ops.holes_fill(b, edges=[e for e in b.edges if e.is_boundary]); bmesh.ops.recalc_face_normals(b, faces=b.faces); b.to_mesh(me); b.free(); return o


def cutr(w, h, c, cx=0, cy=0, corners=(1, 1, 1, 1), n=1):        # a rectangle with its corners cut off. corners: right top, left top, left bottom, right bottom
    o = []
    for (sx, sy), k in zip(((1, 1), (-1, 1), (-1, -1), (1, -1)), corners):
        x, y = sx * w / 2, sy * h / 2
        if k: a, b = (x, y - sy * c), (x - sx * c, y); o += [a, b] if sx * sy > 0 else [b, a]
        else: o.append((x, y))
    return [(p[0] + cx, p[1] + cy) for p in o]


def carve(body, tools):
    c = bpy.data.collections.new('holes'); bpy.context.scene.collection.children.link(c)
    for t in tools:
        for k in list(t.users_collection): k.objects.unlink(t)
        c.objects.link(t); t.hide_render = True
    m = body.modifiers.new('holes', 'BOOLEAN'); m.operation = 'DIFFERENCE'; m.operand_type = 'COLLECTION'; m.collection = c; m.solver = 'EXACT'


# ================================================================== a module on the board
def module(out):
    W, H, M = 300, 186, 24; pt = lambda x, y: (-W / 2 + x, H / 2 - y); night(1.0, .12, 2.0); steel, steel2 = iron('hull', paint=(.040, .042, .043), bare=(.42, .43, .44), wear=.95, rust=.46, rim=(W - 4.4, H - 4.4, 0, 0)), chrome('st', v=.4, rough=.2); ch, blk, pt_, glass = chrome('chrome', v=.55, rough=.14, dirt=.8, rust=.1), iron('rimm', paint=(.06, .062, .062), bare=(.45, .46, .46), wear=1.1, rust=.5), pit(), mat('gloss', (.003, .0022, .0022), 0, .10, coat=1, coat_rough=.03); ledT, ledP = lit('ledT', (1, .05, .014), 0), lit('ledP', (1, .05, .014), 0)
    closed(slab('under', cutr(W, H, 17), [(1.0, 0), (0, 1.4), (0, 5.4), (.9, 6.8), (2.4, 7.2)], blk, smooth=False)); body = closed(slab('body', cutr(W - 4.4, H - 4.4, 15.4), [(0, 4), (0, 8.4), (1.2, 9.8), (2.0, 10.4)], steel, smooth=False)); holes = []
    def well(x, y, w, h, r, deep, m, lip=1.0, ring=None):
        cx, cy = pt(x + w / 2, y + h / 2); holes.append(closed(slab('cut', outline(w, h, r, cx=cx, cy=cy), [(0, 10.4 - deep), (0, 9.6), (-lip, 10.45), (-lip, 14)], pt_))); slab('bed', outline(w + .4, h + .4, r, cx=cx, cy=cy), [(0, 10.4 - deep - 1), (0, 10.4 - deep + .06)], m)
        if ring: slab('ring', outline(w + 5.0, h + 5.0, r + 2.5, cx=cx, cy=cy), [(0, 10.2), (0, 11.2)] + [(2.6 * t, 11.2 + 1.2 * math.sin(math.pi * t) ** .8) for t in (.15, .3, .5, .7, .85)] + [(2.7, 10.9), (2.7, 9.4)], ring, cap=False)
    well(10, 30, 266, 72, 5, 4.6, glass, 1.0, blk); well(280, 28, 12.5, 76, 3, 3.0, pt_); well(10, 157, 266, 20, 4, 2.0, pt_)
    for i in range(5):
        x = 10 + (i + .5) * 53.2; well(x - 15.5, 123 - 15.5, 31, 31, 15.5, 2.0, pt_, .7)
        for k in range(11): a = math.radians(225 - 27 * k); cx, cy = pt(x, 123); lathe('dot', [(.62, 10.1), (.62, 10.46), (.4, 10.6), (.001, 10.62)], ch, 16, loc=(cx + 18.2 * math.cos(a), cy + 18.2 * math.sin(a), 0))
    well(96, 2.8, 108, 2.2, 1, 1.4, ledT, .35)                                                                                              # the light along the top
    for s in range(7):                                                                                                                       # cooling fins on the right, under the meter
        cx, cy = pt(286.5, 112 + s * 5.2); slab('fin', outline(13, 2.6, 1.2, cx=cx, cy=cy), [(0, 9), (0, 11.2), (.6, 12.0)], blk)
    for x, y in ((15, 14), (W - 14, H - 8), (14, H - 7)): cx, cy = pt(x, y); screw_(cx, cy, 10.4, 3.4, ch, x * 7)
    for x0, x1, y in ((34, 92, 7.2), (208, 248, 7.2)):                                                                                          # engraved lines either side of the light
        for q in range(3): cx, cy = pt((x0 + x1) / 2, y + q * 2.2 - 2.2); slab('line', outline(x1 - x0 - q * 9, .6, .3, cx=cx, cy=cy), [(0, 10.3), (0, 10.5)], pt_, smooth=False)
    for x, y in ((0, 47), (W, 66)):                                                                                                         # where the cables go in and come out
        cx, cy = pt(x, y); lathe('port', [(8.2, 0), (8.2, 9.5), (7.6, 11.6), (6.2, 12.6), (4.9, 11.8), (4.6, 8.5)], ch, 72, loc=(cx, cy, 0)); lathe('portin', [(4.6, 8.0), (4.6, 8.6), (.001, 8.6)], ledP, 48, loc=(cx, cy, 0)); lathe('pin', [(1.7, 8), (1.7, 11.0), (1.2, 11.5), (.001, 11.6)], steel2, 32, loc=(cx, cy, 0))
    carve(body, holes); shot(out, 'module', W + 2 * M, H + 2 * M, 3, normals=False, samples=128); plain(); only((ledT, 1.1), (ledP, 0)); shot(out, 'module_top', W + 2 * M, H + 2 * M, 3, normals=False, shade=False); only((ledT, 0), (ledP, 1.1)); shot(out, 'module_port', W + 2 * M, H + 2 * M, 3, normals=False, shade=False)       # the lights alone, on black: added on top, as bright as the sound


# ================================================================== the name, drawn with a claw
LETTERS = {'C': [[(.80, .84), (.46, 1.0), (.10, .74), (.05, .30), (.40, .0), (.88, .18)]], 'H': [[(.10, 1.20), (.14, .5), (.05, -.26)], [(.72, 1.14), (.69, .5), (.78, -.16)], [(.0, .46), (.4, .55), (.90, .50)]], 'I': [[(.16, 1.16), (.13, .5), (.17, -.18)]], 'M': [[(.03, -.20), (.10, .5), (.13, 1.16)], [(.10, 1.02), (.30, .62), (.48, .22)], [(.48, .22), (.66, .62), (.86, 1.04)], [(.84, 1.16), (.86, .5), (.94, -.20)]], 'E': [[(.12, 1.12), (.10, .5), (.10, -.12)], [(.04, .95), (.4, 1.0), (.80, 1.08)], [(.08, .52), (.35, .52), (.64, .57)], [(.04, .05), (.4, .0), (.86, -.10)]], 'R': [[(.12, 1.16), (.12, .5), (.03, -.30)], [(.04, 1.0), (.5, 1.03), (.74, .78), (.5, .52), (.10, .48)], [(.34, .50), (.62, .20), (1.04, -.34)]], 'A': [[(.44, 1.20), (.25, .5), (-.06, -.26)], [(.40, 1.16), (.62, .5), (.96, -.40)], [(.06, .28), (.4, .36), (.86, .33)]]}
WIDE = {'C': .92, 'H': .88, 'I': .34, 'M': 1.02, 'E': .88, 'R': .94, 'A': .96}
def word_(I, s, size, x=0.0, y=0.0, fat=.085, z=3.0):
    total = sum(WIDE[c] for c in s) + .10 * (len(s) - 1); cx = -total / 2
    for k, c in enumerate(s):
        for st in LETTERS[c]: pts = [((cx + px) * size + x, py * size + y, z) for px, py in st]; n = len(pts); R = [fat * size * q for q in ((.12, 1.0, .10) if n == 3 else (.12, .95, 1.1, 1.1, 1.0, .10)[:n] if n == 6 else (.12, 1.0, 1.1, 1.0, .5))]; I.worm(pts, R[:n], (lambda u, v, t, r: B.ridge(u, v, r * 1.25, r * 1.15, .25)), n=40)
        cx += WIDE[c] + .10
    return total * size
def name(out):
    night(1.15, .5, 1.2); I = Iron(1.5); s = 25; w = word_(I, 'CHIMERA', s, 0, -s * .46)
    for sd in (-1, 1):
        e = sd * w / 2; I.worm([(e * .96, s * .28, 3), (e + sd * 12, s * .52, 3), (e + sd * 26, s * .34, 3)], [2.2, 1.6, .1]); I.worm([(e * .96, -s * .18, 3), (e + sd * 10, -s * .36, 3), (e + sd * 20, -s * .70, 3)], [2.2, 1.4, .1]); I.worm([(e * .5, -s * .62, 3), (e * .84, -s * .74, 3), (e * 1.10, -s * .62, 3)], [.1, 1.5, .1])
    I.worm([(0, -s * .42, 3), (0, -s * .74, 3), (0, -s * 1.10, 3)], [1.2, 1.6, .1]); carved('n', I, (-120, -34, -2), (120, 30, 14), chrome('k', v=.72, rough=.10, dirt=.55, rust=.05, beaten=.25), .30); shot(out, 'name', 236, 60, 4, 0, -2)


def altar(out):
    global FINE
    FINE = {'skull': 6, 'jaw': 6, 'gring': 6, 'dial': 6, 'spk': 4.5, 'cone_0': 4, 'cone_2': 4, 'cone_5': 4, 'cone_7': 4}; skull_(out); gring(out); dial(out); speaker(out); cone(out); FINE = None


if __name__ == '__main__':
    import time
    a = sys.argv[sys.argv.index('--') + 1:]; out = a[0].rstrip('/') + '/'; os.makedirs(out, exist_ok=True)
    for n in a[1:]: t = time.time(); globals()[n](out); print('made', n, round(time.time() - t, 1), flush=True)
