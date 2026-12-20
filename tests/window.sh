#!/bin/zsh
# Opens the real app without sound, in throwaway folders, uses its windows the way a hand would, and closes them.
#   ./tests/window.sh [picture.png]        APP="/path/to/Chimera DAW.app" tries another copy; PAGES=1, BOARD=1, VISUALS=1, DEVICES=1, SIZES=1 or MONKEY=1 runs only that part
#   SEEDS="1 2 3" SECS=40 ./tests/window.sh    which random users, and for how long
cd "${0:A:h}/.."; BIN="${APP:-dist/Chimera DAW.app}/Contents/MacOS/Chimera DAW"; OUT=$(mktemp -d); ONLY=$PAGES$BOARD$MONKEY$SIZES$VISUALS$DEVICES
try() { local H=$(mktemp -d); node tests/wavs.mjs $H/Samples/Test; CHIMERA_DAW_HOME=$H CHIMERA_DAW_UITEST=$1 CHIMERA_DAW_SHOT=$2 CHIMERA_DAW_VIEWS=$3 CHIMERA_DAW_PICK="$H/Samples/Test/test bass 174.wav" "$BIN" --null-audio --fresh ${@:5} 2>/dev/null | grep -v '^http' > $OUT/$4.txt; rm -rf $H; }
[[ -z $ONLY || -n $BOARD ]] && { try $PWD/tests/ui.js "${1:-}" "" ui & }; [[ -z $ONLY || -n $PAGES ]] && { try $PWD/tests/pages.js "" 1 pages --no-plugins & }
[[ -z $ONLY || -n $SIZES ]] && { try $PWD/tests/sizes.js "" "" sizes --no-plugins & }
[[ -z $ONLY || -n $MONKEY ]] && for s in ${=SEEDS:-7 1234}; do { sed "s/SEED/$s/g; s/SECONDS/${SECS:-30}/g" tests/monkey.js > $OUT/m$s.js; try $OUT/m$s.js "" "" monkey$s --no-plugins } & done
wait; [[ -z $ONLY || -n $VISUALS ]] && try $PWD/tests/visuals.js "" "" visuals --no-plugins        # alone: it measures how fast it draws
[[ -z $ONLY || -n $DEVICES ]] && try $PWD/tests/devices.js "${DEVICES:+${1:-}}" "" devices --no-plugins
cat $OUT/*.txt; ! grep -qE '^FAIL' $OUT/*.txt; R=$?; rm -rf $OUT; exit $R
