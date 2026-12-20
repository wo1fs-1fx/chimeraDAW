#!/bin/zsh
# Every check of the add-on, about a minute. No window, no sound, and nothing of yours is read or changed: everything runs in a
# home folder of its own, which is gone afterwards.
#   ./run.sh [path to the DAW's binary]        BLENDER=... and CHIMERAMX=... for other binaries than the usual ones
HERE="${0:A:h}"; ADDON="${HERE:h}/chimera_daw"; DAW="${1:-${HERE:h:h}/dist/Chimera DAW.app/Contents/MacOS/Chimera DAW}"; DAW="${DAW:A}"
BLENDER="${BLENDER:-/Applications/Blender.app/Contents/MacOS/Blender}"; MX="${CHIMERAMX:-}"
if [[ -z "$MX" ]]; then for a in /Applications ~/Applications ~/Desktop/Mixxer; do for n in ChimeraMX Mixxer; do b="$a/$n.app/Contents/MacOS/Mixxer"; [[ -z "$MX" && -x "$b" ]] && MX="$b"; done; done; fi
[[ -x "$DAW" ]] || { echo "There is no DAW at $DAW. Build it, or say where it is: ./run.sh BINARY"; exit 2 }
[[ -x "$BLENDER" ]] || { echo "There is no Blender at $BLENDER. Say where it is: BLENDER=... ./run.sh"; exit 2 }
PY=("${BLENDER:h:h}"/Resources/*/python/bin/python3.*(N[1]))
T=$(mktemp -d "${TMPDIR:-/tmp}/chimera-daw-blender.XXXXXX"); T="${T:A}"; mkdir -p "$T"/{home,tmp,work}; LOG="$T/log.txt"; : > "$LOG"; bad=0; began=$SECONDS

own() {       # a settings folder nobody has used yet. Blender falls back to yours if one of these is missing
  S="$T/settings-$1"; mkdir -p "$S"/{config,scripts,datafiles,extensions}; mkdir -p "$T/work/$1"
  export HOME="$T/home" TMPDIR="$T/tmp" BLENDER_USER_RESOURCES="$S" BLENDER_USER_CONFIG="$S/config" BLENDER_USER_SCRIPTS="$S/scripts" BLENDER_USER_DATAFILES="$S/datafiles" BLENDER_USER_EXTENSIONS="$S/extensions"
}
step() {      # step NAME SECONDS COMMAND...
  local name=$1 most=$2 out="$T/$1.txt"; shift 2; perl -e 'alarm shift; exec @ARGV' $most "$@" > "$out" 2>&1; local r=$?
  echo "--- $name" | tee -a "$LOG"; grep -E '^(pass|FAIL) ' "$out" | tee -a "$LOG"
  if (( r )); then bad=1; echo "FAIL  $name ended with $r$( (( r == 142 )) && echo ', it took too long')" | tee -a "$LOG"; grep -vE '^(pass|$)' "$out" | tail -25; fi
}

own link;    step link 60 "$PY" -I "$HERE/test_link.py" "$DAW" "$T/work/link"
own blender; step blender 90 "$BLENDER" -b --factory-startup --python-exit-code 1 --python "$HERE/test_blender.py" -- "$DAW" "$T/work/blender"
own open;    KIT="$T/work/open/Sums for Blender"; "$PY" -I -B -c 'import sys; sys.path.insert(0, sys.argv[1]); import make_kit; make_kit.write(sys.argv[2])' "$HERE" "$KIT"
step opening 40 "$BLENDER" -b --factory-startup --python "$ADDON/open_kit.py" --python "$HERE/test_open.py" -- "$KIT" session
BLENDER="$BLENDER" step packing 40 "$HERE:h/build.sh" "$T/zip"
step installing 40 "$BLENDER" --command extension install-file -r user_default --enable "$T/zip/chimera_daw-1.0.0.zip"
step installed 40 "$BLENDER" -b --python "$S/extensions/user_default/chimera_daw/open_kit.py" --python "$HERE/test_open.py" -- "$KIT" installed
if [[ -x "$MX" ]]; then
  own mx;    step chimeramx 120 "$MX" -b --factory-startup --app-template ${${MX:h:h:h:t}%.app} --python-exit-code 1 --python "$HERE/test_mx.py" -- "$DAW" "$T/work/mx"
  step opening-in-chimeramx 60 "$MX" -b --factory-startup --app-template ${${MX:h:h:h:t}%.app} --python "$ADDON/open_kit.py" --python "$HERE/test_open.py" -- "$KIT" mx
else echo "--- ChimeraMX isn't on this Mac, so following it isn't checked"; fi

for f in "$T"/**/link.json(N); do kill $(sed -nE 's/.*"pid": ?([0-9]+).*/\1/p' "$f") 2>/dev/null; done        # a DAW a stopped test left behind. Only ours have their note in here
n=$(grep -c '^pass' "$LOG"); grep -q '^FAIL' "$LOG" && bad=1
if (( bad )); then echo "\nSOMETHING FAILED ($n passed). What was said is in $T"; exit 1; fi
rm -rf "$T"; echo "\nall $n passed in $(( SECONDS - began )) s"
