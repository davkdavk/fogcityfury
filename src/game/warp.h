#pragma once
// warp.h - 6.7 bent air (the user: "I'd also like to venture into post processing as well, like lensing around the laser sniper
// shot and other things"). What bends the picture this frame, for the last pass (FS_POST's uWarp): the sniper's laser, a glass
// rod of air that pulls in what is behind it and lets go; a blast's ring running out; the shimmer over hot barrels and nitro.
// At most eight at a time, the strongest. Behind a wall it bends nothing (the depth says). PC only. Part of game.cpp.
namespace warp {
enum Kind { BEAM, RING, HEAT };
struct Warp { V3 a, b; float t, life, r, k; Kind kind; };
static std::vector<Warp> all; static int made = 0, shown = 0;
static float& AMOUNT = cv::f("post_lens", 1.0f, 0, 4, "how much lasers, blasts and hot air bend the picture (0: not at all)", cv::LOOK);
static void add(Kind k, V3 a, V3 b, float life, float r, float s) { if (AMOUNT <= 0 || g_noGL) return; made++; if (all.size() > 60) all.erase(all.begin()); all.push_back({ a, b, 0, life, r, s, k }); }
static void beam(V3 a, V3 b) { add(BEAM, a, b, 0.55f, 0.42f, 1.0f); }
static void ring(V3 p, float reach) { add(RING, p, p, 0.30f + reach * 0.035f, reach, 1.0f); }
static void heat(V3 a, V3 b, float r, float k) { add(HEAT, a, b, 0.05f, r, k); }   // (said again each step it is hot)
static void step(float dt) { for (size_t i = 0; i < all.size();) { if ((all[i].t += dt) > all[i].life) { all[i] = all.back(); all.pop_back(); } else i++; } }
// on the screen: x times the picture's shape, y, 0 at the bottom left; w its distance. fy: the projection's m[5]
static void send(Prog& p, const M4& V, const M4& P, float asp) {
    float A[32] = {}, B[32] = {}, C[32] = {}; int n = 0; struct S { float w; const Warp* q; V3 a, b; }; std::vector<S> s;
    auto view = [&](V3 q) { return V3(V.m[0] * q.x + V.m[4] * q.y + V.m[8] * q.z + V.m[12], V.m[1] * q.x + V.m[5] * q.y + V.m[9] * q.z + V.m[13], -(V.m[2] * q.x + V.m[6] * q.y + V.m[10] * q.z + V.m[14])); };
    if (AMOUNT > 0) for (const Warp& q : all) { V3 a = view(q.a), b = view(q.b); const float NZ = 0.35f; if (a.z < NZ && b.z < NZ) continue; if (a.z < NZ) a = b + (a - b) * ((b.z - NZ) / (b.z - a.z)); else if (b.z < NZ) b = a + (b - a) * ((a.z - NZ) / (a.z - b.z));
        s.push_back({ q.k * q.r / std::min(a.z, b.z) * (q.kind == HEAT ? 0.3f : 1.0f), &q, a, b }); }
    std::sort(s.begin(), s.end(), [](const S& x, const S& y) { return x.w > y.w; });
    for (const S& q : s) { if (n == 8) break; const Warp& w = *q.q; const float u = w.t / w.life; auto at = [&](V3 v, float& x, float& y) { x = (v.x * P.m[0] / v.z * 0.5f + 0.5f) * asp; y = v.y * P.m[5] / v.z * 0.5f + 0.5f; };
        at(q.a, A[n * 4], A[n * 4 + 1]); at(q.b, A[n * 4 + 2], A[n * 4 + 3]); const float f = P.m[5] * 0.5f;
        float r = w.r, k = w.k * AMOUNT; if (w.kind == BEAM) { r *= 0.55f + 0.9f * sqrtf(u); k *= (1 - u) * (1 - u); } if (w.kind == RING) { r *= 1 - (1 - u) * (1 - u); k *= (1 - u); }
        B[n * 4] = std::min(r * f / q.a.z, 1.2f); B[n * 4 + 1] = std::min(r * f / q.b.z, 1.2f); B[n * 4 + 2] = k; B[n * 4 + 3] = (float)w.kind; C[n * 4] = 1 / len(q.a); C[n * 4 + 1] = 1 / len(q.b); C[n * 4 + 2] = w.t; C[n * 4 + 3] = len(w.b - w.a); n++; }
    shown = n; p.f1("uWarpN", (float)n); if (n) { p.v4n("uWarpA", 8, A); p.v4n("uWarpB", 8, B); p.v4n("uWarpC", 8, C); }
}
}   // namespace warp
static void debrisJson(FILE* o);   // (debris.h)
