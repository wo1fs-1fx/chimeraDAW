#!/bin/zsh
# The small pictures in the list of the Visuals page, taken from the app itself: ./art/stills.sh  writes web/art/visuals.webp. Needs Python 3 with Pillow
#   APP="/path/to/Chimera DAW.app" takes another copy, SONG=/a/home begins with the song in that folder instead of the demo (a copy of it: nothing is written there)
# It opens the window without sound in a throwaway folder and in the red look, in which the light of every visual is what it was drawn in: the page gives the pictures the colour that is on (web/js/stills.js)
set -e; cd "${0:A:h}/.."; BIN="${APP:-dist/Chimera DAW.app}/Contents/MacOS/Chimera DAW"; T=$(mktemp -d "${TMPDIR:-/tmp}/stills.XXXXXX"); H=$T/home; ARGS=(--fresh); mkdir $H; if [[ -n $SONG ]]; then cp -cR $SONG/ $H/; ARGS=(); fi          # the folder is left where it is: the Mac empties that place by itself
env CHIMERA_DAW_LOOK=red CHIMERA_DAW_SIZE=1500x940 CHIMERA_DAW_HOME=$H CHIMERA_DAW_UITEST=$PWD/art/stills.js CHIMERA_DAW_SHOT=$T/sheet.png "$BIN" --null-audio --no-plugins $ARGS 2>/dev/null | grep -v '^http' || true
python3 - $T/sheet.png web/art/visuals.webp <<'PY'
import re, sys; from PIL import Image
src = open('web/js/stills.js').read(); n = len(re.findall(r"'[a-z]+'", re.search(r"ORDER = \[(.*?)\]", src).group(1))); im = Image.open(sys.argv[1]).convert('RGB'); k = im.width / 1500; rows = -(-n // 6)
im = im.crop((0, 0, round(1440 * k), round(135 * rows * k))).resize((1152, 108 * rows), Image.LANCZOS)
for i in range(n):          # one that is only a few thin lines is made brighter: this small it would be a black hole in the list
    at = (i % 6 * 192, i // 6 * 108); c = im.crop((*at, at[0] + 192, at[1] + 108)); top = sorted(max(p) for p in c.getdata())[int(192 * 108 * .985)]; f = min(2.4, 200 / max(1, top))
    if f > 1.05: im.paste(c.point([min(255, round(v * f)) for v in range(256)] * 3), at)
im.save(sys.argv[2], quality=82, method=6); print(f'{n} pictures, {rows} rows')
PY
