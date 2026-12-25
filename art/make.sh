#!/bin/zsh
# Renders every part of the interface in Blender and packs it into web/art. Takes about half an hour on an Apple silicon Mac.
#   ./art/make.sh                   needs Blender 5.2 (BLENDER=/path/to/Blender if it isn't in Applications), and Python 3 with Pillow, numpy and fontTools
#   ./art/make.sh thermo floor      renders only these parts and stops there: pack them with  python3 art/pack.py "${TMPDIR:-/tmp}/chimera-daw-art" web/art works floor
#                                   (pack.py takes the groups named at its end, not the parts: works is all six of works.py)
# iron.py makes the plates, frames, gauge, meters, knobs and keys (out of rust.py, what things are made of, and gothic.py, the ironwork), make.py the mark,
# the wall of the board, the orbs and the icon, works.py what moves beside the board (valves, reel, lever, scope, key wheel, thermometer), flesh.py the
# mouth, the jars and the organs of the Remix page, deck.py the turntable, beasts.py the sculptures and knobs of the devices, beasts2.py those of the six later ones, beasts3.py with the folder third/ the creatures of the instruments, type.py the typefaces.
# heads/ has the heads of the remixes and the chrome of the DJ page: shop.py is what they are made of and the light they stand in, human.py and wild.py are what a head is put together from,
# faces.py is who they are, pieces.py is the chrome, photo.py takes their pictures, and live.py makes them light enough to be drawn live.
# irons.py has the hardware of the new pages: pads and their grid, tuner, monitor, columns of light, valves, lit keys, the big fader, side plates, dirty screens, the snake, hoses.
set -e; cd "${0:A:h}/.."; B=${BLENDER:-/Applications/Blender.app/Contents/MacOS/Blender}; OUT=${TMPDIR:-/tmp}/chimera-daw-art; mkdir -p $OUT
IRON=(steel bone plate thorns vines boss skull_ gring dial vu vuface speaker cone altar knob bigknob caps keys frames_ bits spikes grips neon module name); WORKS=(valve reel lever scope wheel thermo); FLESH=(mouth jar heart guts tongue brain hand ribs eye pipe goo rkey xcap crt); DECK=(base saw record label arm turret claw face); REST=(mark floor icon orb:frost orb:thin orb:heat orb:dust orb:static orb:fog orb:ripple orb:strobe orb:warp orb:void orb:screw orb:tape orb:pump orb:half orb:roll orb:spin); P=($@)
BANK=(caps bank rod)          # the Board's keyboard (art/bank.py), all three with  ./art/make.sh bank
IRONS=(pad grid fader slot_ column block tuner needle valve monitor monitor_glass monitor_bits monitor_frost side dirty grime serpent serpent_small hose wire)          # the hardware of the new pages (art/irons.py), packed by the group irons
[[ $# -gt 0 ]] || python3 art/type.py web/fonts
M=(${IRON:*P}); W=(${WORKS:*P}); R=(${P:|IRON}); R=(${R:|WORKS}); F=(${FLESH:*P}); R=(${R:|FLESH}); K=(${DECK:*P}); R=(${R:|DECK}); R=(${R:#beasts}); R=(${R:#beasts2}); R=(${R:#beasts3}); R=(${R:#heads}); R=(${R:#chrome}); R=(${R:#live}); R=(${R:#bank}); [[ $# -gt 0 ]] || { M=($IRON); W=($WORKS); F=($FLESH); K=($DECK); R=($REST); }
H=(${IRONS:*P}); R=(${R:|IRONS}); [[ $# -gt 0 ]] || H=($IRONS)
[[ ${#M} -eq 0 ]] || $B -b --factory-startup -P art/iron.py -- $OUT $M | grep "^made"
[[ ${#W} -eq 0 ]] || $B -b --factory-startup -P art/works.py -- $OUT $W | grep "^made"
[[ ${#F} -eq 0 ]] || $B -b --factory-startup -P art/flesh.py -- $OUT $F | grep "^made"
[[ ${#K} -eq 0 ]] || $B -b --factory-startup -P art/deck.py -- $OUT $K | grep "^made"
[[ ${#H} -eq 0 ]] || $B -b --factory-startup -P art/irons.py -- $OUT $H | grep "^made"
[[ $# -gt 0 && -z ${P[(r)bank]} ]] || $B -b --factory-startup -P art/bank.py -- $OUT $BANK | grep "^made"
[[ ${#R} -eq 0 ]] || $B -b --factory-startup -P art/make.py -- $OUT $R | grep "^made"
[[ $# -gt 0 && -z ${P[(r)beasts]} ]] || $B -b --factory-startup -P art/beasts.py -- web/art/gear.bin
[[ $# -gt 0 && -z ${P[(r)beasts2]} ]] || $B -b --factory-startup -P art/beasts2.py -- web/art/gear2.bin
[[ $# -gt 0 && -z ${P[(r)beasts3]} ]] || $B -b --factory-startup -t 3 -P art/beasts3.py -- web/art/gear3.bin
[[ $# -gt 0 && -z ${P[(r)heads]} ]] || $B -b --factory-startup -P art/heads/photo.py -- $OUT/heads 560 memento wolf machine lion oni mask cyclops janus bat hornet cobra king screamer ram lamprey raven jester kraken doctor minotaur helm | grep "^DONE"
# the chrome of the DJ page. name=piece, @ turned by so many degrees, - without these parts, + only these, ! where they stood in the whole piece
[[ $# -gt 0 && -z ${P[(r)chrome]} ]] || $B -b --factory-startup -P art/heads/photo.py -- $OUT/chrome 900 ring=bezel frame=thornframe-Glass,Wave coffin=fader-Rail,Light rail=spine@90 claw heart cage dagger key chain star talon drip gate sigil 'seat=knob+Seat,Light!' 'lid=knob+Knob,Dish,Pointer,Skull,Jaw!' 'nails=knob+Fingers,Nails!' grille valve tribal 'lids=watcher+Lids,Lashes!' 'eye=watcher+Eye!' | grep "^DONE"
[[ $# -gt 0 && -z ${P[(r)live]} ]] || $B -b --factory-startup -P art/heads/live.py -- web/art/heads.bin | grep "^wrote"
[[ $# -gt 0 ]] || python3 art/pack.py $OUT web/art
