"""The add-on in the real ChimeraMX, without a window.
    Mixxer -b --factory-startup --app-template Mixxer --python test_mx.py -- APPBINARY FOLDER
Or with ChimeraMX's package in plain Blender, for a version there is no app of:
    blender -b --factory-startup --python test_mx.py -- APPBINARY FOLDER /path/to/chimeraMX/src"""
import json
import os
import sys
import time
import traceback

HERE = os.path.dirname(os.path.abspath(__file__))
sys.dont_write_bytecode = True
sys.path[:0] = [HERE, os.path.dirname(HERE)]
import bpy                              # noqa: E402
import numpy as np                      # noqa: E402

import daw                              # noqa: E402
import make_kit                         # noqa: E402
import paper                            # noqa: E402
from daw import check, until            # noqa: E402

binary, folder, *source = sys.argv[sys.argv.index('--') + 1:]
if source:
    sys.path.insert(0, source[0])
    import mixxer
    mixxer.register()
from mixxer import bake, jobs, live, orbits        # noqa: E402
from mixxer.viz import layers                      # noqa: E402

NAMES = ('start', '_spawn', '_stand_ins', 'helper_path', 'source_label', 'source_choices', '_orbit', 'WAVE_BANDS')
theirs = {n: getattr(live, n) for n in NAMES}
import chimera_daw                      # noqa: E402
from chimera_daw import control, link, mx, react, ui        # noqa: E402

sc, ctx = bpy.context.scene, bpy.context
d = daw.Daw(binary, folder)
os.environ['CHIMERA_DAW_HOME'] = d.home


def ctrl(name):
    return float(bpy.data.objects['AUDIO_CTRL'].get(name, 0.0))


def place_of(line):
    """Where the DAW's beat is this moment, for a link of our own."""
    with line._lock:
        return line._clock.line(time.monotonic()) + line._clock.off


def play(seconds, each=None, fps=24.0, beside=None):
    """The timeline running in real time, dropping frames as Blender does, and ChimeraMX's own watcher beside it."""
    t0, f0, last, out = time.perf_counter(), sc.frame_current, 0, []
    span = sc.frame_end - sc.frame_start + 1
    while time.perf_counter() - t0 < seconds:
        n = max(last + 1, int((time.perf_counter() - t0) * fps))
        early = place_of(beside) if beside else 0
        sc.frame_set(sc.frame_start + (f0 - sc.frame_start + n) % span)
        late = place_of(beside) if beside else 0
        last = n
        if n % 5 == 0:
            live._watch()
        c = orbits.ctrl()
        out.append({'t': time.perf_counter() - t0, 'early': early, 'late': late, 'beat': ctrl('beat'), 'bar': ctrl('bar'), 'kick': ctrl('kick'), 'drop': ctrl('drop'), 'bpm': live.L.bpm,
                    'phase': float(c.get('orbit_phase', 0.0)) if c else 0.0, 'state': (live.L.orb or {}).get('state'), **(each() if each else {})})
        time.sleep(max(0.0, t0 + (n + 1) / fps - time.perf_counter()))
    return out


def wave(name):
    me = bpy.data.objects['MX_DATA_Wave'].data
    a = me.attributes.get(name)
    v = np.zeros(len(me.vertices), np.float32)
    if a is not None:
        a.data.foreach_get('value', v)
    return v[live.L.B.ns - 12000:live.L.B.ns]


def piece_in(drawn, real):
    """How like the real sound what is drawn is, frame by frame: each frame's 333 samples, wherever in the real ones they are."""
    out = []
    for i in range(3, 27):
        x = drawn[-333 * (i + 1) - 1:-333 * i - 1]
        x = x - x.mean()
        if np.abs(x).max() < .05:
            continue
        near = real[-333 * (i + 6):len(real) - 333 * max(0, i - 4)]
        rows = np.lib.stride_tricks.sliding_window_view(near, len(x))
        rows = rows - rows.mean(1, keepdims=True)
        out.append(float((np.abs(rows @ x) / (np.linalg.norm(rows, axis=1) * np.linalg.norm(x) + 1e-9)).max()))
    return float(np.median(out)) if out else 0.0


def panel():
    return paper.draw(ui.MIXXER_PT_chimera_daw)


def going_in():
    chimera_daw.register()                          # ChimeraMX has been up for a while, as when the DAW puts the add-on in
    chimera_daw.register()
    check(mx.live is live and all(getattr(live, n) is not theirs[n] for n in NAMES if n != 'WAVE_BANDS') and not mx.trouble, 'it finds %s\'s live mode' % mx.called())
    c = live.source_choices()
    check(c[0][0] == 'DAW' and c[0][1] == 'Chimera DAW' and c[1][0] == 'SYSTEM' and live.source_label('DAW') == 'Chimera DAW' and live.source_label('SYSTEM') == theirs['source_label']('SYSTEM'),
          'Chimera DAW is the first thing it can listen to', ', '.join(x[1] for x in c[:3]))
    said = panel()
    check('Follow Chimera DAW Live' in said and 'Load Song...' in said and paper.draw(ui.CHIMERA_DAW_PT_live) == said and ui.MIXXER_PT_chimera_daw.poll(ctx), 'its tab has a panel for it, and so has the sidebar', ' | '.join(said))
    sc.mixxer_live.source_menu = 'DAW'
    again = [x[0] for x in live.source_choices(sc.mixxer_live.source)]
    check(sc.mixxer_live.source == 'DAW' and sc.mixxer_live.source_menu == 'DAW' and again.count('DAW') == 1, 'it can be picked in the menu, and stays picked')


def following(with_song):
    """Live from the DAW over what is loaded, and back."""
    was = picture_of_scene()
    helper = mx.was['helper_path']
    mx.was['helper_path'] = lambda: None            # as if its helper program were missing: this source needs none
    sc.mixxer_live.loop_frames = 120
    r = bpy.ops.chimera_daw.mx_follow()
    mx.was['helper_path'] = helper
    live._watch()
    check(r == {'FINISHED'} and live.L.running and live.active(sc) and mx.following(), 'it starts without its helper program, and with the DAW closed')
    until(lambda: (live._events(), live.L.error)[1], 3)
    check("isn't open" in live.L.error and live.L.proc.poll() is None and "isn't open" in ' '.join(panel()), 'and says that it waits for the DAW', live.L.error)
    d.open()
    until(lambda: (live._events(), not live.L.error and mx.feed.on)[1], 5)
    ref = link.Link().start()
    until(lambda: ref.take(), 3)
    play(.3)
    layers.apply_look('STEMS')
    looks = sorted(str(layers.get_input(layers.viz_mod(o), 'Source')) for o in layers.layer_objects())
    check(looks == ['Bass', 'Drums', 'Other'], 'a Look finds the song\'s stems', ', '.join(looks))
    sc.mixxer_orbit.preset = 'AUTO'
    live._scan(sc, force=True)

    def each():
        n = ref.take()
        return {'ref_drop': n.ch['drop'], 'ref_kicks': sum(h == 'kick' for h, _ in n.hits), 'kick_acc': ctrl('kick_acc'), 'snare': ctrl('snare'), 'bass': ctrl('bass'), 'drums': ctrl('drums'),
                'vocals': ctrl('vocals'), 'hit': ctrl('bass_hit')}
    play(.4, each)
    rec = play(6.0, each, beside=ref)
    b, lag = np.array([r['beat'] for r in rec]), []
    for r in rec:                                                           # the same place in the bar as the DAW was, at some moment while that frame was made
        x = r['beat'] + 4 * round((r['early'] - r['beat']) / 4)
        lag.append(max(r['early'] - x, x - r['late'], 0.0))
    kicks, beats = sum(r['ref_kicks'] for r in rec), int(b[-1]) - int(b[0])
    ups = sum(y['kick'] > x['kick'] + .3 and y['kick'] > .9 for x, y in zip(rec, rec[1:]))
    check(abs(live.L.bpm - 174) < .01 and max(lag) < .02 and np.diff(b).min() >= 0 and abs(b[-1] - live.L.beat) < 1e-9, 'its beat is the DAW\'s beat, from the first frame on', 'at most %.3f beats apart, %.2f BPM' % (max(lag), live.L.bpm))
    check(abs(ups - beats) <= 1 and abs(kicks - beats) <= 1 and max(r['kick'] for r in rec) > .94, 'every kick, at its strength', '%d beats, %d kicks, the loudest %.2f' % (beats, ups, max(r['kick'] for r in rec)))
    acc = rec[-1]['kick_acc'] - rec[0]['kick_acc']
    check(abs(acc / .95 - beats) < 1.6, 'and its kick counter counts them', '%.1f' % acc)
    check({r['drop'] for r in rec} == {0.0, 1.0} and sum(r['drop'] != r['ref_drop'] for r in rec) <= 3, 'the drop is on when the DAW\'s is', '%d frames of %d in it' % (sum(r['drop'] for r in rec), len(rec)))
    check(max(r['snare'] for r in rec) > .85 and max(r['bass'] for r in rec) > .5 and max(r['drums'] for r in rec) > .5 and max(r['vocals'] for r in rec) == 0 and max(r['hit'] for r in rec) > .3,
          'the stems are the DAW\'s stems: no voices where there are none', 'snare %.2f, bass %.2f' % (max(r['snare'] for r in rec), max(r['bass'] for r in rec)))
    dph = np.diff([r['phase'] for r in rec])
    check(dph.min() >= 0 and dph.max() < .03 and rec[-1]['phase'] > rec[0]['phase'], 'the camera that follows the song turns smoothly', '%.3f turns, at most %.4f a frame' % (rec[-1]['phase'] - rec[0]['phase'], dph.max()))
    stems, real = {s: wave('wave_' + s) for s in ('mix', 'drums', 'bass', 'other', 'vocals')}, {p: mx.feed.parts[p].newest(16000) for p in ('drums', 'bass', 'synth', 'fx')}
    own = {'drums': piece_in(stems['drums'], real['drums']), 'bass': piece_in(stems['bass'], real['bass']), 'other': piece_in(stems['other'], real['synth'] + real['fx'])}                # what is neither drums nor bass nor voices: the synth, and the echo and the reverb
    cross = max(piece_in(stems['drums'], real['synth']), piece_in(stems['other'], real['drums']), piece_in(stems['mix'], real['synth']))
    check(min(own.values()) > .98 and cross < .9 and np.abs(stems['vocals']).max() < .01 and .3 < np.abs(stems['mix']).max() <= 1.5, 'a visualizer set to a stem draws that stem, not a band of the mix',
          ', '.join('%s %.3f' % x for x in own.items()) + ' alike; another one %.2f' % cross)
    said = panel()
    check('Known Song' in said and '174 BPM' in said and said[-1] == 'Load Song...', 'the panel says what is playing', ' | '.join(said))
    ms = float(np.mean(live.L.cpu[-60:]))
    check(ms < 12 and live.L.errors == 0, 'and a frame is quick to make', '%.1f ms' % ms)
    box = bpy.data.objects.get('My Box') or bpy.data.objects.new('My Box', bpy.data.meshes.new('My Box'))
    if box.name not in sc.objects:
        sc.collection.objects.link(box)
        react.add(box, 'SCALE', 'kick', 1) if control.ensure(sc) else None
    size = play(1.2, lambda: {'size': box.evaluated_get(ctx.evaluated_depsgraph_get()).delta_scale[0]})
    check(max(r['size'] for r in size) > 1.9 and min(r['size'] for r in size) < 1.2, 'an object of your own follows it as well', 'up to %.2f' % max(r['size'] for r in size))
    if with_song:
        stop_and_compare(was, ref)
        sc.frame_set(int(bpy.data.objects['AUDIO_CTRL']['mx_start']) + 24 * 5)
        a = box.evaluated_get(ctx.evaluated_depsgraph_get()).delta_scale[0]
        check(abs(a - 1.9) < 1e-4 and not control.hushed(control.find()), 'and after that the song that is loaded', '%.2f on a kick' % a)
        return
    # from the DAW to another source and back, while it streams: the camera goes on from where it is
    at, turn = ctrl('beat'), float(orbits.ctrl()['orbit_phase'])
    live.L.orb = dict(live.L.orb, beat=at + 5000.6)
    live.start(ctx, 'DAW')
    until(lambda: mx.feed.on, 3)
    hop = play(.8)
    check(0 <= hop[0]['beat'] - (at + 5000.6) < 4.2 and float(orbits.ctrl()['orbit_phase']) - turn < .35 and np.diff([r['beat'] for r in hop]).min() >= 0, 'coming from another source, the count goes on from where its camera was', '%.1f after %.1f' % (hop[0]['beat'], at + 5000.6))
    # the timeline paused while the song goes on
    at = ctrl('beat')
    time.sleep(2.2)
    on = play(.6)
    check(0 <= on[0]['beat'] - at < .6 and np.diff([r['beat'] for r in on]).max() < .6, 'paused for a while, its camera goes on from where it stood', '%.2f after %.2f' % (on[0]['beat'], at))
    # its ÷2 button, the DAW's Stop and jumps, and the DAW gone for a while: the beat never goes back, nothing jerks
    bpy.ops.mixxer.live_tempo(action='HALF')
    half = play(.8)
    bpy.ops.mixxer.live_tempo(action='RESET')
    d.say(c='run', on=0)
    time.sleep(.1)
    rest = play(.7)
    d.say(c='run', on=1, at=8)
    more = play(1.5)
    d.say(c='jump', s=0, q=0)
    more += play(1.2)
    d.close()
    gone = play(.8)
    quiet, alive, said = ctrl('kick'), live.L.running and live.L.proc.poll() is None, live.L.error
    d.open()
    until(lambda: mx.feed.on, 5)
    back = play(1.8)
    every = [r['beat'] for r in half + rest + more + gone + back]
    bars = [r['bar'] for r in half + rest + more + gone + back]
    check(abs(half[-1]['bpm'] - 87) < .01 and abs(rest[-1]['bpm'] - 174) < .01, '÷2 counts it half as fast, until Reset', '%.0f BPM' % half[-1]['bpm'])
    check(abs(rest[-1]['beat'] - rest[6]['beat']) < 1e-6 and rest[-1]['kick'] < .05, 'when the DAW is stopped everything stands still')
    check(quiet < .05 and alive and "isn't open" in said, 'when it is closed the visuals wait for it', said)
    check(back[-1]['beat'] > gone[-1]['beat'] + 2 and not live.L.error and live.L.running, 'and go on when it is open again')
    check(np.diff(every).min() >= 0 and np.diff(bars).min() >= 0 and np.diff(bars).max() < .5, 'through all of that the beat never went back and the camera never jumped', 'at most %.2f bars in a frame' % np.diff(bars).max())
    stop_and_compare(was, ref)


def picture_of_scene():
    o = bpy.data.objects
    k = o.get('AUDIO_CTRL')
    return {'frames': (sc.frame_start, sc.frame_end), 'song': sc.get('mixxer_song'), 'markers': sorted((m.name, m.frame) for m in sc.timeline_markers), 'sync': sc.sync_mode, 'volume': sc.audio_volume,
            'meshes': {n: (o[n].data.name, len(o[n].data.vertices)) for n in live.DATA_OBJS if n in o},
            'keys': k.animation_data.action.name if k is not None and k.animation_data and k.animation_data.action else None}


def stop_and_compare(was, ref):
    import threading
    line = mx.feed
    bpy.ops.chimera_daw.mx_stop()
    ref.stop()
    until(lambda: not line._thread.is_alive(), 2)
    now = picture_of_scene()
    same = {k for k in was if now[k] == was[k]}
    check(not live.active(sc) and live.L.proc is None and not mx.following() and not line._thread.is_alive() and live.WAVE_BANDS is theirs['WAVE_BANDS'] and
          not [t for t in threading.enumerate() if t.name.startswith('chimera-daw')], 'Stop lets go of the DAW')
    check(same == set(was), 'and the scene is as it was before', ', '.join('%s: %s, was %s' % (k, str(now[k])[:60], str(was[k])[:60]) for k in was if k not in same) or 'song, markers, frames, keys')
    d.close()


def importing():
    path = make_kit.write(os.path.join(folder, 'Sums for Blender'))
    t0 = time.time()
    r = bpy.ops.chimera_daw.load_song(filepath=path)
    job = json.load(open(os.path.join(next(iter(jobs.JOBS.values()))['meta']['dir'], 'job.json')))
    check(r == {'FINISHED'} and not job['separate'] and not job['drums_split'] and not job['neural'] and job['grid']['midi']['map']['tempos'] == [[0, 500000]] and job['downbeat_time'] == 0 and
          {i['role'] for i in job['inputs']} == {'MIX', 'DRUMS', 'BASS', 'SYNTH'}, 'Load Song hands the stems to its importer: nothing to split, no tempo to guess')
    while jobs.JOBS and time.time() - t0 < 60:
        time.sleep(.1)
        jobs._poll()
    info = bake.song(sc) or {}
    b = info.get('beats', {})
    grid = json.load(open(os.path.join(sc['mixxer_dir'], 'analysis.json')))['beats']
    bt = np.array(grid['beat_times'])
    check(info.get('name') == 'Sums' and abs(b.get('bpm', 0) - 120) < 1e-3 and abs(bt[0]) < 1e-9 and grid['beat0_index'] == 0 and grid['downbeats'][:3] == [0, 4, 8] and abs(np.diff(bt) - .5).max() < 1e-6, 'it comes in by its name, at exactly its tempo, with bar 1 at the start',
          '%s, %.2f BPM, in %.0f s' % (info.get('name'), b.get('bpm', 0), time.time() - t0))
    secs = [(s['label'], round(s['start'], 2), round(s['end'], 2)) for s in info.get('sections', [])]
    check(secs == [('Build', 0, 8), ('Drop', 8, 24), ('Outro', 24, 32)], 'and the DAW\'s own sections', secs)
    s0 = int(bpy.data.objects['AUDIO_CTRL']['mx_start'])
    got = []
    for t in (4, 7.9, 8.1, 16, 23.9):
        sc.frame_set(s0 + int(t * 24))
        got.append(ctrl('drop'))
    check(got == [0, 0, 1, 1, 1], 'so its drop is the drop', got)
    ball = bpy.data.objects.new('Ball', bpy.data.meshes.new('Ball'))
    sc.collection.objects.link(ball)
    for o in ctx.selected_objects:
        o.select_set(False)
    ball.select_set(True)
    ctx.view_layer.objects.active = ball
    bpy.data.objects.remove(control.find())                                 # as if nothing had been made to react before
    bpy.ops.chimera_daw.react(channel='bass', target='HEIGHT', amount=2)
    sc.frame_set(s0 + 24)
    up = ball.evaluated_get(ctx.evaluated_depsgraph_get()).delta_location.z
    sc.frame_set(s0 + 24 * 3)
    check(abs(up - 1.6) < 1e-3 and abs(ball.evaluated_get(ctx.evaluated_depsgraph_get()).delta_location.z - .2) < 1e-3, 'and what you make react afterwards follows that song', '%.2f m up on the bass' % up)
    bpy.data.objects.remove(ball)


def going_out():
    d.open()
    bpy.ops.mixxer.live_start(source='DAW')
    until(lambda: mx.feed.on, 5)
    play(.5)
    line = mx.feed
    chimera_daw.unregister()
    back = [n for n in NAMES if getattr(live, n) is not theirs[n]]
    check(not back and not line._thread.is_alive() and not live.active(sc) and sc.mixxer_live.source == 'SYSTEM' and live.source_choices()[0][0] == 'SYSTEM',
          'switched off while live: it stops, and every function of ChimeraMX is its own again', ', '.join(back))
    d.close()
    gone = live._stand_ins
    del live._stand_ins
    chimera_daw.register()
    check(mx.live is None and '_stand_ins' in mx.trouble and any('works in a way' in x for x in panel()) and all(getattr(live, n) is theirs[n] for n in NAMES if n != '_stand_ins'), 'a ChimeraMX it doesn\'t know is left alone, and the panel says so', mx.trouble)
    check(bpy.ops.chimera_daw.mx_follow() == {'CANCELLED'}, 'and the button does nothing but say it too')
    live._stand_ins = gone
    mx.attach()
    check(mx.live is live and not mx.trouble, 'until it is one it knows')
    chimera_daw.unregister()
    check(all(getattr(live, n) is theirs[n] for n in NAMES), 'and all is back once more')


for name, part in (('going in', going_in), ('following, nothing loaded', lambda: following(False)), ('importing', importing),
                   ('following, over a song', lambda: following(True)), ('going out', going_out)):
    print('--- ' + name)
    try:
        part()
    except Exception:
        traceback.print_exc()
        check(False, '%s ran to its end' % name)
d.away()
print('chimeramx: %d passed, %d failed' % (daw.passed, daw.fails), flush=True)
sys.exit(daw.fails > 0)
