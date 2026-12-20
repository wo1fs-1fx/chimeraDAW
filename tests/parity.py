"""Compares the live C++ port with Mixxer's own engine (src/mixxer/engine). Reads Mixxer, never writes to it."""
import math, os, subprocess, sys, types
import numpy as np
root = os.environ.get('MIXXER', os.path.expanduser('~/Desktop/Mixxer')) + '/src/mixxer/engine'
pkg = types.ModuleType('mx'); pkg.__path__ = [root]; sys.modules['mx'] = pkg
from mx import fxdefs, fxdsp  # noqa: E402
got = {}
for ln in subprocess.run([sys.argv[1]], capture_output=True, text=True, check=True).stdout.splitlines():
    p = ln.split(); got[p[0]] = np.array([float(x) for x in p[1:]])
bad = 0


def check(name, want, tol, unit='', key=None):
    global bad
    w = np.asarray(want, float).ravel(); g = got[key or name]; e = float(np.max(np.abs(w - g))) if len(w) == len(g) else float('inf')
    ok = e <= tol; bad += not ok
    print('%s  mixxer parity: %-34s largest difference %.3g%s (limit %g)' % ('pass' if ok else 'FAIL', name, e, unit, tol))


SR = 48000
SH = ['SINE', 'TRI', 'SAWUP', 'SAWDN', 'SQUARE', 'RANDOM']; WS = ['TUBE', 'HARD', 'FUZZ', 'FOLD', 'RECT', 'TAPE']
check('rates', [fxdefs.beats_of(r[0]) for r in fxdefs.RATES], 1e-6, ' beats')
ph = np.arange(200) * .0371 + .003
for i, s in enumerate(SH): check('LFO ' + s.lower(), fxdsp.lfo(ph, s, 1), 2e-5, key='lfo%d' % i)
u = np.arange(-60, 61) / 60.0
for i, s in enumerate(WS):
    for b in (0, 1): check('distortion %s%s' % (s.lower(), ', biased' if b else ''), fxdsp.shaper(s, 10 ** (18 / 20), b * .2)(u), 2e-3, key='shape%d%s' % (i, 'b' if b else ''))
for i, k in enumerate(['lp', 'hp', 'bp', 'notch', 'bell', 'ls', 'hs']):
    w = []
    for f in (60., 900., 9000.):
        b, a = fxdsp.biquad(k, f, SR, .9, 5); w += [b[0] / a[0], b[1] / a[0], b[2] / a[0], a[1] / a[0], a[2] / a[0]]
    check('EQ band ' + k, w, 2e-6, key='biquad%d' % i)
check('compressor curve', fxdsp.gain_computer(np.arange(-60, 1.0), -18, 4, 6), 1e-4, ' dB', 'comp')
t = np.arange(100) / 100.0
check('sidechain pump', (1 - np.clip(t / .6, 0, 1)) ** 1.8, 1e-5, key='pump')
for i, s in enumerate(['SINE', 'TRI', 'SQUARE', 'SAWDN']): check('tremolo ' + s.lower(), fxdsp._lfo01(s, np.arange(100) * .0371 + .003, .25), 2e-4, key='trem%d' % i)
check('trance gate patterns', list(fxdefs.TRANCE_PATTERNS.values()), 0, key='gates')
fr = np.array([100., 300., 600., 800., 1000., 1600., 3200.])
for i, m in enumerate(['LP24', 'LP12', 'HP24', 'HP12', 'BP', 'NOTCH']):
    w = 20 * np.log10(np.abs(fxdsp.filter_resp(m, [800.], .5, fr)[0]) + 1e-9)
    if m == 'NOTCH': w[3] = got['filter%d' % i][3] = 0    # minus infinity on paper
    # Mixxer draws the curve on paper; a live filter has to fold the top octaves into the sample rate, so two octaves past
    # the cutoff (already 24 to 48 dB down) it falls up to half a decibel faster
    check('AutoFilter ' + m, w, .5, ' dB', 'filter%d' % i)
x = (.8 * np.sin(2 * np.pi * 997 * np.arange(2000) / SR)).astype(np.float32)[:, None]
y = fxdsp.oversample2(fxdsp.shaper('TUBE', 8, 0), np.repeat(x, 2, 1))[:, 0]
got['over'] = got['over'][23 + 200:1900]; check('oversampled drive', y[200:1900 - 23], 2e-3, key='over')
imp = np.zeros((int(SR * 1.5), 2), np.float32); imp[0, 0] = 1
w = fxdsp.delay_network(imp, SR, .1293103, .1724138, .5, .7, 220, 4800); e = np.array([(w[int(i * SR * .025):int((i + 1) * SR * .025)] ** 2).sum() for i in range(60)])
hit = e > e.max() * 1e-4; got['delay'] = 10 * np.log10(got['delay'][hit]); check('stereo delay, %d echoes' % hit.sum(), 10 * np.log10(e[hit]), .4, ' dB', 'delay')


def t60(h, fc):
    n = len(h); b, a = fxdsp.biquad('bp', fc, SR, 1.5); f = np.fft.rfftfreq(n, 1 / SR); H = fxdsp.biquad_resp((b, a), f, SR) ** 2
    y = np.fft.irfft(np.fft.rfft(h) * H, n); en = 10 * np.log10((y[:n // 2400 * 2400].reshape(-1, 2400) ** 2).sum(1) + 1e-30); i0 = i1 = 2
    while i1 + 1 < len(en) and en[i1] > en[i0] - 22: i1 += 1
    return -60 / (np.polyfit(np.arange(i0, i1 + 1), en[i0:i1 + 1], 1)[0] / .05)


for i, r in enumerate(['ROOM', 'PLATE', 'HALL', 'CHAMBER', 'CATHEDRAL', 'AMBIENCE']):
    ir = fxdsp.reverb_ir(SR, r, 2.2, .6, .5, 120, 9000, 1, 0); g = got['space%d' % i]; w = [(ir ** 2).sum() / 2] + [t60(ir[:, 0], f) for f in (400, 1800, 6000)]
    got['s'] = np.array([10 * math.log10(g[0] / w[0])] + [100 * (a / b - 1) for a, b in zip(g[1:], w[1:])]); check('space %s (level dB, decay %%)' % r.lower(), [0, 0, 0, 0], 15, key='s')
sys.exit(1 if bad else 0)
