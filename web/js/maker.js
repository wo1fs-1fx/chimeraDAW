// Auto Song: a whole song out of your samples. Plain functions: the sounds, the dials and a few numbers go in, a song comes out, and
// the same ones always give the same song. Nothing here draws or sends, so tests/maker.mjs can make thousands.
//
// Every choice has dice of its own, thrown from the song's numbers and the name of the choice. So a dial is a threshold: turning it
// up adds things, one after the other, and never shuffles what is there already.
//
// What keeps it sounding right, whatever the dice say:
//   one sound at a time owns the low end, because the bass is one line, cut from several sounds;
//   a cut takes the sound from the same place in the bar, so the groove never trips over an edit;
//   sounds with a clear note agree with each other, are moved until they do, or stay out;
//   every part is brought to its own loudness, measured without the lows its track takes away;
//   and things change where a listener expects them to: every four, eight and sixteen bars.
import { fit, lay, lay1, reverse, order } from './clips.js'; import { GROOVES, read } from './grooves.js';

// ---------------------------------------------------------------- dice
export const roll = (...k) => { let h = 2166136261; for (const c of k.join('|')) { h ^= c.charCodeAt(0); h = Math.imul(h, 16777619); } h ^= h >>> 15; h = Math.imul(h, 2246822519); h ^= h >>> 13; h = Math.imul(h, 3266489917); return ((h ^ h >>> 16) >>> 0) / 4294967296; };
// For choosing one of many: every candidate gets its score plus a throw, and the best wins. The throws are such that a sound twice as good wins clearly
// more often, but anything good has its day
const luck = u => -Math.log(-Math.log(clamp(u, 1e-9, 1 - 1e-9)));
const clamp = (v, a = 0, b = 1) => v < a ? a : v > b ? b : v, lerp = (a, b, t) => a + (b - a) * t, db = v => 10 ** (v / 10), dB = v => 10 * Math.log10(v + 1e-12);

// ---------------------------------------------------------------- the dials
export const DIALS = [
  ['energy', 'Energy', .6, 'How hard it hits: louder loops, longer drops, shorter breaks'], ['drums', 'Drums', .5, 'From a bare two-step to busy breaks'], ['chop', 'Chop', .45, 'How much the bass is cut up, answered and stuttered'], ['variety', 'Variety', .4, 'How many different loops, and how far from one family of sounds they may come'],
  ['layers', 'Layers', .5, 'How much plays at once'], ['vocals', 'Vocals', .4, 'Shouts and whispers, before the drops and in the gaps'], ['fx', 'FX', .55, 'Risers, reversed swells, stutters and fills'], ['length', 'Length', .45, 'From a minute and a quarter to four minutes'],
];
export const PARTS = [['drums', 'Drums'], ['bass', 'Bass'], ['synth', 'Synth'], ['atmos', 'Atmos'], ['vox', 'Voice'], ['tops', 'Tops'], ['fx', 'FX']];
// dials; the number each part throws its dice with; sections that were written again; which family and which drums; parts left out, parts held
// on to; what was chosen, what you chose yourself, and what you never want to hear. from: 'own' plays the app's instruments and sounds (score.js), 'mine' your samples
export const fresh = (n = 1) => ({ v: 1, from: 'own', song: n, dials: Object.fromEntries(DIALS.map(d => [d[0], d[2]])), salt: Object.fromEntries(['form', ...PARTS.map(p => p[0])].map(k => [k, n])), sec: {}, theme: '', style: '', off: {}, lock: {}, picks: {}, pins: {}, ban: {} });
// Throw again: everything, or one part. What is held stays. A sound you pinned to a part goes with that part
export const again = (st, n, part) => { const o = structuredClone(st); for (const k of part ? [part] : Object.keys(o.salt)) if (part || !o.lock[k]) { o.salt[k] = n; delete o.pins[k]; } if (!part) { o.song = n; if (!o.lock.form) o.sec = {}; } return o; };
// Whatever comes out of a file: only what makes sense
export const tidy = x => { const o = fresh(), num = (v, d, a, b) => Number.isFinite(v) ? clamp(v, a, b) : d; if (!x || typeof x !== 'object' || x.v !== 1) return null; for (const [k, , d] of DIALS) o.dials[k] = num(x.dials?.[k], d, 0, 1); for (const k in o.salt) o.salt[k] = num(x.salt?.[k], 1, 0, 1e9); for (const k of ['off', 'lock']) for (const [p] of [['form'], ...PARTS]) if (x[k]?.[p]) o[k][p] = 1; for (const [k, v] of Object.entries(x.sec ?? {})) if (Number.isFinite(v)) o.sec[k] = v; o.from = x.from === 'own' ? 'own' : 'mine'; if (x.old || x.from === undefined) o.old = 1;          /* old: from before the app had sounds of its own, so nobody chose this */ o.song = num(x.song, num(x.salt?.bass, 1, 0, 1e9), 0, 1e9); for (const k of ['theme', 'style']) if (typeof x[k] === 'string') o[k] = x[k].slice(0, 60); for (const [p] of PARTS) { if (Array.isArray(x.picks?.[p])) o.picks[p] = x.picks[p].filter(q => typeof q?.id === 'string').map(q => ({ id: q.id, p: num(q.p, 0, -24, 24) })); if (x.pins?.[p] && typeof x.pins[p] === 'object') for (const [i, id] of Object.entries(x.pins[p])) if (typeof id === 'string' && +i >= 0 && +i < 8) (o.pins[p] ??= {})[i] = id; } if (typeof x.picks?.mood === 'string') o.picks.mood = x.picks.mood.slice(0, 12); for (const k of ['drums', 'bass']) if (typeof x.picks?.moods?.[k] === 'string') (o.picks.moods ??= {})[k] = x.picks.moods[k].slice(0, 12); if (Number.isFinite(x.picks?.of)) o.picks.of = x.picks.of; if (Array.isArray(x.picks?.grooves)) o.picks.grooves = x.picks.grooves.filter(g => typeof g === 'string'); for (const id in x.ban ?? {}) o.ban[id] = 1; if (x.shape && typeof x.shape === 'object') o.shape = x.shape; return o; };

// ---------------------------------------------------------------- what is known about a sound, at this song's tempo
const at36 = (s, i) => parseInt(s[i] ?? 'z', 36);
const KW = [-9, -2.5, 0, .4, 3.4, 4];                // how much a loudness meter hears of each band, in dB
export const know = (s, song) => {
  const e = s.ear; if (!s.ok || s.bad || !e?.band || !(s.sec > .05)) return null; const b = e.band.map(db), bpm = fit(s.bpm, song), r = bpm ? bpm / s.bpm : 1, bars = bpm ? Math.floor(s.sec * bpm / 240 + .07) : 0, w = ` ${s.n.toLowerCase().replace(/[^a-z]+/g, ' ').trim()} `, n = e.all.length;
  const bar = (k, i) => -2 * at36(e[k], Math.min(n - 1, Math.floor(i / r + 1e-6))), hard = b.map((v, i) => v * db(KW[i])), sum = hard.reduce((a, v) => a + v, 1e-12);
  return { s, id: s.id, n: s.n, kind: s.kind, bpm: bpm || song, synced: !!bpm, bend: bpm ? Math.abs(Math.log2(song / bpm)) : 0, bars, sec: s.sec, lows: dB(b[0] + b[1]), sub: e.band[0], mids: dB(b[2] + b[3]), bite: dB(b[3] + b[4]), tops: dB(b[4] + b[5]), dense: s.hits / Math.max(.3, s.sec), wide: e.wide, level: e.level, first: e.first, words: w,
    note: e.sits >= .3 ? e.note / 100 : null, key: s.sure >= .3 ? { root: s.root, minor: s.minor } : null, lufs: s.lufs, above: s.lufs + dB(Math.max(.002, 1 - (hard[0] + hard[1] * .8) / sum)), loud: i => bar('all', i), low: i => bar('low', i), high: i => bar('high', i), hits: i => at36(e.hits, Math.min(n - 1, Math.floor(i / r + 1e-6))) / r, named: re => re.test(w) };
};
// The best place in a sound to take `n` bars from: where it keeps sounding, on a line its own phrases start on. Short sounds start at their start
export const windows = (k, n, o = {}) => {
  const most = Math.max(1, k.bars), len = Math.min(n, most), step = most >= 16 ? 4 : most > len ? Math.min(4, Math.max(1, len)) : 1, out = []; for (let a = 0; a + len <= most; a += step) { let least = 0, sum = 0, hits = 0, low = 0, up = 0; for (let i = a; i < a + len; i++) { const l = k.loud(i); least = Math.min(least, l); sum += l; hits += k.hits(i); low += k.low(i); up += (i - a - (len - 1) / 2) * l; } out.push({ a, len, least, mean: sum / len, hits: hits / len, low: low / len, rise: len > 1 ? up * 12 / (len * (len * len - 1)) : 0 }); }
  const steady = out.filter(w => w.least > (o.least ?? -9)), some = out.filter(w => w.mean > -30); return steady.length ? steady : some.length ? some : out;
};
const pickWindow = (k, n, dice, o = {}) => { const ws = windows(k, n, o); let best = null, top = -1e9; for (const w of ws) { const v = (o.like ? o.like(w) : w.mean * .08 + w.hits * .02) + roll(k.id, w.a, dice) * (o.loose ?? .9); if (v > top) { top = v; best = w; } } return best; };

// ---------------------------------------------------------------- notes that agree
const CLASH = [0, .9, 1.3, .15, 1.7, .4, 1.8, .2, .5, 1.6, .4, 1.7];                    // a bass note so many semitones above the song's root, in a minor key
const FIFTHS = [0, .25, .8, 1.6, 2.2, 2.6, 3]; const circle = k => ((k.minor ? k.root + 3 : k.root) * 7) % 12, apart = (a, b) => { const d = Math.abs(circle(a) - circle(b)); return FIFTHS[Math.min(d, 12 - d)]; };
const bassClash = (note, key) => { const d = ((note - key.root) % 12 + 12) % 12, i = Math.floor(d), f = d - i; return lerp(CLASH[i], CLASH[(i + 1) % 12], f); };
// Every key as a minor one: F sharp major has the notes of D sharp minor
export const dark = k => !k || k.minor ? k : { root: (k.root + 9) % 12, minor: true };
// How far to move a sound so that it sits in the key, and how well it then does. Sounds without a clear note are never in the way
export const tune = (k, key, most = 3, kin = false) => {
  key = dark(key); if (!key || (k.note === null && !k.key)) return { p: 0, cost: 0 }; let best = { p: 0, cost: 9 }; for (let p = -most; p <= most; p++) { let c = Math.abs(p) * .22; if (k.note !== null) c += bassClash(k.note + p, key); else c += apart({ root: (k.key.root + p + 120) % 12, minor: k.key.minor }, key); if (kin && p === 0) c *= .4; if (c < best.cost - 1e-9) best = { p, cost: c }; } return best;
};

// ---------------------------------------------------------------- families: sounds from one track of yours share a name
const ROLE = new Set('bass bassline sub drum drums perc loop loops synth synths lead pad vox vocal voice fx sfx intro outro remix rip og new old final full main cut cuts chop chops chopped choooped repeater repeat groove hard weird slow normal distorted distorttted sample samples unamed named idk the of for and it up version wip type reverse reverseish riser rise noise hit hits one two with my me a an in on to from bpm bar bars key master mix edit take bounce stab ending halftimed doubletime shifted transposed rename resample shitty stolen'.split(' '));
const near = (a, b) => { if (a === b) return true; if (Math.min(a.length, b.length) < 5 || Math.abs(a.length - b.length) > 1) return false; let i = 0; while (i < a.length && a[i] === b[i]) i++; return a.slice(i + 1) === b.slice(i + 1) || a.slice(i + 1) === b.slice(i) || a.slice(i) === b.slice(i + 1) || (a[i] === b[i + 1] && a[i + 1] === b[i] && a.slice(i + 2) === b.slice(i + 2)); };
export const families = ks => {
  const by = new Map(), count = new Map(); for (const k of ks) for (const t of new Set(k.words.trim().split(' '))) if (t.length > 2 && !ROLE.has(t)) count.set(t, (count.get(t) ?? 0) + 1); const main = []; for (const [t] of [...count].sort((a, b) => b[1] - a[1] || (a[0] < b[0] ? -1 : 1))) if (!main.some(m => near(m, t))) main.push(t);
  for (const k of ks) for (const t of new Set(k.words.trim().split(' ').flatMap(t => { const m = main.find(m => near(m, t)); return m ? [m] : []; }))) by.set(t, [...(by.get(t) ?? []), k]);
  const dirs = new Map(); for (const k of ks) { const d = (k.s.dir ?? '').split('/').pop(); if (d) dirs.set(d, [...(dirs.get(d) ?? []), k]); } if (dirs.size > 1) for (const [d, l] of dirs) if (l.length >= 4) by.set('/' + d, l);
  return [...by].filter(([, l]) => l.length >= 4).map(([name, l]) => ({ name, l, ids: new Set(l.map(k => k.id)), bass: l.filter(k => SCORE.bass(k) > 0).length, kinds: ['synth', 'atmos', 'vox', 'tops'].filter(r => l.some(k => SCORE[r](k) > 0)).length }))
    .sort((a, b) => b.l.length - a.l.length || (a.name < b.name ? -1 : 1)).filter((f, i, all) => !all.slice(0, i).some(g => f.l.filter(k => g.ids.has(k.id)).length >= f.l.length * .6));
};

// ---------------------------------------------------------------- what a sound can be. 0: not this
const NOTBASS = / (intro|outro|ending|riser|rise|build|builduper|buildup|breath|fx|sfx|whisper|reverse) /;
export const SCORE = {
  // the line that owns the low end: real lows, in rhythm, and it keeps going
  bass: (k, d = { energy: .5 }) => { if (!k.synced || k.bars < 1 || k.bend > .24 || k.lows < -7.5 || k.level < -22 || k.kind === 'vox' || k.kind === 'fx' || k.named(NOTBASS)) return 0; const on = windows(k, 4).filter(w => w.least > -9 && w.mean > -8).length; if (!on) return 0; return Math.max(.05, 1 + clamp((k.lows + 8) / 7) * .5 + clamp((k.lufs + 20) / 12) * .5 + (k.kind === 'bass' ? .45 : k.kind === 'drums' ? -.35 : .1) + clamp((k.bite + 14) / 11) * lerp(-.25, .9, d.energy) + (k.dense < 1 ? -.5 : clamp(k.dense / 5) * lerp(-.1, .45, d.energy)) - k.bend * 2.2 + (k.bars >= 4 ? .15 : k.bars < 2 ? -.35 : 0)); },
  // a voice above it: speaks in the middle, has some rhythm. The track takes its lows away
  synth: k => { if (!k.synced || k.bars < 1 || k.bend > .24 || k.above < -30 || k.kind === 'vox' || k.kind === 'drums' || (k.tops > -2.2 && k.lows < -25) || k.named(/ (riser|build|builduper|noise) /)) return 0; const bright = clamp((k.bite + 13) / 10); return k.dense < .8 || bright < .25 ? 0 : Math.max(.05, .5 + bright * .9 + clamp(k.dense / 5) * .35 + (k.kind === 'synth' ? .6 : 0) - k.bend * 2 + clamp((k.above + 24) / 12) * .4); },
  // air: no lows to speak of, not busy, long
  atmos: k => { if (!k.synced || k.bars < 2 || k.bend > .34 || k.above < -42 || k.kind === 'drums' || (k.lows > -3.5 && !k.named(/ (intro|outro|ending|atmos|atmosphere|ambient) /)) || k.dense > 5.5 || k.tops > -1.5 && k.mids < -12) return 0; return Math.max(.05, .6 + clamp((-k.lows - 5) / 18) * .7 + clamp(1 - k.dense / 4) * .6 + clamp(k.wide * 2) * .5 + (k.kind === 'fx' || k.kind === 'synth' ? .3 : k.kind === 'vox' ? .15 : -.1) + (k.bars >= 8 ? .3 : 0) + (k.named(/ (intro|atmos|pad|wind|siren|ahs|yearn|freeze|breath|hollow|hollows|hallow|abduction|space|drone|texture) /) ? .35 : 0) - k.bend); },
  vox: k => k.kind === 'vox' && k.above > -40 && (k.synced ? k.bend < .34 : k.sec < 4) ? 1 + clamp((k.above + 30) / 14) * .4 : 0,
  // rhythm above everything: noise loops, percussion
  tops: k => !k.synced || k.bars < 1 || k.bend > .34 || k.lows > -14 || k.tops < -6.5 || k.named(/ (intro|reverse|breath|falling) /) ? 0 : .6 + clamp((k.tops + 7) / 5) * .6 + clamp(k.dense / 3) * .5 + (k.kind === 'drums' ? .5 : 0),
  // something to turn round before a drop, or to let fall after one
  fx: k => k.sec < .25 || k.above < -42 || k.kind === 'drums' || (k.synced && k.bend > .5) ? 0 : (k.kind === 'fx' ? 1.2 : k.kind === 'vox' ? .8 : k.kind === 'synth' ? .6 : k.named(/ (riser|build|builduper) /) ? .9 : .2) + clamp((-k.lows - 4) / 16) * .5,
  kit: k => k.s.kit?.length === 24 ? 1 + [0, 1, 2, 3, 4, 5, 6, 7].filter(i => k.s.kit[i * 3] >= 0).length * .2 : 0,
};
const NEED = { bass: 4, synth: 3, atmos: 3, vox: 3, tops: 2, fx: 3, kit: 3 };

// ---------------------------------------------------------------- choosing
// Which sounds play which part. What you pinned stays; a locked part keeps what it had
export const choose = (all, st, given = null) => {
  given = dark(given); const ks = all.filter(k => !st.ban?.[k.id]), d = st.dials, fam = families(ks), dice = (...k) => roll(st.salt.bass, ...k), can = fam.filter(f => f.l.length >= 4 && f.kinds + f.bass > 1); let theme = null; if (st.theme && st.theme !== '*') theme = fam.find(f => f.name === st.theme) ?? null; else if (st.theme !== '*' && can.length && dice('mixed') >= d.variety * .3) { const v = can.map(f => [f, Math.log(Math.min(40, f.l.length)) * .85 + (f.bass ? .3 : -.5) + f.kinds * .12 + luck(dice('theme', f.name))]); theme = v.reduce((a, b) => b[1] > a[1] ? b : a)[0]; }
  const home = (1 - d.variety) * 1.7 + .35, byId = new Map(ks.map(k => [k.id, k])), taken = new Set(), out = { theme: theme?.name ?? '', key: null }; let key = given;
  const take = part => {
    const role = part === 'drums' ? 'kit' : part, had = st.picks?.[part]; if (st.lock[part] && had?.length) { const l = had.map((q, i) => { const pin = byId.get(st.pins?.[part]?.[i]), k = pin ?? byId.get(q.id); return k && { k, p: k.id === q.id ? q.p ?? 0 : tune(k, key).p }; }).filter(Boolean); if (l.length) return l; }          /* held, but what you choose for it yourself still comes in */
    const got = [], pool = ks.map(k => [k, SCORE[role](k, d)]).filter(q => q[1] > 0); for (let i = 0; i < NEED[role]; i++) {
      const pin = byId.get(st.pins?.[part]?.[i]); if (pin) { got.push({ k: pin, p: tune(pin, key).p }); taken.add(pin.id); if (part === 'bass' && i === 0) key ??= keyOf(pin); continue; } let best = null, top = -1e9;
      for (const [k, sc] of pool) { if (got.some(g => g.k === k) || (taken.has(k.id) && role !== 'fx' && role !== 'kit')) continue; const t = tune(k, key, role === 'bass' ? 2 : 3, !!theme?.ids.has(k.id)); if (t.cost > (role === 'bass' ? 1.1 : .95)) continue; let v = sc - t.cost * .8 + (theme?.ids.has(k.id) ? home : 0) + (k.s.star ? .7 : 0) + luck(roll(st.salt[part], part, i, k.id)) * (role === 'bass' && !i ? .36 : .44);
        if (role === 'synth') { const b = out.bass?.[Math.min(i, out.bass.length - 1)]?.k; if (b) v += clamp((-7.5 - b.bite) / 5) * clamp((k.bite + 12) / 9) * 1.6; } if (role === 'bass' && i < 2) v -= clamp((-5.5 - k.sub) / 6) * 1.5; if (role === 'bass' && i) v -= got.reduce((a, g) => a + clamp(1 - Math.abs(g.k.bite - k.bite) / 10 - Math.abs(g.k.dense - k.dense) / 6) * .45 + (same(g.k, k) ? .9 : 0), 0); else if (i) v -= got.reduce((a, g) => a + (same(g.k, k) ? .8 : 0), 0); if (v > top) { top = v; best = { k, p: t.p }; } }
      if (!best) break; got.push(best); if (role !== 'kit') taken.add(best.k.id); if (role === 'bass' && i === 0) key ??= keyOf(best.k);
    } return got;
  };
  // one name with a number behind it: two bounces of the same thing
  const same = (a, b) => { const q = k => k.words.replace(/ (remix|repeater|full|loop|og) /g, ' ').trim(); return q(a) === q(b) || (Math.abs(a.s.lufs - b.s.lufs) < .15 && a.bars === b.bars && a.s.hits === b.s.hits); }, keyOf = k => k.note !== null ? { root: Math.round(k.note) % 12, minor: true } : dark(k.key);
  for (const part of ['bass', 'atmos', 'synth', 'vox', 'tops', 'fx', 'drums']) { out[part] = take(part); if (!key) { const t = out[part].find(g => g.k.key || g.k.note !== null); if (t) key = keyOf(t.k); } } out.key = key; return out;
};

// Others that could take a sound's place in a part, the best first
export const rivals = (ks, st, part, key) => { const role = part === 'drums' ? 'kit' : part, fam = families(ks), home = fam.find(f => f.ids.has(st.picks?.bass?.[0]?.id)); return ks.filter(k => !st.ban?.[k.id]).map(k => { const s = SCORE[role](k, st.dials), t = tune(k, key, role === 'bass' ? 2 : 3, !!home?.ids.has(k.id)); return { id: k.id, n: k.n, v: s > 0 && t.cost <= 1.1 ? s - t.cost * .8 + (home?.ids.has(k.id) ? .8 : 0) : -1 }; }).filter(q => q.v > 0).sort((a, b) => b.v - a.v); };

// ---------------------------------------------------------------- the arrangement
const DIP = 1, GLIDE = 2, CALM = 0, BUILD = 1, DROP = 2, BREAK = 3; const LEAD = { riser: 1, roll: 2, rev: 4, impact: 8, sub: 16, down: 32, laser: 64, horn: 128 };
// energy, density, bright, space, tension, drive, morph, weight: at the start of a section and at its end
const MOOD = { intro: [[.28, .46, .42, .66, .36, .38, .5, .45], [.38, .5, .5, .64, .46, .42, .5, .45]], tease: [[.38, .48, .45, .6, .42, .42, .5, .45], [.48, .5, .52, .6, .5, .45, .5, .45]], build: [[.46, .5, .45, .56, .52, .46, .5, .44], [.78, .57, .74, .55, .85, .56, .5, .32]], drop: [[.8, .5, .56, .42, .46, .55, .5, .52], [.86, .54, .6, .43, .52, .58, .5, .52]], break: [[.33, .5, .45, .72, .4, .4, .5, .45], [.42, .5, .52, .72, .52, .43, .5, .45]], outro: [[.4, .46, .46, .66, .36, .4, .5, .45], [.2, .42, .34, .74, .28, .34, .5, .4]] };
const ORDER = ['intro', 'tease', 'build', 'drop1', 'drop1b', 'break', 'build2', 'drop2', 'half', 'drop2b', 'break2', 'build3', 'drop3', 'drop3b', 'outro'], NAME = { intro: 'INTRO', tease: 'INTRO B', build: 'BUILD', drop1: 'DROP', drop1b: 'DROP B', break: 'BREAK', build2: 'BUILD 2', drop2: 'DROP 2', drop2b: 'DROP 2B', half: 'HALF-TIME', break2: 'BREAK 2', build3: 'BUILD 3', drop3: 'DROP 3', drop3b: 'DROP 3B', outro: 'OUTRO' }, UID = 900; export { ORDER, UID };
const KIND = k => k.startsWith('drop') || k === 'half' ? DROP : k.startsWith('build') ? BUILD : k.startsWith('break') ? BREAK : CALM;
// role: what happens in it. later: after the first break, where the second set of sounds takes over. more: the second half of a drop
export const about = key => ({ key, role: /^(drop|build|break)/.exec(key)?.[0] ?? key, later: /[23]|half/.test(key), more: /^drop\d?b/.test(key) || key === 'half' });
export const arrange = st => {
  const d = st.dials, u = (...k) => roll('form', st.salt.form, ...k), want = Math.round(lerp(56, 176, d.length) / 8 + (u('long') - .5) * 2.6 * Math.min(1, d.length * 4)) * 8, hot = d.energy + (u('hot') - .5) * .5, S = { intro: 8, tease: 0, build: 8, drop1: 16, drop1b: 0, break: 8, build2: 0, drop2: 16, drop2b: 0, half: 0, break2: 0, build3: 0, drop3: 0, drop3b: 0, outro: 0 };
  const grow = hot > .5 ? [['build2', 8], ['drop1b', 16], ['outro', 8], ['drop2b', 16], ['tease', 8], ['break', 8], ['break2', 8, 'build3', 8, 'drop3', 16], ['outro', 8], ['drop3b', 16]] : [['build2', 8], ['outro', 8], ['tease', 8], ['drop1b', 16], ['break', 8], ['drop2b', 16], ['outro', 8], ['break2', 16, 'build3', 8, 'drop3', 16], ['drop3b', 16]]; for (let i = 1; i < grow.length; i++) if (u('swap', i) < .34) [grow[i - 1], grow[i]] = [grow[i], grow[i - 1]];
  let n = 56; for (const g of grow) { const add = g.filter(x => typeof x === 'number').reduce((a, b) => a + b, 0); if (n + add > want + 4) { if (add > 8) continue; break; } for (let i = 0; i < g.length; i += 2) S[g[i]] += g[i + 1]; n += add; } if (S.drop3b && !S.drop3) S.drop3b = 0; if (S.drop2b && u('half') < .12 + d.variety * .4) S.half = 8; else if (S.drop1b && u('short') < .22) S.drop1b = 8; if (u('cold') < .14 && !S.tease) S.intro = 4;
  return finish(ORDER.filter(k => S[k] > 0).map(k => ({ ...about(k), id: UID + ORDER.indexOf(k), name: NAME[k], bars: S[k], kind: KIND(k) })), st);
};
// An arrangement of yours: what each section is for follows from its kind and from what came before it
export const follow = (sec, st) => {
  const real = s => { const k = ORDER[s.id - UID]; return k && KIND(k) === s.kind ? k : null; }, kept = new Set(sec.map(real));          // a section you copied never takes the place of one that was there
  const used = new Set(), n = { [DROP]: 0, [BUILD]: 0, [BREAK]: 0 }; let was = -1, calm = 0; return finish(sec.map((s, i) => { let k = ORDER[s.id - UID]; if (k && KIND(k) !== s.kind) k = null; if (!k || used.has(k)) { if (s.kind === DROP) k = was === DROP ? `drop${Math.min(3, n[DROP])}b` : `drop${Math.min(3, ++n[DROP])}`; else if (s.kind === BUILD || s.kind === BREAK) { const b = s.kind === BUILD ? 'build' : 'break', c = Math.min(3, ++n[s.kind]); k = c > 1 ? b + c : b; } else k = i === sec.length - 1 && i ? 'outro' : n[DROP] ? `break${Math.min(3, ++n[BREAK] + 1)}` : calm++ ? 'tease' : 'intro'; } else if (s.kind !== CALM) n[s.kind] = Math.max(n[s.kind], +(/\d/.exec(k)?.[0] ?? 1)); else calm++; was = s.kind; const a = about(k); while (used.has(k) || (kept.has(k) && real(s) !== k)) k += '\''; used.add(k); return { ...a, key: k, id: s.id, name: s.name, bars: s.bars, kind: s.kind, hand: s.hand, yours: s }; }), st); };
const finish = (list, st) => { const d = st.dials, f = d.fx, lift = (d.energy - .5) * .16; return list.map((s, i) => {
  const k = s.key, nx = list[i + 1], tail = !nx, toDrop = nx?.kind === DROP, me = { ...s, first: i === 0, last: tail, next: nx }; if (s.yours) return me; const q = (w, p) => roll('omen', st.salt.fx, k, w) < p, m = (MOOD[s.role === 'half' ? 'drop' : s.role] ?? MOOD.intro).map(a => a.map((v, j) => clamp(v + (j === 0 || j === 5 ? lift + (s.later ? .04 : 0) : j === 1 ? (d.drums - .5) * .12 : 0), .02, .98)));
  let omen = 0; if (s.kind === BUILD || (toDrop && s.kind !== DROP)) omen |= (f > .04 ? LEAD.riser : 0) | (q('roll', .35 + f * .7) ? LEAD.roll : 0) | (q('rev', f * .8) ? LEAD.rev : 0); if (s.kind === DROP) omen |= s.more ? q('imp', .2 + f * .6) ? LEAD.impact : 0 : LEAD.impact | (q('sub', .3 + f * .7) ? LEAD.sub : 0) | (q('laser', (f - .45) * .9) ? LEAD.laser : 0); if (s.kind === BREAK || s.role === 'outro') omen |= q('down', .25 + f * .8) ? LEAD.down : 0; if ((s.kind === DROP || s.kind === BREAK) && !tail && q('rev2', f * .55)) omen |= LEAD.rev;
  /* now and then somebody puts a hand on the record */ const fill = tail || !q('fill', f * 1.05 - (s.kind === DROP ? .05 : .2)) ? -1 : s.kind === DROP && q('hand', f * .28) ? 8 : (s.kind === BUILD ? [0, 7, 0, 5] : [1, 2, 0, 3])[Math.floor(roll('fill', st.salt.fx, k) * 4)]; return { ...me, hand: toDrop ? DIP : s.kind === BREAK || s.role === 'outro' ? GLIDE : 0, omen, fill, mac: m[0], end: m[1] }; }); };

// ---------------------------------------------------------------- the drums
// How busy each ready-made groove is, and the tempo it is for
const BUSY = { 'Two-step': .12, 'Two-step, ghosts': .42, Roller: .62, Neuro: .78, 'Jump up': .38, 'Chopped break': .7, Jungle: .95, 'Swung break': .55, Dubstep: .4, Trap: .65, Garage: .5, 'Four to the floor': .35, 'Half-time': .45 }, FAST = ['Two-step', 'Two-step, ghosts', 'Roller', 'Neuro', 'Jump up', 'Chopped break', 'Jungle', 'Swung break'], MIDDLE = ['Dubstep', 'Trap', 'Half-time'], SLOW = ['Garage', 'Four to the floor', 'Trap'];
export const STYLES = [['', 'Whatever fits the tempo'], ['roll', 'Rollers', ['Roller', 'Two-step, ghosts', 'Two-step']], ['neuro', 'Neuro', ['Neuro', 'Two-step, ghosts', 'Roller']], ['jump', 'Jump up', ['Jump up', 'Two-step', 'Roller']], ['break', 'Breaks', ['Chopped break', 'Jungle', 'Swung break']], ['half', 'Half-time', ['Half-time', 'Dubstep', 'Trap']], ['four', 'Four to the floor', ['Four to the floor', 'Garage']]];
export const groove = n => read(GROOVES.flatMap(g => g[1]).find(g => g[0] === n)[1]), rest = () => Array.from({ length: 8 }, () => ({ len: 16, turn: 0, mute: 0, s: [] })), row = t => read([t])[0];
const longer = (l, n = 64) => l.map(a => a.s.length ? { ...a, len: n, s: Array.from({ length: Math.floor(n / a.len) }, (_, t) => a.s.map(q => [q[0] + t * a.len, ...q.slice(1)])).flat() } : { ...a, len: 16 });
const put = (lane, i, s) => { if (!lane.s.length) lane.len = 64; lane.s = [...lane.s.filter(q => q[0] !== i), [i, ...s]].sort((a, b) => a[0] - b[0]); }, wipe = (lane, a, b) => { lane.s = lane.s.filter(q => q[0] < a || q[0] >= b); };
const hit = (v, r = 1, hard = 0) => [r, v, 100, 0, 0, 2, hard ? 2 : 0];
// Four bars: the groove twice, and its last bar turns round
const backed = l => { if (!l[2].s.length && l[1].s.length) l[2] = { len: l[1].len, turn: 0, mute: 0, s: l[1].s.filter(q => q[2] >= 88).map(q => [q[0], 1, 58, 100, 0, 0, 2, 0]) }; return l; };
const ENDS = [l => { put(l[1], 61, hit(38)); put(l[1], 63, hit(52)); }, l => { wipe(l[0], 58, 64); put(l[0], 58, hit(88)); put(l[1], 62, hit(60)); put(l[1], 63, hit(74, 2)); }, l => { wipe(l[0], 56, 64); put(l[1], 60, hit(100, 1, 1)); put(l[1], 62, hit(74)); put(l[1], 63, hit(66, 2)); }, l => { wipe(l[0], 56, 64); for (const i of [56, 58, 59, 61, 62]) put(l[1], i, hit(i === 56 ? 84 : 58 + (i - 56) * 5)); put(l[1], 63, hit(88, 3)); }];
export const drumLetters = (st, song, names) => {
  const d = st.dials, u = (...k) => roll('drums', st.salt.drums, ...k), style = STYLES.find(s => s[0] === st.style)?.[2], pool = style ?? (song >= 155 ? FAST : song >= 134 ? MIDDLE : SLOW), want = d.drums, best = (tag, not, more = 0) => pool.filter(n => n !== not || pool.length === 1).map(n => [n, -Math.abs(BUSY[n] - clamp(want + more)) * 2.6 + luck(u(tag, n)) * .34]).reduce((a, b) => b[1] > a[1] ? b : a)[0];
  const one = names?.[0] ?? best('one'), two = names?.[1] ?? best('two', one, .12), end = (l, tag) => { const p = want * 1.1 + .15; if (u('end', tag) < p) ENDS[Math.min(3, Math.floor(u('which', tag) * (2 + want * 2.4)))](l); return l; }, L = Array.from({ length: 8 }, rest), slow = pool === SLOW || pool === MIDDLE;
  const over = (tag, at, soft = .3) => want > at + (u(tag) - .5) * soft, tops = l => { if (over('ride', .58) && !l[5].s.length) l[5] = row('x.o.x.o.x.o.x.o.'); if (over('hats', .75) && l[3].s.length) l[3] = row('-o-o-o-o-o-o-o-2'); if (over('rims', .42) && !l[7].s.length) l[7] = row(u('rim') < .5 ? '...g..g....g..g.' : '......?...?.....'); if (!over('bare', .16, .16)) l[7] = { len: 16, turn: 0, mute: 0, s: [] }; return l; };
  L[0] = rest(); L[0][3] = row(over('far', .5, .6) ? '..o-..o-..o-.?o-' : '..o...o-..o...o.'); L[0][7] = row('...o......-.....|...o......?...-.'); L[0][5] = row(over('far2', .62, .6) ? 'o...............|........-.......' : ''); if (!L[0][5].s.length) L[0][5].len = 16;          // A: far away
  L[1] = rest(); L[1][3] = row('..x...x...x...x.'); L[1][7] = row('...g..g...g..g..'); if (u('soft') < .35 || slow) { L[1][0] = row('x...............'); L[1][0].s.forEach(q => { q[2] = 30; }); } L[1][2] = row('....-.......-...');       // B: gathering. The kick, the snare and everything low wait for the drop
  L[2] = end(longer(groove(one)), 'c'); L[3] = end(tops(longer(groove(one))), 'd'); L[5] = end(tops(longer(groove(two))), 'f'); L[6] = end(tops(longer(groove(two))), 'g'); if (!L[6][5].s.length) L[6][5] = row('x...x...x...x...'); L[4] = longer(groove('Half-time')); L[4][0].s = L[4][0].s.filter(q => q[0] % 32 === 0); L[4][1].s = L[4][1].s.filter(q => q[0] % 16 === 8); 
  L[7] = groove('Snare roll'); for (const i of [2, 3, 4, 5, 6]) backed(L[i]); return { letters: L, names: [one, two] };
};
const drumsIn = s => ({ intro: -1, tease: 0, build: 1, half: 4, break: s.later ? 4 : -1, outro: 0, drop: s.later ? s.more ? 6 : 5 : s.more ? 3 : 2 })[s.role] ?? 0;
// The built-in drums are shaped anew every time, within what still sounds like a kit
// How loud a hit of yours should be to stand where the built-in drum stood: kick, snare, clap, hat, open hat, ride, tom, rim
const HITS = [-2, -4.5, -15, -23, -24, -24, -11, -18];
const SHAPE = { kpunch: [.55, .88], kdecay: [.12, .21], stune: [176, 246], ssnap: [.7, 1], sdecay: [.075, .15], htone: [.34, .72], hdecay: [.022, .05], hlevel: [-14, -10], drive: [.12, .46], room: [.03, .16] };
const shaped = u => ({ ...Object.fromEntries(Object.entries(SHAPE).map(([k, [a, b]]) => [k, Math.round(lerp(a, b, (u('shape', k) + u('shape2', k)) / 2) * 1000) / 1000])), crush: u('crush') < .16 ? .09 : 0 });

// ---------------------------------------------------------------- how loud each part stands, in LUFS, and what its track does
const LOUD = { bass: -13.8, synth: -17.8, atmos: -20, vox: -17.5, tops: -25.5, fx: -17.5 };
export const TRACKS = { drums: { name: 'DRUMS', type: 1, par: { level: -4.8 } }, bass: { name: 'BASS', type: 10, par: { duck: .55, lowcut: 24 } }, synth: { name: 'SYNTH', type: 10, par: { duck: .5, lowcut: 180, space: .16, echo: .1 } }, atmos: { name: 'ATMOS', type: 10, par: { duck: .42, lowcut: 170, space: .3 } }, vox: { name: 'VOICE', type: 10, par: { duck: .35, lowcut: 150, space: .24, echo: .18 } }, tops: { name: 'TOPS', type: 10, par: { duck: .35, lowcut: 400, space: .08 } }, fx: { name: 'FX', type: 10, par: { duck: .4, lowcut: 130, space: .2 } }, omen: { name: 'OMEN', type: 6, par: { level: -12.5 } } };
const gain = (k, want, whole) => { let g = want - (whole ? k.lufs : k.above); if (whole) g = Math.min(g, -14.4 - (k.level + Math.max(k.sub, -40))); return Math.round(clamp(g, -20, 14) * 2) / 2; };         // and a sub that a loudness meter hardly hears is held back by its own level

// ---------------------------------------------------------------- the song
// ks: what is known about every sound (from `know`). st: the dials and dice. song: its tempo
// given: sections that stay as they are, and a key you set
export const compose = (ks, st, song, given = null) => {
  const d = st.dials, S = given?.sec ? follow(given.sec, st) : arrange(st), picks = choose(ks, st, given?.key ?? null), key = picks.key ?? { root: 5, minor: true }, u = (part, ...k) => roll(part, st.salt[part], ...k), us = (part, s, ...k) => u(part, s.key, st.sec?.[s.key] ?? 0, ...k); let ids = 0; const newId = () => ++ids;
  const sec = given?.sec ? given.sec : S.map(s => ({ id: s.id, name: s.name, bars: s.bars, kind: s.kind, hand: s.hand, omen: st.off.fx ? s.omen & (LEAD.impact | LEAD.roll) : s.omen, fill: st.off.fx ? -1 : s.fill, root: key.root, scale: 0, mac: s.mac, end: s.end, letter: [] })), L = lay(sec), T = Object.fromEntries(PARTS.map(p => [p[0], []]));
  // a piece of a sound: `beat` beats into section s, `len` beats long, from `from` bars into the sound
  const piece = (g, s, beat, len, from, o = {}) => { const k = g.k, spb = k.synced ? 60 / k.bpm : 60 / song, c = { id: newId(), s: s.id, at: beat, len, f: k.id, n: k.n, off: Math.max(0, from * 4 * spb), bpm: k.bpm, g: 0, p: g.p ?? 0, fi: 0, fo: 0, lp: 0, rv: false, mu: false, sy: k.synced ? 0 : 2, ...o }; return c; }, add = (part, ...cs) => { T[part] = lay1(T[part], cs.flatMap(c => { const left = L.by.get(c.s).len - c.at, len = Math.min(c.len, left); return len > .06 ? [{ ...c, len, lp: c.lp < len ? c.lp : 0, fi: Math.min(c.fi, len), fo: Math.min(c.fo, len) }] : []; }), L, song, newId); },       // nothing runs on into the next section
    reach = (g, from) => { const k = g.k; return k.synced ? k.sec * k.bpm / 60 - from * 4 : (k.sec - from * 240 / song) * song / 60 / 2 ** ((g.p ?? 0) / 12); };                 // how many beats of it are left. Without a tempo of its own, moving its pitch changes how long it lasts
  // the same sound all through a stretch: it goes round if it is shorter. from, n: where in the sound, and how many bars of it
  const bed = (part, g, s, bar, bars, from, n, o = {}) => { const len = bars * 4, lp = n * 4 < len ? n * 4 : 0; add(part, piece(g, s, bar * 4, len, from, { lp, ...o })); };
  const drops = S.filter(s => s.kind === DROP), no = new Set(Object.keys(st.off).filter(k => st.off[k]));

  // ---- BASS: one line, cut from a few sounds
  const lead = {}, empty = k => k ? clamp((-7.5 - k.bite) / 5) : 0;                    // 0: it speaks for itself. 1: nothing but lows
  const B = picks.bass, many = Math.min(B.length, 1 + Math.floor(d.variety * 3 + u('bass', 'many') * .999)); if (B.length && !no.has('bass')) drops.forEach((s, di) => {
    const second = s.later, b = s.more, m = lead[s.key] = B[(second ? 1 : 0) % many], alt = B[((second ? 1 : 0) + 1 + (b && many > 2 ? 1 : 0)) % many] ?? m, v = us('bass', s, 'form'), bold = d.variety + (us('bass', s, 'bold') - .5) * .36, form = bold < .2 ? 'AAAA' : bold < .52 ? ['AABA', 'AAAB', 'AAAA'][Math.floor(v * 3)] : ['ABAB', 'AABB', 'ABAC', 'AABC'][Math.floor(v * 4)], src = { A: m, B: alt === m ? m : alt, C: B[(many > 2 ? 2 : 1) % many] ?? alt }, G = g => gain(g.k, LOUD.bass + (d.energy - .6) * 3.4, true), place = {}, spot = (g, tag) => place[g.k.id + tag] ??= pickWindow(g.k, g.k.bars >= 8 && u('bass', 'long', g.k.id) < d.variety * 1.2 - .05 ? 8 : 4, `${st.salt.bass}.${second ? 2 : 1}.${st.sec?.[s.key] ?? 0}`, { like: w => w.mean * .12 + w.low * .05 + w.hits * lerp(.01, .06, d.energy) });
    for (let j = 0; j < s.bars / 4;) { const g = src[form[j % 4]]; let n = 1; while (j + n < s.bars / 4 && src[form[(j + n) % 4]] === g) n++; const w = spot(g, ''), len = w.len >= 8 ? 8 : w.len >= 4 ? 4 : w.len >= 2 ? 2 : 1; bed('bass', g, s, j * 4, n * 4, w.a + (len === 8 && n === 1 && j % 2 ? 4 : 0), Math.min(len, n * 4), { g: G(g) }); j += n; }
    // the same place in the bar, from another sound (or from this one): `bar`.`beat` of the section for `len` beats
    const cut = (g, bar, beat, len, o = {}) => { const w = spot(g, ''), span = w.len >= 4 ? 4 : w.len >= 2 ? 2 : 1, from = w.a + (o.take ?? bar) % span + (o.beat ?? beat) / 4; const { take: _t, beat: _b, rev, ...q } = o; let c = piece(g, s, bar * 4 + beat, len, from, { g: G(g), ...q }); if (rev) c = { ...reverse({ ...c, rv: false }, song), g: c.g }; add('bass', c); }, c = d.chop, on = (j, op, p) => us('bass', s, j, op) < p;
    for (let j = 0; j < s.bars / 4; j++) { const g = src[form[j % 4]], o = src[form[j % 4]] === alt ? m : alt, a = j * 4, last = j === s.bars / 4 - 1;
      if (on(j, 'weave', (c - .62) * 1.6)) for (let q = 0; q < 4; q++) cut(q % 2 ? o : g, a + q, 2, 2); else if (on(j, 'swap', c * .55)) cut(o, a + 2, 0, 2, { take: 0 });
      if (on(j, 'flip', (c - .15) * .55)) cut(g, a + 1, 2, 2, { rev: true });
      if (on(j, 'answer', .06 + c * .85)) cut(o === g ? g : o, a + 3, on(j, 'half', .5) ? 2 : 0, on(j, 'half', .5) ? 2 : 4, o === g ? { take: 0 } : {});
      if (on(j, 'stut', (c - .08) * .85)) { const long = last || on(j, 'long', .3), turn = on(j, 'fast', .45) ? .25 : .5; cut(on(j, 'who', .5) ? g : o, a + 3, long ? 2 : 3, long ? 2 : 1, { lp: turn, take: 0, beat: 0 }); } }
    if (!s.last && us('bass', s, 'gap') < .25 + d.fx * .6) { const p = s.bars * 4 - (us('bass', s, 'gap2') < .5 ? 1 : .5); T.bass = T.bass.flatMap(q => q.s === s.id && q.at + q.len > p ? q.at >= p - 1e-6 ? [] : [{ ...q, len: p - q.at, lp: q.lp && q.lp < p - q.at ? q.lp : 0 }] : [q]); }        // a breath before what comes next
    void di;
  });

  // ---- SYNTH: a second voice in the drops, the rising stutter before them, and the tune of a break
  const Y = picks.synth, mainDense = B[0]?.k.dense ?? 0; if (Y.length && !no.has('synth')) S.forEach(s => {
    const second = s.later, g = Y[(second ? 1 : 0) % Y.length]; if (s.kind === DROP) {
      const gap = empty(lead[s.key]?.k), p = d.layers * 1.15 - (!s.later && !s.more ? .28 : .08) + gap * 1.2; if (us('synth', s, 'in') >= p) return; const full = gap > .5 || (g.k.dense + mainDense < 7 && d.layers > .6 && us('synth', s, 'full') < d.layers), w = pickWindow(g.k, 4, st.salt.synth + '.' + s.key, {}), n = w.len >= 4 ? 4 : w.len >= 2 ? 2 : 1, want = LOUD.synth + (d.layers - .5) * 3 + gap * 3, G = gain(g.k, want), from = gap < .5 && s.bars >= 16 && us('synth', s, 'late') < .6 ? 8 : 0;
      if (full) bed('synth', g, s, from, s.bars - from, w.a, n, { g: G, fi: .02 }); else for (let j = from / 4; j < s.bars / 4; j++) add('synth', piece(g, s, (j * 4 + 2) * 4, 8, w.a + (n >= 4 ? 2 : 0), { g: G, lp: n < 2 ? n * 4 : 0, fo: .25 }));          // answers in the second half of each phrase
    } else if (s.kind === BUILD && us('synth', s, 'rise') < .3 + d.fx * .75) {                                                         // its first moment, again and again, faster and faster
      const r = B.length && us('synth', s, 'who') < .55 ? B[(second ? 1 : 0) % many] : g, w = pickWindow(r.k, 4, st.salt.synth + '.up', {}), G = gain(r.k, LOUD.synth - .5), b = s.bars * 4; let p = b - 16; for (const [len, lp] of [[8, 2], [4, 1], [2, .5], [1, .25]]) { add('synth', piece(r, s, p, len, w.a, { lp, g: G - (b - p) / 8, fi: .01, p: r.p })); p += len; }
    } else if (s.kind === BREAK && us('synth', s, 'tune') < .35 + d.layers * .6) { const w = pickWindow(g.k, 4, st.salt.synth + '.b', {}), n = w.len >= 4 ? 4 : w.len; bed('synth', g, s, s.bars >= 16 ? 8 : 4, s.bars >= 16 ? 8 : s.bars - 4, w.a, n, { g: gain(g.k, LOUD.synth - 1), fi: 4, fo: 2 }); }
  });

  // ---- ATMOS: carries the intro, the breaks and the end, and lies underneath the rest
  const A = picks.atmos; if (A.length && !no.has('atmos')) { const calm = (s, g, want, o = {}) => { const n = Math.min(s.bars, 16), w = pickWindow(g.k, n, st.salt.atmos + '.' + s.key, { least: -14, like: w => w.mean * .06 + (o.up ? w.rise * .5 : 0) }), len = w.len >= 16 ? 16 : w.len >= 8 ? 8 : w.len >= 4 ? 4 : w.len >= 2 ? 2 : 1; bed('atmos', g, s, 0, s.bars, w.a, len, { g: gain(g.k, want), fi: o.fi ?? 0, fo: o.fo ?? 0 }); };
    S.forEach(s => { const x = A[(s.role === 'break' || s.later ? /3/.test(s.key) ? 2 : 1 : 0) % A.length]; if (s.role === 'intro') calm(s, A[0], LOUD.atmos + 1, { fi: 8 }); else if (s.role === 'tease') calm(s, A[0], LOUD.atmos); else if (s.kind === BREAK) calm(s, x, LOUD.atmos + 2, { fi: .5 }); else if (s.role === 'outro') calm(s, A[0], LOUD.atmos, { fi: 1, fo: Math.min(16, s.bars * 2) }); else if (s.kind === BUILD) calm(s, x, LOUD.atmos + .5, { up: true, fo: 1 }); else if (us('atmos', s, 'under') < d.layers * 1.1 - .35) calm(s, x, LOUD.atmos - 6, { fi: 2 }); }); }

  // ---- VOICE: where a drop is about to happen, where the bass breathes, and alone in the break
  const V = picks.vox; if (V.length && !no.has('vox') && d.vocals > .02) { const peak = k => { let b = 0; for (let i = 1; i < Math.min(4, k.bars); i++) if (k.loud(i) > k.loud(b) + 2) b = i; return b; }, say = (s, g, bar, most, want, o = {}) => { const k = g.k, p = k.synced ? peak(k) : 0, len = Math.min(most, reach(g, p)); if (len > .1) add('vox', piece(g, s, bar * 4 + (o.beat ?? 0), len, p, { g: gain(k, want), fo: Math.min(1, len / 4), fi: .01 })); };
    S.forEach((s, i) => { const g = V[Math.floor(us('vox', s, 'who') * V.length)], h = V[Math.floor(us('vox', s, 'who2') * V.length)]; if (S[i + 1]?.kind === DROP && us('vox', s, 'pre') < .15 + d.vocals * 1.1) say(s, g, s.bars - (g.k.bars >= 2 ? 2 : 1), g.k.bars >= 2 ? 7.5 : 3.5, LOUD.vox); if (s.kind === DROP) for (let j = 1; j < s.bars / 4; j += 2) if (us('vox', s, j, 'in') < d.vocals * .85 - .05) say(s, h, j * 4 + 3, 4, LOUD.vox - 1); if (s.kind === BREAK && us('vox', s, 'br') < .2 + d.vocals * 1.2) { say(s, h, 0, 16, LOUD.vox - .5); if (s.bars >= 8 && us('vox', s, 'br2') < d.vocals) say(s, g, 4, 8, LOUD.vox - 1); } if ((s.role === 'tease' || (s.role === 'intro' && S[i + 1]?.role !== 'tease')) && s.bars >= 8 && us('vox', s, 'int') < d.vocals * .9) say(s, g, 4, 8, LOUD.vox - 3); }); }

  // ---- TOPS: noise and percussion above the drums
  const O = picks.tops; if (O.length && !no.has('tops')) S.forEach(s => { const g = O[(s.later ? 1 : 0) % O.length], w = pickWindow(g.k, 4, st.salt.tops + '.' + s.key, { least: -14 }), n = w.len >= 4 ? 4 : w.len >= 2 ? 2 : 1, go = (from, want, o) => bed('tops', g, s, from, s.bars - from, w.a, n, { g: gain(g.k, want), ...o }); if (s.kind === DROP) { for (let j = 0; j < s.bars; j += 8) { const q = O[Math.floor(us('tops', s, 'who', j) * O.length)], v = pickWindow(q.k, 4, st.salt.tops + '.' + s.key + j, { least: -14 }), m = v.len >= 4 ? 4 : v.len >= 2 ? 2 : 1; if (us('tops', s, 'in', j) < d.layers * .75 + d.drums * .3 - (j ? .1 : !s.later && !s.more ? .6 : .3)) bed('tops', q, s, j, 8, v.a, m, { g: gain(q.k, LOUD.tops + d.layers * 2), fi: .05, fo: .25 }); } } else if (s.kind === BUILD && us('tops', s, 'in') < .5 + d.layers * .5) go(0, LOUD.tops - 1, { fi: s.bars * 3 }); else if (s.role === 'tease' && us('tops', s, 'in') < .8) go(0, LOUD.tops - 2, { fi: 8 }); else if (s.role === 'outro' && us('tops', s, 'in') < .6) go(0, LOUD.tops - 2, { fo: 12 }); });

  // ---- FX: a sound turned round so that it lands on the drop, and one that falls away after it
  const F = picks.fx; if (F.length && !no.has('fx')) S.forEach((s, i) => { const nx = S[i + 1], f = d.fx, g = F[Math.floor(us('fx', s, 'who') * F.length)], k = g.k; if (nx && (nx.kind === DROP || nx.kind === BREAK || nx.role === 'build') && us('fx', s, 'swell') < f * 1.15 - (nx.kind === DROP ? 0 : .25)) { const w = k.synced && k.bars >= 2 ? pickWindow(k, 2, st.salt.fx + '.' + s.key, { least: -12, like: w => -w.rise * .6 + w.mean * .05 }) : { a: 0 }, len = Math.min(nx.kind === DROP ? 8 : 4, reach(g, w.a), s.bars * 4), at = s.bars * 4 - len; if (len > .4) { const c = piece(g, s, at, len, w.a, { g: gain(k, LOUD.fx - 1) }); add('fx', { ...reverse({ ...c, rv: false }, song), fi: len * .75, fo: .03 }); } }
    if (s.kind === BREAK || (s.kind === DROP && !s.more)) { const h = F[Math.floor(us('fx', s, 'fall') * F.length)], w = h.k.synced && h.k.bars >= 2 ? pickWindow(h.k, 2, st.salt.fx + '.f' + s.key, { least: -14, like: w => -w.rise * .5 + w.mean * .05 }) : { a: 0 }, len = Math.min(8, reach(h, w.a)); if (us('fx', s, 'down') < f * .9 - .2 && len > .4) add('fx', piece(h, s, 0, len, w.a, { g: gain(h.k, LOUD.fx - (s.kind === DROP ? 5 : 2)), fo: len * .7 })); } });

  // ---- DRUMS, and the tracks
  const dl = drumLetters(st, song, st.lock.drums ? st.picks?.grooves : null), from = new Set(), kit = () => { if (!picks.drums.length || u('drums', 'kit') > .76) return null; const l = Array.from({ length: 8 }, (_, i) => { const has = picks.drums.filter(g => g.k.s.kit[i * 3] >= 0), k = u('drums', 'own', i) < (i < 2 ? .5 : .22) ? null : has[Math.floor(u('drums', 'lane', i) * has.length)]?.k, [a, b, lv] = k?.s.kit.slice(i * 3, i * 3 + 3) ?? [-1]; if (k) from.add(k.id); return a >= 0 && b > a ? { f: k.id, n: `${k.n} ${['kick', 'snare', 'clap', 'hat', 'open hat', 'ride', 'tom', 'rim'][i]}`.slice(0, 40), a: a / 1000, b: b / 1000, bpm: k.s.bpm || song, fr: 1, g: Math.round(clamp(HITS[i] - lv, -24, 12) * 2) / 2, ch: i === 3 || i === 4 ? 1 : 0, de: i < 2 ? .3 : 20 } : { f: '', n: '', fr: 0 }; }); return from.size ? l : null; }, root = 440 * 2 ** ((key.root + 24 - 69) / 12), tuned = [1, 2, 4].map(m => root * m).find(f => f >= 39 && f <= 62) ?? 49;
  const tracks = [], none = () => Array.from({ length: 8 }, rest), used = kit(); for (const [part] of PARTS) { const t = TRACKS[part]; if (no.has(part) || (part !== 'drums' && !T[part].length)) continue; if (part === 'drums') { tracks.push({ part, type: t.type, name: t.name, par: { ...t.par, ktune: tuned, ...shaped((...k) => u('drums', ...k)) }, letters: dl.letters, pads: used, letter: S.map(drumsIn) }); continue; } tracks.push({ part, type: t.type, name: t.name, par: t.par, clips: order(T[part], L), letter: S.map(() => 0) }); }
  tracks.push({ part: 'omen', type: 6, name: 'OMEN', par: TRACKS.omen.par, letters: none(), letter: S.map(() => 0) });
  const brief = l => l.map(g => ({ id: g.k.id, p: g.p ?? 0 })), shown = part => { const on = new Map(); for (const c of T[part] ?? []) on.set(c.f, (on.get(c.f) ?? 0) + c.len); return [...on].sort((a, b) => b[1] - a[1]).map(q => q[0]); };
  return { bpm: song, swing: .5, key, theme: picks.theme, sec, tracks, picks: { ...Object.fromEntries(PARTS.map(([p]) => [p, brief(picks[p] ?? [])])), grooves: dl.names }, used: { ...Object.fromEntries(PARTS.slice(1).map(([p]) => [p, shown(p)])), drums: [...from] }, title: titleOf(st, picks.theme), bars: S.reduce((a, s) => a + s.bars, 0) };
};

// A region you placed yourself, made to sit with the rest: how far to move its pitch, and how loud it should be
export const settle = (k, key) => ({ p: tune(k, key).p, g: k.kind === 'bass' && k.lows > -7.5 ? gain(k, LOUD.bass, true) : gain(k, k.kind === 'drums' ? -15 : { synth: LOUD.synth, vox: LOUD.vox, fx: LOUD.fx }[k.kind] ?? LOUD.synth) });

// The tempo most of these sounds are at, reading halves and doubles as one
export const tempoOf = ks => { const n = new Map(); for (const s of ks) if (s.ok && !s.bad && s.bpm > 0 && s.sec * s.bpm / 240 > 1.9) { let b = s.bpm; while (b < 87) b *= 2; while (b >= 180) b /= 2; b = Math.round(b); n.set(b, (n.get(b) ?? 0) + 1); } let best = 0, at = 0; for (const [b, c] of n) if (c > best) { best = c; at = b; } return at || 174; };

// What to call it
const FIRST = 'Ash,Iron,Hollow,Black,Glass,Night,Bone,Static,Salt,Ember,Velvet,Rust,Grave,Smoke,Storm,Shadow,Cold,Blind,Low,Broken,Silver,Feral,Drowned,Sleepless'.split(','), LAST = 'Teeth,Engine,Garden,Signal,Harvest,Cathedral,Tunnel,Static,Choir,Machine,Orchard,Wire,Tide,Furnace,Ritual,Mile'.split(',');
export const titleOf = (st, theme) => { const n = roll('title', st.salt.bass, st.salt.form), t = (theme ?? '').replace('/', ''); return `${FIRST[Math.floor(n * FIRST.length)]} ${t ? t[0].toUpperCase() + t.slice(1) : LAST[Math.floor(roll('title2', st.salt.bass, st.salt.form) * LAST.length)]}`; };
