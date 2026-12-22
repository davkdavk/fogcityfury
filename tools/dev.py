#!/usr/bin/env python3
"""6.0 A quicker build for working on the game here: `make dev` (python3 tools/dev.py [--O 0|1|2] [--vk] [--edit] [-o OUT]).

The game is one program file, and 69 MB of it is pictures, models, sounds and maps typed out as numbers (src/data/). This
compiles those once, on their own, and keeps them (build/dev/, by a hash of their text); the game is then compiled with
the big arrays only declared, and linked to them. The sources aren't changed and every other build works as ever:
src/ is mirrored as links, with src/data/ swapped for declarations. The program made is the same but for the build."""
import argparse, glob, hashlib, os, re, shutil, subprocess, sys, time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); os.chdir(ROOT)
ap = argparse.ArgumentParser(); ap.add_argument('--O', default='1'); ap.add_argument('--vk', action='store_true'); ap.add_argument('--edit', action='store_true')
ap.add_argument('-o', default='fogcityfury-dev'); a = ap.parse_args()
CXX = os.environ.get('CXX', 'g++'); sdl = lambda w: subprocess.check_output(['pkg-config', w, 'sdl2'], text=True).split()
B = 'build/dev'; os.makedirs(B, exist_ok=True); t0 = time.time()

# an array of numbers, or of text, big enough to matter
NUM = re.compile(r'static const ((?:unsigned |signed )?(?:char|short|int|float|uint8_t|uint16_t|uint32_t|unsigned))\s+(\w+)\[(\w*)\]((?:\[\d+\])?)\s*=\s*\{([-+\d.,\sxXa-fA-FuUeE]{4000,})\};')
TXT = re.compile(r'static const char (\w+)\[\]\s*=\s*((?:"[A-Za-z0-9+/=]*"\s*){20,});')

def split(name):
    """a data header as (declarations, what defines them), or None when it has nothing big"""
    s = open('src/data/' + name).read(); out, defs = [], []; at = 0; n = 0
    marks = sorted([m for m in NUM.finditer(s)] + [m for m in TXT.finditer(s)], key=lambda m: m.start())
    if not marks: return None
    for m in marks:
        out.append(s[at:m.start()]); at = m.end(); before = s[:m.start()]
        opened = before.rfind('\nnamespace '); ns = re.match(r'\nnamespace (\w+) \{', before[opened:]) if opened >= 0 else None   # (each data header has one namespace at most, closed by a line of its own)
        if ns and re.search(r'^\}(?!;)', before[opened + 1:], re.M): ns = None
        if m.re is NUM:
            t, v, dim, more, body = m.groups(); body = body.strip().rstrip(',')
            if more or (dim and not dim.isdigit()): out.append(m[0]); continue   # (two dimensions, or a named size: left where it is)
            count = body.count(',') + 1; decl = 'extern const %s %s[%s];' % (t, v, dim or count); de = 'extern const %s %s[%s] = {%s};' % (t, v, dim or count, body)
        else:
            v = m[1]; ln = sum(len(x) for x in re.findall(r'"([^"]*)"', m[2])) + 1; decl = 'extern const char %s[%d];' % (v, ln); de = 'extern const char %s[%d] = %s;' % (v, ln, m[2])
        out.append(decl); defs.append(('namespace %s { %s }' % (ns[1], de)) if ns else de); n += 1
    out.append(s[at:]); return ''.join(out), '#include <cstdint>\n' + '\n'.join(defs) + '\n', n

# the mirror of src/: links to every file, but for src/data
M = B + '/tree/src'; shutil.rmtree(B + '/tree', ignore_errors=True); os.makedirs(M); os.symlink(ROOT + '/third_party', B + '/tree/third_party')
for d, ds, fs in os.walk('src'):
    r = os.path.relpath(d, 'src'); os.makedirs(os.path.join(M, r), exist_ok=True)
    if r.split('/')[0] == 'data': continue
    for f in fs: os.symlink(os.path.join(ROOT, d, f), os.path.join(M, r, f))
objs, made, run = [], 0, []
os.makedirs(B + '/data', exist_ok=True)
for f in sorted(os.listdir('src/data')):
    key = B + '/data/%s-%s' % (f.replace('.', '_'), hashlib.sha1(open('src/data/' + f, 'rb').read() + open(__file__, 'rb').read()).hexdigest()[:12])
    if not os.path.exists(key + '.h'):
        r = split(f)
        if r: open(key + '.cpp', 'w').write(r[1])
        open(key + '.h', 'w').write(r[0] if r else open('src/data/' + f).read())
    os.symlink(os.path.join(ROOT, key + '.h'), os.path.join(M, 'data', f))
    if os.path.exists(key + '.cpp') and not (f.startswith('vk_shaders') and not a.vk):
        if not os.path.exists(key + '.o'): run.append((key, subprocess.Popen([CXX, '-std=c++17', '-O0', '-c', '-o', key + '.o', key + '.cpp']))); made += 1
        objs.append(key + '.o')
    if len(run) >= (os.cpu_count() or 1):
        k, p = run.pop(0)
        if p.wait(): sys.exit(k + ': would not compile')
for k, p in run:
    if p.wait(): sys.exit(k + ': would not compile')
t1 = time.time()
defs = ['-DFCF_GFX_VK', '-DFCF_RT'] if a.vk else (['-DFCF_RT'] if os.path.exists('/usr/include/vulkan/vulkan_core.h') else []); defs += ['-DFCF_EVEDIT_APP'] if a.edit else []
cmd = [CXX, '-O' + a.O, '-std=c++17', '-Wall', '-Wno-unused-function', '-Wno-misleading-indentation'] + defs + sdl('--cflags') + ['-c', '-o', B + '/game.o', M + '/game.cpp']
if subprocess.call(cmd): sys.exit(1)
if subprocess.call([CXX, '-o', a.o, B + '/game.o'] + objs + sdl('--libs') + ([] if a.vk else ['-lGL']) + ['-lm']): sys.exit(1)
print('%s: data %.0f s (%d compiled), the game %.0f s' % (a.o, t1 - t0, made, time.time() - t1))
