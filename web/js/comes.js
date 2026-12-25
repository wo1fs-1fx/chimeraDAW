// What comes after what plays: one part after the other, in beats from now. The stage (stage.js) counts everything down from this list and lays out the waves by it, so a part that goes round, a place somebody has
// asked for, a way of its own and the next record are all told in one place. Nothing here draws or knows the app (tests/comes.mjs), and nothing is made anew when it is asked: it is, sixty times a second
export const PART = 0, AGAIN = 1, RECORD = 2, DROP = 2, FAR = 96, MOST = 200;          /* FAR: beats. MOST: a loop of a quarter of a beat still fills the waves */
// what: a part that begins, the same one once more, or the next record. kind: of the part (2 is a drop). at: in how many beats. len: for how many of them. a: from where on the line of its record. sec: which part of it. whose: 0, the record that plays, 1, the next one
const row = () => ({ what: PART, name: '', kind: 0, at: 0, len: 0, a: 0, sec: -1, whose: 0 }); export const list = () => ({ n: 0, round: false, l: Array.from({ length: MOST }, row) });
const put = (o, what, name, kind, sec, at, len, a, whose) => { if (o.n >= MOST) return; const r = o.l[o.n++]; r.what = what; r.name = name; r.kind = kind; r.sec = sec; r.at = at; r.len = len; r.a = a; r.whose = whose; };
const same = (o, i) => o.n > 0 && o.l[o.n - 1].sec === i ? AGAIN : PART;
// One part, from so far into it, for so many beats: round and round, if that is longer than it is. What lies further ahead than the waves reach is told in one piece. Says when it is over
const stay = (o, l, i, into, n, at) => { const s = l[i], len = s.b - s.a; while (n > 1e-6 && o.n < MOST) { const k = at > FAR ? n : Math.min(n, len - into); put(o, same(o, i), s.name, s.kind, i, at, k, s.a + into, 0); at += k; n -= k; into = 0; } return at; };
// From here to there on the line, whatever parts that touches
const along = (o, l, x, to, at) => { for (let i = 0; i < l.length && o.n < MOST; i++) if (l[i].b > x + 1e-6 && l[i].a < to - 1e-6) { const a = Math.max(x, l[i].a), k = Math.min(to, l[i].b) - a; put(o, same(o, i), l[i].name, l[i].kind, i, at, k, a, 0); at += k; } return at; };

// q: { secs: [{ name, a, b, kind }], cur, into, follow, cyc, c0, c1, jump, left, way }. into: how far into its part it is. follow: it goes on when that ends. cyc: it goes round from c0 to c1 on its line. jump: the part somebody has asked for, -1 for none, and
// left: how long it is until then. way: how often every part plays and what follows it, as ways.js has it, or null for a song that goes straight along its line. Cycle and Hold win over the way. The first in the list is what plays now
export const walk = (o, q) => {
  o.n = 0; o.round = false; const l = q.secs, N = l.length; if (!N) return o; let i = Math.max(0, Math.min(N - 1, q.cur)), into = Math.max(0, Math.min(l[i].b - l[i].a - 1e-6, q.into)), at = 0; const sent = q.jump >= 0 && q.jump < N, W = q.way;
  if (sent) { at = stay(o, l, i, into, Math.max(1e-3, q.left), 0); i = q.jump; into = 0; }
  for (let k = sent ? 1 : 0, far = 0; o.n < MOST; k++) { const s = l[i], x = s.a + into;
    if (q.cyc && q.c1 > q.c0 && x < q.c1 - 1e-6) { at = along(o, l, x, q.c1, at); while (o.n < MOST && at < FAR) at = along(o, l, q.c0, q.c1, at); break; } if (!q.follow) { stay(o, l, i, into, FAR * 4, at); break; }
    if (W && W.n > 1) { const n = W.times[k]; if (!n) { stay(o, l, i, into, FAR * 4, at); break; } at = stay(o, l, i, into, Math.max(1e-3, (n - (k ? 0 : W.turns)) * (s.b - s.a) - into), at); if (k + 1 >= W.n || W.sec[k + 1] < 0 || W.sec[k + 1] >= N) break; i = W.sec[k + 1]; } else { if (far++ > N && at >= FAR) break; at = stay(o, l, i, into, s.b - x, at); i = (i + 1) % N; } into = 0; }
  o.round = true; for (let k = 1; k < o.n; k++) if (o.l[k].what === PART) { o.round = false; break; } return o; };

// The way of a record that goes out. Nobody says any more which way it goes, but it goes on along the one it was on, so what was said of it last still holds. w: that way, as walk wants it, and p, where on its line it was then. Asked with every picture: i, the part it is in now, and p, where it is. What it has behind it falls off the way. null: it isn't on it any more
export const went = (w, i, p) => { if (w.n && w.sec[0] === i && p < w.p - 1) w.turns++; w.p = p; if (w.n && (w.sec[0] !== i || w.times[0] && w.turns >= w.times[0])) { do { w.n--; w.sec.copyWithin(0, 1); w.times.copyWithin(0, 1); } while (w.n && w.sec[0] !== i); w.turns = 0; } return w.n > 1 ? w : null; };

// The same as a board of departures: what plays, and then every part that is another one than before it. R: the next record, or null: { at, name, secs, from, rate }: in how many beats it comes in, from where on its own line, and how many of our beats one of its own takes. way: null, or if it goes a way of its own or round, where that leads from there (walk), as far as anybody knows
export const board = (o, w, R) => {
  o.n = 0; o.round = w.round && !R; for (let i = 0; i < w.n; i++) { const r = w.l[i]; if (i && R && r.at >= R.at - .01) break; if (i && r.what !== PART && !(o.round && o.n === 1)) continue; put(o, i ? r.what : PART, r.name, r.kind, r.sec, r.at, r.len, r.a, 0); }
  if (R) { let k = 0; while (k < R.secs.length - 1 && R.secs[k].b <= R.from + .01) k++; const f = R.secs[k]; if (o.n > MOST - 6) o.n = MOST - 6; put(o, RECORD, R.name, f ? f.kind : 0, k, R.at, f ? (f.b - R.from) * R.rate : 0, R.from, 1); if (R.way) for (let i = 1; i < R.way.n; i++) { const r = R.way.l[i]; if (r.what === PART) put(o, PART, r.name, r.kind, r.sec, R.at + r.at * R.rate, r.len * R.rate, r.a, 1); } else for (k++; k < R.secs.length; k++) put(o, PART, R.secs[k].name, R.secs[k].kind, k, R.at + (R.secs[k].a - R.from) * R.rate, (R.secs[k].b - R.secs[k].a) * R.rate, R.secs[k].a, 1); } return o; };

// The one number everybody waits for. what: AHEAD, a drop comes, INSIDE, it is on, and this is what is left of it, NEXT, there is none before the next record comes in, ROUND, what plays goes round, OTHER, the next part. at: in so many beats
export const NONE = 0, AHEAD = 1, INSIDE = 2, NEXT = 3, ROUND = 4, OTHER = 5; const is = (d, what, at) => { d.what = what; d.at = at; return d; }; export const count = (o, d) => {
  if (!o.n) return is(d, NONE, 0); const l = o.l; if (o.round) return is(d, ROUND, o.n > 1 ? l[1].at : l[0].len); if (l[0].kind === DROP) { for (let i = 1; i < o.n; i++) if (l[i].what === RECORD || l[i].kind !== DROP) return is(d, INSIDE, l[i].at); return is(d, INSIDE, l[o.n - 1].at + l[o.n - 1].len); }
  for (let i = 1; i < o.n; i++) if (l[i].kind === DROP) return is(d, AHEAD, l[i].at); for (let i = 1; i < o.n; i++) if (l[i].what === RECORD) return is(d, NEXT, l[i].at); return is(d, OTHER, o.n > 1 ? l[1].at : l[0].len); };
// In bars, as the display counts them: one that has begun is still one. In the last of them it is beats
export const barsIn = at => Math.max(1, Math.ceil(at / 4 - .0025)), beatsIn = at => Math.max(1, Math.min(4, Math.ceil(at - .01)));
