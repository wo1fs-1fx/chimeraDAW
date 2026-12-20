# The interface's metal: dark chrome, as machines looked in about 2003. Plates, keys, knobs, tubes, frames for the displays and the modules on
# the board, modelled, lit and rendered here from nothing but this file.
#   /Applications/Blender.app/Contents/MacOS/Blender -b --factory-startup -P art/chrome.py -- OUTDIR hull plate key ...
# `zsh art/make.sh` renders them with everything else and packs them into web/art. One unit is one point on the screen.
import os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *


# ------------------------------------------------------------------ what there is to reflect: a bright sky over a black ground, with a hard line between them, and a few lamps
def sky(power=1.0, line=2.6):
    w = bpy.data.worlds.new('Sky'); bpy.context.scene.world = w; w.use_nodes = True; n, l = w.node_tree.nodes, w.node_tree.links; n.clear()
    out, bg, tc, sp = n.new('ShaderNodeOutputWorld'), n.new('ShaderNodeBackground'), n.new('ShaderNodeTexCoord'), n.new('ShaderNodeSeparateXYZ'); l.new(tc.outputs['Generated'], sp.inputs[0])
    def ramp(sock, stops, scale=.5, off=.5):
        m = n.new('ShaderNodeMath'); m.operation = 'MULTIPLY_ADD'; l.new(sock, m.inputs[0]); m.inputs[1].default_value = scale; m.inputs[2].default_value = off; r = n.new('ShaderNodeValToRGB'); l.new(m.outputs[0], r.inputs[0]); e = r.color_ramp.elements
        e[0].position, e[0].color = stops[0][0], (*stops[0][1], 1); e[1].position, e[1].color = stops[-1][0], (*stops[-1][1], 1)
        for p, c in stops[1:-1]: q = e.new(p); q.color = (*c, 1)
        return r.outputs[0]
    g = lambda v, b=1.12: (v * .92, v, v * b)
    y = ramp(sp.outputs['Y'], [(0, g(.16)), (.22, g(.045)), (.40, g(.016)), (.528, g(.007)), (.536, g(line * .9, 1.06)), (.575, g(line * .42)), (.66, g(.24, 1.25)), (.80, g(.46, 1.2)), (.90, g(.95, 1.1)), (1, g(.30))])
    x = ramp(sp.outputs['X'], [(0, g(.10)), (.085, g(.02)), (.10, g(1.7)), (.135, g(1.7)), (.15, g(0)), (.84, g(0)), (.86, (.30, .26, 1.0)), (.90, (.30, .26, 1.0)), (.92, g(0)), (1, g(.06))])
    a = n.new('ShaderNodeVectorMath'); a.operation = 'ADD'; l.new(y, a.inputs[0]); l.new(x, a.inputs[1]); l.new(a.outputs[0], bg.inputs[0]); bg.inputs[1].default_value = power; l.new(bg.outputs[0], out.inputs[0])


def dark(on=False): bpy.context.scene.world.node_tree.nodes['Background'].inputs[1].default_value = 1.0 if on else 0.0


def stage(power=1.0, lamps=1.0, line=2.6, reach=1.0):
    sc = fresh(); sky(power, line); sc.view_settings.look = 'AgX - High Contrast'
    if lamps: lamp((-90 * reach, 150 * reach, 190 * reach), 60 * reach, 420000 * lamps * reach ** 2); lamp((150 * reach, 40 * reach, 120 * reach), 30 * reach, 46000 * lamps * reach ** 2, (.62, .60, 1))
    return sc


STEEL = lambda n='steel', v=.20, r=.30, **k: mat(n, (v * .94, v, v * 1.10), 1, r, scratch=.10, bump=.06, **k)
CHROME = lambda n='chrome', v=.72, r=.07: mat(n, (v * .95, v * .98, v), 1, r)
BLACK = lambda n='black', v=.12, r=.09: mat(n, (v * .92, v * .97, v * 1.08), 1, r)               # black chrome
GLOSS = lambda n='gloss': mat(n, (.0045, .005, .006), 0, .10, coat=1, coat_rough=.03)
PIT = lambda n='pit': mat(n, (.003, .0035, .004), 0, .5)


def closed(o):
    me = o.data; b = bmesh.new(); b.from_mesh(me); bmesh.ops.holes_fill(b, edges=[e for e in b.edges if e.is_boundary]); bmesh.ops.recalc_face_normals(b, faces=b.faces); b.to_mesh(me); b.free(); return o


def cut(w, h, c, cx=0, cy=0, corners=(1, 1, 1, 1), n=1):        # a rectangle with its corners cut off. corners: right top, left top, left bottom, right bottom
    o = []
    for (sx, sy), k in zip(((1, 1), (-1, 1), (-1, -1), (1, -1)), corners):
        x, y = sx * w / 2, sy * h / 2
        if k: a, b = (x, y - sy * c), (x - sx * c, y); o += [a, b] if sx * sy > 0 else [b, a]
        else: o.append((x, y))
    return [(p[0] + cx, p[1] + cy) for p in o]


def pillow(name, w, h, r, z, rise, m, n=56):                    # a body that swells: it carries the horizon across it
    v, f = [], []; k = n + 1
    for j in range(k):
        for i in range(k):
            u, q = 2 * i / n - 1, 2 * j / n - 1; a, b = math.sin(u * math.pi / 2), math.sin(q * math.pi / 2); x, y = a * w / 2, b * h / 2; ex, ey = abs(x) - (w / 2 - r), abs(y) - (h / 2 - r)          # finer towards the edges, round at the corners
            if ex > 0 and ey > 0: d = math.hypot(ex, ey); s = min(1, r / d * max(ex, ey) / r) if d > 0 else 1; x, y = math.copysign(w / 2 - r + ex * s, x), math.copysign(h / 2 - r + ey * s, y)
            v.append((x, y, z + rise * (max(0, 1 - abs(a) ** 5) * max(0, 1 - abs(b) ** 2.6)) ** .5))
    f = [(j * k + i, j * k + i + 1, (j + 1) * k + i + 1, (j + 1) * k + i) for j in range(n) for i in range(n)]; me = bpy.data.meshes.new(name); me.from_pydata(v, [], f); o = put(me, name, m); slab(name + '_side', outline(w, h, r), [(0, 0), (0, z + .02)], m, cap=False); return o


def card(h, z=90, top=.16, power=1.0):                          # something soft for flat metal to mirror: light above, dark below, two slanting streaks
    me = bpy.data.meshes.new('card'); q = h * 4; me.from_pydata([(-q, -q, z), (q, -q, z), (q, q, z), (-q, q, z)], [], [(0, 1, 2, 3)]); m = bpy.data.materials.new('card'); m.use_nodes = True; n, l = m.node_tree.nodes, m.node_tree.links; n.clear(); o2, em, tc, mp, sp, r = [n.new('ShaderNode' + k) for k in ('OutputMaterial', 'Emission', 'TexCoord', 'Mapping', 'SeparateXYZ', 'ValToRGB')]
    mp.inputs['Rotation'].default_value = (0, 0, math.radians(17)); mp.inputs['Scale'].default_value = (1 / h, 1 / h, 1); mp.inputs['Location'].default_value = (0, .5, 0); l.new(tc.outputs['Object'], mp.inputs[0]); l.new(mp.outputs[0], sp.inputs[0]); l.new(sp.outputs['Y'], r.inputs[0]); e = r.color_ramp.elements; c = lambda v: (v * .90, v, v * 1.16, 1)
    e[0].position, e[0].color = 0, c(top * .20); e[1].position, e[1].color = 1, c(top)
    for p, v in ((.34, .16), (.40, .62), (.445, .62), (.46, .22), (.70, .34), (.72, .95), (.80, .80)): x = e.new(p); x.color = c(top * v)
    l.new(r.outputs[0], em.inputs[0]); em.inputs[1].default_value = power; l.new(em.outputs[0], o2.inputs[0]); o = put(me, 'card', m, False); o.visible_camera = o.visible_diffuse = o.visible_shadow = False; return o


def carve(body, tools):
    c = bpy.data.collections.new('holes'); bpy.context.scene.collection.children.link(c)
    for t in tools:
        for k in list(t.users_collection): k.objects.unlink(t)
        c.objects.link(t); t.hide_render = True
    m = body.modifiers.new('holes', 'BOOLEAN'); m.operation = 'DIFFERENCE'; m.operand_type = 'COLLECTION'; m.collection = c; m.solver = 'EXACT'


def hexbolt(x, y, z, r, m, pit, turn=0):                        # a socket head
    lathe('head', [(r, z - 1), (r, z + r * .38), (r * .92, z + r * .52), (r * .62, z + r * .56), (r * .55, z + r * .50)], m, 40, loc=(x, y, 0)); slab('hex', [(r * .55 * math.cos(math.radians(a + turn)), r * .55 * math.sin(math.radians(a + turn))) for a in range(0, 360, 60)], [(0, z - .5), (0, z + r * .12)], pit, loc=(x, y, 0), smooth=False)


def glow(m, power): m.node_tree.nodes['Principled BSDF'].inputs['Emission Strength'].default_value = power


def lamps_off():
    for o in bpy.data.objects:
        if o.type == 'LIGHT' or o.name == 'card': o.hide_render = True
    dark()


# ================================================================== the hull: what everything is bolted to. Plates, seams, slots and bolts. It repeats without a seam
def hull(out):
    random.seed(2003); N, U = 384, 24; n = N // U; used = [[False] * n for _ in range(n)]; plates = []
    sizes = [(5, 4), (4, 5), (6, 3), (3, 6), (4, 3), (3, 4), (3, 3), (4, 2), (2, 4), (3, 2), (2, 3), (2, 2), (3, 1), (1, 3), (2, 1), (1, 2), (1, 1)]
    for j in range(n):
        for i in range(n):
            if used[j][i]: continue
            for w, h in random.sample(sizes[:9], 9) + sizes[9:]:
                if all(not used[(j + b) % n][(i + a) % n] for a in range(w) for b in range(h)) and i + w <= n + 3 and j + h <= n + 3:
                    for a in range(w):
                        for b in range(h): used[(j + b) % n][(i + a) % n] = True
                    plates.append((i, j, w, h, random.random(), random.choice([0, 0, 0, .7, -.8, 1.3]), random.randrange(1 << 30))); break
    stage(1.0, 0, 1.5); sun = bpy.data.lights.new('sun', 'SUN'); sun.energy = 2.6; sun.angle = .5; so = bpy.data.objects.new('sun', sun); bpy.context.collection.objects.link(so); so.rotation_euler = (math.radians(-38), math.radians(-24), 0)          # the same light everywhere, or the edges of the tile would show
    st = [STEEL('s%d' % i, v, r) for i, (v, r) in enumerate(((.17, .44), (.23, .41), (.115, .48), (.20, .38)))]; br, pit = BLACK('b', .16, .16), PIT()
    for ox in (-N, 0, N):
        for oy in (-N, 0, N):
            for i, j, w, h, r, z, seed in plates:
                W, H = w * U, h * U; cx, cy = i * U - N / 2 + W / 2, j * U - N / 2 + H / 2
                if abs(cx + ox) > N / 2 + W or abs(cy + oy) > N / 2 + H: continue
                was = set(bpy.data.objects)
                q = random.Random(seed); m = st[q.randrange(4)]; c = q.choice([0, 0, 3, 6]) if min(W, H) > 30 else 0; pts = cut(W - 1.6, H - 1.6, c, cx, cy, [q.random() < .5 for _ in range(4)]) if c else cut(W - 1.6, H - 1.6, 0, cx, cy, (0, 0, 0, 0)); slab('p', pts, [(0, z - 4), (0, z - .7), (.7, z)], m, smooth=False)
                big = min(W, H) > 40
                if r < .22 and W > 60 and H > 40:                     # a vent
                    k = int((H - 26) // 5)
                    for s in range(k): slab('v', outline(W - 34, 2.0, 1, cx=cx, cy=cy + (s - (k - 1) / 2) * 5), [(0, z), (0, z + .12)], pit, smooth=False); slab('v2', outline(W - 34, .7, .3, cx=cx, cy=cy + (s - (k - 1) / 2) * 5 - 1.5), [(0, z), (.1, z + .5)], br)
                elif r < .36 and big: slab('i', cut(W - 20, H - 20, 5, cx, cy), [(0, z), (0, z + .5), (.8, z + 1.1)], st[(seed >> 3) % 4], smooth=False)
                elif r < .46 and big:                                  # a hatch
                    for k, (a, b) in enumerate(((12, .05), (14, .5))): slab('h', cut(W - a, H - a, 7, cx, cy), [(0, z), (.2 * k, z + b)], (pit, st[(seed >> 5) % 4])[k], smooth=False)
                elif r < .56 and W > 60: [slab('g', outline(W - 22, .8, .4, cx=cx, cy=cy + s * 3.4), [(0, z), (0, z + .1)], pit, smooth=False) for s in (-1, 0, 1)]
                elif r < .62 and H > 60: [slab('g', outline(.8, H - 22, .4, cx=cx + s * 3.4, cy=cy), [(0, z), (0, z + .1)], pit, smooth=False) for s in (-1, 0, 1)]
                if big and q.random() < .72:
                    for a in (-1, 1):
                        for b in (-1, 1): hexbolt(cx + a * (W / 2 - 6.2), cy + b * (H / 2 - 6.2), z, 1.9, br, pit, q.randrange(60))
                for o in set(bpy.data.objects) - was: o.location.x += ox; o.location.y += oy                        # made where it belongs and then moved, so that the grain of the steel repeats too
    put_floor = bpy.data.meshes.new('bed'); put_floor.from_pydata([(-N, -N, -3), (N, -N, -3), (N, N, -3), (-N, N, -3)], [], [(0, 1, 2, 3)]); put(put_floor, 'bed', pit, False); bpy.context.scene.render.film_transparent = False; camera(N, N, 2, z=500); shoot(out + 'hull.png', 128)


# ================================================================== plates, keys and frames: drawn in nine pieces, so the corners keep their shape
def plate(out):                                                 # something bolted on: a track's head, a strip of the mixer
    stage(1.0, .9); closed(slab('rim', cut(46, 30, 4.5), [(0, 0), (0, 1.2), (.5, 1.9), (1.1, 2.0)], BLACK('r', .34, .14), smooth=False)); closed(slab('face', cut(43.6, 27.6, 4.0), [(0, 0), (0, 2.0), (.5, 2.5)], STEEL('f', .26, .30), smooth=False)); card(30, 60, .11); catcher(200); camera(60, 44, 4); shoot(out + 'plate.png', 96)


def key(out):
    for name in ('key', 'keydown', 'keyon'):
        stage(1.0, .9, 2.2); down = name == 'keydown'; closed(slab('well', outline(46, 30, 5), [(0, 0), (0, .6), (.5, 1.1), (1.2, .8), (1.5, .1)], BLACK('w', .30, .16))); closed(slab('pit', outline(43.4, 27.4, 4), [(0, 0), (0, .12)], PIT()))
        cap = pillow('cap', 42.2, 26.2, 3.8, .5 if down else 1.5, .7 if down else 2.2, BLACK('c', .10 if down else .17, .22 if down else .17) if name != 'keyon' else mat('lit', (.80, .86, .92), .0, .30, coat=1, coat_rough=.10, emit=(.70, .86, 1.0), power=.52)); catcher(200); camera(60, 44, 4); shoot(out + name + '.png', 96)


def bezel(out):                                                 # round a display: a thick chrome frame that throws its shadow on the glass
    stage(1.05, 1.0, 2.8); W2, H2 = 66, 50; bar = 6.2; m = BLACK('b', .40, .10); o = cut(W2, H2, 6); pr = [(0, 0), (0, 2.0)] + [(bar * t, 2.0 + 2.5 * math.sin(math.pi * t) ** .75) for t in (.08, .2, .35, .5, .65, .8, .92)] + [(bar, 1.6), (bar, 0)]; slab('frame', o, pr, m, cap=False); slab('lip', cut(W2 - 2 * bar + .6, H2 - 2 * bar + .6, 3.6), [(0, 0), (0, 1.4), (.9, .3)], CHROME('l', .5, .1), cap=False)
    for x, y in ((-1, 1), (1, 1), (-1, -1), (1, -1)): hexbolt(x * (W2 / 2 - 5.0), y * (H2 / 2 - 5.0), 4.0, 1.5, CHROME('bolt', .35, .16), PIT('bp'))
    catcher(200); camera(80, 64, 4); shoot(out + 'bezel.png', 128)


# ================================================================== tubes: they run between the parts of the window, and are what you take hold of to move them
def tube(out):
    for name, w, h in (('tube_h', 64, 12), ('tube_v', 12, 64)):
        stage(1.0, .8, 2.8); me = bpy.data.meshes.new('t'); v, f = [], []; R, S, far = 4.0, 48, 120
        for e in (-far, far):
            for i in range(S): a = 2 * math.pi * i / S; v.append((e, R * math.cos(a), R * math.sin(a)) if w > h else (R * math.cos(a), e, R * math.sin(a)))
        for i in range(S): f.append((i, (i + 1) % S, S + (i + 1) % S, S + i))
        me.from_pydata(v, [], f); put(me, 'tube', BLACK('b', .30, .12), loc=(0, 0, 1)); bpy.context.scene.render.film_transparent = True; catcher(200, -3.2); camera(w, h, 4); bpy.context.scene.camera.data.ortho_scale = max(w, h); shoot(out + name + '.png', 96)
    for name, w, h in (('grip_h', 56, 16), ('grip_v', 16, 56)):      # a knurled sleeve
        stage(1.0, .9, 2.8); pts = []; L2 = 23
        prof = [(4.0, -L2), (5.6, -L2 + .6), (6.1, -L2 + 1.6), (6.1, -L2 + 3.4), (5.4, -L2 + 4.2)] + [(5.4 + (.75 if i % 2 else 0), -L2 + 4.6 + i * (2 * L2 - 9.2) / 34) for i in range(35)] + [(5.4, L2 - 4.2), (6.1, L2 - 3.4), (6.1, L2 - 1.6), (5.6, L2 - .6), (4.0, L2)]; o = lathe('grip', prof, BLACK('b', .34, .14), 96); o.rotation_euler = (0, math.pi / 2, 0) if w > h else (math.pi / 2, 0, 0); o.location.z = 1; catcher(200, -3.2); camera(w, h, 4); shoot(out + name + '.png', 96)
    stage(1.0, 1.0, 2.8); lathe('knot', [(9, 0), (9, 5.2), (8.4, 6.4), (7.2, 6.9), (6.6, 6.6), (6.2, 6.0)], BLACK('b', .30, .12), 96); lathe('dome', [(5.9, 5.4)] + [(5.9 * math.cos(a), 5.4 + 3.0 * math.sin(a)) for a in (.2, .4, .6, .8, 1.0, 1.2, 1.4)] + [(.001, 8.4)], CHROME('c', .5, .09), 96); catcher(200, 0); camera(26, 26, 4); shoot(out + 'knot.png', 96)


def bits(out):                                                  # a bolt, a lens, a vent
    stage(1.0, 1.0); hexbolt(0, 0, 1.2, 5.2, BLACK('b', .34, .14), PIT(), 12); lathe('washer', [(6.4, 0), (6.4, 1.0), (6.0, 1.3), (5, 1.3)], STEEL('w', .08, .3), 64); catcher(80); camera(18, 18, 6); shoot(out + 'bolt.png', 64)
    stage(1.0, 1.0); lathe('ring', [(4.6, 0), (4.6, 1.4), (4.1, 1.9), (3.4, 1.7), (3.2, 1.0)], BLACK('b', .36, .12), 64); lathe('lens', [(3.2, .6)] + [(3.2 * math.cos(a), .6 + 1.7 * math.sin(a)) for a in (.3, .6, .9, 1.2)] + [(.001, 2.3)], GLOSS(), 64); catcher(80); camera(14, 14, 8); shoot(out + 'lens.png', 64)
    stage(1.0, .9); closed(slab('lip', outline(60, 20, 4), [(0, 0), (0, .9), (.5, 1.4), (1.4, 1.3), (1.7, .2)], BLACK('b', .30, .14))); slab('bed', outline(57, 17, 3), [(0, 0), (0, .15)], PIT()); m = BLACK('f', .14, .18)
    for i in range(9): o = closed(slab('fin', cut(3.1, 15.5, 1.2), [(0, 0), (0, .5), (.8, 1.2)], m, loc=(-24 + i * 6, 0, 0))); o.data.transform(Matrix.Shear('XY', 4, (.28, 0)))
    catcher(80); camera(72, 32, 4); shoot(out + 'vent.png', 96)


# ================================================================== what you turn and what you push
def knob(out):
    stage(1.0, 1.1, 2.6); R = 20.0; skirt = mat('skirt', (.014, .016, .019), 1, .24); ring = CHROME('ring', .62, .08); cap = mat('cap', (.17, .18, .20), 1, .13, aniso=.5, radial=True); lit = mat('lit', (0, 0, 0), 0, .5, emit=(.62, .88, 1.0), power=0)
    sk = lathe('skirt', [(R, 0), (R, 4.6), (R - .5, 6.0), (R - 1.4, 6.9), (R - 3.2, 7.4), (R - 4.4, 7.4)], skirt, 24 * 24, teeth=24, depth=1.5, zone=lambda r, z: r > R - 1.2)
    lathe('rim', [(R - 4.1, 7.0), (R - 4.1, 8.4), (R - 4.5, 9.5), (R - 5.3, 9.9), (R - 6.0, 9.4), (R - 6.3, 8.6)], ring, 256); lathe('top', [(R - 6.2, 8.4)] + [((R - 6.2) * math.cos(a), 8.4 + 2.6 * math.sin(a)) for a in (.15, .3, .45, .6, .75, .9, 1.05, 1.2, 1.35)] + [(.001, 11.0)], cap, 256)
    slot = slab('slot', outline(2.5, 7.6, 1.2), [(0, 8.4), (0, 11.4)], mat('slotm', (.002, .0025, .003), 0, .4), loc=(0, R - 10.6, 0)); ptr = slab('pointer', outline(1.6, 6.6, .8), bevel(.4, 8.6, 11.7), lit, loc=(0, R - 10.6, 0)); floor = catcher(200); camera(64, 64, 4); slot.hide_render = ptr.hide_render = True
    for f in range(10): sk.rotation_euler = (0, 0, -math.radians(15 * f / 10)); shoot(out + f'knob_{f:02d}.png', 96)                              # one flute's worth of turning: it is all you need to see it turn for ever
    slot.hide_render = ptr.hide_render = False; glow(lit, 1.0); floor.hide_render = True; plain(); lamps_off(); slot.hide_render = True
    for o in bpy.data.objects:
        if o.name in ('skirt', 'rim', 'top'): o.visible_camera = False
    shoot(out + 'pointer.png', 96)


def cap(out):                                                   # what you take hold of on a fader
    stage(1.0, 1.0, 2.6); W2, H2 = 28, 17; lit = mat('lit', (0, 0, 0), 0, .5, emit=ICE, power=0); closed(slab('rim', outline(W2, H2, 2.6), [(0, 0), (0, 3.6), (.5, 4.4), (1.0, 4.6)], CHROME('e', .55, .10))); me = bpy.data.meshes.new('saddle'); n, w2, h2 = 72, W2 / 2 - .9, H2 / 2 - .9; v, f = [], []
    for i in range(n + 1): y = -h2 + 2 * h2 * i / n; u = y / h2; z = 4.4 + 2.2 * (1 - u * u) ** .6 + (.34 * math.sin(u * 26) if .24 < abs(u) < .86 else 0) - (1.1 if abs(u) < .13 else 0); v += [(-w2, y, z), (w2, y, z)]
    for i in range(n): f.append((2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2))
    me.from_pydata(v, [], f); put(me, 'saddle', BLACK('b', .22, .13)); slab('bar', outline(W2 - 6.0, 1.1, .5), [(0, 5.3), (.1, 6.3)], lit); fl = catcher(200); camera(44, 33, 5); shoot(out + 'cap.png', 128); lamps_off(); plain(); fl.hide_render = True; glow(lit, 1.0); shoot(out + 'cap_lit.png', 64)


# ================================================================== a module on the board
def module(out):
    W, H, M = 300, 186, 24; pt = lambda x, y: (-W / 2 + x, H / 2 - y); stage(1.0, 1.0, 2.2, 2.0); steel, steel2 = STEEL('hull', .24, .30), STEEL('hull2', .30, .28); card(H, 120, .10); chrome, black, pit, glass = CHROME('chrome', .58, .09), BLACK('black', .26, .12), PIT(), GLOSS(); ledT, ledP = mat('ledT', (0, 0, 0), 0, .5, emit=ICE, power=0), mat('ledP', (0, 0, 0), 0, .5, emit=ICE, power=0)
    closed(slab('under', cut(W, H, 17), [(1.0, 0), (0, 1.4), (0, 5.4), (.9, 6.8), (2.4, 7.2)], black, smooth=False)); body = closed(slab('body', cut(W - 4.4, H - 4.4, 15.4), [(0, 4), (0, 8.4), (1.2, 9.8), (2.0, 10.4)], steel, smooth=False)); holes = []
    def well(x, y, w, h, r, deep, m, lip=1.0, ring=None):
        cx, cy = pt(x + w / 2, y + h / 2); holes.append(closed(slab('cut', outline(w, h, r, cx=cx, cy=cy), [(0, 10.4 - deep), (0, 9.6), (-lip, 10.45), (-lip, 14)], pit))); slab('bed', outline(w + .4, h + .4, r, cx=cx, cy=cy), [(0, 10.4 - deep - 1), (0, 10.4 - deep + .06)], m)
        if ring: slab('ring', outline(w + 5.0, h + 5.0, r + 2.5, cx=cx, cy=cy), [(0, 10.2), (0, 11.2)] + [(2.6 * t, 11.2 + 1.2 * math.sin(math.pi * t) ** .8) for t in (.15, .3, .5, .7, .85)] + [(2.7, 10.9), (2.7, 9.4)], ring, cap=False)
    well(10, 30, 266, 72, 5, 4.6, glass, 1.0, black); well(280, 28, 12.5, 76, 3, 3.0, pit); well(10, 157, 266, 20, 4, 2.0, pit)
    for i in range(5):
        x = 10 + (i + .5) * 53.2; well(x - 15.5, 123 - 15.5, 31, 31, 15.5, 2.0, pit, .7)
        for k in range(11): a = math.radians(225 - 27 * k); cx, cy = pt(x, 123); lathe('dot', [(.62, 10.1), (.62, 10.46), (.4, 10.6), (.001, 10.62)], chrome, 16, loc=(cx + 18.2 * math.cos(a), cy + 18.2 * math.sin(a), 0))
    well(96, 2.8, 108, 2.2, 1, 1.4, ledT, .35)                                                                                              # the light along the top
    for s in range(7):                                                                                                                       # cooling fins on the right, under the meter
        cx, cy = pt(286.5, 112 + s * 5.2); slab('fin', outline(13, 2.6, 1.2, cx=cx, cy=cy), [(0, 9), (0, 11.2), (.6, 12.0)], black)
    for x, y in ((15, 14), (W - 14, H - 8), (14, H - 7)): cx, cy = pt(x, y); hexbolt(cx, cy, 10.4, 2.6, chrome, pit, x)
    for x0, x1, y in ((34, 92, 7.2), (208, 248, 7.2)):                                                                                          # engraved lines either side of the light
        for q in range(3): cx, cy = pt((x0 + x1) / 2, y + q * 2.2 - 2.2); slab('line', outline(x1 - x0 - q * 9, .6, .3, cx=cx, cy=cy), [(0, 10.3), (0, 10.5)], pit, smooth=False)
    for x, y in ((0, 47), (W, 66)):                                                                                                         # where the cables go in and come out
        cx, cy = pt(x, y); lathe('port', [(8.2, 0), (8.2, 9.5), (7.6, 11.6), (6.2, 12.6), (4.9, 11.8), (4.6, 8.5)], chrome, 72, loc=(cx, cy, 0)); lathe('portin', [(4.6, 8.0), (4.6, 8.6), (.001, 8.6)], ledP, 48, loc=(cx, cy, 0)); lathe('pin', [(1.7, 8), (1.7, 11.0), (1.2, 11.5), (.001, 11.6)], steel2, 32, loc=(cx, cy, 0))
    carve(body, holes); floor = catcher(700); lamp((-190, 260, 420), 150, 1500000); camera(W + 2 * M, H + 2 * M, 3); shoot(out + 'module.png', 128)
    lamps_off(); plain(); floor.hide_render = True; glow(ledT, 1.05); shoot(out + 'module_top.png', 128); glow(ledT, 0); glow(ledP, 1.05); shoot(out + 'module_port.png', 128)       # the lights alone, on black: added on top, as bright as the sound


# ================================================================== the name, in letters you could cut yourself on
def word(text, size, deep, m, bevel_=.9):                      # the strokes of every letter become one solid, and its edges are rounded: see letters() in type.py
    import importlib.util
    sp = importlib.util.spec_from_file_location('typ', os.path.join(os.path.dirname(os.path.abspath(__file__)), 'type.py')); ty = importlib.util.module_from_spec(sp); sp.loader.exec_module(ty); L, adv = ty.letters(); k = size / 700; x = 0; made = []
    for ch in text:
        if ch == ' ': x += 330 * k; continue
        solids = []; polys = L[ch]; i = 0
        while i < len(polys):
            pts, hole = polys[i]; ring = i + 1 < len(polys) and polys[i + 1][1]; bm = bmesh.new(); F = lambda q, z: [bm.verts.new((x + px * k, py * k, z)) for px, py in q]
            if ring: a0, a1, b0, b1 = F(pts, 0), F(pts, deep), F(polys[i + 1][0], 0), F(polys[i + 1][0], deep); n = len(a0); [bm.faces.new(q) for j in range(n) for q in ((a0[j], a0[(j + 1) % n], a1[(j + 1) % n], a1[j]), (b0[j], b1[j], b1[(j + 1) % n], b0[(j + 1) % n]), (a1[j], a1[(j + 1) % n], b1[(j + 1) % n], b1[j]), (a0[j], b0[j], b0[(j + 1) % n], a0[(j + 1) % n]))]; i += 2
            else: a0, a1 = F(pts, 0), F(pts, deep); n = len(a0); [bm.faces.new((a0[j], a0[(j + 1) % n], a1[(j + 1) % n], a1[j])) for j in range(n)]; bm.faces.new(a1); bm.faces.new(a0[::-1]); i += 1
            bmesh.ops.recalc_face_normals(bm, faces=bm.faces); me = bpy.data.meshes.new('s'); bm.to_mesh(me); bm.free(); solids.append(put(me, 's', m, False))
        o = solids[0]
        for t in solids[1:]: t.hide_render = True; q = o.modifiers.new('u', 'BOOLEAN'); q.operation = 'UNION'; q.object = t; q.solver = 'EXACT'
        b = o.modifiers.new('b', 'BEVEL'); b.width = bevel_; b.segments = 4; b.limit_method = 'ANGLE'; b.angle_limit = math.radians(50); b.harden_normals = False; w = o.modifiers.new('w', 'WEIGHTED_NORMAL'); w.keep_sharp = False; made.append(o); x += adv[ch] * k
    for o in made: o.location.x = -(x - 96 * k) / 2; o.location.y = -size / 2
    for o in bpy.data.objects:
        if o.name.startswith('s') and o.hide_render: o.location.x = -(x - 96 * k) / 2; o.location.y = -size / 2
    return made


def name(out): stage(1.0, 1.0, 3.0); word('CHIMERA', 21, 4.4, CHROME('c', .60, .11)); card(21, 60, .42); catcher(300); camera(196, 36, 5); shoot(out + 'name.png', 160)


if __name__ == '__main__':
    a = sys.argv[sys.argv.index('--') + 1:]; out = a[0].rstrip('/') + '/'; os.makedirs(out, exist_ok=True)
    for n in a[1:]: globals()[n](out); print('made', n, flush=True)
