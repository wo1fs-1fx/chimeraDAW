"""Opens a song that Chimera DAW wrote for Blender:

    blender --python open_kit.py -- FOLDER

In Blender it lands on the timeline of a new starter scene, in ChimeraMX it goes to the importer. The add-on need not be installed:
then the one this file belongs to is used, until that Blender is closed.
"""
import os
import sys

import bpy


def addon():
    """The add-on that is switched on in this Blender, or else our own."""
    for name in bpy.context.preferences.addons.keys():
        m = sys.modules.get(name)
        if name.rpartition('.')[2] == 'chimera_daw' and hasattr(m, 'ui'):
            return m
    folder = os.path.dirname(os.path.abspath(__file__))
    was, sys.dont_write_bytecode = sys.dont_write_bytecode, True            # we may be inside an app, and that has to stay as it was signed
    sys.path.insert(0, os.path.dirname(folder))
    try:
        import chimera_daw
    finally:
        sys.path.remove(os.path.dirname(folder))
        sys.dont_write_bytecode = was
    if not hasattr(bpy.types.WindowManager, 'chimera_daw'):
        chimera_daw.register()
    return chimera_daw


def open_kit(folder):
    m = addon()
    context = bpy.context
    if not folder:
        raise m.kit.KitError('Which song? blender --python open_kit.py -- FOLDER')
    if m.mx.here():
        return m.ui.load(context, folder)
    k = m.kit.read(folder)
    sc = m.starter.build()
    m.ui.show(context, sc)
    did = m.song.load(k, sc)
    m.ui.whole(context)
    return did


def say(text, bad=False):
    print('Chimera DAW:', text, flush=True)
    windows = bpy.context.window_manager.windows
    if bad and windows and not bpy.app.background:              # without a window on the screen a popup takes Blender down
        with bpy.context.temp_override(window=windows[0]):
            bpy.context.window_manager.popup_menu(lambda menu, _: menu.layout.label(text=text), title='Chimera DAW', icon='ERROR')


def go(folder):
    """-> whether it worked. What went wrong is said on the screen and in the Terminal."""
    windows = bpy.context.window_manager.windows
    try:
        if windows:
            with bpy.context.temp_override(window=windows[0]):
                say(open_kit(folder))
        else:
            say(open_kit(folder))
        return True
    except Exception as e:
        if type(e).__name__ != 'KitError':
            import traceback
            traceback.print_exc()
        say(str(e) or repr(e), True)
        return False


def main():
    given = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
    folder = given[0] if given else ''
    if not bpy.app.background:
        bpy.app.timers.register(lambda: go(folder) and None, first_interval=.8)         # once the window is there
    elif not go(folder):
        sys.exit(1)


if __name__ == '__main__':
    main()
