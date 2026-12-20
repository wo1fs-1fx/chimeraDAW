# Every part of the interface that is a real object: modelled, lit and rendered here, in Blender, from nothing but this file.
#   /Applications/Blender.app/Contents/MacOS/Blender -b --factory-startup -P art/make.py -- OUTDIR module knob ...
# `zsh art/make.sh` renders all of them and packs them into web/art.
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *

W, H, M = 300, 186, 24                                          # a module on the board, and the room round it for its shadow


def solid(o):                                                  # a closed body, so that cutting with it works
    me = o.data; b = bmesh.new(); b.from_mesh(me); bmesh.ops.holes_fill(b, edges=[e for e in b.edges if e.is_boundary]); bmesh.ops.recalc_face_normals(b, faces=b.faces); b.to_mesh(me); b.free(); return o


def pt(x, y): return (-W / 2 + x, H / 2 - y)                     # from the interface's corner to Blender's middle


def carve(body, tools):                                        # one boolean for all the holes
    c = bpy.data.collections.new('holes'); bpy.context.scene.collection.children.link(c)
    for t in tools:
        for k in list(t.users_collection): k.objects.unlink(t)
        c.objects.link(t); t.hide_render = True; t.display_type = 'WIRE'
    m = body.modifiers.new('holes', 'BOOLEAN'); m.operation = 'DIFFERENCE'; m.operand_type = 'COLLECTION'; m.collection = c; m.solver = 'EXACT'


def card(z=120, size=900, power=1.0):                           # a big soft picture of light above everything, so flat glass has something to mirror
    me = bpy.data.meshes.new('card'); me.from_pydata([(-size, -size, z), (size, -size, z), (size, size, z), (-size, size, z)], [], [(0, 1, 2, 3)]); m = bpy.data.materials.new('card'); m.use_nodes = True; n, l = m.node_tree.nodes, m.node_tree.links; n.clear(); out = n.new('ShaderNodeOutputMaterial'); em = n.new('ShaderNodeEmission'); tc = n.new('ShaderNodeTexCoord'); mp = n.new('ShaderNodeMapping'); mp.inputs['Rotation'].default_value = (0, 0, math.radians(24)); mp.inputs['Scale'].default_value = (1 / 260, 1 / 260, 1); l.new(tc.outputs['Object'], mp.inputs[0]); s = n.new('ShaderNodeSeparateXYZ'); l.new(mp.outputs[0], s.inputs[0]); r = n.new('ShaderNodeValToRGB'); l.new(s.outputs['Y'], r.inputs[0]); e = r.color_ramp.elements
    e[0].position = 0; e[0].color = (.004, .005, .007, 1); e[1].position = 1; e[1].color = (.01, .012, .016, 1)
    for p, c in ((.10, (.02, .03, .045)), (.24, (.10, .13, .17)), (.27, (.012, .015, .02)), (.36, (.05, .055, .075)), (.40, (.008, .01, .014))): q = e.new(p); q.color = (*c, 1)
    l.new(r.outputs[0], em.inputs[0]); em.inputs[1].default_value = power; l.new(em.outputs[0], out.inputs[0]); o = put(me, 'card', m, False); o.visible_camera = o.visible_diffuse = o.visible_shadow = False; return o


def lamps(on):
    for o in bpy.data.objects:
        if o.type == 'LIGHT' or o.name == 'card': o.hide_render = not on
    bpy.context.scene.world.node_tree.nodes['Background'].inputs[1].default_value = 1.0 if on else 0.0


def glow(m, power): m.node_tree.nodes['Principled BSDF'].inputs['Emission Strength'].default_value = power


# ================================================================== a module on the board
def module(out):
    sc = fresh(); room(1.0); hull = mat('hull', (.034, .038, .046), 1, .36, scratch=.09, bump=.10); dark = mat('dark', (.0035, .004, .005), 0, .45); chrome = mat('chrome', (.66, .70, .76), 1, .12, film=460, film_ior=1.6); steel = mat('steel', (.16, .175, .195), 1, .26); glass = mat('glass', (.003, .0035, .005), 0, .05, coat=1, coat_rough=.02)
    ledT, ledP = mat('ledT', (0, 0, 0), 0, .5, emit=ICE, power=0), mat('ledP', (0, 0, 0), 0, .5, emit=ICE, power=0)
    solid(slab('under', outline(W, H, 15), [(1.2, 0), (0, 1.5), (0, 5), (.8, 6.2)], chrome)); body = solid(slab('body', outline(W - 2.6, H - 2.6, 13.8), [(0, 3), (0, 8.2), (.35, 9.2), (1.0, 9.9), (2.0, 10.3), (3.2, 10.4)], hull)); holes = []
    def well(x, y, w, h, r, deep, m, lip=1.0):
        cx, cy = pt(x + w / 2, y + h / 2); holes.append(solid(slab('cut', outline(w, h, r, cx=cx, cy=cy), [(0, 10.4 - deep), (0, 9.6), (-lip, 10.45), (-lip, 14)], dark))); slab('bed', outline(w + .4, h + .4, r, cx=cx, cy=cy), [(0, 10.4 - deep - 1), (0, 10.4 - deep + .06)], m)
    well(10, 30, 266, 72, 7, 4.6, glass); well(280, 28, 12.5, 76, 4, 3.0, dark); well(10, 157, 266, 20, 6, 2.0, dark)
    for i in range(5):
        x = 10 + (i + .5) * 53.2; well(x - 15.5, 123 - 15.5, 31, 31, 15.5, 2.0, dark, .7)
        for k in range(11): a = math.radians(225 - 27 * k); cx, cy = pt(x, 123); lathe('dot', [(.62, 10.1), (.62, 10.46), (.4, 10.6), (.001, 10.62)], steel, 16, loc=(cx + 18.2 * math.cos(a), cy + 18.2 * math.sin(a), 0))
    well(96, 2.6, 108, 2.0, 1, 1.4, ledT, .35)                                                                                              # the light along the top
    for x, y in ((8.5, 9), (W - 8.5, H - 9), (8.5, H - 9)):                                                                                   # triangles for bolts: this is Chimera
        cx, cy = pt(x, y); slab('bolt', [(cx + 2.7 * math.cos(math.radians(a)), cy + 2.7 * math.sin(math.radians(a))) for a in (90, 210, 330)], [(0, 9), (0, 10.5), (.5, 11)], steel, smooth=False)
    for x, y in ((0, 47), (W, 66)):                                                                                                         # where the cables go in and come out
        cx, cy = pt(x, y); lathe('port', [(7.6, 0), (7.6, 9.5), (7.0, 11.4), (5.6, 12.2), (4.6, 11.6), (4.4, 8.5)], chrome, 72, loc=(cx, cy, 0)); lathe('portin', [(4.4, 8.0), (4.4, 8.6), (.001, 8.6)], ledP, 48, loc=(cx, cy, 0)); lathe('pin', [(1.7, 8), (1.7, 11.0), (1.2, 11.5), (.001, 11.6)], steel, 32, loc=(cx, cy, 0))
    carve(body, holes); floor = catcher(700); lamp((-190, 260, 420), 150, 2300000); lamp((250, -80, 260), 50, 90000, VIOLET); lamp((-260, -160, 200), 40, 60000, ICE); card(150, 900, 1.3); camera(W + 2 * M, H + 2 * M, 3)
    shoot(out + 'module.png', 128)
    lamps(False); plain(); floor.hide_render = True; glow(ledT, 1.05); shoot(out + 'module_top.png', 160); glow(ledT, 0); glow(ledP, 1.05); shoot(out + 'module_port.png', 160)       # the lights alone, on black: added on top, as bright as the sound


# ================================================================== knobs
def knob(out):
    sc = fresh(); room(1.15); R = 20.0; skirt = mat('skirt', (.016, .018, .022), 1, .30, grain=.05); chrome = mat('chrome', (.78, .82, .88), 1, .09, film=430, film_ior=1.6); spun = mat('spun', (.085, .095, .11), 1, .27, aniso=.88, radial=True); lit = mat('lit', (0, 0, 0), 0, .5, emit=(.62, .88, 1.0), power=0)
    sk = lathe('skirt', [(R, 0), (R, 4.2), (R - .4, 5.6), (R - 1.2, 6.5), (R - 2.6, 7.0), (R - 4.2, 7.1)], skirt, 24 * 24, teeth=24, depth=1.25, zone=lambda r, z: r > R - 1.0)
    lathe('rim', [(R - 3.9, 6.8), (R - 3.9, 7.8), (R - 4.3, 8.8), (R - 5.0, 9.2), (R - 5.7, 8.9), (R - 6.0, 8.0), (R - 6.0, 7.4)], chrome, 256); lathe('top', [(R - 5.9, 7.7), (R - 7.2, 7.2), (R - 10, 6.7), (.001, 6.3)], spun, 256)
    slot = slab('slot', outline(2.5, 7.8, 1.25), [(0, 6.4), (0, 8.0)], mat('slotm', (.004, .005, .006), 0, .4), loc=(0, R - 10.6, 0)); ptr = slab('pointer', outline(1.7, 6.9, .85), bevel(.5, 6.6, 8.35), lit, loc=(0, R - 10.6, 0)); floor = catcher(200); lamp((-60, 90, 150), 46, 240000); camera(64, 64, 4)
    slot.hide_render = ptr.hide_render = True
    for f in range(10): sk.rotation_euler = (0, 0, -math.radians(15 * f / 10)); shoot(out + f'knob_{f:02d}.png', 96)                              # one flute's worth of turning: it is all you need to see it turn for ever
    slot.hide_render = ptr.hide_render = False; glow(lit, 1.0); floor.hide_render = True; plain(); lamps(False); slot.hide_render = True
    for o in bpy.data.objects:
        if o.name in ('skirt', 'rim', 'top'): o.is_holdout = False; o.visible_camera = False
    shoot(out + 'pointer.png', 96)


# ================================================================== keys, caps and plates that stretch: drawn in nine pieces, so the corners keep their shape
def keys(out):
    for name, col, metal, rough, top in (('key', (.0165, .0195, .0245), 1, .40, 2.6), ('keyon', (.74, .77, .81), 1, .30, 2.6), ('keydown', (.007, .0085, .011), 1, .46, 1.0)):
        fresh(); room(1.0 if name != 'keyon' else .95); m = mat('k', col, metal, rough, scratch=.06, bump=.05); e = mat('edge', (.17, .195, .225) if name != 'keyon' else (.86, .88, .91), 1, .18, film=430, film_ior=1.5); solid(slab('rim', outline(46, 30, 7), [(0, 0), (0, top * .55), (.5, top * .8)], e)); solid(slab('cap', outline(44.6, 28.6, 6.3), [(0, 0), (0, top * .72), (.35, top * .9), (1.1, top)], m)); catcher(200); lamp((-40, 70, 110), 46, 150000); camera(60, 44, 4); shoot(out + name + '.png', 96)


def caps(out):                                                  # what you take hold of on a fader
    fresh(); room(1.1); body = mat('b', (.10, .112, .13), 1, .26, aniso=.6); edge = mat('e', (.80, .84, .89), 1, .10, film=430, film_ior=1.6); lit = mat('lit', (0, 0, 0), 0, .5, emit=ICE, power=0); dark = mat('d', (.004, .005, .006), 0, .4)
    W2, H2 = 28, 17; solid(slab('rim', outline(W2, H2, 3.4), [(0, 0), (0, 4.4), (.5, 5.2), (1.0, 5.5)], edge)); me = bpy.data.meshes.new('saddle'); n, w2, h2 = 40, W2 / 2 - 1.1, H2 / 2 - 1.1; v, f = [], []
    for i in range(n + 1):
        y = -h2 + 2 * h2 * i / n; u = y / h2; z = 5.3 + 2.6 * abs(u) ** 1.6 * (1 - max(0, abs(u) - .86) / .14) + (0 if abs(u) < .86 else .0); v += [(-w2, y, z), (w2, y, z)]
    for i in range(n): f.append((2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2))
    me.from_pydata(v, [], f); put(me, 'saddle', body); slab('slot', outline(W2 - 7, 1.5, .75), [(0, 5.2), (0, 5.75)], dark); bar = slab('bar', outline(W2 - 7.8, .95, .47), [(0, 5.4), (.1, 5.95)], lit); fl = catcher(200); lamp((-40, 70, 110), 40, 150000); camera(44, 33, 5); shoot(out + 'cap.png', 128); lamps(False); plain(); fl.hide_render = True; glow(lit, 1.0); shoot(out + 'cap_lit.png', 64)


# ================================================================== the mark
def mark(out):
    T = [[(387.5, 212.5), (611.5, 212.5), (499.5, 406.5)], [(172.5, 444.5), (172.5, 668.5), (366.5, 556.5)], [(826.5, 444.5), (826.5, 668.5), (632.5, 556.5)]]
    fresh(); room(1.1); ch = mat('c', (.70, .74, .80), 1, .13, film=450, film_ior=1.65); lits = []
    for i, t in enumerate(T):
        p = [((x - 500) * .1, (440 - y) * .1) for x, y in t]; cx, cy = sum(q[0] for q in p) / 3, sum(q[1] for q in p) / 3; r = 6.65; o = []
        a = sum((p[k][0] * p[(k + 1) % 3][1] - p[(k + 1) % 3][0] * p[k][1]) for k in range(3)); p = p if a > 0 else p[::-1]
        for k in range(3):                                      # rounded corners: the mark is drawn with a thick round pen
            q0, q1, q2 = Vector(p[k - 1]), Vector(p[k]), Vector(p[(k + 1) % 3]); d1, d2 = (q1 - q0).normalized(), (q2 - q1).normalized(); n1, n2 = Vector((d1.y, -d1.x)), Vector((d2.y, -d2.x)); a1, a2 = math.atan2(n1.y, n1.x), math.atan2(n2.y, n2.x)
            if a2 < a1: a2 += 2 * math.pi
            for s in range(13): z = a1 + (a2 - a1) * s / 12; o.append((q1.x + r * math.cos(z), q1.y + r * math.sin(z)))
        slab('tri%d' % i, o, [(0, 0), (0, 5), (.5, 7), (1.6, 8.4), (3.0, 8.9)], ch, apex=12.6); l = mat('lit%d' % i, (0, 0, 0), 0, .5, emit=ICE, power=0); lits.append(l); slab('face%d' % i, o, [(3.2, 9.1), (3.4, 9.3)], l, apex=13.0).hide_render = True
    fl = catcher(300); lamp((-70, 120, 170), 60, 420000); lamp((120, -40, 90), 24, 60000, VIOLET); card(90, 400, 2.2); camera(84, 78, 6); shoot(out + 'mark.png', 128); lamps(False); plain(); fl.hide_render = True
    for i in range(3):
        bpy.data.objects['face%d' % i].hide_render = False; glow(lits[i], .72); shoot(out + 'mark_%d.png' % i, 64); glow(lits[i], 0); bpy.data.objects['face%d' % i].hide_render = True


# ================================================================== the floor of the board: triangles, some proud, some sunk, some cut. Not a picture but its shape,
# so the interface can light it itself, with the music
def floor(out):
    import random
    random.seed(11); sc = fresh(); S, nx, ny = 64.0, 8, 4; hh = S * math.sqrt(3) / 2; PW, PH = S * nx, hh * 2 * ny; w = bpy.data.worlds.new('b'); sc.world = w; cells = {}
    m = bpy.data.materials.new('data'); m.use_nodes = True; nt = m.node_tree; em = nt.nodes.new('ShaderNodeEmission'); nt.links.new(em.outputs[0], nt.nodes['Material Output'].inputs[0])
    def tri(i, j, up):                                          # everything repeats after nx by 2 ny, so the picture tiles
        k = (i % nx, j % (2 * ny), up)
        if k not in cells:
            r = random.random(); cells[k] = (random.choice([0, 0, 0, 1.2, 2.4, -2.0, -3.6, 3.8]), 'cut' if r < .12 else 'ring' if r < .22 else 'slots' if r < .30 else 'plain', random.random())
        return cells[k]
    for j in range(-2, 2 * ny + 2):
        for i in range(-2, nx + 3):
            for up in (0, 1):
                z, kind, rnd = tri(i, j, up); ox = i * S + (S / 2 if j % 2 else 0); y0 = j * hh
                t = [(ox, y0), (ox + S, y0), (ox + S / 2, y0 + hh)] if up else [(ox + S, y0), (ox + S * 1.5, y0 + hh), (ox + S / 2, y0 + hh)]; t = [(x - PW / 2, y - PH / 2) for x, y in t]; cx, cy = sum(q[0] for q in t) / 3, sum(q[1] for q in t) / 3
                g = 1.1; sh = lambda k: [(cx + (x - cx) * k, cy + (y - cy) * k) for x, y in t]; inr = hh / 3; k0 = 1 - g / inr
                prof = [(0, z - 14), (0, z - 1.3), (.35, z - .45), (1.1, z)]; slab('t', sh(k0), prof, m, smooth=False)
                if kind == 'cut': slab('u', sh(k0 * .52), [(0, z - .2), (0, z + 1.2), (.8, z + 2.0)], m, smooth=False)
                if kind == 'ring': slab('u', sh(k0 * .62), [(0, z), (0, z + .7), (.5, z + 1.1)], m, smooth=False); slab('v', sh(k0 * .44), [(0, z + 1.1), (0, z + 1.12)], m, smooth=False)
                if kind == 'slots':
                    for q in range(3): slab('s', outline(S * .30 - q * S * .07, 1.8, .9, cx=cx, cy=cy + (q - 1) * 5 * (1 if up else -1)), [(0, z), (0, z + 1.2), (.4, z + 1.5)], m, smooth=False)
    me = bpy.data.meshes.new('bed'); me.from_pydata([(-PW, -PH, -15), (PW, -PH, -15), (PW, PH, -15), (-PW, PH, -15)], [], [(0, 1, 2, 3)]); put(me, 'bed', m, False)
    sc.render.film_transparent = False; plain(); sc.view_settings.view_transform = 'Raw'; sc.cycles.use_denoising = False; camera(PW, PH, 2, z=300); bpy.context.scene.camera.data.ortho_scale = PW; n, l = nt.nodes, nt.links
    ge = n.new('ShaderNodeNewGeometry'); bv = n.new('ShaderNodeBevel'); bv.samples = 8; bv.inputs[0].default_value = .5; sp = n.new('ShaderNodeSeparateXYZ'); l.new(bv.outputs[0], sp.inputs[0]); co = n.new('ShaderNodeCombineColor'); pz = n.new('ShaderNodeSeparateXYZ'); l.new(ge.outputs['Position'], pz.inputs[0])
    def half(sock): a = n.new('ShaderNodeMath'); a.operation = 'MULTIPLY_ADD'; l.new(sock, a.inputs[0]); a.inputs[1].default_value = .5; a.inputs[2].default_value = .5; return a.outputs[0]
    l.new(half(sp.outputs[0]), co.inputs[0]); l.new(half(sp.outputs[1]), co.inputs[1]); mr = n.new('ShaderNodeMapRange'); l.new(pz.outputs[2], mr.inputs[0]); mr.inputs[1].default_value = -15; mr.inputs[2].default_value = 7; l.new(mr.outputs[0], co.inputs[2]); l.new(co.outputs[0], em.inputs[0]); shoot(out + 'floor_n.png', 64)             # red, green: which way it faces. blue: how high it is
    ao = n.new('ShaderNodeAmbientOcclusion'); ao.samples = 32; ao.inputs['Distance'].default_value = 12; l.new(ao.outputs['AO'], em.inputs[0]); shoot(out + 'floor_ao.png', 128)


# ================================================================== the orbs: what each node looks like. Forty-eight pictures that go round without a seam
FRAMES = 48


def spin(o, axis=(0, 0, 1), turns=1.0, f=0): o.rotation_mode = 'AXIS_ANGLE'; o.rotation_axis_angle = (2 * math.pi * turns * f / FRAMES, *axis)


def ball(name, r, m, seg=64, ico=None):
    bm = bmesh.new()
    if ico is not None: bmesh.ops.create_icosphere(bm, subdivisions=ico, radius=r)
    else: bmesh.ops.create_uvsphere(bm, u_segments=seg, v_segments=seg // 2, radius=r)
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free(); return put(me, name, m, ico is None or ico > 3)


def torus(name, R, r, m, n=128, k=24, fn=None):                # a tube along a ring, or along any closed line fn(t)
    v, f = [], []; pts = [Vector(fn(i / n)) if fn else Vector((R * math.cos(2 * math.pi * i / n), R * math.sin(2 * math.pi * i / n), 0)) for i in range(n)]; up = Vector((0, 0, 1))
    tn = [(pts[(i + 1) % n] - pts[i - 1]).normalized() for i in range(n)]; nm = [(up - up.dot(tn[0]) * tn[0]).normalized()]
    for i in range(1, n): q = nm[-1] - nm[-1].dot(tn[i]) * tn[i]; nm.append(q.normalized())
    q = nm[-1] - nm[-1].dot(tn[0]) * tn[0]; q.normalize(); tw = math.atan2(tn[0].dot(q.cross(nm[0])), q.dot(nm[0]))
    for i in range(n):
        b = tn[i].cross(nm[i])
        for j in range(k): a = 2 * math.pi * j / k + tw * i / n; p = pts[i] + (nm[i] * math.cos(a) + b * math.sin(a)) * r; v.append(p[:])
    for i in range(n):
        for j in range(k): f.append((i * k + j, i * k + (j + 1) % k, ((i + 1) % n) * k + (j + 1) % k, ((i + 1) % n) * k + j))
    me = bpy.data.meshes.new(name); me.from_pydata(v, [], f); return put(me, name, m)


def orb(out, kind):
    import random
    rnd = random.Random(5); fresh(); room(1.15); sc = bpy.context.scene; chrome = mat('chrome', (.74, .78, .84), 1, .10, film=440, film_ior=1.65); steel = mat('steel', (.10, .112, .13), 1, .24); black = mat('black', (.004, .005, .007), 0, .12, coat=1); L = lambda n, c, p: mat(n, (0, 0, 0), 0, .5, emit=c, power=p); mv = []
    EMBER, BLUE, PINK, WHITE = (1.0, .17, .015), (.12, .28, 1.0), (.75, .16, 1.0), (.85, .95, 1.0)
    if kind == 'frost':
        ice = mat('ice', (.70, .88, 1), 0, .04, trans=1, ior=1.31, coat=.5); grp = bpy.data.objects.new('g', None); bpy.context.collection.objects.link(grp); ball('core', 5.5, L('c', ICE, 5), ico=1).parent = grp; ball('in', 12, ice, ico=1).parent = grp
        for k in range(16):
            a, z = k * 2.39996, 1 - 2 * (k + .5) / 16; d = Vector((math.cos(a) * math.sqrt(1 - z * z), math.sin(a) * math.sqrt(1 - z * z), z)); ln = rnd.uniform(7, 13); o = lathe('shard', [(2.3, 0), (2.7, ln * .45), (.01, ln)], ice, 6); o.location = d * 8.5; o.rotation_euler = d.to_track_quat('Z', 'Y').to_euler(); o.parent = grp
            for q in o.data.polygons: q.use_smooth = False
        mv.append((grp, (.35, .6, 1), 1))
    elif kind == 'thin':
        for k, (r, ax) in enumerate(((19, (1, 0, 0)), (15.2, (0, 1, 0)), (11.4, (1, 1, 0)), (7.6, (1, -1, 0)))): o = torus('r', r, .62, chrome); o.rotation_euler = (0, 0, 0); mv.append((o, ax, 1 if k % 2 else -1))
        ball('core', 2.6, L('c', WHITE, 7))
    elif kind == 'heat':
        m = L('lava', EMBER, 0); n, l = m.node_tree.nodes, m.node_tree.links; b = n['Principled BSDF']; b.inputs['Base Color'].default_value = (.012, .009, .008, 1); b.inputs['Roughness'].default_value = .55; tc = n.new('ShaderNodeTexCoord'); vo = n.new('ShaderNodeTexVoronoi'); vo.feature = 'DISTANCE_TO_EDGE'; vo.inputs['Scale'].default_value = .16; l.new(tc.outputs['Object'], vo.inputs[0]); r = n.new('ShaderNodeMapRange'); l.new(vo.outputs[0], r.inputs[0]); r.inputs[1].default_value = .0; r.inputs[2].default_value = .16; r.inputs[3].default_value = 1.9; r.inputs[4].default_value = 0; l.new(r.outputs[0], b.inputs['Emission Strength']); bp = n.new('ShaderNodeBump'); bp.inputs['Distance'].default_value = 2; l.new(vo.outputs[0], bp.inputs['Height']); l.new(bp.outputs[0], b.inputs['Normal']); mv.append((ball('b', 15.5, m, 96), (.3, .2, 1), 1)); lamp((0, 0, 60), 10, 5000, EMBER); plain()
    elif kind == 'dust':
        grp = bpy.data.objects.new('g', None); bpy.context.collection.objects.link(grp); lit = L('c', (1, .50, .12), 1.5); st = 4.6; bmc = bmesh.new(); bmesh.ops.create_cube(bmc, size=3.7); mec = bpy.data.meshes.new('cube'); bmc.to_mesh(mec); bmc.free(); mel = mec.copy(); mec.materials.append(steel); mel.materials.append(lit)
        for i in range(-4, 5):
            for j in range(-4, 5):
                for k in range(-4, 5):
                    d = math.sqrt(i * i + j * j + k * k)
                    if 2.6 < d < 3.9 and rnd.random() < .86: o = bpy.data.objects.new('c', mel if rnd.random() < .16 else mec); bpy.context.collection.objects.link(o); o.location = (i * st, j * st, k * st); o.parent = grp
        mv.append((grp, (.5, .35, 1), 1))
    elif kind == 'static':
        grp = bpy.data.objects.new('g', None); bpy.context.collection.objects.link(grp); tip = L('t', WHITE, 6); ball('b', 8.5, black).parent = grp
        for k in range(150): a, z = k * 2.39996, 1 - 2 * (k + .5) / 150; d = Vector((math.cos(a) * math.sqrt(1 - z * z), math.sin(a) * math.sqrt(1 - z * z), z)); ln = rnd.uniform(5, 12.5); o = lathe('n', [(.42, 0), (.16, ln), (.001, ln + .4)], steel, 8); o.location = d * 8; o.rotation_euler = d.to_track_quat('Z', 'Y').to_euler(); o.parent = grp; q = ball('t', .62, tip, 10); q.location = d * (8.2 + ln); q.parent = grp
        mv.append((grp, (.2, .7, 1), 1))
    elif kind == 'fog':
        v = bpy.data.materials.new('fog'); v.use_nodes = True; n, l = v.node_tree.nodes, v.node_tree.links; n.remove(n['Principled BSDF']); pv = n.new('ShaderNodeVolumePrincipled'); l.new(pv.outputs[0], n['Material Output'].inputs['Volume']); tc = n.new('ShaderNodeTexCoord'); no = n.new('ShaderNodeTexNoise'); no.inputs['Scale'].default_value = .13; no.inputs['Detail'].default_value = 5; l.new(tc.outputs['Object'], no.inputs[0]); ln = n.new('ShaderNodeVectorMath'); ln.operation = 'LENGTH'; l.new(tc.outputs['Object'], ln.inputs[0]); fa = n.new('ShaderNodeMapRange'); l.new(ln.outputs['Value'], fa.inputs[0]); fa.inputs[1].default_value = 5; fa.inputs[2].default_value = 18; fa.inputs[3].default_value = .62; fa.inputs[4].default_value = -.35; ad = n.new('ShaderNodeMath'); l.new(no.outputs[0], ad.inputs[0]); l.new(fa.outputs[0], ad.inputs[1]); mr = n.new('ShaderNodeMapRange'); l.new(ad.outputs[0], mr.inputs[0]); mr.inputs[1].default_value = .62; mr.inputs[2].default_value = 1.1; mr.inputs[3].default_value = 0; mr.inputs[4].default_value = .30; l.new(mr.outputs[0], pv.inputs['Density']); pv.inputs['Color'].default_value = (.62, .74, 1, 1); pv.inputs['Anisotropy'].default_value = .3; mv.append((ball('b', 19, v, 48), (.15, .3, 1), 1)); ball('core', 2.2, L('c', BLUE, 60)); lamp((-40, 60, 60), 20, 90000, (.8, .9, 1)); lamp((50, -40, 20), 20, 60000, BLUE); sc.cycles.volume_max_steps = 128
    elif kind == 'ripple':
        mv.append(('ripple', [torus('r%d' % k, 4.2 + 4.1 * k, 1.05 - .14 * k, L('l%d' % k, ICE, 2.2) if k % 2 == 0 else chrome) for k in range(4)], None))
    elif kind == 'strobe':
        grp = bpy.data.objects.new('g', None); bpy.context.collection.objects.link(grp); n = 9; R = 16.5; lit = L('l', WHITE, 4.2)
        for k in range(n):
            z0, z1 = -R + 2 * R * (k + .12) / n, -R + 2 * R * (k + .88) / n; f = lambda z: math.sqrt(max(.2, R * R - z * z)); o = lathe('d', [(.001, z0), (f(z0) * .96, z0), (f((z0 + z1) / 2), (z0 + z1) / 2), (f(z1) * .96, z1), (.001, z1)], lit if k % 2 else steel, 96); o.parent = grp
        mv.append((grp, (1, .25, .1), .5 if False else 1))
    elif kind == 'warp':
        kn = lambda t: ((11.6 + 4.6 * math.cos(3 * 2 * math.pi * t)) * math.cos(2 * 2 * math.pi * t), (11.6 + 4.6 * math.cos(3 * 2 * math.pi * t)) * math.sin(2 * 2 * math.pi * t), 5.4 * math.sin(3 * 2 * math.pi * t)); mv.append((torus('k', 0, 2.5, mat('oil', (.50, .42, .62), 1, .09, film=560, film_ior=1.9), 360, 28, kn), (.25, .1, 1), 1)); ball('c', 2.2, L('c', PINK, 9))
    elif kind == 'void':
        bk = mat('bk', (0, 0, 0), 0, 1); bk.node_tree.nodes['Principled BSDF'].inputs['Specular IOR Level'].default_value = 0; ball('b', 9.6, bk); grp = bpy.data.objects.new('g', None); bpy.context.collection.objects.link(grp); me = bpy.data.meshes.new('disc'); v, f = [], []; n = 160
        for i in range(n):
            a = 2 * math.pi * i / n
            for r in (11.2, 13.4, 16.2, 20.5): v.append((r * math.cos(a), r * math.sin(a), .0))
        for i in range(n):
            for j in range(3): f.append((i * 4 + j, i * 4 + j + 1, ((i + 1) % n) * 4 + j + 1, ((i + 1) % n) * 4 + j))
        me.from_pydata(v, [], f); m = bpy.data.materials.new('disc'); m.use_nodes = True; nn, l = m.node_tree.nodes, m.node_tree.links; nn.clear(); o2 = nn.new('ShaderNodeOutputMaterial'); em = nn.new('ShaderNodeEmission'); tr = nn.new('ShaderNodeBsdfTransparent'); ad = nn.new('ShaderNodeMixShader'); l.new(tr.outputs[0], ad.inputs[1]); l.new(em.outputs[0], ad.inputs[2]); l.new(ad.outputs[0], o2.inputs[0]); tc = nn.new('ShaderNodeTexCoord'); ln = nn.new('ShaderNodeVectorMath'); ln.operation = 'LENGTH'; l.new(tc.outputs['Object'], ln.inputs[0]); gr = nn.new('ShaderNodeTexGradient'); gr.gradient_type = 'RADIAL'; l.new(tc.outputs['Object'], gr.inputs[0]); no = nn.new('ShaderNodeTexNoise'); no.inputs['Scale'].default_value = .5; no.inputs['Detail'].default_value = 5; l.new(tc.outputs['Object'], no.inputs[0]); mr = nn.new('ShaderNodeMapRange'); l.new(ln.outputs['Value'], mr.inputs[0]); mr.inputs[1].default_value = 11; mr.inputs[2].default_value = 20; mr.inputs[3].default_value = 1; mr.inputs[4].default_value = 0; pw = nn.new('ShaderNodeMath'); pw.operation = 'POWER'; l.new(mr.outputs[0], pw.inputs[0]); pw.inputs[1].default_value = 1.5; mu = nn.new('ShaderNodeMath'); mu.operation = 'MULTIPLY'; l.new(pw.outputs[0], mu.inputs[0]); l.new(no.outputs[0], mu.inputs[1]); m2 = nn.new('ShaderNodeMath'); m2.operation = 'MULTIPLY'; l.new(mu.outputs[0], m2.inputs[0]); m2.inputs[1].default_value = 6.5; m2.use_clamp = True; l.new(m2.outputs[0], ad.inputs[0]); em.inputs[1].default_value = 3.2; em.inputs[0].default_value = (.50, .34, 1, 1); o = put(me, 'disc', m, False); o.parent = grp; mv.append((o, (0, 0, 1), 1)); grp.rotation_euler = (math.radians(58), math.radians(14), 0); t = torus('halo', 10.3, .34, L('h', (.80, .74, 1), 6))
    cam = camera(50, 50, 144 / 50); sc.cycles.samples = 72 if kind != 'fog' else 48
    for f in range(FRAMES) if not os.environ.get('LOOK') else (0, 17):
        for a in mv:
            if a[0] == 'ripple':
                for k, o in enumerate(a[1]): u = 2 * math.pi * (f / FRAMES - k * .17); o.location.z = 5 * math.sin(u); o.scale = (1 + .07 * math.sin(u),) * 2 + (1,); o.rotation_euler = (math.radians(32), math.radians(10), 0)
            else: spin(a[0], Vector(a[1]).normalized(), a[2], f)
        shoot(out + f'orb_{kind}_{f:02d}.png')


# ================================================================== the app's icon
def icon(out):
    fresh(); room(1.1); sc = bpy.context.scene; tile = mat('tile', (.030, .034, .041), 1, .34, scratch=.07, bump=.08); rim = mat('rim', (.55, .59, .64), 1, .16, film=430, film_ior=1.55); ch = mat('c', (.74, .78, .84), 1, .11, film=460, film_ior=1.7); lit = mat('lit', (0, 0, 0), 0, .5, emit=ICE, power=9)
    S = 824; R = 185; solid(slab('r', outline(S, S, R, 48), [(0, 0), (0, 50), (4, 62), (12, 68)], rim)); solid(slab('t', outline(S - 22, S - 22, R - 11, 48), [(0, 0), (0, 64), (5, 76), (20, 82)], tile))
    T = [[(387.5, 212.5), (611.5, 212.5), (499.5, 406.5)], [(172.5, 444.5), (172.5, 668.5), (366.5, 556.5)], [(826.5, 444.5), (826.5, 668.5), (632.5, 556.5)]]; K = .80
    for t in T:
        p = [((x - 500) * K, (440 - y) * K + 4) for x, y in t]; a = sum((p[k][0] * p[(k + 1) % 3][1] - p[(k + 1) % 3][0] * p[k][1]) for k in range(3)); p = p if a > 0 else p[::-1]
        def pen(r):
            o = []
            for k in range(3):
                q0, q1, q2 = Vector(p[k - 1]), Vector(p[k]), Vector(p[(k + 1) % 3]); d1, d2 = (q1 - q0).normalized(), (q2 - q1).normalized(); a1, a2 = math.atan2(-d1.x, d1.y), math.atan2(-d2.x, d2.y)
                if a2 < a1: a2 += 2 * math.pi
                for s in range(17): z = a1 + (a2 - a1) * s / 16; o.append((q1.x + r * math.cos(z), q1.y + r * math.sin(z)))
            return o
        slab('gl', pen(58), [(0, 80), (0, 84), (3, 86)], lit); slab('tr', pen(50), [(0, 80), (0, 112), (4, 126), (12, 136), (23, 140)], ch, apex=176)
    lamp((-700, 1200, 1700), 700, 46000000); lamp((900, -500, 900), 300, 3000000, VIOLET); catcher(3000); card(900, 4000, 2.0); bpy.data.objects['card'].data.materials[0].node_tree.nodes['Mapping'].inputs['Scale'].default_value = (1 / 2600, 1 / 2600, 1); cam = camera(1024, 1024, 1, z=1500); cam.data.clip_end = 5000; shoot(out + 'icon.png', 256)


if __name__ == '__main__':
    a = sys.argv[sys.argv.index('--') + 1:]; out = a[0].rstrip('/') + '/'; os.makedirs(out, exist_ok=True)
    for n in a[1:]:
        if n.startswith('orb:'): orb(out, n[4:])
        else: globals()[n](out)
        print('made', n, flush=True)
