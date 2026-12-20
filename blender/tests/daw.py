"""The real Chimera DAW for tests: no window, no sound, no plug-ins, a home folder of its own and a song we know by heart.
Also `check`, which the tests count with."""
import atexit
import base64
import json
import os
import shutil
import socket
import struct
import subprocess
import tempfile
import threading
import time

fails = passed = 0


def check(ok, what, more=''):
    global fails, passed
    fails += not ok
    passed += bool(ok)
    print('%s  %s%s' % ('pass' if ok else 'FAIL', what, '  (%s)' % (more,) if more != '' else ''), flush=True)
    return ok


def until(what, seconds=8.0, step=.02):
    """What it says once it says something, or None when the time is up."""
    end = time.monotonic() + seconds
    while True:
        x = what()
        if x or time.monotonic() > end:
            return x
        time.sleep(step)


# A kick on every beat, a snare on two and four, hats on the eighths, a bass, a synth. Two bars of build, eight of drop
def _lane(*hits):
    return {'len': 16, 'turn': 0, 'mute': 0, 's': [[i, 1, v, 100, 0, d, g, 0] for i, v, d, g in hits]}


def tune():
    none = _lane()
    rest = [[none] * 8] * 7
    kit = [[_lane(*[(i, 95, 0, 2) for i in (0, 4, 8, 12)]), _lane((4, 90, 0, 2), (12, 90, 0, 2)), none,
            _lane(*[(i, 70, 0, 2) for i in range(0, 16, 2)])] + [none] * 4] + rest
    bass = [[_lane((0, 90, 0, 12), (8, 90, 3, 6))] + [none] * 7] + rest
    synth = [[_lane((2, 90, 7, 3), (10, 90, 4, 3))] + [none] * 7] + rest

    def sec(i, name, kind, bars, energy):
        return {'id': i, 'name': name, 'kind': kind, 'bars': bars, 'letter': [0, 0, 0] + [-1] * 29, 'mac': [energy] + [.5] * 7,
                'end': [energy] + [.5] * 7, 'root': 5, 'scale': 0}
    return {'chimera': 1, 'title': 'Known Song', 'bpm': 174, 'follow': True,
            'sec': [sec(1, 'UP', 1, 2, .5), sec(2, 'THE DROP', 2, 8, .8)],
            'heads': [{'slot': 0, 'type': 1, 'name': 'KIT', 'letters': kit}, {'slot': 1, 'type': 2, 'name': 'LOW', 'letters': bass},
                      {'slot': 2, 'type': 3, 'name': 'LEAD', 'letters': synth}]}


class Daw:
    def __init__(self, binary, folder=None):
        self.binary, self.p, self._ws = binary, None, None
        self.home = tempfile.mkdtemp(prefix='daw-', dir=folder)
        with open(os.path.join(self.home, 'autosave.chimeradaw'), 'w') as f:
            json.dump(tune(), f)
        self.note = os.path.join(self.home, 'link.json')
        atexit.register(self.away)

    def open(self):
        self.close()                                                    # never two in one home
        env = dict(os.environ, CHIMERA_DAW_HOME=self.home)
        self.p = subprocess.Popen([self.binary, '--headless', '--null-audio', '--no-plugins', '--port', '0', '--token', 't'], env=env,
                                  stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        if not until(lambda: os.path.exists(self.note) and json.load(open(self.note)).get('pid') == self.p.pid, 10):
            raise RuntimeError('Chimera DAW did not open')
        self.port = json.load(open(self.note))['port']
        return self

    def close(self):
        p, self.p = self.p, None
        if self._ws:
            self._ws.close()
            self._ws = None
        if p is not None:
            p.terminate()
            try:
                p.wait(8)
            except subprocess.TimeoutExpired:
                p.kill()
                p.wait(2)

    def away(self):
        self.close()
        shutil.rmtree(self.home, ignore_errors=True)
        atexit.unregister(self.away)

    def say(self, **command):
        """Press one of its buttons: say(c='run', on=0)."""
        if self._ws is None:
            s = socket.create_connection(('127.0.0.1', self.port), 3)
            s.sendall(('GET /ws?k=t HTTP/1.1\r\nHost: 127.0.0.1:%d\r\nOrigin: http://127.0.0.1:%d\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n'
                       'Sec-WebSocket-Key: %s\r\nSec-WebSocket-Version: 13\r\n\r\n' % (self.port, self.port, base64.b64encode(os.urandom(16)).decode())).encode())
            head = b''
            while b'\r\n\r\n' not in head:
                head += s.recv(1) or b'\r\n\r\n'
            self._ws = s
            self.heard = []
            threading.Thread(target=self._read, args=(s,), daemon=True).start()
        d, m = json.dumps(command).encode(), os.urandom(4)
        n = bytes([0x80 | len(d)]) if len(d) < 126 else bytes([0x80 | 126]) + struct.pack('>H', len(d))
        self._ws.sendall(bytes([0x81]) + n + m + bytes(c ^ m[i % 4] for i, c in enumerate(d)))

    def _read(self, s):                     # what it answers. Only the short words are kept
        buf = b''
        try:
            while True:
                more = s.recv(1 << 16)
                if not more:
                    return
                buf += more
                while len(buf) >= 2:
                    n, at = buf[1] & 127, 2
                    if n == 126:
                        if len(buf) < 4:
                            break
                        n, at = struct.unpack('>H', buf[2:4])[0], 4
                    elif n == 127:
                        if len(buf) < 10:
                            break
                        n, at = struct.unpack('>Q', buf[2:10])[0], 10
                    if len(buf) < at + n:
                        break
                    if buf[0] & 15 == 1 and n < 4000:
                        self.heard.append(json.loads(buf[at:at + n]))
                    buf = buf[at + n:]
        except (OSError, ValueError):
            pass
