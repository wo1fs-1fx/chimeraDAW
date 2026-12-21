# The workshop the interface's parts are made in: materials, lights, a camera that looks straight down, and how a picture is taken.
# One Blender unit is one point on the screen, so a part is modelled at the size it is drawn.
import bpy, bmesh, math, os, sys
from mathutils import Vector, Matrix

ICE, VIOLET, AMBER = (0.28, 0.66, 0.87), (0.42, 0.30, 0.95), (0.78, 0.42, 0.10)          # linear


def fresh():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    c = bpy.context.preferences.addons['cycles'].preferences
    c.compute_device_type = 'METAL'
    c.get_devices()
    for d in c.devices:
        d.use = d.type == 'METAL'
    sc.cycles.device = 'GPU'
    sc.cycles.samples = 160
    sc.cycles.use_denoising = True
    sc.cycles.max_bounces = 8
    sc.render.film_transparent = True
    sc.view_settings.view_transform = 'AgX'
    sc.view_settings.look = 'AgX - Medium High Contrast'
    sc.render.image_settings.file_format = 'PNG'
    sc.render.image_settings.color_mode = 'RGBA'
    sc.render.image_settings.color_depth = '8'
    return sc


# ------------------------------------------------------------------ light: a dark room with long strips in it, so metal has something to show
def room(strength=1.0, key=1.0):
    w = bpy.data.worlds.new('Room')
    bpy.context.scene.world = w
    w.use_nodes = True
    n, l = w.node_tree.nodes, w.node_tree.links
    n.clear()
    out = n.new('ShaderNodeOutputWorld')
    bg = n.new('ShaderNodeBackground')
    tc = n.new('ShaderNodeTexCoord')
    sep = n.new('ShaderNodeSeparateXYZ')
    l.new(tc.outputs['Generated'], sep.inputs[0])
    total = None

    def strip(axis, at, wide, soft, col, power, other=None, oat=0, owide=9):
        nonlocal total
        # a soft box: bright where the direction is within `wide` of `at`
        def band(a, c, wd, sf):
            s = n.new('ShaderNodeMath'); s.operation = 'SUBTRACT'; l.new(sep.outputs[a], s.inputs[0]); s.inputs[1].default_value = c
            b = n.new('ShaderNodeMath'); b.operation = 'ABSOLUTE'; l.new(s.outputs[0], b.inputs[0])
            m = n.new('ShaderNodeMapRange'); m.interpolation_type = 'SMOOTHERSTEP'; l.new(b.outputs[0], m.inputs[0])
            m.inputs[1].default_value = wd; m.inputs[2].default_value = wd + sf; m.inputs[3].default_value = 1; m.inputs[4].default_value = 0
            return m.outputs[0]
        v = band(axis, at, wide, soft)
        if other is not None:
            m = n.new('ShaderNodeMath'); m.operation = 'MULTIPLY'; l.new(v, m.inputs[0]); l.new(band(other, oat, owide, soft), m.inputs[1]); v = m.outputs[0]
        mx = n.new('ShaderNodeVectorMath'); mx.operation = 'SCALE'; mx.inputs[0].default_value = [c * power for c in col]; l.new(v, mx.inputs['Scale'])
        if total is None:
            total = mx.outputs[0]
        else:
            ad = n.new('ShaderNodeVectorMath'); ad.operation = 'ADD'; l.new(total, ad.inputs[0]); l.new(mx.outputs[0], ad.inputs[1]); total = ad.outputs[0]
    up = 'Z'
    strip('Y', .55, .10, .14, (1, 1, 1.02), 5.2 * key, 'X', -.1, .62)           # the key: a long box above and behind
    strip('Y', -.62, .05, .10, ICE, 3.4, 'X', .15, .55)                          # ice from the front
    strip('X', -.80, .05, .10, (1, 1, 1), 1.6, 'Y', .1, .35)                     # a thin one on the left
    strip('X', .82, .05, .12, VIOLET, 2.2, 'Y', 0, .40)                          # violet from the right
    strip('Z', 1, .06, .30, (.80, .88, 1), .55)                                  # a little of the ceiling
    ad = n.new('ShaderNodeVectorMath'); ad.operation = 'ADD'; l.new(total, ad.inputs[0]); ad.inputs[1].default_value = (.035, .040, .046)
    l.new(ad.outputs[0], bg.inputs[0])
    bg.inputs[1].default_value = strength
    l.new(bg.outputs[0], out.inputs[0])


def lamp(loc, size, power, col=(1, 1, 1), to=(0, 0, 0), size_y=None):
    d = bpy.data.lights.new('lamp', 'AREA'); d.size = size; d.energy = power; d.color = col
    if size_y: d.shape = 'RECTANGLE'; d.size_y = size_y
    o = bpy.data.objects.new('lamp', d); bpy.context.collection.objects.link(o)
    o.location = loc; o.rotation_euler = (Vector(to) - Vector(loc)).to_track_quat('-Z', 'Y').to_euler()
    return o


# ------------------------------------------------------------------ what things are made of
def mat(name, color=(.02, .022, .025), metal=0.0, rough=.4, film=0.0, film_ior=1.4, aniso=0.0, aniso_rot=0.0, radial=False, scratch=0.0, grain=0.0, emit=None, power=0.0, coat=0.0, coat_rough=.08, trans=0.0, ior=1.45, bump=0.0, scale=1.0):
    m = bpy.data.materials.new(name); m.use_nodes = True
    n, l = m.node_tree.nodes, m.node_tree.links
    b = n['Principled BSDF']
    b.inputs['Base Color'].default_value = (*color, 1); b.inputs['Metallic'].default_value = metal; b.inputs['Roughness'].default_value = rough
    b.inputs['Thin Film Thickness'].default_value = film; b.inputs['Thin Film IOR'].default_value = film_ior
    b.inputs['Anisotropic'].default_value = aniso; b.inputs['Anisotropic Rotation'].default_value = aniso_rot
    b.inputs['Coat Weight'].default_value = coat; b.inputs['Coat Roughness'].default_value = coat_rough
    b.inputs['Transmission Weight'].default_value = trans; b.inputs['IOR'].default_value = ior
    if emit:
        b.inputs['Emission Color'].default_value = (*emit, 1); b.inputs['Emission Strength'].default_value = power
    if radial:
        t = n.new('ShaderNodeTangent'); t.direction_type = 'RADIAL'; t.axis = 'Z'; l.new(t.outputs[0], b.inputs['Tangent'])
    if grain or scratch:
        tc = n.new('ShaderNodeTexCoord'); mp = n.new('ShaderNodeMapping'); l.new(tc.outputs['Object'], mp.inputs[0])
        mp.inputs['Scale'].default_value = (.06 * scale, 2.4 * scale, .06 * scale) if scratch else (scale, scale, scale)
        z = n.new('ShaderNodeTexNoise'); z.inputs['Scale'].default_value = 1.0 if scratch else .9; z.inputs['Detail'].default_value = 8; z.inputs['Roughness'].default_value = .7; l.new(mp.outputs[0], z.inputs[0])
        r = n.new('ShaderNodeMapRange'); l.new(z.outputs[0], r.inputs[0]); r.inputs[1].default_value = .3; r.inputs[2].default_value = .7; k = scratch or grain; r.inputs[3].default_value = max(.02, rough - k); r.inputs[4].default_value = min(1, rough + k); l.new(r.outputs[0], b.inputs['Roughness'])
        if bump:
            bp = n.new('ShaderNodeBump'); bp.inputs['Strength'].default_value = bump; bp.inputs['Distance'].default_value = .05; l.new(z.outputs[0], bp.inputs['Height']); l.new(bp.outputs[0], b.inputs['Normal'])
    return m


# ------------------------------------------------------------------ shapes
def put(me, name, m=None, smooth=True, loc=(0, 0, 0)):
    o = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(o); o.location = loc
    if m: me.materials.append(m)
    if smooth:
        for p in me.polygons: p.use_smooth = True
    return o


def outline(w, h, r, seg=12, cx=0, cy=0):
    r = min(r, w / 2, h / 2); o = []
    for qx, qy, a0 in ((1, 1, 0), (-1, 1, 90), (-1, -1, 180), (1, -1, 270)):
        for i in range(seg + 1):
            a = math.radians(a0 + 90 * i / seg); o.append((cx + qx * (w / 2 - r) + r * math.cos(a), cy + qy * (h / 2 - r) + r * math.sin(a)))
    return o


# A slab with a rounded outline whose edge follows `prof`: [(inset, height), ...] from the bottom up
def slab(name, pts, prof, m, loc=(0, 0, 0), cap=True, smooth=True, apex=None):           # apex: rises to a point this high instead of a flat top, like a cut stone
    bm = bmesh.new(); n = len(pts); rings = []
    def inset(k):                                             # along the corner normals
        o = []
        for i in range(n):
            a, b, c = Vector(pts[i - 1]), Vector(pts[i]), Vector(pts[(i + 1) % n]); d1, d2 = (b - a), (c - b)
            if d1.length < 1e-6: d1 = b - Vector(pts[i - 2])
            if d2.length < 1e-6: d2 = Vector(pts[(i + 2) % n]) - b
            t = (d1.normalized() + d2.normalized()); t = t.normalized() if t.length > 1e-6 else d1.normalized(); nn = Vector((t.y, -t.x)); o.append(b - nn * k)
        return o
    for k, z in prof: rings.append([bm.verts.new((p.x, p.y, z)) for p in inset(k)])
    for a, b in zip(rings, rings[1:]):
        for i in range(n): bm.faces.new((a[i], a[(i + 1) % n], b[(i + 1) % n], b[i]))
    if apex is not None:
        top = bm.verts.new((sum(p[0] for p in pts) / n, sum(p[1] for p in pts) / n, apex)); last = rings[-1]; cap = False
        for i in range(n): bm.faces.new((last[i], last[(i + 1) % n], top))
    if cap: bm.faces.new(rings[-1])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces); me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    o = put(me, name, m, smooth, loc)
    if smooth:
        me.polygons[-1].use_smooth = False if cap else True
    return o


def bevel(r, z0, z1, seg=6):                                 # a rounded upper edge for slab(): up the side, round the corner, flat
    return [(0, z0)] + [(r - r * math.cos(math.radians(90 * i / seg)), z1 - r + r * math.sin(math.radians(90 * i / seg))) for i in range(seg + 1)]


def lathe(name, prof, m, seg=96, loc=(0, 0, 0), teeth=0, depth=0.0, phase=0.0, zone=None, cap=True):      # prof: [(radius, z)]. teeth: ribs round the outside, where zone(radius, z) says so
    bm = bmesh.new(); rings = []
    for r, z in prof:
        ring = []
        for i in range(seg):
            a = 2 * math.pi * i / seg; k = 0
            if teeth and (zone is None or zone(r, z)): k = depth * (.5 + .5 * math.cos(teeth * (a - phase))) ** 2.2             # round lands, narrow flutes
            ring.append(bm.verts.new(((r - k) * math.cos(a), (r - k) * math.sin(a), z)))
        rings.append(ring)
    for a, b in zip(rings, rings[1:]):
        for i in range(seg): bm.faces.new((a[i], a[(i + 1) % seg], b[(i + 1) % seg], b[i]))
    if cap and prof[-1][0] > 1e-4: bm.faces.new(rings[-1])
    if cap and prof[0][0] > 1e-4: bm.faces.new(list(reversed(rings[0])))
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free(); return put(me, name, m, True, loc)


def catcher(size, z=0):
    me = bpy.data.meshes.new('floor'); me.from_pydata([(-size, -size, z), (size, -size, z), (size, size, z), (-size, size, z)], [], [(0, 1, 2, 3)]); o = put(me, 'floor', None, False); o.is_shadow_catcher = True; return o


# ------------------------------------------------------------------ the picture
def camera(w, h, px, cx=0, cy=0, z=400):                     # w by h points, px pixels a point
    sc = bpy.context.scene; d = bpy.data.cameras.new('cam'); d.type = 'ORTHO'; d.ortho_scale = max(w, h); d.clip_end = 2000; o = bpy.data.objects.new('cam', d); bpy.context.collection.objects.link(o); o.location = (cx, cy, z); sc.camera = o
    sc.render.resolution_x = round(w * px); sc.render.resolution_y = round(h * px); sc.render.resolution_percentage = 100; return o


def plain(on=True):                                            # lights and data as they are, without the film look
    v = bpy.context.scene.view_settings; v.view_transform = 'Standard' if on else 'AgX'; v.look = 'None' if on else 'AgX - Medium High Contrast'


def shoot(path, samples=None):
    sc = bpy.context.scene
    if samples: sc.cycles.samples = samples
    sc.render.filepath = path; bpy.ops.render.render(write_still=True); return path
