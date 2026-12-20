"""What a Blender looks like after open_kit.py ran in it, or after the add-on was installed.
    blender ... --python open_kit.py --python test_open.py -- KITFOLDER installed|session|mx     (installed: the add-on came from the zip)"""
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.dont_write_bytecode = True
sys.path.insert(0, HERE)
import bpy                              # noqa: E402

import daw                              # noqa: E402
from daw import check                   # noqa: E402

folder, how = sys.argv[sys.argv.index('--') + 1:][:2]
names = [n for n in sys.modules if n.rpartition('.')[2] == 'chimera_daw' and hasattr(sys.modules[n], 'register')]
on = [n for n in bpy.context.preferences.addons.keys() if n.endswith('chimera_daw')]
m = sys.modules.get(names[0]) if names else None
if how == 'mx':
    from mixxer import bake, jobs
    t0 = time.time()
    check(len(names) == 1 and m.mx.live is not None and jobs.JOBS, 'open_kit.py in ChimeraMX: the song is on its way in')
    while jobs.JOBS and time.time() - t0 < 60:
        time.sleep(.1)
        jobs._poll()
    info = bake.song(bpy.context.scene) or {}
    check(info.get('name') == m.kit.read(folder).title and [s['label'] for s in info['sections']] == ['Build', 'Drop', 'Outro'], 'and arrives, with its stems and sections',
          '%s, %s' % (info.get('name'), ', '.join(s['role'] for s in info.get('sources', []))))
else:
    if how == 'installed':
        check(on == ['bl_ext.user_default.chimera_daw'] and names == on, 'installed from the zip, it is on at the next start', ', '.join(on))
    else:
        check(not on and names == ['chimera_daw'], 'open_kit.py brings the add-on along for this session')
    sc = bpy.context.scene
    k, e = m.kit.read(folder), m.control.find()
    check(sc.name.startswith('Chimera Stage') and bpy.context.window.scene == sc and len(bpy.data.scenes) == 2, 'a song opened in Blender lands on a starter scene of its own', ', '.join(s.name for s in bpy.data.scenes))
    sc.frame_set(sc.frame_start + 30 * sc.render.fps // 60)
    check(m.song.info(e)['title'] == k.title and abs(e['kick'] - .9) < 1e-4 and sc.frame_end == 1920 and len(sc.sequence_editor.strips) == 1 and len(sc.timeline_markers) == 3 and not m.follow.on(),
          'keyed, with its sound and sections, and not live', '%d frames at %d' % (sc.frame_end, sc.render.fps))
m.unregister() if how == 'session' else None
left = [f for _, d, _ in os.walk(os.path.dirname(os.path.abspath(m.__file__))) for f in d if f == '__pycache__'] if how != 'installed' else []
check(not left, 'nothing is written into the add-on\'s own folder')
print('opening: %d passed, %d failed' % (daw.passed, daw.fails), flush=True)
sys.exit(daw.fails > 0)
