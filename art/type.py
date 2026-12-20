# Three typefaces of our own, for a machine from about 2003: drawn here from strokes, segments and dots, and written as fonts the page can use.
#   python3 art/type.py web/fonts [specimen.png]        (needs fontTools; the specimen needs Pillow)
# chrome: wide squared capitals for names and headings. segment: the figures of a clock radio, unlit segments included (U+E000, U+E001).
# dots: five by seven dots, as on the display of a rack unit (U+E000 is all of them, for the ones that are off).
import math, sys

UPM = 1000


def area(p): return sum(p[i - 1][0] * p[i][1] - p[i][0] * p[i - 1][1] for i in range(len(p))) / 2


def glyph(polys):
    from fontTools.pens.ttGlyphPen import TTGlyphPen
    pen = TTGlyphPen(None)
    for pts, hole in polys:
        q = [(round(x), round(y)) for x, y in pts]
        o = [q[0]] + [b for a, b in zip(q, q[1:]) if a != b]
        if o[0] == o[-1]: o.pop()
        if len(o) < 3: continue
        if (area(o) > 0) != hole: o = o[::-1]
        pen.moveTo(o[0])
        for p in o[1:]: pen.lineTo(p)
        pen.closePath()
    return pen.glyph()


def write(path, family, glyphs, cmap, adv, ascent=800, descent=-200):
    from fontTools.fontBuilder import FontBuilder
    order = ['.notdef'] + [k for k in glyphs if k != '.notdef']
    glyphs.setdefault('.notdef', []); adv.setdefault('.notdef', 500)
    fb = FontBuilder(UPM, isTTF=True); fb.setupGlyphOrder(order); fb.setupCharacterMap(cmap); g = {k: glyph(glyphs[k]) for k in order}; fb.setupGlyf(g)
    fb.setupHorizontalMetrics({k: (adv[k], getattr(g[k], 'xMin', 0) if g[k].numberOfContours else 0) for k in order}); fb.setupHorizontalHeader(ascent=ascent, descent=descent)
    fb.setupNameTable({'familyName': family, 'styleName': 'Regular', 'copyright': 'Chimera DAW. GPL-3.0, like the app it belongs to'}); fb.setupOS2(sTypoAscender=ascent, sTypoDescender=descent, usWinAscent=ascent, usWinDescent=-descent, sCapHeight=700, sxHeight=700); fb.setupPost(); fb.save(path); print(path, len(order), 'glyphs')


# ================================================================ chrome: every letter is a line with a thick flat pen, its corners round on the outside and tight on the inside
PEN, CAP, W = 132, 700, 760
L, B, T, M = PEN / 2, PEN / 2, CAP - PEN / 2, CAP / 2


def bend(pts, closed=False):                                   # points are (x, y) or (x, y, how round)
    n = len(pts); out = []
    for i, p in enumerate(pts):
        x, y, r = (*p, 0)[:3] if len(p) == 2 else p
        if r <= 0 or (not closed and i in (0, n - 1)): out.append((x, y)); continue
        a, b = pts[i - 1], pts[(i + 1) % n]; da, db = math.hypot(a[0] - x, a[1] - y), math.hypot(b[0] - x, b[1] - y); ua, ub = ((a[0] - x) / da, (a[1] - y) / da), ((b[0] - x) / db, (b[1] - y) / db)
        half = math.acos(max(-1, min(1, ua[0] * ub[0] + ua[1] * ub[1]))) / 2; d = min(r / math.tan(half), da * .5 if a[2:] and a[2] > 0 else da, db * .5 if b[2:] and b[2] > 0 else db); r = d * math.tan(half)
        bx, by = ua[0] + ub[0], ua[1] + ub[1]; k = math.hypot(bx, by); cx, cy = x + bx / k * r / math.sin(half), y + by / k * r / math.sin(half); s, e = (x + ua[0] * d, y + ua[1] * d), (x + ub[0] * d, y + ub[1] * d); a0, a1 = math.atan2(s[1] - cy, s[0] - cx), math.atan2(e[1] - cy, e[0] - cx)
        while a1 - a0 > math.pi: a1 -= 2 * math.pi
        while a1 - a0 < -math.pi: a1 += 2 * math.pi
        out += [(cx + r * math.cos(a0 + (a1 - a0) * t / 10), cy + r * math.sin(a0 + (a1 - a0) * t / 10)) for t in range(11)]
    return out


def stroke(pts, closed=False, pen=PEN):
    p = bend(pts, closed); n = len(p); lo, hi = [], []
    for i in range(n):
        a = p[i - 1] if closed or i else None; b = p[i]; c = p[(i + 1) % n] if closed or i < n - 1 else None; d = []
        for q, r in ((a, b), (b, c)):
            if q and r: k = math.hypot(r[0] - q[0], r[1] - q[1]) or 1; d.append(((r[0] - q[0]) / k, (r[1] - q[1]) / k))
        if len(d) == 1: nx, ny, k = -d[0][1], d[0][0], 1
        else: nx, ny = -(d[0][1] + d[1][1]), d[0][0] + d[1][0]; q = math.hypot(nx, ny) or 1; nx, ny = nx / q, ny / q; k = 1 / max(.5, nx * -d[0][1] + ny * d[0][0])
        hi.append((b[0] + nx * pen / 2 * k, b[1] + ny * pen / 2 * k)); lo.append((b[0] - nx * pen / 2 * k, b[1] - ny * pen / 2 * k))
    if closed: a, b = (hi, lo) if abs(area(hi)) > abs(area(lo)) else (lo, hi); return [(a, False), (b, True)]
    return [(hi + lo[::-1], False)]


def letters():
    R, C = W - PEN / 2, W / 2; o, w = {}, {}; BIG, SM = 150, 70
    def put(ch, *strokes, wide=W, gap=96): o[ch] = [c for s in strokes for c in s]; w[ch] = round(wide + gap)
    s = stroke
    put('A', s([(L, 0), (L, T, BIG), (R, T, BIG), (R, 0)]), s([(L, M - 70), (R, M - 70)])); put('B', s([(L, B), (L, T), (R - 30, T, 110), (R - 30, M, 110), (L, M)]), s([(L, M), (R, M, 110), (R, B, 110), (L - PEN / 2, B)]))
    put('C', s([(W, T), (L, T, BIG), (L, B, BIG), (W, B)])); put('D', s([(L, B), (L, T), (R, T, 190), (R, B, 190)], True)); put('E', s([(W - 20, T), (L, T, SM), (L, B, SM), (W - 20, B)]), s([(L, M), (W - 90, M)])); put('F', s([(W - 20, T), (L, T, SM), (L, 0)]), s([(L, M - 10), (W - 100, M - 10)]), gap=70)
    put('G', s([(W, T), (L, T, BIG), (L, B, BIG), (R, B, 60), (R, M + 10), (C + 10, M + 10)])); put('H', s([(L, 0), (L, CAP)]), s([(R, 0), (R, CAP)]), s([(L, M), (R, M)])); put('I', s([(L, 0), (L, CAP)]), wide=PEN); put('J', s([(R - 60, CAP), (R - 60, B, BIG), (L - 30, B, BIG), (L - 30, M - 110)]), wide=W - 60)
    put('K', s([(L, 0), (L, CAP)]), s([(L, M), (C - 60, M), (R - 10, CAP + 10)]), s([(C - 60, M), (R, -10)])); put('L', s([(L, CAP), (L, B, SM), (W - 40, B)]), wide=W - 40, gap=70); put('M', s([(L, 0), (L, T, BIG), (W + 160 - L, T, BIG), (W + 160 - L, 0)]), s([((W + 160) / 2, T), ((W + 160) / 2, 150)]), wide=W + 160)
    put('N', s([(L, 0), (L, T), (R, T, 190), (R, 0)])); put('O', s([(L, B, BIG), (L, T, BIG), (R, T, BIG), (R, B, BIG)], True)); put('P', s([(L, 0), (L, T), (R, T, 120), (R, M - 50, 120), (L, M - 50)])); put('Q', s([(L, B, BIG), (L, T, BIG), (R, T, BIG), (R, B, BIG)], True), s([(C + 40, 210), (R + 50, -70)]))
    put('R', s([(L, 0), (L, T), (R, T, 120), (R, M - 20, 120), (L, M - 20)]), s([(C - 20, M - 20), (R, -12)])); put('S', s([(W - 30, T), (L, T, 120), (L, M, 120), (R, M, 120), (R, B, 120), (30, B)])); put('T', s([(0, T), (W - 30, T)]), s([((W - 30) / 2, 0), ((W - 30) / 2, T)]), wide=W - 30, gap=60); put('U', s([(L, CAP), (L, B, BIG), (R, B, BIG), (R, CAP)]))
    put('V', s([(L - 20, CAP), (C, 70, 40), (R + 20, CAP)]), gap=50); put('W', s([(L, CAP), (L, B, BIG), (W + 160 - L, B, BIG), (W + 160 - L, CAP)]), s([((W + 160) / 2, B), ((W + 160) / 2, 550)]), wide=W + 160); put('X', s([(L - 14, -10), (R + 14, CAP + 10)]), s([(L - 14, CAP + 10), (R + 14, -10)]), gap=60); put('Y', s([(L, CAP), (L, M - 20, BIG), (R, M - 20, BIG), (R, CAP)]), s([(C, M - 20), (C, 0)]), gap=70)
    put('Z', s([(10, T), (R - 10, T), (L + 10, B), (W - 10, B)])); put('0', s([(L, B, BIG), (L, T, BIG), (R, T, BIG), (R, B, BIG)], True), s([(C, M - 70), (C, M + 70)], pen=96)); put('1', s([(0, T), (220, T, 60), (220, 0)]), wide=290); put('2', s([(20, T), (R, T, 120), (R, M, 120), (L, M, 120), (L, B), (W, B)])); put('3', s([(20, T), (R, T, 120), (R, B, 120), (20, B)]), s([(170, M), (R, M)]))
    put('4', s([(L, CAP), (L, M - 60, SM), (W, M - 60)]), s([(R - 40, CAP), (R - 40, 0)])); put('5', s([(W - 20, T), (L, T), (L, M + 20), (R, M + 20, 120), (R, B, 120), (20, B)])); put('6', s([(W - 40, T), (L, T, BIG), (L, B, BIG), (R, B, 120), (R, M + 10, 120), (L, M + 10)])); put('7', s([(0, T), (R, T, 90), (R, M + 80), (C - 40, 0)])); put('8', s([(L, B, 120), (L, T, 120), (R, T, 120), (R, B, 120)], True), s([(L, M), (R, M)])); put('9', s([(40, B), (R, B, BIG), (R, T, BIG), (L, T, 120), (L, M - 10, 120), (R, M - 10)]))
    dot = lambda x, y, r=74: [([(x - r, y - r), (x - r, y + r), (x + r, y + r), (x + r, y - r)], False)]
    put('.', dot(80, 74), wide=160, gap=60); put(',', [([(6, 148), (154, 148), (154, 40), (70, -120), (20, -120), (60, 0), (6, 0)], False)], wide=160, gap=60); put(':', dot(80, 130), dot(80, 480), wide=160, gap=60); put(';', dot(80, 480), [([(6, 200), (154, 200), (154, 90), (70, -70), (20, -70), (60, 52), (6, 52)], False)], wide=160, gap=60)
    put('-', s([(0, M), (330, M)], pen=118), wide=330); put('–', s([(0, M), (470, M)], pen=118), wide=470); put('—', s([(0, M), (760, M)], pen=118), wide=760); put('_', s([(0, -60), (600, -60)], pen=90), wide=600); put('/', s([(20, -60), (400, 760)], pen=110), wide=420, gap=50); put('\\', s([(20, 760), (400, -60)], pen=110), wide=420, gap=50); put('|', s([(50, -80), (50, 780)], pen=90), wide=100)
    put("'", s([(55, CAP), (55, 460)], pen=108), wide=110, gap=70); o['’'], w['’'] = o["'"], w["'"]; put('"', s([(55, CAP), (55, 460)], pen=100), s([(235, CAP), (235, 460)], pen=100), wide=290, gap=70); put('!', s([(80, CAP), (80, 220)]), dot(80, 74, 68), wide=160, gap=70); put('?', s([(10, T), (R - 120, T, 120), (R - 120, M, 120), (C - 80, M, 50), (C - 80, 200)]), dot(C - 80, 70, 68), wide=W - 120)
    put('(', s([(270, 790), (L, 640, 120), (L, 60, 120), (270, -90)], pen=112), wide=270, gap=60); put(')', s([(0, 790), (205, 640, 120), (205, 60, 120), (0, -90)], pen=112), wide=270, gap=60); put('[', s([(260, 750), (L, 750), (L, -50), (260, -50)], pen=108), wide=260, gap=60); put(']', s([(0, 750), (195, 750), (195, -50), (0, -50)], pen=108), wide=260, gap=60)
    put('+', s([(0, M), (520, M)], pen=116), s([(260, M - 260), (260, M + 260)], pen=116), wide=520); put('=', s([(0, M + 120), (520, M + 120)], pen=108), s([(0, M - 120), (520, M - 120)], pen=108), wide=520); put('*', *[s([(230 - 200 * math.cos(a), 480 - 200 * math.sin(a)), (230 + 200 * math.cos(a), 480 + 200 * math.sin(a))], pen=84) for a in (math.pi / 2, math.pi / 6, -math.pi / 6)], wide=460)
    put('#', s([(0, 235), (700, 235)], pen=92), s([(0, 465), (700, 465)], pen=92), s([(190, 0), (270, 700)], pen=92), s([(430, 0), (510, 700)], pen=92), wide=700); put('%', s([(90, -10), (690, 710)], pen=96), s([(60, 440, 60), (60, 640, 60), (280, 640, 60), (280, 440, 60)], True, 92), s([(500, 60, 60), (500, 260, 60), (720, 260, 60), (720, 60, 60)], True, 92), wide=780); put('&', s([(W + 30, -10), (190, 480, 60), (190, T, 110), (520, T, 110), (520, 420, 90), (L, 250, 110), (L, B, 120), (520, B, 120), (W, 330)]), wide=W + 30)
    put('<', s([(400, 620), (80, M), (400, 80)], pen=112), wide=420, gap=60); put('>', s([(20, 620), (340, M), (20, 80)], pen=112), wide=420, gap=60); put('·', dot(80, M, 70), wide=160, gap=70); put('…', dot(80, 74), dot(340, 74), dot(600, 74), wide=680); put('×', s([(40, 90), (500, 610)], pen=110), s([(40, 610), (500, 90)], pen=110), wide=540); put('$', s([(W - 30, T), (L, T, 120), (L, M, 120), (R, M, 120), (R, B, 120), (30, B)]), s([(C, -90), (C, 790)], pen=90)); put('@', s([(L, B, BIG), (L, T, BIG), (R, T, BIG), (R, B, BIG)], True), dot(C, M, 110))
    return o, w


def chrome(out):
    o, w = letters(); names = {c: 'c%04x' % ord(c) for c in o}; g = {names[c]: p for c, p in o.items()}; adv = {names[c]: v for c, v in w.items()}; left = 48
    for k, p in g.items(): g[k] = [([(x + left * adv[k] / (W + 96), y) for x, y in q], h) for q, h in p]
    g['space'] = []; adv['space'] = 330; cmap = {ord(c): n for c, n in names.items()}; cmap.update({ord(c.lower()): names[c] for c in names if c.isalpha()}); cmap[32] = cmap[160] = 'space'; write(out + 'chrome.ttf', 'Chimera Chrome', g, cmap, adv)


# ================================================================ segment: seven bars for figures, fourteen for letters, leaning a little
def segment(out):
    SW, SH, t, gap, lean = 480, 700, 88, 9, .10; x0, x1, xm, y0, y1, ym = t / 2, SW - t / 2, SW / 2, t / 2, SH - t / 2, SH / 2
    def bar(a, b, th=t):
        dx, dy = b[0] - a[0], b[1] - a[1]; k = math.hypot(dx, dy); ux, uy = dx / k, dy / k; a, b = (a[0] + ux * gap, a[1] + uy * gap), (b[0] - ux * gap, b[1] - uy * gap); h = th / 2; nx, ny = -uy * h, ux * h
        return [a, (a[0] + ux * h + nx, a[1] + uy * h + ny), (b[0] - ux * h + nx, b[1] - uy * h + ny), b, (b[0] - ux * h - nx, b[1] - uy * h - ny), (a[0] + ux * h - nx, a[1] + uy * h - ny)]
    def slash(a, b): dx, dy = b[0] - a[0], b[1] - a[1]; s = 1 if dy > 0 else -1; return [(a[0], a[1]), (a[0] + 34, a[1]), (b[0], b[1] - s * 74), (b[0], b[1]), (b[0] - 34, b[1]), (a[0], a[1] + s * 74)]
    S = {'a': bar((x0, y1), (x1, y1)), 'b': bar((x1, ym), (x1, y1)), 'c': bar((x1, y0), (x1, ym)), 'd': bar((x0, y0), (x1, y0)), 'e': bar((x0, y0), (x0, ym)), 'f': bar((x0, ym), (x0, y1)), 'g': bar((x0, ym), (xm, ym)), 'h': bar((xm, ym), (x1, ym)), 'G': bar((x0, ym), (x1, ym)),
         'i': bar((xm, ym + t * .3), (xm, y1 - t * .3), 78), 'l': bar((xm, y0 + t * .3), (xm, ym - t * .3), 78), 'j': slash((x0 + t * .62, y1 - t * .62), (xm - 46, ym + 56)), 'k': slash((xm + 46, ym + 56), (x1 - t * .62, y1 - t * .62)), 'm': slash((x0 + t * .62, y0 + t * .62), (xm - 46, ym - 56)), 'n': slash((xm + 46, ym - 56), (x1 - t * .62, y0 + t * .62))}
    ON = {'0': 'abcdef', '1': 'bc', '2': 'abGed', '3': 'abGcd', '4': 'fGbc', '5': 'afGcd', '6': 'afGecd', '7': 'abc', '8': 'abcdefG', '9': 'abcdfG', '-': 'G', '_': 'd', '=': 'Gd', 'A': 'efabcgh', 'B': 'abcdilh', 'C': 'afed', 'D': 'abcdil', 'E': 'afedg', 'F': 'afeg', 'G': 'afedch', 'H': 'febcgh', 'I': 'adil', 'J': 'bcde', 'K': 'fegkn', 'L': 'fed', 'M': 'efjkbc', 'N': 'efjnbc', 'O': 'abcdef', 'P': 'efabgh', 'Q': 'abcdefn', 'R': 'efabghn', 'S': 'afghcd', 'T': 'ail', 'U': 'fedcb', 'V': 'femk', 'W': 'femnbc', 'X': 'jkmn', 'Y': 'jkl', 'Z': 'akmd', '+': 'ghil', '*': 'ghijklmn', '/': 'km', '\\': 'jn', '%': 'fkmc', '#': 'bcghild', '<': 'kn', '>': 'jm', "'": 'k', '∞': 'abcdefgh'}
    skew = lambda p: [(x + y * lean, y) for x, y in p]; g, adv, cmap = {}, {}, {}; A = round(SW + 130)
    def add(n, polys, code, w=A): g[n] = [([(x + 30, y) for x, y in skew(p)], False) for p in polys]; adv[n] = w; cmap[code] = n
    for ch, on in ON.items(): add('s%04x' % ord(ch), [S[k] for k in on], ord(ch)); (cmap.__setitem__(ord(ch.lower()), 's%04x' % ord(ch)) if ch.isalpha() else None)
    sq = lambda x, y, r=48: [(x - r, y - r), (x - r, y + r), (x + r, y + r), (x + r, y - r)]
    add('dot', [sq(50, 48)], ord('.'), 150); add('comma', [[(2, 96), (98, 96), (98, 0), (40, -90), (6, -90), (26, 0), (2, 0)]], ord(','), 150); add('colon', [sq(60, 200), sq(60, 500)], ord(':'), 210); add('all7', [S[k] for k in 'abcdefG'], 0xE000); add('all14', [S[k] for k in 'abcdefghijklmn'], 0xE001); add('space', [], 32); write(out + 'segment.ttf', 'Chimera Segment', g, cmap, adv)


# ================================================================ dots: five columns of seven, the lowest bit on top
DOTS = '''  0000000000 !00005F0000 "0007000700 #147F147F14 $242A7F2A12 %2313086462 &3649562050 '0000070000 (001C224100 )0041221C00 *2A1C7F1C2A +08083E0808 ,0050300000 -0808080808 .0060600000 /2010080402
03E5149453E 100427F4000 24261514946 32241494936 41814127F10 52745454539 63C4A494930 70171090503 83649494936 9064949291E :0036360000 ;0056360000 <0814224100 =1414141414 >0041221408 ?0201510906 @3249794E3E
A7E0909097E B7F49494936 C3E41414122 D7F4141413E E7F49494941 F7F09090901 G3E4149497A H7F0808087F I00417F4100 J2040413F01 K7F08142241 L7F40404040 M7F020C027F N7F0408107F O3E4141413E P7F09090906 Q3E4151215E R7F09192946 S4649494931 T01017F0101 U3F4040403F V1F2040201F W3F4038403F X6314081463 Y0708700807 Z6151494543
[007F414100 \\0204081020 ]0041417F00 ^0402010204 _4040404040 `0001020000 a2054545478 b7F48444438 c3844444420 d384444487F e3854545418 f087E090102 g0C5252523E h7F08040478 i00447D4000 j2040443D00 k7F10284400 l00417F4000 m7C04180478 n7C08040478 o3844444438 p7C14141408 q081414187C r7C08040408 s4854545420 t043F444020 u3C4040207C v1C2040201C w3C4030403C x4428102844 y0C5050503C z4464544C44 {0008364100 |00007F0000 }0041360800 ~0804080810
–0808080808 …4000400040 ·0000080000 →08082A1C08 ←081C2A0808 ↑04027F0204 ↓10207F2010 ’0000070000 ∞1C221C221C ♭7F48503000 ♯147F147F14 ×2214081422 °0006090906'''


def dots(out):
    P, R, g, adv, cmap = 118, 48, {}, {}, {}; import re
    def cell(c, r): x, y = 40 + c * P + P / 2, (6 - r) * 100 + 50; k = 43; q = 12; return [(x - k + q, y - k), (x - k, y - k + q), (x - k, y + k - q), (x - k + q, y + k), (x + k - q, y + k), (x + k, y + k - q), (x + k, y - k + q), (x + k - q, y - k)]
    for m in re.finditer(r'(.)([0-9A-F]{10})(?= |\n|$)', DOTS): ch, b = m.group(1), bytes.fromhex(m.group(2)); n = 'd%04x' % ord(ch); g[n] = [(cell(c, r), False) for c in range(5) for r in range(7) if b[c] >> r & 1]; adv[n] = 6 * P; cmap[ord(ch)] = n
    g['all'] = [(cell(c, r), False) for c in range(5) for r in range(7)]; adv['all'] = 6 * P; cmap[0xE000] = 'all'; write(out + 'dots.ttf', 'Chimera Dots', g, cmap, adv)


if __name__ == '__main__':
    out = sys.argv[1].rstrip('/') + '/'; chrome(out); segment(out); dots(out)
    if len(sys.argv) > 2:
        from PIL import Image, ImageDraw, ImageFont
        im = Image.new('RGB', (1500, 620), (10, 13, 17)); d = ImageDraw.Draw(im); F = lambda n, s: ImageFont.truetype(out + n + '.ttf', s); ice, gh = (147, 212, 238), (20, 34, 42)
        for i, t in enumerate(['CHIMERA BEHEMOTH BASILISK', 'ABCDEFGHIJKLMNOPQRS', 'TUVWXYZ 0123456789', "& ! ? . , : ; - + = # % / ( ) [ ] < > ' * @ $"]): d.text((20, 14 + i * 66), t, font=F('chrome', 52), fill=(215, 222, 230))
        d.text((20, 300), '\ue000' * 3 + ' ' + '\ue000' + ' ' + '\ue000', font=F('segment', 80), fill=gh); d.text((20, 300), '024 3 1', font=F('segment', 80), fill=ice); d.text((520, 300), '\ue001' * 12, font=F('segment', 60), fill=gh); d.text((520, 300), 'HOLLOW 174.5', font=F('segment', 60), fill=ice); d.text((520, 376), 'ABCDEFGHIJKLMNOPQRSTUVWXYZ', font=F('segment', 34), fill=ice)
        for i, t in enumerate(['The quick brown fox jumps over 174.35 BPM & 12% swing?', 'PRESET: "Brown Note" (2008) -> bar 24.3.2 … ∞ ♯ ♭', 'abcdefghijklmnopqrstuvwxyz !"#$%&\'()*+,-./:;<=>?@[]^_{|}~']): d.text((20, 440 + i * 46), '\ue000' * len(t), font=F('dots', 30), fill=(16, 24, 30)); d.text((20, 440 + i * 46), t, font=F('dots', 30), fill=ice)
        im.save(sys.argv[2])
