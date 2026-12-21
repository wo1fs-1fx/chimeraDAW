# Runs ChimeraMX's stem splitter (Demucs) and, if asked, its beat tracker (Beat This!) for Chimera DAW, with ChimeraMX's own packages and model weights.
# Nothing is downloaded, and nothing is written anywhere but --out. Chimera DAW starts it; by hand:
#   <python 3.13> -s -B split.py --site DIR [--beats-site DIR] --torch-home DIR --model htdemucs --out DIR [--beats] song.wav      (a 32-bit float or 16/24-bit WAV)
# It says what it is doing as one JSON object a line: {"stage": ...}, and at the end {"done": true, "stems": {"drums": path, ...}, "beats": [...], "downbeats": [...]}
import argparse, json, os, struct, sys, time


def say(**k): print(json.dumps(k), flush=True)


def read_wav(path):
    import numpy as np
    d = open(path, 'rb').read(); assert d[:4] == b'RIFF' and d[8:12] == b'WAVE', 'not a WAV file'; p, fmt, ch, sr, bits = 12, 1, 2, 44100, 16
    while p + 8 <= len(d):
        tag, z = d[p:p + 4], struct.unpack('<I', d[p + 4:p + 8])[0]
        if tag == b'fmt ': fmt, ch, sr, _, _, bits = struct.unpack('<HHIIHH', d[p + 8:p + 24]); fmt = (3 if bits == 32 and z >= 26 and d[p + 32] == 3 else 1) if fmt == 0xFFFE else fmt
        elif tag == b'data':
            raw = d[p + 8:p + 8 + z]
            if fmt == 3: a = np.frombuffer(raw, '<f4').astype(np.float32)
            elif bits == 16: a = np.frombuffer(raw, '<i2').astype(np.float32) / 32768
            elif bits == 24: b = np.frombuffer(raw, np.uint8).reshape(-1, 3).astype(np.int32); a = ((b[:, 0] | (b[:, 1] << 8) | (b[:, 2] << 16)) - ((b[:, 2] & 128) << 17)).astype(np.float32) / 8388608
            else: a = np.frombuffer(raw, '<i4').astype(np.float32) / 2147483648
            a = a[:len(a) // ch * ch].reshape(-1, ch).T; return (a if ch > 1 else np.repeat(a, 2, 0))[:2].copy(), sr
        p += 8 + z + (z & 1)
    raise ValueError('no sound in the file')


def write_wav(path, a, sr):                  # 32-bit float, so that the four of them add up to what went in
    import numpy as np
    raw = np.ascontiguousarray(a.T.astype('<f4')).tobytes(); n = len(raw)
    with open(path + '.part', 'wb') as f: f.write(b'RIFF' + struct.pack('<I', 36 + n) + b'WAVEfmt ' + struct.pack('<IHHIIHH', 16, 3, a.shape[0], sr, sr * a.shape[0] * 4, a.shape[0] * 4, 32) + b'data' + struct.pack('<I', n) + raw)
    os.replace(path + '.part', path)


def with_parent():                           # Chimera DAW holds the other end of our input: when it goes, for whatever reason, so do we
    import threading
    def run():
        try:
            while os.read(0, 4096): pass
        except OSError: pass
        os._exit(3)
    threading.Thread(target=run, daemon=True).start()


def main():
    ap = argparse.ArgumentParser(); ap.add_argument('--with-parent', action='store_true'); ap.add_argument('song'); ap.add_argument('--site', required=True); ap.add_argument('--beats-site', default=''); ap.add_argument('--torch-home', required=True); ap.add_argument('--model', default='htdemucs'); ap.add_argument('--out', required=True); ap.add_argument('--beats', action='store_true'); ap.add_argument('--no-split', action='store_true'); ap.add_argument('--device', default='auto'); a = ap.parse_args()
    if a.with_parent: with_parent()
    for p in (a.site, a.beats_site):
        if p: sys.path.insert(0, p)
    os.environ['TORCH_HOME'] = a.torch_home; os.environ['HF_HUB_OFFLINE'] = '1'; os.environ.setdefault('PYTORCH_ENABLE_MPS_FALLBACK', '1'); os.makedirs(a.out, exist_ok=True)
    have = set(os.listdir(os.path.join(a.torch_home, 'hub', 'checkpoints'))) if os.path.isdir(os.path.join(a.torch_home, 'hub', 'checkpoints')) else set()
    say(stage='load', message='Waking the splitter'); t0 = time.time()
    import numpy as np, torch
    import socket; socket.setdefaulttimeout(1)       # it has everything it needs: anything that wants the network is a mistake, and should fail at once
    wav, sr = read_wav(a.song); dev = a.device if a.device != 'auto' else ('mps' if getattr(torch.backends, 'mps', None) and torch.backends.mps.is_available() else 'cpu'); out = {'done': True, 'stems': {}, 'device': dev, 'seconds': 0}
    if not a.no_split:
        from demucs.pretrained import get_model
        from demucs.apply import apply_model
        import julius                        # demucs.audio would do this, but it wants an MP3 encoder that ChimeraMX never installed
        model = get_model(a.model); model.eval(); x = torch.from_numpy(wav); x = julius.resample_frac(x, sr, model.samplerate) if sr != model.samplerate else x; ref = x.mean(0); mean, std = ref.mean(), ref.std() + 1e-8
        say(stage='split', message='Splitting it into ' + ', '.join(model.sources), seconds=round(x.shape[-1] / model.samplerate, 1))
        def run(d):
            with torch.no_grad(): return apply_model(model, ((x - mean) / std)[None], device=d, split=True, overlap=.25, progress=False)[0].cpu() * std + mean
        try: y = run(dev)
        except Exception as e:
            if dev == 'cpu': raise
            say(stage='split', message='The graphics chip would not do it (%s): on the processor instead' % type(e).__name__); dev = out['device'] = 'cpu'; y = run('cpu')
        say(stage='write', message='Writing the stems')
        for name, s in zip(model.sources, y): p = os.path.join(a.out, name + '.wav'); write_wav(p, s.numpy(), model.samplerate); out['stems'][name] = p
    if a.beats and a.beats_site:
        try:
            say(stage='beats', message='Finding the bar lines'); from beat_this.inference import Audio2Beats
            b, d = Audio2Beats(checkpoint_path='final0', device=dev, dbn=False)(wav.mean(0), sr); out['beats'] = [round(float(v), 4) for v in b]; out['downbeats'] = [round(float(v), 4) for v in d]
        except Exception as e: out['beats_error'] = '%s: %s' % (type(e).__name__, e)
    out['seconds'] = round(time.time() - t0, 1); say(**out)


if __name__ == '__main__':
    try: main()
    except Exception as e: say(done=True, error='%s: %s' % (type(e).__name__, e)); sys.exit(1)
