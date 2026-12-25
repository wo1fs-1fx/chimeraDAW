#!/bin/zsh
# Does build.sh get to its end in a fresh clone, where nobody has fetched the nets yet, and does it put them in once they are there? With a compiler that only pretends, so that it takes no time. ./tests/build.sh
R="${0:A:h:h}"; T=$(mktemp -d); trap 'rm -rf $T' EXIT; mkdir -p $T/bin $T/src/web $T/src/host; cp -R $R/build.sh $R/licenses $R/blender $R/docs $T/src/; cp $R/host/{Info.plist,icon.icns,red.icns} $T/src/host/
for P in clang++ codesign; do print -r -- '#!/bin/zsh
print -r -- "${0:t} $*" >> "$SAID"; while (( $# )); do [[ $1 == -o ]] && : > "$2"; shift; done' > $T/bin/$P; chmod +x $T/bin/$P; done
export SAID=$T/said.txt PATH=$T/bin:$PATH; A=$T/A.app; IN=$A/Contents/Resources; cd $T/src
check() { if eval "$2"; then echo "pass  build: $1"; else echo "FAIL  build: $1  ($(tail -1 $T/out.txt))"; fi; }
./build.sh $A > $T/out.txt 2>&1; X=$?
check "a fresh clone, without any nets, builds to its end" '(( X == 0 )) && grep -q "^Built" $T/out.txt'
check "and says how to get them" 'grep -q "tools/models.sh" $T/out.txt && [[ ! -e $IN/models ]]'
check "with the add-on for Blender in it, and signed" '[[ -s $IN/blender/chimera_daw.zip ]] && grep -q "^codesign.*A.app" $SAID'
check "the manual is in it, with every picture it shows and no other" '[[ -s $IN/manual/MANUAL.md && $(ls $IN/manual/images | sort) == $(grep -oE "images/[A-Za-z0-9_-]+[.](webp|png|jpg)" $R/docs/MANUAL.md | cut -d/ -f2 | sort -u) ]]'
mkdir models; echo one > models/a.th; echo two > models/b.th; ./build.sh $A > $T/out.txt 2>&1; X=$?
check "nets that are there go into the app" '(( X == 0 )) && [[ $(cat $IN/models/*.th) == $(print "one\ntwo") ]]'
rm models/a.th; ./build.sh $A > $T/out.txt 2>&1; X=$?
check "and one that is gone goes out of it" '(( X == 0 )) && [[ ! -e $IN/models/a.th && -e $IN/models/b.th ]]'
