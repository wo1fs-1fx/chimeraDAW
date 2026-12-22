# What Meta's own Demucs (PyTorch) makes of a made-up piece of sound, a few numbers out of every stem: tests/split.txt, which tests/split.mm holds our splitter to.
#   python3 splitref.py FOLDER_WITH_DEMUCS FOLDER_WITH_WEIGHTS OUT.txt [cpu|mps]        only needed again if the made-up sound changes
import sys; sys.path.insert(0, sys.argv[1])
import math, os, numpy as np, torch
from demucs.states import load_model
from demucs.apply import apply_model
RATE, N = 44100, 44100 * 11
def made():      # a kick, a snare of noise, a bass and something like a voice, 174 to the minute, half a sample late, so that nothing begins right on one. The same few lines are in split.mm
    x = np.zeros((2, N)); seed = 1; beat = 60 / 174; noise = np.zeros(N)
    for i in range(N): seed = (seed * 1103515245 + 12345) & 0x7fffffff; noise[i] = seed / 0x40000000 - 1
    t = (np.arange(N) + .5) / RATE; b = t / beat; k = np.where(b % 4 < 2.5, b % 4, b % 4 - 2.5) * beat; s = (b % 2 - 1) * beat
    kick = np.sin(2 * math.pi * (45 * k + 6 * (1 - np.exp(-k * 30)))) * np.exp(-k * 14); snare = np.where(s >= 0, noise * np.exp(-np.maximum(s, 0) * 22), 0); f = 43.65 * np.where(b % 16 < 8, 1, 1.189207); ph = np.cumsum(f) / RATE
    bass = np.tanh(3 * np.sin(2 * math.pi * ph) + np.sin(4 * math.pi * ph) * np.sin(2 * math.pi * b / 2)); v = 220 * 2 ** (np.floor(b / 4) % 3 / 12) * (1 + .012 * np.sin(2 * math.pi * 5.5 * t)); pv = np.cumsum(v) / RATE; voice = sum(np.sin(2 * math.pi * h * pv) * math.exp(-((h * 220 - 700) / 500) ** 2) for h in range(1, 13)) * np.where(b % 8 < 5, 1, 0)
    x[0] = .5 * kick + .22 * snare + .2 * bass + .16 * voice; x[1] = .5 * kick + .25 * snare + .2 * bass + .11 * voice; return x.astype('<f4')
if __name__ == '__main__':
    dev = sys.argv[4] if len(sys.argv) > 4 else 'cpu'; x = torch.from_numpy(made().copy()); ref = x.mean(0); mean, std = ref.mean(), ref.std() + 1e-8; at = [(i * 7919 * 13 + 101) % N for i in range(96)]; lines = [f'# {N} samples of the made-up sound, 96 of every channel of every stem, from the original (Demucs, PyTorch)']
    for kind, files in (('htdemucs', ['955717e8-8726e21a.th']), ('htdemucs_6s', ['5c90dfd2-34c22ccb.th']), ('htdemucs_ft', ['f7e0c4bc-ba3fe64a.th', 'd12395a8-e57c48e6.th', '92cfc3b6-ef3bcb9c.th', '04573f0d-f3cf25b2.th'])):
        outs = []
        for f in files:
            m = load_model(torch.load(os.path.join(sys.argv[2], f), map_location='cpu', weights_only=False)); m.eval()
            with torch.no_grad(): outs.append((apply_model(m, ((x - mean) / std)[None], device=dev, shifts=0, split=True, overlap=.25, progress=False)[0].cpu() * std + mean).numpy())
        for i, s in enumerate(m.sources):
            y = outs[i if len(outs) > 1 else 0][i]
            for c in range(2): lines.append(f'{kind} {s} {c} {float(np.sqrt((y[c].astype(float) ** 2).mean())):.7g} ' + ' '.join(f'{float(y[c][a]):.6g}' for a in at))
        print(kind, 'done', [round(20 * math.log10(float(np.sqrt((outs[i if len(outs) > 1 else 0][i].astype(float) ** 2).mean()))), 1) for i in range(len(m.sources))], m.sources)
    open(sys.argv[3], 'w').write('\n'.join(lines) + '\n')
