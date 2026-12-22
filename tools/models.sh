#!/bin/zsh
# Fetches the nets that split a song into its stems (Demucs, from Meta's own server) into models/, from where ./build.sh puts them in the app.
#   ./tools/models.sh          the fast one, 84 MB.      ./tools/models.sh all       the six-stem one and the four best ones as well, 476 MB
# Without them the app offers to fetch the one it needs, once, when you drop a song on it.
set -e; cd "${0:A:h}/.."; mkdir -p models; URL="${CHIMERA_DAW_MODELS_URL:-https://dl.fbaipublicfiles.com/demucs/hybrid_transformer/}"
grep -oE '\{"[0-9a-f]{8}-[0-9a-f]{8}\.th", [0-9]+, "[0-9a-f]{64}"\}' host/split.mm | tr -d '{}",' | while read -r F BYTES SHA; do
  [[ $F == 955717e8* || $1 == all ]] || continue
  if [[ -f models/$F ]] && [[ $(shasum -a 256 models/$F | cut -c1-64) == $SHA ]]; then echo "$F is here"; continue; fi
  echo "Fetching $F ($((BYTES / 1000000)) MB)"; curl -fL --progress-bar "$URL$F" -o models/$F.coming; if [[ $(shasum -a 256 models/$F.coming | cut -c1-64) == $SHA ]]; then mv models/$F.coming models/$F; else rm -f models/$F.coming; echo "What came is not what it should be"; exit 1; fi; done
