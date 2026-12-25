#!/usr/bin/env python3
# fcf_wardenvoice.py - 6.7 what the mini Wardens say to each other over their radios (src/game/basewatch.h). Spoken by eSpeak NG (a speech
# synthesiser, GPL-3.0-or-later; only its spoken output is here, none of its code or data), then made a machine's: a ring modulator, a
# radio's narrow band, some grit, a click of the key either end. 16 kHz, 4-bit IMA ADPCM, written to src/data/sounds_voice.h.
#   apt install espeak-ng ffmpeg; python3 tools/sounds/fcf_wardenvoice.py [folder to leave .wav files in, to listen to]
import sys, os, subprocess, tempfile
import numpy as np
from scipy.io import wavfile
RATE = 16000
SAY = [("heard", "What was that?", 150), ("contact", "Contact!", 170), ("cover", "Covering fire!", 175), ("move", "Moving up!", 170), ("flank", "Flanking!", 170), ("nade", "Grenade out!", 185),
       ("lost", "Lost him. Spread out.", 165), ("found", "There he is!", 175), ("down", "Unit down!", 170), ("clear", "All clear.", 145), ("rush", "Closing in!", 175)]
src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "fcf_fxsounds.py")).read(); a = src.index("def ima_encode"); exec(src[a:src.index("\nS = {}", a)])

def voice(text, speed):
    with tempfile.TemporaryDirectory() as d:
        w = os.path.join(d, "a.wav"); subprocess.run(["espeak-ng", "-v", "en-us+m3", "-p", "22", "-s", str(speed), "-a", "180", "-w", w, text], check=True)
        r = os.path.join(d, "b.wav"); subprocess.run(["ffmpeg", "-v", "error", "-i", w, "-ar", str(RATE), "-ac", "1", r], check=True); sr, x = wavfile.read(r)
    x = x.astype(np.float64) / 32768; k = np.abs(x) > 0.02; i = np.flatnonzero(k); x = x[max(0, i[0] - 200):i[-1] + 500]
    t = np.arange(len(x)) / RATE; y = x * (0.55 + 0.45 * np.sign(np.sin(2 * np.pi * 52 * t))) + 0.35 * x * np.sin(2 * np.pi * 310 * t)   # a machine's throat
    d = int(0.011 * RATE); y[d:] += 0.45 * y[:-d]
    f = np.fft.rfft(y); hz = np.fft.rfftfreq(len(y), 1 / RATE); f *= 1 / (1 + (320 / np.maximum(hz, 1)) ** 4) / (1 + (hz / 3900) ** 6) * (1 + 0.8 * np.exp(-((hz - 1900) / 700) ** 2)); y = np.fft.irfft(f, len(y))   # a radio's band
    y = np.tanh(y / np.abs(y).max() * 2.6); rs = np.random.RandomState(7); y += rs.randn(len(y)) * 0.012
    def click(n, hz): q = np.arange(n) / RATE; return np.sin(2 * np.pi * hz * q) * np.exp(-q / 0.006) * 0.4 + rs.randn(n) * 0.05 * np.exp(-q / 0.02)
    y = np.concatenate([click(700, 1500), y, click(900, 900)]); return y / np.abs(y).max() * 0.8

out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "src", "data", "sounds_voice.h"); tot = 0
with open(out, "w") as f:
    f.write("// sounds_voice.h - made by tools/sounds/fcf_wardenvoice.py (6.7): the mini Wardens' radio, spoken by a synthesiser. 16 kHz mono, 4-bit IMA\n// ADPCM, two samples a byte (low nibble first), as hex. Do not edit.\n#pragma once\nnamespace voice_sounds {\nstruct Snd { const char* name; int rate, n; const char* hex; };\n")
    for k, text, sp in SAY:
        x = voice(text, sp); tot += len(x); b = ima_encode(x).hex(); f.write("static const char %s_h[] =\n" % k); [f.write('    "%s"\n' % b[i:i + 160]) for i in range(0, len(b), 160)]; f.write(";\nstatic const Snd %s = { \"%s\", %d, %d, %s_h };\n" % (k, k, RATE, len(x), k))
        if len(sys.argv) > 1: wavfile.write(os.path.join(sys.argv[1], k + ".wav"), RATE, (x * 32767).astype(np.int16))
    f.write("}  // namespace voice_sounds\n")
print("%d lines, %.1f s, %d bytes" % (len(SAY), tot / RATE, os.path.getsize(out)))
