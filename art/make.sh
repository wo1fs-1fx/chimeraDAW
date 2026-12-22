#!/bin/zsh
# Renders every part of the interface in Blender and packs it into web/art. Takes about a quarter of an hour on an Apple silicon Mac.
#   ./art/make.sh                   needs Blender 5.2 (BLENDER=/path/to/Blender if it isn't in Applications), and Python 3 with Pillow, numpy and fontTools
#   ./art/make.sh thermo floor      renders only these parts and stops there: pack them with  python3 art/pack.py "${TMPDIR:-/tmp}/chimera-daw-art" web/art works floor
#                                   (pack.py takes the groups named at its end, not the parts: works is all six of works.py)
# iron.py makes the plates, frames, gauge, meters, knobs and keys (out of rust.py, what things are made of, and gothic.py, the ironwork), make.py the mark,
# the wall of the board, the orbs and the icon, works.py what moves beside the board (valves, reel, lever, scope, key wheel, thermometer), flesh.py the
# mouth, the jars and the organs of the Remix page, deck.py the turntable, beasts.py the sculptures and knobs of the devices, type.py the typefaces.
set -e; cd "${0:A:h}/.."; B=${BLENDER:-/Applications/Blender.app/Contents/MacOS/Blender}; OUT=${TMPDIR:-/tmp}/chimera-daw-art; mkdir -p $OUT
IRON=(steel bone plate thorns vines boss skull_ gring dial vu vuface speaker cone altar knob bigknob caps keys frames_ bits spikes grips neon module name); WORKS=(valve reel lever scope wheel thermo); FLESH=(mouth jar heart guts tongue brain hand ribs eye pipe goo rkey xcap crt); DECK=(base saw record label arm turret claw face); REST=(mark floor icon orb:frost orb:thin orb:heat orb:dust orb:static orb:fog orb:ripple orb:strobe orb:warp orb:void orb:screw orb:tape orb:pump orb:half orb:roll orb:spin); P=($@)
BANK=(caps bank rod)
[[ $# -gt 0 ]] || python3 art/type.py web/fonts
M=(${IRON:*P}); W=(${WORKS:*P}); R=(${P:|IRON}); R=(${R:|WORKS}); F=(${FLESH:*P}); R=(${R:|FLESH}); K=(${DECK:*P}); R=(${R:|DECK}); R=(${R:#beasts}); [[ $# -gt 0 ]] || { M=($IRON); W=($WORKS); F=($FLESH); K=($DECK); R=($REST); }
[[ ${#M} -eq 0 ]] || $B -b --factory-startup -P art/iron.py -- $OUT $M | grep "^made"
[[ ${#W} -eq 0 ]] || $B -b --factory-startup -P art/works.py -- $OUT $W | grep "^made"
[[ ${#F} -eq 0 ]] || $B -b --factory-startup -P art/flesh.py -- $OUT $F | grep "^made"
[[ ${#K} -eq 0 ]] || $B -b --factory-startup -P art/deck.py -- $OUT $K | grep "^made"
[[ ${#R} -eq 0 ]] || $B -b --factory-startup -P art/make.py -- $OUT $R | grep "^made"
[[ $# -gt 0 && -z ${P[(r)beasts]} ]] || $B -b --factory-startup -P art/beasts.py -- web/art/gear.bin
[[ $# -gt 0 ]] || python3 art/pack.py $OUT web/art
