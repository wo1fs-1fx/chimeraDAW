# The working parts of the machine: what moves with the music, and what you take hold of to move it. Valves, the reel, the lever, the scope, the key wheel
# and the thermometer. Made like everything in iron.py: modelled, lit and photographed from nothing but these files.
#   /Applications/Blender.app/Contents/MacOS/Blender -b --factory-startup -P art/works.py -- OUTDIR valve reel lever scope wheel thermo
# `zsh art/make.sh` renders them with everything else and packs them into web/art. One unit is one point on the screen, seen from straight above.
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from iron import *


def glass_(name='glass', tint=(.84, .92, .95), rough=.03, ior=1.5, more=.02):          # a thin shell of glass: what is behind it is seen straight through, and the room lies mirrored on it
    m = bpy.data.materials.new(name); m.use_nodes = True; n, l = m.node_tree.nodes, m.node_tree.links; n.clear(); out, mix, fr, tr, gl, ad = (n.new('ShaderNode' + k) for k in ('OutputMaterial', 'MixShader', 'Fresnel', 'BsdfTransparent', 'BsdfGlossy', 'Math'))
    fr.inputs['IOR'].default_value = ior; tr.inputs['Color'].default_value = (*tint, 1); gl.inputs['Roughness'].default_value = rough; ad.operation = 'ADD'; ad.use_clamp = True; ad.inputs[1].default_value = more
    l.new(fr.outputs[0], ad.inputs[0]); l.new(ad.outputs[0], mix.inputs[0]); l.new(tr.outputs[0], mix.inputs[1]); l.new(gl.outputs[0], mix.inputs[2]); l.new(mix.outputs[0], out.inputs['Surface']); return m


def along_y(o, y, z, x=0.0):                                    # a turned part laid down on the panel: what was its height now runs up the screen
    o.rotation_euler = (-math.pi / 2, 0, 0); o.location = (x, y, z); return o


def glowing(T, gl, power=1.0):                                  # a face that shines by itself: red, and hotter where it is brighter
    b = T.n['Principled BSDF']; lp = T.n.new('ShaderNodeCombineColor'); put_in(T.t, gl * 1.05, lp.inputs[0]); put_in(T.t, gl * gl * .050, lp.inputs[1]); put_in(T.t, gl * gl * .014, lp.inputs[2]); T.into(Base_Color=(.001, .001, .001), Roughness=.6); T.t.links.new(lp.outputs[0], b.inputs['Emission Color']); b.inputs['Emission Strength'].default_value = power; return T.m


def unlit():                                                    # nothing but what shines by itself, as the numbers say
    sc = fresh(); plain(); w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[1].default_value = 0; return sc


def overhead(power=2.6, fill=.34):                              # light from straight above and from everywhere: for what turns under it, so that nothing gives the turning away
    sc = fresh(); sc.view_settings.look = 'AgX - Very High Contrast'; w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = (.78, .90, 1, 1); w.node_tree.nodes['Background'].inputs[1].default_value = fill
    d = bpy.data.lights.new('sun', 'SUN'); d.energy = power; d.angle = math.radians(30); d.color = COLD; o = bpy.data.objects.new('sun', d); bpy.context.collection.objects.link(o); return sc


def turned(pts, a, cx=0.0, cy=0.0):                              # points turned by `a` round nothing, then moved
    c, s = math.cos(a), math.sin(a); return [(cx + x * c - y * s, cy + x * s + y * c) for x, y in pts]


# ================================================================== a valve: one for every head. It lies in a bay, its base at the bottom; valve_lit is its heater alone. 44 by 112, the picture 56 by 124
def valve(out):
    night(1.0, .15, 1.4); W, H, Z, Y0 = 44, 112, 13.0, -50.0; ir = iron('i', paint=(.050, .052, .053), bare=(.5, .5, .5), wear=1.1, rust=.34, reach=1.4); ch = chrome('c', v=.52, rough=.15, dirt=.8, rust=.12); base = mat('bake', (.012, .011, .010), 0, .36, grain=.15, scale=1.2, coat=.35, coat_rough=.28)
    slab('lip', outline(W, H, 9), [(0, 0), (0, 2.4), (.6, 3.2), (1.6, 3.0), (2.4, .3)], ir, cap=False); slab('bay', outline(W - 3, H - 3, 8), [(0, 0), (0, .2)], mat('bed', (.004, .004, .0042), 0, .5, grain=.2), smooth=False)
    along_y(lathe('socket', [(.001, 0), (9.4, 0), (10.4, 1.0), (10.4, 11.5), (9.6, 12.6), (9.6, 13.4), (11.3, 14.0), (11.3, 16.6), (10.0, 17.4), (.001, 17.4)], base, 96), Y0, Z); along_y(lathe('band', [(10.5, 3.0), (11.0, 3.4), (11.0, 8.0), (10.5, 8.4)], ch, 96, cap=False), Y0, Z)
    for sx in (-1, 1): slab('lug', outline(7.5, 9.5, 1.6, cx=sx * 16.6, cy=Y0 + 5.7), [(0, 0), (0, 3.6), (.6, 4.4)], ir, smooth=False); screw_(sx * 16.6, Y0 + 5.7, 4.2, 2.1, ch, sx * 40 + 20)
    G = [(9.8, 16.5), (11.4, 19.5), (12.0, 24), (12.0, 78), (11.3, 84.5), (9.2, 90.5), (6.0, 94.6), (3.2, 96.4), (2.0, 97.4), (1.7, 100.2), (1.0, 101.6), (.001, 102)]; along_y(lathe('glass', G, glass_(), 128, cap=False), Y0, Z)
    mica = mat('mica', (.34, .30, .24), 0, .42, grain=.2, scale=2)
    for z in (29.4, 73.4): along_y(lathe('mica', [(.001, 0), (10.7, 0), (10.7, .7), (.001, .7)], mica, 64), Y0 + z, Z)
    grey = mat('plate', (.060, .061, .066), 1, .50, grain=.22, scale=1.6)
    for sx in (-1, 1):
        slab('anode', outline(5.2, 42, .9, cx=sx * 5.3, cy=Y0 + 51.7), [(0, Z - 6.4), (0, Z + 5.9), (.6, Z + 6.5)], grey, smooth=False)
        for k in range(4): slab('rib', outline(5.9, 1.3, .4, cx=sx * 5.3, cy=Y0 + 36 + k * 10.5), [(0, Z + 6.0), (0, Z + 7.0), (.3, Z + 7.3)], grey, smooth=False)
        along_y(lathe('post', [(.5, 0), (.5, 54)], ch, 12), Y0 + 24, Z, sx * 9.3); along_y(lathe('grid', [(.32, 0), (.32, 45)], ch, 8), Y0 + 29.6, Z + 1.5, sx * 2.0)
    heat = mat('heat', (.52, .50, .47), 0, .65, emit=(1, .20, .045), power=0); along_y(lathe('cathode', [(1.15, 0), (1.15, 45)], heat, 24), Y0 + 29.5, Z)
    along_y(lathe('getter', [(10.8, 80), (10.3, 85), (8.5, 90), (5.5, 94), (3.0, 95.7)], chrome('g', v=.40, rough=.07, dirt=.30, rust=0, beaten=.1), 96, cap=False), Y0, Z); along_y(lathe('halo', [(5.0, 77.3), (5.6, 76.9), (6.2, 77.3), (5.6, 77.7)], ch, 48, cap=False), Y0, Z)
    shot(out, 'valve', W + 12, H + 12, 4); plain(); only((heat, 34.0)); shot(out, 'valve_lit', W + 12, H + 12, 4, normals=False, shade=False)


# ================================================================== the reel: the bar, turning. reel is its housing, 152 across with a window of 120; reel_face glows behind; reel_wheel turns; reel_hub is the cap in its middle
def reel(out):
    night(1.0, .22, 2.0); lathe('tyre', [(61.5, 0), (61.5, 4.5), (62.6, 8.6), (65.4, 10.6), (69, 11), (72.4, 9.6), (74.6, 5.6), (75.2, 0)], iron('t', paint=(.022, .023, .024), bare=(.42, .42, .42), wear=.95, rust=.42), 300, cap=False); lathe('lip', [(60.2, 0), (60.2, 5.6), (61.0, 7.2), (62.4, 7.0), (63.0, 5.2)], chrome('l', v=.6, rough=.12, dirt=.7), 300, cap=False); ch = chrome('c', v=.50, rough=.15, dirt=.9, rust=.14, beaten=.3); sm = chrome('s', v=.5, rough=.2)
    for i in range(4):                                          # four claws hold it down
        a = math.radians(45 + 90 * i); c, s = math.cos(a), math.sin(a); slab('claw', turned([(-9.5, -6.5), (7, -6.5), (11.5, -3), (11.5, 3), (7, 6.5), (-9.5, 6.5), (-12.5, 3.4), (-12.5, -3.4)], a, 69.5 * c, 69.5 * s), [(0, 0), (0, 12.6), (.8, 13.8), (2.0, 14.2)], ch, smooth=False); screw_(72.5 * c, 72.5 * s, 14.2, 2.7, sm, i * 53, 1)
    for i in range(8): a = math.radians(22.5 + 45 * i + (0 if i % 2 else 0)); screw_(68.6 * math.cos(a), 68.6 * math.sin(a), 10.6, 1.9, sm, i * 37, 0)
    shot(out, 'reel', 168, 168, 3)
    unlit(); hot, red, dimr = lit('h', (1, .135, .048), 2.3), lit('r', (1, .032, .010), 1.5), lit('d', (1, .018, .006), .40); m = bpy.data.materials.new('back'); T = Tree(m); rr = (T.x * T.x + T.y * T.y) ** .5; cloud = (T.noise(.035, 8, .62, seed=5) - .5) * 5 + .5; fine = (T.noise(.2, 6, .7, seed=6) - .5) * 5 + .5
    gl = ((rr - 50).abs() / 13).step(1, 0) * .85 + ((rr - 30) / 34).abs().step(1, 0) * .30 + .03; gl = gl * (cloud * .60 + fine * .26 + .16).sat() ** 1.2; glowing(T, gl, 1.0); slab('f', outline(124, 124, 62, 64), [(0, 0), (0, .1)], m, smooth=False)
    for i in range(16):                                         # sixteen steps, the first at the top, going round with the clock
        a = math.radians(90 - 22.5 * i); big = i % 4 == 0; r0 = 47.5 if big else 52; bar(r0 * math.cos(a), r0 * math.sin(a), 57 * math.cos(a), 57 * math.sin(a), 2.1 if big else 1.0, hot if big else red)
        if big: write_(str(i // 4 + 1), 10.5, 40 * math.cos(a), 40 * math.sin(a), hot, shear=.12)
    arc(0, 0, 57.6, 58.5, 0, 360, red, n=180); arc(0, 0, 26.6, 27.2, 0, 360, dimr, n=120); shot(out, 'reel_face', 124, 124, 3, 0, 0, 64, normals=False, shade=False)
    overhead(); w = iron('w', paint=(.030, .031, .032), bare=(.40, .41, .42), wear=.75, rust=.16, scratch=.7, reach=1.4); lathe('rim', [(52.4, 0), (52.4, 2.2), (53.1, 3.0), (57.3, 3.0), (58.0, 2.2), (58.0, 0)], w, 200, cap=False); lathe('hubplate', [(.001, 0), (21.5, 0), (21.5, 2.6), (20.6, 3.5), (.001, 3.5)], w, 120)
    for k in range(3):
        a = math.radians(90 + 120 * k); slab('spoke', turned([(19, -8.6), (53.4, -6.2), (53.4, 6.2), (19, 8.6)], a), [(0, 0), (0, 2.3), (.6, 2.95)], w, smooth=False)
        for q in (-1, 1): b = a + q * math.radians(60); lathe('hole', [(.001, 3.4), (2.6, 3.4), (2.6, 3.62), (.001, 3.62)], pit(), 24, loc=(14.5 * math.cos(b), 14.5 * math.sin(b), 0))
    slab('mark', turned([(26, -1.5), (51, -1.1), (51, 1.1), (26, 1.5)], math.radians(90)), [(0, 2.95), (0, 3.12)], mat('paint', (.72, .68, .60), 0, .5, grain=.15), smooth=False); shot(out, 'reel_wheel', 124, 124, 3, normals=False, shade=False)
    night(1.0, .22, 1.2); k = chrome('k', v=.62, rough=.11, dirt=.6, rust=.06, beaten=.2); lathe('collar', [(14.2, 0), (14.2, 3.0), (13.2, 4.2), (11.6, 4.4)], iron('i', paint=(.02, .021, .022), wear=.9, rust=.3), 96, cap=False); lathe('cap', [(12, 2), (12, 5.2), (11.2, 7.4), (8.6, 9.4), (4.6, 10.6), (.001, 11)], k, 96); slab('hx', [(4.2 * math.cos(q * math.pi / 3 + .4), 4.2 * math.sin(q * math.pi / 3 + .4)) for q in range(6)], [(0, 10.4), (0, 12.6), (.5, 13.2)], chrome('s', v=.44, rough=.2, dirt=.8, rust=.2), smooth=False); shot(out, 'reel_hub', 40, 40, 4)


# ================================================================== the lever: a plate of 60 by 150 with a slot, and lever_0 to lever_6: the arm from up to down, alone, with the shadow it throws on the plate
def lever(out):
    W, H = 60, 150; night(1.0, .2, 1.6); ir = iron('i', paint=(.045, .047, .048), bare=(.45, .46, .46), wear=1.0, rust=.60, rim=(W, H, 0, 0), reach=4.0); ch = chrome('c', v=.55, rough=.14, dirt=.8, rust=.12); body = closed(slab('b', cutr(W, H, 7), [(0, 0), (0, 3.0), (.5, 3.8), (1.4, 4.2)], ir, smooth=False))
    carve(body, [closed(slab('cut', outline(14, 92, 7), [(0, -1), (0, 6)], pit()))]); slab('bed', outline(15, 93, 7), [(0, -.3), (0, .1)], pit(), smooth=False); slab('lip', outline(14, 92, 7), [(-2.6, 4.0), (-2.6, 5.2), (-1.6, 6.0), (-.4, 5.8), (.3, 4.6), (.6, 1.0)], ch, cap=False)
    for x, y in ((-22.5, 67.5), (22.5, 67.5), (-22.5, -67.5), (22.5, -67.5)): screw_(x, y, 4.2, 2.7, ch, x * 3 + y)
    lathe('socket', [(7.0, 4.0), (7.0, 5.6), (6.2, 6.6), (5.0, 6.2), (4.7, 4.6)], ch, 64, loc=(0, 60.5, 0), cap=False); lathe('dark', [(.001, 4.3), (4.8, 4.3)], pit(), 32, loc=(0, 60.5, 0))
    for s in (-1, 1):                                           # ribs either side of the slot, to guard it
        slab('rib', outline(3.2, 84, 1.4, cx=s * 13.6), [(0, 4.0), (0, 6.2), (.8, 7.2)], ir, smooth=False)
    shot(out, 'lever', W + 16, H + 16, 4); [setattr(o, 'hide_render', True) for o in bpy.data.objects if o.type == 'MESH']
    L, R = 44.0, 9.2; grip = mat('grip', (.36, .012, .007), 0, .20, coat=1, coat_rough=.05, grain=.06, scale=2); rod = lathe('rod', [(2.5, 0), (2.5, L - 12), (3.6, L - 11), (3.6, L - 8.4), (2.9, L - 7.6)], ch, 48); ball = lathe('ball', [(.001, L - R)] + [(R * math.sin(t), L - R * math.cos(t)) for t in [math.pi * i / 28 for i in range(1, 28)]] + [(.001, L + R)], grip, 96); ring_ = lathe('ring', [(3.2, L - 8.2), (4.6, L - 7.8), (4.6, L - 6.4), (3.2, L - 6.0)], ch, 48, cap=False)
    for i in range(7):
        t = math.radians(36 - 12 * i)
        for o in (rod, ball, ring_): o.rotation_euler = (-t, 0, 0); o.location = (0, 0, -4)
        shot(out, f'lever_{i}', W + 16, H + 16, 4, floor=4.2, normals=False)


# ================================================================== the scope: a round tube in a ring, 108 across with a window of 88. What it shows is drawn live
def scope(out):
    night(1.0, .22, 1.6); lathe('tyre', [(45.5, 0), (45.5, 4), (46.4, 7.6), (48.6, 9.2), (51, 9.4), (53, 8), (54, 4.6), (54.4, 0)], iron('t', paint=(.024, .025, .026), bare=(.42, .42, .42), wear=.95, rust=.40), 240, cap=False); lathe('lip', [(44.2, 0), (44.2, 5.0), (45.0, 6.4), (46.2, 6.2), (46.8, 4.6)], chrome('l', v=.6, rough=.12, dirt=.7), 240, cap=False); sm = chrome('s', v=.5, rough=.2)
    for i in range(6): a = math.radians(30 + 60 * i); screw_(50.2 * math.cos(a), 50.2 * math.sin(a), 9.2, 2.0, sm, i * 47, 1)
    shot(out, 'scope', 120, 120, 4)


# ================================================================== the key wheel: twelve lamps round a display, 116 across. The lamps, the names and the key are drawn live
def wheel(out):
    night(1.0, .22, 1.6); ir = iron('i', paint=(.030, .031, .032), bare=(.45, .46, .46), wear=.95, rust=.44, reach=3.0); ch = chrome('c', v=.55, rough=.14, dirt=.8, rust=.10)
    lathe('disc', [(58, 0), (58, 3.4), (57.2, 4.6), (55.6, 5.0), (51.4, 5.0), (50.6, 4.2), (50.2, 3.2), (33.6, 3.2), (33.2, 4.2), (32.4, 4.8), (27.6, 4.8), (26.8, 4.2), (26.4, 2.6)], ir, 48 * 8, cap=False, teeth=48, depth=1.1, zone=lambda r, z: r > 57.5); lathe('lip', [(25.4, 0), (25.4, 4.6), (26.0, 5.8), (27.0, 5.6), (27.4, 4.4)], ch, 200, cap=False)
    for i in range(12):
        a = math.radians(90 - 30 * i); x, y = 42 * math.cos(a), 42 * math.sin(a); lathe('socket', [(6.0, 3.0), (6.0, 4.8), (5.3, 5.6), (4.5, 5.3), (4.3, 4.2)], ch, 48, loc=(x, y, 0), cap=False); lathe('dark', [(.001, 3.4), (4.4, 3.4)], pit(), 24, loc=(x, y, 0))
    shot(out, 'wheel', 128, 128, 4)


# ================================================================== the thermometer: how hard the ceiling is at work. A glass tube with a bulb, in clasps on a plate of 52 by 164; thermo_lit is what stands in it, full
def thermo(out):
    night(1.0, .18, 1.6); W, H, X, Y0 = 52, 164, -9.0, -68.0; ir = iron('i', paint=(.045, .047, .048), bare=(.45, .46, .46), wear=1.0, rust=.58, rim=(W, H, 0, 0), reach=4.0); ch = chrome('c', v=.55, rough=.14, dirt=.8, rust=.12); body = closed(slab('b', cutr(W, H, 6), [(0, 0), (0, 2.6), (.5, 3.3), (1.3, 3.6)], ir, smooth=False))
    carve(body, [closed(slab('cut', outline(15, 146, 7.5, cx=X), [(0, -1), (0, 5)], pit()))]); slab('bed', outline(16, 147, 7.5, cx=X), [(0, -.3), (0, .1)], pit(), smooth=False); slab('lip', outline(15, 146, 7.5, cx=X), [(-2.2, 3.4), (-2.2, 4.4), (-1.4, 5.1), (-.4, 4.9), (.3, 3.9), (.5, 1.0)], ch, cap=False)
    bulb = lambda r, n=14: [(r * math.sin(t), 7 - r * math.cos(t)) for t in [.2 + (2.45 - .2) * i / n for i in range(n + 1)]]
    along_y(lathe('tube', [(.001, 0)] + bulb(7) + [(4.2, 14.5), (4.2, 128)] + [(4.2 * math.cos(a), 128 + 4.2 * math.sin(a)) for a in (.3, .6, .9, 1.2, 1.45)] + [(.001, 132.2)], glass_(), 64, cap=False), Y0, 7.4, X)
    l = mat('blood', (.10, .003, .0015), 0, .25, emit=(1, .045, .012), power=0); along_y(lathe('col', [(.001, 1.2)] + bulb(5.6)[1:] + [(2.3, 14.5), (2.3, 129.5), (.001, 130.4)], l, 48), Y0, 7.4, X)
    for y in (-42, 6, 54): slab('clasp', outline(21, 4.4, 1.0, cx=X, cy=y), [(0, 0), (0, 12.2), (.6, 12.9)], ir, smooth=False)
    for k in range(13):                                         # a mark for every dB from 0 to 12, cut into the plate: 0 stands 22 above the foot of the tube, 12 stands 128 above it
        y = Y0 + 22 + k * 106 / 12; n = 7.0 if k % 3 == 0 else 3.6; slab('tick', outline(n, .8, .3, cx=X + 11.0 + n / 2, cy=y), [(0, 3.3), (0, 3.75)], pit(), smooth=False)
    for x, y in ((20, 76), (20, -76), (-20, -76), (-20, 76)): screw_(x, y, 3.6, 2.2, ch, x * 5 + y)
    shot(out, 'thermo', W + 12, H + 12, 4); plain(); only((l, 3.0)); shot(out, 'thermo_lit', W + 12, H + 12, 4, normals=False, shade=False)


if __name__ == '__main__':
    import time
    a = sys.argv[sys.argv.index('--') + 1:]; out = a[0].rstrip('/') + '/'; os.makedirs(out, exist_ok=True)
    for n in a[1:]: t = time.time(); globals()[n](out); print('made', n, round(time.time() - t, 1), flush=True)
