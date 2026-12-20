// The board's floor. Its shape was made in Blender (which way every spot faces, how high it is, what lies in its own shade); the light
// is worked out here, every frame: each module shines as it sounds, hits run outward through the seams, and every node does to the
// floor, inside its ring, something like what it does to the sound.
import { GL, frameGL, doneGL, prog, use, sheetGL, picture } from './gl.js';
const FS = `in vec2 uv; out vec4 o; uniform vec4 uRect; uniform vec3 uCam; uniform vec2 uTilt; uniform float uT, uBeat, uKick, uLevel, uN, uP, uF; uniform sampler2D tN, tA; uniform vec4 uL[40], uC[40], uPulse[20], uNode[12], uWhat[12];
float h1(float n) { return fract(sin(n * 127.1) * 43758.5453); } float h2(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
float noise(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3. - 2. * f); return mix(mix(h2(i), h2(i + vec2(1, 0)), f.x), mix(h2(i + vec2(0, 1)), h2(i + vec2(1, 1)), f.x), f.y); }
float fbm(vec2 p) { float a = .5, s = 0.; for (int i = 0; i < 5; i++) { s += a * noise(p); p = mat2(1.6, 1.2, -1.2, 1.6) * p; a *= .5; } return s; }
float cells(vec2 p) { vec2 i = floor(p), f = fract(p); float a = 8., b = 8.; for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { vec2 g = vec2(x, y), r = g + vec2(h2(i + g), h2(i + g + 17.3)) - f; float d = dot(r, r); if (d < a) { b = a; a = d; } else if (d < b) b = d; } return sqrt(b) - sqrt(a); }
const vec2 TILE = vec2(512., 443.405);
void main() {
  vec2 px = vec2(uv.x, 1. - uv.y) * uRect.zw, b = (px - uCam.xy) / uCam.z, q = b; float puls = 0.;
  // what the nodes do to the ground itself: it bends, swirls, breaks into steps
  for (int i = 0; i < int(uF); i++) { vec4 n = uNode[i]; vec2 d = b - n.xy; float l = length(d), u = l / n.z; if (u >= 1. || n.w <= .001) continue; float a = n.w, k = 1. - u; int w = int(uWhat[i].x); vec2 dir = d / max(l, 1e-3);
    if (w == 9) q += dir * n.z * .55 * a * k * k / (u + .18); else if (w == 8) { float t = a * k * k * 3.2 * sin(uBeat * .785 + uWhat[i].y); float c = cos(t), s = sin(t); q = n.xy + mat2(c, s, -s, c) * (q - n.xy); }
    else if (w == 6) q += dir * sin(u * 26. - uBeat * 6.2832) * 7. * a * k; else if (w == 3) { float c = mix(5., 30., k * a); q = mix(q, (floor(q / c) + .5) * c, step(.06, k)); } else if (w == 4) q.x += (h2(vec2(floor(b.y / 3.), floor(uT * 24.))) - .5) * 26. * a * k; }
  vec2 t = q / TILE; t.y = -t.y; vec4 n0 = texture(tN, t); t += uTilt * (n0.b - .62) * .012; vec4 nm = texture(tN, t); float ao = texture(tA, t).r, hi = nm.b; vec3 N = vec3(nm.rg * 2. - 1., 0.); N.z = sqrt(max(.04, 1. - dot(N.xy, N.xy))); N = normalize(N);
  float gap = smoothstep(.46, .12, hi), tile = h2(floor(vec2(t.x * 16., t.y * 8.)) + floor(hi * 40.)); vec3 V = normalize(vec3(uTilt * .35, 1.)), R = reflect(-V, N);
  // a dark room with a few long lamps in it
  float sky = smoothstep(.0, .9, R.y) * .055 + smoothstep(.35, .55, R.y) * smoothstep(.85, .6, R.y) * .16 + smoothstep(-.5, -.75, R.x) * .05; vec3 c = vec3(.50, .60, .72) * sky * (.35 + .65 * ao) * (1. - gap) + vec3(.0045, .0058, .0075) * ao;
  c *= .8 + .4 * tile; c += vec3(.012, .016, .022) * (1. - gap) * ao * (.6 + .4 * noise(q * vec2(.02, .9)));
  for (int i = 0; i < int(uN); i++) { vec4 L = uL[i]; vec3 d = vec3(L.xy - b, L.z); d.y = -d.y; float r2 = dot(d, d), at = uC[i].w / (1. + r2 * L.w); if (at < .0015) continue; vec3 ld = d / sqrt(r2), H = normalize(ld + V); float df = max(dot(N, ld), 0.), sp = pow(max(dot(N, H), 0.), 42.) * 1.9; c += uC[i].rgb * at * (df * .16 + sp) * mix(ao, 1., .15) * (1. - gap * .6); }
  // hits, running out through the seams
  for (int i = 0; i < int(uP); i++) { vec4 p = uPulse[i]; float d = abs(length(b - p.xy) - p.z); puls += p.w * exp(-d * d / 1700.); } c += gap * vec3(.35, .78, 1.) * (puls * .95 + uLevel * .055); c += vec3(.10, .20, .28) * puls * .05 * (1. - gap);
  // and what they do to the light
  for (int i = 0; i < int(uF); i++) { vec4 n = uNode[i]; vec2 d = b - n.xy; float l = length(d), u = l / n.z; if (u > 1.25) continue; float a = n.w, k = max(0., 1. - u), an = atan(d.y, d.x), aa = 1.6 / uCam.z / n.z; int w = int(uWhat[i].x); vec3 tint = w == 2 ? vec3(1., .33, .06) : w == 3 ? vec3(1., .68, .28) : w == 5 ? vec3(.42, .58, 1.) : w == 8 ? vec3(.70, .34, 1.) : w == 9 ? vec3(.52, .34, 1.) : w == 4 || w == 7 ? vec3(.86, .95, 1.) : vec3(.42, .82, 1.); float on = uWhat[i].z;
    float ring = smoothstep(aa * 2.2, 0., abs(u - 1.)) * (.35 + .65 * step(.5, fract(an * 18. / 3.14159 + uBeat * .25))); c += tint * ring * (.35 + .5 * on + uWhat[i].w) * .8; c += tint * exp(-abs(u - 1.) * 26.) * .035 * (1. + on); if (u >= 1.) continue; c += tint * k * k * .06 * (.4 + a);
    if (w == 0) { float v = cells(b * .035 + uWhat[i].y), v2 = cells(b * .09 - uWhat[i].y); float e = smoothstep(.10, .0, v) * .8 + smoothstep(.07, .0, v2) * .4; c = mix(c, c * .6 + vec3(.10, .17, .22) * (.5 + .5 * ao), k * a * .8); c += vec3(.55, .85, 1.) * e * a * smoothstep(0., .5, k) * .42; }
    else if (w == 1) c += tint * smoothstep(.75, 1., sin(l * .75)) * a * k * .30;
    else if (w == 2) { float f = fbm(b * .013 + vec2(0., uT * .22) + fbm(b * .02 - uT * .13) * 1.6); c += vec3(1.5, .42, .07) * pow(clamp(f * 1.75 - .35, 0., 1.), 3.) * a * smoothstep(0., .6, k) * 1.5; c += vec3(1., .25, .04) * gap * a * k * .9; }
    else if (w == 3) c += tint * step(.93, h2(floor(q / 14.) + floor(uBeat * 4.))) * a * k * .5; else if (w == 4) c += vec3(.9, .97, 1.) * step(.975 - .05 * a, h2(floor(b / 2.5) + floor(uT * 30.))) * a * k * .55;
    else if (w == 5) { float f = fbm(b * .008 + vec2(uT * .05, -uT * .03)) * fbm(b * .017 - vec2(uT * .07, 0.)); c = mix(c, vec3(.34, .43, .62) * (.35 + 1.9 * f), clamp(a * smoothstep(0., .7, k) * (.25 + 1.7 * f), 0., .85)); }
    else if (w == 6) c += tint * pow(.5 + .5 * sin(u * 26. - uBeat * 6.2832), 14.) * a * k * .5; else if (w == 7) { float g = step(fract(uBeat * uWhat[i].y), .52); c *= mix(1., .35 + 1.0 * g, a * smoothstep(0., .25, k)); c += vec3(.8, .92, 1.) * step(.62, fract(an * 6. / 3.14159)) * g * a * k * .22; }
    else if (w == 8) c += mix(vec3(.2, .5, 1.), vec3(.95, .25, 1.), .5 + .5 * sin(an * 2. + u * 9. - uBeat * 1.57)) * pow(.5 + .5 * sin(an * 3. + u * 22. - uBeat * 1.57), 6.) * a * k * .30;
    else if (w == 9) { c *= mix(1., smoothstep(.16, .5, u), a); c += tint * exp(-pow((u - .25) * 13., 2.)) * a * (.55 + .45 * fbm(vec2(an * 2. + uT * .6, u * 8.))) * 1.2; } }
  vec2 e = uv * (1. - uv); c *= .32 + .68 * pow(clamp(e.x * e.y * 18., 0., 1.), .35); c = 1. - exp(-c * 1.75); c += (h2(px + fract(uT) * 91.) - .5) * .012; o = vec4(c, 1.); }`;
export const FLOOR = { pulses: [] };
const L = new Float32Array(160), K = new Float32Array(160), Pu = new Float32Array(80), Nd = new Float32Array(48), Wh = new Float32Array(48);
// o: where it is on the window (x, y, w, h, W, H), the camera (px, py, s), tilt, beat, time, kick, level, lights [x, y, z, reach, r, g, b, how bright], pulses [x, y, radius, strength], nodes
export const drawFloor = o => {
  if (!GL.ok) return false; const a = picture('art/floor_n.webp'), b = picture('art/floor_ao.webp'); if (!a.ok || !b.ok) return false; const d = Math.min(1.25, window.devicePixelRatio || 1) * GL.q; frameGL(o.W, o.H, o.x, o.y, o.w, o.h, d);
  const n = Math.min(40, o.lights.length), p = Math.min(20, o.pulses.length), f = Math.min(12, o.nodes.length); for (let i = 0; i < n; i++) { const l = o.lights[i]; L.set([l[0], l[1], l[2], l[3]], i * 4); K.set([l[4], l[5], l[6], l[7]], i * 4); } for (let i = 0; i < p; i++) Pu.set(o.pulses[i], i * 4); for (let i = 0; i < f; i++) { Nd.set(o.nodes[i].slice(0, 4), i * 4); Wh.set(o.nodes[i].slice(4, 8), i * 4); }
  try { use(prog('floor', FS), { uRect: [o.x, o.y, o.w, o.h], uCam: [o.px, o.py, o.s], uTilt: o.tilt, uT: o.t % 3600, uBeat: o.beat % 4096, uKick: o.kick, uLevel: o.level, uN: n, uP: p, uF: f, tN: { tex: a.tex }, tA: { tex: b.tex }, uL: { v4: L }, uC: { v4: K }, uPulse: { v4: Pu }, uNode: { v4: Nd }, uWhat: { v4: Wh } }); sheetGL(); } catch (e) { if (!FLOOR.bad) console.error(e); FLOOR.bad = true; GL.ok = false; return false; } doneGL(); return true; };
