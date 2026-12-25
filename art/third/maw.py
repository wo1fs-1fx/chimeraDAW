# MAW: the glory face. A god made a monster out of his anger and told it to eat itself, and it did, from the tail up, until nothing was left but its face; then he set it over the doors. Wide, all eyes and teeth, no lower jaw, flames for a mane.
# Eight pads, eight teeth: the tooth of a pad drops out of its socket and hangs from a root that burns as long as the sample runs. The eyes roll towards it
from beasts3 import *

X, LONG, THICK = (11.5, 34, 57, 79), (36, 42, 72, 36), (7.6, 7.4, 9.8, 7.0)          # the teeth of one side, from the middle outwards: where, how far each hangs out of the bone, how thick
rim = lambda x: A(x, -24 + 9.0 * (x / 79) ** 2.4, 60 - 31 * (x / 90) ** 1.9)          # where the bone ends that they hang from
EYE = A(40, 21, 35); SEE = facing((.10, .02, 1))


def curl(base, way, long, turn, late, w, lift=5, n=26, spurs=((.22, 24), (.42, 19), (.60, 13))):          # a flame that rolls itself up, with smaller ones leaping off its back
    P = whorl(base, way, long, turn, late, lift=lift); o = [forged(P, [w * .8, w, w * .96, w * .84, w * .66, w * .42, .2], n=n)]; C = line(P, 60)[0]; sg = np.sign(turn)
    for t, l in spurs: i = int(t * 59); d = unit(C[min(i + 1, 59)] - C[i - 1]); s = A(d[1], -d[0], 0) * sg; b = C[i] + s * w * .30 - (0, 0, 1.2); o.append(blade([b, b + s * l * .42 + d * l * .30, b + s * l * .62 + d * l * .95], [w * .55, w * .42, .15], .6, n=7, mat=IRON, back=.4))
    return join(o)


@piece
def maw():
    pc = Piece(230, 260, 90); teeth = [pc.bone(f'tooth {i + 1}', 'move', (0, 0, 0), (0, -1, 0), 0, 16) for i in range(8)]; left, right = (pc.bone(f'{n} eye', 'turn', EYE * (sg, 1, 1), (0, 1, 0), -18, 18) for n, sg in (('left', -1), ('right', 1))); pc.bake = [(None, None)]
    jaw = Worm([(0, -9, 52.5), (22, -9, 51), (44, -7, 44), (64, -3, 34.5), (82, 5, 24.5), (101, 19, 13)], [14, 14, 13.5, 12, 9, 1.0], up=(0, .25, .97), n=60)
    brow = Worm([(3, 9, 62), (12, 22, 63), (25, 36, 60), (44, 45, 51), (66, 45, 38), (84, 52, 24), (99, 69, 13)], [2, 6.5, 9, 9.4, 8, 5.6, .5], up=(-.05, .25, .97), n=70); tuft = [Worm(l, w, up=(0, .2, 1), n=30) for l, w in (([(20, 34, 60), (25, 49, 57), (21, 63, 50)], [5, 5, .4]), ([(35, 43, 54), (44, 58, 50), (42, 73, 42)], [5.4, 5.4, .4]), ([(53, 46, 45), (65, 59, 40), (66, 72, 32)], [5, 5, .4]))]
    cheek = Worm([(19, 3, 57), (34, 0, 54), (54, 3, 46), (74, 13, 34), (94, 33, 16)], [2, 5.8, 7.4, 6.8, 1.6], up=(.15, .2, .95), n=50); nasal = Worm([(0, 38, 50), (0, 27, 58), (0, 14, 68), (0, 4, 75)], [4, 6.5, 8.5, 5.5], up=(0, .45, .9)); wing = Worm([(3, 9, 71), (11, 12, 66.5), (18.5, 6, 61), (18, -4, 59), (10, -9, 61)], [2.6, 4.0, 4.4, 3.8, 2.0], up=(.4, .1, .9), n=40)
    snarl = [Worm(l, w, up=(0, 0, 1), n=30) for l, w in (([(17, 15, 60), (24, 9, 58.5), (33, 3, 55), (46, 0, 50)], [1, 3.0, 3.2, .8]), ([(12, 24, 61), (18, 16, 61), (25, 11, 58)], [.8, 2.8, .8]))]; frown = [Worm(l, w, up=(0, 0, 1), n=24) for l, w in (([(4.6, 30, 56), (6.5, 43, 52), (11, 57, 43)], [.8, 3.0, .5]), ([(12.6, 38, 56), (15.4, 49, 51), (23, 61, 42)], [.6, 2.6, .4]))]
    def face(p):
        q = p.both(.7); d = egg(q.to((0, 24, 4)), 84, 38, 40); d = smin(d, egg(q.to((0, 3, 32)), 46, 20, 26), 9); d = smin(d, hoop(q.to(EYE, SEE), 19.5, 5.2, 1.1), 5); d = smin(d, jaw(q, OVAL(.74)), 4)
        for x, r, h in zip(X, THICK, (21, 28, 33, 30)): o = rim(x); d = smin(d, rod(q, o + (0, 6, -.5), o + (-x * .05, h, -6.5), r + (3.0 if r > 9 else 2.2), r * .40 + .8), 3.6)          # the bone stands out over every root
        d = cut(d, egg(q.to((74, 23, 42), rot((0, 0, 1), 24)), 13, 7, 14), 4); d = smin(d, cheek(q, RIDGE(.75)), 2); d = smin(d, nasal(q, RIDGE(.7)), 3); d = smin(d, wing(q, RIDGE(.9)), 1.8)
        for w in snarl + frown: d = smin(d, w(q, RIDGE(.9)), 1.6)
        d = cut(d, egg(q.to((9.0, 6.4, 70), rot((0, 0, 1), 16)), 6.2, 7.2, 16), 1); d = cut(d, egg(q.to(EYE + SEE @ A(0, 0, 11), SEE), 18.6, 16, 17), 1.2); d = smin(d, brow(q, RIDGE(.8)), 1.6)
        for w in tuft: d = smin(d, w(q, RIDGE(.8)), 1.4)
        d = cut(d, egg(p.to((0, -40, 20)), 82, 18, 28), 2.5)
        for x, r in zip(X, THICK): o = rim(x); d = cut(d, egg(q.to(o + (0, -5.5, 5)), r + 1.6, 9.5, r + 8), 1.2)          # and draws back from the neck of every tooth
        return smax(d, -(p.z + 1), .5)
    pc.add(0, kept('face', lambda: cast(face, (-110, -46, -2), (110, 78, 88), 8800, both=True, mat=BONE)))
    for b, sg in ((left, -1), (right, 1)):                       # black glass, and in it a wide ring of light round a pinhole: it stares
        c = EYE * (sg, 1, 1); T = SEE if sg > 0 else np.diag([-1, 1, 1]) @ SEE @ np.diag([-1, 1, 1]); pc.add(b, *(o.move(c, T) for o in (turned([(16.6, -9), (17, -2), (16.5, 4), (14.6, 9), (11.4, 12.8), (8.7, 14.7)], 32, GLASS, ease=0), lit(turned([(8.7, 14.7), (8.3, 15.5), (5.6, 16.6), (3.0, 17.0)], 28, LIGHT, ease=0), 0), turned([(3.0, 17.0), (2.7, 16.4), (.01, 16.2)], 16, GLASS, ease=0))))
    for i in range(8):
        k = 3 - i if i < 4 else i - 4; sg = -1 if i < 4 else 1; x, n, r = X[k], LONG[k], THICK[k]; o = rim(x); big = n > 60; f = fang(o + (0, 8, -2.4), o + (x * (-.07 if big else -.03), -n, 2 if big else 1), r, (4.4 if big else 1.4, 0, 6 if big else 3.4), 14 if big else 12, 11 if big else 8, edge=.26, blunt=.03, root=True); g = lit(turned([(r * .70, 7), (r * .70, 13), (r * .60, 18), (r * .36, 21), (.01, 21.8)], 12, LIGHT, loc=o - (0, 0, .5)), i + 2); v = (g.V - o) @ rot((1, 0, 0), -90).T; v[:, 2] -= .5 * np.maximum(v[:, 1] - 6, 0); g.V = v + o          # its root leans back, where the bone over it is thicker
        pc.add(teeth[i], *(t if sg > 0 else t.flip() for t in (f, g)))
    for b, way, long, turn, late, w, q in (((19, 50, 23), 50, 104, 334, 1.9, 9.2, ((.24, 22), (.44, 17))), ((46, 48, 18), 42, 92, 334, 1.9, 8.6, ((.24, 20), (.44, 15))), ((76, 38, 14), 42, 74, 334, 1.9, 7.2, ((.26, 15), (.46, 12)))): pc.add(0, twin(curl(b, way, long, turn, late, w, spurs=q)))
    pc.add(0, forged([(0, 46, 30), (0, 76, 31), (0, 104, 25), (0, 134, 14)], [7, 11, 7.6, .2], .6, n=16), twin(curl((83, 2, 20), -58, 86, -312, 2.0, 7.8, -4, spurs=((.25, 14), (.45, 12)))))
    for x, y, z, a, l, w in ((9, 58, 33, 96, 26, 6), (22, 58, 31, 78, 25, 5.8), (36, 56, 28, 66, 24, 5.6), (50, 52, 25, 54, 23, 5.4), (63, 46, 22, 42, 22, 5.2), (75, 38, 19, 26, 20, 5)):          # a row of small ones where the mane begins
        d = A(math.cos(rad(a)), math.sin(rad(a)), 0); s = A(-d[1], d[0], 0); b = A(x, y, z) - d * 7 - (0, 0, 7); pc.add(0, twin(blade([b, b + d * l * .5 + s * 1.5 + (0, 0, 8), b + d * l + s * -3 + (0, 0, 5)], [w * .8, w, .2], .5, n=6, mat=IRON)))
    for m, l, w in ((0, 38, 4.8), (22.7, 34, 4.6), (45.5, 33, 4.6), (68, 26, 4.2)):          # the fire behind them
        o = rim(m); f = lit(blade([o + (0, 8, -22), o + (1.6, -4, -20), o + (-1.4, -4 - l * .5, -18), o + (1.2, -4 - l, -15)], [w, w, w * .7, .2], .5, n=9, mat=LIGHT), 1); pc.add(0, f if m == 0 else twin(f))
    return pc
