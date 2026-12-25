# The hardware of the new pages: rubber pads and the steel they sit in, the wide tuner, the old monitor, the columns of light, valves, lit keys, the big fader,
# cream side plates, dirty screens, the snake that bites its own tail, and hoses. Photographed like everything in iron.py.
#   /Applications/Blender.app/Contents/MacOS/Blender -b --factory-startup -P art/irons.py -- OUTDIR pad grid ...
# `zsh art/make.sh` renders them with everything else and packs them into web/art (names there begin with ir_). web/js/irons.js puts them on the page.
# What glows is photographed a second time with everything else dark, in grey: name_lit. pack.py gives it its colour, so one picture makes red, amber and white heat.
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from bank import *
GREY = lambda v: (v, v, v)
import iron as _iron
def floor_(size, z=0, make=_iron.catcher): o = make(size, z); o.visible_glossy = False; return o          # the floor that catches the shadows is white, and steep metal would mirror it as a grey band: here it is not to be seen in anything
_iron.catcher = floor_


def shine_(m, power, out, name, w, h, px=3, cx=0, cy=0, samples=96, soft=()): plain(); only((m, power), *soft); shot(out, name + '_lit', w, h, px, cx, cy, samples, normals=False, shade=False)          # the light of a thing alone
def behind(power=1.0, R=170): lamp((-.35 * R, 3.1 * R, .50 * R), .9 * R, 300000 * power * (R / 100) ** 2, COLD)          # one more light, low behind everything: a cold line along every upper edge
def film(): v = bpy.context.scene.view_settings; v.view_transform = 'AgX'; v.look = 'AgX - Very High Contrast'          # and back to how a camera sees


# ================================================================== a pad of black rubber, 96 by 96, twelve round it for the shadow. What is higher is pushed up the page, so that its front can be seen from above
def facing(T): q = T.n.new('ShaderNodeSeparateXYZ'); T.t.links.new(T.geo.outputs['Normal'], q.inputs[0]); return X(T.t, q.outputs[1])          # 1 where something faces up the page, towards the cold light, and -1 where it faces down
def gum(name, W, H, top, v=.0074, seed=0.0, cy=0.0, worn=1.0):          # nearly black and flat, bare and bright only along the edge that faces the light. Its own light comes from a lamp under its middle: hot there, red round it, dark towards its edges, brighter once more where the rubber is thin
    m = bpy.data.materials.new(name); T = Tree(m, None, seed); U = lambda n, k=7.0: (n - .5) * k; big, mid, fine, dust = U(T.noise(.016, 3, .5, seed=1)), U(T.noise(.060, 7, .60, seed=2)), U(T.noise(.33, 6, .66, seed=3)), U(T.noise(1.7, 3, .7, seed=4))
    e, c, ny = T.edge(1.7).step(.02, .20), T.cave(6), facing(T); x, y = T.x / (W / 2), (T.y - cy) / (H / 2); far = (x * x * x * x + y * y * y * y) ** .25; hair = None; line = (ny.step(.22, .62) * (T.z / top).step(.35, .75))          # line: the edge at its back
    for i, (tn, p, q) in enumerate(((.35, .020, 1.3), (-.8, .024, 1.6), (1.25, .022, 1.4))): r = (1 - (T.noise(p, 3, .5, sy=q, turn=tn, seed=10 + i, dist=.2) * 2 - 1).abs()) ** 70; r = r * (U(T.noise(.035, 4, .55, seed=20 + i)) + mid * .3).step(.45, 1.0); hair = r if hair is None else hair.hi(r)
    speck = T.cells(.62, seed=8).step(.17, .07) * (T.noise(.05, 4, .6, seed=9) + mid * .06).step(.50, .66); chip = (T.cells(.30, seed=6).step(.30, .12) * (T.noise(.11, 5, .7, seed=7) + fine * .10 + e * .05).step(.63, .69)); film_ = ((far - .62) * 1.3 + mid * .34 + fine * .22 + c * 1.1).step(.45, 1.45)          # speck: grains of dust. film: dirt that nobody wipes off, at the rim
    col = T.mix((mid * .30 + dust * .22 + .5).sat(), GREY(v * .45), GREY(v * 1.7)); col = T.mix(film_ * .55 * worn, col, (.036, .034, .031)); col = T.mix((speck * .75 * worn).sat(), col, (.13, .13, .125)); col = T.mix((hair * .50 * worn).sat(), col, (.11, .11, .11)); col = T.mix((e * (.42 + fine * .40) * worn).sat() * .55, col, (.075, .078, .080)); col = T.mix((line * (.86 + fine * .22 + mid * .16)).sat(), col, (.36, .38, .39)); col = T.mix((chip * .85 * worn).sat(), col, (.20, .18, .15))
    ro = .66 + mid * .05 + dust * .07 + film_ * .10 - e * .16 - hair * .10 - line * .28; h = dust * .050 + fine * .040 + mid * .03 - hair * .10 - chip * .30
    up = ((T.z - top * .42) / (top * .50)).sat(); cx, cy_ = x / .92 + big * .07, (y + .08) / .86 + mid * .03; core = (1 - (cx * cx + cy_ * cy_) ** .5).sat(); core = core * core * (3 - 2 * core); soot = ((far - .50) * 1.1 + mid * .42 + big * .16 + fine * .12).step(.30, 1.15)          # soot: what darkens its light in the corners and in a few spots
    g = (.42 - far * .12 + core * .54) * (1 - soot * .55) * (1 + mid * .16 + fine * .11 + dust * .05) * (1 - hair * .55) * (1 - speck * .45) * (1 - chip * .75) * (up * .84 + .16) + e * up * .20; lp = T.n.new('ShaderNodeCombineColor'); [put_in(T.t, g.sat(), lp.inputs[i]) for i in range(3)]
    T.into(Base_Color=col, Metallic=0.0, Roughness=ro.hi(.20).lo(1.0), Normal=T.bump(h, 1.0, 1.0), Emission_Strength=0.0); T.t.links.new(lp.outputs[0], T.n['Principled BSDF'].inputs['Emission Color']); return m


def pillow(W, H, R, top, push, dish=.8, soft=4.2, back=1.7):      # how high a pad is at every place, and how far up the page that is. back: how much of the edge behind can still be seen over the top
    far = top * push + back; Hv = H - far + soft; edge_ = H / 2 - far
    def z(x, y):
        v = np.where(y > edge_, edge_ + (y - edge_) * soft / far, y) + (H - Hv) / 2; dx, dy = np.abs(x) - (W / 2 - R), np.abs(v) - (Hv / 2 - R); d = R - np.hypot(np.maximum(dx, 0), np.maximum(dy, 0)) - np.minimum(np.maximum(dx, dy), 0); t = np.clip(d / soft, 0, 1); side = np.where(d > 0, .16 + .84 * (1 - (1 - t) ** 2.4) ** .8, 0); u, w = np.clip(1 - np.abs(x) / (W / 2 - 3), 0, 1), np.clip(1 - np.abs(v) / (Hv / 2 - 3), 0, 1)
        q = top * side + dish * (np.minimum(1, u * 2.2) * np.minimum(1, w * 2.2)) ** .8 * (t >= 1); return q, y + np.maximum(q, 0) * push
    return z


def pad(out):                                                    # two of them, so that sixteen in a row are not all worn alike; and pressed in
    W, H = 96.0, 96.0
    for name, top, push, seed in (('pad', 12.0, .42, 0), ('pad_b', 12.0, .42, 5.7), ('pad_dn', 5.5, .30, 2.3)):
        night(1.35, .60, 1.7, fill=1.0); behind(4.2); f = top * push; m = gum('gum', W, H - f, top, cy=f / 2, seed=seed); o = field('pad', W + 1, H - f + 1, pillow(W, H - f, 4.6, top, push, dish=.35, soft=2.6, back=2.2), m, (330, 330)); o.location = (0, -f / 2, 0); shot(out, name, W + 24, H + 24, 3, samples=128, normals=name != 'pad_dn')
        if name != 'pad_b': shine_(m, 1.0, out, name, W + 24, H + 24)


# ================================================================== the plate the pads sit in: a worn rim with a bright edge and a sunk floor, 220 by 160; and one socket of it, a hole with a lip, 96 by 96
def grid(out):
    night(1.25, .35, 2.0, fill=1.1); behind(1.3, 200); W, H = 220, 160; ir = iron('w', paint=(.046, .048, .049), bare=(.62, .63, .63), wear=1.6, rust=.74, scratch=1.0, reach=1.9, stain=.8); fl = iron('f', paint=(.020, .021, .022), bare=(.30, .31, .31), wear=.7, rust=.42, scratch=.9, reach=1.2, dirt=.9)
    slab('rim', outline(W, H, 6, 8), [(0, 0), (0, 2.6), (.45, 3.5), (1.1, 3.9), (1.9, 3.6), (2.3, 2.9), (6.4, 2.9), (6.9, 2.5), (7.3, 1.0)], ir, cap=False, smooth=False); slab('floor', outline(W - 13, H - 13, 3, 5), [(0, 0), (0, 1.1)], fl, smooth=False); ch = chrome('c', v=.50, rough=.18, dirt=.8, rust=.18, beaten=.3)
    for sx in (-1, 1):
        for sy in (-1, 1): screw_(sx * (W / 2 - 7.6), sy * (H / 2 - 7.6), 2.2, 2.5, ch, sx * 40 + sy * 21)
    shot(out, 'tray', W + 24, H + 24, 3)
    night(1.35, .35, 1.6, fill=1.1); behind(1.6, 160); W = H = 96; ir = iron('w', paint=(.034, .036, .037), bare=(.64, .65, .65), wear=1.6, rust=.60, scratch=.8, reach=1.2); slab('lip', outline(W, H, 6.5, 8), [(0, .2), (.2, 1.4), (.6, 2.0), (1.2, 2.1), (1.7, 1.7), (2.1, .6), (2.2, .1)], ir, cap=False, smooth=False); slab('well', outline(W - 3.6, H - 3.6, 5, 6), [(0, 0), (0, .2)], pit(), smooth=False); shot(out, 'sock', W + 16, H + 16, 3, floor=0)


# ================================================================== a key with a light in it: a thick block of smoked glass in a steel frame, 96 by 40. Its edges carry the light, its face is worn and greasy
def smoked(name, W, H, top, cy=0.0, seed=0.0):
    m = bpy.data.materials.new(name); T = Tree(m, None, seed); U = lambda n, k=7.0: (n - .5) * k; big, mid, fine, dust = U(T.noise(.022, 3, .5, seed=1)), U(T.noise(.080, 7, .60, seed=2)), U(T.noise(.40, 6, .66, seed=3)), U(T.noise(1.9, 3, .7, seed=4)); e, c = T.edge(2.2).step(.02, .20), T.cave(5)
    dx, dy = (T.x.abs() - (W / 2 - 9)).hi(0) / 9, ((T.y - cy).abs() - (H / 2 - 9)).hi(0) / 9; far = ((dx * dx + dy * dy) ** .5).sat(); hair = None
    for i, (tn, p, q) in enumerate(((.22, .016, 1.2), (-.5, .019, 1.5), (1.35, .020, 1.3))): r = (1 - (T.noise(p, 3, .5, sy=q, turn=tn, seed=10 + i, dist=.2) * 2 - 1).abs()) ** 64; r = r * (U(T.noise(.035, 4, .55, seed=20 + i)) + mid * .3).step(.50, 1.05); hair = r if hair is None else hair.hi(r)
    grime = (far * .75 + mid * .40 + fine * .20 + big * .25 + c * .8).step(.30, 1.20); chip = (T.cells(.36, seed=6).step(.28, .10) * (T.noise(.12, 5, .7, seed=7) + fine * .1 + e * .10).step(.62, .68))
    col = T.mix((mid * .3 + .5).sat(), (.0050, .0034, .0034), (.0135, .0088, .0084)); col = T.mix(grime * .60, col, (.050, .044, .040)); col = T.mix((hair * .46).sat(), col, (.15, .14, .14)); col = T.mix((e * (.45 + fine * .4)).sat() * .8, col, (.13, .125, .125)); col = T.mix((chip * .9).sat(), col, (.21, .19, .17)); ro = .22 + grime * .30 + mid * .04 + dust * .03 + hair * .12
    up = ((T.z - top * .30) / (top * .5)).sat(); lip = (1 - (T.z / top - .90).abs() / .085).sat(); cx, cy_ = T.x / (W * .46), (T.y - cy + H * .07) / (H * .56); core = (1 - (cx * cx + cy_ * cy_) ** .5).sat(); core = core * core * (3 - 2 * core); moat = far.step(.02, .40) * (1 - far.step(.45, .95))          # a lamp under its middle, light caught in its edge, and a darker line between the two
    g = (.34 + core * .46 - moat * .07 + e * .10 + lip * .30) * (1 - grime * .50) * (1 + mid * .13 + fine * .09 + dust * .05 + big * .08) * (1 - hair * .48) * (1 - chip * .8) * (up * .82 + .18); lp = T.n.new('ShaderNodeCombineColor'); [put_in(T.t, g.sat(), lp.inputs[i]) for i in range(3)]
    T.into(Base_Color=col, Metallic=0.0, Roughness=ro.hi(.10).lo(1.0), Normal=T.bump(dust * .012 + fine * .018 - hair * .08 - chip * .3 + mid * .02, 1.0, 1.0), Emission_Strength=0.0, Coat_Weight=.35, Coat_Roughness=.10); T.t.links.new(lp.outputs[0], T.n['Principled BSDF'].inputs['Emission Color']); return m


def block(out):
    W, H = 96.0, 40.0; w, h = W - 5.6, H - 5.6
    for name, top, push in (('block', 10.0, .30), ('block_dn', 5.4, .22)):
        night(1.30, .55, 1.4, fill=1.2); behind(2.6, 140); st = iron('w', paint=(.052, .055, .056), bare=(.58, .59, .59), wear=1.3, rust=.50, scratch=.8, reach=1.1, dirt=.9); slab('rim', outline(W, H, 6.4, 9), [(0, 0), (0, 2.3), (.35, 3.1), (.9, 3.4), (1.5, 3.2), (2.0, 2.2), (2.2, .2)], st, cap=False, smooth=False); slab('well', outline(W - 4, H - 4, 5, 7), [(0, .05), (0, .2)], pit(), smooth=False)
        f = top * push; m = smoked('m', w, h - f, top, cy=f / 2); o = field('key', w + 1, h - f + 1, pillow(w, h - f, 4.6, top, push, dish=-.5, soft=3.0, back=1.3), m, (420, 180)); o.location = (0, -f / 2, 0); shot(out, name, W + 20, H + 20, 4, samples=128, normals=name == 'block'); shine_(m, 1.0, out, name, W + 20, H + 20, 4)


# ================================================================== the big fader: a cap of chrome with both its ends raised and a hot line across its waist, 40 by 66; and what it runs in, two steel rails with a toothed rack between them and claws at their ends. Standing and lying, because light falls from above on both
def capz(W, H):
    def z(x, y):
        ax, ay = np.abs(x), np.abs(y); u = np.clip((ay - 11.4) / 11.0, 0, 1); q = 9.6 + 7.4 * (u * u * (3 - 2 * u)) ** 1.15; o = np.clip((ay - 23.4) / (H / 2 - 23.4), 0, 1); q = q - 8.0 * o ** 1.35; mid = ay < 12.0; rib = np.abs(np.mod(ay + .55, 3.05) / 3.05 - .5) * 2; q = np.where(mid & (ax < W / 2 - 3.4), q - 1.8 * np.clip((rib - .50) / .34, 0, 1), q)
        q = np.where((ay < 1.55) & (ax < W / 2 - 3.0), 7.6, q); side = 6.6 + (W / 2 - ax) * .92; q = -np.logaddexp(-q * 2.2, -side * 2.2) / 2.2; cor = 6.4 + (W / 2 + H / 2 - 5.2 - ax - ay) * 1.15; q = -np.logaddexp(-q * 1.6, -cor * 1.6) / 1.6; d = np.minimum(np.minimum(W / 2 - ax, H / 2 - ay), (W / 2 + H / 2 - 4.4 - ax - ay) * .7); t = np.clip(d / 1.5, 0, 1); return np.where(d > 0, q * (.35 + .65 * (1 - (1 - t) ** 2) ** .5), 0), y
    return z


def fader(out):
    W, H = 40.0, 66.0
    for name, lying in (('fader', 0), ('fader_h', 1)):
        night(1.0, .22, 1.25, fill=1.1); behind(1.0, 125); ch = chrome('c', v=.42, rough=.20, dirt=.95, rust=.16, beaten=.20, pits=.6); l = lit('l', (1, 1, 1), 0); o = field('cap', W + 1, H + 1, capz(W, H), ch, (250, 412)); s_ = slab('line', outline(W - 6.4, 2.6, .5), [(0, 7.6), (0, 8.8), (.4, 9.1)], l, smooth=False)
        if lying: o.rotation_euler = s_.rotation_euler = (0, 0, math.pi / 2)
        w, h = (H + 26, W + 26) if lying else (W + 26, H + 26); shot(out, name, w, h, 4, normals=False, samples=128); shine_(l, 1.6, out, name, w, h, 4)


def slot_(out):
    for name, lying in (('slot', 0), ('slot_h', 1)):
        night(1.25, .45, 1.5, fill=1.15, side=3.2); behind(1.3, 150); L, N = 150, 76.0; st = iron('rail', N=N, paint=(.125, .131, .131), bare=(.74, .75, .75), rough=.30, wear=1.7, rust=.38, scratch=1.3, reach=1.7, dirt=.85, spots=.25, stain=.55, seed=4.0); ch = chrome('c', v=.56, rough=.13, dirt=.8, rust=.12, beaten=.3); tn = chrome('t', v=.40, rough=.24, dirt=.9, rust=.2, beaten=.1); T_ = []          # the 76 points in its middle repeat
        for s in (-1, 1): T_.append(slab('rail', outline(6.0, L - 14, .8, 4, cx=s * 6.6), [(0, 0), (0, 2.5), (.4, 3.1), (1.0, 3.3), (2.0, 3.3), (2.35, 2.5)], st, smooth=False)); T_.append(slab('lip', outline(1.3, L - 16, .3, 3, cx=s * 3.1), [(0, 0), (0, 1.3), (.3, 1.6)], st, smooth=False))
        T_.append(slab('slit', outline(5.2, L - 15, 1.2, 4), [(0, .1), (0, .35)], pit(), smooth=False)); I = Iron(1.7); T_ += [slab('tooth', outline(1.7, 1.6, .25, 2, cx=1.55, cy=j * 3.8), [(0, .3), (0, 1.1), (.3, 1.45)], tn, smooth=False) for j in range(-17, 18)]          # the rack the cap runs on
        for e in (-1, 1):
            y = e * (L / 2 - 7.5); I.worm([(-13.5, y - e * 1.4, 3.2), (-7, y + e * 1.0, 6.0), (0, y + e * 2.6, 7.2), (7, y + e * 1.0, 6.0), (13.5, y - e * 1.4, 3.2)], [.5, 2.7, 3.5, 2.7, .5], n=34)
            for s in (-1, 1): I.worm([(s * 6, y + e * .6, 5.0), (s * 9.6, y - e * 4, 5.4), (s * 10.4, y - e * 10, 4.2), (s * 8.6, y - e * 16.5, 3.4)], [2.5, 2.3, 1.5, .15], n=26); I.thorn((s * 7.5, y + e * 1.4, 5), (s * .55, e), 9.5, 2.1, s * e * .8, .1); I.thorn((s * 2.5, y + e * 2.6, 6), (s * .25, e), 6.5, 1.6, -s * e * .4, .25)
        T_.append(carved('claws', I, (-19, -L / 2 - 8, -1), (19, L / 2 + 8, 13), ch, .22, least=20))
        if lying:
            for o in T_: o.rotation_euler = (0, 0, math.pi / 2)
        w, h = (L + 26, 46) if lying else (46, L + 26); shot(out, name, w, h, 4)


# ================================================================== a tall column of light: the channel it stands in, and in front of it the glass and what holds it at both ends. The light itself, 14 wide and 110 long here, is drawn by the page between the two
def column(out):
    LL, C_ = 110.0, 17.0; night(1.2, .40, 1.5, fill=1.15); behind(1.4, 150); st = iron('w', paint=(.058, .061, .062), bare=(.56, .57, .57), wear=1.25, rust=.50, scratch=.9, reach=1.1, dirt=.85); L = LL + 2 * C_
    slab('rim', cutr(23.0, L + 4, 3.4), [(0, 0), (0, 2.8), (.4, 3.7), (.9, 4.0), (1.7, 3.8), (2.4, 2.5), (3.0, .5)], st, cap=False, smooth=False); slab('floor', outline(18.4, L - 1, 1.2, 4), [(0, .1), (0, .3)], pit(), smooth=False); shot(out, 'col', 40, L + 26, 4)
    night(1.2, .40, 1.5, fill=1.15); behind(1.4, 150); ch = chrome('c', v=.54, rough=.14, dirt=.9, rust=.16, beaten=.28); st = iron('cap', paint=(.090, .094, .094), bare=(.60, .61, .61), rough=.34, wear=1.1, rust=.50, scratch=1.0, reach=1.3, dirt=.8); Z = 3.0; I = Iron(1.1)
    for e in (-1, 1):
        y = e * (LL / 2 + C_ / 2 + .6); slab('block', cutr(18.6, C_ - 1.6, 2.6, 0, y), [(0, 0), (0, 7.4), (.5, 8.6), (1.3, 9.4), (2.4, 9.7)], st, smooth=False); screw_(0, y + e * 1.4, 9.6, 3.6, ch, 25 + e * 48)
        along_y(lathe('ring', [(7.0, -1.9), (9.0, -1.8), (9.5, -1.0), (9.5, 1.0), (9.0, 1.8), (7.0, 1.9)], ch, 96, cap=False), e * (LL / 2 + .4), Z)
        for sx in (-1, 1): I.worm([(sx * 9.4, e * (LL / 2 + 5), 6.0), (sx * 9.2, e * (LL / 2 - 1.5), 8.2), (sx * 7.6, e * (LL / 2 - 8), 8.6), (sx * 6.7, e * (LL / 2 - 14), 7.8)], [1.7, 1.7, 1.05, .12], n=26); I.thorn((sx * 9.0, e * (LL / 2 + .5), 7), (sx, e * -.25), 6.0, 1.5, sx * e * .5, .1)
        I.worm([(0, e * (LL / 2 + 1.5), 11.6), (0, e * (LL / 2 - 3.5), 12.0), (0, e * (LL / 2 - 9.5), 11.0)], [1.5, 1.1, .12], n=20)
    carved('claws', I, (-18, -LL / 2 - 9, 0), (18, LL / 2 + 9, 15), ch, .2, least=20); g_ = along_y(lathe('glass', [(7.6, -LL / 2), (7.6, LL / 2)], glass_('g', (.97, .98, .98), .055, 1.34, .012), 128, cap=False), 0, Z); g_.visible_shadow = False; shot(out, 'col_f', 40, L + 26, 4, shade=False)


# ================================================================== glass with the dirt of years on it: clear in the middle, frosted where nobody wipes, a few hairs and cracks. frame: (w, h) of what is round it. What is behind it is seen through it
def dusty(name, frame, N=None, seed=0.0, much=1.0, reach=16.0, cy=0.0, cracks=.0, sheen=.012, tint=(.50, .51, .50), near=None):
    m = bpy.data.materials.new(name); T = Tree(m, N, seed); U = lambda n, k=7.0: (n - .5) * k; big, mid, fine, dust = U(T.noise(.011, 3, .5, seed=1)), U(T.noise(.045, 8, .64, seed=2)), U(T.noise(.26, 7, .68, seed=3)), U(T.noise(1.5, 4, .72, seed=4)); W, H = frame
    dx, dy = (W / 2 - T.x.abs()).hi(0), (H / 2 - (T.y - cy).abs()).hi(0); d = dy if near == 'y' else dx.lo(dy); cor = (dx * dx + dy * dy) ** .5; rim = (1 - d / reach).sat() ** 1.7; corner = (1 - cor / (reach * 2.6)).sat() ** 1.4 if near != 'y' else rim * 0
    hair = None
    for i, (tn, p, q) in enumerate(((.30, .010, .9), (-.7, .012, 1.1), (1.2, .013, 1.0))): r = (1 - (T.noise(p, 3, .5, sy=q, turn=tn, seed=10 + i, dist=.25) * 2 - 1).abs()) ** 90; r = r * (U(T.noise(.024, 4, .55, seed=20 + i)) + mid * .3).step(.55, 1.05); hair = r if hair is None else hair.hi(r)
    frost = (rim * .95 + corner * 1.15 + mid * .52 + fine * .34 + dust * .13 + big * .30).step(.62, 1.55) * .62; haze = (mid * .5 + big * .55 + rim * .8).step(.15, 1.6) * .11; spot = T.cells(.30, seed=6).step(.20, .07) * (T.noise(.07, 5, .7, seed=7) + fine * .1).step(.58, .66); f = (frost + haze + hair * .22 + spot * .45) * much
    if cracks: v = T.cells(.040, seed=31, feature='DISTANCE_TO_EDGE', out=0); f = f.hi((1 - v / .010).sat() * (corner * 1.5 + mid * .2).step(.42, .70) * cracks)
    n, l = T.n, m.node_tree.links; out = [q for q in n if q.type == 'OUTPUT_MATERIAL'][0]; tr, gl, fr, ad, m1, m2 = (n.new('ShaderNode' + k) for k in ('BsdfTransparent', 'BsdfGlossy', 'Fresnel', 'Math', 'MixShader', 'MixShader')); fr.inputs['IOR'].default_value = 1.38; ad.operation = 'ADD'; ad.use_clamp = True; ad.inputs[1].default_value = sheen; gl.inputs['Roughness'].default_value = .10
    T.into(Base_Color=T.mix((fine * .3 + .5).sat(), tuple(v * .55 for v in tint), tint), Roughness=.85, Metallic=0.0); l.new(fr.outputs[0], ad.inputs[0]); l.new(ad.outputs[0], m1.inputs[0]); l.new(tr.outputs[0], m1.inputs[1]); l.new(gl.outputs[0], m1.inputs[2]); put_in(T.t, f.sat(), m2.inputs[0]); l.new(m1.outputs[0], m2.inputs[1]); l.new(n['Principled BSDF'].outputs[0], m2.inputs[2]); l.new(m2.outputs[0], out.inputs['Surface']); return m


# ================================================================== the tuner: a long glass scale lit from behind. 424 by 68; the 256 points in its middle repeat, so it can be as long as it likes. tun: the housing. tun_lit: the light behind the glass, with the dirt that runs down it. tun_f: the glass and what grips it
def tuner(out):
    P, W, H = 256.0, 424.0, 68.0; GW, GH = 380.0, 50.0; far = 5.0
    night(1.15, .30, far, fill=1.1); behind(1.0, 450); ir = iron('w', N=P, paint=(.062, .065, .066), bare=(.55, .56, .56), wear=1.2, rust=.60, scratch=1.0, reach=2.0, dirt=.85); bl = iron('b', N=P, paint=(.018, .019, .020), bare=(.40, .41, .41), wear=.9, rust=.34, scratch=.8, reach=1.3)
    slab('rim', outline(W, H, 9, 12), [(0, 0), (0, 3.4), (.5, 4.7), (1.3, 5.2), (2.3, 4.9), (3.1, 3.6), (5.6, 3.4), (6.3, 2.4), (6.6, .9)], ir, cap=False, smooth=False); slab('bed', outline(W - 12.4, H - 12.4, 3.5, 6), [(0, 0), (0, 1.0)], bl, smooth=False); slab('seal', outline(GW + 5, GH + 5, 4.5, 8), [(0, .9), (0, 2.3), (.5, 2.9), (1.4, 2.9), (2.0, 2.2), (2.3, 1.1)], mat('gum', (.0075, .0075, .0078), 0, .45, grain=.12, scale=1.6), cap=False); slab('hole', outline(GW, GH, 2.4, 5), [(0, 1.0), (0, 1.15)], pit(), smooth=False); ch = chrome('c', v=.52, rough=.15, dirt=.85, rust=.16, beaten=.3)
    for sx in (-1, 1):
        x = sx * (GW / 2 + 10.0); slab('block', cutr(12.0, H - 21, 2.6, x, 0), [(0, .8), (0, 4.4), (.5, 5.5), (1.4, 6.0)], ir, smooth=False)
        for sy in (-1, 1): screw_(x, sy * 15.5, 5.8, 2.9, ch, sx * 30 + sy * 25)
    shot(out, 'tun', W + 24, H + 24, 3)
    unlit(); m = bpy.data.materials.new('lamp'); T = Tree(m, P, 3.0); U = lambda n, k=7.0: (n - .5) * k; big, mid, fine, dust = U(T.noise(.012, 3, .5, seed=1)), U(T.noise(.045, 7, .62, seed=2)), U(T.noise(.25, 6, .66, seed=3)), U(T.noise(1.4, 3, .7, seed=4)); dx, dy = (GW / 2 - T.x.abs()).hi(0), (GH / 2 - T.y.abs()).hi(0); d = dx.lo(dy)
    rim = (1 - d / 9.0).sat() ** 2.6; mid_ = (1 - (T.y / 13.0).abs()).sat() ** 1.5; run = U(T.noise(.060, 5, .62, sy=.004, seed=50)); run2 = U(T.noise(.21, 4, .6, sy=.010, seed=51)); top = GH / 2 - T.y; long = (4 + run * 13 + run2 * 6).hi(0); drip = (1 - ((top - long) / 5.0)).sat() * (run * .6 + run2 * .5 + .62).sat(); dirt = (mid * .55 + big * .5 + fine * .22).step(.15, 1.5)
    ex = T.x.abs() - (GW / 2 - 27.0); r = (ex * ex + T.y * T.y) ** .5; disc = (1 - ((r - 11.2).abs() - .55) / .5).sat() * 1.1 + (1 - ((r - 8.7).abs() - .25) / .4).sat() * .8; an = X(T.t, T.n.new('ShaderNodeMath').outputs[0]); q = an.k.node; q.operation = 'ARCTAN2'; put_in(T.t, T.y, q.inputs[0]); put_in(T.t, ex, q.inputs[1]); disc = disc + ((an * 12).sin().abs().step(.90, .97)) * (r.step(7.0, 7.6) * (1 - r.step(8.2, 8.8))) * .7 + (1 - r / 1.6).sat() * .9 + (1 - r / 13).sat() ** 1.2 * .80 + (1 - ((ex.abs() + T.y.abs() * .55) - 3.4).abs() / .5).sat() * .6 * (r.step(8.0, 7.4))
    v = (.150 + rim * .66 + mid_ * .120 + mid * .050 + big * .060 + disc * .52) * (1 - drip * .86) * (1 - dirt * .52) * (1 + fine * .10 + dust * .05); lp = T.n.new('ShaderNodeCombineColor'); [put_in(T.t, v.sat(), lp.inputs[i]) for i in range(3)]; T.into(Base_Color=(0, 0, 0), Emission_Strength=1.0); T.t.links.new(lp.outputs[0], T.n['Principled BSDF'].inputs['Emission Color']); slab('light', outline(GW, GH, 2.4, 5), [(0, 1.0), (0, 1.2)], m, smooth=False); shot(out, 'tun_lit', W + 24, H + 24, 3, samples=48, normals=False, shade=False)
    night(1.15, .30, far, fill=1.1); behind(1.0, 450); ch = chrome('c', v=.56, rough=.13, dirt=.85, rust=.14, beaten=.3)
    for sx in (-1, 1):
        I = Iron(1.3); x = sx * GW / 2; I.worm([(x + sx * 1.6, -GH / 2 - 3, 4.4), (x + sx * 1.6, 0, 5.6), (x + sx * 1.6, GH / 2 + 3, 4.4)], [2.1, 2.3, 2.1], n=30)
        for sy in (-1, 1): I.worm([(x + sx * 7, sy * (GH / 2 - 3), 5.0), (x + sx * 1.0, sy * (GH / 2 - .6), 7.4), (x - sx * 9, sy * (GH / 2 - 1.2), 7.4), (x - sx * 24, sy * (GH / 2 - .2), 5.4)], [2.3, 2.7, 1.8, .15], n=34); I.thorn((x - sx * 2.5, sy * (GH / 2 - 1.0), 6.6), (-sx * .8, -sy), 10.5, 1.9, sx * sy * .7, .1); I.thorn((x + sx * 1.5, sy * (GH / 2 + 1.5), 5.5), (sx * .35, sy), 8.5, 2.0, -sx * sy * .5, .15)
        I.worm([(x + sx * 9, 0, 6.2), (x + sx * 1, 0, 8.4), (x - sx * 6, 0, 8.0), (x - sx * 13.5, 0, 6.0)], [1.8, 2.2, 1.3, .12], n=26); carved('claws', I, (min(x - sx * 27, x + sx * 16), -GH / 2 - 14, 1), (max(x - sx * 27, x + sx * 16), GH / 2 + 14, 13), ch, .24, least=20)
    slab('glass', outline(GW, GH, 2.4, 5), [(0, 3.2), (0, 3.3)], dusty('g', (GW, GH), N=P, much=.90, reach=11.0, seed=2.0, tint=(.155, .150, .145)), smooth=False).visible_shadow = False; shot(out, 'tun_f', W + 24, H + 24, 3, shade=False)


def needle(out):                                                 # what runs along it: two blades of chrome that point at each other, the upper one short, because names stand there. The hot line between them is the page's
    night(1.2, .35, 1.2, fill=1.15); behind(1.2, 120); ch = chrome('c', v=.62, rough=.11, dirt=.6, rust=.06, beaten=.22); I = Iron(1.0)
    for sy, l in ((1, .34), (-1, 1.0)): I.worm([(0, sy * 27, 6), (0, sy * 22, 7.4), (0, sy * (22 - 7 * l), 7.0), (0, sy * (22 - 15 * l), 5.6)], [2.6, 2.9 * (.6 + .4 * l), 1.6, .15], n=30); [I.thorn((sx * 1.6, sy * 22.5, 6.6), (sx, sy * -.35), 6.6 * l, 1.6, sx * sy * .8, .1) for sx in (-1, 1)]
    carved('blades', I, (-11, -31, 0), (11, 31, 12), ch, .16, least=20); shot(out, 'needle', 26, 66, 4, normals=False)


# ================================================================== a valve in a bay of steel: domes of black chrome, a bright collar, glass, a grid of wire and the hot rod in the middle of it. 36 by 144, the 56 in its middle repeat. Once standing and once lying, for the light always comes from above
def front(m):                                                   # glass that mirrors on its near side only: what the far wall of a tube would throw back is left out
    t = m.node_tree; n, l = t.nodes, t.links; mix = [q for q in n if q.type == 'MIX_SHADER'][0]; f = mix.inputs[0].links[0].from_socket; g = n.new('ShaderNodeNewGeometry'); a = n.new('ShaderNodeMath'); a.operation = 'SUBTRACT'; a.inputs[0].default_value = 1; l.new(g.outputs['Backfacing'], a.inputs[1]); b = n.new('ShaderNodeMath'); b.operation = 'MULTIPLY'; l.new(f, b.inputs[0]); l.new(a.outputs[0], b.inputs[1]); l.new(b.outputs[0], mix.inputs[0]); return m


def valve(out):
    P, W, E = 56.0, 36.0, 44.0; L = 2 * E + P; Z, R, G = 10.5, 9.4, L / 2 - 31.0          # the period, how wide, how long an end is; the height of its axis, the glass: how thick and where it ends
    for name, lie in (('vt', False), ('vt_h', True)):
        lay = along_x if lie else along_y; at = (lambda a, b, z: (a, b, z)) if lie else (lambda a, b, z: (b, a, z)); oval = (lambda w, l, r, c=20: outline(l, w, r, c)) if lie else (lambda w, l, r, c=20: outline(w, l, r, c)); w_, h_ = (L, W) if lie else (W, L)
        night(1.25, .45, 6.0, fill=1.2, side=1.0 if lie else 2.6); behind(1.8, 700); st = iron('w', N=P, paint=(.120, .125, .127), bare=(.64, .65, .65), rough=.32, wear=1.5, rust=.44, scratch=.22, reach=1.5, dirt=.8); ch = chrome('c', v=.58, rough=.12, dirt=.75, rust=.18, beaten=.25); bk = chrome('k', v=.20, rough=.13, dirt=.80, rust=.24, beaten=.40, seed=4.0); wi = mat('wire', (.10, .095, .09), 1.0, .34)
        slab('rim', oval(W, L, 18), [(0, 0), (0, 4.2), (.5, 5.8), (1.3, 6.5), (2.3, 6.3), (3.2, 4.8), (4.2, 4.4), (4.9, 3.0), (5.2, .3)], st, cap=False, smooth=False); slab('floor', oval(W - 9, L - 9, 13.5), [(0, .1), (0, .3)], pit(), smooth=False)
        for e in (-1, 1):
            q = lambda u, r: (r, e * u); ring = lambda n, pr, m: lay(lathe(n, [q(u, r) for u, r in (pr if e > 0 else pr[::-1])], m, 128, cap=False), e * G, Z)
            ring('collar', [(-1.6, R + .2), (-1.5, R + 1.2), (-.9, R + 1.7), (3.6, R + 1.7), (4.2, R + 1.2), (4.4, R - .6), (5.6, R - .6), (5.8, R + 1.5), (6.4, R + 2.0), (8.0, R + 2.0), (8.6, R + 1.5), (8.8, R - .4)], ch)
            ring('dome', [(8.6, R - .8), (9.0, R + .7), (9.6, R + 1.2), (12.4, R + 1.2), (12.8, R + .6), (13.3, R + .5), (13.7, R + 1.0)] + [(13.7 + 10.6 * math.sin(t), .4 + (R + .6) * math.cos(t) ** .82) for t in [math.pi / 2 * i / 15 for i in range(16)]], bk)
        tn = 2 * math.pi / (P / 6); I = Iron(.1)
        for hand in (-1, 1): I.worm([at(a, 6.9 * math.cos(hand * tn * a + .6), Z + 6.9 * math.sin(hand * tn * a + .6)) for a in [(i / 240 - .5) * 2 * (G + 1) for i in range(241)]], [.70] * 241, n=620)
        for b in (-7.4, 7.4): I.worm([at(-G - 1, b, Z), at(G + 1, b, Z)], [.62, .62], n=60)
        lo, hi = at(-G - 2, -9, Z - 9), at(G + 2, 9, Z + 9); carved('grid', I, tuple(min(a, b) for a, b in zip(lo, hi)), tuple(max(a, b) for a, b in zip(lo, hi)), wi, .22, least=20)
        rod = bpy.data.materials.new('rod'); T = Tree(rod, P, 5.0); w = T.n.new('ShaderNodeLayerWeight'); w.inputs[0].default_value = .5; v = ((1 - X(T.t, w.outputs['Facing'])).sat() ** 1.4 * .72 + .28) * (1 + (T.noise(.35, 5, .7) - .5) * .5); lp = T.n.new('ShaderNodeCombineColor'); [put_in(T.t, v.sat(), lp.inputs[i]) for i in range(3)]; T.into(Base_Color=(.10, .085, .08), Roughness=.62, Metallic=0.0, Emission_Strength=0.0); T.t.links.new(lp.outputs[0], T.n['Principled BSDF'].inputs['Emission Color']); lay(lathe('rod', [(2.5, -G - 1), (2.5, G + 1)], rod, 64, cap=False), 0, Z)
        gas = bpy.data.materials.new('gas'); T = Tree(gas, P, 7.0); mid, fine = (T.noise(.045, 6, .62, seed=2) - .5) * 7, (T.noise(.30, 5, .66, seed=3) - .5) * 7; b = ((T.y if lie else T.x) / R).abs(); v = ((.075 + (1 - b).sat() ** 2.2 * .58 + b.step(.80, .98) * .13) * (1 - (mid * .5 + fine * .25).step(.1, 1.3) * .45)).sat(); lp = T.n.new('ShaderNodeCombineColor'); [put_in(T.t, v, lp.inputs[i]) for i in range(3)]
        T.into(Base_Color=(.012, .008, .007), Roughness=.5, Metallic=0.0, Emission_Strength=0.0); T.t.links.new(lp.outputs[0], T.n['Principled BSDF'].inputs['Emission Color']); slab('gas', oval(2 * R - 1.2, 2 * G + 2, .4, 2), [(0, Z - 8.2), (0, Z - 8.0)], gas, smooth=False)
        g_ = lay(lathe('glass', [(R, -G - 1), (R, G + 1)], front(glass_('g', (.95, .96, .96), .06, 1.46, .05 if lie else .13)), 160, cap=False), 0, Z); g_.visible_shadow = False; I = Iron(1.0)
        for e in (-1, 1):
            I.thorn(at(e * (L / 2 - 2.0), 0, 5.0), at(e, 0, 0)[:2], 8.6, 1.7, .1, .1); [I.thorn(at(e * (L / 2 - 6.5), sb * 11.5, 5.0), at(e * .8, sb * .75, 0)[:2], 6.4, 1.4, e * sb * (.5 if lie else -.5), .1) for sb in (-1, 1)]
            [I.worm([at(e * (G + 17), sb * 15.2, 2.6), at(e * (G + 9), sb * 14.4, 7.4), at(e * (G + 1.5), sb * 12.0, 11.2), at(e * (G - 6), sb * 9.2, 13.0)], [1.5, 1.7, 1.15, .12], n=30) for sb in (-1, 1)]
        lo, hi = at(-L / 2 - 11, -20, 0), at(L / 2 + 11, 20, 16); carved('claws', I, tuple(min(a, b) for a, b in zip(lo, hi)), tuple(max(a, b) for a, b in zip(lo, hi)), ch, .22, least=20)
        shot(out, name, w_ + 24, h_ + 24, 4, samples=128); shine_(rod, 1.0, out, name, w_ + 24, h_ + 24, 4, samples=128, soft=((gas, 1.0),))


# ================================================================== an old monitor: black cast iron, a thick rubber ring round the glass, brackets and claws on its corners, a hose down either side. 384 by 256 in 404 by 276, the format of the rims (web/js/chassis.js, rimOn): corners of 70, and edges that go over into themselves after 258 and after 130 points
def monitor(out):
    W, H, B, far = 384.0, 256.0, 26.0, 3.0; night(1.15, .34, far, fill=1.1); behind(1.5, 420); ir = iron('i', paint=(.0215, .0220, .0222), bare=(.50, .51, .52), wear=1.25, rust=.66, reach=2.2, dirt=.9, scratch=.9, stain=.9, spots=.9); pl = iron('p', paint=(.085, .088, .089), bare=(.62, .63, .63), rough=.34, wear=1.5, rust=.70, reach=1.4, dirt=.8, stain=.9, seed=5.0); ch = chrome('c', v=.54, rough=.14, dirt=.9, rust=.24, beaten=.28); gu = mat('gum', (.0070, .0070, .0074), 0, .42, grain=.12, scale=1.6)
    o = closed(slab('body', cutr(W, H, 17), [(0, 0), (0, 7.2), (.7, 9.0), (1.8, 10.0), (3.0, 10.3), (9, 10.4)], ir, smooth=False)); t = closed(slab('hole', outline(W - 2 * 18, H - 2 * 18, 36, 18), [(0, -4), (0, 30)], ir, smooth=False)); gr = [closed(slab('groove', outline(7.6, H - 92, 3.0, 5, sx * (W / 2 - 8.6), 0), [(0, 6.6), (0, 30)], ir, smooth=False)) for sx in (-1, 1)]; gr += [closed(slab('groove', outline(W - 100, 1.6, .4, 2, 0, sy * (H / 2 - 12.6)), [(0, 8.4), (0, 30)], ir, smooth=False)) for sy in (-1, 1)]; carve(o, [t, *gr])
    slab('ring', outline(W - 2 * 15.4, H - 2 * 15.4, 38.6, 20), [(0, 6), (0, 12.4), (.8, 14.6), (2.2, 15.9), (4.0, 16.2), (6.0, 15.2), (8.0, 12.2), (9.6, 8.2), (10.6, 4.6)], gu, cap=False); slab('edge', outline(W - 2 * B + 1.4, H - 2 * B + 1.4, 28.7, 20), [(0, 3.6), (0, 5.6), (.5, 6.2), (1.2, 5.9), (1.6, 4.0)], ch, cap=False)
    for sx in (-1, 1):
        n = 60; pr = []; pit_ = 130 / 30
        for i in range(-32, 33): a = i * pit_; pr += [(2.5, a - pit_ * .5), (3.55, a - pit_ * .30), (3.8, a), (3.55, a + pit_ * .30)]
        pr = [q for q in pr if abs(q[1]) < H / 2 - 46]; along_y(lathe('hose', pr, black('h', .0085, .30, .3), 40, cap=False), 0, 8.8, sx * (W / 2 - 8.6))
        for sy in (-1, 1):
            q = lambda u, v: (sx * (W / 2 - u), sy * (H / 2 - v)); pts = [q(*p) for p in ((19, 2.6), (54, 2.6), (51, 9), (37, 11.0), (27, 17), (17, 27), (11.0, 37), (9, 51), (2.6, 54), (2.6, 19))]; slab('bracket', pts if sx * sy > 0 else pts[::-1], [(0, 9), (0, 13.2), (.4, 14.2), (1.1, 14.7)], pl, smooth=False)
            for u, v, r in ((45, 6.2, 2.5), (6.2, 45, 2.5)): screw_(*q(u, v), 14.6, r, ch, u * 7 + sx * 20)
            screw_(*q(16.5, 16.5), 14.4, 6.0, ch, sx * 25 + sy * 10, 1); lathe('collar', [(2.6, -3.4), (4.7, -3.2), (5.1, -2.4), (5.1, 2.4), (4.7, 3.2), (2.6, 3.4)], ch, 48, cap=False); along_y(bpy.context.scene.objects['collar'] if 'collar' in bpy.context.scene.objects else None, sy * (H / 2 - 57), 8.8, sx * (W / 2 - 8.6)); bpy.context.scene.objects['collar'].name = f'collar{sx}{sy}'
            I = Iron(1.4); I.worm([(*q(20, 20), 13), (*q(26, 26), 19.5), (*q(33, 33), 19), (*q(41, 41), 11.5)], [3.4, 3.8, 2.4, .15], n=34); I.thorn((*q(24, 22), 17), (-sx * .92, -sy * .15), 13, 2.0, sx * sy * .35, .05); I.thorn((*q(22, 24), 17), (-sx * .15, -sy * .92), 13, 2.0, -sx * sy * .35, .05); c = q(29, 29); carved('claw', I, (c[0] - 20, c[1] - 20, 8), (c[0] + 20, c[1] + 20, 26), ch, .30, least=20)
    for sy in (-1, 1):
        for i in range(-3, 4): lathe('rivet', [(2.0, 9.9), (2.0, 10.5), (1.6, 11.3), (.8, 11.8), (0, 11.9)], pl, 20, loc=(i * 43.0 + 21.5, sy * (H / 2 - 7.0), 0)) if abs(i * 43.0 + 21.5) < W / 2 - 60 else None
    shot(out, 'tub', W + 20, H + 20, 2)


def monitor_glass(out):                                         # its glass alone: a crust of dirt along its edge, nothing in the middle
    W, H, B = 384.0, 256.0, 26.0; w, h = W - 2 * B, H - 2 * B; night(1.0, .2, 6.0, fill=1.1); m = dusty('g', (w, h), much=.80, reach=11.0, seed=6.0, sheen=.0, tint=(.125, .118, .108))
    slab('glass', outline(w, h, 28, 20), [(0, 3.2), (0, 3.3)], m, smooth=False); shot(out, 'tub_g', W + 20, H + 20, 2, shade=False, normals=False)


def monitor_bits(out):                                          # what sits on its rim: the ribbed clamp halfway up either side, 22 by 78, and the lamp under the glass that says it is on, 92 by 24, in a cage of claws
    night(1.2, .36, 1.4, fill=1.15); behind(1.6, 150); pl = iron('p', paint=(.070, .073, .074), bare=(.60, .61, .61), rough=.34, wear=1.4, rust=.46, reach=1.2, dirt=.85, seed=5.0); dk = iron('d', paint=(.020, .021, .022), bare=(.50, .51, .52), wear=1.2, rust=.34, reach=1.0, dirt=.9, seed=2.0); ch = chrome('c', v=.56, rough=.13, dirt=.85, rust=.16, beaten=.28)
    slab('back', cutr(20, 78, 5), [(0, 0), (0, 4.4), (.5, 5.6), (1.3, 6.2)], pl, smooth=False); slab('bed', outline(13.5, 46, 2, 4), [(0, 5), (0, 6.4)], pit(), smooth=False)
    for i in range(-4, 5): slab('fin', outline(18.6 - abs(i) * .25, 2.7, .8, 3, 0, i * 5.0), [(0, 3), (0, 9.6), (.3, 10.5), (.8, 10.9)], dk, smooth=False)
    for sx in (-1, 1): along_y(lathe('rod', [(0, -27.5), (1.5, -27), (1.8, -26), (1.8, 26), (1.5, 27), (0, 27.5)], ch, 32, cap=False), 0, 10.2, sx * 6.4)
    for sy in (-1, 1): screw_(0, sy * 31.5, 6.0, 4.0, ch, sy * 30 + 20, 1)
    shot(out, 'tub_s', 42, 98, 3)
    night(1.2, .36, 1.4, fill=1.15); behind(1.6, 150); pl = iron('p', paint=(.070, .073, .074), bare=(.60, .61, .61), rough=.34, wear=1.4, rust=.50, reach=1.2, dirt=.85, seed=7.0); ch = chrome('c', v=.56, rough=.13, dirt=.85, rust=.16, beaten=.28)
    slab('back', cutr(92, 22, 6), [(0, 0), (0, 4.4), (.5, 5.6), (1.3, 6.2)], pl, smooth=False); slab('well', outline(52, 13, 6.4, 12), [(0, 5), (0, 6.5)], pit(), smooth=False); slab('seat', outline(53, 14, 7, 14), [(0, 5), (0, 7.2), (.5, 7.9), (1.2, 7.8), (1.8, 6.2)], ch, cap=False)
    m = bpy.data.materials.new('ruby'); T = Tree(m, None, 3.0); U = lambda n, k=7.0: (n - .5) * k; mid, fine = U(T.noise(.09, 6, .6, seed=2)), U(T.noise(.5, 5, .66, seed=3)); d = (((T.x.abs() - 19.5).hi(0) ** 2 + T.y * T.y) ** .5) / 5.0; bar_ = (T.x * (2 * math.pi / 3.4)).sin() * .5 + .5; v = ((1 - d).sat() ** .7 * .74 + .20) * (1 - (mid * .5 + fine * .3).step(.2, 1.3) * .45) * (.80 + bar_ * .20); lp = T.n.new('ShaderNodeCombineColor'); [put_in(T.t, v.sat(), lp.inputs[i]) for i in range(3)]
    T.into(Base_Color=T.mix((mid * .4 + .3).sat(), (.026, .0020, .0012), (.012, .0022, .0018)), Roughness=(.16 + mid * .05).hi(.08), Emission_Strength=0.0, Coat_Weight=.6, Coat_Roughness=.08, Normal=T.bump(bar_ * .30 + fine * .03)); T.t.links.new(lp.outputs[0], T.n['Principled BSDF'].inputs['Emission Color']); slab('lens', outline(49, 10, 5, 16), [(0, 5.5), (0, 7.6), (.6, 8.8), (1.6, 9.6), (2.8, 10.0)], m)
    for sx in (-1, 1): screw_(sx * 36.5, 0, 6.0, 3.6, ch, sx * 25 + 5); I = Iron(.9)
    I = Iron(.9)
    for x in (-17, 0, 17):
        for sy in (-1, 1): I.worm([(x, sy * 10.2, 5.6), (x, sy * 7.6, 10.2), (x * .97, sy * 3.6, 11.9), (x * .95, sy * .4, 11.2)], [1.5, 1.5, .95, .12], n=26); I.thorn((x, sy * 8.8, 8.0), (.15 * (1 if x >= 0 else -1), sy), 6.6, 1.35, .3 * sy, .1)
    carved('cage', I, (-22, -17, 2), (22, 17, 15), ch, .2, least=20); shot(out, 'tub_b', 112, 44, 3); shine_(m, 1.0, out, 'tub_b', 112, 44, 3)


def stain(T, a, col):                                            # a material that is nothing but a colour and how much of it there is
    lp = T.n.new('ShaderNodeCombineColor'); [put_in(T.t, c, lp.inputs[i]) for i, c in enumerate(col)]; n, l = T.n, T.t.links; o = [q for q in n if q.type == 'OUTPUT_MATERIAL'][0]; tr, em, mx = (n.new('ShaderNode' + k) for k in ('BsdfTransparent', 'Emission', 'MixShader')); l.new(lp.outputs[0], em.inputs[0]); put_in(T.t, a, mx.inputs[0]); l.new(tr.outputs[0], mx.inputs[1]); l.new(em.outputs[0], mx.inputs[2]); l.new(mx.outputs[0], o.inputs['Surface']); return T.m


def monitor_frost(out):                                         # what years have left in one corner of the glass, its upper right: a veil of smoke, wiped once, and soot that has crept in from the rim. 170 by 130. tub_c: with the cracks of a blow in it. tub_d: without, for the other corner
    W, H = 170.0, 130.0
    for name, blow in (('tub_c', 1), ('tub_d', 0)):
        unlit(); m = bpy.data.materials.new('f'); T = Tree(m, None, 9.0 if blow else 23.0); U = lambda n, k=7.0: (n - .5) * k; big, mid, fine, dust = U(T.noise(.012, 3, .5, seed=1)), U(T.noise(.034, 7, .60, seed=2)), U(T.noise(.24, 7, .70, seed=3)), U(T.noise(1.3, 4, .72, seed=4)); u, v = (W / 2 - T.x) / W, (H / 2 - T.y) / H; r = (u * u + v * v * .8) ** .5; b = (1 - r / .98).sat(); near = u.lo(v * .80)
        rub = U(T.noise(.020, 5, .62, sy=.22, turn=-.62, seed=50)); end = (1 - (r - .74).sat() * 4.4).sat(); lt = (b * 1.15 + big * .34 * (b + .1).sat() + mid * .46 * (b + .12).sat() + rub * .20 * (b + .1).sat()).step(.16, 1.50) * .60 * (1 + fine * .10 + dust * .06) * end; soot = (1.05 - near * 13.0 + mid * .62 + fine * .34).step(.35, 1.25) * .82 * end; cr = hole = X(T.t, T.color((0, 0, 0)).k)
        if blow:          # round it: which way, and how many times twice as far. Cells in that make spokes, and now and then a piece of a ring; a line is as far off as its cell says, over how fast that changes there
            dx, dy = T.x - (W / 2 - 47), T.y - (H / 2 - 30); d = (dx * dx + dy * dy) ** .5; c, q = math.cos(-2.45), math.sin(-2.45); th = (dy * c - dx * q)._n('ARCTAN2', dx * c + dy * q) + U(T.noise(.055, 3, .5, seed=30)) * .050 + U(T.noise(.30, 3, .6, seed=31)) * .006; X_, Y_ = T.x, T.y
            def cell(t, z): T.x, T.y = (th + t) * 1.42, (d + z).hi(.6)._n('LOGARITHM', 2.0) * .30; return T.cells(1.0, seed=43, feature='DISTANCE_TO_EDGE')
            e, long_ = cell(0, 0), T.noise(1.1, 2, .5, sy=.0, seed=45); gt, gr = (cell(d.hi(.6)._n('POWER', -1) * .12, 0) - e) / .12, (cell(0, .12) - e) / .12; T.x, T.y = X_, Y_; w = e / ((gt * gt + gr * gr) ** .5).hi(.002); far = (1 - d / (26 + long_.step(.36, .66) * 88)).sat(); cr = (1 - w / (.20 + .16 * far)).sat() * far ** .6; lt = lt.hi((1 - w / 2.4).sat() ** 2 * far * .16); hole = (1 - d / (2.6 + mid * .4)).sat() ** .7
        a = (1 - (1 - lt) * (1 - soot) * (1 - cr * .85) * (1 - hole * .70)).sat() * (u * 60).sat() * (v * 60).sat(); g = (.150 + fine * .020 + mid * .012) * (lt * (1 - soot) / (a + .001)).sat() + (cr * .50 + hole * .34); slab('pane', outline(W, H, .1, 1), [(0, 0), (0, .1)], stain(T, a, [(g * t).sat() for t in (1.0, .985, .955)]), smooth=False); shot(out, name, W, H, 3, samples=48, normals=False, shade=False)


# ================================================================== a plate of cream enamel, thick and round at its corners, with a raised border, a screw in each corner, and the rust that has run down from them. In the format of the rims: 384 by 256 in 404 by 276, its middle is cut from the sheet `bone`
def weep(m, W, H, spots, seed=0.0, much=1.0):                    # rust that runs: down from the upper edge, down from every screw, and a yellow halo round it
    T = Tree(m, None, seed); b = T.n['Principled BSDF']; base, ro = (X(T.t, b.inputs[k].links[0].from_socket) for k in ('Base Color', 'Roughness')); U = lambda n, k=7.0: (n - .5) * k; mid, fine, dust = U(T.noise(.060, 7, .64, seed=2)), U(T.noise(.30, 6, .68, seed=3)), U(T.noise(1.4, 3, .7, seed=4)); run, thin = U(T.noise(.085, 5, .62, sy=.0050, seed=50)), U(T.noise(.33, 4, .60, sy=.011, seed=51))
    top = H / 2 - T.y; d = (W / 2 - T.x.abs()).lo(H / 2 - T.y.abs()); long = (run * 36 + thin * 13 + 5.0).hi(0); a = ((long - top) / 20.0).sat() * (run * .55 + thin * .38 + .46).sat(); halo = ((1 - d / 30.0).sat() ** 1.1 * 1.20 + mid * .62 + fine * .20 + run * .26 * (1 - top / 60).sat()).step(.30, 1.22)
    for x, y in spots:
        dx, dy = T.x - x, y - T.y; r = (dx * dx + dy * dy) ** .5; w = 1.8 + thin * .7 + run * .5; s_ = (1 - ((dx + mid * .6).abs() / w.hi(.5))).sat() * (dy / 3.0).sat() * (1 - dy / (50 + run * 12).hi(8)).sat(); a = a.hi((s_ * 1.9 + fine * .16 * s_).sat()); a = a.hi(((1 - (r - 4.2) / 3.4).sat() * .9 + fine * .2).step(.35, .95)); halo = halo.hi((1 - r / 23.0).sat() * (1.0 + mid * .35) + s_ * .8)
    a = ((a + fine * .10 + dust * .04) * much).step(.16, .86); halo = (halo * much).sat() * .90; col = T.mix(halo, base, T.mix((fine * .35 + mid * .30 + .55).sat(), (.360, .218, .070), (.185, .084, .022))); col = T.mix(a * .92, col, T.mix((fine * .5 + mid * .3 + .5).sat(), (.260, .082, .017), (.058, .019, .007))); T.into(Base_Color=col, Roughness=(ro + a * .25 - halo * .06).sat()); return m


def side(out):
    W, H = 384.0, 256.0; night(1.12, .12, 2.6, fill=1.2); behind(.9, 380); at = [(sx * (W / 2 - 14.5), sy * (H / 2 - 14.5)) for sx in (-1, 1) for sy in (-1, 1)]; m = weep(cream('m', rust=.80, wear=.80, reach=2.2, stain=.9, scratch=.8, seed=3.0), W, H, at, seed=4.0); ch = chrome('c', v=.50, rough=.18, dirt=.9, rust=.34, beaten=.3)
    slab('plate', outline(W, H, 17, 16), [(0, 0), (0, 3.8), (.5, 5.6), (1.4, 6.7), (2.7, 7.1), (4.2, 6.9), (5.4, 6.2), (6.4, 6.0)], m, smooth=False)
    for i, (x, y) in enumerate(at): lathe('cup', [(5.6, 6.02), (5.2, 6.05), (4.6, 5.3), (0, 5.2)], black('k', .006, .6), 40, loc=(x, y, 0)); screw_(x, y, 5.6, 4.0, ch, 20 + i * 37)
    shot(out, 'side', W + 20, H + 20, 2)


# ================================================================== the thin worn frame of a dirty screen, in the same format: a bar of steel 12 wide, thicker in its corners. brace: what holds it halfway up either side, 18 by 64, a spike on it. grime: what lies on its glass
def dirty(out):
    W, H, B = 384.0, 256.0, 12.0; night(1.2, .36, 2.6, fill=1.15); behind(1.8, 380); ir = iron('i', paint=(.044, .046, .047), bare=(.56, .57, .58), rough=.40, wear=1.45, rust=.56, reach=1.5, dirt=.9, scratch=.9); pl = iron('p', paint=(.060, .063, .064), bare=(.60, .61, .61), rough=.36, wear=1.5, rust=.52, reach=1.2, dirt=.85, seed=5.0); ch = chrome('c', v=.52, rough=.15, dirt=.9, rust=.2, beaten=.3)
    slab('bar', cutr(W, H, 7), [(0, 0), (0, 4.4), (.5, 5.8), (1.3, 6.4), (4.2, 6.5), (4.8, 5.6), (6.2, 5.5), (6.8, 6.4), (8.6, 6.3), (9.6, 5.2), (10.8, 2.8), (B, .8)], ir, cap=False, smooth=False)
    for sx in (-1, 1):
        for sy in (-1, 1):
            q = lambda u, v: (sx * (W / 2 - u), sy * (H / 2 - v)); pts = [q(*p) for p in ((7.5, -1.2), (44, -1.2), (47, 1.6), (47, 5.0), (40, 9.4), (17, 10.6), (10.6, 17), (9.4, 40), (5.0, 47), (1.6, 47), (-1.2, 44), (-1.2, 7.5))]; slab('corner', pts if sx * sy > 0 else pts[::-1], [(0, 0), (0, 7.2), (.4, 8.4), (1.2, 9.0)], pl, smooth=False)
            for u, v in ((36, 4.2), (4.2, 36)): screw_(*q(u, v), 8.8, 2.3, ch, u * 9 + sx * 30)
            screw_(*q(8.2, 8.2), 8.8, 3.4, ch, sx * 15 + sy * 20, 1)
    shot(out, 'dirt', W + 20, H + 20, 2); night(1.2, .36, 1.3, fill=1.15); behind(1.8, 140); pl = iron('p', paint=(.060, .063, .064), bare=(.60, .61, .61), rough=.36, wear=1.5, rust=.52, reach=1.2, dirt=.85, seed=8.0); ch = chrome('c', v=.54, rough=.14, dirt=.9, rust=.18, beaten=.3)
    slab('plate', [(-8, -26), (-4, -31), (4, -31), (8, -26), (8, 26), (4, 31), (-4, 31), (-8, 26)], [(0, 0), (0, 8.2), (.4, 9.6), (1.2, 10.3)], pl, smooth=False); slab('slit', outline(4.2, 20, 1.8, 5), [(0, 9), (0, 10.5)], pit(), smooth=False); I = Iron(1.0)
    for sy in (-1, 1): screw_(0, sy * 23.5, 10.2, 3.2, ch, sy * 35 + 10, 1); I.thorn((0, sy * 29, 7.5), (0, sy), 9.5, 2.0, .15 * sy, .1)
    for y in (-7.5, 0, 7.5): I.worm([(-6.4, y, 9.4), (-2, y, 12.6), (2, y, 12.6), (6.4, y, 9.4)], [1.1, 1.25, 1.25, 1.1], n=20)
    carved('iron', I, (-9, -41, 3), (9, 41, 16), ch, .2, least=20); shot(out, 'brace', 40, 100, 3)


def grime(out):                                                 # burnt black along the edge and eaten into, dust behind that, and brown rust that has come in from below and from the corners
    W, H = 384.0 - 21, 256.0 - 21; unlit(); m = bpy.data.materials.new('g'); T = Tree(m, None, 11.0); U = lambda n, k=7.0: (n - .5) * k; big, mid, fine, dust = U(T.noise(.012, 3, .5, seed=1)), U(T.noise(.040, 8, .62, seed=2)), U(T.noise(.21, 7, .68, seed=3)), U(T.noise(1.3, 4, .72, seed=4)); dx, dy = (W / 2 - T.x.abs()).hi(0), (H / 2 - T.y.abs()).hi(0); d = dx.lo(dy); low = (.5 - T.y / H).sat(); run = U(T.noise(.075, 5, .62, sy=.006, seed=50)); cor = (dx * dx + dy * dy) ** .5
    soot = (1.10 - d / 13.0 + mid * .85 + fine * .40 + run * .30 * (1 - dy / 60).sat()).step(.28, 1.10) * .94; rust = ((1 - d / 17.0).sat() * .9 + (1 - cor / 46.0).sat() * .75 + low * .34 + mid * .62 + fine * .34).step(1.22, 1.95) * .84; veil = (.62 - d / 70.0 + mid * .62 + big * .40 + fine * .10).step(.06, 1.50) * .44 * (1 + dust * .10)
    a = 1 - (1 - veil) * (1 - soot) * (1 - rust); rest = veil * (1 - soot) * (1 - rust); k = rust / (a + .001); g = rest * (.135 + fine * .016) / (a + .001); deep = (fine * .42 + mid * .34 + dust * .16 + .34).sat(); col = [(k * (lo_ + deep * (hi_ - lo_)) + g * t).sat() for lo_, hi_, t in ((.022, .130, 1.0), (.009, .054, .98), (.005, .016, .94))]; slab('glass', outline(W, H, 1, 1), [(0, 0), (0, .1)], stain(T, a.sat(), col), smooth=False); shot(out, 'grime', 404, 276, 2, samples=48, shade=False, normals=False)


# ================================================================== a hose, 15 thick, in one straight piece of 200: a steel end of 38 bolted to what it lies on, 24 of ribs, a smooth sleeve of 76 between two clamps, 24 of ribs, the other end. The page lays its pieces along a line, the ribs as often as it needs them (web/js/irons.js, hose)
def hose(out):
    L, Z = 200.0, 11.0; night(1.25, .42, 5.0, fill=1.25); behind(2.0, 600); ch = chrome('c', v=.54, rough=.14, dirt=.85, rust=.18, beaten=.26); st = iron('s', paint=(.066, .069, .070), bare=(.58, .59, .59), rough=.36, wear=1.4, rust=.50, reach=1.2, dirt=.85); gu = black('g', .014, .22, .5); sl = iron('l', paint=(.018, .019, .020), bare=(.50, .51, .52), rough=.34, wear=1.0, rust=.24, reach=1.2, scratch=1.2, dirt=.8, seed=4.0)
    pr = []
    for i in range(-16, 17): a = i * 4.0; pr += [(5.6, a - 2.0), (6.5, a - 1.55), (7.35, a - .75), (7.5, a), (7.35, a + .75), (6.5, a + 1.55)]
    for sx in (-1, 1): along_x(lathe('ribs', [q for q in pr if -19 < q[1] < 19], gu, 64, cap=False), sx * 50, Z)
    along_x(lathe('sleeve', [(6.6, -37), (7.0, -36.4), (7.0, 36.4), (6.6, 37)], sl, 96, cap=False), 0, Z)
    for x, w in ((-30, 4.2), (30, 4.2), (-22.5, 1.4), (22.5, 1.4), (0, 3.0)): along_x(lathe('clamp', [(6.4, -w), (8.1, -w + .15), (8.5, -w + .6), (8.5, w - .6), (8.1, w - .15), (6.4, w)], ch, 96, cap=False), x, Z)
    for x in (-30, 30, 0): slab('lug', cutr(4.6, 5.0, 1.0, x, -7.4), [(0, 6), (0, 15.4), (.3, 16.0), (.7, 16.3)], ch, smooth=False); screw_(x, -7.4, 16.2, 1.7, ch, 40 + x)
    hexa = lambda r: [(r * math.cos(math.pi / 3 * i + .0), r * math.sin(math.pi / 3 * i + .0)) for i in range(6)]
    for sx in (-1, 1):
        q = lambda pr: [(r, sx * u) for r, u in (pr if sx > 0 else pr[::-1])]; slab('foot', cutr(17, 24, 4, sx * (L / 2 - 8.5), 0), [(0, 0), (0, 3.6), (.4, 4.7), (1.1, 5.2)], st, smooth=False); [screw_(sx * (L / 2 - 5.2), sy * 8.4, 5.2, 2.3, ch, sx * 30 + sy * 20, 1) for sy in (-1, 1)]
        along_x(lathe('neck', q([(5.4, 62), (8.2, 62.2), (8.7, 62.8), (8.7, 66.4), (8.2, 67.0), (7.0, 67.1), (7.0, 69.0), (7.7, 69.4), (7.7, 71.0), (7.0, 71.4), (7.0, 73.2), (7.7, 73.6), (7.7, 75.2), (7.0, 75.6), (7.0, 78)]), ch, 96, cap=False), 0, Z)
        o = slab('nut', hexa(9.6), [(.9, -4.6), (.2, -4.0), (0, -3.4), (0, 3.4), (.2, 4.0), (.9, 4.6)], ch, smooth=False); along_x(o, sx * 82, Z); along_x(lathe('pipe', q([(6.4, 86), (6.4, 88), (7.6, 88.4), (8.4, 89.6), (8.4, 92.4), (7.6, 93.6), (4.0, 94.0), (0, 94.0)]), ch, 96, cap=False), 0, Z)
    shot(out, 'hose', L + 16, 44, 4)


# ================================================================== a cable of twisted steel, 7 thick, in one straight piece of 160: a ball in its foot, a crimped sleeve, a rope of six strands (a period of 4), and the same again at the other end
def wire(out):
    Z = 7.0; night(1.25, .42, 5.0, fill=1.25); behind(2.0, 600); ch = chrome('c', v=.56, rough=.13, dirt=.85, rust=.15, beaten=.22); ro = chrome('r', v=.50, rough=.22, dirt=.80, rust=.34, beaten=.04, seed=3.0); st = iron('s', paint=(.060, .063, .064), bare=(.58, .59, .59), rough=.36, wear=1.4, rust=.50, reach=1.2, dirt=.85, seed=2.0)
    R, P, r, N, K = 2.15, 24.0, 1.30, 560, 16; w = 2 * math.pi / P
    for s in range(6):
        vs, fs = [], []
        for i in range(N + 1):
            x = -47 + 94 * i / N; a = w * x + s * math.pi / 3; c = V3(x, R * math.cos(a), Z + R * math.sin(a)); t = V3(1, -R * w * math.sin(a), R * w * math.cos(a)); u = V3(0, math.cos(a), math.sin(a)); v = np.cross(t / np.linalg.norm(t), u); vs += [c + (u * math.cos(b) + v * math.sin(b)) * r for b in (2 * math.pi * j / K for j in range(K))]
        for i in range(N): fs += [(i * K + j, i * K + (j + 1) % K, (i + 1) * K + (j + 1) % K, (i + 1) * K + j) for j in range(K)]
        me = bpy.data.meshes.new('strand'); me.from_pydata([tuple(v) for v in vs], [], fs); me.update(); put(me, 'strand', ro)
    for sx in (-1, 1):
        q = lambda pr: [(a, sx * u) for a, u in (pr if sx > 0 else pr[::-1])]; along_x(lathe('crimp', q([(3.3, 44), (4.3, 44.2), (4.7, 44.9), (4.7, 47.6), (4.1, 48.5), (4.1, 49.6), (4.7, 50.5), (4.7, 53.2), (4.1, 54.1), (4.1, 55.2), (4.7, 56.1), (4.7, 58.6), (4.2, 59.3), (2.3, 59.5), (2.1, 60), (2.1, 67)]), ch, 72, cap=False), 0, Z)
        slab('foot', cutr(19, 18, 4, sx * 70.5, 0), [(0, 0), (0, 2.5), (.4, 3.3), (1.0, 3.7)], st, smooth=False); [screw_(sx * 76.6, sy * 5.9, 3.6, 1.75, ch, sx * 30 + sy * 20) for sy in (-1, 1)]
        lathe('cup', [(3.0, 2), (6.5, 2), (6.5, 5.6), (6.1, 6.3), (5.3, 6.3), (4.9, 5.2)], ch, 72, loc=(sx * 69.5, 0, 0), cap=False); lathe('ball', [(4.95 * math.cos(a), 4.95 * math.sin(a)) for a in np.linspace(-.6, math.pi / 2 - .001, 26)], ch, 72, loc=(sx * 69.5, 0, Z + .2), cap=False)
    shot(out, 'wire', 176, 32, 4)


# ================================================================== the snake that bites its own tail, seen from its side: its back with the thorns outside, its belly inside. 160 across. It is photographed in eight positions of its turn, so that the light stays above it while it moves (web/js/irons.js, ouroboros), and its own light once
TURNS = 8
def own_space(*ms):                                             # noise that belongs to a thing, and not to where it lies: it turns with it
    for m in ms:
        t = m.node_tree; tc = t.nodes.new('ShaderNodeTexCoord')
        for l in [l for l in t.links if l.from_node.type == 'NEW_GEOMETRY' and l.from_socket.name == 'Position']: s_ = l.to_socket; t.links.remove(l); t.links.new(tc.outputs['Object'], s_)


def coil(name, R, a0, a1, rad, m, z=12.0, rows=24.0, long=.74, belly=-46.0, high=.21, keel=.26, nt=2400, np_=150, way=1):          # a body along a ring, from angle a0 to a1, thick rad(t). Diamond scales that rise towards its tail, broad ones under its belly. What lies between them is written into the mesh as `gap`
    t = np.linspace(0, 1, nt); r = rad(t); th = np.radians(a0 + (a1 - a0) * t); ds = R * abs(math.radians(a1 - a0)) / (nt - 1); A_ = np.concatenate([[0], np.cumsum(ds / (long * .5 * (r[1:] + r[:-1])))]); ph = np.linspace(-118, 118, np_); a, b = np.meshgrid(A_, ph / rows, indexing='ij'); u, v = (a + b) * .5, (a - b) * .5; fu, fv = u % 1, v % 1; sm = lambda x, p, q: (lambda k: k * k * (3 - 2 * k))(np.clip((x - p) / (q - p), 0, 1))
    e = np.minimum(np.minimum(fu, 1 - fu), np.minimum(fv, 1 - fv)); h = (.30 + .70 * ((fu + fv) / 2) ** 1.1) * sm(e, .065, .19) + keel * np.clip(1 - np.abs(fu - fv) / .30, 0, 1) * sm(e, .08, .24) * ((fu + fv) / 2); g = 1 - sm(e, .070, .125)
    f = (a * .5) % 1; e2 = np.minimum(f, 1 - f); h2 = (.35 + .65 * f) * sm(e2, .035, .13); g2 = 1 - sm(e2, .035, .070); P_ = np.meshgrid(t, ph, indexing='ij')[1]; w = sm(P_, belly - 1.5, belly + 1.5); line_ = np.exp(-((P_ - belly) / 2.2) ** 2); h = h * w + h2 * (1 - w); g = np.maximum(g * w + g2 * (1 - w), line_ * .9); h = h * (1 - line_)
    q = np.radians(P_); rr_ = r[:, None] * (1 + high * (h - .5)); c, s_ = np.cos(th)[:, None], np.sin(th)[:, None]; X_, Y_, Z_ = (R + rr_ * np.sin(q)) * c, (R + rr_ * np.sin(q)) * s_, z + rr_ * np.cos(q); V = np.stack([X_, Y_, Z_], -1).reshape(-1, 3); i = np.arange((nt - 1) * np_).reshape(nt - 1, np_)[:, :-1].ravel(); F = np.stack([i, i + 1, i + np_ + 1, i + np_], 1); F = F if way > 0 else F[:, ::-1]
    me = bpy.data.meshes.new(name); me.from_pydata(V.tolist(), [], F.tolist()); at = me.attributes.new('gap', 'FLOAT', 'POINT'); at.data.foreach_set('value', g.astype(np.float32).ravel()); return put(me, name, m, True)


def scaly(name, **k):                                            # chrome, black where two scales meet, and a light down there that can be switched on
    m = chrome(name, **k); T = Tree(m, None, 5.0); b = T.n['Principled BSDF']; col, met, ro = (X(T.t, b.inputs[q].links[0].from_socket) for q in ('Base Color', 'Metallic', 'Roughness')); at = T.n.new('ShaderNodeAttribute'); at.attribute_name = 'gap'; g = X(T.t, at.outputs['Fac']).sat(); mid = (T.noise(.05, 4, .6, seed=8) - .5) * 7; v = (g ** 1.6 * (.80 + mid * .22)).sat(); lp = T.n.new('ShaderNodeCombineColor'); [put_in(T.t, v, lp.inputs[i]) for i in range(3)]
    T.into(Base_Color=T.mix(g * .96, col, (.006, .003, .003)), Metallic=met * (1 - g), Roughness=(ro + g * .4).sat(), Emission_Strength=0.0); T.t.links.new(lp.outputs[0], b.inputs['Emission Color']); return m


def plated(name, cell=.23, **k):                                 # chrome with the small plates of a snake's head
    m = chrome(name, **k); T = Tree(m, None, 7.0); b = T.n['Principled BSDF']; col, met = (X(T.t, b.inputs[q].links[0].from_socket) for q in ('Base Color', 'Metallic')); old = b.inputs['Normal'].links[0].from_socket; e, c = T.cells(cell, seed=3, feature='DISTANCE_TO_EDGE'), T.cells(cell, seed=3); g = 1 - (e / .055).step(.25, 1.0); n = T.n.new('ShaderNodeBump'); n.inputs['Strength'].default_value = 1.0; n.inputs['Distance'].default_value = 1.0; put_in(T.t, (e / .16).sat() ** .6 * .62 - c * .30, n.inputs['Height']); T.t.links.new(old, n.inputs['Normal']); T.t.links.new(n.outputs[0], b.inputs['Normal']); T.into(Base_Color=T.mix(g * .85, col, (.008, .006, .006)), Metallic=met * (1 - g * .8)); return m


def ember(name, base=(.02, .003, .002), v=1.0, rough=.2): m = mat(name, base, 0, rough, emit=(v, v, v), power=0.0); return m


def serpent(out):
    R = 54.0; night(1.25, .42, 1.6, fill=1.25); behind(1.7, 170); sk = scaly('sk', v=.55, rough=.13, dirt=.70, rust=.05, beaten=.10); ch = chrome('c', v=.56, rough=.12, dirt=.80, rust=.05, beaten=.22, seed=3.0); br = chrome('b', v=.80, rough=.10, dirt=.35, rust=.0, beaten=.10, seed=6.0); hd = plated('h', v=.56, rough=.12, dirt=.75, rust=.05, beaten=.14, seed=9.0); eye, maw = ember('eye', (.03, .002, .001), 1.0, .12), ember('maw', (.010, .002, .002), .62, .5)
    rad = lambda t: np.interp(t, (0, .05, .14, .32, .54, .72, .86, .95, 1), (9.4, 10.2, 11.4, 12.2, 11.4, 9.0, 6.4, 4.9, 4.4)); a0, a1 = 97.0, 437.0; coil('body', R, a0, a1, rad, sk)
    I = Iron(1.4); n = 26; Q = random.Random(4)
    for i in range(n):
        t = (i + 1.6) / (n + 3.2); th = math.radians(a0 + (a1 - a0) * t); r = float(rad(t)); o = V3(math.cos(th), math.sin(th)); f = V3(-math.sin(th), math.cos(th)); L_ = (5.0 + r * .74) * Q.uniform(.90, 1.10) * (1.10 if i % 2 else .80); I.thorn((*(o * (R + r * .86))[:2], 12.0 + r * .12), o * .92 + f * .55, L_, r * .19 + .5, .62, .06)
    carved('thorns', I, (-84, -84, 2), (84, 84, 26), ch, .34, least=20); tilt, K = math.radians(-14), .90; O_ = V3(-1.5, R + 6.6, 12.0); c_, s_ = math.cos(tilt), math.sin(tilt)
    W = lambda x, y, z=0.0: (O_[0] + (x * c_ - y * s_) * K, O_[1] + (x * s_ + y * c_) * K, O_[2] + z * K); D = lambda x, y: (x * c_ - y * s_, x * s_ + y * c_)
    H_ = Iron(3.0); H_.worm([W(-21, -17.4, -1.5), W(-13, -10.4, 0), W(-4.5, -3.2, .6), W(4, .6, 1), W(12, 2.8, 1.5)], [8.0, 10.6, 11.2, 9.9, 6.7], n=36); H_.worm([W(2, 4.2, 2), W(14, 5.8, 2.6), W(24, 5.0, 2.4), W(31, 2.9, 1.6)], [7.6, 5.8, 4.4, 2.9], n=30); H_.worm([W(29, 4.0, 3.4), W(32.8, 2.4, 3.2), W(34.4, -.6, 2.4)], [2.5, 2.2, .9], n=16)          # skull, muzzle, the hook of its nose
    H_.worm([W(-13, -13, 0), W(-3, -14.0, 1.2), W(10, -16.6, 1.6), W(21, -17.4, 1.6), W(28, -15.6, 1.8)], [7.4, 5.8, 3.9, 3.1, 1.7], n=34)          # the lower jaw
    B_ = Iron(1.1); B_.worm([W(-9, 7.7, 7.6), W(0, 10.0, 9.4), W(9, 9.2, 9.2), W(17.5, 6.6, 7.2)], [2.6, 3.0, 2.5, .5], n=26); B_.worm([W(-13, -4.4, 8.4), W(-4, -3.6, 10.4), W(6, -2.6, 9.4), W(17, .6, 6.8), W(27, 1.0, 4.8)], [1.4, 1.8, 1.7, 1.3, .5], n=30); B_.worm([W(-13, -11.5, 5.6), W(-2, -15.0, 5.4), W(10, -18.4, 4.6), W(21, -19.2, 3.8)], [1.5, 1.6, 1.3, .5], n=30)
    for (x, y, z), w, l, r, b in (((1, 10.4, 7), (-.74, .68), 23, 3.3, .66), ((-6, 7.0, 9), (-.94, .42), 22, 3.1, .62), ((9, 9.8, 6), (-.62, .80), 13, 2.3, .6), ((-11, 1.6, 9.6), (-1, .05), 19, 2.8, .42), ((-12.5, -5.5, 9.4), (-1, -.20), 15, 2.4, .25), ((-12, -13.5, 7), (-1, -.42), 13, 2.4, .1), ((-5, -18.0, 4), (-.9, -.62), 11, 2.2, -.35), ((23, 8.2, 3), (-.55, 1), 6.0, 1.5, .5)): B_.thorn(W(x, y, z), D(*w), l * K, r * K, b, .10)
    carved('head', H_, (-54, 24, -6), (44, 88, 34), hd, .30, least=40); carved('brow', B_, (-58, 20, -6), (44, 90, 34), ch, .28, least=20); F_ = Iron(.3)
    for P_, q in (([(28.4, 3.6, 3.0), (29.4, -1.0, 6.2), (28.2, -6.0, 7.2), (25.6, -11.0, 6.0)], 1.75), ([(20.6, 4.0, 4.0), (21.0, -.6, 6.6), (20.0, -4.4, 7.0), (18.6, -7.4, 6.4)], 1.3), ([(15.0, 3.0, 5.0), (15.2, -1.0, 7.0), (14.6, -3.8, 7.2), (13.6, -6.2, 6.8)], 1.1), ([(25.8, -17.4, 2.4), (26.6, -13.6, 5.8), (25.8, -10.6, 6.8), (24.2, -7.2, 6.4)], 1.5), ([(18.6, -17.6, 2.8), (19.0, -13.8, 6.0), (18.4, -11.0, 6.8), (17.2, -8.6, 6.4)], 1.2), ([(12.8, -16.4, 3.6), (13.0, -13.2, 6.4), (12.4, -10.8, 7.0), (11.6, -8.8, 6.6)], 1.05)): F_.worm([W(*p) for p in P_], [q * K, q * K * .92, q * K * .60, .06], n=24)
    carved('fangs', F_, (-10, 20, -2), (44, 76, 30), br, .2, least=20)
    for n_, m_, at, a_, b_, d_, w_ in (('throat', maw, (4, -7.0, -1.5), 13.0, 5.6, 7.0, -5), ('eye', eye, (6.8, 4.9, 9.8), 5.0, 2.7, 2.7, -12)):
        bpy.ops.mesh.primitive_uv_sphere_add(segments=64, ring_count=32, location=(0, 0, 0)); o = bpy.context.object; o.name = n_; k_ = math.radians(w_); ck, sk_ = math.cos(k_), math.sin(k_)
        for v in o.data.vertices: x, y, z = v.co; v.co = V3(*W(at[0] + x * a_ * ck - y * b_ * sk_, at[1] + x * a_ * sk_ + y * b_ * ck, at[2] + z * d_))
        o.data.materials.append(m_)
    own_space(sk, ch, br, hd); ob = [o for o in bpy.context.scene.objects if o.type == 'MESH']
    for i in range(int(os.environ.get('ONLY', TURNS))):
        for o in ob: o.rotation_euler = (0, 0, -2 * math.pi * i / TURNS)
        shot(out, f'ouro{i}', 172, 172, PXS, samples=96, normals=False)
    for o in ob: o.rotation_euler = (0, 0, 0)
    shine_(sk, 1.0, out, 'ouro', 172, 172, PXS, samples=160, soft=((eye, 1.0), (maw, 1.0)))
def serpent_small(out):                                         # the same for sizes at which scales would be a grey haze: broad rings instead of scales, a big head, one eye, few thorns
    R = 57.0; night(1.35, .42, 1.6, fill=1.6); behind(1.9, 170); sk = scaly('sk', v=.66, rough=.17, dirt=.45, rust=.0, beaten=.05); ch = chrome('c', v=.68, rough=.15, dirt=.45, rust=.0, beaten=.08, seed=3.0); eye, maw = ember('eye', (.03, .002, .001), 1.0, .12), ember('maw', (.003, .001, .001), .0, .6)
    rad = lambda t: np.interp(t, (0, .10, .35, .60, .80, .93, 1), (14.0, 15.6, 16.4, 14.2, 10.0, 6.2, 4.6)); a0, a1 = 110.0, 428.0; coil('body', R, a0, a1, rad, sk, z=16, belly=400.0, long=.66, high=.30, nt=1500, np_=90)
    I = Iron(2.0); n = 11
    for i in range(n): t = (i + 1.3) / (n + 2.0); th = math.radians(a0 + (a1 - a0) * t); r = float(rad(t)); o = V3(math.cos(th), math.sin(th)); f = V3(-math.sin(th), math.cos(th)); I.thorn((*(o * (R + r * .80))[:2], 16.0), o * .95 + f * .60, 3.4 + r * .52, r * .26 + 1.0, .6, .04)
    carved('thorns', I, (-86, -86, 2), (86, 86, 30), ch, .5, least=20); tilt, K = math.radians(-14), 1.46; O_ = V3(-9.0, R + 6.4, 16.0); c_, s_ = math.cos(tilt), math.sin(tilt); W = lambda x, y, z=0.0: (O_[0] + (x * c_ - y * s_) * K, O_[1] + (x * s_ + y * c_) * K, O_[2] + z * K); D = lambda x, y: (x * c_ - y * s_, x * s_ + y * c_); H_ = Iron(3.0)
    H_.worm([W(-15, -11.0, -1), W(-5, -3.6, 0), W(5, .4, 1), W(15, 3.6, 1.5), W(26, 4.6, 1.5), W(32, 1.4, 1)], [9.6, 10.6, 9.4, 6.6, 4.8, 2.0], n=40); H_.worm([W(-11, -12, 0), W(-1, -14.0, 1), W(11, -15.6, 1.4), W(22, -14.4, 1.4), W(28, -11.4, 1.4)], [7.4, 6.0, 4.5, 3.5, 1.5], n=34)
    for p_, w, l, r, b in (((3, 7.0, 5), (-1, .26), 14.5, 4.2, .55), ((-6, 1.0, 8), (-1, -.04), 13.5, 3.7, .36)): H_.thorn(W(*p_), D(*w), l * K, r * K, b, .10)
    H_.worm([W(27.6, 3.4, 3.4), W(28.6, -2.4, 6.4), W(26.4, -8.0, 6.0)], [2.5, 2.2, .1], n=20); carved('head', H_, (-66, 14, -8), (52, 96, 42), ch, .42, least=40)
    for n_, m_, at, a_, b_, d_, w_ in (('throat', maw, (6, -7.0, -2.5), 13.0, 5.8, 6.0, -5), ('eye', eye, (8.0, 4.0, 8.2), 6.6, 3.9, 3.2, -12)):
        bpy.ops.mesh.primitive_uv_sphere_add(segments=48, ring_count=24, location=(0, 0, 0)); o = bpy.context.object; o.name = n_; k_ = math.radians(w_); ck, sk_ = math.cos(k_), math.sin(k_)
        for v in o.data.vertices: x, y, z = v.co; v.co = V3(*W(at[0] + x * a_ * ck - y * b_ * sk_, at[1] + x * a_ * sk_ + y * b_ * ck, at[2] + z * d_))
        o.data.materials.append(m_)
    own_space(sk, ch); ob = [o for o in bpy.context.scene.objects if o.type == 'MESH']
    for i in range(int(os.environ.get('ONLY', TURNS))):
        for o in ob: o.rotation_euler = (0, 0, -2 * math.pi * i / TURNS)
        shot(out, f'ouros{i}', 172, 172, PXS, samples=96, normals=False)
    for o in ob: o.rotation_euler = (0, 0, 0)
    shine_(sk, 1.0, out, 'ouros', 172, 172, PXS, samples=128, soft=((eye, 1.0),))
PXS = int(os.environ.get('PXS', 2))


if __name__ == '__main__':
    import time
    a = sys.argv[sys.argv.index('--') + 1:]; out = a[0].rstrip('/') + '/'; os.makedirs(out, exist_ok=True)
    for n in a[1:]: t = time.time(); globals()[n](out); print('made', n, round(time.time() - t, 1), flush=True)
