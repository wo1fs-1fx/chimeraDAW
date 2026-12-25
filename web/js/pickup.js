// What comes from a knob of a controller, worked out: whether it has two ends or goes round without any, how far one without ends has gone, and when one with two ends may take over what the screen
// shows. Nothing in here knows the page, so tests/learn.mjs can ask it by itself.

// A knob without ends sends steps, and there are three ways to write them. how 1: 1 and 2 are up, 127 and 126 down. how 2: 65 and 66 up, 63 and 62 down. how 3: 1 and 2 up, 65 and 66 down. how 0 is a knob or a fader from 0 to 127
export const stepsOf = (how, v) => how === 1 ? v < 64 ? v : v - 128 : how === 2 ? v - 64 : v < 65 ? v : 64 - v;
// Nobody turns fifty steps at once: what says so is written the other way
export const mended = (how, v) => how === 1 && v > 64 && v < 85 || how === 2 && v > 0 && v < 21 ? 3 : how;
const near = v => v > 0 && v < 11 ? 1 : v > 117 ? 2 : v > 53 && v < 64 ? 3 : v > 64 && v < 75 ? 4 : 0;
// What it has sent since somebody began to turn it, and what that says about it: how, or -1 as long as it could still be both. Whatever has two ends sends a value only when it has changed. So a step that comes twice
// is a step, and not a place. One neighbour and back again is only a knob that trembles, and nobody has touched it
export const nature = l => { for (let i = 1; i < l.length; i++) if (l[i] === l[i - 1] && near(l[i])) { const k = l.map(near); return k.includes(3) ? 2 : k.includes(4) ? k.includes(1) ? 3 : 2 : 1; } return Math.max(...l) - Math.min(...l) > 1 && (l.length > 4 || l.some(v => !near(v))) ? 0 : -1; };

// What is remembered of a knob: where it was last (v), and whether the value on the screen is the one it gave (on), when (at) and which (mine)
export const fresh = () => ({ v: -1, on: false, at: -1e9, mine: 0, acc: 0 });
// Soft takeover: it does nothing until it comes past the value (cur), or stands where that is. From then on the value is its own, until somebody else has moved it. For a moment after its last step it stays that in any case: the app
// may still be saying what it was before. v and cur go from 0 to 1. close: how far apart two of them are the same. Where nobody can say what the value is (NaN), it is taken at once
export const takes = (q, v, cur, t, close = .012) => {
  const was = q.v; q.v = v; if (!(cur === cur) || (q.on && (t - q.at < 400 || Math.abs(cur - q.mine) <= close)) || Math.abs(v - cur) <= close || (was >= 0 && (was - cur) * (v - cur) <= 0)) { q.on = true; q.at = t; q.mine = v; return true; } q.on = false; return false; };
