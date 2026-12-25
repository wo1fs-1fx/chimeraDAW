# From strokes that are known (tools/siftears.mm) to the numbers in engine/siftears.h: 32 questions, and what each answer says about a kick, a snare, a hat and anything else. Run by tools/siftears.sh.   siftears.py OUT.h FILE.bin…
import sys, re, numpy as np
np.seterr(all='ignore'); N, H = 53, 32; D = np.concatenate([np.fromfile(f, dtype=np.float32).reshape(-1, 8 + N) for f in sys.argv[2:]]); song, cut, st, part, X = D[:, 0].astype(int), D[:, 1] > 0, D[:, 3].astype(int), D[:, 4:8], D[:, 8:]
struck = np.stack([(st >> k) & 1 for k in range(4)], 1) == 1; Y = (struck & (part > .3)).astype(np.float32); W = np.ones_like(Y); W[struck & (part <= .3)] = 0; W[~struck & (part > .3)] = .3          # one that nobody can hear counts for nothing, and one that rings on there for little
away = (song // 4) % 5 == 0; mu, sd = X.mean(0), X.std(0) + 1e-3; Z = ((X - mu) / sd).astype(np.float32)
def learn(on, seed, rounds):
    r = np.random.default_rng(seed); P = [r.normal(0, .6 / np.sqrt(N), (N, H)).astype(np.float32), np.zeros(H, np.float32), r.normal(0, .3, (H, 4)).astype(np.float32), np.zeros(4, np.float32)]; m, v, I = [np.zeros_like(p) for p in P], [np.zeros_like(p) for p in P], np.where(on)[0]
    for t in range(1, rounds + 1):
        i = r.choice(I, 2048); x = Z[i]; h = np.tanh(x @ P[0] + P[1]); p = 1 / (1 + np.exp(-np.clip(h @ P[2] + P[3], -30, 30))); g = W[i] * (p - Y[i]) / len(i); q = (g @ P[2].T) * (1 - h * h); lr = .01 * min(1, 3 * (1 - t / rounds) + .02)
        for j, G in enumerate((x.T @ q + 1e-3 * P[0], q.sum(0), h.T @ g + 1e-3 * P[2], g.sum(0))): m[j] = .9 * m[j] + .1 * G; v[j] = .999 * v[j] + .001 * G * G; P[j] -= lr * (m[j] / (1 - .9 ** t)) / (np.sqrt(v[j] / (1 - .999 ** t)) + 1e-8)
    return P
best = None
for seed in range(4):          # which beginning knows most about songs it has never heard. Then it learns from all of them
    P = learn(~away, seed, 6000); s = np.tanh(Z @ P[0] + P[1]) @ P[2] + P[3]; all4 = 0; said = []
    for k in range(4): on = away & (W[:, k] >= 1); a, p = Y[on, k] > 0, s[on, k] > 0; f = 2 * (p & a).sum() / max(1, p.sum() + a.sum()); all4 += f; said.append(f'{f:.3f}')
    print(f'{len(X)} strokes, beginning {seed}: kick, snare, hats, rest', ' '.join(said))
    if best is None or all4 > best[0]: best = (all4, seed)
P = learn(np.ones(len(X), bool), best[1], 10000); a, b = P[0] / sd[:, None], P[1] - (mu[:, None] * P[0] / sd[:, None]).sum(0)
def num(x): s = f'{x:.4f}'.rstrip('0').rstrip('.').replace('-0.', '-.'); s = s[1:] if s.startswith('0.') else s; return ('0' if s in ('', '-', '-0') else s) + ('f' if '.' in s else '')
def rows(l): return ',\n'.join('  {' + ', '.join(num(x) for x in r) + '}' for r in l) + '};'
old = open(sys.argv[1]).read(); parts = re.split(r'(?<== \{\n).*?\};', old, flags=re.S); assert len(parts) == 3, 'the header looks another way than this knows it'
open(sys.argv[1], 'w').write(parts[0] + rows([np.r_[a[:, h], b[h]] for h in range(H)]) + parts[1] + rows([np.r_[P[2][:, k], P[3][k]] for k in range(4)]) + parts[2])
