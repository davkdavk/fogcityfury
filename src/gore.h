// gore.h - 5.6.0 what the fighters are made of, and what comes out of them (the user: "The explosions need to be a
// misture of meat chunks, electric sparks and little cogs"; "i want the chest to be transparent and beating heart"). The
// meshes: meat chunks (three lumpy shapes), a cog, a heart, a tube (the vessels, the spine's links, built from points),
// and burst(): a blown-off head or a body blown apart throwing chunks of meat and cogs (gibs, foot.h: they fly, bounce
// and settle) with electric blue-white sparks, orange ones and a spray of blood. Part of game.cpp; included from foot.h.
#pragma once
namespace gore {
static Mesh meat[3], cog, heart, tube;
static bool built = false;
static int bursts = 0, meatThrown = 0, cogsThrown = 0, sparksThrown = 0;   // (tests)
// a lumpy ball: a sphere pushed in and out by a few bumps (seed), each vertex its own normal from its neighbours
static void lump(MB& m, float r, int seed, V3 col, float mat, float squash = 1.0f) {
    const int NA = 10, NB = 7; size_t v0 = m.v.size(), i0 = m.idx.size(); unsigned s = 2654435761u * (seed + 1);
    auto rnd = [&]() { s = s * 1664525u + 1013904223u; return (s >> 8) * (1.0f / 16777216.0f); };
    V3 bump[4]; float bk[4]; for (int k = 0; k < 4; k++) { bump[k] = norm(V3(rnd() * 2 - 1, rnd() * 2 - 1, rnd() * 2 - 1)); bk[k] = (rnd() - 0.4f) * 0.55f; }
    for (int b = 0; b <= NB; b++) for (int a = 0; a <= NA; a++) {
        float th = (float)M_PI * b / NB, ph = 2 * (float)M_PI * a / NA; V3 d(sinf(th) * cosf(ph), cosf(th), sinf(th) * sinf(ph));
        float k = 1; for (int q = 0; q < 4; q++) k += bk[q] * std::max(0.0f, dot(d, bump[q]));
        V3 p(d.x * r * k, d.y * r * k * squash, d.z * r * k); m.add(p, d, col, 0, 0, mat); }
    for (int b = 0; b < NB; b++) for (int a = 0; a < NA; a++) { unsigned i = (unsigned)(v0 + b * (NA + 1) + a), j = i + NA + 1;
        m.idx.push_back(i); m.idx.push_back(i + 1); m.idx.push_back(j); m.idx.push_back(i + 1); m.idx.push_back(j + 1); m.idx.push_back(j); }
    m.smoothNormals(v0, i0);
}
// a cog: a ring with teeth round it and a hole through it, flat faces (lies in x-y, its axle along z)
static void buildCog(MB& m, float r, float th, int teeth, V3 col, float mat) {
    const int N = teeth * 4; const float ri = r * 0.38f, rt = r * 1.22f;
    auto rad = [&](int i) { int q = i % 4; return q == 1 || q == 2 ? rt : r; };
    for (int i = 0; i < N; i++) {
        float a0 = 2 * (float)M_PI * i / N, a1 = 2 * (float)M_PI * (i + 1) / N; float r0 = rad(i), r1 = rad(i + 1);
        V3 o0(cosf(a0) * r0, sinf(a0) * r0, 0), o1(cosf(a1) * r1, sinf(a1) * r1, 0), n0(cosf(a0) * ri, sinf(a0) * ri, 0), n1(cosf(a1) * ri, sinf(a1) * ri, 0), dz(0, 0, th * 0.5f);
        m.quad(n0 + dz, o0 + dz, o1 + dz, n1 + dz, col, mat);                 // front face
        m.quad(n1 - dz, o1 - dz, o0 - dz, n0 - dz, col, mat);                 // back face
        m.quad(o0 + dz, o0 - dz, o1 - dz, o1 + dz, col, mat);                 // its rim (a tooth's side and top)
        m.quad(n1 + dz, n1 - dz, n0 - dz, n0 + dz, col * 0.6f, mat);          // the hole
    }
}
// the heart: a sphere drawn down to a point at the bottom (a little to its left), its top parted into two lobes; about
// 11 cm tall at size 1; facing +z, the mannequin's way
static void buildHeart(MB& m, float s, V3 col, float mat) {
    const int NA = 16, NB = 12; size_t v0 = m.v.size(), i0 = m.idx.size();
    for (int b = 0; b <= NB; b++) for (int a = 0; a <= NA; a++) {
        float th = (float)M_PI * b / NB, ph = 2 * (float)M_PI * a / NA; V3 d(sinf(th) * cosf(ph), cosf(th), sinf(th) * sinf(ph)); V3 p = d;
        if (p.y < 0) { float t = 1 + p.y * 0.8f; p.x = p.x * t + 0.22f * (-p.y); p.z *= t; p.y *= 1.35f; }
        else p.y -= 0.42f * expf(-p.x * p.x * 18.0f) * p.y;
        p.z *= 0.8f; m.add(p * (0.05f * s), d, col, 0, 0, mat); }
    for (int b = 0; b < NB; b++) for (int a = 0; a < NA; a++) { unsigned i = (unsigned)(v0 + b * (NA + 1) + a), j = i + NA + 1;
        m.idx.push_back(i); m.idx.push_back(i + 1); m.idx.push_back(j); m.idx.push_back(i + 1); m.idx.push_back(j + 1); m.idx.push_back(j); }
    m.smoothNormals(v0, i0);
}
// a tube through points (radius r0 to r1 along it), 8 sides
static void tubeAlong(MB& m, const std::vector<V3>& pts, float r0, float r1, V3 col, float mat) {
    if (pts.size() < 2) return; const int S = 8; size_t v0 = m.v.size(), i0 = m.idx.size();
    for (size_t k = 0; k < pts.size(); k++) {
        V3 t = norm(pts[std::min(k + 1, pts.size() - 1)] - pts[k > 0 ? k - 1 : 0]); V3 u = fabsf(t.y) < 0.9f ? norm(cross(t, V3(0, 1, 0))) : norm(cross(t, V3(1, 0, 0))), w = cross(t, u);
        float r = r0 + (r1 - r0) * k / (pts.size() - 1);
        for (int i = 0; i <= S; i++) { float a = 2 * (float)M_PI * i / S; V3 d = u * cosf(a) + w * sinf(a); m.add(pts[k] + d * r, d, col, 0, 0, mat); } }
    for (size_t k = 0; k + 1 < pts.size(); k++) for (int i = 0; i < S; i++) { unsigned a = (unsigned)(v0 + k * (S + 1) + i), b = a + S + 1;
        m.idx.push_back(a); m.idx.push_back(b); m.idx.push_back(a + 1); m.idx.push_back(a + 1); m.idx.push_back(b); m.idx.push_back(b + 1); }
    m.smoothNormals(v0, i0);
}
static const V3 MEAT(0.50f, 0.035f, 0.04f), STEEL(0.62f, 0.62f, 0.66f), BRASS(0.85f, 0.62f, 0.25f);
static void build() {
    if (built || g_noGL) return; built = true;
    for (int k = 0; k < 3; k++) { MB m; lump(m, 0.055f + 0.015f * k, 11 + k * 7, MEAT, 1, 0.75f); meat[k].upload(m); }   // (paint, the meat's red as uPaint: it shines wet)
    { MB m; buildCog(m, 0.030f, 0.012f, 9, STEEL, 1); cog.upload(m); }
    { MB m; buildHeart(m, 1.0f, V3(0.78f, 0.05f, 0.06f), 4); heart.upload(m); }   // (4: lit by uBrake as it beats, as a tail lamp is)
    { MB m; tubeAlong(m, { V3(0, 0, 0), V3(0, 1, 0) }, 1, 1, V3(0.6f, 0.04f, 0.05f), 4); tube.upload(m); }
}
static unsigned seed = 77u;   // (its own numbers, not grng: what it throws is for the eye only, and the game's own dice stay as they were)
static float rr(float a, float b) { seed = seed * 1664525u + 1013904223u; return a + (b - a) * ((seed >> 8) * (1.0f / 16777216.0f)); }
// a burst at c, thrown the way dir (a shot's way, or none): k 1 a head, more for a whole body
static void burst(V3 c, V3 dir, float k) {
    bursts++; V3 d0 = len(dir) > 0.1f ? norm(dir) : V3();
    int nm = (int)(7 * k + 0.5f), nc = (int)(6 * k + 0.5f);
    for (int i = 0; i < nm + nc; i++) {
        Gib g; g.p = c + V3(rr(-0.1f, 0.1f), rr(-0.1f, 0.15f), rr(-0.1f, 0.1f)); V3 out = norm(V3(rr(-1, 1), rr(-0.1f, 1.2f), rr(-1, 1)));
        g.v = out * rr(2.5f, 7.5f) * (0.7f + 0.3f * k) + d0 * rr(1.5f, 4.5f) + V3(0, rr(1.5f, 4.0f), 0);
        g.rx = rr(0, 6.28f); g.ry = rr(0, 6.28f); g.spinX = rr(-16, 16); g.spinY = rr(-12, 12); g.age = 0;
        if (i < nm) { g.kind = K_MEAT; g.part = i % 3; meatThrown++; } else { g.kind = K_COG; g.part = 0; g.v = g.v * 1.15f; cogsThrown++; }
        gibs.push_back(g);
    }
    int ne = (int)(36 * k), no = (int)(22 * k);   // electric sparks (blue-white, fast, short) and orange ones (slower, falling)
    for (int i = 0; i < ne; i++) { V3 d = norm(V3(rr(-1, 1), rr(-0.3f, 1.3f), rr(-1, 1))); spawn(c, d * rr(5, 16) + d0 * 3.0f, rr(0.12f, 0.35f), rr(0.03f, 0.06f), 0, V3(1.8f, 2.8f, 5.0f), 1, 1, -4, 0.04f); }   // (stretched along their flight: streaks)
    for (int i = 0; i < no; i++) { V3 d = norm(V3(rr(-1, 1), rr(-0.1f, 1.3f), rr(-1, 1))); spawn(c, d * rr(3, 10), rr(0.4f, 0.9f), rr(0.04f, 0.07f), 0, V3(4, 2.6f, 0.8f), 1, 1, -12); }
    for (int i = 0; i < (int)(40 * k); i++) { V3 d = norm(V3(rr(-1, 1), rr(-0.2f, 1.3f), rr(-1, 1))); spawn(c, d * rr(2, 9) + d0 * 2.0f, rr(0.5f, 1.2f), rr(0.06f, 0.18f), 0, BLOOD * rr(0.7f, 1.6f), 1, 0, -14); }   // blood
    for (int i = 0; i < 3; i++) spawn(c, V3(rr(-0.6f, 0.6f), rr(0.6f, 1.6f), rr(-0.6f, 0.6f)), rr(0.5f, 0.9f), 0.45f, 1.6f, V3(0.22f, 0.22f, 0.24f), 0.5f, 0, 0.2f);   // a puff of smoke
    sparksThrown += ne + no;
    sfx(c, 2400, 0.12f, 0.35f, 2, -1500); sfx(c, 95, 0.3f, 0.6f, 1, -40);   // (a crackle, and the wet thump)
}
}   // namespace gore
