# carkit.py - 5.5.0 a kit for building original cars in Blender from code, the way ronin.py was made: a body lofted from
# cross-sections (crisp where it is creased, smooth elsewhere after one level of subdivision), panel gaps as dark bands
# in the loft, lamps, grilles, vents and trim as bevelled parts, a cabin you see through the glass, and wheels (tyre
# with tread and sidewall, a rim of the car's own style, brake disc and calliper).
# Used by katana/katana.py, bruiser/bruiser.py, ripdog/ripdog.py. Conventions (tools/blender/fcf_model.py): metres, Z up,
# front facing -Y; objects wheel_fl / wheel_fr / wheel_rl / wheel_rr with the hub at the origin, axle along X; the
# materials paint, glass, headlight, taillight, tyre, trim (anything else keeps its colour).
import bpy, bmesh, math
from mathutils import Vector, Matrix

def lerp(a, b, t): return a + (b - a) * t
def clamp(x, a, b): return max(a, min(b, x))
def smooth(e0, e1, x): t = clamp((x - e0) / (e1 - e0), 0, 1); return t * t * (3 - 2 * t)
def pw(y, pts, ease=True):   # through (y, v) points: eased between them (no kinks), or straight
    if y <= pts[0][0]: return pts[0][1]
    for (y0, v0), (y1, v1) in zip(pts, pts[1:]):
        if y <= y1:
            t = (y - y0) / (y1 - y0)
            return lerp(v0, v1, t * t * (3 - 2 * t) if ease else t)
    return pts[-1][1]

def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)

M = {}
def mat(name, col, metal=0.0, rough=0.5, emit=None, alpha=1.0):
    m = bpy.data.materials.new(name); m.use_nodes = True; b = m.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value = (*col, 1); b.inputs['Metallic'].default_value = metal; b.inputs['Roughness'].default_value = rough
    if emit: b.inputs['Emission Color'].default_value = (*emit, 1); b.inputs['Emission Strength'].default_value = 1.0
    if alpha < 1: b.inputs['Alpha'].default_value = alpha
    m.diffuse_color = (*col, 1); M[name] = m; return m

def materials(extra=None):
    M.clear()
    mat('paint', (0.55, 0.06, 0.03), 0.3, 0.3); mat('glass', (0.03, 0.05, 0.06), 0.0, 0.05, alpha=0.6)
    mat('trim', (0.025, 0.025, 0.028), 0.0, 0.6); mat('chrome', (0.85, 0.86, 0.88), 1.0, 0.12)
    mat('headlight', (0.92, 0.92, 0.88), 0.0, 0.1, emit=(0.3, 0.3, 0.28)); mat('taillight', (0.65, 0.02, 0.02), 0.0, 0.2, emit=(0.15, 0, 0))
    mat('indicator', (0.95, 0.45, 0.02), 0.0, 0.2); mat('tyre', (0.03, 0.03, 0.033), 0.0, 0.85)
    mat('rim', (0.55, 0.56, 0.58), 0.8, 0.3); mat('disc', (0.32, 0.32, 0.33), 0.9, 0.5); mat('caliper', (0.75, 0.08, 0.04), 0.2, 0.4)
    mat('cabin', (0.06, 0.06, 0.065), 0.0, 0.8); mat('seat', (0.10, 0.09, 0.08), 0.0, 0.7)
    mat('grey', (0.18, 0.18, 0.19), 0.3, 0.5); mat('carbon', (0.04, 0.04, 0.045), 0.2, 0.35)
    for k, v in (extra or {}).items(): mat(k, *v)

# ---------------- the body ----------------
# A car gives sec(y) -> a dict for the cross-section at y (front -Y):
#   zb   underside          w    half width of the body side      zr  top of the sill      zc  the crease along the doors
#   zl   the shoulder (belt) zd   the deck at the middle (bonnet, boot or bed floor)        t   0..1 how much greenhouse
#   roof roof height        gb   half width at the window base    gr  half width at the roof edge
#   tumble (inward lean of the side above the crease), bed (True: an open load bed: zd is its floor, inner wall at w-0.07)
# and the arches: axles (y list), wr (wheel radius), arch (clearance), flare (extra width round the arches)
# mat(kind, y) -> material of a face: kind is under, sill, side, crease, upper, shoulder, deck (shoulder to window
# base, or the bonnet's edge), win (the side window), edge (window top to the roof's edge), roof
KINDS = ['under', 'sill', 'side', 'crease', 'upper', 'shoulder', 'deck', 'win', 'edge', 'roof']   # (face j: from ring point j to j+1; 0 is the bottom centre)
def section(car, y):
    s = car.sec(y); w = s['w']; za = -1.0; fl = 0.0
    for ax in car.axles:
        d = abs(y - ax); Ra = car.wr + car.arch
        if d < Ra + 0.25: fl = max(fl, car.flare * (1 - smooth(Ra - 0.05, Ra + 0.25, d)))
        if d < Ra: za = max(za, car.wr + car.arch - 0.02 + math.sqrt(Ra * Ra - d * d) * 0.98 - Ra * 0.02)
    w = w + fl; zb, zr, zc, zl, zd, t = s['zb'], s['zr'], s['zc'], s['zl'], s['zd'], s['t']
    tb = s.get('tumble', 0.03)
    lo = lambda z: max(z, za)
    p1 = (w - 0.13, lo(zb)); p2 = (w - 0.015, lo(max(zr, zb + 0.06))); p3 = (w, lo(lerp(zr, zc, 0.5)))
    p4 = (w + 0.006, max(zc, za + 0.02) if za > zc - 0.04 else zc); p5 = (w - tb * 0.6, lerp(zc, zl, 0.62)); p6 = (w - tb - 0.03, zl)
    if s.get('bed'):
        p7 = (w - tb - 0.10, zl); p8 = (w - tb - 0.10, zd + 0.02); p9 = (w - tb - 0.14, zd); top = zd
    else:
        gb, gr, roof = s.get('gb', w - 0.12), s.get('gr', w - 0.3), s.get('roof', zl + 0.4)
        p7 = (lerp(w - tb - 0.07, gb, t), lerp(zd + 0.004, zl + 0.012, t) if t > 0 else max(zd, zl - 0.02))
        p7 = (min(p7[0], w - tb - 0.05), p7[1])
        p8 = (lerp(w - tb - 0.12, gr + 0.025, t), lerp(zd + 0.008, roof - 0.045, t))
        p9 = (lerp(w * 0.55, gr - 0.07, t), lerp(zd + s.get('crown', 0.03) * 0.7, roof - 0.004, t))
        top = lerp(zd + s.get('crown', 0.03), roof + 0.01, t)
    right = [p1, p2, p3, p4, p5, p6, p7, p8, p9]
    pts = [(0.0, lo(zb) - 0.005)] + right + [(0.0, top)] + [(-x, z) for x, z in reversed(right)]
    return [Vector((x, y, z)) for x, z in pts]

def loft(car, ns=130, gaps=()):
    """The body: rings along the car, faces between them, caps at the nose and tail, creases on the lines that should
    stay sharp. gaps: y positions of panel gaps (doors, bonnet, boot): a dark band 7 mm wide on the side and top."""
    ys = [lerp(car.YF, car.YR, (i / (ns - 1)) ** 1.0) for i in range(ns)]
    for g in gaps: ys += [g - 0.0035, g + 0.0035]
    for e in getattr(car, 'steps', ()): ys += [e - 0.002, e + 0.002]
    ys = sorted(set(round(y, 5) for y in ys))
    bm = bmesh.new(); rings = [[bm.verts.new(p) for p in section(car, y)] for y in ys]
    NR = len(rings[0]); half = 10   # right half: ring points 1..9; the top centre is point 10
    names = list(M.keys()); idx = {n: i for i, n in enumerate(names)}
    for i in range(len(ys) - 1):
        ym = (ys[i] + ys[i + 1]) / 2; gap = any(abs(ym - g) < 0.0036 for g in gaps)
        for j in range(NR):
            k = j if j < half else NR - 1 - j
            kind = KINDS[min(k, 9)]
            a, b, c, d = rings[i][j], rings[i][(j + 1) % NR], rings[i + 1][(j + 1) % NR], rings[i + 1][j]
            f = bm.faces.new((a, b, c, d)); m = car.mat(kind, ym)
            if gap and kind in car.gapKinds(ym): m = 'trim'
            f.material_index = idx[m]
    for rr, sgn in ((rings[0], -1), (rings[-1], 1)):
        cen = sum((v.co for v in rr), Vector()) / NR; c = bm.verts.new(cen + Vector((0, sgn * car.capBulge, 0)))
        for j in range(NR):
            f = bm.faces.new((rr[j], rr[(j + 1) % NR], c) if sgn > 0 else (rr[(j + 1) % NR], rr[j], c)); f.material_index = idx['paint']
    cl = bm.edges.layers.float.get('crease_edge') or bm.edges.layers.float.new('crease_edge')
    for i in range(len(ys) - 1):
        for j, v in car.creases.items():
            for jj in (j, NR - j):
                e = bm.edges.get((rings[i][jj], rings[i + 1][jj]))
                if e: e[cl] = v
    for i in range(len(ys)):   # the edges round a ring at a step (a sharp change along the car: the bed's front wall)
        if any(abs(ys[i] - e) < 0.0025 for e in getattr(car, 'steps', ())):
            for j in range(NR):
                e = bm.edges.get((rings[i][j], rings[i][(j + 1) % NR]))
                if e: e[cl] = 1.0
    for rr in (rings[0], rings[-1]):
        for j in range(NR):
            e = bm.edges.get((rr[j], rr[(j + 1) % NR]))
            if e: e[cl] = car.capCrease
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new('body'); bm.to_mesh(me); bm.free()
    o = bpy.data.objects.new('body', me); bpy.context.scene.collection.objects.link(o)
    for n in names: me.materials.append(M[n])
    for p in me.polygons: p.use_smooth = True
    sub = o.modifiers.new('sub', 'SUBSURF'); sub.levels = sub.render_levels = 1
    bpy.context.view_layer.objects.active = o; bpy.ops.object.modifier_apply(modifier='sub')
    return o

def surf(car, y, k, side=1):   # a point on the body at y: k is a right-half point 1..9 (fractions between), side +1 right
    pts = section(car, y)[:11]; k0 = int(math.floor(k)); f = k - k0; a = pts[min(k0, 10)]; b = pts[min(k0 + 1, 10)]
    p = a.lerp(b, f); return Vector((p.x * side, p.y, p.z))

# ---------------- parts ----------------
PARTS = []
def part(kind, loc, scale=(1, 1, 1), rot=(0, 0, 0), m='trim', bevel=0.0, seg=2, **kw):
    getattr(bpy.ops.mesh, 'primitive_%s_add' % kind)(location=loc, rotation=rot, **kw); o = bpy.context.active_object; o.scale = scale
    o.data.materials.append(M[m]); bpy.ops.object.transform_apply(scale=True, rotation=True, location=False)
    if bevel > 0: bv = o.modifiers.new('bv', 'BEVEL'); bv.width = bevel; bv.segments = seg; bv.limit_method = 'ANGLE'; bv.harden_normals = True   # (5.5.4 its faces flat, only the bevel round: a bumper had come out a pillow)
    for p in o.data.polygons: p.use_smooth = (bevel > 0 or kind in ('cylinder', 'uv_sphere', 'torus')) and not (kind == 'cylinder' and len(p.vertices) > 4)
    # (5.5.4 a cylinder's ends flat, its sides round: smooth all over, an end's edge took the average of the side and the
    # end, and the game's tessellation near the camera blew every tube up like a sausage. The user: "the tubing on the
    # bruiser doesnt need to baloon out")
    PARTS.append(o); return o
def box(c, half, m='trim', rot=(0, 0, 0), bevel=0.0, seg=2): return part('cube', c, half, rot, m, bevel, seg)
def cyl(c, r, depth, m='trim', rot=(0, 0, 0), verts=24, bevel=0.0): return part('cylinder', c, (1, 1, 1), rot, m, bevel, 2, radius=r, depth=depth, vertices=verts)

def mesh_from(name, verts, faces, m, smooth_=True, mats=None):
    me = bpy.data.meshes.new(name); me.from_pydata(verts, [], faces); me.update()
    o = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(o)
    for mm in (mats or [m]): me.materials.append(M[mm])
    for p in me.polygons: p.use_smooth = smooth_
    PARTS.append(o); return o

def panel(car, y0, y1, k0, k1, m, out=0.004, n=8, side=1):
    """A lamp or vent that follows the body: the patch of the surface between y0..y1 and right-half points k0..k1,
    lifted out by `out` (a lens or a grille sitting on the panel), with a thin rim. Both sides when side is 0."""
    objs = []
    for sd in ((1, -1) if side == 0 else (side,)):
        V, F = [], []
        for i in range(n + 1):
            for j in range(n + 1):
                y = lerp(y0, y1, i / n); k = lerp(k0, k1, j / n)
                p = surf(car, y, k, sd); q = surf(car, y + 0.002, k, sd); r = surf(car, y, k + 0.02, sd)
                nrm = (q - p).cross(r - p); nrm = nrm.normalized() if nrm.length > 0 else Vector((0, 0, 1))
                if (nrm.x * sd < -0.2) or (nrm.z < -0.5 and k < 2): nrm = -nrm
                V.append(tuple(p + nrm * out))
        for i in range(n):
            for j in range(n):
                a = i * (n + 1) + j; f = (a, a + 1, a + n + 2, a + n + 1)
                F.append(f if sd > 0 else tuple(reversed(f)))
        objs.append(mesh_from('panel', V, F, m))
    return objs

def nose_panel(car, xs, zs, m, y_off=-0.004, end=-1, rows=4):
    """A part on the nose or tail cap: a quad grid over x in xs, z in zs, set just proud of the cap (end -1 the nose,
    +1 the tail), following where the cap is at that x and z (the cap bulges)."""
    yE = car.YF if end < 0 else car.YR
    V, F = [], []
    for i in range(rows + 1):
        for j in range(rows + 1):
            x = lerp(xs[0], xs[1], j / rows); z = lerp(zs[0], zs[1], i / rows)
            y = yE + end * (car.capBulge * (1 - (abs(x) / (car.sec(yE)['w'] + 0.001)) ** 2)) + end * abs(y_off)
            V.append((x, y, z))
    for i in range(rows):
        for j in range(rows):
            a = i * (rows + 1) + j; f = (a, a + 1, a + rows + 2, a + rows + 1)
            F.append(f if end > 0 else tuple(reversed(f)))
    return mesh_from('nose', V, F, m)

# ---------------- the cabin seen through the glass ----------------
def cabin(car, yS, yE, zFloor, w):
    box((0, (yS + yE) / 2, zFloor + 0.02), (w - 0.06, (yE - yS) / 2, 0.02), 'cabin')
    for sx in (-1, 1):
        x = sx * w * 0.48; ys = car.seatY
        box((x, ys, zFloor + 0.2), (0.22, 0.24, 0.07), 'seat', bevel=0.03)
        box((x, ys + 0.24, zFloor + 0.48), (0.21, 0.06, 0.30), 'seat', rot=(-0.22, 0, 0), bevel=0.03)
        box((x, ys + 0.28, zFloor + 0.82), (0.12, 0.05, 0.07), 'seat', bevel=0.02)
    dy = car.dashY; box((0, dy, zFloor + 0.52), (w - 0.07, 0.18, 0.09), 'cabin', bevel=0.03)
    sx = 1 if car.rhd else -1   # the steering wheel
    part('torus', (sx * w * 0.48, dy + 0.27, zFloor + 0.66), (1, 1, 1), (math.radians(62), 0, 0), 'trim', 0, 2,
         major_radius=0.18, minor_radius=0.018, major_segments=28, minor_segments=8)

# ---------------- wheels ----------------
def wheel(name, x, y, r, width, style='spoke', spokes=10, rimFrac=0.68, tread=True, disc=True, sidewallBulge=0.012):
    """A wheel at (x, y) (hub height r), axle along X, outer face out. style: spoke (n thin pairs), five, mesh, steel
    (dished with holes), rally (six flat spokes)."""
    sd = 1 if x > 0 else -1; parts = []; N = 64
    # the tyre: a revolved profile (tread, shoulders, sidewall, bead) with blocks on the tread
    R0 = r * rimFrac + 0.012; hw = width / 2
    prof = [(R0, -hw + 0.012), (r - 0.05, -hw - sidewallBulge * 0.6), (r - 0.018, -hw + 0.006), (r, -hw + 0.03), (r, hw - 0.03),
            (r - 0.018, hw - 0.006), (r - 0.05, hw + sidewallBulge * 0.6), (R0, hw - 0.012)]
    V, F = [], []
    for i in range(N):
        a = 2 * math.pi * i / N
        for rr, xx in prof:
            k = rr
            if tread and abs(rr - r) < 1e-6 and (i % 2 == 0): k = r - 0.006   # tread blocks: every other step a little in
            V.append((xx, math.cos(a) * k, math.sin(a) * k))
    P = len(prof)
    for i in range(N):
        for j in range(P - 1):
            a = i * P + j; b = ((i + 1) % N) * P + j; F.append((a, b, b + 1, a + 1))
    tyre = mesh_from(name + '_tyre', V, F, 'tyre'); parts.append(tyre)
    # the rim barrel and the face
    Rr = r * rimFrac
    parts.append(part('cylinder', (0, 0, 0), (1, 1, 1), (0, math.pi / 2, 0), 'rim', 0, 2, radius=Rr, depth=width - 0.03, vertices=48, end_fill_type='NOTHING'))
    parts.append(part('torus', (hw - 0.012, 0, 0), (1, 1, 1), (0, math.pi / 2, 0), 'rim', 0, 2, major_radius=Rr, minor_radius=0.012, major_segments=48, minor_segments=6))
    face_x = hw - 0.03
    if style in ('spoke', 'five', 'rally', 'mesh'):
        n = {'spoke': spokes, 'five': 5, 'rally': 6, 'mesh': 12}[style]
        hubR = 0.075 if style != 'rally' else 0.09
        parts.append(part('cylinder', (face_x - 0.01, 0, 0), (1, 1, 1), (0, math.pi / 2, 0), 'rim', 0, 2, radius=hubR, depth=0.05, vertices=24))
        for i in range(n):
            a = 2 * math.pi * i / n; L = Rr - hubR + 0.01; mid = hubR + L / 2
            wdt = {'spoke': 0.016, 'five': 0.05, 'rally': 0.045, 'mesh': 0.012}[style]
            for twin in ((-1, 1) if style == 'spoke' else (0,)):
                aa = a + twin * 0.05
                o = part('cube', (face_x - 0.008 - (0.012 if style == 'five' else 0), math.cos(aa) * mid, math.sin(aa) * mid), (0.012, wdt, L / 2), (aa - math.pi / 2, 0, 0), 'rim', 0.004, 1)
                parts.append(o)
        for i in range(5):   # the wheel nuts
            a = 2 * math.pi * i / 5
            parts.append(part('cylinder', (face_x + 0.018, math.cos(a) * 0.045, math.sin(a) * 0.045), (1, 1, 1), (0, math.pi / 2, 0), 'chrome', 0, 2, radius=0.010, depth=0.02, vertices=6))
    elif style == 'steel':
        parts.append(part('cylinder', (face_x - 0.02, 0, 0), (1, 1, 1), (0, math.pi / 2, 0), 'rim', 0, 2, radius=Rr - 0.005, depth=0.02, vertices=48))
        for i in range(8):
            a = 2 * math.pi * i / 8 + 0.2
            parts.append(part('cylinder', (face_x - 0.008, math.cos(a) * Rr * 0.62, math.sin(a) * Rr * 0.62), (1, 1, 1), (0, math.pi / 2, 0), 'trim', 0, 2, radius=0.03, depth=0.012, vertices=16))
        parts.append(part('cylinder', (face_x - 0.004, 0, 0), (1, 1, 1), (0, math.pi / 2, 0), 'chrome', 0, 2, radius=0.07, depth=0.03, vertices=24))
        for i in range(24):   # the beadlock ring's bolts
            a = 2 * math.pi * i / 24
            parts.append(part('cylinder', (hw - 0.002, math.cos(a) * (Rr + 0.004), math.sin(a) * (Rr + 0.004)), (1, 1, 1), (0, math.pi / 2, 0), 'chrome', 0, 2, radius=0.007, depth=0.012, vertices=6))
    if disc:   # the brake behind the spokes
        parts.append(part('cylinder', (face_x - 0.07, 0, 0), (1, 1, 1), (0, math.pi / 2, 0), 'disc', 0, 2, radius=Rr * 0.8, depth=0.025, vertices=40))
        parts.append(part('cube', (face_x - 0.06, 0, Rr * 0.62), (0.03, 0.09, 0.05), (0, 0, 0), 'caliper', 0.012, 2))
    for o in parts:
        if o in PARTS: PARTS.remove(o)
        for mo in list(o.modifiers): bpy.context.view_layer.objects.active = o; bpy.ops.object.modifier_apply(modifier=mo.name)
    bpy.ops.object.select_all(action='DESELECT')
    for o in parts: o.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]; bpy.ops.object.join(); o = bpy.context.view_layer.objects.active; o.name = name
    if sd < 0:   # the left ones: the outer face points outward
        o.data.transform(Matrix.Scale(-1, 4, Vector((1, 0, 0)))); o.data.flip_normals()
    o.location = (x, y, r); return o

def finish(body):
    """Joins the parts into the body (bevels applied), fixes normals, and leaves the scene for the conduit."""
    for o in PARTS:
        bpy.context.view_layer.objects.active = o
        for mo in list(o.modifiers): bpy.ops.object.modifier_apply(modifier=mo.name)
    bpy.ops.object.select_all(action='DESELECT')
    for o in PARTS + [body]: o.select_set(True)
    bpy.context.view_layer.objects.active = body; bpy.ops.object.join()
    PARTS.clear(); return body

def look(path, size=(960, 540), views=((-1.15, -1.35, 0.55), (1.15, 1.35, 0.55), (1.6, 0.0, 0.22), (0.0, -2.0, 0.35))):
    """Preview renders (workbench) of the scene, for checking the model by eye."""
    sc = bpy.context.scene; sc.render.engine = 'BLENDER_WORKBENCH'; sc.display.shading.light = 'STUDIO'
    sc.display.shading.color_type = 'MATERIAL'; sc.display.shading.show_shadows = True; sc.display.shading.show_cavity = True
    sc.render.resolution_x, sc.render.resolution_y = size; sc.render.resolution_percentage = 100
    for m in bpy.data.materials:
        if m.name == 'paint': m.diffuse_color = (0.75, 0.08, 0.05, 1)
    cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); sc.collection.objects.link(cam); sc.camera = cam; cam.data.lens = 50
    out = []
    for i, v in enumerate(views):
        pos = Vector(v) * 4.4; tgt = Vector((0, 0, 0.5)); cam.location = pos; cam.rotation_euler = (tgt - pos).to_track_quat('-Z', 'Y').to_euler()
        sc.render.filepath = '%s_%d.png' % (path, i); bpy.ops.render.render(write_still=True); out.append(sc.render.filepath)
    bpy.data.objects.remove(cam, do_unlink=True); return out
