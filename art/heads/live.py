# The heads once more, light enough to be drawn live: every piece of them thinned to a few thousand triangles, that still face the way the fine ones did and know how open they lie to the
# light, and what can move given a bone. The page draws them on the decks and on the Visuals page (web/js/busts.js). Same kind of file as web/art/gear.bin (art/beasts.py)
#   Blender -b --factory-startup -P art/heads/live.py -- web/art/heads.bin [name ...]        FROM=folder: take name.blend from there, where it has been carved before. TRIS=15000: for one head
import os, sys, math, json, struct, time, random
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy, numpy as np
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree
from mathutils.kdtree import KDTree
from shop import MAKE, mats
import human, wild, faces

ALL = 'memento wolf machine lion oni mask cyclops janus bat hornet cobra king screamer ram lamprey raven jester kraken doctor minotaur helm'.split(); TRIS = int(os.environ.get('TRIS', 15000)); FROM = os.environ.get('FROM')
# what it is made of, in the words of the page's shader (web/js/gear3d.js, MAT)
MAT = {'Chrome': 1, 'Mirror': 1, 'Dark Chrome': 14, 'Black Chrome': 0, 'Satin': 15, 'Old Iron': 5, 'Rubber': 3, 'Hide': 4, 'Wet Chrome': 17, 'Black Iron': 20, 'Horn': 17, 'Worn Steel': 18, 'Maze': 19}
LIGHT = {'Fool Eye': 0, 'Bull Eye': 0, 'Deep Eye': 0, 'Signal Glass': 1, 'Coals': 1, 'Gullet': 1, 'Snort': 1, 'Bead': 1, 'Bell Fire': 1, 'Embers': 1, 'Ember': 1, 'Red Light': 0, 'Red Glass': 1, 'Mask Eye': 0, 'Eyeball': 0, 'Facets': 2, 'Gore': 3, 'Maw': 1, 'Lying Eye': 0, 'Lamp Glass': 1, 'Brand': 1, 'Hot': 0, 'Slit': 7, 'Level': 8, 'Furnace': 3, 'Breath': 3}          # and what shines: which of four lamps it is. 0 the eyes, 1 a throat, a stone or a hole, 2 what only glimmers, 3 flesh. 7 and 8: a row of short lamps, side by side or one above the other
PUPIL = dict(memento=4, oni=4, raven=4, screamer=4, janus=4, wolf=5, lion=5, bat=5, cobra=5, ram=6)          # eyes that are balls have pupils: 4 round ones, 5 slits, 6 slits that lie, like a goat's
FIRE = {'Fool Eye': 10, 'Bull Eye': 10, 'Deep Eye': 11, 'Signal Glass': 12, 'Coals': 13, 'Gullet': 13, 'Snort': 13, 'Bell Fire': 13, 'Embers': 13, 'Furnace': 14, 'Bead': 15, 'Hot': 16}          # and what burns the way it does in the pictures: 10 an eye with a white-hot thread round its pupil, 11 one whose pupil lies, 12 a signal lamp, 13 coals, 14 coals a little way back in the dark, 15 a small lamp, 16 one that is always lit
WORTH = {'Doctor Mask': .8, 'Minotaur Skull': 1.8, 'Minotaur Jaw': 1.4, 'Minotaur Ring': 1.7, 'Minotaur Buckle': 2, 'Minotaur Earring': 3, 'Helm Level A': .5, 'Helm Level B': .5, 'Helm Level C': .5}                                         # what needs more (or less) of the triangles than its surface says
group = lambda name, mat: 1 if 'Tongue' in name and mat != 'Gore' else 0 if any(w in name for w in ('Eye', 'Pupil', 'Window', 'Lens', 'Ocellus')) and mat != 'Facets' else LIGHT[mat]
SKULL = (0, -12, -15)
# A bone: what hangs on it (the ends of its objects' names; ":l" and ":r" only that side), how it moves, about what point and along which way, and from where to where. Where a jaw hinges was written down when it was carved, in the jaw's own measure
B = lambda name, what, kind, lo, hi, at=(0, 0, 0), axis=(1, 0, 0), own=False: dict(name=name, what=what.split('|'), kind=kind, range=[lo, hi], at=at, axis=axis, own=own)
jaw = lambda lo, hi, at=SKULL, what='Jaw': B('jaw', what, 'turn', lo, hi, at, own=True)
BONES = dict(memento=[jaw(-6, 15)], king=[jaw(-8, 13), B('crown', 'King Crown|King Gem', 'move', 0, 13, axis=(0, 1, 0))], cyclops=[jaw(-7, 14), B('eye', 'Cyclops Eye', 'look', 0, 1, (0, -1, 28))], machine=[jaw(-3, 13)],
             wolf=[jaw(-25, 6, (0, -1, -45))], raven=[jaw(-13, 13, (0, -12, -26), 'Raven Bill'), B('mane', 'Raven Ruff', 'scale', .96, 1.12, (0, 0, -30), (1, 1, 0))],
             cobra=[jaw(-34, 6, (0, -9, -42)), B('hood', 'Cobra Ribs', 'scale', .90, 1.16, (0, 0, -40), (1, 0, 0)), B('tongue', 'Cobra Tongue', 'move', -46, 10, axis=(0, -.12, 1))],
             bat=[B('earl', 'Bat Ears:l', 'turn', -9, 16, (-17, 12, 0), (0, 0, 1)), B('earr', 'Bat Ears:r', 'turn', 9, -16, (17, 12, 0), (0, 0, 1))], lion=[B('mane', 'Lion Mane', 'scale', .95, 1.09, (0, 0, -20), (1, 1, 0))],
             hornet=[B('jawl', 'Hornet Mandibles:l', 'turn', 9, -16, (-22, -22, 14), (0, 0, 1)), B('jawr', 'Hornet Mandibles:r', 'turn', -9, 16, (22, -22, 14), (0, 0, 1)), B('feell', 'Hornet Antennae:l', 'turn', -8, 9, (-10, 30, 26), (0, .5, 1)), B('feelr', 'Hornet Antennae:r', 'turn', 8, -9, (10, 30, 26), (0, .5, 1))],
             oni=[B('mane', 'Oni Hair', 'scale', .95, 1.10, (0, 0, -20), (1, 1, 0))], screamer=[B('jaw', 'Screamer|Screamer Throat|Screamer Eye', 'scale', .97, 1.10, (0, 30, 0), (0, 1, 0))], lamprey=[B('spin', 'Lamprey Teeth', 'turn', 0, 1, axis=(0, 0, 1)), B('back', 'Lamprey Thorns', 'turn', 0, 1, axis=(0, 0, 1))],
             mask=[B('valve', 'Valve|Valve Light', 'scale', .97, 1.10, (0, -36, 40), (1, 1, 0))], janus=[dict(jaw(-9, 12), what=['Janus Jaw:l']), dict(jaw(-9, 12), name='jaw2', what=['Janus Jaw:r']), B('spin', 'Janus Crown', 'turn', 0, 1, (0, 42, 46), (0, 0, 1))], ram=[],
             jester=[jaw(-7, 12, (0, -10, -8)), B('left', 'Left', 'turn', -7, 7, (-14, 18, -8), (0, 0, 1)), B('right', 'Right', 'turn', -7, 7, (14, 18, -8), (0, 0, 1)), B('middle', 'Horn Middle|Buttons Middle|Rings Middle|Bell Middle|Light Middle', 'turn', -8, 8, (0, 30, -10), (0, 0, 1))],
             kraken=[jaw(-7, 15, (0, -44, 22)), *(B(n, '|'.join(f'{w} {who}' for w in ('Arms', 'Suckers', 'Lamps')), 'turn', lo, -lo, at, (0, .25 * k, 1)) for n, who, lo, at, k in (('right', 'Right', -8, (13, -18, 2), 1), ('left', 'Left', 8, (-13, -18, 2), -1), ('lowr', 'Lower Right', -7, (9, -24, 8), 1), ('lowl', 'Lower Left', 7, (-9, -24, 8), -1)))],
             doctor=[B('beak', 'Doctor Beak|Doctor Rivets|Doctor Holes', 'turn', 3, -12, (0, 2, 16)), B('hat', 'Doctor Hat|Doctor Hat Rivets|Doctor Brim Rivets|Doctor Thorns|Doctor Buckle', 'move', 0, 11, axis=(0, .95, .31))],
             minotaur=[jaw(-14, 9, (0, -18, 0)), B('ring', 'Minotaur Ring|Minotaur Chain', 'turn', -13, 13, (0, -57, 71), (0, 0, 1)), B('earl', 'Minotaur Ears:l', 'turn', -7, 15, (-36, 24, -4), (0, 0, 1)), B('earr', 'Minotaur Ears:r|Minotaur Earring:r', 'turn', 7, -15, (36, 24, -4), (0, 0, 1))],
             helm=[B('scan', 'Helm Eye', 'turn', -37, 37, (0, 5.6, -6), (0, 1, 0)), *(B(n, '|'.join(f'Helm {w} {k}' for w in ('Pipe', 'Breath', 'Level')), 'move', -10, 7, axis=(0, 1, 0)) for n, k in zip(('one', 'two', 'three', 'four'), 'ABCD'))])


def raw(o):                                                      # its points and triangles, where they stand in the room, and which way the fine surface faces at every point
    d = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh(); d.calc_loop_triangles(); V = np.empty(len(d.vertices) * 3, np.float32); d.vertices.foreach_get('co', V); F = np.empty(len(d.loop_triangles) * 3, np.int32); d.loop_triangles.foreach_get('vertices', F); M = np.array(o.matrix_world)
    V = V.reshape(-1, 3) @ M[:3, :3].T + M[:3, 3]; F = F.reshape(-1, 3); F = F[:, ::-1] if np.linalg.det(M[:3, :3]) < 0 else F; o.to_mesh_clear(); return V.astype(np.float32), F


def dyed(o, V, F, v, f):                                         # which triangles of the thin one lie on its second metal, where it is of two (a fool's cap): asked of the fine one, whose faces know
    if len(o.data.materials) < 2: return np.zeros(len(f), bool)
    d = np.empty(len(o.data.loop_triangles), np.int32); o.data.loop_triangles.foreach_get('material_index', d); C = V[F].mean(1); t = KDTree(len(C)); [t.insert(p, i) for i, p in enumerate(C)]; t.balance(); return np.array([d[t.find(p)[1]] > 0 for p in v[f].mean(1)])


def few(o):                                                      # rivets, buttons, suckers: not thinned but turned once more, with six sides. A pipe brings its own few rings along
    if 'V' in o: return np.array(o['V']).reshape(-1, 3), np.array(o['F'], int).reshape(-1, 3)          # what brings its triangles along (faces.py, alive) brings its edges, its ribs and its metals, too
    P, N, l = np.array(o['P']).reshape(-1, 4), np.array(o['N']).reshape(-1, 3), np.array(o['low']).reshape(-1, 2); k = P[:, 3] >= o['least']; V, F = faces.lathed(P[k], N[k], l.tolist(), int(o.get('sides', 6))); M = np.array(o.matrix_world); return V @ M[:3, :3].T + M[:3, 3], F


def corner(V, F): V = V.astype(float); n = np.cross(V[F[:, 1]] - V[F[:, 0]], V[F[:, 2]] - V[F[:, 0]]); o = np.zeros_like(V); [np.add.at(o, F[:, k], n) for k in range(3)]; l = np.linalg.norm(o, axis=1, keepdims=True); return np.where(l > 1e-12, o / np.maximum(l, 1e-12), (0.0, 0.0, 1.0))          # which way a point faces: all the triangles round it, the large ones more


def thin(V, F, n):                                               # as few triangles as that, spent where it bends
    if len(F) <= n: return V, F
    m = bpy.data.meshes.new('thin'); m.from_pydata(V.tolist(), [], F.tolist()); o = bpy.data.objects.new('thin', m); bpy.context.collection.objects.link(o); q = o.modifiers.new('d', 'DECIMATE'); q.ratio = n / len(F); q.use_collapse_triangulate = True; bpy.context.view_layer.update(); r = raw(o); bpy.data.objects.remove(o, do_unlink=True); bpy.data.meshes.remove(m); return r


def like(v, V, N, much):                                         # the way the fine surface faces round every point of the thin one. much: how far round
    t = KDTree(len(V)); [t.insert(p, i) for i, p in enumerate(V)]; t.balance(); o = np.empty_like(v)
    for k, p in enumerate(v): i = [j for _, j, _ in t.find_n(p, much)]; s = N[i].sum(0); l = np.linalg.norm(s); o[k] = s / l if l > 1e-3 else N[i[0]]
    return o


def open_(v, n, tree, far=70.0, rays=44):                         # how much of the sky a point sees
    R = random.Random(3); D = []
    for i in range(rays): z = math.sqrt((i + .5) / rays); a = i * 2.399963; r = math.sqrt(1 - z * z); D.append((r * math.cos(a), r * math.sin(a), z))
    D = np.array(D); o = np.empty(len(v))
    for k in range(len(v)):
        z = n[k]; x = np.cross(z, (0, 1, 0) if abs(z[1]) < .9 else (1, 0, 0)); x /= np.linalg.norm(x); y = np.cross(z, x); W = D @ np.stack([x, y, z]); p = Vector(v[k] + z * .9); hit = 0.0
        for w in W: d = tree.ray_cast(p, Vector(w), far)[3]; hit += 0 if d is None else 1 - (d / far) ** 2 * .7
        o[k] = 1 - hit / rays
    return o


def octa(N): N = N / np.abs(N).sum(1, keepdims=True); x, y = N[:, 0], N[:, 1]; lo = N[:, 2] < 0; s = lambda q: np.where(q >= 0, 1.0, -1.0); return np.stack([np.where(lo, (1 - np.abs(y)) * s(x), x), np.where(lo, (1 - np.abs(x)) * s(y), y)], 1)


def head(name):
    t0 = time.time()
    if FROM and os.path.exists(f'{FROM}/{name}.blend'): bpy.ops.wm.open_mainfile(filepath=f'{FROM}/{name}.blend')
    else: bpy.ops.wm.read_factory_settings(use_empty=True); MAKE[name](mats()); bpy.context.view_layer.update()
    obs = [o for o in bpy.data.objects if o.type == 'MESH' and ('live' in o or not o.hide_render) and 'still' not in o]; fine = []
    for o in obs:
        V, F = raw(o); mat = o.get('As') or (o.data.materials[0].name.split('.')[0] if o.data.materials and o.data.materials[0] else 'Chrome'); fine.append((o, o.name.split('.')[0], mat, V, F, np.linalg.norm(np.cross(V[F[:, 1]] - V[F[:, 0]], V[F[:, 2]] - V[F[:, 0]]), axis=1).sum() / 2))
    n = np.cumsum([0] + [len(q[3]) for q in fine]); tree = BVHTree.FromPolygons(np.concatenate([q[3] for q in fine]).tolist(), np.concatenate([q[4] + k for q, k in zip(fine, n)]).tolist(), all_triangles=True)
    # a small thing gets more of the triangles than its share of the surface, a lamp only as many as it needs to look round
    lamp = [q[2] in LIGHT for q in fine]; small = {q[0].name: few(q[0]) for q in fine if 'low' in q[0] or 'V' in q[0]}; own = [len(small[q[0].name][1]) if q[0].name in small else 0 for q in fine]; want = np.array([min(len(q[4]), 1500 if q[2] == 'Eyeball' else 700 if q[2] in ('Facets', 'Gore') else 220 if q[5] > 400 else 90) * WORTH.get(q[1], 1) if l and not k else k or q[5] ** .72 * WORTH.get(q[1], 1) for q, l, k in zip(fine, lamp, own)], float); hard = ~(np.array(lamp) | (np.array(own) > 0)); rest = TRIS - want[~hard].sum(); want[hard] *= rest / want[hard].sum()          # what is small knows itself how many it needs
    # where its light comes from: both eyes, then what glows between them or below. Their light falls on what is round them
    by = {}; [by.setdefault((group(q[1], q[2]) == 1, 0 if abs(q[3][:, 0].mean()) < 4 else 1 if q[3][:, 0].mean() > 0 else -1), []).append((q[3].mean(0), q[5])) for q in fine if q[2] in LIGHT and LIGHT[q[2]] < 3]
    lamps = [[round(float(x), 2) for x in np.average([c for c, _ in l], 0, [a for _, a in l])] + [int(k[0])] for k, l in sorted(by.items(), key=lambda z: (z[0][0], z[0][0] and z[0][1] != 0))][:3]
    bones = [dict(name='still')]; out = [[] for _ in range(6)]; at = 0; spec = BONES.get(name, [])
    for b in spec:
        o = next(q[0] for q in fine if any(q[1].endswith(w.split(':')[0]) for w in b['what']) and (':' not in b['what'][0] or b['own'] is False or (np.mean(q[3][:, 0]) < 0) == b['what'][0].endswith(':l'))); p, a = Vector(b['at']), Vector(b['axis'])
        if b['own']: p = o.matrix_world @ p; a = (o.matrix_world.to_3x3() @ a).normalized()
        if b['kind'] == 'turn' and not b['own']: a = a.normalized()
        bones.append(dict(name=b['name'], kind=b['kind'], range=b['range'], pivot=[round(x, 3) for x in p], axis=[round(x, 4) for x in a]))
    for (o, nm, mat, V, F, area), k in zip(fine, want):
        N = corner(V, F); v, f = small[o.name] if o.name in small else thin(V, F, max(12, int(k))); used = np.unique(f); re = np.full(len(v), -1); re[used] = np.arange(len(used)); v = v[used]; f = re[f]; nn = np.array(o['W']).reshape(-1, 3)[used] if 'W' in o else corner(v, f) if o.name in small else like(v, V, N, 9 if len(V) > 20000 else 1) if len(f) < len(F) else N[used]; own = corner(v, f); nn = np.where((nn * own).sum(1, keepdims=True) < .1, own, nn)
        ao = open_(v, nn, tree) if mat not in LIGHT else np.ones(len(v)); m = np.full(len(v), 6 if mat in LIGHT else MAT.get(mat, 1)); g = np.full(len(v), o.get('ribs', 0) if mat not in LIGHT else FIRE[mat] if mat in FIRE else PUPIL.get(name, 0) if nm.endswith(' Eye') else group(nm, mat)); uv = np.array(o['U']).reshape(-1, 2)[used] if 'U' in o else np.zeros((len(v), 2)); two = np.array(o['M'], int)[used][f[:, 0]] > 0 if 'M' in o else dyed(o, V, F, v, f)
        if two.any(): both = np.intersect1d(f[two], f[~two]); re = np.arange(len(v)); re[both] = len(v) + np.arange(len(both)); f = np.where(two[:, None], re[f], f); v, nn, ao, m, g, uv = (np.concatenate([q, q[both]]) for q in (v, nn, ao, m, g, uv)); m[np.unique(f[two])] = MAT.get(o.data.materials[1].name.split('.')[0], 1)          # where the two meet a point is there twice
        bone = np.zeros(len(v), int)
        if mat == 'Eyeball': d = (v - v.mean(0)) / np.linalg.norm(v - v.mean(0), axis=1, keepdims=True); m = np.where(d[:, 2] > .955, 4, np.where(d[:, 2] > .74, 6, 16))          # a pupil, and round it what shines
        for i, b in enumerate(spec, 1):
            for w in b['what']:
                w, _, sd = w.partition(':')
                if nm.endswith(w): x = v[:, 0] if not b['own'] else np.full(len(v), v[:, 0].mean()); bone = np.where((x < 0) if sd == 'l' else (x >= 0) if sd == 'r' else True, i, bone)
        for q, z in zip(out, (v, nn, f + at, ao, np.stack([m, bone, g], 1), uv)): q.append(z)
        at += len(v)
    if os.environ.get('TELL'): print('  '.join(f'{q[1]} {len(small[q[0].name][1]) if q[0].name in small else int(w)}' for q, w in zip(fine, want)), flush=True)
    v, nn, f, ao, k, uv = (np.concatenate(q) for q in out); lo, hi = v.min(0), v.max(0); o, s = (lo + hi) / 2, np.maximum((hi - lo) / 2, 1e-3); r = np.zeros(len(v), [('p', '<i2', 3), ('ao', 'u1'), ('m', 'u1'), ('n', '<i2', 2), ('b', 'u1'), ('g', 'u1'), ('u', 'u1', 2)])
    r['p'] = np.rint((v - o) / s * 32767); r['ao'] = np.rint(np.clip(ao, 0, 1) * 255); r['m'] = k[:, 0]; r['n'] = np.rint(octa(nn) * 32767); r['b'] = k[:, 1]; r['g'] = k[:, 2]; r['u'] = np.rint(np.clip(uv, 0, 1) * 255); far = np.linalg.norm(v[:, :2] - o[:2], axis=1).max()
    print(f'DONE {name}: {sum(len(q[4]) for q in fine) // 1000}k triangles, now {len(f)}, {len(v)} points, bones {[b["name"] for b in bones[1:]]}, open {ao.mean():.2f}, {time.time() - t0:.0f} s', flush=True)
    return dict(v=[0, len(v)], i=[0, len(f) * 3, 16 if len(v) < 65536 else 32], s=[round(float(x), 4) for x in s], o=[round(float(x), 4) for x in o], bones=bones, box=[round(float(x), 2) for x in (*lo, *hi)], far=round(float(far), 2), lamps=lamps), r.tobytes(), f.astype('<u2' if len(v) < 65536 else '<u4').tobytes()


if __name__ == '__main__':
    a = sys.argv[sys.argv.index('--') + 1:]; at, data, H = 0, [], {}; old = None
    if a[1:] and os.path.exists(a[0]):                              # only some of them: the others stay as they are
        b = open(a[0], 'rb').read(); n = struct.unpack('<I', b[4:8])[0]; old = json.loads(b[8:8 + n])['meshes'], b[8 + n:]
    for name in ALL:
        if a[1:] and name not in a[1:]:
            if not old or name not in old[0]: continue
            e = old[0][name]; v = old[1][e['v'][0]:e['v'][0] + e['v'][1] * 16]; i = old[1][e['i'][0]:e['i'][0] + e['i'][1] * e['i'][2] // 8]
        else: e, v, i = head(name)
        for k, b in (('v', v), ('i', i)): b += b'\0' * (-len(b) % 4); e[k] = [at, *e[k][1:]]; data.append(b); at += len(b)
        H[name] = e
    j = json.dumps({'meshes': H}, separators=(',', ':')).encode(); j += b' ' * (-len(j) % 4); os.makedirs(os.path.dirname(os.path.abspath(a[0])), exist_ok=True)
    with open(a[0] + '.new', 'wb') as f: f.write(b'CGR1' + struct.pack('<I', len(j)) + j + b''.join(data))
    os.replace(a[0] + '.new', a[0]); print(f'wrote {a[0]}: {len(H)} heads, {os.path.getsize(a[0]) / 1e6:.2f} MB', flush=True)
