# The link, read the way the Blender add-on reads it, from the real app without a window or a sound.
#   python3 tests/link.py [path to the app's binary]
import base64, json, math, os, shutil, socket, struct, subprocess, sys, tempfile, time
BIN = sys.argv[1] if len(sys.argv) > 1 else 'dist/Chimera DAW.app/Contents/MacOS/Chimera DAW'; home = tempfile.mkdtemp(prefix='chimera-daw-link-'); fails = 0


def check(ok, what, more=''):
    global fails; print(f"{'pass' if ok else 'FAIL'}  link: {what}{f'  ({more})' if more != '' else ''}"); fails += not ok


def door(j, ask, key=None, extra=''):
    s = socket.create_connection((j['host'], j['port']), 3); s.sendall(f"GET /link?k={key or j['key']}{ask} HTTP/1.1\r\nHost: {j['host']}:{j['port']}\r\n{extra}\r\n".encode()); b = b''
    while b'\r\n\r\n' not in b:
        x = s.recv(1)
        if not x: break
        b += x
    return s, b.split(b'\r\n')[0].decode()


def records(s, seconds):                                        # -> [(when, type, payload)]
    out, b, end = [], b'', time.time() + seconds; s.settimeout(.5)
    while time.time() < end:
        try: x = s.recv(1 << 16)
        except socket.timeout: continue
        if not x: break
        b += x
        while len(b) >= 5:
            n = struct.unpack('<I', b[1:5])[0]
            if len(b) < 5 + n: break
            out.append((time.time(), chr(b[0]), b[5:5 + n])); b = b[5 + n:]
    return out


def button(port, *commands):                                    # presses buttons of the app, a moment apart
    s = socket.create_connection(('127.0.0.1', port), 3); s.sendall(f"GET /ws?k=t HTTP/1.1\r\nHost: 127.0.0.1:{port}\r\nOrigin: http://127.0.0.1:{port}\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: {base64.b64encode(os.urandom(16)).decode()}\r\nSec-WebSocket-Version: 13\r\n\r\n".encode()); s.recv(1 << 16)
    for c in commands:
        if not isinstance(c, dict): time.sleep(c); continue
        d, m = json.dumps(c).encode(), os.urandom(4); s.sendall(bytes([0x81, 0x80 | len(d)]) + m + bytes(x ^ m[i % 4] for i, x in enumerate(d)))
    return s


def start(*more):
    global p; p = subprocess.Popen([BIN, '--headless', '--null-audio', '--no-plugins', '--token', 't', '--web', 'web', *more], env={**os.environ, 'CHIMERA_DAW_HOME': home}, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL); f = os.path.join(home, 'link.json'); t = time.time()
    while not os.path.exists(f) and time.time() - t < 8: time.sleep(.05)
    return json.load(open(f))


# a small song we know: a kick on every beat, snares on two and four, a bass, and a drop after a build
lane = lambda *q: {'len': 16, 'turn': 0, 'mute': 0, 's': [[i, 1, v, 100, 0, d, g, 0] for i, v, d, g in q]}; none = lane(); kit = [[lane(*[(i, 95, 0, 2) for i in (0, 4, 8, 12)]), lane((4, 90, 0, 2), (12, 90, 0, 2)), none, lane(*[(i, 70, 0, 2) for i in range(0, 16, 2)])] + [none] * 4] + [[none] * 8] * 7
bass = [[lane((0, 90, 0, 12), (8, 90, 3, 6))] + [none] * 7] + [[none] * 8] * 7; sec = lambda i, n, k, b: {'id': i, 'name': n, 'kind': k, 'bars': b, 'letter': [0, 0] + [-1] * 30, 'mac': [.8] + [.5] * 7, 'end': [.8] + [.5] * 7, 'root': 5, 'scale': 0}
json.dump({'chimera': 1, 'title': 'Link', 'bpm': 174, 'follow': True, 'sec': [sec(1, 'UP', 1, 2), sec(2, 'THE DROP', 2, 8)], 'heads': [{'slot': 0, 'type': 1, 'name': 'KIT', 'letters': kit}, {'slot': 1, 'type': 2, 'name': 'LOW', 'letters': bass}]}, open(os.path.join(home, 'autosave.chimeradaw'), 'w'))
p = None
try:
    j = start(); f = os.path.join(home, 'link.json'); check(j['app'] == 'Chimera DAW' and j['pid'] == p.pid, 'the app says where the door is'); check(os.stat(f).st_mode & 0o777 == 0o600, 'and only you can read that'); s, a = door(j, '', key='0' * 36); check('403' in a, 'the wrong key opens nothing', a); s.close(); s, a = door(j, '', extra='Origin: http://example.com\r\n'); check('403' in a, 'nor does a web page, even with the right one'); s.close()
    time.sleep(1.0); s, a = door(j, '&audio=mix,parts'); check('200' in a, 'the right one does'); r = records(s, 6); s.close(); S = [json.loads(x) for _, k, x in r if k == 'S']; F = [json.loads(x) for _, k, x in r if k == 'F']; A = [x for _, k, x in r if k == 'A']
    check(len(S) >= 1 and S[0]['title'] == 'Link' and [(q['name'], q['kind'], q['at'], q['bars']) for q in S[0]['sections']] == [('UP', 'build', 0, 2), ('THE DROP', 'drop', 8, 8)] and abs(S[0]['bpm'] - 174) < .01, 'first the song: its tempo, sections and parts', f"{len(S[0]['sections'])} sections, {', '.join(sorted({q['role'] for q in S[0]['parts']}))}"); hz = len(F) / 6; check(hz > 50, 'then how it goes, sixty times a second', f'{hz:.0f} a second')
    b = [q['beat'] for q in F]; check(all(y >= x - 1e-6 for x, y in zip(b, b[1:])), 'the beat never goes back'); rate = (b[-1] - b[0]) / (r[-1][0] - r[0][0]) * 60; check(abs(rate - 174) < 3, 'and runs at the tempo of the song', f'{rate:.1f}')
    ch = F[-1]['ch']; need = ['kick', 'snare', 'hats', 'drums', 'bass', 'vocals', 'synth', 'other', 'fx', 'mix', 'beat_pulse', 'bar_pulse', 'energy', 'drop', 'build', 'duck', 'section']; check(all(k in ch for k in need), 'every channel is there'); check(all(0 <= q['ch'][k] <= 1 for q in F for k in need if k != 'section'), 'and between 0 and 1')
    kicks = [(q['beat'], v) for q in F for h, v in q['hits'] if h == 'kick']; check(len(kicks) >= 4 and F[0]['exact'], 'it tells of every kick', f'{len(kicks)} kicks'); off = max(abs(k * 4 - round(k * 4)) / 4 for k, _ in kicks); check(off < .13, 'within a picture of when it sounds', f'{off:.3f} beats at most'); up, dr = [q for q in F if q['sec'] == 0], [q for q in F if q['sec'] == 1]; check(dr and all(q['ch']['drop'] == 1 and q['ch']['build'] == 0 for q in dr) and all(q['ch']['drop'] == 0 for q in up), 'it knows a drop when it plays one', f'{len(up)} before, {len(dr)} in it'); check(len(F[0]['spec']) == 64 and max(max(q['spec']) for q in F) > 60, 'with its spectrum'); check(all(len(q['bands']) == 16 for q in F) and max(max(q['bands']) for q in F) > 100, 'also in sixteen bands, as in a written song'); fx = max(max(map(abs, struct.unpack(f'<{(len(x) - 8) // 4}f', x[8:]))) for x in A if x[0] == 6); check(fx > .003 and max(q['ch']['fx'] for q in F) == 0, 'the reverb sounds with the effects, but does not count as one', f'peak {fx:.3f}'); check(not F[0]['hits'], 'nothing is told of what was struck before')
    mix = b''.join(x[8:] for x in A if x[0] == 0); n = len(mix) // 8; sr = struct.unpack('<f', next(x for x in A if x[0] == 0)[4:8])[0]; check(sr == 48000 and abs(n / 6 / 48000 - 1) < .04, 'the mix arrives whole', f'{n / 6 / 1000:.1f} kHz'); v = struct.unpack(f'<{n * 2}f', mix); pk = max(abs(x) for x in v); check(.05 < pk <= 1.01, 'and it is the music', f'peak {pk:.2f}'); parts = {x[0] for x in A}; check({1, 2}.issubset(parts), 'and so do the parts', sorted(parts)); bass = [x for x in A if x[0] == 2]; check(struct.unpack('<f', bass[0][4:8])[0] == 8000 and abs(sum(len(x) - 8 for x in bass) / 4 / 6 / 8000 - 1) < .05, 'at 8 kHz each')
    # stopped and started again, what it says is still where the music is
    w = button(j['port'], {'c': 'run', 'on': 0}, .37, {'c': 'run', 'on': 1}); s, _ = door(j, ''); r = records(s, 3); s.close(); w.close(); F = [json.loads(x) for _, k, x in r if k == 'F']; run = [q for q in F if q['run']]; off = [abs(q['ch']['beat_pulse'] - math.exp(-4.5 * (q['into'] % 1))) for q in run if .05 < q['into'] % 1 < .95]; kicks = [q['into'] for q in run for h, _ in q['hits'] if h == 'kick']; check(len(run) > 100 and max(off) < .12 and len(kicks) >= 4 and max(abs(k - round(k)) for k in kicks) < .13, 'stopped and started again, the pulse is still on the kicks', f'{max(off):.3f} off at most, {len(kicks)} kicks')
    # one that stops reading holds up nobody; one that leaves is forgotten
    slow, _ = door(j, '&audio=mix,parts'); time.sleep(3); s, _ = door(j, ''); r = records(s, 2); check(sum(k == 'F' for _, k, _ in r) > 90 and not any(k == 'A' for _, k, _ in r), 'one that falls asleep holds nobody up, and one that asks for no sound gets none'); s.close(); slow.close()
    p.terminate(); p.wait(8); check(not os.path.exists(f), 'and when the app closes, the door is gone')
    # on wireless headphones the music is heard later than it is made: then all of it is said later
    j = start('--late', '.2'); time.sleep(.6); s, _ = door(j, '&audio=parts'); r = records(s, 6); s.close(); q = None; F, on, was = [], [], 0.
    for _, k, x in r:
        if k == 'A' and x[0] == 1: v = struct.unpack(f'<{(len(x) - 8) // 4}f', x[8:]); now = max(map(abs, v)); on += [len(F)] if now > .42 and was < .3 else []; was = now
        if k == 'F': F.append(json.loads(x))
    kicks = [q['beat'] for q in F for h, _ in q['hits'] if h == 'kick']; snd = [F[i]['beat'] for i in on if i < len(F)]; check(len(kicks) >= 8 and max(abs(k - round(k)) for k in kicks) < .13, 'on speakers that are a fifth of a second late, a kick is told when it is heard', f'{max(abs(k - round(k)) for k in kicks):.3f} beats off at most'); check(len(snd) >= 6 and sum(abs(k - round(k)) < .14 for k in snd) > len(snd) * .8, 'and so is its sound', f'{len(snd)} heard'); turn = [(x, y) for x, y in zip(F, F[1:]) if x['sec'] != y['sec']]; check(turn and all(y['into'] < .13 and y['ch']['drop'] == (y['sec'] == 1) for x, y in turn), 'and so is the drop', f"{turn[0][1]['into']:.3f} beats in" if turn else 'no change seen')
    p.terminate(); p.wait(8)
except Exception as e: check(False, 'it ran to the end', repr(e))
finally:
    p and p.kill(); shutil.rmtree(home, ignore_errors=True)
print(f'\n{fails} FAILED' if fails else '\nall passed'); sys.exit(fails > 0)
