"""Chimera DAW Link: the song playing in Chimera DAW moves things in Blender and in ChimeraMX, live and in renders."""
import sys

import bpy

from . import channels, control, follow, kit, link, mx, react, song, starter, ui       # all of them now: nothing is read from disk later    # noqa: F401


def _look_for_mx():
    """ChimeraMX may come up after this add-on, or be started in this Blender later."""
    mx.attach()
    return 1.0


_on = False


def register():
    """Also called from a timer with ChimeraMX up already, and again when it is on: then there is nothing left to do."""
    global _on
    if _on:
        return
    for name, m in list(sys.modules.items()):
        if name.rpartition('.')[2] == 'chimera_daw' and getattr(m, '_on', False):
            m.unregister()                  # the copy open_kit.py brought along, or the installed one: one is enough
    _on = True
    ui.register()
    follow.register()
    mx.attach()
    if not bpy.app.timers.is_registered(_look_for_mx):
        bpy.app.timers.register(_look_for_mx, first_interval=.5, persistent=True)


def unregister():
    global _on
    if not _on:
        return
    _on = False
    if bpy.app.timers.is_registered(_look_for_mx):
        bpy.app.timers.unregister(_look_for_mx)
    mx.detach()
    follow.unregister()
    ui.unregister()
