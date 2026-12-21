# A stand-in for tools/split.py, for tests/splitfake.mjs: it takes the same arguments and says the same kind of things, and "splits" a song into four tones,
# so that what Chimera DAW does around the splitter can be tried without 1.2 GB of models. The tone says whose stems are playing: 440 Hz and up for the
# model htdemucs, 880 Hz and up for htdemucs_6s. The file named by FAKE_SPLIT_HOW says how it goes: "many" says sixty things on the way, "fail" writes
# its stems and then gives up, "slow" takes half a minute. Its process id is written beside --out, so the test can see whether it is still there.
import argparse, json, math, os, struct, sys, threading, time


def say(**k): print(json.dumps(k), flush=True)


def with_parent():                           # as in tools/split.py: the app holds the other end of our input, and when it goes, so do we
    def run():
        try:
            while os.read(0, 4096): pass
        except OSError: pass
        os._exit(3)
    threading.Thread(target=run, daemon=True).start()


ap = argparse.ArgumentParser(); ap.add_argument('--with-parent', action='store_true'); ap.add_argument('song'); ap.add_argument('--site'); ap.add_argument('--beats-site', default=''); ap.add_argument('--torch-home')
ap.add_argument('--model', default='htdemucs'); ap.add_argument('--out'); ap.add_argument('--beats', action='store_true'); ap.add_argument('--no-split', action='store_true'); a = ap.parse_args()
if a.with_parent: with_parent()
how = open(os.environ['FAKE_SPLIT_HOW']).read().strip() if os.path.exists(os.environ.get('FAKE_SPLIT_HOW', '')) else ''
os.makedirs(a.out, exist_ok=True); open(os.path.join(os.path.dirname(a.out), 'fake.pid'), 'w').write(str(os.getpid())); say(stage='load', message='Waking the splitter')
d = open(a.song, 'rb').read(); n = (len(d) - 44) // 8; sr = struct.unpack('<I', d[24:28])[0]
if how == 'slow': time.sleep(30)
if how == 'many':
    for i in range(60): say(stage='split', message='Splitting it into drums, bass, other, vocals: %d%%' % (i * 100 // 60)); time.sleep(.01)
say(stage='write', message='Writing the stems'); f0 = 440 if a.model == 'htdemucs' else 880; out = {'done': True, 'stems': {}, 'device': 'cpu', 'seconds': 1}
for k, name in enumerate(['drums', 'bass', 'other', 'vocals']):
    raw = b''.join(struct.pack('<ff', v, v) for v in (0.2 * math.sin(2 * math.pi * f0 * (k + 1) * i / sr) for i in range(n))); p = os.path.join(a.out, name + '.wav')
    open(p, 'wb').write(b'RIFF' + struct.pack('<I', 36 + len(raw)) + b'WAVEfmt ' + struct.pack('<IHHIIHH', 16, 3, 2, sr, sr * 8, 8, 32) + b'data' + struct.pack('<I', len(raw)) + raw); out['stems'][name] = p
if how == 'fail': say(done=True, error='the MPS backend ran out of memory'); sys.exit(1)
say(**out)
