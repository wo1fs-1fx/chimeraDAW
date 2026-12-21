# The Altar's head: an animation of your own (a gif, or a folder of numbered pictures on black), turned into the three sheets the Visuals page plays
# in time with the song. Its colors are left behind here: what is kept is how bright every spot is, how much color it had, and where the thing is at
# all. The page paints it as dark metal from those, lit by the music.
#   python3 art/head.py my.gif web/art      (needs Pillow and numpy)
#   LOOK=/a/folder also writes a few frames painted roughly the way the page does, to judge a new animation without opening the app
import glob, json, math, os, sys
import numpy as np
from PIL import Image, ImageFilter, ImageSequence

src, dst = os.path.expanduser(sys.argv[1]), sys.argv[2].rstrip('/') + '/'
COLS, SCALE = 10, float(os.environ.get('SCALE', 1))
if os.path.isdir(src): frames = [Image.open(f).convert('RGB') for f in sorted(glob.glob(src + '/*.png'))]
else: frames = [f.convert('RGB') for f in ImageSequence.Iterator(Image.open(src))]
assert 2 <= len(frames) <= 120, len(frames)
A = lambda im: np.asarray(im).astype(np.float32) / 255
P = lambda a: Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype(np.uint8))
blur = lambda a, r: A(P(a).filter(ImageFilter.GaussianBlur(r)))
step = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))

lum, sat, mat = [], [], []
for f in frames:
    a = A(f.filter(ImageFilter.MedianFilter(5)).filter(ImageFilter.GaussianBlur(.5)))      # a gif has 256 colors and scatters them, and this one glitters besides: what is left is the shape, as if cast
    l = a @ np.array([.299, .587, .114], dtype=np.float32); lum.append(l); a = A(f.filter(ImageFilter.GaussianBlur(2.2)))
    sat.append(np.clip(((a[..., 0] + a[..., 2]) / 2 - a[..., 1]) * 3.2, 0, 1))  # how pink it was: that is where the rust goes, and the embers
    hard = step(.030, .105, blur(l, 1.6)); wide = blur(hard, 20)             # where it is; and a shadow round it, which also closes the eyes and the gaps between letters
    mat.append(np.clip(np.maximum(hard, wide * 1.35 - .04), 0, 1))
# one frame for all of them: whatever any picture touches, and a little room
any_ = np.max(np.stack([m > .02 for m in mat]), axis=0); ys, xs = np.where(any_); H, W = any_.shape
x0, x1, y0, y1 = max(0, xs.min() - 6), min(W, xs.max() + 7), max(0, ys.min() - 6), min(H, ys.max() + 7)
cw, ch = int(round((x1 - x0) * SCALE / 2)) * 2, int(round((y1 - y0) * SCALE / 2)) * 2; n = len(frames); rows = math.ceil(n / COLS)


def sheet(parts, half):
    w, h = (cw // 2, ch // 2) if half else (cw, ch); s = Image.new('L', (w * COLS, h * rows))
    for i, a in enumerate(parts): s.paste(P(a[y0:y1, x0:x1]).resize((w, h), Image.LANCZOS), (i % COLS * w, i // COLS * h))
    return s


size = 0
for name, parts, half, q in (('head', lum, False, 84), ('head_a', mat, True, 80), ('head_s', sat, True, 72)):
    s = sheet(parts, half); s.convert('RGB').save(dst + name + '.webp', quality=q, method=6); k = os.path.getsize(dst + name + '.webp'); size += k; print(f'{name:8s} {s.size[0]}x{s.size[1]}  {k / 1024:6.0f} KB')
# what the page needs to know about it. cx, cy: where the middle of the first picture's subject is in a cell, so that it can be stood in the middle
m0 = mat[0][y0:y1, x0:x1] > .5; yy, xx = np.where(m0)
info = dict(n=n, cols=COLS, rows=rows, w=cw, h=ch, cx=round(float(xx.mean()) / (x1 - x0), 4), cy=round(float(yy.mean()) / (y1 - y0), 4), tall=round(float(yy.max() - yy.min()) / (y1 - y0), 4))
json.dump(info, open(dst + 'head.json', 'w')); print(info, f'{size / 1048576:.1f} MB')

if os.environ.get('LOOK'):                                                    # roughly what visuals.js does with it
    out = os.environ['LOOK'].rstrip('/') + '/'; os.makedirs(out, exist_ok=True)
    for i in range(0, n, max(1, n // 12)):
        l, s_, m = lum[i][y0:y1, x0:x1], sat[i][y0:y1, x0:x1], mat[i][y0:y1, x0:x1]; lin = l ** 2.2
        c = (lin ** 1.12)[..., None] * np.array([.86, .83, .80]); c = c * (1 - .75 * s_[..., None]) + (lin[..., None] * np.array([.80, .30, .11])) * .75 * s_[..., None]
        bg = np.array([.05, .006, .004]); o = bg * (1 - m[..., None]) + c * m[..., None]; o = o * (2.51 * o + .03) / (o * (2.43 * o + .59) + .14)
        P(np.clip(o, 0, 1) ** (1 / 2.05)).save(out + f'look_{i:02d}.png')
