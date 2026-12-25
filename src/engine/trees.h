// trees.h - 6.4 the PC's trees (the user: "Can we add modern trees"). A few trees of each kind are grown at start-up, as meshes: a
// trunk that forks into limbs, branches and twigs, and modelled leaves on them (no pictures of leaves on cards: a leaf's edge is
// a real one, so its shadow is right in the shadow map and to the ray tracer's rays alike). World::treeList (world.h) says where
// each stands, its kind, its turn and its size; scene.h trees:: draws them, near ones whole, far ones as clumps.
// Phones, the web and the 360 keep the two cones world.h treeInto() builds.
#pragma once
#if !defined(FCF_GLES) && !defined(FCF_MOBILE) && !defined(FCF_GFX_XSDK) && !defined(__EMSCRIPTEN__)
#define FCF_TREES 1
#endif
namespace treegen {
// 6.6 (the user: "can we also have bigger tree varietes and small forrest areas away from the cities") the last four: a coast redwood, 24 m; a live
// oak, wider than it is tall; a birch, slim and pale; ferns, for the ground under them. World::forests (world.h) says where
enum Kind { T_PLANE, T_PINE, T_CYPRESS, T_GUM, T_PALM, T_REDWOOD, T_OAK, T_BIRCH, T_FERN, KINDS };
struct Dim { float mid, r, trunk; }; static const Dim DIM[KINDS] = { { 3.4f, 4.4f, 0.22f }, { 3.4f, 4.4f, 0.22f }, { 3.4f, 4.4f, 0.22f }, { 3.4f, 4.4f, 0.22f }, { 3.4f, 4.4f, 0.22f }, { 11.5f, 13.5f, 0.52f }, { 5.8f, 9.0f, 0.42f }, { 5.0f, 6.0f, 0.15f }, { 0.4f, 1.2f, 0 } };   // (the middle of it, how far out it reaches, half its trunk; at size 1)   // (a street tree, broad and round; a conifer; Monterey cypress, flat and windswept; eucalyptus, tall and open; a fan of fronds)
static const int VARS = 3, LODS = 3;   // (three different trees a kind; whole, simpler, clumps)
struct Grower {
    MB m; Rng r, q; int lod = 0, kind = 0; V3 mid; float R = 2; V3 bark, leaf;   // (r shapes the wood, the same for every level; q the leaves. mid, R: the crown's middle and size, for the light on it)
    void vert(V3 p, V3 n, V3 c, float sway, float phase, float mat) { Vtx v; v.px = p.x; v.py = p.y; v.pz = p.z; v.nx = n.x; v.ny = n.y; v.nz = n.z; v.r = c.x; v.g = c.y; v.b = c.z; v.u = sway; v.v = phase; v.mat = mat; m.v.push_back(v); }
    static float sway(V3 p) { return clampf((p.y - 0.8f) / 6.0f, 0, 1) + 0.12f * clampf(hypotf(p.x, p.z) / 2.5f, 0, 1); }   // (how far the wind moves it: nothing at the foot)
    // a length of wood from a to b: rounded, its bark lit by the shader
    void wood(V3 a, V3 b, float ra, float rb) {
        const int N = lod == 0 ? (ra > 0.09f ? 9 : ra > 0.035f ? 6 : 4) : ra > 0.09f ? 5 : 3; const V3 d = norm(b - a), s = norm(cross(d, fabsf(d.y) < 0.9f ? V3(0, 1, 0) : V3(1, 0, 0))), t = cross(d, s); const unsigned k = (unsigned)m.v.size();
        for (int i = 0; i <= N; i++) { const float u = i * 6.2831853f / N; const V3 n = s * cosf(u) + t * sinf(u); vert(a + n * ra, n, bark, sway(a), 0, 3.02f); vert(b + n * rb, n, bark, sway(b), 0, 3.02f); }
        for (int i = 0; i < N; i++) { const unsigned o = k + i * 2; for (unsigned e : { 0u, 2u, 3u, 0u, 3u, 1u }) m.idx.push_back(o + e); } }
    V3 lit(V3 p) const { const V3 o = p - mid; return norm(o * (1 / R) * 0.9f + V3(0, 0.35f, 0)); }   // (a crown is lit as a round thing, or its thousand leaves glitter)
    float shade(V3 p) const { const V3 o = p - mid; const float d = clampf(len(o) / R, 0, 1.15f); return (0.42f + 0.58f * d * d) * (0.86f + 0.16f * clampf(o.y / R, -1, 1)); }   // (dark inside and beneath)
    // one leaf: four corners, folded a little along its rib. at: its stalk; d: the way it points; w: across
    void blade(V3 at, V3 d, V3 up, float L, float W, V3 c, float ph) {
        const V3 w = norm(cross(d, up)), n = norm(lit(at) + V3(q.r(-0.3f, 0.3f), q.r(-0.2f, 0.3f), q.r(-0.3f, 0.3f))); const V3 fold = up * (-0.18f * W); const unsigned k = (unsigned)m.v.size(); const float s = sway(at);
        vert(at, n, c * 0.86f, s, ph, 3.0f); vert(at + d * (L * 0.45f) + w * W * 0.5f + fold, n, c, s, ph + 0.4f, 3.0f); vert(at + d * L, n, c * 1.08f, s, ph + 0.8f, 3.0f); vert(at + d * (L * 0.45f) - w * W * 0.5f + fold, n, c, s, ph + 0.4f, 3.0f);
        for (unsigned e : { 0u, 1u, 2u, 0u, 2u, 3u }) m.idx.push_back(k + e); }
    V3 any() { for (;;) { const V3 v(q.r(-1, 1), q.r(-1, 1), q.r(-1, 1)); const float l = len(v); if (l > 0.1f && l < 1) return v; } }
    V3 tone(V3 p) { return leaf * (shade(p) * q.r(0.82f, 1.16f)) + V3(0.03f, 0.02f, 0) * q.f(); }
    void clump(V3 c, float rx, float ry) {   // from afar: a lump of leaves, eight faces, none regular
        V3 p[6] = { V3(rx, 0, 0), V3(0, 0, rx), V3(-rx, 0, 0), V3(0, 0, -rx), V3(0, ry, 0), V3(0, -ry, 0) }; for (V3& v : p) v = c + v * q.r(0.8f, 1.2f) + V3(q.r(-0.2f, 0.2f), q.r(-0.15f, 0.15f), q.r(-0.2f, 0.2f)) * rx;
        for (int k = 0; k < 8; k++) { const V3 t[3] = { p[k % 4], p[(k + 1) % 4], p[k < 4 ? 4 : 5] }; const V3 mc = (t[0] + t[1] + t[2]) * (1 / 3.0f); const V3 n = norm(norm(mc - c) * 0.6f + lit(mc)), col = tone(mc) * 0.92f; const unsigned b = (unsigned)m.v.size(); for (const V3& v : t) vert(v, n, col, sway(v), 0, 3.0f); for (unsigned e : { 0u, 1u, 2u }) m.idx.push_back(b + e); } }
    // the leaves round a twig's end: n of them in a flattened ball
    void leaves(V3 c, V3 dir, float rad, float flat, int n, float L, float W, float droop) {
        if (lod == 2) return; if (lod == 1) { n = std::max(3, n / 7); L *= 2.1f; W *= 2.5f; }
        for (int k = 0; k < n; k++) { const V3 o = any(); const V3 p = c + V3(o.x * rad, o.y * rad * flat, o.z * rad); V3 d = norm(o + dir * 0.5f + V3(q.r(-0.5f, 0.5f), q.r(-0.5f, 0.4f) - droop, q.r(-0.5f, 0.5f))); const V3 up = norm(V3(q.r(-0.6f, 0.6f), 1, q.r(-0.6f, 0.6f))); const float z = q.r(0.75f, 1.25f); blade(p, d, up, L * z, W * z, tone(p), q.r(0, 6)); } }
};
// a branch, and all that grows from it. lift: how it turns up (or, below 0, over) as it goes
struct Habit { int kids[3]; float len[4], spread[3], lift[4], thin; int leafN; float leafL, leafW, ball, flat, droop; };
static void limb(Grower& g, const Habit& h, V3 a, V3 d, float ra, int depth) {
    const int S = depth == 0 ? 4 : g.lod == 0 ? 3 : 2; const float L = h.len[depth] * g.r.r(0.85f, 1.15f); V3 p = a; float r0 = ra; const float r1 = ra * (depth == 0 ? 0.68f : h.thin);
    V3 mids[4]; for (int k = 0; k < 4; k++) { const V3 j(g.r.r(-1, 1), g.r.r(-0.5f, 0.5f), g.r.r(-1, 1)); if (k >= S) continue; d = norm(d + j * (depth == 0 ? 0.07f : 0.20f) + V3(0, h.lift[depth] / S, 0)); const V3 q = p + d * (L / S); const float r2 = ra + (r1 - ra) * (k + 1) / S; if (g.lod < 2 ? (depth < 3 || g.lod == 0) : depth < 1) g.wood(p, q, r0, r2); p = q; r0 = r2; mids[k] = q; }
    if (depth == 3) { g.leaves(p, d, h.ball, h.flat, h.leafN, h.leafL, h.leafW, h.droop); return; }
    if (depth == 2) { if (g.lod == 2) g.clump(p + d * h.len[3] * 0.5f, h.ball * 1.75f, h.ball * 1.5f * std::max(0.55f, h.flat)); g.leaves(mids[0], d, h.ball * 0.8f, h.flat, h.leafN / 2, h.leafL, h.leafW, h.droop); }
    const int n = h.kids[depth]; const float t0 = g.r.r(0, 6.28f); const V3 s = norm(cross(d, fabsf(d.y) < 0.95f ? V3(0, 1, 0) : V3(1, 0, 0))), t = cross(d, s);
    for (int k = 0; k < n; k++) { const float u = t0 + k * 6.2832f / n + g.r.r(-0.3f, 0.3f), sp = h.spread[depth] * g.r.r(0.75f, 1.2f); const bool lead = k == 0 && depth > 0; const V3 dir = norm(d * cosf(lead ? sp * 0.3f : sp) + (s * cosf(u) + t * sinf(u)) * sinf(lead ? sp * 0.3f : sp)); const V3 from = depth == 0 && k % 2 ? mids[2] : p; limb(g, h, from, dir, r1 * (lead ? 0.9f : 0.72f), depth + 1); }
}
static void redwood(Grower& g) {   // a trunk like a mast, bare a third of the way up, then short boughs that droop, layer on layer, in a narrow crown
    const float H = 24.0f, B0 = 6.5f; const V3 lean(g.r.r(-0.012f, 0.012f), 1, g.r.r(-0.012f, 0.012f)); auto at = [&](float y) { return V3(lean.x * y, y, lean.z * y); }; auto rad = [&](float y) { return 0.50f * powf(clampf(1 - y / (H + 0.3f), 0, 1), 0.8f) + 0.35f * expf(-std::max(0.0f, y) * 1.1f); };
    const int S = g.lod == 0 ? 12 : g.lod == 1 ? 7 : 4; for (int k = 0; k < S; k++) { const float u0 = (float)k / S, u1 = (float)(k + 1) / S, y0 = k ? H * u0 * u0 : -0.6f, y1 = H * u1 * u1; g.wood(at(y0), at(y1), rad(y0), rad(y1)); }
    if (g.lod == 0) for (int k = 0; k < 7; k++) { const float a = k * 0.8976f + 0.3f; g.wood(V3(cosf(a) * 1.05f, -0.4f, sinf(a) * 1.05f), V3(cosf(a) * 0.42f, 1.5f, sinf(a) * 0.42f), 0.16f, 0.10f); }   // (its buttressed foot)
    const int W = g.lod == 2 ? 8 : g.lod == 1 ? 24 : 36; float turn = g.r.f() * 6;
    for (int w = 0; w < W; w++) { const float u = (w + 0.5f) / W, y = B0 + (H - B0 - 0.3f) * u, L = (3.1f * powf(1 - u, 0.7f) * (0.72f + 0.28f * smooth(0, 0.18f, u)) + 0.25f) * g.r.r(0.8f, 1.15f); turn += 0.9f;
        if (g.lod == 2) { const V3 c = at(y), apex = at(std::min(H + 0.3f, y + 3.4f)); for (int b = 0; b < 7; b++) { const float a0 = turn + b * 0.8976f, a1 = a0 + 0.8976f, l0 = L * g.q.r(0.62f, 0.95f), l1 = L * g.q.r(0.62f, 0.95f), dr = 0.7f + 0.2f * L; const V3 A = c + V3(cosf(a0) * l0, -dr * g.q.r(0.5f, 1.2f), sinf(a0) * l0), Bp = c + V3(cosf(a1) * l1, -dr * g.q.r(0.5f, 1.2f), sinf(a1) * l1), n = norm(V3(cosf((a0 + a1) / 2), 0.45f, sinf((a0 + a1) / 2))); const unsigned i0 = (unsigned)g.m.v.size(); const V3 col = g.leaf * (0.65f + 0.4f * u) * g.q.r(0.75f, 1.1f); g.vert(A, n, col, g.sway(A) * 0.5f, 0, 3.0f); g.vert(Bp, n, col, g.sway(Bp) * 0.5f, 0, 3.0f); g.vert(apex, n, col * 0.55f, g.sway(apex) * 0.5f, 0, 3.0f); for (unsigned e : { 0u, 1u, 2u }) g.m.idx.push_back(i0 + e); } continue; }
        const int B = u > 0.85f ? 5 : g.lod ? 6 : 7; for (int b = 0; b < B; b++) { if (u < 0.2f && g.r.f() < 0.35f) continue; const float a = turn + b * 6.2832f / B + g.r.r(-0.35f, 0.35f), l = L * g.r.r(0.65f, 1.15f), y1 = y + g.r.r(-0.35f, 0.35f); const V3 o(cosf(a), 0, sinf(a)), sd(-o.z, 0, o.x), from = at(y1); auto bow = [&](float t) { return from + o * (l * t) + V3(0, l * (0.05f * t - 0.55f * t * t * (1 - 0.5f * u) + 0.16f * t * t * t), 0); };
            if (g.lod == 0) g.wood(from, bow(0.65f), 0.055f * (1 - u * 0.6f), 0.015f);
            const int N = std::max(3, (int)(l * (g.lod ? 2.7f : 5.4f))); for (int k = 0; k < N; k++) { const float t = 0.16f + 0.84f * (k + g.q.f()) / N; const V3 c = bow(t), fw = norm(bow(std::min(1.0f, t + 0.1f)) - bow(t - 0.1f)); const float z = l * 0.30f * (1.15f - t * 0.7f) + 0.16f; const V3 col = g.leaf * ((0.42f + 0.62f * t) * (0.75f + 0.32f * u) * g.q.r(0.80f, 1.15f));
                for (int e = -1; e <= 1; e += 2) g.blade(c, norm(fw * 0.7f + sd * (float)e * 0.85f + V3(0, -0.35f, 0)), V3(0, 1, 0), z * (g.lod ? 1.45f : 1.12f), z * (g.lod ? 1.05f : 0.62f), col, g.q.r(0, 6)); if (g.lod == 0 && k % 2 == 0) g.blade(c, norm(fw + V3(0, 0.45f, 0)), sd, z * 0.8f, z * 0.34f, col * 1.1f, g.q.r(0, 6)); } } }
}
static void fern(Grower& g) {   // a shuttlecock of fronds, a metre high
    const int F = g.lod == 2 ? 6 : 11; for (int f = 0; f < F; f++) { const float a = f * 6.2832f / F + g.r.r(-0.2f, 0.2f), L = g.r.r(0.75f, 1.15f); const V3 o(cosf(a), 0, sinf(a)), sd(-o.z, 0, o.x); auto rib = [&](float t) { return o * (L * (0.08f + 0.92f * t)) + V3(0, L * (1.45f * t - 1.15f * t * t), 0); }; const V3 col = g.leaf * g.q.r(0.8f, 1.15f);
        if (g.lod == 2) { const V3 A = rib(0), B = rib(0.6f) + sd * 0.17f, C = rib(0.6f) - sd * 0.17f, D = rib(1); const V3 n = norm(V3(o.x * 0.3f, 1, o.z * 0.3f)); const unsigned k = (unsigned)g.m.v.size(); g.vert(A, n, col * 0.6f, 0, 0, 3.0f); g.vert(B, n, col, 0.05f, 0, 3.0f); g.vert(D, n, col, 0.08f, 0, 3.0f); g.vert(C, n, col, 0.05f, 0, 3.0f); for (unsigned e : { 0u, 1u, 2u, 0u, 2u, 3u }) g.m.idx.push_back(k + e); continue; }
        const int N = g.lod ? 4 : 10; for (int k = 0; k < N; k++) { const float t = 0.14f + 0.86f * (k + 0.5f) / N, z = 0.34f * sinf(3.0f * (0.10f + 0.86f * t)) + 0.04f; const V3 c = rib(t), fw = norm(rib(std::min(1.0f, t + 0.08f)) - rib(t - 0.08f)); for (int e = -1; e <= 1; e += 2) g.blade(c, norm(fw * 0.5f + sd * (float)e + V3(0, -0.12f, 0)), V3(0, 1, 0), z, g.lod ? 0.20f : 0.085f, col * (0.65f + 0.45f * t), t * 3); } }
}
static void pine(Grower& g) {   // whorls of boughs, long below and short above, each hung with sprays of needles
    const float H = 7.0f; V3 p(0, -0.5f, 0); const V3 lean(g.r.r(-0.03f, 0.03f), 1, g.r.r(-0.03f, 0.03f)); auto at = [&](float y) { return V3(lean.x * y, y, lean.z * y); };
    for (int k = 0; k < 5; k++) { const float y0 = k ? H * k / 5 : -0.5f, y1 = H * (k + 1) / 5; if (g.lod < 2 || k < 1) g.wood(at(y0), at(y1), 0.21f * (1 - y0 / H * 0.95f), 0.21f * (1 - y1 / H * 0.95f)); } (void)p;
    const int W = g.lod == 2 ? 6 : g.lod == 1 ? 11 : 17; float turn = g.r.f() * 6;
    for (int w = 0; w < W; w++) { const float u = (w + 0.5f) / W, y = 1.15f + (H - 1.3f) * u, L = (1.95f * powf(1 - u, 0.85f) + 0.16f) * g.r.r(0.86f, 1.1f); const int B = g.lod == 2 ? 5 : u > 0.8f ? 5 : 7; turn += 0.9f;
        if (g.lod == 2) { const V3 c = at(y); const float drop = 0.55f + 0.2f * L, top = 0.75f; const V3 apex = at(std::min(H + 0.15f, y + top + 0.35f)); for (int b = 0; b < 7; b++) { const float a0 = turn + b * 0.8976f, a1 = a0 + 0.8976f, l0 = L * g.q.r(0.85f, 1.15f), l1 = L * g.q.r(0.85f, 1.15f); const V3 A = c + V3(cosf(a0) * l0, -drop * 0.5f, sinf(a0) * l0), Bp = c + V3(cosf(a1) * l1, -drop * 0.5f, sinf(a1) * l1), n = norm(V3(cosf((a0 + a1) / 2), 0.55f, sinf((a0 + a1) / 2))); const unsigned i0 = (unsigned)g.m.v.size(); const V3 col = g.leaf * (0.72f + 0.35f * u) * g.q.r(0.8f, 1.1f); g.vert(A, n, col, g.sway(A), 0, 3.0f); g.vert(Bp, n, col, g.sway(Bp), 0, 3.0f); g.vert(apex, n, col * 0.6f, g.sway(apex), 0, 3.0f); for (unsigned e : { 0u, 1u, 2u }) g.m.idx.push_back(i0 + e); } continue; }
        for (int b = 0; b < B; b++) { const float a = turn + b * 6.2832f / B + g.r.r(-0.2f, 0.2f), l = L * g.r.r(0.8f, 1.12f); const V3 o(cosf(a), 0, sinf(a)), sd(-o.z, 0, o.x), from = at(y); auto bow = [&](float t) { return from + o * (l * t) + V3(0, l * (0.10f * t - 0.42f * t * t * (1 - 0.6f * u) + 0.10f * t * t * t), 0); };
            if (g.lod == 0) g.wood(from, bow(0.6f), 0.035f * (1 - u * 0.6f), 0.012f);
            const int N = std::max(3, (int)(l * (g.lod ? 4.2f : 10))); for (int k = 0; k < N; k++) { const float t = 0.14f + 0.86f * (k + g.q.f()) / N; const V3 c = bow(t), fw = norm(bow(std::min(1.0f, t + 0.1f)) - bow(t - 0.1f)); const float z = l * 0.34f * (1.15f - t * 0.75f) + 0.09f; const V3 col = g.leaf * ((0.45f + 0.6f * t) * (0.8f + 0.25f * u) * g.q.r(0.82f, 1.15f));
                for (int e = -1; e <= 1; e += 2) g.blade(c, norm(fw * 0.75f + sd * (float)e * 0.8f + V3(0, -0.22f, 0)), V3(0, 1, 0), z * (g.lod ? 1.35f : 1), z * (g.lod ? 0.62f : 0.36f), col, g.q.r(0, 6)); if (g.lod == 0 && k % 2 == 0) g.blade(c, norm(fw + V3(0, 0.5f, 0)), sd, z * 0.8f, z * 0.3f, col * 1.1f, g.q.r(0, 6)); } } }
}
static void palm(Grower& g) {   // a ringed trunk with a slow curve, and a crown of fronds, the old ones hanging
    const float H = 6.3f; const float bx = g.r.r(-0.7f, 0.7f), bz = g.r.r(-0.7f, 0.7f); auto at = [&](float u) { return V3(bx * u * u, -0.5f + (H + 0.5f) * u, bz * u * u); }; const int S = g.lod == 0 ? 22 : g.lod == 1 ? 6 : 2;
    for (int k = 0; k < S; k++) { const float u = (float)k / S, v = (float)(k + 1) / S; const float ra = 0.15f - 0.05f * u + 0.09f * powf(1 - u, 6); g.wood(at(u), at(v), ra * (g.lod == 0 ? 1.10f : 1), (0.15f - 0.05f * v + 0.09f * powf(1 - v, 6)) * (g.lod == 0 ? 0.93f : 1)); }
    const V3 top = at(1); g.mid = top; g.R = 2.2f; const int F = g.lod == 2 ? 11 : 19;
    for (int f = 0; f < F; f++) { const float a = f * 2.39996f + g.r.r(-0.15f, 0.15f), el = 1.25f - 1.75f * f / F + g.r.r(-0.08f, 0.08f), L = g.r.r(2.0f, 2.5f); const V3 o(cosf(a), 0, sinf(a)), sd(-o.z, 0, o.x); auto rib = [&](float t) { return top + o * (L * t * cosf(el * (1 - 0.5f * t)) ) + V3(0, L * (sinf(el) * t - 0.62f * t * t), 0); }; const V3 col = g.leaf * (f > F * 3 / 4 ? 0.72f : 1.0f) * g.q.r(0.85f, 1.1f) + (f > F * 5 / 6 ? V3(0.10f, 0.05f, 0) : V3());
        const int N = g.lod == 0 ? 24 : g.lod == 1 ? 8 : 0; if (g.lod == 0) for (int k = 0; k < 5; k++) { const V3 keep = g.bark; g.bark = g.leaf * 1.1f; g.wood(rib(k / 5.0f), rib((k + 1) / 5.0f), 0.022f - 0.003f * k, 0.019f - 0.003f * k); g.bark = keep; }
        for (int k = 0; k < N; k++) { const float t = 0.12f + 0.88f * (k + 0.5f) / N; const V3 c = rib(t), fw = norm(rib(std::min(1.0f, t + 0.06f)) - rib(t - 0.06f)); const float z = 0.72f * sinf(3.0f * std::min(0.96f, t * 0.9f + 0.12f)) + 0.12f; for (int e = -1; e <= 1; e += 2) g.blade(c, norm(fw * 0.55f + sd * (float)e + V3(0, -0.45f - 0.3f * t, 0)), V3(0, 1, 0), z, g.lod ? 0.30f : 0.095f, col * (0.8f + 0.3f * t), t * 5); }
        if (g.lod == 2) for (int k = 0; k < 2; k++) { const V3 A = rib(k * 0.5f + 0.05f), B = rib(k * 0.5f + 0.52f); for (int e = -1; e <= 1; e += 2) { const V3 C = (A + B) * 0.5f + sd * (0.42f * e) + V3(0, -0.24f, 0); const V3 n = norm(g.lit(C) + V3(0, 0.4f, 0)); const unsigned i0 = (unsigned)g.m.v.size(); g.vert(A, n, col, g.sway(A), 0, 3.0f); g.vert(B, n, col, g.sway(B), 0, 3.0f); g.vert(C, n, col * 0.85f, g.sway(C), 0, 3.0f); for (unsigned q : { 0u, 1u, 2u }) g.m.idx.push_back(i0 + q); } } }
}
static void grow(int kind, int var, int lod, bool snow, MB& out) {
    static const V3 BARK[KINDS] = { { 0.30f, 0.25f, 0.19f }, { 0.20f, 0.13f, 0.09f }, { 0.25f, 0.20f, 0.16f }, { 0.56f, 0.50f, 0.42f }, { 0.34f, 0.28f, 0.21f }, { 0.36f, 0.17f, 0.10f }, { 0.22f, 0.18f, 0.14f }, { 0.74f, 0.72f, 0.66f }, { 0.2f, 0.2f, 0.1f } }, LEAF[KINDS] = { { 0.17f, 0.30f, 0.07f }, { 0.07f, 0.17f, 0.08f }, { 0.09f, 0.19f, 0.07f }, { 0.20f, 0.29f, 0.15f }, { 0.17f, 0.30f, 0.09f }, { 0.07f, 0.16f, 0.07f }, { 0.11f, 0.20f, 0.06f }, { 0.31f, 0.38f, 0.09f }, { 0.13f, 0.28f, 0.07f } };
    Grower g; g.r.s = 9137u + kind * 7919u + var * 104729u; g.r.f(); g.q.s = g.r.s * 31u + lod; g.q.f(); g.lod = lod; g.kind = kind; g.bark = BARK[kind]; g.leaf = LEAF[kind]; if (snow) { g.leaf = g.leaf * 0.35f + V3(0.80f, 0.84f, 0.90f) * 0.65f; }
    //                             kids          len                          spread                lift                          thin  leaves  L      W      ball   flat   droop
    static const Habit PLANE = { { 5, 3, 3 }, { 1.9f, 1.75f, 1.0f, 0.55f }, { 0.78f, 0.62f, 0.75f }, { 0.1f, 0.45f, 0.25f, 0.05f }, 0.62f, 62, 0.21f, 0.15f, 0.62f, 0.85f, 0.25f };
    static const Habit CYPR = { { 5, 4, 3 }, { 2.3f, 1.8f, 1.0f, 0.45f }, { 0.75f, 0.60f, 0.70f }, { 0.0f, 0.10f, -0.05f, 0.35f }, 0.66f, 58, 0.15f, 0.08f, 0.55f, 0.42f, -0.5f };
    static const Habit GUM = { { 4, 3, 3 }, { 2.7f, 1.9f, 1.1f, 0.60f }, { 0.52f, 0.55f, 0.75f }, { 0.1f, 0.40f, 0.20f, -0.5f }, 0.62f, 44, 0.27f, 0.065f, 0.52f, 0.95f, 1.5f };
    static const Habit OAK = { { 6, 4, 3 }, { 3.1f, 3.7f, 2.2f, 1.0f }, { 0.86f, 0.62f, 0.75f }, { 0.0f, 0.34f, 0.10f, 0.12f }, 0.64f, 74, 0.30f, 0.19f, 1.02f, 0.70f, 0.1f };
    static const Habit BIRCH = { { 7, 3, 3 }, { 5.2f, 1.9f, 0.95f, 0.55f }, { 0.55f, 0.55f, 0.80f }, { 0.02f, 0.45f, 0.10f, -0.45f }, 0.52f, 40, 0.17f, 0.12f, 0.55f, 1.15f, 0.7f };
    if (kind == T_REDWOOD) { g.mid = V3(0, 14.0f, 0); g.R = 8.0f; redwood(g); } else if (kind == T_FERN) { g.mid = V3(0, -0.5f, 0); g.R = 1.4f; fern(g); }
    else if (kind == T_OAK || kind == T_BIRCH) { const bool oak = kind == T_OAK; g.mid = V3(0, oak ? 5.9f : 6.2f, 0); g.R = oak ? 5.6f : 3.0f; limb(g, oak ? OAK : BIRCH, V3(0, -0.45f, 0), norm(V3(g.r.r(-0.09f, 0.09f), 1, g.r.r(-0.09f, 0.09f))), oak ? 0.42f : 0.15f, 0); if (lod < 2 && oak) for (int k = 0; k < 6; k++) { const float a = k * 1.0472f; g.wood(V3(cosf(a) * 0.80f, -0.35f, sinf(a) * 0.80f), V3(cosf(a) * 0.22f, 0.7f, sinf(a) * 0.22f), 0.15f, 0.12f); } }
    else if (kind == T_PINE) { g.mid = V3(0, 3.2f, 0); g.R = 2.6f; pine(g); } else if (kind == T_PALM) palm(g);
    else { const Habit& h = kind == T_PLANE ? PLANE : kind == T_CYPRESS ? CYPR : GUM; g.mid = V3(0, kind == T_PLANE ? 4.0f : kind == T_CYPRESS ? 4.2f : 5.0f, 0); g.R = kind == T_GUM ? 2.5f : 2.7f; const V3 d = kind == T_CYPRESS ? norm(V3(0.30f, 1, 0.08f)) : norm(V3(g.r.r(-0.08f, 0.08f), 1, g.r.r(-0.08f, 0.08f)));   // (the cypress leans from the sea wind)
        limb(g, h, V3(0, -0.45f, 0), d, 0.20f, 0); if (lod < 2) for (int k = 0; k < 5; k++) { const float a = k * 1.2566f; g.wood(V3(cosf(a) * 0.34f, -0.35f, sinf(a) * 0.34f), V3(cosf(a) * 0.10f, 0.45f, sinf(a) * 0.10f), 0.085f, 0.07f); } }   // (the roots' flare)
    out = std::move(g.m);
}
// which kind grows where: by the island, in groves (one kind mostly, a few others among it)
static int kindAt(int track, float x, float z, float y, bool town, uint32_t h) {
    static const uint8_t MIX[8][4] = { { T_PLANE, T_CYPRESS, T_PINE, T_PLANE }, { T_PALM, T_PLANE, T_CYPRESS, T_PALM }, { T_PINE, T_PINE, T_PLANE, T_CYPRESS }, { T_PLANE, T_PALM, T_PLANE, T_CYPRESS }, { T_GUM, T_CYPRESS, T_PINE, T_GUM }, { T_PALM, T_PLANE, T_PALM, T_GUM }, { T_CYPRESS, T_PINE, T_GUM, T_PLANE }, { T_PLANE, T_PINE, T_GUM, T_CYPRESS } };
    const int gx = (int)floorf(x / 85), gz = (int)floorf(z / 85); uint32_t g = (uint32_t)(gx * 73856093) ^ (uint32_t)(gz * 19349663) ^ (uint32_t)(track * 83492791); g ^= g >> 13; g *= 1274126177u; g ^= g >> 16; const uint8_t* M = MIX[track >= 0 && track < 7 ? track : 7];
    int k = M[(h & 15) < 3 ? (h >> 4) & 3 : town ? (g & 1 ? 0 : 3) : g & 3]; if (k == T_PALM && y > 22) k = T_PLANE; return k;   // (no palms on the heights)
}
}   // namespace treegen
