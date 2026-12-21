// Fog City Fury. Copyright (C) 2026 Dave (davkdavk) and contributors.
// This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
// License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later
// version. It comes with ABSOLUTELY NO WARRANTY. See LICENSE and CREDITS.md.
// SPDX-License-Identifier: GPL-3.0-or-later
// FOG CITY FURY - an arcade hill-jumping street racer for Linux (SDL2 + OpenGL 3.3 / GLSL 3.30)
// Phones and tablets (GLES) draw the world in chunks, as the 360 does: the 48 m cells outside the view are skipped,
// distant ones use coarser ground, and the small props only near the camera. -DFCF_NO_CHUNKS turns it off.
#if defined(FCF_GLES) && !defined(FCF_NO_CHUNKS)
#define FCF_CHUNKS
#ifndef FCF_XENOS_CULL
#define FCF_XENOS_CULL
#endif
#ifndef FCF_XENOS_LOD
#define FCF_XENOS_LOD
#endif
#endif
// 5.1.4 the Vulkan renderer culls the world by cell too (the 360's and the phones' cell renderer), but keeps the PC's
// picture: no LOD (every cell at full detail), the PC's grass tufts (not the cell renderer's sparse roadside ones), and
// the small props at every distance. The cells' runs are recorded into secondary command buffers on the job workers.
// -DFCF_NO_CHUNKS turns the culling off (the whole world drawn, as before).
#if defined(FCF_GFX_VK) && !defined(FCF_NO_CHUNKS)
#ifndef FCF_XENOS_CULL
#define FCF_XENOS_CULL
#endif
#define FCF_VK_CULL 1
#endif
#include <ctime>   // (3.7.6 the captures' time stamps: the Windows cross-compiler has them nowhere else)
#include "base.h"
#include "shaders.h"
#include "world.h"
#include "rt.h"   // 3.6.10.73 ray-traced lighting: Vulkan ray queries feeding the GL renderer (docs/RT.md; -DFCF_RT, else stubs)

static const float GRAV = 18.0f, EXPLODE_SPEED = 30.0f;
// Nitro: a full tank is NITRO_TANK seconds of boost, and an empty one refills in NITRO_REFILL seconds.
// Running it dry locks it out until the button is released and the tank is back above NITRO_ARM, so holding
// the button on an empty tank refills rather than firing a string of useless bursts.
static const float NITRO_TANK = 2.5f, NITRO_REFILL = 10.0f, NITRO_ARM = 0.18f;

// Weather is chosen per track on the track-select screen (and by the server online). It changes how the
// sky and fog look, how much grip the road has, and what falls out of the sky.
enum Weather { W_CLEAR, W_RAIN, W_FOG, W_STORM, NWX };
struct WxDef { const char* name; const char* sub; float fog, sun, grey, grip, rain, wet, wind; bool bolts; };
static const WxDef WX[NWX] = {
    { "CLEAR",  "DRY ROAD - FULL GRIP",        1.0f, 1.00f, 0.00f, 1.00f, 0.0f, 0.0f, 0.00f, false },
    { "RAIN",   "WET ROAD - LESS GRIP",        2.3f, 0.52f, 0.55f, 0.82f, 1.0f, 1.0f, 0.25f, false },
    { "FOG",    "YOU CANNOT SEE THE CORNERS",  9.0f, 0.70f, 0.80f, 1.00f, 0.0f, 0.3f, 0.00f, false },
    { "STORM",  "HEAVY RAIN AND LIGHTNING",    3.4f, 0.34f, 0.70f, 0.74f, 1.7f, 1.0f, 0.55f, true } };
static bool g_wxAlways = false;   // 3.7.3 --wxscript: a script's weather plays in any race (tests)
static int weather = W_CLEAR;                    // what is being rendered and driven on right now (while it is turning: where it is going)
// Weather that turns in a race (a WEATHER event, or a track whose weather drifts: events.h): wx() blends from the
// weather it was to the weather it is becoming, over wxTurn seconds, so the sky greys, the rain thickens and the road
// loses its grip gradually. Lightning only once it is mostly storm.
static int wxFrom = W_CLEAR; static float wxMixK = 1, wxTurn = 8;
static float seaOf(int w) { static const float S[NWX] = { 0.18f, 0.55f, 0.08f, 1.0f }; return S[w]; }   // how rough the sea is
static const WxDef& wx() {
    if (wxMixK >= 1 || wxFrom == weather) return WX[weather];
    static WxDef m; const WxDef &a = WX[wxFrom], &b = WX[weather]; float k = wxMixK * wxMixK * (3 - 2 * wxMixK);
    auto L = [k](float x, float y) { return x + (y - x) * k; };
    m = b; m.fog = L(a.fog, b.fog); m.sun = L(a.sun, b.sun); m.grey = L(a.grey, b.grey); m.grip = L(a.grip, b.grip); m.rain = L(a.rain, b.rain); m.wet = L(a.wet, b.wet); m.wind = L(a.wind, b.wind);
    m.bolts = b.bolts && k > 0.7f; return m;
}
static float seaNow() { if (wxMixK >= 1) return seaOf(weather); float k = wxMixK * wxMixK * (3 - 2 * wxMixK); return seaOf(wxFrom) + (seaOf(weather) - seaOf(wxFrom)) * k; }
static void turnWeather(int to, float secs) { if (to == weather && wxMixK >= 1) return; wxFrom = weather; weather = ((to % NWX) + NWX) % NWX; wxMixK = 0; wxTurn = std::max(0.5f, secs); }
static void settleWeather() { wxMixK = 1; wxFrom = weather; }
// the sea's swell (metres, from the weather: a gentle roll on a clear day, a heavy one in a storm) and the tide (a
// slow rise and fall, three minutes round); seaY: the surface at a point, as VS_WATER (shaders.h) moves it
static float trackWaves();   // (below: the track's own swell size)
static float swellNow() { return (0.55f + 1.7f * seaNow()) * trackWaves(); }   // (2.9.9.16 bigger, and each track its own)
static float tideNow(float t) { return 0.22f * sinf(t * 6.2831853f / 180.0f); }
// 3.6.10.26 waves on a lake for the jetski's course (jetski.h sets them, a new set each lap, like Wave Race): two long
// crested trains inside an ellipse, full in its inner half and fading to nothing at its edge. VS_WATER and TES_WATER
// add the same (uLakeA, uLakeB, uLakeC), so what the jetski rides is what is drawn
// 3.6.10.52 four trains now: two swell sets (a0, a1: sines), the slow rolls (a2) and the fast rolls (a3), each roll a
// sharp crest with flat water behind and, doubled (d2, d3), a second crest close behind it. How much of each a place
// gets is the sea's kind there: the track's own (defK) and up to four zones (sea: x, z, radius, kind each), each full
// inside 70% of its radius and blending out to its edge. Kinds: 0 calm, 1 swell, 2 slow rolls, 3 fast rolls, 4 mixed
struct LakeWaves { float cx = 0, cz = 0, rx = 1, rz = 1, a0 = 0, kx0 = 0, kz0 = 0, w0 = 0, a1 = 0, kx1 = 0, kz1 = 0, w1 = 0;
    float a2 = 0, kx2 = 0, kz2 = 0, w2 = 0, a3 = 0, kx3 = 0, kz3 = 0, w3 = 0, d2 = 0, d3 = 0, defK = 1; float sea[16] = {}; };
static LakeWaves lakeW;
static V3 seaKind(float k) { return V3(1 - std::min(fabsf(k - 1), 1.0f), 1 - std::min(std::min(fabsf(k - 2), fabsf(k - 4)), 1.0f), 1 - std::min(std::min(fabsf(k - 3), fabsf(k - 4)), 1.0f)); }
static V3 seaWeights(float x, float z) {   // (VS_WATER seaZone: the same)
    const LakeWaves& L = lakeW; V3 w = seaKind(L.defK);
    for (int i = 0; i < 4; i++) { const float* s = L.sea + i * 4; float d = sqrtf((x - s[0]) * (x - s[0]) + (z - s[1]) * (z - s[1])), f = clampf((s[2] - d) / std::max(0.3f * s[2], 1.0f), 0, 1); f = f * f * (3 - 2 * f); if (f > 0) w = w + (seaKind(s[3]) - w) * f; }
    return w;
}
static float seaRoll(float a, float l, float D) { float sl = sinf(l), cl = cosf(l), s = 0.5f + 0.5f * sl, t = 0.5f + 0.5f * (0.2675f * sl + 0.9636f * cl), q = s * s * s * s * s, p = t * t * t * t * t; return a * (2 * q * s - 0.3f + D * 0.85f * (2 * p * t - 0.3f)); }
static float lakeMask(float x, float z) { const LakeWaves& L = lakeW; float dx = (x - L.cx) / L.rx, dz = (z - L.cz) / L.rz, q = dx * dx + dz * dz; if (q >= 1) return 0; float m = q < 0.5f ? 1.0f : 1 - (q - 0.5f) / 0.5f; return m * m * (3 - 2 * m); }
static float lakeCalm(float x, float z, float kx, float kz); static float lakeDepthK(float x, float z);   // (3.6.10.68, after W)
static float lakeH(float x, float z, float t) {
    const LakeWaves& L = lakeW; if (L.a0 == 0 && L.a1 == 0 && L.a2 == 0 && L.a3 == 0) return 0; float m = lakeMask(x, z); if (m <= 0) return 0;
    V3 k = seaWeights(x, z); float dk = lakeDepthK(x, z); k.x *= dk * lakeCalm(x, z, L.kx0, L.kz0); k.y *= dk * lakeCalm(x, z, L.kx2, L.kz2); k.z *= dk * lakeCalm(x, z, L.kx3, L.kz3);   // (3.6.10.68 the shallows and a shoal's lee: VS_WATER the same)
    return m * (k.x * (L.a0 * sinf(L.kx0 * x + L.kz0 * z - L.w0 * t) + L.a1 * sinf(L.kx1 * x + L.kz1 * z - L.w1 * t + 1.3f))
              + k.y * seaRoll(L.a2, L.kx2 * x + L.kz2 * z - L.w2 * t, L.d2) + k.z * seaRoll(L.a3, L.kx3 * x + L.kz3 * z - L.w3 * t, L.d3));
}
static float seaY(float x, float z, float t, float amp) {   // amp: how much swell there (world.h seaAmp: 0 at the shore)
    float a = swellNow() * amp, p0 = x * 0.0459f - z * 0.0337f - 0.744f * t + 0.6f, p1 = x * 0.0718f + z * 0.0539f - 0.938f * t, p2 = -x * 0.0459f + z * 0.1460f - 1.226f * t + 1.7f, p3 = x * 0.2594f - z * 0.0819f - 1.637f * t + 4.1f;
    float s = std::max(fabsf(x), fabsf(z)) < 800 ? 1.0f : 0.0f;   // (as VS_WATER: the short ones on the fine sheet only)
    return a * (0.50f * sinf(p0) + 0.32f * sinf(p1) + 0.13f * s * sinf(p2) + 0.05f * s * sinf(p3)) + tideNow(t) + lakeH(x, z, t);
}
// 3.6.10.34 a boat's wake, as a sum the game and every water shader work out alike, so what the jetski feels is what is
// drawn, on every machine. Its stern drops a point every STEP seconds; each spreads as a ring, a crest with a trough just
// inside it, at a third of the speed the ski had then (so the rings' edge is the classic V, about 19 degrees either side
// at any speed), starting at the hull's sides (so it peels off the back at once), fading as it spreads. A white trail of
// churned water runs from the stern along the points (FS_WATER: all 32 on a PC, every other on a phone or the web; the
// 360's lean shader every fourth). The
// shaders get the points newest first as (x, z, ring radius, height) and the stern as uWkHead
namespace wake {
static const int N = 32; static const float STEP = 0.2f, LIFE = 6.4f, R0 = 0.55f;   // (32 points a boat: 6.4 s of it, long enough to cross it again coming round)
// 3.6.10.36 one trail a boat (trail 0: yours; a water race's other riders the rest), so every jetski feels every wake
struct P { float x = 0, z = 0, t0 = -99, c = 0, a = 0; };
struct Trail { P pts[N]; int head = 0, made = 0; float sternX = 0, sternZ = 0, sternA = 0; };   // (stern: where its churned trail starts, and how strong)
static const int TRAILS = 12; static Trail trails[TRAILS]; static int made = 0;   // (made: points dropped by all, tests)
static unsigned gen = 1;   // (3.6.10.42 changes when any trail does: h's worked-out rings are then out of date)
static void drop(int t, float x, float z, float speed, float now) {
    gen++; Trail& tr = trails[t]; P& p = tr.pts[tr.head]; tr.head = (tr.head + 1) % N; tr.made++; made++;
    p.x = x; p.z = z; p.t0 = now; p.c = clampf(0.33f * speed, 1.2f, 7.0f); p.a = clampf(0.025f + 0.011f * speed, 0, 0.3f);
}
static void clear() { for (Trail& t : trails) t = Trail(); gen++; }
// trail t's k-th newest point now (k = 0 the newest): its ring radius and height; false when it has faded
static bool ring(int t, int k, float now, float& x, float& z, float& r, float& a, float* age = nullptr) {
    const Trail& tr = trails[t]; const P& p = tr.pts[((tr.head - 1 - k) % N + N) % N]; float ag = now - p.t0;
    if (ag < 0 || ag >= LIFE || p.a <= 0) return false;
    r = R0 + p.c * ag; float f = 1 - ag / LIFE; a = p.a * f / (1 + 0.06f * r); x = p.x; z = p.z; if (age) *age = ag; return true;
}
static bool ring(int k, float now, float& x, float& z, float& r, float& a) { return ring(0, k, now, x, z, r, a); }   // (yours)
// one ring's height at distance d (FS_WATER and lean_shaders' wk() are this)
// 3.6.10.43 exp(-u*u) from a table (u to 8, 128 steps a unit, straight between them): expf is slow on the 360's in-order
// cores and this is asked for every ring near every hull patch, many times a frame
static float gTab[1026]; static bool gMade = false;
static inline float gauss(float u) { if (!gMade) { for (int i = 0; i < 1026; i++) { float x = i / 128.0f; gTab[i] = expf(-x * x); } gMade = true; }
    float x = fabsf(u) * 128.0f; if (x >= 1024.0f) return 0; int i = (int)x; float f = x - i; return gTab[i] + (gTab[i + 1] - gTab[i]) * f; }
static float profile(float d, float r, float a) { float w = 0.5f + 0.08f * r, u = (d - r) / w, v = u + 1.4f; return a * (gauss(u) - 0.45f * gauss(v)); }
// the wakes' height there: every trail, but trail `own`'s points only once they are minAge old (a boat leaves out its own
// newest: it would ride on itself)
// 3.6.10.42 every ring is worked out once a moment (h is asked for each patch of every hull, ten hulls, 120 times a
// second: the 360 ran a water race at a few frames a second), with a box round each trail's rings, so a trail nowhere
// near is passed over whole; a ring under 3 mm high (the old, wide, faded ones) is left out
struct RC { float x, z, r, a, ag; };
static RC rc[TRAILS][N]; static int rn[TRAILS]; static float bx0[TRAILS], bx1[TRAILS], bz0[TRAILS], bz1[TRAILS]; static float rcNow = -1e30f; static unsigned rcGen = 0;
static void prepare(float now) {
    if (now == rcNow && gen == rcGen) return; rcNow = now; rcGen = gen;
    for (int t = 0; t < TRAILS; t++) { rn[t] = 0; if (!trails[t].made) continue; bx0[t] = bz0[t] = 1e30f; bx1[t] = bz1[t] = -1e30f;
        for (int k = 0; k < N; k++) { RC& c = rc[t][rn[t]]; if (!ring(t, k, now, c.x, c.z, c.r, c.a, &c.ag)) break; if (c.a < 0.003f) continue; rn[t]++;   // (under 3 mm high: old, wide and flat; nothing to feel)
            float e = c.r + 4; bx0[t] = std::min(bx0[t], c.x - e); bx1[t] = std::max(bx1[t], c.x + e); bz0[t] = std::min(bz0[t], c.z - e); bz1[t] = std::max(bz1[t], c.z + e); } }
}
// a hull's patches all lie within R of its middle: the rings whose crest can reach that circle are picked out once a
// step (focus), and its patches sum only those, in the same order (a ring left out has nothing within 4 m of any of them)
static const RC* cand[TRAILS * N]; static int candN = 0; static bool fOn = false; static float fX = 0, fZ = 0, fR = 0, fNow = 0; static int fOwn = -1;
static void focus(float x, float z, float R, float now, int own, float minAge) {
    prepare(now); candN = 0; fOn = true; fX = x; fZ = z; fR = R; fNow = now; fOwn = own;
    for (int t = 0; t < TRAILS; t++) { if (!rn[t] || x < bx0[t] - R || x > bx1[t] + R || z < bz0[t] - R || z > bz1[t] + R) continue;
        for (int k = 0; k < rn[t]; k++) { const RC& c = rc[t][k]; if (t == own && c.ag < minAge) continue;
            float dx = x - c.x, dz = z - c.z, d = sqrtf(dx * dx + dz * dz); if (fabsf(d - c.r) < 4 + R) cand[candN++] = &c; } }
}
static void unfocus() { fOn = false; }
static float h(float x, float z, float now, int own = -1, float minAge = 0) {
    if (fOn && now == fNow && own == fOwn && (x - fX) * (x - fX) + (z - fZ) * (z - fZ) <= fR * fR) { float s = 0;
        for (int i = 0; i < candN; i++) { const RC& c = *cand[i]; float dx = x - c.x, dz = z - c.z; if (fabsf(dx) > c.r + 4 || fabsf(dz) > c.r + 4) continue; float d = sqrtf(dx * dx + dz * dz); if (fabsf(d - c.r) < 4) s += profile(d, c.r, c.a); }
        return s; }
    prepare(now); float s = 0;
    for (int t = 0; t < TRAILS; t++) { if (!rn[t] || x < bx0[t] || x > bx1[t] || z < bz0[t] || z > bz1[t]) continue;
        for (int k = 0; k < rn[t]; k++) { const RC& c = rc[t][k]; if (t == own && c.ag < minAge) continue;
            float dx = x - c.x, dz = z - c.z; if (fabsf(dx) > c.r + 4 || fabsf(dz) > c.r + 4) continue; float d = sqrtf(dx * dx + dz * dz); if (fabsf(d - c.r) < 4) s += profile(d, c.r, c.a); } }
    return s;
}
// --wakeline X0 Z0 X1 Z1 (tests): a boat passed from X0 Z0 to X1 Z1 at 18 m/s just before, its wake (the last trail) left in the water
static float lineX0 = 0, lineZ0 = 0, lineX1 = 0, lineZ1 = 0; static bool cliLine = false;
static void layLine(float now) {
    float dx = lineX1 - lineX0, dz = lineZ1 - lineZ0, L = sqrtf(dx * dx + dz * dz), sp = 18; int n = std::min(N, (int)(L / (sp * STEP)) + 1);
    for (int i = 0; i < n; i++) { float u = n > 1 ? (float)i / (n - 1) : 0; drop(TRAILS - 1, lineX0 + dx * u, lineZ0 + dz * u, sp, now - (n - 1 - i) * STEP); }
}
}   // namespace wake
static float boltT = 4, boltFlash = 0;
static const int LAPS = 3, NAI = 9, NPAINT = 8;   // nine opponents: ten cars on the grid

// ------------------------------------------------------------------ cars
#include "carspec.h"
static const int NCARS = NALLCARS;
#ifdef __EMSCRIPTEN__
static const bool WEBGAME = true;    // 3.0 the game in a web page (see docs/WEB.md)
#else
static const bool WEBGAME = false;
#endif   // (every car: the five built in and any added with tools/blender/fcf_car.py)
static const V3 PAINTS[NPAINT] = { {0.75f,0.03f,0.03f},{0.03f,0.16f,0.75f},{0.95f,0.62f,0.02f},{0.03f,0.42f,0.14f},{0.85f,0.85f,0.88f},{0.02f,0.02f,0.025f},{0.42f,0.05f,0.60f},{1.0f,0.80f,0.35f} };
static const char* PAINT_NAMES[NPAINT] = { "RED", "BLUE", "YELLOW", "GREEN", "WHITE", "BLACK", "PURPLE", "GOLD CHROME" };

#include "cars.h"
#include "model.h"   // cars made in Blender (tools/blender/fcf_model.py)
static void buildKey(MB& m) {
    V3 w(1, 1, 1); const int N = 12;
    for (int i = 0; i < N; i++) { float a = i * 2 * M_PI / N; m.box(cosf(a) * 0.30f, 0, 0.10f, 0.05f, 0, 0, 0, w, 1, w, 1); }
    m.v.clear(); m.idx.clear();
    for (int i = 0; i < N; i++) {   // bow ring in the XY plane
        float a0 = i * 2 * M_PI / N, a1 = (i + 1) * 2 * M_PI / N;
        for (int k = 0; k < 4; k++) {
            float r0 = (k == 0 || k == 3) ? 0.36f : 0.22f, r1 = (k == 0 || k == 1) ? 0.36f : 0.22f, z0 = (k == 0 || k == 1) ? -0.06f : 0.06f, z1 = (k == 1 || k == 2) ? 0.06f : -0.06f;
            if (k == 0) { r0 = 0.36f; r1 = 0.36f; z0 = -0.06f; z1 = 0.06f; } if (k == 1) { r0 = 0.36f; r1 = 0.22f; z0 = 0.06f; z1 = 0.06f; }
            if (k == 2) { r0 = 0.22f; r1 = 0.22f; z0 = 0.06f; z1 = -0.06f; } if (k == 3) { r0 = 0.22f; r1 = 0.36f; z0 = -0.06f; z1 = -0.06f; }
            m.quad(V3(cosf(a0) * r0, 0.55f + sinf(a0) * r0, z0), V3(cosf(a1) * r0, 0.55f + sinf(a1) * r0, z0), V3(cosf(a1) * r1, 0.55f + sinf(a1) * r1, z1), V3(cosf(a0) * r1, 0.55f + sinf(a0) * r1, z1), w, 1);
        }
    }
    m.abox(V3(0, -0.15f, 0), V3(0.065f, 0.45f, 0.05f), w, 1);
    m.abox(V3(0.15f, -0.50f, 0), V3(0.10f, 0.06f, 0.045f), w, 1); m.abox(V3(0.12f, -0.30f, 0), V3(0.07f, 0.05f, 0.045f), w, 1);
}

struct Car {
    int type = 0, paint = 0; V3 pos, vel; float yaw = 0, pitch = 0, roll = 0, lean = 0, pitchV = 0, steer = 0, wheelRot = 0, vf = 0, slip = 0, yawRate = 0;
    float heave = 0, heaveV = 0, squat = 0, accS = 0, prevVf = 0, droop = 0, slipF = 0, slipR = 0, landT = 0, brakeS = 0, nitro = 1, boost = 0;
    float squatV = 0, leanV = 0, hbK = 0, accB = 0;   // (accB: the push or brake the body feels, quicker than accS)   // 3.6.10.66 the body on springs (it rocks back as the brakes come off); the handbrake's hold on the rear, eased on and off
    bool nitroLock = false; float wy[4] = {}, ride = 0;   // each wheel's suspension travel to reach the ground under it, and the body's share of it (drawing only)
    bool grounded = true, dead = false, sunk = false, braking = false, wheelspin = false, offroad = false, wet = false, afloat = false; float deadT = 0, airT = 0, floatT = 0;   // (3.6.10.23 afloat: the sea carries it; floatT: for how long)
    // AI / race bookkeeping
    float stot = 0, lat = 0, latT = 0, speed = 0, aiTop = 60, progress = 0, finishT = -1; int lap = 0, nextCp = 0;
    bool brOn = false; int brK = 0; float bu = 0, brBase = 0;   // a bot on an alternate route: which one, metres along it, and the lap's start in stot
    float shield = 0;                              // seconds of shield left (any car)
    float aiLatV = 0, aiHead = 0, aiPassT = 0; int aiPassing = -1, aiPassSide = 0;   // 2.9.1 a computer driver: how fast it moves across the road, its nose's angle off the road from that, whom it is going round, which side, and how long it keeps that lane
    float latV = 0, wob = 0, wobV = 0;             // a bot knocked sideways: drift across the road (m/s), and a yaw wobble that springs back
    int botAmmo = 0, botRLap = -99, botSLap = -99, botShields = 0; float botFireCD = 0;   // (2.9.9.15 botShields: one a lap, raised against a rocket)   // a bot's rockets: how many, the lap it last took a crate, time till it may fire
    float hp = 100;   // shot damage on foot: a car with no hp left is wrecked
    mutable float heat = 0, heatT = -1;   // 5.8.1 the engine's warmth, 0 cold to 1 hot, and when it was last reckoned (drawing only: the heat views)
    bool hardKnock = false;   // 2.9.4 a computer driver drifting from a hard knock (it may leave the road), not a nudge
    float hurtShow = 0, offT = 0;   // 2.9.2 a computer driver: seconds its health bar stays up after a knock; how long it has been off the road
};
struct Input { float steer = 0, gas = 0, brake = 0, lean = 0;   /* (3.6.10.32 lean: the jetski rider's weight, -1 back .. 1 forward: left stick up and down, I and K) */ bool hb = false, nitro = false, fire = false, pedal = false; };   // pedal: the throttle came from an analog trigger (part way holds a lower speed)

// ------------------------------------------------------------------ particles
#ifdef FCF_GFX_XSDK
static const float RAIN_MINW = 0.0017f, RAIN_LEN = 1.25f, RAIN_V = 0.12f;   // rain streaks on the 360: wider, longer, shown their whole length
#else
static const float RAIN_MINW = 0.0011f, RAIN_LEN = 1.0f, RAIN_V = 1.0f;
#endif
struct Particle { V3 p, v; float life, maxLife, size, grow; V3 col; float a, add, seed, buoy, stretch; };   // stretch > 0: drawn as a streak along its velocity, not a billboard
static std::vector<Particle> parts; static Rng partRng;   // (a particle's own dice: smoke and sparks must never change the race's)
static void spawn(V3 p, V3 v, float life, float size, float grow, V3 col, float a, float add = 0, float buoy = 0.6f, float stretch = 0) {
    if (parts.size() > 5200) return; parts.push_back({ p, v, life, life, size, grow, col, a, add, partRng.f(), buoy, stretch });
}

// ------------------------------------------------------------------ audio
#include "audio.h"

// ------------------------------------------------------------------ game state
enum State { TITLE, CARSEL, TRACKSEL, RACE, PAUSED, RESULTS, NETJOIN, NETLOBBY, OPTS, EDIT, EVEDIT, GARAGE, CAMPMAP };   // CAMPMAP (3.6.10.40): the campaign's district map (campaign.h)   // GARAGE (2.9.8.3): a track's garage, its five races (career.h)   // EVEDIT: the event editor (fcfedit)   // OPTS: the options screens (controls, video)
static State state = TITLE;
static World W;
// 3.6.10.68 the calm behind a shoal (shaders.h shelter(), the same sums). How much a shoal shelters: the shallower the more,
// rocks and reefs a little more than sand. The four nearest you each frame are the ones the water shader is given, and these
// sums use the same four, so what you see and what your jetski rides agree
static float shoalSel[4][6] = {};   // middle x z, half its length along it x z, half-width, how much it shelters
static float shoalStrength(const float* s) { return clampf((1.8f - s[5]) / 1.5f, 0.1f, 0.92f) * (s[6] < 0.5f ? 0.9f : 1.0f); }
static void pickShoals(V3 at) {
    for (auto& q : shoalSel) for (float& v : q) v = 0;
    if (!W.def || W.def->shoals.empty()) return; const std::vector<float>& S = W.def->shoals; int n = (int)S.size() / 7, idx[8]; float dd[8];
    for (int i = 0; i < n && i < 8; i++) { idx[i] = i; dd[i] = (S[i * 7] - at.x) * (S[i * 7] - at.x) + (S[i * 7 + 1] - at.z) * (S[i * 7 + 1] - at.z); }
    for (int i = 0; i < n && i < 8; i++) for (int j = i + 1; j < n && j < 8; j++) if (dd[idx[j]] < dd[idx[i]]) std::swap(idx[i], idx[j]);
    for (int i = 0; i < 4 && i < n; i++) { const float* s = &S[idx[i] * 7]; float h = s[2] * 0.5f; shoalSel[i][0] = s[0]; shoalSel[i][1] = s[1]; shoalSel[i][2] = sinf(s[3]) * h; shoalSel[i][3] = cosf(s[3]) * h; shoalSel[i][4] = s[4]; shoalSel[i][5] = shoalStrength(s); }
}
static float shoalCalm(const float* q, float x, float z, float ux, float uz) {
    if (q[5] <= 0) return 1; float vx = -uz, vz = ux, rx = x - q[0], rz = z - q[1], t = rx * ux + rz * uz, b = fabsf(rx * vx + rz * vz), hs = fabsf(q[2] * vx + q[3] * vz) + q[4];
    float al = smooth(-q[4], 0, t) * (1 - smooth(60, 250, t)), la = 1 - smooth(hs * 0.7f, hs + 0.25f * std::max(t, 0.0f) + 12, b); return 1 - q[5] * al * la;
}
static float lakeCalm(float x, float z, float kx, float kz) { float l = sqrtf(kx * kx + kz * kz); if (l < 1e-5f) return 1; float r = 1; for (auto& q : shoalSel) r *= shoalCalm(q, x, z, kx / l, kz / l); return r; }
static float lakeDepthK(float x, float z) { return W.rollDepthK(x, z); }
float World::swellShelter(float x, float z) const {   // (the swell's way, fixed: mostly +x. Every shoal, baked into the water's mesh)
    if (!def || def->shoals.empty()) return 1; float r = 1;
    for (size_t k = 0; k + 6 < def->shoals.size(); k += 7) { const float* s = &def->shoals[k]; float h = s[2] * 0.5f, q[6] = { s[0], s[1], sinf(s[3]) * h, cosf(s[3]) * h, s[4], shoalStrength(s) }; r *= shoalCalm(q, x, z, 0.988f, -0.156f); }
    return r;
}
static float trackWaves() { return W.def ? W.def->waves : 1.0f; }
static float seaNearShore() { float x = 1500; while (x > 0 && W.seaAmp(x, 0) > 0) x -= 5; return W.seaAmp(x + 60, 0); }   // (tests: the swell's weight 60 m off the shore, east of the middle)
static Car player, ai[NAI];
static Mesh carMesh[NCARS], wheelMesh, keyMesh;
static Mesh carWheel[NCARS][2];               // a Blender car's own wheel: [0] the +X side, [1] mirrored for -X
static gfx::Tex carTex[NCARS] = {}, whiteTex = 0;   // its baked shading (unit 9; white: none)
static Prog pGrass, pWorld, pCar, pSky, pWater, pPart, pDepth, pUI;
static Prog pGbuf;   // 3.6.10.73 the ray-tracing G-buffer (rt.h; FCF_RT builds)
static gfx::Target refrFBO = 0; static gfx::Tex refrTex = 0, refrDep = 0;   // 3.6.10.13 what is behind the sea, for its refraction (HIGH, OpenGL 4.x)
static gfx::Target camDepFBO = 0; static gfx::Tex camDep = 0;   // 3.6.10.56 the scene's depth each frame, for motion blur and depth of field (OpenGL 4.x)
#if !defined(FCF_GLES) && !defined(FCF_GFX_XSDK) && !defined(__EMSCRIPTEN__)
static bool depthCopyOK() { return gl4on; }
#else
static bool depthCopyOK() { return false; }
#endif
static Prog pCarT;     // 3.6.10.24 the cars' bodies tessellated (HIGH, OpenGL 4.x)
static Prog pWaterT;   // 3.6.10.3 the sea tessellated, with the simulated ripples (HIGH, OpenGL 4.x)
#ifdef FCF_XENOS_LEAN
static Prog pGround, pRoad, pRoadWet, pWall, pMisc, pGroundN, pRoadN, pRoadWetN, pWallN, pMiscN;   // (3.3 ...N: the night programs, with the headlights)
// (the 360's own world shaders, one per kind of surface: xenon/lean_shaders.py)
static Prog pSkySpace;   // 3.3 the space sky
static Prog pSlime, pPlanet;   // the space track's see-through road and its planet (xenon/lean_shaders.py)
#endif
static UI ui;
static gfx::Target shadowFBO = 0, cubeFBO = 0; static gfx::Tex shadowTex = 0, cubeTex = 0, cubeDepth = 0; static gfx::Buf partBuf = 0;   // shadow map, reflection cube, particles (and anything else drawn as L_PART triangles)
#ifdef FCF_GFX_XSDK  // keep each eDRAM pass within Xenos's 2048-tile memory
static const int CUBE = 64, SHADOW = 512, CUBE_FACES = 1;
#elif defined(FCF_MOBILE)   // phones (and `make gles`, which tests the same settings): smaller shadow and reflection maps, one reflection face a frame
static const int CUBE = 128, SHADOW = 1024, CUBE_FACES = 1;
#else
static const int CUBE = 256, SHADOW = 2048, CUBE_FACES = 2;
#endif
enum DrawMaskBits { DM_SKY=1, DM_TERRAIN=2, DM_PROPS=4, DM_WATER=8, DM_CARS=16, DM_EFFECTS=32, DM_UI=64, DM_SINGLE_CAR=128, DM_WRECKAGE=256 };
#ifndef DRAW_MASK
#define DRAW_MASK 383
#endif
static M4 lightVP;
// 3.7.1 the far shadow map (the user: a line across the grass where the sunlight starts, just past the bonnet). The sun's
// shadow map covers ~105 m round the car (46 m on foot); past it everything was sunlit, so in a hill's or a building's
// shadow the light switched on in a line. A second map, coarse (0.4 m a texel) and 840 m across round where you look,
// takes over where the near one ends. A PC only (FCF_HIGH shaders); on unit 3, the menu font's, free while the scene is drawn
#if !defined(FCF_GFX_XSDK) && !defined(FCF_MOBILE) && !defined(__EMSCRIPTEN__) && !defined(__ANDROID__) && !defined(FCF_GLES)
#define FCF_FAR_SHADOW 1
#endif
static gfx::Target farFBO = 0; static gfx::Tex farTex = 0; static M4 lightVPFar; static bool farOn = false, g_noFar = false;
static const float FAR_R = 420.0f;
static float T = 0, raceT = 0, countdown = 0, timeLeft = 0, lapStart = 0, bestLapRace = 0, lastLap = 0, msgT = 0, wrongT = 0, shake = 0, resultsT = 0;
static char msg[96] = ""; static V3 msgCol(1, 1, 1);
static int selLaps = LAPS;   // laps for an offline race (1..9), chosen on the track screen
static int selWeather = W_CLEAR, selRow = 0, weatherOf[MAXT] = {};
static int titleSel = 0, titlePage = 0, brRow = 0;   // 5.0 the front menu: 0 RACING, 1 BATTLE ROYALE; page 1: the battle royale's menu (brRow: its row)
static int selCourse = 0;   // 5.0 the course raced on the track: 0 the road, 1 gravel, 2 the rally circuit (World::setCourse)
static int selCar = 0, selPaint = 0, selTrack = 0, selMode = 0, camMode = 0, aiFinished = 0, finalPlace = 0, place = 1, gear = 1, cubeFace = 0, frameNo = 0;
static bool noSave = false; static float maxAir = 0; static int gasOnly = 0;
#ifdef FCF_GFX_XSDK
static int xsdkPasses = 0;   // debug bring-up: 0 direct, 1 post, 2 shadows, 3 reflection cube
#else
static int xsdkPasses = 3;
#endif
static const int NMODES = 6;   // 0 race, 1 roam, 2 rampage (race with guns, then the showdown), 3 championship (four rampage races), 4 manic, 5 career (2.9.8.3: a track's garage and its five races)
// Manic (2.5; 2.6.1: against your own ghost): a time trial, your laps against the clock, alone on the track from the
// middle of the start line. A see-through ghost car drives your best lap on this track (kept in the save's .ghostN file,
// recorded 20 times a second) in step with your lap; no rockets or shields, nobody fires, no countdown clock. Each lap's
// time, the split at each checkpoint against your best lap, and the best total for that track and lap count (.trial)
struct GhostS { float x, y, z, yaw, pitch, roll; };
static std::vector<GhostS> ghostCur, ghostBest; static float ghostBestT = 0; static int ghostTrack = -1;
static bool trialMode = false;
// how far into its lap the ghost was where you are now (seconds), searching near `hint` (its own clock): -1 none
static float ghostTimeAt(float x, float z, float hint) {
    if (ghostBest.size() < 20) return -1; int c = (int)(hint * 20), best = -1; float bd = 1e18f;
    for (int k = std::max(0, c - 200); k < std::min((int)ghostBest.size(), c + 200); k++) { float dx = ghostBest[k].x - x, dz = ghostBest[k].z - z, d = dx * dx + dz * dz; if (d < bd) { bd = d; best = k; } }
    return best >= 0 && bd < 30 * 30 ? best / 20.0f : -1;
} static std::vector<float> trialLaps; static float trialSplit[8] = {}, trialBestSplit[8] = {}, trialRecord = 0; static bool trialNewRecord = false;
static void miniReset();   // minis.h
static bool delAsk = false;   // the track screen is asking whether to delete the custom track shown
static std::vector<std::pair<std::string, unsigned>> customKeysSaved;   // from the config: keys found on custom tracks, by file name (applied once they are loaded)
static bool cliSurvey = false;   // --survey: print where a track has open sea and tall buildings by the road (making event files), and quit
static std::string cliEvScript; static bool cliEvEdit = false;   // --evedit: straight into the event editor
// 2.9.9.9 fcfedit: the whole editor. It opens on the track screen, the hub: F4 the track editor (a built-in track in
// place, SHIFT+F4 a copy), F6 a new track, F7 the track's events, ENTER a test drive; F7 in either editor opens the other
static const bool edApp =
#ifdef FCF_EVEDIT_APP
    true;
#else
    false;
#endif
static bool cliCacheFill = false, cliFromServer = false;   // 3.6.9 --cachefill, --fromserver
static std::string cliTrackFile, cliEdScript; static bool cliEdit = false, cliEdNew = false, cliEdCopy = false; static int cliEdTool = 0;   // --trackfile, --edit, --edtool
static bool champOn = false, champDone = false, cliChamp = false; static int champRound = 0; static int champPts[NAI + 1];   // championship: running, all four rounds done, round 0-3, points (0: you, 1 + k: ai[k])
static const int CHAMP_COURSE[4] = { 0, 1, 2, 0 };   // (5.0 the road, gravel, the rally, the road)
static const int CHAMP_TRACK[4] = { 0, 1, 2, 3 }, CHAMP_LAPS[4] = { 1, 2, 2, 3 }, CHAMP_PTS[10] = { 25, 18, 15, 12, 10, 8, 6, 4, 2, 1 };
static bool rampage = false, showdownOn = false;
#include "fighter.h"
static int cliCampD = -1, cliCampE = 0;   // (3.6.10.40 --camp D E)
static bool exploreMode = false, timeUp = false, chromeUnlocked = false, quit = false, debugTop = false, autoDrive = false, hideUI = false;
static float rpm = 0, camYaw = 0, topH = 900; static V3 camPos, camTgt; static float camFovNow = 62, camAspNow = 16.0f / 9; static bool camInit = false, fixedCam = false;
static unsigned keysGot[MAXT] = {}; static float bestLap[MAXT] = {};
static plat::Pad* pad = nullptr;
static bool netRace = false; static int raceLaps = LAPS; static M4 lastVP;   // online race in progress; laps this race; last view-projection (name tags)
static void champRaceEnd(); static void champShowdownEnd(); static void champBegin(); static void champAdvance(bool quit); static void champBar(); static void champDraw();
static void netHitMe(); static void netHitBot(int id); static void remoteWreck(const Car& c);   // called by the net client: a rocket hit us / another player blew up
#include "netclient.h"
static_assert(net::TRACKS == NTRACKS, "server and client disagree on the number of tracks");
#ifndef FCF_XENOS_LOD_NEAR
#define FCF_XENOS_LOD_NEAR 120
#endif
#ifndef FCF_XENOS_LOD_FAR
#define FCF_XENOS_LOD_FAR 300
#endif
#ifndef FCF_XENOS_LOD_ULTRA
#define FCF_XENOS_LOD_ULTRA 600
#endif
#ifndef FCF_XENOS_ROAD_LOD0
#define FCF_XENOS_ROAD_LOD0 120
#endif
// feel: camera springs, screen effects, gear-shift cut, skid marks
static float frameDt = 1 / 60.f, slowT = 0, flashT = 0, caT = 0, fovKick = 0, shiftCut = 0, camRoll = 0, camLag = 0, camDip = 0, camDipV = 0, gasHold = 0, whooshCD[NAI] = {};
// 3.6.10.52 the landing thud (the user: a very subtle shake when a car or a jetski hits the surface): a stiff spring the
// camera rides, about 9 Hz, so a landing knocks it down a few cm and rolls it a fraction of a degree, two or three
// bounces gone in a third of a second (update.h steps it, hud.h adds it to the chase view and the rider's)
static float camThud = 0, camThudV = 0, camThudR = 0, camThudRV = 0; static int camThuds = 0;
// 3.6.10.60 the camera's moments (the user: make the camera add to the feel): a wreck near you is seen from the side for
// a beat (crashCam, real seconds left; crashAt where; crashSide which side), a long jump eased back and up looking at
// the landing (camAir), a slide shown from its outside (camSlide), a wall between camera and car pulled in front of
// (camPull: how much nearer). Camera only: the race runs exactly as before (its slow motion is the wreck's own, as ever)
static float crashCam = 0, crashSide = 1, camAir = 0, camSlide = 0, camPull = 0; static V3 crashAt; static int crashCams = 0, camPulls = 0;
static void camKick(float imp, float side) { if (imp < 2.5f) return; camThuds++; camThudV -= clampf((imp - 2.5f) * 0.22f, 0, 2.2f); camThudRV += side * clampf((imp - 2.5f) * 0.045f, 0, 0.45f); }
static V3 flashCol(1, 1, 1);
static std::vector<float> marks; static bool marksDirty = false, markOn[2] = { false, false }; static V3 markLast[2]; static gfx::Buf markBuf = 0;
static gfx::Target sceneFBO = 0, resFBO = 0, blFBO[2] = {}; static gfx::Tex sceneCol = 0, sceneDep = 0, resTex = 0, blTex[2] = {}; static int postW = 0, postH = 0;
static Prog pMark, pPost, pGlass;   // pGlass: the undersea tunnel's glass
static std::vector<float> cliGroundAt;   // (3.6.10.66 --groundat)
static float facadeMs = 0;   // (3.6.10.66 how long drawing the façades took)
static Prog pVol, pVolC; static bool volPass = false, volPassOff = false; static int volFrames = 0;   // 3.6.10.66 the volumetric fog pass (PC, HIGH): its programs, whether this frame's main view has it, --novolfog, frames drawn with it
// test instrumentation (see docs/TESTING.md)
static struct Metrics {
    float maxBeta = 0, maxSlipF = 0, maxSlipR = 0, maxSpeed = 0, dist = 0, heading = 0, maxYawRate = 0, simT = 0, boostT = 0, minNitro = 1;
    float floatSecs = 0;   // (3.6.10.23 how long the player's car has floated)
    int wrecks = 0, sinks = 0, camOffAxis = 0, bigAirs = 0, boosts = 0, rocketsFired = 0, rocketHits = 0, rocketWrecks = 0, rocketDmg = 0, aiAtMinis = 0, aiAtWardens = 0, aiShieldsUp = 0, aiMiniKills = 0, pickups = 0, resets = 0, aiBranch = 0,
        shields = 0, shieldSaves = 0, aiShields = 0, aiShieldSaves = 0, aiCrates = 0, aiRocketsFired = 0, aiRocketHits = 0, rocketsAtMe = 0,
        bumps = 0, stomps = 0;
    float maxShove = 0, maxWob = 0, mechFootErr = 0;
    float maxWrongT = 0;
    float maxDeck = 0, maxGap = 0, offroadT = 0, gridDrift = 0;
} tm;
struct ScriptKey { float t; float steer, gas, brake; bool hb, nitro; };
static std::vector<ScriptKey> script; static bool simMode = false;
static std::vector<V3> waypoints; static size_t wpNext = 0; static float wpSpeed = 14;   // --waypoints: drive through a list of points
static void rumble(float s, int ms) { if (pad) plat::padRumble(pad, (uint16_t)(clampf(s, 0, 1) * 65535), (uint16_t)(clampf(s, 0, 1) * 45000), ms); }
static void addMark(int w, V3 p, float alpha) {
    if (markOn[w]) {
        V3 d = p - markLast[w]; float l = len(d); if (l < 0.35f) return;
        if (l < 4) {
            V3 sd = norm(cross(V3(0, 1, 0), d)) * 0.14f, a = markLast[w]; V3 q[6] = { a - sd, a + sd, p + sd, a - sd, p + sd, p - sd }; static const float u[6] = { -1, 1, 1, -1, 1, -1 };
            for (int k = 0; k < 6; k++) { float v[11] = { q[k].x, q[k].y, q[k].z, u[k], 0, 0.012f, 0.012f, 0.014f, alpha, 0, 0 }; marks.insert(marks.end(), v, v + 11); }
            if (marks.size() > 66u * 6000) marks.erase(marks.begin(), marks.begin() + 66 * 1500);
            marksDirty = true;
        }
    }
    markLast[w] = p; markOn[w] = true;
}

#ifdef __ANDROID__
// the app's own private folder: no permission needed, removed when the app is uninstalled
static std::string savePath() { const char* h = plat::internalStorage(); return std::string(h ? h : ".") + "/fogcityfury.sav"; }
#elif defined(_WIN32)
static std::string savePath() { const char* h = getenv("APPDATA"); if (!h) h = getenv("USERPROFILE"); return std::string(h ? h : ".") + "\\fogcityfury.sav"; }
// ask laptops with two GPUs for the fast one
extern "C" { __declspec(dllexport) unsigned long NvOptimusEnablement = 1; __declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1; }
#else
static std::string savePath() { const char* h = getenv("HOME"); return std::string(h ? h : ".") + "/.fogcityfury.sav"; }
#endif
// ---- custom tracks: .fcft files (trackfile.h) in a folder next to the save file ----
#include "trackfile.h"
static std::string tracksDirOverride; static bool navWalkPending = false;
static std::string tracksDir() {
    if (!tracksDirOverride.empty()) return tracksDirOverride;
#if defined(FCF_GFX_XSDK)
    return ".";   // (2.9.9.21 the 360: beside its save file, no folder of their own: trackfile.h)
#elif defined(__ANDROID__)
    const char* h = plat::internalStorage(); return std::string(h ? h : ".") + "/tracks";
#elif defined(_WIN32)
    const char* h = getenv("APPDATA"); if (!h) h = getenv("USERPROFILE"); std::string d = std::string(h ? h : ".") + "\\fogcityfury"; trackMkdir(d); return d + "\\tracks";
#else
    const char* h = getenv("HOME"); std::string d = std::string(h ? h : ".") + "/.fogcityfury"; trackMkdir(d); return d + "/tracks";
#endif
}
#include "serverlist.h"   // the server list on the online screen: lookups, asking each server what it runs, joining
#include "settings.h"   // settings (key bindings, video and effects options, fogcityfury.cfg), the touch-screen layout, the save file
#include "driveprobe.h"   // 3.6.8 can built tracks be kept on the drive, and how fast (the track cache's first step)
#include "trackcache.h"   // 3.6.9 built tracks kept on the drive and read instead of built
#include "radio.h"   // 2.9.9.6 internet radio in the races
namespace director { static void reset(); static void placeWardens(); static void placePickups(); }
namespace fall { static bool collapse(V3 at); static void reset(); static bool fallen(int lot); static int spare(); }   // (collapse.h)
namespace dolphin { static bool spawn(V3 at, V3 to, float k); static void reset(); static bool hitLine(V3 o, V3 d, float maxT, float& t, int& idx); static void laugh(int idx, V3 at); static void blastAt(V3 p, float r); static bool firstAt(V3& p); }   // (dolphin.h)
namespace polar { static void blastAt(V3 p, float rad); static int count(); static V3 posOf(int k); }
namespace sandel { static void blastAt(V3 p, float rad); static int count(); static V3 posOf(int k); }   // (elemental.h)
namespace cactus { static void blastAt(V3 p, float rad); static int count(); static V3 posOf(int k); static bool hitLine(V3 o, V3 d, float maxT, float& t); static void shot(float dmg, V3 where); static void now(); }   // (3.6.10.52 cactus.h)
namespace eyes { static void blastAt(V3 at, float rad); static int count(); static V3 posOf(int k); static bool hitLine(V3 o, V3 d, float maxT, float& t, int& k, bool& pup); static void hurt(int k, float dmg, bool pup, bool mine); }   // (eyeball.h)   // (ice.h)
namespace jetdrop { static void spawn(V3 roof, V3 land, int n, bool stay = false, int gun = 0); static void reset(); static bool hitLine(V3 o, V3 d, float maxT, float& t, int& idx); static void hurt(int idx, float dmg, V3 dir, bool mine = true); static void blastAt(V3 p, float r, float dmg, bool mine = true); static bool firstAt(V3& p); static V3 posOf(int idx); static int downedCount(); static int count(); }   // (jetdrop.h)   // (events.h, after combat.h: a race start resets the scripted events)
static float aiDmgTaken = 0, aiOffT = 0; static int aiDmgWrecks = 0, aiCrashes = 0;   // test metrics
static int cliKnockK = -1; static float cliKnockJ = 0;
static int aiPasses = 0; static float aiHeadErr = 0, aiLatMax = 0; static long aiHeadErrN = 0;   // (tests) overtakes; how far a driver's nose is off the way it moves; the fastest it crossed the road
#include "watersim.h"   // 3.6.10.3 the sea's ripples simulated on the graphics card (HIGH, OpenGL 4.x)
namespace q2mon { static void step(float dt); static void draw(const M4& VP, V3 cam); static int count(); static bool alive(int k); static bool isFoe(int k); static V3 posOf(int k); static float midOf(int k); static bool hitLine(V3 o, V3 d, float maxT, float& t, int& k); static void hurt(int k, float dmg, V3 dir, bool mine); static void blastAt(V3 p, float r, float dmg); }   // (4.6 q2mon.h: Quake 2's monsters, items and barrels)
static void physBlast(V3 p, float r); static bool physHitLine(V3 o, V3 d, float maxT, float& t, float dmg);   // (physobj.h)
#include "combat.h"   // wreckage and debris, crates, shields, the multiplayer race start and leave, splashes, explosions, rockets
#include "events.h"   // the race director: scripted events from a track's event file
#include "collapse.h"   // buildings that come down (a rocket aimed at one, or an event's cue)
#include "desert.h"     // 2.9.9.17 the desert's dust devils
#include "dolphin.h"   // dolphins: pods that roam the sea, and leaps (Tarnyloo's Dolphin, CC-BY 3.0)
#include "upgrades.h"   // 5.5.0 points and parts: engine, turbo, tyres, gearbox and weight for the car you drive
static float aiLevelNow();   // 5.5.0 the AI racers' pace for this race: higher the further on in the campaign or the career (campaign.h)
static void racePoints();     // 5.5.0 points for a campaign or career race (campaign.h)
#include "driving.h"   // respawning, the player's car physics, the computer drivers, cars bumping each other, input, finishing a race
#include "foot.h"
#include "nav.h"   // the way round things on foot (Recast & Detour)
#include "bt.h"    // a very small behaviour tree
#include "showdown.h"
#include "grenade.h"   // 2.9.9.29 hand grenades; the other shoulder
#include "jetdrop.h"   // mini Wardens that jetpack down off a rooftop (after foot.h: you can shoot them, they shoot you)
#include "minis.h"
#include "crafted.h"   // 3.6.10.25 ramps and jumps built in free roam with flowers
#include "modelload.h"   // 3.6.10.27 licensed models read from a models folder on your machine (the jetski)
#include "gltf.h"   // 4.0 glTF binaries (.glb): the interiors' format
#include "interior.h"   // 4.0 the interiors built into the game, fitted into the town's buildings
#include "jetski.h"   // 3.6.10.25 a jetski on Bayside Breaker's lake in free roam
#include "marine.h"   // 3.6.10.36 a race on the water: ten racers on jetskis (Marine Mayhem)
namespace gnt { static void setCli(int n); static bool in(int i); static bool take(int v); static bool canTake(int v); static void begin(); static void end(); static void step(float dt); static FootIn think(Fighter& f, float dt); static void hud(float Wd, float Hd); static void spectate(); static void json(FILE* o); }   // (5.0 gauntlet.h, below)
#include "br.h"      // 5.0 THE BATTLE ROYALE, from Pub Dick's BG: the plane, the drop, the loot, the fog, the bots
#include "ice.h"   // 2.9.9.19 the ice: snow, polar bears and their ice cubes
#include "elemental.h"   // 2.9.9.20 the Sand Elemental
#include "eyeball.h"   // 2.9.9.24 Eyeball Nate, up out of the sand in free roam
#include "cactus.h"   // 3.6.10.52 the Giant Cactus: a desert track's last challenge before the portal
#include "netshd.h"
#include "netroam.h"
#include "netbr.h"   // 5.0 the battle royale online (from Pub Dick's BG)
// ---- the golden UFO and the space race ----
// In free roam (offline, or on a roam server) a golden UFO hovers over a clearing on every track, its beam reaching up
// into the sky. Park under it for two seconds: ten seconds later you (offline) or everyone (online: the server counts
// down) race the secret space track. After the race: offline back to the title screen, online back to roaming.
namespace secret {
static Mesh ufo, beam; static bool built = false;
static const float HOLD = 2.0f, WAIT = 10.0f;
static float launchT = -1, holdT = 0, sendT = 0;   // offline: seconds to the launch (-1: none); parked under it this long; online: still telling the server
static int savedTrack = -1, savedMode = 1, launches = 0; static bool on = false;   // offline: in the space race, and where to go back to
static bool shown() { return W.hasUfo && exploreMode && !W.space && (state == RACE || state == PAUSED); }
static V3 ufoPos() { return W.ufoAt + V3(0, 5.5f + 0.35f * sinf(T * 1.3f), 0); }
static bool online() { return netRace && nc.on; }
static float countdownLeft() { return online() ? (nc.phase == net::ROAM && nc.phaseT > 0 ? nc.phaseT : -1.0f) : launchT; }
static void build() {
    built = true; using namespace mech; const V3 GOLD(1, 1, 1), DARK(0.35f, 0.25f, 0.08f), GLOW(1.1f, 0.85f, 0.35f);
    { MB m;   // the Wardens' saucer, all in gold (paint: the program's uPaint, with chrome)
        cyl(m, V3(0, 0, 0), V3(0, 0.9f, 0), 2.2f, 4.6f, 28, GOLD, 1); cyl(m, V3(0, 0.9f, 0), V3(0, 1.25f, 0), 4.6f, 4.5f, 28, GOLD, 1);
        cyl(m, V3(0, 1.25f, 0), V3(0, 1.9f, 0), 4.5f, 2.4f, 28, GOLD, 1); cyl(m, V3(0, 1.9f, 0), V3(0, 2.15f, 0), 2.4f, 2.2f, 24, DARK, 0);
        cyl(m, V3(0, 2.15f, 0), V3(0, 3.0f, 0), 2.0f, 0.7f, 20, GLOW, 3);
        for (int i = 0; i < 12; i++) { float a = i * 0.5236f; abox(m, V3(cosf(a) * 4.62f, 1.07f, sinf(a) * 4.62f), V3(0.22f, 0.12f, 0.22f), i % 2 ? V3(1.2f, 0.95f, 0.4f) : V3(1.0f, 1.0f, 1.0f), 3); }
        cyl(m, V3(0, -0.06f, 0), V3(0, 0.02f, 0), 1.8f, 1.8f, 20, GLOW, 4);
        ufo.upload(m, "gold-ufo");
    }
    { MB m;   // the beam: three crossed sheets (so it never shows edge on), bright up the middle, fading out to the sides and up high
        const int NY = 10; const float TOP = 900;
        for (int k = 0; k < 3; k++) { float a = k * 1.0472f; V3 sd(cosf(a), 0, sinf(a));
            for (int j = 0; j < NY; j++) { float y0 = TOP * powf((float)j / NY, 1.6f), y1 = TOP * powf((float)(j + 1) / NY, 1.6f), w0 = 1.6f + y0 * 0.006f, w1 = 1.6f + y1 * 0.006f;
                V3 c0 = V3(1.0f, 0.78f, 0.30f) * (0.55f * expf(-y0 / 420)), c1 = V3(1.0f, 0.78f, 0.30f) * (0.55f * expf(-y1 / 420)), z(0, 0, 0), dn(0, -1, 0);
                unsigned q = m.add(sd * -w0 + V3(0, y0, 0), dn, z, 0, 0, 6); m.add(V3(0, y0, 0), dn, c0, 0, 0, 6); m.add(sd * w0 + V3(0, y0, 0), dn, z, 0, 0, 6);
                m.add(sd * -w1 + V3(0, y1, 0), dn, z, 0, 0, 6); m.add(V3(0, y1, 0), dn, c1, 0, 0, 6); m.add(sd * w1 + V3(0, y1, 0), dn, z, 0, 0, 6);
                m.idx.insert(m.idx.end(), { q, q + 1, q + 4, q, q + 4, q + 3, q + 1, q + 2, q + 5, q + 1, q + 5, q + 4 });
#ifdef FCF_XENOS_CULL
                for (int t = 0; t < 4; t++) m.triTags.push_back(-1);
#endif
            } }
        beam.upload(m, "ufo-beam");
    }
}
static void drawUfo(Prog& p, bool lit) {
    if (!shown() || len(W.ufoAt - camPos) > 1600) return; if (!built) build();
    if (lit) { p.v3("uPaint", V3(1.0f, 0.72f, 0.20f)); p.f1("uChrome", 0.55f); p.f1("uBrake", 0.6f + 0.4f * sinf(T * 5)); p.f1("uBurnt", 0); p.f1("uGone", 0); }
    p.m4("uModel", mul(translate(ufoPos()), mul(rotY(T * 0.4f), scale(1.6f, 1.6f, 1.6f)))); ufo.draw();
    if (lit) { p.f1("uChrome", 0); p.f1("uBrake", 0); }
}
static void drawBeam(Prog& p) {   // (p: the world program, already set up; drawn added onto what is behind it)
    if (!shown()) return; if (!built) build();
    gfx::blend(gfx::B_ADD); gfx::depthWrite(false); p.m4("uModel", translate(ufoPos() + V3(0, 3.0f, 0))); beam.draw(); p.m4("uModel", ident()); gfx::depthWrite(true); gfx::blend(gfx::B_OFF);
}
static void launch() {   // offline: off to space
    savedTrack = W.id; savedMode = selMode; on = true; launches++; launchT = -1; selMode = 0; champOn = false;
    loadTrack(spaceTrack()); startRace(); say("SPACE RACE  -  DON'T FALL OFF", SAY_INFO, 3.5f);
}
static void comeBack() {   // offline: the space race is over (or quit): back where we were
    if (!on) return; on = false; selMode = savedMode; exploreMode = false; if (savedTrack >= 0) { selTrack = savedTrack; loadTrack(savedTrack); }
}
static void step(float dt) {
    if (W.space) weather = W_CLEAR;
    bool roam = state == RACE && exploreMode && !W.space && W.hasUfo && countdown <= 0;
    if (!roam) { holdT = 0; if (state != RACE && state != PAUSED) launchT = -1; return; }
    if (cliUfoGo) { cliUfoGo = false; placeOnGrid(player, 0, 0); player.pos = V3(W.ufoAt.x, W.ground(W.ufoAt.x, W.ufoAt.z, W.ufoAt.y + 2), W.ufoAt.z); }   // (--ufogo, tests: start under it)
    V3 c = avatarPos(); float dx = c.x - W.ufoAt.x, dz = c.z - W.ufoAt.z; bool counting = countdownLeft() > 0;
    bool under = dx * dx + dz * dz < 9 * 9 && !player.dead && (me.on || len(player.vel) < 4);
    if (under && !counting) holdT += dt; else holdT = std::max(0.0f, holdT - dt * 2);
    if (holdT >= HOLD) { holdT = 0; tone(330, 0.5f, 0.5f, 2, 330); tone(495, 0.7f, 0.4f, 2, 495, 0.15f); if (online()) sendT = 2; else launchT = WAIT; }
    if (sendT > 0) { static float gap = 0; sendT -= dt; gap -= dt; if (counting) sendT = 0; else if (gap <= 0) { gap = 0.25f; netSpaceRequest(); } }
    if (!online() && launchT >= 0) { launchT -= dt; if (launchT <= 0) launch(); }
}
static void hud(float Wd, float Hd) {
    if (!shown() || state != RACE) return; char b[64];
    float left = countdownLeft();
    if (left > 0) { snprintf(b, sizeof b, "SPACE RACE IN %d", (int)ceilf(left)); ui.text(Wd / 2, 150, 6, V3(1, 0.8f, 0.3f), b, 1, 1, 0.12f);
        ui.text(Wd / 2, 215, 2.5f, V3(0.85f, 0.9f, 1), online() ? "EVERYONE IS GOING TO SPACE" : "GET READY", 1); return; }
    float d = len(avatarPos() - W.ufoAt);
    if (holdT > 0.05f) { snprintf(b, sizeof b, "HOLD STILL...  %d%%", (int)(holdT / HOLD * 100)); ui.text(Wd / 2, Hd - 200, 3.5f, V3(1, 0.8f, 0.3f), b, 1); }
    else if (d < 160) ui.text(Wd / 2, Hd - 200, 2.6f, V3(1, 0.85f, 0.4f), "THE GOLDEN UFO - PARK UNDER IT TO GO TO SPACE", 1);
}
}   // namespace secret
#include "champ.h"
#include "career.h"   // 2.9.8.3 the career: a track's five races, and where you start
#include "campaign.h"   // 3.6.10.40 the campaign: six districts to take back from the Wardens, then the finale
#include "objectives.h"   // 3.6.10.46 free roam's objectives: three a track; done, the portal opens
#include "portal.h"   // 3.6.10.45 free roam's way out: a portal by the start, to the track screen
#include "q2level.h"   // 3.9.9 a Quake 2 level from your own Quake 2, through a portal in a shop
#include "q2mon.h"     // 4.6 its monsters, items and barrels, read from your own Quake 2 (their .md2 models)
#include "gauntlet.h"   // 5.0 the battle royale's gauntlet: downed once, a 1v1 in a Quake 2 map for a way back in
#include "physobj.h"   // 3.9.13 bins, crates, cones and drums knocked over and pushed
// 2.9.9.12 the editors are fcfedit's alone (make fcfedit: -DFCF_EVEDIT_APP); the game itself has none, so it is smaller
// and has no editing keys to hit by accident. (The game still plays custom tracks and their events.)
#if !defined(FCF_GFX_XSDK) && defined(FCF_EVEDIT_APP)
#define FCF_EDITOR 1
#include "editor.h"
#include "evedit.h"
namespace director { static bool wxScripted() { return career::on || camp::on || evx::testing || g_wxAlways; } }   // (3.7.3 events.h: the editor's test drive plays the script's weather)   // the event editor (fcfedit): trigger lines and scripted events on a track
static bool selIsCustom() { return state == TRACKSEL && selTrack >= NTRACKS; }
static bool edTesting() { return ed::testing; } static int edToolNow() { return state == EDIT ? ed::tool : -1; }
// the editor by touch: one finger is the mouse (on empty map it moves the map); a second finger turns it into moving and
// zooming (pinch) until every finger is up
static struct { SDL_FingerID id[2]; float x[2], y[2]; int n = 0; bool gesture = false; } edt;
static int edPinches = 0;   // test metric
static void edTouchDown(SDL_FingerID id, float x, float y) {
    if (edt.n >= 2) return; int k = edt.n++; edt.id[k] = id; edt.x[k] = x; edt.y[k] = y;
    if (edt.n == 1 && !edt.gesture) { ed::mouseMove(x, y); ed::mouseDown(SDL_BUTTON_LEFT); if (!ed::drag) ed::pan = true; }
    else { ed::mouseUp(); edt.gesture = true; edPinches++; ed::mouseMove((edt.x[0] + edt.x[1]) / 2, (edt.y[0] + edt.y[1]) / 2); }
}
static void edTouchMove(SDL_FingerID id, float x, float y) {
    int k = -1; for (int i = 0; i < edt.n; i++) if (edt.id[i] == id) k = i; if (k < 0) return;
    if (edt.n == 1) { edt.x[0] = x; edt.y[0] = y; if (!edt.gesture) ed::mouseMove(x, y); return; }
    float d0 = hypotf(edt.x[0] - edt.x[1], edt.y[0] - edt.y[1]); edt.x[k] = x; edt.y[k] = y; float d1 = hypotf(edt.x[0] - edt.x[1], edt.y[0] - edt.y[1]);
    ed::pan = true; ed::mouseMove((edt.x[0] + edt.x[1]) / 2, (edt.y[0] + edt.y[1]) / 2); ed::pan = false;
    if (d0 > 20 && d1 > 20) ed::zoom(logf(d1 / d0) / 0.1278f);   // (zoom's step is a factor 0.88: ln(1 / 0.88))
}
static bool edTouchUp(SDL_FingerID id) {
    int k = -1; for (int i = 0; i < edt.n; i++) if (edt.id[i] == id) k = i; if (k < 0) return false;
    if (k == 0 && edt.n == 2) { edt.id[0] = edt.id[1]; edt.x[0] = edt.x[1]; edt.y[0] = edt.y[1]; } edt.n--;
    if (!edt.gesture) ed::mouseUp(); if (edt.n == 0) edt.gesture = false; return true;
}
// --edtouch (tests): fingers on the map. One finger drags the road's first point 60 px right; two pinch out (zoom in)
// and slide (the map moves); a tap on the yellow line adds a point. Returns what happened as "moved,zoomed,panned,added"
static std::string edTouchTest() {
    TrackDef& d = ed::def(); float sx, sy, x0 = d.ctrl[0]; int n0 = (int)d.ctrl.size(); ed::screenXZ(d.ctrl[0], d.ctrl[1], sx, sy);
    edTouchDown(1, sx, sy); edTouchMove(1, sx + 30, sy); edTouchMove(1, sx + 60, sy); edTouchUp(1); bool moved = d.ctrl[0] > x0 + 5 && (int)d.ctrl.size() == n0;
    float h0 = topH; V3 c0 = camTgt; edTouchDown(1, 500, 360); edTouchDown(2, 700, 360); edTouchMove(1, 400, 360); edTouchMove(2, 800, 360); bool zoomed = topH < h0 * 0.8f;
    edTouchMove(1, 400, 460); edTouchMove(2, 800, 460); bool panned = fabsf(camTgt.z - c0.z) > 5; edTouchUp(1); edTouchUp(2);
    std::vector<V3> sp; ed::spline(d, sp, 12); V3 m = sp[6]; ed::screenXZ(m.x, m.z, sx, sy); edTouchDown(3, sx, sy); edTouchUp(3); bool added = (int)d.ctrl.size() == n0 + 2;
    char b[32]; snprintf(b, sizeof b, "%d,%d,%d,%d", (int)moved, (int)zoomed, (int)panned, (int)added); return b;
}
// the editor with a controller: the left stick moves a pointer (the map follows at the edges), A is the mouse button,
// the right stick moves the map and the triggers zoom. The buttons: see the event loop
static void edPadFrame(float dt) {
    if (state != EDIT || !pad || ed::naming) return;
    auto ax = [](plat::PadAxis a) { float v = plat::padAxisRaw(pad, a) / 32767.f; return fabsf(v) < 0.18f ? 0.0f : v; };
    float lx = ax(plat::AX_LX), ly = ax(plat::AX_LY), rx = ax(plat::AX_RX), ry = ax(plat::AX_RY), zt = plat::padAxisRaw(pad, plat::AX_TRIG_R) / 32767.f - plat::padAxisRaw(pad, plat::AX_TRIG_L) / 32767.f;
    static bool held = false; bool a = plat::padButton(pad, plat::BT_A);
    if (lx || ly || rx || ry || fabsf(zt) > 0.1f || a != held) padUI = true;
    float sp = 380 + 520 * (lx * lx + ly * ly), nx = clampf(ed::mx + lx * sp * dt, 4, uiW - 4), ny = clampf(ed::my + ly * sp * dt, 60, 716);
    float ex = (nx < 60 ? -1.0f : nx > uiW - 60 ? 1.0f : 0.0f) * fabsf(lx) + rx, ez = (ny < 110 ? -1.0f : ny > 660 ? 1.0f : 0.0f) * fabsf(ly) + ry;   // at the edges the map moves under the pointer
    if (ex || ez) { camTgt.x = clampf(camTgt.x + ex * topH * 0.8f * dt, -800, 800); camTgt.z = clampf(camTgt.z + ez * topH * 0.8f * dt, -800, 800); }
    if (nx != ed::mx || ny != ed::my || ex || ez) ed::mouseMove(nx, ny);
    if (fabsf(zt) > 0.1f) ed::zoom(zt * 9 * dt);
    if (a && !held) ed::mouseDown(SDL_BUTTON_LEFT); if (!a && held) ed::mouseUp(); held = a;
}
#endif
#ifndef FCF_EDITOR
namespace director { static bool wxScripted() { return career::on || camp::on || g_wxAlways; } }   // (3.7.3 events.h)
#endif
#ifndef FCF_EDITOR
// the editor is PC-only; these keep the shared HUD / touch code linking on the 360
static bool selIsCustom() { return false; }
static bool edTesting() { return false; }
static int edToolNow() { return -1; }
#endif
#include "update.h"   // one step of the game: update(dt)
#include "facades.h"   // 3.6.10.57 the façades' layers (a texture array drawn at start-up)
#include "walltex.h"   // 5.5.1 photographed wall materials (a texture array decoded at start-up; a PC)
#include "scene.h"   // drawing the 3D scene: cars, wreckage, fish, the world cells, grass, drawScene()
// 3.7.6 a capture (the user: frames from where a bug shows, for me to load back): F12, or three fingers on a phone's
// screen, saves this frame's picture and a text file: the command line that draws it again (track, mode, weather, ray
// tracing, detail, the camera's place and aim, the size) and the whole report
static V3 capEye, capTgt; static bool capWant = false; static int capFingers = 0, capsMade = 0;
#include "hud.h"   // the 2D layer and the frame: map, logo, HUD and menus drawn, render()
#include "input.h"   // menus and input: keys, touch, the --sim JSON report and dump, scripted test input, boot colours, branch scans
static void doCapture(int fw, int fh) {
#ifdef __ANDROID__
    const char* base = plat::externalStorage(); if (!base) base = plat::internalStorage(); std::string dir = std::string(base ? base : ".") + "/captures";
#else
    std::string sp = savePath(); size_t cut = sp.find_last_of("/\\"); std::string dir = (cut == std::string::npos ? std::string(".") : sp.substr(0, cut)) + "/fcf-captures";
#endif
    trackMkdir(dir);
    time_t now = time(nullptr); struct tm tmv; char stamp[32];
#ifdef _WIN32
    localtime_s(&tmv, &now);
#else
    localtime_r(&now, &tmv);
#endif
    strftime(stamp, sizeof stamp, "%Y%m%d-%H%M%S", &tmv); capsMade++;
    std::string name = dir + "/fcf-" + stamp + "-" + std::to_string(capsMade), bmp = name + ".bmp", txt = name + ".txt";
    gfx::finish(); writeBMP(bmp.c_str(), fw, fh);
    FILE* f = fopen(txt.c_str(), "w"); if (!f) { say("COULD NOT SAVE THE CAPTURE", SAY_WARN, 3); return; }
    int t = W.id; std::string trk = t >= 0 && t < NTRACKS ? "--track " + std::to_string(t) : "--trackfile \"" + (t >= 0 && t < (int)TRACKS.size() ? TRACKS[t].file : std::string()) + "\"";
    fprintf(f, "# Fog City Fury capture: %s\n", stamp);
    fprintf(f, "args: %s --state 3 --mode %d --weather %d --rt %d --detail %d --size %d %d --cam %.2f %.2f %.2f %.2f %.2f %.2f%s\n", trk.c_str(), selMode, weather, rt::active() ? rt::preset() : 0, optDetail, fw, fh,
            capEye.x, capEye.y, capEye.z, capTgt.x, capTgt.y, capTgt.z, me.on ? " --onfoot" : "");
    fprintf(f, "player: %.2f %.2f %.2f yaw %.3f  ski %d %.2f %.2f %.2f yaw %.3f  onfoot %d %.2f %.2f %.2f  cammode %d  rtAvail %d\n", player.pos.x, player.pos.y, player.pos.z, player.yaw,
            (int)jet::isRiding(), jet::mine.pos.x, jet::mine.pos.y, jet::mine.pos.z, jet::mine.yaw, (int)me.on, me.pos.x, me.pos.y, me.pos.z, camMode, (int)rt::available());
    fprintf(f, "report: "); printJSON(f); fclose(f);
    char m[96]; snprintf(m, sizeof m, "CAPTURE SAVED: FCF-%s-%d", stamp, capsMade); say(m, SAY_COOL, 3);
    fprintf(stderr, "capture: %s\n", txt.c_str());
}
// 3.6.10.5 the cars' meshes and the wheel, for the DETAIL in force (cars.h carFine: HIGH builds them finer, glass lamps)
static void buildCarMeshes() {
    carFine = detailHigh();
    for (int t = 0; t < NCARS; t++) {
        MB m;
        if (const CarModel* cm = carModel(t)) {   // made in Blender: its body, its wheel (both sides) and its shading
            modelMesh(m, cm->bodyV, cm->bodyNV, cm->bodyI, cm->bodyNI, cm->scale, false);
            for (int s = 0; s < 2; s++) { MB w; modelMesh(w, cm->wheelV, cm->wheelNV, cm->wheelI, cm->wheelNI, 1.0f, s == 1); carWheel[t][s].upload(w); }
            if (!carTex[t]) modelTexture(carTex[t], *cm);
        } else buildCar(t, m);
        carMesh[t].upload(m);
    }
    { MB m; buildWheel(m); wheelMesh.upload(m); }
}   // (3.6.10.54 out of the #else below: inside it the web build had none, and has not linked since 3.6.10.5)
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <unistd.h>
// 3.0 the browser: this Emscripten keeps only a main() with no arguments, so that one starts the game
static int fcfMain(int argc, char** argv);
int main() { interior::init();
    // saves, settings, your tracks and events live in the page's own storage (IndexedDB), in the game's home folder:
    // read back before anything starts, written out every few seconds and when the tab is hidden (see the loop)
    EM_ASM({ try { FS.mkdir('/home/web_user'); } catch (e) {} FS.mount(IDBFS, {}, '/home/web_user'); Module.fcfSynced = 0;
             FS.syncfs(true, function (e) { if (e) console.warn('saves: ' + e); Module.fcfSynced = 1; }); });
    while (!EM_ASM_INT({ return Module.fcfSynced; })) emscripten_sleep(10);
    if (chdir("/home/web_user") != 0) {}   // (the events folder, and built-in tracks edited in place, go here too)
    // (2.9.9.10 Module.fcfArgs, if the page sets it: the command line, for the tests and for checking a scene)
    static std::vector<std::string> args{ "fogcityfury" };
    { char* j = (char*)(intptr_t)EM_ASM_INT({ var a = Module.fcfArgs || []; var s = a.join(String.fromCharCode(10)); var n = lengthBytesUTF8(s) + 1; var p = _malloc(n); stringToUTF8(s, p, n); return p; });
      std::string all = j ? j : ""; free(j); size_t i = 0; while (i < all.size()) { size_t e = all.find('\n', i); if (e == std::string::npos) e = all.size(); if (e > i) args.push_back(all.substr(i, e - i)); i = e + 1; } }
    static std::vector<char*> v; for (auto& x : args) v.push_back(&x[0]); v.push_back(nullptr); return fcfMain((int)args.size(), v.data());
}
static int fcfMain(int argc, char** argv) {
#else
int main(int argc, char** argv) { interior::init();
    for (int i = 1; i < argc; i++) if (!strcmp(argv[i], "--log")) {   // 5.6.3 everything the game reports (the driver, its version, any warning) into fogcityfury.log beside the game: a Windows build has no console to show it
        std::string at = "fogcityfury.log"; if (char* b = SDL_GetBasePath()) { at = std::string(b) + "fogcityfury.log"; SDL_free(b); }
        if (!freopen(at.c_str(), "w", stderr)) (void)!freopen("fogcityfury.log", "w", stderr); setvbuf(stderr, nullptr, _IONBF, 0); fprintf(stderr, "fogcityfury log\n"); }
#ifdef FCF_EVEDIT_APP
    raceGuns = true;   // (5.0 the editor places the race's crates and shields as before: a track's events still name them)
#endif
#endif
#ifdef FCF_GFX_XSDK
    // 3.6.10.41 the 360 takes no command line: fcf-args.txt beside the XEX, if it is there, gives one (whitespace
    // between the options), so Xenia can be started straight into a race to find what goes wrong there. E.g.
    // "--campdone 7,7,7,7,7,0 --camp 5 0" for Marine Mayhem's first race
    static std::vector<std::string> fileArgs; static std::vector<char*> fileArgv;
    if (argc <= 1) if (FILE* af = fopen("fcf-args.txt", "r")) {
        fileArgs.push_back("fogcityfury"); char tok[256]; while (fscanf(af, " %255s", tok) == 1) fileArgs.push_back(tok); fclose(af);
        for (auto& x : fileArgs) fileArgv.push_back(&x[0]); fileArgv.push_back(nullptr); argc = (int)fileArgs.size(); argv = fileArgv.data();
        xsdk_log_write("boot: %d options from fcf-args.txt", argc - 1);
    }
#endif
    std::vector<const char*> cliServers;
    bool netWanted = false, wxSet = false;
    int keyrun = -1;
    const char* shot = nullptr;
    int shotEvery = 0;
    bool sim = false, dump = false, speedSet = false; bool cliBr = false, cliDom = false; int cliBrTrack = -1;   // (5.0 --br [--brtrack N] [--brplayers N]: straight into a battle royale match (tests, shots))
    float speed0 = 0;
    int profFrames = 0;   // 3.6.10.3 --prof N: time N frames and print where the CPU time went
    int frames = 3, skip = 0, startState = 0, w = 1280, h = 720, cliAA = -1, cliAF = -1;
    bool sizeSet = false, fullSet = false;
    bool posSet = false;
    float px = 0, pz = 0, pyaw = 0;
    bool windowed = true;
    bool aiSet = false;   // (--ai given: --sim leaves it)
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i]; auto F = [&](int k) { return (float)atof(argv[i + k]); };
        if (a == "--shot" && i + 1 < argc) shot = argv[++i]; else if (a == "--shotevery") shotEvery = atoi(argv[++i]); else if (a == "--frames") frames = atoi(argv[++i]); else if (a == "--skip") skip = atoi(argv[++i]);
        else if (a == "--events" && i + 1 < argc) director::overridePath = argv[++i]; else if (a == "--evedit") cliEvEdit = true; else if (a == "--survey") cliSurvey = true; else if (a == "--evscript" && i + 1 < argc) cliEvScript = argv[++i]; else if (a == "--state") startState = atoi(argv[++i]); else if (a == "--track") selTrack = ((atoi(argv[++i]) % NTRACKS) + NTRACKS) % NTRACKS; else if (a == "--car") selCar = ((atoi(argv[++i]) % NCARS) + NCARS) % NCARS; else if (a == "--paint") selPaint = atoi(argv[++i]) % NPAINT;
        else if (a == "--mode") selMode = ((atoi(argv[++i]) % NMODES) + NMODES) % NMODES; else if (a == "--weather") { selWeather = ((atoi(argv[++i]) % NWX) + NWX) % NWX; weather = selWeather; wxSet = true;
        } else if (a == "--save") noSave = false;
        else if (a == "--top") {
            debugTop = true;
            topH = F(1);
            camTgt = V3(F(2), 0, F(3));
            i += 3;
#ifdef FCF_EDITOR
        } else if (a == "--tapeback" && i + 1 < argc) {   // (tests) fcfedit's preview: at A seconds go back to B
            float A = 0, B = 0; if (sscanf(argv[++i], "%f:%f", &A, &B) == 2) { evx::tape::cliAt = (int)lroundf(A * 60); evx::tape::cliTo = (int)lroundf(B * 60); }
#endif
        } else if (a == "--touchsteer" && i + 1 < argc) { cliTouchSteer = (float)atof(argv[++i]); touchOn = true;
        } else if (a == "--steersens" && i + 1 < argc) { optSteerSens = atoi(argv[++i]);
        } else if (a == "--steerbuttons") { optTouchSteer = 1;
        } else if (a == "--overlap") { cliOverlap = true;
        } else if (a == "--held" && i + 1 < argc) { cliHeld = atoi(argv[++i]);
        } else if (a == "--xp" && i + 1 < argc) { cliXp = xp = atoi(argv[++i]);   // (tests) your experience: 10 a level
        } else if (a == "--qual" && i + 1 < argc) { cliQual = atoi(argv[++i]);
        } else if (a == "--career" && i + 1 < argc) { cliCareer = atoi(argv[++i]);   // (tests) the career: --career 0 opens the garage, 1-5 drives out to that race
        } else if (a == "--auto") autoDrive = true;
        else if (a == "--bright") vidBright = std::max(50, std::min(150, atoi(argv[++i])));
        else if (a == "--autocut") {
            autoDrive = true;
            autoCut = atoi(argv[++i]);
        } else if (a == "--gas") gasOnly = 1;
        else if (a == "--drift") gasOnly = 2;
        else if (a == "--nosave") noSave = true;
        else if (a == "--noui") hideUI = true;
        else if (a == "--nologo") noLogo = true;
        else if (a == "--logo") logoT = (float)atof(argv[++i]);
        else if (a == "--padui") padUI = true;
        else if (a == "--nofxaa") fxaaOff = true;
        else if (a == "--space") cliSpace = true;
        else if (a == "--ufogo") cliUfoGo = true;
        else if (a == "--ripat") {
            ripAt = true;
            ripX = F(1);
            ripZ = F(2);
            i += 2;
        } else if (a == "--pos") {
            posSet = true;
            px = F(1);
            pz = F(2);
            pyaw = F(3);
            i += 3;
        } else if (a == "--cam") {
            fixedCam = true;
            camPos = V3(F(1), F(2), F(3));
            camTgt = V3(F(4), F(5), F(6));
            i += 6;
        } else if (a == "--size") {
            w = atoi(argv[i + 1]);
            h = atoi(argv[i + 2]);
            i += 2;
            sizeSet = true;
        } else if (a == "--fullscreen") fullSet = true;
        else if (a == "--aa") cliAA = atoi(argv[++i]); else if (a == "--af") cliAF = atoi(argv[++i]); else if (a == "--renderh") renderH = atoi(argv[++i]); else if (a == "--optpage") optPage = std::max(0, std::min(3, atoi(argv[++i])));
        else if (a == "--mouselook") footLookMouse = true;   // (tests, 2.8: as if the mouse had been used to look)
        else if (a == "--pedal") { cliPedal = (float)atof(argv[++i]); }   // (tests, 2.7.1: the throttle held part way, as a trigger would)
        else if (a == "--hold") { const char* q = argv[++i]; const char* c = strchr(q, ':'); if (c) holdsAt.push_back({ (float)atof(q), std::string(c + 1) }); else { int sc = SDL_GetScancodeFromName(q); if (sc) heldKeys.push_back(sc); } }   // (T:KEY: from T seconds on)
        else if (a == "--jetlean" && i + 1 < argc) jet::cliLeanAir = (float)atof(argv[++i]);   // 3.6.10.32 tests: the jetski autopilot's lean in the air held at this
        else if (a == "--jetcfg") { jet::hull::dumpCfg(stdout); exit(0); }   // 3.6.10.32 print the jetski's settings as a jetski.cfg (docs/jetski.cfg is this) and stop
        else if (a == "--holdat") { std::string q = argv[++i]; size_t c = q.find(':'), c2 = q.find(':', c + 1); if (c != std::string::npos) { int sc = SDL_GetScancodeFromName(q.substr(c + 1, c2 == std::string::npos ? std::string::npos : c2 - c - 1).c_str()); if (sc) holdAts.push_back({ (float)atof(q.c_str()), c2 == std::string::npos ? 0.15f : (float)atof(q.c_str() + c2 + 1), sc }); } }
        else if (a == "--campdone" && i + 1 < argc) { const char* q = argv[++i]; for (int d = 0; d < camp::ND && *q; d++) { camp::done[d] = atoi(q) & 7; while (*q && *q != ',') q++; if (*q) q++; } camp::noLoad = true; }   // (tests: progress as given, mask per district)
        else if (a == "--objdone") obj::cliDone = 1;
        else if (a == "--noscatter") World::noScatter = true;
        else if (a == "--cactusnow") cactus::now(); else if (a == "--aimcactus") { cliAim = true; cliAimCactus = true; cliAimAt = V3(0, -100, 0); }   // (tests: the Giant Cactus up at once, roaming a desert track)
        else if (a == "--roll" && i + 1 < argc) jet::lake::cliRoll = atoi(argv[++i]);   // (tests: a water race's rolls all of one kind: 0 slow, 1 slow double, 2 fast, 3 fast double)   // (tests: no rocks, plants or wrecks)   // (tests: free roam's objectives done)
        else if (a == "--footto" && i + 3 < argc) { marine::cliFootT = (float)atof(argv[i + 1]); marine::cliFootX = (float)atof(argv[i + 2]); marine::cliFootZ = (float)atof(argv[i + 3]); i += 3; }
        else if (a == "--campkills" && i + 1 < argc) camp::KILLS = atoi(argv[++i]);
        else if (a == "--camp" && i + 2 < argc) { cliCampD = atoi(argv[i + 1]); cliCampE = atoi(argv[i + 2]); i += 2; }   // (tests: straight into district D's event E)
        else if (a == "--press") { const char* q = argv[++i]; const char* c = strchr(q, ':'); if (c) presses.push_back({ (float)atof(q), std::string(c + 1) });
        } else if (a == "--seed") {
            grng.s = (uint32_t)atoi(argv[++i]) * 2654435761u + 1u;
            grngSeeded = true;
        } else if (a == "--champ") cliChamp = true;
        else if (a == "--branchscan") {
            initTracks();
            branchScan(atoi(argv[++i]));
            return 0;
        } else if (a == "--sim") { sim = simMode = noSave = true; buildSumOn = true; if (!aiSet) optAI = 2; }   // (the tests: the AI as it always drove, unless --ai)
        else if (a == "--radio" && i + 1 < argc) radio::url = argv[++i];
        else if (a == "--song" && i + 1 < argc) optSong = argv[++i];   // 2.9.9.9 every race plays music/NAME.mp3 (the AUDIO page's RACE SONG)   // 2.9.9.6 a station for this run (else music/radio.txt)
        else if (a == "--ai" && i + 1 < argc) { optAI = std::max(0, std::min(2, atoi(argv[++i]))); aiSet = true; }   // 2.9.9.3 0 easy, 1 medium, 2 hard
        else if (a == "--seconds") skip = (int)(F(1) * 60), i++;
        else if (a == "--flat") W.flat = true;
        else if (a == "--dump") dump = true;
        else if (a == "--connect") { snprintf(nc.host, sizeof nc.host, "%s", argv[++i]); netWanted = true; } else if (a == "--name") { snprintf(nc.name, sizeof nc.name, "%.16s", argv[++i]); for (char* c = nc.name; *c; c++) *c = (char)toupper((unsigned char)*c); }
        else if (a == "--ready") nc.autoReady = true;
        else if (a == "--minisnow") mini::now = true;
        else if (a == "--roofnow") mini::roofNow = true;   // (2.9.9.28 tests: a free-roam roof sniper straight away)
        else if (a == "--minigroup") {
            mini::now = true;
            mini::group = atoi(argv[++i]);
        } else if (a == "--minishold") mini::hold = true;
        else if (a == "--outcar") mini::outcar = true;
        else if (a == "--onfoot") cliOnFoot = true; else if (a == "--aimmini") { cliAim = true; cliAimMini = true; } else if (a == "--aimhead") { cliAim = true; cliAimMini = true; cliAimHead = true; } else if (a == "--aimdolphin") { cliAim = true; cliAimDol = true; } else if (a == "--ads") cliAds = true; else if (a == "--hipfire") cliHip = true;
        else if (a == "--aimat" && i + 3 < argc) { cliAim = true; cliAimAt.x = (float)atof(argv[++i]); cliAimAt.y = (float)atof(argv[++i]); cliAimAt.z = (float)atof(argv[++i]); }
        else if (a == "--flowers")
            roamFlowersEver = mini::flowers = atoi(argv[++i]); // tests: a mini Warden straight away (40 m ahead, on the road); as if that many flowers were picked up
        else if (a == "--share") shareAuto = true;
        else if (a == "--sharewhen") shareWhen = std::max(1, atoi(argv[++i]));
        else if (a == "--nograss") grassOff = true;
        else if (a == "--edtouch") cliEdTouch = true;
        else if (a == "--loadstall") loadStall = (float)atof(argv[++i]);
        else if (a == "--vote") {
            std::string v = argv[++i];
            autoVote = v == "yes" ? 1 : v == "no" ? 2 : 0;
        } else if (a == "--tracksdir") tracksDirOverride = argv[++i];                      // where custom tracks (.fcft) are kept
        else if (a == "--trackfile") cliTrackFile = argv[++i];                             // load this custom track and pick it
        else if (a == "--exporttracks") {
            initTracks();
            std::string dir = argv[++i];
            trackMkdir(dir);
            for (int t = 0; t < NTRACKS; t++) {
                TrackDef d = TRACKS[t];
                d.nameS = d.name;
                d.subS = d.sub;
                d.song = TRACK_SONG[t];
                char num[8];
                snprintf(num, sizeof num, "%d", t + 1);
                std::string f = dir + "/builtin-" + num + ".fcft";
                if (!trackSave(d, f.c_str())) {
                    fprintf(stderr, "cannot write %s\n", f.c_str());
                    return 1;
                }
            }
            return 0;
        } else if (a == "--edit") cliEdit = true;
        else if (a == "--ednew") cliEdit = cliEdNew = true;
        else if (a == "--edcopy") cliEdit = cliEdCopy = true;   // 2.9.8.4 a built-in track: edit a copy (SHIFT+F4), not the track
        else if (a == "--edscript") {
            cliEdit = true;
            cliEdScript = argv[++i];
        } else if (a == "--edtool") cliEdTool = atoi(argv[++i]);
        else if (a == "--keyrun") keyrun = atoi(argv[++i]);
        else if (a == "--speed") { speedSet = true; speed0 = F(1); i++; }
        else if (a == "--waypoints") { const char* p = argv[++i]; float x, z; int used; while (sscanf(p, "%f,%f%n", &x, &z, &used) == 2) { waypoints.push_back(V3(x, 0, z)); p += used; if (*p == ';') p++; } }
        else if (a == "--wpspeed") { wpSpeed = F(1); i++; }
        else if (a == "--countdown") fullCountdown = true;
        else if (a == "--server") cliServers.push_back(argv[++i]);
        else if (a == "--touch") { touchOn = touchMouse = true; } else if (a == "--touchhold") { touchOn = true; touchHoldLabels.push_back(argv[++i]); }
        else if (a == "--tap") { touchOn = true; const char* q = argv[++i]; const char* c = strchr(q, ':'); if (c) taps.push_back({ (float)atof(q), std::string(c + 1) }); }
        else if (a == "--ldr") forceLDR = true; else if (a == "--xsdk-passes") xsdkPasses = std::max(0, std::min(3, atoi(argv[++i])));
        else if (a == "--rockets") startAmmo = atoi(argv[++i]); else if (a == "--raceguns") raceGuns = true; else if (a == "--noraceguns") raceGuns = false; else if (a == "--botpace" && i + 1 < argc) botPace = (float)atof(argv[++i]); else if (a == "--stock") upg::forceStock = true; else if (a == "--upg" && i + 1 < argc) upg::cliLv = atoi(argv[++i]); else if (a == "--points" && i + 1 < argc) upg::pts = atoi(argv[++i]); else if (a == "--course" && i + 1 < argc) selCourse = atoi(argv[++i]); else if (a == "--shield") startShield = true; else if (a == "--botrockets") startBotAmmo = atoi(argv[++i]); else if (a == "--nobotguns") botGuns = false;
        else if (a == "--nomech") mech::on = false;
        else if (a == "--mechat") {
            mech::on = mech::fixed = true;
            mech::unit[0].at = V3(F(1), 0, F(2));
            mech::unit[0].yaw = F(3);
            i += 3;
        } else if (a == "--faceai") faceAi = true;
        else if (a == "--sdnow") sdNow = true;
        else if (a == "--laps") selLaps = std::max(1, std::min(9, atoi(argv[++i])));
        else if (a == "--keys") fakeKeys = atoi(argv[++i]);
        else if (a == "--sdsite") sdSite = (float)atof(argv[++i]);
        else if (a == "--sdplace") sdPlace = atoi(argv[++i]);
        else if (a == "--knock") sscanf(argv[++i], "%d,%f", &cliKnockK, &cliKnockJ);   // (tests, 2.9.2: knock bot K sideways at J m/s, 4 s into the race)
        else if (a == "--touchaim") { touchOn = true; taim.on = true; taim.id = 7100; sscanf(argv[++i], "%f,%f", &taim.x, &taim.y); }   // (tests, 2.9.1: a finger held there as the crosshair)
        else if (a == "--stick") {
            testStick = touchOn = true;
            sscanf(argv[++i], "%f,%f", &stickX, &stickY);
        } else if (a == "--footai") footAuto = true;
        else if (a == "--gun") forceGun = ((atoi(argv[++i]) % NGUNS) + NGUNS) % NGUNS;
        else if (a == "--fire") fireAt.push_back((float)atof(argv[++i]));
        else if (a == "--driveprobe") driveprobe::cli = true;
        else if (a == "--gl33") plat::glForce33 = true;   // (3.6.10.2 the old OpenGL 3.3 path)
        else if (a == "--wsplash") { wsim::cliDrop = true; wsim::dropX = (float)atof(argv[++i]); wsim::dropZ = (float)atof(argv[++i]); }
        else if (a == "--nossr") g_noSSR = true;   // (3.6.10.22 reflections of the sky only, to compare)
        else if (a == "--nowalltex") g_noWallTex = true; else if (a == "--nowallphoto") walltex::off = true; else if (a == "--wallphoto" && i + 1 < argc) walltex::every = atoi(argv[++i]);   // (5.5.1 the drawn walls, to compare)   // (3.8.3 the walls' patterns from the shader, to compare)
        else if (a == "--noglass") ualb::glassOff = true;   // 5.6.0 the fighters' chests solid, as they were
        else if (a == "--killhead" && i + 1 < argc) cliKillHead = (float)atof(argv[++i]);   // 5.6.0 tests: a headshot kill, S seconds in
        else if (a == "--gear") cliGear = true;
        else if (a == "--optic" && i + 1 < argc) cliOptic = atoi(argv[++i]); else if (a == "--supp") cliSupp = true; else if (a == "--heat") kit::cliHeat = true; else if (a == "--goggles") kit::cliGoggles = 1; else if (a == "--heatring" && i + 1 < argc) { kit::cliHeat = true; kit::cliHeatR = (float)atof(argv[++i]); } else if (a == "--strike" && i + 1 < argc) cliStrike = (float)atof(argv[++i]);   // 5.7.0 tests   // 5.6.1 tests: everyone in all four pieces of armour
        else if (a == "--headoff") cliHeadOff = true;   // 5.6.0 tests: every killing headshot takes the head
        else if (a == "--shotcombat" && i + 1 < argc) shotCombat = (float)atof(argv[++i]);   // 5.6.0 screenshots: you, this far into a fight (the heart)
        else if (a == "--oldbody") ualb::off = true;   // (3.9.0 the old body, its parts posed by code, to compare)
        else if (a == "--oldmove") footOldMove = true;
        else if (a == "--aimhold") footTestAim = true;   // (3.9.3 your gun held up the whole time: strafing and backing away, for tests)
#ifndef FCF_GFX_XSDK
        else if (a == "--brconnect" && i + 1 < argc) { brn::wanted = true; snprintf(brn::host, sizeof brn::host, "%s", argv[++i]); } else if (a == "--brready") brn::autoReady = true; else if (a == "--brnearveh" && i + 1 < argc) br::cliNearVeh = atoi(argv[++i]);
        else if (a == "--br") cliBr = true; else if (a == "--brnight" && i + 1 < argc) br::cliNight = atoi(argv[++i]); else if (a == "--dom") { cliBr = true; cliDom = true; } else if (a == "--gauntlet" && i + 1 < argc) gnt::setCli(atoi(argv[++i])); else if (a == "--gauntletmap" && i + 1 < argc) gnt::setMap(atoi(argv[++i])); else if (a == "--brend" && i + 1 < argc) br::endAt = (float)atof(argv[++i]); else if (a == "--brtrack" && i + 1 < argc) cliBrTrack = atoi(argv[++i]); else if (a == "--brplayers" && i + 1 < argc) br::players = std::max(1, std::min(NSLOT, atoi(argv[++i])));
        else if (a == "--q2" && i + 1 < argc) { q2::dir = argv[++i]; }   // (3.9.9 your Quake 2's baseq2 folder)
        else if (a == "--q2map" && i + 1 < argc) { q2::mapName = argv[++i]; q2::mapGiven = true; }   // (3.9.9 which of its maps: base1 if not said)
        else if (a == "--q2at" && i + 3 < argc) { q2::goNow = true; q2::goAt[0] = (float)atof(argv[i + 1]); q2::goAt[1] = (float)atof(argv[i + 2]); q2::goAt[2] = (float)atof(argv[i + 3]); i += 3; }   // (3.9.10 tests: there in the level)
        else if (a == "--q2go") { q2::goNow = true; }   // (3.9.9 tests: into the level as soon as you're on foot)
#endif
        else if (a == "--footy" && i + 1 < argc) { footAtY = (float)atof(argv[++i]); }   // (4.0 tests: --footat on the floor near this height)
        else if (a == "--navwalk") { navWalkPending = true; if (i + 1 < argc && std::string(argv[i + 1]) == "down") { navWalkDown = true; i++; } }   // (4.4 tests: with --navat, a bot walks the way it finds, up the ladder onto the roof)
        else if (a == "--sndat" && i + 3 < argc) { sndTestAt = V3((float)atof(argv[i + 1]), (float)atof(argv[i + 2]), (float)atof(argv[i + 3])); i += 3; }   // (4.4 tests: a shot from there, heard through a wall or not)
        else if (a == "--navat" && i + 2 < argc) { nav::testAt[0] = (float)atof(argv[i + 1]); nav::testAt[1] = (float)atof(argv[i + 2]); i += 2; }   // (3.9.15 tests: the way round there, and up its nearest ladder)
        else if (a == "--physat" && i + 3 < argc) { phys::testAt[0] = (float)atof(argv[i + 1]); phys::testAt[1] = (float)atof(argv[i + 2]); phys::testAt[2] = (float)atoi(argv[i + 3]); i += 3; }   // (3.9.13 tests: a physics object there first: X Z KIND)
        else if (a == "--colprobe") { W.keepProps = true; colProbeOn = true; }   // (3.9.12 what a body walks through)
        else if (a == "--footat" && i + 3 < argc) { footAtX = (float)atof(argv[i + 1]); footAtZ = (float)atof(argv[i + 2]); footAtYaw = (float)atof(argv[i + 3]); i += 3; }   // (3.9.4 out of the car you stand here, facing this way: tests)   // (3.9.0 the old run-up and arcing turns, to compare)
        else if (a == "--lens" && i + 1 < argc) { cliLens = std::max(0, std::min(2, atoi(argv[++i]))); }   // (4.5.3 the chase camera's lens: 0 wide, 1 normal, 2 narrow)
        else if (a == "--noprobes") g_noProbes = true;   // (4.4 the rooms' light probes off, to compare)
        else if (a == "--nofar") g_noFar = true; else if (a == "--capnow") capWant = true; else if (a == "--wxscript") g_wxAlways = true;   // (3.7.1 no far shadow map, to compare)
        else if (a == "--nowalls") g_noWalls = true;   // (3.6.10.21 HIGH with plain walls, to compare)
        else if (a == "--norefr") wsim::cliNoRefr = true;   // (3.6.10.13 the sea without its refraction and fish)
        else if (a == "--nowsim") wsim::cliOff = true;   // (3.6.10.3 the sea without the simulated ripples and tessellation, to compare)
        else if (a == "--eyeshots") eyes::cliShots = atoi(argv[++i]);
        else if (a == "--noeyes") eyes::cliOff = true;
        else if (a == "--groundat" && i + 2 < argc) { cliGroundAt.push_back((float)atof(argv[i + 1])); cliGroundAt.push_back((float)atof(argv[i + 2])); i += 2; }   // (3.6.10.66 tests: the ground's height at x z, reported)
        else if (a == "--rtview" && i + 1 < argc) rtView = atoi(argv[++i]);   // (3.6.10.73 debug: 1 the sun's visibility, traced or the shadow map's; 2 the traced occlusion)
        else if (a == "--rt" && i + 1 < argc) cliRt = atoi(argv[++i]);   // (3.6.10.73 ray-traced lighting for this run: 0 off .. 3 high; not saved)
        else if (a == "--novolfog") volPassOff = true;   // (3.6.10.66 the volumetric fog pass off: the HIGH surfaces light the air themselves, as before)
        else if (a == "--mb" && i + 2 < argc) { optMB = atoi(argv[++i]); optDof = atoi(argv[++i]); }   // (3.6.10.56 tests and pictures: motion blur 0-2, depth of field 0-1)   // (3.6.10.55 tests: no Eye coming up)   // (tests: shots at Eyeball Nate's pupil)
        else if (a == "--viacache") cliViaCache = true;
        else if (a == "--trackcache") tcache::cli = true;
        else if (a == "--cachefill") { tcache::cli = true; cliCacheFill = true; }
        else if (a == "--cachebudget") tcache::cliBudgetMB = atoi(argv[++i]);   // (tests: the cache's limit in MB)
        else if (a == "--fromserver") cliFromServer = true;   // (tests: --trackfile's track treated as one a server sent)
        else if (a == "--shotreload" && i + 1 < argc) shotReload = clampf((float)atof(argv[++i]), 0, 0.999f); else if (a == "--nogear") fGearOn = false; else if (a == "--nocartess") g_noCarTess = true; else if (a == "--onjet") { jet::cliOn = true; cliOnFoot = true; } else if (a == "--jetauto") jet::course::cliAuto = jet::course::on = true; else if (a == "--jetgrid") jet::course::cliGrid = jet::course::on = true; else if (a == "--jetcourse") jet::course::on = true; else if (a == "--nowakefeel") jet::cliNoWakeFeel = true; else if (a == "--calmlake") jet::cliCalmLake = true; else if (a == "--wakeline" && i + 4 < argc) { wake::cliLine = true; wake::lineX0 = (float)atof(argv[++i]); wake::lineZ0 = (float)atof(argv[++i]); wake::lineX1 = (float)atof(argv[++i]); wake::lineZ1 = (float)atof(argv[++i]); }   // (3.6.10.24 screenshots: held through a reload; without the belt's pouches)
        else if (a == "--noskin") skin::on = false; else if (a == "--gunsounds" && i + 1 < argc) { gsfx::writeAll(argv[++i]); return 0; } else if (a == "--threads" && i + 1 < argc) jobs::want = atoi(argv[++i]); else if (a == "--nosimd") simdOn = false; else if (a == "--buildms") cliBuildMs = true; else if (a == "--nosum") buildSumOn = false; else if (a == "--loadlog") cliLoadLog = true; else if (a == "--prof" && i + 1 < argc) { profFrames = atoi(argv[++i]); prof::on = true; } else if (a == "--detail" && i + 1 < argc) { optDetail = atoi(argv[++i]) ? 1 : 0; cliDetail = true; } else if (a == "--cpuskin") skin::gpu = false; else if (a == "--nade") cliNades.push_back((float)atof(argv[++i])); else if (a == "--bearpose") polar::forceThrow = (float)atof(argv[++i]); else if (a == "--shoulder") optShoulder = atoi(argv[++i]) ? 1 : 0; else if (a == "--shotpose") { shotPose = atoi(argv[++i]); shotPoseU = (float)atof(argv[++i]); } else if (a == "--bothp") cliBotHp = clampf((float)atof(argv[++i]), 1, 100); else if (a == "--carhp") cliCarHp = clampf((float)atof(argv[++i]), 0, 100); else if (a == "--cardmg") carDmgK = (float)atof(argv[++i]);   // (tests: the race starts with the car that hurt; scale every knock)
        else if (a == "--cammode") camMode = ((atoi(argv[++i]) % 3) + 3) % 3;   // (tests: 0 chase, 1 far chase, 2 bonnet)
        else if (a == "--reset") resetAt.push_back((float)atof(argv[++i]));
        else if (a == "--script") { const char* p = argv[++i]; while (*p) { ScriptKey k = {}; int hb = 0, nos = 0, used = 0, u2 = 0; if (sscanf(p, "%f:%f,%f,%f,%d%n", &k.t, &k.steer, &k.gas, &k.brake, &hb, &used) < 5) break; k.hb = hb;
            if (p[used] == ',' && sscanf(p + used + 1, "%d%n", &nos, &u2) == 1) { k.nitro = nos; used += 1 + u2; }
            script.push_back(k); p += used; if (*p == ';') p++; } }
        else if (a == "--wav") {
#if !defined(__EMSCRIPTEN__) && !defined(FCF_GFX_XSDK)
            if (!radio::url.empty()) {   // (2.9.9.6 the tests: --radio URL --wav FILE S records the station over the song)
                radio::want = true; radio::start(); for (int w = 0; w < 100 && !(radio::state == 2 && radio::avail() >= 48 * 1024); w++) net::sleepMs(100);
            }
#endif
            renderWav(argv[i + 1], F(2)); return 0; }
        else if (a == "--help") { printf("fogcityfury [--fullscreen] [--size W H]\n"); return 0; }
    }
    radio::init();   // (music/radio.txt: a station, unless --radio gave one)
    loadCfg(); applyAudio();   // key bindings and video settings; command-line flags win for this run without being saved
#ifdef FCF_GFX_XSDK
    xsdk_log_write("boot: loadCfg complete");
#endif
#ifdef __ANDROID__
    vidFull = true; touchOn = true;   // a phone has no windows, and no keyboard to bring the buttons up with
#endif
    if (!cliServers.empty()) { servers.clear(); for (auto h : cliServers) srvAdd(h); }   // --server: use exactly these (tests)
    if (cliAA >= 0) vidAA = nearestOpt(AA_OPT, 4, cliAA); if (cliAF >= 0) vidAF = nearestOpt(AF_OPT, 5, cliAF); if (fullSet) vidFull = true; if (!sizeSet) { w = vidW; h = vidH; } windowed = !vidFull;
    auto startGame = [&] {
        if (cliXp < 0) career::loadOnce(); else xp = cliXp;
        { static bool upgLoaded = false; if (!upgLoaded) { upgLoaded = true; upg::load(); } }   // 5.5.0 your points and parts   // 2.9.8.3 your level and the career's places
        initTracks(); stockKeep(); if (!noSave || !tracksDirOverride.empty()) stockLoadAll(); loadSave(); chromeUnlocked = allKeys();
        driveprobe::start();   // (3.6.8 the 360: always, on its own thread; a PC: with --driveprobe)
        tcache::init(noSave);   // (3.6.9 where built tracks are kept: everywhere but the web; a test run that saves nothing only with --trackcache)
        if (cliCacheFill) bgbuild::fillNow();   // (2.9.8.4 built-in tracks edited in place: events/trackN.fcft)
        if ((int)TRACKS.size() == NTRACKS) {   // custom tracks: the folder's, then one named on the command line
            if (!noSave || !tracksDirOverride.empty()) { std::string dir = tracksDir(); trackMkdir(dir); if (!noSave && tracksDirOverride.empty()) tracksInstallBundled(dir); tracksLoadDir(dir);
#ifdef FCF_EDITOR
                ed::dir = dir;
#endif
            }
            if (!cliTrackFile.empty()) { TrackDef d; if (trackLoad(cliTrackFile.c_str(), d, TRACKS[0])) { d.fromServer = cliFromServer; int t = trackAdd(d); if (t >= 0) selTrack = t; } else { fprintf(stderr, "cannot read track file %s\n", cliTrackFile.c_str()); exit(1); } }
            for (int t = NTRACKS; t < (int)TRACKS.size(); t++) weatherOf[t] = TRACKS[t].wx;
            for (int t = NTRACKS; t < (int)TRACKS.size(); t++) { std::string n = TRACKS[t].file; size_t sl = n.find_last_of("/\\"); if (sl != std::string::npos) n = n.substr(sl + 1); for (auto& ck : customKeysSaved) if (ck.first == n) keysGot[t] = ck.second; }
        }
        if (cliSpace) { selTrack = spaceTrack(); selMode = 0; }
        { uint64_t t0 = prof::now(); if (cliViaCache) buildViaCache(selTrack); else buildOrLoad(selTrack); uint64_t t1 = prof::now(); setupCars(true); logLoad(selTrack, t0, t1, prof::now(), true); }
        if (cliSurvey) { survey(); fflush(stdout); exit(0); }
        if (startState == 8) { state = OPTS; findSongs(); optReturn = TITLE; }
        if (startState == 1) { state = CARSEL; setupCars(false); } if (startState == 2) { state = TRACKSEL; setupCars(false); } if (startState == 3) { if (cliChamp) champBegin(); else startRace(); if (!fullCountdown) { countdown = 0.01f; introT = 0; } }
        if (startState == 12) camp::open();   // (3.6.10.40 the district map)
        if (cliCampD >= 0) { camp::loadOnce(); camp::start(cliCampD, cliCampE); if (state == RACE && !fullCountdown && countdown > 0) { countdown = 0.01f; introT = 0; } }
#ifdef FCF_EDITOR
        if (cliEdit) {
            ed::open(cliEdNew ? -1 : selTrack, cliEdCopy);
            if (state == EDIT && cliEdTouch) edTouchResult = edTouchTest();
            if (state == EDIT && !cliEdScript.empty()) ed::script(cliEdScript.c_str());
            ed::tool = ((cliEdTool % ed::NTOOL) + ed::NTOOL) % ed::NTOOL;
            ed::noteT = 0;
        } // --edit: straight into the editor (for screenshots)
        if (edApp && !cliEvEdit && !cliEdit && state == TITLE) { state = TRACKSEL; selMode = 0; setupCars(false); }   // (fcfedit: the hub)
        if (cliEvEdit) { evx::open(selTrack); if (!cliEvScript.empty()) evx::script(cliEvScript.c_str()); evx::noteT = cliEvScript.empty() ? evx::noteT : 0; }
#endif
        if (keyrun >= 0 && keyrun < (int)W.recipes.size()) {   // drive the scripted route to hidden key number `keyrun`
            const Recipe& r = W.recipes[keyrun]; posSet = true; px = r.x; pz = r.z; pyaw = r.yaw;
            if (!gasOnly) { waypoints = r.wps; wpSpeed = r.speed; }
        }
        if (posSet) { player.pos = V3(px, W.H(px, pz) + 0.2f, pz); player.yaw = pyaw; }
        if (speedSet) player.vel = V3(sinf(player.yaw), 0, cosf(player.yaw)) * speed0;
        if (cliOverlap && state == RACE) { player.pos = ai[0].pos + V3(0, 0.05f, 0); player.yaw = ai[0].yaw; }
        if (wxSet) { weatherOf[selTrack] = selWeather; writeSave(); } else if (cliCampD < 0) { selWeather = weatherOf[selTrack]; weather = selWeather; }   // (5.0 a campaign event keeps its own)   // remember the weather chosen for each track
        if (cliCareer >= 0) { if (cliQual > 0) career::qual[selTrack] = cliQual; career::enter(selTrack); if (cliCareer > 0) career::startRace_(std::min(cliCareer, 5) - 1); }
        if (cliBr) { if (cliDom) br::startDom(cliBrTrack); else br::start(cliBrTrack); }
        if (netWanted) { nc.skipMenus = true; player.type = selCar; player.paint = selPaint; state = NETJOIN; netConnect(); }   // --connect: straight to the server's lobby
        if (brn::wanted) { char h[96]; snprintf(h, sizeof h, "%s", brn::host); state = NETJOIN; brn::connect(h); }   // --brconnect: the battle royale server
    };
    if (sim) {   // headless: no window, no GL, no audio device. Runs the simulation and prints one JSON line.
        g_noGL = true; startGame(); if (dump) { printDump(stdout); return 0; }
        for (int i = 0; i < skip; i++) { stepFixed(); if (netWanted || nc.on || brn::on || brn::wanted || state == NETJOIN || state == NETLOBBY) net::sleepMs(16); }   // online: the server runs in real time, so must we
        if (brn::wanted) br::printJSONNet(stdout); else if (cliBr) br::printJSON(stdout); else printJSON(stdout); netClose(""); brn::close(""); return 0;
    }
#ifdef FCF_GLES
    const bool useGles = true;
#else
    const bool useGles = false;
#endif
#ifdef FCF_GLES
    const int winMsaa = 0;   // the scene is anti-aliased in its own render target; the screen itself does not need it
#else
    const int winMsaa = shot ? 0 : 4;
#endif
    if (!plat::openDisplay(display, "Fog City Fury", w, h, windowed, useGles, winMsaa)) { fprintf(stderr, "Could not open the display: %s\n", plat::displayError());
#ifdef FCF_GFX_VK
        if (!shot) { char m[400]; snprintf(m, sizeof m, "This is the Vulkan build: it needs a Vulkan 1.3 graphics driver.\n%s\n\nThe OpenGL build (FogCityFury-Windows.exe / FogCityFury-Linux) runs without one.", plat::displayError()); plat::errorBox("Fog City Fury", m); }   // (5.1 Windows: -mwindows has no console to read stderr in)
#endif
        return 1; }
#ifdef FCF_GFX_VK
    fprintf(stderr, "vk: Vulkan %d.%d (%s)\n", (int)VK_API_VERSION_MAJOR(vkp::d.props.apiVersion), (int)VK_API_VERSION_MINOR(vkp::d.props.apiVersion), vkp::d.props.deviceName);   // (5.1 docs/VULKAN.md)
#elif !defined(FCF_GFX_XSDK)
    { const char* ren = (const char*)glGetString(GL_RENDERER); fprintf(stderr, "gl: OpenGL %d.%d (%s)\n", plat::glVersion / 10, plat::glVersion % 10, ren ? ren : "?"); }
    { const char* ve = (const char*)glGetString(GL_VENDOR); const char* vs = (const char*)glGetString(GL_VERSION); fprintf(stderr, "gl: vendor %s, driver %s, compute and tessellation %s\n", ve ? ve : "?", vs ? vs : "?", plat::glVersion >= 45 ? "on" : "off"); }   // (5.6.3 for a driver that draws it wrong: whose, which version)
#endif
#ifdef FCF_GFX_XSDK
    xsdk_log_write("boot: game thread hardware_thread=%u", (unsigned)xsdk_thread_hardware_thread());
    xsdk_log_write("boot: openDisplay complete (%d x %d)", display.width, display.height);
    bootColor(0xFFFF0000);   // red: openDisplay returned
#endif
#if !defined(FCF_GFX_XSDK) && !defined(FCF_GFX_VK)
    if (!loadGL()) { plat::errorBox("Fog City Fury", "This graphics driver does not provide OpenGL 3.3."); return 1; }
#endif
    plat::setVsync(vidVsync);
#ifdef FCF_GLES
    hdrOK = plat::displayExtension("GL_EXT_color_buffer_half_float") || plat::displayExtension("GL_EXT_color_buffer_float");   // nearly every GLES 3 phone; without it the scene is drawn into 8-bit targets
#endif
#ifdef FCF_GFX_XSDK
    hdrOK = false;   // 720p RGBA16F plus depth exceeds Xenos's EDRAM budget
#endif
    if (forceLDR) hdrOK = false;
#ifdef __EMSCRIPTEN__
    { int fb = EM_ASM_INT({ var g = Module.ctx || (GL.currentContext && GL.currentContext.GLctx); if (!g) return -1; return (g.getExtension('EXT_color_buffer_float') ? 1 : 0) + (g.getExtension('EXT_color_buffer_half_float') ? 2 : 0) + (g.getExtension('OES_texture_float_linear') ? 4 : 0); });
      printf("gfx: hdr %d, float targets %d\n", hdrOK ? 1 : 0, fb); }   // (2.9.9.10 what the browser gave: enabled here, as WebGL needs them asked for)
#endif
    {   // what this driver and display can do, for the video settings
        int ms = gfx::maxSamples(); maxAA = ms >= 8 ? 8 : ms >= 4 ? 4 : ms >= 2 ? 2 : 0;
        int fa = gfx::maxAniso();
        maxAF = fa >= 16 ? 16 : fa >= 8 ? 8 : fa >= 4 ? 4 : fa >= 2 ? 2 : 1; vidAA = std::min(vidAA, maxAA); vidAF = std::min(vidAF, maxAF);
        plat::displaySize(display, deskW, deskH);
    }
    gsfx::build();   // (2.9.9.30 the guns' sounds, made before the sound starts)
    if (!shot) { bool ok = false; adev = plat::audioOpen(audioCB, ok); if (ok) plat::audioPause(adev, false); else adev = 0; }
    for (int i = 0; i < plat::padCount() && !pad; i++) if (plat::padIsController(i)) pad = plat::padOpen(i);

#ifdef FCF_GFX_VK
    gl4on = vkp::d.tess;   // (5.1 tessellation, depth copies and the volumetric fog on Vulkan too; not the water's compute: watersim.h)
#elif !defined(FCF_GLES) && !defined(FCF_GFX_XSDK)
    gl4on = plat::glVersion >= 45 && loadGL4();   // (3.6.10.3 tessellation and compute for HIGH)
#endif
    gfx::init();
#ifdef FCF_GFX_XSDK
    xsdk_log_write("boot: gfx::init complete");
    bootColor(0xFFFF8000);   // orange: gfx::init returned
#endif
#define FCF_MAKE_PROG(var, name, vs, common, fs) do { var = makeProg(name, vs, common, fs); \
    /* each program is logged separately to isolate shader-load failures */ \
    FCF_XSDK_PROG_LOG(name); } while (0)
#ifdef FCF_GFX_XSDK
#define FCF_XSDK_PROG_LOG(name) xsdk_log_write("boot: makeProg %s complete", name)
#else
#define FCF_XSDK_PROG_LOG(name) ((void)0)
#endif
    FCF_MAKE_PROG(pWorld, "world", VS_MESH, FS_COMMON, FS_WORLD);
#ifndef FCF_GFX_XSDK
    FCF_MAKE_PROG(pGrass, "grass", VS_GRASS, FS_COMMON, FS_WORLD);
#endif
#if defined(FCF_TEX_LEAN) && !defined(FCF_GFX_VK)   // 5.8.5 (the user: "5.8.4 has shader missing android") Vulkan on a phone: the desktop's text, which vk_shaders.h has (its cars' colours are in their vertices, so the textures' branch is never taken)
    FCF_MAKE_PROG(pCar, "car", VS_MESH, FS_COMMON, FS_CAR);
#else
    static const std::string FS_CAR_TEX = std::string("#define FCF_TEXMAT 1\n") + FS_CAR;   // (3.4: material 6, a model's own textures)
    FCF_MAKE_PROG(pCar, "car", VS_MESH, FS_COMMON, FS_CAR_TEX.c_str());
#if !defined(FCF_GLES) && !defined(__EMSCRIPTEN__)
    if (gl4on) pCarT = makeProgTess(VS_CAR_T, TCS_CAR, TES_CAR, FS_COMMON, FS_CAR_TEX.c_str());
#endif
#endif
#ifndef FCF_GFX_XSDK
#if defined(FCF_GLES) || defined(__EMSCRIPTEN__)
    static const std::string FS_WATER_RIP = std::string("#define FCF_RIPPLE 1\n#define FCF_NOWAKE 1\n") + FS_WATER;   // (3.6.10.34 a phone or the web: the wake drawn as strips, scene.h, not worked out on every pixel)
#else
    static const std::string FS_WATER_RIP = std::string("#define FCF_RIPPLE 1\n") + FS_WATER;
#endif
    FCF_MAKE_PROG(pWater, "water", VS_WATER, FS_COMMON, FS_WATER_RIP.c_str());
#ifndef FCF_GLES
    static const std::string FS_WATER_SIM = std::string("#define FCF_WSIM 1\n") + FS_WATER;   // (3.6.10.3 the ripples simulated: no drawn rings)
    if (gl4on) pWaterT = makeProgTess(VS_WATER_T, TCS_WATER, TES_WATER, FS_COMMON, FS_WATER_SIM.c_str());
#endif
#else
    FCF_MAKE_PROG(pWater, "water", VS_WATER, FS_COMMON, FS_WATER);
#endif
    FCF_MAKE_PROG(pSky, "sky", VS_SKY, FS_COMMON, FS_SKY);
    FCF_MAKE_PROG(pPart, "part", VS_PART, FS_COMMON, FS_PART);
    FCF_MAKE_PROG(pDepth, "depth", VS_MESH, FS_COMMON, FS_DEPTH);
#ifdef FCF_RT
    // 3.6.10.73 ray-traced lighting: Vulkan opened now (the GL context exists, no mesh is uploaded yet); any failure leaves
    // the shadow map, with the reason in the log and the options' help line
    if (!g_noGL && rt::init()) { rt::setPreset(cliRt >= 0 ? cliRt : rtWant >= 0 ? rtWant : rt::autoPreset()); pGbuf = makeProg("gbuf", VS_MESH, "", FS_GBUF); }
    else if (!g_noGL && getenv("FCF_DUMP_PROGS")) pGbuf = makeProg("gbuf", VS_MESH, "", FS_GBUF);   // (5.1 dumped for the Vulkan build's shaders even where this machine cannot trace: make vk-shaders)
#endif
    FCF_MAKE_PROG(pUI, "ui", VS_UI, "", FS_UI_FULL);
    FCF_MAKE_PROG(pMark, "mark", VS_PART, FS_COMMON, FS_MARK);
    FCF_MAKE_PROG(pRing, "ring", VS_PART, FS_COMMON, FS_RING);
    FCF_MAKE_PROG(pGlass, "glass", VS_PART, FS_COMMON, FS_GLASS);
    FCF_MAKE_PROG(pPost, "post", VS_SKY, "", FS_POST);
#if !defined(FCF_GLES) && !defined(FCF_GFX_XSDK) && !defined(__EMSCRIPTEN__) && !defined(FCF_MOBILE)
    pVol = makeProg("volfog", VS_SKY, FS_COMMON, FS_VOLFOG); pVolC = makeProg("volcomp", VS_SKY, "", FS_VOLCOMP);   // (3.6.10.66 the PC alone: not FCF_MAKE_PROG, which every_xbox_program_gets_the_vertex_layout_of_its_vertex_shader reads as the 360's list)
#endif
#ifdef FCF_XENOS_LEAN
    FCF_MAKE_PROG(pSkySpace, "skyspace", VS_SKY, FS_COMMON, FS_SKY);   // (3.3 the space track's sky, a program of its own on the 360)
    FCF_MAKE_PROG(pGround, "ground", VS_MESH, FS_COMMON, FS_WORLD);
    FCF_MAKE_PROG(pRoad, "road", VS_MESH, FS_COMMON, FS_WORLD);
    FCF_MAKE_PROG(pRoadWet, "roadwet", VS_MESH, FS_COMMON, FS_WORLD);
    FCF_MAKE_PROG(pWall, "wall", VS_MESH, FS_COMMON, FS_WORLD);
    FCF_MAKE_PROG(pMisc, "misc", VS_MESH, FS_COMMON, FS_WORLD);
    FCF_MAKE_PROG(pGroundN, "ground_n", VS_MESH, FS_COMMON, FS_WORLD);   // (3.3 by night: the same with the headlights)
    FCF_MAKE_PROG(pRoadN, "road_n", VS_MESH, FS_COMMON, FS_WORLD);
    FCF_MAKE_PROG(pRoadWetN, "roadwet_n", VS_MESH, FS_COMMON, FS_WORLD);
    FCF_MAKE_PROG(pWallN, "wall_n", VS_MESH, FS_COMMON, FS_WORLD);
    FCF_MAKE_PROG(pMiscN, "misc_n", VS_MESH, FS_COMMON, FS_WORLD);
    FCF_MAKE_PROG(pSlime, "slime", VS_MESH, FS_COMMON, FS_WORLD);
    FCF_MAKE_PROG(pPlanet, "planet", VS_MESH, FS_COMMON, FS_WORLD);
#endif
#undef FCF_MAKE_PROG
#undef FCF_XSDK_PROG_LOG
#ifdef FCF_GFX_XSDK
    bootColor(0xFFFFFF00);   // yellow: all makeProg calls returned
#endif
    ui.init();
#ifdef FCF_GFX_XSDK
    xsdk_log_write("boot: ui.init complete");
    bootColor(0xFF00FF00);   // green: ui.init returned
#endif
    gfx::buffer(partBuf, gfx::L_PART); gfx::buffer(markBuf, gfx::L_PART);
    // shadow map
    { gfx::Sampler s; s.compare = true; gfx::tex2D(shadowTex, gfx::DEPTH24, SHADOW, SHADOW, nullptr, s); } gfx::target(shadowFBO, 0, -1, shadowTex);
#ifdef FCF_FAR_SHADOW
    if (!g_noGL) { gfx::Sampler s; s.compare = true; gfx::tex2D(farTex, gfx::DEPTH24, 2048, 2048, nullptr, s); gfx::target(farFBO, 0, -1, farTex); }   // (3.7.1)
#endif
#ifdef FCF_GFX_XSDK
    xsdk_log_write("boot: shadow texture complete");
#endif
    // reflection cubemap (HDR)
    { gfx::Sampler s; s.mips = true; gfx::texCube(cubeTex, hdrOK ? gfx::RGBA16F : gfx::RGBA8, CUBE, s); } gfx::renderbuffer(cubeDepth, gfx::DEPTH24, CUBE, CUBE, 0); gfx::target(cubeFBO, cubeTex, 0, cubeDepth); gfx::use(0, 1, 1);
#ifdef FCF_GFX_XSDK
    xsdk_log_write("boot: cube texture complete");
#endif
    {   // ground detail texture: tileable asphalt grain (red) and stone speckle (green), mipmapped. This is what anisotropic filtering works on.
        const int N = 512; std::vector<unsigned char> px(N * N * 3); Rng dr; dr.s = 99;
        auto lat = [](int x, int y, int per, int o) { unsigned h = (unsigned)((x % per + per) % per) * 374761393u + (unsigned)((y % per + per) % per) * 668265263u + (unsigned)o * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; return ((h ^ (h >> 16)) & 0xFFFF) / 65535.0f; };
        auto pn = [&](float u, float v, int per, int o) { float x = u * per, y = v * per; int xi = (int)floorf(x), yi = (int)floorf(y); float fx = x - xi, fy = y - yi; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
            return lerpf(lerpf(lat(xi, yi, per, o), lat(xi + 1, yi, per, o), fx), lerpf(lat(xi, yi + 1, per, o), lat(xi + 1, yi + 1, per, o), fx), fy); };
        jobs::parallelFor(N, 16, [&](int yA, int yB) { for (int y = yA; y < yB; y++) for (int x = 0; x < N; x++) {   // (3.1 a band of rows a job)
            float u = x / (float)N, v = y / (float)N, g = 0.34f * pn(u, v, 24, 1) + 0.33f * pn(u, v, 64, 2) + 0.33f * pn(u, v, 170, 3), sp = pn(u, v, 128, 4);
            unsigned char* q = &px[(y * N + x) * 3]; q[0] = (unsigned char)(clampf(g, 0, 1) * 255); q[1] = (unsigned char)(clampf((sp - 0.72f) * 5, 0, 1) * 255); q[2] = 0;
        } });
        { gfx::Sampler s; s.mips = true; s.repeat = true; gfx::tex2D(detailTex, gfx::RGB8, N, N, px.data(), s); } if (maxAF > 1) gfx::aniso(detailTex, std::max(1, vidAF)); gfx::bind(6, detailTex); gfx::bind(0, 0);
    }
#ifdef FCF_PERF_NOISE
    { std::vector<unsigned char> px(256 * 256 * 4);
#ifdef FCF_XENOS_LEAN
      // r, g: two four-octave value noises that repeat across the texture (8 lattice cells wide at the coarsest, so
      // texture(uNoise, p/8).r stands in for the shaders' fbm(p)); b: white noise; a: one smooth octave, 16 cells wide
      auto lat = [](int x, int y, int period, uint32_t seed) { uint32_t h = (uint32_t)(x & (period - 1)) * 374761393u + (uint32_t)(y & (period - 1)) * 668265263u + seed * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; return (float)((h ^ (h >> 16)) & 0xFFFFu) / 65535.0f; };
      auto vn = [&](float x, float y, int period, uint32_t seed) { int xi = (int)floorf(x), yi = (int)floorf(y); float fx = x - xi, fy = y - yi; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
          float a = lat(xi, yi, period, seed), b = lat(xi + 1, yi, period, seed), c = lat(xi, yi + 1, period, seed), d = lat(xi + 1, yi + 1, period, seed), top = a + (b - a) * fx, bot = c + (d - c) * fx; return top + (bot - top) * fy; };
      for (int y = 0; y < 256; y++) for (int x = 0; x < 256; x++) { unsigned char* q = &px[(size_t)(y * 256 + x) * 4];
          for (int ch = 0; ch < 2; ch++) { float sum = 0, amp = 0.5f; int cells = 8; for (int o = 0; o < 4; o++) { sum += amp * vn(x * cells / 256.0f, y * cells / 256.0f, cells, 17u + ch * 101u + o); amp *= 0.5f; cells *= 2; } q[ch] = (unsigned char)(clampf(sum / 0.9375f, 0, 1) * 255.0f); }
          q[2] = (unsigned char)(lat(x, y, 256, 7u) * 255.0f); q[3] = (unsigned char)(vn(x / 16.0f, y / 16.0f, 16, 9u) * 255.0f); }
#else
      Rng nr; nr.s = 0x4E4F4953u;
      for (size_t i = 0; i < 256u * 256u; i++) { unsigned char v = (unsigned char)(nr.f() * 256.0f); px[i * 4] = px[i * 4 + 1] = px[i * 4 + 2] = px[i * 4 + 3] = v; }
#endif
      gfx::Sampler s; s.linear = true; s.repeat = true;
#ifdef FCF_XENOS_LEAN
      gfx::tex2D(hashTex, gfx::RGBA8, 256, 256, px.data(), s); gfx::bind(8, hashTex);   // without mip maps, for lookups that jump from cell to cell (rain rings)
      s.mips = true;                                                                    // with them, for everything else: quicker for the GPU far away, and no shimmer
#endif
      gfx::tex2D(noiseTex, gfx::RGBA8, 256, 256, px.data(), s); gfx::bind(7, noiseTex); }
    xsdk_log_write("boot: perf noise texture complete");
#endif
#ifdef FCF_GFX_XSDK
    xsdk_log_write("boot: detail texture complete");
    bootColor(0xFF00FFFF);   // cyan: texture setup returned
#endif

    { unsigned char w[4] = { 255, 255, 255, 255 }; gfx::Sampler s; gfx::tex2D(whiteTex, gfx::RGBA8, 1, 1, w, s); }
    buildCarMeshes();   // (3.6.10.5 the cars and the wheel)
    walltex::build();   // (5.5.1)
    { uint64_t t0 = prof::now(); facade::build(); facadeMs = (float)((prof::now() - t0) / 1e6);   // (3.6.10.57 the façades' layers; 3.6.10.66 the 360 too, packed in one texture)
#ifdef FCF_GFX_XSDK
      xsdk_log_write("boot: facades %d ms", (int)facadeMs);
#endif
    }
    dolphin::init();
#ifdef FCF_GFX_XSDK
    xsdk_log_write("boot: car meshes complete");
    bootColor(0xFF0000FF);   // blue: car meshes returned
#endif
    { MB m; buildKey(m); keyMesh.upload(m); } buildShowdownMeshes(); br::build();
    { MB m; V3 c(0.5f, 0.5f, 0.5f); m.box(0, 0, 1, 1, 0, -1, 1, c, 0, c, 0); boxMesh.upload(m); } polar::build(); sandel::build(); nade::build();
    { MB m; V3 g(0.16f, 0.30f, 0.14f), y(0.95f, 0.72f, 0.05f); m.box(0, 0, 1, 1, 0, -1, 1, g, 0, g, 0); m.box(0, 0, 1.04f, 0.16f, 0, -0.16f, 0.16f, y, 0, y, 0); m.box(0, 0, 0.16f, 1.04f, 0, -0.16f, 0.16f, y, 0, y, 0); crateMesh.upload(m); }
    { MB m; V3 w(0.85f, 0.85f, 0.88f), r(0.85f, 0.10f, 0.06f); m.box(0, 0, 0.085f, 0.42f, 0, -0.085f, 0.085f, w, 0, w, 0); m.box(0, 0.50f, 0.055f, 0.09f, 0, -0.055f, 0.055f, r, 0, r, 0);
      m.box(0, -0.36f, 0.22f, 0.08f, 0, -0.012f, 0.012f, r, 0, r, 0); m.box(0, -0.36f, 0.012f, 0.08f, 0, -0.22f, 0.22f, r, 0, r, 0); rocketMesh.upload(m); }
    { MB m; V3 b(0.10f, 0.45f, 1.0f), w(0.92f, 0.95f, 1.0f);   // shield pick-up: an upright blue badge, edged and crossed in white, narrowing to a point
      for (int k = 0; k < 6; k++) { float y0 = -0.9f + k * 0.3f, hw = k < 3 ? 0.25f + 0.22f * k : 0.75f; m.box(0, 0, hw + 0.06f, 0.11f, 0, y0, y0 + 0.3f, w, 0, w, 0); m.box(0, 0, hw, 0.15f, 0, y0 + (k ? 0 : 0.06f), y0 + 0.3f - (k == 5 ? 0.06f : 0), b, 0, b, 0); }
      m.box(0, 0, 0.07f, 0.17f, 0, -0.7f, 0.82f, w, 0, w, 0); m.box(0, 0, 0.55f, 0.17f, 0, 0.25f, 0.4f, w, 0, w, 0); shieldMesh.upload(m); }
    {   // the nitro jet: three nested glowing cones along -z from the nozzle (drawn added on, so they glow through each other)
        MB m; mech::cyl(m, V3(0, 0, 0), V3(0, 0, -1.0f), 0.17f, 0.0f, 12, V3(0.55f, 0.22f, 0.05f), 3);   // orange outer flame
        mech::cyl(m, V3(0, 0, 0.02f), V3(0, 0, -0.62f), 0.11f, 0.0f, 12, V3(0.25f, 0.42f, 0.95f), 3);    // blue core
        mech::cyl(m, V3(0, 0, 0.04f), V3(0, 0, -0.28f), 0.07f, 0.0f, 10, V3(0.8f, 0.85f, 1.0f), 3);      // white-hot heart
        mech::cyl(m, V3(0, 0, 0.05f), V3(0, 0, -0.02f), 0.13f, 0.13f, 12, V3(0.9f, 0.6f, 0.3f), 3, false);  // the glowing nozzle lip
        jetMesh.upload(m, "jet");
    }
    if (mech::on) { mech::build(); wfx::build(); }
    buildFish();
    startGame();
#ifdef FCF_GFX_XSDK
    xsdk_log_write("boot: startGame complete");
    bootColor(0xFF8000FF);   // purple: startGame returned
    bootColor(0xFFFFFFFF);   // white: startup complete
    const uint64_t bootLoopStart = plat::ticks();
#endif

    if (shot) {
        for (int i = 0; i < skip; i++) { stepFixed(); if (netWanted || nc.on || state == NETJOIN || state == NETLOBBY) net::sleepMs(16); }
        if (posSet && skip > 0) { player.pos = V3(px, W.H(px, pz) + 0.2f, pz); player.yaw = pyaw; player.vel = V3(); player.vf = 0; for (int i = 0; i < 30; i++) stepFixed(); }   // (2.9.9.16 shots: --pos again once the race is set up, and the camera let settle behind)
        int fw, fh;
        for (int i = 0; i < frames; i++) { stepFixed(); plat::beginFrame(display, fw, fh); render(fw, fh);
            if (shotEvery > 0 && i % shotEvery == 0) { gfx::finish(); char nm[512]; snprintf(nm, sizeof nm, "%s.%03d", shot, i / shotEvery); writeBMP(nm, fw, fh); }
            plat::endFrame(display); }
        plat::beginFrame(display, fw, fh);
        render(fw, fh); gfx::finish(); writeBMP(shot, fw, fh); if (capWant) { capWant = false; doCapture(fw, fh); } printJSON(stdout); rt::shutdown();   // (3.7.6 --capnow: a capture of this frame too, as F12)
        plat::endFrame(display);
        return 0;
    }
    if (profFrames > 0) {   // 3.6.10.3 --prof N: N frames, as played, then the table of where the game thread's time went
        int fw, fh; for (int i = 0; i < skip; i++) stepFixed();
        for (auto& s : prof::slot) { s.t = s.tAll = 0; s.n = s.nAll = 0; } prof::framesAll = prof::frames = 0;
        uint64_t cpu = 0;
        for (int i = 0; i < profFrames; i++) {
            uint64_t t0 = plat::ticks(); stepFixed(); plat::beginFrame(display, fw, fh); render(fw, fh); cpu += plat::ticks() - t0;
            plat::endFrame(display); prof::frameDone();
        }
        prof::print(cpu * 1000.0 / plat::tickFreq() / profFrames); gfx::gpuPassPrint(); printf("threads %d\n", jobs::threads());
        return 0;
    }
    if (!simMode && !grngSeeded) grng.s = (uint32_t)plat::ticks() * 2654435761u + 1u;
    if (startState == 0 && !noLogo && logoT < 0) logoT = 0;   // a real start: the logo first   // a real game: a new ring each time (sims and tests stay the same)
    uint64_t last = plat::ticks();
#ifdef FCF_GFX_XSDK
    uint64_t lastRuntimeLog = last;
    uint64_t runtimeFrames = 0, runtimeSlowFrames = 0, runtimeUpdateTicks = 0, runtimeDrawTicks = 0, runtimeBeginTicks = 0, runtimeEndTicks = 0, runtimeMaxFrame = 0, runtimeMaxUpdate = 0, runtimeMaxDraw = 0;
    uint64_t lastFrameDone = 0;
    bool runtimeLogging = false;
#endif
    while (!quit) {
        frameT0 = plat::nowSec();   // (5.0.4 the F3 timer's CPU)
#ifdef __EMSCRIPTEN__
        // 3.0 the browser: hand the frame back to the page (ASYNCIFY keeps this loop as it is), paced to 60 a second
        { static double next = 0; double t = emscripten_get_now(), w = next - t; emscripten_sleep(w > 1 ? (unsigned)w : 0); next = std::max(t, next) + 1000.0 / 60.0; }
        { static double lastSync = 0; double t = emscripten_get_now(); if (t - lastSync > 5000) { lastSync = t;   // saves out to the page's storage
            EM_ASM({ if (!Module.fcfSyncing) { Module.fcfSyncing = 1; FS.syncfs(false, function () { Module.fcfSyncing = 0; }); } }); } }
        { static int bw = 0, bh = 0; int w = EM_ASM_INT({ return window.innerWidth; }), h = EM_ASM_INT({ return window.innerHeight; });   // the game fills the browser window
          if ((w != bw || h != bh) && w > 0 && h > 0) { bw = w; bh = h; SDL_SetWindowSize((SDL_Window*)plat::window(display), w, h); } }
#endif
        static std::vector<plat::Event> evs;
        { static bool rel = false; bool want = me.on && me.alive && state == RACE && !touchOn && !touchMouse; if (want != rel) { rel = want; plat::relativeMouse(rel); } }   // on foot the mouse is captured: it aims
        plat::pollEvents(evs);
        for (const plat::Event& e : evs) {
            if (e.type == plat::EV_QUIT) quit = true;
            if (logoT >= 0 && (e.type == plat::EV_KEY_DOWN || e.type == plat::EV_PAD_DOWN || e.type == plat::EV_FINGER_DOWN || e.type == plat::EV_MOUSE_DOWN)) { logoT = -1; continue; }   // skip the logo
            if (e.type == plat::EV_KEY_DOWN && !e.repeat) {
                if (!padOnly) padUI = false; handleKey(e.key, e.scancode);
            }
            if (e.type == plat::EV_TEXT && state == NETJOIN && !nc.on && srvMode != 0 && !srvSkipText) {   // typing a server address / our name
                std::string tx; for (const char* c = e.text; *c; c++) if (*c > 32 || (*c == ' ' && srvMode == 2)) tx += *c; srvType(tx.c_str());
            }
#ifdef FCF_EDITOR
            if (e.type == plat::EV_PAD_DOWN && (state == EDIT || (state == TRACKSEL && (e.button == SDL_CONTROLLER_BUTTON_X || e.button == SDL_CONTROLLER_BUTTON_BACK)) || (ed::testing && state == PAUSED && e.button == SDL_CONTROLLER_BUTTON_Y))) {
                padUI = true; int b = e.button;
                if (state == TRACKSEL) { onKey(b == SDL_CONTROLLER_BUTTON_X ? SDLK_F4 : SDLK_F6); continue; }   // X: edit this track; BACK: a new one
                if (state == PAUSED) { onKey(SDLK_F4); continue; }                                              // Y in a test drive's pause menu: back to the editor
                if (ed::naming) { if (b == SDL_CONTROLLER_BUTTON_A || b == SDL_CONTROLLER_BUTTON_B || b == SDL_CONTROLLER_BUTTON_START) ed::key(SDLK_RETURN); continue; }
                switch (b) {
                case SDL_CONTROLLER_BUTTON_B: ed::key(SDLK_ESCAPE); break; case SDL_CONTROLLER_BUTTON_X: ed::key(SDLK_DELETE); break;
                case SDL_CONTROLLER_BUTTON_Y: case SDL_CONTROLLER_BUTTON_START: ed::key(SDLK_RETURN); break; case SDL_CONTROLLER_BUTTON_BACK: ed::key(SDLK_z); break;
                case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: ed::key((SDL_Keycode)(SDLK_1 + (ed::tool + ed::NTOOL - 1) % ed::NTOOL)); break; case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: ed::key(SDLK_TAB); break;
                case SDL_CONTROLLER_BUTTON_DPAD_UP: ed::key(SDLK_EQUALS); break; case SDL_CONTROLLER_BUTTON_DPAD_DOWN: ed::key(SDLK_MINUS); break;
                case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: ed::key(SDLK_0); break; case SDL_CONTROLLER_BUTTON_DPAD_LEFT: ed::key(SDLK_9); break;
                case SDL_CONTROLLER_BUTTON_LEFTSTICK: ed::key(SDLK_k); break; case SDL_CONTROLLER_BUTTON_RIGHTSTICK: ed::key(SDLK_x); break;
                default: break;   // (A is read held, in edPadFrame)
                }
                continue;
            }
#endif
            if (e.type == plat::EV_PAD_DOWN) {
                padUI = true; switch (e.button) { case SDL_CONTROLLER_BUTTON_START: onKey(state == RACE || state == PAUSED ? SDLK_ESCAPE : SDLK_RETURN); break; case SDL_CONTROLLER_BUTTON_A: if (state != RACE) onKey(SDLK_RETURN); else if (career::toGrid) career::snapToGrid(); else showdownSkip(); break;
                case SDL_CONTROLLER_BUTTON_B:
                    if (state != RACE) onKey(SDLK_ESCAPE);
                    break;
                case SDL_CONTROLLER_BUTTON_Y:
                    if (state == RACE && jet::isRiding()) jet::holster();   // (3.6.10.33 on the jetski Y draws and holsters)
                    else if (state == RACE && me.on) lastGunToggle();   // (on foot Y swaps back to the last gun)
                    else if (state == RACE) camMode = (camMode + 1) % 3;
                    else onKey(state == TITLE ? SDLK_o : state == NETLOBBY ? SDLK_t : SDLK_q);
                    break;
                case SDL_CONTROLLER_BUTTON_BACK:
                    if (state == PAUSED) state = RACE;
                    doReset();
                    break;
                case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: if (state == OPTS) onKey(SDLK_PAGEUP); else if (!me.on) fireRocket(); break;   // (2.7.1 on foot LB is held to aim down the sights: foot.h; RB and Y change guns)
                case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: if (state == OPTS) onKey(SDLK_TAB); else if (state == RACE && me.on && !jet::isRiding()) cycleGunDir(1); else if (state == PAUSED || state == TITLE) onKey(SDLK_m); break;   // (2.9.9.8 RB paused or on the title: the music, as M)
                case SDL_CONTROLLER_BUTTON_X: if (state == TITLE || state == PAUSED) handleKey(SDLK_F1, SDL_SCANCODE_F1); else if (state == NETJOIN) onKey(SDLK_r); else if (state == RACE && me.on) reloadMe(); break;   // (on foot X reloads)
                case SDL_CONTROLLER_BUTTON_DPAD_LEFT: if (state == RACE && !me.on) switchItem(); else onKey(SDLK_LEFT); break;   // (2.9.8.3 in the car the D-pad: left / right switch shield and ghost, up uses it)
                case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: if (state == RACE && !me.on) switchItem(); else if (state == RACE && jet::isRiding()) cycleGunDir(1); else if (state == RACE && me.on) swapShoulder(); else onKey(SDLK_RIGHT); break;   // (2.9.9.29 on foot: the other shoulder)
                case SDL_CONTROLLER_BUTTON_DPAD_UP:
                    if (state == RACE && !me.on) useItem();
                    else if (state == RACE && me.on) throwGrenade();   // (2.9.9.29 on foot: a grenade; RB still changes guns)
                    else onKey(SDLK_UP);
                    break;
                case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
                    if (state == RACE) footToggle();
                    else onKey(SDLK_DOWN);
                    break;
                }
            }
#ifdef FCF_EDITOR
            if (state == EVEDIT && !touchMouse) {   // the event editor: mouse on the map or the panel, keys held for flying
                if (e.type == plat::EV_TEXT) evx::text(e.text);
                if (e.type == plat::EV_KEY_UP) evx::key(e.key, false);
                if (e.type == plat::EV_MOUSE_DOWN || e.type == plat::EV_MOUSE_UP || e.type == plat::EV_MOUSE_MOVE) {
                    int ww = 1, wh = 1; plat::windowSize(plat::window(display), ww, wh); float mx = e.x * uiW / ww, my = e.y * 720.0f / wh;
                    evx::mouseMove(mx, my); if (e.type == plat::EV_MOUSE_DOWN) evx::mouseDown(e.button); else if (e.type == plat::EV_MOUSE_UP) evx::mouseUp();
                }
                if (e.type == plat::EV_MOUSE_WHEEL) evx::zoom(e.yrel);
            }
            if (state == EDIT && !touchMouse) {   // the editor: the mouse works on the map
                if (e.type == plat::EV_TEXT) ed::text(e.text);
                if (e.type == plat::EV_MOUSE_DOWN || e.type == plat::EV_MOUSE_UP || e.type == plat::EV_MOUSE_MOVE) {
                    int ww = 1, wh = 1; plat::windowSize(plat::window(display), ww, wh); float mx = e.x * uiW / ww, my = e.y * 720.0f / wh;
                    ed::mouseMove(mx, my); if (e.type == plat::EV_MOUSE_DOWN) ed::mouseDown(e.button); else if (e.type == plat::EV_MOUSE_UP) ed::mouseUp();
                }
                if (e.type == plat::EV_MOUSE_WHEEL) ed::zoom(e.yrel);
            }
#endif
            if (e.type == plat::EV_PAD_ADDED && !pad) pad = plat::padOpen(e.padIndex);
            if (e.type == plat::EV_FINGER_DOWN) { if (++capFingers == 3) capWant = true; touchDown((SDL_FingerID)e.fingerId, e.x * uiW, e.y * 720); }   // (3.7.6 three fingers down at once: a capture)
            if (e.type == plat::EV_FINGER_MOVE) touchMove((SDL_FingerID)e.fingerId, e.x * uiW, e.y * 720);
            if (e.type == plat::EV_FINGER_UP) { capFingers = std::max(0, capFingers - 1); touchUp((SDL_FingerID)e.fingerId); }
            if (touchMouse && (e.type == plat::EV_MOUSE_DOWN || e.type == plat::EV_MOUSE_UP || e.type == plat::EV_MOUSE_MOVE) && e.which != plat::touchMouseId()) {   // --touch on a desktop: the mouse is a finger
                int ww = 1, wh = 1; plat::windowSize(plat::window(display), ww, wh); float mx = e.x * uiW / ww, my = e.y * 720.0f / wh;
                if (e.type == plat::EV_MOUSE_DOWN) touchDown(-2, mx, my); else if (e.type == plat::EV_MOUSE_UP) touchUp(-2); else touchMove(-2, mx, my);
            }
            if (me.on && state == RACE && !touchMouse) {   // on foot the mouse turns the camera and its left button is the trigger
                if (e.type == plat::EV_MOUSE_MOVE && e.which != plat::touchMouseId()) { footMouseX += e.xrel; footMouseY += e.yrel; if (e.xrel != 0 || e.yrel != 0) footLookMouse = true; }
                if ((e.type == plat::EV_MOUSE_DOWN || e.type == plat::EV_MOUSE_UP) && e.which != plat::touchMouseId() && e.button == SDL_BUTTON_LEFT) footMouseFire = e.type == plat::EV_MOUSE_DOWN;
                if ((e.type == plat::EV_MOUSE_DOWN || e.type == plat::EV_MOUSE_UP) && e.which != plat::touchMouseId() && e.button == SDL_BUTTON_RIGHT) footMouseAds = e.type == plat::EV_MOUSE_DOWN;   // (held: aim down the sights)
                if (e.type == plat::EV_MOUSE_WHEEL && e.yrel != 0) cycleGunDir(e.yrel > 0 ? -1 : 1);   // (2.7 the wheel: up the previous gun, down the next)
            }
            if (e.type == plat::EV_BG_ENTER) { if (state == RACE && !netRace) state = PAUSED; if (adev) plat::audioPause(adev, true); }   // phone call, home button
            if (e.type == plat::EV_FG_ENTER && adev) plat::audioPause(adev, false);
#if defined(FCF_GFX_VK) && defined(__ANDROID__)
            if (e.type == plat::EV_BG_ENTER) vkp::loseSurface();   // 5.3.0 Vulkan on Android: the surface goes with the background, and comes back with the app
            if (e.type == plat::EV_FG_ENTER) vkp::regainSurface();
#endif
        }
        uint64_t now = plat::ticks(); float dt = clampf((now - last) / (float)plat::tickFreq(), 0.0005f, 0.05f); last = now;
        frameDt = dt;
#ifdef FCF_EDITOR
        bool onTape = evx::testing && !netRace && (state == RACE || state == RESULTS || state == PAUSED);   // fcfedit's preview: fixed steps, on its tape
#else
        bool onTape = false;
#endif
        if (!onTape && slowT > 0) { slowT -= dt; dt *= 0.3f; }   // slow motion on a wreck
#ifdef FCF_GFX_XSDK
        uint64_t updateBegin = plat::ticks();
#endif
#ifdef FCF_EDITOR
        if (onTape) evx::tape::frameStep(dt); else
#endif
        update(dt); int fw, fh;
#ifdef FCF_GFX_XSDK
        uint64_t updateTicks = plat::ticks() - updateBegin;
        uint64_t drawBegin = plat::ticks(), drawRenderTicks = 0;
#endif
#ifdef FCF_GFX_XSDK
        uint64_t bootElapsed = now - bootLoopStart, bootSecond = (uint64_t)plat::tickFreq();
#ifdef FCF_XSDK_BOOT_COLORS
        if (bootElapsed < bootSecond * 5) bootColorFrame(((bootElapsed / bootSecond) & 1) ? 0xFF000000 : 0xFFFFFFFF);
        else
#else
        (void)bootElapsed; (void)bootSecond;
#endif
        {
            // Three spans: beginFrame waits for the GPU to free the frame's stream memory, render is CPU work building
            // and sending draws, endFrame waits for the present (vsync) and resolves.
            uint64_t t0 = plat::ticks(); plat::beginFrame(display, fw, fh); uint64_t t1 = plat::ticks();
            if (fw > 0 && fh > 0) { render(fw, fh); if (capWant) { capWant = false; doCapture(fw, fh); } }
            uint64_t t2 = plat::ticks(); plat::endFrame(display); uint64_t t3 = plat::ticks();
#if defined(FCF_GFX_VK) && defined(__ANDROID__)
            { static bool okSaid = false; if (!okSaid && display.frameCount > 300) { okSaid = true; if (const char* dir = SDL_AndroidGetInternalStoragePath()) { std::string p = std::string(dir) + "/vk_trying"; remove(p.c_str()); } } }   // 5.3.0 five seconds drawn: Vulkan works on this phone (the app's Java side tries the OpenGL ES game next time if this file is still there: it crashed or hung)
#endif
            runtimeBeginTicks += t1 - t0; runtimeEndTicks += t3 - t2; drawRenderTicks = t2 - t1;
        }
#else
        plat::beginFrame(display, fw, fh); if (fw > 0 && fh > 0) { render(fw, fh); if (capWant) { capWant = false; doCapture(fw, fh); } } plat::endFrame(display);
#endif
#ifdef FCF_GFX_XSDK
        uint64_t frameDone = plat::ticks(); (void)drawBegin;
        double tickFrequency = plat::tickFreq();
        if (display.frameCount >= 3) {
            if (!runtimeLogging) { runtimeLogging = true; lastRuntimeLog = frameDone; }
            // A frame is slow when it took longer than one 60 Hz refresh (with a little slack), measured end to end.
            uint64_t frameTicks = lastFrameDone ? frameDone - lastFrameDone : 0;
            runtimeFrames++; runtimeUpdateTicks += updateTicks; runtimeDrawTicks += drawRenderTicks;
            runtimeMaxFrame = std::max(runtimeMaxFrame, frameTicks); runtimeMaxUpdate = std::max(runtimeMaxUpdate, updateTicks); runtimeMaxDraw = std::max(runtimeMaxDraw, drawRenderTicks);
            if (frameTicks > (uint64_t)(tickFrequency * 0.0175)) runtimeSlowFrames++;
        }
        if (runtimeLogging && frameDone - lastRuntimeLog >= (uint64_t)tickFrequency) {
            double elapsed = (frameDone - lastRuntimeLog) / tickFrequency;
            // Averages per frame (ms) and the worst frame of the second. update and render are CPU time on the game
            // thread; gpu_wait is beginFrame waiting for the GPU, vsync_wait is endFrame waiting for the present.
            // CPU-bound: update+render near 16.7 with small waits. GPU-bound: gpu_wait large.
            double ms = 1000.0 / tickFrequency, n = runtimeFrames ? (double)runtimeFrames : 1.0;
            xsdk_log_write("perf: fps=%.1f slow=%u/%u update=%.2f(max %.2f) render=%.2f(max %.2f) gpu_wait=%.2f vsync_wait=%.2f worst_frame=%.2f state=%d",
                runtimeFrames / elapsed,(unsigned)runtimeSlowFrames,(unsigned)runtimeFrames,
                runtimeUpdateTicks * ms / n, runtimeMaxUpdate * ms, runtimeDrawTicks * ms / n, runtimeMaxDraw * ms,
                runtimeBeginTicks * ms / n, runtimeEndTicks * ms / n, runtimeMaxFrame * ms, (int)state);
            { char top[256]; prof::top(top, sizeof top, 6); xsdk_log_write("perf-top: %s", top); }   // (3.6.10.3 the game thread's slowest parts, ms a frame)
            if (adev) { XsdkAudioStats a; xsdk_audio_stats(&a); xsdk_log_write("audio: played=%u silent=%u",(unsigned)a.played,(unsigned)a.silent); }
            lastRuntimeLog = plat::ticks(); runtimeFrames = runtimeSlowFrames = runtimeUpdateTicks = runtimeDrawTicks = runtimeBeginTicks = runtimeEndTicks = runtimeMaxFrame = runtimeMaxUpdate = runtimeMaxDraw = 0;
        }
        lastFrameDone = frameDone; prof::frameDone();
        static int bootFrames = 0;
        if (bootFrames < 3) xsdk_log_write("boot: frame %d complete", ++bootFrames);
#endif
    }
    netClose(""); writeSave(); if (adev) plat::audioClose(adev); plat::closeDisplay(display); return 0;
}
