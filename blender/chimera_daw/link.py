"""The line to Chimera DAW: what the music is doing, sixty times a second.

Plain Python with no Blender in it. The DAW leaves a note that says where its door is (link.json) and answers with records
that never end; its side is host/link.mm. It is on this Mac and nowhere else, so 127.0.0.1 is the only address ever used.

    with Link() as link:
        while True:
            now = link.take()           # everything since you last asked, so no hit is lost however seldom you do
            print(now.beat, now.ch['kick'], now.hits)

    python3 link.py                     # says what it hears
"""
import collections
import json
import math
import os
import re
import socket
import struct
import threading
import time

HERE = '127.0.0.1'
ROLES = ('mix', 'drums', 'bass', 'vocals', 'synth', 'other', 'fx')         # the numbers sound arrives under
HITS = ('kick', 'snare', 'clap', 'hats', 'open', 'ride', 'toms', 'rim')
BIGGEST = 8 << 20                                                           # no record is longer than this
QUIET = 4.0                                                                 # seconds without a word before the line counts as dead
NOT_OPEN = "Chimera DAW isn't open"
ODD = "Chimera DAW said something the add-on doesn't understand"


class Closed(Exception):
    """There is nobody to listen to. Says why, in words for a panel."""


def home():
    return os.environ.get('CHIMERA_DAW_HOME') or os.path.expanduser('~/Library/Application Support/Chimera DAW')


def door(folder=None):
    """(port, key) of the Chimera DAW that is open now, from the note it leaves. Raises Closed."""
    try:
        with open(os.path.join(folder or home(), 'link.json'), 'rb') as f:
            d = json.loads(f.read(4096))
    except (OSError, ValueError, RecursionError):
        raise Closed(NOT_OPEN) from None
    if not isinstance(d, dict) or d.get('app') != 'Chimera DAW':
        raise Closed(NOT_OPEN)
    if type(d.get('v')) is int and d['v'] > 1:
        raise Closed('This Chimera DAW is newer than the add-on. Use the add-on that came with it')
    port, key, pid = d.get('port'), d.get('key'), d.get('pid')
    if type(port) is not int or not 0 < port < 65536 or not isinstance(key, str) or not re.fullmatch(r'[\w.~-]{8,200}', key) \
            or d.get('host', HERE) != HERE:
        raise Closed("The add-on can't read where Chimera DAW's door is")
    if type(pid) is int and pid > 0:                # after a crash the note is still there, and the port may be somebody else's by now
        try:
            os.kill(pid, 0)
        except OSError:
            raise Closed(NOT_OPEN) from None
    return port, key


def records(buf):
    """Takes every whole record out of a bytearray: [(type, payload)]. What is left is the start of the next one."""
    out, at = [], 0
    while len(buf) - at >= 5:
        n = int.from_bytes(buf[at + 1:at + 5], 'little')
        if n > BIGGEST:
            raise Closed(ODD)
        if len(buf) - at < 5 + n:
            break
        out.append((chr(buf[at]), bytes(buf[at + 5:at + 5 + n])))
        at += 5 + n
    del buf[:at]
    return out


def number(x, default=0.0):
    return float(x) if isinstance(x, (int, float)) and not isinstance(x, bool) and math.isfinite(x) else default


def text(x, most=120):
    return ''.join(c for c in x if c.isprintable())[:most] if isinstance(x, str) else ''


KINDS = ('calm', 'build', 'drop', 'break')


def sections(found):
    """The song's sections, whatever was written there: [{name, kind, at, bars}], in order."""
    out = []
    for s in (found if isinstance(found, list) else [])[:1000]:
        if isinstance(s, dict):
            kind = s.get('kind')
            out.append({'name': text(s.get('name'), 40) or 'Section', 'kind': kind if kind in KINDS else 'calm',
                        'at': max(0.0, number(s.get('at'))), 'bars': min(max(1, int(number(s.get('bars'), 1))), 100000)})
    return sorted(out, key=lambda s: s['at'])


def song(d):
    key = ' '.join(x for x in (text(d.get('root'), 3), text(d.get('scale'), 24)) if x)
    parts = d.get('parts') if isinstance(d.get('parts'), list) else []
    return {'title': text(d.get('title')) or 'Untitled', 'bpm': number(d.get('bpm'), 120.0), 'key': key, 'beats': number(d.get('beats')),
            'sections': sections(d.get('sections')), 'roles': {p.get('role') for p in parts if isinstance(p, dict) and not p.get('mute')}}


def apart(a, b, bar=4.0):
    """How far two places are from being the same place in a bar."""
    d = (a - b) % bar
    return min(d, bar - d)


class Glide:
    """Makes up for a jump in a count over the next four beats, so what turns on it speeds up for a moment and never jerks."""
    by = at = 0.0

    def jump(self, by, at):
        self.by, self.at = by, at

    def __call__(self, count):
        if self.by:
            u = max(0.0, (count - self.at) / 4)
            if u < 1:
                return count - self.by * (1 - u * u * (3 - 2 * u))
            self.by = 0.0
        return count


class Clock:
    """The beat as one number that only ever goes forward.

    The DAW's own count runs on while the song is stopped, and starts again at nothing when the DAW is opened again. What turns
    here should do neither: it stands still when the song does, and its beats and bars are the music's. Where the music is picked
    up somewhere else in its bar, it makes up for that within a few beats rather than jump.
    """
    SETTLED = 8.0               # beats the music has to run on before its bars count: a loop of two beats never has bars

    def __init__(self):
        self.run, self.out = False, None
        self.t = self.beat = self.rate = 0.0        # the DAW's count as a line: it was at `beat` at the time `t`
        self.off = 0.0                              # ours, less the DAW's
        self.start, self.since = None, 0.0          # the DAW's count where this section began, and where we first saw that
        self.glide = Glide()

    def feed(self, t, beat, into, bpm, run):
        rate = min(max(bpm, 1.0), 2000.0) / 60
        if not run:
            if self.out is None:
                self.out = into + 4 * math.ceil((beat - .5 - into) / 4)
            elif self.run:
                self.at(t)
            self.run = False
            return
        if self.run and rate == self.rate and abs(beat - self.line(t)) < .1:
            self.beat, self.t = self.line(t) + .2 * (beat - self.line(t)), t          # records arrive a little early or late: the line doesn't
        else:
            self.beat, self.t, self.rate = beat, t, rate
        fresh, self.run = not self.run, True
        if into < .25 and not fresh and self.start is not None:
            return                                  # for the moment a section's first sound needs to get out of the speakers, `into` waits at 0
        start = beat - into
        if fresh or self.start is None or apart(start, self.start) > 1e-4:
            self.since = beat
            self.move(4 if fresh else 1, t, beat, into, fresh)
        elif beat - self.since > self.SETTLED and apart(into, beat + self.off) > 1e-3:
            self.move(4, t, beat, into)
        self.start = start

    def move(self, grid, t, beat, into, fresh=False):
        """Onto the music's beats (1) or bars (4): the nearest place that isn't further back than we are."""
        was = beat if self.out is None else self.out if fresh else max(self.out, self.line(t) + self.off)
        count = into + grid * math.ceil((was - min(.5, grid / 8) - into) / grid - 1e-6)
        self.off = count - beat
        if self.out is not None and count - was > .02:
            self.glide.jump(count - was, count)

    def line(self, t):
        return self.beat + min(t - self.t, .25) * self.rate

    def at(self, t):
        """Where the music is at this time, as a count that never goes back."""
        if self.run:
            c = self.glide(self.line(t) + self.off)
            self.out = c if self.out is None else max(self.out, c)
        return self.out or 0.0


class Now:
    """What is sounding: `ch` (every channel), `hits` since you last asked, where in the song, and the beat."""
    __slots__ = ('run', 'exact', 'bpm', 'beat', 'phase', 'pos', 'into', 'left', 'section', 'ch', 'spec', 'bands', 'hits', 'age')


class Link:
    """Listens on a thread of its own, finds the DAW when it is opened later, and finds it again when it was restarted."""

    def __init__(self, sound='', folder=None, name='chimera-daw-link'):
        self.sound_asked, self.folder, self.name = sound, folder, name      # sound: '', 'mix', 'parts' or 'mix,parts'
        self.state, self.note, self.song = 'off', '', None                  # off, looking, on
        self._lock, self._end = threading.RLock(), threading.Event()
        self._thread = self._sock = None
        self._frames = collections.deque(maxlen=240)
        self._last = None
        self._clock = Clock()
        self._acc = [0.0, 0.0]                                              # kicks added up: the DAW's number last time, and what came before it was restarted

    def __enter__(self):
        return self.start()

    def __exit__(self, *_):
        self.stop()

    # ------------------------------------------------------------------ for whoever made it
    def start(self):
        if self._thread is None or not self._thread.is_alive():
            self._end.clear()
            self.state, self.note = 'looking', 'Looking for Chimera DAW'
            self._thread = threading.Thread(target=self._run, name=self.name, daemon=True)
            self._thread.start()
        return self

    def stop(self, wait=3.0):
        self._end.set()
        with self._lock:
            s = self._sock
        if s is not None:
            try:
                s.shutdown(socket.SHUT_RDWR)
            except OSError:
                pass
        t = self._thread
        if t is not None and t is not threading.current_thread():
            t.join(wait)
        self.state, self.note = 'off', ''

    @property
    def on(self):
        return self.state == 'on'

    def take(self, delay=0.0, t=None):
        """-> Now, or None before the first word. Hits and pulses are the loudest they were since you last asked.
        delay: seconds to stay behind, for headphones that do."""
        t = (time.monotonic() if t is None else t) - max(0.0, delay)
        with self._lock:
            hits, loudest = [], {}
            while self._frames and self._frames[0][0] <= t:
                at, f = self._frames.popleft()
                self._last = (at, f)
                hits += f['hits']
                for k in HITS:
                    v = f['ch'].get(k, 0.0)
                    if v > loudest.get(k, 0.0):
                        loudest[k] = v
            if self._last is None:
                return None
            at, f = self._last
            beat, line = self._clock.at(t), self._clock.line(t)
            live = self.on and t - at < .5                  # it was closed, or is busy with something else: then nothing sounds
            run = f['run'] and live
            gone = min(max(line - f['beat'], 0.0), .25 * f['bpm'] / 60) if run else 0.0            # since that word was said
        n = Now()
        n.run, n.exact, n.bpm, n.section, n.spec, n.bands = run, f['exact'], f['bpm'], f['sec'], f['spec'], f['bands']
        n.beat, n.hits, n.age = beat, hits, t - at
        n.into, n.pos, n.left = f['into'] + gone, f['pos'] + gone, max(0.0, f['left'] - gone)
        n.phase = n.into % 1
        n.ch = dict(f['ch'], **loudest)
        for s, v in hits:
            n.ch[s] = max(n.ch.get(s, 0.0), v)
        if not live:
            n.ch = {k: v if k in ('kick_acc', 'section') else 0.0 for k, v in n.ch.items()}
            n.spec, n.bands = [0.0] * len(n.spec), [0.0] * 16
        # worked out here from where the song is: the DAW counts them from its own beat, which is off the music's once it was stopped
        n.ch['beat_pulse'] = math.exp(-4.5 * n.phase) if n.run else 0.0
        n.ch['bar_pulse'] = math.exp(-4.5 * (n.into % 4)) if n.run else 0.0
        return n

    # ------------------------------------------------------------------ on its thread. The last three are for a class made from this one
    def _run(self):
        wait = 0.0
        while not self._end.wait(wait):
            wait = .4
            try:
                self._listen(*door(self.folder))
                why = NOT_OPEN
            except Closed as e:
                why = str(e)
            except OSError:
                why = NOT_OPEN
            except Exception as e:                  # whatever it was, this thread has to live on
                print('Chimera DAW link:', repr(e))
                why = ODD
            if self._end.is_set():
                break
            self._say('looking', why)

    def _say(self, state, note):
        if (state, note) != (self.state, self.note):
            self.state, self.note = state, note
            self.changed(state, note)

    def _listen(self, port, key):
        s = socket.create_connection((HERE, port), 3)
        with self._lock:
            self._sock = s
        try:
            if self._end.is_set():
                return
            ask = '&audio=' + self.sound_asked if self.sound_asked else ''
            s.sendall(('GET /link?k=%s%s HTTP/1.1\r\nHost: %s:%d\r\n\r\n' % (key, ask, HERE, port)).encode())
            buf = bytearray()
            while b'\r\n\r\n' not in buf:
                more = s.recv(4096)
                if not more or len(buf) > 1 << 16:
                    raise Closed(NOT_OPEN)
                buf += more
            head, _, rest = bytes(buf).partition(b'\r\n\r\n')
            if not re.match(rb'HTTP/1\.[01] 200\b', head):
                raise Closed("Chimera DAW didn't let the add-on in")
            buf = bytearray(rest)
            s.settimeout(QUIET)
            self._say('on', '')
            while not self._end.is_set():
                for kind, d in records(buf):
                    self._hear(kind, d)
                more = s.recv(1 << 17)
                if not more:
                    raise Closed(NOT_OPEN)
                buf += more
        finally:
            with self._lock:
                self._sock = None
                self._clock.run = False
            s.close()

    def _hear(self, kind, d):
        if kind != 'A' and d.count(b'[') + d.count(b'{') > 5000:
            return                                  # no song and no moment of one looks like that
        if kind == 'F':
            t = time.monotonic()
            f = self._frame(json.loads(d))
            if f is None:
                return
            with self._lock:
                self._clock.feed(t, f['beat'], f['into'], f['bpm'], f['run'])
                self._frames.append((t, f))
            self.heard(t, f)
        elif kind == 'A' and len(d) > 8:
            part, chans, rate = d[0], d[1], struct.unpack_from('<f', d, 4)[0]
            if part < len(ROLES) and 0 < chans < 9 and 1000 <= rate <= 400000 and len(d) - 8 >= 4 * chans:
                self.sounded(ROLES[part], chans, rate, memoryview(d)[8:8 + (len(d) - 8) // (4 * chans) * 4 * chans])
        elif kind == 'S':
            q = json.loads(d)
            if isinstance(q, dict):
                self.song = song(q)

    def _frame(self, d):
        if not isinstance(d, dict) or not isinstance(d.get('ch'), dict):
            return None
        ch = {k: number(v) for k, v in d['ch'].items() if isinstance(k, str)}
        acc = ch.get('kick_acc', 0.0)
        if acc < self._acc[0] - 1e-6:
            self._acc[1] += self._acc[0]
        self._acc[0] = acc
        ch['kick_acc'] = acc + self._acc[1]
        spec = [min(max(number(x) / 255, 0.0), 1.0) for x in d['spec'][:64]] if isinstance(d.get('spec'), list) else []
        own = [min(max(number(x) / 255, 0.0), 1.0) for x in d['bands'][:16]] if isinstance(d.get('bands'), list) else []
        hits = [(h[0], min(max(number(h[1]), 0.0), 1.0)) for h in (d.get('hits') or [])[:64]
                if isinstance(h, list) and len(h) == 2 and h[0] in HITS]
        into = max(0.0, number(d.get('into')))
        return {'beat': number(d.get('beat')), 'bpm': min(max(number(d.get('bpm'), 120.0), 1.0), 2000.0), 'pos': max(0.0, number(d.get('pos'))),
                'into': into, 'left': max(0.0, number(d.get('left'))), 'sec': max(0, int(number(d.get('sec')))), 'run': bool(d.get('run', True)),
                'exact': bool(d.get('exact', True)), 'ch': ch, 'spec': spec, 'bands': own if len(own) == 16 else bands(spec), 'hits': hits}

    def changed(self, state, note):
        pass

    def heard(self, t, frame):
        pass

    def sounded(self, part, channels, rate, data):
        pass


# The sixty-four narrow bands the DAW shows on its screen, as the sixteen wide ones it writes for Blender. Same scale as in
# a written song (host/link.mm, LinkEar::Wide), so things move alike live and in a render
def _plan():
    out = []
    for b in range(16):
        lo, hi = (30 * (16000 / 30) ** (x / 16) for x in (b, b + 1))
        mine = []
        for i in range(64):
            c = 30 * (16000 / 30) ** ((i + 1) / 65)
            if lo <= c < hi:
                a, z = (30 * (16000 / 30) ** ((i + x) / 65) for x in (.5, 1.5))
                mine.append((i, -68 - 4.5 * math.log2(c / 1000) + 10 * math.log10((z - a) * 4096 / 48000)))
        out.append((mine, 3 * math.log2(math.sqrt(lo * hi) / 1000)))
    return out


_PLAN = _plan()


def bands(spec):
    if len(spec) != 64:
        return [0.0] * 16
    out = []
    for mine, tilt in _PLAN:
        p = sum(10 ** ((spec[i] * 60 + add) / 10) for i, add in mine if spec[i] > 0)
        out.append(min(max((10 * math.log10(p) + tilt + 58) / 54, 0.0), 1.0) if p > 0 else 0.0)
    return out


if __name__ == '__main__':
    with Link() as line:
        said = None
        try:
            while True:
                time.sleep(.1)
                now, tune = line.take(), line.song
                if not line.on or now is None or tune is None:
                    if line.note != said:
                        said = line.note
                        print(said)
                    continue
                name = tune['sections'][now.section]['name'] if now.section < len(tune['sections']) else ''
                print('%s  %.2f BPM  %s  bar %d  %s' % (tune['title'], now.bpm, name, int(now.pos // 4) + 1,
                                                        ' '.join(k for k, _ in now.hits)))
        except KeyboardInterrupt:
            pass
