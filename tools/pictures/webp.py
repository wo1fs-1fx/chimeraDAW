# What the window's own picture, a film the app made, or the pictures a page script took, becomes in docs/images. Needs Pillow
#   webp.py still SHOT.png OUT.webp                      a picture of the window at two dots per point, 1600 wide
#   webp.py loop READER FILM.mp4 OUT.webp WIDE N         N pictures out of a film, as a loop that goes at the film's own pace. READER: tests/film.mm, compiled
#   webp.py hero SAID OUT.webp WIDE MS                   the pictures a page script gave back as lines "PIC name base64", as a loop of so many thousandths of a second, with a hand that presses the switch of the two looks
import base64, io, json, os, re, subprocess, sys, tempfile
from PIL import Image, ImageDraw
def tell(f): i = Image.open(f); print(f'{os.path.basename(f)}  {i.width}x{i.height}  {getattr(i, "n_frames", 1)} pictures  {os.path.getsize(f) // 1000} KB')
def moving(im, out, ms, q): n = len(im); im[0].save(out, save_all=True, append_images=im[1:], duration=[round(ms * (k + 1) / n) - round(ms * k / n) for k in range(n)], loop=0, quality=q, method=6, allow_mixed=False, kmin=0, kmax=9999); tell(out)
def still(shot, out, wide=1600, q=86): i = Image.open(shot).convert('RGB'); i.resize((wide, round(i.height * wide / i.width)), Image.LANCZOS).save(out, 'WEBP', quality=q, method=6); tell(out)
def loop(reader, film, out, wide, n):
    wide, n, seen = int(wide), int(n), []
    while len(seen) < 9 and (not seen or seen.count(max(seen)) < 2 or max(seen) < n): seen.append(json.loads(subprocess.check_output([reader, film]))['n'])          # on a busy Mac the part of macOS that reads films may stop in the middle of one, and says nothing: it is believed when it has counted the same twice
    all = max(seen); want = [round(k * all / n) for k in range(n)]
    with tempfile.TemporaryDirectory() as d:
        for _ in range(9):
            subprocess.check_call([reader, film, 'out', d, *map(str, want)])
            if all_there := {f'{k:04d}.png' for k in want} <= set(os.listdir(d)): break
        if all < n or not all_there: sys.exit(f'{film} could not be read')
        im = [Image.open(f'{d}/{k:04d}.png').convert('RGB') for k in want]; im = [i.resize((wide, round(i.height * wide / i.width)), Image.LANCZOS) for i in im]
    moving(im, out, all * 1000 / 60, 74)
# The hand of the big picture. A window's own picture of itself has none in it, so it is drawn in where it would be: it comes from the right edge to the switch, presses it, stays there, presses again at the end, and goes. T: the switch, in dots of the finished picture
def hand(im, k, n, T, FAR=None, SS=8):
    FAR = FAR or (im.width + 8, T[1] + 76); ease = lambda t: (lambda u: u * u * (3 - 2 * u))(min(1, max(0, t))); h = n // 2; u = (ease((k - 5) / 9) if k < 22 else 1 - ease((k - (h - 13)) / 9)) if k < h else 0; x, y, s = T[0] + (FAR[0] - T[0]) * u, T[1] + (FAR[1] - T[1]) * u ** 1.25, .84 if k in (h - 1, h, n - 1, 0) else 1
    if x > im.width + 1: return im
    b = Image.new('RGBA', (24 * SS, 28 * SS)); d = ImageDraw.Draw(b); o = (2 * SS + (x % 1) * SS, 2 * SS + (y % 1) * SS); p = [(o[0] + a * s * SS, o[1] + c * s * SS) for a, c in [(0, 0), (0, 16.4), (3.75, 12.9), (6.2, 18.6), (8.9, 17.4), (6.5, 11.9), (11.6, 11.9)]]
    d.line(p + [p[0], p[1]], fill=(255, 255, 255, 255), width=round(2.5 * SS), joint='curve'); d.polygon(p, fill=(12, 12, 14, 255)); b = b.resize((24, 28), Image.LANCZOS); r = im.copy(); r.paste(b, (int(x) - 2, int(y) - 2), b); return r
def hero(said, out, wide, ms):
    wide, im, T = int(wide), [], None
    for l in open(said):
        if l.startswith('PIC '): i = Image.open(io.BytesIO(base64.b64decode(l.split(' ', 2)[2]))).convert('RGB'); im.append(i.resize((wide, round(i.height * wide / i.width / 2) * 2), Image.LANCZOS))
        elif m := re.search(r'SWITCH ([\d.]+) ([\d.]+) of ([\d.]+)', l): x, y, w = map(float, m.groups()); T = (x * wide / w, y * wide / w)
    moving([hand(i, k, len(im), T) for k, i in enumerate(im)], out, float(ms), 72)
if __name__ == '__main__': {'still': still, 'loop': loop, 'hero': hero}[sys.argv[1]](*sys.argv[2:])
