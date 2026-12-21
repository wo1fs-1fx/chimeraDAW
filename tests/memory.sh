#!/bin/zsh
# Does the page's memory stay where it is? The real window, silent, in a throwaway folder, on the Board for three and a half minutes; the page's own process is weighed
# after half a minute, a minute later, and two minutes after that. Three things are looked for, and all were there:
#   1. WebKit kept about 100 KB for every text it had not drawn lately and did not give it back, and the counters and meters ran through hundreds of texts, over and over:
#      54 MB a minute on the Board. Now a text that changes is spelled out, a character at a time (web/js/kit.js, text). The first minute shows it.
#   2. WebKit's collector looks a few times a second at what the page holds, and files whatever is in use at that moment as long-lived; what is long-lived it does not clear away
#      again while the Board plays. The page made about 700 things anew for every frame and held them until the next: 15 MB a minute, for as long as the window was open.
#      Now a frame that looks like the one before makes almost nothing (web/js/kit.js, chassis.js, net.js). The two minutes after the first show it, and so does a count of
#      what a frame leaves behind, taken in the page itself.
#   3. What was left, about 1 MB a minute, is the share of what the page throws away that the collector keeps anyway. Only a big clean-up takes it, and WebKit hardly ever
#      runs one by itself. Since 0.10.2 the app asks for one once a minute (host/main.mm, tidy). The weighing above is made without that (CHIMERA_DAW_GC=0), so that it judges
#      the page on its own. A second copy, open for the first fifty seconds beside it, asks for one every ten seconds and watches for them from inside its page. It fails the
#      day WebKit stops taking the call, which is WebKit's own and made for its tests: the app then carries on as before, and grows by that megabyte a minute again.
#   ./tests/memory.sh          APP="/path/to/Chimera DAW.app" tries another copy.  Run it by itself: the page it weighs is the one that appears after the second copy starts.
cd "${0:A:h}/.."; BIN="${APP:-dist/Chimera DAW.app}/Contents/MacOS/Chimera DAW"; H=$(mktemp -d); JS=$H/board.js; LIMIT=${LIMIT:-30}; SLOW=${SLOW:-12}; LEFT=${LEFT:-60}
print -r -- "for (let i = 0; i < 400 && !window.__M; i++) await new Promise(r => setTimeout(r, 20)); const M = window.__M, U = window.__U; for (let i = 0; i < 600 && !(M.ready && M.f); i++) await new Promise(r => setTimeout(r, 20)); M.say({ c: 'run', on: 1 }); window.__go('board'); const wait = ms => new Promise(r => setTimeout(r, ms)), frame = () => new Promise(r => requestAnimationFrame(r)), t0 = performance.now();
await wait(20000); /* what a frame leaves behind: the places for the pointer, the entries of the chassis and the lamps that are not the ones of the frame before, and how many different frames of the engine there were */ let left = 0, frames = new Set(), CH = null; try { ({ CH } = await import('/js/chassis.js')); } catch { }
for (let k = 0; k < 30; k++) { await frame(); const a = [...U.regs], b = CH ? [...CH.back, ...CH.front, ...CH.lamps] : []; frames.add(M.f); await frame(); frames.add(M.f); left += U.regs.filter((r, i) => r !== a[i]).length; if (CH) { const c = [...CH.back, ...CH.front, ...CH.lamps]; left += c.filter((e, i) => e !== b[i]).length; } }
left = Math.round(left / 30) + Math.max(0, frames.size - 3); await wait(Math.max(0, 217000 - (performance.now() - t0))); const T = window.__TX; return 'left ' + left + ' ' + (T ? 'texts a second: ' + Math.round(T.spelt / 217) + ' spelled out, ' + Math.round(T.whole / 217) + ' drawn whole' : 'this copy draws every text whole');" > $JS
print -r -- "for (let i = 0; i < 400 && !window.__M; i++) await new Promise(r => setTimeout(r, 20)); const M = window.__M; for (let i = 0; i < 600 && !(M.ready && M.f); i++) await new Promise(r => setTimeout(r, 20)); M.say({ c: 'run', on: 1 }); window.__go('board'); const wait = ms => new Promise(r => setTimeout(r, ms)), t0 = performance.now(), seen = []; let small = 0, held = null, armed = false;
/* a thing let go at once goes in the next clean-up of any kind, so counting them counts the clean-ups. One that has lived through two of them is filed as long-lived and goes only in a big one: six of those, made again each time they go, say when a big one came */
const any = new FinalizationRegistry(() => { small++; any.register({}, 0); }); any.register({}, 0);
const big = new FinalizationRegistry(() => { const t = performance.now() - t0; if (!seen.length || t - seen[seen.length - 1] > 1000) seen.push(t); if (!armed) { armed = true; setTimeout(arm, 0); } });
const make = () => { const a = []; for (let i = 0; i < 6; i++) { const o = { i }; big.register(o, 0); a.push(o); } held = a; };
const arm = async () => { armed = false; make(); const s = small, t = performance.now(); while (small < s + 2 && performance.now() - t < 3000) await wait(50); held = null; };
arm(); await wait(45000); const beats = seen.slice(1).filter((t, i) => Math.abs(t - seen[i] - 10000) < 1000).length; return 'tidy ' + beats + ' ' + (seen.length ? seen.map(t => (t / 1000).toFixed(1)).join(',') : '-');" > $H/tidy.js
command -v footprint > /dev/null || { echo "pass  memory: not weighed, this Mac has no footprint tool"; rm -rf $H; exit 0; }
before=" $(pgrep -f com.apple.WebKit.WebContent | tr '\n' ' ')"          # the second copy first: the page weighed is the one that appears after its own
CHIMERA_DAW_GC=10 CHIMERA_DAW_HOME=$H/home2 CHIMERA_DAW_SIZE=1680x974 CHIMERA_DAW_UITEST=$H/tidy.js "$BIN" --null-audio --no-plugins --fresh 2>/dev/null | grep -v '^http' > $H/tidy.txt & B=$!
for i in {1..150}; do for p in $(pgrep -f com.apple.WebKit.WebContent); do [[ $before != *" $p "* ]] && break 2; done; sleep .1; done; sleep 2
before=" $(pgrep -f com.apple.WebKit.WebContent | tr '\n' ' ')"
CHIMERA_DAW_GC=0 CHIMERA_DAW_HOME=$H/home CHIMERA_DAW_SIZE=1680x974 CHIMERA_DAW_UITEST=$JS "$BIN" --null-audio --no-plugins --fresh 2>/dev/null | grep -v '^http' > $H/out.txt & A=$!
weigh() { footprint -p $1 2>/dev/null | awk '/WebKit malloc/ { v = $1; if ($2 == "GB") v *= 1024; if ($2 == "KB") v /= 1024; print v; exit }' }
sleep 34; pid=""; most=0; for p in $(pgrep -f com.apple.WebKit.WebContent); do [[ $before == *" $p "* ]] && continue; v=$(weigh $p); (( ${v:-0} > most )) && { most=$v; pid=$p; }; done
a=$(weigh $pid); sleep 60; b=$(weigh $pid); sleep 120; c=$(weigh $pid); wait $A; wait $B; said=$(tail -1 $H/out.txt); tidied=$(grep '^tidy ' $H/tidy.txt | tail -1); rm -rf $H; R=0
if [[ -z $a || -z $b || -z $c ]]; then echo "FAIL  memory: the page's process could not be weighed"; exit 1; fi
grew=$(( b - a )); if (( grew < LIMIT )); then echo "pass  memory: a minute on the Board, and what the page's process holds grew by ${grew} MB  (limit ${LIMIT}; it was 54. ${said#left * })"; else echo "FAIL  memory: a minute on the Board, and what the page's process holds grew by ${grew} MB  (limit ${LIMIT}. ${said#left * })"; R=1; fi
slow=$(( c - b )); if (( slow < SLOW )); then echo "pass  memory: two minutes more, and it grew by ${slow} MB  (limit ${SLOW}; it was about 25)"; else echo "FAIL  memory: two minutes more, and it grew by ${slow} MB  (limit ${SLOW}): the page is making or holding things anew every frame again"; R=1; fi
left=${${said#left }%% *}; if [[ $said != left* ]]; then echo "FAIL  memory: the page did not say what a frame leaves behind"; R=1; elif (( left < LEFT )); then echo "pass  memory: a frame leaves ${left} new things behind for the next  (limit ${LEFT}; it was about 700)"; else echo "FAIL  memory: a frame leaves ${left} new things behind for the next  (limit ${LEFT})"; R=1; fi
n=${${tidied#tidy }%% *}; at=${${tidied##* }//,/, }; [[ $at == - ]] && saw="none" || saw="one at ${at} s"
if [[ $tidied != tidy* ]]; then echo "FAIL  memory: the second copy did not say which big clean-ups it saw"; R=1; elif (( n >= 2 )); then echo "pass  memory: the app asked WebKit for a big clean-up every ten seconds, and the page saw ${saw}"; else echo "FAIL  memory: the app asked WebKit for a big clean-up every ten seconds, and the page saw ${saw}: WebKit no longer takes the call in host/main.mm (tidy), and the page keeps about 1 MB a minute again"; R=1; fi
exit $R
