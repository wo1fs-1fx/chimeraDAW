"""A song as Chimera DAW writes it for rendering: a folder with the mix, the stems, and every channel from beginning to end.

No Blender in here. Whatever is in the folder is taken as somebody else's data: types, lengths and file names are checked
before anything is used, and what is wrong is said in words for the person who picked the folder.
"""
import json
import math
import os
import struct

import numpy as np

from .channels import BANDS, CHANNELS, kind
from .link import number, sections, text

STEMS = ('drums', 'bass', 'vocals', 'synth', 'other', 'fx')
LONGEST = 3600                          # seconds


class KitError(Exception):
    """Why this folder can't be used, in words for people."""


class Kit:
    """title, key, bpm, fps, n (frames), seconds, sections, mix (a path), stems {name: path}, lines {channel: n floats}"""


def find(path):
    """The song's folder, from the folder itself, the song.json in it, or a folder with just one song in it."""
    path = os.path.abspath(os.path.expanduser(path or ''))
    if os.path.isfile(path):
        path = os.path.dirname(path)
    if os.path.isfile(os.path.join(path, 'song.json')) or not os.path.isdir(path):
        return path
    inside = [os.path.join(path, d) for d in sorted(os.listdir(path)) if os.path.isfile(os.path.join(path, d, 'song.json'))]
    return inside[0] if len(inside) == 1 else path


def read(path):
    if not path:
        raise KitError('No song was picked')
    folder = find(path)
    if not os.path.isdir(folder):
        raise KitError("There is no such folder: %s" % folder)
    name = os.path.join(folder, 'song.json')
    if not os.path.isfile(name):
        raise KitError('There is no song.json in "%s". Pick a folder Chimera DAW wrote for Blender' % os.path.basename(folder))
    if os.path.getsize(name) > 150 << 20:
        raise KitError('song.json is far too big to be a song')
    try:
        with open(name, 'rb') as f:
            raw = f.read()
        if depth(raw) > 50:                     # reading brackets in brackets without end would take Blender down with it
            raise ValueError
        d = json.loads(raw)
    except (OSError, ValueError, RecursionError):
        raise KitError("song.json can't be read. Write the song for Blender again") from None
    if not isinstance(d, dict) or d.get('app') != 'Chimera DAW':
        raise KitError("This song.json wasn't written by Chimera DAW")
    if type(d.get('v')) is not int or d['v'] < 1:
        raise KitError("song.json doesn't say which version it is")
    if d['v'] > 1:
        raise KitError('This song was written by a newer Chimera DAW. Use the add-on that came with it')

    k = Kit()
    k.folder, k.title, k.key = folder, text(d.get('title')) or 'Untitled', text(d.get('key'), 40)
    k.bpm, k.fps, k.n = need(d, 'bpm', 20, 1000), need(d, 'fps', 1, 1000), d.get('n')
    if type(k.n) is not int or not 1 <= k.n <= LONGEST * k.fps:
        raise KitError('song.json doesn\'t say how long the song is ("n")')
    k.seconds = number(d.get('seconds'), k.n / k.fps)
    if abs(k.seconds - k.n / k.fps) > 1:
        raise KitError('song.json disagrees with itself: %d frames are %.1f seconds, it says %.1f' % (k.n, k.n / k.fps, k.seconds))
    k.sections = [s for s in sections(d.get('sections')) if s['at'] * 60 / k.bpm < k.seconds]
    k.mix = sound(folder, d.get('mix'), 'The mix')
    k.stems = {}
    stems = d.get('stems', {})
    if not isinstance(stems, dict):
        raise KitError('song.json is damaged: "stems" should be a list of files')
    for s in STEMS:
        if s in stems:
            k.stems[s] = sound(folder, stems[s], 'The %s stem' % s)
    k.lines = lines(d, k)
    return k


def depth(raw):
    """How many brackets deep a JSON text goes (one in a name counts too)."""
    b = np.frombuffer(raw, np.uint8)
    b = b[(b == 91) | (b == 123) | (b == 93) | (b == 125)]
    return int(np.cumsum(np.where((b == 91) | (b == 123), 1, -1)).max()) if len(b) else 0


def need(d, what, low, high):
    x = number(d.get(what), None)
    if x is None or not low <= x <= high:
        raise KitError('song.json has no usable "%s"' % what)
    return x


def sound(folder, name, what):
    """The path of a WAV in the folder. A name that leads out of it is refused, also through a link."""
    if not isinstance(name, str) or not name or '\0' in name or os.path.isabs(name):
        raise KitError('%s has no usable file name' % what)
    path, root = os.path.realpath(os.path.join(folder, name)), os.path.realpath(folder)
    if os.path.commonpath([path, root]) != root or not path.lower().endswith('.wav'):
        raise KitError('%s should be a WAV file inside the song\'s folder, not "%s"' % (what, text(name)))
    if not os.path.isfile(path):
        raise KitError('%s is missing: "%s"' % (what, text(name)))
    if not length(path):
        raise KitError('%s isn\'t a WAV file that can be read: "%s"' % (what, text(name)))
    return os.path.join(os.path.abspath(folder), os.path.normpath(name))


def length(path):
    """Seconds of sound in a WAV, 0 when it isn't one."""
    try:
        size = os.path.getsize(path)
        with open(path, 'rb') as f:
            if size < 45 or f.read(4) != b'RIFF' or f.seek(4, 1) is None or f.read(4) != b'WAVE':
                return 0
            rate, at = 0, 12
            while at + 8 <= size:
                f.seek(at)
                tag, n = struct.unpack('<4sI', f.read(8))
                if tag == b'fmt ' and n >= 16:
                    how, chans, hz, rate, _, bits = struct.unpack('<HHIIHH', f.read(16))
                    if how not in (1, 3, 0xFFFE) or not 1 <= chans <= 8 or not 4000 <= hz <= 400000 or bits not in (16, 24, 32, 64) or not rate:
                        return 0
                elif tag == b'data':
                    return min(n, size - at - 8) / rate if rate else 0
                at += 8 + n + (n & 1)
    except (OSError, struct.error):
        pass
    return 0


def lines(d, k):
    """Every channel as n floats. One that isn't there rests; one that is wrong stops the import."""
    got = d.get('channels')
    if not isinstance(got, dict) or not got:
        raise KitError('song.json has no channels in it')
    t = np.arange(k.n, dtype=np.float64) / k.fps
    out = {}
    for c in CHANNELS:
        if c in BANDS or c == 'bar':
            continue
        v = got.get(c)
        if v is None:
            out[c] = t * k.bpm / 60 if c == 'beat' else np.zeros(k.n)
            continue
        if not isinstance(v, list) or len(v) != k.n:
            raise KitError('The "%s" channel has %s values, the song has %d frames' % (c, len(v) if isinstance(v, list) else 'no', k.n))
        if not all(type(x) in (int, float) for x in v):
            raise KitError('The "%s" channel has something in it that isn\'t a number' % c)
        try:
            a = np.array(v, dtype=np.float64)
        except (OverflowError, ValueError):
            a = np.array([np.inf])
        if not np.isfinite(a).all() or np.abs(a).max() > 1e7:
            raise KitError('The "%s" channel has numbers in it that can\'t be used' % c)
        if kind(c) == 'count':
            a = np.maximum.accumulate(np.maximum(a, 0))
        out[c] = np.clip(a, 0, None if c in ('section', 'beat', 'kick_acc') else 1)
    out['bar'] = out['beat'] / 4
    b = d.get('bands')
    if b is None:
        b = np.zeros((k.n, 16))
    else:
        try:
            b = np.array(b)
        except ValueError:
            b = np.zeros(0)
        if b.shape != (k.n, 16) or b.dtype.kind not in 'iuf' or not np.isfinite(b).all():
            raise KitError('The spectrum ("bands") should be %d rows of 16 numbers' % k.n)
    b = np.clip(b / 255.0, 0, 1)
    out.update((c, b[:, i]) for i, c in enumerate(BANDS))
    return out


# ---------------------------------------------------------------------- from the song's sixty frames a second to a scene's
def count(k, fps):
    """Frames the song takes at this frame rate."""
    return max(1, math.ceil(k.n / k.fps * fps - 1e-6))


def fit(k, name, fps):
    """A channel at another frame rate. Hits and pulses: the most there was in each frame, so none is lost. Levels: the
    average over it. The rest: what it is as the frame begins."""
    v, n, r = np.asarray(k.lines[name], np.float64), count(k, fps), k.fps / fps
    if abs(r - 1) < 1e-9:
        return v[:n].copy()
    at = np.arange(n) * r                                       # where each frame begins, in the song's frames
    how = kind(name)
    if how == 'count':
        return np.interp(at, np.arange(k.n), v)
    here = np.clip(np.floor(at + 1e-6).astype(int), 0, k.n - 1)
    if how == 'state':
        return v[here]
    if how == 'level':
        total = np.concatenate([[0.0], np.cumsum(v)])
        a, b = np.minimum(at, k.n), np.minimum(at + r, k.n)
        return (np.interp(b, np.arange(k.n + 1), total) - np.interp(a, np.arange(k.n + 1), total)) / np.maximum(b - a, 1e-9)
    if r < 1:                                                   # more frames than the song has: each shows the one it is in
        return v[here]
    out = np.zeros(n)
    np.maximum.at(out, np.clip(np.floor(np.arange(k.n) / r + 1e-6).astype(int), 0, n - 1), v)         # each of the song's frames belongs to exactly one of ours
    return out


def thin(v, least=1e-6):
    """Which values are needed so that straight lines between them are still the same curve."""
    v = np.asarray(v, np.float64)
    if len(v) < 3:
        return np.ones(len(v), bool)
    keep = np.ones(len(v), bool)
    keep[1:-1] = (np.abs(v[1:-1] - v[:-2]) > least) | (np.abs(v[2:] - v[1:-1]) > least)
    return keep
