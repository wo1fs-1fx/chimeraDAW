# LEVIATHAN: the coiled one, she of the deep. Nobody opens the doors of her face, her teeth stand all round, torches come out of her mouth, and the sea shines where she has been. Whoever tried to draw her out with a hook has left it in her cheek, chain and all.
# The jaw is the sound. The wobble runs down her back from arch to arch, and the fire between her plates with it. The lights in the water are her voices
import beasts, beasts3
from beasts3 import *

SEA, LIE = -40.0, 45.0; H = A(-94, 8, 30); HEAD = facing((-1, .19, .30))          # the sea's level; the hinge of the jaw, and which way she looks. In her own frame Z runs along the snout, Y is up and X is the side one sees. She is carved lying on her back, LIE units up
here = lambda p: p.move(H, HEAD); front = lambda p, k=-.45: p.keep(p.normals().mean(1)[:, 2] > k)          # what looks away from you is left out


def shown(V, F, gap, most=24):                                   # which faces somebody can see who looks from the front, or from up to so many degrees beside it
    P = V[F]; c = P.mean(1); n = unit(np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0])); X = np.concatenate([V, c]); ok = np.zeros(len(F), bool)
    for yaw in (-most, -most / 2, 0, most / 2, most):
        for tip in (-most, 0, most):
            R = rot((0, 1, 0), yaw) @ rot((1, 0, 0), tip); q = X @ R; k = np.floor((q[:, :2] - q[:, :2].min(0)) / gap).astype(np.int64); w = k[:, 1].max() + 1; k = k[:, 0] * w + k[:, 1]; far = np.full(k.max() + 1, -1e9); np.maximum.at(far, k, q[:, 2]); ok |= (n @ R[:, 2] > -.1) & (q[len(V):, 2] > far[k[len(V):]] - 3 * gap)
    for _ in range(3): v = np.zeros(len(V), bool); v[F[ok]] = True; ok = v[F].any(1)
    return ok


def trimmed(g, V, F, least=300):                                 # what is left of it, without crumbs, and with an even rim: a ragged one would cost more than the face
    V, F = tidy(V, F); n = islands(F, len(V)); c = np.bincount(n[F[:, 0]], minlength=len(V)); V, F = tidy(V, F[c[n[F[:, 0]]] >= least]); E = np.concatenate([F[:, [0, 1]], F[:, [1, 2]], F[:, [2, 0]]]); u, i, c = np.unique(np.sort(E, 1), axis=0, return_index=True, return_counts=True); e = u[c == 1]; a, b = np.r_[e[:, 0], e[:, 1]], np.r_[e[:, 1], e[:, 0]]; m = np.bincount(a, minlength=len(V)); k = np.nonzero(m == 2)[0]
    for _ in range(24): s = np.zeros_like(V); np.add.at(s, a, V[b]); V[k] = V[k] * .5 + s[k] / 4
    V[k] = settle(g, V[k], 1); return V, F


def carved(name, f, lo, hi, tris, mat, bevel=.5, crease=26.0):      # as cast() does it, but nothing is spent on the side one never sees
    def make():
        vox = beasts3.FINE; g = lambda q: f(q.to((0, 0, LIE)).both(.5)); V, F = skin(g, (*lo[:2], lo[2] + LIE), (*hi[:2], hi[2] + LIE), vox); V = settle(g, V, 1); n = islands(F, len(V)); c = np.bincount(n[F[:, 0]], minlength=len(V)); F = F[c[n[F[:, 0]]] >= 400]; V, F = tidy(V, F); V = crisp(g, V, F, vox, False); V, F = trimmed(g, V, F[shown(V @ HEAD.T, F, 1.5 * vox)]); want = tris * .7
        for _ in range(3):
            p = finish(g, *rest(g, *beasts.thin(V, F, int(want)), False), bevel, crease, 0, mat)
            if abs(len(p.F) / tris - 1) < .05 or len(F) <= want: break
            want *= (tris / len(p.F)) ** 1.1
        return p
    return here(kept(name, make).move((0, 0, -LIE)))


EYE = A(17.6, 18.4, 9.0)
UPPER = ((101.5, 14, 3.0), (94, 28, 4.8), (86, 12, 2.9), (73.5, 14, 3.2), (64, 26, 4.8), (54.5, 13, 3.2), (46, 18, 3.6), (38, 11, 2.8), (30.5, 13, 2.8), (24, 8, 2.2))          # where along the jaw, how long, how thick
LOWER = ((97, 12, 2.7), (89, 9, 2.4), (79.5, 25, 4.5), (69, 11, 2.7), (59.5, 9, 2.5), (50, 15, 3.2), (42, 9, 2.5), (34.5, 10, 2.5), (27.5, 7, 2.1))
at_ = lambda z, y: float(even([20, 34, 50, 62, 72, 81, 92, 100, 105], y, np.array([float(z)]))[0])
lip = lambda z: A(at_(z, [16.4, 14.2, 12.2, 11.4, 9.8, 8.0, 9.0, 6.8, 3.6]), at_(z, [2.4, 3.8, 2.6, .4, 1.8, 6.0, 2.8, 1.4, 2.0]), z)          # the edge of the upper jaw: it swings up where the great fang from below goes past
gum_ = lambda z: A(at_(z, [17, 15.2, 12.0, 10.4, 9.4, 8.6, 6.6, 4.4, 2.6]), -5.6, z)          # and of the lower one


def skull():
    snout = Worm([(0, 13, 2), (0, 12.5, 28), (0, 10.5, 56), (0, 10, 80), (0, 9.5, 97)], [16.5, 13, 9.6, 7.2, 8.0], up=(0, 1, 0)); gum = Worm([lip(z) + (-1.2, 2.6, 0) for z in (105, 100, 92, 81, 72, 62, 50, 34, 20)] + [(19, 4, 8)], [2.0, 3.6, 4.4, 3.4, 4.4, 5.2, 4.8, 4.4, 4.2, 3.4], up=(.95, .1, 0), n=60)
    beak = Worm([(0, 16, 95), (0, 13, 104.5), (0, 5, 109), (0, -3.5, 106)], [5.4, 5.4, 4.0, .7], up=(1, 0, 0), n=30); keel = Worm([(0, 38, -34), (0, 37, -10), (0, 30, 15), (0, 22, 42), (0, 17.6, 66), (0, 16.6, 82), (0, 19, 95)], [2.5, 6.2, 6.6, 5.4, 4.2, 3.8, 4.4], up=(0, 1, 0), n=60)
    canth = Worm([(8.2, 20.5, 93), (7.4, 17.4, 79), (8.4, 18.2, 64), (10, 21.4, 50), (13, 25, 36)], [1.6, 2.6, 3.0, 3.6, 3.0], up=(.72, .69, 0), n=50)          # the edge between the top of the snout and its side
    thorn = [Worm(l, w, up=(1, 0, 0), n=24) for l, w in (([(0, 17, 95), (0, 29, 91), (0, 40, 78)], [5.6, 4.6, .6]), ([(0, 15, 74), (0, 24, 70), (0, 31, 59)], [4.4, 3.6, .6]), ([(0, 19, 54), (0, 28.5, 49), (0, 36, 37)], [4.6, 3.8, .6]), ([(0, 26, 35), (0, 36, 29), (0, 45, 15)], [5.0, 4.2, .6]))]
    brow = Worm([(8.6, 20.6, 54), (13.6, 23.0, 39), (19.8, 26.4, 22), (24.0, 31, 5), (24.4, 38, -12), (20.8, 48, -31), (15, 61, -51)], [.8, 4.6, 7.6, 9.0, 7.8, 5.2, .6], up=(.90, .42, 0), n=70); crest = [Worm(l, w, up=(.95, .2, .2), n=24) for l, w in (([(20, 32, 16), (20, 42, 9), (17, 51, -4)], [4.8, 4.2, .6]), ([(23, 38, -3), (22.4, 49, -12), (18.6, 60, -28)], [5.2, 4.6, .6]))]
    cheek = Worm([(8.8, 8, 74), (13.2, 7.2, 54), (18, 7.8, 34), (22.6, 5.8, 12), (24.6, 4.6, -8), (23.4, 9, -28), (18, 18, -55)], [.8, 3.8, 5.8, 7.4, 7.6, 5.6, .6], up=(.97, .20, 0), n=70); post = Worm([(21.5, 31, -5), (22, 20, -6), (22.4, 7, -4)], [4.2, 3.4, 4.6], up=(1, 0, 0), n=24); quad = Worm([(20.5, 22, -17), (22, 9, -12), (21, -4, -3)], [4.4, 6.0, 7.0], up=(1, 0, 0), n=24)
    roots = [(lip(z) + (.4, 1.2, 0), lip(z) + (-1.0 - r * .3, 6 + n * .45, -r * 1.7), r) for z, n, r in UPPER]; snarl = [Worm(l, w, up=(1, 0, 0), n=24) for l, w in (([(8.4, 15.5, 90), (9.4, 12, 84), (9.8, 6.8, 80.5)], [.8, 2.6, .8]), ([(9.6, 18.0, 61), (11.8, 15.4, 50), (15.6, 17.4, 33), (17.6, 13.6, 22)], [.7, 2.2, 2.4, .8]))]
    cracks = [Worm(l, [.62] * len(l), n=40) for l in ([(11, 1, 85), (10.6, 6, 82.4), (9.6, 9, 85), (8, 13, 82.6), (5, 17.4, 85.4), (0, 20, 83)], [(10, 14.8, 79), (11.2, 16.2, 70), (12, 14.6, 62), (12.8, 17.0, 54), (14, 16.0, 46)], [(24, 12, 27), (23, 15, 23.6), (23, 18, 26.4)], [(14, 38, -20), (16, 33, -24), (22, 30, -20), (22, 25, -24)], [(25, 13.5, 1), (26.6, 9, 3), (28, 5, 0.6), (27.6, 0, 2.4)])]
    def f(m):
        d = snout(m, OVAL(1.0)); d = smin(d, egg(m.to((0, 17, -12)), 18.6, 17.5, 25), 7); d = smin(d, egg(m.to((0, 10, 97)), 8.8, 8.4, 9.2), 4); d = smin(d, gum(m, RIDGE(.85)), 3)
        for a, b, r in roots: d = smin(d, rod(m, a, b, r + 1.5, r * .55 + .5), 2.2)          # the bone stands out over every root
        d = smin(d, keel(m, RIDGE(.8)), 2.4); d = smin(d, canth(m, RIDGE(.8)), 1.8); d = smin(d, beak(m, RIDGE(.85)), 2)
        for w in thorn + snarl: d = smin(d, w(m, RIDGE(.75)), 1.6)
        d = smin(d, hoop(m.to(EYE + (1.5, -.5, 0), facing((1, .12, .10))), 11.0, 3.4, 1.2), 4); d = smin(d, quad(m, RIDGE(.8)), 3); d = smin(d, cheek(m, RIDGE(.74)), 2)
        d = cut(d, egg(m.to((13.8, 12.6, 38), rot((1, 0, 0), 12)), 6.4, 4.4, 10.5), 1.2); d = cut(d, egg(m.to((11.2, 12.6, 56.5), rot((1, 0, 0), 8)), 4.6, 2.7, 5.2), .9); d = cut(d, egg(m.to((25, 19, -19), rot((1, 0, 0), -14)), 10, 8, 9.6), 1.2)          # two holes before the eye and one behind it
        d = cut(d, egg(m.to(EYE + (6, 0, 0), rot((1, 0, 0), 14)), 14, 8.6, 10.8), 1.2); d = smin(d, post(m, RIDGE(.9)), 1.8); d = smin(d, rod(m, (7.5, 19.5, 58), (13.5, 21, 36), 3.0, 5.0), 1.5); d = smin(d, brow(m, RIDGE(.78)), 1.4)
        for w in crest: d = smin(d, w(m, RIDGE(.8)), 1.4)
        d = cut(d, egg(m.to((8, 15.0, 97.0), rot((1, 0, 0), -24)), 5, 2.8, 5.4), .8); d = cut(d, egg(m.to((0, -4, 54)), 7.4, 8.0, 58), 1.6)
        for z, n, r in UPPER: d = cut(d, egg(m.to(lip(z) + (.8, -2.8, 0)), r + 1.6, 4.4, r + 1.2), .9)          # it draws back from the neck of every tooth
        for w in cracks: d = cut(d, w(m), .5)
        return d
    return carved('skull', f, (-26, -10, -60), (32, 66, 112), 4700, BONE)


def lower():
    ram = Worm([(20.5, 2, -12), (20, -5, 4), (16.6, -10, 28), (12, -11.6, 54), (8, -10.6, 78), (0, -10, 97)], [6.0, 8.0, 7.8, 6.2, 5.6, 6.6], up=[(1, 0, 0)] * 5 + [(.6, 0, .8)], n=60); rail = Worm([(19.6, -2.6, 12), (16.4, -4.4, 34), (12.6, -5.6, 56), (9.0, -5.0, 78), (5.6, -4.6, 92), (0, -4.6, 100)], [1.6, 3.2, 3.2, 3.0, 3.2, 3.4], up=[(1, .1, 0)] * 4 + [(.8, .1, .6), (0, .1, 1)], n=50); keel = Worm([(21.6, -7, -10), (19.8, -15, 8), (16.4, -19.4, 30), (12, -18.8, 56), (8.2, -17.4, 80), (0, -19.5, 98)], [1.6, 4.2, 5.0, 4.4, 4.2, 5.2], up=[(.8, -.6, 0)] * 5 + [(0, -.6, .8)], n=50)
    strap = [Worm([(a + 5.4, -2, z + 2), (a + 7.2, -8, z + .6), (a + 6.6, -15, z), (a + 1.5, -23, z - .6)], [2.6, 3.0, 3.0, 2.4], up=(1, -.25, 0), n=24) for a, z in ((10.4, 34), (6.4, 56), (2.6, 77))]; horn_ = [Worm(l, w, up=(1, 0, 0), n=24) for l, w in (([(3.5, -18, 97), (3.5, -27, 98), (3.5, -36, 91)], [5.4, 4.4, .6]), ([(8.4, -18, 75), (8.6, -26, 74), (8.4, -33, 67)], [4.4, 3.6, .6]), ([(13.0, -19, 50), (13.4, -26.5, 48), (13, -32.5, 40)], [4.4, 3.5, .6]), ([(17.6, -18, 24), (18.2, -25, 21), (18, -30.5, 12)], [4.4, 3.4, .6]))]
    def f(m):
        d = smin(ram(m, RIDGE(.62)), keel(m, RIDGE(.85)), 1.6)
        for w in horn_: d = smin(d, w(m, RIDGE(.75)), 1.8)
        d = smin(d, rail(m, RIDGE(.85)), 1.2); d = cut(d, egg(m.to((0, -4, 46)), 9.0, 7.5, 46), 1.4)
        for w in strap: d = smin(d, w(m, lambda u, v, t, r: np.maximum(np.abs(u) - r, np.abs(v) - F4(1.5))), .5)
        for z, n, r in LOWER: d = smin(d, egg(m.to(gum_(z) + (.6, -.5, 0)), r + 1.5, 3.8, r + 1.1), 1.4)
        return d
    return carved('jaw', f, (-20, -40, -20), (32, 10, 108), 2000, IRON)


def lames(P, R, n, glow, spike=lambda t: 1.0, up=(0, 0, 1), few=False):      # her back: plate after plate of old iron, each with a spine down its front and a bright lip that reaches over the next, ending in a point; and the fire that comes out between them. spike: how long the blade on it is, in thicknesses
    C, L, Q = line(P, 900, R); T, B, N = frames(C, up); at = lambda X, t: np.stack([np.interp(t * 899, np.arange(900), X[:, k]) for k in range(3)], -1); sec = np.array([(.94, -.38), (1.02, .02), (.62, .48), (0, .75), (-.62, .48), (-1.02, .02), (-.94, -.38)] if few else [(.94, -.38), (1.02, .02), (.80, .33), (.42, .57), (0, .75), (-.42, .57), (-.80, .33), (-1.02, .02), (-.94, -.38)]); lead = .36 * (1 - np.abs(sec[:, 0])) - .10; rings, M, G, o = [], [], [], []
    for j in range(n):
        for u, k, m in ((.0, .78, LIGHT), (.13, .92, IRON), (.48, .99, IRON), (.80, 1.03, CHROME), (.90, 1.10, BLACK)):
            if u == .48 and (few or not .24 < (j + .5) / n < .76): continue          # the straight ones do without it
            t = np.clip((j + u + lead) / n, 0, 1); r = np.interp(t * 899, np.arange(900), Q) * k; rings.append(at(C, t) + (r * sec[:, 0])[:, None] * unit(at(B, t)) + (r * sec[:, 1])[:, None] * unit(at(N, t))); M.append(m); G.append(glow if m == LIGHT else 0)
    o.append(loft(np.array(rings), close=False, mats=M[:-1], glows=G[:-1]))
    for j in range(n):                                           # a crest of blades, every other one shorter
        t = (j + .56) / n; r = float(np.interp(t * 899, np.arange(900), Q)); h = r * spike(t) * (1 if (j - n // 2) % 2 == 0 else .74); x, b, f, z = at(C, t), unit(at(B, t)), unit(at(T, t)), unit(at(N, t)); e = x + b * r * .72 + z * r * .10; w = r * .20 + h * .13
        if .4 * r < h <= 1.3 * r: o.append(fang(e, e + (b * 1.12 + f * 1.12) * h + b * r * .2, w * .86, (b * .10 - f * .34) * h + b * r * .1, 5, 4, CHROME, up=b))          # a small one is a thorn
        elif h > r: o.append(blade([e, e + (b * .62 + f * .24) * h + b * r * .2, e + (b * 1.12 + f * 1.12) * h + b * r * .2], [w, w * .78, .15], .46, z, 6 if h > 1.3 * r else 4, CHROME))
    return o


LEVEL = ((1, -36.2), (9, -36.7), (17, -37.6), (24, -39.0), (30.5, -40.6), (36.5, -42.4), (42, -44.6), (46.2, -46.8), (49, -49), (50.8, -51.2), (51.7, -53.4), (52.1, -55.6), (52.1, -57.8), (51.8, -60.0), (51.3, -62.2), (50.7, -64.4), (50, -66.6), (49.1, -68.8), (48.3, -70), (0, -70))          # the sea from the wall towards you: (z, y). It bends down in front, as water does before it breaks
def sea():                                                       # long low waves, near together where they come towards you
    x = np.r_[-198, -197.6, -195.5, -192, np.linspace(-187, 187, 27), 192, 195.5, 197.6, 198]; z, y = np.array(LEVEL).T; n = unit(np.c_[0 * z, np.gradient(z), -np.gradient(y)]); n[-1] = (0, -1, 0); s = np.r_[0, np.cumsum(np.hypot(np.diff(z), np.diff(y)))]; s[-1] = s[-2]; ph = np.r_[0, np.cumsum(np.diff(s) * np.interp((s[1:] + s[:-1]) / 2, [0, 30, 52, 60], [.50, .60, 1.05, 1.22]))]; w = np.interp(s, [0, 10, 44, 56, s.max() - 3, s.max()], [0, .85, .95, 1, .8, 0]); w[-1] = 0; k = np.interp(np.arange(len(s)), np.arange(len(s)), ph)
    wave = lambda x, s, q: (.60 * np.sin(q + 1.5 * np.sin(x / 41) + .8 * np.sin(x / 17 + 1)) * (.62 + .38 * np.sin(x / 26 + s * .31)) + .34 * np.sin(x / 23 + q * .4) + .22 * np.sin(x / 9.7 - q * .5)) * w * np.clip((192 - np.abs(x)) / 9, 0, 1); e = .05; X = np.repeat(x[:, None], len(z), 1); D = wave(X, s, k); rate = np.gradient(k, np.r_[s[:-1], s[-2] + 1]); V = np.stack([X, y + D * n[:, 1], z + D * n[:, 2]], -1)
    along, across = (wave(X + e, s, k) - wave(X - e, s, k)) / (2 * e), (wave(X, s + e, k + e * rate) - wave(X, s - e, k - e * rate)) / (2 * e); down = unit(np.c_[0 * z, np.gradient(y), np.gradient(z)]); N = unit(n[None] - along[..., None] * A(1, 0, 0) - across[..., None] * down[None]); N[:, -1] = (0, -1, 0); q = np.clip((np.abs(x) - 187) / 11, 0, 1); V[:, :, 2] *= np.sqrt(np.maximum(1 - q ** 3, 1e-5))[:, None]; N = unit(N + (np.sign(x) * q ** 3 * 3)[:, None, None] * A(1, 0, 0))
    p = loft(V, GLOSS, close=False); p.N = N.reshape(-1, 3)[p.F]; k = np.cross(p.V[p.F[:, 1]] - p.V[p.F[:, 0]], p.V[p.F[:, 2]] - p.V[p.F[:, 0]]); turn = (k * p.N.mean(1)).sum(1) < 0; p.F[turn] = p.F[turn][:, ::-1]; p.N[turn] = p.N[turn][:, ::-1]; return p


def ring(x, z, r, deep=.55):                                     # where she breaks the surface: a wave that runs away from her
    a = np.radians(np.linspace(175, 365, 9)); top = lambda z: np.interp(z, *np.array(LEVEL[:9]).T); o = []
    for k, h in ((r, 0), (r + 1.0, .9), (r + 2.4, .1)): X, Z = x + k * np.cos(a), z - k * deep * np.sin(a); o.append(np.stack([X, top(Z) + h, Z], 1))
    p = loft(np.stack(o, 1), CHROME, close=False); return p if p.normals().mean(1)[:, 1].mean() > 0 else Part(p.V, p.F[:, ::-1], p.mat)


def bars():                                                      # who shut up the sea with doors, and set bars to it: a post at either end, and the straps it is hung on
    sq = lambda t, r: np.array([(r, -r * .7), (r, r * .7), (r * .7, r), (-r * .7, r), (-r, r * .7), (-r, -r * .7)]); o = [sweep([(196, y, 47) for y in (-70.5, -67.5, -67, -64, -63.5, -46.5, -46, -42.5, -42, -36, -35.5, -33.5, -33, -31.5)], [4.0, 4.0, 3.1, 3.1, 2.5, 2.5, 3.6, 3.6, 2.5, 2.5, 3.5, 3.5, 2.2, 1.6], sq, 0, (0, 0, 1), IRON, at=np.array([0, 3, 3.5, 6.5, 7, 24, 24.5, 28, 28.5, 34.5, 35, 37, 37.5, 39]) / 39, line_n=800), blade([(196, -32.5, 47), (196, -27, 47.6), (196, -16, 45)], [2.0, 3.0, .15], .7, n=6, mat=CHROME)]
    for y, l, w, z in ((-44.6, 31, 2.7, 48.8), (-65.4, 20, 2.3, 52.0)): o.append(forged([(196, y, z), (196 - l * .5, y, z + 1.2), (196 - l * .84, y, z + 1.0), (196 - l, y, z + .2)], [w, w * .8, w * 1.15, .15], .34, n=9)); o += [turned([(1.7, -.6), (1.4, .9), (.01, 1.6)], 7, CHROME, ease=0).move((196 - l * q, y, z + 1.6)) for q in (0, .42)]
    return front(twin(join(o)))


def chain(p, n, size=(3.1, 4.7), w=1.15):                        # links, one seen from the front, the next from the side
    o = []; x, y, z = p
    for i in range(n):
        a = np.linspace(0, 2 * math.pi, 11)[:-1]; c, s = np.cos(a), np.sin(a); q = np.stack([c * size[0], np.sign(s) * (size[1] - size[0]) + s * size[0], 0 * a], 1); R = rot((0, 1, 0), 12 if i % 2 == 0 else 78) @ rot((0, 0, 1), (6, -5, 8, -7, 5, -8)[i % 6]); ph = np.arange(6) * math.pi / 3; T = unit(np.roll(q, -1, 0) - np.roll(q, 1, 0)); S = np.cross(T, A(0, 0, 1)); rings = q[:, None] + w * (np.cos(ph)[None, :, None] * S[:, None] + np.sin(ph)[None, :, None] * A(0, 0, 1)); V = np.concatenate([rings, rings[:1]]); g = loft(V, IRON); g.F = g.F[:, ::-1]; o.append(front(round_(g.move((x, y, z), R)), -.6)); y -= 2 * size[1] - 2.4 * w
    return o


@piece
def leviathan():
    pc = Piece(404, 142, 92); head = pc.bone('head', 'turn', (-88, 26, 29), (0, 0, 1), -4, 4); jaw = pc.bone('jaw', 'turn', H, HEAD[:, 0], 0, 24); pc.bones[jaw]['parent'] = head; coils = [pc.bone(f'coil {i + 1}', 'move', (0, 0, 0), (0, 1, 0), -27, 0) for i in range(6)]; voices = [pc.bone(f'voice {i + 1}', 'move', (0, 0, 0), (1, 0, 0), -180, 180) for i in range(8)]; pc.bake = [(None, None), ({jaw: .4}, [head, jaw])]
    pc.add(head, skull()); pc.add(jaw, lower())
    for z, n, r in UPPER:
        big = r > 4
        for sg in (1, -1): o = lip(z) * (sg, 1, 1); pc.add(head, front(here(fang(o + (0, 3, 0), o + (sg * .8, -n, -1.5 - n * .10), r, (0, 0, 1.4 + n * .09), 10 if big else 7, 8 if big else 5, mat=CHROME if big else BONE, edge=.24)), -.5))
    for z, n, r in LOWER:
        big = r > 4; o = gum_(z)
        for sg in (1, -1): x = sg * (o[0] + (1.4 if big else 0)); pc.add(jaw, front(here(fang((x, -7.5, z), (x + sg * .6, -5.5 + n, z - 1 - n * .06), r, (0, 0, 1.2 + n * .08), 10 if big else 7, 8 if big else 5, mat=CHROME if big else BONE, edge=.24)), -.5))
    T = facing((1, .10, .16), (0, 1, -.18)); ball_ = turned([(9.6, -3), (9.4, 0), (8.2, 2.2), (6.2, 3.7)], 26, GLASS, ease=0); iris = lit(turned([(6.2, 3.7), (5.2, 4.2), (3.4, 4.7), (.01, 5.0)], 24, LIGHT, ease=0), 0); slit = turned([(1, 4.2), (1, 5.0), (.55, 5.45), (.01, 5.55)], 12, GLASS, ease=0); slit.V *= (1.15, 4.9, 1); pc.add(head, *(front(here(p.move(EYE + (-2.6, 0, 0), T))) for p in (ball_, iris, slit)))
    for k in range(14): a = k * 2 * math.pi / 14 + .2; c, s = math.cos(a), math.sin(a); q = 3.0 if abs(s) < .8 else 4.9; w = .34; pc.add(head, here(Part([(c * 6.3 - s * w, s * 6.3 + c * w, 3.95), (c * 6.3 + s * w, s * 6.3 - c * w, 3.95), (c * q, s * q, 4.95)], [(0, 2, 1)], GLASS).move(EYE + (-2.6, 0, 0), T)))          # dark threads in it
    pc.add(head, here(lit(gem((2.2, 1.5, 1.2), (5.8, 15.2, 97), facing((1, .5, .1))), 2)))
    for sg, n_, k_ in ((1, 6, 10), (-1, 4, 7)): p = here(horn([(sg * 12, 35, -14), (sg * 17, 47, -28), (sg * 19.5, 57, -45), (sg * 18, 71, -58)], [8.8, 8.0, 5.8, .4], n_, .04, .62, .17, .14, k_, 4, (sg * .5, .5, .5), .68)); p.mat[p.mat == BLACK] = IRON; pc.add(head, front(p))
    fire = lambda P, w: lit(blade(P, w, .5, n=6, mat=LIGHT), 1); pc.add(head, here(lit(turned([(10.5, -1), (10, 2), (6.5, 4), (.01, 5)], 14, LIGHT).move((3, 1, 14), facing((.8, -.05, .6))), 1)), here(fire([(0, 0, 22), (1, -3, 44), (-1, 1, 64), (0, -5, 86)], [6, 5.4, 4.0, .3]))); pc.add(jaw, here(fire([(0, -8, 20), (-1, -5, 42), (1, -8, 60), (0, -3, 82)], [6, 5.4, 4.0, .3])))
    hinge = turned([(8.6, -3), (8.8, 0, .6), (8.0, 1.8, .6), (6.4, 1.8, .4), (5.9, 1.0, .4), (3.8, 1.0, .3), (3.5, 3.2, .8), (.01, 4.4)], 20, CHROME, of=lambda r, z: IRON if 3.9 < r < 8.3 and z < 1.7 else CHROME); pc.add(head, front(here(hinge.move((30.5, -3.5, -3), facing((1, .05, .06))))))          # what the smith put her jaw back on with
    for a, z in ((10.4, 34), (6.4, 56), (2.6, 77)):
        for y in (-7.6, -15.6): b = turned([(2.0, -1), (1.7, .9), (.01, 1.7)], 8, CHROME, ease=0); pc.add(jaw, front(here(b.move((a + (8.6 if y > -10 else 7.6), y, z + .4), facing((1, -.12, 0))))))
    hook = sweep([(20.5, -13.5, -18.5), (17.5, -3, -22), (19, 10.5, -25), (25, 17.2, -26), (31, 14, -26.5), (32.8, 5, -27), (30.8, -6, -28), (29.5, -15, -29)], [.3, 1.9, 2.3, 2.6, 2.6, 2.6, 2.4, 2.2], lambda t, r: circle(7, r), 16, (1, 0, .2), CHROME, ends=(True, True)); barb = blade([(19.2, -9.5, -19.8), (20.2, -7.4, -16.4), (20.6, -1.2, -14.2)], [2.0, 1.7, .2], .6, n=5, mat=CHROME, up=(1, 0, 0)); eye_ = turned([(1.9, -1.1), (3.9, -1.1, .8), (3.9, 1.1, .8), (1.9, 1.1), (1.9, -1.1)], 14, CHROME); pc.add(head, front(here(hook), -.6), front(here(barb), -.6), front(here(eye_.move((29.4, -18.4, -29.2), facing((1, 0, .1)))), -.6), *chain(H + HEAD @ A(29.4, -25.4, -29.2), 3))          # it went in behind her cheekbone and its point came out again below. The chain is broken
    bell = lambda lo, hi, sharp: lambda t: lo + (hi - lo) * math.exp(-((t - .5) / sharp) ** 4)
    pc.add(0, *(front(p) for p in lames([(-43, SEA - 4, 13), (-41, -24, 15), (-41, -6, 18), (-48, 12, 21), (-64, 22, 24), (-82, 27, 27)], [12, 12, 12, 12.6, 13.4, 14], 8, 1, lambda t: .85)))
    X, W, HH, RR = (0, 43, 82.5, 117, 146.5, 171), (22, 21, 18.5, 16, 13.5, 11), (82, 70, 58, 46, 35, 25), (10.4, 9.4, 8.3, 7.0, 5.7, 4.3)
    for i in range(6):
        x, w, h, r = X[i], W[i], HH[i], RR[i]; P = [(x - w, SEA - 3, 27), (x - w, SEA + 5, 27), (x - w * .98, SEA + h * .46, 27), (x - w * .55, SEA + (h - r) * .93, 25), (x, SEA + h - r, 21.5), (x + w * .55, SEA + (h - r) * .93, 18), (x + w * .98, SEA + h * .46, 15), (x + w, SEA + 5, 14), (x + w, SEA - 3, 14)]; pc.add(coils[i], *(front(p) for p in lames(P, [r] * 9, (12, 11, 10, 9, 8, 7)[i], (11, 12, 13, 14, 15, 15)[i], bell(.40, 2.4, .25), few=i > 0)))
        pc.add(0, ring(x - w, 27, r * 1.22), ring(x - w, 27, r * 1.22 + 5))
    pc.add(0, ring(-43, 14, 13.6), ring(X[5] + W[5], 14, 5.4), sea(), bars())
    for i, v in enumerate(voices):                               # a light on the water, and under it what the waves make of it. Where it lies is its note
        for w, h, x, y in ((9.5, 1.5, 0, -53.0), (6.4, .95, 1.4, -57.2), (4.6, .8, -1.0, -60.6), (2.8, .7, .8, -63.8), (1.4, .6, -.3, -66.6)): k = 10 if w > 6 else 6; a = np.arange(k) * 2 * math.pi / k; g = Part(np.concatenate([np.c_[x + w * np.sign(np.cos(a)) * np.abs(np.cos(a)) ** .8, y + h * np.sin(a), np.full(k, 53.6)], [(x, y, 53.8)]]), np.stack([np.arange(k), (np.arange(k) + 1) % k, np.full(k, k)], 1), LIGHT); g.N = np.broadcast_to(unit(A(0, .17, -1)), (k, 3, 3)).copy(); pc.add(v, lit(g, 3 + i))          # they face the wall (the page turns them round again), so no sky falls on them, and they are black while nobody sings
    return pc
