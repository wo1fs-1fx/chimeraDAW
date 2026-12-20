"""Reactions: ordinary Blender drivers that read the empty's channels.

Every expression here is one Blender works out by itself, without Python, so they run in any file with auto-run scripts off.
Scale, height and spin go on the object's delta transform: it can still be moved, turned and scaled by hand, and taking the
reaction away leaves it exactly as it was.
"""
import json
import math
import re

import bpy

from . import control
from .channels import A_KICK, CHANNELS, label

# what can react: (label, icon, what it does, amount, base)
TARGETS = {
    'SCALE': ('Scale', 'FULLSCREEN_ENTER', 'It grows. Amount 0.5 is half its size more at a full hit; base 1 is its own size', .5, 1.0),
    'HEIGHT': ('Height', 'SORT_DESC', 'It jumps. Amount in metres, from where it stands', 1.0, 0.0),
    'SPIN': ('Spin', 'FILE_REFRESH', 'It turns: a step with every kick, or steadily with the beat. Amount in degrees', 45.0, 0.0),
    'GLOW': ('Glow', 'LIGHT_SUN', 'Its material lights up. Amount is emission strength', 8.0, 0.0),
    'LIGHT': ('Light Power', 'LIGHT', 'A light gets brighter. Amount 2 is twice its power more; base 1 is its own power', 2.0, 1.0),
    'NODE': ('Node Input', 'GEOMETRY_NODES', 'A number on one of its Geometry Nodes modifiers', 1.0, 0.0),
}
WAS = 'chimera_daw_was'                 # on whatever was made to react: what its numbers were before
PLAIN = re.compile(r'(?P<own>-?[\d.e+-]+) \* \((?P<b1>-?[\d.e+-]+) \+ (?P<a1>-?[\d.e+-]+) \* (?P<c1>\w+)\)'
                   r'|radians\((?P<b2>-?[\d.e+-]+) \+ (?P<a2>-?[\d.e+-]+) \* (?P<c2>\w+)(?: / [\d.]+)?\)'
                   r'|(?P<b3>-?[\d.e+-]+) \+ (?P<a3>-?[\d.e+-]+) \* (?P<c3>\w+)(?P<over> > 0\.5)?')


class Cant(Exception):
    """Why not, in words for people."""


def num(x):
    return '%.6g' % x


def drive(owner, path, index, expression, channels, empty=None):
    """A driver on owner.path that reads these channels by their names. One that was there is replaced."""
    empty = empty or control.find()
    owner.driver_remove(path, index)
    curve = owner.driver_add(path, index)
    for f in curve if isinstance(curve, list) else [curve]:
        for m in list(f.modifiers):
            f.modifiers.remove(m)
        d = f.driver
        d.type = 'SCRIPTED'
        for c in channels:
            v = d.variables.new()
            v.name, v.type = c, 'SINGLE_PROP'
            v.targets[0].id_type, v.targets[0].id, v.targets[0].data_path = 'OBJECT', empty, '["%s"]' % c
        d.expression = expression
    return curve


# ---------------------------------------------------------------------- making one
def add(o, target, channel, amount, base=None, axis=2, steady=False, node=''):
    """Make `o` react. base None: from what it is now. -> what it did, in words"""
    if channel not in CHANNELS:
        raise Cant('There is no channel called %s' % channel)
    if o.library is not None:
        raise Cant('%s is linked from another file' % o.name)
    v, a = channel, num(amount)
    if target == 'SCALE':
        for i in range(3):
            own, b = known(o, 'delta_scale', i), num(1 if base is None else base)
            _react(o, 'delta_scale', i, '%s + %s * %s' % (b, a, v) if own == 1 else '%s * (%s + %s * %s)' % (num(own), b, a, v), v)
    elif target == 'HEIGHT':
        follow(o, 'delta_location', 2, v, amount, base)
    elif target == 'SPIN':
        if o.rotation_mode in ('QUATERNION', 'AXIS_ANGLE'):
            if o.animation_data is not None and o.animation_data.action is not None:
                raise Cant('%s is animated with another rotation mode than XYZ. Parent it to an empty and let that one spin' % o.name)
            o.rotation_mode = 'XYZ'                     # it keeps the way it is turned
        v, b = 'beat' if steady else 'kick_acc', math.degrees(known(o, 'delta_rotation_euler', axis)) if base is None else base
        _react(o, 'delta_rotation_euler', axis, 'radians(%s + %s * %s%s)' % (num(b), a, v, '' if steady else ' / %g' % A_KICK), v)
    elif target == 'GLOW':
        s = glow(o)
        follow(s.id_data, s.path_from_id('default_value'), -1, v, amount, base)
        m = o.active_material
        if m.users > 1:
            return '%s follows %s, and so does everything else made of %s' % (o.name, label(v), m.name)
    elif target == 'LIGHT':
        if o.type != 'LIGHT':
            raise Cant("%s isn't a light" % o.name)
        _react(o.data, 'energy', -1, '%s * (%s + %s * %s)' % (num(known(o.data, 'energy')), num(1 if base is None else base), a, v), v)
    elif target == 'NODE':
        follow(o, node_input(o, node), -1, v, amount, base)
    else:
        raise Cant('Nothing called %s can react' % target)
    return '%s follows %s' % (o.name, label(v))


def follow(owner, path, index, channel, amount, base=None):
    """Any number, switch or row of numbers: base + amount x channel."""
    if owner == control.find() and path in control.PATHS:
        raise Cant('That is a channel itself')
    now = owner.path_resolve(path)
    if _row(now):
        for i in range(min(3, len(now))) if index < 0 else [index]:
            _react(owner, path, i, '%s + %s * %s' % (num(known(owner, path, i) if base is None else base), num(amount), channel), channel)
    elif isinstance(now, bool):
        _react(owner, path, -1, '%s + %s * %s > 0.5' % (num(base or 0), num(amount), channel), channel)
    elif isinstance(now, (int, float)):
        _react(owner, path, -1, '%s + %s * %s' % (num(known(owner, path) if base is None else base), num(amount), channel), channel)
    else:
        raise Cant('Only numbers and switches can follow the music')


def _react(owner, path, index, expression, channel):
    """Drives one number, and keeps in mind what it was."""
    was = _was(owner)
    was.setdefault(_key(path, index), known(owner, path, index))
    drive(owner, path, index, expression, [channel])
    owner[WAS] = json.dumps(was)


def glow(o):
    """The socket that makes the object's material shine. One without a material gets one."""
    if not hasattr(o.data, 'materials'):
        raise Cant('%s has no material that could glow' % o.name)
    m = o.active_material
    if m is None:
        m = bpy.data.materials.new(o.name + ' Glow')
        if len(o.material_slots):
            o.material_slots[max(0, o.active_material_index)].material = m
        else:
            o.data.materials.append(m)
        m.node_tree.nodes['Principled BSDF'].inputs['Emission Color'].default_value = (.292, .658, .855, 1)
    if m.library is not None or m.node_tree is None:
        raise Cant("The material %s can't be changed here" % m.name)
    for kind, strength, colour in (('BSDF_PRINCIPLED', 'Emission Strength', 'Emission Color'), ('EMISSION', 'Strength', 'Color')):
        for n in m.node_tree.nodes:
            if n.type == kind and not n.mute and not n.inputs[strength].is_linked:
                c = n.inputs[colour]
                if not c.is_linked and max(c.default_value[:3]) == 0:
                    c.default_value = (1, 1, 1, 1)                  # black doesn't glow, however strong
                return n.inputs[strength]
    raise Cant('%s has no emission strength that is free to move' % m.name)


NUMBERS = {'NodeSocketFloat', 'NodeSocketInt', 'NodeSocketBool', 'NodeSocketVector', 'NodeSocketRotation'}


def node_inputs(o):
    """[(id, label, description)]: every number on the object's Geometry Nodes modifiers."""
    out = []
    for m in o.modifiers if o is not None else ():
        if m.type != 'NODES' or m.node_group is None:
            continue
        for s in m.node_group.interface.items_tree:
            if s.item_type == 'SOCKET' and s.in_out == 'INPUT' and s.socket_type in NUMBERS and hasattr(m.properties.inputs, s.identifier):
                out.append(('%s|%s' % (m.name, s.identifier), s.name if sum(x.type == 'NODES' for x in o.modifiers) == 1 else '%s: %s' % (m.name, s.name),
                            s.description or 'The input %s of %s' % (s.name, m.name)))
    return out


def node_input(o, which):
    if not which:
        every = node_inputs(o)
        if not every:
            raise Cant('%s has no Geometry Nodes modifier with a number on it' % o.name)
        which = every[0][0]
    name, _, ident = which.rpartition('|')
    m = o.modifiers.get(name)
    slot = getattr(m.properties.inputs, ident, None) if m is not None and m.type == 'NODES' and m.node_group is not None else None
    if slot is None:
        raise Cant('That input is gone')
    if getattr(slot, 'type', 'VALUE') == 'ATTRIBUTE':
        slot.type = 'VALUE'
    return slot.path_from_id('value')


# ---------------------------------------------------------------------- finding them again
class Reaction:
    """owner and path (where the driver is), indexes, channels, name (what moves), says (how)"""


def owners(o):
    """Everything an object's own drivers can sit on."""
    if o is None:
        return []
    out = [o]
    d = o.data
    if d is not None:
        out += [d, getattr(d, 'node_tree', None), getattr(d, 'shape_keys', None)]
    for s in o.material_slots:
        if s.material is not None:
            out += [s.material, s.material.node_tree]
    seen, mine = set(), []
    for x in out:
        if x is not None and x not in seen:
            seen.add(x)
            mine.append(x)
    return mine


def channels_of(f, empty):
    got = []
    for v in f.driver.variables:
        t = v.targets[0]
        if v.type == 'SINGLE_PROP' and t.id == empty and t.data_path in control.PATHS:
            got.append(control.PATHS[t.data_path])
    return got


def reactions(o):
    """Every driver on the object that reads the empty, whoever made it. Those on one row of numbers count as one."""
    empty, found = control.find(), {}
    if empty is None:
        return []
    for owner in owners(o):
        ad = owner.animation_data
        for f in ad.drivers if ad is not None else ():
            got = channels_of(f, empty)
            if not got:
                continue
            both = f.data_path if f.data_path in ('delta_scale', 'scale') or f.data_path.startswith('modifiers') else (f.data_path, f.array_index)
            r = found.get((owner, both))
            if r is None:
                r = found[(owner, both)] = Reaction()
                r.owner, r.path, r.indexes, r.channels = owner, f.data_path, [], got
                r.name, r.says = called(owner, f), _says(f.driver.expression, got)
            r.indexes.append(f.array_index)
    return list(found.values())


def _says(expression, got):
    m = PLAIN.fullmatch(expression)
    if m is None:
        return ', '.join(label(c) for c in got)
    a = next(m[x] for x in ('a1', 'a2', 'a3') if m[x] is not None)
    if m['a2'] is not None:
        return '%s°, %s' % (a, 'every beat' if m['c2'] == 'beat' else 'every kick')
    return '%s × %s' % (label(got[0]), a)


def called(owner, f):
    """A name for what a driver moves."""
    path, i = f.data_path, f.array_index
    row = {'delta_scale': 'Scale', 'scale': 'Scale', 'delta_location': 'Height' if i == 2 else 'Move ' + 'XYZ'[i % 3], 'location': 'Location ' + 'XYZ'[i % 3],
           'delta_rotation_euler': 'Spin ' + 'XYZ'[i % 3], 'rotation_euler': 'Rotation ' + 'XYZ'[i % 3], 'energy': 'Light Power'}
    if path in row:
        return row[path]
    m = re.fullmatch(r'modifiers\["(.+)"\]\.properties\.inputs\.(\w+)\.value', path)
    if m:
        mod = owner.modifiers.get(bpy.utils.unescape_identifier(m[1]))
        for s in mod.node_group.interface.items_tree if mod is not None and mod.node_group is not None else ():
            if s.item_type == 'SOCKET' and s.identifier == m[2] and s.in_out == 'INPUT':
                return s.name
    m = re.fullmatch(r'nodes\["(.+)"\]\.(inputs\[.+\])\.default_value', path)
    if m:
        try:
            s = owner.path_resolve(path.rpartition('.')[0], False)
            return 'Glow' if s.name == 'Emission Strength' or (s.name == 'Strength' and s.node.type == 'EMISSION') else '%s: %s' % (s.node.label or s.node.name, s.name)
        except (ValueError, AttributeError):
            pass
    tail = re.sub(r'.*\.', '', re.sub(r'\["([^"]+)"\]$', r'.\1', path))
    return tail.replace('_', ' ').title()


# ---------------------------------------------------------------------- and taking them away
def _was(owner):
    try:
        d = json.loads(owner.get(WAS, '{}'))
        return d if isinstance(d, dict) else {}
    except (ValueError, TypeError):
        return {}


def _key(path, index):
    return path if index < 0 else '%s[%d]' % (path, index)


def _row(value):
    return hasattr(value, '__len__') and not isinstance(value, str)


def known(owner, path, index=-1):
    """What a number is when nothing moves it: for one that reacts already, what it was before that, not what it is this moment."""
    ad, was = owner.animation_data, _was(owner)
    if _key(path, index) in was and ad is not None and ad.drivers.find(path, index=max(0, index)) is not None:
        return was[_key(path, index)]
    now = owner.path_resolve(path)
    return now[index] if _row(now) else now


def remove(r):
    """Take a reaction away. What it moved is what it was before."""
    was = _was(r.owner)
    for i in r.indexes:
        try:
            i = i if _row(r.owner.path_resolve(r.path)) else -1
        except ValueError:                          # what it moved is gone
            i = -1
        r.owner.driver_remove(r.path, i)
        back = was.pop(_key(r.path, i), {'delta_scale': 1.0, 'delta_location': 0.0, 'delta_rotation_euler': 0.0}.get(r.path))
        if back is not None:
            _put(r.owner, r.path, i, back)
    if was:
        r.owner[WAS] = json.dumps(was)
    elif WAS in r.owner:
        del r.owner[WAS]
    r.owner.update_tag()


def _put(owner, path, index, value):
    """owner.path[index] = value, for any path."""
    try:
        if index >= 0:
            owner.path_resolve(path)[index] = value
            return
        m = re.fullmatch(r'(.*)\["([^"]+)"\]', path)
        if m:
            holder = owner.path_resolve(m[1]) if m[1] else owner
            holder[m[2]] = type(holder[m[2]])(value)
            return
        head, _, tail = path.rpartition('.')
        holder = owner.path_resolve(head) if head else owner
        setattr(holder, tail, type(getattr(holder, tail))(value))
    except (AttributeError, TypeError, ValueError, KeyError, IndexError):
        pass                                        # what it moved is gone, or can't be set by hand


def clear(o):
    every = reactions(o)
    for r in every:
        remove(r)
    return len(every)
