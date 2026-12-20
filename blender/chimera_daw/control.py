"""The empty that carries the channels, and the keys of a loaded song on it.

Both the live song and a loaded one go through the same custom properties, so whatever follows them follows either. Going live
mutes the keys; nothing is taken away, and they play again as they were once live is over.
"""
import bpy
import numpy as np
from bpy_extras import anim_utils

from .channels import CHANNELS, kind
from .kit import thin

NAME = 'Chimera DAW'
MARK = 'chimera_daw'                    # on the empty, so it is found again under any name
SONG = 'chimera_daw_song'               # what is keyed on it
PATHS = {'["%s"]' % c: c for c in CHANNELS}

_name = NAME


def find():
    """The empty, or None."""
    global _name
    o = bpy.data.objects.get(_name)
    if o is not None and MARK in o:
        return o
    for o in bpy.data.objects:
        if MARK in o and o.library is None:
            _name = o.name
            return o
    return None


def ensure(scene):
    """The empty, made if there is none, and in this scene so it can be seen and picked."""
    o = find()
    made = o is None
    if made:
        o = bpy.data.objects.new(NAME, None)
        o.empty_display_type = 'SPHERE'
        o.empty_display_size = .25
    o[MARK] = 1
    for c, (_, how, what) in CHANNELS.items():
        if type(o.get(c)) is not float:
            o[c] = 0.0
            high = 1e6 if how == 'count' or c == 'section' else 1.0
            o.id_properties_ui(c).update(min=0.0, max=high, soft_min=0.0, soft_max=high, description=what)
    if o.name not in scene.objects:
        scene.collection.objects.link(o)
    if made:
        _take_over(o)
    return o


def _take_over(o):
    """Somebody deleted the empty: what followed the old one follows the new one."""
    for x in bpy.data.all_ids:
        for owner in (x, getattr(x, 'node_tree', None)):
            ad = getattr(owner, 'animation_data', None)
            for f in ad.drivers if ad is not None else ():
                for v in f.driver.variables:
                    if v.type == 'SINGLE_PROP' and v.targets[0].id is None and v.targets[0].data_path in PATHS:
                        v.targets[0].id = o


def write(o, values):
    """True if anything changed. What follows the empty is brought up to date by Blender afterwards."""
    changed = False
    for c, v in values.items():
        if o.get(c) != v:
            o[c] = v
            changed = True
    if changed:
        o.update_tag()
    return changed


# ---------------------------------------------------------------------- the keys
def _bag(o, make=False):
    """Where the empty's curves are. Its own other animation, if it has any, sits in the same place and is left alone."""
    ad = o.animation_data or (o.animation_data_create() if make else None)
    if ad is None:
        return None
    if ad.action is None:
        if not make:
            return None
        ad.action = bpy.data.actions.new(NAME)
    if ad.action_slot is None:
        if not make:
            return None
        ad.action_slot = ad.action.slots.new(id_type='OBJECT', name=o.name)
    return (anim_utils.action_ensure_channelbag_for_slot if make else anim_utils.action_get_channelbag_for_slot)(ad.action, ad.action_slot)


def curves(o):
    """{channel: its curve}"""
    bag = _bag(o) if o is not None else None
    return {PATHS[f.data_path]: f for f in bag.fcurves if f.data_path in PATHS} if bag is not None else {}


def drop_keys(o):
    bag = _bag(o)
    for f in curves(o).values():
        bag.fcurves.remove(f)
    if SONG in o:
        del o[SONG]


def set_keys(o, lines, start):
    """One curve for every channel, straight lines between keys. lines: {channel: one value a frame}."""
    drop_keys(o)
    bag = _bag(o, True)
    group = bag.groups.get(NAME) or bag.groups.new(NAME)
    for c, v in lines.items():
        v = np.asarray(v, np.float64)
        n = len(v)
        keep = np.zeros(n, bool)
        keep[[0, -1]] = True
        if np.abs(v - np.linspace(v[0], v[-1], n)).max() > 1e-3:            # a straight line needs its two ends and no more
            keep = thin(v)
        t, v = np.nonzero(keep)[0] + start, v[keep]
        if kind(c) != 'count':                                              # at rest before the song and after it
            t, v = np.concatenate([[start - 1], t, [start + n]]), np.concatenate([[0], v, [0]])
        f = bag.fcurves.new('["%s"]' % c)
        f.group = group
        f.keyframe_points.add(len(t))
        co = np.empty(2 * len(t), np.float32)
        co[0::2], co[1::2] = t, v
        f.keyframe_points.foreach_set('co', co)
        f.keyframe_points.foreach_set('interpolation', np.ones(len(t), np.int32))        # 1 is linear
        f.update()
    o.update_tag()


def hush(o, on=True):
    """on: the keys keep quiet, so live values stand. off: the song plays from its keys again. -> whether that changed anything"""
    changed = False
    for f in curves(o).values():
        if f.mute != on:
            f.mute = on
            changed = True
    if changed:
        o.update_tag()
    return changed


def hushed(o):
    return any(f.mute for f in curves(o).values())
