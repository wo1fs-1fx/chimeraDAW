"""Puts this add-on into the Blender or the ChimeraMX that runs this file, so that it is there at every start:

    APP --background --python install.py -- chimera_daw.zip

Blender remembers which add-ons are on. ChimeraMX can't: it starts from an application template, and Blender gives one of those
a fresh list every time. So there a small file in ChimeraMX's own startup folder switches the add-on on. It does nothing once the
add-on is uninstalled, and deleting it is all it takes to be rid of it.
"""
import os
import sys
import zipfile

import bpy

ME = 'bl_ext.user_default.chimera_daw'
TEMPLATES = ('ChimeraMX', 'Mixxer')             # Mixxer until its version 57
STARTS = '''"""Switches the Chimera DAW add-on on, if it is installed: ChimeraMX starts with a fresh list of add-ons every time.
Put here by Chimera DAW. Delete this file and it stays off."""
import os

import bpy

ME = %r


def _on():
    import addon_utils
    folder = bpy.utils.user_resource('EXTENSIONS', path=os.path.join('user_default', 'chimera_daw'))
    if os.path.isfile(os.path.join(folder, '__init__.py')) and not addon_utils.check(ME)[1]:
        addon_utils.enable(ME, default_set=True, persistent=True)


def register():
    if not bpy.app.timers.is_registered(_on):
        bpy.app.timers.register(_on, first_interval=.5, persistent=True)


def unregister():
    if bpy.app.timers.is_registered(_on):
        bpy.app.timers.unregister(_on)
''' % ME


def in_mx():
    """Whether the Blender this runs in is ChimeraMX's: the template it starts from lies inside that app."""
    home = os.path.realpath(bpy.utils.resource_path('LOCAL') or bpy.utils.resource_path('SYSTEM'))
    return any(os.path.isfile(os.path.join(home, 'scripts', 'startup', 'bl_app_templates_system', t, '__init__.py')) for t in TEMPLATES)


def main(archive):
    """-> what went wrong, or nothing"""
    if not os.path.isfile(archive):
        return 'There is no add-on at %s' % archive
    if not zipfile.is_zipfile(archive) or 'blender_manifest.toml' not in zipfile.ZipFile(archive).namelist():
        return 'This is not the add-on: %s' % archive
    try:
        bpy.ops.extensions.package_install_files(filepath=os.path.abspath(archive), repo='user_default', enable_on_install=True, overwrite=True)
    except RuntimeError as e:
        return str(e).strip()
    if ME not in bpy.context.preferences.addons:
        return 'Blender took it, but it would not start'
    bpy.ops.wm.save_userpref()
    if in_mx():
        folder = bpy.utils.user_resource('SCRIPTS', path='startup', create=True)
        if not folder:
            return 'ChimeraMX has no settings folder to write to'
        with open(os.path.join(folder, 'chimera_daw_link.py'), 'w', encoding='utf-8') as f:
            f.write(STARTS)
    return ''


if __name__ == '__main__':
    given = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
    wrong = main(given[0]) if given else 'Say which file: install.py -- chimera_daw.zip'
    print('Chimera DAW:', wrong or 'the add-on is in', flush=True)
    sys.exit(1 if wrong else 0)
