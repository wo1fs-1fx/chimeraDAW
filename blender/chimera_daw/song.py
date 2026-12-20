"""A written song into a scene: the channels as keys on the empty, the mix in the sequencer, the sections as markers."""
import os
import time

from . import control, follow, kit, link

MARKERS = 'chimera_daw_markers'         # on the scene: which of its markers came from here


def rate(sc):
    return sc.render.fps / sc.render.fps_base


def load(k, sc):
    """Puts a song (kit.Kit) on this scene's timeline, from its first frame on. Its frame rate stays. -> what happened, in words"""
    if follow.on():
        follow.stop()
    fps, start = rate(sc), sc.frame_start
    n = kit.count(k, fps)
    o = control.ensure(sc)
    control.set_keys(o, {c: kit.fit(k, c, fps) for c in k.lines}, start)
    control.hush(o, False)
    o[control.SONG] = {'title': k.title, 'folder': k.folder, 'bpm': float(k.bpm), 'key': k.key, 'fps': float(fps), 'start': start, 'frames': n}
    sc.use_preview_range = False
    sc.frame_end = start + n - 1
    _sound(k, sc, start, n)
    _markers(k, sc, start, fps)
    sc.sync_mode = 'AUDIO_SYNC'
    sc.frame_set(start)
    return '%s is on the timeline: %d frames at %g a second' % (k.title, n, round(fps, 3))


def _sound(k, sc, start, n):
    """The mix, in the first row that is free for as long as it takes."""
    rows = sc.sequence_editor_create().strips
    for s in list(rows):
        if control.MARK in s:
            rows.remove(s)
    free = next((r for r in range(1, 128) if not any(s.channel == r and s.left_handle < start + n + 1 and s.right_handle > start for s in rows)), 128)
    s = rows.new_sound(k.title, k.mix, free, start)
    s[control.MARK] = 1


def _markers(k, sc, start, fps):
    old = {(m['name'], m['frame']) for m in sc.get(MARKERS, [])}
    for m in list(sc.timeline_markers):
        if (m.name, m.frame) in old:
            sc.timeline_markers.remove(m)
    made = []
    for s in k.sections:
        m = sc.timeline_markers.new(s['name'], frame=start + round(s['at'] * 60 / k.bpm * fps))
        made.append({'name': m.name, 'frame': m.frame})
    sc[MARKERS] = made


def info(o):
    """What is keyed on the empty, or None: title, folder, bpm, key, fps, start, frames."""
    d = o.get(control.SONG) if o is not None else None
    try:
        return d.to_dict() if d is not None and control.curves(o) else None
    except AttributeError:
        return None


def place():
    """Where the DAW writes songs for Blender."""
    if os.environ.get('CHIMERA_DAW_HOME'):
        return os.path.join(link.home(), 'Recordings')
    return os.path.expanduser('~/Music/Chimera DAW')


_found, _when = [], 0.0


def written():
    """The songs lying there, the newest first: [(name, folder)]"""
    global _found, _when
    if time.monotonic() - _when > 2:
        _when, got = time.monotonic(), []
        try:
            for d in os.scandir(place()):
                f = os.path.join(d.path, 'song.json')
                if d.is_dir() and os.path.isfile(f):
                    got.append((os.path.getmtime(f), d.name, d.path))
        except OSError:
            pass
        _found = [(name, path) for _, name, path in sorted(got, reverse=True)[:12]]
    return _found
