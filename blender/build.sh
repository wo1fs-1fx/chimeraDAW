#!/bin/zsh
# Packs the add-on:  ./build.sh FOLDER     makes FOLDER/chimera_daw-1.0.0.zip
# BLENDER=/path/to/Blender ./build.sh FOLDER     with another Blender than the one in Applications
set -e
HERE="${0:A:h}"; OUT="${1:?Say where the zip should go: ./build.sh FOLDER}"; BLENDER="${BLENDER:-/Applications/Blender.app/Contents/MacOS/Blender}"
mkdir -p "$OUT"; OUT="${OUT:A}"
OWN=$(mktemp -d "${TMPDIR:-/tmp}/chimera-daw-pack.XXXXXX"); trap 'rm -rf "$OWN"' EXIT; mkdir -p "$OWN"/{config,scripts,datafiles,extensions}         # its own settings folder, so yours is neither read nor written
export BLENDER_USER_RESOURCES="$OWN" BLENDER_USER_CONFIG="$OWN/config" BLENDER_USER_SCRIPTS="$OWN/scripts" BLENDER_USER_DATAFILES="$OWN/datafiles" BLENDER_USER_EXTENSIONS="$OWN/extensions"
"$BLENDER" --factory-startup --command extension build --source-dir "$HERE/chimera_daw" --output-dir "$OUT"
