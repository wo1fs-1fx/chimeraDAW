# From the renders to what the interface loads: shadows cut off where the picture ends, strips that repeat cut to length, the light round every lamp, and for
# everything that is lit live which way it faces and how much it shines, in one picture. All of it as WebP in web/art.
#   python3 art/pack.py RENDERS web/art [group ...]        (needs Pillow and numpy; the groups are the functions below: sheets plates frames vines gauge altar meters speaker knobs keys bits module works flesh mark floor orbs icon)
import glob, os, sys
import numpy as np
from PIL import Image, ImageFilter
src, dst = sys.argv[1].rstrip('/') + '/', sys.argv[2].rstrip('/') + '/'
os.makedirs(dst, exist_ok=True)
L = lambda n: Image.open(src + n + '.png').convert('RGBA')
A = lambda im: np.asarray(im).astype(np.float32)
P = lambda a: Image.fromarray(np.clip(a, 0, 255).astype(np.uint8))
size = lambda im, w: im.resize((w, round(im.size[1] * w / im.size[0])), Image.LANCZOS)


def bloom(im, spread=(3, 9, 24), much=(1.0, .9, .8), core=1.0):              # a light as an eye sees it. To be added on top of what is there
    a = A(im); rgb = a[..., :3] * a[..., 3:] / 255; o = rgb * core
    for s, k in zip(spread, much): o += A(P(rgb).filter(ImageFilter.GaussianBlur(s))) * k
    o = np.clip(o, 0, 255); al = o.max(axis=2, keepdims=True); return P(np.concatenate([o * 255 / np.maximum(al, 1), al], axis=2))         # as see-through as it is dark: the canvas it lands on is see-through too


def clean(im, edge):                                            # a shadow ends before its picture does
    a = A(im); h, w = a.shape[:2]; y, x = np.mgrid[0:h, 0:w]; d = np.minimum(np.minimum(x, w - 1 - x), np.minimum(y, h - 1 - y)); a[..., 3] = np.clip((a[..., 3] - 7) * 255 / 248, 0, 255) * np.clip(d / edge, 0, 1); return P(a)


def grade(im, sat=.86, warm=(1.02, 1.0, .97)):                     # the cold light a little less blue, so that the red has nothing to argue with
    a = A(im); g = a[..., 0] * .30 + a[..., 1] * .59 + a[..., 2] * .11; red = np.clip((a[..., 0] - a[..., 2]) / 40, 0, 1)[..., None]; s = sat + (1 - sat) * red; a[..., :3] = (g[..., None] + (a[..., :3] - g[..., None]) * s) * warm; return P(a)


def ease(x): x = np.clip(x, 0, 1); return x * x * (3 - 2 * x)
def crimson(im, k=.45, to=.90, pull=.5):                         # film turns a strong red light to coral. This turns it back to blood. Rust, amber and everything grey stay as they are
    if im.mode not in ('RGB', 'RGBA'): return im
    v = A(im); r, g, b = (v[..., i] / 255 for i in range(3)); mx = np.maximum(np.maximum(r, g), b); mn = np.minimum(np.minimum(r, g), b); c = mx - mn; s = c / np.maximum(mx, 1e-6); on = (r >= g) & (g >= b)
    h = np.where(on, (g - b) / np.maximum(c, 1e-6) * 60, 99); w = ease((s - .34) / .22) * ease((15.5 - h) / 5.5) * on; n = mx * (1 - np.where(s < to, s + (to - s) * pull * w, s))
    v[..., 1] = np.where(w > 0, n + (mx - n) * h * (1 - w * (1 - k)) / 60, g) * 255; v[..., 2] = np.where(w > 0, n, b) * 255; return P(v + .5)


def put(name, im, q=88, **k):
    if not name.startswith(('orb_', 'floor_')) and not name.endswith('_n'): im = crimson(im)
    im.save(dst + name + '.webp', quality=q, method=6, **k); SIZE.append(os.path.getsize(dst + name + '.webp')); print(f'{name:12s} {im.size[0]}x{im.size[1]}  {SIZE[-1] / 1024:6.0f} KB')
SIZE = []


def way(name, shine, crop=None, fit=None, q=90, fade=None):        # red and green: which way it faces. blue: how much it shines. see-through where there is nothing
    a = A(L(name + '_n')); a[..., 2] = shine * 255; im = P(a)
    if crop: im = im.crop(crop)
    if fade is not None: a = A(im); a[..., 3] *= fade; im = P(a)
    if fit: im = size(im, fit)
    put(name + '_n', im, q, alpha_quality=90)


def part(name, shine=None, edge=12, crop=None, fit=None, q=90, raw=False, fade=None):
    im = grade(L(name)); im = im if raw else clean(im, edge)
    if crop: im = im.crop(crop)
    if fade is not None: a = A(im); a[..., 3] *= fade; im = P(a)
    if fit: im = size(im, fit)
    put(name, im, q, alpha_quality=95)
    if shine is not None: way(name, shine, crop, fit, fade=fade)


def sheets():
    for n, s in (('steel', .10), ('bone', .08)): put(n, grade(L(n)).convert('RGB'), 86); way(n, s, q=86)
def plates():                                                   # only their rims: the middle is cut from the sheets
    for n in ('plate', 'plate2', 'rail'):
        im = grade(L(n)); w, h = im.size; y, x = np.mgrid[0:h, 0:w] / 2.0; d = np.minimum(np.minimum(x, w / 2 - x), np.minimum(y, h / 2 - y)) - 10; f = np.clip(1 - (d - 12) / 30, 0, 1); f = f * f * (3 - 2 * f); a = A(clean(im, 12)); a[..., 3] *= f; put(n, P(a), 88, alpha_quality=92); way(n, .12, fade=f)
def frames():
    part('thorns', 1.0, 18); part('bezel', .45, 14); part('lip', .5, 12)
def vines():                                                    # both repeat after 256 points; what hangs over at their ends is cut off
    part('vine_h', 1.0, crop=(36, 0, 804, 144), raw=True); part('vine_v', 1.0, crop=(0, 36, 144, 804), raw=True); part('boss', 1.0, 16)
    part('tube', .35, crop=(48, 0, 1072, 104), raw=True); 
    a = A(L('tube_lit')); d = np.abs(np.arange(a.shape[0]) - a.shape[0] / 2)[:, None]; hot = np.exp(-(d / 3.6) ** 2); on = a[..., 0] > 200; a[..., 1] = np.where(on, 22 + 78 * hot, a[..., 1] * .4); a[..., 2] = np.where(on, 16 + 70 * hot, a[..., 2] * .4)        # red, and white-hot along the middle
    put('tube_lit', bloom(P(a), (3, 9, 24), (.5, .5, .6), 1.0).crop((36, 0, 804, 180)), 84); part('spikes', 1.0, crop=(36, 0, 804, 132), raw=True)
def gauge():
    part('skull', 1.0, 10); part('jaw', None, 10); part('gring', .5, 20); put('dial', L('dial'), 90, alpha_quality=95)
    for n, m in (('skull_eyes', (.30, .28, .26)), ('skull_gem', (.28, .24, .20)), ('skull_dial', (.12, .10, .10))):
        a = A(L(n)); v = a[..., 0:1] / 255; a[..., 1:2] *= .18 + .62 * v ** 3; a[..., 2:3] *= .08 + .52 * v ** 4; put(n, bloom(P(a), (3, 10, 28), m, .85), 84)          # red all the way up, and white only where it is hottest
def altar():                                                    # fine ones, for a whole page: the skull that holds the gauge, and the two speakers beside it
    for n, e in (('skull_hi', 20), ('jaw_hi', 20), ('gring_hi', 40), ('spk_hi', 60)): put(n, grade(clean(L(n), e)), 86, alpha_quality=90)
    put('dial_hi', L('dial_hi'), 88, alpha_quality=92); n = 480; s = Image.new('RGBA', (n * 4, n)); [s.paste(size(grade(L(f'cone_{i}_hi')), n), (k * n, 0)) for k, i in enumerate((0, 2, 5, 7))]; put('cone_hi', s, 86, alpha_quality=90)
def meters(): part('vu', .4, 14); put('vuface', L('vuface').convert('RGB'), 90)
def speaker():
    part('spk', .7, 24); n = 260; s = Image.new('RGBA', (n * 8, n)); [s.paste(size(grade(L(f'cone_{i}')), n), (i * n, 0)) for i in range(8)]; put('cone', s, 88, alpha_quality=92)
def knobs():
    n = 160; strip = Image.new('RGBA', (n * 10, n))
    for i in range(10): strip.paste(size(grade(clean(L('knob_%02d' % i), 24)), n), (i * n, 0))
    put('knobs', strip, 90, alpha_quality=95); put('pointer', size(bloom(L('pointer'), (2, 5, 12), (.5, .4, .3)), n), 88); part('bigknob', None, 24)
def keys():
    for n in ('key', 'keydown'): part(n, None, 14)
    for n in ('keyon', 'keywait'): put(n, clean(L(n), 14), 90, alpha_quality=95)
    part('cap', None, 16); a = A(L('cap_lit')); a[..., 1:3] *= .6; put('cap_lit', bloom(P(a), (3, 8, 18), (.7, .6, .5)), 86)
def bits():
    part('screw', .9, 8); part('hex', .9, 8); part('lens', None, 8); part('vent', .4, 14); part('grip_h', .9, 12); part('grip_v', .9, 12); part('name', 1.0, 14)
def mark():
    put('mark', clean(L('mark'), 24), 92, alpha_quality=95)
    for i in range(3): put(f'mark_{i}', bloom(L(f'mark_{i}'), (4, 14, 34), (.4, .5, .6), .85), 82)
def module():
    part('module', None, 40); put('module_top', bloom(L('module_top'), (4, 14, 40), (.9, .8, .9)), 80); put('module_port', bloom(L('module_port'), (3, 9, 22), (.8, .7, .7)), 80)
def floor():                                                    # the wall of the board: which way it faces and how high it is, kept exactly, because the height says which plate a spot belongs to
    put('floor_n', Image.open(src + 'floor_n.png').convert('RGB'), 100, lossless=True); put('floor_ao', Image.open(src + 'floor_ao.png').convert('RGB'), 90)
def works():                                                    # what moves with the music: the valves, the reel, the lever, the scope, the key wheel and the thermometer
    def red(n, spread, much, core=.9): a = A(L(n)); v = a[..., 0:1] / 255; a[..., 1:2] *= .16 + .64 * v ** 3; a[..., 2:3] *= .08 + .52 * v ** 4; put(n, bloom(P(a), spread, much, core), 84)          # red all the way up, and white only where it is hottest
    part('valve', .7, 10); red('valve_lit', (3, 9, 22), (.55, .5, .45)); part('thermo', .5, 10); red('thermo_lit', (2, 6, 16), (.5, .4, .35), 1.0)
    part('lever', .5, 12); w, h = 192, 496; s = Image.new('RGBA', (w * 7, h))          # the arm from up to down, seven pictures side by side, each cut to the 48 by 124 points in the middle of the plate that it moves in (4 pixels a point)
    [s.paste(grade(clean(L(f'lever_{i}'), 10)).crop((56, 84, 56 + w, 84 + h)), (i * w, 0)) for i in range(7)]; put('levers', s, 90, alpha_quality=92)
    part('reel', .55, 16); put('reel_face', L('reel_face'), 90, alpha_quality=95); put('reel_wheel', grade(L('reel_wheel')), 90, alpha_quality=95); part('reel_hub', .9, 8); part('scope', .5, 14); part('wheel', .5, 14)
def flesh():                                                    # what the Remix page is made of: the mouth and its three rings of fangs, the jars and what is kept in them, the pipe, the keys, the fader and the tube's bezel
    def red(n, spread, much, core=.9): a = A(L(n)); v = a[..., 0:1] / 255; a[..., 1:2] *= .14 + .62 * v ** 3; a[..., 2:3] *= .07 + .50 * v ** 4; put(n, bloom(P(a), spread, much, core), 82)
    part('mouth', .9, 18, q=88); [put(n, grade(clean(L(n), 5)), 88, alpha_quality=92) for n in ('mouth_a', 'mouth_b', 'mouth_c')]; part('jar', .8, 14, q=88); put('jar_glass', grade(L('jar_glass')), 84, alpha_quality=92)
    for n in ('heart', 'guts', 'tongue', 'brain', 'hand', 'ribs', 'eye'): put('org_' + n, grade(clean(L('org_' + n), 6)), 88, alpha_quality=92); red(f'org_{n}_lit', (2, 6, 16), (.5, .45, .4))
    part('pipe', .9, crop=(36, 0, 804, 132), raw=True, fade=np.clip((131 - np.arange(132)) / 40, 0, 1)[:, None] ** 1.5);          # its shadow is longer than the tile: it runs out before the edge
    part('tee', .8, 8); part('goo', 1.0, crop=(36, 30, 804, 192), raw=True); part('rkey', .6, 14); put('rkey_on', grade(clean(L('rkey_on'), 14)), 88, alpha_quality=92); part('crt', .6, 18, q=86)
    part('xcap', None, 14); a = A(L('xcap_lit')); a[..., 1:3] *= .55; put('xcap_lit', bloom(P(a), (3, 9, 22), (.7, .6, .5)), 84)
def deck():                                                     # the Deck on the Visuals page: what turns, the record it turns under, the arm and its eyes, what that stands on, and the two buttons
    for n, e in (('deck_base', 16), ('deck_saw', 6), ('deck_label', 6), ('deck_arm', 8), ('deck_turret', 14), ('deck_btn', 14), ('deck_btn_on', 14)): put(n, grade(clean(L(n), e)), 88, alpha_quality=93)
    put('deck_rec', grade(L('deck_rec')), 88, alpha_quality=92); 
    for n, s in (('deck_arm_lit', (3, 10, 26)), ('deck_base_lit', (4, 12, 30))): a = A(L(n)); a[..., 1:3] *= .5; put(n, bloom(P(a), s, (.8, .7, .6)), 84)
def bank():                                                     # the Board's keyboard and what holds its glass rods
    for n in ('kc', 'kc_dn'): part(n, None, 14)
    put('kc_on', clean(L('kc_on'), 14), 90, alpha_quality=95); part('bank', .6, 20, q=86); part('rod', None, 8)
def face():                                                     # the skull for the broadcast. Grey is all it needs: how light it is, and where it is
    for n in ('tv_skull', 'tv_jaw'): a = A(L(n)); v = np.clip((a[..., :3] @ np.array([.3, .6, .1])) * 1.25, 0, 255); q = np.clip((a[..., 3] - 150) / 105, 0, 1); v = 255 * np.clip((v / 255 - .04) / .80, 0, 1) ** .62; put(n, P(np.dstack([v, v, v, q * 255])), 86, alpha_quality=90)
def icon():                                                     # the app's own icon, at every size a Mac asks for
    import subprocess, tempfile
    im = crimson(clean(L('icon'), 60)); root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    with tempfile.TemporaryDirectory(suffix='.iconset') as d:
        for s in (16, 32, 128, 256, 512):
            for k in (1, 2): im.resize((s * k, s * k), Image.LANCZOS).save(f"{d}/icon_{s}x{s}{'@2x' if k == 2 else ''}.png")
        subprocess.run(['iconutil', '-c', 'icns', d, '-o', root + '/host/icon.icns'], check=True)
    im.resize((256, 256), Image.LANCZOS).save(root + '/web/icon.png'); os.makedirs(root + '/docs/images', exist_ok=True); im.resize((512, 512), Image.LANCZOS).save(root + '/docs/images/icon.png'); print('icon')
def orbs():
    for k in os.environ.get('ORBS', 'frost thin heat dust static fog ripple strobe warp void screw tape pump half roll spin').split():          # ORBS="screw tape": only those
        f = sorted(glob.glob(src + f'orb_{k}_*.png')); assert len(f) == 48, (k, len(f)); n = 144; s = Image.new('RGBA', (n * 8, n * 6))
        for i, p in enumerate(f): s.paste(Image.open(p).convert('RGBA'), (i % 8 * n, i // 8 * n))
        put('orb_' + k, s, 82, alpha_quality=90)


for x in sys.argv[3:] or ('sheets', 'plates', 'frames', 'vines', 'gauge', 'altar', 'meters', 'speaker', 'knobs', 'keys', 'bits', 'module', 'works', 'flesh', 'deck', 'face', 'bank', 'mark', 'floor', 'orbs', 'icon'): globals()[x]()
print(f'{sum(SIZE) / 1048576:.1f} MB')
