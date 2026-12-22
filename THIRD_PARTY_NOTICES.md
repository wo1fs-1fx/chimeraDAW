# Third-party notices

| What | Where | License |
|---|---|---|
| Archivo, by the Archivo Project Authors | `web/fonts/archivo-var.woff` | SIL Open Font License 1.1, [licenses/ARCHIVO-OFL.txt](licenses/ARCHIVO-OFL.txt) |
| IBM Plex Mono, by IBM Corp. | `web/fonts/IBMPlexMono-*.ttf` | SIL Open Font License 1.1, [licenses/IBM-PLEX-OFL.txt](licenses/IBM-PLEX-OFL.txt) |
| Parts ported from Sentinel's public workspace, by OOD Labs: the sequencer's step rules, the patch bay's depth rule, section hand-offs, and the rules behind the knobs, meters and colors | `engine/seq.h`, `engine/heads.h`, `engine/song.h`, `web/js/net.js`, `web/js/kit.js` | MIT, [licenses/SENTINEL-WORKSPACE-MIT.txt](licenses/SENTINEL-WORKSPACE-MIT.txt) |
| The stem splitter: Hybrid Transformer Demucs, by Alexandre Défossez, Simon Rouard and Francisco Massa at Meta, written again for Apple's graphics chips. Meta's trained nets (`htdemucs`, `htdemucs_6s`, `htdemucs_ft`) are not in this repository: `tools/models.sh` puts them into the app when you build it, or the app fetches the one it needs from Meta's server when you say so | `host/split.mm`, `models/` | MIT, [licenses/DEMUCS.txt](licenses/DEMUCS.txt) |
| Parts ported from ChimeraMX (Mixxer): effects, LFO shapes, reverb, dynamics, analysis | `engine/dsp.h`, `engine/heads.h`, `host/control.mm` | GPL-3.0-or-later, [LICENSE](LICENSE) |

The app uses only what comes with macOS beyond that. Audio Units such as Serum are not part of it.
