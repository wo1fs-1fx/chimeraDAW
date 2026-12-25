# The heads and the chrome, cut out: every piece photographed twice, once with its lights as good as out, and once with nothing but its lights. The page lays the second picture over
# the first, as brightly as it likes.
#   Blender -b --factory-startup -P art/heads/photo.py -- OUT PIXELS name[:turn[:tilt]] ...       FROM=folder: take name.blend from there, where it has been carved before. KEEP=folder: put it there
# A piece can also be taken apart: tag=name-Rail,Light leaves those of its objects out, tag=name+Skull,Jaw takes only those, @90 lays it on its side, and ! at the end keeps the frame the whole
# piece would have, so that its layers lie on each other as they did.      coffin=fader-Rail,Light    rail=spine@90    lid=knob+Knob,Dish,Pointer,Skull,Jaw!
import os, sys, math, time, traceback
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy, numpy as np
import shop
from shop import *
import human, wild, faces, pieces

LEAN = dict(dagger=0, chain=0, key=0, fader=0, spine=0)          # they were carved upright, and here they stay so
def chip(): c = bpy.context.preferences.addons['cycles'].preferences; c.compute_device_type = 'METAL'; c.get_devices(); [setattr(d, 'use', d.type == 'METAL') for d in c.devices]          # a file that is opened does not say on what it was drawn: ten times as fast as without
def pts(o): v = np.empty(len(o.data.vertices) * 3); o.data.vertices.foreach_get('co', v); return v.reshape(-1, 3)[::3] @ np.array(o.matrix_world.to_3x3()).T + np.array(o.matrix_world.translation)


def dims():                                                      # a tap on everything that shines by itself
    taps = []
    for m in bpy.data.materials:
        if not m.use_nodes: continue
        n, l = m.node_tree.nodes, m.node_tree.links
        for q in list(n):
            s = q.inputs.get('Strength') if q.type == 'EMISSION' else q.inputs.get('Emission Strength') if q.type == 'BSDF_PRINCIPLED' else None
            if s is None or (not s.is_linked and s.default_value <= 0): continue
            x = n.new('ShaderNodeMath'); x.operation = 'MULTIPLY'; x.inputs[1].default_value = 1
            if s.is_linked: l.new(s.links[0].from_socket, x.inputs[0])
            else: x.inputs[0].default_value = s.default_value
            l.new(x.outputs[0], s); taps.append(x.inputs[1])
    return taps


def fit(turn, tilt, fill=.955):                                  # as large as it goes into a square picture, seen from there
    P = np.concatenate([pts(o) for o in bpy.data.objects if o.type == 'MESH' and not o.hide_render]); a, b = math.radians(turn), math.radians(tilt); z = np.array((math.sin(a) * math.cos(b), math.sin(b), math.cos(a) * math.cos(b))); x = np.cross((0, 1, 0), z); x /= np.linalg.norm(x); y = np.cross(z, x)
    at = (P.min(0) + P.max(0)) / 2; at[2] *= .4; high = 100.0
    for _ in range(60):
        d = high * 85 / 36 * 1.02; R = P - at; k = d / np.maximum(d - R @ z, 1); u, v = (R @ x) * k, (R @ y) * k; at = at + x * (u.min() + u.max()) / 2 + y * (v.min() + v.max()) / 2; high = max(u.max() - u.min(), v.max() - v.min()) * 1.02 / fill
    return tuple(at), high


def only(add, less):                                             # which of its objects are in the picture
    for o in bpy.data.objects:
        if o.type != 'MESH': continue
        w = o.name.split('.')[0].split(' ')[-1]
        if (add and w not in add) or w in less: o.hide_render = True


def lay(deg):                                                    # the piece turned, and not the light
    q = Matrix.Rotation(math.radians(deg), 4, 'Z')
    for o in bpy.data.objects:
        if o.type == 'MESH' and not o.parent: o.matrix_world = q @ o.matrix_world
    bpy.context.view_layer.update()


def one(nm, out, px):
    what = nm; tag, nm = nm.split('=') if '=' in nm else (None, nm); same = nm.endswith('!'); nm = nm.rstrip('!'); nm, _, deg = nm.partition('@'); add, less = [], []
    if '+' in nm: nm, q = nm.split('+'); add = q.split(',')
    elif '-' in nm: nm, q = nm.split('-'); less = q.split(',')
    nm, *a = nm.split(':'); turn = float(a[0]) if a else 0.0; tilt = float(a[1]) if len(a) > 1 else 0.0; was = os.environ.get('FROM'); has = was and os.path.exists(f'{was}/{nm}.blend')
    if has: bpy.ops.wm.open_mainfile(filepath=f'{was}/{nm}.blend'); chip()
    else: night(1.0, .55, 2.6); MAKE[nm](mats()); bpy.context.view_layer.update()
    if not has and os.environ.get('KEEP'): bpy.ops.wm.save_as_mainfile(filepath=f"{os.environ['KEEP']}/{nm}.blend", compress=True)
    if deg: lay(float(deg))
    if same: at, high = fit(turn, tilt); only(add, less)
    else: only(add, less); at, high = fit(turn, tilt)
    stage(px, high, turn, tilt, at, samples=int(os.environ.get('SAMPLES', 72))); sc = bpy.context.scene; sc.render.film_transparent = True; sc.render.image_settings.color_mode = 'RGBA'; T = dims(); tag = tag or nm + (f'_{int(turn)}' if turn else '')
    for t in T: t.default_value = .035
    shoot_(f'{out}/{tag}.png')
    if not T: return
    for t in T: t.default_value = 1
    for o in bpy.data.objects:
        if o.type == 'LIGHT': o.hide_render = True
    for n in sc.world.node_tree.nodes:
        if n.type == 'BACKGROUND':
            for l in list(n.inputs[1].links): sc.world.node_tree.links.remove(l)
            n.inputs[1].default_value = 0
    shoot_(f'{out}/{tag}_l.png')


if __name__ == '__main__':
    out, px, *names = sys.argv[sys.argv.index('--') + 1:]; os.makedirs(out, exist_ok=True)
    for nm in names:
        t = time.time()
        try: one(nm, out, int(px)); print('DONE', nm, round(time.time() - t), 's', flush=True)
        except Exception: print('FAILED', nm, flush=True); traceback.print_exc()
