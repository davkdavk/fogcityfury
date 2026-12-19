import bpy, sys
src, out = sys.argv[-2], sys.argv[-1]
bpy.ops.wm.open_mainfile(filepath=src, load_ui=False)
for o in bpy.data.objects:
    for m in o.modifiers:
        if m.type == 'SUBSURF': m.levels = m.render_levels = 1
for i, o in enumerate(sorted([o for o in bpy.data.objects if o.name.startswith('roda')], key=lambda o: o.name)): o.name = 'wheel_%d' % i
for o in bpy.data.objects:
    if o.name.startswith('Plane'): o.hide_render = True; o.hide_set(True)
bpy.ops.wm.save_as_mainfile(filepath=out)
