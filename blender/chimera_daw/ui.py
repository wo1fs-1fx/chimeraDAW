"""The panels, and what their buttons do."""
import math
import os

import bpy
from bpy.props import BoolProperty, EnumProperty, FloatProperty, IntProperty, PointerProperty, StringProperty
from bpy.types import Menu, Operator, Panel, PropertyGroup

from . import channels, control, follow, kit, mx, react, song, starter
from .channels import CHANNELS, MAIN, label

SIDE = {'bl_space_type': 'VIEW_3D', 'bl_region_type': 'UI', 'bl_category': follow.TAB}


# ---------------------------------------------------------------------- choices
def _pick(names):
    return [(c, label(c), CHANNELS[c][2]) for c in names]


def _kinds(*kinds):
    return [c for c in CHANNELS if CHANNELS[c][1] in kinds and c not in channels.BANDS]


CHANNEL_ITEMS = ([('', 'Hits', '')] + _pick(_kinds('hit')) + [('', 'How Loud', '')] + _pick(['drums', 'bass', 'vocals', 'synth', 'other', 'fx', 'mix', 'duck']) +
                 [('', 'Beat and Song', '')] + _pick(['beat_pulse', 'bar_pulse', 'beat', 'bar', 'kick_acc', 'drop', 'build', 'calm', 'energy', 'bright', 'tension', 'section']) +
                 [('', 'Spectrum', '')] + _pick(channels.BANDS))
TARGET_ITEMS = [(k, v[0], v[2], v[1], i) for i, (k, v) in enumerate(react.TARGETS.items())]
AXIS_ITEMS = [('0', 'X', ''), ('1', 'Y', ''), ('2', 'Z', '')]
_inputs = []                    # Blender needs somebody to hold on to these strings


def _input_items(self, context):
    got = react.node_inputs(context.object) or [('NONE', 'None', 'It has no Geometry Nodes modifier with a number on it')]
    if got != _inputs:
        _inputs[:] = got
    return _inputs


def _target_picked(self, context):
    self.amount, self.base, self.own = *react.TARGETS[self.target][3:], True
    _spin_picked(self, context)


def _spin_picked(self, context):
    if self.target == 'SPIN':
        self.amount = 22.5 if self.steady else 45.0


class ChimeraDawSettings(PropertyGroup):
    channel: EnumProperty(name='Channel', items=CHANNEL_ITEMS, default='kick', description='What in the music it follows')
    target: EnumProperty(name='What Moves', items=TARGET_ITEMS, default='SCALE', update=_target_picked)
    amount: FloatProperty(name='Amount', default=.5, soft_min=-10, soft_max=10, step=10, description='How much a full hit adds')
    own: BoolProperty(name='From How It Is Now', default=True, description='What it is while the channel is silent: how the object is now, or a number of your own')
    base: FloatProperty(name='Base', default=1.0, step=10, description='What it is while the channel is silent')
    axis: EnumProperty(name='Axis', items=AXIS_ITEMS, default='2')
    steady: BoolProperty(name='Steadily, With the Beat', default=False, update=_spin_picked, description='Turn all the time at the tempo of the song, instead of a step with every kick')
    node: EnumProperty(name='Input', items=_input_items, description='Which number of which modifier')
    copied: StringProperty()


def words(layout, context, text, icon='NONE'):
    """Text that fits the panel, in as many lines as it needs."""
    wide = max(18, int(context.region.width / (6.6 * max(.5, context.preferences.system.ui_scale))) - 4) if context.region else 40
    lines, line = [], ''
    for w in text.split():
        if line and len(line) + len(w) + 1 > wide:
            lines.append(line)
            line = ''
        line = (line + ' ' + w).strip()
    col = layout.column(align=True)
    col.scale_y = .8
    for i, t in enumerate(lines + [line]):
        col.label(text=t, icon=icon if i == 0 else ('BLANK1' if icon != 'NONE' else 'NONE'))


class _Told:
    def told(self, text, kind='INFO'):
        self.report({kind}, text)
        return {'FINISHED'} if kind == 'INFO' else {'CANCELLED'}


# ---------------------------------------------------------------------- live
class CHIMERA_DAW_OT_connect(_Told, Operator):
    """Follow the song playing in Chimera DAW. If it isn't open yet, this waits and starts when it is"""
    bl_idname = 'chimera_daw.connect'
    bl_label = 'Connect'
    bl_options = {'REGISTER', 'UNDO'}

    def execute(self, context):
        follow.start(context.scene)
        return {'FINISHED'}


class CHIMERA_DAW_OT_disconnect(_Told, Operator):
    """Stop following. A song loaded onto the timeline plays from its keys again"""
    bl_idname = 'chimera_daw.disconnect'
    bl_label = 'Disconnect'

    def execute(self, context):
        follow.stop()
        return {'FINISHED'}


class CHIMERA_DAW_OT_starter(_Told, Operator):
    """Make a small stage that moves with the music, in a new scene. The scene you are in stays as it is"""
    bl_idname = 'chimera_daw.starter'
    bl_label = 'Starter Scene'
    bl_options = {'REGISTER', 'UNDO'}

    def execute(self, context):
        sc = starter.build()
        show(context, sc)
        if not follow.on() and song.info(control.find()) is None:
            follow.start(sc)
        return self.told('%s is ready. Your other scene is still there, in the scene menu at the top right' % sc.name)


def show(context, sc):
    """The scene in this window, seen through its camera as it will render."""
    if context.window is None:
        return
    context.window.scene = sc
    areas = [a for a in context.window.screen.areas if a.type == 'VIEW_3D']
    for a in [context.area] if context.area in areas else areas[:1]:
        s = a.spaces.active
        s.region_3d.view_perspective, s.shading.type, s.shading.use_compositor, s.overlay.show_overlays = 'CAMERA', 'RENDERED', 'ALWAYS', False


def whole(context):
    """The timeline shows the song from beginning to end, with its sections."""
    for a in context.window.screen.areas if context.window is not None else ():
        r = next((r for r in a.regions if r.type == 'WINDOW'), None) if a.type == 'DOPESHEET_EDITOR' else None
        if r is not None:
            with context.temp_override(area=a, region=r):
                if bpy.ops.action.view_all.poll():
                    bpy.ops.action.view_all()


# ---------------------------------------------------------------------- songs
def load(context, path, report=None):
    """A written song into what is open here: ChimeraMX's importer, or this scene. -> what happened, in words. Raises kit.KitError"""
    k = kit.read(path)
    if mx.here():
        if not mx.load(context, k, report):
            raise kit.KitError("%s didn't take it. Is it still working on another song?" % mx.called())
        return '%s is on its way into %s, with its stems and its tempo' % (k.title, mx.called())
    did = song.load(k, context.scene)
    whole(context)
    return did


class CHIMERA_DAW_OT_load_song(_Told, Operator):
    """Load a song that Chimera DAW wrote for Blender: pick its folder, or the song.json in it"""
    bl_idname = 'chimera_daw.load_song'
    bl_label = 'Load Song'
    bl_options = {'REGISTER', 'UNDO'}

    filepath: StringProperty(subtype='FILE_PATH', options={'SKIP_SAVE'})
    directory: StringProperty(subtype='DIR_PATH', options={'SKIP_SAVE', 'HIDDEN'})
    filter_glob: StringProperty(default='*.json', options={'HIDDEN'})
    filter_folder: BoolProperty(default=True, options={'HIDDEN'})

    def invoke(self, context, event):
        if self.filepath:
            return self.execute(context)
        place = song.place()
        self.filepath = os.path.join(place, '') if os.path.isdir(place) else ''
        context.window_manager.fileselect_add(self)
        return {'RUNNING_MODAL'}

    def execute(self, context):
        path = self.filepath if os.path.exists(self.filepath) else self.directory
        try:
            return self.told(load(context, path, self.report))
        except kit.KitError as e:
            return self.told(str(e), 'ERROR')


class CHIMERA_DAW_OT_refit(_Told, Operator):
    """Key the loaded song again, for the frame rate the scene has now"""
    bl_idname = 'chimera_daw.refit'
    bl_label = 'Fit the Song to the Scene'
    bl_options = {'REGISTER', 'UNDO'}

    def execute(self, context):
        d = song.info(control.find())
        if d is None:
            return self.told('There is no song on the timeline', 'WARNING')
        try:
            return self.told(song.load(kit.read(d['folder']), context.scene))
        except kit.KitError as e:
            return self.told(str(e), 'ERROR')


class CHIMERA_DAW_MT_songs(Menu):
    bl_label = 'Written by Chimera DAW'

    def draw(self, context):
        found = song.written()
        for name, folder in found:
            self.layout.operator('chimera_daw.load_song', text=name, icon='FILE_SOUND').filepath = folder
        if not found:
            self.layout.label(text='Nothing yet. In the DAW: File, ChimeraMX and Blender, Write the Song')


# ---------------------------------------------------------------------- reactions
class CHIMERA_DAW_OT_react(_Told, Operator):
    """Make the selected objects follow a channel, with an ordinary driver"""
    bl_idname = 'chimera_daw.react'
    bl_label = 'React'
    bl_options = {'REGISTER', 'UNDO'}

    channel: EnumProperty(name='Channel', items=CHANNEL_ITEMS, default='kick')
    target: EnumProperty(name='What Moves', items=TARGET_ITEMS, default='SCALE')
    amount: FloatProperty(name='Amount', default=.5, step=10, description='How much a full hit adds')
    own: BoolProperty(name='From How It Is Now', default=True)
    base: FloatProperty(name='Base', default=1.0, step=10, description='What it is while the channel is silent')
    axis: EnumProperty(name='Axis', items=AXIS_ITEMS, default='2')
    steady: BoolProperty(name='Steadily, With the Beat', default=False)
    node: StringProperty(options={'HIDDEN'})

    @classmethod
    def poll(cls, context):
        if not context.selected_objects and context.object is None:
            cls.poll_message_set('Select an object first')
            return False
        return True

    def draw(self, context):
        col = self.layout.column()
        col.use_property_split = True
        if self.target != 'SPIN':
            col.prop(self, 'channel')
        else:
            col.prop(self, 'steady')
            col.prop(self, 'axis', expand=True)
        col.prop(self, 'amount')
        col.prop(self, 'own')
        if not self.own:
            col.prop(self, 'base')

    def execute(self, context):
        empty = control.ensure(context.scene)
        mx.fill(empty, context.scene)
        chosen = [o for o in context.selected_objects or [context.object] if o != empty]
        did, why = [], ''
        for o in chosen:
            try:
                did.append(react.add(o, self.target, self.channel, self.amount, None if self.own else self.base, int(self.axis), self.steady, self.node))
            except react.Cant as e:
                why = str(e)
            except (TypeError, RuntimeError, ValueError, AttributeError):
                why = "%s can't be changed here" % o.name
        if not did:
            return self.told(why or 'Select something other than the empty that carries the channels', 'WARNING')
        return self.told(did[0] if len(did) == 1 else '%d objects follow %s' % (len(did), label(self.channel)))


class CHIMERA_DAW_OT_unreact(_Told, Operator):
    """Take this reaction away. The object goes back to how it was"""
    bl_idname = 'chimera_daw.unreact'
    bl_label = 'Remove Reaction'
    bl_options = {'REGISTER', 'UNDO'}

    which: IntProperty(options={'HIDDEN'})
    path: StringProperty(options={'HIDDEN'})

    def execute(self, context):
        found = react.reactions(context.object)
        if not 0 <= self.which < len(found) or found[self.which].path != self.path:
            return self.told('That reaction is gone already', 'WARNING')
        react.remove(found[self.which])
        return {'FINISHED'}


class CHIMERA_DAW_OT_unreact_all(_Told, Operator):
    """Take every reaction off the selected objects"""
    bl_idname = 'chimera_daw.unreact_all'
    bl_label = 'Remove All'
    bl_options = {'REGISTER', 'UNDO'}

    def execute(self, context):
        n = sum(react.clear(o) for o in (context.selected_objects or [context.object]) if o is not None)
        return self.told('%d reaction%s removed' % (n, '' if n == 1 else 's'))


class CHIMERA_DAW_OT_copy(_Told, Operator):
    """Remember this channel and amount. Then right-click any value in Blender and choose Paste Reaction"""
    bl_idname = 'chimera_daw.copy'
    bl_label = 'Copy as Driver'

    def execute(self, context):
        s = context.window_manager.chimera_daw
        s.copied = '%s %.6g %s' % (s.channel, s.amount, 'own' if s.own else '%.6g' % s.base)
        return self.told('Copied. Right-click any value and choose Paste Reaction')


def _under_mouse(context):
    """(data-block, path, index) of the number or switch that was right-clicked, or None."""
    prop, at = getattr(context, 'button_prop', None), getattr(context, 'property', None)
    if prop is not None and prop.type not in {'FLOAT', 'INT', 'BOOLEAN'}:
        return None
    if at and isinstance(at[0], bpy.types.ID):
        return at
    holder = getattr(context, 'button_pointer', None)
    if prop is not None and holder is not None and isinstance(holder.id_data, bpy.types.ID):
        try:
            return holder.id_data, holder.path_from_id(prop.identifier), -1
        except (ValueError, AttributeError):
            pass
    return None


class CHIMERA_DAW_OT_follow_value(_Told, Operator):
    """Make this value follow the music"""
    bl_idname = 'chimera_daw.follow_value'
    bl_label = 'Follow Chimera DAW'
    bl_options = {'REGISTER', 'UNDO'}

    channel: EnumProperty(name='Channel', items=CHANNEL_ITEMS, default='kick')
    amount: FloatProperty(name='Amount', default=0.0, step=10, description='How much a full hit adds')
    own: BoolProperty(name='From How It Is Now', default=True)
    base: FloatProperty(name='Base', default=0.0, step=10, description='What it is while the channel is silent')
    owner: StringProperty(options={'HIDDEN', 'SKIP_SAVE'})          # where the value is: kept, so the numbers can still be changed afterwards
    path: StringProperty(options={'HIDDEN', 'SKIP_SAVE'})
    index: IntProperty(options={'HIDDEN', 'SKIP_SAVE'}, default=-1)

    def draw(self, context):
        col = self.layout.column()
        col.use_property_split = True
        for p in ('channel', 'amount', 'own') + (() if self.own else ('base',)):
            col.prop(self, p)

    def execute(self, context):
        if not self.owner:
            at = _under_mouse(context)
            if at is None:
                return self.told("This one can't have a driver", 'WARNING')
            self.owner, self.path, self.index = repr(at[0]), at[1], at[2]
        owner = _thing(self.owner)
        if owner is None:
            return self.told('What it belonged to is gone', 'WARNING')
        mx.fill(control.ensure(context.scene), context.scene)
        try:
            if self.amount == 0:
                self.amount = _guess(owner, self.path, self.index)
            react.follow(owner, self.path, self.index, self.channel, self.amount, None if self.own else self.base)
        except (react.Cant, TypeError, RuntimeError, ValueError, AttributeError) as e:
            return self.told(str(e) if isinstance(e, react.Cant) else "This one can't have a driver", 'WARNING')
        return self.told('It follows %s' % label(self.channel))


def _thing(name):
    """The data-block a repr like bpy.data.objects['Cube'] or bpy.data.materials['Glass'].node_tree speaks of, without running it."""
    import ast
    try:
        n, way = ast.parse(name, mode='eval').body, []
        while not isinstance(n, ast.Name):
            if isinstance(n, ast.Attribute):
                way.append(('.', n.attr))
                n = n.value
            else:
                way.append(('[', ast.literal_eval(n.slice)))
                n = n.value
        x = bpy
        for how, what in reversed(way):
            x = getattr(x, what) if how == '.' else x[what]
        return x if n.id == 'bpy' and isinstance(x, bpy.types.ID) else None
    except (SyntaxError, AttributeError, KeyError, IndexError, TypeError, ValueError):
        return None


def _guess(owner, path, index):
    """An amount that can be seen: to the end of a short range, or as much again as there is."""
    v = owner.path_resolve(path)
    if hasattr(v, '__len__') and not isinstance(v, str):
        v = v[max(0, index)]
    head, _, tail = path.rpartition('.')
    try:
        p = (owner.path_resolve(head) if head else owner).bl_rna.properties[tail.split('[')[0]]
        if p.subtype == 'ANGLE':
            return math.radians(45)
        if p.type == 'FLOAT' and p.soft_min == 0 and p.soft_max == 1:
            return 1 - v if v < 1 else -1.0
    except (KeyError, ValueError, AttributeError):
        pass
    return abs(float(v)) or 1.0


class CHIMERA_DAW_MT_follow(Menu):
    bl_label = 'Follow Chimera DAW'

    def draw(self, context):
        for c in ('kick', 'snare', 'hats', None, 'drums', 'bass', 'vocals', 'synth', 'mix', None, 'beat_pulse', 'bar_pulse', 'beat', 'kick_acc', None, 'drop', 'build', 'energy'):
            if c is None:
                self.layout.separator()
            else:
                self.layout.operator('chimera_daw.follow_value', text=label(c)).channel = c


def _right_click(self, context):
    if _under_mouse(context) is None:
        return
    self.layout.separator()
    copied = context.window_manager.chimera_daw.copied.split()
    if len(copied) == 3 and copied[0] in CHANNELS:
        op = self.layout.operator('chimera_daw.follow_value', text='Paste Reaction: %s × %s' % (label(copied[0]), copied[1]), icon='PASTEDOWN')
        op.channel, op.amount, op.own = copied[0], float(copied[1]), copied[2] == 'own'
        if copied[2] != 'own':
            op.base = float(copied[2])
    self.layout.menu('CHIMERA_DAW_MT_follow', icon='SOUND')


# ---------------------------------------------------------------------- ChimeraMX
class CHIMERA_DAW_OT_mx_follow(_Told, Operator):
    """Let the visualizers follow the song playing in Chimera DAW: its exact beat, every hit, its drops and stems"""
    bl_idname = 'chimera_daw.mx_follow'
    bl_label = 'Follow Chimera DAW Live'

    def execute(self, context):
        mx.attach()
        if mx.live is None:
            return self.told(mx.trouble or 'Its live mode is not there', 'WARNING')
        return bpy.ops.mixxer.live_start(source=mx.DAW)


class CHIMERA_DAW_OT_mx_stop(_Told, Operator):
    """Stop following, and put the song or the stage back as it was"""
    bl_idname = 'chimera_daw.mx_stop'
    bl_label = 'Stop Following'

    def execute(self, context):
        return bpy.ops.mixxer.live_stop()


# ---------------------------------------------------------------------- panels
def draw_where(layout, now, tune):
    """The song, and where in it."""
    col = layout.column(align=True)
    col.label(text=tune['title'], icon='SOUND')
    row = col.row()
    row.label(text='%g BPM' % round(now.bpm, 2))
    row.label(text=tune['key'])
    parts = tune['sections']
    row = col.row()
    if now.section < len(parts):
        s = parts[now.section]
        row.label(text=s['name'])
        row.label(text='Bar %d of %d' % (min(int(now.into // 4) + 1, s['bars']), s['bars']))
    if not now.run:
        col.label(text='Stopped. Press Play in the DAW', icon='PAUSE')


def draw_bars(layout, values):
    grid = layout.grid_flow(columns=2, align=True)
    grid.scale_y = .8
    for c in MAIN:
        grid.progress(factor=values[c], type='BAR', text=label(c))


class CHIMERA_DAW_PT_live(Panel):
    bl_idname = 'CHIMERA_DAW_PT_live'
    bl_label = 'Chimera DAW'
    bl_space_type, bl_region_type, bl_category = SIDE.values()

    def draw(self, context):
        col = self.layout.column()
        if mx.here():
            draw_mx(col, context)
            return
        line, o = follow.link, control.find()
        loaded = song.info(o)
        row = col.row()
        row.scale_y = 1.4
        if line is None:
            row.operator('chimera_daw.connect', text='Go Live' if loaded else 'Connect', icon='PLAY')
        else:
            row.operator('chimera_daw.disconnect', text='Back to the Loaded Song' if loaded else 'Disconnect', icon='LOOP_BACK' if loaded else 'X', depress=line.on)
        if line is not None and line.on and line.song and follow.now is not None:
            draw_where(col, follow.now, line.song)
            draw_bars(col, follow.values)
        elif line is not None:
            words(col.box(), context, '%s. %s' % (line.note or 'Looking for it', 'Open it: this carries on by itself' if 'newer' not in line.note else ''), 'INFO')
        elif loaded is None:
            words(col, context, 'Moves anything in Blender with the song playing in Chimera DAW')
        if loaded:
            draw_loaded(col, context, loaded, line is not None)


def draw_loaded(layout, context, d, live):
    box = layout.box()
    col = box.column(align=True)
    col.label(text=d['title'], icon='ACTION')
    col.label(text='Live now. The loaded song waits' if live else 'Playing from the timeline: %g BPM, %s' % (round(d['bpm'], 2), d['key']))
    if abs(song.rate(context.scene) - d['fps']) > .01:
        words(col, context, 'It was keyed for %g frames a second, the scene has %g' % (round(d['fps'], 3), round(song.rate(context.scene), 3)), 'ERROR')
        col.operator('chimera_daw.refit', icon='FILE_REFRESH')


class CHIMERA_DAW_PT_start(Panel):
    bl_idname = 'CHIMERA_DAW_PT_start'
    bl_label = 'Songs and Scenes'
    bl_space_type, bl_region_type, bl_category = SIDE.values()

    @classmethod
    def poll(cls, context):
        return not mx.here()

    def draw(self, context):
        col = self.layout.column()
        col.operator('chimera_daw.starter', icon='SCENE_DATA')
        row = col.row(align=True)
        row.operator('chimera_daw.load_song', text='Load Song...', icon='FILE_SOUND').filepath = ''
        row.menu('CHIMERA_DAW_MT_songs', text='', icon='DOWNARROW_HLT')


class CHIMERA_DAW_PT_react(Panel):
    bl_idname = 'CHIMERA_DAW_PT_react'
    bl_label = 'React'
    bl_space_type, bl_region_type, bl_category = SIDE.values()

    def draw(self, context):
        s, o, col = context.window_manager.chimera_daw, context.object, self.layout.column()
        if o is None:
            col.label(text='Select an object', icon='RESTRICT_SELECT_OFF')
            return
        flow = col.grid_flow(columns=2, align=True, row_major=True)
        flow.prop(s, 'target', expand=True)
        col = self.layout.column()
        col.use_property_split, col.use_property_decorate = True, False
        if s.target == 'SPIN':
            col.prop(s, 'steady')
            col.row().prop(s, 'axis', expand=True)
            col.prop(s, 'amount', text='Degrees')
        else:
            col.prop(s, 'channel')
            if s.target == 'NODE':
                if react.node_inputs(o):
                    col.prop(s, 'node')
                else:
                    words(col, context, '%s has no Geometry Nodes modifier with a number on it' % o.name, 'INFO')
            col.prop(s, 'amount')
        col.prop(s, 'own')
        if not s.own:
            col.prop(s, 'base')
        row = self.layout.row(align=True)
        row.scale_y = 1.3
        op = row.operator('chimera_daw.react', icon='DRIVER')
        op.channel, op.target, op.amount, op.own, op.base, op.axis, op.steady = s.channel, s.target, s.amount, s.own, s.base, s.axis, s.steady
        op.node = s.node if s.target == 'NODE' and react.node_inputs(o) else ''
        row.operator('chimera_daw.copy', text='', icon='COPYDOWN')
        found = react.reactions(o)
        if found:
            box = self.layout.box()
            box.label(text='On %s' % o.name)
            col = box.column(align=True)
            for i, r in enumerate(found):
                row = col.row(align=True)
                row.label(text=r.name)
                row.label(text=r.says)
                op = row.operator('chimera_daw.unreact', text='', icon='X', emboss=False)
                op.which, op.path = i, r.path
            if len(found) > 1 or len(context.selected_objects) > 1:
                box.operator('chimera_daw.unreact_all')


class CHIMERA_DAW_PT_channels(Panel):
    bl_idname = 'CHIMERA_DAW_PT_channels'
    bl_label = 'All Channels'
    bl_space_type, bl_region_type, bl_category = SIDE.values()
    bl_options = {'DEFAULT_CLOSED'}

    @classmethod
    def poll(cls, context):
        return control.find() is not None

    def draw(self, context):
        o = control.find()
        words(self.layout, context, 'Right-click one and choose Copy as New Driver, then Paste Driver on any value. Or right-click the value and choose Follow Chimera DAW')
        col = self.layout.column(align=True)
        for c, (name, how, _) in CHANNELS.items():
            if c in o:
                col.prop(o, '["%s"]' % c, text=name, slider=how != 'count' and c != 'section')


def draw_mx(layout, context):
    """What ChimeraMX can do with the DAW. The same in its music tab and in the sidebar."""
    col = layout.column()
    if mx.trouble:
        words(col.box(), context, mx.trouble, 'ERROR')
    elif mx.live is None:
        col.label(text='Waiting for %s' % mx.called(), icon='SORTTIME')
    elif mx.following():
        row = col.row()
        row.scale_y = 1.4
        row.operator('chimera_daw.mx_stop', icon='X', depress=True)
        f = mx.feed
        if f is not None and f.on and f.now is not None and f.song:
            draw_where(col, f.now, f.song)
        elif f is not None:
            words(col.box(), context, '%s. Open it: this carries on by itself' % (f.note or 'Looking for Chimera DAW'), 'INFO')
    else:
        row = col.row()
        row.scale_y = 1.4
        row.operator('chimera_daw.mx_follow', icon='PLAY_SOUND')
    row = col.row(align=True)
    row.operator('chimera_daw.load_song', text='Load Song...', icon='FILE_SOUND').filepath = ''
    row.menu('CHIMERA_DAW_MT_songs', text='', icon='DOWNARROW_HLT')


class MIXXER_PT_chimera_daw(Panel):
    """In ChimeraMX's own tab. Its name starts like theirs, or it would be hidden there with Blender's."""
    bl_idname = 'MIXXER_PT_chimera_daw'
    bl_label = 'Chimera DAW'
    bl_space_type, bl_region_type, bl_context, bl_order = 'PROPERTIES', 'WINDOW', 'scene', 2

    @classmethod
    def poll(cls, context):
        return mx.here()

    def draw_header(self, context):
        self.layout.label(icon='SOUND')

    def draw(self, context):
        draw_mx(self.layout, context)


CLASSES = (ChimeraDawSettings, CHIMERA_DAW_OT_connect, CHIMERA_DAW_OT_disconnect, CHIMERA_DAW_OT_starter, CHIMERA_DAW_OT_load_song, CHIMERA_DAW_OT_refit,
           CHIMERA_DAW_MT_songs, CHIMERA_DAW_OT_react, CHIMERA_DAW_OT_unreact, CHIMERA_DAW_OT_unreact_all, CHIMERA_DAW_OT_copy, CHIMERA_DAW_OT_follow_value,
           CHIMERA_DAW_MT_follow, CHIMERA_DAW_OT_mx_follow, CHIMERA_DAW_OT_mx_stop, CHIMERA_DAW_PT_live, CHIMERA_DAW_PT_start, CHIMERA_DAW_PT_react,
           CHIMERA_DAW_PT_channels, MIXXER_PT_chimera_daw)


def register():
    for c in CLASSES:
        bpy.utils.register_class(c)
    bpy.types.WindowManager.chimera_daw = PointerProperty(type=ChimeraDawSettings)
    bpy.types.UI_MT_button_context_menu.append(_right_click)


def unregister():
    bpy.types.UI_MT_button_context_menu.remove(_right_click)
    del bpy.types.WindowManager.chimera_daw
    for c in reversed(CLASSES):
        bpy.utils.unregister_class(c)
