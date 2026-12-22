#!/usr/bin/env python3
"""3.9.9 A tiny Quake 2 level made from nothing, for the tests (src/engine/q2level.h reads it as it would a real one from the
player's own Quake 2): a walled room with a step, a block to jump onto and a crate to mantle onto, two checked
textures of our own, a palette of our own, a little baked light. Nothing of id's: it is written here, byte by byte.

4.6: and maps/fight.bsp, the same room with monsters, items and a barrel in it, and their models (.md2) and skins (.pcx):
a box of a man for a soldier and a berserker, boxes for a medkit, a shotgun and a barrel. Their frames are named as
Quake 2's are (stand01, run01, attak101, pain101, death101), so the game finds the animations as it would in a real one.

Usage: make_q2_test.py OUTDIR   (writes OUTDIR/pak0.pak, with maps/test.bsp, maps/fight.bsp, maps/pools.bsp, textures/fcf/*.wal, pics/colormap.pcx, models/...)
"""
import os, struct, sys

U = 32.0   # Quake units a metre (as the game reads them)

def palette():
    p = bytearray()
    for i in range(256):   # greys, then warm, then cool ramps
        if i < 128: p += bytes((i * 2, i * 2, i * 2))
        elif i < 192: k = (i - 128) * 4; p += bytes((min(255, k + 60), k // 2 + 30, k // 4 + 10))
        else: k = (i - 192) * 4; p += bytes((k // 4 + 10, k // 2 + 40, min(255, k + 70)))
    return bytes(p)

def wal(name, a, b):
    w = h = 64; data = bytes(a if ((x // 16) + (y // 16)) % 2 == 0 else b for y in range(h) for x in range(w))
    hdr = name.encode().ljust(32, b"\0") + struct.pack("<II", w, h) + struct.pack("<4I", 100, 100 + w * h, 100 + w * h, 100 + w * h) + b"\0" * 32 + struct.pack("<3i", 0, 1, 0)
    return hdr + data

def bsp(extra_ents=""):
    verts, edges, surf, faces, texinfo, light = [], [(0, 0)], [], [], [], bytearray()
    cur = [0]; byModel = {}   # (the model the faces go to: 0 the world, 1.. the moving parts)
    def ti(s, t, name):
        texinfo.append(struct.pack("<8f", *s, 0.0, *t, 0.0) + struct.pack("<ii", 0, 0) + name.encode().ljust(32, b"\0") + struct.pack("<i", -1)); return len(texinfo) - 1
    tf = ti((1, 0, 0), (0, 1, 0), "fcf/floor"); tx = ti((0, 1, 0), (0, 0, -1), "fcf/wall"); ty = ti((1, 0, 0), (0, 0, -1), "fcf/wall")
    def face(pts, t):
        base = len(verts); verts.extend(pts); first = len(surf)
        for k in range(len(pts)): edges.append((base + k, base + (k + 1) % len(pts))); surf.append(len(edges) - 1)
        tv = texinfo[t]; vs = struct.unpack("<8f", tv[:32])
        ss = [p[0] * vs[0] + p[1] * vs[1] + p[2] * vs[2] for p in pts]; tt = [p[0] * vs[4] + p[1] * vs[5] + p[2] * vs[6] for p in pts]
        import math
        bs, bt = math.floor(min(ss) / 16), math.floor(min(tt) / 16); es, et = math.ceil(max(ss) / 16) - bs + 1, math.ceil(max(tt) / 16) - bt + 1
        ofs = len(light)
        for y in range(et):
            for x in range(es): v = 70 + int(50 * ((x + y) % 5) / 4); light.extend((v, v, min(255, v + 10)))
        byModel.setdefault(cur[0], []).append(struct.pack("<HHiHH4Bi", 0, 0, first, len(pts), t, 0, 255, 255, 255, ofs))
    def box(x0, y0, z0, x1, y1, z1, top=True, bottom=False):   # its sides and top
        face([(x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1)], ty); face([(x1, y1, z0), (x0, y1, z0), (x0, y1, z1), (x1, y1, z1)], ty)
        face([(x0, y1, z0), (x0, y0, z0), (x0, y0, z1), (x0, y1, z1)], tx); face([(x1, y0, z0), (x1, y1, z0), (x1, y1, z1), (x1, y0, z1)], tx)
        if top: face([(x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)], tf)
        if bottom: face([(x0, y0, z0), (x0, y1, z0), (x1, y1, z0), (x1, y0, z0)], tf)
    R = 512   # the room: 32 m across, 8 m high
    face([(-R, -R, 0), (R, -R, 0), (R, R, 0), (-R, R, 0)], tf)
    face([(-R, -R, 256), (-R, R, 256), (R, R, 256), (R, -R, 256)], tf)
    face([(-R, -R, 0), (-R, -R, 256), (R, -R, 256), (R, -R, 0)], ty); face([(-R, R, 0), (R, R, 0), (R, R, 256), (-R, R, 256)], ty)
    face([(-R, -R, 0), (-R, R, 0), (-R, R, 256), (-R, -R, 256)], tx); face([(R, -R, 0), (R, -R, 256), (R, R, 256), (R, R, 0)], tx)
    box(96, -64, 0, 160, 64, 12)       # a step: 0.375 m, walked up
    box(256, -64, 0, 320, 64, 36)      # a block: 1.125 m, jumped onto
    box(256, 160, 0, 336, 240, 56)     # a crate: 1.75 m, mantled onto
    # 3.9.10 the moving parts, each its own model: a door that rises as you come to it (west, 6 m off: walk at it), a button
    # that opens a named door (north), a lift (south-west) and a locked door with a message (east, beyond the crate)
    mods = []
    def model(cls, extra, bounds, build):
        cur[0] = len(mods) + 1; build(); mods.append((cls, extra, bounds)); cur[0] = 0
    model("func_door", '"angle" "-1"\n"speed" "200"\n', (-200, -64, 0, -192, 64, 128), lambda: box(-200, -64, 0, -192, 64, 128, bottom=True))
    model("func_button", '"target" "d2"\n"angle" "90"\n', (-20, 400, 40, 20, 416, 72), lambda: box(-20, 400, 40, 20, 416, 72, bottom=True))
    model("func_door", '"targetname" "d2"\n"angle" "-1"\n"speed" "300"\n', (150, 300, 0, 278, 308, 128), lambda: box(150, 300, 0, 278, 308, 128, bottom=True))
    model("func_plat", '"height" "88"\n', (-300, -300, 0, -236, -236, 96), lambda: box(-300, -300, 0, -236, -236, 96, bottom=True))
    model("func_door", '"targetname" "nope"\n"message" "Castle Door Locked"\n"angle" "-1"\n', (420, -64, 0, 428, 64, 128), lambda: box(420, -64, 0, 428, 64, 128, bottom=True))
    ents = '{\n"classname" "worldspawn"\n}\n{\n"classname" "info_player_start"\n"origin" "0 0 24"\n"angle" "0"\n}\n'
    for i, (cls, extra, b) in enumerate(mods): ents += '{\n"classname" "%s"\n"model" "*%d"\n%s}\n' % (cls, i + 1, extra)
    ents += extra_ents
    ents = ents.encode() + b"\0"
    faces = []; mlump = b""
    allm = [(-R, -R, 0, R, R, 256)] + [m[2] for m in mods]
    for k, bnd in enumerate(allm):
        f0 = len(faces); faces += byModel.get(k, []); mlump += struct.pack("<9f3i", *bnd, 0, 0, 0, 0, f0, len(faces) - f0)
    # the water: a pool's volume (2 m deep) in the south-east, as a brush with water's contents (no faces needed to be wet)
    planes, bsides = b"", b""
    def brush(x0, y0, z0, x1, y1, z1):
        nonlocal planes, bsides; first = len(bsides) // 4
        for n, d in (((1, 0, 0), x1), ((-1, 0, 0), -x0), ((0, 1, 0), y1), ((0, -1, 0), -y0), ((0, 0, 1), z1), ((0, 0, -1), -z0)):
            bsides += struct.pack("<Hh", len(planes) // 20, 0); planes += struct.pack("<4fi", *n, d, 0)
        return struct.pack("<3i", first, 6, 32)
    brushes = brush(200, -480, 0, 480, -300, 64)
    lumps = [b""] * 19
    lumps[1] = planes; lumps[14] = brushes; lumps[15] = bsides
    lumps[0] = ents; lumps[2] = b"".join(struct.pack("<3f", *v) for v in verts); lumps[5] = b"".join(texinfo); lumps[6] = b"".join(faces)
    lumps[7] = bytes(light); lumps[11] = b"".join(struct.pack("<HH", *e) for e in edges); lumps[12] = b"".join(struct.pack("<i", s) for s in surf)
    lumps[13] = mlump
    out = bytearray(b"IBSP" + struct.pack("<i", 38) + b"\0" * (19 * 8)); dirs = []
    for L in lumps:
        while len(out) % 4: out += b"\0"
        dirs.append((len(out), len(L))); out += L
    for i, (o, n) in enumerate(dirs): struct.pack_into("<ii", out, 8 + i * 8, o, n)
    return bytes(out)

# 4.6 a model in Quake 2's .md2: a box (w wide, d deep, from z0 up to z1, in Quake units), in frames: each a name and how
# it moves (dx forward, dz down, s squashed); its skin a .pcx of one colour with a darker band
def md2(w, d, z0, z1, frames, skin):
    corners = [(x, y, z) for z in (z0, z1) for y in (-d / 2, d / 2) for x in (-w / 2, w / 2)]
    quads = [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)]
    tris = []
    for a, b, c, e in quads: tris += [(a, b, c), (a, c, e)]
    sts = [(0, 0), (31, 0), (31, 31), (0, 31)]
    tri_st = [(0, 1, 2), (0, 2, 3)] * 6
    nv, nt, nf = len(corners), len(tris), len(frames); fsz = 40 + nv * 4
    ofs_skins = 68; ofs_st = ofs_skins + 64; ofs_tris = ofs_st + len(sts) * 4; ofs_frames = ofs_tris + nt * 12; ofs_end = ofs_frames + nf * fsz
    out = bytearray(b"IDP2" + struct.pack("<16i", 8, 32, 32, fsz, 1, nv, len(sts), nt, 0, nf, ofs_skins, ofs_st, ofs_tris, ofs_frames, ofs_end, ofs_end))
    out += skin.encode().ljust(64, b"\0")
    for s_, t_ in sts: out += struct.pack("<hh", s_, t_)
    for (a, b, c), (sa, sb, sc) in zip(tris, tri_st): out += struct.pack("<6h", a, b, c, sa, sb, sc)
    for name, dx, dz, sq in frames:
        pts = [(x + dx, y, z0 + (z - z0) * sq - dz) for x, y, z in corners]
        lo = [min(p[k] for p in pts) for k in range(3)]; hi = [max(p[k] for p in pts) for k in range(3)]
        sc = [max((hi[k] - lo[k]) / 255.0, 1e-3) for k in range(3)]
        out += struct.pack("<3f", *sc) + struct.pack("<3f", *lo) + name.encode().ljust(16, b"\0")
        for p in pts: out += bytes(int(round((p[k] - lo[k]) / sc[k])) for k in range(3)) + b"\0"
    return bytes(out)

def pcx(col, band):
    w = h = 32; hdr = bytearray(128); hdr[0:4] = b"\x0a\x05\x01\x08"; struct.pack_into("<4H", hdr, 4, 0, 0, w - 1, h - 1); hdr[65] = 1; struct.pack_into("<HH", hdr, 66, w, 1)
    data = bytearray()
    for y in range(h):
        for x in range(w): v = band if 12 <= y < 18 else col; data += bytes((0xC1, v)) if v >= 0xC0 else bytes((v,))
    return bytes(hdr) + bytes(data) + b"\x0c" + palette()

def man(skin):   # a box of a man (feet at -24, as Quake 2's monsters stand), with its animations
    fr = [("stand01", 0, 0, 1), ("stand02", 0, 1, 1)] + [("run%02d" % i, (i % 2) * 4, 0, 1) for i in range(1, 5)] + [("walk%02d" % i, (i % 2) * 2, 0, 1) for i in range(1, 5)]
    fr += [("attak1%02d" % i, 6 if i == 2 else 0, 0, 1) for i in range(1, 5)] + [("pain1%02d" % i, -6, 2, 1) for i in range(1, 3)] + [("death1%02d" % i, -4 * i, 0, 1.0 - 0.22 * i) for i in range(1, 5)]
    return md2(28, 20, -24, 32, fr, skin)

FIGHT = """{
"classname" "monster_soldier_light"
"origin" "-380 200 24"
"angle" "0"
}
{
"classname" "monster_berserk"
"origin" "400 420 24"
"angle" "225"
"spawnflags" "1"
}
{
"classname" "monster_soldier"
"origin" "-400 -400 24"
"angle" "45"
"spawnflags" "512"
}
{
"classname" "item_health"
"origin" "64 -160 16"
}
{
"classname" "weapon_shotgun"
"origin" "64 160 16"
}
{
"classname" "misc_explobox"
"origin" "-100 -300 0"
}
"""

def pak(files):
    body = bytearray(b"PACK" + b"\0" * 8); entries = []
    for name, data in files: entries.append((name, len(body), len(data))); body += data
    d = b"".join(n.encode().ljust(56, b"\0") + struct.pack("<ii", o, l) for n, o, l in entries); off = len(body); body += d
    struct.pack_into("<ii", body, 4, off, len(d)); return bytes(body)

# 6.2 maps/pools.bsp, for the liquids: a room 20 m by 20 with three pits in its floor, each 2 m deep and 5 m square, full to
# a quarter of a metre under the floor: water (north-west), slime (north-east), lava (south-east); two deathmatch starts
# and four item spots, so that it is a gauntlet map too. Its surfaces have both sides, as Quake 2's compiler leaves them
def pools_bsp():
    verts, edges, surf, faces, texinfo, light = [], [(0, 0)], [], [], [], bytearray(); planes, bsides, brushes = b"", b"", b""
    def ti(s, t, fl, name): texinfo.append(struct.pack("<8f", *s, 0.0, *t, 0.0) + struct.pack("<ii", fl, 0) + name.encode().ljust(32, b"\0") + struct.pack("<i", -1)); return len(texinfo) - 1
    tf = ti((1, 0, 0), (0, 1, 0), 0, "fcf/floor"); tx = ti((0, 1, 0), (0, 0, -1), 0, "fcf/wall"); ty = ti((1, 0, 0), (0, 0, -1), 0, "fcf/wall")
    tw = ti((1, 0, 0), (0, 1, 0), 0x18, "fcf/water"); ts = ti((1, 0, 0), (0, 1, 0), 0x18, "fcf/slime"); tl = ti((1, 0, 0), (0, 1, 0), 0x9, "fcf/lava")
    def face(pts, t):
        base = len(verts); verts.extend(pts); first = len(surf)
        for k in range(len(pts)): edges.append((base + k, base + (k + 1) % len(pts))); surf.append(len(edges) - 1)
        faces.append(struct.pack("<HHiHH4Bi", 0, 0, first, len(pts), t, 255, 255, 255, 255, -1))
    def flat(x0, y0, x1, y1, z, t, up=True): p = [(x0, y0, z), (x0, y1, z), (x1, y1, z), (x1, y0, z)]; face(p if up else p[::-1], t)   # (clockwise from its front, as Quake 2's are)
    R, D, Z, TOP = 320, 64, 256, -8; pits = [(-240, 80, 32, tw), (80, 80, 16, ts), (80, -240, 8, tl)]; W = 160
    xs = [-R, -240, -80, 80, 240, R]
    for i in range(5):
        for j in range(5):
            if not any(xs[i] == p[0] and xs[j] == p[1] for p in pits): flat(xs[i], xs[j], xs[i + 1], xs[j + 1], 0, tf)
    flat(-R, -R, R, R, Z, tf, False)
    for a in (-R, R): face([(a, -R, 0), (a, R, 0), (a, R, Z), (a, -R, Z)], tx); face([(-R, a, 0), (R, a, 0), (R, a, Z), (-R, a, Z)], ty)
    for x, y, ct, t in pits:
        flat(x, y, x + W, y + W, -D, tf); flat(x, y, x + W, y + W, TOP, t); flat(x, y, x + W, y + W, TOP, t, False)
        for a in (x, x + W): face([(a, y, -D), (a, y + W, -D), (a, y + W, 0), (a, y, 0)], tx)
        for a in (y, y + W): face([(x, a, -D), (x + W, a, -D), (x + W, a, 0), (x, a, 0)], ty)
        brushes += struct.pack("<3i", len(bsides) // 4, 6, ct)
        for n, d in (((1, 0, 0), x + W), ((-1, 0, 0), -x), ((0, 1, 0), y + W), ((0, -1, 0), -y), ((0, 0, 1), TOP), ((0, 0, -1), D)): bsides += struct.pack("<Hh", len(planes) // 20, 0); planes += struct.pack("<4fi", *n, d, 0)
    ents = '{\n"classname" "worldspawn"\n}\n{\n"classname" "info_player_start"\n"origin" "0 0 24"\n"angle" "0"\n}\n'
    for x, y, c in ((-280, -280, "info_player_deathmatch"), (280, 280, "info_player_deathmatch"), (0, 160, "weapon_shotgun"), (160, 0, "weapon_railgun"), (-160, 0, "item_health"), (0, -160, "weapon_chaingun")): ents += '{\n"classname" "%s"\n"origin" "%d %d 24"\n}\n' % (c, x, y)
    L = [b""] * 19; L[0] = ents.encode() + b"\0"; L[1] = planes; L[2] = b"".join(struct.pack("<3f", *v) for v in verts); L[5] = b"".join(texinfo); L[6] = b"".join(faces); L[11] = b"".join(struct.pack("<HH", *e) for e in edges)
    L[12] = b"".join(struct.pack("<i", s) for s in surf); L[13] = struct.pack("<9f3i", -R, -R, -D, R, R, Z, 0, 0, 0, 0, 0, len(faces)); L[14] = brushes; L[15] = bsides
    out = bytearray(b"IBSP" + struct.pack("<i", 38) + b"\0" * (19 * 8))
    for i, b in enumerate(L):
        while len(out) % 4: out += b"\0"
        struct.pack_into("<ii", out, 8 + i * 8, len(out), len(b)); out += b
    return bytes(out)

if __name__ == "__main__":
    out = sys.argv[1]; os.makedirs(out, exist_ok=True)
    files = [("maps/test.bsp", bsp()), ("textures/fcf/floor.wal", wal("fcf/floor", 70, 100)), ("textures/fcf/wall.wal", wal("fcf/wall", 150, 200)),
             ("pics/colormap.pcx", b"\x0a\x05\x01\x08" + b"\0" * 124 + palette())]
    files += [("maps/fight.bsp", bsp(FIGHT)), ("maps/pools.bsp", pools_bsp()),
              ("models/monsters/soldier/tris.md2", man("models/monsters/soldier/skin.pcx")), ("models/monsters/soldier/skin.pcx", pcx(150, 60)),
              ("models/monsters/berserk/tris.md2", man("models/monsters/berserk/skin.pcx")), ("models/monsters/berserk/skin.pcx", pcx(140, 220)),
              ("models/items/healing/medium/tris.md2", md2(16, 16, -8, 8, [("frame01", 0, 0, 1)], "models/items/healing/medium/skin.pcx")), ("models/items/healing/medium/skin.pcx", pcx(250, 120)),
              ("models/weapons/g_shotg/tris.md2", md2(24, 6, -4, 4, [("frame01", 0, 0, 1)], "models/weapons/g_shotg/skin.pcx")), ("models/weapons/g_shotg/skin.pcx", pcx(40, 100)),
              ("models/objects/barrels/tris.md2", md2(24, 24, 0, 36, [("frame01", 0, 0, 1)], "models/objects/barrels/skin.pcx")), ("models/objects/barrels/skin.pcx", pcx(170, 30))]
    open(os.path.join(out, "pak0.pak"), "wb").write(pak(files)); print(os.path.join(out, "pak0.pak"))
    os.makedirs(os.path.join(out, "gauntlet"), exist_ok=True); open(os.path.join(out, "gauntlet", "pools.bsp"), "wb").write(pools_bsp())   # (6.2 run from OUTDIR, it is the gauntlet's third map)
