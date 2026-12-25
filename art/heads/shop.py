# The workshop for the series of heads: full figures in the round (not reliefs), carved as distance fields with the tools of art/beasts.py and
# made of what art/rust.py makes the rest of the interface of. X is right, Y is up, Z comes towards you. A head is about 150 units high.
import os, sys, math, random, time
ART = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, ART)
from rust import *
import numpy as np
import beasts as B
import gothic as G

V3 = lambda *v: np.array(v, float)
F4 = np.float32
MAKE = {}


def piece(f): MAKE[f.__name__] = f; return f


# ------------------------------------------------------------------ carving in the round
def skin(f, lo, hi, vox, slab=16):
    import openvdb
    S = slab; lo, hi = np.asarray(lo, float), np.asarray(hi, float); nb = np.maximum(np.ceil((hi - lo) / (vox * S)), 1).astype(int); I = np.stack(np.meshgrid(*[np.arange(k) for k in nb], indexing='ij'), -1).reshape(-1, 3)
    mid = lo + (I * S + (S - 1) / 2) * vox; c = B.measure(f, mid, 40.0); R = (S - 1) / 2 * vox * math.sqrt(3); live = np.abs(c) < 1.8 * R + 2.0
    D = np.repeat(np.repeat(np.repeat(np.where(c > 0, F4(9), F4(-9)).reshape(nb), S, 0), S, 1), S, 2); g = np.stack(np.meshgrid(*[np.arange(S)] * 3, indexing='ij'), -1).reshape(-1, 3) * vox
    def one(j): i = I[j] * S; P = (lo + i * vox + g).astype(F4); D[i[0]:i[0] + S, i[1]:i[1] + S, i[2]:i[2] + S] = np.broadcast_to(f(B.At(P[:, 0], P[:, 1], P[:, 2], mid[j], R)), (S ** 3,)).reshape(S, S, S)
    list(B.POOL.map(one, np.nonzero(live)[0], chunksize=4)); g = openvdb.FloatGrid(9.0); g.copyFromArray(np.clip(D, -9, 9)); V, Q = g.convertToQuads(0.0); V = V.astype(float) * vox + lo; Q = Q.astype(np.int64)
    F = np.concatenate([Q[:, [0, 1, 2]], Q[:, [0, 2, 3]]]); V, F = B.tidy(V, F); return (V, F) if B.volume(V, F, f) > 0 else (V, F[:, ::-1])


QUICK = [1.0]                                                       # drafts are carved more coarsely


def carve(name, f, lo, hi, m, vox=.6, least=60, times=2, loc=(0, 0, 0)):
    t = time.time(); V, F = skin(f, lo, hi, vox * QUICK[0]); V = B.settle(f, V, times)
    n = B.islands(F, len(V)); c = np.bincount(n[F[:, 0]], minlength=len(V)); F = F[c[n[F[:, 0]]] >= least]; V, F = B.tidy(V, F)
    me = bpy.data.meshes.new(name); me.from_pydata(V.tolist(), [], F.tolist()); o = put(me, name, m, True, loc); print(f'carved {name}: {len(F)} faces in {time.time() - t:.1f} s', flush=True); return o


def solid(p, name, m, crease=40): return G.part(p, name, m, crease)


# ------------------------------------------------------------------ shapes that come back again and again
oval = lambda k=.9: (lambda u, v, t, r: B.oval(u, v, r, r * k))
blade = lambda w=1.5, h=.5, e=.15: (lambda u, v, t, r: B.lens(u, v, r * w, r * h, e))
spine_ = lambda w=1.4, h=.8, e=.15: (lambda u, v, t, r: B.ridge(u, v, r * w, r * h, e))


class Pile:                                                         # many worms that melt together: only the near ones are asked
    def __init__(s, k=2.0): s.w, s.k = [], k
    def __call__(s, p, k=None):
        d = B.FAR; k = k or s.k
        for w, sec in s.w: e = w(p, sec); d = e if d is B.FAR else (d if e is B.FAR else B.smin(d, e, k))
        return d
    def worm(s, pts, rad, sec=None, up=(0, 0, 1), n=30): s.w.append((B.Worm([tuple(q) for q in pts], list(rad), up=up, n=n), sec)); return s
    def spike(s, a, way, long, r, bend=(0, 0, 0), sec=None, up=(0, 0, 1), tip=.12):          # from a towards way, bending by `bend` at its end
        a = V3(*a); d = B.unit(V3(*way)); q = V3(*bend); s.worm([a - d * r * .6, a + d * long * .35 + q * .10, a + d * long * .7 + q * .42, a + d * long + q], [r * 1.1, r * .84, r * .46, tip], sec, up, 26); return s


def tooth(w, h, d, e=.8, point=0.0):                                # one tooth, its root at y = 0 and its edge at -h. point: how much it comes to a tip
    def f(p):
        q = p.to((0, -h * .42, 0)); g = B.egg(q, w, h * .92, d); return B.smax(g, B.brick(q, w * 1.02, h * .60, d * 1.1, e), 1.1) if not point else g
    return f


def fang(a, b, r, bow=(0, 0, 0), up=(0, 0, 1)):                       # a long tooth from a to b
    a, b, q = V3(*a), V3(*b), V3(*bow); d = b - a; return B.Worm([tuple(a - d * .12), tuple(a + d * .33 + q * .8), tuple(a + d * .68 + q), tuple(b)], [r * .92, r, r * .62, .14], up=up, n=26)


def union(d, *l):                                                 # l: (shape, k)
    for e, k in l: d = B.smin(d, e, k)
    return d


def globe(name, at, r, m, seg=64): bpy.ops.mesh.primitive_uv_sphere_add(segments=seg, ring_count=seg // 2, radius=r, location=at); o = bpy.context.active_object; o.name = name; o.data.materials.append(m); [setattr(p, 'use_smooth', True) for p in o.data.polygons]; return o


# ------------------------------------------------------------------ what they are made of
def glowing(name, seen=1.25, cast=7.0, col=RED):
    m = bpy.data.materials.new(name); m.use_nodes = True; n, l = m.node_tree.nodes, m.node_tree.links; n.clear(); o, e, p, r = (n.new('ShaderNode' + k) for k in ('OutputMaterial', 'Emission', 'LightPath', 'MapRange')); e.inputs[0].default_value = (*col, 1); r.inputs[3].default_value = cast; r.inputs[4].default_value = seen; l.new(p.outputs['Is Camera Ray'], r.inputs[0]); l.new(r.outputs[0], e.inputs[1]); l.new(e.outputs[0], o.inputs[0]); return m


def mats():
    return dict(chrome=chrome('Chrome', v=.60, rough=.11, dirt=.9, rust=.08, pits=.6, beaten=.40), dark=chrome('Dark Chrome', v=.40, rough=.18, dirt=1.0, rust=.14, pits=1.0, beaten=.55), black=chrome('Black Chrome', v=.16, rough=.15, dirt=.8, rust=.05, pits=.6, beaten=.40),
                mirror=chrome('Mirror', v=.78, rough=.045, dirt=.55, rust=.0, pits=.15, beaten=.10), iron=chrome('Old Iron', v=.24, rough=.34, dirt=1.0, rust=.42, pits=1.0, beaten=.8), satin=chrome('Satin', v=.50, rough=.27, dirt=1.0, rust=.12, pits=1.0, beaten=.65), red=glowing('Red Light', 1.5, 8.0), ember=glowing('Ember', .75, 3.4), pit=pit('Nothing'))


# ------------------------------------------------------------------ the photographer: one light for all of them, one camera, from the front or from the side
def stage(px=900, high=190, turn=0.0, tilt=0.0, at=(0, 0, 0), samples=64, rim=1.0, lean=0.0):          # the camera goes round, and all the light goes with it
    sc = bpy.context.scene; d = bpy.data.cameras.get('cam') or bpy.data.cameras.new('cam'); d.lens = 85; d.clip_end = 6000; o = bpy.data.objects.get('cam')
    if not o:
        o = bpy.data.objects.new('cam', d); bpy.context.collection.objects.link(o); R = high * 1.0
        for x, y, z, w, p, c in ((-1.5, .5, -1.25, .5, 100000, COLD), (1.6, .8, -1.1, .45, 75000, (.80, .92, 1)), (1.1, -.9, -1.2, .7, 26000, RED), (0, 1.9, -.9, .7, 60000, COLD)): lamp((x * R, y * R, z * R), w * R, p * rim * (R / 150) ** 2, c)
        e = bpy.data.objects.new('light', None); bpy.context.collection.objects.link(e)
        for l in [q for q in bpy.data.objects if q.type == 'LIGHT']: l.parent = e
        t = sc.world.node_tree; tc = next(n for n in t.nodes if n.type == 'TEX_COORD'); sp = next(n for n in t.nodes if n.type == 'SEPXYZ'); r = t.nodes.new('ShaderNodeVectorRotate'); r.name = 'turn'; r.rotation_type = 'Y_AXIS'; t.links.new(tc.outputs['Generated'], r.inputs['Vector']); t.links.new(r.outputs[0], sp.inputs[0])
    sc.camera = o; a, b = math.radians(turn), math.radians(tilt); z = Vector((math.sin(a) * math.cos(b), math.sin(b), math.cos(a) * math.cos(b))); x = Vector((0, 1, 0)).cross(z).normalized(); y = z.cross(x); at = Vector(at); c_, s_ = math.cos(math.radians(-lean)), math.sin(math.radians(-lean)); x, y = x * c_ + y * s_, y * c_ - x * s_
    m = Matrix((x, y, z)).transposed().to_4x4(); m.translation = at + z * high * 85 / 36 * 1.02; o.matrix_world = m; e = bpy.data.objects['light']; e.rotation_euler = (0, a, 0); e.location = at; sc.world.node_tree.nodes['turn'].inputs['Angle'].default_value = -a
    sc.render.resolution_x = sc.render.resolution_y = px; sc.render.resolution_percentage = 100; sc.cycles.samples = samples; return o


def shoot_(path): sc = bpy.context.scene; sc.render.filepath = path; bpy.ops.render.render(write_still=True); print('made', os.path.basename(path), flush=True)
