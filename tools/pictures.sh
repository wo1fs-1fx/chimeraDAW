#!/bin/zsh
# Every picture of the manual and the README, taken anew from the app itself, into docs/images. Needs what builds the app, Node, and Python 3 with Pillow
#   ./tools/pictures.sh                all of them. It takes about half an hour, and the Mac should have nothing else to do meanwhile
#   ./tools/pictures.sh mixer takes    only these. ./tools/pictures.sh list says their names
#   APP="/path/to/Chimera DAW.app"     another copy than the one in dist/
#   WORK=/a/folder                     what it makes for itself stays there (the app's own sounds and two made-up songs, 400 MB), and the next time is quicker
#   SOUNDS=/a/home                     a home folder that has the app's own sounds already: they are copied, and the minute it takes to make them is saved
#   OUT=/a/folder                      another place for the pictures
# Nothing is heard, no window comes to the front, and your own songs and sounds are never opened: all of it happens in folders of its own, with made-up songs and the app's own sounds.
# A picture is a page script in tools/pictures, with pre.js put before it. Its first line says in which home and in which look it is taken, and what has to be seen in it: whoever changes the app looks at that line and at the picture.
# The two icons, and docs/images/blender.jpg, are no pictures of the app: art/ makes the icons, and Blender the other one
set -e; setopt no_nomatch; cd "${0:A:h}/.."; HERE=$PWD/tools/pictures; APP="${${APP:-dist/Chimera DAW.app}:A}"; BIN="$APP/Contents/MacOS/Chimera DAW"; OUT="${${OUT:-docs/images}:A}"; WORK="${WORK:-$(mktemp -d "${TMPDIR:-/tmp}/pictures.XXXXXX")}"; WORK=${WORK:A}; mkdir -p $WORK $OUT
# the loops, each with the look it is shown in, the visual it is of (web/js/visuals.js), the size of the film (in steps of eight), how wide the picture is, and how many there are of it
ROLL=('altar red altar 1280 720 480 32' 'core clean core 1280 720 480 32' 'broadcast red tv 1280 720 480 32' 'ossuary clean crypt 1280 720 480 32' 'throat red throat 1280 720 480 32' 'prism clean prism 1280 720 480 32' 'canyon red land 1280 720 480 32' 'gauges clean gauges 1280 720 480 32' 'deck red deck 1280 720 480 32' 'legion red legion 1728 896 840 44'); LOOPS=(${ROLL%% *}); STILLS=(${${$(print -l $HERE/*.js(:t:r)):#(pre|market|loops|hero)}}); ALL=($STILLS $LOOPS hero)
[[ $1 == list ]] && { print -l $ALL; exit; }; WANT=(${@:-$ALL}); for n in $WANT; do (( ${ALL[(Ie)$n]} )) || { print "There is no picture called $n. ./tools/pictures.sh list says their names"; exit 1; }; done
[[ -x $BIN ]] || { print "There is no app at $APP. ./build.sh makes one"; exit 1; }

# one silent start of the app in a home folder, with a page script: run HOME LOOK SIZE SCRIPT PICTURE [NAME=VALUE…]     what the script says goes to $WORK/said
run() { local home=$1 look=$2 size=$3 js=$4 shot=$5; shift 5; { print -r -- "const WORK = '$WORK', LIST = ${LIST:-[]};"; cat $HERE/pre.js $js; } > $WORK/page.js; env CHIMERA_DAW_HOME=$home CHIMERA_DAW_LOOK=$look CHIMERA_DAW_SIZE=$size CHIMERA_DAW_UITEST=$WORK/page.js CHIMERA_DAW_SHOT=$shot "$@" "$BIN" --null-audio --no-plugins $FRESH 2>/dev/null | grep -v '^http' > $WORK/said || true; }
good() { head -c 3 $WORK/said | grep -q '^ok' && ! grep -q 'ERRORS' $WORK/said; }

# ---- the homes: the app's own sounds and nothing else; those and a song that Auto Song wrote; those and a made-up song that came apart, with ten remixes of it in the crate. both: the song by Auto Song, with that crate
own() { [[ -f $WORK/own/Samples/Chimera/.made ]] && return; mkdir -p $WORK/own/Samples; if [[ -n $SOUNDS ]]; then cp -cR $SOUNDS/Samples/Chimera $WORK/own/Samples/; cp -cR $SOUNDS/Library $WORK/own/; return; fi
  print "the app makes its own sounds first"; mkdir -p $WORK/first; env CHIMERA_DAW_HOME=$WORK/first CHIMERA_DAW_FORGE=1 "$BIN" --headless --null-audio --no-plugins --fresh >/dev/null 2>&1 & local p=$! i; for i in {1..600}; do [[ -f $WORK/first/Samples/Chimera/.made ]] && break; sleep 1; done; sleep 2; kill $p 2>/dev/null; wait $p 2>/dev/null || true; [[ -f $WORK/first/Samples/Chimera/.made ]] || { print "they didn't come"; exit 1; }; cp -cR $WORK/first/Samples/Chimera $WORK/own/Samples/; cp -cR $WORK/first/Library $WORK/own/; }
orchard() { own; [[ -f $WORK/orchard/autosave.chimeradaw ]] && return; cp -cR $WORK/own $WORK/orchard; cp "$HERE/Iron Orchard.chimeradaw" $WORK/orchard/autosave.chimeradaw; }
songs() { own; [[ -f $WORK/songs/voice.wav ]] && return; mkdir -p $WORK/songs; node $HERE/market.mjs $WORK/own/Samples/Chimera "$WORK/songs/Night Market" $WORK/songs/voice.wav "$WORK/songs/Night Market.wav"; print -r -- "{\"mic\":1,\"phones\":1,\"inputs\":[{\"uid\":\"box\",\"name\":\"Microphone\",\"wav\":\"$WORK/songs/voice.wav\",\"ch\":1,\"late\":0.01,\"buffer\":256,\"main\":1}]}" > $WORK/songs/mic.json; }
market() { songs; [[ -f $WORK/market/autosave.chimeradaw && -f $WORK/market/.ready ]] && return; print "a made-up song and ten remixes of it come first"; FRESH=(); [[ -f $WORK/market/autosave.chimeradaw ]] || { [[ -d $WORK/market ]] || cp -cR $WORK/own $WORK/market; FRESH=(--fresh); }; run $WORK/market clean 1500x940 $HERE/market.js ""; good || { cat $WORK/said; exit 1; }; touch $WORK/market/.ready; }
# a copy of it for one picture, which costs no room on the disk: what the picture does to the song is gone afterwards
home() { [[ -d ${WORK:?}/now ]] && rm -r ${WORK:?}/now; case $1 in own) own; FRESH=(--fresh);; orchard) orchard; FRESH=();; market|both) market; FRESH=();; esac; cp -cR $WORK/${1/both/market} $WORK/now; [[ $1 == both ]] && cp "$HERE/Iron Orchard.chimeradaw" $WORK/now/autosave.chimeradaw; [[ -e $WORK/now/.open ]] && rm $WORK/now/.open; return 0; }

# what stands in the first line of a script: // HOME LOOK [NAME=VALUE...]: what has to be seen. WHOLE is the made-up song as one file, MIC a microphone that is none
BAD=0; AGAIN=(); for n in ${WANT:*STILLS}; do l=(${=${${"$(head -1 $HERE/$n.js)"%%: *}#// }}); songs; home $l[1]; v=(); for e in $l[3,-1]; do e=${e/WHOLE/$WORK/songs/Night Market.wav}; v+=(${e/MIC/$WORK/songs/mic.json}); done
  run $WORK/now $l[2] 1600x980 $HERE/$n.js $WORK/$n.png $v; if good && [[ -f $WORK/$n.png ]]; then python3 $HERE/webp.py still $WORK/$n.png $OUT/$n.webp; else BAD=$((BAD + 1)); print "$n FAILED"; fi; ! grep -q '^ok BUSY' $WORK/said || AGAIN+=($n); [[ -n $TELL ]] || ! good && { head -c 1500 $WORK/said; print; }; done

# the loops: the app films two bars of a drop with every one of them, first those in one look, then those in the other. tests/film.mm takes the pictures out of the films
for look in clean red; do LIST=; for r in $ROLL; do r=(${=r}); [[ $r[2] == $look && -n ${WANT[(r)$r[1]]} ]] && LIST+="['$r[1]', '$r[3]', $r[4], $r[5]], "; done; [[ -n $LIST ]] || continue; LIST="[$LIST]"
  [[ -x $WORK/film ]] || clang++ -std=c++20 -O2 -fobjc-arc -Wno-deprecated-declarations tests/film.mm -framework Foundation -framework AppKit -framework AVFoundation -framework CoreMedia -framework CoreVideo -framework CoreImage -o $WORK/film
  home orchard; run $WORK/now $look 1280x800 $HERE/loops.js ""; cat $WORK/said > $WORK/films; good || { BAD=$((BAD + 1)); head -c 900 $WORK/films; print; }; for r in $ROLL; do r=(${=r}); f=$(sed -n "s|^FILM $r[1] ||p" $WORK/films); [[ -f $f ]] && python3 $HERE/webp.py loop $WORK/film $f $OUT/$r[1].webp $r[6] $r[7]; done; done

# the big picture: 96 pictures of the window itself, a sixteenth apart
if [[ -n ${WANT[(r)hero]} ]]; then home orchard; run $WORK/now clean 1600x980 $HERE/hero.js ""; head -1 $WORK/said | cut -c1-300; if grep -q '^SWITCH' $WORK/said; then python3 $HERE/webp.py hero $WORK/said $OUT/hero.webp 880 8275.86; good || BAD=$((BAD + 1)); else BAD=$((BAD + 1)); print "hero FAILED"; fi; fi
(( ! $#AGAIN )) || print "This Mac was busy with other things, and the CPU number in these pictures says so. Take them again when it is calm: ./tools/pictures.sh $AGAIN"
exit $((BAD > 0))
