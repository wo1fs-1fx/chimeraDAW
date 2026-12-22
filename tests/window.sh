#!/bin/zsh
# Opens the real app without sound, in throwaway folders, uses its windows the way a hand would, and closes them.
#   ./tests/window.sh [picture.png]        APP="/path/to/Chimera DAW.app" tries another copy; PAGES=1, OWN=1, BOARD=1, VISUALS=1, IRON=1, DEVICES=1, REMIX=1, DECK=1, SIZES=1 or MONKEY=1 runs only that part
#   SEEDS="1 2 3" SECS=40 ./tests/window.sh    which random users, and for how long
cd "${0:A:h}/.."; BIN="${APP:-dist/Chimera DAW.app}/Contents/MacOS/Chimera DAW"; OUT=$(mktemp -d); ONLY=$PAGES$OWN$BOARD$MONKEY$SIZES$VISUALS$DEVICES$IRON$REMIX$DECK
# the app's own sounds, made once for all the copies that need them, and listened to
if [[ -z $ONLY || -n $SIZES$MONKEY$REMIX$DECK ]]; then SET=$OUT/set; mkdir -p $SET; CHIMERA_DAW_HOME=$SET CHIMERA_DAW_FORGE=1 "$BIN" --headless --null-audio --no-plugins --port 0 --fresh > /dev/null 2>&1 & P=$!; for i in {1..600}; do [[ -f $SET/Samples/Chimera/.made ]] && break; sleep .1; done; sleep 3; kill $P 2>/dev/null; wait $P 2>/dev/null; fi
try() { local H=$(mktemp -d); if [[ -n $WITH ]]; then cp -cR $SET/Samples $H/Samples; cp -cR $SET/Library $H/Library; fi; node tests/wavs.mjs $H/Samples/Test; env ${FORGE:+CHIMERA_DAW_FORGE=1} CHIMERA_DAW_HOME=$H CHIMERA_DAW_UITEST=$1 CHIMERA_DAW_SHOT=$2 CHIMERA_DAW_VIEWS=$3 CHIMERA_DAW_PICK="$H/Samples/Test/test bass 174.wav" "$BIN" --null-audio --fresh ${@:5} 2>/dev/null | grep -v '^http' > $OUT/$4.txt; rm -rf $H; }
[[ -z $ONLY || -n $BOARD ]] && { try $PWD/tests/ui.js "${1:-}" "" ui & }; [[ -z $ONLY || -n $PAGES ]] && { try $PWD/tests/pages.js "" 1 pages --no-plugins & }
[[ -z $ONLY || -n $OWN ]] && { FORGE=1 try $PWD/tests/own.js "${OWN:+${1:-}}" "" own --no-plugins & }
[[ -z $ONLY || -n $SIZES ]] && { WITH=1 try $PWD/tests/sizes.js "" "" sizes --no-plugins & }
[[ -z $ONLY || -n $MONKEY ]] && for s in ${=SEEDS:-7 1234}; do { sed "s/SEED/$s/g; s/SECONDS/${SECS:-30}/g" tests/monkey.js > $OUT/m$s.js; WITH=1 try $OUT/m$s.js "" "" monkey$s --no-plugins } & done
wait; [[ -z $ONLY || -n $IRON ]] && try $PWD/tests/iron.js "${IRON:+${1:-}}" "" iron --no-plugins        # these five alone: they measure how fast it draws
[[ -z $ONLY || -n $VISUALS ]] && try $PWD/tests/visuals.js "" "" visuals --no-plugins
[[ -z $ONLY || -n $DEVICES ]] && try $PWD/tests/devices.js "${DEVICES:+${1:-}}" "" devices --no-plugins
[[ -z $ONLY || -n $REMIX ]] && { node tests/songs.mjs $OUT/song "$OUT/whole/Night Shift.wav" $OUT/moth; for t in remix press; do sed "s|MOTH|$OUT/moth|g; s|FOLDER|$OUT/song|g; s|WHOLE|$OUT/whole/Night Shift.wav|g" tests/$t.js > $OUT/$t.js; done; WITH=1 try $OUT/remix.js "${REMIX:+${1:-}}" "" remix --no-plugins; WITH=1 try $OUT/press.js "" "" press --no-plugins; }
[[ -z $ONLY || -n $DECK ]] && WITH=1 try $PWD/tests/deck.js "${DECK:+${1:-}}" "" deck --no-plugins
cat $OUT/*.txt; ! grep -qE '^FAIL' $OUT/*.txt; R=$?; rm -rf $OUT; exit $R
