#!/usr/bin/env python3
# fcf_worldsounds.py - 6.9.2 everything that isn't a gun, from recordings (the user: "they sound synthesized again"):
# footsteps, bullets landing, cartridge cases, bodies, cloth, doors, lifts, buttons, cars bumping, thrusters, the menus.
# All CC0: Kenney's Impact Sounds, RPG Audio, Interface Sounds and Sci-fi Sounds (kenney.nl), and the "150 Combat Sound
# Effects" gathering the user sent (credited in CREDITS.md). Each group has a few takes, so no two in a row are the same.
# Mono, 32 kHz, trimmed, rumble cut, levelled, 4-bit IMA ADPCM, into src/data/sounds_world.h (gunsfx.h unpacks it).
#   python3 tools/sounds/fcf_worldsounds.py <folder with the packs>      (needs ffmpeg)
import sys, os, glob, subprocess
import numpy as np
from scipy.signal import butter, sosfilt
RATE = 32000
ROOT = sys.argv[1]
FILES = [f for f in glob.glob(os.path.join(ROOT, "**", "*"), recursive=True) if f.lower().endswith((".ogg", ".wav"))]

def find(name):
    m = sorted(f for f in FILES if os.path.basename(f).lower().startswith(name.lower()) and os.path.basename(f)[len(name):len(name) + 1] in (".", "_", ""))
    if not m: sys.exit("not found: " + name)
    return m[0]
def load(name):
    r = subprocess.run(["ffmpeg", "-v", "error", "-i", find(name), "-ac", "1", "-ar", str(RATE), "-f", "f32le", "-"], capture_output=True).stdout
    return np.frombuffer(r, np.float32).astype(np.float64)
def band(x, lo=0, hi=0):
    if lo: x = sosfilt(butter(2, lo, "highpass", fs=RATE, output="sos"), x)
    if hi: x = sosfilt(butter(2, hi, "lowpass", fs=RATE, output="sos"), x)
    return x
def pitch(x, k): return np.interp(np.arange(0, len(x) - 1, k), np.arange(len(x)), x)   # k 2: an octave up, half as long
def cut(x, cap, th=0.05, at=None):
    a = np.abs(x); s = int(at * RATE) if at is not None else max(0, int(np.argmax(a > a.max() * th)) - int(0.002 * RATE)); x = x[s:s + int(cap * RATE)]
    e = np.where(np.abs(x) > np.abs(x).max() * 0.012)[0]; x = x[:e[-1] + 1].copy(); f = min(len(x), int(min(0.12, cap * 0.4) * RATE)); x[-f:] *= np.linspace(1, 0, f) ** 1.5
    return x
def mix(*p):
    n = max(len(x) + int(d * RATE) for x, g, d in p); o = np.zeros(n)
    for x, g, d in p: i = int(d * RATE); o[i:i + len(x)] += x / max(1e-9, np.abs(x).max()) * g
    return o
def swell(x, up): x = x.copy(); n = min(len(x), int(up * RATE)); x[:n] *= np.linspace(0, 1, n) ** 1.5; return x
def level(x, pk):   # to a peak, the very sharp ones rounded a little so they carry
    x = x / max(1e-9, np.abs(x).max()); x = np.tanh(x * 1.5) / np.tanh(1.5); return x * pk

G = {}
def add(group, takes, pk=0.8): G[group] = [level(t, pk) for t in takes]
f5 = lambda n: ["%s_00%d" % (n, i) for i in range(5)]
# feet: a real boot (RPG Audio) for hard ground, with the ground's own crunch where it has one
boot = [cut(band(load("footstep_%d" % i), 70), 0.30) for i in (0, 1, 2, 3, 5, 7)]
add("STEP_HARD", boot, 0.5)
add("STEP_GRASS", [mix((cut(band(load("footstep_grass_00%d" % i), 160), 0.22), 1, 0), (band(boot[i], 0, 900), 0.45, 0)) for i in range(5)], 0.42)
add("STEP_SAND", [mix((cut(band(load("footstep_snow_00%d" % i), 120), 0.25), 1, 0), (band(boot[i], 0, 700), 0.4, 0)) for i in range(5)], 0.45)
add("STEP_WATER", [cut(band(load("Water Spell Impact %d" % i), 180, 7000), 0.42, 0.25) for i in (2, 3, 5)], 0.42)
add("STEP_METAL", [mix((boot[i], 0.8, 0), (cut(load("impact_tin_medium_00%d" % i), 0.2), 0.6, 0.004), (cut(pitch(load("impact_metal_medium_00%d" % i), 0.6), 0.3), 0.35, 0.004)) for i in range(4)], 0.48)
add("STEP_WOOD", [mix((boot[i], 0.8, 0), (cut(band(load("impact_plank_medium_00%d" % i), 60), 0.2), 0.8, 0.003)) for i in range(4)], 0.5)
# a bullet landing
add("HIT_HARD", [mix((cut(band(load("impact_mining_00%d" % i), 120), 0.40), 1, 0), (cut(band(load("footstep_snow_00%d" % i), 1500), 0.2), 0.35, 0.02)) for i in range(5)], 0.8)
add("HIT_METAL", [mix((cut(load("impact_metal_medium_00%d" % i), 0.25), 1, 0), (cut(pitch(load("impact_metal_light_00%d" % i), 1.1), 0.3), 0.55, 0.002), (cut(band(load("impact_plate_light_00%d" % i), 80), 0.2), 0.5, 0)) for i in range(5)], 0.75)
add("HIT_DIRT", [mix((cut(band(load("impact_soft_heavy_00%d" % i), 50), 0.25), 0.8, 0), (cut(band(load("footstep_grass_00%d" % i), 300), 0.2), 0.8, 0.004)) for i in range(4)], 0.75)
add("HIT_GLASS", [cut(load(n), 0.3) for n in f5("impact_glass_light")[:4]], 0.6)
add("HIT_WOOD", [mix((cut(band(load("impact_wood_medium_00%d" % i), 60), 0.25), 1, 0), (cut(band(load("impact_plank_medium_00%d" % i), 200), 0.2), 0.6, 0)) for i in range(4)], 0.7)
add("HIT_BODY", [mix((cut(band(load("impact_punch_medium_00%d" % i), 60), 0.3), 1, 0), (cut(band(load("slime_000"), 200), 0.14), 0.25, 0.01)) for i in range(5)], 0.7)
add("HIT_HELMET", [mix((cut(load("impact_metal_light_00%d" % i), 0.3), 1, 0), (cut(band(load("impact_plate_medium_00%d" % i), 90), 0.25), 0.8, 0)) for i in (0, 2, 3)], 0.7)
add("HIT_ROBOT", [mix((cut(load("impact_metal_heavy_00%d" % i), 0.35), 1, 0), (cut(band(load("impact_plate_heavy_00%d" % i), 80), 0.35), 0.6, 0)) for i in range(4)], 0.75)
add("CHIP", [cut(band(pitch(load("impact_mining_00%d" % i), 1.9), 500), 0.12) for i in range(4)], 0.5)
add("BRASS", [cut(pitch(load("impact_metal_light_00%d" % i), 1.75), 0.18) for i in range(5)], 0.45)
add("HULL", [cut(pitch(band(load("impact_wood_light_00%d" % i), 80), 1.5), 0.12) for i in range(4)], 0.45)
# a body
add("BODY_FALL", [mix((cut(band(load("impact_soft_heavy_00%d" % i), 35), 0.35), 1, 0), (cut(load("cloth_%d" % (i + 1)), 0.4), 0.35, 0), (band(boot[i], 100), 0.35, 0.11)) for i in range(3)], 0.85)
add("LAND", [mix((boot[i], 0.8, 0), (boot[i + 2], 0.7, 0.028), (cut(band(load("impact_soft_medium_00%d" % i), 40), 0.2), 0.6, 0), (cut(load("cloth_%d" % (i + 1)), 0.25), 0.18, 0.01)) for i in range(3)], 0.65)
add("CLOTH", [cut(band(load("cloth_%d" % i), 90), 0.4) for i in (1, 2, 3, 4)], 0.42)
add("SCUFF", [mix((cut(band(load("cloth_%d" % i), 120), 0.5), 0.6, 0), (cut(band(load("footstep_snow_00%d" % i), 200), 0.2), 0.9, 0.05), (cut(band(load("footstep_snow_00%d" % (i + 1)), 200), 0.2), 0.7, 0.16)) for i in (1, 2)], 0.5)
add("SLING", [mix((cut(load("handle_small_leather"), 0.25), 0.8, 0), (cut(load("belt_handle_1"), 0.2), 0.3, 0.05)), mix((cut(load("handle_small_leather_2"), 0.25), 0.8, 0), (cut(load("belt_handle_2"), 0.25), 0.3, 0.03))], 0.4)
add("PICKUP", [mix((cut(load("handle_small_leather"), 0.25), 0.7, 0), (cut(load("metal_latch"), 0.2), 0.5, 0.06)), mix((cut(load("cloth_belt_2"), 0.35), 0.6, 0), (cut(load("metal_click"), 0.25), 0.7, 0.07))], 0.55)
add("RUNG", [mix((cut(load("impact_tin_medium_00%d" % i), 0.15), 1, 0), (cut(band(load("cloth_%d" % (i + 1)), 200), 0.15), 0.3, 0)) for i in range(3)], 0.4)
add("SPLASH", [cut(band(load("Water Spell Impact %d" % i), 60), 1.1, 0.2) for i in (1, 4)], 0.8)
# the buildings
add("DOOR_OPEN", [cut(band(load("door_open_1"), 60), 0.8), cut(band(load("door_open_2"), 60), 1.0)], 0.6)
add("DOOR_SHUT", [cut(band(load("door_close_%d" % i), 50), 0.5) for i in (1, 3, 4)], 0.65)
add("SLIDE", [cut(band(load("door_open_000"), 120, 9000), 0.5), cut(band(load("door_open_002"), 120, 8000), 0.5)], 0.5)
add("BLAST_DOOR", [mix((swell(cut(band(load("engine_circular_002"), 50, 2500), 0.9), 0.06), 1, 0), (cut(band(load("impact_metal_003"), 40), 0.4), 0.9, 0.02))], 0.65)
add("LIFT", [mix((swell(cut(load("space_engine_low_000"), 1.5), 0.25), 1, 0), (cut(load("impact_metal_000"), 0.25), 0.5, 0))], 0.55)
add("BUTTON", [cut(load("switch_002"), 0.2), cut(load("switch_007"), 0.2)], 0.5)
add("LAMP", [cut(load("impact_metal_light_003"), 0.3)], 0.5)
# machines and weather
add("CRASH", [mix((cut(band(load("impact_plate_heavy_00%d" % i), 45), 0.5), 1, 0), (cut(load("impact_metal_heavy_00%d" % i), 0.4), 0.7, 0.004), (cut(band(load("metal_pot_%d" % (i % 3 + 1)), 300), 0.5), 0.35, 0.02)) for i in range(4)], 0.9)
add("THUMP", [cut(band(load("impact_soft_heavy_00%d" % i), 35), 0.35) for i in range(4)], 0.9)
add("LAUNCH", [mix((cut(band(load("Laser Rifle 5"), 50), 0.5), 0.35, 0), (cut(load("thruster_fire_00%d" % i), 1.0, 0.05, 0.4), 1, 0), (cut(band(load("low_frequency_explosion_000"), 40), 0.6), 0.6, 0)) for i in (0, 2)], 0.85)
add("JET", [swell(cut(load("thruster_fire_000"), 1.1, 0.05, 1.0), 0.15)], 0.6)
add("SPOOL", [swell(np.interp(np.cumsum(np.linspace(0.55, 1.5, int(0.75 * RATE))), np.arange(5 * RATE), np.pad(load("engine_circular_004"), (0, 5 * RATE))[:5 * RATE]), 0.35)], 0.55)
add("ENERGY", [cut(load("force_field_00%d" % i), 0.6) for i in (0, 2)], 0.6)
add("WHOOSH", [cut(band(load("Wind Spell Impact %d" % i), 70), 0.7, 0.2) for i in (1, 4)], 0.55)
add("ROCK", [cut(band(load("Earth Spell Impact %d" % i), 30), 1.3) for i in (3, 5)], 0.95)
add("SUPPRESSED", [mix((cut(band(load("SmallImpact_0%d" % i), 60, 3500), 0.16), 1, 0), (cut(load("metal_latch"), 0.12), 0.22, 0.035)) for i in (1, 2, 3)], 0.55)
add("SPIT", [cut(load("Retro Electric Sparks 22"), 0.25)], 0.4)
# you, told: a hit, a head, a kill; the menus; one pluck for every note, played at the note's own pitch
add("MARK", [mix((cut(load("tick_002"), 0.05), 1, 0), (cut(load("click_004"), 0.03), 0.4, 0))], 0.5)
add("MARK_HEAD", [mix((cut(load("tick_002"), 0.05), 0.7, 0), (cut(load("impact_metal_light_002"), 0.2), 0.7, 0))], 0.5)
add("MARK_KILL", [mix((cut(band(load("impact_punch_heavy_001"), 60), 0.3), 0.9, 0), (cut(load("impact_metal_light_001"), 0.2), 0.4, 0.01))], 0.65)
add("UI_MOVE", [cut(load("tick_001"), 0.05)], 0.4)
add("UI_OK", [cut(load("confirmation_001"), 0.35)], 0.4)
add("UI_NO", [cut(load("error_006"), 0.25)], 0.5)
add("UI_BACK", [cut(load("back_002"), 0.1)], 0.45)
add("NOTE", [cut(load("pluck_002"), 0.12)], 0.6)   # 6.9.3 a soft pluck (1251 Hz): the struck bar, played low, was a gong (the user)
add("CHIME", [cut(load("impact_metal_light_003"), 0.3)], 0.7)   # the lift's ding dong

STEPS = [7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767]
def ima(x):
    idxt = [-1, -1, -1, -1, 2, 4, 6, 8]; pred = 0; idx = 0; out = []
    for v in np.clip(np.round(x * 32767), -32768, 32767).astype(int).tolist():
        st = STEPS[idx]; d = v - pred; code = 0
        if d < 0: code = 8; d = -d
        dq = st >> 3
        for b in (4, 2, 1):
            if d >= st: code |= b; d -= st; dq += st
            st >>= 1
        pred = max(-32768, min(32767, pred - dq if code & 8 else pred + dq)); idx = max(0, min(88, idx + idxt[code & 7])); out.append(code)
    if len(out) % 2: out.append(0)
    return bytes(out[i] | (out[i + 1] << 4) for i in range(0, len(out), 2))
out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "src", "data", "sounds_world.h"); n = 0; total = 0
with open(out, "w") as f:
    f.write("// sounds_world.h - made by tools/sounds/fcf_worldsounds.py (6.9.2) from CC0 recordings: Kenney (kenney.nl) and \"150 Combat\n// Sound Effects\"; credited in CREDITS.md. 32 kHz mono, 4-bit IMA ADPCM, two samples a byte (low nibble first), as hex. Do not edit.\n#pragma once\nnamespace world_sounds {\nstruct Snd { const char* name; int rate, n; const char* hex; };\n")
    f.write("enum Group { " + ", ".join(G) + ", NGROUP };\nstatic const int FIRST[NGROUP + 1] = { ")
    k = 0
    for t in G.values(): f.write("%d, " % k); k += len(t)
    f.write("%d };\nstatic const int COUNT = %d;\nstatic const Snd ALL[COUNT] = {\n" % (k, k))
    for g, t in G.items():
        for i, x in enumerate(t):
            b = ima(x).hex(); total += len(x); f.write('{ "%s_%d", %d, %d,\n' % (g.lower(), i + 1, RATE, len(x)))
            for j in range(0, len(b), 160): f.write('"%s"\n' % b[j:j + 160])
            f.write("},\n")
    f.write("};\n}  // namespace world_sounds\n")
print("%d groups, %d sounds, %.1f s, %d bytes" % (len(G), k, total / RATE, os.path.getsize(out)))
for g, t in G.items(): print("  %-11s" % g, " ".join("%.2f" % (len(x) / RATE) for x in t), " rms", " ".join("%.2f" % np.sqrt((x ** 2).mean()) for x in t))
