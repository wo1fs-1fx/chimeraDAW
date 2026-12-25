# HOLLOW, the skogsra: from the front a woman, from behind a hollow tree. Whoever followed her into the wood saw her back too late.
# So the tree has its back to you: strands of iron, each one piece from the tip of a root to the tip of a branch, part round a hole, and in the hole is her face, seen from inside. What stands out of a face goes into this one, so it seems to turn after you when the rack is tilted.
# She looks about slowly, her tail hangs out and sways, and the light in the trunk runs outward through the cracks.
import beasts, beasts3
from beasts3 import *

HOLE, BIG, RIM, INTO = A(0, -4, 0), .90, 45.0, .54                # the middle of the hole, how big the mask is, how high its rim stands, and how deep it goes in for what it would stand out


# ================================================================== the mask: heights over a plane, x and y from the middle of the face
def curve(P, n=60): P = np.c_[np.asarray(P, float), np.zeros(len(P))]; return line(P, n)[0][:, :2]
def away(x, y, C, bent=True):                                    # how far from a line (above zero: on its left), and how far along it, 0 to 1
    C = curve(C) if bent else np.asarray(C, float); a, d = C[:-1], np.diff(C, axis=0); l = (d * d).sum(1); L = np.r_[0, np.cumsum(np.sqrt(l))]; best, side, at = np.full(x.shape, 1e9), np.ones(x.shape), np.zeros(x.shape)
    for i in range(len(a)): u, v = x - a[i, 0], y - a[i, 1]; t = np.clip((u * d[i, 0] + v * d[i, 1]) / l[i], 0, 1); p, q = u - t * d[i, 0], v - t * d[i, 1]; e = p * p + q * q; k = e < best - 1e-9; best = np.where(k, e, best); side = np.where(k, np.where(d[i, 0] * v - d[i, 1] * u < 0, -1, 1), side); at = np.where(k, (L[i] + t * (L[i + 1] - L[i])) / L[-1], at)
    return np.sqrt(best) * side, at
def bump(x, y, a, b, p=2): return np.exp(-((np.abs(x) / a) ** p + (np.abs(y) / b) ** p))
def outline(x, y): t = (y - 1) / 46; w = 31 * (1 + .15 * t - .07 * np.exp(-((t + .62) / .24) ** 2)); return np.sqrt((x / w) ** 2 + t ** 2)          # 1 at its edge

BROW = [(2.2, 1.0), (2.4, 7.0), (4.6, 12.4), (10.5, 16.6), (18.5, 17.6), (25.5, 13.6), (29.5, 8.0)]
LIDS = [(5.6, .6), (9.4, 3.8), (15, 5.3), (20.4, 5.2), (25.4, 7.4)], [(5.6, .6), (9.6, .4), (15, 1.0), (20.6, 3.0), (25.4, 7.4)]
LIPS = [(-9.6, -22.3), (-4, -22.0), (0, -22.7), (4, -22.0), (9.6, -22.3)], [(-9.6, -22.3), (-4.6, -24.3), (0, -24.8), (4.6, -24.3), (9.6, -22.3)]
CHIP = [(9, 50), (10.4, 41.5), (15.2, 38.6), (16.4, 33.4), (22.4, 31.6), (23.6, 26.0), (34, 21.2)]
CRACKS = [([(15.2, 38.6), (12.6, 33.0), (13.4, 27.4), (9.6, 22.4), (10.6, 17.5)], .95), ([(12.6, 33.0), (6.8, 30.2), (3.0, 31.4), (-2.6, 28.4)], .7), ([(23.6, 26.0), (22.6, 20.0), (24.6, 14.6), (22.8, 9.0)], .9), ([(21.8, 1.8), (22.8, -4.0), (19.4, -9.6), (20.6, -15.0), (17.0, -20.5), (17.8, -25)], .85), ([(19.4, -9.6), (14.6, -12.0), (12.8, -15.6)], .6), ([(-30, -8), (-24.4, -9.8), (-22.6, -14.4), (-17.2, -16.0)], .75)]
DEEP_EYES = 2.4                                                  # how far behind the bone the light in the eyes and the mouth lies
def between(x, y, lines): return np.maximum(away(x, y, lines[0])[0], -away(x, y, lines[1])[0])          # below zero: under the one and over the other
def slits(x, y): return between(np.abs(x), y, LIDS)
def lips(x, y): return between(x, y, LIPS)
def broken(x, y): return away(x, y, CHIP, False)[0]               # above zero: a piece of it is gone

def dome(x, y): return 19.5 * np.maximum(1 - np.minimum(outline(x, y), 1) ** 2.3, 0) ** .72
def features(x, y):
    X = np.sqrt(x * x + .09); r = outline(x, y); b0 = dome(x, y); b = b0 + 1.4 * bump(x, y - 27, 19, 12) + 1.0 * bump(X - 12, y - 24, 9, 7) + 3.2 * bump(X - 19.0, y + 5.0, 9, 6.5) - 3.0 * bump(X - 17.5, y + 21, 7.5, 9) + 4.0 * bump(x, y + 37.0, 8, 5.4) - 2.2 * bump(x, y + 31.2, 9, 2.4)          # a dome; on it the forehead, the cheekbones, the hollow of the cheeks, the chin and the dent over it
    s, t = away(X, y, BROW); D, up = np.interp(t, [0, .22, .45, .7, .9, 1], [4.0, 6.6, 6.6, 5.0, 2.4, .8]), np.interp(t, [0, .2, .5, .9, 1], [0, .3, 1.1, 1.1, .4]); out = step(-s, 5, 12.5); h = b + np.where(s > 0, up * np.exp(-(s / 2.6) ** 2), up * (1 - out) - (D + up) * step(-s, 0, 2.6) * (1 - out))          # under the brow it falls away, and comes back over the cheek
    e = 1 - ((X - 14.8) / 11.4) ** 2 - ((y - 3.2) / 8.0) ** 2; eye = np.where(e > 0, b0 - 6.4 + 6.2 * np.maximum(e, 0) ** .6, 0); sl = slits(x, y); fold, ft = away(X, y, [(6.4, 5.4), (10, 8.6), (15.6, 10.2), (21, 9.6), (25.6, 10.6)]); bag, bt = away(X, y, [(8, -2.2), (13, -4.0), (18.6, -2.8), (23, .6)])          # the eye, its lids, the fold over them and the shadow under them
    lid = eye + 1.0 * np.exp(-(np.maximum(sl, 0) / 2.2) ** 2) - 1.1 * np.exp(-(fold / .65) ** 2) * np.sin(math.pi * np.clip(ft, 0, 1)) ** .5 - .6 * np.exp(-(bag / .7) ** 2) * np.sin(math.pi * np.clip(bt, 0, 1)); h = np.where(e > 0, smax(h, lid, 1.0), h)
    ridge_ = dome(0 * x, y) + np.interp(-y, [-50, -24, -17, -12, -7, 0, 7, 10.0, 11.2, 14.6, 16], [-50, -9, -1.6, .4, 1.6, 4.6, 8.3, 9.9, 9.3, -.5, -30]); half = np.interp(-y, [-16, -8, 2, 8, 11], [1.3, 1.0, 1.3, 2.1, 1.7]); h = smax(h, ridge_ - 2.4 * np.maximum(X - half, 0) - .10 * np.minimum(X, half) ** 2, 1.4)          # the nose: a ridge with two flat sides, cut off below
    w = np.maximum(1 - ((X - 4.7) / 2.9) ** 2 - ((y + 9.9) / 3.1) ** 2, 0); h = np.where(w > 0, smax(h, b0 - 2.4 + 6.4 * np.sqrt(w), .9), h) - 3.0 * bump(X - 2.7, y + 12.2, 1.4, .9, 3)          # its wings and its holes
    ax = np.abs(x); ux = np.clip(ax / 12.0, 0, 1); hi, mid, lo = np.interp(ax, [0, 1.4, 3.2, 7, 12.0], [-19.1, -18.5, -17.9, -19.7, -22.2]), np.interp(ax, [0, 4, 9.6, 12], [-22.7, -22.3, -22.2, -22.2]), -29.4 + 7.2 * ux ** 2.6; q, w = np.clip((hi - y) / np.maximum(hi - mid, .05), 0, 1), np.clip((y - lo) / np.maximum(mid - lo, .05), 0, 1)          # either lip a cushion between its outer line and the opening
    over = (1 - ux ** 3) * (1.0 * step(hi - y, 0, .5) + 3.0 * np.sin(q * 2.0)) * ((y < hi) & (y > mid - .4)); under = (1 - ux ** 3) * (.8 * step(y - lo, 0, .6) + 4.0 * np.sin(w * 2.4) ** .85 - .5 * np.exp(-(ax / 1.1) ** 2)) * ((y > lo) & (y <= mid)); h = h + np.maximum(np.maximum(over, under), 0) - 1.2 * bump(x, y + 15.8, 1.3, 2.2) - 1.2 * bump(X - 12.6, y + 22.0, 1.7, 1.7)
    h = h + 1.6 * np.exp(-(((1 - r) * 30 - 1.1) / 1.0) ** 2)          # and its rolled rim
    for P, w in CRACKS: d, t = away(x, y, P, False); h = h - 2.2 * np.maximum(1 - np.abs(d) / (w * (1 - .75 * t)), 0)
    return h


def relief(st=.1, w=36, h=51):                                   # the heights, worked out once on a grid; how much flatter than upright the surface lies there; how far to the edge of the mask; and to the openings
    x, y = np.meshgrid(np.arange(-w, w + st, st), np.arange(-h, h + st, st), indexing='ij'); H = features(x, y); gx, gy = np.gradient(H, st); return [G.astype(F4) for G in (H, 1 / np.sqrt(1 + gx * gx + gy * gy), np.maximum((outline(x, y) - 1) * 30, broken(x, y)), np.minimum(slits(x, y), lips(x, y)))]
def pick(G, x, y, st=.1, w=36, h=51): u, v = np.clip((np.asarray(x) + w) / st, 0, G.shape[0] - 1.001), np.clip((np.asarray(y) + h) / st, 0, G.shape[1] - 1.001); i, j = u.astype(np.int64), v.astype(np.int64); a, b = (u - i).astype(F4), (v - j).astype(F4); return (G[i, j] * (1 - a) + G[i + 1, j] * a) * (1 - b) + (G[i, j + 1] * (1 - a) + G[i + 1, j + 1] * a) * b
def carved(p, G): h, k, rim, slit = [pick(g, p.x, p.y) for g in G]; d = np.maximum((p.z - h) * k, np.minimum(-slit - np.clip(h - p.z, 0, 4) * F4(.24), (p.z - h + F4(DEEP_EYES + .8)) * k)); return smax(np.where(np.abs(d) > 3, np.sign(d) * (3 + (np.abs(d) - 3) * F4(.7)), d), rim, .3)
def mask():
    G = relief(); p = cast(lambda p: carved(p, G), (-34, -47, -2), (34, 50, 40), 5000, mat=BONE, crease=30); c = p.V[p.F].mean(1); hole = (pick(G[3], c[:, 0], c[:, 1]) < .1) & (c[:, 2] < pick(G[0], c[:, 0], c[:, 1]) - DEEP_EYES - .4); return p.keep((p.V[p.F][:, :, 2] > .4).any(1) & ~hole)
def burning(lines, glow, n=15, m=4):                             # the light behind an opening: a little larger than that, and as smooth as an eye
    lo, up = curve(lines[1], 200), curve(lines[0], 200); x = np.linspace(lo[0, 0] + .1, lo[-1, 0] - .1, n); a, b = np.interp(x, lo[:, 0], lo[:, 1]) - .35, np.interp(x, up[:, 0], up[:, 1]) + .35; H = relief()[0]; v = np.linspace(0, 1, m); P = np.array([[(x[i], a[i] + (b[i] - a[i]) * q, 0) for q in v] for i in range(n)]); h = pick(H, P[:, :, 0], P[:, :, 1]).astype(float)
    P[:, :, 2] = (h.mean(1, keepdims=True) + h) / 2 - DEEP_EYES; i, j = np.meshgrid(np.arange(n - 1), np.arange(m - 1), indexing='ij'); q = (i * m + j).ravel(); F = np.concatenate([np.stack([q, q + m, q + m + 1], 1), np.stack([q, q + m + 1, q + 1], 1)]); return round_(Part(P.reshape(-1, 3), F, LIGHT, glow), 80)


# What stood out goes in, behind the rim, but every place keeps the way it faced: so the lamps see a face, and the eye sees a hollow
HELD = {}
def packed(p):
    V, N = p.V[p.F].reshape(-1, 3), p.normals().reshape(-1, 3); r = np.zeros(len(V), beasts.REC); lo, hi = V.min(0), V.max(0); o, s = (lo + hi) / 2, (hi - lo) / 2; r['p'] = np.round((V - o) / s * 32767); r['mat'] = np.repeat(p.mat, 3); r['n'] = beasts.octa(N); r, i = np.unique(r, return_inverse=True); return {'o': list(o), 's': list(s), 'box': [*lo, *hi], 'bones': [{'name': 'still'}]}, r, i.reshape(-1, 3)
def turned_in(p, *lights): H = relief()[0]; HELD['face'] = (*packed(p), H); o = join(p, *lights); o.V[:, 2] += RIM / BIG - (1 + INTO) * pick(H, o.V[:, 0], o.V[:, 1]); return o


# ================================================================== the tree
WIDE = lambda y: even([-124, -108, -92, -76, -56, -30, -4, 22, 44, 58, 72, 124], [66, 54, 44, 38, 41, 49, 52, 49, 42, 38, 42, 60], np.atleast_1d(float(y)))[0]
DEEP = lambda y: even([-124, -108, -92, -76, -56, -30, -4, 22, 44, 58, 72, 124], [28, 34, 40, 45, 50, 55, 57, 55, 50, 45, 40, 30], np.atleast_1d(float(y)))[0]
def on(y, deg, r, lift=0.0): a = rad(deg); z0 = 17; return (WIDE(y) * math.sin(a), y, z0 + (DEEP(y) - z0) * math.cos(a) + lift, r, (math.sin(a) * 1.0, 0, math.cos(a) + .12))          # a place on the trunk: how high, how far round, how thick what runs there is
def at(x, y, z, r, up=(0, 0, 1)): return (x, y, z, r, up)
def kinks(way, by=.13):                                           # wood grows in bends, not in waves: the way goes straight and turns at its points
    o = [way[0]]
    for a, b, c in zip(way, way[1:], way[2:]): m = lambda p, q, t: tuple(A(*p[:3]) + (A(*q[:3]) - A(*p[:3])) * t) + (p[3] + (q[3] - p[3]) * t, tuple(A(*p[4]) + (A(*q[4]) - A(*p[4])) * t)); o += [m(b, a, by), m(b, c, by)]
    return o + [way[-1]]
def rings(P, n, much=9.0):                                       # more of them where it turns
    C = line(P, 400)[0]; T = unit(np.gradient(C, axis=0)); k = np.linalg.norm(np.gradient(T, axis=0), axis=1); w = 1 + much * 40 * np.convolve(np.r_[k[:12][::-1], k, k[-12:][::-1]], np.ones(25) / 25, 'valid')[:400]; s = np.r_[0, np.cumsum((w[1:] + w[:-1]) / 2)]; return np.interp(np.linspace(0, s[-1], n), s, np.linspace(0, 1, 400))
def wear(p, k, by, along=None):                                  # how bare the iron is, for every point of a section: from 0, black and free to rust, to 1, rubbed bright
    n = len(p.V) // k; w = np.r_[np.tile(np.asarray(by, float), n) * np.repeat(np.ones(n) if along is None else along(np.linspace(0, 1, n)), k), np.full(len(p.V) - n * k, .6)]; p.UV = np.zeros((len(p.F), 3, 2)); p.UV[:, :, 0] = 128 + 127 * np.clip(w[p.F], -1, 1); return p
def strand(way, n=36, seed=0, ridges=3, thick=.82, knots=(), ends=(False, True), bare=.62, veins=()):      # a tongue of iron with ridges that rise, run together and part again like the grain of old wood. veins: (which groove, from, to, which light): there it is burst open, and one sees what burns inside
    P, wide, ups = [w[:3] for w in way], [w[3] for w in way], np.array([unit(w[4]) for w in way]); g = np.random.default_rng(seed); ph, fr = g.random((4, 8)), 1.2 + g.random((4, 8)) * 2.2; U = np.linspace(-.68, .68, ridges); ts = rings(P, n); hit = 1 + g.uniform(-1, 1, (n, ridges + 1)) * .075; k_ = 2 + 3 * ridges
    def open_(j, t): return max([0] + [math.sin(math.pi * (t - a) / (b - a)) ** .6 for q, a, b, _ in veins if q == j and a < t < b])
    def sec(t, r):
        i = int(np.argmin(np.abs(ts - t))); r = max(r, .3); k = min(1, max(0, (r - 1.4) / 2.6)); r = r * (1 + .06 * math.sin(6.28 * (fr[3, 0] * t + ph[3, 0])) + sum(.22 * math.exp(-((t - q) / .022) ** 2) for q in knots)) * (1 + (hit[i, -1] - 1) * k); o = [(r * .8, -r * .5), (r, r * .02)]
        for j in range(ridges - 1, -1, -1):
            u = U[j] + .10 * k * math.sin(6.28 * (fr[0, j] * t + ph[0, j])); h = r * thick * (1 - .62 * u * u) * (1 + .13 * k * math.sin(6.28 * (fr[1, j] * t * 1.4 + ph[1, j]))) * (1 + (hit[i, j] - 1) * k); o.append((u * r, h))
            if j: v = (U[j] + U[j - 1]) / 2 + .08 * k * math.sin(6.28 * (fr[0, j] * t + ph[2, j])); q = open_(j - 1, t); d = k * max(.62 * q, min(.58, max(0, .34 + .26 * math.sin(6.28 * (fr[2, j] * t + ph[2, j]))))); e = .03 + .13 * q; o += [((v + e) * r, r * thick * (1 - .62 * v * v) * (1 - d)), ((v - e) * r, r * thick * (1 - .62 * v * v) * (1 - d))]
        return np.array(o + [(-r, r * .02), (-r * .8, -r * .5)])
    p = sweep(P, wide, sec, n, ups, IRON, ends=ends, at=ts); wear(p, k_, [-.5, .25] + [bare, -.6, -.6] * (ridges - 1) + [bare, .25, -.5], lambda t: .75 + .35 * np.sin(6.28 * (2.3 * t + ph[3, 1])))
    f = p.F; ok = (f < n * k_).all(1); col, row = f % k_, np.minimum(f // k_, n - 1); mid = ts[row].mean(1)
    for q, a, b, glow in veins: c = 3 + 3 * (ridges - 2 - q); m = ok & (col.min(1) == c) & (col.max(1) == c + 1) & (mid > a) & (mid < b); p.mat[m] = LIGHT; p.glow[m] = glow
    return p
def twig(way, n=9): P, wide = [w[:3] for w in way], [max(w[3], .25) for w in way]; return wear(sweep(P, wide, lambda t, r: np.array([(r * .8, -r * .4), (r, r * .15), (0, r * .95), (-r, r * .15), (-r * .8, -r * .4)]), n, mat=IRON, ends=(False, True), at=rings(P, n)), 5, [-.3, .3, .62, .3, -.3])
def forks(*ways): return [twig(kinks([at(*q) for q in w]), 4 + 2 * len(w)) for w in ways]
def thorn(at_, way, long, r=2.6, bow=.22, along=None):           # as a rose has them: long at the foot, bent, and sharp
    a, w = A(*at_), unit(way); side = unit(np.cross(w, (0, 0, 1))) if along is None else unit(along); P = [a - w * 1.5, a + w * long * .35 + side * long * bow * .1, a + w * long * .72 + side * long * bow * .45, a + w * long + side * long * bow]; return sweep(P, [r, r * .62, r * .32, .1], lambda t, q: np.array([(q * 1.0, 0), (q * .5, q * .8), (-q * .5, q * .8), (-q, 0), (-q * .5, -q * .8), (q * .5, -q * .8)]), 6, side, CHROME, ends=(False, True))
def nail(at_, way, long, size=3.2, roll=20, bent=None):          # forged by hand: a square shank and a head beaten to four facets
    a, w = A(*at_), unit(way); R = facing(w, (0, 1, 0)) @ rot((0, 0, 1), roll); q = lambda k, z: np.array([(k, k, z), (-k, k, z), (-k, -k, z), (k, -k, z)], float); o = q(1, 0); L = [q(.34 * size, -3), q(.40 * size, long)]; head = loft(np.array([q(.40 * size, long - .2), q(size * .92, long + .25), q(size, long + .9), q(size * .80, long + 1.5), q(size * .30, long + 2.5)]), CHROME, ends=(False, True)); del o; return join(loft(np.array(L), CHROME), head).move(a, R)
def stub(at_, way, r, long, up=(0, 0, 1), seed=0):               # a bough that broke off long ago: the stump, and the rings in it
    a, w = A(*at_), unit(way); g = np.random.default_rng(seed); k = 9; b = 1 + g.uniform(-.12, .12, k); c = circle(k) * b[:, None]; lay = lambda f, z: np.c_[c * f, np.full(k, z)]; e = g.uniform(-.9, 1.1, k); top = lay(1.02, long); top[:, 2] += e; R = facing(w, up); body = loft(np.array([lay(1.5, -2.0 / r), lay(1.12, long * .4), lay(1.18, long * .8), top, *[np.c_[c * f, long - z + e * f * .3] for f, z in ((.78, .3), (.72, 1.0), (.46, .8), (.40, 1.5), (.12, 1.3))]]) * (r, r, 1), IRON, ends=(False, True)); return wear(body, k, [.45] * k).move(a, R)
def ribbon(way, glow, n=14): P, wide, ups = [w[:3] for w in way], [w[3] for w in way], np.array([unit(w[4]) for w in way]); return sweep(P, wide, lambda t, r: np.array([(r, -.6), (r, 0), (-r, 0), (-r, -.6)]), n, ups, LIGHT, glow, (False, False))
def rim(k=0.0, n=48):                                            # the edge of the mask as it hangs in the tree, k further out
    a = np.linspace(0, 2 * math.pi, n + 1)[:-1]; c, s = np.cos(a), np.sin(a); lo, hi = np.full(n, 5.0), np.full(n, 70.0)
    for _ in range(30): m = (lo + hi) / 2; f = outline(m * c, 1 + m * s) < 1; lo, hi = np.where(f, m, lo), np.where(f, hi, m)
    return np.c_[(lo * BIG + k) * c, (lo * BIG + k) * s + HOLE[1] + BIG]
def opening(y): return np.interp(y, [-68, -56, -30, -4, 22, 41, 50], [2, 19, 34, 38, 34, 17, 2])          # half as wide as the hole is, at any height


def skull():                                                     # one who followed her. As dead() in beasts2.py, but of bone, and with more of a face
    cheek = Worm([(5, -3.5, 26.5), (11, -2.5, 23), (16, 2, 14), (17, 6, 4)], [1.4, 3.2, 3.0, 1], up=(.4, .2, .9)); brow = Worm([(1, 6.5, 28.5), (6.5, 9.8, 27.5), (12.5, 9.5, 22), (17, 4, 13)], [1.2, 2.8, 2.8, .8], up=(.2, .5, .85)); chin = Worm([(14.6, -6, 6), (13, -14, 12), (8, -20, 19), (0, -22, 23)], [3, 3.6, 3.8, 4.2], up=(0, .6, .8))
    hollow_ = lambda p: np.minimum(egg(p.both(0).to((7.4, 3.0, 28), rot((0, 0, 1), -14)), 5.6, 5.2, 12), egg(p.both(0).to((1.6, -5.0, 29), rot((0, 0, 1), -16)), 1.9, 3.9, 8)) + F4(0) * p.x
    def f(p):
        q = p.both(.3); d = egg(q.to((0, 10, 6)), 19, 19, 21); d = smin(d, egg(q.to((0, -6, 14)), 10.6, 10, 12.6), 6); d = smin(d, cheek(q, RIDGE(.7)), 2.4); d = smin(d, chin(q, OVAL(1)), 1.6); d = cut(d, hollow_(p), .8); d = smin(d, brow(q, RIDGE(.6)), 1.4); return smax(cut(d, egg(q.to((17, -8, 18)), 6, 8, 13), 3), -(p.z + 2), .5)
    k = cast(f, (-22, -30, -2), (22, 32, 34), 640, .6, both=True, mat=lambda Q: np.where(measure(hollow_, Q) < .6, RUBBER, BONE), bevel=.25); return join(k, *[twin(fang((1.5 + 2.7 * i, -11.4 + i * .3, 26.4 - i * 1.5), (1.45 + 2.6 * i, -18.6 + i * .8, 26.6 - i * 1.7), 1.5, (0, 0, .5), 6, 3, BONE, blunt=.6, edge=.1)) for i in range(4)])


sky, rubbed = beasts.shadows, beasts3.worn                       # the shadows and the wear of the mask are those of the face that looks out, and nothing of the tree darkens it: a shadow along its rim, and it would be an ordinary face in a hole
def near(P, Q, k=1200): return np.concatenate([np.argmin(((P[i:i + k, None] - Q[None]) ** 2).sum(2), 1) for i in range(0, len(P), k)])
def shadows(e, r, i, deep, pose=.5):
    c = sky(e, r, i, deep, pose)
    if e['bones'][1:] and e['bones'][1]['name'] == 'mask' and HELD:
        k = np.nonzero((r['bone'] == 1) & (r['mat'] == BONE))[0]; e2, r2, i2, H = HELD['face']; a = sky(e2, r2, i2, 0, None); X = (beasts.places(e, r)[k] - HOLE) / BIG; X[:, 2] += (1 + INTO) * pick(H, X[:, 0], X[:, 1]) - RIM / BIG; j = near(np.c_[X, beasts.unocta(r['n'])[k] * 1.5], np.c_[beasts.places(e2, r2), beasts.unocta(r2['n']) * 1.5]); c[k] = a[j]; HELD['which'] = k, j
    return c
def worn(e, r, i, *a):                                           # and a strand is round all over: what is bare of it, it says itself
    own = r['uv'][:, 0].copy(); rubbed(e, r, i, *a)
    if e['bones'][1:] and e['bones'][1]['name'] == 'mask' and HELD: e2, r2, i2, _ = HELD['face']; rubbed(e2, r2, i2, *a); k, j = HELD['which']; r['uv'][k] = r2['uv'][j]
    else: return
    N = beasts.unocta(r['n'])[k]; g = N[:, :2] / np.maximum(N[:, 2:], .02); d = (N[:, 2] - INTO * (N[:, :2] * g).sum(1)) / np.sqrt(1 + (INTO * g ** 2 * INTO).sum(1)); w = np.clip(1.25 - np.abs(d) / .4, 0, 1); r['uv'][k, 0] = np.round(np.maximum(r['uv'][k, 0], r['uv'][k, 0] + w * (182.0 - r['uv'][k, 0]))); r['ao'][k] = np.round(r['ao'][k] + w * .7 * (255.0 - r['ao'][k]))          # where the way a place is lit and the way it lies are at right angles, the page's grain of the bone has nothing to hold on to: there it is clean, and one sees none
    m = (r['mat'] == IRON) & (own > 0); r['uv'][m, 0] = own[m]; m = (r['mat'] == BONE) & (r['bone'] == 0); r['uv'][m, 0] = np.maximum(r['uv'][m, 0].astype(int) - 38, 0)          # the skull in the roots has lain there long
beasts.shadows = beasts3.shadows = shadows; beasts3.worn = worn


def seen(pc, moves=()):                                          # what lies under other strands, or behind, and is not to be seen from any side the rack can be turned to, is left out. What moves hides nothing, and only its back is left out
    st = [(b, i) for b in pc.parts for i in range(len(pc.parts[b]))]; S, who, n = [], [], 0; views = [rot((1, 0, 0), p) @ rot((0, 1, 0), y) for y in (-26, -13, 0, 13, 26) for p in (-24, -8, 8, 24)]; keep = {}
    for b, i in st:
        P = pc.parts[b][i].V[pc.parts[b][i].F]; N = unit(np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0])); keep[b, i] = (N[:, 2] > -.5)
        if b: continue
        L = np.maximum(np.linalg.norm(P - P[:, [1, 2, 0]], axis=2).max(1), .1); K = np.clip(np.ceil(L / .55), 1, 60).astype(int)
        for k in np.unique(K): t = np.nonzero(K == k)[0]; u, v = np.meshgrid(np.arange(k), np.arange(k), indexing='ij'); m = u + v < k; w = np.stack([u[m] + 1 / 3, v[m] + 1 / 3], 1) / k; w = np.c_[1 - w.sum(1), w]; S.append(np.einsum('sj,tjk->tsk', w, P[t]).reshape(-1, 3)); who.append(np.repeat(t + n, len(w)))
        n += len(P)
    S, who = np.concatenate(S), np.concatenate(who); ok = np.zeros(n, bool)
    for M in views: X = S @ M.T; q = np.floor((X[:, :2] + 170) / .6).astype(np.int64); q = q[:, 0] * 600 + q[:, 1]; z = np.full(360000, -1e9); np.maximum.at(z, q, X[:, 2]); ok[who[X[:, 2] > z[q] - 1.1]] = True
    n = 0
    for b, i in st:
        p = pc.parts[b][i]
        if not b: keep[b, i] = keep[b, i] & ok[n:n + len(p.F)]; n += len(p.F)
        N = p.normals(); pc.parts[b][i] = Part(p.V, p.F, p.mat, p.glow, N, p.UV).keep(keep[b, i])
    return pc


@piece
def hollow():
    pc = Piece(202, 243, 90); face = pc.bone('mask', 'turn', HOLE + (0, 0, 32), (0, 1, 0), -7, 7); tail = pc.bone('tail', 'turn', (32, -60, 44), (0, 0, 1), -8, 8); tip = pc.bone('tip', 'turn', (68, -92, 46), (0, 0, 1), -8, 8); pc.bones[tip]['parent'] = tail; pc.bake = [(None, None)]
    pc.add(face, turned_in(kept('mask', mask), burning(LIDS, 0), burning([[(-x, y) for x, y in l[::-1]] for l in LIDS], 0), burning(LIPS, 1)).move(HOLE, None, BIG))
    # the tree: six strands, each one piece from the tip of a root to the tip of a bough. Two of them cross below the hole and again above it
    six = [
        ([at(44, -120.5, 7, .8), at(33, -113, 18, 4.6), at(24, -104, 32, 6.4), on(-88, 20, 7.0), on(-73, 0, 6.8, 5), on(-56, -32, 6.2, 3), on(-30, -49, 5.6, 2), on(-4, -53, 5.4, 2), on(22, -49, 5.6, 2), on(41, -31, 6.0, 1), on(54, 0, 6.2, -1), on(65, 27, 6.0)], [at(33, 78, 36, 5.4), at(28, 91, 34, 4.2), at(40, 101, 31, 3.0), at(37, 112, 28, 1.8), at(45, 120.5, 24, .3)]),
        ([at(-45, -120.5, 7, .8), at(-34, -113, 18, 4.6), at(-26, -103, 32, 6.6), on(-88, -23, 7.0), on(-74, 2, 6.8, -2), on(-54, 34, 6.2, 2), on(-30, 50, 5.6, 2), on(-4, 53, 5.4, 2), on(22, 49, 5.6, 2), on(42, 29, 6.0, 3), on(53, 0, 6.4, 6), on(64, -25, 6.2, 4)], [at(-31, 79, 38, 5.6), at(-23, 93, 36, 4.4), at(-34, 103, 33, 3.1), at(-30, 114, 29, 1.9), at(-38, 121, 25, .3)]),
        ([at(-78, -120, 6, .8), at(-62, -113, 14, 4.4), at(-46, -104, 24, 6.0), on(-88, -54, 6.8), on(-74, -44, 6.4), on(-56, -62, 5.8), on(-30, -70, 5.6), on(-4, -72, 5.4), on(22, -70, 5.6), on(42, -60, 6.0)], [at(-38, 57, 32, 6.2, (-.5, 0, 1)), at(-46, 74, 31, 6.0), at(-64, 78, 30, 5.0), at(-76, 91, 27, 3.8), at(-91, 91, 22, 2.4), at(-100, 104, 16, .3)]),
        ([at(82, -119.5, 6, .8), at(64, -113, 14, 4.4), at(48, -104, 24, 6.0), on(-88, 54, 6.8), on(-73, 44, 6.4), on(-56, 62, 5.8), on(-30, 70, 5.6), on(-4, 72, 5.4), on(22, 70, 5.6), on(42, 60, 6.0)], [at(37, 55, 31, 6.2, (.5, 0, 1)), at(47, 69, 30, 6.0), at(64, 71, 28, 5.0), at(77, 85, 25, 3.8), at(91, 84, 20, 2.3), at(99.5, 96, 15, .3)]),
        ([at(-99, -117, 5, .8), at(-84, -114, 10, 3.8), at(-66, -108, 14, 5.4), at(-50, -96, 18, 6.4), on(-82, -84, 6.6), on(-68, -84, 6.2), on(-48, -86, 6.0), on(-22, -88, 5.8), on(0, -88, 5.8), on(24, -87, 5.8)], [on(42, -84, 5.8), at(-57, 56, 19, 5.2), at(-71, 53, 19, 4.2), at(-85, 60, 17, 2.8), at(-100, 53, 13, .3)]),
        ([at(99, -115.5, 5, .8), at(86, -115, 10, 3.8), at(70, -107, 14, 5.4), at(51, -97, 18, 6.4), on(-83, 84, 6.6), on(-68, 84, 6.2), on(-48, 86, 6.0), on(-22, 88, 5.8), on(0, 88, 5.8), on(24, 87, 5.8)], [on(41, 84, 5.8), at(57, 54, 19, 5.2), at(71, 49, 19, 4.2), at(86, 55, 17, 2.8), at(99.5, 46, 13, .3)])]
    veins = [[(0, .10, .24, 4), (1, .27, .47, 3), (0, .60, .80, 3)], [(1, .11, .25, 4), (0, .28, .48, 3), (1, .62, .82, 3)], [(1, .06, .22, 4), (1, .64, .78, 4), (0, .40, .58, 3)], [(0, .06, .21, 4), (0, .63, .79, 4), (1, .40, .57, 3)], [(1, .05, .20, 4), (0, .72, .86, 4)], [(0, .05, .19, 4), (1, .73, .87, 4)]]
    pc.add(0, *[strand(low + kinks(high), 41, i + 3, 3, knots=[(.32,), (.6,), (.25, .52), (.45,), (.5,), (.28,)][i], veins=veins[i]) for i, (low, high) in enumerate(six)])
    # thinner ones fill what they leave open
    pc.add(0, strand([at(4, -120.5, 12, 1.0), at(-4, -112, 27, 5.0), at(2, -101, 36, 6.0), on(-86, -4, 5.0, -2), on(-70, -4, 2.0, -4)], 12, 11), strand([on(50, 4, 2.0, -6), at(-3, 58, 38, 4.8)] + kinks([at(-9, 75, 37, 4.8), at(1, 89, 35, 3.6), at(-6, 102, 32, 2.5), at(1, 112, 29, 1.5), at(-3, 120.5, 25, .3)]), 18, 12), strand([on(48, 12, 2.0, -6), at(12, 57, 35, 3.8)] + kinks([at(17, 73, 34, 3.4), at(12, 84, 32, 2.2), at(17, 95, 30, .3)]), 12, 13))
    for s in (-1, 1): pc.add(0, strand([at(s * 58, -120.5, 9, .8), at(s * 44, -115, 18, 2.6), on(-96, s * 39, 3.4, -1), on(-80, s * 32, 3.4, -2), on(-64, s * 48, 3.0, -3), on(-44, s * 58, 2.0, -5)], 14, 14 + s, 2), strand([on(30, s * 58, 2.0, -5), on(46, s * 42, 3.0, -3), on(58, s * 34, 3.4, -2), at(s * 23, 74, 34, 2.8), at(s * 19, 88, 33, 1.6), at(s * 22, 100, 30, .3)], 14, 17 + s, 2))
    pc.add(0, *forks([(-46, 75, 31, 4.2), (-50, 91, 31, 3.0), (-61, 99, 29, 2.0), (-57, 109, 27, 1.2), (-64, 118, 23, .25)], [(-50, 91, 31, 1.9), (-42, 99, 32, 1.1), (-46, 109, 30, .25)], [(-64, 78, 30, 2.8), (-78, 74, 28, 1.9), (-88, 79, 25, 1.2), (-100, 76, 20, .25)], [(-76, 91, 27, 2.3), (-74, 101, 25, 1.5), (-83, 111, 21, .25)], [(-71, 53, 19, 2.6), (-80, 64, 20, 1.6), (-93, 66, 17, .25)], [(-85, 60, 17, 1.6), (-91, 48, 15, 1.0), (-100, 43, 12, .25)],
        [(47, 70, 30, 4.2), (52, 87, 30, 3.0), (64, 94, 28, 2.1), (61, 105, 26, 1.3), (69, 115, 22, .25)], [(52, 87, 30, 1.9), (45, 94, 31, 1.1), (52, 106, 29, .25)], [(77, 85, 25, 2.5), (79, 97, 24, 1.7), (89, 104, 20, 1.0), (86, 113, 17, .25)], [(64, 71, 28, 2.4), (76, 67, 26, 1.6), (86, 72, 23, 1.0), (99, 67, 18, .25)], [(71, 49, 19, 2.4), (79, 61, 20, 1.5), (92, 60, 17, .25)],
        [(-31, 80, 38, 3.0), (-41, 86, 37, 2.0), (-39, 94, 35, .25)], [(-23, 93, 36, 2.6), (-14, 101, 34, 1.7), (-17, 111, 32, 1.0), (-10, 121, 28, .25)], [(28, 91, 34, 2.5), (20, 99, 33, 1.7), (24, 109, 31, 1.0), (17, 120, 28, .25)], [(40, 101, 31, 1.8), (48, 105, 29, 1.1), (50, 114, 26, .25)], [(1, 89, 35, 2.3), (10, 96, 33, 1.5), (7, 106, 31, .9), (12, 116, 28, .25)],
        [(-66, -108, 17, 2.6), (-78, -119, 9, 1.4), (-90, -120.5, 5, .3)], [(70, -108, 17, 2.6), (80, -119, 9, 1.4), (93, -120, 5, .3)], [(-26, -105, 34, 2.4), (-20, -116, 24, 1.6), (-24, -120.5, 14, .3)], [(24, -105, 34, 2.4), (18, -115, 25, 1.6), (22, -120.5, 14, .3)]))
    # inside it is black; the light burns behind the mask, uneven as embers are, and splinters stand before it
    g = np.random.default_rng(5); ys = np.linspace(-72, 56, 12)
    for s in (-1, 1): L = [[(s * (WIDE(y) - 5) * math.sin(rad(g)), y, 17 + (DEEP(y) - 24) * math.cos(rad(g))) for g in (96, 80, 66)] + [(s * (opening(y) + 5), y, 17 + (DEEP(y) - 24) * math.sqrt(max(0, 1 - ((opening(y) + 5) / WIDE(y)) ** 2))), (s * (opening(y) + 3), y, 34), (s * opening(y), y, 9)] for y in ys]; pc.add(0, loft(np.array(L)[::-s], RUBBER, close=False))
    pc.add(0, loft(np.array([np.c_[(rim(0) - HOLE[:2] - (0, BIG)) * (1.35, 1.6) + HOLE[:2] + (0, -6), np.full(48, 8.0)], np.c_[rim(0) * 0 + HOLE[:2], np.full(48, 8.0)]]), RUBBER), loft(np.array([np.c_[rim(4.4 + g.uniform(-.7, .7, 48)), 27 + g.uniform(-1.5, 1, 48)], np.c_[rim(1.2), 30.5 + g.uniform(-1, 1, 48)], np.c_[rim(-3.5), 29 + g.uniform(-1, 1, 48)]]), LIGHT, 2))
    for y0 in np.linspace(-62, 45, 17):
        for s in (-1, 1): y = y0 + g.uniform(-2.5, 2.5); x = opening(y); a = A(s * (x + 3), y, 37); m = rim(g.choice([-1.5, 0, 1.0, 3.0]) + g.uniform(-.5, .5), 96); t = m[np.argmin(np.hypot(m[:, 0] - s * x * .93, m[:, 1] - (HOLE[1] + (y - HOLE[1]) * .93)))]; pc.add(0, sweep([a, (a + A(*t, 36)) / 2 + (0, g.uniform(-1.5, 1.5), .5), A(*t, 35.5)], [g.uniform(1.5, 2.8), 1.3, .15], lambda q, r: np.array([(r, 0), (0, r * .6), (-r, 0)]), 4, mat=BLACK, ends=(False, True)))
    # thorns, the stumps of two boughs, and the nails: steel keeps her in. Somebody has driven one into her forehead, and from there it cracked
    for q, w, l, t in (((-50, -44, 20), (-1, .35, .25), 11, (0, 1, 0)), ((-54, 14, 20), (-1, .3, .25), 12, (0, 1, 0)), ((54, 0, 20), (1, .3, .25), 12, (0, 1, 0)), ((-64, 54, 20), (.1, -1, .25), 9, (-1, 0, 0)), ((58, 69, 29), (.35, -1, .25), 10, (1, 0, 0)), ((-57, 76, 30), (-.4, -1, .25), 10, (-1, 0, 0)), ((66, -108, 18), (.3, 1, .35), 11, (1, 0, 0)), ((71, 80, 26), (.1, 1, .2), 7, (1, 0, 0)), ((-70, 86, 28), (-.5, 1, .2), 7, (-1, 0, 0))): pc.add(0, thorn(q, w, l, along=t))
    pc.add(0, stub((-50, -18, 24), (-1, .45, .35), 5.2, 9, seed=2), stub((50, 32, 24), (1, .5, .4), 4.6, 8, seed=4))
    for (x, y, z, *_), w, l, k, ro in ((on(16, -51, 0, 6), (-.35, .55, 1), 9, 3.0, 12), (on(-38, 46, 0, 6), (.5, .35, 1), 9, 3.1, 40), ((-26, -101, 37), (-.4, .5, 1), 9, 3.2, 20), (on(46, 60, 0, 4), (.55, .45, 1), 8, 2.8, 5)): pc.add(0, nail((x, y, z), w, l, k, ro))
    pc.add(face, nail((12.6 * BIG + 1.8, 32.8 * BIG + HOLE[1] - 2.2, 32), (-.42, .52, 1), 18, 3.1, 24))
    pc.add(0, kept('skull', skull).move((-70, -92, 3), rot((0, 0, 1), 15) @ rot((0, 1, 0), 20) @ rot((1, 0, 0), 4), .60), *forks([(-36, -86, 14, 3.4), (-51, -76, 25, 2.8), (-63, -77, 27, 2.3), (-72, -71, 26, 2.0), (-83, -81, 22, 1.5), (-86, -94, 16, 1.0), (-95, -106, 8, .25)], [(-72, -71, 26, 1.7), (-81, -66, 23, 1.0), (-88, -69, 19, .25)], [(-54, -103, 13, 3.0), (-67, -102, 25, 2.4), (-75, -106.5, 25, 1.9), (-85, -100.5, 21, 1.3), (-93, -108, 12, .25)]))
    # her tail
    def tail_(way, n, first=False): P, r = [w[:3] for w in way], [w[3] for w in way]; t = np.repeat(np.arange(n), 3) / n + np.tile([0, .22, .78], n) / n; t = np.r_[t, 1]; f = np.r_[np.tile([.80, 1.12, 1.0], n), .8]; return sweep(P, r, lambda q, w: circle(9, w * f[int(np.argmin(np.abs(t - q)))]), len(t), mat=RUBBER, ends=(True, True), at=t, mats=[m for _ in range(n) for m in (BLACK, BLACK, RUBBER)])
    pc.add(tail, tail_([(26, -62, 42, 4.4), (42, -65, 48, 4.0), (57, -78, 49, 3.5), (68, -92, 47, 3.1)], 11)); pc.add(tip, gem((3.4, 3.4, 3.4), (68, -92, 46), mat=BLACK, seg=9), tail_([(68, -92, 46, 3.1), (77, -99, 46, 2.8), (88, -96, 45, 2.4), (92, -85, 44, 2.0)], 9), turned([(1.6, -1.5), (3.0, -.6), (3.4, .6), (2.2, 2.0)], 9, CHROME).move((92, -85, 44), facing((.1, 1, .05), (0, 0, 1))), *[blade([(92 + d * .10, -83, 44 + abs(d) * .05), (93 + d * .55, -72, 46 + z), (93 + d, -58 + abs(d) * .7, 44 + z)], [1.6, 3.1, .15], .5, n=7, mat=CHROME) for d, z in ((-13, -1), (-6.5, 1), (0, 3), (6, 0))])
    return seen(pc)
