// waves.h - the sea's height anywhere: swell, tide, the lake's courses, boats' wakes
// 6.0 out of game.cpp, word for word. Part of the one translation unit: it uses what is included above it (docs/MODULES.md).
#pragma once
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
