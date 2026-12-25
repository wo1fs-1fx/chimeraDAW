// The first minute of somebody who has just got the app: its sounds are still being made, and a template is chosen at once. Run by tests/window.sh (COMFORT=1)
for (let i = 0; i < 1500 && !(window.__M && window.__M.ready && window.__M.f); i++) await new Promise(r => setTimeout(r, 20));
const M = window.__M, out = [], ok = (b, s, more = '') => out.push(`${b ? 'pass' : 'FAIL'}  first minute: ${s}${!b && more !== '' ? `  (${more})` : ''}`), wait = ms => new Promise(r => setTimeout(r, ms)), until = async (f, ms = 8000) => { const t = performance.now(); while (performance.now() - t < ms) { const v = f(); if (v) return v; await wait(20); } return false; };
try {
  ok(await until(() => document.querySelector('.begin'), 6000), 'it asks what you would like to do'); const busy = M.forge.length > 0, d = M.doc, t = performance.now(); [...document.querySelectorAll('.begin .tpl')].find(b => /Techno/.test(b.textContent)).click(); await wait(300);
  if (busy) ok(M.doc === d && [...document.querySelectorAll('.toast')].some(t => /Techno starts as soon as/.test(t.textContent)), 'while its sounds are being made it says so, and that the song will come', document.querySelector('.toast')?.textContent); else out.push('      the sounds were there already');
  const came = await until(() => M.doc !== d && !M.stale, 170000); ok(came, 'and then it comes by itself'); out.push(`      after ${((performance.now() - t) / 1000).toFixed(0)} seconds`); await wait(400); ok(M.bpm === 134 && [...M.heads.values()].filter(h => h.slot < 32).length === 6, 'with everything in it'); await wait(500); ok(!document.querySelector('.begin'), 'and nobody is asked a second time');
} catch (e) { ok(false, 'it ran to the end', e.stack?.split('\n').slice(0, 2).join(' ')); }
return out.join('\n');
