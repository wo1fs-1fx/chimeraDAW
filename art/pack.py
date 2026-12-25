# From the renders to what the interface loads: shadows cut off where the picture ends, strips that repeat cut to length, the light round every lamp, and for
# everything that is lit live which way it faces and how much it shines, in one picture. All of it as WebP in web/art.
#   python3 art/pack.py RENDERS web/art [group ...]        (needs Pillow and numpy; the groups are the functions below: sheets plates frames vines gauge altar meters speaker knobs keys bits module works flesh mark floor orbs icon irons)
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


def soft(im, far=130):                                          # the jaw's shadow reaches past the edge of its picture, and would end there like a box: it alone fades out long before, the metal stays as it is
    a = A(im); h, w = a.shape[:2]; y, x = np.mgrid[0:h, 0:w]; t = np.clip(np.minimum(np.minimum(x, w - 1 - x), h - 1 - y) / far, 0, 1); dark = np.clip((165 - a[..., 3]) / 30, 0, 1) * np.clip((60 - a[..., :3].max(-1)) / 30, 0, 1); a[..., 3] = a[..., 3] * (1 - dark * (1 - t * t * (3 - 2 * t))); return P(a)


def grade(im, sat=.86, warm=(1.02, 1.0, .97)):                     # the cold light a little less blue, so that the red has nothing to argue with
    a = A(im); g = a[..., 0] * .30 + a[..., 1] * .59 + a[..., 2] * .11; red = np.clip((a[..., 0] - a[..., 2]) / 40, 0, 1)[..., None]; s = sat + (1 - sat) * red; a[..., :3] = (g[..., None] + (a[..., :3] - g[..., None]) * s) * warm; return P(a)


def ease(x): x = np.clip(x, 0, 1); return x * x * (3 - 2 * x)
def crimson(im, k=.45, to=.90, pull=.5):                         # film turns a strong red light to coral. This turns it back to blood. Rust, amber and everything grey stay as they are
    if im.mode not in ('RGB', 'RGBA'): return im
    v = A(im); r, g, b = (v[..., i] / 255 for i in range(3)); mx = np.maximum(np.maximum(r, g), b); mn = np.minimum(np.minimum(r, g), b); c = mx - mn; s = c / np.maximum(mx, 1e-6); on = (r >= g) & (g >= b)
    h = np.where(on, (g - b) / np.maximum(c, 1e-6) * 60, 99); w = ease((s - .34) / .22) * ease((15.5 - h) / 5.5) * on; n = mx * (1 - np.where(s < to, s + (to - s) * pull * w, s))
    v[..., 1] = np.where(w > 0, n + (mx - n) * h * (1 - w * (1 - k)) / 60, g) * 255; v[..., 2] = np.where(w > 0, n, b) * 255; return P(v + .5)


def put(name, im, q=88, own=False, **k):                         # own: its colour was made here, on purpose, and crimson stays out of it
    if not own and not name.startswith(('orb_', 'floor_')) and not name.endswith('_n'): im = crimson(im)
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
    for n, e in (('skull_hi', 20), ('jaw_hi', 20), ('gring_hi', 40), ('spk_hi', 60)): put(n, grade(clean(soft(L(n)) if n == 'jaw_hi' else L(n), e)), 86, alpha_quality=90)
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
def icon():                                                     # the icon of Red Chrome, at every size a Mac asks for. The one the app ships with is drawn by icon.py
    import subprocess, tempfile
    im = crimson(clean(L('icon'), 60)); root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    with tempfile.TemporaryDirectory(suffix='.iconset') as d:
        for s in (16, 32, 128, 256, 512):
            for k in (1, 2): im.resize((s * k, s * k), Image.LANCZOS).save(f"{d}/icon_{s}x{s}{'@2x' if k == 2 else ''}.png")
        subprocess.run(['iconutil', '-c', 'icns', d, '-o', root + '/host/red.icns'], check=True)
    os.makedirs(root + '/docs/images', exist_ok=True); im.resize((160, 160), Image.LANCZOS).save(root + '/docs/images/icon-red.png', optimize=True); print('icon')
def orbs():
    for k in os.environ.get('ORBS', 'frost thin heat dust static fog ripple strobe warp void screw tape pump half roll spin').split():          # ORBS="screw tape": only those
        f = sorted(glob.glob(src + f'orb_{k}_*.png')); assert len(f) == 48, (k, len(f)); n = 144; s = Image.new('RGBA', (n * 8, n * 6))
        for i, p in enumerate(f): s.paste(Image.open(p).convert('RGBA'), (i % 8 * n, i // 8 * n))
        put('orb_' + k, s, 82, alpha_quality=90)


# The hardware (art/irons.py). What glows there was photographed in grey, and gets its colour here: red, amber or white-hot, each darker, purer and redder where there is less of it
HEAT = dict(red=((0, 0, 0), (92, 4, 2), (176, 12, 6), (238, 30, 18), (253, 50, 33)), amb=((0, 0, 0), (112, 18, 3), (212, 66, 8), (250, 132, 20), (255, 176, 48)), hot=((0, 0, 0), (96, 8, 3), (224, 50, 24), (255, 134, 72), (255, 238, 206)),
    hit=((0, 0, 0), (96, 8, 5), (224, 46, 32), (255, 70, 53), (255, 106, 84), (255, 160, 138), (255, 238, 220)))          # hit: the white heat of a pad or a key that was just struck, by way of coral as in the lamps of the pictures (measured: blue is three quarters of green on the way, never yellow). It is laid on nearly twice, see glow in web/js/irons.js
def heat(im, kind='red', gain=1.0, power=2.0, spread=(2, 6, 16), much=(.30, .30, .30), soft=20):          # power: a photograph holds the root of the light. What it throws round itself only shows where it is dark: light on light would wash its colour out. White heat comes from deep inside: it is blurred by `soft`, and only a little of the dirt shows in it
    a = A(im); v = np.clip((a[..., :3].max(2) * a[..., 3] / 65025) ** power * gain, 0, 1)
    if kind in ('hot', 'hit'): d = A(P(v * 255).filter(ImageFilter.GaussianBlur(soft))) / 255; v = np.clip(d * 1.12, 0, 1) ** 1.35 * np.clip(.72 + .30 * v / np.maximum(d, .05), 0, 1.1) * np.clip(v * 6, 0, 1)
    r = np.array(HEAT[kind], np.float32); o = np.dstack([np.interp(v, (0, .13, .38, .70, 1) if len(r) == 5 else (0, .13, .38, .55, .70, .85, 1), r[:, i]) for i in range(3)]).astype(np.float32); b = sum(A(P(o).filter(ImageFilter.GaussianBlur(s))) * k for s, k in zip(spread, much)); o = o + b * (1 - o.max(2, keepdims=True) / 255); al = o.max(2, keepdims=True); return P(np.concatenate([o * 255 / np.maximum(al, 1), al], 2))
def both(im, hot, k): a, b = ((lambda q: q[..., :3] * q[..., 3:] / 255)(A(i)) for i in (im, hot)); o = np.clip(a + b * k, 0, 255); al = o.max(2, keepdims=True); return P(np.concatenate([o * 255 / np.maximum(al, 1), al], 2))          # red and white heat in one picture, for what never changes how strong it is
# A part that is laid end to end (web/js/irons.js, chain): a pixels of end, then a period, then the other end. Where one period meets the next, and the last one the end, they go over into each other
def loop(im, a, per, lie=1, over=18):
    m = A(im); m[..., :3] *= m[..., 3:] / 255; m = m if lie else m.swapaxes(0, 1); o = m.copy(); w = np.linspace(0, 1, over)[None, :, None]; b = a + per; o[:, b - over:b] = m[:, b - over:b] * (1 - w) + m[:, a - over:a] * w; o[:, b:b + over] = m[:, a:a + over] * (1 - w) + m[:, b:b + over] * w; o = o if lie else o.swapaxes(0, 1); o[..., :3] /= np.maximum(o[..., 3:] / 255, 1e-3); return P(o)
LOOPS = dict(slot=(200, 304, 0), slot_h=(200, 304, 1), vt=(224, 224, 0), vt_h=(224, 224, 1), tun=(288, 768, 1), tun_f=(288, 768, 1))
def irons():
    def L(n, load=globals()['L']): b = n[:-4] if n.endswith('_lit') else n[:-2] if n.endswith('_n') else n; return loop(load(n), *LOOPS[b]) if b in LOOPS else load(n)
    def glow(n, kinds=('red', 'amb', 'hot'), fit=None, q=84, **k): [put(f'ir_{n}_{c}', size(heat(L(n + '_lit'), c, **k), fit) if fit else heat(L(n + '_lit'), c, **k), q, alpha_quality=88) for c in kinds]
    def struck(n, **k): glow(n, ('red', 'amb'), **k); put(f'ir_{n}_hot', heat(L(n + '_lit'), 'hit', **k), 84, own=True, alpha_quality=88)
    def piece(n, shine=None, edge=12, q=88, k=None): im = grade(clean(L(n), edge) if edge else L(n)); put('ir_' + n, lift(im, k) if k else im, q, alpha_quality=92); (iway(n, shine) if shine is not None else None)
    def iway(n, shine, q=88): a = A(L(n + '_n')); a[..., 2] = shine * 255; put('ir_' + n + '_n', P(a), q, alpha_quality=88)
    piece('pad', .35, 24); piece('pad_b', .35, 24); piece('pad_dn', None, 24); struck('pad'); struck('pad_dn'); piece('tray', .45, 20); piece('sock', .55, 14)
    for n in ('fader', 'fader_h'): piece(n, None, 20); glow(n, ('red', 'hot'), spread=(4, 11, 28), much=(.7, .55, .45), soft=2, power=1.4)
    piece('slot', .8, 16); piece('slot_h', .8, 16)
    piece('col', .5, 16); piece('col_f', .85, 0)
    piece('tun', .45, 16); piece('tun_f', .8, 0, q=84); piece('needle', None, 10)
    a = A(L('tun_lit')); h, w = a.shape[:2]; u = (np.arange(h) / 3 - 21) / 50; e = np.clip(np.minimum(u, 1 - u) / .20, 0, 1); x = np.arange(w); m = np.clip((np.minimum(x, w - 1 - x) - 195) / 85, 0, 1); d = (.31 * e * e * (3 - 2 * e) - .16 * np.exp(-((u - .60) / .07) ** 2))[:, None] * (m * m * (3 - 2 * m))[None]; a[..., :3] *= (1 - d)[..., None]; put('ir_tun_red', both(heat(P(a), 'red', spread=(2,), much=(0,)), heat(P(a), 'hot', spread=(2,), much=(0,), soft=3), .42), 84, alpha_quality=88)          # its glass burns along its two edges and round the lamps at its ends, and is darker behind what is written on it
    for n, l in (('vt', 0), ('vt_h', 1)):          # its hot core outshines the wires in front of it, so it is drawn out along the tube
        piece(n, .7, 20, q=84); glow(n, ('red',), spread=(2, 6, 16), gain=1.10, power=1.7); a = A(L(n + '_lit')); v = a[..., :3] * a[..., 3:] / 255; e = np.cumsum(np.pad(v, ((19, 18), (0, 0), (0, 0)) if not l else ((0, 0), (19, 18), (0, 0)), mode='edge'), axis=l); v = (e[37:] - e[:-37] if not l else e[:, 37:] - e[:, :-37]) / 37; v = np.concatenate([np.zeros_like(v[:1]), v]) [:a.shape[0]] if not l else np.concatenate([np.zeros_like(v[:, :1]), v], 1)[:, :a.shape[1]]; a[..., :3] = np.clip(v * 1.25, 0, 255); a[..., 3] = 255; put('ir_' + n + '_hot', heat(P(a), 'hot', soft=5, gain=1.1, power=1.9), 84, alpha_quality=88)
    piece('tub', .5, 8); put('ir_tub_g', L('tub_g'), 60, alpha_quality=52); [put(f'ir_{n}', size(L(n), 400), 72, alpha_quality=78) for n in ('tub_c', 'tub_d')]; piece('tub_s', .7, 14); piece('tub_b', .6, 14); glow('tub_b', ('red',), spread=(3, 8, 20), gain=1.1, power=1.6)
    y, x = np.mgrid[0:552, 0:808] / 2.0; f = np.clip(1 - (np.minimum(np.minimum(x, 404 - x), np.minimum(y, 276 - y)) - 36) / 32, 0, 1); f = f * f * (3 - 2 * f)          # of the enamel plate only its rim: it fades into the sheet it is laid on
    a = A(grade(clean(L('side'), 12))); a[..., 3] *= f; put('ir_side', P(a), 84, alpha_quality=88); a = A(L('side_n')); a[..., 2] = .26 * 255; a[..., 3] *= f; put('ir_side_n', P(a), 84, alpha_quality=84)
    piece('dirt', .6, 8); piece('brace', .7, 14); a = A(L('grime')); a[..., 3] *= f; put('ir_grime', P(a), 58, alpha_quality=50)
    for n, c, k in (('ouro', 344, .30), ('ouros', 108, .9)):          # the snake, in the eight positions of its turn: four beside each other, two rows
        def rounded(im): a = A(im); h = a.shape[0]; y, x = np.mgrid[0:h, 0:h] / h - .5; f = np.clip((.5 - np.hypot(x, y)) / .13, 0, 1); f = f * f * (3 - 2 * f); v = np.clip((a[..., 3] / 255 - .75) / .2, 0, 1); a[..., 3] *= f + (1 - f) * v; return P(a)          # its shadow ends in a circle, and not in a square
        S = Image.new('RGBA', (c * 4, c * 2)); [S.paste(size(lift(grade(rounded(L(f'{n}{i}'))), k), c).filter(ImageFilter.UnsharpMask(1.0, 60, 2)), (i % 4 * c, i // 4 * c)) for i in range(8)]; put('ir_' + n, S, 84, alpha_quality=86); glow(n, ('red', 'hot'), fit=c, spread=(2, 7, 24), much=(.10, .08, .16), gain=.98, power=2.3, soft=1)
    piece('hose', .85, 12); piece('wire', .85, 10)
    piece('block', .55, 24); piece('block_dn', None, 24); struck('block', spread=(3, 8, 22), gain=.96, power=1.8, soft=14); struck('block_dn', spread=(3, 8, 22), gain=.96, power=1.8, soft=14)


# The sixteen of art/heads, small, in the order of the keys they stand on: once with their lights out, and once nothing but their lights
HEADS = 'memento wolf machine lion oni mask cyclops janus bat hornet cobra king screamer ram lamprey raven jester kraken doctor minotaur helm'.split()          # and five more since 0.13. Eight to a row, in the order of HEAD in web/js/faces.js
def heads(cell=208):
    S, G = (Image.new('RGBA', (cell * 8, cell * -(-len(HEADS) // 8))) for _ in 'ab')
    for i, n in enumerate(HEADS):
        at = (i % 8 * cell, i // 8 * cell); a = A(grade(size(L('heads/' + n), cell))); v = np.clip(a[..., :3] / 255, 0, 1); a[..., :3] = 255 * np.clip(1.22 * v ** .80, 0, 1); S.paste(P(a).filter(ImageFilter.UnsharpMask(1.1, 70, 2)), at)          # small things need more light than large ones
        G.paste(bloom(crimson(size(L(f'heads/{n}_l'), cell)), (2, 6), (.55, .40), 1.1), at)
    put('heads', S, 88, alpha_quality=92); put('heads_lit', G, 86, alpha_quality=90)


# The DJ page's chrome (art/heads/photo.py): which part of the photograph is kept, how wide it becomes, and how much light it is given. Small things need more light than large ones
CHROME = dict(ring=((24, 24, 876, 876), 800, .35), frame=((30, 193, 870, 707), 700, .5), coffin=((163, 30, 737, 871), 176, 1), claw=((213, 30, 687, 870), 260, .8), heart=((130, 30, 770, 870), 230, .7), cage=((62, 30, 838, 871), 320, .7),
              dagger=((281, 30, 619, 871), 210, .8), key=((230, 30, 670, 871), 170, 1), star=((145, 30, 755, 873), 180, 1), talon=((30, 61, 870, 839), 420, .6), seat=((36, 36, 864, 864), 260, 1), lid=((36, 36, 864, 864), 260, 1), nails=((36, 36, 864, 864), 260, 1),
              tube=((265, 30, 636, 870), 150, 1), lids=((29, 114, 870, 786), 420, .7), eye=((330, 330, 570, 570), 200, .8), tribal=((30, 162, 870, 738), 460, .7), sigil=((30, 183, 871, 717), 460, .7), gate=((223, 30, 676, 870), 300, .8), grille=((30, 30, 870, 870), 560, .5))
def lift(im, k): a = A(im); v = np.clip(a[..., :3] / 255, 0, 1); a[..., :3] = 255 * np.clip((1 + .24 * k) * v ** (1 - .22 * k), 0, 1); return P(a)
def endless(im, x0, x1, over):                                  # a strip that can be laid end to end: its last points go over into those that come before its first
    a = A(im); w = np.linspace(0, 1, over)[None, :, None]; o = a[:, x0:x1].copy(); al = a[..., 3:] / 255; e = a.copy(); e[..., :3] *= al; t = e[:, x1 - over:x1] * (1 - w) + e[:, x0 - over:x0] * w; t[..., :3] /= np.maximum(t[..., 3:] / 255, 1e-3); o[:, -over:] = t; return P(o)
def straight(im, like):                                         # the spine lies in an S. Every column of it is moved until its middle is in the middle
    a, m = A(im), A(like)[..., 3]; h, w = m.shape; y = np.arange(h)[:, None]; c = (m * y).sum(0) / np.maximum(m.sum(0), 1); ok = m.sum(0) > 0; x = np.arange(w); f = np.polyval(np.polyfit(x[ok], c[ok], 5), x); o = np.zeros_like(a)
    for i in range(w):
        s = f[i] - h / 2; j = np.arange(h) + s; k = np.clip(np.floor(j).astype(int), 0, h - 2); t = (j - k)[:, None]; o[:, i] = np.where(((j >= 0) & (j < h - 1))[:, None], a[k, i] * (1 - t) + a[k + 1, i] * t, 0)
    return P(o)
def chrome():
    def two(n, a, l, w, k):
        put('dj_' + n, size(lift(grade(a), k), w).filter(ImageFilter.UnsharpMask(1.0, 60, 2)), 88, alpha_quality=92)
        if l: put('dj_' + n + '_lit', bloom(crimson(size(l, w)), (2, 7), (.5, .4), 1.05), 84, alpha_quality=88)
    F = dict(tube='valve'); has = lambda n: os.path.exists(f'{src}chrome/{n}_l.png')
    for n, (box, w, k) in CHROME.items(): m = F.get(n, n); two(n, L('chrome/' + m).crop(box), L(f'chrome/{m}_l').crop(box) if has(m) and n not in ('nails', 'lids') else None, w, k)
    r = L('chrome/rail'); g = [straight(L('chrome/' + n).crop((36, 280, 865, 620)), r.crop((36, 280, 865, 620))) for n in ('rail', 'rail_l')]; a = A(g[0])[..., 3][:, 90:-90]; d = [np.abs(a[:, q:] - a[:, :-q]).mean() for q in range(50, 100)]; q = 50 + int(np.argmin(d)); x0 = 130; x1 = x0 + 7 * q; print(f'a rib of the spine every {q} points'); two('rail', endless(g[0], x0, x1, 10).crop((0, 24, 7 * q, 316)), endless(g[1], x0, x1, 10).crop((0, 24, 7 * q, 316)), 360, .8)
    two('drip', endless(L('chrome/drip').crop((36, 221, 865, 679)), 20, 818, 14), None, 520, .7); two('chain', endless(L('chrome/chain').crop((36, 313, 865, 588)), 255, 562, 8), None, 200, .8)


for x in sys.argv[3:] or ('sheets', 'plates', 'frames', 'vines', 'gauge', 'altar', 'meters', 'speaker', 'knobs', 'keys', 'bits', 'module', 'works', 'flesh', 'deck', 'face', 'bank', 'heads', 'chrome', 'mark', 'floor', 'orbs', 'icon', 'irons'): globals()[x]()
print(f'{sum(SIZE) / 1048576:.1f} MB')
