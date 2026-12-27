// The two looks. Graphite is the clean one the app ships with: the charcoal, the hairlines and the ice blue of the Chimera family. Red Chrome is the machine
// of black iron, thorns and red light, and one switch away (View > Red Chrome, the switch in the top right corner, or Control Command R).
//
// The page is written in the colours of Red Chrome, and every colour there means something: red is what is alight, bone what is set, white heat this very moment,
// amber what is on its way. Graphite says the same things in its own colours. So nobody has to write a colour twice: here is the dictionary, and with Graphite on,
// every colour is looked up on its way to a canvas. A colour that is Graphite's own (cool, or in the list below) goes through as it is. The shapes (a key, a
// knob, a fader, a meter, a plate) have a drawing for each look, in kit.js and metal.js: there SK.plain asks for the clean one. SK.cool is the dictionary alone.
import { SK } from './skin.js';
export const G = { bench: '#121416', ground: '#1b1e21', bar: '#1d2024', panel: '#1f2327', raised: '#2a2f34', high: '#31373d', well: '#15181a', edge: '#30353a', soft: '#292d32', rim: '#383e45', silver: '#dadde0', pewter: '#979ea5', lead: '#8a9299', ice: '#93d4ee', blue: '#4a8bb0', amber: '#e2b062', brick: '#dc7462', ink: '#10181c' };
// What the words of the one language are in the other. The second line: colours that are Graphite's own although they are warm
const WORDS = { '#080606': '#17191c', '#0c0a0a': '#1b1e21', '#141010': '#1f2327', '#1a1514': '#262a2f', '#060404': '#15181a', '#2c2322': '#30353a', '#1e1817': '#292d32', '#e0d9cf': '#dadde0', '#a0978f': '#979ea5', '#746a63': '#8a9299', '#6b4a42': '#8f979e', '#4a403b': '#4b5259', '#ff291e': '#93d4ee', '#ff9a2e': '#e2b062', '#ffc65c': '#dc7462', '#ffe6d6': '#f3f8fa', '#000': '#101214', '#000000': '#101214',
  ...Object.fromEntries(['#e2b062', '#dc7462', '#c9604d', '#d8705d', '#f0c9c1', '#e8a980', '#dcc07a', '#eb9aa6', '#e59a8c', '#dd9fd3', '#ea9abd', '#c5cb82'].map(c => [c, c])) };
// and what isn't in the list is found between these: the greys by how light they are, the reds by how bright, the ambers likewise
const GREY = [[0, 0x101214], [6, 0x15181a], [12, 0x1b1e21], [20, 0x1f2327], [27, 0x262a2f], [44, 0x30353a], [74, 0x4b5259], [116, 0x7d858d], [160, 0x979ea5], [200, 0xbcc2c8], [226, 0xdadde0], [255, 0xfbfcfd]];
const GOLD = [[0, 0x15181a], [40, 0x2a2620], [90, 0x4d402a], [140, 0x7d6539], [200, 0xb8904f], [255, 0xe2b062]], DARK = 0x171a1d, STEPS = [[0, .0], [16, .02], [40, .06], [62, .13], [94, .24], [140, .42], [190, .68], [222, .84], [255, 1]];
const blend = (p, q, t) => { const m = s => Math.round((p >> s & 255) + ((q >> s & 255) - (p >> s & 255)) * t); return m(16) << 16 | m(8) << 8 | m(0); };
const between = (R, v) => { let i = 1; while (i < R.length - 1 && v > R[i][0]) i++; const [a, p] = R[i - 1], [b, q] = R[i]; return blend(p, q, Math.max(0, Math.min(1, (v - a) / (b - a)))); };
// The dictionary for one ink: ice blue for the page as a whole, or the colour of a track, for what is drawn of it
const inkFor = hex => { const n = parseInt(hex.slice(1), 16); return { told: new Map(), red: STEPS.map(([v, t]) => [v, blend(DARK, n, t)]), hex }; }, ICE = inkFor(G.ice), INKS = new Map(); let now = ICE;
// Until it is called again with what it answers, whatever is alight shines in this colour: const was = dye('#e8a980'); … dye(was). In Red Chrome that goes for the colours of tracks alone (RUST): everything else is red there and stays so
export const dye = c => { const was = now; if (c === null || c === undefined) now = ICE; else if (typeof c === 'object') now = c; else { let k = INKS.get(c); if (!k) INKS.set(c, k = inkFor(c)); now = k; } if (!SK.cool || SK.rust !== null) SK.rust = SK.cool ? null : now.rust ??= rusted(now.hex); return was; };
// The light of one track in Red Chrome. As much more red as there is in a colour than anything else, so much of the track's own takes its place: what is iron stays iron, what is dark stays dark, and what is amber (it is on its way) stays amber. no: which it is, for whoever keeps a picture of it. false: a colour that isn't a track's
const OXIDE = new Map(), rusted = hex => { const no = OXIDE.get(hex); if (no === undefined) return null; const n = parseInt(hex.slice(1), 16), R = ((n >> 16) - 41) / 214, G = ((n >> 8 & 255) - 41) / 214, B = ((n & 255) - 30) / 214, told = new Map(), to = v => Math.max(0, Math.min(255, Math.round(v)));
  return { no, say: s => { let t = told.get(s); if (t !== undefined) return t; t = s; let r, g, b, a; if (s.charCodeAt(0) === 35) { if (s.length !== 4 && s.length !== 7) return s; const q = parseInt(s.length === 4 ? s[1] + s[1] + s[2] + s[2] + s[3] + s[3] : s.slice(1), 16); r = q >> 16; g = q >> 8 & 255; b = q & 255; } else { const m = RGB.exec(s); if (!m) return s; r = +m[1]; g = +m[2]; b = +m[3]; a = m[4] ?? '1'; }
    const lo = Math.min(g, b), k = r - Math.max(g, b); if (k > 0 && !(r > 120 && (g - lo) / (r - lo || 1) > .42 && b < g * .8)) { const x = to(r - k + k * R), y = to(g + k * G), z = to(b + k * B); t = a === undefined ? '#' + ((1 << 24) + (x << 16 | y << 8 | z)).toString(16).slice(1) : `rgba(${x},${y},${z},${a})`; } if (told.size > 4000) told.clear(); told.set(s, t); return t; } }; };
const other = (r, g, b) => { const v = Math.max(r, g, b), lo = Math.min(r, g, b), s = v ? (v - lo) / v : 0; if (b > r + 2 || g > r + 6) return -1;          /* cool: nothing of the red machine's */ if (r === g && g === b && v > 235) return -1;
  if (s < .20 || (v < 80 && s < .42)) return between(GREY, v * .92 + lo * .08); const hue = (g - lo) / (v - lo || 1);          /* 0: red, 1: yellow */
  const c = between(hue > .42 && b < g * .8 ? GOLD : now.red, v), w = Math.max(0, Math.min(1, (.72 - s) / .62)) * (v / 255);          /* as white as it was hot */ return blend(c, 0xfcfdfe, w); };
const hex = n => '#' + n.toString(16).padStart(6, '0'), RGB = /^rgba?\(\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*(?:,\s*([\d.]+%?)\s*)?\)$/;
const say = s => { let m; if (s.charCodeAt(0) === 35) { const l = s.toLowerCase(), k = WORDS[l]; if (k) return l === '#ff291e' ? now.hex : k; if (s.length === 4 || s.length === 7) { const n = parseInt(s.length === 4 ? s[1] + s[1] + s[2] + s[2] + s[3] + s[3] : s.slice(1), 16), c = other(n >> 16, n >> 8 & 255, n & 255); return c < 0 ? s : hex(c); } return s; }
  if ((m = RGB.exec(s))) { const r = +m[1], g = +m[2], b = +m[3], l = hex(r << 16 | g << 8 | b), k = l === '#ff291e' ? now.hex : WORDS[l], c = r + g + b === 0 ? -1 : k ? parseInt(k.slice(1), 16) : other(r, g, b); return c < 0 ? s : `rgba(${c >> 16},${c >> 8 & 255},${c & 255},${m[4] ?? 1})`; } return s; };
// A colour in the look that is on. Each is worked out once; there are a few hundred, and as many again for every step of see-through
export const tone = s => { if (!SK.cool) return SK.lit !== null ? SK.lit.say(s) : SK.rust !== null ? SK.rust.say(s) : s; const T = now.told; let t = T.get(s); if (t === undefined) { if (T.size > 6000) T.clear(); T.set(s, t = say(s)); } return t; };
// What is drawn by f keeps the colours it was written in, whatever the look: the pictures of the Visuals page are what they are
// lit: but their light has another colour (tint.js)
export const asWritten = (f, lit = null) => { const was = SK.cool, l = SK.lit, q = SK.glow; SK.cool = false; SK.lit = lit; SK.glow = true; try { return f(); } finally { SK.cool = was; SK.lit = l; SK.glow = q; } };
// On its way to a canvas: whatever is set as a fill, a line or a shadow, and every step of a gradient, on every canvas of the page
{ const P = CanvasRenderingContext2D.prototype; for (const k of ['fillStyle', 'strokeStyle', 'shadowColor']) { const d = Object.getOwnPropertyDescriptor(P, k), set = d.set; Object.defineProperty(P, k, { ...d, set(v) { set.call(this, (SK.cool || SK.lit !== null || SK.rust !== null) && typeof v === 'string' ? tone(v) : v); } }); }
  const Q = CanvasGradient.prototype, add = Q.addColorStop; Q.addColorStop = function (t, c) { add.call(this, t, tone(c)); }; }
// ---------------------------------------------------------------- colours for tracks. Nine that go together on charcoal: equally light, equally strong
// What is written on something of a track's colour: that colour, most of the way to white
export const pale = () => now.pale ??= hex(blend(parseInt(now.hex.slice(1), 16), 0xfcfdfe, .62));
// The colour that is on, and the same one lighter for a sound that begins: t from 0 to 1
export const lighter = t => { const i = Math.round(Math.max(0, Math.min(1, t)) * 5), l = now.up ??= []; if (!l[i]) { l[i] = hex(blend(parseInt(now.hex.slice(1), 16), 0xfcfdfe, i * .05)); WORDS[l[i]] = l[i]; } return l[i]; };          /* goes through as it is, a warm one too */
export const INK = [['Ice', '#93d4ee'], ['Blue', '#8fb3f2'], ['Violet', '#b3a1ee'], ['Orchid', '#dd9fd3'], ['Rose', '#eb9aa6'], ['Copper', '#e8a980'], ['Sand', '#dcc07a'], ['Moss', '#a3d39c'], ['Sea', '#86d3bd']];
// What a track can be given: the nine, and three more of the same strength between them. A song keeps the number, so new ones go to the end
export const HUES = [...INK, ['Pink', '#ea9abd'], ['Lime', '#c5cb82'], ['Slate', '#a7b7c3'], ['Brick', '#dc7462']];
// The same thirteen in Red Chrome: lamps behind dirty glass. One is the red of the machine itself
export const RUST = [['Ice', '#58bcd8'], ['Blue', '#4f7fe6'], ['Violet', '#8f5fe0'], ['Orchid', '#c44fc0'], ['Rose', '#e23f6c'], ['Copper', '#ee7031'], ['Sand', '#d6a03c'], ['Moss', '#74b048'], ['Sea', '#33b092'], ['Pink', '#e87ba4'], ['Lime', '#b4c23c'], ['Slate', '#8698a6'], ['Red', '#ff291e']]; RUST.forEach((q, i) => OXIDE.set(q[1], i + 1));
