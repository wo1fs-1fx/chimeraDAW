# The Board's keyboard: worn black keycaps with red light under them, the same cap pressed and lit, the trough they stand in, and the clamps that hold the
# glass rods beside them. Photographed like everything in iron.py.
#   /Applications/Blender.app/Contents/MacOS/Blender -b --factory-startup -P art/bank.py -- OUTDIR caps bank rod
# `zsh art/make.sh` renders them with everything else and packs them into web/art. One unit is one point on the screen, seen from straight above.
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from flesh import *


def field(name, w, h, z, m, n=(232, 156)):                      # a mesh as high at every place as z says, straight up from a rectangle
    x, y = np.meshgrid(np.linspace(-w / 2, w / 2, n[0]), np.linspace(-h / 2, h / 2, n[1])); q, yy = z(x, y); i = np.arange(n[0] * n[1]).reshape(n[1], n[0]); keep = q > .02; f = np.stack([i[:-1, :-1], i[:-1, 1:], i[1:, 1:], i[1:, :-1]], -1).reshape(-1, 4); f = f[keep.reshape(-1)[f].any(1)]
    me = bpy.data.meshes.new(name); me.from_pydata(np.stack([x, yy, q], -1).reshape(-1, 3).tolist(), [], f.tolist()); return put(me, name, m, True)


def caps(out):                                                  # 48 by 32, eight round it for the shadow. What is higher is pushed up the page, so that the front of a key can be seen from above
    W2, H2, R = 47.0, 31.0, 4.4
    for name in ('kc', 'kc_dn', 'kc_on'):
        on, down = name == 'kc_on', name == 'kc_dn'; night(1.5, .75, 1.7, fill=1.1); top = 5.4 if down else 9.4
        def z(x, y):
            dx, dy = np.abs(x) - (W2 / 2 - R), np.abs(y) - (H2 / 2 - R); d = R - np.hypot(np.maximum(dx, 0), np.maximum(dy, 0)) - np.minimum(np.maximum(dx, dy), 0)          # how far in from the edge
            t = np.clip(d / 3.3, 0, 1); side = np.where(d > 0, .13 + .87 * (1 - (1 - t) ** 2.3), 0); lip = np.clip((d - 3.0) / 2.6, 0, 1); bowl = (1 - np.clip(np.abs(y) / (H2 / 2 - 3.2), 0, 1) ** 2) * lip * lip * (3 - 2 * lip); q = top * side - 1.35 * bowl; return q, y + np.maximum(q, 0) * (.10 if down else .20)
        if on:
            m = bpy.data.materials.new('lens'); T = Tree(m); c = ((T.x / (W2 * .60)) ** 2 + ((T.y - 1.6) / (H2 * .62)) ** 2) ** .5; g = (1 - c * .62).sat(); up = ((T.z - 5.6) / 3.0).sat()
            T.into(Base_Color=(.09, .0028, .001), Roughness=.22, Emission_Color=T.mix(g, (1, .0035, .001), (1, .046, .016)), Emission_Strength=(g ** 1.5 * .72 + .12) * (up * .88 + .12), Coat_Weight=.8, Coat_Roughness=.08)
        else: m = iron('k', paint=(.022, .023, .024) if down else (.040, .042, .043), bare=(.55, .56, .57), rough=.40, wear=.85, rust=.0, scratch=.7, spots=.25, stain=.2, reach=.8, dirt=.30)
        field('cap', W2 + 1, H2 + 1, z, m); shot(out, name, 64, 48, 4, normals=False, samples=128)


def bank(out):                                                  # what they stand in: a frame of steel with a claw at every corner, and a floor that the light comes up from
    night(1.4, .5, 1.6, fill=1.0); W2, H2 = 124, 84; ir = iron('w', paint=(.060, .062, .063), bare=(.55, .56, .56), wear=1.2, rust=.45, reach=1.6); slab('frame', cutr(W2, H2, 7), [(0, 0), (0, 3.2), (.7, 4.5), (1.5, 5.0), (4.2, 5.0), (5.1, 4.3), (5.8, 1.5), (6.0, .3)], ir, cap=False, smooth=False)
    m = bpy.data.materials.new('floor'); T = Tree(m); q = T.noise(.05, 5, .6, seed=3); T.into(Base_Color=(.012, .0065, .006), Roughness=.6, Emission_Color=(1, .012, .004), Emission_Strength=q * .050 + .016); slab('floor', outline(W2 - 10, H2 - 10, .2), [(0, .1), (0, .4)], m, smooth=False); ch = chrome('c', v=.60, rough=.14, dirt=.7, rust=.08, beaten=.3); I = Iron(1.2)
    for sx in (-1, 1):
        for sy in (-1, 1): x, y = sx * (W2 / 2 - 4.4), sy * (H2 / 2 - 4.4); I.worm([(x + sx * 5, y + sy * 5, 3), (x + sx * 1, y + sy * 1, 7), (x - sx * 5, y - sy * 4.4, 8.6), (x - sx * 11, y - sy * 6, 6.6)], [3.0, 3.4, 2.2, .25], n=24); I.thorn((x + sx * 1, y, 6), (sx * .2, sy), 7.5, 2.4, -sx * sy * .6, .1); I.thorn((x, y + sy * 1, 6), (sx, sy * .2), 7.5, 2.4, sx * sy * .6, .1)
    carved('claws', I, (-76, -56, -2), (76, 56, 14), ch, .28, least=20); shot(out, 'bank', W2 + 20, H2 + 20, 4)


def rod(out):                                                   # what holds a glass rod at both its ends: a block, a ring round the glass, and three fingers along it. The two halves of the picture are the two ends
    night(1.25, .45, 1.3, fill=.9); ch = chrome('c', v=.62, rough=.13, dirt=.7, rust=.10, beaten=.3); ir = iron('w', paint=(.040, .042, .043), bare=(.52, .53, .53), wear=1.2, rust=.42, reach=1.2); I = Iron(.8)
    for s in (-1, 1):
        x = s * 28; slab('block', cutr(9.4, 23.4, 2.2, cx=x - s * 4.7), [(0, 0), (0, 8.4), (.5, 9.6), (1.2, 10.2), (3.0, 10.2)], ir, smooth=False); screw_(x - s * 4.7, 0, 10.2, 2.5, ch, s * 28 + 12, 1)
        for k, (y, z) in enumerate(((7.7, 6.4), (0, 10.6), (-7.7, 6.4))): I.worm([(x - s * 8.5, y, z), (x - s * 13.0, y * 1.02, z + 1.1), (x - s * 18.5, y * .93, z + .7), (x - s * (24.5 if k == 1 else 22.5), y * .80, z - .4)], [2.0, 1.75, 1.05, .16], n=22)
        for k in range(26): a, b = math.pi * k / 26, math.pi * (k + 1) / 26; I.worm([(x - s * 11.2, 10.9 * math.cos(a), 10.9 * math.sin(a)), (x - s * 11.2, 10.9 * math.cos(b), 10.9 * math.sin(b))], [1.75, 1.75], n=3)
    carved('hold', I, (-31, -15, -1), (31, 15, 16), ch, .20, least=20); shot(out, 'rod', 64, 34, 5, normals=False, samples=128)


if __name__ == '__main__':
    import time
    a = sys.argv[sys.argv.index('--') + 1:]; out = a[0].rstrip('/') + '/'; os.makedirs(out, exist_ok=True)
    for n in a[1:]: t = time.time(); globals()[n](out); print('made', n, round(time.time() - t, 1), flush=True)
