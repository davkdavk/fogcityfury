#!/usr/bin/env python3
"""palette_measure.py - what more bones would cost the 360's world vertex shader (roadmap 3.7; docs/ANIMATION.md).

Takes the 360's WORLD_VS as the build makes it (xenon/transform.py, the 'misc' program), swaps its skinning for each
of the ways below, and puts each through glslang and xsdk's real xsc, as xenon/build_shaders.sh does. Prints the
registers (of 64) and float constants (of 256) each needs, its texture fetches, and its length. Changes nothing in the
repository: everything goes to a temporary directory.

    python3 tools/anim/palette_measure.py            (xsdk: $XSDK, else /tmp/xsdk_dl/xsdk, else ~/xsdk)
"""
import re, subprocess, sys, os, tempfile
REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
XSDK = next((p for p in (os.environ.get('XSDK'), '/tmp/xsdk_dl/xsdk', os.path.expanduser('~/xsdk')) if p and os.path.isdir(os.path.join(p, 'xenos-toolchain'))), None)
if not XSDK: sys.exit('no xsdk here (bash xenon/get_xsdk.sh): nothing was measured')
XSC = os.path.join(XSDK, 'xenos-toolchain'); OUT = tempfile.mkdtemp(prefix='fcf_palette_')
subprocess.run([sys.executable, os.path.join(REPO, 'xenon', 'transform.py'), os.path.join(OUT, 'gen')], check=True, capture_output=True, cwd=os.path.join(REPO, 'xenon'))
BASE = open(os.path.join(OUT, 'gen', 'misc.vert')).read()
i0 = BASE.index('float uSkin;'); i1 = BASE.index('};', i0)
m0 = BASE.index('  if(uSkin > 0.5){'); m1 = BASE.index('  vec4 w = uModel*vec4(sP,1.0);')
def build(unis, body, extra=''):
    s = BASE[:i0] + 'float uSkin;\n' + unis + BASE[i1:m0] + body + BASE[m1:]
    return s.replace('layout(location=0) in vec3 aP;', extra + 'layout(location=0) in vec3 aP;', 1)
UNPACK10 = 'float q = floor(aM + 0.00001), w = (aM - q)/0.9, b1 = floor(q/128.0), r = q - b1*128.0, b0 = floor(r/8.0); sM = r - b0*8.0;\n'
UNPACK32 = 'float q = floor(aM + 0.00001), w = (aM - q)/0.9, b1 = floor(q/256.0), r = q - b1*256.0, b0 = floor(r/8.0); sM = r - b0*8.0;\n'
K = '    k = (1.0 - w)*(1.0 - step(0.5, abs(b0 - %d.0))) + w*(1.0 - step(0.5, abs(b1 - %d.0)));'
APPLY3 = '    vec4 p4 = vec4(aP, 1.0); sP = vec3(dot(r0, p4), dot(r1, p4), dot(r2, p4)); sN = vec3(dot(r0.xyz, aN), dot(r1.xyz, aN), dot(r2.xyz, aN));\n  }\n'
ROT = 'vec3 qrot(vec4 q, vec3 v){ return v + 2.0*cross(q.xyz, cross(q.xyz, v) + q.w*v); }\n'
def rows(n, unpack):
    u = ''.join('vec4 uB%d;\n' % i for i in range(3*n))
    b = '  if(uSkin > 0.5){\n    ' + unpack + '    vec4 r0 = vec4(0.0), r1 = vec4(0.0), r2 = vec4(0.0); float k;\n'
    for i in range(n): b += (K % (i, i)) + ' r0 += uB%d*k; r1 += uB%d*k; r2 += uB%d*k;\n' % (3*i, 3*i+1, 3*i+2)
    return build(u, b + APPLY3)
def qt_nlerp(n):   # quaternion + translation, the two bones' blended (nlerp: the CPU keeps child and parent in one hemisphere)
    u = ''.join('vec4 uQ%d;\nvec4 uT%d;\n' % (i, i) for i in range(n))
    b = '  if(uSkin > 0.5){\n    ' + UNPACK32 + '    vec4 bq = vec4(0.0), bt = vec4(0.0); float k;\n'
    for i in range(n): b += (K % (i, i)) + ' bq += uQ%d*k; bt += uT%d*k;\n' % (i, i)
    b += '    bq = normalize(bq); sP = qrot(bq, aP) + bt.xyz; sN = qrot(bq, aN);\n  }\n'
    return build(u, b, ROT)
def qt_exact(n):   # quaternion + translation, each bone applied by itself and the two results blended (what the matrices do)
    u = ''.join('vec4 uQ%d;\nvec4 uT%d;\n' % (i, i) for i in range(n))
    b = '  if(uSkin > 0.5){\n    ' + UNPACK32 + '    vec4 q0 = vec4(0.0), t0 = vec4(0.0), q1 = vec4(0.0), t1 = vec4(0.0); float k0, k1;\n'
    for i in range(n): b += '    k0 = 1.0 - step(0.5, abs(b0 - %d.0)); k1 = 1.0 - step(0.5, abs(b1 - %d.0)); q0 += uQ%d*k0; t0 += uT%d*k0; q1 += uQ%d*k1; t1 += uT%d*k1;\n' % (i, i, i, i, i, i)
    b += '    sP = mix(qrot(q0, aP) + t0.xyz, qrot(q1, aP) + t1.xyz, w); sN = mix(qrot(q0, aN), qrot(q1, aN), w);\n  }\n'
    return build(u, b, ROT)
def tex_rows(n):   # a float texture, one bone a column of three texels (rows of its matrix); uBoneV: this body's line
    u = 'float uBoneV;\n'
    b = '  if(uSkin > 0.5){\n    ' + UNPACK32 + '''    float u0 = (b0 + 0.5)/%d.0, u1 = (b1 + 0.5)/%d.0;
    vec4 r0 = mix(textureLod(uBones, vec2(u0, uBoneV), 0.0), textureLod(uBones, vec2(u1, uBoneV), 0.0), w);
    vec4 r1 = mix(textureLod(uBones, vec2(u0, uBoneV + 1.0/3.0), 0.0), textureLod(uBones, vec2(u1, uBoneV + 1.0/3.0), 0.0), w);
    vec4 r2 = mix(textureLod(uBones, vec2(u0, uBoneV + 2.0/3.0), 0.0), textureLod(uBones, vec2(u1, uBoneV + 2.0/3.0), 0.0), w);
''' % (n, n)
    return build(u, b + APPLY3, 'layout(binding=1) uniform sampler2D uBones;\n')
def tex_qt(n):
    u = 'float uBoneV;\n'
    b = '  if(uSkin > 0.5){\n    ' + UNPACK32 + '''    float u0 = (b0 + 0.5)/%d.0, u1 = (b1 + 0.5)/%d.0;
    vec4 bq = normalize(mix(textureLod(uBones, vec2(u0, uBoneV), 0.0), textureLod(uBones, vec2(u1, uBoneV), 0.0), w));
    vec4 bt = mix(textureLod(uBones, vec2(u0, uBoneV + 0.5), 0.0), textureLod(uBones, vec2(u1, uBoneV + 0.5), 0.0), w);
    sP = qrot(bq, aP) + bt.xyz; sN = qrot(bq, aN);\n  }\n''' % (n, n)
    return build(u, b, 'layout(binding=1) uniform sampler2D uBones;\n' + ROT)
def arr(n):        # a uniform array indexed by the bone number (said not to lower: checked)
    u = 'vec4 uB[%d];\n' % (3*n)
    b = '  if(uSkin > 0.5){\n    ' + UNPACK32 + '''    int i0 = int(b0)*3, i1 = int(b1)*3;
    vec4 r0 = mix(uB[i0], uB[i1], w), r1 = mix(uB[i0 + 1], uB[i1 + 1], w), r2 = mix(uB[i0 + 2], uB[i1 + 2], w);
'''
    return build(u, b + APPLY3)
V = [('cur10_rows', rows(10, UNPACK10)), ('a24_rows', rows(24, UNPACK32)), ('a16_rows', rows(16, UNPACK32)), ('a32_rows', rows(32, UNPACK32)),
     ('b24_qt_nlerp', qt_nlerp(24)), ('b24_qt_exact', qt_exact(24)), ('b32_qt_nlerp', qt_nlerp(32)),
     ('c24_tex_rows', tex_rows(24)), ('c24_tex_qt', tex_qt(24)), ('d24_array', arr(24))]
print('%-14s %-8s %9s %9s %7s %6s %6s  note' % ('variant', 'result', 'registers', 'constants', 'tfetch', 'instr', 'bytes'))
for name, src in V:
    if len(sys.argv) > 1 and name not in sys.argv[1:]: continue
    f = os.path.join(OUT, name + '.vert'); open(f, 'w').write(src)
    g = subprocess.run(['glslang', '-V', f, '-o', f + '.spv'], capture_output=True, text=True)
    if g.returncode: print('%-14s GLSL-FAIL %s' % (name, [l for l in g.stdout.splitlines() if 'ERROR' in l][:1])); continue
    for lim in (64, 255):   # (255: only to learn how many it wants when 64 is not enough)
        r = subprocess.run(['python3', '-m', 'xsc.lower', f + '.spv', '--pixel-registers', '64', '--vertex-registers', str(lim), '--optimize', '-o', f + '.bin'], cwd=XSC, capture_output=True, text=True)
        t = r.stdout + r.stderr; open(f + '.xsc%d.log' % lim, 'w').write(t)
        if r.returncode == 0: break
    regs = [int(n) for n in re.findall(r'\br(\d+)\b', t)]; cons = [int(n) for n in re.findall(r'\bc(\d+)\b', t)]
    ok = r.returncode == 0
    note = '' if ok and lim == 64 else ([l for l in t.splitlines() if re.search('rror|refus|register', l)] or [t[-200:]])[-1][:150]
    instr = len(re.findall(r'^(?:/\*\s*\d+\s*\*/|\s+\+)\s+(?!exec|alloc)\w+ ', t, re.M))      # (lines of xsc's listing that are instructions)
    print('%-14s %-8s %9s %9s %7d %6d %6s  %s' % (name, 'OK' if ok and lim == 64 else ('OVER64' if ok else 'XSC-FAIL'), max(regs) + 1 if regs else '-', max(cons) + 1 if cons else '-',
          len(re.findall(r'tfetch', t)), instr, os.path.getsize(f + '.bin') if ok else '-', note))
print('(listings and sources: %s)' % OUT)
