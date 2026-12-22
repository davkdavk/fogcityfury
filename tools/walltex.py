#!/usr/bin/env python3
# walltex.py - 5.5.1 photo materials for the buildings' walls (the user: "What can we do with building textures"): turns
# CC0 PBR material folders (ambientCG, Poly Haven: whatever their files are called) into src/data/walltex_data.h, compiled
# into the game (the releases are single files: nothing is read from disk).
#
#   python3 tools/walltex.py brick=/path/Bricks074 concrete=/path/concrete_layers board+=/path/wood_2.0m [...]
#
# 5.5.2 a kind given twice: the second is its alternate (the game picks one of the two building by building).
# kind+=folder: laid over the drawn pattern (its relief kept: steel's ribs, weatherboard's laps), for a scan of the
# surface alone (rusty sheet, peeling paint) with none of its own.
#
# Each material: colour (with its ambient occlusion multiplied in) and height, then normal (x, y) and roughness, at
# 1024 x 1024, stored as JPEGs (quality 90; the game decodes them with stb_image when it starts) with the size of one
# tile in metres (from the source's own size where it says, else measured from its brick courses, else 1 m).
# The kinds the world shader asks for (shaders.h, a wall on HIGH): brick, stone, concrete, steel, board, plaster, iron.
# Needs Pillow and numpy; an EXR map (Poly Haven) is read through Blender (pip install bpy).
import sys, os, re, glob, io, json
import numpy as np
from PIL import Image

KINDS = ['brick', 'stone', 'concrete', 'steel', 'board', 'plaster', 'iron']
N = 1024
REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
WORDS = {'color': ['_color', '_diff', 'albedo', 'basecolor', 'base_color', '_col'], 'normal': ['normalgl', 'nor_gl', 'normal_gl', 'normal'],
         'rough': ['roughness', '_rough'], 'ao': ['ambientocclusion', '_ao'], 'height': ['displacement', '_disp', 'height']}

def find(folder, what):
    fs = [f for f in glob.glob(os.path.join(folder, '**', '*'), recursive=True) if os.path.splitext(f)[1].lower() in ('.png', '.jpg', '.jpeg', '.exr', '.tif', '.tiff')]
    for w in WORDS[what]:
        hit = [f for f in fs if w in os.path.basename(f).lower() and not ('normaldx' in f.lower() or 'nor_dx' in f.lower())]
        if hit: return sorted(hit, key=lambda f: (os.path.splitext(f)[1].lower() == '.exr', -os.path.getsize(f)))[0]
    return None

def load(path, chans):   # -> float32 HxWxchans in 0..1, at N x N
    if path.lower().endswith('.exr'):
        import bpy
        im = bpy.data.images.load(path); w, h = im.size; a = np.array(im.pixels[:], dtype=np.float32).reshape(h, w, 4)[::-1]
        a = a[:, :, :chans] if chans > 1 else a[:, :, :1]
        if chans == 1: a = a[:, :, 0]
        out = np.stack([np.array(Image.fromarray(a[:, :, c] if chans > 1 else a, mode='F').resize((N, N), Image.LANCZOS)) for c in range(chans)], -1) if chans > 1 else np.array(Image.fromarray(a, mode='F').resize((N, N), Image.LANCZOS))
        return np.clip(out, 0, 1)
    im = Image.open(path)
    if im.mode in ('I;16', 'I', 'I;16B'):
        a = np.array(im, dtype=np.float32); a = a / (65535.0 if a.max() > 255 else 255.0)
        return np.clip(np.array(Image.fromarray(a, mode='F').resize((N, N), Image.LANCZOS)), 0, 1)
    im = im.convert('RGB' if chans == 3 else 'L').resize((N, N), Image.LANCZOS)
    return np.array(im, dtype=np.float32) / 255.0

def courses(height):   # brick courses down one tile: the strongest period in the rows' mean height
    p = height.mean(axis=1) - height.mean(); f = np.abs(np.fft.rfft(p)); f[:4] = 0
    return int(np.argmax(f[:200]))

def material(kind, folder, over=False):
    c, nm, r, ao, h = (find(folder, k) for k in ('color', 'normal', 'rough', 'ao', 'height'))
    if not c: raise SystemExit('walltex: no colour map in ' + folder)
    col = load(c, 3); hgt = load(h, 1) if h else col.mean(axis=2)
    occ = load(ao, 1) if ao else np.ones((N, N), np.float32)
    rough = load(r, 1) if r else np.full((N, N), 0.8, np.float32)
    if nm: nrm = load(nm, 3)
    else:   # (no normal map: from the height's slope)
        gy, gx = np.gradient(hgt * 6.0); n = np.stack([-gx, gy, np.ones_like(gx)], -1); n /= np.linalg.norm(n, axis=2, keepdims=True); nrm = n * 0.5 + 0.5
    hgt = (hgt - hgt.min()) / max(1e-6, hgt.max() - hgt.min())
    # the tile's size in metres: a size in the folder's names (Poly Haven's pages say it; we pass it as name=1.5m), else
    # brick courses at 7.5 cm each, else 1 m
    size = 1.0; m = re.search(r'([0-9.]+)m$', os.path.basename(folder.rstrip('/')))
    if m: size = float(m.group(1))
    elif kind == 'brick': k = courses(hgt); size = round(k * 0.075 * 1.6, 2) if 6 <= k <= 60 else 1.0   # (over life size, as the drawn ones were (10.5 cm courses): to read from the road)
    a = col * (0.6 + 0.4 * occ[:, :, None])   # (some of the occlusion: the game lights the rest)
    # 5.5.2 most of its largest shading out (a grime band along a trim sheet, a stain the size of the tile): repeated every
    # tile it reads as stripes and shows the tiling; the building's colour and the shader vary the wall at that size
    fy, fx = np.meshgrid(np.fft.fftfreq(N), np.fft.fftfreq(N), indexing='ij'); k = np.exp(-2 * (np.pi * N / 10) ** 2 * (fx * fx + fy * fy))   # (a blur a tenth of the tile wide, wrapping as the tile does)
    lo = np.stack([np.real(np.fft.ifft2(np.fft.fft2(a[:, :, ch]) * k)) for ch in range(3)], -1)
    a = a / np.maximum(lo, 1e-3) * (lo.reshape(-1, 3).mean(axis=0) * 0.4 + lo * 0.6)
    a = a / a.reshape(-1, 3).mean(axis=0); a = np.clip((1 + (a - 1) * 1.7) * 0.5, 0, 1)   # (its detail only: each channel's mean to 0.5, its contrast 1.7 times, so it reads from the road; the building's own colour comes through, as the drawn walls let it)
    if over:   # (a bare surface over the drawn pattern: its colour mostly out, its light and dark kept; rust on a blue shed read as purple speckle)
        lum = a.mean(axis=2, keepdims=True); a = lum + (a - lum) * 0.1; a = 0.5 + (a - 0.5) * 0.5   # (and half as strong: on every house the peeling paint was all you saw, not the boards)
    rgba = np.dstack([a, hgt[:, :, None]]); data = np.dstack([nrm[:, :, 0:1], nrm[:, :, 1:2], rough[:, :, None], occ[:, :, None]])
    def jpg(arr, mode):
        b = io.BytesIO(); Image.fromarray((np.clip(arr, 0, 1) * 255 + 0.5).astype(np.uint8), mode).save(b, 'JPEG', quality=90, subsampling=0); return b.getvalue()
    d = os.path.dirname(c); src = os.path.basename(os.path.dirname(d) if os.path.basename(d) == 'textures' else d)
    out = {'kind': kind, 'size': size, 'over': over, 'src': src,
           'col': jpg(a, 'RGB'), 'hgt': jpg(hgt, 'L'), 'nrm': jpg(np.dstack([nrm[:, :, 0], nrm[:, :, 1], rough]), 'RGB')}
    print('walltex: %s%s from %s: tile %.2f m, %d KB' % (kind, ' (over the pattern)' if over else '', folder, size, (len(out['col']) + len(out['hgt']) + len(out['nrm'])) // 1024))
    Image.fromarray((a * 255).astype(np.uint8)).resize((256, 256)).save('/tmp/walltex_%s_%s.png' % (kind, src))
    return out

def main():
    mats = []
    for arg in sys.argv[1:]:
        kind, folder = arg.split('=', 1); over = kind.endswith('+'); kind = kind.rstrip('+')
        if kind not in KINDS: raise SystemExit('walltex: kinds are ' + ', '.join(KINDS))
        mats.append(material(kind, folder, over))
    def arr(name, b): return 'static const unsigned char %s[] = {%s};\n' % (name, ','.join(str(x) for x in b))
    with open(os.path.join(REPO, 'src', 'data', 'walltex_data.h'), 'w') as f:
        f.write('// walltex_data.h - written by tools/walltex.py from CC0 material photographs; do not edit (run the tool again).\n'
                '// Each: colour (ambient occlusion in) and height, then normal x, y and roughness, 1024 x 1024 JPEGs; the tile in metres.\n#pragma once\nnamespace walltex_data {\n')
        for i, m in enumerate(mats):
            f.write('// %s: %s, CC0 (%.2f m a tile)\n' % (m['kind'], m['src'], m['size']))
            f.write(arr('COL%d' % i, m['col'])); f.write(arr('HGT%d' % i, m['hgt'])); f.write(arr('NRM%d' % i, m['nrm']))
        f.write('struct Mat { const char* kind; float size; int over; const unsigned char *col, *hgt, *nrm; int colN, hgtN, nrmN; };\n')
        f.write('static const Mat MATS[] = {\n')
        for i, m in enumerate(mats):
            f.write('    { "%s", %.3ff, %d, COL%d, HGT%d, NRM%d, (int)sizeof COL%d, (int)sizeof HGT%d, (int)sizeof NRM%d },\n' % (m['kind'], m['size'], int(m['over']), i, i, i, i, i, i))
        f.write('};\nstatic const int NMAT = %d;\n}   // namespace walltex_data\n' % len(mats))
    print('walltex: %d materials -> src/data/walltex_data.h (%d KB)' % (len(mats), os.path.getsize(os.path.join(REPO, 'src', 'data', 'walltex_data.h')) // 1024))

if __name__ == '__main__': main()
