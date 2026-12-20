#!/bin/zsh
# Does the add-on go in, and is it still on at the next start? Everything happens in settings folders of its own, so yours stay as they are.
#   ./blender/tests/install.sh [ChimeraMX.app or Mixxer.app]         works on a copy of that, and opens it for a few seconds, behind your windows
cd "${0:A:h}/../.." || exit 1
BLENDER=${BLENDER:-/Applications/Blender.app/Contents/MacOS/Blender}; W=$(mktemp -d "${TMPDIR:-/tmp}/chimera-daw-install.XXXXXX"); bad=0
(cd blender/chimera_daw && zip -qr -X "$W/chimera_daw.zip" . -x '*__pycache__*' '*.DS_Store'); mkdir -p "$W/home"
in_its_own() { local r="$W/$1"; shift; mkdir -p "$r"/{config,scripts,datafiles,extensions}; env HOME="$W/home" CFFIXED_USER_HOME="$W/home" CHIMERA_DAW_HOME="$W/home" BLENDER_USER_RESOURCES="$r" BLENDER_USER_CONFIG="$r/config" \
  BLENDER_USER_SCRIPTS="$r/scripts" BLENDER_USER_DATAFILES="$r/datafiles" BLENDER_USER_EXTENSIONS="$r/extensions" "$@"; }
check() { if [[ $1 == $2 ]]; then echo "pass  install: $3"; else echo "FAIL  install: $3  (got: $1)"; bad=1; fi; }
put() { in_its_own $1 "$2" --background --python blender/chimera_daw/install.py -- "$3" > "$W/$1.txt" 2>&1; echo $?; }
cat > "$W/see.py" <<'PY'
import sys, time
import bpy
t0 = time.monotonic()
def see():
    m = sys.modules.get('bl_ext.user_default.chimera_daw')
    on = m is not None and 'bl_ext.user_default.chimera_daw' in bpy.context.preferences.addons
    if not bpy.app.background and not (on and m.mx.live) and time.monotonic() - t0 < 15:
        return .3
    print('SEEN', 'on' if on else 'off', 'a source' if on and m.mx.live and ('DAW' in [c[0] for c in m.mx.live.source_choices(None)]) else 'no source', flush=True)
    bpy.ops.wm.quit_blender()
see() if bpy.app.background else bpy.app.timers.register(see, first_interval=.5, persistent=True)
PY
cat > "$W/settings.py" <<'PY'
import sys
import bpy
def walk(x, path, deep=0):
    for p in x.bl_rna.properties:
        v = getattr(x, p.identifier, None)
        if p.type == 'POINTER' and v is not None and deep < 4 and p.identifier != 'rna_type':
            yield from walk(v, path + p.identifier + '.', deep + 1)
        elif p.type not in ('POINTER', 'COLLECTION'):
            yield '%s%s = %r' % (path, p.identifier, list(v) if getattr(p, 'is_array', False) else sorted(v) if isinstance(v, set) else v)
open(sys.argv[-1], 'w').write('\n'.join([*walk(bpy.context.preferences, ''), *('add-on ' + n for n in bpy.context.preferences.addons.keys()), '']))
PY
kept() { in_its_own $1 "$2" --background --python "$W/settings.py" -- "$W/$1-$3.set" > /dev/null 2>&1; }
changed() { local n=$(wc -l < "$W/$1-before.set"); (( n > 250 )) && diff "$W/$1-before.set" "$W/$1-after.set" | grep '^[<>]'; }
kept blender "$BLENDER" before
check "$(put blender "$BLENDER" "$W/chimera_daw.zip")" 0 'it goes into Blender'
check "$(put blender "$BLENDER" "$W/chimera_daw.zip")" 0 'and again over itself, as an update does'
kept blender "$BLENDER" after; check "$(changed blender)" '> add-on bl_ext.user_default.chimera_daw' 'and changes no other setting'
check "$(in_its_own blender "$BLENDER" --background --python "$W/see.py" 2>/dev/null | grep SEEN)" 'SEEN on no source' 'it is on when Blender starts again'
check "$(put none "$BLENDER" "$W/nothing.zip")" 1 'a file that is not there is refused'
check "$(put none "$BLENDER" "$W/see.py")" 1 'and so is one that is something else'
if [[ -n $1 ]]; then
  cp -cR "${1:A}" "$W/MX.app" 2>/dev/null || cp -R "${1:A}" "$W/MX.app"; MX="$W/MX.app/Contents/MacOS/$(plutil -extract CFBundleExecutable raw "$W/MX.app/Contents/Info.plist")"
  mkdir -p "$W/mx/config"; cp "$W"/MX.app/Contents/Resources/*_userpref.blend "$W/mx/config/userpref.blend"; kept mx "$MX" before
  check "$(put mx "$MX" "$W/chimera_daw.zip")" 0 'it goes into ChimeraMX'
  kept mx "$MX" after; check "$(changed mx)" '> add-on bl_ext.user_default.chimera_daw' 'and changes none of its settings'
  in_its_own mx "$MX" --no-window-focus --window-geometry 40 40 900 600 --python "$W/see.py" > "$W/mx-open.txt" 2>&1 & P=$!; for i in {1..60}; do sleep .5; kill -0 $P 2>/dev/null || break; done; kill $P 2>/dev/null
  check "$(grep SEEN "$W/mx-open.txt")" 'SEEN on a source' 'it is on when ChimeraMX starts again, and the DAW is one of its sources'
fi
if (( bad )); then echo "\nSOMETHING FAILED. What was said is in $W"; exit 1; fi
rm -rf "${W:?}"; echo "\nall passed"
