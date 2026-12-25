// A song whose remix says that a part of it has a million bars: laid out it would hold this window for many seconds, with a few zeros more for ever, and at every start again, because the last song is opened by itself. It has no remix then, and everything goes on
//   tests/broken.mjs writes the song, tests/window.sh runs this
for (let i = 0; i < 1500 && !(window.__M && window.__M.ready && window.__M.f); i++) await new Promise(r => setTimeout(r, 20));
const wait = ms => new Promise(r => setTimeout(r, ms)), out = [], errs = [], ok = (b, t, more = '') => out.push(`${b ? 'pass' : 'FAIL'}  broken: ${t}${!b && more !== '' ? `  (${more})` : ''}`), M = window.__M, until = async (f, ms = 4000) => { for (const t = performance.now(); performance.now() - t < ms;) { const v = f(); if (v) return v; await wait(20); } return null; };
addEventListener('error', e => errs.push(e.message)); addEventListener('unhandledrejection', e => errs.push(String(e.reason))); { const ce = console.error; console.error = (...a) => { errs.push(a.map(x => x?.stack ?? String(x)).join(' ').slice(0, 300)); ce(...a); }; }
try {
  const X = await import('/js/remixer.js'), doc = M.doc; let worst = 0, last = performance.now(), n = 0; const tick = () => { const t = performance.now(); worst = Math.max(worst, t - last); last = t; n++; requestAnimationFrame(tick); };
  await until(() => M.libLeft === 0 && [...M.lib.values()].filter(s => s.ok).length >= 5, 20000); M.say({ c: 'open' }); await until(() => M.doc !== doc, 8000); const b = JSON.parse(M.body || 'null');
  ok(M.title === 'Paper Moth' && b?.songs[0].parts[1][1] === 1e6 && b.stems.every(s => M.lib.get(s.id)?.ok), 'the song opens, and its stems are there', `${M.title} ${M.body.slice(0, 300)}`);
  window.__go('remix'); await wait(400); last = performance.now(); tick(); await wait(3000); const n1 = n; await wait(1000); ok(worst < 1500 && n > n1, 'a part of a million bars doesn’t hold up the window', `${Math.round(worst)} ms for one picture`);
  ok(!X.here() && M.body.length > 100, 'it has no remix, and the song still says what it said'); window.__go('tracks'); await wait(300); ok(M.heads.get(0)?.name === 'KIT' && M.sec.length === 2, 'and the rest of the song is there');
} catch (e) { ok(false, 'it ran to the end', e.stack?.split('\n').slice(0, 3).join(' ')); }
ok(!errs.length, 'the page made no error', errs.slice(0, 4).join(' | ')); return out.join('\n');
