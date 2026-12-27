// Can every piece of the page be read, does it find in the others what it takes from them, and does every name in it come from somewhere? All of it is put together the way the window
// does it, but never started: there is no window here. A name that comes from nowhere only shows when somebody presses the button it is behind, so it is looked for here
//   node tests/page.mjs
import fs from 'node:fs'; import { spawnSync } from 'node:child_process'; import { createRequire } from 'node:module'; import { fileURLToPath } from 'node:url';
if (!process.execArgv.includes('--expose-internals')) process.exit(spawnSync(process.execPath, ['--expose-internals', fileURLToPath(import.meta.url)], { stdio: 'inherit' }).status ?? 1);          // Node has a parser of its own inside, and hands it out only when asked to
const dir = new URL('../web/js/', import.meta.url); let bad = 0; const check = (ok, what, more = '') => { console.log(`${ok ? 'pass' : 'FAIL'}  page: ${what}${more ? `  (${more})` : ''}`); if (!ok) bad++; };
const all = fs.readdirSync(dir).filter(f => f.endsWith('.js')), wrong = [];
for (const f of all) await import(new URL(f, dir)).catch(e => { if (e instanceof SyntaxError && !wrong.some(w => w.endsWith(e.message))) wrong.push(`${f}: ${e.message}`); });          // without a window most of them stop at their first line, and that is fine
check(!wrong.length, `all ${all.length} pieces of the page can be read`, wrong.join(', '));

// What a window has, and every page may use
const WINDOW = new Set(`window document location navigator performance console fetch WebSocket Worker URL Blob File Image ImageData OffscreenCanvas Path2D DOMMatrix FontFace PointerEvent KeyboardEvent Event ResizeObserver FinalizationRegistry WeakRef TextDecoder TextEncoder
  setTimeout clearTimeout setInterval clearInterval requestAnimationFrame cancelAnimationFrame queueMicrotask createImageBitmap getComputedStyle matchMedia innerWidth innerHeight devicePixelRatio addEventListener close opener self globalThis localStorage crypto btoa atob WebGL2RenderingContext
  CanvasRenderingContext2D CanvasGradient URLSearchParams BroadcastChannel
  Object Array Map Set WeakMap WeakSet Math Number String Boolean Symbol JSON Date RegExp Promise Error SyntaxError TypeError RangeError Proxy Reflect BigInt DataView ArrayBuffer Int8Array Uint8Array Uint8ClampedArray Int16Array Uint16Array Int32Array Uint32Array Float32Array Float64Array
  parseInt parseFloat isNaN isFinite NaN Infinity undefined arguments encodeURIComponent decodeURIComponent structuredClone Intl`.split(/\s+/));
let parse; try { ({ parse } = createRequire(import.meta.url)('internal/deps/acorn/acorn/dist/acorn')); } catch { console.log('      page: this Node has no parser to lend, so nobody looked for names that come from nowhere'); }
// The names a pattern makes: a, { b, c: d }, [e, ...f], g = 1
const names = (p, to) => { if (!p) return; if (p.type === 'Identifier') to.add(p.name); else if (p.type === 'ObjectPattern') p.properties.forEach(q => names(q.type === 'RestElement' ? q.argument : q.value, to)); else if (p.type === 'ArrayPattern') p.elements.forEach(q => names(q, to)); else if (p.type === 'AssignmentPattern') names(p.left, to); else if (p.type === 'RestElement') names(p.argument, to); };
const kids = n => Object.entries(n).filter(([k, v]) => v && typeof v === 'object' && k !== 'loc').flatMap(([, v]) => Array.isArray(v) ? v.filter(q => q && q.type) : v.type ? [v] : []), isFn = n => /Function/.test(n.type);
const vars = (n, to) => { for (const k of kids(n)) { if (k.type === 'VariableDeclaration' && k.kind === 'var') k.declarations.forEach(d => names(d.id, to)); if (!isFn(k)) vars(k, to); } };
const here = (list, to) => { for (let q of list) { if (/^Export(Named|Default)Declaration$/.test(q.type) && q.declaration) q = q.declaration; if (q.type === 'VariableDeclaration') q.declarations.forEach(d => names(d.id, to)); else if (/^(Function|Class)Declaration$/.test(q.type) && q.id) to.add(q.id.name); else if (q.type === 'ImportDeclaration') q.specifiers.forEach(s => to.add(s.local.name)); } };
const nowhere = ast => {
  const out = [], look = (n, up) => {
    let sc = up; const open = () => (sc = { set: new Set(), up }), go = l => l.forEach(q => q && look(q, sc));
    if (n.type === 'Program') { open(); here(n.body, sc.set); vars(n, sc.set); return go(n.body); }
    if (isFn(n)) { open(); if (n.id) sc.set.add(n.id.name); n.params.forEach(p => names(p, sc.set)); vars(n.body, sc.set); if (n.body.type === 'BlockStatement') here(n.body.body, sc.set); go(n.params); return go(n.body.type === 'BlockStatement' ? n.body.body : [n.body]); }
    if (n.type === 'BlockStatement') { open(); here(n.body, sc.set); return go(n.body); } if (n.type === 'SwitchStatement') { look(n.discriminant, up); open(); n.cases.forEach(c => here(c.consequent, sc.set)); return go(n.cases.flatMap(c => [c.test, ...c.consequent])); }
    if (/^For/.test(n.type)) { open(); here([n.init ?? n.left].filter(Boolean), sc.set); return go(kids(n)); } if (n.type === 'CatchClause') { open(); names(n.param, sc.set); return go([n.param, n.body]); } if (/^Class/.test(n.type)) { open(); if (n.id) sc.set.add(n.id.name); return go([n.superClass, n.body]); }
    if (n.type === 'Identifier') { let s = up; while (s && !s.set.has(n.name)) s = s.up; if (!s && !WINDOW.has(n.name)) out.push([n.name, n.start]); return; }
    if (n.type === 'MemberExpression') return go(n.computed ? [n.object, n.property] : [n.object]); if (/^(Property|MethodDefinition|PropertyDefinition)$/.test(n.type)) return go(n.computed ? [n.key, n.value] : [n.value]);
    if (/^(Labeled|Break|Continue)Statement$/.test(n.type)) return go(n.body ? [n.body] : []); if (/^(Import|MetaProp)/.test(n.type) && n.type !== 'ImportExpression') return; if (/^Export(Named|All)/.test(n.type)) return n.source ? undefined : go(n.declaration ? [n.declaration] : n.specifiers.map(s => s.local)); go(kids(n)); }; look(ast, null); return out; };
if (parse) {
  const lost = src => nowhere(parse(src, { ecmaVersion: 'latest', sourceType: 'module' })), l = [];
  check(lost("import { a } from './x.js'; const f = ({ b, c: [d] }, e = b) => { for (const g of d) { const { h = a, ...i } = g; if (h) q(i, e); } }; export { f }; { let j; } j; o.k; ({ m: 1, f }); class P { r() { return P; } } var s; try { s; } catch (t) { t; }").map(q => q[0]).join() === 'q,j,o', 'it knows a name that comes from nowhere when it sees one');
  for (const f of all) { const s = fs.readFileSync(new URL(f, dir), 'utf8'), seen = new Set(); for (const [n, at] of lost(s)) if (!seen.has(n)) { seen.add(n); const row = s.lastIndexOf('\n', at) + 1; l.push(`${n} in ${f}:${s.slice(0, at).split('\n').length}:${at - row + 1}`); } }
  check(!l.length, 'every name in them comes from somewhere', l.join(', '));
}
// Who wakes up first. The pieces ask for one another in circles, and that is fine as long as nobody takes something at once from a piece that is still asleep: the page would stop right there, and the window stay empty. Which one wakes first hangs on who asks
// for whom in which order, so one more import somewhere can turn it round. read: a file's name -> what is in it. What comes back: [who, takes what, from whom, where]
const asleep = (read, start) => {
  const M = new Map(), out = [], order = [], seen = new Set(), load = f => { if (M.has(f)) return M.get(f); const ast = parse(read(f), { ecmaVersion: 'latest', sourceType: 'module' }), m = { ast, deps: [], from: new Map(), kind: new Map(), re: new Map(), fns: new Map() }; M.set(f, m);
    for (let q of ast.body) { if (q.source) { const t = q.source.value.split('/').pop(); m.deps.push(t); if (q.type === 'ImportDeclaration') q.specifiers.forEach(s => m.from.set(s.local.name, [t, s.type === 'ImportNamespaceSpecifier' ? '*' : s.type === 'ImportDefaultSpecifier' ? 'default' : s.imported.name])); else if (q.type === 'ExportNamedDeclaration') q.specifiers.forEach(s => m.re.set(s.exported.name, [t, s.local.name])); }
      if (/^Export(Named|Default)Declaration$/.test(q.type) && q.declaration) q = q.declaration; if (q.type === 'FunctionDeclaration') { m.kind.set(q.id.name, 'function'); m.fns.set(q.id.name, q); } else if (q.type === 'VariableDeclaration') q.declarations.forEach(d => { const s = new Set(); names(d.id, s); s.forEach(n => m.kind.set(n, q.kind)); if (d.init && isFn(d.init) && d.id.type === 'Identifier') m.fns.set(d.id.name, d.init); }); else if (q.type === 'ClassDeclaration') m.kind.set(q.id.name, 'class'); }
    return m; }, wake = f => { if (seen.has(f)) return; seen.add(f); load(f).deps.forEach(wake); order.push(f); };
  wake(start); const at = new Map(order.map((f, i) => [f, i])), origin = (f, n, k = 0) => { const m = load(f), up = n === '*' || k > 9 || m.kind.has(n) ? null : m.re.get(n) ?? m.from.get(n); return up ? origin(...up, k + 1) : [f, n]; };
  for (const f of order) { const m = load(f), done = new Set(), me = at.get(f), more = (h, ps) => { const s = new Set(h); ps.forEach(p => names(p, s)); return s; };
    const use = (n, pos) => { if (!m.from.has(n)) return; const [o, y] = origin(...m.from.get(n)); if (o !== f && at.get(o) > me && load(o).kind.get(y) !== 'function') out.push([f, n, o, pos]); };
    // inside a function nothing happens until somebody calls it: only those are gone into that are called at once, with () or by a map and its like
    const body = (fn, hide) => { const b = fn.body, h = new Set(hide); if (b.type !== 'BlockStatement') return walk(b, h); const v = n => kids(n).forEach(k => { if (k.type === 'VariableDeclaration') k.declarations.forEach(d => names(d.id, h)); if (!isFn(k)) v(k); }); v(b); b.body.forEach(k => walk(k, h)); };
    const walk = (n, hide) => {
      if (isFn(n) || n.type === 'ImportDeclaration' || n.type === 'ExportAllDeclaration' || (n.type === 'ExportNamedDeclaration' && !n.declaration)) return;
      if (n.type === 'CallExpression' || n.type === 'NewExpression') { const c = n.callee; if (isFn(c)) body(c, more(hide, c.params)); else if (c.type === 'Identifier' && m.fns.has(c.name) && !hide.has(c.name) && !done.has(c.name)) { done.add(c.name); body(m.fns.get(c.name), more(hide, m.fns.get(c.name).params)); } else if (c.type === 'MemberExpression' && /^(map|forEach|filter|some|every|find|reduce|flatMap|sort|from)$/.test(c.property.name ?? '')) n.arguments.forEach(a => { if (isFn(a)) body(a, more(hide, a.params)); }); }
      if (n.type === 'Identifier') { if (!hide.has(n.name)) use(n.name, n.start); return; } if (n.type === 'MemberExpression') { walk(n.object, hide); if (n.computed) walk(n.property, hide); return; } if (/^(Property|MethodDefinition|PropertyDefinition)$/.test(n.type)) { if (n.computed) walk(n.key, hide); if (n.value) walk(n.value, hide); return; } kids(n).forEach(k => walk(k, hide)); };
    m.ast.body.forEach(q => walk(q, new Set())); }
  return out; };
if (parse) {
  const two = { 'a.js': "import { b, c } from './b.js'; export const a = 1; b(c);", 'b.js': "import { a, d } from './a.js'; export const b = () => a, c = [1].map(q => q + a); export { d } from './d.js';", 'd.js': 'export const d = 2;' }; check(asleep(f => two[f], 'a.js').map(q => q.slice(0, 3)).join(' ') === 'b.js,a,a.js', 'it knows one that takes something from a sleeper when it sees one');
  const src = f => fs.readFileSync(new URL(f, dir), 'utf8'), l = asleep(src, 'main.js').map(([f, n, o, at]) => `${f}:${src(f).slice(0, at).split('\n').length} takes ${n} from ${o}`); check(!l.length, 'none of them takes anything from another that wakes up later', [...new Set(l)].join(', '));
}
console.log(bad ? `\n${bad} FAILED` : '\nall passed'); process.exit(bad ? 1 : 0);
