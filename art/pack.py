# From the renders to what the interface loads: the glow round every light, the orbs laid out on sheets, all of it as WebP in web/art.
#   python3 art/pack.py RENDERS web/art        (needs Pillow and numpy)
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


def put(name, im, q=88, **k):
    im.save(dst + name + '.webp', quality=q, method=6, **k); print(f'{name:12s} {im.size[0]}x{im.size[1]}  {os.path.getsize(dst + name + ".webp") / 1024:6.0f} KB')


def module():
    put('module', clean(L('module'), 40), 90, alpha_quality=95); put('module_top', bloom(L('module_top'), (4, 14, 40), (.9, .8, .9)), 80); put('module_port', bloom(L('module_port'), (3, 9, 22), (.8, .7, .7)), 80)
def knob():
    n = 160; strip = Image.new('RGBA', (n * 10, n))
    for i in range(10): strip.paste(size(clean(L('knob_%02d' % i), 24), n), (i * n, 0))
    put('knobs', strip, 90, alpha_quality=95); put('pointer', size(bloom(L('pointer'), (2, 5, 12), (.8, .6, .5)), n), 86)
def keys():
    for n in ('key', 'keydown', 'keyon', 'plate'): put(n, clean(L(n), 14), 90, alpha_quality=95)
    put('bezel', clean(L('bezel'), 14), 92, alpha_quality=95)
def caps(): put('cap', clean(L('cap'), 16), 92, alpha_quality=95); put('cap_lit', bloom(L('cap_lit'), (2, 6, 14), (.8, .7, .6)), 84)
def tubes():                                                    # their ends are cut off, so they keep the whole of their shadow there
    for n in ('tube_h', 'tube_v'): put(n, L(n), 94, alpha_quality=95)
    for n in ('grip_h', 'grip_v', 'knot', 'bolt', 'lens', 'vent', 'name'): put(n, clean(L(n), 10), 92, alpha_quality=95)
def hull(): put('hull', L('hull').convert('RGB'), 86)
def mark():
    put('mark', clean(L('mark'), 24), 92, alpha_quality=95)
    for i in range(3): put(f'mark_{i}', bloom(L(f'mark_{i}'), (4, 14, 34), (.4, .5, .6), .85), 80)
def floor():
    n, a = Image.open(src + 'floor_n.png').convert('RGB'), Image.open(src + 'floor_ao.png').convert('L'); w = 1024; h = 888; put('floor_n', n.resize((w, h), Image.LANCZOS), 94); put('floor_ao', a.resize((w, h), Image.LANCZOS).convert('RGB'), 90)
def icon():                                                     # the app's own icon, at every size a Mac asks for
    import subprocess, tempfile
    im = clean(L('icon'), 60); root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    with tempfile.TemporaryDirectory(suffix='.iconset') as d:
        for s in (16, 32, 128, 256, 512):
            for k in (1, 2): im.resize((s * k, s * k), Image.LANCZOS).save(f"{d}/icon_{s}x{s}{'@2x' if k == 2 else ''}.png")
        subprocess.run(['iconutil', '-c', 'icns', d, '-o', root + '/host/icon.icns'], check=True)
    im.resize((256, 256), Image.LANCZOS).save(root + '/web/icon.png'); os.makedirs(root + '/docs/images', exist_ok=True); im.resize((512, 512), Image.LANCZOS).save(root + '/docs/images/icon.png'); print('icon')
def orbs():
    for k in ('frost', 'thin', 'heat', 'dust', 'static', 'fog', 'ripple', 'strobe', 'warp', 'void'):
        f = sorted(glob.glob(src + f'orb_{k}_*.png')); assert len(f) == 48, (k, len(f)); n = 144; s = Image.new('RGBA', (n * 8, n * 6))
        for i, p in enumerate(f): s.paste(Image.open(p).convert('RGBA'), (i % 8 * n, i // 8 * n))
        put('orb_' + k, s, 82, alpha_quality=90)


for part in sys.argv[3:] or ('module', 'knob', 'keys', 'caps', 'tubes', 'hull', 'mark', 'floor', 'orbs', 'icon'): globals()[part]()
