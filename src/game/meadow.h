#pragma once
// meadow.h - 6.8 the PC's grass (the user, with a picture of a green, windy hillside: "Could we do grass like this ?"). Part of game.cpp.
//
// Not a mesh of the island's grass but one small patch of blades for each of three distances, drawn again on every square of
// ground near you: the program (VS_MEADOW) stands each blade on the land's height, as tall as the mow map says (a texel a metre
// round the camera, from World::grassTall), bent by the wind, and laid over where the tread map says something went. The blades in
// a patch are in no order, so the first half of them is half the grass: the GRASS setting and the distance only shorten the draw.
// Phones, the web and the 360 keep the old tufts (scene.h grass).
static void setCommon(Prog& p, const M4& VP, V3 cam, float hdr);   // (scene.h)
#ifdef FCF_TREES
namespace meadow {
static int& ON = cv::i("fx_meadow", 1, 0, 1, "the thick grass (0: the old tufts)", cv::LOOK); static float& TALL = cv::f("grass_height", 1.0f, 0.2f, 2, "how tall the grass stands", cv::LOOK); static float& DENSE = cv::f("grass_density", 1.0f, 0.1f, 1.6f, "blades to the square metre, 1: 80 near you", cv::LOOK);
static float& FAR_ = cv::f("grass_distance", 1.0f, 0.3f, 2.0f, "how far off it is drawn, on top of opt_draw; 1: 440 m at 100%", cv::LOOK);
static Prog prog; static int blades = 0, squares = 0, blooms = 0, filled = 0, stamps = 0;
static bool on() { return ON && !g_noGL; }
struct Ring { float tile; int n, seg; float w, in0, in1, out0, out1; Mesh m; };
static Ring rings[] = { { 8, 5120 * 8 / 5, 3, 0.0165f, -2, -1, 15, 25, {} }, { 16, 6656 * 8 / 5, 2, 0.034f, 15, 25, 44, 62, {} }, { 32, 7168 * 8 / 5, 1, 0.078f, 44, 62, 92, 118, {} }, { 64, 7168 * 8 / 5, 1, 0.21f, 92, 118, 160, 220, {} } };   // (6.9.5 the fourth)
static Mesh extra, bloom; static const int NEXTRA = 420, NBLOOM = 4 * 336;   // the flowers and seed heads of an 8 m square; further off the flowers of a 16 m one, a head of two triangles each
static void make() {
    Rng g; for (Ring& r : rings) { MB m; for (int b = 0; b < r.n; b++) { const V3 at(g.r(0, 1), g.r(0, 1), 0), c(g.r(0, 1), g.r(0, 1), g.r(0, 1)); const float a = g.r(0, 1), q = g.r(0, 1); unsigned first = 0;
            for (int s = 0; s <= r.seg; s++) { const float t = (float)s / r.seg; for (int k = 0; k < (s == r.seg ? 1 : 2); k++) { const unsigned i = m.add(V3(at.x, at.y, t), V3(s == r.seg ? 0.0f : k ? 1.0f : -1.0f, a, q), c, 0, 0, 0); if (!s && !k) first = i; } }
            for (int s = 0; s < r.seg; s++) { const unsigned i = first + s * 2; m.idx.push_back(i); m.idx.push_back(i + 1); m.idx.push_back(i + 2); if (s < r.seg - 1) { m.idx.push_back(i + 1); m.idx.push_back(i + 3); m.idx.push_back(i + 2); } } }
        auto up = g_rtUpload; g_rtUpload = nullptr; r.m.upload(m, "meadow"); g_rtUpload = up; }
    MB m; for (int b = 0; b < NEXTRA; b++) { const V3 at(g.r(0, 1), g.r(0, 1), 0), c(g.r(0, 1), g.r(0, 1), g.r(0, 1)); const float a = g.r(0, 1), q = g.r(0, 1), kind = b % 5 == 0 ? 2.0f : 1.0f;   // (aM 1 a flower, 2 a seed head; the stalk, then the head: uv its corner)
        const unsigned i = m.add(V3(at.x, at.y, 0), V3(-0.6f, a, q), c, 0, 0, kind); m.add(V3(at.x, at.y, 0), V3(0.6f, a, q), c, 0, 0, kind); m.add(V3(at.x, at.y, 1), V3(0, a, q), c, 0, 0, kind); for (unsigned k : { 0u, 1u, 2u }) m.idx.push_back(i + k);
        const int N = kind > 1.5f ? 4 : 10; const unsigned h = m.add(V3(at.x, at.y, 1), V3(0, a, q), c, 0.001f, 0, kind); for (int k = 0; k < N; k++) { const float an = 6.2832f * k / N, z = kind > 1.5f ? 1.0f : k & 1 ? 1.0f : 0.62f; m.add(V3(at.x, at.y, 1), V3(0, a, q), c, cosf(an) * z, sinf(an) * z, kind); } for (int k = 0; k < N; k++) { m.idx.push_back(h); m.idx.push_back(h + 1 + k); m.idx.push_back(h + 1 + (k + 1) % N); } }
    auto up = g_rtUpload; g_rtUpload = nullptr; extra.upload(m, "meadow flowers");
    MB o; for (int b = 0; b < NBLOOM; b++) { const V3 at(g.r(0, 1), g.r(0, 1), 1), c(g.r(0, 1), g.r(0, 1), g.r(0, 1)); const float a = g.r(0, 1), q = g.r(0, 1); unsigned i = 0; for (int k = 0; k < 4; k++) { const unsigned v = o.add(at, V3(0, a, q), c, k == 0 ? 0.85f : k == 2 ? -0.85f : 0.0f, k == 1 ? 0.85f : k == 3 ? -0.85f : 0.0f, 1.0f); if (!k) i = v; } for (unsigned k : { 0u, 1u, 2u, 0u, 2u, 3u }) o.idx.push_back(i + k); }
    bloom.upload(o, "meadow far flowers"); g_rtUpload = up;
}
// ---- the mow map: 256 m round the camera, wrapped, a texel a metre: r how tall (0 none), g dry or green, b flowers, a a slow patchiness ----
static const int M = 256; static gfx::Tex mowT = 0, treadT = 0; static uint8_t mow[M * M * 4]; static int cx[M * M], cz[M * M], gen = -1; static bool mowNew = false;
static uint8_t b8(float v) { return (uint8_t)(clampf(v, 0, 1) * 255 + 0.5f); }
static void fill(V3 cam) {
    const bool fresh = gen != W.gen; if (fresh) { gen = W.gen; for (int i = 0; i < M * M; i++) cx[i] = 1 << 30; memset(mow, 0, sizeof mow); mowNew = true; } const int ox = (int)floorf(cam.x), oz = (int)floorf(cam.z); static int lx = 1 << 30, lz = 0; static bool behind = true; if (!fresh && !behind && lx == ox && lz == oz) return; lx = ox; lz = oz; behind = false;
    const auto t0 = std::chrono::steady_clock::now(); int k = 0;
    for (int R = 0; R < M / 2; R++) for (int side = 0; side < 4; side++) for (int e = -R; e < std::max(R, 1); e++) {   // (squares outwards: what is near first)
        const int dx = side == 0 ? e : side == 1 ? R : side == 2 ? -e : -R, dz = side == 0 ? -R : side == 1 ? e : side == 2 ? R : -e, x = ox + dx, z = oz + dz, i = (z & (M - 1)) * M + (x & (M - 1)); if (cx[i] == x && cz[i] == z) continue;
        uint8_t* p = mow + i * 4; cx[i] = x; cz[i] = z; mowNew = true; filled++; const float fx = x + 0.5f, fz = z + 0.5f, t = W.grassTall(fx, fz); p[0] = b8(t * 0.8f); if (t > 0) { p[1] = b8(fbm(fx * 0.02f, fz * 0.02f, 3)); p[2] = b8((vnoise(fx * 0.045f + 40, fz * 0.045f) - 0.45f) * 3.5f); p[3] = b8(vnoise(fx * 0.012f, fz * 0.012f + 9)); } else p[1] = 128;
        if (!fresh && (++k & 63) == 0 && std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count() > 0.8f) { behind = true; return; } }
}
// ---- 6.9.5 the coarse one, for what is past the near one: 1024 m round the camera, a texel four metres, each the least of five spots in it (so no grass on a road's edge) ----
static gfx::Tex farT = 0; static uint8_t farM[M * M * 4]; static int fx_[M * M], fz_[M * M], farGen = -1; static bool farNew = false;
static void fillFar(V3 cam, float reach) {
    const bool fresh = farGen != W.gen; if (fresh) { farGen = W.gen; for (int& i : fx_) i = 1 << 30; memset(farM, 0, sizeof farM); farNew = true; } const int ox = (int)floorf(cam.x / 4), oz = (int)floorf(cam.z / 4), N = std::min(M / 2, (int)(reach / 4) + 18); static int lx = 1 << 30, lz = 0, ln = 0; static bool behind = true; if (!fresh && !behind && lx == ox && lz == oz && ln == N) return; lx = ox; lz = oz; ln = N; behind = false;
    const auto t0 = std::chrono::steady_clock::now(); int k = 0;
    for (int R = 0; R < N; R++) for (int side = 0; side < 4; side++) for (int e = -R; e < std::max(R, 1); e++) {
        const int dx = side == 0 ? e : side == 1 ? R : side == 2 ? -e : -R, dz = side == 0 ? -R : side == 1 ? e : side == 2 ? R : -e, x = ox + dx, z = oz + dz, i = (z & (M - 1)) * M + (x & (M - 1)); if (fx_[i] == x && fz_[i] == z) continue;
        uint8_t* p = farM + i * 4; fx_[i] = x; fz_[i] = z; farNew = true; filled++; const float fx = x * 4 + 2.0f, fz = z * 4 + 2.0f; float t = W.grassTall(fx, fz); for (int q = 0; q < 4 && t > 0; q++) t = std::min(t, W.grassTall(fx + (q & 1 ? 1.7f : -1.7f), fz + (q & 2 ? 1.7f : -1.7f))); p[0] = b8(t * 0.8f); if (t > 0) { p[1] = b8(fbm(fx * 0.02f, fz * 0.02f, 3)); p[2] = b8((vnoise(fx * 0.045f + 40, fz * 0.045f) - 0.45f) * 3.5f); p[3] = b8(vnoise(fx * 0.012f, fz * 0.012f + 9)); } else p[1] = 128;
        if (!fresh && (++k & 15) == 0 && std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count() > 0.4f) { behind = true; return; } }
}
// ---- the tread map: 128 m, wrapped, half a metre a texel: which way (rg) and how far (b) the grass there lies over ----
struct Lie { float x, z, k, up; }; static Lie lie[M * M]; static uint8_t tread[M * M * 4]; static bool treadNew = true, anyLie = false; static V3 treadAt; static int tcx[M * M];
static void press(V3 p, float r, float k, float secs, V3 way) {   // laid over within r of p, away from it (or the way something went), k of the way down, getting up over secs
    if (fabsf(p.x - treadAt.x) > 60 || fabsf(p.z - treadAt.z) > 60) return; if (p.y > W.H(p.x, p.z) + 1.6f) return; stamps++; const int R = (int)ceilf(r * 2); const int x0 = (int)floorf(p.x * 2), z0 = (int)floorf(p.z * 2);
    for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) { const int x = x0 + i, z = z0 + j, id = (z & (M - 1)) * M + (x & (M - 1)); const V3 d((x + 0.5f) * 0.5f - p.x, 0, (z + 0.5f) * 0.5f - p.z); const float L = len(d); if (L > r) continue; const float a = k * (1 - clampf((L / r - 0.55f) / 0.45f, 0, 1)); Lie& q = lie[id]; const int key = (x >> 8) * 4096 + (z >> 8); if (tcx[id] != key) { tcx[id] = key; q = {}; } if (a < q.k * 0.9f) continue;
        V3 n = d * (1 / std::max(L, 0.05f)) + way; n = n * (1 / std::max(len(n), 0.05f)); q.x = n.x; q.z = n.z; q.k = std::max(q.k, a); q.up = k / secs; anyLie = treadNew = true; }
}
static void blow(V3 p, float reach) { if (on()) press(p, reach * 1.1f, 1.0f, 9, V3()); }
static void fields() {   // (tests: FCF_FIELDS=1 says where the widest open grass is)
    static int g = -1; if (g == W.gen || !getenv("FCF_FIELDS")) return; g = W.gen; std::vector<std::pair<float, V3>> f; for (float x = -700; x < 700; x += 20) for (float z = -700; z < 700; z += 20) { float k = 0, hi = 0; for (int i = 0; i < 40; i++) { const float a = i * 2.4f, r = 7.5f * sqrtf((float)i), t = W.grassTall(x + cosf(a) * r, z + sinf(a) * r); k += t > 0.15f ? 1 : 0; hi += t > 0.7f; } if (k > 34) f.push_back({ k + hi * 0.4f, V3(x, W.H(x, z), z) }); }
    std::sort(f.begin(), f.end(), [](const std::pair<float, V3>& a, const std::pair<float, V3>& b) { return a.first > b.first; }); for (int i = 0; i < (int)f.size() && i < 10; i++) fprintf(stderr, "field %.0f %.0f high %.1f score %.1f tall %.2f\n", f[i].second.x, f[i].second.z, f[i].second.y, f[i].first, W.grassTall(f[i].second.x, f[i].second.z));
    for (auto& q : f) { q.first = 0; for (int i = 0; i < 60; i++) { const float a = i * 2.4f, r = 7.0f * sqrtf((float)i), x = q.second.x + cosf(a) * r, z = q.second.z + sinf(a) * r; q.first += W.grassTall(x, z) > 0.1f ? clampf((vnoise(x * 0.045f + 40, z * 0.045f) - 0.45f) * 3.5f, 0, 1) : 0; } }
    std::sort(f.begin(), f.end(), [](const std::pair<float, V3>& a, const std::pair<float, V3>& b) { return a.first > b.first; }); for (int i = 0; i < (int)f.size() && i < 6; i++) fprintf(stderr, "flowers %.0f %.0f high %.1f score %.1f\n", f[i].second.x, f[i].second.z, f[i].second.y, f[i].first);
}
static void step(float dt) {
    fields(); if (!on() || W.space || dt <= 0) return; treadAt = camPos; static float acc = 0; acc += dt; if (acc < 0.033f) return; const float d = acc; acc = 0;
    if (anyLie) { anyLie = false; for (Lie& q : lie) if (q.k > 0) { q.k = std::max(0.0f, q.k - q.up * d); if (q.k > 0) anyLie = true; } treadNew = true; }
    auto car = [&](const Car& c) { if (c.sunk || len(c.pos - camPos) > 60) return; const V3 f = yawDir(c.yaw), s(f.z, 0, -f.x); const float v = clampf(c.vf / 8, -1, 1); for (int k = 0; k < 4; k++) press(c.pos + f * (k < 2 ? 1.4f : -1.4f) + s * (k & 1 ? 0.8f : -0.8f), 0.55f, 1.0f, 22, f * v); press(c.pos, 1.1f, 0.8f, 5, f * v); }; if (state == RACE || me.on) { car(player); for (int i = 0; i < NAI; i++) car(ai[i]); }
    for (int i = 0; i < NSLOT; i++) { const Fighter& f = fighters[i]; if (f.on) press(f.pos, f.alive ? 0.62f : 0.9f, f.alive ? 0.72f : 0.95f, f.alive ? 1.6f : 6, V3(f.vel.x, 0, f.vel.z) * 0.12f); }
}
static bool seen(const M4& VP, V3 c, float r) { for (int k = 0; k < 5; k++) { const int a = k >> 1; const float s = k & 1 ? -1.0f : 1.0f; const float x = VP.m[3] + s * VP.m[a], y = VP.m[7] + s * VP.m[4 + a], z = VP.m[11] + s * VP.m[8 + a], w = VP.m[15] + s * VP.m[12 + a]; if (k == 4 || a < 2) if (x * c.x + y * c.y + z * c.z + w < -r * sqrtf(x * x + y * y + z * z)) return false; } return true; }   // (its ball against the sides of the view, and behind)
static void draw(const M4& VP, V3 cam, float hdr) {
    if (grassOff || W.flat || W.space || W.desert() || W.icy() || optGrass <= 0) return; if (!prog.id) { static bool tried = false; if (tried) return; tried = true; static const std::string FS = std::string("#define FCF_BLADE 1\n") + FS_WORLD; prog = makeProg("meadow", VS_MEADOW, FS_COMMON, FS.c_str()); if (!prog.id) { ON = 0; return; } make(); }
    fill(cam); gfx::Sampler s; s.repeat = true; if (mowNew || !mowT) { mowNew = false; gfx::tex2D(mowT, gfx::RGBA8, M, M, mow, s); }
    // DRAW DISTANCE: the last ring goes as far as it says; the finer ones by its root, so the blades go up as it does and not as its square
    const float K = drawK() * FAR_, Kn = K < 1 ? K : sqrtf(K), last = std::min(460.0f, 220.0f * K), bloomTo = std::min(300.0f, 110.0f * K); fillFar(cam, last); if (farNew || !farT) { farNew = false; gfx::tex2D(farT, gfx::RGBA8, M, M, farM, s); }
    if (treadNew || !treadT) { treadNew = false; for (int i = 0; i < M * M; i++) { uint8_t* p = tread + i * 4; const Lie& q = lie[i]; p[0] = b8(q.x * 0.5f + 0.5f); p[1] = b8(q.z * 0.5f + 0.5f); p[2] = b8(q.k); p[3] = 255; } gfx::tex2D(treadT, gfx::RGBA8, M, M, tread, s); }
    setCommon(prog, VP, cam, hdr); prog.f1("uRtLoose", 2.5f); prog.i1("uHeight", 2); gfx::bind(12, mowT); prog.i1("uMow", 12); gfx::bind(13, treadT); prog.i1("uTread", 13); prog.v3("uCamPos", cam); const float amt = clampf(optGrass * 0.01f * DENSE, 0.05f, 1.6f) / 1.6f; prog.f2("uTall", TALL / 0.8f, clampf(0.55f + wx().rain * 0.7f + (wx().fog > 0 ? 0.0f : 0.15f), 0.4f, 1.5f)); blades = squares = blooms = 0;
    const auto coarse = [&](float fx, float fz) { return fx > 124 || fz > 124; };   // (a square not all on the near map)
    int onUnit = 0; const auto useMap = [&](bool co) { if (onUnit != (co ? 1 : 0)) { onUnit = co ? 1 : 0; gfx::bind(12, co ? farT : mowT); } };
    const auto grows = [&](float x, float z, float tile, bool co) { for (int b = 0; b <= 4; b++) for (int a = 0; a <= 4; a++) { const float px = x + a * tile * 0.25f, pz = z + b * tile * 0.25f; const int q = co ? 4 : 1, mx = (int)floorf(px / q), mz = (int)floorf(pz / q); if ((co ? farM : mow)[((mz & (M - 1)) * M + (mx & (M - 1))) * 4] > 0) return true; } return false; };
    for (Ring& r : rings) { const bool end = &r == &rings[3]; const float o1 = end ? last : r.out1 * Kn, o0 = end ? last * 0.72f : r.out0 * Kn, i0 = r.in0 * Kn, i1 = r.in1 * Kn; if (end && last <= i1) continue; prog.v4("uGrassFade", i0, i1, o0, o1); prog.f2("uBlade", r.w / sqrtf(std::max(0.3f, amt * 1.6f)), 0); const int R = (int)ceilf(o1 / r.tile), x0 = (int)floorf(cam.x / r.tile), z0 = (int)floorf(cam.z / r.tile); const int per = r.m.n / r.n, n = std::max(1, (int)(r.n * amt));
        for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) { const float x = (x0 + i) * r.tile, z = (z0 + j) * r.tile, h = r.tile * 0.5f, dx = std::max(0.0f, fabsf(x + h - cam.x) - h), dz = std::max(0.0f, fabsf(z + h - cam.z) - h), fx = fabsf(x + h - cam.x) + h, fz = fabsf(z + h - cam.z) + h; if (dx * dx + dz * dz > o1 * o1 || (i0 > 0 && fx * fx + fz * fz < i0 * i0)) continue;
            const V3 c(x + h, W.H(x + h, z + h), z + h); const float ball = h * 1.5f + (end ? 12 : 3); if (!seen(VP, c, ball)) continue; const bool co = coarse(fx, fz); if (!grows(x, z, r.tile, co)) continue;
            if (deep::outPass && deep::cropped && !deep::through(c, ball)) continue; useMap(co); prog.v4("uTile", x, z, r.tile, co ? 1024.0f : 256.0f); gfx::drawMeshRange(r.m.buf, 0, n * per); blades += n; squares++; } }
    if (!optDetail) return;
    // the flowers and seed heads: whole ones near you, then heads alone, each coming up out of the grass as the other sort sinks
    const float swap0 = 26, swap1 = 40; prog.v4("uGrassFade", -2, -1, swap0, swap1);
    for (int far_ = 0; far_ < 2; far_++) { const float tile = far_ ? 16.0f : 8.0f, h = tile * 0.5f, o1 = far_ ? bloomTo : swap1; if (far_) { if (bloomTo < swap1 + 5) return; prog.v4("uGrassFade", swap0, swap1, bloomTo * 0.6f, bloomTo); } const int R = (int)ceilf(o1 / tile), x0 = (int)floorf(cam.x / tile), z0 = (int)floorf(cam.z / tile);
        for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) { const float x = (x0 + i) * tile, z = (z0 + j) * tile, dx = std::max(0.0f, fabsf(x + h - cam.x) - h), dz = std::max(0.0f, fabsf(z + h - cam.z) - h), fx = fabsf(x + h - cam.x) + h, fz = fabsf(z + h - cam.z) + h; if (dx * dx + dz * dz > o1 * o1 || (far_ && fx * fx + fz * fz < swap0 * swap0)) continue;
            const V3 c(x + h, W.H(x + h, z + h), z + h); if (!seen(VP, c, h * 1.5f + 3)) continue; const bool co = coarse(fx, fz); if (!grows(x, z, tile, co)) continue; if (deep::outPass && deep::cropped && !deep::through(c, h * 1.5f + 2)) continue;
            useMap(co); prog.v4("uTile", x, z, tile, co ? 1024.0f : 256.0f); const Mesh& m = far_ ? bloom : extra; gfx::drawMeshRange(m.buf, 0, m.n); blooms += far_ ? NBLOOM : NEXTRA; } }
}
// ---- hiding in it: crouched, still or creeping, in the tall of it (World::grassTall), nobody sees you past a few metres until you shoot ----
static float& HIDE = cv::f("grass_hide", 0.70f, 0, 2, "how tall the grass must be to hide someone crouching (2: it never does)");
}   // namespace meadow
#else
namespace meadow { static bool on() { return false; } static void step(float) {} static void blow(V3, float) {} static int blades = 0, squares = 0, blooms = 0, filled = 0, stamps = 0; static void draw(const M4&, V3, float) {} static float HIDE = 2; }
#endif
static bool inGrass(const Fighter& f) { return f.on && f.alive && f.crouchK > 0.5f && !f.air && sense::quiet((int)(&f - fighters), 2.5f) && !q2Deep(f.pos) && fabsf(f.pos.y - W.H(f.pos.x, f.pos.z)) < 0.5f && W.grassTall(f.pos.x, f.pos.z) > meadow::HIDE; }
static void meadowHud() { static float k = 0; const bool in = me.on && inGrass(me); k = clampf(k + (in ? 1 : -1) * 0.08f, 0, 1); if (k > 0.01f) ui.text(ui.W / 2, ui.H * 0.665f, 2.6f, V3(0.72f, 0.95f, 0.45f), "HIDDEN", 1, k * 0.85f); }
static void meadowJson(FILE* o) { fprintf(o, "\"meadow\":[%.2f,%d,%d,%d,%d,%d,%d],", W.grassTall(me.pos.x, me.pos.z), inGrass(me) ? 1 : 0, sense::hidden, meadow::blades, meadow::squares, meadow::stamps, meadow::blooms); }
static void movingDyns(std::vector<int>& out, V3 p) {  static const bool old = getenv("FCF_LIFTBAKED") != nullptr; if (old) return;   /* (tests: as it was) */   // 6.9.3 (debris.h: these are carried along in its physics, not set in its ground)
    if (q2::loaded) for (const auto& m : q2::movers) if (m.kind != 3 && m.kind != 1 && m.dyn >= 0 && m.dyn < (int)W.ctDyn.size()) out.push_back(m.dyn);
    if (!q2Deep(p)) for (const auto& l : interior::lifts) if (l.cab >= 0 && l.cab < (int)W.ctDyn.size() && fabsf(l.c.x - p.x) < 75 && fabsf(l.c.z - p.z) < 75) out.push_back(l.cab); }
