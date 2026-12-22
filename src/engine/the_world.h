// the_world.h - the world you are in, and what needs it: the calm behind its shoals, its swell; a Quake 2 level below it
// 6.0 part of the one translation unit: it uses what is included above it (docs/MODULES.md).
#pragma once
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
static bool q2Have = false;   // 3.9.9 a Quake 2 level is loaded (q2level.h): it lies far under the town, where the town's ground, water and buildings aren't
static bool q2Deep(V3 p) { return q2Have && p.y < -1600; }
static bool (*q2WaterFn)(V3) = nullptr;   // (3.9.10 the level's water at a point, q2level.h)
