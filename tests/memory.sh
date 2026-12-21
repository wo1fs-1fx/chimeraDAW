#!/bin/zsh
# Does the page's memory stay where it is? The real window, silent, in a throwaway folder, on the Board for three and a half minutes; the page's own process is weighed
# after half a minute, a minute later, and two minutes after that. Two things are looked for, and both were there:
#   1. WebKit kept about 100 KB for every text it had not drawn lately and did not give it back, and the counters and meters ran through hundreds of texts, over and over:
#      54 MB a minute on the Board. Now a text that changes is spelled out, a character at a time (web/js/kit.js, text). The first minute shows it.
#   2. WebKit's collector looks a few times a second at what the page holds, and files whatever is in use at that moment as long-lived; what is long-lived it does not clear away
#      again while the Board plays. The page made about 700 things anew for every frame and held them until the next: 15 MB a minute, for as long as the window was open.
#      Now a frame that looks like the one before makes almost nothing (web/js/kit.js, chassis.js, net.js). The two minutes after the first show it, and so does a count of
#      what a frame leaves behind, taken in the page itself.
#   ./tests/memory.sh          APP="/path/to/Chimera DAW.app" tries another copy.  Run it by itself: the page's process is the one that appears after it starts.
cd "${0:A:h}/.."; BIN="${APP:-dist/Chimera DAW.app}/Contents/MacOS/Chimera DAW"; H=$(mktemp -d); JS=$H/board.js; LIMIT=${LIMIT:-30}; SLOW=${SLOW:-12}; LEFT=${LEFT:-60}
print -r -- "for (let i = 0; i < 400 && !window.__M; i++) await new Promise(r => setTimeout(r, 20)); const M = window.__M, U = window.__U; for (let i = 0; i < 600 && !(M.ready && M.f); i++) await new Promise(r => setTimeout(r, 20)); M.say({ c: 'run', on: 1 }); window.__go('board'); const wait = ms => new Promise(r => setTimeout(r, ms)), frame = () => new Promise(r => requestAnimationFrame(r)), t0 = performance.now();
await wait(20000); /* what a frame leaves behind: the places for the pointer, the entries of the chassis and the lamps that are not the ones of the frame before, and how many different frames of the engine there were */ let left = 0, frames = new Set(), CH = null; try { ({ CH } = await import('/js/chassis.js')); } catch { }
for (let k = 0; k < 30; k++) { await frame(); const a = [...U.regs], b = CH ? [...CH.back, ...CH.front, ...CH.lamps] : []; frames.add(M.f); await frame(); frames.add(M.f); left += U.regs.filter((r, i) => r !== a[i]).length; if (CH) { const c = [...CH.back, ...CH.front, ...CH.lamps]; left += c.filter((e, i) => e !== b[i]).length; } }
left = Math.round(left / 30) + Math.max(0, frames.size - 3); await wait(Math.max(0, 217000 - (performance.now() - t0))); const T = window.__TX; return 'left ' + left + ' ' + (T ? 'texts a second: ' + Math.round(T.spelt / 217) + ' spelled out, ' + Math.round(T.whole / 217) + ' drawn whole' : 'this copy draws every text whole');" > $JS
command -v footprint > /dev/null || { echo "pass  memory: not weighed, this Mac has no footprint tool"; rm -rf $H; exit 0; }
before=" $(pgrep -f com.apple.WebKit.WebContent | tr '\n' ' ')"
CHIMERA_DAW_HOME=$H/home CHIMERA_DAW_SIZE=1680x974 CHIMERA_DAW_UITEST=$JS "$BIN" --null-audio --no-plugins --fresh 2>/dev/null | grep -v '^http' > $H/out.txt & A=$!
weigh() { footprint -p $1 2>/dev/null | awk '/WebKit malloc/ { v = $1; if ($2 == "GB") v *= 1024; if ($2 == "KB") v /= 1024; print v; exit }' }
sleep 34; pid=""; for p in $(pgrep -f com.apple.WebKit.WebContent); do [[ $before != *" $p "* ]] && pid=$p; done
a=$(weigh $pid); sleep 60; b=$(weigh $pid); sleep 120; c=$(weigh $pid); wait $A; said=$(tail -1 $H/out.txt); rm -rf $H; R=0
if [[ -z $a || -z $b || -z $c ]]; then echo "FAIL  memory: the page's process could not be weighed"; exit 1; fi
grew=$(( b - a )); if (( grew < LIMIT )); then echo "pass  memory: a minute on the Board, and what the page's process holds grew by ${grew} MB  (limit ${LIMIT}; it was 54. ${said#left * })"; else echo "FAIL  memory: a minute on the Board, and what the page's process holds grew by ${grew} MB  (limit ${LIMIT}. ${said#left * })"; R=1; fi
slow=$(( c - b )); if (( slow < SLOW )); then echo "pass  memory: two minutes more, and it grew by ${slow} MB  (limit ${SLOW}; it was about 25)"; else echo "FAIL  memory: two minutes more, and it grew by ${slow} MB  (limit ${SLOW}): the page is making or holding things anew every frame again"; R=1; fi
left=${${said#left }%% *}; if [[ $said != left* ]]; then echo "FAIL  memory: the page did not say what a frame leaves behind"; R=1; elif (( left < LEFT )); then echo "pass  memory: a frame leaves ${left} new things behind for the next  (limit ${LEFT}; it was about 700)"; else echo "FAIL  memory: a frame leaves ${left} new things behind for the next  (limit ${LEFT})"; R=1; fi
exit $R
