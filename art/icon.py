# The icon the app ships with, in the manner of the Chimera family: silver on graphite, one light in ice blue. The three stones of the mark are the loud parts of a wave that is being
# played: left of the playhead it has been heard, right of it is still to come.   python3 art/icon.py [OUTDIR]        needs Pillow and numpy. The red one is made in Blender (make.py, icon) and packed by pack.py
import sys, os, math, subprocess, tempfile
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
Q = 4                                                          # drawn four times as large, then made small
ICE = (147, 212, 238); STONES = [[(387.5, 212.5), (611.5, 212.5), (499.5, 406.5)], [(172.5, 444.5), (172.5, 668.5), (366.5, 556.5)], [(826.5, 444.5), (826.5, 668.5), (632.5, 556.5)]]
at = lambda x, y, k: (512 + (x - 499.5) * k, 512 + (y - 440.5) * k + 6)


def stone(t, k, r):                                            # a triangle drawn with a thick round pen
    m = Image.new('L', (1024 * Q, 1024 * Q)); d = ImageDraw.Draw(m); p = [tuple(v * Q for v in at(x, y, k)) for x, y in t]; d.polygon(p, 255)
    for i in range(3): d.line([p[i], p[(i + 1) % 3]], 255, int(2 * r * Q)); x, y = p[i]; d.ellipse([x - r * Q, y - r * Q, x + r * Q, y + r * Q], 255)
    return m


def mix(a, b, t): return tuple(int(round(p + (q - p) * t)) for p, q in zip(a, b))


def tile():
    n = 1024 * Q; m = Image.new('L', (n, n)); ImageDraw.Draw(m).rounded_rectangle([100 * Q, 100 * Q, 924 * Q - 1, 924 * Q - 1], 185 * Q, 255); y = np.linspace(0, 1, 1024)[:, None]; x = np.linspace(0, 1, 1024)[None, :]
    t = np.clip((y - .1) / .8, 0, 1) ** .85; top, low = np.array([47, 53, 61]), np.array([18, 21, 24]); g = top + (low - top) * t[..., None] + 0 * x[..., None]; g += (6 * np.exp(-((x - .5) ** 2 + (y - .3) ** 2) / .06))[..., None]
    im = Image.fromarray(np.clip(g, 0, 255).astype('uint8')).resize((n, n), Image.BICUBIC).convert('RGBA'); im.putalpha(m)
    e = Image.new('L', (n, n)); ImageDraw.Draw(e).rounded_rectangle([101 * Q, 101 * Q, 923 * Q - 1, 923 * Q - 1], 184 * Q, None, 255, 2 * Q); fade = Image.fromarray((np.clip(1.05 - y * .8, .2, 1) * 90 * np.ones((1, 1024))).astype('uint8')).resize((n, n)); e = Image.composite(fade, Image.new('L', (n, n)), e)
    im.paste(Image.new('RGBA', (n, n), (190, 205, 218, 255)), (0, 0), Image.composite(e, Image.new('L', (n, n)), m)); im.putalpha(m); return im


def icon(px):
    n = 1024 * Q; k, r = .70, 51; im = tile(); small = px <= 32; ms = [stone(t, k, r) for t in STONES]; A = [np.asarray(m.resize((1024, 1024), Image.BOX)) > 127 for m in ms]; mark = Image.new('RGBA', (n, n)); d = ImageDraw.Draw(mark); head = 512
    shade = lambda x, y, i: mix((238, 242, 245), (176, 184, 192), min(1, max(0, (y - 280) / 440 * .8 + .2 * (i == 2)))) if x < head else mix((142, 150, 158), (92, 99, 107), min(1, max(0, (y - 280) / 440)))
    if small:                                                  # there is no room for a wave: the stones are whole
        for i, m in enumerate(ms):
            a = np.zeros((1024, 1024, 4), 'uint8'); yy, xx = np.nonzero(A[i])
            for y in np.unique(yy):
                for side in (0, 1): s = (np.arange(1024) < head) if not side else (np.arange(1024) >= head); a[y, A[i][y] & s] = (*shade(0 if not side else 1000, y, i), 255)
            f = Image.fromarray(a).resize((n, n), Image.BICUBIC); mark = Image.alpha_composite(mark, f)
    else:
        P, W = 29, 19
        for j, h in ((-13, 13), (-12, 24), (-11, 40), (11, 34), (12, 20), (13, 12)):          # where it comes from and where it goes: the quiet ends of the wave
            x = head + j * P; y = 599
            d.rounded_rectangle([(x - W / 2) * Q, (y - h) * Q, (x + W / 2) * Q, (y + h) * Q], W / 2 * Q, (92, 101, 110, 255) if x < head else (62, 70, 78, 255))
        for i, a in enumerate(A):
            for j in range(-13, 14):
                x = head + j * P; c = np.nonzero(a[:, min(1023, max(0, x))])[0]
                if not len(c) or c[-1] - c[0] < W * 1.2 or not j: continue
                y0, y1 = c[0], c[-1]; box = [(x - W / 2) * Q, y0 * Q, (x + W / 2) * Q, y1 * Q]; b = Image.new('L', (W * Q + 1, (y1 - y0) * Q + 1)); ImageDraw.Draw(b).rounded_rectangle([0, 0, W * Q, (y1 - y0) * Q], W / 2 * Q, 255)
                g = Image.new('RGB', (1, y1 - y0 + 1)); [g.putpixel((0, q), shade(x, y0 + q, i)) for q in range(y1 - y0 + 1)]; mark.paste(g.resize((W * Q + 1, (y1 - y0) * Q + 1), Image.BICUBIC), (int(box[0]), int(box[1])), b)
    sh = Image.new('RGBA', (n, n), (0, 0, 0, 0)); sh.putalpha(mark.getchannel('A').resize((512, 512), Image.BOX).filter(ImageFilter.GaussianBlur(7)).resize((n, n), Image.BICUBIC).point(lambda v: int(v * .62))); off = Image.new('RGBA', (n, n)); off.paste(sh, (0, 13 * Q)); off.putalpha(Image.fromarray(np.minimum(np.asarray(off.getchannel('A')), np.asarray(im.getchannel('A')))))
    im = Image.alpha_composite(Image.alpha_composite(im, off), mark)
    # the playhead
    w, y0, y1 = (34, 150, 874) if px <= 16 else (24, 160, 864) if small else (10, 176, 848); gl = Image.new('L', (1024, 1024)); g = ImageDraw.Draw(gl); g.rounded_rectangle([head - w, y0 + 40, head + w, y1 - 40], w, 120); g.ellipse([head - 60, 496, head + 60, 616], 210); gl = gl.filter(ImageFilter.GaussianBlur(26)).resize((n, n), Image.BICUBIC); gl = Image.fromarray(np.minimum(np.asarray(gl), np.asarray(im.getchannel('A'))))
    lay = Image.new('RGBA', (n, n), (*ICE, 255)); lay.putalpha(gl.point(lambda v: int(v * .62))); im = Image.alpha_composite(im, lay); d = ImageDraw.Draw(im); d.rounded_rectangle([(head - w / 2) * Q, y0 * Q, (head + w / 2) * Q, y1 * Q], w / 2 * Q, (*mix(ICE, (255, 255, 255), .18), 255))
    if not small: c = 30; d.rounded_rectangle([(head - c) * Q, (y0 - 4) * Q, (head + c) * Q, (y0 + 30) * Q], 9 * Q, (*mix(ICE, (255, 255, 255), .10), 255)); d.polygon([((head - c + 3) * Q, (y0 + 22) * Q), ((head + c - 3) * Q, (y0 + 22) * Q), (head * Q, (y0 + 58) * Q)], (*mix(ICE, (255, 255, 255), .10), 255))
    return im.resize((px, px), Image.LANCZOS)


if __name__ == '__main__':
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    if len(sys.argv) > 1: os.makedirs(sys.argv[1], exist_ok=True); [icon(p).save(f'{sys.argv[1]}/icon_{p}.png') for p in (1024, 256, 128, 64, 32, 16)]; sys.exit()
    with tempfile.TemporaryDirectory(suffix='.iconset') as d:
        for s in (16, 32, 128, 256, 512):
            for q in (1, 2): icon(s * q).save(f"{d}/icon_{s}x{s}{'@2x' if q == 2 else ''}.png")
        subprocess.run(['iconutil', '-c', 'icns', d, '-o', root + '/host/icon.icns'], check=True)
    icon(256).save(root + '/web/icon.png'); os.makedirs(root + '/docs/images', exist_ok=True); icon(512).save(root + '/docs/images/icon.png'); print('icon')
