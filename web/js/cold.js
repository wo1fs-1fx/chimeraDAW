// The first thing on the page that draws a film (film.html), before any module: chance that falls the same way every time, no word to or from the windows, and a count
// of what is still on its way from the disk. So two films of a song are the same, and no picture is drawn while a part of it is missing.
(() => {
  let s = 20081; Math.random = () => (s = (s * 48271) % 2147483647) / 2147483647; window.BroadcastChannel = undefined;
  const cold = window.__cold = { left: 0, bad: [], fetch: window.fetch.bind(window) }, off = () => { cold.left--; }, wait = p => { cold.left++; p.then(off, off); return p; };
  const I = window.HTMLImageElement.prototype, R = window.Response.prototype, src = Object.getOwnPropertyDescriptor(I, 'src'), decode = I.decode;
  Object.defineProperty(I, 'src', { ...src, set(v) { cold.left++; const there = () => { this.removeEventListener('load', there); this.removeEventListener('error', there); off(); }; this.addEventListener('load', there); this.addEventListener('error', there); src.set.call(this, v); } });
  I.decode = function () { return wait(decode.call(this)); }; window.fetch = (...a) => wait(cold.fetch(...a)); for (const k of ['arrayBuffer', 'json', 'text', 'blob']) { const f = R[k]; R[k] = function () { return wait(f.call(this)); }; }
  addEventListener('error', e => { if (e.target?.tagName === 'IMG') return;          /* whoever asked for a picture knows what to do without it */ cold.bad.push(e.message || 'a part of the page did not come'); cold.told?.(); }, true); addEventListener('unhandledrejection', e => { cold.bad.push(String(e.reason?.message ?? e.reason)); cold.told?.(); });
})();
