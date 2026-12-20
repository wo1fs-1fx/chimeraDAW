"""ChimeraMX (Mixxer, until its version 57) with Chimera DAW as something to listen to.

ChimeraMX's live mode hears what the Mac plays and works out the tempo, the hits and the drops by ear. With the DAW as its source
it is told instead: the beat, every hit and the section as they are, and every stem's own sound for the visualizers set to one.

None of its files change. While this add-on is on, a few functions of its live module are swapped for the ones below, and they go
back when it is switched off. If a later ChimeraMX has no such functions, nothing is swapped and the panel says so.
"""
import collections
import importlib
import inspect
import math
import sys
import time

import bpy
import numpy as np

from . import channels, control, kit
from .link import Glide, Link

DAW = 'DAW'
FUNCTIONS = {'start': 2, '_spawn': 1, '_stand_ins': 1, 'helper_path': 0, 'source_label': 1, 'source_choices': 1}        # and how many things each is given
THINGS = ('L', 'StreamRing', 'WAVE_BANDS', 'WAVE_SR', 'live_dsp')
KIT = 'chimera_daw_kit'                # on the scene: the folder its song came from, and where ChimeraMX keeps that song
ROLES = {'drums': 'DRUMS', 'bass': 'BASS', 'vocals': 'VOCALS', 'synth': 'SYNTH', 'other': 'OTHER', 'fx': 'FX'}

live = None                     # ChimeraMX's live module, while we are in it
was, ours = {}, {}              # its functions, and what stands in their place
trouble = ''                    # why it can't follow the DAW
feed = None
_starting = False


def here():
    return 'mixxer' in sys.modules and hasattr(bpy.types.Scene, 'mixxer')


def called():
    """What this copy calls itself."""
    return (getattr(sys.modules.get('mixxer'), 'bl_info', None) or {}).get('name', 'ChimeraMX')


def following():
    return live is not None and isinstance(live.L.proc, Proc) and live.L.running


# ---------------------------------------------------------------------- what it hears
class Sound:
    """The last few seconds of a part, 8000 samples a second, and the moments something in it began."""

    def __init__(self):
        self.x, self.w = np.zeros(1 << 15, np.float32), 0
        self.slow, self.since = -60.0, 1.0
        self.began = collections.deque(maxlen=64)

    def push(self, x, rate):
        x = x[-len(self.x):]
        at = (self.w + np.arange(len(x))) % len(self.x)
        self.x[at] = x
        self.w += len(x)
        dt, loud = len(x) / rate, 10 * math.log10(float(np.dot(x, x)) / len(x) + 1e-10)
        self.since += dt
        if loud > self.slow + 5 and loud > -46 and self.since > .12:
            self.began.append((time.monotonic(), min(max((loud + 46) / 34, .3), 1.0)))
            self.since = 0.0
        self.slow += (loud - self.slow) * (1 - math.exp(-dt / .07))

    def newest(self, k, late=0):
        return self.x[(self.w - late - k + np.arange(k)) % len(self.x)]


class Feed(Link):
    """The DAW's line, poured into where ChimeraMX's own helper would pour the sound."""

    def __init__(self, state):
        super().__init__('mix,parts', name='chimera-daw-for-mx')
        self.ring, self.events = state.ring, state.events
        self.rate, self.parts = 48000.0, collections.defaultdict(Sound)
        self.delay, self.t, self.now = 0.0, time.monotonic(), None
        self.fell = {}                                              # hits of the stems, falling
        self.count, self.factor, self.shift, self.glide = None, 1.0, 0.0, Glide()
        self.before = (getattr(state, 'orb', None) or {}).get('beat')                  # where its camera is, when it listened to something else until now
        self.told = {}

    # on the link's thread
    def changed(self, state, note):
        if state == 'on':
            self.events.put({'event': 'format', 'rate': self.rate})
        elif state == 'looking':
            self.events.put({'event': 'error', 'message': note + ('. Open it, and this goes on by itself' if note.endswith('open') else '')})

    def sounded(self, part, chans, rate, data):
        x = np.frombuffer(data, '<f4').reshape(-1, chans)
        if part == 'mix':
            if abs(rate - self.rate) > 1:
                self.rate = rate
                self.events.put({'event': 'format', 'rate': rate})
            self.ring.push(np.repeat(x, 2, 1) if chans == 1 else x[:, :2])
        else:
            self.parts[part].push(x.mean(1), rate)

    # on Blender's, once a frame
    def look(self, factor=1.0):
        """-> every channel of ChimeraMX's that the DAW can tell"""
        t = time.monotonic()
        dt, self.t = t - self.t, t
        self.delay = _delay()
        n = self.now = self.take(self.delay)
        for part, s in list(self.parts.items()):
            v = self.fell.get(part, 0.0) * math.exp(-4 * dt / .2)
            while s.began and s.began[0][0] <= t - self.delay:
                v = max(v, s.began.popleft()[1])
            self.fell[part] = v
        if n is None:
            at = self.count or self.before or 0.0
            self.told = {'beat': at, 'bar': at / 4}
            return self.told
        self._beat(n, factor, dt > 1.5)
        o = control.find()                                          # your own objects may follow it as well
        if o is not None:
            control.write(o, channels.now(n))
        c, fell = collections.defaultdict(float, n.ch), self.fell
        other = self.rest()
        half = factor != 1.0
        self.told = {
            'kick': c['kick'], 'snare': max(c['snare'], c['clap'], c['rim']), 'hats': max(c['hats'], c['open']), 'toms': c['toms'],
            'cymbals': max(c['ride'], c['open']), 'beat': self.count, 'bar': self.count / 4,
            'beat_pulse': math.exp(-4.5 * (self.count % 1)) * n.run if half else c['beat_pulse'],
            'bar_pulse': math.exp(-4.5 * (self.count % 4)) * n.run if half else c['bar_pulse'],
            'energy': c['energy'], 'drop': c['drop'], 'build': c['build'], 'section': float(n.section),
            'drums': c['drums'], 'bass': c['bass'], 'vocals': c['vocals'], 'vocals_gate': min(max((c['vocals'] - .12) / .2, 0.0), 1.0),
            'synth': c['synth'], 'guitar': c['synth'], 'keys': c['synth'], 'other': max(c[p] for p in other),
            'bass_hit': fell.get('bass', 0.0), 'synth_hit': fell.get('synth', 0.0), 'keys_hit': fell.get('synth', 0.0),
            'guitar_hit': fell.get('synth', 0.0), 'other_hit': max(fell.get(p, 0.0) for p in other)}
        return self.told

    def _beat(self, n, factor, paused):
        """The DAW's beat, counted the way ChimeraMX's ÷2 and ×2 ask for. Its camera turns on it, so it never goes back, and after a
        pause or another source it goes on from where that camera is, at the same place in the bar."""
        c = n.beat * factor + self.shift
        if self.count is None and self.before is None:
            self.count, self.factor, self.shift = n.beat * factor, factor, 0.0
            return
        at = self.before if self.count is None else self.count
        if self.count is None or factor != self.factor or c < at - 1 or paused:
            self.factor = factor
            self.shift = 4 * math.ceil((at - n.beat * factor) / 4 - 1e-6)
            c = n.beat * factor + self.shift
            self.glide.jump(c - at, c)
        self.count = max(at, self.glide(c))

    def rest(self):
        """The parts that are "Other". A song that has none shows its synths there, as it would split into stems."""
        return ('other',) if 'other' in (self.song or {}).get('roles', ()) else ('synth', 'fx')

    def hits(self, name):
        return sum(v for h, v in self.now.hits if h == name) if self.now is not None else 0.0

    def stem(self, names, k):
        late = int(self.delay * 8000)
        return sum(self.parts[p].newest(k, late) for p in names)


class Stem:
    """A stem's own waveform, where ChimeraMX would cut a band out of the mix. band: a piece of the drums, by its pitch."""
    L = 1

    def __init__(self, feed, names, gain, band=None):
        self.feed, self.names, self.gain, self.peak = feed, names, gain, 1e-3
        self.band = live.live_dsp.BandWave(live.WAVE_SR, *band) if band else None

    def step(self, hist, k, dt):
        k = int(k)
        if k <= 0:
            return np.zeros(0, np.float32)
        g = self.gain()                         # the mix's own, so silence stays silent
        if self.band is not None:
            return self.band.step(self.feed.stem(self.names, k + self.band.L - 1) * g, k, dt)
        x = self.feed.stem(self.names or self.feed.rest(), k) * g
        self.peak = max(float(np.abs(x).max()), self.peak * math.exp(-dt / 8), 1e-4)
        return np.clip(x * min(1 / self.peak, 4.0), -1.5, 1.5).astype(np.float32)


# what a visualizer can be set to, and the parts that are it. Hats and cymbals sound above what 8000 samples a second can hold: their lower end stands for them
STEMS = {'drums': ('drums',), 'bass': ('bass',), 'vocals': ('vocals',), 'synth': ('synth',), 'guitar': ('synth',), 'keys': ('synth',), 'sfx': ('fx',), 'other': None}
PIECES = {'kick': (0.0, 150.0), 'snare': (150.0, 2800.0), 'toms': (60.0, 1000.0), 'hats': (2600.0, 0.0), 'cymbals': (2000.0, 0.0)}


def _stems(state):
    """The stems in their places, and on the data mesh: a Look builds a visualizer for every stem it finds there."""
    o, roles = bpy.data.objects.get('MX_DATA_Wave'), (feed.song or {}).get('roles', set())
    if o is not None and roles:
        for s in ('drums', 'bass', 'vocals', 'other'):
            if (s in roles or s == 'other' and roles & {'synth', 'fx'}) and 'wave_' + s not in o.data.attributes:
                o.data.attributes.new('wave_' + s, 'FLOAT', 'POINT')
    if isinstance(state.bands.get('drums'), Stem) and state.bands['drums'].feed is feed:
        return
    gain = lambda: live.L.an.gain() if live.L.an is not None else 0.0           # noqa: E731
    for s, parts in STEMS.items():
        state.bands[s] = Stem(feed, parts, gain)
    for s, band in PIECES.items():
        state.bands[s] = Stem(feed, ('drums',), gain, band)


def _delay():
    sc = bpy.data.scenes.get(live.L.scene) if live is not None else None
    return getattr(getattr(sc, 'mixxer_live', None), 'delay_ms', 0) / 1000


def _told_by(live_dsp):
    """ChimeraMX's analyser, which still draws the mix's waveform and spectrum, but is told the rest."""
    class Told(live_dsp.LiveAnalyzer):
        def _onsets(self, *_):
            pass

        def _update_tempo(self, *_):
            pass

        def _phase(self, *_):
            return None

        def step(self, x, dt_frames, *a, **k):
            if feed is None:
                return super().step(x, dt_frames, *a, **k)
            told = feed.look(self.factor)
            self.kick_acc_t += feed.hits('kick')
            out = super().step(x, dt_frames, *a, **k)
            if feed.now is not None:
                self.bpm = feed.now.bpm
            self.beat = feed.told['beat']
            out['ch'].update(told)
            out.update(bpm=self.bpm * self.factor, locked=1.0, silent_for=0.0)
            return out
    return Told


# ---------------------------------------------------------------------- what stands in for its functions
class Proc:
    """Where ChimeraMX keeps the helper program it started, the line to the DAW. It lives until it is told to stop: that the DAW
    was closed for a while is no reason."""
    stdin = stdout = stderr = None
    pid, returncode = 0, None

    def __init__(self, line):
        self.line = line

    def poll(self):
        return self.returncode

    def terminate(self):
        global feed
        self.returncode = 0
        self.line.stop(0)
        if feed is self.line:
            feed = None
            if live is not None:
                live.WAVE_BANDS = was['WAVE_BANDS']
            quiet(False)

    kill = terminate

    def wait(self, timeout=None):
        self.line.stop(timeout or 2)
        return 0


def source_choices(current=None):
    rest = was['source_choices'](None if current == DAW else current)
    return [(DAW, 'Chimera DAW', 'The song playing in Chimera DAW: its exact beat, hits and drops, and every stem', 'PLAY_SOUND')] + [c for c in rest if c[0] != DAW]


def source_label(source):
    return 'Chimera DAW' if source == DAW else was['source_label'](source)


def helper_path():
    return was['helper_path']() or (__file__ if _starting else None)               # this source needs no helper program


def start(context, source=None):
    global _starting
    _starting = (source or getattr(getattr(context.scene, 'mixxer_live', None), 'source', '')) == DAW
    try:
        return was['start'](context, source)
    finally:
        _starting = False


def _spawn(source):
    global feed
    if source != DAW:
        return was['_spawn'](source)
    L = live.L
    L.stop_evt, L.events, L.ring = type(L.stop_evt)(), type(L.events)(), live.StreamRing()
    try:
        L.an, L.rate, L.bands = ours['Told'](48000.0, L.B.fps, wave_hist_s=4.0), 48000.0, {}
    except Exception as e:                                                          # then it makes its own, and is told a frame later
        print('Chimera DAW: the analyser', repr(e))
    live.WAVE_BANDS = dict(was['WAVE_BANDS'], drums=(0.0, 0.0), sfx=(0.0, 0.0))
    feed = Feed(L)
    L.proc = Proc(feed)
    quiet(True)
    feed.start()
    return True, ''


def _stand_ins(ch):
    out = dict(was['_stand_ins'](ch))
    if feed is None or not isinstance(live.L.proc, Proc):
        return out
    L = live.L
    if not isinstance(L.an, ours['Told']):                                          # the sound has another rate than expected: the same, made for that one
        feed.look()
        try:
            L.an = ours['Told'](L.an.rate, L.an.fps, wave_hist_s=4.0)
        except Exception as e:
            print('Chimera DAW: the analyser', repr(e))
    _stems(L)
    out.update(feed.told)
    return out


def _orbit(scene, ch):
    """The camera that follows the song: it is calm in the DAW's calm sections and breaks, whatever their energy."""
    if feed is not None and feed.now is not None:
        ch = dict(ch, energy=.2 if feed.now.ch.get('calm', 0) > .5 else max(.5, ch.get('energy', 0)))
    return was['_orbit'](scene, ch)


# ---------------------------------------------------------------------- in and out
def attach():
    """Into ChimeraMX's live mode, if it is running and is as we know it."""
    global live, trouble
    found = sys.modules.get('mixxer.live')
    if found is live or found is None or not here():
        if live is not None and found is None:
            detach()
        return
    detach()
    missing = [n for n in THINGS if not hasattr(found, n)]
    for n, takes in FUNCTIONS.items():
        f = getattr(found, n, None)
        try:
            ok = len(inspect.signature(f).parameters) == takes
        except (TypeError, ValueError):
            ok = False
        if not ok:
            missing.append(n)
    if 'L' not in missing:
        missing += ['L.' + n for n in ('proc', 'ring', 'events', 'an', 'B', 'rate', 'bands', 'scene', 'running', 'stop_evt') if not hasattr(found.L, n)]
    told = None
    if not missing:
        try:
            told = _told_by(found.live_dsp)
        except Exception as e:
            missing.append(repr(e)[:60])
    if missing:
        trouble = "This %s works in a way the add-on doesn't know, so it can't follow the DAW live (%s)" % (called(), ', '.join(missing[:3]))
        return
    trouble, live = '', found
    was['WAVE_BANDS'] = found.WAVE_BANDS
    for n in FUNCTIONS:
        was[n], ours[n] = getattr(found, n), globals()[n]
    if len(inspect.signature(getattr(found, '_orbit', lambda: 0)).parameters) == 2:
        was['_orbit'], ours['_orbit'] = found._orbit, _orbit
    ours['Told'] = told
    for n in list(was):
        if n in ours:
            setattr(found, n, ours[n])


def detach():
    """Everything in ChimeraMX as it was."""
    global live, trouble, feed
    trouble = ''
    if live is None:
        return
    if isinstance(live.L.proc, Proc):
        try:
            live.stop(None, restore=True)
        except Exception as e:
            print('Chimera DAW: stopping live', repr(e))
            if live.L.proc is not None:
                live.L.proc.terminate()
                live.L.proc = None
    for n, f in was.items():
        if n == 'WAVE_BANDS' or getattr(live, n, None) is ours.get(n):              # somebody may have put theirs over ours since
            setattr(live, n, f)
    for sc in bpy.data.scenes:
        st = getattr(sc, 'mixxer_live', None)
        if st is not None and st.source == DAW:
            st.source = 'SYSTEM'
    live = feed = None
    was.clear()
    ours.clear()


# ---------------------------------------------------------------------- a written song
def load(context, k, report=None):
    """Hands a song (kit.Kit) to ChimeraMX's importer: the stems as they are, the tempo and bar 1 as known. -> whether it took it"""
    ops, jobs = importlib.import_module('mixxer.ops'), importlib.import_module('mixxer.jobs')
    files = {k.mix: 'MIX'}
    files.update((path, ROLES[s]) for s, path in k.stems.items())
    # As a tempo map, the way it takes one from a MIDI file. Told only a tempo, it would still look for the first beat by ear
    tempo = {'ppq': 960, 'tempos': [[0, round(60e6 / k.bpm)]], 'sigs': [[0, 4, 4]]}
    given = dict(hint_bpm=k.bpm, downbeat_time=0.0, separate=False, drums_split=False, role_map=files, report=report,
                 grid={'midi': {'map': tempo, 'offset': 0.0, 'name': 'Chimera DAW'}, 'force_mode': 'MAP', 'force_bpm': None})
    takes = inspect.signature(ops.start_import).parameters
    begin = jobs.start_analysis

    def told(scene, items, folder, key, opts, done, *a, **kw):                      # it needs no second opinion on the beat, and the song has a name
        return begin(scene, items, folder, key, dict(opts, neural=False, song_name=k.title), done, *a, **kw)
    jobs.start_analysis = told
    try:
        took = ops.start_import(context, list(files), **{a: b for a, b in given.items() if a in takes})
    finally:
        jobs.start_analysis = begin
    if 'FINISHED' not in took:
        return False
    for j in getattr(jobs, 'JOBS', {}).values():
        if j.get('scene') == context.scene.name and j.get('kind') == 'analysis' and j.get('on_done'):
            j['on_done'] = _and_sections(j['on_done'], k)
    return True


def quiet(on):
    """The empty your own objects follow: live values while there are some, else its song's keys."""
    o = control.find()
    if o is not None:
        control.write(o, channels.rest())
        control.hush(o, on)


def fill(o, sc, k=None):
    """The channels of the song that came in last as keys on the empty, so what you make react here follows that song too."""
    folder, kept = sc.get(KIT) or ('', '')
    if not here() or k is None and (control.curves(o) or not folder or kept != sc.get('mixxer_dir')):        # another song has come in since
        return
    try:
        k = k or kit.read(folder)
    except kit.KitError as e:
        print('Chimera DAW:', e)
        return
    c, fps = bpy.data.objects.get('AUDIO_CTRL'), sc.render.fps / sc.render.fps_base
    control.set_keys(o, {name: kit.fit(k, name, fps) for name in k.lines}, int(c.get('mx_start', 1)) if c is not None else 1)
    control.hush(o, following())


def _and_sections(done, k):
    """After the import, the DAW's own sections instead of the ones it heard."""
    def then(scene, job, status):
        done(scene, job, status)
        scene[KIT] = [k.folder, scene.get('mixxer_dir', '')]
        if control.find() is not None:
            fill(control.find(), scene, k)
        try:
            bake = importlib.import_module('mixxer.bake')
            if k.sections:
                bake.set_sections(scene, _sections(k))
        except Exception as e:
            print('Chimera DAW: the sections', repr(e))
    return then


def _sections(k):
    out, beat = [], 60 / k.bpm
    for i, s in enumerate(k.sections):
        a, b = s['at'] * beat, min(k.seconds, (k.sections[i + 1]['at'] if i + 1 < len(k.sections) else 1e9) * beat)
        edge = 'Intro' if i == 0 else 'Outro' if i == len(k.sections) - 1 else 'Break'
        loud = k.lines['energy'][int(a * k.fps):max(int(a * k.fps) + 1, int(b * k.fps))]
        out.append({'start': a, 'end': b, 'bar_start': int(s['at'] // 4), 'bar_end': int(s['at'] // 4) + s['bars'], 'drop_start': s['kind'] == 'drop',
                    'label': {'drop': 'Drop', 'build': 'Build', 'break': 'Break'}.get(s['kind'], edge),
                    'energy': float(loud.mean()) if len(loud) else .5, 'name': s['name']})
    return out
