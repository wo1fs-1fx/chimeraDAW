# SERPENT: Apep, the enemy of the sun. Every night he lies in its way, and every night he is pinned down with knives, one through each of his coils; seen from above, folded together, thinner and thinner, his skull on top.
# His body is one plate behind the other, each with a bright thorn on its keel; the six folds draw together and let go. What runs out where a knife has gone in is light. And he has already wound the end of his tail round the last knife: the next night he is there again
from beasts3 import *

FIT = .965

# ================================================================== the line he lies in: a point, how thick he is there, and which way his back looks
CROSS = (21.5, -4.5, -29.5, -53.0, -74.0); APEX = (61, 74, 76, 70, 61, 50); THICK = (11.6, 11.9, 11.0, 9.6, 7.9, 6.0); TOP = 46.0; SAG = 6.0          # how high he crosses the middle, how far out each fold goes, how thick it is; where he begins, under his skull; and how much lower a fold hangs at its end
TIP = A(3.2, -84.5, 22), unit(A(-.06, -.99, -.10))                 # the last knife where it comes out under him, and which way it points: the tail goes round it
def course():
    P, r, up = [(2, TOP + 14, 26), (-5, TOP + 6, 25)], [8.5, 10.5], [(0, 0, 1)] * 2; ys = (TOP, *CROSS, -98.5); low = lambda x: -SAG * (abs(x) / 75) ** 2
    for i in range(6):
        s, k, a, b, q = (-1 if i % 2 == 0 else 1), APEX[i], ys[i], ys[i + 1], THICK[i]; h = a - b
        P += [(s * k * x, a - h * y + low(k * x), z) for x, y, z in ((.50, -.04, 26), (.84, .05, 23), (1.0, .48, 20), (.85, .93, 21), (.48, 1.02, 25))[:5 if i < 5 else 4]]; r += [q, q, q * .99, q * .96, q * .93][:5 if i < 5 else 4]; up += [(0, 0, 1)] * (5 if i < 5 else 4)
    o, d = TIP; a = unit(np.cross((0, 0, 1), d)); a = a if a[0] > 0 else -a; f = np.cross(d, a); f = f if f[2] > 0 else -f          # round the blade, twice: to its side, in front of it, to the other side, behind it
    P += [(24, -99.5, 21)]; r += [4.4]; up += [(0, 0, 1)]
    for j, g in enumerate(range(20, 721, 70)): q, t = 7.2 - .17 * j, 10.0 + 1.6 * j; u = a * math.cos(rad(g)) + f * math.sin(rad(g)); P.append(tuple(o + d * t + u * q)); r.append(3.6 - .16 * j); up.append(tuple(u))
    P += [(-6, -112.5, 20), (-16, -108.5, 15), (-26, -110, 11), (-36, -118, 8)]; r += [1.9, 1.7, 1.3, .3]; up += [(-.3, .3, 1), (0, 0, 1), (0, 0, 1), (0, 0, 1)]; return P, r, up


# the plate: nine points round him, in shares of how thick he is (to the side, up), and what they do from the ring that is tucked under the plate before to the bright edge that lies over the next
SIDE = np.array([(1.10, -.06), (.70, .56), (.20, .78), (0, .92), (-.20, .78), (-.70, .56), (-1.10, -.06), (-.62, -.62), (.62, -.62)]); BACK = np.array([.46, .04, .22, .62, .22, .04, .46, .10, .10]); RISE = np.array([0, 0, .04, .42, .04, 0, 0, 0, 0])
RING = ((-.12, .70, 0, 0), (.26, .97, 0, 0), (.92, 1.05, .9, .8), (1.06, 1.045, 1, 1), (.90, .86, .8, .5))          # how far along the plate, how wide, how much of BACK, how much of RISE
ROUND = np.array([(math.cos(rad(a)), math.sin(rad(a))) for a in range(0, 360, 60)]); WHIP = ((-.12, .74, 0, 0), (.74, 1.08, 0, 0), (.93, .72, 0, 0))          # where he is thin: a ring behind the other, with six sides
P_, r_, up_ = course(); C, LONG, R, U = line(P_, 6000, r_, np.array(up_, float)); T, B, N = frames(C, U); S = np.linspace(0, LONG, len(C)); K = np.gradient(T, axis=0) / (LONG / (len(C) - 1)); get = lambda X, s: np.stack([np.interp(s, S, X[:, k]) for k in range(3)], -1)
TURN = [0.0] + [float(S[i]) for i in np.nonzero(np.diff(np.sign(C[:, 0])))[0] if C[i, 1] < TOP - 4][:5]          # where he crosses the middle
HIT = [int(np.argmin(np.abs(C[:, 0] - x) + 3 * np.abs(C[:, 1] - y - (x / 75) ** 2 * -SAG))) for x, y in zip((23, -17, 20, -13, 5), CROSS)]; LEAN = (62, -38, 27, -21, 4)          # where the knives go in, and how far their grips stand to the right
def body():
    bend = (K * B).sum(1); full = np.linalg.norm(K, axis=1); V, F, M, W, n = [], [], [], [], 0; s = 14.0; L = LONG
    while s < L - 5:
        q = float(np.interp(s, S, R)); big = q > 4.5; tight = float(np.interp(s + q * .5, S, full)) * q; l = max(q * (.98 - .42 * min(tight, 1)), 1.7) if big else max(1.05 * q, 2.0); side, back, rise, rings = (SIDE, BACK, RISE, RING) if big else (ROUND, np.zeros(6), np.zeros(6), WHIP); k = len(side); b = float(np.interp(s + l * .5, S, bend)); rise = rise * float(min(1, max(0, (min(abs(s + l * .9 - S[h]) for h in HIT) - 11) / 6))); f = np.where(side[:, 0] * b > 0, np.clip(.82 / max(abs(b) * q, 1e-6), .42, 1), 1); X = []          # f: on the inner side of a turn there is less room
        for x, g, w, h in rings: at = np.clip(s + l * (x + back * w * f), 0, L); v = get(C, at); rr = q if big else np.interp(at, S, R); X.append(v + get(B, at) * (side[:, 0] * g * rr * f)[:, None] + get(N, at) * ((side[:, 1] * g + rise * h) * rr)[:, None])
        X = np.array(X); m = len(rings); j = np.arange(k); jj = (j + 1) % k
        for i in range(m - 1): a, b_, c, d = n + i * k + j, n + i * k + jj, n + (i + 1) * k + jj, n + (i + 1) * k + j; mat = np.full(k, CHROME if i == m - (3 if big else 2) else BLACK); mat[[2, 3] if big else []] = CHROME; e = np.arange(k) != (7 if big else -1); F += [np.stack([a, b_, c], 1)[e], np.stack([a, c, d], 1)[e]]; M += [mat[e], mat[e]]; W += [np.full(2 * e.sum(), s)]          # nobody ever sees him from below, but where he is thin he winds round the knife
        V.append(X.reshape(-1, 3)); n += m * k; s += l
    return Part(np.concatenate(V), np.concatenate(F), np.concatenate(M)), np.concatenate(W)


def parted(p):                                                  # every face that crosses the middle, cut along it: there two folds meet, and what lies on the middle stays where it is however they stretch
    N = shade(p.V, p.F); P = p.V[p.F]; x = P[:, :, 0]; hit = (x.min(1) < -1e-6) & (x.max(1) > 1e-6); QP, QN, QM, QI = [P[~hit]], [N[~hit]], [p.mat[~hit]], [np.nonzero(~hit)[0]]
    for i in np.nonzero(hit)[0]:
        sg = np.sign(x[i]); sg[sg == 0] = 1; a = [k for k in range(3) if (sg == sg[k]).sum() == 1][0]; b, c = (a + 1) % 3, (a + 2) % 3
        def mid(u, w): t = x[i, u] / (x[i, u] - x[i, w]); return np.r_[0, (P[i, u] + (P[i, w] - P[i, u]) * t)[1:]], unit(N[i, u] + (N[i, w] - N[i, u]) * t)
        (ab, nab), (ac, nac) = mid(a, b), mid(a, c)
        for tri, nn in (((P[i, a], ab, ac), (N[i, a], nab, nac)), ((ab, P[i, b], P[i, c]), (nab, N[i, b], N[i, c])), ((ab, P[i, c], ac), (nab, N[i, c], nac))): QP.append(np.array(tri)[None]); QN.append(np.array(nn)[None]); QM.append(p.mat[i:i + 1]); QI.append(np.array([i]))
    P, N, m, i = (np.concatenate(q) for q in (QP, QN, QM, QI)); ok = np.linalg.norm(np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]), axis=1) > 1e-6; P, N, m, i = P[ok], N[ok], m[ok], i[ok]; return Part(P.reshape(-1, 3), np.arange(len(P) * 3).reshape(-1, 3), m, N=N), i


front = lambda p, k=-.45: p.keep(p.normals().mean(1)[:, 2] > k)          # what looks away from you is left out: he only turns like the hands of a clock
def thorns():                                                   # on the outer side of every bend, laid back towards the tail
    o = [[] for _ in range(6)]; full = np.linalg.norm(K, axis=1); s = 40.0
    while s < LONG:
        q = float(np.interp(s, S, R)); c, t, k = get(C, s), unit(get(T, s)), get(K, s); f = int(np.searchsorted(TURN, s, side='right')) - 1
        if q < 4.6: break
        if np.linalg.norm(k) * q > .22 and abs(c[0]) > 24: u = -unit(k * (1, 1, 0)); b = c + u * q * .98 + A(0, 0, q * .05); l = q * (.62 + .40 * min(1, np.linalg.norm(k) * q * 1.4)); o[f].append(front(fang(b, b + u * l + t * l * .75, q * .27, u * l * .16, 7, 5, CHROME, up=(0, 0, 1)), -.5))
        s += q * .92
    return o


# ================================================================== his skull, a horned viper's, from above; up is where he looks
H = A(0, 47, 40); EYE = A(15.2, 30.5, 0); SLANT = 22
brow = Worm([(2.4, 51, 3), (5.6, 42, 8.5), (7.0, 32, 12), (8.8, 23.5, 13.5), (13, 17.5, 13.5), (18, 13.6, 12.5), (24, 11, 10)], [1.0, 3.4, 4.5, 5.2, 5.6, 5.0, 2.0], up=(.12, .1, 1), n=80); rim = Worm([(8.5, 45.5, 1), (16.5, 41.5, 0), (22.4, 33.5, -.5), (22.4, 24, .5), (18, 17.5, 5)], [.7, 2.8, 3.4, 3.3, 1.2], up=(.25, 0, 1), n=60); cheek = Worm([(20.5, 27, -2), (26.4, 16, -.5), (30.2, 4, -.5), (31.4, -5, -2.5), (32, -15, -6)], [1.2, 4.8, 5.6, 4.0, .4], up=(.25, 0, 1), n=60)
crest = Worm([(0, 28, 10), (0, 14, 14), (0, 0, 13), (0, -10, 8), (0, -19, 2)], [1.0, 3.8, 4.4, 3.4, .4], up=(0, 0, 1), n=50); nasal = Worm([(0, 60, -2), (0, 53, 4.5), (0, 44, 8.4), (0, 35, 9.6), (0, 27, 10)], [2.2, 4.4, 4.2, 2.6, .8], up=(0, 0, 1), n=40); nape = Worm([(0, -3, 10), (9, -6, 6.5), (19, -6.5, 2.5), (29, -1, -1)], [2.2, 3.4, 3.4, 3.0], up=(0, -.2, 1), n=40); lip = Worm([(0, 60, -4), (7, 57, -4), (12.6, 49, -3.5), (17.5, 40, -2)], [3.0, 3.0, 2.8, .8], up=(.1, .1, 1), n=40)
CHIP = (((-36, -2, 3), (-29.5, 0, 3), 2.0), ((-16.5, 48, 0), (-11.5, 45.5, 1), 1.6))
def skull(p):
    h = p.to(H); q = h.both(.35); d = egg(q.to((0, 22, -4)), 20.5, 38, 7.5); d = smin(d, egg(q.to((16.5, 5, -4)), 13, 16, 7.5), 5); d = smin(d, egg(q.to((0, 45, -2)), 11, 15.5, 7.6), 5); d = smin(d, egg(q.to((0, 12, 1.5)), 9.6, 25, 9.6), 2.5)
    d = smin(d, cheek(q, RIDGE(.85)), 2); d = smin(d, nape(q, RIDGE(.85)), 1.6); d = cut(d, egg(q.to((16.8, 4.6, 8), rot((0, 0, 1), 34)), 4.7, 8.8, 13), 1.1); d = smin(d, lip(q, RIDGE(.8)), 1.4)
    d = cut(d, egg(q.to(EYE + (0, 0, 7), rot((0, 0, 1), SLANT)), 6.6, 9.0, 11), 1.2); d = smin(d, rim(q, RIDGE(.9)), 1.2); d = smin(d, crest(q, RIDGE(1.1)), 1.8); d = smin(d, nasal(q, RIDGE(.7)), 1.8); d = smin(d, brow(q, RIDGE(.9)), 1.5)
    d = cut(d, egg(q.to((5.0, 52.5, 6), rot((0, 0, 1), 28)), 1.8, 3.8, 6), .6)
    for a, b, r in CHIP: d = cut(d, np.maximum(rod(h, a, b, r, .3), -(d + 3)), .2)
    return smax(d, -(h.z + F4(9)), 1.0)


# ================================================================== the knives: a leaf of steel, a grip bound with cord. No guard
def knife(at, lean, wide=1.0, back=28.0, rise=.13):              # at: where it goes into him; lean: how far its grip stands to the right, in degrees; rise: how much its grip stands out
    d = A(-math.sin(rad(lean)), -math.cos(rad(lean)), 0); side = A(-d[1], d[0], 0); on = lambda t, z, s=0: at + d * t + side * s + A(0, 0, z); T = facing(unit(-d + A(0, 0, rise)), (0, 0, 1))
    leaf = [on(-back, 3 + back * rise), on(-back * .86, 3 + back * rise * .86, .3), on(-back * .58, 3 + back * rise * .58, .9), on(-back * .3, 3 + back * rise * .3, .8), on(-1.5, 2.8), on(2.6, -1.4), on(4.4, -8)]
    cord = [(2.0, -1.5), (3.4, -.4), (3.4, 1.2), (2.8, 1.9)] + [q for i in range(5) for q in ((3.7, 3.0 + 2.3 * i), (2.8, 4.2 + 2.3 * i))] + [(3.0, 14.2), (4.4, 15.4), (4.6, 17.2), (3.3, 18.8), (.01, 19.2)]
    return [blade(leaf, [q * wide for q in (2.6, 4.0, 8.2, 8.6, 6.8, 6.2, 5.6)], .52, (0, 0, 1), 12, CHROME, edge=1.2, at=np.array([0, .05, .12, .21, .32, .44, .55, .66, .75, .82, .91, 1])), turned(cord, 8, BONE, of=lambda r, z: IRON if z < 1.9 or z > 13.9 else BONE, ease=0).move(on(-back, 3 + back * rise), T)]
def flank(a):                                                   # how far out the plates stand at an angle, 90 at the keel, 0 at the side
    u = A(math.cos(a), math.sin(a)); Q = np.array([(1.10, -.06), (.70, .56), (.20, .80), (0, .86)]); Q = np.concatenate([Q, [(.62, -.62)]]) if a > -.06 else np.array([(.62, -.62), (1.10, -.06)]); best = 0
    for p0, p1 in zip(Q[:3 if a > -.06 else 1], Q[1:]): m = np.array([u, p0 - p1]).T; t, w = np.linalg.solve(m, p0); best = max(best, t) if -.02 <= w <= 1.02 else best
    return best or .95
def wound(at, i, k, tilt, r, low):                              # where it went in: the plates stand up round it like torn tin, it burns in there, and what runs down his side burns as well. r: how thick he is; low: how far down it has run
    T = rot((0, 0, 1), tilt); pool = turned([(1, -3), (1, .1), (.72, 1.0), (.01, 1.5)], 16, LIGHT, ease=0); pool.V *= (10.4 * k, 5.6 * k, 1.3); o = [lit(pool.move(at, T), i)]; tin = (1.0, .62, 1.2, .8, 1.05, .66, 1.1, .7, 1.25, .84, .6, 1.0)
    for j, q in enumerate(tin): g = 2 * math.pi * (j + .3 * math.sin(j * 5.1)) / len(tin); c, s = math.cos(g), math.sin(g); u = unit(A(c / 10.4, s / 5.6, 0)); b = A(c * 10.0 * k, s * 5.2 * k, -3.0); t = np.cross((0, 0, 1), u); tip = b + u * 5.4 * q * k + A(0, 0, 9.0 * q * k); o.append(Part(np.array([b + t * 2.9 * k, b + u * 2.2 * k, b - t * 2.9 * k, b - u * .3 * k, tip]), [(1, 0, 4), (2, 1, 4), (3, 2, 4), (0, 3, 4)], CHROME).move(at, T))
    for x, w, e, z in ((-4.6, 1.0, low, 1), (1.6, 1.25, low - .5, 2), (6.2, .85, low + .55, 4)):          # three streams, over the lip of it and down his side
        a = np.linspace(1.02, e, 8); h = np.array([flank(v) for v in a]) * r * 1.05 + .3; way_ = x * k + 1.3 * np.sin(np.arange(8) * .85 + z) * np.linspace(.2, 1, 8); path = np.concatenate([[(x * k * .8, -2.2 * k, 1.6)], np.stack([way_, -np.cos(a) * h - .06 * r, np.sin(a) * h - r], 1)]); up = np.concatenate([[(0, 0, 1)], np.stack([a * 0, -np.cos(a), np.sin(a)], 1)])
        o.append(lit(round_(sweep(path, [w * v for v in (1.7, 1.3, 1.0, .9, .85, .9, 1.15, 1.7, 1.1)], lambda t, q: np.array([(q, -.7), (q * .8, q * .42), (0, q * .72), (-q * .8, q * .42), (-q, -.7)]), 9, up=up, mat=LIGHT, ends=(True, True))), i).move(at))
    return o


@piece
def serpent():
    pc = Piece(206, 243, 78); folds = [pc.bone(f'fold {i + 1}', 'scale', (0, 0, 0), (1, 0, 0), .80, 1.08) for i in range(6)]; head = pc.bone('head', 'turn', (0, 50, 0), (0, 0, 1), -10, 10); tongue = pc.bone('tongue', 'scale', (0, 100, 30), (0, 1, 0), .2, 1); pc.bones[tongue]['parent'] = head; pc.bake = [(None, None)]
    p, W = body(); q, i = parted(p); w = W[i]; x = q.V[q.F][:, :, 0].mean(1); f = np.searchsorted(TURN, w, side='right') - 1; side = np.where(x < 0, 0, 1)          # which fold a face is in: the one its plate begins in, but where that one ends, the side it lies on decides
    for c in range(1, 6): near = np.abs(w - TURN[c]) < 26; f = np.where(near, np.where((c - 1) % 2 == side, c - 1, c), f)
    for b in range(6): pc.add(folds[b], q.keep(f == b))
    for b, q in zip(folds, thorns()): pc.add(b, *q)
    pc.add(head, twin(front(horn([H + v for v in ((15, 17.5, 9), (26, 9.5, 15), (39, 12, 16), (48.5, 25, 11), (49.5, 45, 4))], [5.8, 5.8, 5.0, 3.5, .25], 7, .04, .66, .19, .16, 11, 5, (0, .1, 1), .70))))          # a horned viper's horns: the line of the brow runs on into them
    pc.add(head, kept('skull', lambda: cast(skull, H + (-40, -22, -10), H + (40, 64, 20), 4000, mat=BONE)))
    E = rot((0, 0, 1), SLANT); eye = turned([(1, -.8), (1, 0), (.70, .75), (.01, 1.05)], 16, LIGHT, ease=0); eye.V *= (5.2, 7.6, 3.4); slit = turned([(1, -.4), (.8, .95), (.01, 1.35)], 8, GLASS, ease=0); slit.V *= (4.6, 1.25, 3.4); pc.add(head, twin(lit(eye.move(H + EYE + (0, 0, -1.5), E), 0)), twin(slit.move(H + EYE + (0, 0, -1.2), E)))
    pc.add(head, twin(fang(H + (6.4, 50, -5), H + (9.6, 67.5, -12), 2.9, (1.3, 0, 2.4), 9, 8, blunt=.03, root=True)))
    pc.add(tongue, *(lit(p, 0) for p in [blade([(0, 94, 32), (0, 105, 31.4), (0, 112.6, 31)], [1.5, 1.4, 1.4], .5, n=5, mat=LIGHT), twin(blade([(.3, 111.5, 31), (1.3, 115, 30.6), (4.6, 120.6, 29)], [1.4, 1.35, .2], .5, n=6, mat=LIGHT))]))
    for i, h in enumerate(HIT):                                  # one through every coil, from the right and from the left by turns
        r = float(R[h]); at = C[h] + (0, .06 * r, r); k = 1 - .07 * i; pc.add(0, *(front(q) for q in knife(at, LEAN[i], 1 - .035 * i)), *(front(q, -.6) for q in wound(at, i + 1, k, float((np.degrees(np.arctan2(T[h][1], T[h][0])) + 90) % 180 - 90), r, (.05, .1, -.05, -.1, -.3)[i])))
    o, d = TIP; pc.add(0, blade([o - d * 6, o + d * 4, o + d * 18, o + d * 36], [5.6, 5.6, 4.2, .15], .52, (0, 0, 1), 10, CHROME, edge=1.1))
    for ps in pc.parts.values():                                 # a little smaller than it was drawn, so that it keeps to its room when the folds stretch
        for p in ps: p.V = p.V * FIT
    for b in pc.bones[1:]: b['pivot'] = [round(v * FIT, 3) for v in b['pivot']]
    return pc
