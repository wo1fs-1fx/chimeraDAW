// The takes of a region: the same place, sung several times. Plain functions, as in clips.js: nothing here draws or sends. host/comp.h has the same rules for what is heard, and tests/regions.mjs compares the two.
//
// c.tk: { sec, all, comp }. The takes lie over one another on a line of their own, sec seconds long, and to everything else that line is a file like any other: c.off is a place on it.
// all: { id, f (the sound), n (its name, if you gave it one), at and len (from where to where on the line), off (where in the sound it begins), k (seconds of the sound to a second of the line), g gain dB }.
// comp: [[from where on the line, which take], ...]. The first one counts from the beginning. What is in here is never changed, only replaced: the pieces of a region that was cut share it
export const CROSS = .02, LEAST = .004; const NEAR = 1e-5, EPS = 1e-9;
export const by = (q, id) => q.all.find(t => t.id === id), nameOf = t => t.n || `Take ${t.id}`;
// What is heard of them between two places on the line, as pieces of sounds: { t, from, to (seconds from where the region begins, the way it is played), in, out (how long it crosses over at its ends), pre, post (how much of that lies outside of the region), off (where in its sound it begins) }
export const cuts = (q, off, span, rev, alone = 0) => {
  const v = [], a = rev ? off - span : off, b = a + span, add = (id, p, r) => { const t = by(q, id); if (!t) return; p = Math.max(p, t.at); r = Math.min(r, t.at + t.len); if (r - p > NEAR) v.push({ t, p, r }); }, C = q.comp, o = [];
  if (alone && by(q, alone)) add(alone, 0, q.sec); else C.forEach(([at, id], n) => add(id, n ? at : 0, C[n + 1]?.[0] ?? q.sec));
  const meet = l => { const x = v[l], y = v[l + 1]; return Math.abs(y.p - x.r) > NEAR ? 0 : Math.min(CROSS / 2, (x.r - x.p) / 2, (y.r - y.p) / 2); };
  v.forEach(({ t, p: p1, r: r1 }, n) => {
    const h0 = n ? meet(n - 1) : 0, h1 = n + 1 < v.length ? meet(n) : 0, p0 = p1 - h0, r0 = r1 + h1, p = Math.max(p0, a), r = Math.min(r0, b); if (r - p <= NEAR) return;
    const i = p - p0 < 2 * h0 ? 2 * h0 : 0, u = r0 - r < 2 * h1 ? 2 * h1 : 0, pre = i ? p - p0 : 0, post = u ? r0 - r : 0; o.push(rev ? { t, from: b - r, to: b - p, in: u, out: i, pre: post, post: pre, off: t.off + (r - t.at) * t.k } : { t, from: p - a, to: r - a, in: i, out: u, pre, post, off: t.off + (p - t.at) * t.k });
  }); return rev ? o.reverse() : o;
};
// Two regions with the same takes, chosen in the same way
export const same = (a, b) => a === b || (!!a && !!b && a.sec === b.sec && a.all.length === b.all.length && a.comp.length === b.comp.length && a.comp.every((c, i) => c[0] === b.comp[i][0] && c[1] === b.comp[i][1]) && a.all.every((t, i) => ['id', 'f', 'n', 'at', 'len', 'off', 'k', 'g'].every(k => (t[k] ?? '') === (b.all[i][k] ?? ''))));
// Which one is heard at a place, and from where to where
export const at = (q, v) => { let n = 0; while (n + 1 < q.comp.length && q.comp[n + 1][0] <= v + EPS) n++; return { n, id: q.comp[n]?.[1] ?? 0, a: n ? q.comp[n][0] : 0, b: q.comp[n + 1]?.[0] ?? q.sec }; };
const tidy = l => { const o = []; for (const c of l) if (!o.length || o[o.length - 1][1] !== c[1]) o.push(c); if (o.length) o[0] = [0, o[0][1]]; return o; };
// From a to b this one is heard from now on. Only where there is something of it
export const paint = (q, id, a, b) => {
  const t = by(q, id); if (!t) return q; a = Math.max(a, t.at, 0); b = Math.min(b, t.at + t.len, q.sec); if (b - a < LEAST) return q; const C = q.comp;
  C.forEach(([at], i) => { const s = i ? at : 0, e = C[i + 1]?.[0] ?? q.sec; if (a > s && a - s < LEAST) a = s; if (b < e && e - b < LEAST) b = e; });          /* no slivers */
  let after = C[0]?.[1] ?? id; for (const [at, k] of C) if (at <= b + EPS) after = k; return { ...q, comp: tidy([...C.filter(c => c[0] < a - EPS), [a, id], ...(b < q.sec - EPS ? [[b, after], ...C.filter(c => c[0] > b + EPS)] : [])]) };
};
// The place where one gives way to the next is moved: entry n of the list begins at v. Neither of the two gets shorter than nothing, and none is asked for more than there is of it
export const border = (q, n, v) => { const C = q.comp; if (n < 1 || n >= C.length) return q; const l = by(q, C[n - 1][1]), r = by(q, C[n][1]), lo = Math.max(n > 1 ? C[n - 1][0] + LEAST : LEAST, r ? r.at : 0), hi = Math.min((C[n + 1]?.[0] ?? q.sec) - LEAST, l ? l.at + l.len : q.sec); if (hi < lo) return q; v = Math.max(lo, Math.min(hi, v)); return { ...q, comp: C.map((c, i) => i === n ? [v, c[1]] : c) }; };
// Without this one. Where it was heard, the newest of the others is that has something there
export const without = (q, id) => { const all = q.all.filter(t => t.id !== id); if (all.length === q.all.length || !all.length) return q; let o = { ...q, all, comp: [[0, all[all.length - 1].id]] }; for (const t of all) o = paint(o, t.id, 0, q.sec); q.comp.forEach(([a, k], i) => { if (k !== id) o = paint(o, k, i ? a : 0, q.comp[i + 1]?.[0] ?? q.sec); }); return o; };
// Of several that are the same all through, one is enough to say it
export const whole = (q, id) => { const t = by(q, id); return t ? paint(q, id, t.at, t.at + t.len) : q; };
