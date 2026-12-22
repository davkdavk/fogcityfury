#!/usr/bin/env python3
# fcf_gunsounds.py - 2.9.9.30 the guns' sounds, from Snake's two Authentic Gun Sounds packs (f8studios.itch.io: real
# recordings, free for any use, credit not needed; credited in sounds/README.md). Each sound is cut from the pack
# (mono, trimmed to its start, capped with a fade), mixed where a gun's shot has its mechanics after it, levelled,
# resampled to 32 kHz and squeezed to 4-bit IMA ADPCM, then written to src/data/sounds_guns.h for gunsfx.h to unpack.
#   python3 tools/sounds/fcf_gunsounds.py <pack1 dir> <pack2 dir>   (the unzipped "Snake's ..." folders' parents)
import sys, os, wave, glob
import numpy as np

P1, P2 = sys.argv[1], sys.argv[2]
RATE = 32000
def find(root, name):
    m = [f for f in glob.glob(os.path.join(root, "**", "*.wav"), recursive=True) if os.path.basename(f).lower() == name.lower()]
    if not m: sys.exit("not found: " + name)
    return m[0]
def load(path, pitch=1.0):
    from scipy.io import wavfile   # (the packs mix 16-bit and 32-bit float WAVs; scipy reads both)
    sr, x = wavfile.read(path)
    x = x.astype(np.float64) / ({np.int16: 32768.0, np.int32: 2147483648.0}.get(x.dtype.type, 1.0))
    if x.ndim > 1: x = x.mean(axis=1)
    t_out = np.arange(0, len(x) / sr * RATE / pitch) * pitch * sr / RATE    # to 32 kHz (and a pitch shift: slower, lower)
    if pitch > 1 or sr > RATE:   # (a gentle low-pass before thinning it out)
        k = int(max(1, sr / RATE * max(1, pitch) * 2)); x = np.convolve(x, np.ones(k) / k, mode="same")
    return np.interp(t_out, np.arange(len(x)), x)
def trim(x, cap, pre=0.002):
    a = np.abs(x); th = a.max() * 0.08; s = max(0, int(np.argmax(a > th)) - int(pre * RATE))   # (from just before it starts)
    x = x[s:s + int(cap * RATE)].copy(); f = min(len(x), int(0.12 * RATE)); x[-f:] *= np.linspace(1, 0, f) ** 2   # (fade out)
    return x
def mix(a, b, at, g):
    o = int(at * RATE); n = max(len(a), o + len(b)); y = np.zeros(n); y[:len(a)] += a; y[o:o + len(b)] += b * g; return y
def level(x, peak): return x / max(1e-9, np.abs(x).max()) * peak

def ima_encode(x):   # 4-bit IMA ADPCM, two samples a byte (low nibble first)
    steps = [7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767]
    idxt = [-1,-1,-1,-1,2,4,6,8]
    s = np.clip(np.round(x * 32767), -32768, 32767).astype(int); pred = 0; idx = 0; out = []
    for v in s:
        st = steps[idx]; d = v - pred; code = 0
        if d < 0: code = 8; d = -d
        dq = st >> 3
        if d >= st: code |= 4; d -= st; dq += st
        st >>= 1
        if d >= st: code |= 2; d -= st; dq += st
        st >>= 1
        if d >= st: code |= 1; dq += st
        pred = max(-32768, min(32767, pred - dq if code & 8 else pred + dq))
        idx = max(0, min(88, idx + idxt[code & 7])); out.append(code)
    if len(out) % 2: out.append(0)
    return bytes((out[i] | (out[i + 1] << 4)) for i in range(0, len(out), 2))

S = {}
S["pistol"]   = level(trim(load(find(P2, "9mm Single.wav")), 1.3), 0.85)
S["rifle"]    = level(trim(load(find(P1, "762x39 Single WAV.wav")), 1.5), 0.95)
S["smg"]      = level(trim(load(find(P2, "9mm Single Isolated.wav"), 1.06), 0.5), 0.75)
pump = trim(load(find(P1, "Pump Reload Full Fast WAV.wav")), 1.0)
S["shotgun"]  = level(mix(trim(load(find(P2, "20 Gauge Single.wav")), 1.4), level(pump, 1), 0.42, 0.32), 1.0)
bolt = trim(load(find(P1, "Mosin Bolt Cycle WAV.wav")), 1.2)
S["sniper"]   = level(mix(trim(load(find(P1, "762x54r Single WAV.wav")), 2.2), level(bolt, 1), 0.75, 0.30), 1.0)
thunk = trim(load(find(P2, "20 Gauge Single Isolated.wav"), 1.8), 0.9)
rng = np.random.default_rng(7); n = int(1.1 * RATE); t = np.arange(n) / RATE; w = rng.standard_normal(n)
lp = np.zeros(n); a = 0.0                                   # (the rocket's whoosh: noise, its band rising as it goes)
for i in range(n):
    k = 1 - np.exp(-2 * np.pi * (500 + 2600 * min(1, t[i] / 0.9)) / RATE); a += (w[i] - a) * k; lp[i] = a
whoosh = lp * np.sin(np.pi * np.minimum(1, t / 1.1)) * 0.25
S["launcher"] = level(mix(thunk, whoosh / max(1e-9, np.abs(whoosh).max()), 0.0, 0.35), 0.9)
S["dry"]      = level(trim(load(find(P2, "9mm Pistol Dry Fire.wav")), 0.35), 0.6)
S["pistol_out"] = level(trim(load(find(P2, "9mm Pistol Reload 1.wav")), 0.8), 0.5)
S["pistol_in"]  = level(trim(load(find(P2, "9mm Pistol Reload 2.wav")), 0.8), 0.6)
S["ak_out"]   = level(trim(load(find(P1, "AK Reload Part 1 WAV.wav")), 0.9), 0.5)
S["ak_in"]    = level(trim(load(find(P1, "AK Reload Part 2 WAV.wav")), 0.9), 0.6)
S["mag308_out"] = level(trim(load(find(P1, "308 Magazine Part 1 WAV.wav")), 0.8), 0.5)
S["mag308_in"]  = level(trim(load(find(P1, "308 Magazine Part 2 WAV.wav")), 0.8), 0.6)
S["shell"]    = level(trim(load(find(P1, "Pump Shell Load WAV.wav")), 0.6), 0.5)
S["ak_rack"]  = level(trim(load(find(P1, "AK Rack WAV.wav")), 0.9), 0.55)
S["pistol_rack"] = level(trim(load(find(P2, "9mm Pistol Rack Full.wav")), 0.8), 0.5)
S["pump"]     = level(pump, 0.55)
S["bolt"]     = level(bolt, 0.55)

out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "src", "data", "sounds_guns.h")
with open(out, "w") as f:
    f.write("// sounds_guns.h - made by tools/sounds/fcf_gunsounds.py from Snake's Authentic Gun Sounds packs (f8studios.itch.io;\n")
    f.write("// free for any use, credit not needed: credited in sounds/README.md). 32 kHz mono, 4-bit IMA ADPCM, two samples a byte\n")
    f.write("// (low nibble first), as hex. Do not edit.\n#pragma once\nnamespace gun_sounds {\nstruct Snd { const char* name; int rate, n; const char* hex; };\n")
    tot = 0
    for k, x in S.items():
        b = ima_encode(x); tot += len(b); h = b.hex()
        f.write('static const char %s_h[] =\n' % k)
        for i in range(0, len(h), 160): f.write('    "%s"\n' % h[i:i + 160])
        f.write(';\nstatic const Snd %s = { "%s", %d, %d, %s_h };\n' % (k, k, RATE, len(x), k))
        print("%-12s %.2f s" % (k, len(x) / RATE))
    f.write("}  // namespace gun_sounds\n")
print("total %d KB of ADPCM" % (tot // 1024))
