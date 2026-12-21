#!/bin/zsh
# Does the page's memory stay where it is? The real window, silent, in a throwaway folder, on the Board for a minute and a half; the page's own process is weighed
# after half a minute and again a minute later. WebKit kept about 100 KB for every text it had not drawn lately and did not give it back, and the counters and meters
# ran through hundreds of texts, over and over: 54 MB a minute on the Board. Now a text that changes is spelled out, a character at a time (web/js/kit.js, text).
#   ./tests/memory.sh          APP="/path/to/Chimera DAW.app" tries another copy.  Run it by itself: the page's process is the one that appears after it starts.
cd "${0:A:h}/.."; BIN="${APP:-dist/Chimera DAW.app}/Contents/MacOS/Chimera DAW"; H=$(mktemp -d); JS=$H/board.js; LIMIT=${LIMIT:-30}
print -r -- "for (let i = 0; i < 400 && !window.__M; i++) await new Promise(r => setTimeout(r, 20)); const M = window.__M; for (let i = 0; i < 600 && !(M.ready && M.f); i++) await new Promise(r => setTimeout(r, 20)); M.say({ c: 'run', on: 1 }); window.__go('board'); await new Promise(r => setTimeout(r, 97000)); const T = window.__TX; return T ? 'texts a second: ' + Math.round(T.spelt / 97) + ' spelled out, ' + Math.round(T.whole / 97) + ' drawn whole' : 'this copy draws every text whole';" > $JS
command -v footprint > /dev/null || { echo "pass  memory: not weighed, this Mac has no footprint tool"; rm -rf $H; exit 0; }
before=" $(pgrep -f com.apple.WebKit.WebContent | tr '\n' ' ')"
CHIMERA_DAW_HOME=$H/home CHIMERA_DAW_SIZE=1680x974 CHIMERA_DAW_UITEST=$JS "$BIN" --null-audio --no-plugins --fresh 2>/dev/null | grep -v '^http' > $H/out.txt & A=$!
weigh() { footprint -p $1 2>/dev/null | awk '/WebKit malloc/ { v = $1; if ($2 == "GB") v *= 1024; if ($2 == "KB") v /= 1024; print v; exit }' }
sleep 34; pid=""; for p in $(pgrep -f com.apple.WebKit.WebContent); do [[ $before != *" $p "* ]] && pid=$p; done
a=$(weigh $pid); sleep 60; b=$(weigh $pid); wait $A; said=$(tail -1 $H/out.txt); rm -rf $H
if [[ -z $a || -z $b ]]; then echo "FAIL  memory: the page's process could not be weighed"; exit 1; fi
grew=$(( b - a )); if (( grew < LIMIT )); then echo "pass  memory: a minute on the Board, and what the page's process holds grew by ${grew} MB  (limit ${LIMIT}; it was 54. ${said})"; else echo "FAIL  memory: a minute on the Board, and what the page's process holds grew by ${grew} MB  (limit ${LIMIT}. ${said})"; exit 1; fi
