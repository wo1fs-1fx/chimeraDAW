#!/bin/zsh
# Renders every part of the interface in Blender and packs it into web/art. Takes about six minutes on an Apple silicon Mac.
#   ./art/make.sh [part ...]        needs Blender 5.2 (BLENDER=/path/to/Blender if it isn't in Applications), and Python 3 with Pillow and numpy
set -e; cd "${0:A:h}/.."; B=${BLENDER:-/Applications/Blender.app/Contents/MacOS/Blender}; OUT=${TMPDIR:-/tmp}/chimera-daw-art; mkdir -p $OUT
P=(${@:-module knob keys caps mark floor icon orb:frost orb:thin orb:heat orb:dust orb:static orb:fog orb:ripple orb:strobe orb:warp orb:void})
$B -b --factory-startup -P art/make.py -- $OUT $P | grep "^made"; [[ $# -gt 0 ]] || python3 art/pack.py $OUT web/art
