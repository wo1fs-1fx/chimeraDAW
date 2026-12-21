# What the interface is made of: blackened steel that has been outside for twenty years, cream paint coming off it, dirty chrome, and red light.
# Every material here is worked out from noise, the edges and the corners of whatever it is put on. Nothing is a photograph.
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *

RED, HOT, COLD = (1.0, .030, .008), (1.0, .16, .05), (.80, .95, 1.0)                 # linear: the light of the lamps, the middle of it, and the one cold light from above


# ------------------------------------------------------------------ sums with the sockets of a node tree, so a material reads like a formula
class X:
    def __init__(s, t, k): s.t, s.k = t, k
    def _n(s, op, *a, clamp=False):
        n = s.t.nodes.new('ShaderNodeMath'); n.operation = op; n.use_clamp = clamp
        for i, v in enumerate((s, *a)): put_in(s.t, v, n.inputs[i])
        return X(s.t, n.outputs[0])
    def __add__(s, o): return s._n('ADD', o)
    __radd__ = __add__
    def __sub__(s, o): return s._n('SUBTRACT', o)
    def __rsub__(s, o): return (s * -1)._n('ADD', o)
    def __mul__(s, o): return s._n('MULTIPLY', o)
    __rmul__ = __mul__
    def __truediv__(s, o): return s._n('DIVIDE', o)
    def __pow__(s, o): return s._n('POWER', o)
    def abs(s): return s._n('ABSOLUTE')
    def sin(s): return s._n('SINE')
    def cos(s): return s._n('COSINE')
    def lo(s, o): return s._n('MINIMUM', o)
    def hi(s, o): return s._n('MAXIMUM', o)
    def sat(s): return s._n('ADD', 0.0, clamp=True)
    def step(s, a, b):                                          # smoothly from 0 at a to 1 at b
        n = s.t.nodes.new('ShaderNodeMapRange'); n.interpolation_type = 'SMOOTHSTEP'; put_in(s.t, s, n.inputs[0])
        for i, v in enumerate((a, b, 0.0, 1.0)): put_in(s.t, v, n.inputs[i + 1])
        return X(s.t, n.outputs[0])


def put_in(t, v, sock):
    if isinstance(v, X): t.links.new(v.k, sock)
    elif hasattr(sock, 'default_value'): sock.default_value = v if not (isinstance(v, (tuple, list)) and len(v) == 3 and len(sock.default_value) == 4) else (*v, 1)


class Tree:                                                     # N: a whole period, if what it makes has to repeat after so many points without a seam
    def __init__(s, m, N=None, seed=0.0, at=(0, 0, 0)):
        s.m = m; m.use_nodes = True; s.t = m.node_tree; s.N = N; s.seed = seed; s.n = s.t.nodes; g = s.n.new('ShaderNodeNewGeometry'); s.geo = g; q = s.n.new('ShaderNodeSeparateXYZ'); s.t.links.new(g.outputs['Position'], q.inputs[0]); s.x, s.y, s.z = (X(s.t, q.outputs[i]) - at[i] for i in range(3))
    def vec(s, x, y, z):
        c = s.n.new('ShaderNodeCombineXYZ')
        for i, v in enumerate((x, y, z)): put_in(s.t, v, c.inputs[i])
        return X(s.t, c.outputs[0])
    def at(s, sx, sy, turn=0.0, seed=0.0):                          # where in the noise this spot is: (vector, w). With a period, the plane is rolled up in four dimensions, where it closes without a stretch
        if s.N:
            p, q = min(((p, q) for p in range(0, 6) for q in range(-5, 6) if (p, q) != (0, 0)), key=lambda v: abs(math.atan2(v[1], v[0]) - turn) * 12 + math.hypot(*v) * .10); r = math.hypot(p, q); k = 2 * math.pi / s.N; a, b = (s.x * p + s.y * q) * k, (s.y * p - s.x * q) * k; rx, ry = s.N / (2 * math.pi) * sx / r, s.N / (2 * math.pi) * sy / r
            return s.vec(a.cos() * rx + seed * 7.1, a.sin() * rx + seed * 3.3, b.cos() * ry + seed * 5.7), b.sin() * ry + s.seed + seed
        c, d = math.cos(turn), math.sin(turn); u, v = s.x * c + s.y * d, s.y * c - s.x * d; return s.vec(u * sx, v * sy, s.z * min(sx, sy)), s.seed + seed
    def noise(s, scale, detail=6, rough=.6, sy=None, turn=0.0, seed=0.0, lac=2.0, dist=0.0):
        v, w = s.at(scale, sy or scale, turn, seed); n = s.n.new('ShaderNodeTexNoise'); n.noise_dimensions = '4D'; n.inputs['Scale'].default_value = 1; n.inputs['Detail'].default_value = detail; n.inputs['Roughness'].default_value = rough; n.inputs['Lacunarity'].default_value = lac; n.inputs['Distortion'].default_value = dist; put_in(s.t, v, n.inputs['Vector']); put_in(s.t, w, n.inputs['W']); return X(s.t, n.outputs[0])
    def cells(s, scale, sy=None, turn=0.0, seed=0.0, feature='F1', out=0):
        v, w = s.at(scale, sy or scale, turn, seed); n = s.n.new('ShaderNodeTexVoronoi'); n.voronoi_dimensions = '4D'; n.feature = feature; n.inputs['Scale'].default_value = 1; put_in(s.t, v, n.inputs['Vector']); put_in(s.t, w, n.inputs['W']); return X(s.t, n.outputs[out])
    def edge(s, r=1.2, samples=6):                                 # 1 on an edge, 0 on a flat
        b = s.n.new('ShaderNodeBevel'); b.samples = samples; b.inputs[0].default_value = r; d = s.n.new('ShaderNodeVectorMath'); d.operation = 'DOT_PRODUCT'; s.t.links.new(b.outputs[0], d.inputs[0]); s.t.links.new(s.geo.outputs['True Normal'], d.inputs[1]); return (1 - X(s.t, d.outputs['Value'])).sat()
    def cave(s, r=8.0, samples=8):                                  # 1 in a corner, 0 in the open
        a = s.n.new('ShaderNodeAmbientOcclusion'); a.samples = samples; a.inputs['Distance'].default_value = r; return (1 - X(s.t, a.outputs['AO'])).sat()
    def mix(s, f, a, b):
        n = s.n.new('ShaderNodeMix'); n.data_type = 'RGBA'; put_in(s.t, f, n.inputs['Factor']); put_in(s.t, a, n.inputs['A'] if False else n.inputs[6]); put_in(s.t, b, n.inputs[7]); return X(s.t, n.outputs[2])
    def color(s, c): n = s.n.new('ShaderNodeRGB'); n.outputs[0].default_value = (*c, 1); return X(s.t, n.outputs[0])
    def bump(s, h, dist=1.0, strength=1.0):
        b = s.n.new('ShaderNodeBump'); b.inputs['Strength'].default_value = strength; b.inputs['Distance'].default_value = dist; put_in(s.t, h, b.inputs['Height']); return X(s.t, b.outputs[0])
    def into(s, **k):
        b = s.n['Principled BSDF']
        for a, v in k.items(): put_in(s.t, v, b.inputs[a.replace('_', ' ')])
        return s.m


# ------------------------------------------------------------------ paint on steel. wear: how far it has come off the edges. rust: how far that has got. dirt: what has settled in the corners
def iron(name='iron', paint=(.030, .033, .035), bare=(.34, .36, .37), rough=.46, wear=.5, rust=.30, dirt=.6, scratch=.5, N=None, seed=0.0, edges=True, at=(0, 0, 0), rusty=((.20, .058, .014), (.050, .015, .006)), relief=1.0, spots=.5, stain=.5, reach=3.2, rim=None):           # rim: (w, h, middle x, middle y) of a flat plate, so that wear knows how far its edge is. Otherwise it feels for edges itself
    m = bpy.data.materials.new(name); T = Tree(m, N, seed, at); U = lambda n, k=7.0: (n - .5) * k; big, mid, fine, dust = U(T.noise(.009, 3, .5, seed=1)), U(T.noise(.040, 8, .62, seed=2)), U(T.noise(.22, 7, .66, seed=3)), U(T.noise(1.3, 4, .7, seed=4)); zero = lambda: X(T.t, T.n.new('ShaderNodeValue').outputs[0])
    e, c = (T.edge(reach * 2.2).step(.0, .16), T.cave(9)) if edges else (zero(), zero())
    if rim: d = (rim[0] / 2 - (T.x - rim[2]).abs()).lo(rim[1] / 2 - (T.y - rim[3]).abs()); e = (1 - d / (reach * 2.6)).sat() ** 1.6
    if not edges: e.k.default_value = 0; c.k.default_value = 0
    hair = None                                                       # scuffs: bundles of hair-fine scratches, here and there
    for i, (tn, p, q) in enumerate(((.25, .012, 1.0), (-.6, .015, 1.3), (1.40, .017, 1.1))):
        r = (1 - (T.noise(p, 3, .5, sy=q, turn=tn, seed=10 + i, dist=.15) * 2 - 1).abs()) ** 70; r = r * (U(T.noise(.028, 4, .55, seed=20 + i)) + mid * .25).step(.42, .85); hair = r if hair is None else hair.hi(r)
    cut = None                                                        # and a few long deep ones
    for i, (tn, p, q) in enumerate(((.42, .0035, .075), (-.23, .0030, .085))):
        r = (1 - (T.noise(p, 1, .4, sy=q, turn=tn, seed=30 + i, dist=.35) * 2 - 1).abs()).step(.9925, .9975) * U(T.noise(.010, 2, .5, seed=40 + i)).step(.30, .55); cut = r if cut is None else cut.hi(r)
    hair, cut = hair * scratch * .55, cut * scratch
    flake = (e * 1.9 * wear + mid * .50 + fine * .62 + big * .20).step(.96, 1.02); speck = (T.cells(.34, seed=6, out=0).step(.34, .16) * (T.noise(.09, 5, .7, seed=7) + fine * .10).step(.60 - .10 * spots, .66 - .10 * spots)); crack = (fine * .8 + dust * .55 + mid * .35).step(1.22 - .25 * spots, 1.30 - .25 * spots)
    bared = flake.hi(cut).hi(crack).hi(hair)
    tone = T.mix((.46 + mid * .26 + dust * .16 + big * .16).sat(), tuple(v * .30 for v in paint), tuple(v * 1.55 for v in paint)); run = U(T.noise(.11, 5, .6, sy=.0065, seed=50)); tone = T.mix(((run * .5 + mid * .3).step(.05, .75) * stain).sat(), tone, tuple(v * .22 for v in paint))          # water has run down it
    soot = (c * 1.7 + (mid * .55 + big * .45 + fine * .12).step(.10, .70) * .55).sat() * dirt; tone = T.mix(soot, tone, tuple(v * .10 for v in paint)); col = T.mix(bared, tone, T.mix((fine * .3 + .6).sat(), tuple(v * .35 for v in bare), bare)); met = bared * .92; ro = rough + mid * .07 + dust * .05 - bared * .10 + soot * .22 + hair * .05
    h = dust * .020 + fine * .050 - flake * .34 - cut * .30 - hair * .10 - speck * .42 - crack * .16 + mid * .05
    if rust > 0:
        r0 = mid * .44 + fine * .42 + big * .34 + c * .9 + e * 1.15 + flake * .25 + run * .10; halo, crust = r0.step(1.30 - rust, 1.95 - rust), (r0 + dust * .10).step(1.62 - rust, 1.72 - rust); ore = T.mix((fine * .45 + dust * .25 + .45).sat(), *rusty[::-1]); col = T.mix(halo * .80, col, T.mix(.65, tone, tuple(v * .55 for v in rusty[0]))); col = T.mix(crust, col, ore); met = met * (1 - crust) * (1 - halo * .6); ro = ro + crust * .5 + halo * .16; h = h + crust * (fine * .30 + dust * .14 + .22)
    return T.into(Base_Color=col, Metallic=met.sat(), Roughness=ro.hi(.14).lo(1.0), Normal=T.bump(h, 1.15 * relief, 1.0))


def cream(name='cream', **k): return iron(name, **{**dict(paint=(.40, .375, .300), bare=(.12, .12, .115), rough=.58, wear=.70, rust=.62, dirt=.40, scratch=.8, stain=.65, rusty=((.27, .085, .018), (.070, .022, .008))), **k})


# dirty chrome: bright where hands and weather have polished it, black in the corners
def chrome(name='chrome', v=.62, rough=.10, dirt=.75, rust=.10, seed=0.0, pits=.5, tint=(.97, .99, 1.03), beaten=.35):
    m = bpy.data.materials.new(name); T = Tree(m, None, seed); mid, fine, dust, knock = T.noise(.08, 6, .62, seed=2), T.noise(.45, 6, .7, seed=3), T.noise(2.2, 3, .6, seed=4), T.noise(.13, 3, .5, seed=9); e, c = T.edge(1.0), T.cave(7, 12)
    soot = (c * 1.9 + (mid - .5) * 1.1 + (fine - .5) * .5).step(.42, 1.15) * dirt; ru = (c * 1.2 + (mid - .5) * 1.6 + (fine - .5) * 1.0).step(1.12 - rust, 1.42 - rust) if rust else None; pit = T.cells(.55, seed=5).step(.0, .16)
    col = T.mix((fine - .5) * .8 + .5, tuple(v * .72 * q for q in tint), tuple(v * q for q in tint)); col = T.mix(soot, col, (.010, .009, .009)); met = 1 - soot * .55; ro = rough + (mid - .5).abs() * .22 + (dust - .5) * .10 + soot * .45
    if ru is not None: col = T.mix(ru, col, T.mix((fine - .5) * 2 + .5, (.040, .012, .005), (.15, .042, .011))); met = met * (1 - ru); ro = ro + ru * .55
    return T.into(Base_Color=col, Metallic=met.sat(), Roughness=ro.hi(.04).lo(1.0), Normal=T.bump(knock * 2.6 * beaten + fine * .34 * beaten + dust * .03 + pit * .10 * pits, .8, .8))


def black(name='black', v=.010, rough=.30, coat=.0): return mat(name, (v, v * .99, v * 1.02), 0, rough, grain=.10, scale=.8, coat=coat, coat_rough=.12)
def rubber(name='rubber'): return mat(name, (.011, .011, .012), 0, .62, grain=.15, scale=1.4)
def pit(name='pit'): return mat(name, (.0012, .0012, .0013), 0, .8)
def lit(name='lit', col=RED, power=1.0): return mat(name, (0, 0, 0), 0, .5, emit=col, power=power)


# ------------------------------------------------------------------ the light: one cold window high above, a thinner one behind it, and darkness. red: what comes up from the lamps below
def night(key=1.0, red=0.0, reach=1.0, fill=1.0, side=1.0):
    sc = fresh(); sc.view_settings.look = 'AgX - Very High Contrast'; w = bpy.data.worlds.new('Night'); sc.world = w; w.use_nodes = True; n, l = w.node_tree.nodes, w.node_tree.links; n.clear(); out, bg, tc, sp = (n.new('ShaderNode' + k) for k in ('OutputWorld', 'Background', 'TexCoord', 'SeparateXYZ')); l.new(tc.outputs['Generated'], sp.inputs[0])
    def ramp(sock, stops):
        q = n.new('ShaderNodeMath'); q.operation = 'MULTIPLY_ADD'; l.new(sock, q.inputs[0]); q.inputs[1].default_value = q.inputs[2].default_value = .5; r = n.new('ShaderNodeValToRGB'); l.new(q.outputs[0], r.inputs[0]); e = r.color_ramp.elements; e[0].position, e[0].color = stops[0][0], (*stops[0][1], 1); e[1].position, e[1].color = stops[-1][0], (*stops[-1][1], 1)
        for p, c in stops[1:-1]: z = e.new(p); z.color = (*c, 1)
        return r.outputs[0]
    c = lambda v: (v * .84, v * .96, v); y = ramp(sp.outputs['Y'], [(0, (.10 * red, .003 * red, .001 * red)), (.14, (.55 * red, .018 * red, .005 * red)), (.26, (.10 * red, .004 * red, .002 * red)), (.46, c(.006 * fill)), (.60, c(.02 * fill)), (.655, c(.9 * key)), (.70, c(1.5 * key)), (.76, c(.30 * key)), (.86, c(.10 * key)), (1, c(.35 * key))]); x = ramp(sp.outputs['X'], [(0, c(.05 * side)), (.10, c(.0)), (.12, c(.7 * side)), (.16, c(.7 * side)), (.19, c(0)), (.84, c(0)), (.90, c(.25 * side)), (1, c(.02 * side))])
    a = n.new('ShaderNodeVectorMath'); a.operation = 'ADD'; l.new(y, a.inputs[0]); l.new(x, a.inputs[1]); mz = n.new('ShaderNodeMapRange'); mz.interpolation_type = 'SMOOTHSTEP'; l.new(sp.outputs['Z'], mz.inputs[0]); mz.inputs[1].default_value = -.45; mz.inputs[2].default_value = .12; mz.inputs[3].default_value = .02; mz.inputs[4].default_value = 1; sc_ = n.new('ShaderNodeVectorMath'); sc_.operation = 'SCALE'; l.new(a.outputs[0], sc_.inputs[0]); l.new(mz.outputs[0], sc_.inputs['Scale']); l.new(sc_.outputs[0], bg.inputs[0]); l.new(bg.outputs[0], out.inputs[0]); R = 100 * reach
    if key: lamp((-.9 * R, 2.3 * R, 1.5 * R), 1.3 * R, 520000 * key * reach ** 2, COLD); lamp((1.4 * R, 1.6 * R, .7 * R), .5 * R, 60000 * key * side * reach ** 2, (.80, .92, 1))
    if red: lamp((.3 * R, -2.2 * R, .45 * R), .9 * R, 90000 * red * reach ** 2, RED)
    return sc


def sunny(power=3.0, up=38, turn=-18, fill=.10):                    # the same light everywhere, for what has to repeat
    sc = fresh(); sc.view_settings.look = 'AgX - Very High Contrast'; w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = (.70, .88, 1, 1); w.node_tree.nodes['Background'].inputs[1].default_value = fill
    for p, u, t, c in ((power, up, turn, COLD), (power * .22, 22, 150, (.9, .95, 1))):
        d = bpy.data.lights.new('sun', 'SUN'); d.energy = p; d.angle = math.radians(14); d.color = c; o = bpy.data.objects.new('sun', d); bpy.context.collection.objects.link(o); a, b = math.radians(u), math.radians(90 - t); v = Vector((math.cos(a) * math.cos(b), math.cos(a) * math.sin(b), math.sin(a))); o.rotation_euler = v.to_track_quat('Z', 'Y').to_euler()
    return sc


# ------------------------------------------------------------------ a picture, and which way everything in it faces: name.png and name_n.png
def take(path, samples=128, normals=True):
    import numpy as np
    sc = bpy.context.scene; sc.cycles.samples = samples; vl = sc.view_layers[0]; sc.render.filepath = path; tmp = path[:-4] + '_raw'
    if normals:
        vl.use_pass_normal = True; g = bpy.data.node_groups.new('out', 'CompositorNodeTree'); sc.compositing_node_group = g; g.interface.new_socket('Image', in_out='OUTPUT', socket_type='NodeSocketColor'); r = g.nodes.new('CompositorNodeRLayers'); o = g.nodes.new('NodeGroupOutput'); g.links.new(r.outputs['Image'], o.inputs[0]); f = g.nodes.new('CompositorNodeOutputFile'); f.directory = os.path.dirname(path); f.file_name = os.path.basename(tmp); f.format.media_type = 'IMAGE'; f.format.file_format = 'OPEN_EXR'; f.format.color_depth = '32'; f.file_output_items.new('VECTOR', 'n'); g.links.new(r.outputs['Normal'], f.inputs[0])
    bpy.ops.render.render(write_still=True)
    if normals:
        import glob
        raw = sorted(glob.glob(tmp + '*.exr')); im = bpy.data.images.load(raw[-1]); im.colorspace_settings.name = 'Non-Color'; w, h = im.size; a = np.empty(w * h * 4, np.float32); im.pixels.foreach_get(a); a = a.reshape(h, w, 4)[..., :3]; L = np.linalg.norm(a, axis=2, keepdims=True); ok = L[..., 0] > .3; a = np.where(L > .3, a / np.maximum(L, 1e-6), (0, 0, 1)); o = np.ones((h, w, 4), np.float32); o[..., :3] = a * .5 + .5; o[..., 3] = ok; q = bpy.data.images.new('n', w, h, alpha=True, float_buffer=False); q.colorspace_settings.name = 'Non-Color'; q.alpha_mode = 'CHANNEL_PACKED'; q.pixels.foreach_set(o.ravel()); q.file_format = 'PNG'; q.filepath_raw = path[:-4] + '_n.png'; q.save()
        for p in raw: os.remove(p)
        bpy.data.images.remove(im); bpy.data.images.remove(q)
    return path
