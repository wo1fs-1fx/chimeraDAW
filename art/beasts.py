# The sculptures on the devices, and their knobs, pads and screws: modelled here from nothing, and written to one small file the page draws in real time.
#   /Applications/Blender.app/Contents/MacOS/Blender -b --factory-startup -P art/beasts.py -- web/art/gear.bin [--only goat,knob] [--look DIR]
# X is right, Y is up, Z comes towards you; everything stands on a plate at z = 0 and one unit is one point of the interface.
#
# The beasts are carved as distance fields (how far is this point from the metal?), because such shapes melt into each other smoothly and know exactly
# which way they face: that is what polish looks like. The field is meshed finely, thinned to a few thousand triangles, and laid back on the true surface.
# Horns, teeth, blades and everything turned on a lathe are built directly.
import os, sys, json, struct, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *
import numpy as np
from concurrent.futures import ThreadPoolExecutor

BLACK, CHROME, GUN, RUBBER, GLOSS, STEEL, LIGHT, VINYL, GLASS, SCALES = range(10)          # what a face is made of, as the page knows it
F4, FAR, REACH = np.float32, np.float32(1e3), 15.0                                          # REACH: further apart than this, two shapes don't feel each other
POOL = ThreadPoolExecutor(10)
A = lambda *v: np.array(v, float)
unit = lambda v: np.asarray(v, float) / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-12)


# ================================================================== lines
def cubic(t, Y, q):                                             # a natural cubic spline: no kinks, not even in how it bends, so light runs along it evenly
    t, Y = np.asarray(t, float), np.asarray(Y, float); n = len(t)
    if n == 2: return Y[0] + (Y[1] - Y[0]) * ((q - t[0]) / (t[1] - t[0])).reshape(-1, *[1] * (Y.ndim - 1))
    h = np.diff(t); M = np.eye(n); R = np.zeros_like(Y)
    for i in range(1, n - 1): M[i, i - 1:i + 2] = h[i - 1], 2 * (h[i - 1] + h[i]), h[i]; R[i] = 6 * ((Y[i + 1] - Y[i]) / h[i] - (Y[i] - Y[i - 1]) / h[i - 1])
    S = np.linalg.solve(M, R); i = np.clip(np.searchsorted(t, q) - 1, 0, n - 2); ex = [1] * (Y.ndim - 1); a, b, hh = (t[i + 1] - q).reshape(-1, *ex), (q - t[i]).reshape(-1, *ex), h[i].reshape(-1, *ex)
    return S[i] * a ** 3 / (6 * hh) + S[i + 1] * b ** 3 / (6 * hh) + (Y[i] / hh - S[i] * hh / 6) * a + (Y[i + 1] / hh - S[i + 1] * hh / 6) * b


def even(t, y, q):                                              # between the points without ever overshooting them (Fritsch and Carlson)
    t, y = np.asarray(t, float), np.asarray(y, float); n = len(t); h = np.diff(t); d = np.diff(y) / h
    if n == 2: return y[0] + d[0] * (q - t[0])
    m = np.zeros(n); m[0], m[-1] = d[0], d[-1]
    for i in range(1, n - 1): m[i] = 0 if d[i - 1] * d[i] <= 0 else 3 * (h[i - 1] + h[i]) / ((2 * h[i] + h[i - 1]) / d[i - 1] + (h[i] + 2 * h[i - 1]) / d[i])
    i = np.clip(np.searchsorted(t, q) - 1, 0, n - 2); u = (q - t[i]) / h[i]
    return (1 + 2 * u) * (1 - u) ** 2 * y[i] + u * (1 - u) ** 2 * h[i] * m[i] + u * u * (3 - 2 * u) * y[i + 1] + u * u * (u - 1) * h[i] * m[i + 1]


def line(pts, n, *along):                                       # n points at even steps along a smooth line through pts, and whatever else runs along it
    P = np.asarray(pts, float); t = np.r_[0, np.cumsum(np.sqrt(np.linalg.norm(np.diff(P, axis=0), axis=1)))]; q = np.linspace(0, t[-1], 1200); C = cubic(t, P, q)
    L = np.r_[0, np.cumsum(np.linalg.norm(np.diff(C, axis=0), axis=1))]; w = np.interp(np.linspace(0, L[-1], n), L, q); out = [cubic(t, P, w), L[-1]]
    for a in along:
        a = np.asarray(a, float); out.append(even(t, a, w) if a.ndim == 1 else np.stack([even(t, a[:, k], w) for k in range(a.shape[1])], 1))
    return out


def frames(C, up):                                              # which way is forward, sideways and up, at every point of a line
    T = unit(np.gradient(C, axis=0)); up = np.broadcast_to(np.asarray(up, float), C.shape); N = unit(up - (up * T).sum(1, keepdims=True) * T); return T, np.cross(N, T), N


def rot(axis, deg):
    a, c, s = unit(axis), math.cos(math.radians(deg)), math.sin(math.radians(deg)); K = np.array([[0, -a[2], a[1]], [a[2], 0, -a[0]], [-a[1], a[0], 0]]); return np.eye(3) + s * K + (1 - c) * K @ K


def facing(z, up=(0, 1, 0)):                                    # a turn that points a thing's own Z along z and keeps its Y as near `up` as it can be
    z = unit(z); x = unit(np.cross(up, z)); return np.stack([x, np.cross(z, x), z], 1)


# ================================================================== fields
class At:                                                       # some points near each other, and the ball they are in, so that far shapes can be left out
    __slots__ = ('x', 'y', 'z', 'c', 'r')
    def __init__(s, x, y, z, c, r): s.x, s.y, s.z, s.c, s.r = x, y, z, np.asarray(c, float), float(r)
    def to(s, o, R=None):                                       # as a shape standing at o, turned by R, sees them
        o = np.asarray(o, float); x, y, z = s.x - F4(o[0]), s.y - F4(o[1]), s.z - F4(o[2]); c = s.c - o
        if R is None: return At(x, y, z, c, s.r)
        M = np.asarray(R, F4).T; return At(M[0, 0] * x + M[0, 1] * y + M[0, 2] * z, M[1, 0] * x + M[1, 1] * y + M[1, 2] * z, M[2, 0] * x + M[2, 1] * y + M[2, 2] * z, np.asarray(R).T @ c, s.r)
    def both(s, e=0.0): return At(np.sqrt(s.x * s.x + F4(e * e)), s.y, s.z, A(abs(s.c[0]), s.c[1], s.c[2]), s.r + e)          # left and right alike; e rounds the seam
    def off(s, r): return float(np.sqrt((s.c ** 2).sum())) - s.r - r > REACH                                              # nothing within r of the origin matters to them


def smin(a, b, k): h = np.maximum(k - np.abs(a - b), 0) / F4(k); return np.minimum(a, b) - h * h * h * F4(k / 6)        # melts two shapes together over about k
def smax(a, b, k): return -smin(-a, -b, k)
def add(k, *s):
    d = s[0]
    for q in s[1:]: d = smin(d, q, k)
    return d
def cut(a, b, k): return smax(a, -b, k)                          # a without b
def step(x, a, b): t = np.clip((x - F4(a)) / F4(b - a), 0, 1); return t * t * (3 - 2 * t)


def ball(p, r): return FAR if p.off(r) else np.sqrt(p.x * p.x + p.y * p.y + p.z * p.z) - F4(r)


def egg(p, a, b, c):
    if p.off(max(a, b, c)): return FAR
    x, y, z = p.x / F4(a), p.y / F4(b), p.z / F4(c); k = np.sqrt(x * x + y * y + z * z + F4(1e-8)); x, y, z = x / F4(a), y / F4(b), z / F4(c)
    return k * (k - 1) / np.sqrt(x * x + y * y + z * z + F4(1e-12))


def brick(p, a, b, c, r=0.0):                                   # half sizes, and how round its edges are
    if p.off(math.sqrt(a * a + b * b + c * c)): return FAR
    x, y, z = np.abs(p.x) - F4(a - r), np.abs(p.y) - F4(b - r), np.abs(p.z) - F4(c - r); X, Y, Z = np.maximum(x, 0), np.maximum(y, 0), np.maximum(z, 0)
    return np.sqrt(X * X + Y * Y + Z * Z) + np.minimum(np.maximum(x, np.maximum(y, z)), 0) - F4(r)


def drum(p, r, h, e=0.0):                                       # a cylinder along Z, half height h, rounded by e
    if p.off(math.hypot(r, h)): return FAR
    a, b = np.sqrt(p.x * p.x + p.y * p.y) - F4(r - e), np.abs(p.z) - F4(h - e); X, Y = np.maximum(a, 0), np.maximum(b, 0); return np.sqrt(X * X + Y * Y) + np.minimum(np.maximum(a, b), 0) - F4(e)


def hoop(p, R, r, flat=1.0):                                    # a ring round Z. flat: its height as a share of its width
    if p.off(R + r): return FAR
    a, b = np.sqrt(p.x * p.x + p.y * p.y) - F4(R), p.z / F4(flat); return np.sqrt(a * a + b * b) - F4(r)


def rod(p, a, b, ra, rb=None):                                  # from a to b, thick ra and rb, with round ends
    rb = ra if rb is None else rb; a, b = np.asarray(a, float), np.asarray(b, float); m = (a + b) / 2
    if np.linalg.norm(p.c - m) - p.r - np.linalg.norm(b - a) / 2 - max(ra, rb) > REACH: return FAR
    d = (b - a).astype(F4); x, y, z = p.x - F4(a[0]), p.y - F4(a[1]), p.z - F4(a[2]); t = np.clip((x * d[0] + y * d[1] + z * d[2]) / F4((d * d).sum()), 0, 1); x, y, z = x - t * d[0], y - t * d[1], z - t * d[2]
    return np.sqrt(x * x + y * y + z * z) - F4(ra) - t * F4(rb - ra)


class Worm:                                                     # a thing that runs along a line: thick `rad` at each point, with its top turned to `up`. What its section looks like is up to the caller
    def __init__(s, pts, rad, up=(0, 0, 1), n=44):
        up = np.asarray(up, float); a = [rad] + ([up] if up.ndim == 2 else []); r = line(pts, n, *a); s.C, s.len, s.R = r[0], r[1], r[2]; s.T, s.B, s.N = frames(s.C, r[3] if up.ndim == 2 else up)
        s.a, s.d = s.C[:-1], s.C[1:] - s.C[:-1]; s.l2 = (s.d ** 2).sum(1); s.wide = float(s.R.max()); s.mid = (s.C.min(0) + s.C.max(0)) / 2; s.ball = np.linalg.norm(s.C - s.mid, axis=1).max() + s.wide
    def __call__(s, p, sec=None, grow=1.0):                     # sec(side, up, t, r): how far from the section, t from 0 at the start to 1
        if np.linalg.norm(p.c - s.mid) - p.r - s.ball * grow > REACH: return FAR
        v = p.c - s.a; t = np.clip((v * s.d).sum(1) / s.l2, 0, 1); q = np.linalg.norm(v - t[:, None] * s.d, axis=1); m = s.wide * grow
        if q.min() - p.r - m > REACH: return FAR
        k = np.nonzero(q <= q.min() + 2 * p.r + .01)[0]; a, d, l2 = s.a[k].astype(F4), s.d[k].astype(F4), s.l2[k].astype(F4)
        x, y, z = p.x[:, None] - a[:, 0], p.y[:, None] - a[:, 1], p.z[:, None] - a[:, 2]; t = np.clip((x * d[:, 0] + y * d[:, 1] + z * d[:, 2]) / l2, 0, 1); x, y, z = x - t * d[:, 0], y - t * d[:, 1], z - t * d[:, 2]; e = np.sqrt(x * x + y * y + z * z)
        ra, rb = s.R[k].astype(F4), s.R[k + 1].astype(F4); j = np.argmin(e - (ra + t * (rb - ra)) if sec is None else e, 1); i = np.arange(len(j)); t, e = t[i, j], e[i, j]; r = ra[j] + t * (rb - ra)[j]
        if sec is None: return e - r
        w = k[j]; B, N = s.B.astype(F4), s.N.astype(F4); B = B[w] + t[:, None] * (B[w + 1] - B[w]); N = N[w] + t[:, None] * (N[w + 1] - N[w]); x, y, z = x[i, j], y[i, j], z[i, j]
        T = s.T.astype(F4); T = T[w] + t[:, None] * (T[w + 1] - T[w]); past = x * T[:, 0] + y * T[:, 1] + z * T[:, 2]                                                      # beyond either end
        return np.maximum(sec(x * B[:, 0] + y * B[:, 1] + z * B[:, 2], x * N[:, 0] + y * N[:, 1] + z * N[:, 2], (w + t) / F4(len(s.d)), r), np.abs(past) - F4(.3) * r - F4(.2))


def lens(u, v, w, h, e=.15):                                     # a blade: w to either edge, h thick in the middle, edges rounded by e. A true distance, so the rounding is even all along
    w, h = np.maximum(w - F4(e), F4(.06)), np.maximum(h - F4(e), F4(.05)); h = np.minimum(h, w * F4(.98)); R = (w * w + h * h) / (2 * h); c = R - h; u, v = np.abs(u), np.abs(v); return np.where((u - w) * c > v * w, np.sqrt((u - w) ** 2 + v * v), np.sqrt(u * u + (v + c) ** 2) - R) - F4(e)
def ridge(u, v, w, h, e=.15):                                    # the same with a spine down the middle, like a dagger
    w, h = np.maximum(w - F4(e), F4(.06)), np.maximum(h - F4(e), F4(.05)); u, v = np.abs(u), np.abs(v); k = np.clip(((w - 2 * u) * w - (h - 2 * v) * h) / (w * w + h * h), -1, 1); return np.sqrt((u - .5 * w * (1 - k)) ** 2 + (v - .5 * h * (1 + k)) ** 2) * np.sign(u * h + v * w - w * h) - F4(e)
def oval(u, v, w, h): x, y = u / w, v / h; k = np.sqrt(x * x + y * y + F4(1e-8)); x, y = x / w, y / h; return k * (k - 1) / np.sqrt(x * x + y * y + F4(1e-12))


def measure(f, X, cell=9.0):                                    # the field at any points
    X = np.asarray(X, F4); k = np.floor(X / F4(cell)).astype(np.int64) + 4096; k = k[:, 0] << 26 | k[:, 1] << 13 | k[:, 2]; o = np.argsort(k, kind='stable'); cuts = np.nonzero(np.diff(k[o]))[0] + 1; out = np.empty(len(X), F4)
    def one(i): Q = X[i]; a, b = Q.min(0), Q.max(0); out[i] = f(At(Q[:, 0], Q[:, 1], Q[:, 2], (a + b) / 2, float(np.linalg.norm(b - a)) / 2))
    list(POOL.map(one, np.split(o, cuts), chunksize=8)); return out


def slope(f, X, e=.12, bend=False):                             # which way the field rises, and how steeply. bend: and how sharply it breaks there, 0 where it is smooth
    X = np.asarray(X, float); n = len(X); Q = [X + e * np.eye(3)[k] * s for k in range(3) for s in (1, -1)] + ([X] if bend else []); d = measure(f, np.concatenate(Q)).astype(float).reshape(-1, n); g = np.stack([d[0] - d[1], d[2] - d[3], d[4] - d[5]], 1) / (2 * e)
    if not bend: return g
    return g, np.max([np.abs(d[2 * k] + d[2 * k + 1] - 2 * d[6]) for k in range(3)], 0) / (e * np.maximum(np.linalg.norm(g, axis=1), .2))


def settle(f, V, times=2, most=.6, seam=False):                  # lays points on the surface
    for _ in range(times):
        g = slope(f, V); d = measure(f, V).astype(float); s = d[:, None] * g / np.maximum((g * g).sum(1), .05)[:, None]; l = np.linalg.norm(s, axis=1, keepdims=True); s *= np.minimum(1, most / np.maximum(l, 1e-9))
        if seam: s[np.abs(V[:, 0]) < 1e-6, 0] = 0
        V = V - s
    return V


def skin(f, lo, hi, vox, both=False):                           # the surface, finely
    import openvdb
    B = 16; lo, hi = np.asarray(lo, float), np.asarray(hi, float); lo[2] = max(lo[2], -2.2)
    if both: lo[0] = -2.5 * vox                                  # half is enough, and the seam lies exactly on x = 0
    nb = np.maximum(np.ceil((hi - lo) / (vox * B)), 1).astype(int); I = np.stack(np.meshgrid(*[np.arange(k) for k in nb], indexing='ij'), -1).reshape(-1, 3); mid = lo + (I * B + (B - 1) / 2) * vox; c = measure(f, mid, 40.0); R = (B - 1) / 2 * vox * math.sqrt(3)
    live = np.abs(c) < 1.7 * R + 1.5; D = np.repeat(np.repeat(np.repeat(np.where(c > 0, F4(9), F4(-9)).reshape(nb), B, 0), B, 1), B, 2); g = np.stack(np.meshgrid(*[np.arange(B)] * 3, indexing='ij'), -1).reshape(-1, 3) * vox
    def one(j): i = I[j] * B; P = (lo + i * vox + g).astype(F4); D[i[0]:i[0] + B, i[1]:i[1] + B, i[2]:i[2] + B] = np.broadcast_to(f(At(P[:, 0], P[:, 1], P[:, 2], mid[j], R)), (B ** 3,)).reshape(B, B, B)
    list(POOL.map(one, np.nonzero(live)[0], chunksize=4)); G = openvdb.FloatGrid(9.0); G.copyFromArray(np.clip(D, -9, 9)); V, Q = G.convertToQuads(0.0); V = V.astype(float) * vox + lo; Q = Q.astype(np.int64)
    if both: Q = Q[(V[Q][:, :, 0] > -.01 * vox).all(1)]
    Q = Q[(V[Q][:, :, 2] > -1.0).any(1)]
    F = np.concatenate([Q[:, [0, 1, 2]], Q[:, [0, 2, 3]]]); V, F = tidy(V, F)
    if both: V = seam(V, F, 1.3 * vox)
    return V, F if volume(V, F, f) > 0 else F[:, ::-1]


def seam(V, F, near):                                            # the open edge of a half lies on the middle, all of it
    E = np.sort(np.concatenate([F[:, [0, 1]], F[:, [1, 2]], F[:, [2, 0]]]), 1); u, c = np.unique(E, axis=0, return_counts=True); rim = np.unique(u[c == 1]); V = V.copy(); V[rim[np.abs(V[rim, 0]) < near], 0] = 0; V[np.abs(V[:, 0]) < .02, 0] = 0; return V


def volume(V, F, f):                                            # more than 0 if the faces look outwards
    k = np.linspace(0, len(F) - 1, min(len(F), 4000)).astype(int); P = V[F[k]]; n = np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]); return float((n * slope(f, P.mean(1))).sum())


def meet(i, P, N, w, V, hold=.02, most=.6):                       # for every point of V, where the planes through P (facing N) that belong to it (i) meet: that is where a crease runs. Also how much those planes disagree
    n = len(V); d = (N * (P - V[i])).sum(1) * w; M = np.stack([np.bincount(i, w * N[:, a] * N[:, b], n) for a in range(3) for b in range(3)], 1).reshape(n, 3, 3); t = np.stack([np.bincount(i, d * N[:, k], n) for k in range(3)], 1); W = np.bincount(i, w, n); M += np.eye(3) * (hold * W + 1e-9)[:, None, None]
    x = np.linalg.solve(M, t[:, :, None])[:, :, 0]; l = np.linalg.norm(x, axis=1, keepdims=True); m = np.linalg.norm(np.stack([np.bincount(i, w * N[:, k], n) for k in range(3)], 1), axis=1) / np.maximum(W, 1e-9); return V + x * np.minimum(1, most / np.maximum(l, 1e-9)), np.where(W > 0, 1 - m, 0)


def crisp(f, V, F, vox, seam):                                   # draws the points beside a crease onto it
    g, b = slope(f, V, .25 * vox, True); N = unit(g); w = np.clip((.16 - b) / .08, 0, 1); E = np.concatenate([F[:, [0, 1]], F[:, [1, 2]], F[:, [2, 0]], F[:, [1, 0]], F[:, [2, 1]], F[:, [0, 2]]]); i, j = np.r_[E[:, 0], np.arange(len(V))], np.r_[E[:, 1], np.arange(len(V))]
    if seam: on = V[:, 0] == 0; k = on[i]; i, j = np.r_[i, i[k]], np.r_[j, j[k]]; mir = np.r_[np.ones(len(i) - k.sum()), -np.ones(k.sum())][:, None] * (1, 0, 0) + (0, 1, 1); P, N = V[j] * mir, N[j] * mir
    else: P, N = V[j], N[j]
    W, s = meet(i, P, N, w[j], V, .02, 1.1 * vox); k = s > .012; V = V.copy(); V[k] = W[k]
    if seam: V[on, 0] = 0
    return V


def tidy(V, F): u, i = np.unique(F, return_inverse=True); return V[u], i.reshape(-1, 3)


def islands(F, n):                                              # which piece of the mesh every point belongs to
    lab = np.arange(n)
    while True:
        m = lab[F].min(1); new = lab.copy()
        for k in range(3): np.minimum.at(new, F[:, k], m)
        new = new[new]; new = new[new]
        if (new == lab).all(): return lab
        lab = new


def thin(V, F, n):                                              # fewer triangles, spent where the shape bends
    if len(F) <= n: return V, F
    me = bpy.data.meshes.new('thin'); me.vertices.add(len(V)); me.vertices.foreach_set('co', V.astype(F4).ravel()); me.loops.add(len(F) * 3); me.loops.foreach_set('vertex_index', F.astype(np.int32).ravel()); me.polygons.add(len(F)); me.polygons.foreach_set('loop_start', np.arange(0, len(F) * 3, 3, dtype=np.int32)); me.update(calc_edges=True)
    o = bpy.data.objects.new('thin', me); bpy.context.collection.objects.link(o); m = o.modifiers.new('d', 'DECIMATE'); m.ratio = n / len(F); m.use_collapse_triangulate = True; e = o.evaluated_get(bpy.context.evaluated_depsgraph_get()); t = e.to_mesh(); t.calc_loop_triangles()
    v = np.empty(len(t.vertices) * 3, F4); t.vertices.foreach_get('co', v); f = np.empty(len(t.loop_triangles) * 3, np.int32); t.loop_triangles.foreach_get('vertices', f); e.to_mesh_clear(); bpy.data.objects.remove(o); bpy.data.meshes.remove(me); return tidy(v.reshape(-1, 3).astype(float), f.reshape(-1, 3).astype(np.int64))


def short(V, F, most):                                           # halves every edge longer than that, until there is none
    if not most: return V, F
    for _ in range(6):
        E = np.sort(np.concatenate([F[:, [0, 1]], F[:, [1, 2]], F[:, [2, 0]]]), 1); u, inv = np.unique(E, axis=0, return_inverse=True); inv = inv.reshape(-1); l = np.linalg.norm(V[u[:, 0]] - V[u[:, 1]], axis=1); cut_ = l > most
        if not cut_.any(): break
        m = len(F); e = inv.reshape(3, m).T; L = np.where(cut_[e], l[e], 0); k = L.argmax(1); best = np.zeros(len(u), bool); best[e[np.arange(m), k][L.max(1) > 0]] = True          # of every triangle only its longest edge, and only where both sides agree
        want = np.full(m, -1); has = L.max(1) > 0; want[has] = e[np.arange(m), k][has]; both = np.bincount(inv, minlength=len(u)); agree = np.bincount(want[has], minlength=len(u)) == both; go = has & agree[np.maximum(want, 0)]
        if not go.any(): break
        ids = np.unique(want[go]); new = np.full(len(u), -1); new[ids] = len(V) + np.arange(len(ids)); V = np.concatenate([V, (V[u[ids, 0]] + V[u[ids, 1]]) / 2]); q, r = F[go], k[go]; a, b, c = q[np.arange(len(q)), r], q[np.arange(len(q)), (r + 1) % 3], q[np.arange(len(q)), (r + 2) % 3]; n = new[want[go]]; F = np.concatenate([F[~go], np.stack([a, n, c], 1), np.stack([n, b, c], 1)])
    return V, F


# ================================================================== a piece of mesh
class Part:
    def __init__(s, V, F, mat=BLACK, glow=0, N=None, UV=None):
        s.V = np.asarray(V, float).reshape(-1, 3); s.F = np.asarray(F, np.int64).reshape(-1, 3); m = len(s.F); s.mat = np.broadcast_to(np.asarray(mat, np.int64), (m,)).copy(); s.glow = np.broadcast_to(np.asarray(glow, np.int64), (m,)).copy(); s.N, s.UV = N, UV        # N, UV: one for every corner of every triangle
    def normals(s): return s.N if s.N is not None else shade(s.V, s.F)
    def move(s, d=(0, 0, 0), R=None, k=1.0):                    # scaled, turned, then moved
        R = np.eye(3) if R is None else np.asarray(R, float); s.V = (s.V * k) @ R.T + np.asarray(d, float)
        if s.N is not None: s.N = s.N @ R.T
        return s
    def copy(s): return Part(s.V.copy(), s.F.copy(), s.mat, s.glow, None if s.N is None else s.N.copy(), None if s.UV is None else s.UV.copy())
    def flip(s):                                                # the other hand of it
        o = s.copy(); o.V[:, 0] *= -1; o.F = o.F[:, ::-1].copy()
        if o.N is not None: o.N = o.N[:, ::-1].copy(); o.N[:, :, 0] *= -1
        if o.UV is not None: o.UV = o.UV[:, ::-1].copy()
        return o
    def keep(s, k): return Part(s.V, s.F[k], s.mat[k], s.glow[k], None if s.N is None else s.N[k], None if s.UV is None else s.UV[k])


def fuse(*ps): n = np.cumsum([0] + [len(p.V) for p in ps]); return Part(np.concatenate([p.V for p in ps]), np.concatenate([p.F + k for p, k in zip(ps, n)]), np.concatenate([p.mat for p in ps]), np.concatenate([p.glow for p in ps]))          # one surface: the polish runs over the joints


def join(*ps):
    ps = [p for q in ps for p in (q if isinstance(q, (list, tuple)) else [q])]; n = np.cumsum([0] + [len(p.V) for p in ps]); uv = any(p.UV is not None for p in ps)
    return Part(np.concatenate([p.V for p in ps]), np.concatenate([p.F + k for p, k in zip(ps, n)]), np.concatenate([p.mat for p in ps]), np.concatenate([p.glow for p in ps]), np.concatenate([p.normals() for p in ps]), np.concatenate([p.UV if p.UV is not None else np.zeros((len(p.F), 3, 2)) for p in ps]) if uv else None)


def twin(p): return join(p, p.flip())


def pairs(V, F):                                                 # every edge with a triangle on either side: which triangles, and which of their corners the edge starts at
    m = len(F); u = np.unique(np.round(V, 5), axis=0, return_inverse=True)[1].reshape(-1)[F]; f = np.tile(np.arange(m), 3); s = np.repeat(np.arange(3), m); i, j = u[f, s], u[f, (s + 1) % 3]; lo, hi = np.minimum(i, j), np.maximum(i, j); o = np.lexsort((hi, lo)); same = (lo[o][1:] == lo[o][:-1]) & (hi[o][1:] == hi[o][:-1]); p, q = o[:-1][same], o[1:][same]
    turn = i[p] == i[q]; return f[p], s[p], f[q], np.where(turn, s[q], (s[q] + 1) % 3), np.where(turn, (s[q] + 1) % 3, s[q])          # triangle 1, its corner at one end (the other end is the next), triangle 2, its corners at the same two ends


def groups(m, e, smooth):                                        # corners that share a normal: joined over every smooth edge
    f1, s1, f2, a2, b2 = [v[smooth] for v in e]; x, y = np.concatenate([f1 * 3 + s1, f1 * 3 + (s1 + 1) % 3]), np.concatenate([f2 * 3 + a2, f2 * 3 + b2]); lab = np.arange(3 * m)
    while True:
        k = np.minimum(lab[x], lab[y]); new = lab.copy(); np.minimum.at(new, x, k); np.minimum.at(new, y, k); new = new[new]
        if (new == lab).all(): return np.unique(lab, return_inverse=True)[1]
        lab = new


def faces(V, F): P = V[F]; n = np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]); a = np.linalg.norm(n, axis=1); E = np.stack([unit(P[:, (k + 1) % 3] - P[:, k]) for k in range(3)], 1); return P, n / np.maximum(a, 1e-12)[:, None], a, E, np.arccos(np.clip(-(E * E[:, [2, 0, 1]]).sum(2), -1, 1))


def gather(lab, fn, a, ang): g = lab.max() + 1; w = (ang * a[:, None]).ravel(); d = np.repeat(fn, 3, 0); return unit(np.stack([np.bincount(lab, d[:, k] * w, g) for k in range(3)], 1))


def shade(V, F, crease=38.0):                                    # smooth, but split where the surface breaks; big faces count for more, so flats stay flat and bevels do the bending
    _, fn, a, _, ang = faces(V, F); e = pairs(V, F); ok = ((fn[e[0]] * fn[e[2]]).sum(1) > math.cos(math.radians(crease))) & (a[e[0]] > 1e-9) & (a[e[2]] > 1e-9); lab = groups(len(F), e, ok); return gather(lab, fn, a, ang)[lab].reshape(-1, 3, 3)


def finish(f, V, F, bevel=.5, crease=26.0, glow=0, mat=BLACK, trim=None):      # normals, creases and bevels for a field's few triangles
    P, fn, a, E, ang = faces(V, F); f1, s1, f2, a2, b2 = e = pairs(V, F); A0, B0 = P[f1, s1], P[f1, (s1 + 1) % 3]; mid, d = (A0 + B0) / 2, unit(B0 - A0); L = np.linalg.norm(B0 - A0, axis=1); q = []
    for k, sg in ((f1, 1), (f2, -1)): u = unit(np.cross(fn[k], d)) * sg; h = a[k] / np.maximum(L, 1e-6); q.append(mid + u * np.minimum(.5, .34 * h)[:, None])          # a little way into either face from the middle of the edge: does the true surface turn between the two?
    n = unit(slope(f, settle(f, np.concatenate(q), 1, .8), .08)).reshape(2, -1, 3); smooth = (n[0] * n[1]).sum(1) > math.cos(math.radians(crease)); lab = groups(len(F), e, smooth); N = polish(P, fn, a, lab.reshape(-1, 3), gather(lab, fn, a, ang), f); m3 = len(F); G = lab.reshape(-1, 3); mats = mat(P.mean(1)) if callable(mat) else np.full(m3, mat)
    g = len(N); at = np.zeros((g, 3)); at[lab] = P.reshape(-1, 3)
    if bevel <= 0: o = Part(at, G, mats, glow, N[G]); return o
    vid = np.unique(np.round(V, 5), axis=0, return_inverse=True)[1].reshape(-1)[F].ravel(); many = np.bincount(np.unique(np.stack([vid, lab], 1), axis=0)[:, 0], minlength=vid.max() + 1); split = many[vid] > 1; IN = np.stack([unit(E[:, k] - E[:, (k + 2) % 3]) for k in range(3)], 1).reshape(-1, 3); D = np.stack([np.bincount(lab, IN[:, k] * ang.ravel(), g) for k in range(3)], 1); al = np.bincount(lab, ang.ravel(), g)
    LE = np.linalg.norm(P[:, [1, 2, 0]] - P, axis=2); near = np.minimum(LE, LE[:, [2, 0, 1]]).ravel(); lim = np.full(g, 9.0); np.minimum.at(lim, lab, near * .3); go = np.zeros(g, bool); go[lab[split]] = True; far = np.minimum(bevel, lim) / np.maximum(np.sin(np.clip(al, .2, 2 * math.pi - .2) / 2), .5); flat_ = at.copy(); at[go] += (unit(D) * far[:, None])[go]; at[go] = settle(f, at[go], 1, .3)
    g1a, g1b, g2a, g2b = G[f1, s1], G[f1, (s1 + 1) % 3], G[f2, a2], G[f2, b2]; k = (g1a != g2a) | (g1b != g2b); k &= a2 == (b2 + 1) % 3; S = np.concatenate([np.stack([g1b, g1a, g2a], 1)[k], np.stack([g1b, g2a, g2b], 1)[k]]); sm = np.r_[mats[f1][k], mats[f1][k]]
    hop = {}; va, vb = vid[f1 * 3 + s1], vid[f1 * 3 + (s1 + 1) % 3]                                                                                        # where three or more meet, a little facet
    for v, x, y in zip(np.r_[va[k], vb[k]], np.r_[g2a[k], g1b[k]], np.r_[g1a[k], g2b[k]]):
        if many[v] > 2 and x != y: hop.setdefault(v, {})[x] = y
    caps = []
    for v, h in hop.items():
        while h:
            x = next(iter(h)); r = [x]; y = h.pop(x)
            while y != x and y in h: r.append(y); y = h.pop(y)
            if y == x and len(r) > 2: caps += [(r[0], r[i], r[i + 1]) for i in range(1, len(r) - 1)]
    C = np.array(caps, np.int64).reshape(-1, 3); T = np.concatenate([G, S, C]); M = np.r_[mats, np.full(len(S) + len(C), trim) if trim is not None else np.r_[sm, np.full(len(C), mats[0] if len(mats) else 0)]].astype(int); ok = (T[:, 0] != T[:, 1]) & (T[:, 1] != T[:, 2]) & (T[:, 0] != T[:, 2]); want = np.concatenate([fn, unit(N[T[len(G):]].sum(1))])
    for _ in range(12):                                          # where a triangle would fold over or vanish, the corners stay as they were and there is no bevel
        Q = at[T]; c = np.cross(Q[:, 1] - Q[:, 0], Q[:, 2] - Q[:, 0]); d = (c * want).sum(1); bad = ok & np.r_[d[:len(G)] < .25 * a, d[len(G):] < -1e-6] & go[T].any(1)
        if not bad.any(): break
        k = np.unique(T[bad]); at[k] = flat_[k]; go[k] = False
    Q = at[T]; ok &= np.linalg.norm(np.cross(Q[:, 1] - Q[:, 0], Q[:, 2] - Q[:, 0]), axis=1) > 2e-5; T, M = T[ok], M[ok]; return Part(at, T, M, glow, N[T])


def polish(P, fn, area, lab, N, field):                          # the normals that make the few triangles look most like the true surface all over, not only at their corners: least squares, by conjugate gradients
    S = np.array([(1 / 3, 1 / 3, 1 / 3), (.06, .47, .47), (.47, .06, .47), (.47, .47, .06), (.8, .1, .1), (.1, .8, .1), (.1, .1, .8)]); W = np.array([.225, .132, .132, .132, .126, .126, .126]); m, n, g = len(P), len(S), len(N); X = np.einsum('sk,mkc->msc', S, P).reshape(-1, 3); X = settle(field, X, 1, .8)
    T = unit(slope(field, X)).reshape(m, n, 3); c = (T * fn[:, None]).sum(2); w = W * area[:, None] * np.clip((c - .25) / .4, 0, 1); w = np.maximum(w, 1e-9); L = lab.ravel(); cnt = np.bincount(L, np.repeat(area, 3) / 12, g) * .04 + 1e-9
    down = lambda Y: np.stack([np.bincount(L, np.einsum('ms,sk->mk', w * Y[:, :, k], S).ravel(), g) for k in range(3)], 1); A_ = lambda x: down(np.einsum('sk,mkc->msc', S, x[lab])) + cnt[:, None] * x
    x = N.copy(); r = down(T) + cnt[:, None] * N - A_(x); d = np.bincount(L, np.einsum('ms,sk->mk', w, S * S).ravel(), g) + cnt; z = r / d[:, None]; p = z.copy(); rz = (r * z).sum()
    for _ in range(24):
        q = A_(p); k = rz / max((p * q).sum(), 1e-30); x += k * p; r -= k * q; z = r / d[:, None]; o = rz; rz = (r * z).sum(); p = z + p * rz / max(o, 1e-30)
        if rz < 1e-10 * max(1, g): break
    x = unit(x); return np.where(((x * N).sum(1) > .35)[:, None], x, N)


def cast(f, lo, hi, tris, vox=.45, both=False, mat=BLACK, glow=0, least=60, bevel=.5, trim=None, crease=26.0, long=None):      # a field, made into metal of about so many triangles, none much longer than `long`. both: only its right half is worked out, the left is its mirror image. trim: what the bevels are made of
    V, F = skin(f, lo, hi, vox, both); V = settle(f, V, 1, seam=both); n = islands(F, len(V)); c = np.bincount(n[F[:, 0]], minlength=len(V)); F = F[c[n[F[:, 0]]] >= least]; V, F = tidy(V, F); V = crisp(f, V, F, vox, both); want = tris * (.7 if bevel else 1) / (2 if both else 1)
    for _ in range(3):                                           # the bevels take some, so see how many there are and try again
        p = finish(f, *rest(f, *short(*thin(V, F, max(8, int(want))), long), both), bevel, crease, glow, mat, trim)
        if abs(len(p.F) / tris - 1) < .05 or len(F) <= want: break
        want *= (tris / len(p.F)) ** 1.1
    return p


def rest(f, V, F, both):                                         # each point of a thinned mesh back onto the surface, or if it stands on a crease, where the sides of it meet. Then the other half
    if both: V = seam(V, F, .7)
    P, _, a, E, _ = faces(V, F); F, P, E = F[a > 1e-5], P[a > 1e-5], E[a > 1e-5]; IN = np.stack([unit(E[:, k] - E[:, (k + 2) % 3]) for k in range(3)], 1).reshape(-1, 3); l = np.linalg.norm(P[:, [1, 2, 0]] - P, axis=2); q = settle(f, P.reshape(-1, 3) + IN * np.minimum(.55, .3 * np.minimum(l, l[:, [2, 0, 1]])).ravel()[:, None], 1, .8); i, n = F.ravel(), unit(slope(f, q, .08)); on = V[:, 0] == 0
    if both: k = on[i]; i, q, n = np.r_[i, i[k]], np.r_[q, q[k] * (-1, 1, 1)], np.r_[n, n[k] * (-1, 1, 1)]
    W, sp = meet(i, q, n, np.ones(len(i)), V, .03, .6); V = np.where((sp > .02)[:, None], W, settle(f, V, 2, seam=both))
    if both: V[on, 0] = 0; k = len(V); W = V * (-1, 1, 1); j = np.where(on, np.arange(k), np.arange(k) + k); F = np.concatenate([F, j[F][:, ::-1]]); V = np.concatenate([V, W])
    V, F = tidy(V, F); P = V[F]; return V, F[np.linalg.norm(np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]), axis=1) > 1e-4]


# ================================================================== built directly
def loft(rings, mat=BLACK, glow=0, close=True, ends=(False, False), mats=None, glows=None):      # through rings of points. A ring is anticlockwise seen from where the line is going
    R = np.asarray(rings, float); n, k = R.shape[:2]; V = R.reshape(-1, 3); f, m, g = [], [], []; w = k if close else k - 1; j = np.arange(w); q = (j + 1) % k
    for i in range(n - 1):
        a, b, c, d = i * k + j, i * k + q, (i + 1) * k + q, (i + 1) * k + j; s = np.linalg.norm(V[a] - V[c], axis=1) <= np.linalg.norm(V[b] - V[d], axis=1) + 1e-6
        f += [np.where(s[:, None], np.stack([a, b, c], 1), np.stack([a, b, d], 1)), np.where(s[:, None], np.stack([a, c, d], 1), np.stack([b, c, d], 1))]; m += [mats[i] if mats else mat] * (2 * w); g += [glows[i] if glows else glow] * (2 * w)
    for e, i in ((0, 0), (1, n - 1)):
        if ends[e]: c = len(V); V = np.concatenate([V, R[i].mean(0)[None]]); a, b = i * k + j, i * k + q; t = np.stack([b, a, np.full(w, c)], 1) if e == 0 else np.stack([a, b, np.full(w, c)], 1); f.append(t); h = (mats[0 if e == 0 else -1] if mats else mat); m += [h] * w; g += [(glows[0 if e == 0 else -1] if glows else glow)] * w
    V, F = np.asarray(V), np.concatenate(f); P = V[F]; ok = np.linalg.norm(np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]), axis=1) > 1e-7; return Part(V, F[ok], np.asarray(m)[ok], np.asarray(g)[ok])


def fillet(pts, seg=3):                                         # a profile with its corners rounded: (r, z) or (r, z, radius)
    o = []; P = [tuple(p) + (0,) * (3 - len(p)) for p in pts]
    for i, (x, y, r) in enumerate(P):
        if r <= 0 or i in (0, len(P) - 1): o.append((x, y)); continue
        a, b, c = A(*P[i - 1][:2]), A(x, y), A(*P[i + 1][:2]); u, v = unit(a - b), unit(c - b); r = min(r, np.linalg.norm(a - b) * .48, np.linalg.norm(c - b) * .48); h = math.acos(max(-1, min(1, float(u @ v)))) / 2
        if h > 1.56: o.append((x, y)); continue
        R = r * math.tan(h); m = b + unit(u + v) * (R / math.sin(h)); s, e = b + u * r - m, b + v * r - m; w = math.acos(max(-1, min(1, float(unit(s) @ unit(e)))))
        for k in range(seg + 1): t = k / seg; q = (math.sin((1 - t) * w) * s + math.sin(t * w) * e) / math.sin(w) if w > 1e-6 else s; o.append(tuple(m + q))
    return o


def turned(prof, seg=64, mat=BLACK, of=None, shape=None, glow=0, loc=(0, 0, 0), ease=1, every=0):        # on the lathe. of(r, z): what the band there is made of. shape(angle, r, z) -> r: flutes, flats. every: a ring at least so often, so that shadows have points to live on
    P = fillet(prof, ease); a = np.arange(seg) * 2 * math.pi / seg; R = []
    if every: P = [q for (r0, z0), (r1, z1) in zip(P, P[1:]) for n in [max(1, int(math.ceil(abs(z1 - z0) / every)))] for q in [(r0 + (r1 - r0) * k / n, z0 + (z1 - z0) * k / n) for k in range(n)]] + [P[-1]]
    tip = P.pop() if P[-1][0] < .05 else None; root = P.pop(0) if P[0][0] < .05 else None          # a profile that ends on the axis ends in a point
    for r, z in P: q = np.full(seg, r) if shape is None else shape(a, r, z); R.append(np.stack([q * np.cos(a), q * np.sin(a), np.full(seg, z)], 1))
    made = [of((p[0] + q[0]) / 2, (p[1] + q[1]) / 2) for p, q in zip(P, P[1:])] if of else [mat] * (len(P) - 1); o = [loft(np.array(R), mat, glow, mats=made)] if len(P) > 1 else []; i = np.arange(seg); j = (i + 1) % seg; c = np.full(seg, seg)
    if tip: o.append(Part(np.concatenate([R[-1], [(0, 0, tip[1])]]), np.stack([i, j, c], 1), of(P[-1][0] / 2, (P[-1][1] + tip[1]) / 2) if of else mat, glow))
    if root: o.append(Part(np.concatenate([R[0], [(0, 0, root[1])]]), np.stack([j, i, c], 1), of(P[0][0] / 2, (P[0][1] + root[1]) / 2) if of else mat, glow))
    return fuse(*o).move(loc)


def rrect(w, h, r, seg=5): return np.array(outline(w, h, r, seg))


def plate(shape, prof, mat=BLACK, glow=0, cap=None, mats=None, loc=(0, 0, 0), apex=None):         # shape(inset) gives an outline; prof [(inset, z), ...] from the bottom up (and down again inside, for a frame). cap: what the top is made of
    R = [np.c_[shape(k), np.full(len(shape(k)), z)] for k, z in prof]; p = loft(np.array(R), mat, glow, mats=mats)
    if cap is not None:
        t = R[-1]; c = t.mean(0); c[2] = prof[-1][1] if apex is None else apex; k = len(t); i = np.arange(k); p = Part(np.concatenate([p.V, t, c[None]]), np.concatenate([p.F, np.stack([i, (i + 1) % k, np.full(k, k)], 1) + len(p.V)]), np.r_[p.mat, np.full(k, cap)], np.r_[p.glow, np.full(k, glow)])
    return p.move(loc)


def box(w, h, r, seg=5): return lambda k: rrect(w - 2 * k, h - 2 * k, max(r - k, .05), seg)


def sweep(pts, rad, sec, n=24, up=(0, 0, 1), mat=BLACK, glow=0, ends=(False, True), at=None, mats=None, line_n=None):      # sec(t, r) -> the section's points (side, up), anticlockwise. at: where along the line the rings sit, 0 to 1
    up = np.asarray(up, float); r = line(pts, line_n or 400, rad, *([up] if up.ndim == 2 else [])); C, R = r[0], r[2]; _, B, N = frames(C, r[3] if up.ndim == 2 else up); t = np.linspace(0, 1, n) if at is None else np.asarray(at, float); q = t * (len(C) - 1); i = np.clip(q.astype(int), 0, len(C) - 2); u = (q - i)[:, None]; L = lambda X: X[i] * (1 - u) + X[i + 1] * u
    c, b, nn, rr = L(C), unit(L(B)), unit(L(N)), (R[i] * (1 - u[:, 0]) + R[i + 1] * u[:, 0]); rings = []
    for k in range(len(t)): s = np.asarray(sec(t[k], rr[k]), float); rings.append(c[k] + s[:, :1] * b[k] + s[:, 1:] * nn[k])
    return loft(np.array(rings), mat, glow, ends=ends, mats=mats)


def round_(p, crease=75): p.N = shade(p.V, p.F, crease); return p          # a thin tube with few sides still looks round
def circle(k, r=1.0, a0=0.0): a = np.arange(k) * 2 * math.pi / k + a0; return np.stack([np.cos(a) * r, np.sin(a) * r], 1)


def sheet(outer, holes=(), inner=(), z=lambda x, y: 0 * x, mat=BLACK, glow=0, normal=None):       # a top with holes in it
    from mathutils.geometry import delaunay_2d_cdt
    loops = [np.asarray(outer, float)] + [np.asarray(h, float) for h in holes]; P = np.concatenate(loops + ([np.asarray(inner, float).reshape(-1, 2)] if len(inner) else [])); e, k = [], 0
    for l in loops: e += [(k + i, k + (i + 1) % len(l)) for i in range(len(l))]; k += len(l)
    v, _, f, *_ = delaunay_2d_cdt([Vector(p) for p in P], e, [], 0, 1e-5); V = np.array([tuple(q) for q in v]); T = np.array(f); c = V[T].mean(1)
    def within(q, l): a, b = l, np.roll(l, -1, 0); x, y = q[:, :1], q[:, 1:]; s = (a[:, 1] > y) != (b[:, 1] > y); return (s & (x < (b[:, 0] - a[:, 0]) * (y - a[:, 1]) / np.where(b[:, 1] == a[:, 1], 1e-9, b[:, 1] - a[:, 1]) + a[:, 0])).sum(1) % 2 == 1
    ok = within(c, loops[0])
    for h in loops[1:]: ok &= ~within(c, h)
    T = T[ok]; P3 = np.c_[V, z(V[:, 0], V[:, 1])]; n = np.cross(P3[T[:, 1]] - P3[T[:, 0]], P3[T[:, 2]] - P3[T[:, 0]]); T = np.where(n[:, 2:] < 0, T[:, ::-1], T); p = Part(P3, T, mat, glow)
    if normal: p.N = unit(normal(P3[T].reshape(-1, 3))).reshape(-1, 3, 3)
    return p


# ================================================================== a whole piece: its parts, each on its bone
class Piece:
    def __init__(s, w, h, d, deep=0.0): s.size, s.deep, s.bones, s.parts, s.bake = (w, h, d), deep, [{'name': 'still'}], {0: []}, [(.5, None)]; s.ring = []          # bake: (pose, which bones it is for), for the shadows. ring: (bone, middle) of what must be as dark all the way round, because it, or what stands over it, turns for ever
    def bone(s, name, kind, pivot, axis, lo, hi): s.bones.append({'name': name, 'kind': kind, 'pivot': [round(float(v), 3) for v in pivot], 'axis': [round(float(v), 5) for v in (axis if kind == 'scale' else unit(axis))], 'range': [lo, hi]}); s.parts[len(s.bones) - 1] = []; return len(s.bones) - 1
    def add(s, b, *ps): s.parts[b] += [p for q in ps for p in (q if isinstance(q, (list, tuple)) else [q])]; return s


def swing(bone, V, u, N=None):                                   # the points of one bone at u: 0 the start of its range, 1 the end. None: as modelled
    if 'kind' not in bone or u is None: return (V, N) if N is not None else V
    a, b = bone['range']; v = a + (b - a) * u; o, x = A(*bone['pivot']), A(*bone['axis'])
    if bone['kind'] == 'turn': R = rot(x, v); V, N = (V - o) @ R.T + o, None if N is None else N @ R.T
    elif bone['kind'] == 'move': V = V + x * v
    else: k = 1 + (v - 1) * x; V = (V - o) * k + o; N = None if N is None else unit(N / k)
    return (V, N) if N is not None else V


# ================================================================== the file
REC = np.dtype([('p', '<i2', 3), ('ao', 'u1'), ('mat', 'u1'), ('n', '<i2', 2), ('bone', 'u1'), ('glow', 'u1'), ('uv', 'u1', 2)])


def octa(N):
    n = N / np.abs(N).sum(1, keepdims=True); x, y = n[:, 0], n[:, 1]; s = lambda v: np.where(v >= 0, 1.0, -1.0); lo = n[:, 2] < 0; return np.round(np.stack([np.where(lo, (1 - np.abs(y)) * s(x), x), np.where(lo, (1 - np.abs(x)) * s(y), y)], 1) * 32767).astype(np.int16)


def unocta(q): e = q.astype(float) / 32767; z = 1 - np.abs(e).sum(1); s = lambda v: np.where(v >= 0, 1.0, -1.0); lo = z < 0; x, y = np.where(lo, (1 - np.abs(e[:, 1])) * s(e[:, 0]), e[:, 0]), np.where(lo, (1 - np.abs(e[:, 0])) * s(e[:, 1]), e[:, 1]); return unit(np.stack([x, y, z], 1))


def build(name):                                                # model it, pack its points, find its shadows
    t = time.time(); pc = MAKE[name](); V, N, M, G, B, U = [], [], [], [], [], []
    for b, ps in pc.parts.items():
        for p in ps:
            f = p.V[p.F]; k = (f[:, :, 2] > -1.0).any(1) if not pc.deep else np.ones(len(f), bool); f = f[k]; V.append(f.reshape(-1, 3)); N.append(p.normals()[k].reshape(-1, 3)); M.append(np.repeat(p.mat[k], 3)); G.append(np.repeat(np.where(p.mat == LIGHT, p.glow, 0)[k], 3)); B.append(np.full(len(f) * 3, b)); U.append(p.UV[k].reshape(-1, 2) if p.UV is not None else np.zeros((len(f) * 3, 2)))
    V, N, M, G, B, U = [np.concatenate(q) for q in (V, N, M, G, B, U)]; lo, hi = V.min(0), V.max(0); o, s = (lo + hi) / 2, np.maximum((hi - lo) / 2, 1e-3); r = np.zeros(len(V), REC); r['p'] = np.round((V - o) / s * 32767); r['mat'], r['bone'], r['glow'] = M, B, G; r['n'] = octa(N); r['uv'] = np.clip(np.round(U), 0, 255); r, i = np.unique(r, return_inverse=True); i = i.reshape(-1, 3)
    i = i[(i[:, 0] != i[:, 1]) & (i[:, 1] != i[:, 2]) & (i[:, 0] != i[:, 2])]; e = {'v': [0, len(r)], 'i': [0, i.size, 16 if len(r) < 65536 else 32], 's': [float(v) for v in s], 'o': [float(v) for v in o], 'box': [round(float(v), 3) for v in (*lo, *hi)], 'bones': pc.bones, 'glows': int(G.max()) + 1 if (M == LIGHT).any() else 0}
    for pose, who in pc.bake: k = np.ones(len(r), bool) if who is None else np.isin(r['bone'], who); r['ao'][k] = shadows(e, r, i, pc.deep, pose)[k]
    for b, c in pc.ring:
        k = np.nonzero(r['bone'] == b)[0]; q = places(e, r)[k] - c; N = unocta(r['n'])[k]; h = np.hypot(q[:, 0], q[:, 1]); key = np.round(np.stack([h, q[:, 2], N[:, 2] * 4, (N[:, 0] * q[:, 0] + N[:, 1] * q[:, 1]) / np.maximum(h, .1) * 4, r['mat'][k]], 1), 1); j = np.unique(key, axis=0, return_inverse=True)[1].reshape(-1); r['ao'][k] = np.round(np.bincount(j, r['ao'][k]) / np.bincount(j))[j]
    wrong(name, e, r, i); big = extent(e, r); w, h, d = pc.size; over = max((big[3] - big[0]) / w, (big[4] - big[1]) / h, (big[5] - max(big[2], 0)) / d)
    print(f'made {name}: {len(i)} triangles, {len(r)} points, {len(pc.bones) - 1} bones, in any pose {big[3] - big[0]:.0f} x {big[4] - big[1]:.0f} x {big[5]:.0f} of {w} x {h} x {d}{"  TOO BIG" if over > 1.04 else ""}, {time.time() - t:.0f} s', flush=True); return e, r, i.astype('<u2' if len(r) < 65536 else '<u4')


def wrong(name, e, r, i):                                        # looked at from a few sides, whatever is seen first must face you
    from mathutils.bvhtree import BVHTree
    V = posed(e, r, .5)[0]; t = BVHTree.FromPolygons(V.tolist(), i.tolist()); c, R = np.array(e['o']), float(np.linalg.norm(e['s'])); n = back = 0; who = {}
    for yaw, pitch in ((0, 0), (40, 15), (-40, 15), (25, -35), (-25, 35)):
        M = rot((0, 1, 0), yaw) @ rot((1, 0, 0), -pitch); d = Vector(M @ A(0, 0, -1))
        for x in np.linspace(-R, R, 70):
            for y in np.linspace(-R, R, 70):
                q = t.ray_cast(Vector(c + M @ A(x, y, 2 * R)), d)
                if q[0] is not None: n += 1; f = q[2]; b_ = q[1].dot(d) > .08; back += b_; who[(int(r['bone'][i[f, 0]]), int(r['mat'][i[f, 0]]))] = who.get((int(r['bone'][i[f, 0]]), int(r['mat'][i[f, 0]])), 0) + b_
    if back > .004 * n: print(f'   {name}: {back} of {n} rays hit the back of a face; (bone, material): {dict((k, v) for k, v in who.items() if v)}')


def places(e, r): return r['p'].astype(float) / 32767 * e['s'] + e['o']


def posed(e, r, pose):                                           # pose: one number for all the bones, or {bone: number}
    V, N = places(e, r), unocta(r['n'])
    for b, bone in enumerate(e['bones']):
        u = pose.get(b) if isinstance(pose, dict) else pose; k = r['bone'] == b
        if b and u is not None and k.any():
            V[k], N[k] = swing(bone, V[k], u, N[k])
            if 'parent' in bone: V[k], N[k] = swing(e['bones'][bone['parent']], V[k], pose.get(bone['parent']) if isinstance(pose, dict) else pose, N[k])
    return V, N


def extent(e, r): q = [posed(e, r, u)[0] for u in (None, 0, .5, 1)]; return np.r_[np.min([v.min(0) for v in q], 0), np.max([v.max(0) for v in q], 0)]


def solid_mesh(name, V, F, N=None):
    me = bpy.data.meshes.new(name); me.from_pydata(V.astype(F4), [], F.astype(np.int32)); me.polygons.foreach_set('use_smooth', np.ones(len(F), bool))
    if N is not None: me.normals_split_custom_set_from_vertices(N.astype(F4))
    return me


def shadows(e, r, i, deep, pose=.5):                                      # how much of the sky every point sees, half open, on its plate. Cycles works it out
    for o in list(bpy.data.objects): bpy.data.objects.remove(o)
    V, N = posed(e, r, pose); V = V.copy()
    if not deep: V[:, 2] = np.maximum(V[:, 2], .12)
    me = solid_mesh('bake', V, i, N); o = bpy.data.objects.new('bake', me); bpy.context.collection.objects.link(o); a = me.color_attributes.new('ao', 'FLOAT_COLOR', 'POINT'); me.color_attributes.active_color = a; m = bpy.data.materials.new('ao'); m.use_nodes = True; me.materials.append(m); S = 600
    if not deep: put(solid_mesh('plate', A((-S, -S, 0), (S, -S, 0), (S, S, 0), (-S, S, 0)), np.array([(0, 1, 2), (0, 2, 3)])), 'plate')
    sc = bpy.context.scene; w = bpy.data.worlds.get('ao') or bpy.data.worlds.new('ao'); sc.world = w; size = max(e['box'][3] - e['box'][0], e['box'][4] - e['box'][1]); w.light_settings.distance = max(5, min(36, size * .2)); sc.cycles.samples = 400; sc.render.bake.target = 'VERTEX_COLORS'; bpy.context.view_layer.objects.active = o
    for q in bpy.context.view_layer.objects: q.select_set(q == o)
    bpy.ops.object.bake(type='AO', target='VERTEX_COLORS'); c = np.empty(len(V) * 4, F4); a.data.foreach_get('color', c); c = c.reshape(-1, 4)[:, 0].astype(float); bpy.data.objects.remove(o)
    E = np.concatenate([i[:, [0, 1]], i[:, [1, 2]], i[:, [2, 0]]]); n = np.bincount(np.r_[E[:, 0], E[:, 1]], minlength=len(c))
    for _ in range(2): c = c * .55 + .45 * np.bincount(np.r_[E[:, 0], E[:, 1]], np.r_[c[E[:, 1]], c[E[:, 0]]], len(c)) / np.maximum(n, 1)          # no speckles
    return np.clip(np.round(c * 255), 0, 255)


def save(path, pieces):
    at, data, head = 0, [], {}
    for n in [k for k in MAKE if k in pieces]:
        e, r, i = pieces[n]; e = dict(e)
        for k, b in (('v', r.tobytes()), ('i', i.tobytes())): b += b'\0' * (-len(b) % 4); e[k] = [at, *e[k][1:]]; data.append(b); at += len(b)
        head[n] = e
    j = json.dumps({'meshes': head}, separators=(',', ':')).encode(); j += b' ' * (-len(j) % 4); os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
    with open(path + '.new', 'wb') as f: f.write(b'CGR1' + struct.pack('<I', len(j)) + j + b''.join(data))
    os.replace(path + '.new', path); print(f'wrote {path}: {len(head)} pieces, {os.path.getsize(path) / 1e6:.2f} MB', flush=True)


def load(path):
    b = open(path, 'rb').read(); n = struct.unpack('<I', b[4:8])[0]; h = json.loads(b[8:8 + n]); d = 8 + n; o = {}
    for k, e in h['meshes'].items(): o[k] = (e, np.frombuffer(b, REC, e['v'][1], d + e['v'][0]).copy(), np.frombuffer(b, '<u2' if e['i'][2] == 16 else '<u4', e['i'][1], d + e['i'][0]).reshape(-1, 3).copy())
    return o


# ================================================================== the small parts
MAKE = {}
def piece(f): MAKE[f.__name__] = f; return f


def dome(p, z, loc=(0, 0)):                                      # where a part lies on the surface z(x, y), it faces exactly the way the surface does
    n, P, e = p.normals().copy(), p.V[p.F], 1e-3; x, y = P[:, :, 0] - loc[0], P[:, :, 1] - loc[1]; on = np.abs(z(x, y) - P[:, :, 2]) < 2e-3; g = unit(np.stack([-(z(x + e, y) - z(x - e, y)) / (2 * e), -(z(x, y + e) - z(x, y - e)) / (2 * e), np.ones_like(x)], 2)); on &= (n * g).sum(2) > .9; n[on] = g[on]; p.N = n; return p


def inset(P, k):                                                # an outline, smaller by k all round
    P = np.asarray(P, float); a, b = unit(P - np.roll(P, 1, 0)), unit(np.roll(P, -1, 0) - P); t = unit(a + b); return P + np.stack([-t[:, 1], t[:, 0]], 1) * k / np.maximum((t * a).sum(1), .5)[:, None]


def closed(P, n):                                               # a smooth closed outline through a few points, anticlockwise
    P = np.asarray(P, float); Q = np.concatenate([P[-4:], P, P[:4]]); t = np.r_[0, np.cumsum(np.sqrt(np.linalg.norm(np.diff(Q, axis=0), axis=1)))]; q = np.linspace(t[4], t[4 + len(P)], 800); C = cubic(t, Q, q); L = np.r_[0, np.cumsum(np.linalg.norm(np.diff(C, axis=0), axis=1))]; return cubic(t, Q, np.interp(np.arange(n) * L[-1] / n, L, q))


def hexa(r, k=24): a = np.arange(k) * 2 * math.pi / k; h = np.radians((np.degrees(a)) % 60 - 30); q = r * math.cos(math.pi / 6) / np.cos(h); return np.stack([np.cos(a) * q, np.sin(a) * q], 1)          # r to a corner, and a corner at +X


def nut(r, bore, z0, z1, k=24, mat=CHROME):                      # a hexagon with its corners turned down, the way a lathe does it: every flat ends in a curve
    h = hexa(r, k); n = np.linalg.norm(h, axis=1); c = r * .885; lo = np.where(n > c, z1 - (n - c) * .62, z1); ring = lambda q, z: np.c_[h * (q / n)[:, None], z * np.ones(k)]
    return loft(np.array([ring(n, z0), ring(n, lo - .12), ring(np.minimum(n, c) - .25, np.full(k, z1)), ring(np.full(k, bore), z1)]), mat)


def pointer(y0, y1, w, top, deep=.9):                            # a line of light let into a top: the hole to leave for it, and what goes in
    hole = rrect(w, y1 - y0, w / 2, 4) + (0, (y0 + y1) / 2); lit = rrect(w - .44, y1 - y0 - .44, w / 2 - .22, 4) + (0, (y0 + y1) / 2); z = lambda P, k: np.c_[P, top(P[:, 0], P[:, 1]) - k]
    walls = loft(np.array([z(hole, 0), z(hole, deep), z(lit, deep)]), GLOSS); c = lit.mean(0); bar = loft(np.array([z(lit, deep), z(lit, .42), z(inset(lit, .3), .16)]), LIGHT); t = np.c_[inset(lit, .3), z(inset(lit, .3), .16)[:, 2]]; n = len(t); i = np.arange(n); m = np.array([*c, float(top(c[0], c[1])) - .1])
    return hole, join(walls, fuse(bar, Part(np.concatenate([t, m[None]]), np.stack([i, (i + 1) % n, np.full(n, n)], 1), LIGHT)))


def seat(r, body, h, seg=48):                                    # the still ring a knob stands in: a bright bevel, a satin top, a dark gap
    P = [(r, 0), (r, h * .5), (r - h * .22, h * .82), (r - h * .58, h), (body + h * .62, h), (body + h * .36, h * .82), (body + .5, h * .2), (body - 2, .2)]; return turned(P, seg, of=lambda q, z: RUBBER if q < body + .6 else CHROME if r - h * .7 < q < r - h * .08 else BLACK if q > r - .01 else GUN)


@piece
def knob():
    pc = Piece(50, 50, 15); t = pc.bone('turn', 'turn', (0, 0, 0), (0, 0, 1), 0, 360); pc.ring = [(0, (0, 0, 0))]; pc.add(0, seat(25, 20, 2.6, 44)); N = 18
    flute = lambda a, r, z: np.full(len(a), r) - (1.6 * (.5 + .5 * np.cos(N * a)) ** 1.3 if r > 18.2 else 0); skirt = turned([(20, .15), (20, 8.0), (19.4, 9.2), (18.1, 9.9), (16.2, 10.2), (16.1, 9.6)], N * 5, GLOSS, shape=flute)
    top = lambda x, y: 15 - 1.35 * (x * x + y * y) / 12.6 ** 2; hole, line_ = pointer(4.4, 12.2, 2.0, top); rim = turned([(15.9, 9.6), (15.9, 12.4), (15.4, 13.4), (14.5, 13.85), (13.7, 13.75), (13.3, 13.45), (12.6, 13.65)], 44, CHROME)
    face = sheet(circle(44, 12.6), [hole], np.concatenate([circle(30, 9.6, .04), circle(20, 6.3, .07), circle(10, 3), [(0, 0)]]), top, CHROME); pc.add(t, skirt, dome(fuse(rim, face), top), line_); return pc


@piece
def knob_big():
    pc = Piece(92, 92, 22); t = pc.bone('turn', 'turn', (0, 0, 0), (0, 0, 1), 0, 360); pc.ring = [(0, (0, 0, 0))]; pc.add(0, seat(46, 38, 3.4, 56)); n, zs = 96, (4.4, 6.8, 9.2, 11.6, 14.0); a = np.arange(n) * 2 * math.pi / n; R = []
    for j, z in enumerate(zs): r = np.where((np.arange(n) + j) % 2 == 0, 38.0, 36.5) if 0 < j < 4 else np.full(n, 36.7); R.append(np.stack([r * np.cos(a), r * np.sin(a), np.full(n, z)], 1))
    V = np.concatenate(R); F = []
    for j in range(4):
        for i in range(n): k = (i + 1) % n; p, q, r, s = j * n + i, j * n + k, (j + 1) * n + k, (j + 1) * n + i; F += [(p, q, s), (q, r, s)] if (i + j) % 2 == 0 else [(p, q, r), (p, r, s)]
    low = turned([(37.9, .15), (37.9, 3.0), (36.7, 4.4)], 56, GLOSS); ring = turned([(36.7, 14.0), (36.0, 15.0), (36.9, 16.0), (36.9, 19.0), (36.2, 20.8), (34.8, 21.8), (33.2, 21.9), (32.0, 21.1), (31.5, 20.2)], 64, CHROME, lambda r, z: GLOSS if z < 15.5 else CHROME)
    top = lambda x, y: 17.4 + 2.8 * (x * x + y * y) / 31.5 ** 2; hole, line_ = pointer(9.5, 30, 2.6, top, 1.2); face = sheet(circle(64, 31.5), [hole], np.concatenate([circle(40, 25, .03), circle(28, 18, .05), circle(18, 11, .1)]), top, STEEL); dome(face, top); hub = turned([(6.4, 17.2), (6.4, 18.8), (5.6, 19.5), (3, 19.9), (.01, 20)], 24, CHROME); pc.add(t, low, Part(V, F, GUN), ring, face, hub, line_); return pc


@piece
def knob_small():
    pc = Piece(30, 30, 11); t = pc.bone('turn', 'turn', (0, 0, 0), (0, 0, 1), 0, 360); pc.ring = [(0, (0, 0, 0))]; pc.add(0, seat(15, 12, 2.0, 40)); top = lambda x, y: 11 - .7 * (x * x + y * y) / 64; hole, line_ = pointer(2.4, 7.5, 1.6, top, .8)
    side = turned([(12, .15), (11.7, 6.0), (11.1, 6.9)], 40, GLOSS); ring = turned([(11.1, 6.9), (11.6, 7.4), (11.6, 8.5), (11.1, 9.5), (10.2, 10.0), (9.4, 9.8)], 40, CHROME); edge = turned([(9.4, 9.7), (9.0, 10.1), (8, 10.3)], 40, GLOSS); face = sheet(circle(40, 8), [hole], np.concatenate([circle(20, 5, .1), circle(8, 2)]), top, GLOSS); pc.add(t, side, ring, dome(fuse(edge, face), top), line_); return pc


@piece
def selector():
    pc = Piece(44, 44, 14); t = pc.bone('turn', 'turn', (0, 0, 0), (0, 0, 1), 0, 360); pc.ring = [(0, (0, 0, 0))]; pc.add(0, seat(22, 17, 2.6)); pc.add(t, turned([(17, .15), (17, 3.0), (16.3, 4.2), (14.8, 4.9), (3, 5.0)], 48, GLOSS), turned([(14.0, 4.9), (13.9, 5.6), (13.1, 5.6), (13.0, 4.9)], 48, CHROME))
    half = [(2.5, 15.6), (3.7, 12.4), (3.6, 7), (3.5, 0), (4.0, -6), (4.9, -11), (4.4, -14.6), (2.3, -16.3)]; P = closed([(0, 16.6)] + [(-x, y) for x, y in half] + [(0, -16.6)] + half[::-1], 48)
    hole, line_ = pointer(3.4, 14.4, 1.7, lambda x, y: 0 * x + 14, 1.0); pc.add(t, plate(lambda k: inset(P, k), [(-1.6, 4.8), (-.5, 6.4), (0, 8.8), (.3, 12.6), (.75, 13.6), (1.5, 14.0)], BLACK), sheet(inset(P, 1.5), [hole], [(0, -12), (0, -6), (0, 0)], lambda x, y: 0 * x + 14, CHROME), line_); return pc


@piece
def pad():
    pc = Piece(40, 40, 9); d = pc.bone('press', 'move', (0, 0, 0), (0, 0, -1), 0, 4); pc.add(0, plate(box(40, 40, 6.5, 5), [(0, 0), (0, 3.4), (.35, 4.4), (1.1, 5.0), (2.2, 5.0), (2.75, 4.7), (3.0, 4.0), (3.0, .25), (6, .25)], mats=[BLACK] + [CHROME] * 5 + [GLOSS, RUBBER]))
    pc.add(d, plate(box(33.0, 33.0, 4.6, 5), [(0, .4), (0, 6.2), (.28, 7.3), (1.0, 8.1), (2.0, 8.55)], RUBBER), plate(box(29.0, 29.0, 2.9, 5), [(0, 8.55), (2.2, 8.86)], LIGHT, cap=LIGHT, apex=9.0)); return pc


@piece
def button():
    pc = Piece(36, 20, 7); d = pc.bone('press', 'move', (0, 0, 0), (0, 0, -1), 0, 3); pc.add(0, plate(box(36, 20, 5, 5), [(0, 0), (0, 2.8), (.35, 3.7), (1.0, 4.2), (1.7, 4.2), (2.2, 3.9), (2.4, 3.3), (2.4, .25), (5, .25)], mats=[BLACK] + [CHROME] * 5 + [GLOSS, RUBBER]))
    S = box(30.4, 14.4, 2.8, 5); z = lambda x, y: 7 - .6 * (np.abs(y) / 6) ** 2 - .3 * (x / 14) ** 2; o, o2, c = S(.8), S(1.7), circle(20, 2.75); on = lambda P: np.c_[P, z(P[:, 0], P[:, 1])]
    cap = fuse(plate(S, [(0, .4), (0, 4.9), (.25, 5.7)], GLOSS), loft(np.array([np.c_[S(.25), np.full(len(o), 5.7)], np.c_[o, np.full(len(o), 6.2)], on(o2)]), GLOSS), sheet(o2, [c], [(x, y) for x in (-11, -6, 6, 11) for y in (-2.6, 0, 2.6)], z, GLOSS))
    pc.add(d, dome(cap, z), loft(np.array([on(c), np.c_[circle(20, 2.55), np.full(20, 7.1)], np.c_[circle(20, 2.2), np.full(20, 6.9)]]), CHROME), turned([(2.2, 6.7), (1.9, 7.0), (1.1, 7.15), (.01, 7.2)], 20, LIGHT)); return pc


@piece
def switch():
    pc = Piece(22, 34, 22); t = pc.bone('lever', 'turn', (0, 0, 3.5), (1, 0, 0), -18, 18); pc.add(0, plate(box(22, 34, 3.2, 3), [(0, 0), (0, 1.0), (.45, 1.5), (.9, 1.6)], GUN, cap=GUN, mats=[BLACK, CHROME, CHROME]), nut(10.6, 6.4, 1.6, 5.2))
    P = [(6.2, 5.0), (6.3, 5.7), (5.6, 6.3), (6.3, 6.9), (5.6, 7.5), (6.1, 8.2), (5.4, 9.1), (4.4, 8.8), (4.2, 4.0), (1, 4.0)]; pc.add(0, turned(P, 20, STEEL, lambda r, z: RUBBER if r < 4.3 else STEEL))
    pc.add(t, turned([(1.9, 4.2), (2.1, 9.5), (3.3, 16), (3.8, 18.8), (3.5, 20.6), (2.3, 21.6), (.01, 22)], 16, CHROME)); return pc


@piece
def screw():
    k = 36; C = lambda r, z: np.c_[circle(k, r), np.full(k, z)]; H = lambda r, z: np.c_[hexa(r, k), np.full(k, z)]; pc = Piece(14, 14, 3); pc.add(0, loft(np.array([C(7, 0), C(7, 1.6), C(6.6, 2.5), C(5.7, 3.0), H(4.4, 3.0), H(3.95, 2.6), H(3.95, .7)]), mats=[BLACK, CHROME, CHROME, STEEL, CHROME, BLACK]), loft(np.array([H(3.95, .7), H(2, .45)]), RUBBER, ends=(False, True))); return pc


def tri(r, pen, seg=5, a0=90): return np.concatenate([[(r * math.cos(math.radians(a)) + pen * math.cos(b), r * math.sin(math.radians(a)) + pen * math.sin(b)) for b in np.radians(np.linspace(a - 60, a + 60, seg + 1))] for a in (a0, a0 + 120, a0 + 240)])          # a triangle drawn with a round pen


@piece
def bolt():
    pc = Piece(16, 16, 4); pc.add(0, turned([(8, 0), (8, .7), (7.4, 1.25), (3, 1.3)], 36, GUN, lambda r, z: CHROME if 7.4 < r < 7.9 else GUN)); T = lambda k: tri(4.15 - k * .55, 2.75 - k * .45); pc.add(0, plate(T, [(0, 1.2), (0, 2.6), (.4, 3.3), (1.1, 3.7), (2.0, 3.8)], CHROME, cap=CHROME, apex=4.0).move((0, -.35, 0))); return pc


@piece
def jack():
    pc = Piece(24, 24, 8, deep=10.0); pc.add(0, nut(12, 8.2, 0, 5.4, mat=STEEL), turned([(8.1, 5.2), (8.1, 5.8), (7.5, 6.2), (8.1, 6.6), (8.1, 7.3), (7.4, 8.0), (6.4, 8.0), (5.7, 7.3), (5.6, 2.2)], 24, CHROME))
    pc.add(0, turned([(5.6, 2.2), (5.0, 1.8), (5.0, -.2), (5.6, -.6)], 24, LIGHT), turned([(5.6, -.6), (5.6, -10), (.01, -10)], 24, RUBBER), turned([(5.5, -2.4), (4.4, -2.9), (4.4, -4.2), (5.5, -4.7)], 24, CHROME)); return pc


@piece
def led(): pc = Piece(8, 8, 3); pc.add(0, turned([(4, 0), (4, 1.1), (3.75, 1.7), (3.3, 1.95), (2.95, 1.6), (2.9, .9)], 28, CHROME), turned([(2.9, .8), (2.85, 1.6), (2.4, 2.35), (1.5, 2.85), (.01, 3)], 20, LIGHT)); return pc


@piece
def vent():
    pc = Piece(64, 22, 3); pc.add(0, plate(box(64, 22, 4.5, 5), [(0, 0), (0, 2.1), (.3, 2.7), (.8, 3.0), (1.4, 3.0), (1.9, 2.7), (2.1, 2.2), (2.1, .1)], mats=[BLACK] + [CHROME] * 5 + [GLOSS]), sheet(rrect(59.8, 17.8, 2.4, 5), z=lambda x, y: 0 * x + .1, mat=RUBBER))
    for i in range(5):                                           # each stands up along its right edge, and the light slides down it
        h, f = 7.7, lambda a, b, z: ((i - 2) * 10.7 + a + b * .42, b, z); R = np.array([[f(a, y, max(.12, z - e)) for a, z in ((-4.2, .12), (2.9, 2.45), (3.35, 2.6), (3.75, 2.35), (4.0, .12))] for y, e in ((-h, 9), (-h + .02, .5), (-h + .5, 0), (h - .5, 0), (h - .02, .5), (h, 9))]); p = loft(R.transpose(1, 0, 2)[:, ::-1], BLACK, close=False, mats=[GUN, CHROME, CHROME, BLACK]); pc.add(0, p)
    return pc


MARK = [[(387.5, 212.5), (611.5, 212.5), (499.5, 406.5)], [(172.5, 444.5), (172.5, 668.5), (366.5, 556.5)], [(826.5, 444.5), (826.5, 668.5), (632.5, 556.5)]]          # Chimera's three triangles, as drawn


def mark(wide, pen=66.5, seg=4):                                 # their outlines, so wide in all: a function of how far in from the edge
    k = wide / 787.0; o = []
    for t in MARK:
        p = [((x - 500) * k, (440.5 - y) * k) for x, y in t]; a = sum(p[i][0] * p[(i + 1) % 3][1] - p[(i + 1) % 3][0] * p[i][1] for i in range(3)); p = p if a > 0 else p[::-1]
        def f(d, p=p):
            q = []
            for i in range(3):
                u, v = A(*p[i]) - p[i - 1], A(*p[(i + 1) % 3]) - p[i]; a1, a2 = math.atan2(-u[0], u[1]), math.atan2(-v[0], v[1]); a2 += 2 * math.pi * (a2 < a1); q += [(p[i][0] + (pen * k - d) * math.cos(b), p[i][1] + (pen * k - d) * math.sin(b)) for b in np.linspace(a1, a2, seg + 1)]
            return np.array(q)
        o.append(f)
    return o


@piece
def logo():
    pc = Piece(44, 41, 8)
    for i, f in enumerate(mark(44)): pc.add(0, plate(f, [(0, 0), (0, 1.6), (.3, 2.15), (.75, 2.0)], BLACK), plate(f, [(.7, 1.9), (.95, 2.35), (1.35, 2.35), (1.55, 1.9)], LIGHT, i), plate(f, [(1.5, 1.6), (1.5, 4.0), (1.75, 4.7), (2.3, 5.1)], CHROME, cap=CHROME, apex=8.0))
    return pc


# ================================================================== the beasts
def horn(pts, rad, rings=14, first=.02, last=.80, deep=.17, keel=.14, k=18, tip=7, up=(0, 0, 1), bright=.8):        # a ridged horn: sheath after sheath, each flaring to a lip and stepping in to the next, running out into a smooth bright tip
    at, dip = [0.0], [0.0]
    for i in range(rings):
        a, b = (first + (last - first) * ((i + q) / rings) ** .92 for q in (0, 1)); at += [a + (b - a) * q for q in (0, .45, .80, .93)]; dip += [1, .42, 0, .10]
    at += list(last + (1 - last) * np.linspace(0, 1, tip + 1) ** .9); dip += [.9, .35] + [0.0] * (tip - 1); at, dip = np.array(at), np.array(dip)
    def sec(t, r): j = int(np.argmin(np.abs(at - t))); a = math.pi / 2 + np.arange(k) * 2 * math.pi / k; f = 1 + keel * np.exp(-(((a - math.pi / 2 + math.pi) % (2 * math.pi) - math.pi) / .36) ** 2) * (1 - t * .6) - deep * dip[j] * (1 - .5 * max(0, t) ** 2) * (1 + .45 * np.sin(a)); return np.stack([np.cos(a), np.sin(a)], 1) * (max(r, .12) * f)[:, None]
    return sweep(pts, rad, sec, up=up, at=at, mats=[CHROME if t > bright else BLACK for t in (at[1:] + at[:-1]) / 2], ends=(True, True))


def blade(pts, wide, thick=.34, up=(0, 0, 1), n=12, mat=BLACK, edge=.5, lean=0.0, back=.6, at=None, glow=0):        # a blade: a spine down its front, a narrow flat along either edge that catches the light. thick: its height as a share of half its width. lean: the spine off the middle
    def sec(t, r): w, h, e = max(r, .1), max(r * thick, .07), min(edge, r * .3) / 2; c = lean * w; return np.array([(w, -e), (w, e), (c + .07 * w, h), (c - .07 * w, h), (-w, e), (-w, -e), (c - .1 * w, -h * back), (c + .1 * w, -h * back)])
    return sweep(pts, wide, sec, n, up, mat, glow, (True, True), at=1 - (1 - np.linspace(0, 1, n)) ** 1.15 if at is None else at)


def fang(base, tip, r, bow=(0, 0, 0), k=10, n=8, mat=CHROME, flat=1.0, edge=.22, up=None, blunt=.06, root=False):        # a tooth or a claw: round where it grows, with an edge down its inner side, curved by bow
    a, b, w = A(*base), A(*tip), A(*bow); pts = [a, a + (b - a) * .35 + w * .75, a + (b - a) * .7 + w * .8, b]; up = -w if up is None and np.linalg.norm(w) > 1e-6 else (A(0, 0, 1) if up is None else A(*up)); t = np.linspace(0, 1, n) ** .85
    prof = lambda t: (1 - t ** 1.7) * (1 - blunt) + blunt; R = [r * prof(q) for q in np.linspace(0, 1, 9)]; R[-1] = r * blunt; ph = np.arange(k) * 2 * math.pi / k
    def sec(t, q): f = 1 + edge * np.exp(-((ph - math.pi * 1.5) / .5) ** 2); return np.stack([np.cos(ph) * q * flat * f, np.sin(ph) * q * f], 1)
    c = line(pts, 9)[0]; return sweep(c, R, sec, up=up, at=t, mat=mat, ends=(root, True))


@piece
def goat():
    pc = Piece(210, 190, 80); jaw = pc.bone('jaw', 'turn', (0, -10, 1), (1, 0, 0), 0, 22); eye, see = A(25.5, 0, 41), unit(A(.50, .10, .86)); R = facing(see, (-.28, 1, 0))
    face = Worm([(0, 26, 20), (0, 8, 37), (0, -18, 50), (0, -42, 60), (0, -60, 66)], [23, 25, 19, 13.5, 9], up=(0, .5, .86)); nasal = Worm([(0, 24, 47), (0, 4, 59), (0, -20, 68), (0, -42, 75), (0, -54, 77)], [6, 9, 7.5, 6, 1.5], up=(0, .42, .9))
    brow = Worm([(3, -19, 65), (9, -7, 65), (18, 10, 61), (32, 20, 50), (48, 19, 38), (66, 9, 25)], [1.5, 5.5, 7.5, 8, 6.8, .8], up=[(-.3, .3, .9), (-.3, .35, .9), (-.2, .6, .75), (0, .75, .65), (.2, .75, .65), (.2, .75, .65)])
    cheek = Worm([(41, 4, 28), (37, -14, 35), (26, -32, 46), (16.5, -48, 56), (10, -60, 62)], [2, 6.5, 6, 5, 2.5], up=(.62, .1, .78)); prong = Worm([(12, -42, 60), (10.5, -56, 66), (6.5, -68, 68), (2.4, -76, 66)], [4, 5, 4.4, 1], up=(.35, .1, .93))
    def skull(p):
        q = p.both(.8); d = face(q, lambda u, v, t, r: oval(u, v, r, r * .84)); d = smin(d, egg(q.to((0, 10, 22)), 28, 24, 24), 8); d = smin(d, nasal(q, lambda u, v, t, r: ridge(u, v, r, r * .6)), 3); d = smin(d, hoop(q.to(eye, R), 13.2, 4.2, 1.1), 5); d = smin(d, cheek(q, lambda u, v, t, r: ridge(u, v, r, r * .6)), 3.5)
        d = cut(d, egg(q.to((17.5, -31, 66), rot((0, 0, 1), -24)), 4.6, 15, 9), 2); d = cut(d, egg(q.to(eye + see * 5, R), 13.2, 9.6, 14), 1.4); d = smin(d, brow(q, lambda u, v, t, r: ridge(u, v, r, r * .5)), 2)
        d = cut(d, egg(q.to((4.6, -58.5, 74), rot((0, 0, 1), 10)), 3.9, 10, 12), 1.2); d = smin(d, prong(q, lambda u, v, t, r: ridge(u, v, r, r * .8)), 1.5); d = cut(d, egg(q.to((36, -36, 22)), 13, 24, 18), 6); return smax(d, -(p.z + 2), .5)
    pc.add(0, cast(skull, (-70, -84, -2), (70, 46, 82), 7000, both=True)); T = facing((.22, .05, 1), (-.34, 1, 0)); ball_ = turned([(1, -.5), (.97, 0), (.78, .55), (.42, .9), (.01, 1)], 20, LIGHT); ball_.V *= (8.6, 5.6, 4.2); slit = turned([(1, -2.0), (1, .9), (.75, 1.25), (.01, 1.4)], 16, GLASS); slit.V *= (4.4, 1.05, 1); pc.add(0, twin(ball_.move(eye + (.6, -.8, -8), T)), twin(slit.move(eye + (1.2, -.6, -4.7), T)))
    pc.add(0, twin(horn([(13, 14, 30), (18, 38, 43), (37, 68, 50), (66, 81.5, 46), (91, 66, 38), (99, 38, 36), (92, 12, 42)], [15.8, 15.4, 13.4, 10.8, 7.8, 4.6, .5], up=[(-.3, .2, 1), (-.4, .2, 1), (-.3, .6, .9), (0, .9, .7), (.5, .6, .7), (.7, .1, .7), (.7, 0, .7)])))
    pc.add(0, blade([(0, 2, 59), (0, 20, 59), (0, 38, 58), (0, 58, 52)], [1, 6.5, 5, .4], .7, (0, .1, 1), 12))
    side = Worm([(28, -6, 8), (27, -22, 20), (19.5, -42, 36), (9, -60, 50), (0, -66, 54)], [7, 7, 6.2, 6, 6], up=(0, .5, .86))
    pc.add(jaw, cast(lambda p: smax(side(p.both(.8), lambda u, v, t, r: oval(u, v, r * .74, r)), -(p.z + 2), .5), (-38, -76, -2), (38, 6, 64), 1300, both=True))
    for x0, x1, y1, z1, w in ((0, 0, 86, 47, 4.4), (5.5, 7, 81, 45, 3.6), (11, 14, 74, 41, 3.0)):
        b = blade([(x0, -60 + x0 * .3, 51 - x0 * .4), (x0 * 1.1, -70 + x0 * .4, 55 - x0 * .4), (x1, -y1, z1)], [w * .8, w, .3], .55, (x0 * .04, .3, .95), 8); pc.add(jaw, b if x0 == 0 else twin(b))
    for i in range(4): x = 1.6 + 3.1 * i; pc.add(jaw, twin(fang((x, -62 + i * 1.2, 54 - i * 1.3), (x * 1.05, -60.5 + i * 1.5, 64 - i * 1.6), 1.75, (0, -1.0, .3), 8, 4, flat=.95, blunt=.5)))
    for i in range(6): t = i / 5; pc.add(0, twin(fang((16.2 - 5.4 * t, -26 - 22 * t, 46 + 12.5 * t), (19.2 - 5.8 * t, -38 - 21 * t, 38.5 + 13 * t), 3.1 - .5 * t, (.8, 0, 0), 8, 4, blunt=.5, root=True)))
    return pc


@piece
def gullet():
    pc = Piece(220, 220, 90); up = pc.bone('upper', 'turn', (0, 0, 6), (-1, 0, 0), 0, 34); lo = pc.bone('lower', 'turn', (0, 0, 6), (1, 0, 0), 0, 34); tilt = math.radians(33)
    arch = lambda a, r: A(r * math.sin(math.radians(a)), r * math.cos(math.radians(a)) * .86 * math.sin(tilt), 6 + r * math.cos(math.radians(a)) * .86 * math.cos(tilt))          # a half ring from hinge to hinge, leaning out over the throat. a: 0 in front, 90 at a hinge
    out = lambda a: unit(arch(a, 100) - A(0, 0, 6)); nrm = A(0, math.cos(tilt), -math.sin(tilt)); W = (-90, -70, -45, -20, 0, 20, 45, 70, 90)
    gum = Worm([arch(a, 85) for a in W], [7, 9.5, 11.5, 12.5, 13, 12.5, 11.5, 9.5, 7], up=[nrm] * 9, n=60); lip = Worm([arch(a, 94) + nrm * 5 for a in W], [3, 6, 8, 9.5, 10.5, 9.5, 8, 6, 3], up=[unit(nrm * .5 + out(a)) for a in W], n=60)
    fold = {k: Worm([arch(a, 85 - 12.6 * math.cos(k)) - nrm * 12 * math.sin(-k) for a in W], [1, 2.0, 2.4, 2.6, 2.6, 2.6, 2.4, 2.0, 1], n=60) for k in (-.62, -.02)}          # two lips run along the inside of the gum
    sets = {up: [(6.5, 45, 5.8, 0), (18, 50, 6.4, 0), (32.5, 70, 10.2, 1), (47.5, 47, 6.9, 0), (59.5, 43, 6.4, 0), (70.5, 33, 5.4, 0), (80, 22, 4.2, 0)], lo: [(0, 42, 5.6, 0), (11.8, 46, 6.0, 0), (24.5, 62, 9.4, 1), (41, 48, 6.9, 0), (54, 44, 6.6, 0), (65.5, 36, 5.8, 0), (75.5, 25, 4.6, 0)]}
    for bone, teeth in sets.items():
        def jaw(p):
            q = p.both(.5); d = gum(q, lambda u, v, t, r: oval(u, v, r * .80, r)); d = smin(d, lip(q, lambda u, v, t, r: ridge(u, v, r, r * .62)), 4)
            for k in (-.62, -.02): d = smin(d, fold[k](q), 1.6)
            return smax(d, -(p.z + 2), .5)
        o = [cast(jaw, (-112, 0, -2), (112, 90, 92), 3100, both=True)]
        for a, ln, r, big in teeth: b = arch(a, 86 if bone == up else 81) - nrm * 5; f = fang(b, b + unit(-nrm - out(a) * (.42 if big else .36)) * ln, r, out(a) * ln * (.17 if big else .11), 12 if big else 8, 8 if big else 6, edge=.2, flat=.86); o += [f] if a == 0 else [f, f.flip()]
        for a, ln, w in ((0, 30, 7), (13.5, 27, 6.4), (27, 29, 6.6), (40.5, 24, 5.8), (54, 21, 5.2), (67, 16, 4.2)):              # a mane
            f = out(a) * .5 + nrm * .86 + A(math.sin(math.radians(a)) * .35, 0, 0); b = arch(a, 93) + nrm * 6; m = blade([b, b + f * ln * .5 + out(a) * 2.5, b + f * ln - out(a) * 1.5], [w * .9, w, .3], .5, out(a) - nrm * .6, 6); o += [m] if a == 0 else [m, m.flip()]
        o = join(o); pc.add(bone, o if bone == up else Part(o.V * (1, -1, 1), o.F[:, ::-1], o.mat, o.glow, o.N[:, ::-1] * (1, -1, 1)))
    pc.add(0, turned([(103, -.5), (103, 2.6), (101.5, 4.6), (98, 5.6), (92, 5.6), (89, 4.4), (84, 4.4), (81, 5.6), (77, 5.6), (74, 3.4)], 64, GUN, lambda r, z: CHROME if 98 < r < 103 or 77 < r < 81.1 else BLACK if 84 <= r < 89.1 else GUN), turned([(76, 4.0), (40, 2.2), (14, 1.2), (.01, 1.2)], 40, LIGHT))
    for R, w, z in ((69, 5.6, 15), (58.2, 5.2, 13), (48, 4.8, 11), (38.6, 4.4, 9), (29.8, 4.0, 7.4), (21.8, 3.6, 6)): pc.add(0, turned([(R + w, z - 6), (R + w * .8, z - .6), (R + w * .1, z + 1.4), (R - w * .7, z - 1.2), (R - w, z - 6)], 48, BLACK))
    for a in range(15, 360, 30): pc.add(0, loft(np.array([np.c_[circle(6, q, math.radians(a)) + (95 * math.cos(math.radians(a)), 95 * math.sin(math.radians(a))), np.full(6, z)] for q, z in ((3.2, 5.0), (3.2, 7.6), (2.5, 8.3))]), CHROME, ends=(False, True)))
    hub = turned([(13, -8), (13, 7), (11, 9), (7, 9), (6, 7.5), (4.2, 7.5), (3.6, 9.6), (.01, 10.4)], 24, GUN, lambda r, z: CHROME if 6.5 < r < 12.9 and z > 7.5 or r < 4.3 else GUN); pc.add(0, twin(hub.move((94.5, 0, 7), rot((0, 1, 0), 90)))); return pc


def scaled(rings, u, mat=SCALES, seam=None):                     # a skin of scales through rings of points. u: how many scales in, at every ring. The page's picture repeats after fourteen; v goes once round and its seam is at the first point of a ring
    p = loft(rings, mat, ends=(False, False)); k = len(rings[0]); row, col = p.F // k, p.F % k; u = np.asarray(u, float); base = np.floor(u[row.min(1)] / 14 + 1e-6)[:, None] * 14; p.UV = np.stack([(u[row] - base) * 16, np.where((col == 0) & ((col.max(1) - col.min(1)) > k / 2)[:, None], 255, col * 256 / k)], 2); return p


@piece
def ouroboros():
    pc = Piece(210, 210, 46); sn = pc.bone('snake', 'turn', (0, 0, 0), (0, 0, 1), 0, 360); pc.ring = [(0, (0, 0, 0))]; R0, th, zc, ph = 81.0, math.radians(116), 20.0, math.radians(24)          # the head lies on the ring and looks clockwise; its crown leans outward and a little towards you
    def bend(a, u, w, f=ph, dr=0, dz=0): r, z, t = R0 + dr + u * np.cos(f) - w * np.sin(f), zc + dz + u * np.sin(f) + w * np.cos(f), th - np.asarray(a, float) / R0; r, z, t = np.broadcast_arrays(r, z, t); return np.stack([r * np.cos(t), r * np.sin(t), z], -1)          # along, up and to the side of the head's middle -> where that is in the world
    def flat(p):                                                  # and back
        r = np.sqrt(p.x * p.x + p.y * p.y); t = np.arctan2(p.y, p.x); a = F4(R0) * ((F4(th) - t + F4(math.pi)) % F4(2 * math.pi) - F4(math.pi)); q, z = r - F4(R0), p.z - F4(zc); u, w = q * F4(math.cos(ph)) + z * F4(math.sin(ph)), z * F4(math.cos(ph)) - q * F4(math.sin(ph)); c = A((a.min() + a.max()) / 2, (u.min() + u.max()) / 2, (w.min() + w.max()) / 2); return At(a, u, w, c, math.sqrt(sum(((v.max() - v.min()) / 2) ** 2 for v in (a, u, w))))
    L = 2 * math.pi * R0 - 30; run = lambda k, v: (lambda s: even(k, v, np.atleast_1d(np.asarray(s, float)))); fat = run([0, 30, 80, 200, 330, 420, L - 22, L], [16, 18.6, 19.2, 17.2, 13.4, 10.4, 7.6, 2.0]); twist = run([0, 18, 90, L - 60, L - 25, L], [24, 24, 46, 46, 24, 24]); low = run([0, 60, 200, 330, 420, L - 26, L], [0, 0, -2, -5.8, -8.6, -4.0, -5]); inn = run([0, L - 70, L - 24, L], [0, 0, -9.5, -11])
    skin_ = lambda s, g, k=1.0: bend(-s, np.cos(g) * fat(s)[0] * k, np.sin(g) * fat(s)[0] * k, math.radians(twist(s)[0]), inn(s)[0], low(s)[0])          # a point of the body: how far behind the head, which way round it
    S = np.linspace(0, L, 2000); size = 1.7 + .25 * fat(S); U = np.r_[0, np.cumsum((1 / size[1:] + 1 / size[:-1]) / 2 * np.diff(S))]; rows = np.unique(np.round(np.r_[np.arange(0, U[-1], .74), np.arange(0, U[-1], 14), U[-1]], 4)); rows = rows[np.r_[True, np.diff(rows) > .2]]; k = 18; g = math.pi - np.arange(k) * 2 * math.pi / k
    pc.add(sn, scaled(np.array([skin_(s, g, 1 + .10 * np.exp(-(g / .35) ** 2)) for s in np.interp(rows, U, S)]), rows)); n = int(U[-1] / 1.1); g = math.pi + np.linspace(.95, -.95, 6)
    tuck = np.array([.93, 1, 1, 1, 1, .93]); pc.add(sn, loft(np.array([skin_(float(np.interp((i + f) * U[-1] / n, U, S)), g, q * tuck) for i in range(n) for f, q in ((.0, 1.012), (.84, 1.08), (.97, 1.04))]), CHROME, close=False)); s = 30.0          # plates along the belly, which is the ring's inner side
    while s < L - 62:                                            # a crest down the back
        b = fat(s)[0]; h = 2.4 + b * .36; l = 3.2 + b * .44; T = math.radians(twist(s)[0]); P = np.array([bend(-s + a, u, w, T, 0, low(s)[0]) for a, u, w in ((l * .95, b * .98, 0), (0, b * .9, b * .17), (0, b * .9, -b * .17), (-l * .75, b, 0), (-l * .95, b + h, 0), (-l * .05, b + h * .55, 0))]); pc.add(sn, Part(P, [(0, 5, 1), (0, 2, 5), (1, 5, 4), (2, 4, 5), (1, 4, 3), (2, 3, 4)], BLACK)); s += l * 1.3
    crown = (0, 1, 0); top = Worm([(-14, 0, 0), (2, 4.5, 0), (18, 7, 0), (34, 5.5, 0), (49, 2, 0), (58, -2.5, 0)], [16, 18, 17, 13, 8.5, 3.5], up=crown); under = Worm([(-8, -8, 0), (8, -13.5, 0), (24, -18.5, 0), (40, -21, 0), (51, -19.5, 0)], [12.5, 13, 10.5, 7.5, 2.6], up=crown); spine = Worm([(-26, 18, 0), (-6, 21, 0), (14, 22.4, 0), (34, 16.4, 0), (50, 7.6, 0), (60, -1, 0)], [3, 7, 8, 6.5, 5, 1], up=crown)
    brow = Worm([(48, 5, 5), (37, 10.5, 10.5), (24, 14, 14.5), (6, 16, 17), (-12, 19.5, 18), (-34, 20, 13)], [1.5, 5, 7, 6.5, 5, .4], up=[(0, .62, .78)] * 6); lip = Worm([(54, -5, 3.5), (40, -4.5, 8.5), (24, -4.5, 13.5), (6, -5, 17.5), (-12, -7, 18.5), (-32, -6, 14)], [1, 3.6, 4.4, 6.2, 5.6, .4], up=(0, .1, 1)); jowl = Worm([(44, -20, 5), (28, -17.5, 10), (10, -14, 14.5), (-8, -14.5, 16), (-26, -17, 12)], [1, 3.4, 5, 4.4, .4], up=(0, -.25, 1)); eye = A(25, 5.2, 12.6)
    def head(p):
        f = flat(p); q = At(f.x, f.y, np.sqrt(f.z * f.z + F4(.5)), A(f.c[0], f.c[1], abs(f.c[2])), f.r + .7); d = top(q, lambda u, v, t, r: oval(u, v, r, r * (F4(.80) - F4(.14) * t))); d = smin(d, spine(q, lambda u, v, t, r: ridge(u, v, r, r * .5)), 2.5); d = cut(d, egg(q.to((28, -11.5, 0), rot((0, 0, 1), -6)), 38, 9.8, 30), 1.5); d = smin(d, under(q, lambda u, v, t, r: oval(u, v, r, r * (F4(.5) + F4(.1) * t))), 3)
        d = smin(d, lip(q, lambda u, v, t, r: ridge(u, v, r, r * .55)), 2); d = smin(d, jowl(q, lambda u, v, t, r: ridge(u, v, r, r * .5)), 2); d = cut(d, egg(q.to(eye + (0, 0, 3.4)), 9, 6.2, 7.5), 1); d = smin(d, brow(q, lambda u, v, t, r: ridge(u, v, r, r * .55)), 1.6); d = cut(d, egg(q.to((53, 3.0, 4.6), rot((0, 0, 1), -25)), 3.4, 1.7, 3), .8); return smax(d * F4(.8), -(p.z + 2), .5)
    pc.add(sn, cast(head, (-94, 34, -2), (64, 109, 50), 5500, least=40)); place = lambda f: Part(bend(*f.V.T), f.F, f.mat, f.glow)
    for sg in (1, -1):
        for m, z, q in ((LIGHT, -1.6, (5.8, 4.3, 3.2)), (GLASS, .6, (1.15, 3.7, 1.4))): b = turned([(1, -.6), (.95, 0), (.7, .6), (.01, 1)], 14, m); b.V = (b.V * q) @ rot((0, 0, 1), -10).T * (1, 1, sg) + eye * (1, 1, sg) + (0, 0, z * sg); b.F = b.F if sg > 0 else b.F[:, ::-1]; pc.add(sn, place(b))
        for a, u, w, ln, r in ((48, -2.6, 6.0, -17, 3.0), (39, -3.4, 9.0, -8, 2.1), (32.5, -3.6, 11.2, -7, 2.0), (26, -3.6, 13.0, -6.4, 1.9), (19.5, -3.6, 14.6, -5.6, 1.7), (45, -18, 4.6, 12, 2.4), (37.5, -18, 7.0, 7.5, 1.9), (30.5, -16.6, 8.8, 6.6, 1.8), (23.5, -14.8, 10.4, 6, 1.6)): pc.add(sn, place(fang((a, u, w * sg), (a - abs(ln) * .25, u + ln, w * sg * .94), r, (abs(ln) * .15, 0, 0), 8, 6, edge=.15)))
    pc.add(0, turned([(101, 0), (101, 1.2), (100, 2), (97, 2), (95.5, .6), (66.5, .6), (65, 2), (62, 2), (61, 1.2), (61, 0)], 72, GUN, lambda r, z: RUBBER if 66.4 < r < 95.6 else CHROME if r > 99.9 or r < 62.1 else GUN)); return pc


def gem(size, at, R=None, mat=LIGHT, glow=0, seg=18):            # a shallow dome: an eye, a lens
    p = turned([(1, -.5), (.97, 0), (.78, .55), (.42, .9), (.01, 1)], seg, mat, glow=glow); p.V *= size; return p.move(at, R)


def hound():                                                     # one hell-hound's skull: what is still, and what hangs on its jaw
    eye, see = A(20.5, 9.5, 44), unit(A(.34, .04, .94)); R = facing(see, (-.50, 1, 0)); up_ = (0, .86, .50)
    snout = Worm([(0, 14, 33), (0, 5, 48), (0, -4, 60), (0, -10, 69)], [21, 17.5, 14.5, 12.5], up=up_); nasal = Worm([(0, 34, 38), (0, 20, 54), (0, 7, 66), (0, -2.5, 74.5)], [4, 9, 9, 7.5], up=up_); flew = Worm([(5, -10, 75), (11.5, -9, 72.5), (16.5, -10, 62), (21, -9, 50), (26, -6, 40)], [2, 6.4, 6, 5.5, 1], up=[(.2, .25, .95), (.5, .25, .8), (.9, .2, .35), (.9, .2, .35), (.9, .2, .35)])
    arch = Worm([(22, -6, 48), (34, -3, 44), (44, 3, 31), (47, 10, 17), (41, 13, 5)], [2, 6, 7.5, 7, 4], up=[(.45, .15, .88), (.5, .2, .84), (.72, .25, .65), (.95, .2, .25), (1, 0, 0)]); brow = Worm([(3, 2, 68), (9.5, 12.5, 64), (20, 20.5, 56), (32, 24, 43), (43, 27, 28), (53, 33, 14)], [1, 5, 7.2, 7.4, 6, .5], up=[(-.25, .35, .9), (-.2, .4, .9), (0, .55, .83), (.25, .6, .75), (.3, .5, .8), (.3, .4, .85)])
    folds = [Worm([(8.5, 1 + i * 5.5, 71 - i * 7.5), (13.5 + i * .8, 1.5 + i * 5.2, 65 - i * 8), (17.5 + i * .6, -2.5 + i * 4, 56 - i * 8)], [.6, 2.6, .5], up=(.55, .5, .67)) for i in range(2)]
    def skull(p):
        q = p.both(.6); d = egg(q.to((0, 14, 24)), 29, 23, 24); d = smin(d, snout(q, lambda u, v, t, r: oval(u, v, r, r * .74)), 7); d = smin(d, nasal(q, lambda u, v, t, r: ridge(u, v, r, r * .42)), 2); d = smin(d, arch(q, lambda u, v, t, r: ridge(u, v, r, r * .55)), 4); d = smin(d, flew(q, lambda u, v, t, r: ridge(u, v, r, r * .5)), 1.6)
        for f in folds: d = smin(d, f(q, lambda u, v, t, r: ridge(u, v, r, r * .8)), 1.2)
        d = cut(d, egg(q.to(eye + see * 4, R), 11.5, 7.2, 13), 1.2); d = cut(d, egg(q.to((34, 14, 22)), 8, 13, 22), 3); d = smin(d, brow(q, lambda u, v, t, r: ridge(u, v, r, r * .5)), 1.8); d = cut(d, egg(q.to((4.3, -7.2, 76), rot((0, 0, 1), -30)), 3.3, 5.0, 9), .6); d = cut(d, egg(q.to((0, -27, 36)), 15, 14, 34), 2); return smax(d, -(p.z + 2), .5)
    still = [cast(skull, (-62, -30, -2), (62, 60, 80), 3950, both=True), twin(gem((7.2, 4.2, 3.4), eye + (.6, .9, -7.5), facing((.15, .05, 1), (-.5, 1, 0)), seg=14)), gem((10, 6, 6), (0, -15, 18), seg=14)]
    ear = Worm([(14, 22, 26), (21, 38, 27), (30, 61, 17)], [11, 11.5, .5], up=(.30, .10, .95)); cup = Worm([(15.5, 25, 32), (22, 39, 33), (29, 55, 22)], [5.5, 6.2, .3], up=(.30, .10, .95))          # cropped, pricked, hollow in front
    still += [cast(lambda p: cut(ear(p.both(), lambda u, v, t, r: ridge(u, v, r, r * .42)), cup(p.both(), lambda u, v, t, r: oval(u, v, r, r * .8)), .5), (-46, 10, -2), (46, 64, 50), 620, both=True), blade([(0, 26, 47), (0, 37, 41), (0, 48, 27)], [2.5, 5.0, .3], .9, (0, .5, .86), 6)]
    tooth = lambda a, b, r, bow, k=8, n=5: twin(fang(a, b, r, bow, k, n, edge=.16)); still += [tooth((1.9 + 3.4 * i, -17 + i * .6, 73.5 - i * 1.6), (1.8 + 3.3 * i, -24.5 + i * .6, 75 - i * 1.8), 1.8, (0, 0, .5), 6, 4) for i in range(3)] + [tooth((12.6, -13, 66.5), (12.2, -41, 67), 5.2, (.6, 0, 4.2), 10, 7)] + [tooth((16.2 + i * 1.8, -13.5 + i * 2.2, 58 - i * 8), (16.6 + i * 2, -25 + i * 2.6, 58.5 - i * 8.2), 3.4, (0, 0, .8)) for i in range(3)]
    side = Worm([(31, -5, 8), (30, -15, 22), (23, -25, 42), (12.5, -31, 58), (0, -33.5, 65)], [8.5, 8.5, 7, 6, 6.2], up=(0, .8, .6)); edge = Worm([(34, -12, 10), (32, -23, 24), (24, -33, 42), (12, -38.5, 58), (0, -40.5, 66.5)], [2, 5, 4.6, 4, 4.4], up=[(.9, -.3, .3), (.85, -.3, .4), (.7, -.3, .65), (.4, -.3, .85), (0, -.3, .95)])
    hang = [cast(lambda p: smax(smin(side(p.both(.6), lambda u, v, t, r: oval(u, v, r * .62, r)), edge(p.both(.6), lambda u, v, t, r: ridge(u, v, r, r * .6)), 3), -(p.z + 2), .5), (-44, -50, -2), (44, 8, 78), 1500, both=True), tooth((9.2, -31, 64.5), (10.2, -11.5, 71), 4.0, (.4, 0, 2.6), 9, 6)]
    hang += [tooth((1.8 + 3.3 * i, -30, 67.5 - i), (1.8 + 3.2 * i, -23.5, 71 - i), 1.6, (0, 0, .4), 6, 4) for i in range(2)] + [tooth((16.4 + i * 3.6, -27.5 + i * 3.2, 55 - i * 9), (16.6 + i * 3.6, -18 + i * 3.2, 56.5 - i * 9), 3.0, (0, 0, .6)) for i in range(2)] + [twin(blade([(x, y, z), (x + 3, y - 6, z - 6), (x + 5, y - 10, z - 17)], [3.2, 3, .3], .6, (.3, -.8, .5), 5)) for x, y, z in ((9, -38, 57), (22, -33, 43))]
    return join(still), join(hang)


@piece
def cerberus():
    pc = Piece(540, 130, 80); still, hang = hound()
    for i, (x, k, y, z) in enumerate(((-180, 1.0, -.5, 0), (0, 1.06, .8, 0), (180, 1.0, -.5, 0))):
        b = pc.bone(('left', 'middle', 'right')[i] + ' jaw', 'turn', (x, y - 5 * k, z + 8 * k), (1, 0, 0), 0, 24); h = still.copy().move((x, y, z), None, k); h.glow[:] = i; pc.add(0, h); pc.add(b, hang.copy().move((x, y, z), None, k))
        for pts, w in (([(27, 22, 8), (50, 25, 14), (70, 33, 11), (84, 49, 3)], 6.5), ([(34, 13, 12), (58, 12, 17), (76, 17, 13), (90, 30, 4)], 7.4), ([(36, 1, 10), (58, -4, 15), (75, -3, 11), (90, 6, 3)], 7.2), ([(33, -13, 8), (52, -23, 12), (67, -27, 9), (81, -22, 2)], 6.4), ([(26, -27, 6), (39, -40, 9), (51, -48, 6), (63, -48, 2)], 5.4)):          # fur, swept back, between the heads
            m = blade(pts, [w * .7, w, w * .75, .3], .5, (0, .25, 1), 11); pc.add(0, *[q.move((x, y, z)) for q in (m, m.flip())])
    return pc


@piece
def behemoth():
    pc = Piece(260, 150, 90); jaw = pc.bone('jaw', 'turn', (0, -6, 8), (1, 0, 0), 0, 20); eye, see = A(31, 5, 50), unit(A(.46, .02, .88)); R = facing(see, (-.5, 1, 0)); up_ = (0, .50, .86)
    face = Worm([(0, 42, 26), (0, 24, 43), (0, -4, 58), (0, -28, 69), (0, -42, 74)], [36, 35, 28, 24, 19], up=up_); nasal = Worm([(0, 46, 40), (0, 24, 61), (0, -4, 76), (0, -26, 85), (0, -38, 87)], [7, 12, 10, 8, 2], up=up_); brow = Worm([(3, -12, 82), (14, 3, 76), (30, 14, 64), (48, 19, 46), (64, 12, 30), (80, -2, 16)], [1.5, 8, 11, 11, 8, .6], up=[(-.2, .45, .87), (-.15, .5, .85), (.1, .6, .8), (.35, .6, .72), (.5, .5, .7), (.5, .4, .77)])
    cheek = Worm([(56, 8, 26), (52, -10, 34), (42, -28, 48), (30, -42, 62), (18, -50, 72)], [3, 10, 10, 8, 2], up=[(.8, .1, .6), (.8, 0, .6), (.7, -.1, .7), (.5, -.1, .85), (.3, 0, .95)]); plates = [Worm([(0, 40 - i * 15, 56 + i * 9), (14, 47 - i * 13, 51 + i * 9.5), (32 - i * 3, 60 - i * 11, 38 + i * 8)], [5.5, 5.5, .6], up=(0, .55, .85)) for i in range(3)]; nose = Worm([(0, -33, 84), (12, -30, 84), (23, -33, 77), (27, -42, 68)], [7, 7.5, 6.5, 3], up=(.1, .3, .95))
    def skull(p):
        q = p.both(.8); d = egg(q.to((0, 28, 24)), 42, 28, 26); d = smin(d, face(q, lambda u, v, t, r: oval(u, v, r, r * .60)), 8); d = smin(d, cheek(q, lambda u, v, t, r: ridge(u, v, r, r * .6)), 5); d = smin(d, nose(q, lambda u, v, t, r: oval(u, v, r, r * .8)), 5); d = smin(d, egg(q.to((0, -44, 64)), 25, 9, 20), 6)
        d = cut(d, egg(q.to(eye + see * 5, R), 14, 8.6, 16), 1.5); d = cut(d, egg(q.to((24, -22, 72), rot((0, 0, 1), -32)), 5, 15, 9), 2.5); d = smin(d, nasal(q, lambda u, v, t, r: ridge(u, v, r, r * .5)), 3)
        for f in plates: d = smin(d, f(q, lambda u, v, t, r: ridge(u, v, r, r * .7)), 1.2)
        d = smin(d, brow(q, lambda u, v, t, r: ridge(u, v, r, r * .5)), 2); d = cut(d, egg(q.to((13.5, -37, 86), rot((0, 0, 1), 28)), 7.6, 4.8, 13), 1.2); d = cut(d, egg(q.to((0, -58, 40)), 20, 14, 34), 2); return smax(d, -(p.z + 2), .5)
    pc.add(0, cast(skull, (-90, -60, -2), (90, 66, 94), 7300, both=True), twin(gem((9.5, 5, 4), eye + (.8, -1.2, -8), facing((.2, .05, 1), (-.5, 1, 0)))), twin(gem((6.4, 3.8, 3), (13.5, -37, 74), facing((.1, 0, 1), (-.5, 1, 0)), glow=1)))
    pc.add(0, blade([(0, 46, 50), (0, 60, 48), (0, 75, 33)], [5, 7.5, .4], .8, (0, .5, .86), 8), twin(blade([(13, 50, 44), (17, 61, 41), (22, 71, 28)], [4, 5.6, .4], .7, (.2, .5, .86), 7)))
    pc.add(0, twin(horn([(30, 28, 22), (58, 37, 25), (88, 34, 35), (112, 39, 53), (121, 56, 72), (113, 74.5, 87)], [17.5, 17.5, 15, 11, 6.2, .4], 8, .05, .52, .15, .10, 18, 12, [(0, .3, 1), (0, .4, .9), (-.3, .4, .85), (-.6, .5, .6), (-.8, .4, .3), (-.8, .3, .3)], .66)))
    pc.add(0, twin(sweep([(25, -42, 60), (36, -55, 70), (45, -53, 81), (47, -38, 88)], [6.4, 6, 4, .3], lambda t, r: circle(12, r), 12, mat=CHROME)), twin(blade([(44, 22, 20), (66, 17, 26), (84, 8, 22), (100, -10, 10)], [7, 9, 7, .4], .4, (.1, .3, .95), 10)))
    for i in range(4): pc.add(0, twin(fang((4 + 5.6 * i, -48 + i * .3, 76 - i * 2.4), (3.8 + 5.5 * i, -57 + i * .5, 77 - i * 2.6), 2.8, (0, 0, .6), 8, 5, blunt=.3)))
    side = Worm([(40, -4, 8), (38, -20, 22), (28, -37, 42), (15, -48, 57), (0, -52, 63)], [11, 11, 9, 8, 8.5], up=(0, .7, .7)); spur = Worm([(46, -14, 8), (42, -32, 22), (31, -45, 40), (15, -55.5, 55), (0, -58, 62)], [2, 7, 6.5, 5.5, 6], up=[(.9, -.3, .3), (.8, -.3, .5), (.7, -.3, .65), (.4, -.3, .85), (0, -.3, .95)])
    pc.add(jaw, cast(lambda p: smax(smin(side(p.both(.8), lambda u, v, t, r: oval(u, v, r * .66, r)), spur(p.both(.8), lambda u, v, t, r: ridge(u, v, r, r * .55)), 4), -(p.z + 2), .5), (-60, -76, -2), (60, 12, 80), 2300, both=True))
    for i, (x, y, z, l, r) in enumerate(((3.6, -50, 66, 10, 2.8), (10.2, -49, 64.5, 12, 3.2), (18.5, -46, 60, 20, 4.4), (25, -40, 52, 11, 3.4), (30.5, -34, 43, 10, 3.2))): pc.add(jaw, twin(fang((x, y, z), (x * 1.03, y + l, z + 3), r, (.3, 0, 1 + i % 2), 9, 6, edge=.16)))
    return pc


def drop(f, X, Y, top=100.0):                                    # how high the metal stands at these places, seen from the front; nan where there is none
    X, Y = np.asarray(X, float), np.asarray(Y, float); z = np.full(len(X), top)
    for _ in range(60): d = measure(f, np.stack([X, Y, z], 1)).astype(float); z -= np.clip(d, -2, 12) * .9
    return np.where((z > 1) & (np.abs(d) < .05), z, np.nan)


@piece
def lung():
    pc = Piece(210, 210, 60); hub = A(23, 27, 24); L, R = pc.bone('left lobe', 'scale', hub * (-1, 1, 1), (1, 1, 1), .84, 1.06), pc.bone('right lobe', 'scale', hub, (1, 1, 1), .84, 1.06); sn = np.sin
    lean = lambda a: rot((0, 0, 1), a); f1 = lambda x: 12 + .20 * (x - 50) + 4.5 * sn((x - 18) / 15); f2 = lambda x: -38 + .60 * (x - 56) + 4.5 * sn(x / 13)          # where the two fissures run
    def whole(p):
        d = egg(p.to((39, 38, 22), lean(13)), 23, 42, 22); d = smin(d, egg(p.to((55, 0, 24), lean(6)), 36, 46, 27), 16); d = smin(d, egg(p.to((62, -46, 22), lean(-10)), 37, 44, 25), 16); d = cut(d, ball(p.to((44, -140, 14)), 64), 5); return cut(d, egg(p.to((-2, -22, 26)), 21, 74, 46), 8)
    def lobes(p):
        d = whole(p); g1, g2 = (p.y - f1(p.x)) / F4(1.12), (p.y - f2(p.x)) / F4(1.22); w = .7; return smax(np.minimum(np.minimum(smax(d, w - g1, 9), smax(smax(d, g1 + w, 9), w - g2, 9)), smax(d, g2 + w, 9)), -(p.z + 2), .5)
    lo, hi = (0, -100, -2), (108, 90, 62); body = cast(lobes, lo, hi, 3100, .5); core = cast(lambda p: smax(whole(p) + F4(9), -(p.z + 2), .5), lo, hi, 400, .9, mat=LIGHT, bevel=0); veins = []
    def grow(x, y, a, ln, r, deep, bend):                         # a vein and what branches off it, laid over the lobe
        n = max(5, int(ln / 5)); t = np.linspace(0, 1, n); a = np.radians(a + bend * t + 13 * np.sin(t * 7 + x * .7) * t); st = ln / (n - 1); X, Y = x + np.r_[0, np.cumsum(np.cos(a[:-1]) * st)], y + np.r_[0, np.cumsum(np.sin(a[:-1]) * st)]; z = drop(whole, X, Y); ok = np.isfinite(z) & (z > 13); n = len(ok) if ok.all() else int(np.argmin(ok))
        if n < 4: return
        X, Y, z = X[:n], Y[:n], z[:n]; t = np.linspace(0, 1, n); rr = r * (1 - .62 * t ** 1.2); rr[-1] *= .35; P = np.stack([X, Y, z - .1 * rr], 1); up = unit(slope(whole, np.stack([X, Y, z], 1))); veins.append(round_(sweep(P, rr, lambda t, q: circle(6 if deep else 8, q, .3), max(4, int(n * (.8 if deep else 1.0))), up=up, mat=CHROME)))
        if deep < 2:
            for j, q in enumerate((.22, .42, .62, .80) if deep == 0 else (.45,)): i = int(q * (n - 1)); sg = 1 if (j + deep) % 2 else -1; grow(X[i], Y[i], math.degrees(a[i]) + sg * (46 - 6 * deep), ln * (.46 - .05 * j), rr[i] * .72, deep + 1, -sg * 34)
    for a, ln, b in ((58, 66, 44), (24, 66, 34), (-18, 72, 40), (-52, 92, 34), (-84, 104, 22)): grow(hub[0] + 4, hub[1] - 2, a, ln, 3.5, 0, b)
    right = join(body, core, *veins); pc.add(R, right); pc.add(L, right.flip())
    pipe = Worm([(0, 101, 25), (0, 74, 26), (0, 47, 26)], [9.6, 9.6, 9.6]); fork = Worm([(0, 54, 26), (5, 43, 26), (17, 32, 25.5), (34, 22, 25)], [8.6, 8.4, 7.6, 6.4]); pc.add(0, cast(lambda p: smax(cut(smin(pipe(p), fork(p.both(.6)), 3), rod(p, (0, 96, 25), (0, 120, 25), 6.6), .8), p.y - F4(103), .8), (-44, 8, -2), (44, 108, 40), 1500, both=True))
    ring = lambda r, t=3.1: turned([(r - 1.2, -t), (r + 1.0, -t * .7), (r + 2.1, 0), (r + 1.0, t * .7), (r - 1.2, t)], 20, CHROME); way = line([(5, 43, 26), (17, 32, 25.5), (34, 22, 25)], 30)[0]; T = frames(way, (0, 0, 1))[0]
    for i in range(8): pc.add(0, ring(9.8).move((0, 100.5 - 7.2 * i, 25.5), rot((1, 0, 0), 90)))
    for i, r in ((7, 8.0), (15, 7.4), (23, 6.8)): pc.add(0, twin(ring(r, 2.7).move(way[i], facing(T[i], (0, 0, 1)))))
    return pc


@piece
def harpy():
    pc = Piece(230, 170, 90); C = A(0, 45, 0); k = 14; ph = math.pi / 2 + np.arange(k) * 2 * math.pi / k; at, dip = [0.0], [0.0]; ray = lambda a: A(math.sin(math.radians(a)), -math.cos(math.radians(a)), 0)          # ray: 0 straight down, 90 to the right
    for i in range(3): a, b = .04 + .115 * i, .04 + .115 * (i + 1); at += [a + (b - a) * q for q in (0, .5, .84, .95)]; dip += [1, .4, 0, .12]
    claw = len(at); at += [.39, .405, .44, .49, .55, .62, .69, .76, .83, .89, .94, .98, 1.0]; dip += [1.9, 1.5, .95, .5, .2] + [0.0] * 8; at, dip = np.array(at), np.array(dip)
    def sec(t, r):                                               # armour first, round and lipped; then the claw itself, narrow, with an edge above and below
        j = int(np.argmin(np.abs(at - t))); c = float(step(np.array(t), .36, .5)); d = np.abs((ph - math.pi / 2 + math.pi) % (2 * math.pi) - math.pi); f = 1 - .14 * dip[j] * (1 + .25 * np.sin(ph)) + (.20 + .06 * c) * np.exp(-(d / .34) ** 2) + .34 * c * np.exp(-((math.pi - d) / .34) ** 2); return np.stack([np.cos(ph) * (1 - .22 * c), np.sin(ph)], 1) * (max(r, .12) * f)[:, None]
    fan = ((-95, 87, 40), (-66, 100, 35), (-34, 110, 22), (0, 102, 0), (34, 110, 22), (66, 100, 35), (95, 87, 40))
    for i, (a, ln, hook) in enumerate(fan):                      # each sets off along its ray and hooks downwards
        d = ray(a); side = -np.sign(a) * A(math.cos(math.radians(a)), math.sin(math.radians(a)), 0); q = C + d * 27 + (0, 0, 26); b = pc.bone(f'talon {i + 1}', 'turn', q, np.cross(d, (0, 0, 1)), 0, 18); u = ln / 100
        pts = [q + d * x * u + side * hook * (x / 100) ** 2.1 + (0, 0, z) for x, z in ((0, 0), (16, 13), (40, 23), (66, 22), (88, 8), (100, -10))]; pc.add(b, sweep(pts, [11, 12.2, 11.2, 8.6, 4.8, .25], sec, up=(0, 0, 1), at=at, mats=[CHROME if j >= claw else BLACK for j in range(len(at) - 1)]))
    crest = [Worm(p, w, up=(0, .35, .94)) for p, w in (([(0, 56, 48), (0, 70, 43), (0, 85, 26)], [8, 8, .5]), ([(12, 56, 46), (25, 69, 41), (37, 83, 25)], [6, 8, .5]), ([(21, 50, 42), (42, 60, 37), (64, 72, 20)], [6, 8, .5]))]
    def fist(p):
        q = p.both(.6); d = egg(q.to((0, 46, 20)), 41, 27, 27)
        for c in crest: d = smin(d, c(q, lambda u, v, t, r: ridge(u, v, r, r * .55)), 2.4)
        d = smin(d, hoop(p.to((0, 45, 52)), 15.2, 4.4, 1.25), 4); d = cut(d, drum(p.to((0, 45, 62)), 12.2, 12), .6)
        for a, _, _ in fan: e = ray(a); d = cut(d, egg(p.to(C + e * 34 + (0, 0, 33), facing((0, 0, 1), -e)), 13.6, 19, 21), 1.4)
        return smax(d, -(p.z + 2), .5)
    pc.add(0, cast(fist, (-72, 0, -2), (72, 92, 66), 4200, .5), turned([(12.6, 49), (12.2, 52.5), (9.8, 56.6), (5.6, 59), (.01, 60)], 24, LIGHT, loc=(0, 45, 0)))
    for a in range(30, 390, 60): d = ray(a); pc.add(0, fang(C + d * 15.6 + (0, 0, 52), C + d * 7.4 + (0, 0, 60.6), 2.5, d * 1.2 + (0, 0, 2.2), 8, 6, edge=.2, up=d))
    for i in range(6): a = (fan[i][0] + fan[i + 1][0]) / 2; d = ray(a); w = 1 + .1 * abs(i - 2.5); pc.add(0, blade([C + d * 15 + (0, 0, 49), C + d * 28 + (0, 0, 49), C + d * 43 * w + (0, 0, 38), C + d * 60 * w + (0, 0, 19)], [5, 8.6, 7.4, .4], .5, d * .4 + (0, 0, .9), 10))          # armour between the talons
    for a, _, _ in fan: d = ray(a); pc.add(0, blade([C + d * 14 + (0, 0, 54.5), C + d * 24 + (0, 0, 56), C + d * 37 + (0, 0, 51)], [6, 7.6, .5], .5, d * .3 + (0, 0, .95), 8))          # and a shield over each joint
    return pc


def hide(P, u, v, flip=False, mat=SCALES):                       # a sheet of scales over a grid of points. u, v: at every point, in scales and in 256ths; u may only step by fourteens where the grid has a row
    n, k = P.shape[:2]; F, UV = [], []
    for i in range(n - 1):
        b = math.floor(u[i] / 14 + 1e-6) * 14; a = np.arange(k - 1); q = [i * k + a, (i + 1) * k + a, (i + 1) * k + a + 1, i * k + a + 1]; uv = lambda j: np.stack([(u[j // k] - b) * 16, v[j % k]], 1)
        for t in ((0, 1, 2), (0, 2, 3)): t = t[::-1] if flip else t; F.append(np.stack([q[j] for j in t], 1)); UV.append(np.stack([uv(q[j]) for j in t], 1))
    return Part(P.reshape(-1, 3), np.concatenate(F), mat, UV=np.concatenate(UV))


@piece
def basilisk():
    pc = Piece(190, 190, 80); C = A(0, -10, 14); up, lo = pc.bone('upper lid', 'turn', C, (-1, 0, 0), 0, 40), pc.bone('lower lid', 'turn', C, (1, 0, 0), 0, 40); ball_ = pc.bone('eyeball', 'turn', C, (0, 1, 0), -18, 18); pup = pc.bone('pupil', 'scale', C + (0, 0, 50), (1, 0, 0), .2, 1); pc.bones[pup]['parent'] = ball_; pc.bake = [({1: .06, 2: .06}, (0, 1, 2)), ({1: .85, 2: .85}, (3, 4))]
    rad = np.radians; on = lambda r, t, f: np.stack([C[0] + r * np.sin(t), C[1] + r * np.cos(t) * np.sin(f), C[2] + r * np.cos(t) * np.cos(f)], -1)          # on a ball round the eye: t from corner to corner, f up from the middle
    T = rad(np.linspace(-84, 84, 29)); U = np.linspace(0, 28, 29)
    for bone, sg, f0, folds in ((up, 1, -1.5, ((0, 57.6), (4, 60.0), (17, 60.6), (18.5, 58.8), (34, 60.2), (35.5, 58.4), (54, 59.4), (93, 58))), (lo, -1, 4.5, ((0, 57.0), (4, 59.2), (15, 59.8), (16.5, 58.0), (31, 59.2), (32.5, 57.4), (76, 57.4)))):
        fs, rs = [], []
        for (a, r), (b, q) in zip(folds, folds[1:]): n = max(1, int((b - a) / 6)); fs += list(np.linspace(a, b, n, endpoint=False)); rs += list(np.linspace(r, q, n, endpoint=False))
        fs, rs = np.array(fs + [folds[-1][0]]), np.array(rs + [folds[-1][1]]); P = np.stack([[on(r, t, sg * rad(f0 + f))for f, r in zip(fs, rs)] for t in T]); pc.add(bone, hide(P, U, 20 + fs * 2.25, flip=sg < 0))
        B = np.stack([[on(54.6, t, sg * rad(f0 + f)) for f in np.linspace(0, folds[-1][0], 9)] for t in T[::2]]); k = B.shape[1]; F_ = [(i * k + j, i * k + j + 1, (i + 1) * k + j + 1, (i + 1) * k + j) for i in range(len(B) - 1) for j in range(k - 1)]; F_ = np.array([t for q in F_ for t in ((q[0], q[1], q[2]), (q[0], q[2], q[3]))]); pc.add(bone, Part(B.reshape(-1, 3), F_ if sg > 0 else F_[:, ::-1], BLACK))
        rim = [on(56.2, t, sg * rad(f0 + .4)) for t in rad(np.linspace(-84, 84, 13))]; sec = lambda t, r: np.array([(2.1, -1.8), (2.1, .6), (.6, 3.4), (-.6, 3.4), (-2.1, .6), (-2.1, -1.8)]); pc.add(bone, sweep(rim, [1] * 13, sec, 30, up=[unit(p - C) for p in rim], mat=CHROME, ends=(False, False)))          # a bright lip along its edge
        if sg > 0:
            for t in (-50, -33, -16.5, 0, 16.5, 33, 50): b, q = on(59, rad(t), rad(f0 + 7)), on(69 - abs(t) * .06, rad(t * 1.04), rad(f0 - 1 - 3 * (t == 0))); pc.add(bone, fang(b, q, 3.4 - abs(t) * .018, (0, 1.6, 1.0), 8, 5, edge=.2, mat=BLACK))
    R = 50.0; z = lambda r: math.sqrt(R * R - r * r); prof = [(49.8, -4), (49.9, 4), (48, z(48)), (44, z(44)), (39, z(39)), (34.5, z(34.5)), (33.4, z(33.4) + .9), (31.6, z(31.6) + .9), (30.6, z(30.6) - 1.4), (30.6, 36)]; pc.add(ball_, turned(prof, 48, GLASS, lambda r, q: CHROME if 30.7 < r < 34.4 else GLASS, loc=C))
    dish = lambda r: 36.6 - 4.6 * (1 - r / 30.6) ** 1.0 + 4 * (1 - r / 30.6) ** 3; pc.add(ball_, turned([(30.6, dish(30.6) - .5), (24, dish(24)), (17, dish(17)), (10, dish(10)), (.01, dish(0))], 40, LIGHT, loc=C))
    for r in (25.4, 19.4, 13.6): pc.add(ball_, turned([(r + 1.1, dish(r) - .6), (r + .5, dish(r) + 1.5), (r - .5, dish(r) + 1.5), (r - 1.1, dish(r) - .6)], 40, CHROME if r > 25 else BLACK, loc=C))
    for i in range(40):                                          # the threads of the iris, each leaning a little
        a = i * 9; e = lambda a, r, h: C + (r * math.cos(rad(a)), r * math.sin(rad(a)), dish(r) + h); w = 1.5 + .6 * (i % 2); q = [e(a - w, 30.4, -.4), e(a + w, 30.4, -.4), e(a, 30.4, 2.4), e(a + 7, 12 + 3 * (i % 2), -.3), e(a + 5.5, 17, 1.5)]; pc.add(ball_, Part(q, [(0, 1, 2), (0, 2, 4), (2, 1, 4), (0, 4, 3), (4, 1, 3)], BLACK))
    y = np.linspace(-1, 1, 15); w = 7.6 * (1 - np.abs(y) ** 1.9) + .12; H = 27.5; dome = lambda X, Y, h: C + np.stack([X, Y, np.sqrt(np.maximum(45.5 ** 2 - X * X - Y * Y, 0)) + h - 3.4 * (np.abs(Y) / H) ** 2], -1); pc.add(pup, loft(np.stack([dome(w * q, y * H, h) for q, h in ((1, -3), (1, -.3), (.55, .5), (0, .8), (-.55, .5), (-1, -.3), (-1, -3))]), GLASS, close=False))
    # the hide round the eye: an almond with its corners drawn out, high under the brow
    n = 98; a = np.linspace(0, 2 * math.pi, n + 1); ca, sa = np.cos(a), np.sin(a); corner = np.abs(ca) ** 9; inner = np.stack([57.5 * ca, 45.5 * sa], 1); outer = np.stack([np.sign(ca) * (72 * np.abs(ca) + 22 * corner), np.where(sa > 0, 78, 74) * np.sign(sa) * np.abs(sa) ** 1.04 + 2 * (sa > 0)], 1)
    zi = C[2] + np.sqrt(61.4 ** 2 - (inner ** 2).sum(1)); P = np.stack([np.c_[inner * (1 - q) + outer * q + C[:2], zi * (1 - f) + h] for q, f, h in ((.0, .0, -9), (.0, .0, 1.4), (.025, 0, 4.4), (.10, .02, 6.6), (.24, .05, 6.4), (.42, .14, 5.0), (.60, .32, 3.5), (.77, .58, 2), (.91, .84, 1), (1, 1, -1))], 1); v = np.r_[0, np.cumsum(np.linalg.norm(np.diff(P[n // 4], axis=0), axis=1))] * 2.2; pc.add(0, hide(P, np.arange(n + 1) * 1.0, np.minimum(v, 255), flip=True))
    lip_ = [A(*(inner[i] * 1.012 + C[:2]), zi[i] + 3.2) for i in range(0, n, 2)]; k = len(lip_); rings_ = []
    for i in range(k + 1): q = lip_[i % k]; o = unit(A(*(q[:2] - C[:2]), 0)); rings_.append([q + o * u + A(0, 0, 1) * w for u, w in ((-1.5, -1.5), (-1.2, 1.5), (.2, 2.6), (1.8, 2.0), (2.4, -1))])
    pc.add(0, loft(np.array(rings_), BLACK, close=False))
    brow = [Worm([(0, 33, 72), (16 * sg, 43, 70), (38 * sg, 47, 62), (62 * sg, 38, 47), (84 * sg, 20, 28), (95 * sg, 2, 12)], [6, 8.5, 10, 9, 6, .5], up=(0, .3, .95)) for sg in (1,)]; tip = Worm([(0, 64, 60), (0, 46, 72), (0, 30, 75), (0, 18, 70)], [4, 9, 7, .5], up=(0, .25, .97)); duct = Worm([(60, -34, 40), (78, -26, 30), (95, -10, 14)], [3, 7, .5], up=(.2, -.1, .97))
    pc.add(0, cast(lambda p: smax(smin(smin(brow[0](p.both(.6), lambda u, v, t, r: ridge(u, v, r, r * .62)), tip(p.both(.4), lambda u, v, t, r: ridge(u, v, r, r * .6)), 3), duct(p.both(.6), lambda u, v, t, r: ridge(u, v, r, r * .6)), 1), -(p.z + 2), .5), (-99, -44, -2), (99, 72, 82), 2300, both=True))
    for x, y0, z0, l, r, k in ((24, 44, 60, 1.0, 8.6, 7), (49, 42, 47, .80, 7.2, 6), (71, 27, 31, .56, 5.6, 4)): pc.add(0, twin(horn([(x, y0, z0), (x * 1.10 + 2, y0 + 20 * l, z0 + 5 * l), (x * 1.16 + 6, y0 + 38 * l, z0 - 3 * l), (x * 1.12 + 8, y0 + 54 * l, z0 - 19 * l)], [r, r * .92, r * .6, .3], k, .05, .6, .14, .16, 12, 5, (0, .2, 1), .66)))
    return pc


@piece
def shrapnel():                                                  # the box is 170 by 170 by 80 with the shards together; they may fly 20 outside it
    pc = Piece(210, 210, 100); pc.bake = [(.3, None)]; mid = A(0, 0, 2); brow = Worm([(0, 10, 74), (14, 13, 73), (32, 17, 63), (50, 14, 44), (62, 4, 25)], [3, 7.5, 9, 8, 3], up=[(0, .2, 1), (.1, .3, .95), (.4, .3, .86), (.8, .2, .55), (.95, .1, .3)]); cheek = Worm([(17, -26, 67), (32, -21, 62), (48, -15, 48), (60, -8, 27)], [4, 8, 8.5, 5], up=[(.3, .1, .95), (.45, .2, .87), (.8, .2, .55), (.95, .1, .3)])
    def head(p):
        q = p.both(.8); d = egg(q.to((0, 24, 6)), 68, 56, 65); d = smin(d, egg(q.to((0, -28, 12)), 45, 42, 54), 16); d = smin(d, egg(q.to((0, -58, 24)), 29, 22, 40), 10); d = smin(d, brow(q, lambda u, v, t, r: ridge(u, v, r, r * .6)), 6); d = smin(d, cheek(q, lambda u, v, t, r: ridge(u, v, r, r * .6)), 6); d = cut(d, egg(q.to((58, -34, 46)), 15, 24, 34), 8); d = cut(d, egg(q.to((76, 10, 34)), 12, 24, 30), 8); return d
    def hole(p):
        q = p.both(.4); d = egg(q.to((25, -4, 64), rot((0, 0, 1), 12)), 16, 12.5, 40); d = np.minimum(d, egg(q.to((5.0, -27, 70), rot((0, 0, 1), -18)), 5.2, 11, 34)); m = q.y + F4(54) - F4(.0035) * q.x * q.x; g = smax(np.abs(m) - F4(1.2), np.abs(q.x) - F4(25), 1); return np.minimum(d, g + F4(0) * q.z - np.minimum(0, q.z - 20) * F4(.5))
    def skull(p):
        d = head(p); q = p.both(.1); y = q.y + F4(54) - F4(.0035) * q.x * q.x; x = np.abs((q.x + F4(4.2)) % F4(8.4) - F4(4.2)); gap = smax(smax(F4(4.2) - F4(1.0) - x, np.abs(y) - F4(11) + F4(.10) * q.x, .8), q.x - F4(26), .8); gap = np.maximum(F4(1.0) - np.abs(F4(4.2) - x), smax(np.abs(y) - F4(11.5) + F4(.10) * q.x, q.x - F4(27), .8)); d = np.where(q.z > F4(26), smax(d, -(np.maximum(gap, -(d + F4(3.4)))), .6), d)
        return smax(cut(smax(d, -(head(p) + F4(10)), 1), hole(p), 1.2), -(p.z + 2), .5)
    rnd = np.random.RandomState(7); a = rnd.rand(9000, 3) * (166, 166, 80) + (-83, -83, 0); a = a[np.abs(measure(head, a)) < 4]; seeds = [a[np.argmin(np.abs(a - (0, 40, 70)).sum(1))]]
    while len(seeds) < 26: d = np.min([np.linalg.norm((a - q) * (1, 1, .8), axis=1) for q in seeds], 0); w = np.argsort(d)[-60:]; seeds.append(a[w[rnd.randint(60)]])
    S = np.array(seeds)
    for _ in range(5): j = np.argmin(np.linalg.norm(a[:, None] - S[None], axis=2), 1); S = np.array([a[j == i].mean(0) for i in range(26)])
    S = S[np.lexsort((S[:, 0], -np.round(S[:, 1] / 30)))]
    for i, c in enumerate(S):
        out = c - mid; out[2] = max(out[2], 6); near_ = [(unit(q - c), (q + c) / 2) for j, q in enumerate(S) if j != i and np.linalg.norm(q - c) < 95]
        def cell(p): return np.max([(p.x - F4(m[0])) * F4(n[0]) + (p.y - F4(m[1])) * F4(n[1]) + (p.z - F4(m[2])) * F4(n[2]) for n, m in near_], 0) + F4(.75)
        shard = lambda p: smax(skull(p), cell(p), .6); X = a[np.argmin(np.linalg.norm(a[:, None] - S[None], axis=2), 1) == i]; b = pc.bone(f'shard {i + 1}', 'move', c, out, 0, 26)
        def made_of(Q): return np.where(measure(cell, Q) > measure(skull, Q) + .3, CHROME, np.where(measure(head, Q) < -7, GUN, BLACK))
        pc.add(b, cast(shard, X.min(0) - 14, X.max(0) + 14, 760 if c[1] < -44 else 480, .55 if c[1] < -44 else .7, least=30, mat=made_of, bevel=.45))
    bm = bmesh.new(); bmesh.ops.create_icosphere(bm, subdivisions=3, radius=33); core = A(0, 5, 17); V = np.array([v.co[:] for v in bm.verts]) + core; V[:, 2] = np.maximum(V[:, 2], -1); pc.add(0, Part(V, [[v.index for v in f.verts] for f in bm.faces if sum(v.co[2] for v in f.verts) / 3 > -17], LIGHT)); bm.free()
    bm = bmesh.new(); bmesh.ops.create_icosphere(bm, subdivisions=2, radius=39); bm.verts.ensure_lookup_table(); ring = lambda c, n, r, k=3: np.array([c + (u_ * math.cos(a) + v_ * math.sin(a)) * r for u_, v_ in [(unit(np.cross(n, (.3, .9, .2))), unit(np.cross(n, unit(np.cross(n, (.3, .9, .2))))))] for a in np.arange(k) * 2 * math.pi / k])          # a cage of chrome round it
    for e in bm.edges:
        a, b = A(*e.verts[0].co), A(*e.verts[1].co)
        if a[2] + b[2] > -24: n = unit(b - a); pc.add(0, loft(np.array([ring(a + core, n, 1.5), ring(b + core, n, 1.5)]), CHROME))
    for v in bm.verts:
        if v.co[2] > -14: c = A(*v.co); pc.add(0, loft(np.array([ring(core + c * .97, unit(c), 3.2, 6), ring(core + c * 1.07, unit(c), 2.0, 6)]), CHROME, ends=(False, True)))
    bm.free(); return pc


def feather(L, w, barbs, h=2.6, hb=.8, e=.22):                   # one blade of a wing, lying along X: a spine, a narrow upper side, a broad lower side that breaks into barbs, and a bright bevel along every edge
    t = [0, .06, .14, .22]; kind = [0] * 4; a0, a1 = .24, .90
    for i in range(barbs): u = a0 + (a1 - a0) * i / barbs; v = (a1 - a0) / barbs; t += [u + v * .02, u + v * .45, u + v * .97]; kind += [1, 2, 3]
    t += [.905, .955, 1.0]; kind += [1, 0, 4]; R = []
    for x, k in zip(t, kind):
        mid = L * (.10 * x ** 3 - .045 * math.sin(math.pi * x)); up = w * .42 * min(1, .5 + 2.2 * x) * (1 - x ** 7) ** .8; dn = w * min(1, .34 + 2.5 * x) * (1 - x ** 8) * (1, .74, .98, 1.12, 1)[k]; dx = L * (a1 - a0) / barbs * (.34 if k == 3 else .12 if k == 2 else 0); f = max(.03, 1 - x ** 5); hh, s = h * f, .05 * w * f + .02; up, dn = max(up, .05), max(dn, .05); bu, bd = min(1.1, up * .4), min(1.5, dn * .3)
        tilt = (.50, .16, .46, .86, .50)[k]; R.append([(x * L + q * dx, mid + y, z * (.2 + .8 * f)) for q, y, z in ((0, up, -e), (0, up, e), (0, up - bu, e + .8), (0, s * 2.6, hh * .52), (0, s * .8, hh), (0, -s * .8, hh), (.1, -s * 2.6, hh * .46), (.55, -dn * .55, hh * tilt), (.8, -dn + bd, e + .5 + .5 * (k == 3)), (1, -dn, e), (1, -dn, -e), (0, -s, -hb), (0, s, -hb))])
    R = np.array(R); p = loft(R, BLACK, ends=(True, False)); j = p.F % R.shape[1]; lo, hi = j.min(1), j.max(1); p.mat[(hi <= 2) | ((lo >= 8) & (hi <= 10))] = CHROME; return p


@piece
def wings():
    pc = Piece(400, 160, 50); O = A(17, -25, 0); fold = np.linspace(31.5, 25.5, 8); wide = (30, 19.5, 8.5, -2.5, -13.5, -25, -36.5, -47); size = (174, 181, 182, 166, 142, 116, 90, 64); width = (17, 19.5, 21, 21, 20, 18.5, 16.5, 14); zs = np.linspace(7, 33, 8)
    for side in (-1, 1):
        for i, L in enumerate(size):
            b = pc.bone(('left' if side < 0 else 'right') + f' blade {i + 1}', 'turn', O * (side, 1, 1), (0, 0, -side), 0, round(float(fold[i] - wide[i]), 1)); q = feather(L, width[i], 5 if i < 5 else 4 if i < 7 else 3).move(O + (0, 0, zs[i]), rot((0, 0, 1), fold[i])); pc.add(b, q if side > 0 else q.flip())
    spine = Worm([(0, 79, 12), (0, 58, 27), (0, 24, 33), (0, -12, 35), (0, -46, 27), (0, -80, 8)], [.5, 8, 15, 17, 12, .6], up=(0, .1, 1)); ribs = [Worm([(0, 34 - i * 13, 47 - abs(i - 2.2) * 2.4), (11, 37 - i * 13.5, 42 - abs(i - 2) * 2), (22 - i * 1.4, 45 - i * 14.5, 25), (25 - i * 2.2, 52 - i * 15.5, 10)], [3, 4.6, 4.2, .5], up=[(0, 0, 1), (.4, 0, .9), (.9, 0, .4), (1, 0, 0)]) for i in range(6)]
    def body(p):
        q = p.both(.5); d = spine(q, lambda u, v, t, r: ridge(u, v, r, r * .95, .4))
        for r_ in ribs: d = smin(d, r_(q, lambda u, v, t, r: ridge(u, v, r, r * .7)), 1.6)
        return smax(cut(d, egg(q.to((0, 3, 50)), 2.7, 27, 14), .8), -(p.z + 2), .5)
    pc.add(0, cast(body, (-34, -84, -2), (34, 84, 54), 4600, both=True), gem((4, 27, 3), (0, 3, 38.5), seg=16)); hub = turned([(11.5, 0), (11.5, 37), (10.4, 39.4), (8.6, 39.8), (7.6, 38.6), (6.6, 38.6), (6.2, 41.5), (5.2, 43.6), (3, 45), (.01, 45.6)], 28, GUN, lambda r, z: CHROME if z > 38.7 and r > 8 or r < 6.4 else GUN); pc.add(0, twin(hub.move((O[0], O[1], 0))))
    for a, l, w in ((66, 62, 7), (47, 52, 6.4), (-70, 40, 5.6)): d = A(math.cos(math.radians(a)), math.sin(math.radians(a)), 0); pc.add(0, twin(blade([O + d * 9 + (0, 0, 38), O + d * l * .5 + (5, 0, 41), O + d * l + (0, 0, 30)], [w * .8, w, .4], .5, (0, 0, 1), 9)))
    return pc


# ================================================================== the machines
def dense(P, step=12.0): P = np.asarray(P, float); return np.concatenate([a + (b - a) * np.linspace(0, 1, n, endpoint=False)[:, None] for a, b in zip(P, np.roll(P, -1, 0)) for n in [max(1, int(math.ceil(np.linalg.norm(b - a) / step)))]])
def bar(x0, y0, x1, y1): return [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]


def block(P, z0, z1, b=.9, mat=BLACK, trim=CHROME, holes=(), step=12.0, top=None):      # a machined block: an outline, anticlockwise, with a bevel round its front. holes: (outline, how deep, what its floor is made of). Points all over it for shadows to live on
    P = dense(P, step); Q = inset(P, b); zs = list(np.linspace(z0, z1 - b, max(2, int((z1 - b - z0) / 14) + 1))); r = [np.c_[P, np.full(len(P), z)] for z in zs] + [np.c_[Q, np.full(len(Q), z1)]]; o = [loft(np.array(r), mats=[mat] * (len(zs) - 1) + [trim])]; H = [dense(h, step) for h, *_ in holes]
    def inside(g, l): x, y = g[:, :1], g[:, 1:]; a, c = l, np.roll(l, -1, 0); s = (a[:, 1] > y) != (c[:, 1] > y); return (s & (x < (c[:, 0] - a[:, 0]) * (y - a[:, 1]) / np.where(c[:, 1] == a[:, 1], 1e-9, c[:, 1] - a[:, 1]) + a[:, 0])).sum(1) % 2 == 1
    lo, hi = Q.min(0), Q.max(0); g = np.stack(np.meshgrid(*[np.linspace(l, h, max(3, int((h - l) / step) + 2))[1:-1] for l, h in zip(lo, hi)], indexing='ij'), -1).reshape(-1, 2); near = lambda l: np.linalg.norm(g[:, None] - l[None], axis=2).min(1) > step * .4; ok = inside(g, Q) & near(Q)
    for h in H: ok &= ~inside(g, h) & near(h)
    f = lambda z: lambda x, y: 0 * x + z; o.append(sheet(Q, H, g[ok], f(z1), mat if top is None else top))
    for h, (_, deep, floor) in zip(H, holes): q = inset(h, min(b, .9)); o += [loft(np.array([np.c_[h, np.full(len(h), z1)], np.c_[q, np.full(len(h), z1 - min(b, .9))]] + [np.c_[q, np.full(len(h), z)] for z in np.linspace(z1 - min(b, .9), z1 - deep, max(2, int(deep / 12) + 1))[1:]]), mats=[trim] + [mat] * max(1, int(deep / 12))), sheet(q, z=f(z1 - deep), mat=floor)]
    return fuse(*o)


UPRIGHT, LYING = rot((1, 0, 0), -90), rot((0, 1, 0), 90)          # turns a thing made on the lathe so that it stands along Y, or lies along X


def post(prof, x, z, seg=24, mat=CHROME, of=None): return turned([(r, y) for r, y in prof], seg, mat, of, every=9).move((x, 0, z), UPRIGHT)          # round, along Y: (radius, height)


@piece
def hoof():
    pc = Piece(130, 220, 70); ram = pc.bone('hoof', 'move', (0, 0, 0), (0, -1, 0), 0, 42)
    hex_ = lambda x, y, r: [(x + r * math.cos(math.radians(a)), y + r * math.sin(math.radians(a))) for a in range(0, 360, 60)]; pc.add(0, block([(-54, -110), (54, -110), (63, -101), (63, -90), (-63, -90), (-63, -101)], 0, 53, 1.2, GUN), *[block(bar(x - 2.9, -107.6, x + 2.9, -91.6), 52.9, 59.4, 1.1, step=20) for x in range(-45, 46, 9)], *[block([(sg * a, b) for a, b in (((50, -106), (60, -98), (60, -92), (50, -92)) if sg > 0 else ((50, -92), (60, -92), (60, -98), (50, -106)))], 52.9, 58.4, 1.1, step=20) for sg in (1, -1)])          # the ribbed block
    pc.add(0, block(bar(-52, -84.4, 52, -72.4), 0, 60, 1.2, GUN, holes=[(bar(-43, -80, 43, -76.8), 3, BLACK)]), *[block(bar(x - 5.5, -90.5, x + 5.5, -84), 4, 47, .8, step=20) for x in (-55, 55)], plate(box(92, 4.6, .4, 1), [(0, 2), (0, 52), (.6, 53)], LIGHT, cap=LIGHT).move((0, -87.2, 0)))
    pc.add(0, block([(-53, 45), (53, 45), (63, 55), (53, 65), (-53, 65), (-63, 55)], 1, 50, 1.2, GUN, holes=[(hex_(sg * 44, 55, 7.4), 6, RUBBER) for sg in (-1, 1)]), block(bar(-27, 42.4, 27, 67.6), 13, 55, 1.6), *[plate(f, [(0, 54.9), (0, 56.2), (.6, 56.9)], CHROME, cap=CHROME, apex=58.4).move((0, 55, 0)) for f in mark(25, seg=3)])
    for x in (-52, 52): pc.add(0, post([(5.4, -86), (5.4, 48)], x, 24, 20), post([(5.4, -73), (9.6, -73), (9.6, -67.5), (8, -66), (5.4, -66)], x, 24, 6, GUN), post([(5.4, 39.6), (7.2, 39.6), (8.4, 41), (8.4, 45.5), (5.4, 45.5)], x, 24, 6, GUN), post([(4, 64), (8.6, 64), (8.6, 69), (7, 70.6), (4.4, 70.6), (4.4, 74), (3.4, 75.2), (.01, 75.6)], x, 24, 20, GUN, lambda r, y: CHROME if y > 70.5 else GUN))
    pc.add(0, post([(17, 32), (18.2, 33), (18.2, 39), (17, 40.5), (16, 40.5), (16, 43)], 0, 35, 40, GUN, lambda r, y: CHROME if r > 17.1 else GUN), post([(10.2, 30.8), (14.4, 30.8), (15.4, 32), (17, 32)], 0, 35, 40), post([(20, 66), (28, 66), (29.4, 67), (29.4, 73), (28, 74.4), (24, 74.4), (23.4, 75.4), (23.4, 98), (24, 99), (28, 99), (29.4, 100.2), (29.4, 106), (27.6, 108), (12, 108), (11, 109), (11, 110), (.01, 110)], 0, 35, 48, GUN, lambda r, y: CHROME if 75 < y < 98.5 or r > 28.6 else GUN))
    for a in (32, 72, 108, 148): x, z = 26.4 * math.cos(math.radians(a)), 35 + 26.4 * math.sin(math.radians(a)); pc.add(0, post([(1.9, 72), (1.9, 101)], x, z, 8), post([(3.5, 105.8), (3.5, 108.2), (2.6, 109.2), (.01, 109.2)], x, z, 6))
    for sg in (1, -1): pc.add(0, round_(sweep([(sg * 22, 91, 40), (sg * 34, 91, 40), (sg * 41, 85, 38), (sg * 42, 64, 34)], [3.3] * 4, lambda t, r: circle(10, r), 12, up=(0, 0, 1), mat=STEEL, ends=(False, False))), turned([(3, 0), (5, 0), (5, 4.5), (4, 5.4), (3.2, 5.4)], 6, CHROME).move((sg * 25, 91, 40), rot((0, 1, 0), 90 * sg)), post([(4.9, 64.8), (4.9, 69), (4, 70), (3.2, 70)], sg * 42, 34, 6))
    shank = Worm([(0, 28, 35), (0, 20, 34.5), (0, 11, 33.5)], [12.5, 14, 19], up=(0, 0, 1)); dew = Worm([(17, 22, 25), (27, 16, 24), (33, 1, 27)], [4.4, 5.8, .4], up=(1, 0, .2))
    def foot(p):                                                 # one cone of horn with two flats on either side, so that each toe has a keel, split down the middle
        q = p.both(.01); t = F4(10) - q.y; a, b, zc = F4(18.6) + t * F4(.34), F4(18) + t * F4(.30), F4(32.5) + t * F4(.12); d = oval(q.x, q.z - zc, a, b) * F4(.95); d = smax(d, (q.x * F4(.62) + (q.z - zc) * F4(.79) - (a * F4(.62) + b * F4(.79)) * F4(.715)) * F4(.97), .3); d = smax(d, q.y - F4(10.5), .5); d = smax(d, -(q.y + F4(30.4)), .3)
        d = smax(d, F4(.9) + t * F4(.085) + np.maximum(q.z - zc, 0) * F4(.03) - q.x, 1.6); d = cut(d, smax(np.minimum(np.abs(q.y + F4(18)), np.abs(q.y + F4(22.5))) - F4(.5), -(d + F4(.9)), .2), .3)
        d = np.minimum(d, smin(shank(p), hoop(p.to((0, 10.5, 33.5), rot((1, 0, 0), 90)), 18.8, 3.3, 1.25), 2.5)); d = smin(d, dew(q, lambda u, v, t, r: ridge(u, v, r, r * .8)), 1.5); return smax(d, -(p.z + 2), .5)
    for j in range(-3, 4): a_ = math.radians(j * 27); n_ = A(math.sin(a_), 0, math.cos(a_)); c_ = A(0, 11, 33.5) + n_ * (20.2, 0, 20.2); pc.add(ram, blade([c_ + (0, 9, 0) - n_ * 3, c_ + (0, 3, 0) + n_ * 2, c_ + (0, -9 + abs(j) * .8, 0) + n_ * 2.4], [3.2, 4.6, .35], .5, n_, 7))          # a crown of spikes, upside down
    pc.add(ram, cast(foot, (-44, -34, -2), (44, 32, 72), 3800, both=True, trim=CHROME), post([(9.4, 40), (9.4, 92)], 0, 35, 32), post([(9.4, 26), (14.2, 26.2), (14.6, 27), (14.6, 29), (14, 29.8), (9.4, 30), (9.4, 41)], 0, 35, 32, CHROME, lambda r, y: GUN if r > 14.5 else CHROME)); return pc


@piece
def anvil():
    pc = Piece(210, 160, 70); P = A(92, 5, 33); ham = pc.bone('hammer', 'turn', P, (0, 0, -1), 0, 38)
    beak = Worm([(-14, -35, 33), (-42, -33.5, 33), (-74, -26, 33), (-104, -14, 33)], [16.4, 14.2, 8.6, .4], up=(0, 1, 0), n=90); arm_ = Worm([(50, -74, 33), (80, -66, 33), (97, -42, 33), (99, -16, 33), (92, 5, 33)], [9, 11.5, 9.5, 7.6, 7.2], up=[(-.2, 1, 0), (-.5, .85, 0), (-.95, .3, 0), (-1, 0, 0), (-.95, -.3, 0)], n=110)
    def body(p):                                                 # what is cast: the waist, the horn and the arm
        d = smin(brick(p.to((15, -52, 32)), 24, 18, 18, 3), brick(p.to((14, -72, 31)), 40, 4.4, 25, 3), 15); d = smin(d, brick(p.to((6, -32, 33)), 25, 4, 20, 3), 13); d = smin(d, arm_(p, lambda u, v, t, r: slabby(u, v, F4(22) - F4(6) * t, r)), 9); d = np.minimum(d, drum(p.to((92, 5, 33)), 12, 18)); d = cut(d, brick(p.to((90, 5, 33)), 24, 24, 9.4, 0), .4)
        d = np.minimum(d, beak(p, lambda u, v, t, r: oval(u, v, r * F4(1.28), r))); d = cut(d, drum(p.to((15, -52, 56)), 14.4, 6.6), .5); d = cut(d, oval(p.x - F4(14), p.y + F4(84), F4(21), F4(16.5)), .4); return smax(smax(smax(d, np.minimum(np.minimum(p.y + F4(19), F4(70) - p.x), p.x + F4(30)), .3), -(p.y + F4(79)), .4), -(p.z + 2), .5)
    def slabby(u, v, w, h): a, b = np.abs(u) - w, np.abs(v) - h; return smax(np.maximum(a, b), (np.abs(u) + np.abs(v) - (w + h) + F4(5.2)) / F4(1.414), .3)
    pc.add(0, cast(body, (-107, -82, -2), (110, 20, 64), 6400, .55, bevel=.6, long=18)); arch = [(14 + 19.5 * math.cos(t), -84 + 15 * math.sin(t)) for t in np.linspace(math.pi - .244, .244, 13)]
    pc.add(0, block([(-29, -37), (31, -37), (65, -22.5), (65, -15), (-29, -15)], 7, 58, 1.3), block(bar(-40, -36.4, -28.4, -18.2), 11, 54.5, 1.1), block([(-43, -80.4), *arch, (71, -80.4), (71, -77.5), (57, -67), (-29, -67), (-43, -77.5)], 2, 58, 1.3), plate(box(6.6, 6.6, .5, 1), [(0, 0), (0, .25)], RUBBER, cap=RUBBER).move((55, -15, 33), UPRIGHT))          # what is machined: the face, the step, the feet
    pc.add(0, turned([(14.2, 46), (14.2, 50.6), (13.2, 51.4), (12.2, 50.8), (12.2, 49.6), (.01, 49.6)], 36, CHROME, lambda r, z: CHROME if r > 12.1 else GUN, loc=(15, -52, 0)), *[plate(f, [(0, 49.5), (0, 51.0), (.6, 51.6)], CHROME, cap=CHROME, apex=53).move((15, -52, 0)) for f in mark(19, seg=3)])
    pc.add(0, plate(box(46, 17, 1.2, 1), [(0, 0), (0, 3.2), (.8, 4.0)], LIGHT, cap=LIGHT).move((6, -15, 34), UPRIGHT))          # hot iron, where the hammer lands
    pc.add(0, plate(box(76, 1.8, .8, 2), [(0, 57.9), (0, 58.6), (.5, 59.0)], CHROME, cap=CHROME).move((17, -21, 0)))
    pc.add(0, turned([(5.6, 50.6), (9.2, 50.6), (9.2, 54.4), (8, 56), (4, 56), (3.2, 54.8), (.01, 54.8)], 24, CHROME, loc=(P[0], P[1], 0)), *[turned([(4.2, 0), (4.2, 1.6), (3.4, 2.2), (.01, 2.4)], 10, CHROME, loc=(x, y, z)) for x, y, z in ((-29, -73.4, 57.9), (57, -73.4, 57.9))])
    def head(p):
        q = p.to((8, 5.2, 33)); d = brick(q, 14, 16.4, 17, 0); d = smax(d, (np.abs(q.x) + np.abs(q.z) - F4(23)) / F4(1.414), .4); neck = np.abs(np.abs(q.y) - F4(9.6)) - F4(1.5); d = cut(d, smax(neck, -(smax(brick(q, 12.2, 19, 15.2, 0), (np.abs(q.x) + np.abs(q.z) - F4(20.6)) / F4(1.414), .2)), .3), .4); d = smax(d, (np.abs(q.x) + np.abs(q.y) - F4(28.6)) / F4(1.414), .4); d = smax(d, (np.abs(q.z) + np.abs(q.y) - F4(31.4)) / F4(1.414), .4); return np.minimum(d, brick(p.to((24, 5, 33)), 4, 7.4, 7.4, 0))
    pc.add(ham, cast(head, (-9, -15, 12), (31, 25, 54), 1500, .5, bevel=.8, mat=lambda Q: np.where(np.abs(Q[:, 1] - 5.2) > 11.0, CHROME, BLACK), long=12)); pc.add(ham, turned([(5.0, 24), (5.6, 28), (5.6, 33), (4.6, 34), (4.0, 46), (4.4, 47), (5.0, 48), (5.0, 49.4), (4.4, 50.6), (5.2, 51.8), (5.2, 53.2), (4.5, 54.4), (5.3, 55.6), (5.3, 57), (4.6, 58.2), (5.4, 59.4), (5.4, 60.8), (4.7, 62), (5.5, 63.2), (5.5, 64.6), (4.8, 65.8), (5.6, 67), (5.6, 68.4), (5.4, 70), (6.2, 71), (6.2, 75), (5.4, 76), (5.4, 84)], 18, STEEL, lambda r, z: RUBBER if 47 < z < 70 else CHROME if 70 < z or z < 34 else STEEL).move((0, 5, 33), LYING))
    pc.add(ham, turned([(5.4, -8.4), (9.4, -8.4), (10, -7.6), (10, 7.6), (9.4, 8.4), (5.4, 8.4)], 28, CHROME).move(P)); return pc


@piece
def vise():
    pc = Piece(240, 180, 60); X = (-80, 0, 80); bones = [pc.bone(f'{n} {"upper" if k else "lower"} ram', 'move', (0, 0, 0), (0, -1 if k else 1, 0), 0, 34) for k in (1, 0) for n in ('left', 'middle', 'right')]; bars = [pc.bone(f'{n} bar', 'scale', (x, 0, 24), (0, 1, 0), .1, 1) for n, x in zip(('left', 'middle', 'right'), X)]
    chop = lambda w, h, c: [(-w + c, -h), (w - c, -h), (w, -h + c), (w, h - c), (w - c, h), (-w + c, h), (-w, h - c), (-w, -h + c)]; fr = [block(chop(36, 89.5, 10), 0, 41, 1.4, GUN, holes=[(chop(21.5, 57, 9), 39, RUBBER)], step=15)]          # the frame, and the chamber in it
    fr += [block(bar(-17.5, y0, 17.5, y1), 20, 49.5, 3.4, step=18) for y0, y1 in ((55.5, 89.8), (-89.8, -55.5))] + [block(bar(x0, -15, x1, 15), 8, 45, 2.4, step=18) for x0, x1 in ((28.6, 37.4), (-37.4, -28.6))] + [plate(box(1.5, 30, .5, 1), [(0, 40.9), (0, 41.5), (.4, 41.9)], CHROME, cap=CHROME).move((sx * 29, sy * 34, 0)) for sx in (-1, 1) for sy in (-1, 1)]
    fr += [(lambda c: c if sx > 0 else c.flip())(blade([(31, y, 41), (24.5, y * .96, 48.5), (17.5, y * .90, 50), (11.4, y * .80, 45.5)], [3.2, 4.4, 3.4, .3], .6, (0, 0, 1), 7)) for sx in (-1, 1) for y in (-38, -21, 21, 38)]; fr = join(fr)          # claws that close over it
    def ram(p): q = p.both(.01); d = brick(q.to((0, 46, 24)), 18, 8, 17, 0); d = smax(d, (q.x + (p.y - F4(46.5)) - F4(21.5)) / F4(1.414), .4); d = smax(d, (p.z + (p.y - F4(46.5)) - F4(44.5)) / F4(1.414), .4); tooth = np.maximum(np.abs((p.x) % F4(9) - F4(4.5)) * F4(1.75), np.abs((p.z - F4(24)) % F4(11.4) - F4(5.7)) * F4(1.3)) - F4(5.2) - (p.y - F4(43.4)); d = smax(d, tooth * F4(.5), .1); return d
    rm = cast(ram, (-20, 34, 4), (20, 56, 44), 560, .4, True, bevel=.5, mat=lambda Q: np.where(Q[:, 1] < 45.2, CHROME, GUN)); thread = [(6.8, 52)] + [q for i in range(6) for q in ((8.3, 54.6 + i * 5.2), (8.3, 56.0 + i * 5.2), (6.7, 57.6 + i * 5.2))] + [(7.4, 87), (.01, 88)]; rod_ = join(post([(11.5, 52.8), (11.5, 55.6), (10.4, 56.6), (7, 56.6)], 0, 24, 16, GUN), post(thread, 0, 24, 14, CHROME)); half = join(rm, rod_); low = Part(half.V * (1, -1, 1), half.F[:, ::-1], half.mat, half.glow, half.normals()[:, ::-1] * (1, -1, 1))
    for i, x in enumerate(X):
        pc.add(0, fr.copy().move((x, 0, 0))); pc.add(bones[i], half.copy().move((x, 0, 0))); pc.add(bones[3 + i], low.copy().move((x, 0, 0))); pc.add(0, *[plate(box(34, 2.2, .6, 1), [(0, 2), (0, 5.2), (.5, 6)], BLACK, cap=BLACK).move((x, y, 0)) for y in range(-48, 49, 12)])
        tube = turned([(6.4, -37.5), (7.6, -36), (7.6, -12), (7.6, 12), (7.6, 36), (6.4, 37.5), (.01, 37.5)], 18, LIGHT, glow=i); pc.add(bars[i], tube.move((x, 0, 24), UPRIGHT))
        for sx in (-1, 1):
            for sy in (-1, 1): pc.add(0, nut(4.6, .01, 40.9, 45.2, 12, CHROME).move((x + sx * 26.4, sy * 69, 0), rot((0, 0, 1), 90)))
        for j in range(i + 1): pc.add(0, gem((1.8, 1.8, 1.2), (x + (j - i / 2) * 6.4, 72.6, 49.2), mat=CHROME, seg=10))          # one, two, three
    return pc


def reach(D, r0, r1, turn):                                     # how long a tonearm must be, if its stylus is to stand on r0 and, `turn` degrees on, on r1. D: from its pivot to the middle of the record. Also the angle to the middle when it is on r1
    best = min(np.arange(D - 24, D + 12, .01), key=lambda L: abs(math.degrees(math.acos(min(1, (L * L + D * D - r0 * r0) / (2 * L * D))) - math.acos(min(1, (L * L + D * D - r1 * r1) / (2 * L * D)))) - turn)); return best, math.degrees(math.acos((best * best + D * D - r1 * r1) / (2 * best * D)))


@piece
def relic():
    pc = Piece(240, 240, 40); C, P = A(-28, 8, 0), A(87, 87, 0); plat, arm, cap = pc.bone('platter', 'turn', C, (0, 0, 1), 0, 360), pc.bone('tonearm', 'turn', P, (0, 0, -1), 0, 44), pc.bone('pitch', 'move', (0, 0, 0), (0, 1, 0), -20, 20); rad = math.radians; pc.bones[arm]['stops'] = [0, 24, 44]; pc.bake = [({arm: 0, cap: .5}, (0, plat)), ({arm: .55, cap: .5}, (arm, cap))]; pc.ring = [(plat, C)]
    L, phi = reach(math.hypot(*(C - P)[:2]), 75, 31, 20); tip = math.degrees(math.atan2(P[0] - C[0], P[1] - C[1])) - 44 - phi; sty = P + A(-L * math.sin(rad(tip)), -L * math.cos(rad(tip)), 0)          # where the stylus is when the arm is parked
    S = box(240, 240, 15, 6); T = 15.0; pc.add(0, plate(S, [(0, 0), (0, 3.2), (1.4, 4.4), (1.4, 6.2), (0, 7.4), (0, 11), (3.4, 14.4), (4.6, 15)], GUN, mats=[BLACK, CHROME, RUBBER, CHROME, BLACK, BLACK, CHROME]))
    well, pit, foot = circle(72, 89.5) + C[:2], rrect(7.6, 66, 3.2, 3) + (104, -70), circle(32, 23) + P[:2]; g = np.array([(x, y) for x in range(-110, 111, 11) for y in range(-110, 111, 11)], float); ok = (np.abs(np.hypot(*(g - C[:2]).T)) > 100) & (np.hypot(*(g - P[:2]).T) > 30) & ~((np.abs(g[:, 0] - 104) < 8) & (np.abs(g[:, 1] + 70) < 38)); more = np.concatenate([g[ok], circle(72, 92.5, .04) + C[:2], circle(60, 97, .02) + C[:2], circle(32, 26.5, .1) + P[:2]]); more = more[(np.abs(more) < 113).all(1)]
    pc.add(0, sheet(S(4.6), [well, pit, foot], more, lambda x, y: 0 * x + T, GUN), loft(np.array([np.c_[circle(72, r) + C[:2], np.full(72, z)] for r, z in ((89.5, T), (88.8, T - .8), (88.8, 9), (70, 9))]), RUBBER), loft(np.array([np.c_[rrect(7.6 - 2 * k, 66 - 2 * k, 3.2 - k, 3) + (104, -70), np.full(16, z)] for k, z in ((0, T), (.6, T - .6), (.6, 9))]), CHROME, mats=[CHROME, GLOSS]), sheet(rrect(6.4, 64.8, 2.6, 3) + (104, -70), z=lambda x, y: 0 * x + 9, mat=RUBBER))
    for i in range(9): w = (9 if i % 4 == 0 else 5.5); y = -90 + i * 5; pc.add(0, plate(box(w, .9, .2, 1), [(0, T), (.1, T + .25)], CHROME, cap=CHROME).move((96.5 - w / 2, y, 0)))          # the pitch scale
    # platter, mat, record
    at = lambda p: p.move(C); pc.add(plat, at(turned([(80, 11), (88, 11), (88, 14.6), (87.4, 15.6), (84.2, 21.6), (83.2, 22.2), (80.6, 22.2), (80.2, 21.6)], 96, BLACK, lambda r, z: CHROME if z > 21.5 or 14.5 < z < 15.5 else BLACK))); n_ = unit(A(6.0, 3.2)); dots = []
    for q, N, w in ((.20, 84, 1.0), (.50, 96, .82), (.79, 108, .64)):
        r, z = 87.4 + (84.2 - 87.4) * q + n_[0] * .16, 15.6 + 6.0 * q + n_[1] * .16; t = unit(A(84.2 - 87.4, 6.0)) * w * .95
        for i in range(N): a = 2 * math.pi * i / N; c, s_ = A(math.cos(a), math.sin(a), 0), A(-math.sin(a), math.cos(a), 0); o = c * r + (0, 0, z); u = c * t[0] + (0, 0, t[1]); dots.append(Part([o - s_ * w - u, o + s_ * w - u, o + s_ * w + u, o - s_ * w + u], [(0, 1, 2), (0, 2, 3)], CHROME))          # the strobe dots
    pc.add(plat, at(join(dots)), at(turned([(80.2, 21.4), (80.2, 22.0), (79, 22.2)], 96, RUBBER)), at(turned([(79, 21.8), (79.6, 22.5), (79.6, 23.0), (78.6, 23.5), (76.4, 23.4), (60, 23.4), (44, 23.4), (29.5, 23.4), (28.4, 23.7), (27.2, 23.7)], 96, VINYL)), at(turned([(27.2, 23.5), (27.0, 24.1), (25.6, 24.2), (25.2, 24.0), (3.4, 24.0)], 64, GUN, lambda r, z: CHROME if r > 25.1 else GUN)), at(turned([(3.4, 23.9), (3.2, 24.6), (2.2, 24.8), (1.9, 27.6), (1.3, 28.6), (.01, 28.8)], 20, CHROME)))
    for f in mark(37, seg=4): pc.add(plat, at(plate(f, [(0, 23.9), (0, 24.5), (.5, 24.9)], CHROME, cap=CHROME, apex=25.5)))
    # tonearm: still base, then everything that swings
    here = lambda p: p.move(P); pc.add(0, here(turned([(23, T - .1), (23, 16.4), (22, 17.4), (19, 17.4), (18.2, 16.6), (15, 16.6), (14.2, 17.4), (13.4, 21), (12.6, 21.8), (8, 21.8)], 48, GUN, lambda r, z: CHROME if r > 18.1 or 13.3 < r < 15 else GUN)))
    for a in range(0, 360, 30): c = A(math.cos(rad(a)), math.sin(rad(a)), 0); pc.add(0, here(plate(box(2.6, .8, .2, 1), [(0, 16.6), (0, 16.9)], CHROME, cap=CHROME).move(c * 16.6, rot((0, 0, 1), a))))
    pc.add(arm, here(turned([(9.4, 21.6), (9.4, 24.6), (8.4, 25.8), (4, 25.8)], 32, CHROME)), plate(box(15, 13, 2, 2), [(0, 25.4), (0, 35.6), (.9, 37.2), (1.8, 37.6)], BLACK, cap=BLACK, mats=[BLACK, CHROME, CHROME]).move(P), *[turned([(3.6, 0), (3.6, 1.4), (2.9, 2.2), (1.4, 2.2), (1.2, 1.4), (.01, 1.4)], 16, CHROME).move(P + (sg * 7.5, 0, 31.5), rot((0, 1, 0), 90 * sg)) for sg in (1, -1)])
    way = [P + (0, 8, 31.6), P + (0, -20, 31.6), P + (3.2, -44, 31.2), P + (5.4, -66, 30.8), P + (3.6, -86, 30.4), sty + (1.6, 22, 30)]; pc.add(arm, round_(sweep(way, [2.5, 2.5, 2.4, 2.3, 2.2, 2.1], lambda t, r: circle(12, r), 34, mat=CHROME, ends=(False, False))), turned([(2.3, -20), (3.6, -19.4), (3.6, -14.6), (2.4, -14)], 16, GUN).move(P + (0, 0, 31.6), UPRIGHT @ rot((1, 0, 0), 180)))
    pc.add(arm, turned([(2.5, 7), (4.4, 7.4), (4.4, 10.6), (3.2, 11), (3.2, 12), (8.4, 12), (9, 12.8), (9, 14.4), (8.3, 15), (8.3, 16.4), (9, 17), (9, 25.2), (8.2, 26.4), (3.6, 26.4), (3.2, 25.4), (.01, 25.4)], 32, GUN, lambda r, z: CHROME if z < 11.2 or 12 <= z < 14.6 or z > 25.3 or r < 3.7 else GUN).move(P + (0, 0, 31), UPRIGHT))
    d = unit(sty - way[-2] + (0, 0, 26)); d = unit(A(d[0], d[1], 0)); e = A(-d[1], d[0], 0); H = np.stack([e, -d, A(0, 0, 1)], 1); sh = sty * (1, 1, 0); shell = [(4.6, 17), (5.6, 9), (5.8, -2), (5.0, -8), (3.0, -10)]; O = np.array([(-x, y) for x, y in shell] + [(x, y) for x, y in shell[::-1]]); pc.add(arm, turned([(2.2, 0), (3.3, .4), (3.3, 4.6), (2.6, 5)], 16, CHROME).move(sh - d * 20.5 + (0, 0, 29.9), facing(d, (0, 0, 1))))
    pc.add(arm, plate(lambda k: inset(O, k), [(0, 28.4), (0, 30.2), (.7, 31)], BLACK, cap=BLACK, mats=[BLACK, CHROME]).move(sh, H), plate(box(8.4, 13, 1, 1), [(0, 25.2), (0, 28.4)], GUN).move(sh + d * -1.5, H), Part((np.array([(5.2, -5, 30.4), (5.2, -2.2, 30.4), (11.5, -6.5, 32.2), (11.5, -5, 32.2), (14, -8.5, 35), (14, -7.6, 35)]) @ H.T) + sh, [(0, 2, 1), (1, 2, 3), (2, 4, 3), (3, 4, 5), (0, 1, 2), (1, 3, 2), (2, 3, 4), (3, 5, 4)], CHROME), *[turned([(1.5, 30.9), (1.5, 31.5), (1.0, 31.8), (.01, 31.8)], 10, CHROME).move(sh + e * x - d * y) for x, y in ((-2.6, 5), (2.6, 5), (-2.6, -3), (2.6, -3))], turned([(.01, 23.9), (.5, 25.2)], 6, CHROME).move(sh))
    pc.add(0, turned([(3.2, T), (3.2, 15.8), (2.0, 16.4), (2.0, 26), (2.8, 26.6), (2.8, 28), (.01, 28)], 16, CHROME, loc=tuple(P[:2] + (5.4, -62)) + (0,)))
    # the pitch slider's cap, the start button, the strobe
    pc.add(cap, plate(box(17, 10.5, 1.8, 3), [(0, 15.4), (0, 19.2), (.8, 21), (1.8, 21.6)], GUN, cap=GUN, mats=[BLACK, CHROME, CHROME]).move((104, -70, 0)), plate(box(13.2, 1.3, .5, 1), [(0, 21.5), (0, 22.1)], CHROME, cap=CHROME).move((104, -70, 0)), *[plate(box(13.2, 1.0, .4, 1), [(0, 21.5), (.1, 22.0)], BLACK, cap=BLACK).move((104, -70 + y, 0)) for y in (-3, 3)])
    pc.add(0, plate(box(25, 25, 3, 3), [(0, T - .1), (0, 16.2), (.7, 17), (1.6, 17), (2.1, 16)], CHROME).move((-99, -99, 0)), plate(box(20.6, 20.6, 2, 3), [(0, 15.4), (0, 17.6), (.8, 18.4)], GLOSS, cap=GLOSS, apex=18.1).move((-99, -99, 0))); o = C[:2] + A(-.72, -.694) * 104.5; pc.add(0, turned([(8.4, T - .1), (8.4, 17), (7.6, 18), (6.8, 18), (6.8, 24.6), (6, 25.8), (4.6, 25.8), (4.2, 25)], 28, GUN, lambda r, z: CHROME if z > 24.5 or r > 7.5 else GUN, loc=(*o, 0)), turned([(4.2, 24.6), (3.4, 25.6), (1.8, 26.2), (.01, 26.4)], 18, LIGHT, loc=(*o, 0)))
    slit = [(6.9, 18.5 + q * 5, w) for q in (0, 1) for w in (-1, 1)]; n = unit(A(.72, .694, 0)); u = A(-n[1], n[0], 0); pc.add(0, Part([A(*o, 0) + n * 6.95 + u * w * 3.2 + (0, 0, z) for _, z, w in slit], [(0, 1, 3), (0, 3, 2)], LIGHT))
    for i in range(2): pc.add(0, plate(box(12, 6, 1.4, 2), [(0, T - .1), (0, 16.2), (.6, 16.8)], CHROME if i == 0 else GLOSS, cap=GLOSS, mats=[BLACK, CHROME]).move((-74 + i * 15, -106, 0)))
    pc.add(0, turned([(8, T - .1), (8, 15.8), (7.2, 16.3), (6.4, 15.7), (2.4, 12.6), (.01, 12.4)], 32, CHROME, lambda r, z: CHROME if r > 6.3 else STEEL, loc=(-104, 104, 0))); return pc


# ================================================================== pictures of what is in the file, to judge it by
def look(path, out, names):
    os.makedirs(out, exist_ok=True); P = load(path); ICEY = (.28, .66, .87)
    for n in names:
        e, r, i = P[n]; big = extent(e, r); w, h = big[3] - big[0], big[4] - big[1]
        sc = fresh(); room(1.0); sc.render.film_transparent = False; sc.cycles.samples = int(os.environ.get('SAMPLES', 48)); ms = [mat('m0', (.115, .125, .145), 1, .07), mat('m1', (.74, .78, .84), 1, .07), mat('m2', (.085, .095, .112), 1, .33), mat('m3', (.011, .012, .014), 0, .62), mat('m4', (.004, .005, .006), 0, .07, coat=1), mat('m5', (.30, .32, .36), 1, .28, aniso=.8, radial=True), mat('m6', (0, 0, 0), 0, .3, emit=ICEY, power=2.4), mat('m7', (.006, .006, .007), 0, .22, coat=1, coat_rough=.15), mat('m8', (.002, .003, .004), 0, .03), mat('m9', (.10, .11, .13), 1, .13)]
        nt = ms[9].node_tree; uv = nt.nodes.new('ShaderNodeUVMap'); uv.uv_map = 'uv'; im = scales_picture(); tx = nt.nodes.new('ShaderNodeTexImage'); tx.image = im; mp = nt.nodes.new('ShaderNodeMapping'); mp.inputs['Scale'].default_value = (8, 12, 1); nt.links.new(uv.outputs[0], mp.inputs[0]); nt.links.new(mp.outputs[0], tx.inputs[0]); bp = nt.nodes.new('ShaderNodeBump'); bp.inputs['Distance'].default_value = 1.0; bp.inputs['Strength'].default_value = .9; nt.links.new(tx.outputs[0], bp.inputs['Height']); nt.links.new(bp.outputs[0], nt.nodes['Principled BSDF'].inputs['Normal'])
        S = max(w, h); pl = mat('pl', (.030, .034, .041), 1, .36, scratch=.07); g = solid_mesh('plate', A((-9 * S, -9 * S, 0), (9 * S, -9 * S, 0), (9 * S, 9 * S, 0), (-9 * S, 9 * S, 0)), np.array([(0, 1, 2), (0, 2, 3)]))
        if not e['o'][2] - e['s'][2] < -5: put(g, 'plate', pl)
        lamp((-.9 * S, 1.3 * S, 2.0 * S), .7 * S, 26 * S * S); lamp((1.2 * S, -.4 * S, 1.2 * S), .25 * S, 2.2 * S * S, VIOLET); lamp((-1.2 * S, -.8 * S, 1.0 * S), .2 * S, 1.5 * S * S, ICE)
        poses = [('', None)] + ([('_open', {b: .17 if q.get('range') == [0, 360] else 1 for b, q in enumerate(e['bones'])})] if len(e['bones']) > 1 else [])          # at rest, and moved all the way. What turns for ever is shown a little further round
        for pn, u in poses:
            V, N = posed(e, r, u); me = solid_mesh(n, V, i, N); o = bpy.data.objects.new(n, me); bpy.context.collection.objects.link(o)
            for m in ms: me.materials.append(m)
            me.polygons.foreach_set('material_index', r['mat'][i[:, 0]].astype(np.int32)); l = me.uv_layers.new(name='uv'); q = np.empty(len(me.loops), np.int32); me.loops.foreach_get('vertex_index', q); l.data.foreach_set('uv', (r['uv'][q] / 256).astype(F4).ravel())
            for vn, yaw, pitch in (('front', 0, 0), ('side', 34, 20)):
                R = rot((0, 1, 0), yaw) @ rot((1, 0, 0), -pitch); seen = [posed(e, r, q)[0] @ R for _, q in poses]; lo, hi = np.min([v.min(0) for v in seen], 0), np.max([v.max(0) for v in seen], 0); c = R @ ((lo + hi) / 2); w, h = (hi - lo)[:2] * 1.08 + 4          # framed so that every pose fits
                W = int(os.environ.get('WIDE', 480)); cam = camera(w, h, W / max(w, h), z=2000); cam.data.clip_end = 9000; cam.matrix_world = Matrix.Translation(Vector(c)) @ Matrix(np.block([[R, (R @ A(0, 0, 2000))[:, None]], [np.zeros((1, 3)), np.ones((1, 1))]])); shoot(f'{out}/{n}_{vn}{pn}.png')
            bpy.data.objects.remove(o)
        print('looked at', n, flush=True)


def scales_picture():                                           # how the page might draw scales, only for the pictures here
    n = 128; y, x = np.mgrid[0:n, 0:n] / n; h = np.zeros((n, n))
    for cx, cy in [(i + (j % 2) * .5, j * .5) for i in range(-1, 3) for j in range(-1, 4)]: d = np.sqrt(((y - cy) / .62) ** 2 + ((x - cx) / .56) ** 2); h = np.maximum(h, np.where(d < 1, (1 - d ** 3) * (.35 + .65 * np.clip((x - cx) + .5, 0, 1)), 0))
    im = bpy.data.images.new('scales', n, n, float_buffer=True, is_data=True); im.pixels.foreach_set(np.stack([h, h, h, np.ones_like(h)], -1).astype(F4).ravel()); return im


if __name__ == '__main__':
    a = sys.argv[sys.argv.index('--') + 1:]; path = a[0]; only = a[a.index('--only') + 1].split(',') if '--only' in a else list(MAKE); out = a[a.index('--look') + 1] if '--look' in a else None; fresh(); have = load(path) if os.path.exists(path) and '--only' in a else {}
    if '--keep' not in a:                                        # --keep: only look, build nothing
        for n in only: have[n] = build(n)
        save(path, have)
    if out: look(path, out, only)
