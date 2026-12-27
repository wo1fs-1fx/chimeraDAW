// The small picture of a song: what the way in shows of the songs you had open last (start.js), and the shelf of the DJ page of the ones that were written by hand (djshelf.js)
import { SK } from './kit.js'; import { inksOf } from './strip.js';
// A canvas twice as fine as it is shown
export const canvas = (w, h, cls = '') => { const c = document.createElement('canvas'), k = 2; c.className = cls; c.width = w * k; c.height = h * k; const x = c.getContext('2d'); x.scale(k, k); return [c, x]; };
// An arrangement: its sections side by side, the loud ones lighter, and in them what every track plays, in the colour of that track
export const sketch = (pic, w, h) => {
  const [c, x] = canvas(w, h, 'pic'), sec = pic?.sec ?? [], rows = (pic?.rows ?? []).filter(r => r.length > 4), all = sec.reduce((a, s) => a + s[0] * 4, 0) || 1, X = b => b / all * w; let at = 0; for (const [bars, kind] of sec) { const a = X(at), b = X(at += bars * 4); x.fillStyle = SK.plain ? `rgba(255,255,255,${[.035, .055, .1, .035][kind] ?? .04})` : `rgba(255,70,50,${[.06, .1, .2, .06][kind] ?? .06})`; x.fillRect(a, 0, Math.max(1, b - a - 1), h); }
  const n = Math.max(rows.length, 5), rh = Math.min(7, (h - 6) / n), top = (h - rh * rows.length) / 2, inks = inksOf(rows.map(r => ({ type: r[0], slot: r[1], ink: r[2], name: r[3] }))); rows.forEach((r, i) => { x.fillStyle = inks[i]; x.globalAlpha = .86; for (let k = 4; k + 1 < r.length; k += 2) x.fillRect(X(r[k]), top + i * rh + .5, Math.max(1.5, X(r[k + 1]) - X(r[k]) - 1), Math.max(1, rh - 1.5)); }); x.globalAlpha = 1; return c;
};
