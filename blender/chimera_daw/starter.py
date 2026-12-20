"""The starter scene: the Chimera mark in dark chrome inside a ring of spectrum. Drums drive the top stone, bass the left one,
music the right one. All of it is built here, in a scene of its own; the open one is not touched."""
import math

import bmesh
import bpy
from mathutils import Vector

from . import control, react
from .channels import BANDS

SCENE = 'Chimera Stage'
ICE, WHITE, VIOLET = (.292, .658, .855), (.82, .93, 1.0), (.30, .22, .80)           # ICE is #93d4ee
SIZE, MIDDLE, PEN, HIGH = .006, (499.5, 440), 66.5, 2.85                             # metres to a unit of the mark, its middle, its pen, how high it hangs
STONES = (('Top', ((387.5, 212.5), (611.5, 212.5), (499.5, 406.5)), (0, 1)),          # name, corners (y down), which way it jumps
          ('Left', ((172.5, 444.5), (172.5, 668.5), (366.5, 556.5)), (-.95, -.32)),
          ('Right', ((826.5, 444.5), (826.5, 668.5), (632.5, 556.5)), (.95, -.32)))
PARTS = {'Top': ('max(kick, 0.7 * snare, 0.3 * drums)', ('kick', 'snare', 'drums')), 'Left': ('bass', ('bass',)),
         'Right': ('max(synth, vocals, other)', ('synth', 'vocals', 'other'))}


def build():
    """-> the new scene. It carries the empty with the channels, so whatever drives that drives this."""
    sc = bpy.data.scenes.new(SCENE)
    stage = bpy.data.collections.new(SCENE)
    sc.collection.children.link(stage)
    empty = control.ensure(sc)

    def put(name, data, parent=None, at=(0, 0, 0)):
        o = bpy.data.objects.new(name, data)
        stage.objects.link(o)
        o.parent, o.location = parent, at
        return o

    def follow(owner, path, expression, channels, index=-1):
        react.drive(owner, path, index, expression, channels, empty)

    table = put('Turntable', None)
    table.empty_display_size = .5
    follow(table, 'rotation_euler', 'radians(360 * beat / 64)', ('beat',), 2)                        # once in sixteen bars
    mark = put('Chimera Mark', None, table, (0, 0, HIGH))
    mark.empty_display_size = .5
    follow(mark, 'rotation_euler', '0.32 * sin(beat * 6.283185 / 32)', ('beat',), 2)                 # it looks around a little on its own

    chrome = _chrome()
    for name, corners, way in STONES:
        line, middle = _outline(corners)
        stone = put('Stone ' + name, _stone('Stone ' + name, line, chrome), mark, (middle[0], 0, middle[1]))
        neon = _glow('Glow ' + name, ICE)
        put('Glow ' + name, _tube('Glow ' + name, line, .12, .021, neon), stone)
        how, what = PARTS[name]
        follow(stone, 'delta_scale', '1 + 0.16 * ' + how, what)
        for axis, far in ((0, way[0]), (2, way[1])):
            if far:
                follow(stone, 'delta_location', '%g * %s' % (.34 * far, how), what, axis)
        follow(neon.node_tree, 'nodes["Glow"].inputs["Strength"].default_value', '1.1 + 6 * ' + how, what)

    _spectrum(put, follow)
    floor = bpy.data.meshes.new('Floor')
    floor.from_pydata([(-60, -60, 0), (60, -60, 0), (60, 60, 0), (-60, 60, 0)], [], [(0, 1, 2, 3)])
    floor.materials.append(_floor())
    put('Floor', floor)
    wave = _glow('Glow Wave', ICE)
    ring = put('Wave', _tube('Wave', [(math.cos(a), math.sin(a)) for a in (math.tau * i / 160 for i in range(160))], 0, .012, wave, flat=True), None, (0, 0, .012))
    for i in (0, 1):
        follow(ring, 'delta_scale', '1.2 + 10 * (1 - bar_pulse)', ('bar_pulse',), i)                 # a ring runs out over the floor on every first beat
    follow(wave.node_tree, 'nodes["Glow"].inputs["Strength"].default_value', '9 * bar_pulse', ('bar_pulse',))

    _lights(put, follow, table, [o for o in stage.objects if o.name.startswith('Stone')])
    cam = bpy.data.cameras.new('Camera')
    cam.lens, cam.clip_end = 45, 200
    eye = put('Camera', cam, table, (0, -14.2, 1.7))
    eye.rotation_euler = (Vector((0, 0, HIGH + .05)) - eye.location).to_track_quat('-Z', 'Y').to_euler()
    sc.camera = eye
    sc.world = _world()
    _picture(sc)
    return sc


# ---------------------------------------------------------------------- shapes
def _outline(corners, round_=10):
    """A triangle drawn with a round pen: its edge as points around its own middle, counter-clockwise, in metres, z up."""
    p = [((x - MIDDLE[0]) * SIZE, (MIDDLE[1] - y) * SIZE) for x, y in corners]
    middle = (sum(x for x, _ in p) / 3, sum(y for _, y in p) / 3)
    p = [Vector((x - middle[0], y - middle[1])) for x, y in p]
    if sum(a.x * b.y - b.x * a.y for a, b in zip(p, p[1:] + p[:1])) < 0:
        p.reverse()
    out = []
    for i in range(3):
        a, b, c = p[i - 1], p[i], p[(i + 1) % 3]
        u, w = (b - a).normalized(), (c - b).normalized()
        lo, hi = math.atan2(-u.x, u.y), math.atan2(-w.x, w.y)
        hi += math.tau if hi < lo else 0
        for k in range(round_ + 1):
            t = lo + (hi - lo) * k / round_
            out.append((b.x + PEN * SIZE * math.cos(t), b.y + PEN * SIZE * math.sin(t)))
    return out, middle


def _grown(line, by):
    """The outline moved outward along its corners."""
    n, out = len(line), []
    for i in range(n):
        a, b, c = (Vector(line[j % n]) for j in (i - 1, i, i + 1))
        t = (b - a).normalized() + (c - b).normalized()
        t = t.normalized() if t.length > 1e-6 else (b - a).normalized()
        out.append((b.x + t.y * by, b.y - t.x * by))
    return out


def _stone(name, line, material):
    """Cut like a stone: a side, a rounded edge, and three faces that meet in a point, in front and behind."""
    bm = bmesh.new()
    rim = ((.0, .17), (-.012, .215), (-.036, .25), (-.075, .27))                       # how far in, how far forward
    rings = [(g, -d) for g, d in reversed(rim)] + [(g, d) for g, d in rim]
    rows = [[bm.verts.new((x, y, z)) for x, z in _grown(line, g)] for g, y in rings]
    n = len(line)
    for a, b in zip(rows, rows[1:]):
        for i in range(n):
            bm.faces.new((a[i], a[(i + 1) % n], b[(i + 1) % n], b[i]))
    for row, y in ((rows[0], -.50), (rows[-1], .50)):
        tip = bm.verts.new((0, y, 0))
        for i in range(n):
            bm.faces.new((row[i], row[(i + 1) % n], tip))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    for f in bm.faces:
        f.smooth = True
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    me.set_sharp_from_angle(angle=math.radians(34))
    me.materials.append(material)
    return me


def _tube(name, line, out, thick, material, flat=False, sides=8):
    """A neon tube along an outline, `out` outside it. flat: lying on the floor."""
    line = _grown(line, out)
    n, verts, faces = len(line), [], []
    for i in range(n):
        a, b, c = (Vector(line[j % n]) for j in (i - 1, i, i + 1))
        t = ((b - a).normalized() + (c - b).normalized()).normalized()
        for k in range(sides):
            r, h = thick * math.cos(math.tau * k / sides), thick * math.sin(math.tau * k / sides)
            x, z = b.x + t.y * r, b.y - t.x * r
            verts.append((x, z, h) if flat else (x, h, z))
            faces.append((i * sides + k, i * sides + (k + 1) % sides, (i + 1) % n * sides + (k + 1) % sides, (i + 1) % n * sides + k))
    me = bpy.data.meshes.new(name)
    me.from_pydata(verts, [], faces)
    me.shade_smooth()
    me.materials.append(material)
    return me


# ---------------------------------------------------------------------- the ring of spectrum
def _spectrum(put, follow):
    """128 bars in a ring, the sixteen bands going up and down around it eight times."""
    g = bpy.data.node_groups.new('Chimera Spectrum', 'GeometryNodeTree')
    g.is_modifier = True
    socket = g.interface.new_socket
    socket('Geometry', in_out='OUTPUT', socket_type='NodeSocketGeometry')
    bands = [socket('Band %d' % (i + 1), in_out='INPUT', socket_type='NodeSocketFloat') for i in range(16)]
    sizes = {}
    for name, value in (('Radius', 17.0), ('Height', 8.5), ('Width', .24)):
        sizes[name] = s = socket(name, in_out='INPUT', socket_type='NodeSocketFloat')
        s.default_value, s.min_value = value, 0.0
    made = socket('Material', in_out='INPUT', socket_type='NodeSocketMaterial')
    made.default_value = _bars()
    n, link = g.nodes, g.links.new

    def node(kind, at, sets=(), **inputs):
        x = n.new(kind)
        x.location = (at[0] * 190, at[1] * 190)
        for k, v in sets:
            setattr(x, k, v)
        for k, v in inputs.items():
            s = x.inputs[int(k[1:])] if k[0] == '_' and k[1:].isdigit() else x.inputs[k.replace('_', ' ')]
            if hasattr(v, 'links') or hasattr(v, 'is_output'):
                link(v, s)
            else:
                s.default_value = v
        return x

    def maths(at, how, a, b=0.0):
        return node('ShaderNodeMath', at, (('operation', how),), _0=a, _1=b).outputs[0]
    given, index = node('NodeGroupInput', (0, 0)), node('GeometryNodeInputIndex', (0, 3)).outputs[0]
    band = maths((2, 3), 'PINGPONG', maths((1, 3), 'ADD', index, .5), 16)                       # .5 1.5 .. 15.5 15.5 .. .5
    pick = node('GeometryNodeIndexSwitch', (3, 1), (('data_type', 'FLOAT'),))
    while len(pick.index_switch_items) < 16:
        pick.index_switch_items.new()
    link(node('FunctionNodeFloatToInt', (2, 2), (('rounding_mode', 'FLOOR'),), _0=band).outputs[0], pick.inputs['Index'])
    for i in range(16):
        link(given.outputs['Band %d' % (i + 1)], pick.inputs[i + 1])
    level = pick.outputs[0]
    tall = maths((5, 2), 'ADD', maths((4, 2), 'MULTIPLY', level, given.outputs['Height']), .10)
    size = node('ShaderNodeCombineXYZ', (6, 2), X=1.0, Y=1.0, Z=tall).outputs[0]
    turn = node('ShaderNodeCombineXYZ', (5, 3), Z=maths((4, 3), 'MULTIPLY', index, math.tau / 128)).outputs[0]
    ring = node('GeometryNodeMeshCircle', (4, 0), Vertices=128, Radius=given.outputs['Radius'])
    wide = given.outputs['Width']
    cube = node('GeometryNodeMeshCube', (4, -1), Size=node('ShaderNodeCombineXYZ', (3, -1), X=wide, Y=wide, Z=1.0).outputs[0])
    stand = node('GeometryNodeTransform', (5, -1), Geometry=cube.outputs[0], Translation=(0, 0, .5))
    bars = node('GeometryNodeInstanceOnPoints', (7, 1), Points=ring.outputs[0], Instance=stand.outputs[0], Rotation=turn, Scale=size)
    told = node('GeometryNodeStoreNamedAttribute', (8, 1), (('data_type', 'FLOAT'), ('domain', 'INSTANCE')), Geometry=bars.outputs[0], Name='level', Value=level)
    link(node('GeometryNodeSetMaterial', (9, 1), Geometry=told.outputs[0], Material=given.outputs['Material']).outputs[0], node('NodeGroupOutput', (10, 1)).inputs[0])

    o = put('Spectrum', bpy.data.meshes.new('Spectrum'))
    m = o.modifiers.new('Chimera Spectrum', 'NODES')
    m.node_group = g
    for c, s in zip(BANDS, bands):
        follow(o, 'modifiers["%s"].properties.inputs.%s.value' % (m.name, s.identifier), c, (c,))


# ---------------------------------------------------------------------- what things are made of
def _nodes(m, keep=()):
    n = m.node_tree.nodes
    for x in list(n):
        if x.type not in keep:
            n.remove(x)
    return n, m.node_tree.links.new


def _chrome():
    m = bpy.data.materials.new('Dark Chrome')
    b = next(x for x in m.node_tree.nodes if x.type == 'BSDF_PRINCIPLED')
    for k, v in (('Metallic', 1.0), ('Roughness', .14), ('Coat Weight', .10), ('Coat Roughness', .04)):
        b.inputs[k].default_value = v
    n, link = m.node_tree.nodes, m.node_tree.links.new
    edge, film = n.new('ShaderNodeLayerWeight'), n.new('ShaderNodeValToRGB')         # a thin film of colour: more of it the more it turns away
    edge.inputs['Blend'].default_value = .42
    ramp = film.color_ramp.elements
    ramp[0].color, ramp[1].color = (.13, .175, .20, 1), (.80, .88, .95, 1)
    for at, colour in ((.45, (.09, .23, .31, 1)), (.74, (.30, .22, .62, 1))):
        ramp.new(at).color = colour
    link(edge.outputs['Facing'], film.inputs[0])
    link(film.outputs[0], b.inputs['Base Color'])
    return m


def _glow(name, colour):
    m = bpy.data.materials.new(name)
    n, link = _nodes(m, ('OUTPUT_MATERIAL',))
    e = n.new('ShaderNodeEmission')
    e.name = e.label = 'Glow'
    e.inputs['Color'].default_value = (*colour, 1)
    e.inputs['Strength'].default_value = 2.0
    link(e.outputs[0], n['Material Output'].inputs[0])
    return m


def _bars():
    """Brighter the louder its band is, and towards the top."""
    m = bpy.data.materials.new('Spectrum Bars')
    n, link = _nodes(m, ('OUTPUT_MATERIAL',))
    level = n.new('ShaderNodeAttribute')
    level.attribute_type, level.attribute_name = 'INSTANCER', 'level'
    where = n.new('ShaderNodeTexCoord')
    split = n.new('ShaderNodeSeparateXYZ')
    link(where.outputs['Generated'], split.inputs[0])
    up = n.new('ShaderNodeMath')
    up.operation = 'POWER'
    up.inputs[1].default_value = 2.2
    link(split.outputs['Z'], up.inputs[0])
    rise = n.new('ShaderNodeMapRange')
    rise.inputs['To Min'].default_value, rise.inputs['To Max'].default_value = .10, 1.0
    link(up.outputs[0], rise.inputs['Value'])
    loud = n.new('ShaderNodeMapRange')
    loud.inputs['To Min'].default_value, loud.inputs['To Max'].default_value = .5, 5.0
    link(level.outputs['Fac'], loud.inputs['Value'])
    power = n.new('ShaderNodeMath')
    power.operation = 'MULTIPLY'
    link(rise.outputs[0], power.inputs[0])
    link(loud.outputs[0], power.inputs[1])
    colour = n.new('ShaderNodeValToRGB')
    colour.color_ramp.elements[0].color, colour.color_ramp.elements[1].color = (.006, .075, .30, 1), (.20, .56, .86, 1)
    link(split.outputs['Z'], colour.inputs[0])
    e = n.new('ShaderNodeEmission')
    link(colour.outputs[0], e.inputs['Color'])
    link(power.outputs[0], e.inputs['Strength'])
    link(e.outputs[0], n['Material Output'].inputs[0])
    return m


def _floor():
    """Black and polished, with fine rings cut into it."""
    m = bpy.data.materials.new('Stage Floor')
    n, link = m.node_tree.nodes, m.node_tree.links.new
    b = next(x for x in n if x.type == 'BSDF_PRINCIPLED')
    b.inputs['Base Color'].default_value, b.inputs['Specular IOR Level'].default_value = (.006, .008, .011, 1), .7
    where, far = n.new('ShaderNodeTexCoord'), n.new('ShaderNodeVectorMath')
    far.operation = 'LENGTH'
    link(where.outputs['Object'], far.inputs[0])
    cut = n.new('ShaderNodeMath')
    cut.operation = 'PINGPONG'
    cut.inputs[1].default_value = .5
    link(far.outputs['Value'], cut.inputs[0])
    edge = n.new('ShaderNodeMapRange')
    edge.interpolation_type = 'SMOOTHSTEP'
    for k, v in (('From Min', .0), ('From Max', .035), ('To Min', .55), ('To Max', .16)):
        edge.inputs[k].default_value = v
    link(cut.outputs[0], edge.inputs['Value'])
    link(edge.outputs[0], b.inputs['Roughness'])
    return m


# ---------------------------------------------------------------------- light and the picture
def _lights(put, follow, table, stones):
    only = bpy.data.collections.new('Lit by the Lamps')                  # the polished floor would show the lamps as slabs of light
    for o in stones:
        only.objects.link(o)

    def lamp(name, at, to, size, power, colour, long=None):
        d = bpy.data.lights.new(name, 'AREA')
        d.size, d.energy, d.color = size, power, colour
        if long:
            d.shape, d.size_y = 'RECTANGLE', long
        o = put(name, d, table, at)
        o.rotation_euler = (Vector(to) - Vector(at)).to_track_quat('-Z', 'Y').to_euler()
        o.light_linking.receiver_collection = only
        return d
    middle = (0, 0, HIGH)
    lamp('Key', (-4.5, -6.5, 8.5), middle, 5.5, 520, WHITE, 1.4)
    ice = lamp('Ice', (6.5, 4.5, 5.5), middle, 1.2, 900, ICE, 5)
    lamp('Edge', (-7, 4, 2.2), middle, 1.0, 520, VIOLET, 4.5)
    under = lamp('Kick Light', (0, -2.2, .25), (0, 0, HIGH), 3.2, 40, ICE, .8)
    follow(ice, 'energy', '500 + 1400 * bass', ('bass',))
    follow(under, 'energy', '15 + 320 * kick', ('kick',))


def _world():
    """A dark room with long soft lights in it, so the chrome has something to show. The camera sees only the dark."""
    w = bpy.data.worlds.new('Chimera Room')
    n, link = _nodes(w, ('OUTPUT_WORLD',))
    where, split = n.new('ShaderNodeTexCoord'), n.new('ShaderNodeSeparateXYZ')
    link(where.outputs['Generated'], split.inputs[0])

    def near(axis, at, wide, soft):
        d, a, r = n.new('ShaderNodeMath'), n.new('ShaderNodeMath'), n.new('ShaderNodeMapRange')
        d.operation, a.operation, r.interpolation_type = 'SUBTRACT', 'ABSOLUTE', 'SMOOTHSTEP'
        link(split.outputs[axis], d.inputs[0])
        d.inputs[1].default_value = at
        link(d.outputs[0], a.inputs[0])
        link(a.outputs[0], r.inputs['Value'])
        for k, v in (('From Min', wide), ('From Max', wide + soft), ('To Min', 1.0), ('To Max', 0.0)):
            r.inputs[k].default_value = v
        return r.outputs[0]
    total = None
    # high up or below the horizon: what is near it would lie on the polished floor as a slab of light
    for a, b, colour, power in ((('Y', -.45, .06, .10), ('Z', .66, .07, .10), WHITE, 3.2), (('Y', .62, .07, .10), ('Z', .60, .06, .10), ICE, 2.4),
                                (('X', -.76, .05, .10), ('Z', .55, .05, .08), WHITE, 1.8), (('X', .76, .05, .10), ('Z', .55, .05, .08), ICE, 2.4),
                                (('Z', -.34, .03, .08), ('Y', -.60, .50, .20), VIOLET, .9), (('Z', -.62, .04, .08), ('X', 0, .55, .20), ICE, .9),
                                (('Z', .95, .10, .42), ('X', 0, 1.0, .1), (.55, .72, .85), .42)):
        both, lit = n.new('ShaderNodeMath'), n.new('ShaderNodeVectorMath')
        both.operation, lit.operation = 'MULTIPLY', 'SCALE'
        link(near(*a), both.inputs[0])
        link(near(*b), both.inputs[1])
        lit.inputs[0].default_value = [c * power for c in colour]
        link(both.outputs[0], lit.inputs['Scale'])
        if total is None:
            total = lit.outputs[0]
        else:
            add = n.new('ShaderNodeVectorMath')
            link(total, add.inputs[0])
            link(lit.outputs[0], add.inputs[1])
            total = add.outputs[0]
    room, dark, mix, ray = n.new('ShaderNodeBackground'), n.new('ShaderNodeBackground'), n.new('ShaderNodeMixShader'), n.new('ShaderNodeLightPath')
    low = n.new('ShaderNodeMapRange')
    low.interpolation_type = 'SMOOTHSTEP'
    for k, v in (('From Min', -.02), ('From Max', .38), ('To Min', 1.0), ('To Max', 0.0)):
        low.inputs[k].default_value = v
    link(split.outputs['Z'], low.inputs['Value'])
    air = n.new('ShaderNodeMix')
    air.data_type = 'RGBA'
    link(low.outputs[0], air.inputs['Factor'])
    air.inputs['A'].default_value, air.inputs['B'].default_value = (.0016, .0026, .0045, 1), (.0085, .021, .034, 1)          # a little light along the horizon
    link(air.outputs['Result'], dark.inputs['Color'])
    add = n.new('ShaderNodeVectorMath')
    link(total, add.inputs[0])
    link(air.outputs['Result'], add.inputs[1])
    link(add.outputs[0], room.inputs['Color'])
    link(ray.outputs['Is Camera Ray'], mix.inputs[0])
    link(room.outputs[0], mix.inputs[1])
    link(dark.outputs[0], mix.inputs[2])
    link(mix.outputs[0], next(x for x in n if x.type == 'OUTPUT_WORLD').inputs[0])
    return w


def _picture(sc):
    r, e = sc.render, sc.eevee
    r.engine = 'BLENDER_EEVEE'
    r.resolution_x, r.resolution_y, r.fps, r.fps_base = 1920, 1080, 60, 1.0
    e.taa_render_samples, e.taa_samples = 32, 8
    e.use_raytracing, e.ray_tracing_method = True, 'SCREEN'
    e.ray_tracing_options.resolution_scale = '2'
    sc.view_settings.view_transform = 'AgX'
    sc.view_settings.look = 'AgX - Medium High Contrast'
    g = bpy.data.node_groups.new('Chimera Bloom', 'CompositorNodeTree')
    g.interface.new_socket('Image', in_out='OUTPUT', socket_type='NodeSocketColor')
    layer, bloom, out = g.nodes.new('CompositorNodeRLayers'), g.nodes.new('CompositorNodeGlare'), g.nodes.new('NodeGroupOutput')
    layer.scene = sc
    for k, v in (('Type', 'Bloom'), ('Quality', 'Medium'), ('Threshold', 1.0), ('Strength', .55), ('Size', .55)):
        bloom.inputs[k].default_value = v
    layer.location, bloom.location, out.location = (-300, 0), (0, 0), (250, 0)
    g.links.new(layer.outputs['Image'], bloom.inputs['Image'])
    g.links.new(bloom.outputs['Image'], out.inputs['Image'])
    sc.compositing_node_group = g
    r.use_compositing = True
