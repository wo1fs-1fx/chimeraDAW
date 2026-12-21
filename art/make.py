# The mark, the wall the board hangs on, the orbs and the app's icon: modelled, lit and rendered here, in Blender, from nothing but this file and rust.py.
#   /Applications/Blender.app/Contents/MacOS/Blender -b --factory-startup -P art/make.py -- OUTDIR mark floor orb:frost icon ...
# `zsh art/make.sh` renders all of them and packs them into web/art.
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from rust import *


def solid(o):                                                  # a closed body
    me = o.data; b = bmesh.new(); b.from_mesh(me); bmesh.ops.holes_fill(b, edges=[e for e in b.edges if e.is_boundary]); bmesh.ops.recalc_face_normals(b, faces=b.faces); b.to_mesh(me); b.free(); return o


def dark():                                                    # only what shines by itself
    for o in bpy.data.objects:
        if o.type == 'LIGHT': o.hide_render = True
    n = bpy.context.scene.world.node_tree.nodes['Background']
    for l in list(n.inputs[0].links): bpy.context.scene.world.node_tree.links.remove(l)
    n.inputs[0].default_value = (0, 0, 0, 1)


def glow(m, power): m.node_tree.nodes['Principled BSDF'].inputs['Emission Strength'].default_value = power


# ================================================================== the mark
def mark(out):
    T = [[(387.5, 212.5), (611.5, 212.5), (499.5, 406.5)], [(172.5, 444.5), (172.5, 668.5), (366.5, 556.5)], [(826.5, 444.5), (826.5, 668.5), (632.5, 556.5)]]
    night(1.0, .35, 1.2); ch = chrome('c', v=.52, rough=.14, dirt=.9, rust=.12, beaten=.35); lits = []
    for i, t in enumerate(T):
        p = [((x - 500) * .1, (440 - y) * .1) for x, y in t]; cx, cy = sum(q[0] for q in p) / 3, sum(q[1] for q in p) / 3; r = 6.65; o = []
        a = sum((p[k][0] * p[(k + 1) % 3][1] - p[(k + 1) % 3][0] * p[k][1]) for k in range(3)); p = p if a > 0 else p[::-1]
        for k in range(3):                                      # rounded corners: the mark is drawn with a thick round pen
            q0, q1, q2 = Vector(p[k - 1]), Vector(p[k]), Vector(p[(k + 1) % 3]); d1, d2 = (q1 - q0).normalized(), (q2 - q1).normalized(); n1, n2 = Vector((d1.y, -d1.x)), Vector((d2.y, -d2.x)); a1, a2 = math.atan2(n1.y, n1.x), math.atan2(n2.y, n2.x)
            if a2 < a1: a2 += 2 * math.pi
            for s in range(13): z = a1 + (a2 - a1) * s / 12; o.append((q1.x + r * math.cos(z), q1.y + r * math.sin(z)))
        slab('tri%d' % i, o, [(0, 0), (0, 5), (.5, 7), (1.6, 8.4), (3.0, 8.9)], ch, apex=12.6); l = lit('lit%d' % i, (1, .045, .014), 0); lits.append(l); slab('face%d' % i, o, [(3.2, 9.1), (3.4, 9.3)], l, apex=13.0).hide_render = True
    fl = catcher(300); camera(84, 78, 6); shoot(out + 'mark.png', 128); dark(); plain(); fl.hide_render = True
    for i in range(3):
        bpy.data.objects['face%d' % i].hide_render = False; glow(lits[i], .72); shoot(out + 'mark_%d.png' % i, 64); glow(lits[i], 0); bpy.data.objects['face%d' % i].hide_render = True


# ================================================================== the wall the board hangs on: plates of steel, riveted, with seams between them, louvres, hatches and
# tread. Not a picture but its shape, so the interface can light it itself, with the music. It repeats after 768 by 512
def floor(out):
    import random
    R = random.Random(23); sc = fresh(); C, nx, ny, g = 128.0, 6, 4, 1.7; PW, PH = C * nx, C * ny; w = bpy.data.worlds.new('b'); sc.world = w; free = [[True] * ny for _ in range(nx)]; plates = []
    m = bpy.data.materials.new('data'); m.use_nodes = True; nt = m.node_tree; em = nt.nodes.new('ShaderNodeEmission'); nt.links.new(em.outputs[0], nt.nodes['Material Output'].inputs[0])
    turned = lambda pts, a, cx, cy: [(cx + x * math.cos(a) - y * math.sin(a), cy + x * math.sin(a) + y * math.cos(a)) for x, y in pts]
    for j in range(ny):                                         # cut the sheet into plates of one, two, three or four squares
        for i in range(nx):
            if not free[i][j]: continue
            for a, b in R.sample([(2, 2), (3, 1), (2, 1), (1, 2), (2, 1), (1, 1), (1, 1)], 7):
                if i + a <= nx and j + b <= ny and all(free[i + p][j + q] for p in range(a) for q in range(b)): break
            for p in range(a):
                for q in range(b): free[i + p][j + q] = False
            plates.append((i, j, a, b))
    assert len(plates) <= 16, 'more than 16 plates: give them less than 4 steps of height each, here and in web/js/floor.js'; order = list(range(len(plates))); random.Random(5).shuffle(order)
    for n, (i, j, a, b) in enumerate(plates):
        cx, cy = (i + a / 2) * C - PW / 2, (j + b / 2) * C - PH / 2; W, H = a * C - 2 * g, b * C - 2 * g; z = 4 * (37 + order[n]) * 22 / 255 - 15; kind = R.choice(('plain', 'plain', 'vent', 'hatch', 'strip', 'tread', 'brace') if a * b > 1 else ('plain', 'plain', 'plain', 'vent', 'hatch', 'tread'))          # every plate at a height of its own, 4 of the picture's 255 steps from the next: that is how the interface tells them apart
        slab('p', outline(W, H, 3, 4, cx=cx, cy=cy), [(0, z - 14), (0, z - 1.3), (.35, z - .45), (1.1, z)], m, smooth=False)
        dome = lambda x, y, r=2.7, z=z: lathe('r', [(r, z - .2), (r, z + .5), (r * .8, z + 1.2), (r * .45, z + 1.6), (.001, z + 1.75)], m, 20, loc=(x, y, 0)); nxr, nyr = max(2, round(W / 58) + 1), max(2, round(H / 58) + 1)
        for k in range(nxr):
            for sy in (-1, 1): dome(cx - W / 2 + 9 + k * (W - 18) / (nxr - 1), cy + sy * (H / 2 - 9))
        for k in range(1, nyr - 1):
            for sx in (-1, 1): dome(cx + sx * (W / 2 - 9), cy - H / 2 + 9 + k * (H - 18) / (nyr - 1))
        if kind == 'vent':
            q = R.choice((4, 5, 6)); L = min(W - 44, 84)
            for k in range(q): slab('s', outline(L, 2.6, 1.2, cx=cx, cy=cy + (k - (q - 1) / 2) * 6.4), [(0, z), (0, z + 1.3), (.5, z + 1.8)], m, smooth=False)
        elif kind == 'hatch':
            lathe('h', [(27, z), (27, z + 1.6), (26, z + 2.2), (22.5, z + 2.2), (22, z + 1.4), (22, z + .2)], m, 96, loc=(cx, cy, 0), cap=False); slab('hb', outline(15, 3.2, 1.5, cx=cx, cy=cy), [(0, z), (0, z + 1.2), (.6, z + 1.7)], m, smooth=False)
            for k in range(6): t = math.radians(30 + 60 * k); dome(cx + 24.4 * math.cos(t), cy + 24.4 * math.sin(t), 1.5, z + 2.2)
        elif kind == 'strip':
            slab('b', outline(W - 34, 10, 1.6, cx=cx, cy=cy), [(0, z), (0, z + 1.6), (.7, z + 2.2)], m, smooth=False)
            for k in range(round((W - 60) / 30) + 1): dome(cx - (W - 60) / 2 + k * (W - 60) / max(1, round((W - 60) / 30)), cy, 1.7, z + 2.2)
        elif kind == 'tread':
            for u in range(-2, 3):
                for v in range(-2, 3): slab('t', turned(outline(9.5, 2.6, 1.2, 4), math.radians(45 if (u + v) % 2 else -45), cx + u * 12.5, cy + v * 12.5), [(0, z), (0, z + .7), (.6, z + 1.0)], m, smooth=False)
        elif kind == 'brace':
            L, t = math.hypot(W, H) - 56, math.atan2(H, W)
            for s in (-1, 1): slab('x', turned(outline(L, 5.4, 1.4, 4), s * t, cx, cy), [(0, z), (0, z + 1.4), (.7, z + 2.0)], m, smooth=False)
    me = bpy.data.meshes.new('bed'); me.from_pydata([(-PW, -PH, -15), (PW, -PH, -15), (PW, PH, -15), (-PW, PH, -15)], [], [(0, 1, 2, 3)]); put(me, 'bed', m, False)
    sc.render.film_transparent = False; plain(); sc.view_settings.view_transform = 'Raw'; sc.cycles.use_denoising = False; sc.render.dither_intensity = 0; camera(PW, PH, 2, z=300); n, l = nt.nodes, nt.links          # no dither: a height has to be one number all over a plate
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
    rnd = random.Random(5); night(1.0, .9, .8); sc = bpy.context.scene; ch = chrome('chrome', v=.60, rough=.12, dirt=.5, rust=0, beaten=.15); steel = mat('steel', (.10, .10, .102), 1, .26); blk = mat('black', (.005, .0045, .0045), 0, .12, coat=1); L = lambda n, c, p: mat(n, (0, 0, 0), 0, .5, emit=c, power=p); mv = []
    EMBER, BLOOD, WHITE = (1.0, .13, .012), (1.0, .030, .008), (1.0, .82, .68)
    if kind == 'frost':
        ice = mat('ice', (.86, .95, 1), 0, .04, trans=1, ior=1.31, coat=.5); grp = bpy.data.objects.new('g', None); bpy.context.collection.objects.link(grp); ball('core', 5.5, L('c', BLOOD, 6), ico=1).parent = grp; ball('in', 12, ice, ico=1).parent = grp
        for k in range(16):
            a, z = k * 2.39996, 1 - 2 * (k + .5) / 16; d = Vector((math.cos(a) * math.sqrt(1 - z * z), math.sin(a) * math.sqrt(1 - z * z), z)); ln = rnd.uniform(7, 13); o = lathe('shard', [(2.3, 0), (2.7, ln * .45), (.01, ln)], ice, 6); o.location = d * 8.5; o.rotation_euler = d.to_track_quat('Z', 'Y').to_euler(); o.parent = grp
            for q in o.data.polygons: q.use_smooth = False
        mv.append((grp, (.35, .6, 1), 1))
    elif kind == 'thin':
        for k, (r, ax) in enumerate(((19, (1, 0, 0)), (15.2, (0, 1, 0)), (11.4, (1, 1, 0)), (7.6, (1, -1, 0)))): o = torus('r', r, .62, ch); o.rotation_euler = (0, 0, 0); mv.append((o, ax, 1 if k % 2 else -1))
        ball('core', 2.6, L('c', BLOOD, 14))
    elif kind == 'heat':
        m = L('lava', EMBER, 0); n, l = m.node_tree.nodes, m.node_tree.links; b = n['Principled BSDF']; b.inputs['Base Color'].default_value = (.012, .009, .008, 1); b.inputs['Roughness'].default_value = .55; tc = n.new('ShaderNodeTexCoord'); vo = n.new('ShaderNodeTexVoronoi'); vo.feature = 'DISTANCE_TO_EDGE'; vo.inputs['Scale'].default_value = .16; l.new(tc.outputs['Object'], vo.inputs[0]); r = n.new('ShaderNodeMapRange'); l.new(vo.outputs[0], r.inputs[0]); r.inputs[1].default_value = .0; r.inputs[2].default_value = .16; r.inputs[3].default_value = 1.9; r.inputs[4].default_value = 0; l.new(r.outputs[0], b.inputs['Emission Strength']); bp = n.new('ShaderNodeBump'); bp.inputs['Distance'].default_value = 2; l.new(vo.outputs[0], bp.inputs['Height']); l.new(bp.outputs[0], b.inputs['Normal']); mv.append((ball('b', 15.5, m, 96), (.3, .2, 1), 1)); lamp((0, 0, 60), 10, 5000, EMBER); plain()
    elif kind == 'dust':
        grp = bpy.data.objects.new('g', None); bpy.context.collection.objects.link(grp); lit_ = L('c', (1, .20, .03), 1.6); st = 4.6; bmc = bmesh.new(); bmesh.ops.create_cube(bmc, size=3.7); mec = bpy.data.meshes.new('cube'); bmc.to_mesh(mec); bmc.free(); mel = mec.copy(); mec.materials.append(steel); mel.materials.append(lit_)
        for i in range(-4, 5):
            for j in range(-4, 5):
                for k in range(-4, 5):
                    d = math.sqrt(i * i + j * j + k * k)
                    if 2.6 < d < 3.9 and rnd.random() < .86: o = bpy.data.objects.new('c', mel if rnd.random() < .16 else mec); bpy.context.collection.objects.link(o); o.location = (i * st, j * st, k * st); o.parent = grp
        mv.append((grp, (.5, .35, 1), 1))
    elif kind == 'static':
        grp = bpy.data.objects.new('g', None); bpy.context.collection.objects.link(grp); tip = L('t', (1, .30, .16), 7); ball('b', 8.5, blk).parent = grp
        for k in range(150): a, z = k * 2.39996, 1 - 2 * (k + .5) / 150; d = Vector((math.cos(a) * math.sqrt(1 - z * z), math.sin(a) * math.sqrt(1 - z * z), z)); ln = rnd.uniform(5, 12.5); o = lathe('n', [(.42, 0), (.16, ln), (.001, ln + .4)], steel, 8); o.location = d * 8; o.rotation_euler = d.to_track_quat('Z', 'Y').to_euler(); o.parent = grp; q = ball('t', .62, tip, 10); q.location = d * (8.2 + ln); q.parent = grp
        mv.append((grp, (.2, .7, 1), 1))
    elif kind == 'fog':
        v = bpy.data.materials.new('fog'); v.use_nodes = True; n, l = v.node_tree.nodes, v.node_tree.links; n.remove(n['Principled BSDF']); pv = n.new('ShaderNodeVolumePrincipled'); l.new(pv.outputs[0], n['Material Output'].inputs['Volume']); tc = n.new('ShaderNodeTexCoord'); no = n.new('ShaderNodeTexNoise'); no.inputs['Scale'].default_value = .13; no.inputs['Detail'].default_value = 5; l.new(tc.outputs['Object'], no.inputs[0]); ln = n.new('ShaderNodeVectorMath'); ln.operation = 'LENGTH'; l.new(tc.outputs['Object'], ln.inputs[0]); fa = n.new('ShaderNodeMapRange'); l.new(ln.outputs['Value'], fa.inputs[0]); fa.inputs[1].default_value = 5; fa.inputs[2].default_value = 18; fa.inputs[3].default_value = .62; fa.inputs[4].default_value = -.35; ad = n.new('ShaderNodeMath'); l.new(no.outputs[0], ad.inputs[0]); l.new(fa.outputs[0], ad.inputs[1]); mr = n.new('ShaderNodeMapRange'); l.new(ad.outputs[0], mr.inputs[0]); mr.inputs[1].default_value = .62; mr.inputs[2].default_value = 1.1; mr.inputs[3].default_value = 0; mr.inputs[4].default_value = .30; l.new(mr.outputs[0], pv.inputs['Density']); pv.inputs['Color'].default_value = (1, .42, .34, 1); pv.inputs['Anisotropy'].default_value = .3; mv.append((ball('b', 19, v, 48), (.15, .3, 1), 1)); ball('core', 2.2, L('c', BLOOD, 90)); lamp((-40, 60, 60), 20, 60000, (.9, .95, 1)); lamp((50, -40, 20), 20, 90000, BLOOD); sc.cycles.volume_max_steps = 128
    elif kind == 'ripple':
        mv.append(('ripple', [torus('r%d' % k, 4.2 + 4.1 * k, 1.05 - .14 * k, L('l%d' % k, BLOOD, 3.2) if k % 2 == 0 else ch) for k in range(4)], None))
    elif kind == 'strobe':
        grp = bpy.data.objects.new('g', None); bpy.context.collection.objects.link(grp); n = 9; R = 16.5; lit_ = L('l', WHITE, 3.0)
        for k in range(n):
            z0, z1 = -R + 2 * R * (k + .12) / n, -R + 2 * R * (k + .88) / n; f = lambda z: math.sqrt(max(.2, R * R - z * z)); o = lathe('d', [(.001, z0), (f(z0) * .96, z0), (f((z0 + z1) / 2), (z0 + z1) / 2), (f(z1) * .96, z1), (.001, z1)], lit_ if k % 2 else steel, 96); o.parent = grp
        mv.append((grp, (1, .25, .1), .5 if False else 1))
    elif kind == 'warp':
        kn = lambda t: ((11.6 + 4.6 * math.cos(3 * 2 * math.pi * t)) * math.cos(2 * 2 * math.pi * t), (11.6 + 4.6 * math.cos(3 * 2 * math.pi * t)) * math.sin(2 * 2 * math.pi * t), 5.4 * math.sin(3 * 2 * math.pi * t)); mv.append((torus('k', 0, 2.5, mat('oil', (.46, .045, .030), 1, .10), 360, 28, kn), (.25, .1, 1), 1)); ball('c', 2.2, L('c', EMBER, 10))
    elif kind == 'void':
        bk = mat('bk', (0, 0, 0), 0, 1); bk.node_tree.nodes['Principled BSDF'].inputs['Specular IOR Level'].default_value = 0; ball('b', 9.6, bk); grp = bpy.data.objects.new('g', None); bpy.context.collection.objects.link(grp); me = bpy.data.meshes.new('disc'); v, f = [], []; n = 160
        for i in range(n):
            a = 2 * math.pi * i / n
            for r in (11.2, 13.4, 16.2, 20.5): v.append((r * math.cos(a), r * math.sin(a), .0))
        for i in range(n):
            for j in range(3): f.append((i * 4 + j, i * 4 + j + 1, ((i + 1) % n) * 4 + j + 1, ((i + 1) % n) * 4 + j))
        me.from_pydata(v, [], f); m = bpy.data.materials.new('disc'); m.use_nodes = True; nn, l = m.node_tree.nodes, m.node_tree.links; nn.clear(); o2 = nn.new('ShaderNodeOutputMaterial'); em = nn.new('ShaderNodeEmission'); tr = nn.new('ShaderNodeBsdfTransparent'); ad = nn.new('ShaderNodeMixShader'); l.new(tr.outputs[0], ad.inputs[1]); l.new(em.outputs[0], ad.inputs[2]); l.new(ad.outputs[0], o2.inputs[0]); tc = nn.new('ShaderNodeTexCoord'); ln = nn.new('ShaderNodeVectorMath'); ln.operation = 'LENGTH'; l.new(tc.outputs['Object'], ln.inputs[0]); gr = nn.new('ShaderNodeTexGradient'); gr.gradient_type = 'RADIAL'; l.new(tc.outputs['Object'], gr.inputs[0]); no = nn.new('ShaderNodeTexNoise'); no.inputs['Scale'].default_value = .5; no.inputs['Detail'].default_value = 5; l.new(tc.outputs['Object'], no.inputs[0]); mr = nn.new('ShaderNodeMapRange'); l.new(ln.outputs['Value'], mr.inputs[0]); mr.inputs[1].default_value = 11; mr.inputs[2].default_value = 20; mr.inputs[3].default_value = 1; mr.inputs[4].default_value = 0; pw = nn.new('ShaderNodeMath'); pw.operation = 'POWER'; l.new(mr.outputs[0], pw.inputs[0]); pw.inputs[1].default_value = 1.5; mu = nn.new('ShaderNodeMath'); mu.operation = 'MULTIPLY'; l.new(pw.outputs[0], mu.inputs[0]); l.new(no.outputs[0], mu.inputs[1]); m2 = nn.new('ShaderNodeMath'); m2.operation = 'MULTIPLY'; l.new(mu.outputs[0], m2.inputs[0]); m2.inputs[1].default_value = 6.5; m2.use_clamp = True; l.new(m2.outputs[0], ad.inputs[0]); em.inputs[1].default_value = 3.2; em.inputs[0].default_value = (1, .060, .016, 1); o = put(me, 'disc', m, False); o.parent = grp; mv.append((o, (0, 0, 1), 1)); grp.rotation_euler = (math.radians(58), math.radians(14), 0); t = torus('halo', 10.3, .34, L('h', (1, .42, .22), 6))
    # ---- six old tricks
    elif kind == 'screw':                # a screw at a slant, turning its way in
        tilt = bpy.data.objects.new('tilt', None); bpy.context.collection.objects.link(tilt); tilt.rotation_euler = (math.radians(62), 0, math.radians(38)); grp = bpy.data.objects.new('g', None); bpy.context.collection.objects.link(grp); grp.parent = tilt
        lathe('shaft', [(.01, -19.5), (1.9, -16), (4.3, 8.5), (4.3, 11.5)], steel, 48).parent = grp; lathe('head', [(4.3, 11.5), (9.8, 12.6), (9.8, 15.8), (8.3, 17.2), (.01, 17.2)], ch, 6).parent = grp
        def thread(t):                   # down the outside, and back up through the middle, where nobody sees it
            if t < .86: u = t / .86; r = 7.0 - 4.4 * u; a = 2 * math.pi * 5 * u; return (r * math.cos(a), r * math.sin(a), 9.6 - 26.5 * u)
            return (0, 0, -16.9 + 26.5 * (t - .86) / .14)
        torus('thread', 0, 1.2, ch, 420, 14, thread).parent = grp; q = ball('tip', 1.1, L('c', (.62, .30, 1.0), 9)); q.location = (0, 0, 18.3); q.parent = grp; mv.append((grp, (0, 0, 1), 1)); lamp((-30, -20, 70), 14, 4200, (.80, .62, 1.0))
    elif kind == 'tape':                 # two reels and the tape that runs between them
        tilt = bpy.data.objects.new('tilt', None); bpy.context.collection.objects.link(tilt); tilt.rotation_euler = (math.radians(24), 0, math.radians(-12)); tilt.scale = (1.2, 1.2, 1.2); X, R = 8.9, 6.9
        def band(t):
            st, ar = 2 * X, math.pi * R; d = t * (2 * st + 2 * ar)
            if d < st: return (-X + d, R, 0)
            d -= st
            if d < ar: a = math.pi / 2 - d / R; return (X + R * math.cos(a), R * math.sin(a), 0)
            d -= ar
            if d < st: return (X - d, -R, 0)
            a = -math.pi / 2 - (d - st) / R; return (-X + R * math.cos(a), R * math.sin(a), 0)
        torus('band', 0, .62, mat('tape', (.060, .028, .014), 0, .22, coat=.6), 240, 12, band).parent = tilt
        for sx in (-X, X):
            grp = bpy.data.objects.new('reel', None); bpy.context.collection.objects.link(grp); grp.parent = tilt; grp.location = (sx, 0, 0); torus('rim', 5.2, .95, ch).parent = grp; ball('hub', 1.9, L('c', (1.0, .50, .16), 2.2)).parent = grp
            for k in range(3): o = lathe('spoke', [(.55, 1.4), (.55, 4.6)], steel, 10); o.rotation_euler = (math.pi / 2, 0, k * 2 * math.pi / 3); o.parent = grp
            mv.append((grp, (0, 0, 1), 1 / 3))
    elif kind == 'pump':                 # a heart of embers in a cage: it swells on every beat and sinks back
        core = ball('core', 8.0, L('c', EMBER, 3.0)); a = torus('r0', 13.6, .85, ch); b = torus('r1', 13.6, .85, ch); b.rotation_euler = (math.pi / 2, 0, 0); c = torus('r2', 13.6, .85, ch); c.rotation_euler = (0, math.pi / 2, 0); mv.append(('pump', core, None)); lamp((0, 0, 60), 10, 2500, EMBER); plain()
    elif kind == 'half':                 # half of it alight, half of it iron
        sp = bpy.data.objects.new('sp', None); bpy.context.collection.objects.link(sp); tilt = bpy.data.objects.new('tilt', None); bpy.context.collection.objects.link(tilt); tilt.parent = sp; tilt.rotation_euler = (math.radians(58), 0, 0); R = 15.2
        lathe('up', [(max(.01, R * math.cos(math.radians(a))), R * math.sin(math.radians(a))) for a in range(4, 91, 4)], steel, 72).parent = tilt; lathe('down', [(max(.01, R * math.cos(math.radians(a))), R * math.sin(math.radians(a))) for a in range(-90, -3, 4)], L('lit', (.38, 1.0, .88), 2.4), 72).parent = tilt; torus('belt', R + .2, 1.0, ch).parent = tilt; mv.append((sp, (0, 0, 1), 1))
    elif kind == 'roll':                 # a toothed wheel: the same thing, again and again
        tilt = bpy.data.objects.new('tilt', None); bpy.context.collection.objects.link(tilt); tilt.rotation_euler = (math.radians(30), math.radians(-8), 0); grp = bpy.data.objects.new('g', None); bpy.context.collection.objects.link(grp); grp.parent = tilt; torus('rim', 11.4, 2.3, steel).parent = grp; ball('hub', 3.3, ch).parent = grp; lit_ = L('l', (1.0, .72, .22), 3.2)
        bmc = bmesh.new(); bmesh.ops.create_cube(bmc, size=1); mec = bpy.data.meshes.new('tooth'); bmc.to_mesh(mec); bmc.free(); mel = mec.copy(); mec.materials.append(ch); mel.materials.append(lit_)
        for k in range(12): a = k * 2 * math.pi / 12; o = bpy.data.objects.new('t', mel if k % 3 == 0 else mec); bpy.context.collection.objects.link(o); o.location = (15.4 * math.cos(a), 15.4 * math.sin(a), 0); o.rotation_euler = (0, 0, a); o.scale = (4.6, 3.4, 4.0); o.parent = grp
        for k in range(4): o = lathe('spoke', [(.8, 3.0), (.8, 9.6)], steel, 10); o.rotation_euler = (math.pi / 2, 0, k * math.pi / 2 + math.pi / 4); o.parent = grp
        mv.append((grp, (0, 0, 1), .5))
    elif kind == 'spin':                 # a light going round a ring: where the sound is
        torus('ring', 15.6, .8, ch); sp = bpy.data.objects.new('sp', None); bpy.context.collection.objects.link(sp); q = ball('b', 3.5, L('c', (.62, .80, 1.0), 6)); q.location = (15.6, 0, 0); q.parent = sp; mv.append((sp, (0, 0, 1), 1)); inner = torus('in', 9.6, .62, steel); mv.append((inner, (1, .45, 0), 1)); ball('core', 3.1, ch)
    cam = camera(50, 50, 144 / 50); sc.cycles.samples = 72 if kind != 'fog' else 48
    for f in range(FRAMES) if not os.environ.get('LOOK') else (0, 17):
        for a in mv:
            if a[0] == 'ripple':
                for k, o in enumerate(a[1]): u = 2 * math.pi * (f / FRAMES - k * .17); o.location.z = 5 * math.sin(u); o.scale = (1 + .07 * math.sin(u),) * 2 + (1,); o.rotation_euler = (math.radians(32), math.radians(10), 0)
            elif a[0] == 'pump': q = f / FRAMES * 2 % 1; a[1].scale = (1 + .46 * math.exp(-q * 5.5),) * 3          # twice in a turn: the pictures go round once in two beats
            else: spin(a[0], Vector(a[1]).normalized(), a[2], f)
        shoot(out + f'orb_{kind}_{f:02d}.png')


# ================================================================== the app's icon
def icon(out):
    from gothic import ring
    night(1.05, .55, 9.0); S = 824; R = 185; rim = iron('rim', paint=(.10, .105, .105), bare=(.5, .5, .5), wear=1.1, rust=.55, reach=14, at=(0, 0, 0)); tile = iron('tile', paint=(.030, .032, .033), wear=.6, rust=.36, scratch=.9, spots=.8)
    for m in (rim, tile):                                        # the same stuff, seen from nearer: its grain is as large as the icon is
        for n in m.node_tree.nodes:
            if n.type == 'SEPXYZ': mp = m.node_tree.nodes.new('ShaderNodeVectorMath'); mp.operation = 'SCALE'; mp.inputs['Scale'].default_value = .30; m.node_tree.links.new(n.inputs[0].links[0].from_socket, mp.inputs[0]); m.node_tree.links.new(mp.outputs[0], n.inputs[0])
    solid(slab('r', outline(S, S, R, 48), [(0, 0), (0, 50), (4, 62), (12, 68)], rim)); solid(slab('t', outline(S - 30, S - 30, R - 15, 48), [(0, 0), (0, 56), (5, 64), (16, 68)], tile)); k = chrome('k', v=.55, rough=.13, dirt=.8, rust=.1, beaten=.2); k2 = chrome('k2', v=.62, rough=.11, dirt=.7, rust=.06, beaten=.2)
    for m in (k, k2):
        for n in m.node_tree.nodes:
            if n.type == 'SEPXYZ': mp = m.node_tree.nodes.new('ShaderNodeVectorMath'); mp.operation = 'SCALE'; mp.inputs['Scale'].default_value = .16; m.node_tree.links.new(n.inputs[0].links[0].from_socket, mp.inputs[0]); m.node_tree.links.new(mp.outputs[0], n.inputs[0])
    ring('ring', 268, 318, k2, 8, 62, .27, 46, math.pi / 2, loc=(0, 0, 66)); bed = slab('bed', outline(560, 560, 280, 64), [(0, 60), (0, 69)], mat('bed', (.004, .003, .003), 0, .32, coat=.6)); lt = lit('lit', (1, .012, .003), 2.6)
    T = [[(387.5, 212.5), (611.5, 212.5), (499.5, 406.5)], [(172.5, 444.5), (172.5, 668.5), (366.5, 556.5)], [(826.5, 444.5), (826.5, 668.5), (632.5, 556.5)]]; K = .52
    for t in T:
        p = [((x - 500) * K, (440 - y) * K - 6) for x, y in t]; a = sum((p[k_][0] * p[(k_ + 1) % 3][1] - p[(k_ + 1) % 3][0] * p[k_][1]) for k_ in range(3)); p = p if a > 0 else p[::-1]
        def pen(r):
            o = []
            for k_ in range(3):
                q0, q1, q2 = Vector(p[k_ - 1]), Vector(p[k_]), Vector(p[(k_ + 1) % 3]); d1, d2 = (q1 - q0).normalized(), (q2 - q1).normalized(); a1, a2 = math.atan2(-d1.x, d1.y), math.atan2(-d2.x, d2.y)
                if a2 < a1: a2 += 2 * math.pi
                for s in range(17): z = a1 + (a2 - a1) * s / 16; o.append((q1.x + r * math.cos(z), q1.y + r * math.sin(z)))
            return o
        slab('gl', pen(40), [(0, 66), (0, 74), (3, 78)], lt); slab('tr', pen(33), [(0, 66), (0, 92), (3, 104), (9, 112), (17, 115)], k, apex=140)
    catcher(3000); cam = camera(1024, 1024, 1, z=1500); cam.data.clip_end = 5000; shoot(out + 'icon.png', 256)


if __name__ == '__main__':
    a = sys.argv[sys.argv.index('--') + 1:]; out = a[0].rstrip('/') + '/'; os.makedirs(out, exist_ok=True)
    for n in a[1:]:
        if n.startswith('orb:'): orb(out, n[4:])
        else: globals()[n](out)
        print('made', n, flush=True)
