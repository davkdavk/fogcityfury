#pragma once
// crumble.h - 6.9 a building comes down in pieces (the user: "Go for it", buildings that fall apart). Part of game.cpp, after debris.h.
//
// collapse.h still says which building falls and when, hides it and lowers what stood there to its rubble. Here, on a PC, what is
// seen falling is its walls cut into panels, windows and all, and its floors into slabs, each a body of Jolt's, let go from the
// ground up; they break on one another and lie in a heap round the rubble. For show: the game's own rubble is what is stood on.
namespace crumble {
static int& PIECES = cv::i("fx_collapse", 260, 0, 900, "pieces a falling building breaks into (0: it sinks, as before)", cv::LOOK);
struct Piece { int id = -1; V3 c, h; float qy, qw, go; bool out = false; MB m; V3 v; };
struct Site { bool on = false, moving = false; int lot = -1; float t = 0, up = 0; int ground = -1; std::vector<Piece> p; Mesh all; };
static Site s[fall::MAXFALL]; static int pieces = 0, falls = 0;
static bool can() { return PIECES > 0 && (!g_noGL || getenv("FCF_DEBRIS")) && rigid::start(4000); }
static void clear() { for (Site& q : s) { for (Piece& p : q.p) if (p.id >= 0) rigid::away(p.id); if (q.ground >= 0) rigid::away(q.ground); q.p.clear(); q.on = false; q.ground = -1; q.all.n = 0; } }
static bool start(int k, const MB& rubble) {
    if (!can() || k < 0 || k >= fall::MAXFALL) return false; brass::sync(); const World::Lot& l = W.lots[fall::f[k].lot]; if (len(V3(l.x, l.gy, l.z) - camPos) > 420) return false; Site& S = s[k]; S.on = S.moving = true; S.lot = fall::f[k].lot; S.t = S.up = 0; S.p.clear(); falls++; Rng r; r.s = (unsigned)S.lot * 7919u + 13; const float H = l.top - l.gy;
    // the ground they land on: a metre's grid of it out to 26 m round the lot, what stands there up to 12 m, and the rubble
    { std::vector<float> f; const float R = std::max(l.hx, l.hz) * 1.42f + 26; const int N = (int)(2 * R); std::vector<float> h((N + 1) * (N + 1)); auto X = [&](int i) { return l.x - R + i * 2 * R / N; }; auto Z = [&](int j) { return l.z - R + j * 2 * R / N; };
      for (int i = 0; i <= N; i++) for (int j = 0; j <= N; j++) { const float x = X(i), z = Z(j); float lx, lz; fall::inLot(l, x, z, lx, lz); if (fabsf(lx) < l.hx + 1 && fabsf(lz) < l.hz + 1) { h[i * (N + 1) + j] = l.gy; continue; } const float g = W.ground(x, z, W.H(x, z) + 0.5f); h[i * (N + 1) + j] = solidAt(V3(x, g + 1.6f, z), false) ? g + 12 : g; }
      auto put = [&](V3 a, V3 b, V3 c) { for (V3 v : { a, b, c }) { f.push_back(v.x); f.push_back(v.y); f.push_back(v.z); } };
      for (int i = 0; i < N; i++) for (int j = 0; j < N; j++) { const V3 a(X(i), h[i * (N + 1) + j], Z(j)), b(X(i + 1), h[(i + 1) * (N + 1) + j], Z(j)), c(X(i + 1), h[(i + 1) * (N + 1) + j + 1], Z(j + 1)), d(X(i), h[i * (N + 1) + j + 1], Z(j + 1)); put(a, d, c); put(a, c, b); }
      for (size_t i = 0; i + 2 < rubble.idx.size(); i += 3) { auto V = [&](size_t q) { const Vtx& v = rubble.v[rubble.idx[q]]; return V3(v.px, v.py, v.pz); }; put(V(i), V(i + 1), V(i + 2)); } S.ground = rigid::ground(f.data(), (int)f.size() / 9); if (S.ground < 0) { S.on = false; return false; } }
    // how big a piece: 4 m by a storey, bigger if that is too many
    float pw = 4.0f, ph = std::max(1.0f, roundf(H / 3.3f)); ph = H / ph; int nx, nz, ny; for (;;) { nx = std::max(1, (int)roundf(2 * l.hx / pw)); nz = std::max(1, (int)roundf(2 * l.hz / pw)); ny = std::max(1, (int)roundf(H / ph)); if ((2 * (nx + nz) + ((nx + 1) / 2) * ((nz + 1) / 2)) * ny <= PIECES) break; pw *= 1.12f; ph *= 1.12f; }
    const float yh = H / ny, vs = std::max(1.0f, roundf(H / 3.3f)) * 3.3f / H, lean = r.r(0, 6.283f), lk = r.r(0.02f, 0.07f); const V3 con(0.42f, 0.40f, 0.37f); const V3 push(cosf(lean) * lk, 0, sinf(lean) * lk); const float qy = sinf(l.ang * 0.5f), qw = cosf(l.ang * 0.5f);
    auto add = [&](V3 c, V3 h, int face, float u0, float u1, float v0, float v1) {   // c in the lot's frame; face: which side has the windows (0 -z, 1 +x, 2 +z, 3 -x; -1 none)
        Piece p; V3 w = fall::fromLot(l, c.x, c.z); w.y = c.y; p.c = w; p.h = h; p.qy = qy; p.qw = qw; const float up = (c.y - l.gy) / H; p.go = 0.05f + up * 0.55f + r.r(0, 0.12f); const V3 n = face < 0 ? V3() : fall::fromLot(l, face == 1 ? 1 : face == 3 ? -1 : 0, face == 2 ? 1 : face == 0 ? -1 : 0) - V3(l.x, 0, l.z);
        p.v = n * (up < 0.2f ? r.r(2.0f, 6.0f) : r.r(0.2f, 1.5f)) + push * (c.y - l.gy) + V3(0, -r.r(0, 1.5f), 0); const V3 in = con * r.r(0.75f, 1.05f); V3 q[8]; for (int i = 0; i < 8; i++) q[i] = V3(i & 1 ? h.x : -h.x, i & 2 ? h.y : -h.y, i & 4 ? h.z : -h.z);
        MB& m = p.m; const V3 col = l.col; auto side = [&](int f0, int a, int b, int c2, int d) { if (f0 == face) m.quad(q[a], q[b], q[c2], q[d], col, 2, u1, v0, u0, v1); else m.quad(q[a], q[b], q[c2], q[d], in * (f0 > 3 ? 0.9f : 0.8f), 3); };   // (a: b's end at the bottom, then a's, a's top, b's top, as MB::box has them)
        side(0, 1, 0, 2, 3); side(1, 5, 1, 3, 7); side(2, 4, 5, 7, 6); side(3, 0, 4, 6, 2); side(4, 2, 6, 7, 3); side(5, 0, 1, 5, 4); S.p.push_back(std::move(p)); pieces++; };
    const float th = 0.16f; for (int y = 0; y < ny; y++) { const float yc = l.gy + (y + 0.5f) * yh, v0 = y * yh * vs, v1 = (y + 1) * yh * vs, hy = yh * 0.5f - 0.02f; float u = 0;
        for (int fc = 0; fc < 4; fc++) { const bool ax = fc == 0 || fc == 2; const int n = ax ? nx : nz; const float L = ax ? 2 * l.hx : 2 * l.hz, du = std::max(1.0f, roundf(L / 3.4f)) * 3.4f, w = L / n;
            for (int i = 0; i < n; i++) { const float t = -L / 2 + (i + 0.5f) * w, hw = w * 0.5f - 0.02f, a0 = u + du * i / n, a1 = u + du * (i + 1) / n; const V3 c = fc == 0 ? V3(t, yc, -l.hz + th) : fc == 1 ? V3(l.hx - th, yc, t) : fc == 2 ? V3(-t, yc, l.hz - th) : V3(-l.hx + th, yc, -t); add(c, ax ? V3(hw, hy, th) : V3(th, hy, hw), fc, a0, a1, v0, v1); } u += du; }
        const int fx = (nx + 1) / 2, fz = (nz + 1) / 2; for (int i = 0; i < fx; i++) for (int j = 0; j < fz; j++) { const float wx = (2 * l.hx - 0.8f) / fx, wz = (2 * l.hz - 0.8f) / fz; add(V3(-l.hx + 0.4f + (i + 0.5f) * wx, l.gy + (y + 1) * yh - 0.14f, -l.hz + 0.4f + (j + 0.5f) * wz), V3(wx * 0.5f - 0.05f, 0.12f, wz * 0.5f - 0.05f), -1, 0, 0, 0, 0); } }
    return true;
}
static void step(float dt) {
    for (int k = 0; k < fall::MAXFALL; k++) { Site& S = s[k]; if (!S.on) continue; if (k >= fall::n || fall::f[k].lot != S.lot) { for (Piece& p : S.p) if (p.id >= 0) rigid::away(p.id); rigid::away(S.ground); S.p.clear(); S.on = false; S.ground = -1; continue; } S.t += dt; static Rng r;
        if (g_noGL && S.t > 2) { S.moving = false; for (const Piece& p : S.p) { rigid::Pose P; if (p.id >= 0 && rigid::pose(p.id, P) && !P.asleep) { S.moving = true; break; } } } if (S.moving) { S.up += dt; if (S.up > (S.t < 20 ? 9.0f : 5.0f)) { for (Piece& p : S.p) rigid::rest(p.id); S.up = 0; } } else { S.up = 0; static int turn = 0; if ((++turn & 7) == 0) for (const Piece& p : S.p) { rigid::Pose P; if (p.id >= 0 && rigid::pose(p.id, P) && !P.asleep) { S.moving = true; break; } } }   // (a heap leaning on itself hardly ever sleeps by itself; a car through it wakes it)
        static int look = 0; if ((++look & 15) == 0) for (Piece& p : S.p) { rigid::Pose P; if (p.id >= 0 && rigid::pose(p.id, P) && P.p[1] < W.lots[S.lot].gy - 9 && P.p[1] < W.H(P.p[0], P.p[2]) - 1.5f) { rigid::away(p.id); p.id = -1; } }   // (off the edge of that ground and under the land: gone)
        for (Piece& p : S.p) if (!p.out && S.t >= p.go) { p.out = true; const float q[4] = { 0, p.qy, 0, p.qw }, w[3] = { r.r(-0.5f, 0.5f), r.r(-0.3f, 0.3f), r.r(-0.5f, 0.5f) }; p.id = rigid::box(&p.c.x, q, &p.h.x, &p.v.x, w, 0.08f, 0.8f); } }
}
static bool any() { for (const Site& S : s) if (S.on && S.moving) return true; return false; }
static bool drawn(int k) { return k >= 0 && k < fall::MAXFALL && s[k].on; }
static void draw(int k, Prog& p) { Tick tk("draw");
    Site& S = s[k]; if (S.moving) { static MB m; m.v.clear(); m.idx.clear(); bool moving = S.t < 2.0f; for (Piece& q : S.p) { V3 X, Y, Z, o; rigid::Pose P; if (q.id >= 0 && rigid::pose(q.id, P)) { phys::axes({ P.q[3], P.q[0], P.q[1], P.q[2] }, X, Y, Z); o = V3(P.p[0], P.p[1], P.p[2]); moving = moving || !P.asleep; } else { if (q.out) continue; phys::axes({ q.qw, 0, q.qy, 0 }, X, Y, Z); o = q.c; moving = true; }
            const unsigned base = (unsigned)m.v.size(); for (Vtx v : q.m.v) { const V3 w = o + X * v.px + Y * v.py + Z * v.pz, n = X * v.nx + Y * v.ny + Z * v.nz; v.px = w.x; v.py = w.y; v.pz = w.z; v.nx = n.x; v.ny = n.y; v.nz = n.z; m.v.push_back(v); } for (unsigned i : q.m.idx) m.idx.push_back(base + i); }
        auto up = g_rtUpload; if (moving) g_rtUpload = nullptr; S.all.upload(m, "a building in pieces"); g_rtUpload = up; if (!moving) S.moving = false; }   // (once it lies still, sent the last time, to the ray tracer too)
    p.m4("uModel", ident()); S.all.draw();
}
static void shadow(Prog& p) { bool hid = false; for (int k = 0; k < fall::MAXFALL; k++) if (s[k].on && s[k].all.n) { if (!hid && p.has("uHideN")) { p.f1("uHideN", 0); hid = true; } p.m4("uModel", ident()); s[k].all.draw(); } if (hid) fall::setHide(p); }
static float top(int k) { float y = -1e9f; for (const Piece& p : s[k].p) { rigid::Pose P; if (p.id >= 0 && rigid::pose(p.id, P)) y = std::max(y, P.p[1]); } return y; }
static float bottom(int k) { float y = 1e9f; for (const Piece& p : s[k].p) { rigid::Pose P; if (p.id >= 0 && rigid::pose(p.id, P)) y = std::min(y, P.p[1]); } return y; }
}   // namespace crumble
static bool crumbleStart(int k, const MB& rubble) { Tick tk("start"); return crumble::start(k, rubble); }
static bool crumbleDrawn(int k) { return crumble::drawn(k); }
static void crumbleDraw(int k, Prog& p) { crumble::draw(k, p); }
static void crumbleClear() { crumble::clear(); }
static void crumbleStep(float dt) { crumble::step(dt); }
static bool crumbleAny() { return crumble::any(); }
static void crumbleJson(FILE* o) { fprintf(o, "\"crumble\":[%d,%d,%.2f,%.2f],\"dolls\":[%d,%d,%.2f,%.2f],", crumble::falls, crumble::pieces, fall::n && crumble::s[0].on ? crumble::top(0) - W.lots[crumble::s[0].lot].gy : 0.0f, fall::n && crumble::s[0].on ? crumble::bottom(0) - W.lots[crumble::s[0].lot].gy : 0.0f, ualb::doll::made, ualb::doll::live, [] { for (int i = 0; i < NSLOT; i++) if (ualb::doll::dolls[i].on) { const V3 p = ualb::doll::where(i); return ualb::doll::low(i) - W.ground(p.x, p.z, p.y + 0.5f); } return 0.0f; }(), [] { for (int i = 0; i < NSLOT; i++) if (ualb::doll::dolls[i].on) return ualb::doll::tall(i) - fighters[i].pos.y; return 0.0f; }()); }
// 6.9 a rocket at a building, yours or a bot's; offline only (online everyone would have to see the same). Who is in it goes with it
static void fellHit(V3 p, int by) {
    if (lz::online() || !fall::struck(p)) return; const World::Lot& l = W.lots[fall::f[fall::n - 1].lot];
    for (int i = 0; i < NSLOT; i++) { Fighter& f = fighters[i]; float x, z; if (!f.on || !f.alive) continue; fall::inLot(l, f.pos.x, f.pos.z, x, z); if (fabsf(x) < l.hx + 1 && fabsf(z) < l.hz + 1 && f.pos.y < l.top + 2 && f.pos.y > l.gy - 3) damageFighter(f, 400, by, V3(0, -1, 0), true); }
}
// (tests: FCF_FALL=s the building nearest you comes down that many seconds in, seen from the street; FCF_SLAY="s x z" you are hit that hard, m/s, that way)
static void testFell(float dt) {
    static float t = 0, tf = getenv("FCF_FALL") ? (float)atof(getenv("FCF_FALL")) : 1e9f, ts = 1e9f, sx = 0, sz = 0; static bool rd = false; if (!rd) { rd = true; if (const char* e = getenv("FCF_SLAY")) sscanf(e, "%f %f %f", &ts, &sx, &sz); } if (tf > 1e8f && ts > 1e8f) return; t += dt;
    static int lot = -2; if (tf < 1e8f && lot == -2 && !W.lots.empty()) { float bd = 1e9f; for (int i = 0; i < (int)W.lots.size(); i++) { const World::Lot& l = W.lots[i]; const float d = len(V3(l.x - player.pos.x, 0, l.z - player.pos.z)); if (l.top - l.gy > 18 && d < bd) { bd = d; lot = i; } } if (lot >= 0) { const World::Lot& l = W.lots[lot]; const V3 n = norm(player.pos - V3(l.x, player.pos.y, l.z)); fixedCam = true; camTgt = V3(l.x, l.gy + (l.top - l.gy) * 0.33f, l.z); camPos = V3(l.x, l.gy, l.z) + n * (l.hz + 38); camPos.y = W.H(camPos.x, camPos.z) + 7; } }
    if (t >= tf && lot >= 0 && getenv("FCF_ROCKETS")) { static int n = 0; const World::Lot& l = W.lots[lot]; if (n < atoi(getenv("FCF_ROCKETS"))) { n++; tf += 0.4f; fellHit(fall::fromLot(l, 0, l.hz + 0.4f) + V3(0, l.gy + 5, 0), 0); } else tf = 1e9f; }
    if (t >= tf && lot >= 0) { tf = 1e9f; fall::collapse(V3(W.lots[lot].x, 0, W.lots[lot].z)); } if (t >= ts && me.on) { ts = 1e9f; ualb::hitPush[0] = V3(); damageFighter(me, 500, -1, norm(V3(sx, 0.05f, sz)), true); ualb::dollHit(0, V3(sx, 1.0f, sz), false); }
}
// (tests: FCF_TOWERCAM="k d h" tower k's front seen from d metres off, h up; a few degrees wide, so it is the same size at any distance)
static void testTower() { static float k = -1, d = 0, h = 2; static bool rd = false; if (!rd) { rd = true; if (const char* e = getenv("FCF_TOWERCAM")) sscanf(e, "%f %f %f", &k, &d, &h); } if (k < 0 || k >= W.twrs.size()) return; const World::Tower& t = W.twrs[(int)k]; fixedCam = true; const V3 m(t.O.x, t.fy + h, t.O.z); camTgt = m; camPos = m + t.n * d + V3(0, 0.5f, 0); static bool said = false; if (!said) { said = true; fprintf(stderr, "towercam %.2f %.2f %.2f %.2f %.2f %.2f\n", camPos.x, camPos.y, camPos.z, camTgt.x, camTgt.y, camTgt.z); } }
