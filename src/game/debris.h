#pragma once
// debris.h - 6.7 what guns leave about (the user: "bullet casings, and dirt etc. Id like a lot more particle effects around the
// place"). Part of game.cpp, after physobj.h.
//
// Cases thrown out of every gun, chips of concrete and rust, clods of earth: each a body of Jolt's (engine/rigid.h). They
// bounce, roll, pile up, ring on the floor, are kicked about by whoever walks through them and thrown by blasts, then lie there. The
// ground they meet is built round them as they need it, a cell of CELL m at a time, from the game's own (the triangle collider,
// the ground's height, what is solid), and let go when nothing is left in it. Then the dust, dirt and sparks where a round
// lands, by what it hit, and what hangs in the air: motes under a base's lamps and the odd lamp spitting sparks, pollen by day and
// fireflies by night over the grass. For show: its own dice, nothing here decides anything, and only near you.
struct Tick { const char* n; double t; Tick(const char* a) : n(a), t(plat::nowSec()) {} ~Tick() { static const bool on = getenv("FCF_TIMES") != nullptr; if (on) fprintf(stderr, "TIME %s %.2f\n", n, (plat::nowSec() - t) * 1000); } };   // (FCF_TIMES, tests: how long a thing took, ms)
static void crumbleClear(); static void crumbleStep(float dt); static bool crumbleAny();   // (crumble.h)
static void movingDyns(std::vector<int>& out, V3 p);   // (interior_play.h: which of the world's solids move, near p)
namespace brass {
static int& MOST = cv::i("fx_debris", 420, 0, 3000, "cases and chips lying about at once", cv::LOOK); static float& AIR = cv::f("fx_air", 1.0f, 0, 4, "dust, pollen, sparks and fireflies in the air", cv::LOOK);
static float& HITS = cv::f("fx_impacts", 1.0f, 0, 4, "dirt, dust and sparks where rounds land", cv::LOOK);
enum Kind { RIFLE, PISTOL, SHELL, CELLK, CHIP, CLOD, NKIND };
struct Bit { int id; Kind k; V3 col, size; float born; };
static std::vector<Bit> bits; static Rng rr; static int worldGen = -1, ejected = 0, chipped = 0, tinks = 0, cellsMade = 0, fellOut = 0, hitN[5] = {}; static bool dirty = true;
static float msSum = 0, msMax = 0; static int msN = 0;   // (what it costs a step)
static float r(float a, float b) { return rr.r(a, b); }
static V3 eyeAt() { return g_noGL && !fixedCam ? avatarPos() : camPos; }   // (tests without a picture: from you)
static bool ready() { static const bool ok = !g_noGL || getenv("FCF_DEBRIS"); return ok && MOST > 0 && rigid::start(4000); }
// ---- the ground under them ----
static const float CELL = 4.0f, STOREY = 3.0f; struct Cell { int id; float used; }; static std::unordered_map<int64_t, Cell> cells;
static int64_t keyOf(V3 p) { return ((int64_t)floorf(p.x / CELL) + 4096) * 100000000LL + ((int64_t)floorf(p.z / CELL) + 4096) * 10000LL + ((int64_t)floorf((p.y + 5000) / STOREY)); }
// 6.9.3 (the user: "THE GAUNTLET ELEVATOR STILL DROPS BOTS THROUGH IT") what moves (a level's lifts and doors, a tower's lift): bodies of their own,
// carried along. They had been set in the ground made here where they stood just then, so the dead on a lift went through it once it moved
struct Moves { int dyn, body; V3 at; }; static std::vector<Moves> moves; static std::vector<int> movesNow; static int carried = 0;
static void stepMoves(float dt) {
    movesNow.clear(); movingDyns(movesNow, eyeAt()); for (size_t i = 0; i < moves.size();) { bool on = false; for (int d : movesNow) on = on || d == moves[i].dyn; if (on) { i++; continue; } rigid::away(moves[i].body); moves[i] = moves.back(); moves.pop_back(); }
    for (int d : movesNow) { if (d < 0 || d >= (int)W.ctDyn.size() || W.ctDyn[d].tris.empty()) continue; const World::CDyn& D = W.ctDyn[d]; const V3 mid = (D.lo + D.hi) * 0.5f, at = mid + D.off; Moves* m = nullptr; for (Moves& q : moves) if (q.dyn == d) m = &q;
        if (!m) { std::vector<float> f; const bool flat = D.hi.y - D.lo.y < 0.3f; auto put = [&](V3 v) { for (int k = 0; k < (flat ? 2 : 1); k++) { f.push_back(v.x - mid.x); f.push_back(v.y - mid.y - k * 0.25f); f.push_back(v.z - mid.z); } }; for (const World::CTri& q : D.tris) { put(q.a); put(q.b); put(q.c); } const int b = rigid::moving(f.data(), (int)f.size() / 3, &at.x); moves.push_back({ d, b, at }); if (getenv("FCF_LIFTLOG")) fprintf(stderr, "mover %d body %d at %.2f %.2f %.2f\n", d, b, at.x, at.y, at.z); continue; }
        if (m->body < 0) continue; const float q[4] = { 0, 0, 0, 1 }; if (len(at - m->at) > 1e-4f) { carried++; const V3 h = (D.hi - D.lo) * 0.5f; rigid::wake(&at.x, len(h) + 0.6f); } m->at = at; rigid::carry(m->body, &at.x, q, dt); }
}
static int build(V3 p) {
    std::vector<float> f; const float x0 = floorf(p.x / CELL) * CELL, z0 = floorf(p.z / CELL) * CELL, y0 = floorf((p.y + 5000) / STOREY) * STOREY - 5000, E = 0.3f, lo = y0 - 1.5f, hi = y0 + STOREY + 1.5f; auto put = [&](V3 a, V3 b, V3 c) { for (V3 v : { a, b, c }) { f.push_back(v.x); f.push_back(v.y); f.push_back(v.z); } };
    auto tri = [&](V3 a, V3 b, V3 c) { if (std::min(a.x, std::min(b.x, c.x)) > x0 + CELL + E || std::max(a.x, std::max(b.x, c.x)) < x0 - E || std::min(a.z, std::min(b.z, c.z)) > z0 + CELL + E || std::max(a.z, std::max(b.z, c.z)) < z0 - E || std::min(a.y, std::min(b.y, c.y)) > hi || std::max(a.y, std::max(b.y, c.y)) < lo || f.size() > 9 * 6000) return; put(a, b, c); };
    W.ctNear(x0 - E, z0 - E, x0 + CELL + E, z0 + CELL + E, [&](const World::CTri& q) { tri(q.a, q.b, q.c); });
    movesNow.clear(); movingDyns(movesNow, p); W.dynNear(x0 - E, z0 - E, x0 + CELL + E, z0 + CELL + E, [&](const World::CDyn& D) { for (int d : movesNow) if (&W.ctDyn[d] == &D) return; if (D.lo.x + D.off.x > x0 + CELL + E || D.hi.x + D.off.x < x0 - E || D.lo.z + D.off.z > z0 + CELL + E || D.hi.z + D.off.z < z0 - E) return; for (const World::CTri& q : D.tris) tri(q.a + D.off, q.b + D.off, q.c + D.off); });
    if (!q2Deep(p)) {   // the ground's own height, and what stands on it: a sample that is inside something is put up out of reach, which makes its wall
        const int N = 12; const float s = (CELL + 0.2f) / N; std::vector<float> h((N + 1) * (N + 1)); auto H = [&](int i, int j) -> float& { return h[i * (N + 1) + j]; };
        for (int i = 0; i <= N; i++) for (int j = 0; j <= N; j++) { const float x = x0 - 0.1f + i * s, z = z0 - 0.1f + j * s; const float g = W.ground(x, z, p.y); H(i, j) = solidAt(V3(x, std::max(g, W.H(x, z)) + 0.25f, z), false) ? std::max(g, p.y) + 2.2f : g; }
        for (int i = 0; i < N; i++) for (int j = 0; j < N; j++) { const V3 a(x0 - 0.1f + i * s, H(i, j), z0 - 0.1f + j * s), b(a.x + s, H(i + 1, j), a.z), c(a.x + s, H(i + 1, j + 1), a.z + s), d(a.x, H(i, j + 1), a.z + s); put(a, d, c); put(a, c, b); } }
    cellsMade++; return f.empty() ? -1 : rigid::ground(f.data(), (int)f.size() / 9);
}
static void need(V3 p) { for (int k = 0; k < 5; k++) { const V3 q = p + V3(k == 1 ? 0.8f : k == 2 ? -0.8f : 0, 0, k == 3 ? 0.8f : k == 4 ? -0.8f : 0); auto it = cells.find(keyOf(q)); if (it == cells.end()) cells[keyOf(q)] = { build(q), T }; else it->second.used = T; } const V3 u = p - V3(0, 1.2f, 0); auto it = cells.find(keyOf(u)); if (it == cells.end()) cells[keyOf(u)] = { build(u), T }; else it->second.used = T; }
static int walkers[NSLOT], carBox[1 + NAI]; static bool walkMade = false;
static void reset() { walkMade = false; ualb::doll::clear(); crumbleClear(); rigid::clear(); moves.clear(); bits.clear(); cells.clear(); dirty = true; }
static void sync() { if (worldGen != W.gen) { worldGen = W.gen; reset(); } }
// ---- one more, the oldest gone if there are too many ----
static bool put(Kind k, V3 p, V3 v, V3 col, V3 size, float bounce, float grip) {
    if (!ready() || len(p - eyeAt()) > 45) return false; if (worldGen != W.gen) { worldGen = W.gen; reset(); } while ((int)bits.size() >= MOST) { rigid::away(bits.front().id); bits.erase(bits.begin()); }
    need(p); const V3 ax = norm(V3(r(-1, 1), r(-1, 1), r(-1, 1)) + V3(0.001f, 0, 0)); const float an = r(0, 3.1f), s = sinf(an); const float q[4] = { ax.x * s, ax.y * s, ax.z * s, cosf(an) }, w[3] = { r(-22, 22), r(-22, 22), r(-22, 22) };
    const int id = k >= CHIP ? rigid::box(&p.x, q, &size.x, &v.x, w, bounce, grip) : rigid::cylinder(&p.x, q, size.x, size.y, &v.x, w, bounce, grip); if (id < 0) return false; bits.push_back({ id, k, col, size, T }); dirty = true; return true;
}
// a case out of a gun's side; false: too far off to be seen (or no Jolt here), so it is the old spark
static bool eject(const Fighter& f, int gun, V3 at, V3 fw, V3 rt) {
    static const struct { Kind k; V3 col, size; } G[NGUNS] = { { RIFLE, V3(), V3() }, { PISTOL, V3(0.70f, 0.44f, 0.14f), V3(0.0075f, 0.012f, 0) }, { RIFLE, V3(0.70f, 0.44f, 0.14f), V3(0.0075f, 0.025f, 0) }, { PISTOL, V3(0.68f, 0.41f, 0.13f), V3(0.0075f, 0.013f, 0) }, { SHELL, V3(0.75f, 0.06f, 0.04f), V3(0.012f, 0.034f, 0) }, { RIFLE, V3(), V3() }, { CELLK, V3(0.25f, 0.9f, 1.0f), V3(0.012f, 0.03f, 0) } };
    if (gun <= G_FISTS || gun == G_LAUNCHER) return gun == G_LAUNCHER; const float big = f.mini ? 1.6f : 1.15f; const V3 v = V3(f.vel.x, 0, f.vel.z) + rt * r(1.6f, 3.0f) + V3(0, r(1.4f, 2.6f), 0) + fw * r(-0.7f, 0.4f);
    if (!put(G[gun].k, at, v, G[gun].col, G[gun].size * big, 0.42f, 0.45f)) return false; ejected++; return true;
}
// ---- where a round landed. what: 2 a car; n its face ----
enum Stuff { EARTH, SAND, STONE, METAL, SNOW };
static Stuff stuffAt(V3 p, V3 n, int what) {
    if (what == 2) return METAL; if (q2Deep(p)) return ((((uint32_t)(int)floorf(p.x * 0.4f) * 73856093u ^ (uint32_t)(int)floorf(p.z * 0.4f) * 19349663u) >> 13) & 3) ? METAL : STONE; if (n.y < 0.5f || p.y > W.H(p.x, p.z) + 0.4f || W.RD(p.x, p.z) < ROADW + 0.6f) return STONE;
    if (W.icy()) return SNOW; if (W.desert() || W.beach(p.x, p.z)) return SAND; return W.city(p.x, p.z) ? STONE : EARTH;
}
static V3 faceAt(V3 p, V3 d) {   // the way the surface at p faces: two more rays by its side
    const V3 u = norm(cross(d, fabsf(d.y) < 0.9f ? V3(0, 1, 0) : V3(1, 0, 0))), v = cross(u, d); V3 q[2]; for (int k = 0; k < 2; k++) { const V3 o = p - d * 0.3f + (k ? v : u) * 0.05f; const float t = std::min(rayWorld(o, d, 0.8f, false), W.ctRay(o, d, 0.8f)); if (t > 0.79f) return d * -1.0f; q[k] = o + d * t; }
    V3 n = cross(q[0] - p, q[1] - p); if (len(n) < 1e-7f) return d * -1.0f; n = norm(n); return dot(n, d) > 0 ? n * -1.0f : n;
}
static bool strike(V3 p, V3 d, int what, float big) {
    if (g_noGL && !getenv("FCF_DEBRIS")) return false; const float far1 = len(p - eyeAt()); if (HITS <= 0 || far1 > 90) return false; const V3 n = far1 < 40 ? faceAt(p, d) : d * -1.0f, b = norm(d - n * (2 * dot(d, n)) + n * 0.6f); const Stuff s = stuffAt(p, n, what); hitN[s]++;
    { static const int SND[5] = { ws::HIT_DIRT, ws::HIT_DIRT, ws::HIT_HARD, ws::HIT_METAL, ws::HIT_DIRT }; static float last = -1; if (T < last || T - last > 0.02f) { last = T; hear(SND[s], p, std::min(1.0f, 0.55f * big + 0.15f)); } }   // (6.9.2 and heard: earth, sand, stone, metal, snow; a shotgun's pellets one sound)
    const float K = HITS * big * (far1 < 40 ? 1.0f : 0.5f); auto many = [&](float c) { return (int)(c * K + r(0, 1)); };
    static const V3 COL[5] = { V3(0.26f, 0.19f, 0.12f), V3(0.76f, 0.64f, 0.45f), V3(0.50f, 0.48f, 0.45f), V3(0.34f, 0.24f, 0.17f), V3(0.92f, 0.95f, 1.0f) }; const V3 c = COL[s]; const bool loose = s == EARTH || s == SAND || s == SNOW;
    auto cone = [&](float w) { return norm(n + V3(r(-w, w), r(-w, w), r(-w, w))); };
    for (int i = many(loose ? 16 : 5); i > 0; i--) spawn(p + n * 0.03f, cone(loose ? 0.38f : 0.45f) * r(2.0f, loose ? 9.5f : 4.5f), r(0.4f, loose ? 1.0f : 0.75f), r(0.018f, loose ? 0.065f : 0.032f), 0, c * r(0.6f, 1.1f), 0.95f, 0, -11);        // earth, grit: thrown up, falling back
    for (int i = many(loose ? 4 : 3); i > 0; i--) spawn(p + n * 0.05f, cone(0.35f) * r(0.7f, loose ? 3.6f : 2.4f), r(0.7f, loose ? 2.2f : 1.5f), r(0.07f, loose ? 0.20f : 0.13f), r(0.4f, loose ? 1.2f : 0.8f), c * 1.15f, r(0.24f, loose ? 0.52f : 0.40f), 0, 0.12f);                         // the dust, hanging
    if (s == METAL || s == STONE) for (int i = many(s == METAL ? 11 : 3); i > 0; i--) spawn(p + n * 0.02f, norm(b + V3(r(-0.6f, 0.6f), r(-0.6f, 0.6f), r(-0.6f, 0.6f))) * r(3, 13), r(0.15f, 0.5f), r(0.010f, 0.020f), 0, V3(6, r(2.6f, 4.2f), 0.9f), 1, 1, -9);
    spawn(p + n * 0.03f, V3(), 0.06f, s == METAL ? 0.20f : 0.12f, 0, V3(4.5f, 3.2f, 1.4f), 0.9f, 1, 0);
    if (far1 < 30) for (int i = many(loose ? 1.4f : 1.7f); i > 0; i--) { const float z = r(0.010f, loose ? 0.030f : 0.022f); if (put(loose ? CLOD : CHIP, p + n * 0.05f, cone(0.5f) * r(1.5f, 4.5f), c * r(0.4f, 0.75f), V3(z * r(0.6f, 1), z * r(0.4f, 0.8f), z), s == METAL ? 0.35f : 0.15f, 0.7f)) chipped++; }
    return true;
}
static void burst(V3 p, float reach) {   // a blast: what lies about is thrown, and earth or rubble comes down round it
    if (g_noGL && !rigid::up()) return; rigid::blast(&p.x, reach * 1.2f, 11.0f); dirty = true; if (len(p - eyeAt()) > 90 || HITS <= 0) return; const Stuff s = stuffAt(V3(p.x, q2Deep(p) ? p.y : W.ground(p.x, p.z, p.y), p.z), V3(0, 1, 0), 0); const V3 c = s == EARTH ? V3(0.24f, 0.18f, 0.11f) : s == SAND ? V3(0.74f, 0.62f, 0.43f) : s == SNOW ? V3(0.9f, 0.93f, 1) : V3(0.38f, 0.35f, 0.32f);
    for (int i = 0; i < (int)(90 * HITS); i++) { const float a = r(0, 6.283f), o = r(0.15f, 1.0f); spawn(p + V3(cosf(a) * 0.5f, 0.1f, sinf(a) * 0.5f), V3(cosf(a) * o * 15, r(6, 21), sinf(a) * o * 15), r(1.2f, 2.6f), r(0.03f, 0.13f), 0, c * r(0.6f, 1.1f), 1, 0, -13); }
    for (int i = 0; i < (int)(12 * HITS); i++) { const float a = i * 0.5236f + r(-0.2f, 0.2f); spawn(p + V3(cosf(a) * 0.8f, 0.25f, sinf(a) * 0.8f), V3(cosf(a) * r(5, 9), r(0.3f, 1.4f), sinf(a) * r(5, 9)), r(2.0f, 4.0f), 0.7f, 1.6f, c * 1.2f, 0.42f, 0, 0.15f); }
    for (int i = 0; i < 30; i++) { const float z = r(0.02f, 0.08f), a = r(0, 6.283f); if (put(s <= SAND || s == SNOW ? CLOD : CHIP, p + V3(cosf(a) * 0.4f, 0.3f, sinf(a) * 0.4f), V3(cosf(a) * r(3, 11), r(4, 11), sinf(a) * r(3, 11)), c * r(0.35f, 0.65f), V3(z, z * r(0.5f, 0.9f), z * r(0.6f, 1)), 0.2f, 0.7f)) chipped++; }
}
// ---- the air ----
static void air(float dt) {
    if (AIR <= 0 || g_noGL || dt <= 0 || state == PAUSED) return; const float q = AIR * (optDetail ? 1.0f : 0.4f); static float acc[4] = {}; auto due = [&](int k, float per) { acc[k] += per * dt; if (acc[k] < 1) return false; acc[k] -= std::floor(acc[k]); return true; };
    const V3 e = eyeAt(); if (q2Deep(e)) {
        if (q2::lampAt.empty()) return; static float spit = 4; static int which = -1; static float left = 0;
        for (int i = 0; i < 2; i++) if (due(i, 26 * q)) { const V3 p = e + V3(r(-9, 9), r(-2.0f, 3.0f), r(-9, 9)); float d2 = 1e9f; for (const V3& l : q2::lampAt) { const V3 v = l - p; d2 = std::min(d2, dot(v, v)); } if (d2 < 36 && W.ctRay(e, norm(p - e), len(p - e)) >= len(p - e) - 0.01f) spawn(p, V3(r(-0.12f, 0.12f), r(-0.08f, 0.05f), r(-0.12f, 0.12f)), r(3, 6), r(0.006f, 0.012f), 0, V3(1.0f, 0.72f, 0.45f) * (1.6f / (1 + d2 * 0.10f)), 0.55f, 1, 0.0f); }   // (motes, seen where a lamp lights them)
        if ((spit -= dt * q) < 0) { spit = r(5, 12); std::vector<int> c; for (int i = 0; i < (int)q2::lampAt.size(); i++) if (len(q2::lampAt[i] - e) < 16) c.push_back(i); if (!c.empty()) { which = c[(int)r(0, (float)c.size() - 0.01f)]; left = r(0.25f, 0.7f); hear(ws::SPIT, q2::lampAt[which], 0.5f); } }
        if (left > 0 && which >= 0 && which < (int)q2::lampAt.size()) { left -= dt; if (r(0, 1) < 0.6f) for (int i = 0; i < 4; i++) spawn(q2::lampAt[which], V3(r(-1.6f, 1.6f), r(-1, 0.6f), r(-1.6f, 1.6f)), r(0.4f, 1.0f), r(0.010f, 0.018f), 0, V3(6, 4.0f, 1.6f), 1, 1, -9); }
        return; }
    if (state != RACE && !me.on) return; if (W.space || W.icy() || wx().rain > 0.05f) return; const bool dark = W.def->night > 0.5f; const float sp = me.on ? 0 : len(player.vel);
    if (sp < 25 && due(2, (dark ? 9 : 14) * q)) { const V3 p0 = e + V3(r(-16, 16), 0, r(-16, 16)); if (W.H(p0.x, p0.z) > 0.6f && !W.city(p0.x, p0.z) && W.RD(p0.x, p0.z) > ROADW) { const float y = W.H(p0.x, p0.z) + r(0.4f, 3.0f); if (fabsf(y - e.y) < 9) {
        if (dark) spawn(V3(p0.x, y * 1.0f, p0.z), V3(r(-0.5f, 0.5f), r(-0.1f, 0.3f), r(-0.5f, 0.5f)), r(1.2f, 3.0f), r(0.022f, 0.035f), 0, V3(1.9f, 2.8f, 0.5f), 0.9f, 1, 0); else spawn(V3(p0.x, y, p0.z), V3(r(0.4f, 1.3f), r(-0.15f, 0.2f), r(-0.4f, 0.4f)), r(3, 6), r(0.012f, 0.026f), 0, V3(1.0f, 0.97f, 0.80f), 0.5f, 0, 0); } } }
}
// ---- a step ----
static float& tuneT() { static float t = getenv("FCF_BURST") ? (float)atof(getenv("FCF_BURST")) : 1e9f; return t; }   // (tests: a blast on the nearest bare earth that many seconds in, then rounds into it; the camera set to see it)
static void testBurst(float dt) {
    static float t = 0; static V3 at; static bool found = false; if (tuneT() > 1e8f) return; t += dt; if (!found) { found = true; for (float R = 10; R < 400 && at.x == 0; R += 6) for (int k = 0; k < 24; k++) { const float a = k * 0.2618f; const V3 p(player.pos.x + cosf(a) * R, 0, player.pos.z + sinf(a) * R); if (W.H(p.x, p.z) > 1 && stuffAt(V3(p.x, W.H(p.x, p.z), p.z), V3(0, 1, 0), 0) == EARTH && !solidAt(V3(p.x, W.H(p.x, p.z) + 1, p.z), true) && fabsf(W.ground(p.x, p.z, W.H(p.x, p.z) + 1) - W.H(p.x, p.z)) < 0.1f) { at = V3(p.x, W.H(p.x, p.z), p.z); break; } }
        if (at.x != 0) { fixedCam = true; camPos = at + V3(5.5f, 1.9f, 5.0f); camPos.y = std::max(camPos.y, W.H(camPos.x, camPos.z) + 1.2f); camTgt = at + V3(0, 1.0f, 0); } }
    if (at.x == 0) return; if (t >= tuneT()) { tuneT() = getenv("FCF_BURSTAGAIN") ? tuneT() + 1.0f : 9e7f; explodeShell(at + V3(0, 0.3f, 0), 0, false); } static int n = 0; if (t > tuneT() - 0.6f && tuneT() < 8e7f && (n++ % 6) == 0) strike(at + V3(r(-1.5f, 1.5f), 0, r(-1.5f, 1.5f)), norm(V3(0.6f, -0.6f, 0.4f)), 0, 1);
}
static float& CASES = cv::f("snd_cases", 1.0f, 0, 4, "how loud spent cases land (0: silent)", cv::LOOK);   // 6.9.3 (the user: "the shells are too loud"): a third of what they were
static void step(float dt) { Tick tk("physics");
    const auto t0 = std::chrono::steady_clock::now(); struct Took { std::chrono::steady_clock::time_point a; ~Took() { const float ms = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - a).count(); msSum += ms; msMax = std::max(msMax, ms); msN++; } } took{ t0 }; warp::step(dt); air(dt); testBurst(dt);   // (6.9.2 no shimmer over the nitro: it tore the flames to bits, the user)
    if (g_noGL) { static const bool test = getenv("FCF_DEBRIS") != nullptr; if (test) ualb::doll::headless(); }
    if (!rigid::up() || dt <= 0) return; if (worldGen != W.gen) { worldGen = W.gen; reset(); walkMade = false; } const bool more = ualb::doll::any() || crumbleAny(); ualb::doll::step(); crumbleStep(dt); if (bits.empty() && !more && !ualb::doll::any()) { if (!cells.empty() && !walkMade) { for (auto& c : cells) rigid::away(c.second.id); cells.clear(); } for (Moves& q : moves) rigid::away(q.body); moves.clear(); return; }
    if (!walkMade) { walkMade = true; for (int i = 0; i < NSLOT; i++) walkers[i] = -1; for (int& b : carBox) b = -1; }
    for (int i = 0; i < NSLOT; i++) { const Fighter& f = fighters[i]; const bool on = f.on && f.alive && len(f.pos - eyeAt()) < 25; const V3 c = f.pos + V3(0, f.mini ? 0.95f : 0.80f, 0); if (!on) { if (walkers[i] >= 0) { rigid::away(walkers[i]); walkers[i] = -1; } } else if (walkers[i] < 0) walkers[i] = rigid::walker(&c.x, f.mini ? 0.42f : 0.24f, 0.52f); else rigid::walk(walkers[i], &c.x, dt); }
    for (size_t i = 0; i < bits.size();) { rigid::Pose q; if (!rigid::pose(bits[i].id, q)) { bits.erase(bits.begin() + i); continue; } const V3 p(q.p[0], q.p[1], q.p[2]); if (len(p - eyeAt()) > 70 || T < bits[i].born) { fellOut += len(p - eyeAt()) > 70 && T >= bits[i].born; } if (len(p - eyeAt()) > 70 || T < bits[i].born) { rigid::away(bits[i].id); bits.erase(bits.begin() + i); dirty = true; continue; } if (!q.asleep) need(p); else { auto it = cells.find(keyOf(p)); if (it != cells.end()) it->second.used = T; } i++; }
    for (int i = 0; i < 1 + NAI; i++) { const Car& c = i ? ai[i - 1] : player; const bool on = !c.sunk && !c.dead && state == RACE && len(c.pos - eyeAt()) < 45; const V3 p = c.pos + V3(0, 0.75f, 0); const float q[4] = { 0, sinf(c.yaw * 0.5f), 0, cosf(c.yaw * 0.5f) }, h[3] = { 0.95f, 0.55f, 2.1f }; int& id = carBox[i]; if (!on) { if (id >= 0) { rigid::away(id); id = -1; } } else if (id < 0) id = rigid::slab(&p.x, q, h); else rigid::carry(id, &p.x, q, dt); }   // (6.9 cars go through it all)
    stepMoves(dt); static int sweep = 0; if (++sweep % 120 == 0) for (auto it = cells.begin(); it != cells.end();) { if (T - it->second.used > 6 || T < it->second.used) { rigid::away(it->second.id); it = cells.erase(it); } else ++it; }
    rigid::step(dt); if (rigid::count(true)) dirty = true;
    rigid::Knock k[64]; const int n = rigid::knocks(k, 64); static float last = -1; if (last > T) last = -1; for (int i = 0; i < n; i++) { if (T - last < 0.06f) break; const Bit* b = nullptr; for (const Bit& q : bits) if (q.id == k[i].id) b = &q; const V3 p(k[i].p[0], k[i].p[1], k[i].p[2]); const float d = len(p - earPos()); if (!b || b->k == CLOD || d > 14 || k[i].speed < 0.9f) continue; last = T; tinks++;
        const float v = std::min(0.16f, 0.035f * k[i].speed) * (b->k == CHIP ? 0.5f : 1.0f); hear(b->k == SHELL ? ws::HULL : b->k == CHIP ? ws::CHIP : ws::BRASS, p, v * (b->k == CHIP ? 1.4f : 1.0f) * CASES, b->k == RIFLE ? 0.88f : 1.0f); }
}
// ---- the picture: all of them one mesh, made again only while something moves ----
static void draw(Prog& p, bool lit) {
    if (!lit || bits.empty()) return; static Mesh all; static MB unit[NKIND]; static bool made = false;
    if (!made) { made = true; for (int k = 0; k < NKIND; k++) { MB m; const V3 w(1, 1, 1);
        if (k >= CHIP) {   // a rough lump: a ball of few faces, its points pushed in and out (a chip flatter, sharper)
            const int R2 = 4, S = 6; V3 q[R2 + 1][S]; Rng g; for (int i = 0; i <= R2; i++) for (int j = 0; j < S; j++) { const float a = 3.1416f * i / R2, b = 6.2832f * (j + (i & 1) * 0.5f) / S, z = (i == 0 || i == R2) ? 1.0f : k == CHIP ? g.r(0.55f, 1.35f) : g.r(0.75f, 1.2f); q[i][j] = V3(sinf(a) * cosf(b), cosf(a), sinf(a) * sinf(b)) * z; }
            for (int i = 0; i < R2; i++) for (int j = 0; j < S; j++) { const int n = (j + 1) % S; const V3 a = q[i][j], b = q[i][n], c = q[i + 1][n], d = q[i + 1][j]; const float t0 = g.r(0.75f, 1.15f); if (i) m.tri(a, b, c, w * t0, 0); if (i < R2 - 1) m.tri(a, c, d, w * t0 * 0.92f, 0); else if (!i) m.tri(a, c, d, w * t0, 0); } }
         else if (k == SHELL) { phys::cylInto(m, 1, 1, -0.45f, 1, 10, w, 5, true); phys::cylInto(m, 1.08f, 1.08f, -1, -0.45f, 10, V3(1.1f, 8.0f, 4.0f), 5, true); }
        else if (k == RIFLE) { phys::cylInto(m, 1, 1, -1, 0.55f, 8, w, 5, true); phys::cylInto(m, 1, 0.62f, 0.55f, 0.72f, 8, w, 5, false); phys::cylInto(m, 0.62f, 0.62f, 0.72f, 1, 8, w * 0.7f, 5, true); } else phys::cylInto(m, 1, 1, -1, 1, 8, w, 5, true); unit[k] = m; } }
    if (dirty) { dirty = false; static MB m; m.v.clear(); m.idx.clear();
        for (const Bit& b : bits) { rigid::Pose q; if (!rigid::pose(b.id, q)) continue; V3 X, Y, Z; phys::axes({ q.q[3], q.q[0], q.q[1], q.q[2] }, X, Y, Z); const V3 o(q.p[0], q.p[1], q.p[2]), s = b.k >= CHIP ? b.size : V3(b.size.x, b.size.y, b.size.x); const unsigned base = (unsigned)m.v.size();
            for (Vtx v : unit[b.k].v) { const V3 l(v.px * s.x, v.py * s.y, v.pz * s.z), w = o + X * l.x + Y * l.y + Z * l.z, nn = X * v.nx + Y * v.ny + Z * v.nz; v.px = w.x; v.py = w.y; v.pz = w.z; v.nx = nn.x; v.ny = nn.y; v.nz = nn.z; v.r *= b.col.x; v.g *= b.col.y; v.b *= b.col.z; m.v.push_back(v); } for (unsigned i : unit[b.k].idx) m.idx.push_back(base + i); }
        auto up = g_rtUpload; g_rtUpload = nullptr; all.upload(m, "cases and chips"); g_rtUpload = up; }   // (not in the ray tracer: a new one every frame, for shadows a centimetre long)
    p.v3("uPaint", V3(1, 1, 1)); p.f1("uChrome", 0); p.f1("uGone", 0); p.m4("uModel", ident()); all.draw();
}
static float lowest();
static void json(FILE* o) { fprintf(o, "\"bitsLow\":[%.3f,%d,%d,%.3f,%.3f],", bits.empty() ? 0.0f : lowest() - me.pos.y, (int)cells.size(), fellOut, getenv("FCF_MS") ? msSum / std::max(1, msN) : 0.0f, getenv("FCF_MS") ? msMax : 0.0f); fprintf(o, "\"bits\":[%d,%d,%d,%d,%d,%d,%d],\"struck\":[%d,%d,%d,%d,%d],\"lens\":[%d,%d],", rigid::up() ? 1 : 0, (int)bits.size(), rigid::count(true), ejected, chipped, tinks, cellsMade, hitN[0], hitN[1], hitN[2], hitN[3], hitN[4], warp::made, warp::shown); }
static float lowest() { float y = 1e9f; for (const Bit& b : bits) { rigid::Pose q; if (rigid::pose(b.id, q)) y = std::min(y, q.p[1]); } return y; }
}   // namespace brass
static bool debrisEject(const Fighter& f, int gun, V3 at, V3 fw, V3 rt) { return brass::eject(f, gun, at, fw, rt); }
static bool debrisStrike(V3 p, V3 d, int what, float big) { return brass::strike(p, d, what, big); }
static void debrisBurst(V3 p, float reach) { brass::burst(p, reach); }
namespace ualb { static void dollGround(V3 p) { brass::need(p); } static V3 dollEye() { return brass::eyeAt(); } static void dollSync() { brass::sync(); } }
static void clearCells(V3 p, float r) { for (auto it = brass::cells.begin(); it != brass::cells.end();) { rigid::away(it->second.id); it = brass::cells.erase(it); } (void)p; (void)r; }   // (a building went: the ground is made again where it is wanted)
static void meadowJson(FILE* o); static void crumbleJson(FILE* o); static void debrisJson(FILE* o) { brass::json(o); meadowJson(o); crumbleJson(o); }
