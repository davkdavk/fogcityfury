# fcf_textured.py - stage 3.3 groundwork: a model with its real textures (the "High" tier) AND its baked vertex colours
# (the "Lean" tier: Xbox 360, low-end phones), in one C header. See docs/TEXTURES.md for the format and how to draw it.
#
#   pip install bpy numpy pillow
#   python3 -I tools/blender/fcf_textured.py "/path/to/Guns&Explosives" [--only rifle,sniper,grenade] [--out src/data/model_guns_tex.h]
#                                            [--size 512] [--nsize 256] [--mrsize 256] [--spec models.json] [--ns gun_models_tex]
#
# (-I: the pack's files are downloaded data; keep this script outside the pack's folder.)
# Per model: the same geometry walk as fcf_guns.py (same frame, decimation and baked colours, so the Lean data draws exactly as
# model_guns.h does), plus a UV per vertex, plus up to three textures sharing that UV layout:
#   base    DXT1  base colour (as the PNG has it: sRGB values, the same values the vertex colours are baked from)
#   normal  DXT5  tangent-space normal, "DXT5nm": x in ALPHA, y in GREEN (red and blue 0), z = sqrt(1 - x^2 - y^2).
#                 Green points the way the stored v grows (down the picture: the DirectX way); OpenGL-style maps are turned over.
#   mr      DXT1  GREEN roughness, BLUE metallic (the glTF order; red 0)
# Every texture has its whole mip chain (down to 1x1), top mip first, base64 in the header. The DXT encoder is below (numpy).
import sys, os, json, subprocess, argparse, base64, tempfile
import numpy as np
from PIL import Image
Image.MAX_IMAGE_PIXELS = 8192 * 8192
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(os.path.dirname(HERE))

# ---- the models: the guns of fcf_guns.py (same numbers) ----
GUNS = [{"name": "pistol", "fbx": "{G}/Pistol_MK/Makarov.fbx", "tex": "{G}/Pistol_MK/Makarov_Base_Color.png", "grip": [0, -0.015, -0.03], "fore": [0, -0.015, -0.03], "skip": ["Magazine"]},
        {"name": "rifle", "fbx": "{G}/AK-47/AK47.fbx", "tex": "{G}/AK-47/AK47_Base_Color.png", "grip": [0, -0.3, -0.09], "fore": [0, -0.05, -0.06]},
        {"name": "smg", "fbx": "{G}/Suomi_KP/Suomi_KP.fbx", "tex": "{G}/Suomi_KP/Suomi_KP_Base_Color.png", "grip": [0, -0.11, -0.045], "fore": [0, 0.08, -0.005], "dec": 0.4},
        {"name": "shotgun", "fbx": "{G}/Shotgun/Shotgun.fbx", "tex": "{G}/Shotgun/Shotgun_Base_Color.png", "grip": [0, -0.39, -0.05], "fore": [0, -0.1, -0.02], "scale": 0.85},
        {"name": "sniper", "fbx": "{G}/Sniper/Sniper.fbx", "tex": "{G}/Sniper/Sniper_Base_Color.png", "grip": [0, -0.33, -0.11], "fore": [0, -0.04, 0.02], "dec": 0.6},
        {"name": "grenade", "fbx": "{G}/FragGrenade/FragGrenadeModel.fbx", "tex": "{G}/FragGrenade/FragGrenade_Base_Color.png", "grip": [0, 0.004, 0.05], "fore": [0, 0.004, 0.05], "dec": 0.35}]

# ---- DXT1 / DXT5 (BC1 / BC3) ----
def to_blocks(img):
    """H x W x C -> (blocks, 16, C) float32, the picture padded to a multiple of 4 by repeating its edge; blocks row by row."""
    h, w = img.shape[:2]; ph, pw = (-h) % 4, (-w) % 4
    if ph or pw: img = np.pad(img, ((0, ph), (0, pw), (0, 0)), mode='edge')
    h, w, c = img.shape
    return img.reshape(h // 4, 4, w // 4, 4, c).transpose(0, 2, 1, 3, 4).reshape(-1, 16, c).astype(np.float32)

def q565(c):   # (N, 3) 0..255 -> 5:6:5 integers, and what those decode to
    c = np.clip(c, 0, 255); q = np.stack([np.rint(c[:, 0] * 31 / 255), np.rint(c[:, 1] * 63 / 255), np.rint(c[:, 2] * 31 / 255)], 1).astype(np.int32)
    e = np.stack([(q[:, 0] << 3) | (q[:, 0] >> 2), (q[:, 1] << 2) | (q[:, 1] >> 4), (q[:, 2] << 3) | (q[:, 2] >> 2)], 1).astype(np.float32)
    return q, e

def color_fit(P, lo, hi):
    """Endpoints (N, 3) -> c0, c1 as 16-bit values (c0 >= c1: the four-colour mode), 2-bit indices (N, 16), squared error (N,)."""
    q0, e0 = q565(hi); q1, e1 = q565(lo)
    v0 = (q0[:, 0] << 11) | (q0[:, 1] << 5) | q0[:, 2]; v1 = (q1[:, 0] << 11) | (q1[:, 1] << 5) | q1[:, 2]
    sw = v0 < v1; v0, v1 = np.where(sw, v1, v0), np.where(sw, v0, v1); e0, e1 = np.where(sw[:, None], e1, e0), np.where(sw[:, None], e0, e1)
    pal = np.stack([e0, e1, (2 * e0 + e1) / 3, (e0 + 2 * e1) / 3], 1)                      # (N, 4, 3)
    d = ((P[:, :, None, :] - pal[:, None, :, :]) ** 2).sum(3); idx = d.argmin(2); err = d.min(2).sum(1)
    idx[v0 == v1] = 0                                                                      # (one colour: index 0 only; 3 would be black)
    return v0, v1, idx, err

def dxt1_color(P):
    """(N, 16, 3) -> (N, 8) bytes and the squared error. Endpoints along the block's main axis, then one least-squares pass."""
    mean = P.mean(1); d = P - mean[:, None, :]
    cov = np.einsum('nki,nkj->nij', d, d); ax = P.max(1) - P.min(1)
    for _ in range(6): ax = np.einsum('nij,nj->ni', cov, ax); ax /= np.maximum(np.linalg.norm(ax, axis=1, keepdims=True), 1e-9)
    t = np.einsum('nki,ni->nk', d, ax); lo = mean + ax * t.min(1)[:, None]; hi = mean + ax * t.max(1)[:, None]
    v0, v1, idx, err = color_fit(P, lo, hi)
    # least squares: with the indices fixed, the endpoints that fit best
    W = np.array([1, 0, 2 / 3, 1 / 3], np.float32); a = W[idx]; b = 1 - a
    aa = (a * a).sum(1); bb = (b * b).sum(1); ab = (a * b).sum(1); det = aa * bb - ab * ab; ok = det > 1e-4
    aP = np.einsum('nk,nki->ni', a, P); bP = np.einsum('nk,nki->ni', b, P); dets = np.where(ok, det, 1)[:, None]
    n0 = (bb[:, None] * aP - ab[:, None] * bP) / dets; n1 = (aa[:, None] * bP - ab[:, None] * aP) / dets
    w0, w1, widx, werr = color_fit(P, n1, n0); use = ok & (werr < err)
    v0 = np.where(use, w0, v0); v1 = np.where(use, w1, v1); idx = np.where(use[:, None], widx, idx); err = np.where(use, werr, err)
    bits = (idx.astype(np.uint32) << (2 * np.arange(16, dtype=np.uint32))[None, :]).sum(1).astype(np.uint32)
    out = np.zeros(len(P), dtype=[('c0', '<u2'), ('c1', '<u2'), ('i', '<u4')]); out['c0'] = v0; out['c1'] = v1; out['i'] = bits
    return out.view(np.uint8).reshape(-1, 8), err

def dxt5_alpha(A):
    """(N, 16) -> (N, 8) bytes and the squared error: the eight-value mode (a0 > a1), 3-bit indices."""
    a0 = np.rint(A.max(1)); a1 = np.rint(A.min(1)); k = np.arange(1, 7, dtype=np.float32)
    pal = np.concatenate([a0[:, None], a1[:, None], ((7 - k)[None, :] * a0[:, None] + k[None, :] * a1[:, None]) / 7], 1)   # (N, 8)
    d = (A[:, :, None] - pal[:, None, :]) ** 2; idx = d.argmin(2).astype(np.uint64); err = d.min(2).sum(1); idx[a0 == a1] = 0
    bits = (idx << (3 * np.arange(16, dtype=np.uint64))[None, :]).sum(1).astype(np.uint64)
    out = np.zeros((len(A), 8), np.uint8); out[:, 0] = a0; out[:, 1] = a1
    for i in range(6): out[:, 2 + i] = (bits >> np.uint64(8 * i)) & np.uint64(255)
    return out, err

def enc_dxt1(img):
    b, err = dxt1_color(to_blocks(img[:, :, :3])); return b.tobytes(), float(err.sum())
def enc_dxt5(img):
    B = to_blocks(img); a, ea = dxt5_alpha(B[:, :, 3]); c, ec = dxt1_color(B[:, :, :3])
    return np.concatenate([a, c], 1).tobytes(), float(ea.sum() + ec.sum())

def halve(f):   # (the next mip: a 2x2 box)
    h, w = f.shape[:2]
    if h == 1 and w == 1: return None
    if h > 1 and w > 1: return (f[0::2, 0::2] + f[1::2, 0::2] + f[0::2, 1::2] + f[1::2, 1::2]) / 4
    return (f[0::2] + f[1::2]) / 2 if h > 1 else (f[:, 0::2] + f[:, 1::2]) / 2

def chain(top, fmt, fix=None, chans=3):
    """float top mip (H, W, C, 0..255) -> every mip's blocks joined, the mip count, and the top mip's PSNR over chans channels."""
    data = b''; n = 0; f = top; psnr = 0
    while f is not None:
        if fix: f = fix(f)
        img = np.clip(np.rint(f), 0, 255).astype(np.uint8); b, err = (enc_dxt1 if fmt == 1 else enc_dxt5)(img)
        if n == 0: mse = err / (img.shape[0] * img.shape[1] * chans); psnr = 99.0 if mse <= 0 else 10 * np.log10(255 * 255 / mse)
        data += b; n += 1; f = halve(f)
    return data, n, psnr

# ---- the source pictures ----
def load(path, mode, size):
    if not path or not os.path.isfile(path) or os.path.getsize(path) == 0: return None
    try: im = Image.open(path); im.load()
    except Exception as e: print('  (cannot read', os.path.basename(path) + ':', e, ')'); return None
    if im.mode.startswith('I'): a = np.asarray(im, dtype=np.float32); im = Image.fromarray(np.clip(a / 257.0, 0, 255).astype(np.uint8), 'L')   # (16-bit grey)
    im = im.convert(mode)
    if im.size != (size, size): im = im.resize((size, size), Image.LANCZOS if max(im.size) > size else Image.BICUBIC)
    return np.asarray(im, dtype=np.float32)

def find_maps(m):
    """The maps beside the base colour: <stem>_Normal_DirectX / _Normal_OpenGL / _Normal, _Metallic, _Roughness, _Height (.png)."""
    stem = m['tex'][:-len('_Base_Color.png')] if m['tex'].endswith('_Base_Color.png') else os.path.splitext(m['tex'])[0]
    def have(s): p = stem + s + '.png'; return p if os.path.isfile(p) and os.path.getsize(p) > 0 else None
    for suf, dx in (('_Normal_DirectX', True), ('_Normal_OpenGL', False), ('_Normal', None)):
        if 'normal' not in m and have(suf): m['normal'] = have(suf); m.setdefault('normal_dx', dx)
    for key, suf in (('metal', '_Metallic'), ('rough', '_Roughness'), ('height', '_Height')):
        if key not in m and have(suf): m[key] = have(suf)

def normal_is_dx(nrm, height):
    """Which way does green point? From the height map: a normal leans away from rising height. Returns True (down the
    picture: DirectX), False (up: OpenGL) or None (cannot tell), and the two correlations (x: should be negative)."""
    if height is None: return None, 0, 0
    gy, gx = np.gradient(height); m = (np.abs(gx) + np.abs(gy)) > 0.5
    if m.sum() < 500: return None, 0, 0
    cx = float(np.corrcoef(nrm[:, :, 0][m] - 127.5, gx[m])[0, 1]); cy = float(np.corrcoef(nrm[:, :, 1][m] - 127.5, gy[m])[0, 1])
    return (None if abs(cy) < 0.1 else cy < 0), cx, cy

def textures(m, S, NS, MS):
    out = {}; find_maps(m)
    base = load(m['tex'], 'RGB', S)
    d, n, ps = chain(base, 1); out['base'] = dict(w=S, h=S, mips=n, fmt=1, data=d, psnr=ps)
    nrm = load(m.get('normal'), 'RGB', NS)
    if nrm is not None:
        det, cx, cy = normal_is_dx(nrm, None if 'height' not in m else (lambda h: None if h is None else h[:, :, 0])(load(m['height'], 'RGB', NS)))
        dx = m.get('normal_dx'); how = 'by its name' if dx is not None else 'by its height map'
        if dx is None: dx = det
        elif det is not None and det != dx: print('  WARNING: the name says %s but the height map says %s (x %.2f, y %.2f): going by the name' % ('DirectX' if dx else 'OpenGL', 'DirectX' if det else 'OpenGL', cx, cy))
        if dx is None: dx = False; how = 'ASSUMED (no height map to tell by)'
        print('  normal map: %s, %s (against height: x %.2f, y %.2f)' % ('DirectX (green down)' if dx else 'OpenGL (green up): turned over', how, cx, cy))
        v = nrm / 127.5 - 1.0
        if not dx: v[:, :, 1] = -v[:, :, 1]
        def unit(f): l = np.maximum(np.linalg.norm(f, axis=2, keepdims=True), 1e-6); return f / l
        def pack(f): u = unit(f); o = np.zeros(f.shape[:2] + (4,), np.float32); o[:, :, 1] = u[:, :, 1] * 127.5 + 127.5; o[:, :, 3] = u[:, :, 0] * 127.5 + 127.5; return o
        # (the mips average the unit vectors, each then made unit again and packed x -> alpha, y -> green)
        data = b''; n = 0; f = unit(v); ps = 0
        while f is not None:
            img = np.clip(np.rint(pack(f)), 0, 255).astype(np.uint8); b, err = enc_dxt5(img)
            if n == 0: mse = err / (NS * NS * 2); ps = 99.0 if mse <= 0 else 10 * np.log10(255 * 255 / mse)
            data += b; n += 1; f = halve(f)
        out['normal'] = dict(w=NS, h=NS, mips=n, fmt=5, data=data, psnr=ps)
    rough = load(m.get('rough'), 'L', MS); metal = load(m.get('metal'), 'L', MS)
    if rough is not None or metal is not None:
        mr = np.zeros((MS, MS, 3), np.float32); mr[:, :, 1] = 255 if rough is None else rough; mr[:, :, 2] = 0 if metal is None else metal
        d, n, ps = chain(mr, 1, chans=2); out['mr'] = dict(w=MS, h=MS, mips=n, fmt=1, data=d, psnr=ps)
    return out

# ---- the header ----
TYPES = r'''#ifndef FCF_TEXMODEL_TYPES
#define FCF_TEXMODEL_TYPES
namespace texmodel {
enum { DXT1 = 1, DXT5 = 5 };
// One texture: every mip, top first, as DXT blocks (4x4 texels: 8 bytes DXT1, 16 bytes DXT5; a mip smaller than 4 is one
// padded block), the lot in base64. w == 0: the model has no such map (or the build is FCF_TEX_LEAN).
struct Tex { int w, h, mips, fmt, bytes; const char* b64; };
// p: nv*3 /4000 m. n: nv*3 /127. c: nv*3 /255 (the base colour baked in: the Lean tier). uv: nv*2 /65535, v = 0 at the
// picture's TOP row (give the rows to the graphics card in the order stored). idx: ni indices, counter-clockwise triangles.
struct Model { const char* name; int nv, ni; const short* p; const signed char* n; const unsigned char* c; const unsigned short* uv; const unsigned short* idx;
               float fx, fy, fz, muzzle; Tex base, normal, mr; };
static inline int mipDim(int d, int m) { d >>= m; return d < 1 ? 1 : d; }
static inline int mipBytes(const Tex& t, int m) { return ((mipDim(t.w, m) + 3) / 4) * ((mipDim(t.h, m) + 3) / 4) * (t.fmt == DXT5 ? 16 : 8); }
static inline int mipOffset(const Tex& t, int m) { int o = 0; for (int i = 0; i < m; i++) o += mipBytes(t, i); return o; }
// base64 -> bytes (out holds t.bytes); returns how many were written
static inline int unpack(const Tex& t, unsigned char* out) {
    int n = 0, acc = 0, bits = 0;
    for (const char* s = t.b64; s && *s && n < t.bytes; s++) {
        int c = *s, v = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '+' ? 62 : c == '/' ? 63 : -1;
        if (v < 0) continue;
        acc = (acc << 6) | v; bits += 6; if (bits >= 8) { bits -= 8; out[n++] = (unsigned char)((acc >> bits) & 255); }
    }
    return n;
}
}  // namespace texmodel
#endif
'''
def arr(name, typ, vals, per=24):
    s = 'static const %s %s[] = {\n' % (typ, name)
    for i in range(0, len(vals), per): s += ','.join(str(v) for v in vals[i:i + per]) + ',\n'
    return s + '};\n'
def b64(name, data, per=160):
    t = base64.b64encode(data).decode(); s = 'static const char %s[] =\n' % name
    for i in range(0, len(t), per): s += '    "' + t[i:i + per] + '"\n'
    return s + ';\n'

def main():
    ap = argparse.ArgumentParser(); ap.add_argument('pack'); ap.add_argument('--only', default=''); ap.add_argument('--out', default=os.path.join(ROOT, 'src', 'data', 'model_guns_tex.h'))
    ap.add_argument('--size', type=int, default=512); ap.add_argument('--nsize', type=int, default=256); ap.add_argument('--mrsize', type=int, default=256)
    ap.add_argument('--spec', default=''); ap.add_argument('--ns', default='gun_models_tex'); ap.add_argument('--geo', default='', help='reuse the Blender step\'s json (a rerun with other sizes)')
    A = ap.parse_args()
    for s in (A.size, A.nsize, A.mrsize):
        if s < 4 or s & (s - 1): sys.exit('sizes must be powers of two, 4 or more')
    models = json.load(open(A.spec)) if A.spec else GUNS
    for m in models:
        for k in ('fbx', 'tex', 'normal', 'metal', 'rough', 'height'):
            if k in m: m[k] = m[k].replace('{G}', A.pack)
    if A.only: models = [m for m in models if m['name'] in A.only.split(',')]
    geo = A.geo
    if not geo:
        geo = os.path.join(tempfile.mkdtemp(prefix='fcf_textured_'), 'geo.json')
        subprocess.check_call([sys.executable, '-I', os.path.join(HERE, 'fcf_textured_blender.py'), '--', json.dumps(models), geo])
    d = json.load(open(geo))
    h = '// %s - generated by tools/blender/fcf_textured.py (stage 3.3; docs/TEXTURES.md) from the "Free CC0 Guns &\n' % os.path.basename(A.out)
    h += '// Explosives Pack" (3dmodelscc0.itch.io, CC0). Do not edit. Each model twice over: its baked vertex colours (Lean) and its\n'
    h += '// UVs with DXT textures (High): base colour DXT1; normal DXT5 (x in alpha, y in green, y down the picture); mr DXT1 (green\n'
    h += '// roughness, blue metallic). Define FCF_TEX_LEAN before including to leave the textures out (the geometry stays).\n#pragma once\n' + TYPES
    h += 'namespace %s {\nusing texmodel::Tex; using texmodel::Model;\n' % A.ns
    report = []
    for m in models:
        nm = m['name']; g = d[nm]; V = []; I = []; seen = {}
        for t in g['tris']:
            for p, n, c, uv in t:
                key = (tuple(round(x * 4000) for x in p), tuple(max(-127, min(127, round(x * 127))) for x in n), tuple(max(0, min(255, round(x * 255))) for x in c),
                       tuple(max(0, min(65535, round(x * 65535))) for x in uv))
                if key not in seen: seen[key] = len(V); V.append(key)
                I.append(seen[key])
        if len(V) > 65535: sys.exit(nm + ': more than 65535 vertices (16-bit indices)')
        if any(abs(x) > 32767 for v in V for x in v[0]): sys.exit(nm + ': a position does not fit 16 bits at 1/4000 m')
        if any(x < -0.001 or x > 1.001 for t in g['tris'] for c in t for x in c[3]): print('  WARNING', nm, 'has UVs outside 0..1: clamped (a tiling texture needs another format)')
        geo_s = arr(nm + '_p', 'short', [x for v in V for x in v[0]]) + arr(nm + '_n', 'signed char', [x for v in V for x in v[1]]) + arr(nm + '_c', 'unsigned char', [x for v in V for x in v[2]])
        geo_s += arr(nm + '_uv', 'unsigned short', [x for v in V for x in v[3]], 16) + arr(nm + '_i', 'unsigned short', I)
        print(nm, 'verts', len(V), 'idx', len(I)); T = textures(m, A.size, A.nsize, A.mrsize)
        tex_s = ''; inits = []; lean = []; row = [nm, len(V), len(I), len(geo_s)]
        for k in ('base', 'normal', 'mr'):
            if k in T:
                t = T[k]; tex_s += b64('%s_%s_b' % (nm, k), t['data']); inits.append('{ %d, %d, %d, %d, %d, %s_%s_b }' % (t['w'], t['h'], t['mips'], t['fmt'], len(t['data']), nm, k))
                row.append('%s %dx%d DXT%d %d mips %d bytes %.1f dB' % (k, t['w'], t['h'], t['fmt'], t['mips'], len(t['data']), t['psnr']))
            else: inits.append('{ 0, 0, 0, 0, 0, 0 }'); row.append(k + ' none')
        h += geo_s + '#ifndef FCF_TEX_LEAN\n' + tex_s + '#define FCF_TEX_%s %s\n#else\n#define FCF_TEX_%s { 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0 }\n#endif\n' % (nm, ', '.join(inits), nm)
        h += 'static const Model %s = { "%s", %d, %d, %s_p, %s_n, %s_c, %s_uv, %s_i, %.4ff, %.4ff, %.4ff, %.4ff, FCF_TEX_%s };\n#undef FCF_TEX_%s\n' % (nm, nm, len(V), len(I), nm, nm, nm, nm, nm, g['fore'][0], g['fore'][1], g['fore'][2], g['muzzle'], nm, nm)
        row.append(len(tex_s)); report.append(row)
    h += 'static const Model* const all[] = { %s };\nstatic const int count = %d;\n}  // namespace %s\n' % (', '.join('&' + m['name'] for m in models), len(models), A.ns)
    open(A.out, 'w').write(h)
    print('\n%-8s %6s %6s %10s %10s' % ('model', 'verts', 'idx', 'geo chars', 'tex chars'))
    for r in report:
        print('%-8s %6d %6d %10d %10d' % (r[0], r[1], r[2], r[3], r[-1]))
        for t in r[4:-1]: print('         ' + t)
    print('header', A.out, len(h), 'bytes')

if __name__ == '__main__': main()
