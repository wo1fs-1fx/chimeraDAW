"""A kit as Chimera DAW writes it, made from sums anybody can check: a kick on every beat, a snare on two and four, a bass that
is there every other bar. 120 BPM, four bars of build, eight of drop, four calm. `write(folder, **changes)`."""
import json
import math
import os
import struct

BPM, FPS, BARS = 120.0, 60, (4, 8, 4)
SECONDS = sum(BARS) * 4 * 60 / BPM                         # 32
N = int(SECONDS * FPS)
BEAT = 60 / BPM


def wav(path, sound, seconds=SECONDS, rate=48000):
    """24 bits, stereo. sound(t) -> -1..1, worked out at 1 kHz and held, so it is quick to make."""
    n = int(seconds * 1000)
    data = b''.join(struct.pack('<i', int(max(-1, min(1, sound(i / 1000))) * 8388607))[:3] * 2 * (rate // 1000) for i in range(n))
    with open(path, 'wb') as f:
        f.write(b'RIFF' + struct.pack('<I', 36 + len(data)) + b'WAVEfmt ' + struct.pack('<IHHIIHH', 16, 1, 2, rate, rate * 6, 6, 24) + b'data' + struct.pack('<I', len(data)) + data)


def hit(t, every, first, fall):
    """The envelope of a hit at `first` and then every so many beats, as the DAW's: full on the picture it falls in."""
    k = math.floor((t - first * BEAT) / (every * BEAT) + 1e-9)
    if k < 0:
        return 0.0
    at = first * BEAT + k * every * BEAT
    frames = math.floor(t * FPS + 1e-9) - math.floor(at * FPS + 1e-9)
    return math.exp(-4 * frames / FPS / fall)


def lines():
    t = [i / FPS for i in range(N)]
    beat = [x / BEAT for x in t]
    section = [0 if b < 16 else 1 if b < 48 else 2 for b in beat]
    kick = [.9 * hit(x, 1, 0, .18) for x in t]
    acc, total = [], 0.0
    for v in kick:
        total += v / FPS
        acc.append(total)
    bass = [.8 if int(b // 4) % 2 == 0 else .1 for b in beat]
    ch = {'kick': kick, 'snare': [hit(x, 2, 1, .2) for x in t], 'hats': [.6 * hit(x, .5, 0, .08) for x in t], 'drums': [.5 + .5 * v for v in kick], 'bass': bass,
          'synth': [i / N for i in range(N)], 'mix': [.7] * N, 'beat': beat, 'beat_pulse': [math.exp(-4.5 * (b % 1)) for b in beat],
          'bar_pulse': [math.exp(-4.5 * (b % 4)) for b in beat], 'energy': [.8 if s == 1 else .4 for s in section], 'drop': [float(s == 1) for s in section],
          'build': [b / 16 if b < 16 else 0.0 for b in beat], 'calm': [float(s == 2) for s in section], 'section': [float(s) for s in section], 'kick_acc': acc}
    for c in ('clap', 'open', 'ride', 'toms', 'rim', 'vocals', 'other', 'fx', 'duck', 'bright', 'tension', 'level'):
        ch[c] = [0.0] * N
    return {k: [round(x, 4) for x in v] for k, v in ch.items()}


def song():
    return {'app': 'Chimera DAW', 'v': 1, 'title': 'Sums', 'bpm': BPM, 'key': 'F minor', 'fps': FPS, 'n': N, 'seconds': SECONDS,
            'sections': [{'id': 1, 'name': 'UP', 'kind': 'build', 'at': 0, 'bars': 4}, {'id': 2, 'name': 'THE DROP', 'kind': 'drop', 'at': 16, 'bars': 8},
                         {'id': 3, 'name': 'AFTER', 'kind': 'calm', 'at': 48, 'bars': 4}],
            'mix': 'mix.wav', 'stems': {'drums': 'stems/Drums.wav', 'bass': 'stems/Bass.wav', 'synth': 'stems/Synth.wav'}, 'channels': lines(),
            'bands': [[(i + b * 16) % 256 for b in range(16)] for i in range(N)]}


def write(folder, seconds=SECONDS, **changes):
    os.makedirs(os.path.join(folder, 'stems'), exist_ok=True)
    d = dict(song(), **changes)
    thump = lambda t: .8 * math.sin(40 * (1 - math.exp(-30 * (t % BEAT)))) * math.exp(-12 * (t % BEAT))                         # noqa: E731
    crack = lambda t: (.5 if int(t * 1000) % 2 else -.5) * math.exp(-25 * ((t - BEAT) % (2 * BEAT)))                             # noqa: E731
    low = lambda t: .5 * math.sin(math.tau * 55 * t) * (int(t // (4 * BEAT)) % 2 == 0)                                           # noqa: E731
    lead = lambda t: .25 * t / SECONDS * math.sin(math.tau * 220 * t)                                                            # noqa: E731
    drums = lambda t: .5 * thump(t) + .4 * crack(t)                                                                              # noqa: E731
    for name, sound in (('mix.wav', lambda t: .5 * (drums(t) + low(t) + lead(t))), ('stems/Drums.wav', drums), ('stems/Bass.wav', low), ('stems/Synth.wav', lead)):
        wav(os.path.join(folder, name), sound, seconds)
    with open(os.path.join(folder, 'song.json'), 'w') as f:
        json.dump(d, f)
    return folder
