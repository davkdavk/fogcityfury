#!/usr/bin/env python3
# fcf_fxsounds.py - 5.8.3 recorded sounds from two CC0 packs the user sent (credited in CREDITS.md and sounds/README.md):
#   "The Free Firearm Sound Library" (Ben Jaszczak, Brian Nelson, Kevin Heras and Matthew Nanney; CC0; its
#   "Prepared SFX Library" folder): the guns' shots, each a close take of a real gun;
#   "150 Combat Sound Effects" (a CC0 gathering from Kenney, CoMiGo, Kronbits and lentikula; its LICENSES.txt names each
#   one's source): explosions, punches, breaking glass, a squelch, sparks, a charge-up and a heal.
# Each is cut from its file (mono, trimmed to just before it starts, capped and faded), levelled, resampled to 32 kHz and
# squeezed to 4-bit IMA ADPCM, then written to src/data/sounds_fx.h for gunsfx.h to unpack (the guns' shots in place of the
# older ones; the shotgun's pump and the sniper's bolt, from sounds_guns.h, mixed in after them there).
#   python3 tools/sounds/fcf_fxsounds.py "<Prepared SFX Library dir>" "<150 combat sounds dir>"
import sys, os, glob
import numpy as np
from scipy.io import wavfile

GUNS, FX = sys.argv[1], sys.argv[2]
RATE = 32000

def find(root, part):
    m = sorted(f for f in glob.glob(os.path.join(root, "**", "*.wav"), recursive=True) if part.lower() in f.lower().replace("\\", "/"))
    if not m: sys.exit("not found: " + part)
    return m[0]

def load(path):
    sr, x = wavfile.read(path)   # (16-bit, 24-bit and 32-bit: scipy gives 24-bit as int32)
    scale = {np.int16: 32768.0, np.int32: 2147483648.0, np.uint8: 128.0}.get(x.dtype.type, 1.0)
    x = x.astype(np.float64) / scale
    if x.dtype.type is np.float64 and x.ndim > 1: x = x.mean(axis=1)
    if sr > RATE:   # a gentle low-pass before thinning it out
        k = int(max(1, round(sr / RATE * 1.5))); x = np.convolve(x, np.ones(k) / k, mode="same")
    t = np.arange(0, len(x) / sr * RATE) * sr / RATE
    return np.interp(t, np.arange(len(x)), x)

def trim(x, cap, pre=0.003, th=0.08):
    a = np.abs(x); s = max(0, int(np.argmax(a > a.max() * th)) - int(pre * RATE))   # from just before it starts
    x = x[s:s + int(cap * RATE)].copy(); f = min(len(x), int(0.15 * RATE)); x[-f:] *= np.linspace(1, 0, f) ** 2   # faded out
    return x

def level(x, peak): return x / max(1e-9, np.abs(x).max()) * peak

def ima_encode(x):   # 4-bit IMA ADPCM, two samples a byte (low nibble first), as fcf_gunsounds.py
    steps = [7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767]
    idxt = [-1, -1, -1, -1, 2, 4, 6, 8]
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
# the guns: a close take of each (the sheet's "near distance, front of shooter")
S["pistol"]  = level(trim(load(find(GUNS, "1911/A_42P.wav")), 1.3), 0.85)       # Colt 1911, .45
S["rifle"]   = level(trim(load(find(GUNS, "AK-47/C_28P.wav")), 1.5), 0.95)      # AK-47, 7.62x39
S["smg"]     = level(trim(load(find(GUNS, "PPSh/P_30P.wav")), 0.7), 0.8)        # PPSh, 7.62x25
S["shotgun"] = level(trim(load(find(GUNS, "Model 12/K_22P.wav")), 1.4), 1.0)    # Winchester Model 12, 12 gauge
S["sniper"]  = level(trim(load(find(GUNS, "Mosin Nagant/M_21P.wav")), 2.0), 1.0)  # Mosin Nagant, 7.62x54R
# the rest
S["boom_big"] = level(trim(load(find(FX, "low_frequency_explosion_000")), 2.0, th=0.05), 1.0)
S["boom"]     = level(trim(load(find(FX, "explosion_crunch_003")), 1.6, th=0.05), 0.95)
S["boom2"]    = level(trim(load(find(FX, "explosion_crunch_004")), 1.9, th=0.05), 0.95)
S["blast"]    = level(trim(load(find(FX, "BlastImpact_01")), 1.0), 0.9)
S["punch"]    = level(trim(load(find(FX, "impact_punch_heavy_000")), 0.6), 0.8)
S["punch2"]   = level(trim(load(find(FX, "impact_punch_heavy_002")), 0.5), 0.8)
S["punch3"]   = level(trim(load(find(FX, "impact_punch_medium_001")), 0.45), 0.75)
S["glass"]    = level(trim(load(find(FX, "BreakGlass_01")), 1.2), 0.8)
S["glass2"]   = level(trim(load(find(FX, "BreakGlass_02")), 1.2), 0.8)
S["squelch"]  = level(trim(load(find(FX, "slime_000")), 0.5), 0.7)
S["sparks"]   = level(trim(load(find(FX, "Retro Electric Sparks 01")), 0.8), 0.55)
S["charge"]   = level(trim(load(find(FX, "Retro Charge 07")), 0.8), 0.5)
S["heal"]     = level(trim(load(find(FX, "Healing Spell Impact 3")), 1.0), 0.55)

out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "src", "data", "sounds_fx.h")
with open(out, "w") as f:
    f.write("// sounds_fx.h - made by tools/sounds/fcf_fxsounds.py (5.8.3) from two CC0 packs: \"The Free Firearm Sound Library\"\n")
    f.write("// (Ben Jaszczak, Brian Nelson, Kevin Heras, Matthew Nanney) and \"150 Combat Sound Effects\" (Kenney, CoMiGo, Kronbits,\n")
    f.write("// lentikula); credited in CREDITS.md. 32 kHz mono, 4-bit IMA ADPCM, two samples a byte (low nibble first), as hex. Do not edit.\n")
    f.write("#pragma once\nnamespace fx_sounds {\nstruct Snd { const char* name; int rate, n; const char* hex; };\n")
    for k, x in S.items():
        b = ima_encode(x).hex()
        f.write("static const char %s_h[] =\n" % k)
        for i in range(0, len(b), 160): f.write('    "%s"\n' % b[i:i + 160])
        f.write(";\nstatic const Snd %s = { \"%s\", %d, %d, %s_h };\n" % (k, k, RATE, len(x), k))
    f.write("}  // namespace fx_sounds\n")
total = sum(len(x) for x in S.values()) / RATE
print("%d sounds, %.1f s, %s: %d bytes" % (len(S), total, out, os.path.getsize(out)))
for k, x in S.items(): print("  %-9s %.2f s" % (k, len(x) / RATE))
