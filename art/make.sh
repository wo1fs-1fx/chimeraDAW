#!/bin/zsh
# Renders every part of the interface in Blender and packs it into web/art. Takes about twelve minutes on an Apple silicon Mac.
#   ./art/make.sh [part ...]        needs Blender 5.2 (BLENDER=/path/to/Blender if it isn't in Applications), and Python 3 with Pillow, numpy and fontTools
# chrome.py makes the metal, make.py the mark, the floor of the board and the orbs, beasts.py the sculptures and knobs of the devices, type.py the typefaces.
set -e; cd "${0:A:h}/.."; B=${BLENDER:-/Applications/Blender.app/Contents/MacOS/Blender}; OUT=${TMPDIR:-/tmp}/chimera-daw-art; mkdir -p $OUT
METAL=(hull plate key bezel tube bits knob cap module name); REST=(mark floor icon orb:frost orb:thin orb:heat orb:dust orb:static orb:fog orb:ripple orb:strobe orb:warp orb:void); P=($@)
[[ $# -gt 0 ]] || python3 art/type.py web/fonts
M=(${METAL:*P}); R=(${P:|METAL}); R=(${R:#beasts}); [[ $# -gt 0 ]] || { M=($METAL); R=($REST); }
[[ ${#M} -eq 0 ]] || $B -b --factory-startup -P art/chrome.py -- $OUT $M | grep "^made"
[[ ${#R} -eq 0 ]] || $B -b --factory-startup -P art/make.py -- $OUT $R | grep "^made"
[[ $# -gt 0 && -z ${P[(r)beasts]} ]] || $B -b --factory-startup -P art/beasts.py -- web/art/gear.bin
[[ $# -gt 0 ]] || python3 art/pack.py $OUT web/art
