"""Following the DAW live: a timer takes what the link heard and puts it on the empty, sixty times a second."""
import time
import traceback

import bpy
from bpy.app.handlers import persistent

from . import channels, control
from .link import Link

TAB = 'Chimera DAW'
link = None
now = None                  # what was heard last (link.Now)
values = dict.fromkeys(channels.CHANNELS, 0.0)          # and as channels, for the panel
_rendering = False
_drawn = 0.0


def on():
    return link is not None


def start(scene):
    global link
    o = control.ensure(scene)
    control.hush(o)
    if link is None:
        link = Link().start()
    if not bpy.app.timers.is_registered(tick):
        bpy.app.timers.register(tick, persistent=True)


def stop():
    """Let go of the DAW. A loaded song plays from its keys again."""
    global link, now
    if link is not None:
        link.stop()
    link = now = None
    if bpy.app.timers.is_registered(tick):
        bpy.app.timers.unregister(tick)
    rest()


def rest():
    values.update(channels.rest())
    o = control.find()
    if o is None:
        return
    control.write(o, channels.rest())
    control.hush(o, False)


def tick():
    """-> seconds until the next one."""
    try:
        return _tick()
    except Exception:                       # a timer that raises is never called again
        traceback.print_exc()
        return 1.0


def _tick():
    global now
    if link is None:
        return None
    if _rendering:
        if not bpy.app.is_job_running('RENDER'):
            _render_ends()                  # it ended without a word
        return .25
    o = control.find()
    if o is None:                           # it was deleted: there is nothing to move any more
        bpy.app.timers.register(stop)
        return None
    now = link.take()
    values.update(channels.now(now) if now is not None else channels.rest())
    redraw(control.write(o, values))
    return 1 / 60 if link.on else .25


def redraw(moved):
    """The 3D views when something moved, and the panel now and then."""
    global _drawn
    t = time.monotonic()
    panel = t - _drawn > .08
    if panel:
        _drawn = t
    wm = bpy.context.window_manager
    for w in wm.windows if wm else ():
        for a in w.screen.areas:
            if a.type != 'VIEW_3D':
                continue
            for r in a.regions:
                if (moved and r.type == 'WINDOW') or (panel and r.type == 'UI' and r.active_panel_category in (TAB, 'UNSUPPORTED')):
                    r.tag_redraw()


# ---------------------------------------------------------------------- what happens around it
@persistent
def _render_begins(*_):
    """A render wants the song on the timeline, not whatever is sounding. While it runs, nothing here touches the scene."""
    global _rendering
    _rendering = True
    o = control.find()
    if on() and o is not None:
        control.hush(o, False)


@persistent
def _render_ends(*_):
    global _rendering
    _rendering = False
    _live_again()


@persistent
def _live_again(*_):
    """After an undo, a save or a render the keys may be speaking up again."""
    o = control.find()
    if on() and o is not None:
        control.hush(o)


@persistent
def _before_save(*_):
    """A file never stays silent because it was saved while live."""
    o = control.find()
    if on() and o is not None:
        control.hush(o, False)


@persistent
def _file_opened(*_):
    global _rendering
    _rendering = False
    o = control.find()
    if on() and o is None:
        stop()
    elif on():
        control.hush(o)
    elif o is not None:
        control.hush(o, False)


@persistent
def _quitting(*_):
    """The thread that listens ends before Python does."""
    if on():
        link.stop(1)


HANDLERS = (('render_init', _render_begins), ('render_complete', _render_ends), ('render_cancel', _render_ends), ('undo_post', _live_again),
            ('redo_post', _live_again), ('save_pre', _before_save), ('save_post', _live_again), ('save_post_fail', _live_again),
            ('load_post', _file_opened), ('exit_pre', _quitting))


def register():
    for name, f in HANDLERS:
        hooks = getattr(bpy.app.handlers, name)
        if f not in hooks:
            hooks.append(f)


def unregister():
    if on():
        stop()
    for name, f in HANDLERS:
        hooks = getattr(bpy.app.handlers, name)
        if f in hooks:
            hooks.remove(f)
