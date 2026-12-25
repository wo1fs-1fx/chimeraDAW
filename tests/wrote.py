# How much the copies of the app that the tests start write to the disk, as macOS itself counts it (proc_pid_rusage, ri_logical_writes). A test that writes a gigabyte looks like any other one, and a hundred runs of it fill a disk.
#   python3 -I tests/wrote.py run [MOST] COMMAND…          runs a test, and says it for every copy of the app that was started meanwhile below it
#   python3 -I tests/wrote.py watch BINARY LIST PID        looks on while the process PID is there, and writes a line into LIST for every copy that ends (tests/run.sh, tests/window.sh)
#   python3 -I tests/wrote.py say LIST MOST                what stands in LIST, the most of it first, and a FAIL for each test above MOST megabytes
# It looks five times a second: the last moment of a copy is missed, which is no more than a few megabytes. What is cloned costs nothing, and isn't counted
import ctypes, os, re, subprocess, sys, time
L = ctypes.CDLL('/usr/lib/libproc.dylib')
class RU(ctypes.Structure): _fields_ = [('uuid', ctypes.c_uint8 * 16)] + [(f'v{i}', ctypes.c_uint64) for i in range(60)]          # rusage_info_v4: v8 when it was started, v17 what reached the disk, v27 what was written
def pids(): b = (ctypes.c_int * 16384)(); k = L.proc_listpids(1, 0, b, ctypes.sizeof(b)); return [p for p in b[:k // 4] if p > 1]
def path(p): b = ctypes.create_string_buffer(4096); return b.value.decode('utf-8', 'replace') if L.proc_pidpath(p, b, 4096) > 0 else ''
def use(p): u = RU(); return (u.v27, u.v17, u.v8) if L.proc_pid_rusage(p, 4, ctypes.byref(u)) == 0 else None
def ps(p, what): return subprocess.run(['/bin/ps', '-o', what + '=', '-p', str(p)], capture_output=True, text=True).stdout.strip()
def over(p): v = ps(p, 'ppid'); return int(v) if v.isdigit() else 0
def there(p):
    try: os.kill(p, 0); return True
    except PermissionError: return True
    except OSError: return False
# Which test it belongs to: the script that started it, and its part. A window test says it in the environment of the app
def whose(p):
    q = p
    for _ in range(6):
        q = over(q)
        if q < 2: break
        c = ps(q, 'command'); m = re.search(r'(?:^|/)(?:node|python3?|Python)\S*(?: -\S+)* \S*?([\w.-]+)\.(?:mjs|py|js)\b(.*)', c)
        if m and m[1] != 'wrote': more = re.sub(r'\S*/?Chimera DAW(\.app\S*(?: DAW)?)?|/\S+', ' ', m[2]); return (m[1] + ' ' + ' '.join(more.split()))[:60].strip()
    m = re.search(r'CHIMERA_DAW_UITEST=(\S+)', subprocess.run(['/bin/ps', '-E', '-ww', '-o', 'command=', '-p', str(p)], capture_output=True, text=True).stdout); return os.path.basename(m[1]) if m else 'nobody says whose'
def below(p, top):
    for _ in range(12):
        if p == top: return True
        p = over(p)
        if p < 2: return False
    return False
def watch(mine, go, told):
    live, seen = {}, {}
    def ended(k): u, who = live.pop(k); told(u, who)
    while True:
        on = go(); now = set(); all = pids()
        for p in all:
            n = seen.get(p, 0)
            if n < 0: continue
            u = use(p)
            if not u: seen[p] = n + 1 if n < 3 else -1; continue
            if n < 100:          # three looks at everybody new: a shell becomes the app a moment after it was started
                if path(p) and mine(p): seen[p] = 100; live[(p, u[2])] = (u, whose(p))
                else: seen[p] = n + 1 if n < 3 else -1; continue
            now.add((p, u[2])); live[(p, u[2])] = (u, live.get((p, u[2]), (0, '?'))[1])
        for k in [k for k in live if k not in now]: ended(k)
        for p in set(seen) - set(all): del seen[p]
        if not on:
            for k in list(live): ended(k)
            return
        time.sleep(.2)
def main(a):
    if a[0] == 'watch':
        binary, out, top = os.path.realpath(a[1]), a[2], int(a[3])
        if there(top): f = open(out, 'a', buffering=1); watch(lambda p: os.path.realpath(path(p)) == binary, lambda: there(top), lambda u, who: f.write(f'{u[0] / 1e6:.1f}\t{u[1] / 1e6:.1f}\t{who}\n'))
        return 0
    if a[0] == 'run':
        most = float(a[1]) if re.fullmatch(r'[\d.]+', a[1]) else 0; c = subprocess.Popen(a[2 if most else 1:]); l = []; watch(lambda p: path(p).endswith('/MacOS/Chimera DAW') and below(p, c.pid), lambda: c.poll() is None, lambda u, who: l.append((u[0] / 1e6, u[1] / 1e6, who))); say(l, most); return c.returncode
    time.sleep(.5); l = []          # the last of them has only just ended
    if os.path.exists(a[1]):
        for x in open(a[1]):
            m = x.rstrip('\n').split('\t')
            if len(m) == 3: l.append((float(m[0]), float(m[1]), m[2]))
    return say(l, float(a[2])) if l else 0
def say(l, most):
    by = {}
    for mb, disk, who in l: q = by.setdefault(who, [0, 0, 0]); q[0] += mb; q[1] += disk; q[2] += 1
    top = sorted(by.items(), key=lambda q: -q[1][0]); bad = [q for q in top if most and q[1][0] > most]
    for who, (mb, disk, n) in bad: print(f'FAIL  written: {who} wrote {mb:.0f} MB to the disk, more than the {most:.0f} a test may write')
    print(f'{"FAIL" if bad else "pass"}  written: {sum(q[1][0] for q in top) / 1000:.1f} GB in all by {len(l)} copies of the app; the most by ' + ', '.join(f'{who} ({q[0]:.0f} MB)' for who, q in top[:4])); return 1 if bad else 0
sys.exit(main(sys.argv[1:]) if len(sys.argv) > 2 else print(__doc__ or open(__file__).read().split('\nimport')[0]) or 1)
