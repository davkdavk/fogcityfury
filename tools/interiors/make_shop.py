#!/usr/bin/env python3
"""make_shop.py OUT.glb - 4.0 the sample interior: a grocer's fittings, as a glTF binary, made from nothing (its geometry and
its textures are generated here: no outside art). Run by `make interiors`; the .glb is then embedded by embed_interiors.py.

Conventions (docs/INTERIORS.md): metres, +Y up. The room's street side is z = 0, its back wall at z = depth (the marker
"fit": its scale is the room it needs, x wide and z deep). x is across, centred on 0. Materials named floor, wall and
ceiling are the shell's: the engine lays them over a room of any size (their meshes here are a preview, not placed).
Everything else is placed in the room, its back to the back wall. Empties: light (a lamp, its colour in extras), fit.
"""
import io, json, math, struct, sys
import numpy as np
from PIL import Image

rng = np.random.default_rng(4001)
S = 256

# ---- textures (256 x 256, tiling)
def noise(octaves=4, base=8):
    out = np.zeros((S, S))
    for o in range(octaves):
        n = base * 2 ** o
        g = rng.random((n, n))
        img = Image.fromarray((g * 255).astype(np.uint8)).resize((S, S), Image.BICUBIC)
        # tile seamlessly: average with a rolled copy
        a = np.asarray(img, dtype=np.float64) / 255
        out += (a + np.roll(a, S // 2, (0, 1))) * 0.5 / (2 ** o)
    out -= out.min(); out /= max(out.max(), 1e-6); return out

def rgb(a, col):  # a: 0..1 field, col: (r,g,b) 0..1 -> uint8 HxWx3
    return np.clip(a[..., None] * np.array(col)[None, None, :] * 255, 0, 255).astype(np.uint8)

def tiles(n, grout, c0, c1, jitter=0.06):
    y, x = np.mgrid[0:S, 0:S] / S * n
    fx, fy = x - np.floor(x), y - np.floor(y); idx = (np.floor(x) + np.floor(y) * 7) % 2
    g = (np.minimum(np.minimum(fx, 1 - fx), np.minimum(fy, 1 - fy)) < grout).astype(float)
    nz = noise(3, 16)
    base = np.where(idx[..., None] > 0, np.array(c0), np.array(c1)) * (1 - jitter + jitter * 2 * nz[..., None])
    col = base * (1 - g[..., None]) + np.array([0.42, 0.41, 0.39]) * g[..., None]
    return np.clip(col * 255, 0, 255).astype(np.uint8), (1 - g) * 0.8

def plaster(c):
    nz = noise(5, 4); return rgb(0.9 + 0.1 * nz, c), np.full((S, S), 0.15)

def ceiling():
    img, sh = tiles(2, 0.012, (0.93, 0.93, 0.91), (0.91, 0.91, 0.89), 0.03)
    nz = noise(4, 32); img = np.clip(img * (0.94 + 0.06 * nz[..., None]), 0, 255).astype(np.uint8); return img, sh * 0.1

def wood(c0, c1):
    y, x = np.mgrid[0:S, 0:S] / S
    nz = noise(4, 4); rings = np.sin((x * 9 + nz * 3.0) * math.pi * 2) * 0.5 + 0.5
    a = 0.7 * rings + 0.3 * noise(3, 32)
    col = np.array(c0)[None, None] * (1 - a[..., None]) + np.array(c1)[None, None] * a[..., None]
    return np.clip(col * 255, 0, 255).astype(np.uint8), 0.25 + 0.2 * rings

def metal(c):
    y, x = np.mgrid[0:S, 0:S] / S; brush = noise(2, 64)
    a = 0.85 + 0.15 * np.roll(brush, 3, 1); return rgb(a, c), np.full((S, S), 0.85)

def laminate(c):
    nz = noise(4, 32); return rgb(0.92 + 0.08 * nz, c), np.full((S, S), 0.55)

def goods():  # an atlas of packets and tins, 8 x 4, each a coloured label with a band and a "logo"
    img = np.zeros((S, S, 3)); cw, ch = S // 8, S // 4
    pal = [(0.85, 0.18, 0.12), (0.95, 0.75, 0.15), (0.15, 0.45, 0.80), (0.20, 0.65, 0.25), (0.92, 0.90, 0.85), (0.55, 0.25, 0.60), (0.95, 0.50, 0.15), (0.30, 0.20, 0.15)]
    for j in range(4):
        for i in range(8):
            c = np.array(pal[rng.integers(0, 8)]); b = np.array(pal[rng.integers(0, 8)])
            blk = np.ones((ch, cw, 3)) * c
            blk[int(ch * 0.55):int(ch * 0.75)] = b
            yy, xx = np.mgrid[0:ch, 0:cw]; r = ((xx - cw / 2) ** 2 + (yy - ch * 0.3) ** 2) ** 0.5
            blk[r < cw * 0.22] = np.array([0.97, 0.96, 0.92])
            blk[:2], blk[-2:], blk[:, :1], blk[:, -1:] = 0.15, 0.15, 0.2, 0.2
            img[j * ch:(j + 1) * ch, i * cw:(i + 1) * cw] = blk
    return np.clip(img * 255, 0, 255).astype(np.uint8), np.full((S, S), 0.5)

def produce():  # fruit and veg heaped: discs of colour, shaded
    img = np.ones((S, S, 3)) * np.array([0.25, 0.18, 0.1]); yy, xx = np.mgrid[0:S, 0:S]
    cols = [(0.85, 0.12, 0.1), (0.95, 0.6, 0.1), (0.3, 0.6, 0.15), (0.95, 0.85, 0.2), (0.5, 0.15, 0.4)]
    for _ in range(260):
        cx, cy, r = rng.random() * S, rng.random() * S, 9 + rng.random() * 10; c = np.array(cols[rng.integers(0, 5)])
        for ox in (-S, 0, S):
            for oy in (-S, 0, S):
                d = ((xx - cx - ox) ** 2 + (yy - cy - oy) ** 2) ** 0.5; m = d < r
                if m.any():
                    sh = np.clip(1.1 - (d / r) ** 2 * 0.6 - ((xx - cx - ox + r * 0.3) ** 2 + (yy - cy - oy + r * 0.3) ** 2) ** 0.5 / r * 0.25, 0.3, 1.2)
                    img[m] = (c[None, :] * sh[m][:, None])
    return np.clip(img * 255, 0, 255).astype(np.uint8), np.full((S, S), 0.6)

def crate_wood():
    img, sh = wood((0.55, 0.40, 0.22), (0.40, 0.28, 0.15)); y = np.mgrid[0:S, 0:S][0]
    gap = ((y % 64) < 4); img[gap] = (img[gap] * 0.35).astype(np.uint8); return img, sh

def fridge_glow():
    nz = noise(3, 8); img = rgb(0.85 + 0.15 * nz, (0.86, 0.94, 1.0)); return img, np.full((S, S), 0.9)

def mat_rubber():
    y, x = np.mgrid[0:S, 0:S]; rib = ((x // 6) % 2).astype(float)
    return rgb(0.85 + 0.15 * rib, (0.12, 0.12, 0.13)), np.full((S, S), 0.1)

TEX = {}
def tex(name, fn, *a):
    img, shine = fn(*a); TEX[name] = (img, shine)

tex("floor", tiles, 4, 0.01, (0.82, 0.80, 0.76), (0.32, 0.33, 0.36))
tex("wall", plaster, (0.90, 0.88, 0.82))
tex("ceiling", ceiling)
tex("wood", wood, (0.50, 0.36, 0.22), (0.36, 0.25, 0.15))
tex("steel", metal, (0.70, 0.71, 0.73))
tex("laminate", laminate, (0.84, 0.83, 0.80))
tex("goods", goods)
tex("produce", produce)
tex("crate", crate_wood)
tex("fridge", fridge_glow)
tex("rubber", mat_rubber)

# ---- geometry
class Mesh:
    def __init__(s, mat): s.mat, s.p, s.n, s.uv, s.i = mat, [], [], [], []
    def quad(s, a, b, c, d, uvs=((0, 0), (1, 0), (1, 1), (0, 1))):
        a, b, c, d = map(np.array, (a, b, c, d)); n = np.cross(b - a, d - a); n = n / (np.linalg.norm(n) + 1e-12); k = len(s.p)
        for p, t in zip((a, b, c, d), uvs): s.p.append(p); s.n.append(n); s.uv.append(t)
        s.i += [k, k + 1, k + 2, k, k + 2, k + 3]
    def box(s, x0, y0, z0, x1, y1, z1, tile=1.0, faces="all"):
        # uvs in metres / tile, so textures keep their size
        P = lambda x, y, z: (x, y, z); t = tile
        f = lambda u0, v0, u1, v1: ((u0 / t, v0 / t), (u1 / t, v0 / t), (u1 / t, v1 / t), (u0 / t, v1 / t))
        if "all" in faces or "top" in faces: s.quad(P(x0, y1, z0), P(x0, y1, z1), P(x1, y1, z1), P(x1, y1, z0), f(x0, z0, x1, z1))
        if "all" in faces: s.quad(P(x0, y0, z0), P(x1, y0, z0), P(x1, y0, z1), P(x0, y0, z1), f(x0, z0, x1, z1))
        if "all" in faces or "front" in faces: s.quad(P(x0, y0, z0), P(x0, y1, z0), P(x1, y1, z0), P(x1, y0, z0), f(x0, y0, x1, y1))
        if "all" in faces: s.quad(P(x1, y0, z1), P(x1, y1, z1), P(x0, y1, z1), P(x0, y0, z1), f(x0, y0, x1, y1))
        if "all" in faces: s.quad(P(x0, y0, z1), P(x0, y1, z1), P(x0, y1, z0), P(x0, y0, z0), f(z0, y0, z1, y1))
        if "all" in faces: s.quad(P(x1, y0, z0), P(x1, y1, z0), P(x1, y1, z1), P(x1, y0, z1), f(z0, y0, z1, y1))

M = {k: Mesh(k) for k in TEX}
M["light"] = Mesh("light")
W, D, H = 6.6, 5.8, 3.0   # the room this needs
M["floor"].quad((-W / 2, 0, 0), (-W / 2, 0, D), (W / 2, 0, D), (W / 2, 0, 0), ((0, 0), (0, D), (W, D), (W, 0)))
M["wall"].quad((-W / 2, 0, D), (-W / 2, H, D), (W / 2, H, D), (W / 2, 0, D), ((0, 0), (0, H / 2), (W / 2, H / 2), (W / 2, 0)))
M["ceiling"].quad((-W / 2, H, 0), (W / 2, H, 0), (W / 2, H, D), (-W / 2, H, D), ((0, 0), (W / 2, 0), (W / 2, D / 2), (0, D / 2)))

def shelf_unit(x0, x1, z0, z1, h, face_z_front, rows=4):
    st = M["steel"]; st.box(x0, 0, z1 - 0.06, x1, h, z1)          # back panel
    st.box(x0, 0, z0, x0 + 0.04, h, z1); st.box(x1 - 0.04, 0, z0, x1, h, z1)   # sides
    for r in range(rows):
        y = 0.12 + r * (h - 0.25) / (rows - 0.4)
        st.box(x0 + 0.04, y - 0.03, z0, x1 - 0.04, y, z1 - 0.06)
        # stock: packets standing on the shelf, their fronts from the goods atlas
        x = x0 + 0.07
        while x < x1 - 0.12:
            w = 0.1 + rng.random() * 0.18; hh = 0.18 + rng.random() * 0.22; d = (z1 - z0) * 0.7
            xe = min(x1 - 0.06, x + w); i, j = rng.integers(0, 8), rng.integers(0, 4)
            u0, u1, v0, v1 = i / 8, (i + 1) / 8, j / 4, (j + 1) / 4
            g = M["goods"]; zf = z0 + 0.04
            g.quad((x, y, zf), (x, y + hh, zf), (xe, y + hh, zf), (xe, y, zf), ((u0, v1), (u0, v0), (u1, v0), (u1, v1)))
            g.quad((x, y + hh, zf), (x, y + hh, zf + d), (xe, y + hh, zf + d), (xe, y + hh, zf), ((u0, v0), (u0, v0), (u1, v0), (u1, v0)))
            g.quad((x, y, zf + d), (x, y + hh, zf + d), (x, y + hh, zf), (x, y, zf), ((u0, v1), (u0, v0), (u0, v0), (u0, v1)))
            g.quad((xe, y, zf), (xe, y + hh, zf), (xe, y + hh, zf + d), (xe, y, zf + d), ((u1, v1), (u1, v0), (u1, v0), (u1, v1)))
            x = xe + 0.015

# along the back wall: three shelf units
for k in range(3):
    x0 = -W / 2 + 0.15 + k * 2.1; shelf_unit(x0, x0 + 2.0, D - 0.55, D - 0.02, 2.1, True)
# a gondola down the middle: two faces of shelves back to back
gz = D * 0.52
shelf_unit(-1.6, 1.6, gz - 0.5, gz, 1.45, True, 3)
for r in range(3):  # the far face's stock is a mirror: done as a second unit facing back
    pass
M["steel"].box(-1.62, 0, gz - 0.02, 1.62, 1.5, gz + 0.02)
# the counter and till, by the window, on the left
cx0, cx1, cz0, cz1 = -W / 2 + 0.3, -W / 2 + 2.1, 0.9, 1.55
M["wood"].box(cx0, 0, cz0, cx1, 0.92, cz1, 1.0)
M["laminate"].box(cx0 - 0.03, 0.92, cz0 - 0.03, cx1 + 0.03, 0.96, cz1 + 0.03, 1.0)
M["rubber"].box(cx0 + 0.6, 0.96, cz0 + 0.1, cx1 - 0.1, 0.965, cz1 - 0.1)
M["steel"].box(cx0 + 0.15, 0.96, cz0 + 0.15, cx0 + 0.5, 1.1, cz1 - 0.2)          # the till
M["steel"].box(cx0 + 0.2, 1.1, cz0 + 0.25, cx0 + 0.45, 1.3, cz0 + 0.3)            # its screen
# a drinks fridge on the right wall
fx0, fx1, fz0, fz1 = W / 2 - 0.85, W / 2 - 0.05, 2.2, 3.6
M["steel"].box(fx0, 0, fz0, fx1, 2.05, fz1)
M["fridge"].quad((fx0 - 0.005, 0.15, fz0 + 0.06), (fx0 - 0.005, 1.95, fz0 + 0.06), (fx0 - 0.005, 1.95, fz1 - 0.06), (fx0 - 0.005, 0.15, fz1 - 0.06), ((0, 0), (0, 1), (1, 1), (1, 0)))
# produce crates by the door, on the right
for k in range(3):
    x0 = W / 2 - 2.6 + k * 0.62; z0 = 0.6
    M["crate"].box(x0, 0.0, z0, x0 + 0.55, 0.32, z0 + 0.42, 0.55)
    M["produce"].quad((x0 + 0.02, 0.3, z0 + 0.02), (x0 + 0.02, 0.36, z0 + 0.40), (x0 + 0.53, 0.36, z0 + 0.40), (x0 + 0.53, 0.3, z0 + 0.02), ((0, 0), (0, 0.8), (1, 0.8), (1, 0)))
# a mat inside the door
M["rubber"].box(0.4, 0.0, 0.15, 1.6, 0.01, 1.0)
# ceiling light panels
lights = []
for k in range(2):
    for j in range(2):
        x, z = -W / 4 + k * W / 2, D * 0.3 + j * D * 0.4
        M["light"].quad((x - 0.6, H - 0.02, z - 0.15), (x + 0.6, H - 0.02, z - 0.15), (x + 0.6, H - 0.02, z + 0.15), (x - 0.6, H - 0.02, z + 0.15))
        lights.append((x, H - 0.3, z))

# ---- write the .glb
bin_ = bytearray(); views = []; accessors = []
def add_view(data, target=None):
    while len(bin_) % 4: bin_.append(0)
    off = len(bin_); bin_.extend(data); v = {"buffer": 0, "byteOffset": off, "byteLength": len(data)}
    if target: v["target"] = target
    views.append(v); return len(views) - 1
def add_acc(arr, ctype, typ, target, minmax=False):
    a = np.asarray(arr); vi = add_view(a.tobytes(), target)
    acc = {"bufferView": vi, "componentType": ctype, "count": int(a.shape[0]), "type": typ}
    if minmax: acc["min"] = a.min(0).tolist(); acc["max"] = a.max(0).tolist()
    accessors.append(acc); return len(accessors) - 1

images, textures, materials, meshes, nodes = [], [], [], [], []
names = list(TEX.keys()) + ["light"]
for nm in names:
    if nm in TEX:
        img, shine = TEX[nm]; rgba = np.dstack([img, (np.clip(shine, 0, 1) * 255).astype(np.uint8)])
        buf = io.BytesIO(); Image.fromarray(rgba, "RGBA").save(buf, "PNG")
        vi = add_view(buf.getvalue()); images.append({"bufferView": vi, "mimeType": "image/png", "name": nm}); textures.append({"source": len(images) - 1})
        materials.append({"name": nm, "pbrMetallicRoughness": {"baseColorTexture": {"index": len(textures) - 1}, "metallicFactor": 0.0, "roughnessFactor": 0.7}})
    else:
        materials.append({"name": nm, "pbrMetallicRoughness": {"baseColorFactor": [1.0, 0.96, 0.88, 1.0], "metallicFactor": 0.0}, "emissiveFactor": [1.0, 0.95, 0.85]})
prims = []
for k, nm in enumerate(names):
    m = M[nm]
    if not m.i: continue
    P = np.array(m.p, np.float32); N = np.array(m.n, np.float32); UV = np.array(m.uv, np.float32); I = np.array(m.i, np.uint32)
    prims.append({"attributes": {"POSITION": add_acc(P, 5126, "VEC3", 34962, True), "NORMAL": add_acc(N, 5126, "VEC3", 34962), "TEXCOORD_0": add_acc(UV, 5126, "VEC2", 34962)},
                  "indices": add_acc(I, 5125, "SCALAR", 34963), "material": k})
meshes.append({"name": "grocer", "primitives": prims})
nodes.append({"name": "grocer", "mesh": 0})
nodes.append({"name": "fit", "translation": [0, 0, D / 2], "scale": [W, H, D]})
for (x, y, z) in lights: nodes.append({"name": "light", "translation": [x, y, z], "extras": {"colour": "1.0 0.9 0.75", "range": 6.0}})
gl = {"asset": {"version": "2.0", "generator": "fogcityfury tools/interiors/make_shop.py"}, "scene": 0, "scenes": [{"nodes": list(range(len(nodes)))}], "nodes": nodes, "meshes": meshes,
      "materials": materials, "textures": textures, "images": images, "samplers": [{}], "accessors": accessors, "bufferViews": views, "buffers": [{"byteLength": len(bin_)}]}
js = json.dumps(gl, separators=(",", ":")).encode()
while len(js) % 4: js += b" "
while len(bin_) % 4: bin_.append(0)
out = struct.pack("<III", 0x46546C67, 2, 12 + 8 + len(js) + 8 + len(bin_)) + struct.pack("<II", len(js), 0x4E4F534A) + js + struct.pack("<II", len(bin_), 0x004E4942) + bytes(bin_)
open(sys.argv[1], "wb").write(out)
ntri = sum(len(M[n].i) // 3 for n in names)
print(f"{sys.argv[1]}: {len(out)} bytes, {ntri} triangles, {len(images)} textures, {len(lights)} lights")
