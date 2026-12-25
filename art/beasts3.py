# The creatures of the instruments, LEVIATHAN to CLAW. Everything beasts.py says about how a thing is made is true here as well, and its tools are used:
#   /Applications/Blender.app/Contents/MacOS/Blender -b --factory-startup -t 3 -P art/beasts3.py -- web/art/gear3.bin [--only maw,harpy] [--fine .45] [--bake 96] [--look DIR]
# Each has a file of its own, art/third/<name>.py, so that several can be worked on side by side: one function marked @piece, by the name of the creature. A file that isn't there is left out.
#   --only  makes these anew and leaves the others in the file as they are. Without it all of them are made, and nothing else is in the file afterwards
#   --fine  how finely a carved thing is looked at: .45 of a unit is what the app has, .9 is for trying something out and takes a quarter of the time
#   --bake  how many rays each point sends out to learn how much of the sky it sees, and whether it sits on an edge or in a groove: 96 for the app, 0: every point sees everything and lies flat
# The page reads the file after gear.bin and gear2.bin; what has a name that is in one of those already takes its place (HARPY, BASILISK).
# The bones of a creature, by name and in their order, and the numbers of its lights are what web/js/poses3.js moves and lights: neither changes alone.
import os, sys, glob, time, types, fcntl, hashlib, traceback, importlib.util
sys.dont_write_bytecode = True; HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE); sys.modules['beasts3'] = sys.modules[__name__]          # so that `from beasts3 import *` in a creature's file means this one, and not a second one
import kit, beasts
from beasts import *

NAMES = ('leviathan', 'brontes', 'hammer', 'serpent', 'harpy', 'basilisk', 'omen', 'maw', 'breath', 'hollow', 'claw'); THIRD = os.environ.get('THIRD', os.path.join(HERE, 'third')); PARTS = os.environ.get('PARTS', os.path.join(os.environ.get('TMPDIR', '/tmp'), 'chimera-daw-art', 'parts'))
BONE, IRON = 21, 22                                              # two more things a face can be made of: old bone, and iron that rusts. How far a point of them stands out lies where others have their uv
FINE, RAYS, NOW = .45, 96, ''; MAKE.clear(); beasts.POOL = ThreadPoolExecutor(int(os.environ.get('THREADS', 2)))          # two threads: somebody may be working on this Mac
rad = math.radians
lit = lambda p, glow: (p.glow.__setitem__(p.mat == LIGHT, glow), p)[1]          # which of the lights it is
OVAL, RIDGE, LENS = (lambda f=1.0: lambda u, v, t, r: oval(u, v, r, r * F4(f))), (lambda f=.6: lambda u, v, t, r: ridge(u, v, r, r * F4(f))), (lambda f=.3: lambda u, v, t, r: lens(u, v, r, r * F4(f)))          # sections for a Worm: round, with a spine, like a blade. f: how thick it is for its width


def fresh(): sc = kit.fresh(); sc.cycles.device = 'CPU'; sc.render.threads_mode = 'FIXED'; sc.render.threads = 3; return sc
def cast(f, lo, hi, tris, vox=.45, **k): return beasts.cast(f, lo, hi, tris, vox * FINE / .45, **k)          # as in beasts.py, but as fine as was asked for


def posed(e, r, pose):                                           # as in beasts.py, but a bone may hang on one that hangs on another
    V, N = places(e, r), unocta(r['n']); at = lambda b: pose.get(b) if isinstance(pose, dict) else pose
    for b, bone in enumerate(e['bones']):
        k = r['bone'] == b
        if not b or not k.any(): continue
        while True:
            if at(b) is not None: V[k], N[k] = swing(bone, V[k], at(b), N[k])
            if 'parent' not in bone: break
            b = bone['parent']; bone = e['bones'][b]
    return V, N


# ================================================================== two more shapes
def forged(pts, wide, thick=.42, up=(0, 0, 1), n=20, mat=IRON, back=.5, groove=.45, at=None, glow=0):          # a tongue of iron: two ridges with a groove between them, and a narrow flat along either edge
    def sec(t, r): w, h, e = max(r, .12), max(r * thick, .10), min(.35, r * .2); return np.array([(w, -e), (w, e), (w * .55, h), (0, h * groove), (-w * .55, h), (-w, e), (-w, -e), (0, -h * back)])
    wide = even(np.linspace(0, 1, len(wide)), wide, np.linspace(0, 1, len(pts))); return sweep(pts, wide, sec, n, up, mat, glow, (True, True), at=1 - (1 - np.linspace(0, 1, n)) ** 1.1 if at is None else at)
def whorl(base, way, long, turn, late=1.7, n=11, lift=0.0, small=.55):          # a line that rolls itself up. way: where it sets out, in degrees; turn: how far it turns on its way, most of it late
    P = [A(*base)]; t = np.linspace(0, 1, n); s = 1 - (1 - small) * t; s = s / s[:-1].sum() * long
    for i in range(n - 1): h = rad(way + turn * ((t[i] + t[i + 1]) / 2) ** late); P.append(P[-1] + A(math.cos(h), math.sin(h), 0) * s[i] + A(0, 0, lift / (n - 1)))
    return P


# ================================================================== a carved part is worked out once
def signed(x, h, seen):                                          # all that a result hangs on: what a function does, what it holds on to, and what it calls, down to the last number
    if x is None or isinstance(x, (bool, int, float, complex, str, bytes, np.generic)): h.update(repr(x).encode()); return
    if id(x) in seen: return
    seen[id(x)] = x; inner = lambda c: set(c.co_names).union(*[inner(q) for q in c.co_consts if isinstance(q, types.CodeType)])
    if isinstance(x, np.ndarray): h.update(f'{x.dtype}{x.shape}'.encode() + np.ascontiguousarray(x).tobytes())
    elif isinstance(x, (list, tuple)): h.update(b'('); [signed(q, h, seen) for q in x]; h.update(b')')
    elif isinstance(x, (set, frozenset)): h.update(repr(sorted(map(repr, x))).encode())
    elif isinstance(x, dict): [signed(q, h, seen) for kv in x.items() for q in kv]
    elif isinstance(x, types.CodeType): h.update(x.co_code + repr((x.co_names, x.co_varnames, x.co_freevars)).encode()); [signed(q, h, seen) for q in x.co_consts]
    elif isinstance(x, types.FunctionType):
        signed(x.__code__, h, seen); signed(x.__defaults__, h, seen); signed(x.__kwdefaults__, h, seen)
        for c in x.__closure__ or ():
            try: signed(c.cell_contents, h, seen)
            except ValueError: pass
        for n in sorted(inner(x.__code__)):
            if n in x.__globals__: signed(x.__globals__[n], h, seen)
    elif isinstance(x, type): h.update(x.__qualname__.encode()); [signed(q, h, seen) for k, q in sorted(vars(x).items()) if isinstance(q, types.FunctionType)] if x.__module__ in ('beasts', 'beasts3', '__main__') else None
    else:
        h.update(type(x).__qualname__.encode())
        if type(x).__module__ in ('beasts', 'beasts3', '__main__'): signed(type(x), h, seen); [signed(getattr(x, k, None), h, seen) for k in (getattr(x, '__slots__', None) or sorted(vars(x)))]


def kept(name, make):                                            # kept('skull', lambda: cast(skull, ...)): read from a file if the same thing was carved before, as finely. A tooth can be moved without carving the skull again; whatever the carving itself uses is noticed when it changes
    h = hashlib.sha1(); signed(make, h, {}); of = f'{PARTS}/{NOW}-{name}-{FINE:g}-'.replace(' ', '_'); p = of + h.hexdigest()[:12] + '.npz'
    if not os.path.exists(p):
        t = time.time(); q = make(); q = join(*q) if isinstance(q, (list, tuple)) else q; os.makedirs(PARTS, exist_ok=True); np.savez(p + '.new.npz', V=q.V, F=q.F, N=q.normals(), mat=q.mat, glow=q.glow, **({} if q.UV is None else {'UV': q.UV})); os.replace(p + '.new.npz', p); print(f'   carved {NOW} {name}: {len(q.F)} triangles, {time.time() - t:.0f} s', flush=True)
        for old in sorted(glob.glob(glob.escape(of) + '*.npz'), key=os.path.getmtime)[:-4]: os.remove(old)
    os.utime(p); z = np.load(p); return Part(z['V'], z['F'], z['mat'], z['glow'], z['N'], z['UV'] if 'UV' in z else None)


# ================================================================== the sky, and what is worn
def spread(n): k = (np.arange(n) + .5) / n; a = np.arange(n) * math.pi * (3 - math.sqrt(5)); return np.stack([np.cos(a) * np.sqrt(k), np.sin(a) * np.sqrt(k), np.sqrt(1 - k)], 1)          # n ways up, as evenly as they go, more of them where they count for more
def rays(N, n):                                                 # the same for every point, around the way it faces, each time turned a little further
    z = unit(N); x = unit(np.cross(np.where(np.abs(z[:, 1:2]) < .9, A(0, 1, 0), A(1, 0, 0)), z)); y = np.cross(z, x); a = np.arange(len(z)) * 2.399963; c, s = np.cos(a)[:, None], np.sin(a)[:, None]; return np.einsum('kj,njl->nkl', spread(n), np.stack([x * c + y * s, y * c - x * s, z], 1))
def evened(c, i, times, keep=.55):                               # a little like its neighbours: no speckles
    E = np.concatenate([i[:, [0, 1]], i[:, [1, 2]], i[:, [2, 0]]]); a, b = np.r_[E[:, 0], E[:, 1]], np.r_[E[:, 1], E[:, 0]]; n = np.bincount(a, minlength=len(c))
    for _ in range(times): c = np.where(n > 0, c * keep + (1 - keep) * np.bincount(a, c[b], len(c)) / np.maximum(n, 1), c)
    return c


def shadows(e, r, i, deep, pose=.5):                             # how much of the sky every point sees, as beasts.py has it from Cycles, but with rays of our own: one thread, a few seconds
    if not RAYS: return np.full(len(r), 255.0)
    from mathutils.bvhtree import BVHTree
    V, N = posed(e, r, pose); V = V.copy(); far = max(5, min(36, max(e['box'][3] - e['box'][0], e['box'][4] - e['box'][1]) * .2)); P, F = V, i
    if not deep: V[:, 2] = np.maximum(V[:, 2], .12); P, F = np.concatenate([V, [(-600, -600, 0), (600, -600, 0), (600, 600, 0), (-600, 600, 0)]]), np.concatenate([i, len(V) + np.array([(0, 1, 2), (0, 2, 3)])])          # it stands on its plate
    t = BVHTree.FromPolygons(P.tolist(), F.tolist()); hit = t.ray_cast; O, D = (V + N * .06).tolist(), rays(N, RAYS); c = np.array([sum(hit(o, d, far)[0] is None for d in w.tolist()) for o, w in zip(O, D)]) / RAYS
    return np.clip(np.round(evened(c, i, 2) * 255), 0, 255)


def worn(e, r, i, wide=6.0):                                     # whether a point of bone or iron sits on an edge (up to 255), lies flat (128) or in a groove (down to 0): the page polishes the one and leaves its dirt in the other. An edge is where a ray into the thing soon comes out again, a groove where one away from it soon meets it
    k = np.nonzero(np.isin(r['mat'], (BONE, IRON)))[0]; r['uv'][k] = (128, 0)
    if not RAYS or not len(k): return
    from mathutils.bvhtree import BVHTree
    V, N = posed(e, r, None); hit = BVHTree.FromPolygons(V.tolist(), i.tolist()).ray_cast; n = max(24, RAYS // 3); c = np.zeros(len(r))
    for sg in (1, -1):
        for j, o, m, w in zip(k, (V + N * .06 * sg)[k].tolist(), N[k].tolist(), rays(N[k] * sg, n)):
            q = 0
            for d in w.tolist():
                h = hit(o, d, wide)
                if h[0] is not None and (h[1][0] * m[0] + h[1][1] * m[1] + h[1][2] * m[2]) > -.35: q += 1          # the far side of a thin thing is no edge
            c[j] -= sg * q / n
    c = evened(c, i, 1); r['uv'][k, 0] = np.clip(np.round(128 + 127 * np.clip(c[k] * 2.4, -1, 1)), 0, 255)


def build(name):                                                 # as in beasts.py, and what the page can't draw is said here and not found out later
    e, r, i = beasts.build(name); t = time.time(); worn(e, r, i); B, bad = e['bones'], []
    if len(B) > 32: bad.append(f'{len(B)} bones with the still one, and 32 is the most')
    if e['glows'] > 16: bad.append(f'{e["glows"]} lights, and 16 is the most')
    if len(r) >= 65536: bad.append(f'{len(r)} points, and 65535 is the most')
    bad += [f'{b["name"]} hangs on {B[b["parent"]]["name"]}, which has to come before it' for k, b in enumerate(B) if b.get('parent', -1) >= k]; bad += [f'nothing is on the bone {b["name"]}' for k, b in enumerate(B) if k and not (r['bone'] == k).any()]
    print(f'   {name}: {(len(r) * 16 + i.nbytes) / 1048576:.2f} MB, {e["glows"]} lights' + (''.join('\n   WRONG: ' + b for b in bad)), flush=True); return e, r, i


# ================================================================== the file
def lay(path, made, others):                                     # into the file. Somebody else may be at it as well: what they have put there in the meantime stays, and the folder is locked for the moment it takes
    os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True); d = os.open(os.path.dirname(os.path.abspath(path)), os.O_RDONLY); fcntl.flock(d, fcntl.LOCK_EX); have = load(path) if others and os.path.exists(path) else {}; have.update(made); was = dict(MAKE); MAKE.clear(); MAKE.update((n, None) for n in [*[n for n in NAMES if n in have], *[n for n in have if n not in NAMES]])
    try: save(path, have)
    finally: MAKE.clear(); MAKE.update(was); os.close(d)


def look(path, out, names):                                      # beasts.py knows how to take their pictures, but not bone and iron: here they stand before the ten things it knows
    load_, mesh_ = beasts.load, beasts.solid_mesh
    def load(p):
        P = load_(p)
        for e, r, i in P.values(): r['mat'] = np.where(r['mat'] == BONE, 0, np.where(r['mat'] == IRON, 1, r['mat'] + 2))
        return P
    def solid_mesh(name, V, F, N=None):
        me = mesh_(name, V, F, N)
        if name in names: me.materials.append(kit.mat('bone', (.42, .34, .23), 0, .42)); me.materials.append(kit.mat('iron', (.07, .045, .035), .6, .45))
        return me
    beasts.load, beasts.solid_mesh = load, solid_mesh
    try: beasts.look(path, out, names)
    finally: beasts.load, beasts.solid_mesh = load_, mesh_


beasts.posed, beasts.shadows, beasts.fresh = posed, shadows, fresh

if __name__ == '__main__':
    a = sys.argv[sys.argv.index('--') + 1:]; flag = lambda k, d=None: a[a.index(k) + 1] if k in a else d; only = flag('--only'); names = only.split(',') if only else list(NAMES); FINE, RAYS = float(flag('--fine', .45)), int(flag('--bake', 96)); fresh(); made = {}; bad = 0
    for n in names:                                              # what goes wrong with one doesn't keep the others from being made
        p = f'{THIRD}/{n}.py'
        if not os.path.exists(p):
            if only: print(f'{n}: there is no {p}', flush=True); bad = 1
            continue
        if '--keep' in a: made[n] = None; continue               # --keep: only look, make nothing
        try: NOW = n; s = importlib.util.spec_from_file_location('third_' + n, p); m = importlib.util.module_from_spec(s); s.loader.exec_module(m); made[n] = build(n)
        except Exception: traceback.print_exc(); print(f'{n}: not made', flush=True); bad = 1
    if not made: print(f'nothing was made: there is no creature in {THIRD}' if not bad else 'nothing was made', flush=True)
    if made and '--keep' not in a: lay(a[0], made, only)
    if flag('--look') and made: look(a[0], flag('--look'), list(made))
    sys.stdout.flush(); sys.exit(bad)
