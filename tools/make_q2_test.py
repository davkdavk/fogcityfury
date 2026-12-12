#!/usr/bin/env python3
"""3.9.9 A tiny Quake 2 level made from nothing, for the tests (src/q2level.h reads it as it would a real one from the
player's own Quake 2): a walled room with a step, a block to jump onto and a crate to mantle onto, two checked
textures of our own, a palette of our own, a little baked light. Nothing of id's: it is written here, byte by byte.

Usage: make_q2_test.py OUTDIR   (writes OUTDIR/pak0.pak, with maps/test.bsp, textures/fcf/*.wal, pics/colormap.pcx)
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

def bsp():
    verts, edges, surf, faces, texinfo, light = [], [(0, 0)], [], [], [], bytearray()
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
        faces.append(struct.pack("<HHiHH4Bi", 0, 0, first, len(pts), t, 0, 255, 255, 255, ofs))
    def box(x0, y0, z0, x1, y1, z1, top=True):   # its sides and top
        face([(x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1)], ty); face([(x1, y1, z0), (x0, y1, z0), (x0, y1, z1), (x1, y1, z1)], ty)
        face([(x0, y1, z0), (x0, y0, z0), (x0, y0, z1), (x0, y1, z1)], tx); face([(x1, y0, z0), (x1, y1, z0), (x1, y1, z1), (x1, y0, z1)], tx)
        if top: face([(x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)], tf)
    R = 512   # the room: 32 m across, 8 m high
    face([(-R, -R, 0), (R, -R, 0), (R, R, 0), (-R, R, 0)], tf)
    face([(-R, -R, 256), (-R, R, 256), (R, R, 256), (R, -R, 256)], tf)
    face([(-R, -R, 0), (-R, -R, 256), (R, -R, 256), (R, -R, 0)], ty); face([(-R, R, 0), (R, R, 0), (R, R, 256), (-R, R, 256)], ty)
    face([(-R, -R, 0), (-R, R, 0), (-R, R, 256), (-R, -R, 256)], tx); face([(R, -R, 0), (R, -R, 256), (R, R, 256), (R, R, 0)], tx)
    box(96, -64, 0, 160, 64, 12)       # a step: 0.375 m, walked up
    box(256, -64, 0, 320, 64, 36)      # a block: 1.125 m, jumped onto
    box(256, 160, 0, 336, 240, 56)     # a crate: 1.75 m, mantled onto
    ents = b'{\n"classname" "worldspawn"\n}\n{\n"classname" "info_player_start"\n"origin" "0 0 24"\n"angle" "0"\n}\n\0'
    lumps = [b""] * 19
    lumps[0] = ents; lumps[2] = b"".join(struct.pack("<3f", *v) for v in verts); lumps[5] = b"".join(texinfo); lumps[6] = b"".join(faces)
    lumps[7] = bytes(light); lumps[11] = b"".join(struct.pack("<HH", *e) for e in edges); lumps[12] = b"".join(struct.pack("<i", s) for s in surf)
    lumps[13] = struct.pack("<9f3i", -R, -R, 0, R, R, 256, 0, 0, 0, 0, 0, len(faces))
    out = bytearray(b"IBSP" + struct.pack("<i", 38) + b"\0" * (19 * 8)); dirs = []
    for L in lumps:
        while len(out) % 4: out += b"\0"
        dirs.append((len(out), len(L))); out += L
    for i, (o, n) in enumerate(dirs): struct.pack_into("<ii", out, 8 + i * 8, o, n)
    return bytes(out)

def pak(files):
    body = bytearray(b"PACK" + b"\0" * 8); entries = []
    for name, data in files: entries.append((name, len(body), len(data))); body += data
    d = b"".join(n.encode().ljust(56, b"\0") + struct.pack("<ii", o, l) for n, o, l in entries); off = len(body); body += d
    struct.pack_into("<ii", body, 4, off, len(d)); return bytes(body)

if __name__ == "__main__":
    out = sys.argv[1]; os.makedirs(out, exist_ok=True)
    files = [("maps/test.bsp", bsp()), ("textures/fcf/floor.wal", wal("fcf/floor", 70, 100)), ("textures/fcf/wall.wal", wal("fcf/wall", 150, 200)),
             ("pics/colormap.pcx", b"\x0a\x05\x01\x08" + b"\0" * 124 + palette())]
    open(os.path.join(out, "pak0.pak"), "wb").write(pak(files)); print(os.path.join(out, "pak0.pak"))
