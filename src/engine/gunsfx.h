// gunsfx.h - 2.9.9.30 the guns' own sounds: real recordings, from Snake's two Authentic Gun Sounds packs
// (f8studios.itch.io; free for any use, credit not needed: credited in sounds/README.md). Each gun's shot is its own
// round (the AK a 7.62x39, the sniper a 7.62x54R with the Mosin's bolt worked after it, the pistol a 9mm and the SMG the
// same round dry, the shotgun a 20 gauge and its pump), with each gun's reload (the magazine out, and in) and the rack
// as you bring it up; the dry click of an empty one. Made by tools/sounds/fcf_gunsounds.py into sounds_guns.h (4-bit
// ADPCM), unpacked here when the game starts. They play on a handful of voices, each placed by where the sound was:
// louder and to the side it's on, and duller with distance (a far-off rifle is a thud and a rumble, not a crack); a
// few percent of pitch either way so a burst isn't one sound copied. Fists and a grenade's pin are still made here.
#pragma once
#include "../data/sounds_guns.h"
#include "../data/sounds_voice.h"   // 6.7 the mini Wardens' radio (tools/sounds/fcf_wardenvoice.py)
#include "../data/sounds_fx.h"   // 5.8.3 the shots from The Free Firearm Sound Library, and explosions, punches, glass, a squelch, sparks, a charge and a heal (CC0: tools/sounds/fcf_fxsounds.py)
#include "../data/sounds_world.h"   // 6.9.2 everything that isn't a gun: feet, hits, doors, lifts, crashes, menus (CC0: tools/sounds/fcf_worldsounds.py)
namespace ws = world_sounds;
namespace gsfx {

enum { S_FISTS, S_PISTOL, S_RIFLE, S_SMG, S_SHOTGUN, S_LAUNCHER, S_SNIPER, S_DRY, S_PIN,
       S_PISTOL_OUT, S_PISTOL_IN, S_AK_OUT, S_AK_IN, S_308_OUT, S_308_IN, S_SHELL, S_AK_RACK, S_PISTOL_RACK, S_PUMP, S_BOLT,
       S_STEP, S_STEP_END = S_STEP + 10,
       S_BOOM_BIG = S_STEP_END, S_BOOM, S_BOOM2, S_BLAST, S_PUNCH, S_PUNCH2, S_PUNCH3, S_GLASS, S_GLASS2, S_SQUELCH, S_SPARKS, S_CHARGE, S_HEAL,
       V_HEARD, V_CONTACT, V_COVER, V_MOVE, V_FLANK, V_NADE, V_LOST, V_FOUND, V_DOWN, V_CLEAR, V_RUSH, NREC, NS = NREC + ws::COUNT };   // (6.9.2 from NREC on: sounds_world.h, by group; a group's takes with pick())
//   // (5.8.3 recorded, sounds_fx.h)   // 3.6.10.64 footsteps: five grounds (hard, grass, sand, water, metal), two each (made here)
static std::vector<float> smp[NS]; static float smpRate[NS];   // (each sound's own sample rate: the recordings are 32 kHz)
struct Voice { int s = -1; double pos = 0; float rate = 1, gL = 0, gR = 0, lpK = 1, lp = 0, lp2 = 0, side = 0; unsigned age = 0; };   // (4.4 side: -1 all left .. 1 all right, for the far ear's lag and shadow)
static const int NVO = 48; static Voice vo[NVO]; static unsigned ageNow = 0; static int played = 0;   // (played: tests)
static int cutShort = 0;   // (tests: sounds dropped while still loud)
static uint32_t rs = 0x9e3779b9u;
static inline float nz() { rs = rs * 1664525u + 1013904223u; return ((rs >> 9) / 4194304.f) - 1; }

// a resonant band-pass (a state-variable filter), for the blast's ring and the mechanics' clicks
struct SVF { float lo = 0, bp = 0; float run(float x, float f, float q) { float k = 2 * sinf((float)M_PI * std::min(f, (float)SR * 0.24f) / SR); lo += k * bp; float hi = x - lo - bp / q; bp += k * hi; return bp; } };

struct Shot { float dur, crack, body, bodyQ, bodyTau, bodyAmp, th0, th1, thTau, thAmp, tailF, tailTau, tailAmp, slap; };
// a click of metal at time at: a burst of noise rung through a band at f, and the ring of the part itself
static void click(std::vector<float>& o, float at, float f, float amp, float len = 0.012f) {
    SVF s; int a = (int)(at * SR), n = (int)(len * SR);
    for (int i = 0; i < n && a + i < (int)o.size(); i++) { float t = (float)i / SR; float e = expf(-t / (len * 0.25f));
        o[a + i] += (s.run(nz(), f, 6) * 0.9f + sinf(t * f * 1.37f * 6.2832f) * 0.35f) * e * amp; }
}
static std::vector<float> make(const Shot& S) {
    int n = (int)(S.dur * SR); std::vector<float> o(n, 0.0f); SVF bd; float prev = 0, tl = 0, tl2 = 0; double ph = 0;
    for (int i = 0; i < n; i++) {
        float t = (float)i / SR, x = nz();
        float crack = (x - prev) * expf(-t / 0.0011f) * S.crack; prev = x;                                   // the round's crack
        float body = bd.run(x, S.body, S.bodyQ) * (1 - expf(-t / 0.0004f)) * expf(-t / S.bodyTau) * S.bodyAmp * 2.2f;   // the blast
        float f = S.th1 + (S.th0 - S.th1) * expf(-t / 0.012f); ph += f / SR; if (ph > 1) ph -= 1;
        float thump = sinf((float)ph * 6.2832f) * expf(-t / S.thTau) * S.thAmp;                               // the gas's thump
        float k = 1 - expf(-6.2832f * S.tailF / SR); tl += (x - tl) * k; tl2 += (tl - tl2) * k;
        float tail = tl2 * 3.2f * smooth(0.002f, 0.03f, t) * expf(-t / S.tailTau) * S.tailAmp;                 // rolling off down the street
        o[i] = crack + body + thump + tail;
    }
    if (S.slap > 0) { int d1 = (int)(0.075f * SR), d2 = (int)(0.165f * SR), d3 = (int)(0.31f * SR);           // the buildings answer, duller each time
        std::vector<float> e1(n), e2(n); float a1 = 0, b1 = 0, a2 = 0, b2 = 0, k1 = 1 - expf(-6.2832f * 1400.0f / SR), k2 = 1 - expf(-6.2832f * 700.0f / SR);
        for (int i = 0; i < n; i++) { a1 += (o[i] - a1) * k1; b1 += (a1 - b1) * k1; e1[i] = b1; a2 += (o[i] - a2) * k2; b2 += (a2 - b2) * k2; e2[i] = b2; }
        for (int i = n - 1; i >= d1; i--) { float ec = e1[i - d1] * 0.30f; if (i >= d2) ec += e2[i - d2] * 0.20f; if (i >= d3) ec += e2[i - d3] * 0.11f; o[i] += ec * S.slap; } }
    return o;
}
static void finish(std::vector<float>& o, float peak) {   // to a set loudness, the peaks rounded off as a mic's would be
    float m = 1e-6f; for (float v : o) m = std::max(m, fabsf(v)); float g = peak / m * 1.4f;
    for (float& v : o) v = tanhf(v * g) / tanhf(1.4f);
    int fade = std::min((int)o.size(), SR / 100); for (int i = 0; i < fade; i++) o[o.size() - 1 - i] *= (float)i / fade;
}
template <class D> static void unpack(int id, const D& d) {   // 4-bit IMA ADPCM (two samples a byte, low nibble first) to floats
    static const int ST[89] = { 7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767 };
    static const int IX[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };
    std::vector<float>& o = smp[id]; o.resize(d.n); smpRate[id] = (float)d.rate; int pred = 0, idx = 0;
    auto hx = [](char c) { return c <= '9' ? c - '0' : c - 'a' + 10; };
    for (int k = 0; k < d.n; k++) {
        int byte = hx(d.hex[(k >> 1) * 2]) * 16 + hx(d.hex[(k >> 1) * 2 + 1]), code = (k & 1) ? byte >> 4 : byte & 15;
        int st = ST[idx], dq = st >> 3; if (code & 4) dq += st; if (code & 2) dq += st >> 1; if (code & 1) dq += st >> 2;
        pred = std::max(-32768, std::min(32767, (code & 8) ? pred - dq : pred + dq)); idx = std::max(0, std::min(88, idx + IX[code & 7]));
        o[k] = pred / 32768.0f;
    }
}
static std::vector<float> footstep(int kind, int v);   // (3.6.10.64, below)
static void build() {
    namespace G = gun_sounds;
    unpack(S_PISTOL, G::pistol); unpack(S_RIFLE, G::rifle); unpack(S_SMG, G::smg); unpack(S_SHOTGUN, G::shotgun); unpack(S_SNIPER, G::sniper);
    unpack(S_LAUNCHER, G::launcher); unpack(S_DRY, G::dry); unpack(S_PISTOL_OUT, G::pistol_out); unpack(S_PISTOL_IN, G::pistol_in);
    unpack(S_AK_OUT, G::ak_out); unpack(S_AK_IN, G::ak_in); unpack(S_308_OUT, G::mag308_out); unpack(S_308_IN, G::mag308_in); unpack(S_SHELL, G::shell);
    unpack(S_AK_RACK, G::ak_rack); unpack(S_PISTOL_RACK, G::pistol_rack); unpack(S_PUMP, G::pump); unpack(S_BOLT, G::bolt);
    {   // 5.8.3 the shots from The Free Firearm Sound Library (a 1911, an AK-47, a PPSh, a Winchester Model 12 and a Mosin Nagant), the
        // shotgun's pump and the sniper's bolt worked after them, as before. And the rest of sounds_fx.h
        namespace X = fx_sounds; unpack(S_PISTOL, X::pistol); unpack(S_RIFLE, X::rifle); unpack(S_SMG, X::smg); unpack(S_SHOTGUN, X::shotgun); unpack(S_SNIPER, X::sniper);
        auto after = [](int shot, int mech, float at, float g) { std::vector<float>& o = smp[shot]; const std::vector<float>& m = smp[mech]; const size_t a = (size_t)(at * smpRate[shot]);
            if (o.size() < a + m.size()) o.resize(a + m.size(), 0.0f); for (size_t i = 0; i < m.size(); i++) o[a + i] += m[i] * g; };
        after(S_SHOTGUN, S_PUMP, 0.42f, 0.32f); after(S_SNIPER, S_BOLT, 0.75f, 0.30f);
        unpack(S_BOOM_BIG, X::boom_big); unpack(S_BOOM, X::boom); unpack(S_BOOM2, X::boom2); unpack(S_BLAST, X::blast); unpack(S_PUNCH, X::punch); unpack(S_PUNCH2, X::punch2); unpack(S_PUNCH3, X::punch3);
        unpack(S_GLASS, X::glass); unpack(S_GLASS2, X::glass2); unpack(S_SQUELCH, X::squelch); unpack(S_SPARKS, X::sparks); unpack(S_CHARGE, X::charge); unpack(S_HEAL, X::heal); }
    { namespace X = voice_sounds; unpack(V_HEARD, X::heard); unpack(V_CONTACT, X::contact); unpack(V_COVER, X::cover); unpack(V_MOVE, X::move); unpack(V_FLANK, X::flank); unpack(V_NADE, X::nade); unpack(V_LOST, X::lost); unpack(V_FOUND, X::found); unpack(V_DOWN, X::down); unpack(V_CLEAR, X::clear); unpack(V_RUSH, X::rush); }
    for (int k = 0; k < ws::COUNT; k++) unpack(NREC + k, ws::ALL[k]);
    const Shot F = { 0.18f, 0.1f, 700, 0.8f, 0.015f, 0.5f, 110, 55, 0.030f, 0.80f, 600, 0.03f, 0.05f, 0.0f };   // fists: a thud (made here)
    smp[S_FISTS] = make(F); finish(smp[S_FISTS], 0.55f); smpRate[S_FISTS] = (float)SR;
    smp[S_PIN] = std::vector<float>((size_t)(0.3f * SR), 0.0f); click(smp[S_PIN], 0.0f, 3800, 0.45f, 0.05f); click(smp[S_PIN], 0.12f, 1400, 0.3f, 0.04f);   // a grenade's pin, and the spoon
    finish(smp[S_PIN], 0.45f); smpRate[S_PIN] = (float)SR;
    for (int k = 0; k < 5; k++) for (int v = 0; v < 2; v++) { smp[S_STEP + k * 2 + v] = footstep(k, v); smpRate[S_STEP + k * 2 + v] = (float)SR; }
}
// 3.6.10.64 a footstep on each ground, made from noise: the heel, then the rest of the foot. Hard ground a click and a
// scuff with a little body; grass a soft, crackly brush; sand (and snow) a dense, gritty crunch; water a slap and its
// splash with a bubble or two rising; a car's roof a dull clank, its panel ringing. v: the other foot (another shoe, a
// little different), so a run isn't one sound over and over
static std::vector<float> footstep(int kind, int v) {
    static const float LEN[5] = { 0.16f, 0.20f, 0.22f, 0.30f, 0.34f };
    int n = (int)(LEN[kind] * SR); std::vector<float> o(n, 0.0f); rs = 0x51f15u + kind * 977u + v * 131u; SVF a, b, c; float lp = 0, prev = 0;
    float heel = 0.0f, toe = (kind == 3 ? 0.05f : 0.045f) + 0.01f * v, pv = v ? 1.08f : 0.94f;
    for (int i = 0; i < n; i++) {
        float t = (float)i / SR, x = nz(), th = t - heel, tt = t - toe, y = 0;
        float eh = th >= 0 ? expf(-th / 0.010f) : 0, et = tt >= 0 ? expf(-tt / 0.022f) * (1 - expf(-tt / 0.002f)) : 0, thump = th >= 0 ? sinf(th * 6.2832f * (85 * pv)) * expf(-th / 0.018f) : 0;
        switch (kind) {
        case 0: y = a.run(x, 2300 * pv, 3) * eh * 0.9f + b.run(x, 4200 * pv, 1.5f) * et * 0.35f + thump * 0.55f; break;                                          // hard
        case 1: { float crk = nz() > 0.94f ? nz() * 1.6f : 0; lp += (x - lp) * 0.35f; y = (b.run(x, 3400 * pv, 0.9f) * 0.6f + crk) * (eh * 0.6f + et * 0.9f) * 0.5f + thump * 0.30f; break; }   // grass
        case 2: { float g = nz() > 0.80f ? nz() * 1.5f : 0; y = (a.run(g, 2600 * pv, 1.4f) * 1.1f + b.run(x, 1200 * pv, 1.2f) * 0.3f) * (eh * 0.7f + et * 1.1f) + thump * 0.35f; break; }   // sand
        case 3: { float sw = 700 + 2600 * clampf(t / 0.15f, 0, 1); float bub = tt > 0.04f && tt < 0.12f ? sinf(tt * 6.2832f * (500 + 2200 * (tt - 0.04f)) * pv) * expf(-(tt - 0.04f) / 0.03f) * 0.4f : 0;
                  y = a.run(x, sw * pv, 1.2f) * (eh * 1.0f + (tt >= 0 ? expf(-tt / 0.07f) : 0) * 0.8f) + bub + thump * 0.25f; break; }                          // water
        case 4: { float ring = th >= 0 ? (sinf(th * 6.2832f * 410 * pv) * 0.5f + sinf(th * 6.2832f * 1130 * pv) * 0.3f + sinf(th * 6.2832f * 2390 * pv) * 0.15f) * expf(-th / 0.09f) : 0;
                  y = a.run(x, 1800 * pv, 4) * eh * 0.7f + ring * 0.45f + thump * 0.8f + b.run(x, 3000, 1.5f) * et * 0.2f; break; }                                 // metal
        }
        o[i] = y; prev = x;
    }
    (void)prev; (void)c; finish(o, kind == 4 ? 0.42f : 0.36f); return o;
}
// each gun's reload (the magazine out at the start, in at the end; a shotgun's shells) and the rack as it comes up
static int reloadOut(int g) { return g == 1 ? S_PISTOL_OUT : (g == 2 || g == 3) ? S_AK_OUT : g == 6 ? S_308_OUT : g == 4 ? S_SHELL : -1; }
static int reloadIn(int g) { return g == 1 ? S_PISTOL_IN : (g == 2 || g == 3) ? S_AK_IN : g == 6 ? S_308_IN : -1; }
static int raiseOf(int g) { return g == 1 ? S_PISTOL_RACK : g == 2 ? S_AK_RACK : g == 4 ? S_PUMP : g == 6 ? S_BOLT : -1; }
// a sound at a place: how loud in each ear, how dull, a touch of pitch. self: your own gun, close and full
// 6.9.2 48 at once, not 16, and the quietest gives way, not the oldest (the user: "they sound synthesized again": in a fight
// the footsteps and the brass had been cutting the shots' tails off, and the beeps under them were what was left)
static uint32_t dice = 77231u; static int pick(int g) { static int last[ws::NGROUP] = {}; const int a = ws::FIRST[g], n = ws::FIRST[g + 1] - a; dice = dice * 1664525u + 1013904223u; int k = (int)((dice >> 9) % (uint32_t)n); if (n > 1 && k == last[g]) k = (k + 1) % n; last[g] = k; return NREC + a + k; }
static float wobble() { dice = dice * 1664525u + 1013904223u; return 0.95f + 0.10f * ((dice >> 9) & 1023) / 1023.0f; }
static void play(int s, float gL, float gR, float lpK, float rate, float side = 0, float delay = 0) {
    if (!adev || s < 0 || s >= NS || smp[s].empty()) return; static const bool log = getenv("FCF_SNDLOG") != nullptr; if (log) fprintf(stderr, "SND %s %.2f x%.2f\n", s >= NREC ? ws::ALL[s - NREC].name : std::to_string(s).c_str(), std::max(gL, gR), rate);   // (FCF_SNDLOG: every sound as it starts)
    plat::audioLock(adev);
    Voice* v = &vo[0]; float q = 1e9f; for (Voice& c : vo) { if (c.s < 0) { v = &c; q = 0; break; } const float left = 1 - (float)std::max(0.0, c.pos) / std::max((size_t)1, smp[c.s].size()), l = std::max(c.gL, c.gR) * left * left; if (l < q) { q = l; v = &c; } }   // (a free one, or the one least heard)
    if (q > 0.15f) cutShort++; if (q > std::max(gL, gR)) { plat::audioUnlock(adev); return; }
    *v = Voice(); v->s = s; v->gL = gL; v->gR = gR; v->lpK = lpK; v->side = side; v->rate = rate * smpRate[s] / SR; v->pos = -delay * SR * v->rate; v->age = ++ageNow; played++;
    plat::audioUnlock(adev);
}
static inline void render(float& L, float& R) {   // (in the audio thread, per sample)
    for (Voice& v : vo) { if (v.s < 0) continue; if (v.pos < 0) { v.pos += v.rate; continue; } const std::vector<float>& d = smp[v.s]; int i = (int)v.pos;
        if (i + 1 >= (int)d.size()) { v.s = -1; continue; } float fr = (float)(v.pos - i), x = d[i] + (d[i + 1] - d[i]) * fr;
        v.lp += (x - v.lp) * v.lpK;
        // 4.4 the far ear: it hears the sound up to 0.6 ms later (the width of a head) and duller (the head in the way)
        float lag = fabsf(v.side) * 0.00063f * SR * v.rate; double fp = v.pos - lag; float far = 0;
        if (fp >= 0) { int j = (int)fp; float fj = (float)(fp - j); far = d[j] + (d[j + 1] - d[j]) * fj; }
        v.lp2 += (far - v.lp2) * v.lpK * (1 - 0.55f * fabsf(v.side));
        if (v.side >= 0) { L += v.lp2 * v.gL; R += v.lp * v.gR; } else { L += v.lp * v.gL; R += v.lp2 * v.gR; }
        v.pos += v.rate; }
}
// --gunsounds dir: each sound as a WAV (mono, 16-bit), to listen to; and the tests' check that each is there and loud
static void writeAll(const std::string& dir) {
    static const char* N[NREC] = { "fists", "pistol", "rifle", "smg", "shotgun", "launcher", "sniper", "dry", "pin", "pistol_out", "pistol_in", "ak_out", "ak_in", "308_out", "308_in", "shell", "ak_rack", "pistol_rack", "pump", "bolt",
        "step_hard", "step_hard2", "step_grass", "step_grass2", "step_sand", "step_sand2", "step_water", "step_water2", "step_metal", "step_metal2", "boom_big", "boom", "boom2", "blast", "punch", "punch2", "punch3", "glass", "glass2", "squelch", "sparks", "charge", "heal", "voice_heard", "voice_contact", "voice_cover", "voice_move", "voice_flank", "voice_nade", "voice_lost", "voice_found", "voice_down", "voice_clear", "voice_rush" };
    build();
    for (int k = 0; k < NS; k++) {
        const char* const nm = k < NREC ? N[k] : ws::ALL[k - NREC].name; std::string p = dir + "/" + nm + ".wav"; FILE* f = fopen(p.c_str(), "wb"); if (!f) continue;
        int n = (int)smp[k].size(), data = n * 2, riff = 36 + data, sr = (int)smpRate[k], br = sr * 2, fmt = 16; short pcm = 1, ch = 1, ba = 2, bits = 16;
        fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); fwrite(&fmt, 4, 1, f); fwrite(&pcm, 2, 1, f); fwrite(&ch, 2, 1, f);
        fwrite(&sr, 4, 1, f); fwrite(&br, 4, 1, f); fwrite(&ba, 2, 1, f); fwrite(&bits, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f);
        for (float v : smp[k]) { short q = (short)(clampf(v, -1, 1) * 32000); fwrite(&q, 2, 1, f); }
        fclose(f); float pk = 0; for (float v : smp[k]) pk = std::max(pk, fabsf(v));
        printf("%s %.2f s peak %.2f\n", nm, (float)n / smpRate[k], pk);
    }
}
// 6.9.2 what an effect asked for by its old numbers (a tone's pitch, length and kind) is, recorded: so nothing beeps that needn't.
// False: a real tone (the thunder, a dolphin, a laser's note)
struct Rec { int g; float rate, k; };
static bool asRecorded(float f, float dur, int type, float slide, Rec& r) {
    if (type == 2) {   // the square ones: the menus, the notes
        if (dur <= 0.04f && f > 1800) r = { f > 3000 ? ws::MARK_HEAD : ws::MARK, 1, 1.4f }; else if (dur <= 0.13f && f <= 230) r = { ws::UI_NO, 1, 1.2f };
        else if (dur <= 0.09f && (f >= 690 && f <= 710)) r = { ws::UI_MOVE, 1, 1.5f }; else if (dur <= 0.06f) r = { ws::UI_MOVE, clampf(f / 900, 0.7f, 1.4f), 1.4f };
        else if (fabsf(slide) > 200) r = { ws::ENERGY, clampf(f / 420, 0.7f, 1.8f), 1.0f }; else if (f < 130) r = { ws::THUMP, 1, 1 }; else r = { ws::NOTE, f / 2980.0f, 0.75f };
        return true; }
    if (type == 0) { if (f > 230 || dur > 1.2f || slide > 200) return false; r = { ws::THUMP, clampf(f / 100, 0.6f, 1.6f), 1.0f }; return true; }
    if (slide >= 2500) r = { ws::LAUNCH, 1, 1.2f }; else if (f >= 150 && f <= 200 && dur >= 0.8f) r = { ws::JET, 1, 1.5f }; else if (dur > 1.2f || f > 2000) return false;
    else if (f <= 170) r = { ws::CRASH, 1, 1.0f }; else if (dur <= 0.2f) r = { ws::CLOTH, 1, 1.4f }; else r = { ws::WHOOSH, 1, 1.0f };
    return true;
}
static void flat(int g, float vol, float rate = 1, float delay = 0) { if (g >= 0) play(pick(g), vol, vol, 1, rate, 0, delay); }   // (in the middle: the menus, what you are told)
}  // namespace gsfx
static bool recTone(float f, float dur, float vol, int type, float slide, float delay) { gsfx::Rec r; if (gsfx::smp[gsfx::NREC].empty() || !gsfx::asRecorded(f, dur, type, slide, r)) return false; gsfx::flat(r.g, vol * r.k, r.rate, delay); return true; }
