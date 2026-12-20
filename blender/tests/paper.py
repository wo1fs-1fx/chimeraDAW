"""Panels drawn on paper. No window may open in a test, so the panels are given a layout that writes down what it is told and
checks every property, button, argument and icon against what Blender really has."""
import bpy

F = bpy.types.UILayout.bl_rna.functions
ICONS = {i.identifier for i in F['label'].parameters['icon'].enum_items}


class Wrong(Exception):
    pass


class Told:
    """The settings of a button: only those the operator has."""

    def __init__(self, idname, said):
        mod, _, name = idname.partition('.')
        op = getattr(getattr(bpy.ops, mod), name)
        object.__setattr__(self, '_rna', op.get_rna_type().properties)          # raises when there is no such operator
        object.__setattr__(self, '_name', idname)
        object.__setattr__(self, '_said', said)

    def __setattr__(self, k, v):
        p = self._rna.get(k)
        if p is None:
            raise Wrong('%s has no %s' % (self._name, k))
        if p.type == 'ENUM' and p.enum_items and v not in p.enum_items.keys():
            raise Wrong('%s.%s can\'t be %r' % (self._name, k, v))
        if p.type in ('FLOAT', 'INT', 'BOOLEAN', 'STRING') and not isinstance(v, {'FLOAT': (int, float), 'INT': int, 'BOOLEAN': (bool, int), 'STRING': str}[p.type]):
            raise Wrong('%s.%s can\'t be %r' % (self._name, k, v))


class Paper:
    def __init__(self, said=None):
        self.said = [] if said is None else said

    def _inner(self, **k):
        return Paper(self.said)
    row = column = box = split = grid_flow = column_flow = _inner

    def _look(self, kind, args):
        f = F[kind]
        for k, v in args.items():
            if k not in f.parameters:
                raise Wrong('layout.%s has no %s' % (kind, k))
            if k == 'icon' and v not in ICONS:
                raise Wrong('no icon %s' % v)
            if k == 'text' and not isinstance(v, str):
                raise Wrong('text should be text, not %r' % (v,))
        if args.get('text'):
            self.said.append(args['text'])

    def label(self, **k):
        self._look('label', k)

    def prop(self, data, name, **k):
        self._look('prop', k)
        data.path_resolve(name) if name.startswith('[') else data.bl_rna.properties[name]

    def operator(self, idname, **k):
        self._look('operator', k)
        if not k.get('text'):
            self.said.append(getattr(getattr(bpy.ops, idname.split('.')[0]), idname.split('.')[1]).get_rna_type().name)
        return Told(idname, self.said)

    def menu(self, name, **k):
        self._look('menu', k)
        if not hasattr(bpy.types, name):
            raise Wrong('no menu %s' % name)

    def progress(self, **k):
        self._look('progress', k)
        if not 0 <= k['factor'] <= 1:
            raise Wrong('a bar at %r' % k['factor'])

    def separator(self, **k):
        pass


class Context:
    """Blender's own, with a panel as wide as they mostly are."""
    def __init__(self, **more):
        self.more = dict({'region': type('Region', (), {'width': 260})()}, **more)

    def __getattr__(self, name):
        return self.more[name] if name in self.more else getattr(bpy.context, name)


def draw(cls, **more):
    """Everything a panel or menu says, as a list of texts. Raises when something in it isn't right."""
    c = Context(**more)
    if not getattr(cls, 'poll', lambda c: True)(c):
        return None
    me = type('Me', (), {'layout': Paper(), 'bl_label': getattr(cls, 'bl_label', '')})()
    if 'draw_header' in cls.__dict__:
        cls.draw_header(me, c)
    cls.draw(me, c)
    return me.layout.said
