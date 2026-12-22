#!/bin/zsh
# Builds Chimera DAW.app into dist/ (or wherever you say: ./build.sh /tmp/Test.app). Needs only Xcode's command line tools.
set -e; cd "${0:A:h}"; OBJ="${OBJ:-build}"; APP="${1:-dist/Chimera DAW.app}"; mkdir -p $OBJ "$APP/Contents/MacOS" "$APP/Contents/Resources"
F=(-std=c++20 -O3 -fobjc-arc -ffast-math -fno-finite-math-only -mcpu=apple-m1 -mmacosx-version-min=13.0 -Wall -Wno-unused-variable -Wno-unused-but-set-variable -Wno-misleading-indentation -Wno-deprecated-declarations)
for f in plugins server library clips live maker bounce nodes gear forge link split stems control main; do clang++ $F -c host/$f.mm -o $OBJ/$f.o & done; for j in ${${(v)jobstates##*:*:}%=*}; do wait $j; done
clang++ -mmacosx-version-min=13.0 $OBJ/{plugins,server,library,clips,live,maker,bounce,nodes,gear,forge,link,split,stems,control,main}.o -framework Foundation -framework AppKit -framework WebKit -framework AudioToolbox -framework CoreAudio -framework CoreMIDI -framework Accelerate -framework Security -framework Metal -framework MetalPerformanceShaders -framework MetalPerformanceShadersGraph -o "$APP/Contents/MacOS/Chimera DAW"
rm -rf "$APP/Contents/Resources/web"; cp -R web "$APP/Contents/Resources/web"; cp -R licenses "$APP/Contents/Resources/"; cp host/Info.plist "$APP/Contents/Info.plist"; [[ -f host/icon.icns ]] && cp host/icon.icns "$APP/Contents/Resources/icon.icns"
M="$APP/Contents/Resources/models"; rm -rf "$M" "$APP/Contents/Resources/split.py"; NETS=(models/*.th(N)); if (( $#NETS )); then mkdir -p "$M"; cp -c $NETS "$M/"; else echo "No nets in models/: the app will offer to fetch the one that splits songs. ./tools/models.sh puts them in the app itself"; fi       # what splits a song into its stems
if [[ -d blender/chimera_daw ]]; then       # the add-on for ChimeraMX and Blender travels with the app, as a folder to run from and a zip to install
  K="${APP:A}/Contents/Resources/blender"; rm -rf "$K"; mkdir -p "$K"; rsync -a --exclude __pycache__ --exclude .DS_Store blender/chimera_daw "$K/"; (cd blender/chimera_daw && zip -qr -X "$K/chimera_daw.zip" . -x '*__pycache__*' '*.DS_Store'); fi
codesign --force --sign - "$APP" 2>/dev/null; echo "Built $APP"
