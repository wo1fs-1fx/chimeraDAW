"""The add-on in plain Blender, without a window.
    blender -b --factory-startup --python test_blender.py -- APPBINARY FOLDER"""
import json
import math
import os
import sys
import time
import traceback

HERE = os.path.dirname(os.path.abspath(__file__))
sys.dont_write_bytecode = True
sys.path[:0] = [HERE, os.path.dirname(HERE)]
import bpy                              # noqa: E402
import numpy as np                      # noqa: E402

import chimera_daw                      # noqa: E402
import daw                              # noqa: E402
import make_kit                         # noqa: E402
import paper                            # noqa: E402
from chimera_daw import channels, control, follow, kit, react, song, starter, ui        # noqa: E402
from daw import check                   # noqa: E402

binary, folder = sys.argv[sys.argv.index('--') + 1:][:2]


def seen(o):
    return o.evaluated_get(bpy.context.evaluated_depsgraph_get())


def put(**values):
    """Live values by hand."""
    e = control.find()
    control.write(e, {k: float(v) for k, v in values.items()})


def print_of_blender():
    """Everything the add-on could leave behind."""
    h = bpy.app.handlers
    return (frozenset(n for n in dir(bpy.types) if 'chimera' in n.lower()), frozenset(dir(bpy.ops.chimera_daw)), tuple(len(getattr(h, n)) for n, _ in follow.HANDLERS),
            hasattr(bpy.types.WindowManager, 'chimera_daw'), chimera_daw.ui._right_click in getattr(bpy.types.UI_MT_button_context_menu.draw, '_draw_funcs', ()),
            bpy.app.timers.is_registered(chimera_daw._look_for_mx), bpy.app.timers.is_registered(follow.tick))


def shut_up(f, *a, **k):
    """An operator that reports an error raises it in background mode: -> what it said."""
    try:
        return str(f(*a, **k))
    except RuntimeError as e:
        return str(e)


def panels(**more):
    """What all the panels say now, after checking that everything in them exists."""
    return {c.__name__.rpartition('T_')[2]: paper.draw(c, **more) for c in ui.CLASSES if issubclass(c, (bpy.types.Panel, bpy.types.Menu))}


def registering():
    before = print_of_blender()
    for _ in range(2):
        chimera_daw.register()
        on = print_of_blender()
        chimera_daw.register()                  # again, as an installer may
        same = print_of_blender() == on
        chimera_daw.unregister()
        chimera_daw.unregister()
    after = print_of_blender()
    check(after == before and on != before and same, 'it can be switched on and off twice, or on when it is on, and leaves nothing behind', '%d classes while on' % len(on[0]) if after == before else [x for x in zip(before, after) if x[0] != x[1]])
    import importlib.util
    where = os.path.dirname(chimera_daw.__file__)
    spec = importlib.util.spec_from_file_location('another_chimera_daw', os.path.join(where, '__init__.py'), submodule_search_locations=[where])
    sys.modules['another.chimera_daw'] = sys.modules['another_chimera_daw'] = other = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(other)
    chimera_daw.register()
    other.register()
    one = not chimera_daw._on and other._on and print_of_blender()[0] == on[0]
    chimera_daw.register()
    two = chimera_daw._on and not other._on
    chimera_daw.unregister()
    check(one and two and print_of_blender() == before, 'two copies in one Blender: only the last one stays on')
    del sys.modules['another.chimera_daw'], sys.modules['another_chimera_daw']
    chimera_daw.register()
    said = panels()
    check(said['live'][0] == 'Connect' and 'Starter Scene' in said['start'] and said['chimera_daw'] is None, 'the panels are there, and draw', ' | '.join(said['live'] + said['start'] + said['react']))


def open_daw():
    d = daw.Daw(binary, folder).open()
    os.environ['CHIMERA_DAW_HOME'] = d.home
    return d


def living():
    d = open_daw()
    sc = bpy.context.scene
    cube = bpy.data.objects['Cube']
    check(bpy.ops.chimera_daw.connect() == {'FINISHED'}, 'Connect')
    e = control.find()
    check(e is not None and e.name == 'Chimera DAW' and e.name in sc.objects and all(type(e.get(c)) is float for c in channels.CHANNELS),
          'makes the empty with every channel on it', '%d channels' % len(channels.CHANNELS))
    react.add(cube, 'SCALE', 'kick', .5)
    react.add(cube, 'HEIGHT', 'bass', 2)
    kicks, tall, beats, levels, sections, cost, top = 0, [], [], {c: 0.0 for c in channels.CHANNELS}, set(), [], 0.0
    daw.until(lambda: follow.link.on and follow.link.take(), 5)
    t0 = time.monotonic()
    while time.monotonic() - t0 < 4.2:
        c0 = time.perf_counter()
        again = follow.tick()
        cost.append(time.perf_counter() - c0)
        kicks += sum(h == 'kick' for h, _ in follow.now.hits)
        beats.append(e['beat'])
        sections.add((int(e['section']), e['drop']))
        for c in levels:
            levels[c] = max(levels[c], e[c])
        tall.append(abs(seen(cube).delta_scale[0] - (1 + .5 * e['kick'])))
        top = max(top, seen(cube).matrix_world.translation.z)
        time.sleep(max(0.0, again - (time.perf_counter() - c0)))
    whole = int(beats[-1]) - int(beats[0])
    check(abs(again - 1 / 60) < 1e-9 and abs(kicks - whole) <= 1 and levels['kick'] > .9, 'the DAW\'s kicks arrive on it', '%d kicks in %d beats, the loudest %.2f' % (kicks, whole, levels['kick']))
    check(all(levels[c] > .3 for c in ('snare', 'hats', 'drums', 'bass', 'synth', 'mix', 'beat_pulse', 'bar_pulse', 'energy')) and levels['vocals'] == levels['toms'] == 0,
          'and the rest of the song, and nothing that isn\'t in it', ', '.join('%s %.2f' % (c, levels[c]) for c in ('snare', 'bass', 'synth', 'mix')))
    said = panels()['live']
    check(said[:4] == ['Disconnect', 'Known Song', '174 BPM', 'F minor'] and 'Kick' in said and any(x.startswith('Bar ') for x in said), 'the panel says what is playing and where', ' | '.join(said))
    check(max(levels[b] for b in channels.BANDS) > .4 and min(beats[i + 1] - beats[i] for i in range(len(beats) - 1)) >= 0, 'with its spectrum, and a beat that never goes back')
    check((0, 0.0) in sections and (1, 1.0) in sections, 'it knows when the drop comes', sorted(sections))
    check(max(tall) < 1e-5 and top > 1.2, 'ordinary drivers follow it', 'the cube got up to %.2f m' % top)
    check(sorted(cost)[len(cost) // 2] < .001, 'a tick costs next to nothing', '%.2f ms' % (sorted(cost)[len(cost) // 2] * 1e3))
    bpy.data.objects.remove(e)
    bpy.context.view_layer.update()
    e = control.ensure(sc)
    put(kick=1, bass=0)
    check(abs(seen(cube).delta_scale[0] - 1.5) < 1e-5, 'deleted by mistake and made again, everything follows it as before')
    e.name = 'Something Else'
    follow.tick()
    check(control.find() == e, 'it is found again when it was renamed')
    # a file saved now, opened with scripts off: the drivers still work
    path = os.path.join(folder, 'saved.blend')
    put(kick=1, bass=0)
    bpy.ops.wm.save_as_mainfile(filepath=path, copy=True)
    d.close()
    daw.until(lambda: not follow.link.on, 3)
    again = follow.tick()
    check(again > .1 and e['kick'] == 0 == e['mix'] and "isn't open" in ' '.join(panels()['live']), 'when the DAW closes everything comes to rest, and it looks for it now and then')
    bpy.ops.chimera_daw.disconnect()
    check(follow.link is None and not bpy.app.timers.is_registered(follow.tick), 'Disconnect lets go')
    bpy.ops.wm.open_mainfile(filepath=path, use_scripts=False)
    cube = bpy.data.objects['Cube']
    put(kick=.6)
    check(abs(seen(cube).delta_scale[0] - 1.3) < 1e-5 and not bpy.context.preferences.filepaths.use_scripts_auto_execute, 'drivers work in a file opened with scripts off')
    d.away()


def reacting():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    e = control.ensure(sc)
    me = bpy.data.meshes.new('Box')
    me.from_pydata([(0, 0, 0), (1, 0, 0), (0, 1, 0)], [], [(0, 1, 2)])
    box = bpy.data.objects.new('Box', me)
    lamp = bpy.data.objects.new('Lamp', bpy.data.lights.new('Lamp', 'POINT'))
    bare = bpy.data.objects.new('Nothing', None)
    for o in (box, lamp, bare):
        sc.collection.objects.link(o)
    box.location, box.scale, box.rotation_euler, lamp.data.energy = (1, 2, 3), (2, 2, 3), (.1, .2, .3), 250
    g = bpy.data.node_groups.new('Nodes', 'GeometryNodeTree')
    g.interface.new_socket('Geometry', in_out='OUTPUT', socket_type='NodeSocketGeometry')
    ids = [g.interface.new_socket(n, in_out='INPUT', socket_type='NodeSocket' + t).identifier for n, t in (('Size', 'Float'), ('Count', 'Int'), ('On', 'Bool'), ('Place', 'Vector'), ('Colour', 'Color'))]
    m = box.modifiers.new('Nodes', 'NODES')
    m.node_group = g
    val = lambda i, ob=box: getattr(ob.modifiers['Nodes'].properties.inputs, ids[i]).value                 # noqa: E731
    val_set = lambda i, v: setattr(getattr(m.properties.inputs, ids[i]), 'value', v)                       # noqa: E731
    val_set(0, .25), val_set(1, 3)
    before = box.matrix_world.copy()
    bpy.context.view_layer.update()
    before = seen(box).matrix_world.copy()
    check([x[1] for x in react.node_inputs(box)] == ['Size', 'Count', 'On', 'Place'], 'it finds the numbers on a node modifier')
    for a in (('SCALE', 'kick', .5), ('HEIGHT', 'snare', 2), ('SPIN', 'kick', 45), ('GLOW', 'bass', 10), ('NODE', 'synth', 2)):
        react.add(box, *a)
    for i, amount in ((1, 4), (2, 1), (3, 1.5)):
        react.add(box, 'NODE', 'synth', amount, node='Nodes|' + ids[i])
    react.add(lamp, 'LIGHT', 'kick', 2)
    glow = box.active_material.node_tree.nodes['Principled BSDF'].inputs['Emission Strength']
    put(kick=1, snare=.5, bass=.5, synth=1, kick_acc=2 * channels.A_KICK)
    o, l = seen(box), seen(lamp)
    got = [o.delta_scale[2], o.delta_location[2], math.degrees(o.delta_rotation_euler[2]), seen(box.active_material).node_tree.nodes['Principled BSDF'].inputs['Emission Strength'].default_value,
           val(0, o), val(1, o), val(2, o), tuple(val(3, o)), l.data.energy]
    want = [1.5, 1, 90, 5, 2.25, 7, True, (1.5, 1.5, 1.5), 750]
    check(np.allclose(np.hstack(got), np.hstack(want), atol=1e-3), 'every reaction does what its numbers say', ', '.join('%s' % (round(x, 2) if isinstance(x, float) else x,) for x in got))
    size = seen(box).matrix_world.to_scale()
    check(abs(size.z / 4.5 - 1) < 1e-4 and box.scale[2] == 3, 'scale is on top of the object\'s own, which stays free')
    d = [f for x in react.owners(box) + react.owners(lamp) if x.animation_data for f in x.animation_data.drivers]
    check(len(d) == 13 and all(f.is_valid and f.driver.is_valid and f.driver.is_simple_expression for f in d), 'all are plain expressions Blender works out by itself', '%d drivers' % len(d))
    odd = []
    for c in channels.CHANNELS:
        f = react.drive(bare, 'empty_display_size', -1, '0.5 + 0.25 * %s' % c, [c])
        put(**{c: .8})
        if not (f.driver.is_simple_expression and abs(seen(bare).empty_display_size - .7) < 1e-5):
            odd.append(c)
    check(not odd, 'every channel can be used by its own name', ', '.join(odd) or '%d of them' % len(channels.CHANNELS))
    bare.driver_remove('empty_display_size')
    rs = react.reactions(box)
    check([(r.name, r.says) for r in rs] == [('Scale', 'Kick × 0.5'), ('Height', 'Snare × 2'), ('Spin Z', '45°, every kick'), ('Size', 'Synth × 2'), ('Count', 'Synth × 4'), ('On', 'Synth × 1'),
                                             ('Place', 'Synth × 1.5'), ('Glow', 'Bass × 10')], 'they are listed in words', ' | '.join('%s: %s' % (r.name, r.says) for r in rs))
    bpy.context.view_layer.objects.active = box
    said = [panels()['react']]
    for t in react.TARGETS:
        bpy.context.window_manager.chimera_daw.target = t
        said.append(panels()['react'])
    check('Spin Z' in said[0] and all(len(x) > 20 for x in said), 'and shown in the panel, for every kind', ' | '.join(said[0][2:9]))
    put(kick=.7, synth=.4, bass=.9)
    bpy.context.view_layer.update()
    react.add(box, 'GLOW', 'kick', 3)
    react.add(lamp, 'LIGHT', 'bass', 1)
    put(kick=1, bass=0)
    check(abs(seen(box.active_material).node_tree.nodes['Principled BSDF'].inputs['Emission Strength'].default_value - 3) < 1e-4 and abs(seen(lamp).data.energy - 250) < 1e-3 and len(react.reactions(box)) == 8,
          'one made again takes the place of the old, from the same start')
    react.remove(react.reactions(box)[0])
    check(len(react.reactions(box)) == 7 and tuple(box.delta_scale) == (1, 1, 1), 'one can be taken away')
    n = react.clear(box) + react.clear(lamp)
    bpy.context.view_layer.update()
    now = seen(box).matrix_world
    check(n == 8 and not react.reactions(box) and max(abs(a - b) for x, y in zip(now, before) for a, b in zip(x, y)) < 1e-6 and abs(glow.default_value) < 1e-6 and
          abs(val(0) - .25) < 1e-6 and val(1) == 3 and val(2) is False and tuple(val(3)) == (0, 0, 0) and abs(lamp.data.energy - 250) < 1e-3, 'or all of them, and everything is exactly as it was')
    # one that had delta transforms of its own, and bases typed by hand
    box.delta_scale, box.delta_location, box.delta_rotation_euler, lamp.data.energy = (2, 1, .5), (0, 0, 1.5), (0, 0, .25), 80
    bpy.context.view_layer.update()
    had = seen(box).matrix_world.copy()
    for a in (('SCALE', 'kick', .5), ('HEIGHT', 'kick', 2), ('SPIN', 'kick', 45), ('GLOW', 'bass', 10)):
        react.add(box, *a)
    put(kick=0, bass=0, kick_acc=0)
    still = max(abs(a - b) for x, y in zip(seen(box).matrix_world, had) for a, b in zip(x, y))
    put(kick=1)
    grown = [round(x, 4) for x in seen(box).delta_scale]
    for a in (('SCALE', 'snare', .1, 7), ('HEIGHT', 'snare', 1, -3), ('GLOW', 'snare', 1, 9), ('NODE', 'snare', 1, 5)):
        react.add(box, *a)
    react.add(lamp, 'LIGHT', 'snare', 1, 0)
    react.clear(box), react.clear(lamp)
    bpy.context.view_layer.update()
    back = max(abs(a - b) for x, y in zip(seen(box).matrix_world, had) for a, b in zip(x, y))
    check(still < 1e-5 and grown == [3, 1.5, .75] and back < 1e-6 and abs(glow.default_value) < 1e-6 and abs(val(0) - .25) < 1e-6 and lamp.data.energy == 80 and react.WAS not in box and react.WAS not in lamp.data,
          'also what had numbers of its own, however often it was changed', 'off by %.0e' % back)
    box.delta_scale, box.delta_location, box.delta_rotation_euler, lamp.data.energy = (1, 1, 1), (0, 0, 0), (0, 0, 0), 250
    said = []
    for o, t in ((bare, 'GLOW'), (bare, 'NODE'), (box, 'LIGHT')):
        try:
            react.add(o, t, 'kick', 1)
        except react.Cant as x:
            said.append(str(x))
    check(len(said) == 3, 'and it says why when something can\'t react', said[0])
    other = bpy.data.objects.new('Other', me)
    sc.collection.objects.link(other)
    other.rotation_mode = 'QUATERNION'
    other.rotation_quaternion = (.8, .6, 0, 0)
    was = other.rotation_quaternion.to_matrix()
    react.add(other, 'SPIN', 'kick', 1e6, 1e-7)
    react.add(other, 'HEIGHT', 'kick', -2.5e-7)
    put(kick_acc=0)
    f = [x.driver for x in other.animation_data.drivers]
    turned = max(abs(a - b) for x, y in zip(seen(other).matrix_world.to_3x3(), was) for a, b in zip(x, y))
    check(all(x.is_simple_expression for x in f) and turned < 1e-5 and len(react.reactions(other)) == 2, 'very large and very small numbers too, and quaternions', ' | '.join(x.expression for x in f))
    react.clear(other)
    other.rotation_mode = 'QUATERNION'
    other.keyframe_insert('rotation_quaternion', frame=1)
    try:
        react.add(other, 'SPIN', 'kick', 45)
    except react.Cant as x:
        said.append(str(x))
    check(other.rotation_mode == 'QUATERNION' and len(said) == 4, 'an animation is not broken for it', said[-1])
    m = bpy.data.materials.new('Metal')
    a, b = (bpy.data.objects.new(n, bpy.data.meshes.new(n)) for n in 'ab')
    a.data.materials.append(m)
    b.data.materials.append(m)
    check('everything else made of Metal' in react.add(a, 'GLOW', 'kick', 5), 'it says so when others share the material')
    bpy.data.materials.remove(m)
    # any value, the way the right-click menu does it
    box.active_material.node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value = .4
    for owner, path, i in ((box.active_material.node_tree, 'nodes["Principled BSDF"].inputs["Roughness"].default_value', -1), (box, 'location', 0), (sc, 'frame_step', -1)):
        done = bpy.ops.chimera_daw.follow_value(owner=repr(owner), path=path, index=i, channel='drop')
    put(drop=1)
    n = seen(box.active_material).node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value
    check(abs(n - 1) < 1e-5 and abs(seen(box).location.x - 2) < 1e-5 and done == {'CANCELLED'}, 'any value that can have a driver can follow, by a right-click', 'roughness .4 to %.2g, x 1 to %.2g' % (n, seen(box).location.x))
    from chimera_daw import ui
    class Menu:
        layout = paper.Paper()
    roll = box.active_material.node_tree.nodes['Principled BSDF'].inputs['Roughness']
    spots = {'a number': paper.Context(property=(box, 'location', 0), button_prop=box.bl_rna.properties['location']), 'one only its button knows': paper.Context(property=None, button_pointer=roll, button_prop=roll.bl_rna.properties['default_value']),
             'a name': paper.Context(property=(box, 'name', -1), button_prop=box.bl_rna.properties['name']), 'nothing': paper.Context(property=None)}
    bpy.context.window_manager.chimera_daw.copied = 'kick 0.5 own'
    got = {}
    for what, c in spots.items():
        Menu.layout = paper.Paper()
        ui._right_click(Menu, c)
        got[what] = (len(Menu.layout.said), (ui._under_mouse(c) or (0, ''))[1])
    check([x[0] > 0 for x in got.values()] == [True, True, False, False] and got['one only its button knows'][1].endswith('default_value'), 'the right-click menu is there for numbers and switches, and only there', ', '.join(k for k, v in got.items() if v[0]))
    r = bpy.ops.chimera_daw.follow_value(owner=repr(e), path='["kick"]', index=-1, channel='snare')
    check(r == {'CANCELLED'} and not e.animation_data, 'a channel can\'t be made to follow itself')
    check(ui._thing("bpy.data.objects['Box']") == box and ui._thing('__import__("os").getcwd()') is None and ui._thing("bpy.app.tempdir") is None, 'and only data-blocks are looked up for it')
    box.select_set(True)
    bpy.context.view_layer.objects.active = box
    s = bpy.context.window_manager.chimera_daw
    s.target = 'SPIN'
    ok = s.amount == 45 and s.own
    s.steady = True
    ok = ok and s.amount == 22.5
    s.target = 'HEIGHT'
    ok = ok and s.amount == 1
    s.target = 'SPIN'
    ok = ok and s.amount == 22.5
    r = bpy.ops.chimera_daw.react(target='SPIN', amount=22.5, steady=True, axis='0')
    put(beat=4)
    check(ok and r == {'FINISHED'} and abs(math.degrees(seen(box).delta_rotation_euler[0]) - 90) < 1e-3, 'the button does the same', react.reactions(box)[-1].says)
    bpy.ops.chimera_daw.unreact_all()
    check(not react.reactions(box), 'and so does Remove All')


def open_scene_print(sc):
    return (sorted((o.name, tuple(o.location), tuple(o.scale), len(o.material_slots)) for o in sc.objects), sc.world.name if sc.world else None, sc.render.engine, sc.render.fps, sc.frame_start, sc.frame_end,
            [c.name for c in sc.collection.children], [m.name for m in sc.timeline_markers], sc.camera.name if sc.camera else None, sc.view_settings.view_transform)


def starting():
    bpy.ops.wm.read_factory_settings()
    old = bpy.context.scene
    was = open_scene_print(old)
    t0 = time.perf_counter()
    sc = starter.build()
    took = time.perf_counter() - t0
    check(open_scene_print(old) == was and bpy.context.scene == old and sc != old, 'the starter scene is one of its own, the open one isn\'t touched', 'built in %.0f ms' % (took * 1e3))
    ids = list(sc.objects) + [o.data for o in sc.objects if o.data] + [s.material.node_tree for o in sc.objects for s in o.material_slots if s.material]
    d = {(x, f.data_path, f.array_index): f for x in ids if x.animation_data for f in x.animation_data.drivers}
    check(len(d) > 30 and all(f.is_valid and f.driver.is_valid and f.driver.is_simple_expression for f in d.values()) and sc.camera, 'its %d drivers are all plain ones' % len(d))
    layer = sc.view_layers[0]

    def at(**v):
        put(**dict(dict.fromkeys(channels.CHANNELS, 0.0), **v))
        dg = layer.depsgraph
        layer.update()
        spec = sc.objects['Spectrum'].evaluated_get(dg)
        tops = [i.matrix_world.to_scale().z for i in dg.object_instances if i.is_instance and i.parent and i.parent.original.name == 'Spectrum']
        return [sc.objects['Stone ' + n].evaluated_get(dg).delta_scale[0] for n in ('Top', 'Left', 'Right')] + [max(tops) if tops else 0, math.degrees(sc.objects['Turntable'].evaluated_get(dg).rotation_euler[2]), len(tops), spec]
    a, b, c, e, f = at(), at(kick=1, band_03=1), at(bass=1), at(synth=1), at(beat=32)
    check(b[0] > a[0] + .1 and b[1] == a[1] and c[1] > a[1] + .1 and c[2] == a[2] and e[2] > a[2] + .1 and e[0] == a[0], 'drums move the top stone, bass the left one, music the right one')
    check(a[5] == 128 and b[3] > a[3] + 5 and abs(f[4] - 180) < .01, 'the bars rise, and the camera is half round after eight bars', '%.1f m to %.1f m' % (a[3], b[3]))
    # one small picture, to see that there is one
    put(kick=.8, bass=.6, synth=.6, beat=4.6, bar_pulse=.3, **{b: .3 + .04 * i for i, b in enumerate(channels.BANDS)})
    sc.render.resolution_x, sc.render.resolution_y, sc.eevee.taa_render_samples = 320, 180, 4
    sc.render.filepath, sc.render.image_settings.file_format = os.path.join(folder, 'starter.png'), 'PNG'
    bpy.ops.render.render(write_still=True, scene=sc.name)
    im = bpy.data.images.load(sc.render.filepath)
    px = np.array(im.pixels[:]).reshape(180, 320, 4)[..., :3]
    check(px.max() > .8 and .02 < px.mean() < .5, 'and it renders', 'mean %.2f, brightest %.2f' % (px.mean(), px.max()))
    other = starter.build()
    check(other.name != sc.name and control.find().name in other.objects and len([o for o in bpy.data.objects if control.MARK in o]) == 1, 'a second one shares the same empty')


def loading():
    path = make_kit.write(os.path.join(folder, 'Sums for Blender'), seconds=1.5)
    src = make_kit.lines()
    beats = int(sum(make_kit.BARS) * 4)
    for fps, base in ((24, 1.0), (30, 1.0), (60, 1.0), (24, 1.001)):
        bpy.ops.wm.read_factory_settings()
        sc = bpy.context.scene
        sc.render.fps, sc.render.fps_base, sc.frame_start = fps, base, 11
        r = fps / base
        said = shut_up(bpy.ops.chimera_daw.load_song, filepath=os.path.join(path, 'song.json'))
        e = control.find()
        c = control.curves(e)
        at = lambda name, j: c[name].evaluate(11 + j)                                                       # noqa: E731
        want = {name: [round(b * make_kit.BEAT * every * 60 + 1e-6) / 60 for b in range(int(beats / every))] for name, every in (('kick', 1), ('snare', 2), ('hats', .5))}
        want['snare'] = [x + make_kit.BEAT for x in want['snare']]
        full = {'kick': .9, 'snare': 1.0, 'hats': .6}
        lost = [(n, t) for n, ts in want.items() for t in ts if abs(at(n, math.floor(t * r + 1e-6)) - full[n]) > 1e-4]
        tops = sum(at('kick', j) > .89 for j in range(int(make_kit.SECONDS * r)))
        frames = math.ceil(make_kit.SECONDS * r - 1e-6)
        check(not lost and tops == beats, 'at %g a second every hit is on its frame, at full strength and once' % round(r, 3), '%d kicks, %d snares, %d hats' % tuple(len(want[n]) for n in ('kick', 'snare', 'hats')))
        mean = np.mean([at('bass', j) for j in range(frames)])
        some = [abs(at('beat', j) - j / r / make_kit.BEAT) < 2e-3 and abs(at('bar', j) - j / r / make_kit.BEAT / 4) < 1e-3 for j in (0, 7, 100, 555)]
        edge = math.ceil(16 * make_kit.BEAT * r - 1e-6)
        steps = [at('drop', edge - 1), at('drop', edge), at('section', edge - 1), at('section', edge)]
        band = at('band_05', 50), src_band(5, 50, r)
        check(abs(mean - np.mean(src['bass'])) < .01 and all(some) and steps == [0, 1, 0, 1] and abs(band[0] - band[1]) < .01, 'levels, beat, bars, sections and spectrum too', 'drop at frame %d' % (11 + edge))
        strip = next(s for s in sc.sequence_editor.strips if control.MARK in s)
        marks = [(m.name, m.frame) for m in sc.timeline_markers]
        check((sc.frame_start, sc.frame_end) == (11, 10 + frames) and strip.left_handle == 11 and os.path.samefile(bpy.path.abspath(strip.sound.filepath), os.path.join(path, 'mix.wav')) and
              marks == [('UP', 11), ('THE DROP', 11 + round(8 * r)), ('AFTER', 11 + round(24 * r))] and sc.sync_mode == 'AUDIO_SYNC', 'with the mix, the range and the sections on the timeline', said if 'FINISHED' not in said else marks)
        check(c['kick'].evaluate(10) == 0 == c['kick'].evaluate(11 + frames) and all(k.interpolation == 'LINEAR' for k in list(c['kick'].keyframe_points)[:50]), 'at rest before and after')
    # a second time, at another rate, and something of the user's own in the same places
    e.keyframe_insert('location', frame=5)
    sc.timeline_markers.new('Mine', frame=3)
    sc.sequence_editor.strips.new_sound('Mine', os.path.join(path, 'stems', 'Bass.wav'), 2, 1)
    sc.render.fps, sc.render.fps_base = 30, 1.0
    said = panels()['live']
    bpy.ops.chimera_daw.refit()
    check(any('It was keyed for 23.976' in x for x in said) and not any('It was keyed' in x for x in panels()['live']), 'the panel says when the frame rate was changed', ' | '.join(said))
    bag = control._bag(e)
    check(len([s for s in sc.sequence_editor.strips if control.MARK in s]) == 1 and len(sc.sequence_editor.strips) == 2 and len(sc.timeline_markers) == 4 and
          len([f for f in bag.fcurves if f.data_path == 'location']) == 3 and len(bag.fcurves) == 3 + len(channels.CHANNELS) and song.info(e)['fps'] == 30, 'fitted to another rate: nothing twice, and yours is left alone',
          '%d curves' % len(bag.fcurves))
    switching(sc, e, path)


def written():
    """A song the DAW itself wrote, beside the same song heard live."""
    d = open_daw()
    said = lambda t: next((m for m in d.heard if m.get('t') == t), None)                                    # noqa: E731
    d.say(c='forBlender')
    if not daw.until(lambda: said('bounce') or said('bounced'), 3):
        d.away()
        return print('      this DAW can\'t write songs for Blender, so that isn\'t checked')
    got = daw.until(lambda: said('bounced'), 20)
    bpy.ops.wm.read_factory_settings()
    sc = bpy.context.scene
    sc.render.fps = 30
    r = shut_up(bpy.ops.chimera_daw.load_song, filepath=(got or {}).get('path', ''))
    check('FINISHED' in r and song.info(control.find())['title'] == 'Known Song', 'a song the DAW wrote comes in', r)
    e, k = control.find(), kit.read(got['path'])
    c = control.curves(e)
    beat = 60 / k.bpm
    frames = [1 + math.floor(b * beat * 30 + 1e-6) for b in range(40)]
    full = k.lines['kick_acc'][-1] / channels.A_KICK
    off = [f for f in frames if max(c['kick'].evaluate(f), c['kick'].evaluate(f - 1)) < .94]                # one that falls exactly between two of the DAW's pictures may be in either
    check(not off and abs(full - 40 * .95) < 1.5 and set(k.stems) >= {'drums', 'bass', 'synth'}, 'with a kick on every beat', '%.1f full kicks in 40 beats' % full)
    bpy.ops.chimera_daw.connect()
    daw.until(lambda: follow.link.on and follow.link.take(), 5)
    both, t0 = [], time.monotonic()
    while time.monotonic() - t0 < 4:
        follow.tick()
        if follow.now and follow.now.run:
            f = 1 + follow.now.pos * beat * 30
            both.append([(follow.values[x], c[x].evaluate(f)) for x in ('drums', 'bass', 'synth', 'mix', 'energy', 'drop') + tuple(channels.BANDS)])
        time.sleep(1 / 60)
    a = np.array(both).mean(0)
    check(np.abs(a[:6, 0] - a[:6, 1]).max() < .08 and np.abs(a[6:, 0] - a[6:, 1]).mean() < .05, 'and it moves things as far as the same song does live', 'levels within %.2f, bands within %.2f on average' %
          (np.abs(a[:6, 0] - a[:6, 1]).max(), np.abs(a[6:, 0] - a[6:, 1]).mean()))
    bpy.ops.chimera_daw.disconnect()
    d.away()


def src_band(b, j, r):
    """What band b should be on frame j: the average of what it was while that frame lasts."""
    lo, hi = j * 60 / r, (j + 1) * 60 / r
    total = sum((min(i + 1, hi) - max(i, lo)) * ((i + b * 16) % 256) / 255 for i in range(int(lo), math.ceil(hi)))
    return total / (hi - lo)


def switching(sc, e, path):
    """Live over a loaded song and back."""
    cube = bpy.data.objects['Cube']
    react.add(cube, 'SCALE', 'kick', 1)
    sc.frame_set(11)
    a = seen(cube).delta_scale[0]
    d = open_daw()
    bpy.ops.chimera_daw.connect()
    daw.until(lambda: follow.link.on and follow.link.take(), 5)
    got = []
    for j in range(50):
        follow.tick()
        sc.frame_set(12 + j % 3)
        got.append((e['kick'], follow.values['kick'], e['beat']))
        time.sleep(.01)
    check(abs(a - 1.9) < 1e-5 and all(x == y for x, y, _ in got) and max(x for x, _, _ in got) > .9 and got[-1][2] > got[0][2], 'live over a loaded song: the keys keep quiet')
    # a render while live uses the song on the timeline
    cam = sc.camera
    r = sc.render
    r.engine, r.resolution_x, r.resolution_y, r.filepath = 'BLENDER_WORKBENCH', 32, 32, os.path.join(folder, 'live.png')

    def picture():
        bpy.ops.render.render(write_still=True)
        im = bpy.data.images.load(r.filepath)
        px = np.array(im.pixels[:])
        bpy.data.images.remove(im)
        return px
    sc.frame_set(26)
    control.write(e, {'kick': .123})
    while_live = picture()
    back = control.hushed(e) and not follow._rendering
    saved = os.path.join(folder, 'live.blend')
    bpy.ops.wm.save_as_mainfile(filepath=saved, copy=True)
    bpy.ops.chimera_daw.disconnect()
    sc.frame_set(26)
    check(not control.hushed(e) and abs(e['kick'] - .9) < 1e-5 and abs(seen(cube).delta_scale[0] - 1.9) < 1e-5, 'disconnected, the song plays from its keys as before')
    song_on = picture()
    control.hush(e)
    control.write(e, {'kick': .123})
    differs = np.abs(picture() - song_on).max()
    control.hush(e, False)
    check(cam and back and np.abs(while_live - song_on).max() < .02 < .2 < differs, 'a render made while live shows the song on the timeline, and then it was live again')
    d.away()
    chimera_daw.unregister()
    bpy.ops.wm.open_mainfile(filepath=saved)
    e = control.find()
    bpy.context.scene.frame_set(26)
    check(not control.hushed(e) and abs(e['kick'] - .9) < 1e-5, 'a file saved while live plays its song, also where the add-on isn\'t')
    chimera_daw.register()


def refusing():
    good = make_kit.write(os.path.join(folder, 'good'), seconds=.2)
    plain = json.load(open(os.path.join(good, 'song.json')))
    outside = os.path.join(folder, 'outside.wav')
    make_kit.wav(outside, lambda t: 0, .1)
    bad = os.path.join(folder, 'bad')
    make_kit.write(bad, seconds=.2)
    os.symlink(outside, os.path.join(bad, 'stems', 'Link.wav'))
    open(os.path.join(bad, 'notes.wav'), 'w').write('not a sound' * 20)
    ch = plain['channels']
    cases = {
        'not from the DAW': {'app': 'Other'}, 'a newer one': {'v': 2}, 'no version': {'v': '1'}, 'no tempo': {'bpm': 'fast'}, 'a tempo of nothing': {'bpm': 0}, 'a tempo without end': {'bpm': float('inf')},
        'no length': {'n': 'all of it'}, 'far too long': {'n': 10 ** 9}, 'a length that disagrees': {'seconds': 5}, 'no channels': {'channels': []}, 'a channel too short': {'channels': dict(ch, kick=[1, 2])},
        'words in a channel': {'channels': dict(ch, kick=['x'] * make_kit.N)}, 'a channel with no end': {'channels': dict(ch, bass=[float('nan')] * make_kit.N)}, 'a channel of lists': {'channels': dict(ch, bass=[[1]] * make_kit.N)},
        'a channel of huge numbers': {'channels': dict(ch, bass=[10 ** 400] * make_kit.N)}, 'a spectrum too narrow': {'bands': [[1, 2]] * make_kit.N}, 'a spectrum of words': {'bands': [['a'] * 16] * make_kit.N},
        'a mix outside': {'mix': '../outside.wav'}, 'a mix by its full path': {'mix': outside}, 'a stem through a link': {'stems': {'drums': 'stems/Link.wav'}}, 'a stem that is missing': {'stems': {'drums': 'stems/No.wav'}},
        'a stem that is no sound': {'stems': {'drums': 'notes.wav'}}, 'no mix': {'mix': None}, 'stems that are no list': {'stems': 'all'}, 'a zero in a name': {'mix': 'mix\0.wav'}}
    quiet, odd = [], []
    for what, change in cases.items():
        with open(os.path.join(bad, 'song.json'), 'w') as f:
            json.dump(dict(plain, **change), f)
        try:
            kit.read(bad)
            odd.append(what)
        except kit.KitError as x:
            quiet.append(str(x))
        except Exception as x:
            odd.append('%s: %r' % (what, x))
    for what, text in (('not JSON', '{"app":'), ('a list', '[]'), ('deep', '[' * 100000), ('nothing', '')):
        open(os.path.join(bad, 'song.json'), 'w').write(text)
        try:
            kit.read(bad)
            odd.append(what)
        except kit.KitError as x:
            quiet.append(str(x))
        except Exception as x:
            odd.append('%s: %r' % (what, x))
    check(not odd and all(20 < len(x) < 170 for x in quiet), 'damaged songs are refused with a reason', ', '.join(odd) or '%d kinds, like: %s' % (len(quiet), quiet[-5]))
    for p, w in ((os.path.join(folder, 'no such'), 'no such folder'), (folder, 'song.json')):
        try:
            kit.read(p)
            check(False, 'a folder that is no song')
        except kit.KitError as x:
            check(w in str(x), 'and so is a folder that is no song', x)
    before = open_scene_print(bpy.context.scene)
    said = shut_up(bpy.ops.chimera_daw.load_song, filepath=bad)
    check("can't be read" in said and open_scene_print(bpy.context.scene) == before, 'the button says so too, and changes nothing', said.strip()[:80])
    got = kit.read(make_kit.write(bad, seconds=.2, sections=[{'at': 'x'}, 5, {'name': 'A\nB' * 50, 'kind': 'odd', 'at': 4, 'bars': -3}], title='T' * 999, extra={'a': 1}, channels=dict(ch, cowbell=[1], vocals=None)))
    check(len(got.title) == 120 and got.sections[-1]['bars'] == 1 and got.sections[-1]['kind'] == 'calm' and not got.lines['vocals'].any(), 'small oddities are put right')


for part in (registering, living, reacting, starting, loading, written, refusing):
    print('--- %s' % part.__name__)
    try:
        part()
    except Exception:
        traceback.print_exc()
        check(False, '%s ran to its end' % part.__name__)
if hasattr(bpy.types.WindowManager, 'chimera_daw'):
    chimera_daw.unregister()
print('blender: %d passed, %d failed' % (daw.passed, daw.fails), flush=True)
sys.exit(daw.fails > 0)
