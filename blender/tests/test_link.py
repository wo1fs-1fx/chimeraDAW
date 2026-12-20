"""The client against the real app, without Blender.   python3 test_link.py APPBINARY FOLDER"""
import json
import os
import socket
import struct
import sys
import tempfile
import threading
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.dont_write_bytecode = True
sys.path[:0] = [HERE, os.path.join(os.path.dirname(HERE), 'chimera_daw')]
import daw                              # noqa: E402
import link                             # noqa: E402
from daw import check, until            # noqa: E402

binary, folder = sys.argv[1], sys.argv[2]


class Ear(link.Link):
    """Counts what arrives as sound."""
    def __init__(self, *a, **k):
        self.heard_sound, self.said = {}, []
        super().__init__(*a, **k)

    def sounded(self, part, channels, rate, data):
        n, peak, _ = self.heard_sound.get(part, (0, 0.0, 0))
        x = data.cast('f')
        self.heard_sound[part] = (n + len(x) // channels, max(peak, max(abs(v) for v in x[:64])), rate)

    def changed(self, state, note):
        self.said.append(state)


# ------------------------------------------------------------------ before it is open, and what it may leave behind
d = daw.Daw(binary, folder)
a = Ear(folder=d.home, sound='mix,parts').start()
check(until(lambda: a.note == link.NOT_OPEN, 2) and a.state == 'looking' and a.take() is None, 'with the DAW closed it says so and waits', a.note)

with tempfile.TemporaryDirectory(dir=folder) as t:
    good = {'app': 'Chimera DAW', 'v': 1, 'host': '127.0.0.1', 'port': 50000, 'key': 'k' * 36, 'pid': os.getpid()}

    def why(**odd):
        with open(os.path.join(t, 'link.json'), 'w') as f:
            json.dump(dict(good, **odd), f)
        try:
            return link.door(t)
        except link.Closed as e:
            return str(e)
    check(why() == (50000, 'k' * 36), 'it reads the note the DAW leaves')
    bad = [why(host='192.168.0.7'), why(host='example.com'), why(port='80'), why(port=0), why(port=True), why(key='a b\r\nEvil: yes'), why(key=7)]
    check(all(isinstance(x, str) for x in bad), 'and goes nowhere else, whatever the note says', bad[0])
    check(why(pid=2 ** 22 - 3) == link.NOT_OPEN and why(app='Something') == link.NOT_OPEN, 'a note left by a crash is not an open door')
    check('newer' in why(v=2), 'a newer DAW is told apart from a closed one', why(v=2))
    for junk in (b'', b'[]', b'{"app":', b'\xff' * 9000):
        open(os.path.join(t, 'link.json'), 'wb').write(junk)
        try:
            link.door(t)
            check(False, 'junk in the note', junk[:9])
        except link.Closed:
            pass

# ------------------------------------------------------------------ the DAW is opened later
d.open()
check(until(lambda: a.on and a.take() is not None and a.song, 5), 'when it is opened, the line is there by itself')
s = a.song
check(s['title'] == 'Known Song' and s['key'] == 'F minor' and abs(s['bpm'] - 174) < .01 and
      [(x['name'], x['kind'], x['at'], x['bars']) for x in s['sections']] == [('UP', 'build', 0, 2), ('THE DROP', 'drop', 8, 8)],
      'the song: title, key, tempo, sections', '%s, %s, %g BPM' % (s['title'], s['key'], s['bpm']))
check({'drums', 'bass', 'synth'} <= s['roles'], 'and which parts it has', ', '.join(sorted(s['roles'])))

# one that looks sixty times a second and one that looks eight times must count the same hits
b = link.Link(folder=d.home).start()
until(lambda: b.on and b.take() is not None, 3)
fast, slow, beats, phases, pulses, seen = 0, 0, [], [], [], []
a.take(), b.take()
t0 = t1 = time.monotonic()
while t1 - t0 < 5.0:
    n = a.take()
    beats.append((t1, n.beat))
    k = [h for h in n.hits if h[0] == 'kick']
    fast += len(k)
    if k:
        phases.append((n.phase + .5) % 1 - .5)
        pulses.append(n.ch['beat_pulse'])
        seen.append(n.ch['kick'])
    if len(beats) % 8 == 0:
        m = b.take()
        slow += sum(h == 'kick' for h, _ in m.hits)
    time.sleep(1 / 60)
    t1 = time.monotonic()
slow += sum(h == 'kick' for h, _ in b.take().hits)
fast += sum(h == 'kick' for h, _ in a.take().hits)
whole = int(beats[-1][1]) - int(beats[0][1])
check(abs(fast - whole) <= 1 and abs(fast - slow) <= 1, 'no hit is lost, however seldom you look', '%d beats, %d kicks at 60 looks a second, %d at 8' % (whole, fast, slow))
check(min(seen) > .9, 'each is seen at its full strength', 'weakest %.2f, played at 0.95' % min(seen))
steps = [y[1] - x[1] for x, y in zip(beats, beats[1:])]
tempo = (beats[-1][1] - beats[0][1]) / (beats[-1][0] - beats[0][0]) * 60
check(min(steps) >= 0 and abs(tempo - 174) < 1, 'the beat never goes back and keeps the tempo', '%.2f BPM' % tempo)
rough = max(abs((y[1] - x[1]) / (y[0] - x[0]) * 60 / 174 - 1) for x, y in zip(beats[30:], beats[31:]) if y[0] - x[0] > .01)
check(rough < .25, 'and is smooth from look to look', 'speed within %.0f%%' % (rough * 100))
check(max(abs(p) for p in phases) < .15 and min(pulses) > .5, 'kicks fall on it', 'at most %.2f beats off' % max(abs(p) for p in phases))
got = {k: round(v[0] / v[2] / 5, 2) for k, v in a.heard_sound.items()}
check({'mix', 'drums', 'bass', 'synth'} <= set(got) and a.heard_sound['mix'][2] == 48000 and a.heard_sound['drums'][2] == 8000 and
      a.heard_sound['mix'][1] > .05 and not hasattr(b, 'heard_sound'), 'sound arrives for who asks: the mix and the parts', ', '.join(sorted(got)))
x = a.take()
check(len(x.bands) == 16 and max(x.bands) > .3 and 0 <= min(x.bands) and max(x.bands) <= 1, 'with sixteen bands of spectrum', 'loudest %.2f' % max(x.bands))

# ------------------------------------------------------------------ Stop, and Play from somewhere else
d.say(c='run', on=0)
check(until(lambda: not a.take().run, 2), 'Stop arrives')
time.sleep(.4)
n = a.take()
time.sleep(.5)
m = a.take()
check(m.beat == n.beat and m.ch['beat_pulse'] == 0 == m.ch['bar_pulse'] and m.ch['kick'] < .05, 'and then the beat stands still, though the DAW\'s own runs on', '%.2f' % m.beat)
d.say(c='run', on=1, at=8)
until(lambda: a.take().run, 2)
was, back, phases, pulses = m.beat, 0, [], []
t0 = time.monotonic()
while time.monotonic() - t0 < 3.2:
    n = a.take()
    back = min(back, n.beat - was)
    was = n.beat
    if any(h == 'kick' for h, _ in n.hits):
        phases.append((n.phase + .5) % 1 - .5)
        pulses.append(n.ch['beat_pulse'])
    time.sleep(1 / 60)
check(back >= 0 and len(phases) > 6 and max(map(abs, phases)) < .15 and min(pulses) > .5, 'Play from bar 3: kicks are still on the beat, and it didn\'t go back',
      '%d kicks, at most %.2f beats off' % (len(phases), max(map(abs, phases))))
n = a.take()
check(min((n.beat - n.into) % 4, (n.into - n.beat) % 4) < .02 and abs(n.pos - n.into - 8) < .01, 'and its bars are the music\'s bars again', 'beat %.2f, bar %.2f of the drop' % (n.beat, n.into / 4 + 1))

# ------------------------------------------------------------------ closed, opened again, let go
before = a.take()
d.close()
check(until(lambda: a.state == 'looking', 3), 'when the DAW closes it notices', a.note)
n = a.take()
check(not n.run and n.ch['kick'] == 0 == n.ch['drums'] and n.beat >= before.beat, 'and everything comes to rest')
d.open()
check(until(lambda: a.on and a.take().run, 5), 'opened again, it carries on')
was, back, acc = before.beat, 0, before.ch['kick_acc']
t0 = time.monotonic()
while time.monotonic() - t0 < 1.2:
    n = a.take()
    back = min(back, n.beat - was, n.ch['kick_acc'] - acc)
    was, acc = n.beat, n.ch['kick_acc']
    time.sleep(1 / 60)
check(back >= 0 and was > before.beat + 1, 'the beat and the kicks count on from where they were', '%.1f, then %.1f' % (before.beat, was))
threads = threading.active_count()
t0 = time.monotonic()
a.stop(), b.stop()
check(time.monotonic() - t0 < 1 and threading.active_count() == threads - 2 and a.state == b.state == 'off', 'it lets go at once, and leaves no thread behind')
d.away()

# ------------------------------------------------------------------ somebody who isn't the DAW behind the door
with tempfile.TemporaryDirectory(dir=folder) as t:
    srv = socket.create_server(('127.0.0.1', 0))
    srv.settimeout(5)
    with open(os.path.join(t, 'link.json'), 'w') as f:
        json.dump(dict(good, port=srv.getsockname()[1]), f)
    rec = lambda k, x: k.encode() + struct.pack('<I', len(x)) + x                                                       # noqa: E731
    frame = lambda i, **o: rec('F', json.dumps(dict({'beat': i / 10, 'bpm': 120, 'into': i / 10, 'pos': i / 10, 'sec': 0, 'run': True, 'ch': {'kick': 0}, 'hits': [['kick', .5]]}, **o)).encode())     # noqa: E731
    odd = rec('F', b'[]') + rec('F', b'{"ch": 5}') + frame(0, beat='x', bpm=float('nan'), hits=[['kick', 2], ['cow', 1], 'x', [[], 1]][:3], spec='no') + rec('Z', b'from the future') + rec('S', b'[1]') + rec('A', b'\x00\x02') + rec('A', b'\x01\x02\x00\x00' + struct.pack('<f', 8000) + b'\x00' * 4)
    wire = b''.join(frame(i) for i in range(1, 41))

    def play():
        for how in (b'HTTP/1.1 403 Forbidden\r\n\r\nno', b'hello', b'HTTP/1.1 200 OK\r\n\r\nF\xff\xff\xff\xff', b'HTTP/1.1 200 OK\r\n\r\nF\x03\x00\x00\x00{{{', b'HTTP/1.1 200 OK\r\n\r\n' + odd + wire):
            c = srv.accept()[0]
            c.recv(4096)
            for i in range(0, len(how), 333):
                c.sendall(how[i:i + 333])
                time.sleep(.0005)
            if how.endswith(wire):
                time.sleep(.5)
            c.close()
    threading.Thread(target=play, daemon=True).start()
    e = Ear(folder=t).start()
    n = None
    total = 0
    end = time.monotonic() + 6
    while time.monotonic() < end and total < 41:
        n = e.take()
        total += len(n.hits) if n else 0
        time.sleep(.05)
    check(total == 41 and 0 <= n.ch['kick'] <= 1, 'nonsense on the line does no harm, and records cut anywhere are put together', '%d hits' % total)
    e.stop()
    srv.close()
print('link: %d passed, %d failed' % (daw.passed, daw.fails))
sys.exit(daw.fails > 0)
