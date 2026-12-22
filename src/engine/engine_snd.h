// engine_snd.h - 2.9.9.14 the engines, synthesised properly: your car and the three nearest others
//
// An engine is its firing: each cylinder's bang is a short pulse (louder and sharper under load), into the exhaust: a
// low body (the firing note itself), two resonances that give each car its voice, and a little combustion noise.
// Off the throttle at high revs it pops and crackles; a turbo car whistles as it spools and hisses when you lift;
// against the limiter the ignition cuts in and out; an upshift cuts it for a moment. Each car has its own engine
// (cylinders, firing evenness, revs, exhaust), and the other cars are heard where they are: louder near, panned left
// or right, and pitched up coming at you, down going away (doppler).
//
// The game thread fills eng::in[] each frame (no lock: a voice's numbers are only smoothed toward, so a half-written
// frame is heard as nothing); the audio thread renders them.
#pragma once

namespace eng {
struct Kind { int cyl; float uneven, idle, red, f1, f2, q1, q2, rough, turbo, bright; };
// rev range in crank revolutions a second (x60 for rpm); f1 the exhaust's body resonance, f2 its rasp
static const Kind KINDS[] = {
    { 8, 0.22f, 13, 100, 105, 480, 2.2f, 3.5f, 0.10f, 0.0f, 0.9f },   // STALLION GT: a big cross-plane V8, the lopey burble
    { 4, 0.00f, 15, 133, 170, 950, 2.6f, 4.5f, 0.05f, 1.0f, 1.2f },   // KATANA RS: a turbo four that screams to 8000
    { 8, 0.08f, 12,  83,  80, 360, 2.0f, 3.0f, 0.14f, 0.3f, 0.7f },   // BRUISER 4X4: a deep, lazy truck V8
    { 5, 0.10f, 14, 117, 130, 700, 2.4f, 4.0f, 0.08f, 0.7f, 1.0f },   // RIPDOG: a five-cylinder rally warble, turbo
    { 4, 0.03f, 15, 142, 190, 1050, 2.8f, 5.0f, 0.06f, 0.0f, 1.1f },  // RONIN 120: a small four that revs and revs
    { 6, 0.04f, 14, 115, 140, 720, 2.4f, 4.0f, 0.07f, 0.4f, 1.0f },   // (any other car: a six)
};
static const Kind& kindOf(int type) { int n = (int)(sizeof KINDS / sizeof KINDS[0]); return KINDS[type >= 0 && type < n - 1 ? type : n - 1]; }

struct In { bool on = false; int type = 0; float rpm = 0.12f, load = 0, gain = 0, pan = 0, dop = 1, boost = 0; int shift = 0; };
static const int NV = 4; static In in[NV];   // [0] you, [1..3] the nearest others

static float srate = 44100;   // (the mixer's rate: 44.1 kHz, 48 on the 360)
struct SVF { float lp = 0, bp = 0; float step(float x, float f, float q) { float g = 2 * sinf(3.14159f * std::min(f, srate * 0.2f) / srate); float hp = x - lp - bp / q; bp += g * hp; lp += g * bp; return bp; } };
struct Voice {
    double ph = 0; int cyl = 0; float liftT = 9, exc = 0, body = 0, rpm = 0.12f, load = 0, gain = 0, pan = 0, dop = 1, spool = 0, whPh = 0, bov = 0, pop = 0, cut = 0, limPh = 0, prevLoad = 0;
    SVF r1, r2, bv; uint32_t rs = 12345; int lastShift = 0, type = -1;
    float rnd() { rs = rs * 1664525u + 1013904223u; return (rs >> 9) / 8388608.0f; }   // 0..1
    void render(const In& p, float rate, float& L, float& R) {
        const float k = 1.0f / rate;
        if (p.type != type) { type = p.type; ph = 0; cyl = 0; }
        const Kind& K = kindOf(type);
        float want = p.on ? p.gain : 0; gain += (want - gain) * 6 * k; if (gain < 1e-4f && !p.on) { L = R = 0; return; }
        rpm += (p.rpm - rpm) * 14 * k; load += (p.load - load) * 10 * k; pan += (p.pan - pan) * 8 * k; dop += (p.dop - dop) * 8 * k;
        if (p.shift != lastShift) { lastShift = p.shift; cut = 0.07f; }   // an upshift: the ignition cut for a moment
        cut = std::max(0.0f, cut - k);
        bool limiter = rpm > 0.975f && load > 0.5f; limPh += 16 * k; if (limPh > 1) limPh -= 1;   // bouncing off the limiter: 16 cuts a second
        float rps = (K.idle + (K.red - K.idle) * clampf(rpm, 0, 1.05f)) * dop, fire = rps * K.cyl * 0.5f;
        // the firing: one cylinder after another, the cross-plane V8's unevenly spaced
        float step = fire * k * (1 + K.uneven * ((cyl & 1) ? 0.5f : -0.5f) * ((cyl & 2) ? -1 : 1));
        ph += step;
        if (ph >= 1) {
            ph -= 1; cyl = (cyl + 1) % K.cyl;
            bool lit = cut <= 0 && !(limiter && limPh < 0.45f);
            float amp = (0.35f + 0.9f * load) * (1 + K.rough * (rnd() * 2 - 1)) * (1 - 0.18f * (cyl % 3 == 0));
            if (lit) exc += amp;
            else if (load < 0.2f && rpm > 0.4f && rnd() < 0.25f) pop += 0.5f + rnd() * 0.5f;   // a cut with the throttle shut: unburnt fuel going off in the pipe
            if (load < 0.12f && rpm > 0.55f && liftT < 1.6f && rnd() < 0.012f) pop += 0.5f + rnd();   // lift-off crackle (the first second or so)
        }
        float dec = expf(-k / (0.0016f + 0.0018f * (1 - load)));   // sharper bangs under load
        float x = exc; exc *= dec;
        float nz = rnd() * 2 - 1;
        x += nz * exc * (0.12f + 0.30f * load) * K.bright;       // combustion noise riding each bang
        body += (x - body) * clampf(fire * 2.2f * k * 6.2832f, 0.002f, 0.6f);   // the low firing note
        float a = r1.step(x, K.f1 * (0.85f + 0.3f * rpm), K.q1), b = r2.step(x, K.f2 * (0.9f + 0.25f * rpm), K.q2);
        float s = body * 1.4f + a * 0.9f + b * (0.18f + 0.55f * load) * K.bright;
        if (pop > 0.01f) { s += bv.step(nz, 900, 1.2f) * pop * 2.2f; pop *= expf(-k / 0.012f); }   // pops and bangs
        if (K.turbo > 0) {   // the turbo: spools with load and revs, whistles, and hisses off when you lift
            spool += ((load * rpm) - spool) * (load > spool ? 1.6f : 4.0f) * k;
            whPh += (2200 + 5200 * spool) * k; if (whPh > 1) whPh -= 1;
            s += sinf(whPh * 6.2832f) * spool * spool * 0.05f * K.turbo;
            if (prevLoad > 0.6f && p.load < 0.2f && spool > 0.45f) bov = spool;   // (blow-off)
            if (bov > 0.01f) { s += nz * bov * 0.22f * K.turbo; bov *= expf(-k / 0.18f); }
        }
        prevLoad = p.load; liftT = p.load < 0.15f ? liftT + k : 0;
        s *= gain * (0.55f + 0.45f * load) * 0.32f;
        float pl = 0.5f - 0.5f * pan; L = s * sqrtf(pl) * 1.41f; R = s * sqrtf(1 - pl) * 1.41f;   // (equal-power pan)
    }
};
static Voice voice[NV];
// the audio thread, each sample: every engine, mixed
static void render(float rate, float& L, float& R) {
    srate = rate; L = R = 0; for (int v = 0; v < NV; v++) { float l, r; voice[v].render(in[v], rate, l, r); L += l; R += r; }
}
// a car's revs from its speed: the same five gears as yours (0.12 idle .. 1 the limiter)
static float rpmFromSpeed(float sp, float top, bool gas) {
    static const float gr[6] = { 0, 0.24f, 0.42f, 0.62f, 0.82f, 1.08f }; float fr = sp / std::max(1.0f, top); int g = 1;
    while (g < 5 && fr > gr[g] * 0.97f) g++;
    float r = 0.28f + 0.72f * (fr - gr[g - 1] * 0.55f) / (gr[g] - gr[g - 1] * 0.55f); return clampf(gas ? r : r * 0.9f, 0.12f, 1);
}
}  // namespace eng
