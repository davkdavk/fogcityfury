// glass.h - 6.2 glass that smashes (the user: "and glass smashing"): every pane of the walk-in towers (engine/towers.h)
// 6.2 part of the one translation unit: it uses what is included above it (docs/MODULES.md).
//
// A pane is a solid 4 cm thick among a tower's pieces (towerMake pane(): nothing else there is so thin), found when a world is
// new. Whole, it stops people, sight and sound as it always did; a shot goes through it (glassRay) and breaks it (glassShot), a
// blast takes the ones near it, and a body at a sprint, a grenade or a rocket smashes through. Broken, its solid is gone (moved far
// under the world, so the towers' grids stay as they are), scene.h leaves it out of the tower's picture and puts jagged bits in
// the frame (dress), and a tower far off has a dark hole on its painted window (holes). It stays so for the match: footReset
// calls roundReset. Each game breaks its own; online, others' shots break them here too (netshd.h netRemoteFire).
#pragma once
namespace panes {
struct Pane { int tower = 0, box[2] = { -1, -1 }; V3 c, u, n; float hw = 0, y0 = 0, y1 = 0; Box keep[2]; bool broken = false; };   // (its middle, along it, through it; half as wide; a tall one is two solids, one on the other)
struct Shard { V3 p, v, r, w; float size = 0, age = 9e9f; int kind = 0; bool lies = false; };
static const int MAXB = World::LITE ? 150 : 500, MAXS = World::LITE ? 40 : 160; static const float LIFE = 5.0f;   // (panes kept broken, bits in the air or on the floor, and how long)
static std::vector<Pane> all; static std::vector<int> paneOf, order; static std::vector<int> epoch;   // (paneOf: a tower's piece's pane, or -1. order: the broken, oldest first. epoch: a tower's changes, scene.h)
static int worldGen = -1, changes = 0, byShot = 0, byBlast = 0, byBody = 0, shardN = 0, shardAt = 0; static Shard shards[160]; static float soundT = -9; static int sounds = 0;
static uint32_t seed = 9157u; static float rr(float a, float b) { seed = seed * 1664525u + 1013904223u; return a + (b - a) * ((seed >> 8) * (1.0f / 16777216.0f)); }   // (its own dice: the game's stay as they were)
static void find() {
    worldGen = W.gen; all.clear(); order.clear(); paneOf.assign(W.tboxes.size(), -1); epoch.assign(W.twrs.size(), 0); changes++; for (Shard& s : shards) s.age = 9e9f;
    for (size_t t = 0; t < W.hulls.size(); t++) { const World::Hull& h = W.hulls[t]; for (int i = h.first; i < h.first + h.count; i++) { const Box& b = W.tboxes[i]; const float th = std::min(b.hx, b.hz); if (th < 0.0185f || th > 0.0215f || b.top - b.y0 < 0.9f) continue;
        if (!all.empty()) { Pane& q = all.back(); if (q.box[1] < 0 && q.box[0] == i - 1 && q.c.x == b.cx && q.c.z == b.cz && fabsf(q.y1 - b.y0) < 0.01f) { q.box[1] = i; q.keep[1] = b; q.y1 = b.top; q.c.y = (q.y0 + q.y1) * 0.5f; paneOf[i] = (int)all.size() - 1; continue; } }
        Pane q; q.tower = (int)t; q.box[0] = i; q.keep[0] = b; q.c = V3(b.cx, (b.y0 + b.top) * 0.5f, b.cz); q.y0 = b.y0; q.y1 = b.top; const V3 X(b.ca, 0, -b.sa), Z(b.sa, 0, b.ca); q.u = b.hx > b.hz ? X : Z; q.n = b.hx > b.hz ? Z : X; q.hw = std::max(b.hx, b.hz); paneOf[i] = (int)all.size(); all.push_back(q); } }
}
static void ready() { if (worldGen != W.gen) find(); }
static void set(Pane& q, bool broken) { q.broken = broken; for (int k = 0; k < 2; k++) if (q.box[k] >= 0) { Box& b = W.tboxes[q.box[k]]; b = q.keep[k]; if (broken) b.y0 = b.top = -1e6f; } epoch[q.tower]++; changes++; }
static void reset() { if (worldGen == W.gen) for (int i : order) set(all[i], false); order.clear(); for (Shard& s : shards) s.age = 9e9f; byShot = byBlast = byBody = shardN = sounds = 0; }
template <class Fn> static void near(V3 p, float r, float ya, float yb, Fn fn) {   // the whole panes within r of p, between two heights
    if (W.flat || all.empty()) return; for (int bi : W.cell(p.x, p.z)) { const int h = W.hullOf(bi); if (h < 0) continue; W.hullNear(h, p.x, p.z, r, ya, yb, [&](const Box& b) { const int k = paneOf[&b - W.tboxes.data()]; if (k >= 0 && !all[k].broken && b.top >= ya && b.y0 <= yb) fn(k); }); } }
static int at(V3 p, float pad) { int got = -1; near(p, pad, p.y - pad, p.y + pad, [&](int k) { const Pane& q = all[k]; const V3 d = p - q.c; if (fabsf(dot(d, q.n)) < 0.02f + pad && fabsf(dot(d, q.u)) < q.hw + pad) got = k; }); return got; }
static void smash(int k, V3 from, V3 v) {   // v: what broke it, how fast and which way
    Pane& q = all[k]; if (q.broken) return;
    if ((int)order.size() >= MAXB) { int o = -1; for (int i = 0; i < (int)order.size() && o < 0; i++) if (len(all[order[i]].c - avatarPos()) > 60) o = i; if (o < 0) return; set(all[order[o]], false); order.erase(order.begin() + o); }   // (too many: the oldest that is not near you is whole again)
    set(q, true); order.push_back(k); const float d = len(q.c - earPos()); const V3 dir = len(v) > 0.01f ? norm(v) : q.n; const float sp = std::min(len(v), 9.0f);
    if (T - soundT > 0.07f && d < 120) { soundT = T; sounds++; placedSfx((sounds & 1) ? gsfx::S_GLASS : gsfx::S_GLASS2, q.c, 1.1f); }
    if (d > 90) return; const int n = std::min(MAXS / 5, (int)(8 + q.hw * (q.y1 - q.y0) * 6));
    for (int i = 0; i < n; i++) { Shard& s = shards[shardAt]; shardAt = (shardAt + 1) % MAXS; shardN++; const V3 p = q.c + q.u * rr(-q.hw, q.hw) + V3(0, rr(-0.5f, 0.5f) * (q.y1 - q.y0), 0); const V3 out = p - from; const float near1 = expf(-0.6f * len(out));   // (those round the hole fly, the rest drop)
        s.p = p; s.v = dir * (rr(0.2f, 1.0f) * sp * (0.15f + 0.6f * near1)) + (len(out) > 0.05f ? norm(out) : q.u) * rr(0.2f, 1.6f) + V3(rr(-0.5f, 0.5f), rr(-0.4f, 0.9f), rr(-0.5f, 0.5f)); s.r = V3(rr(0, 6.28f), rr(0, 6.28f), 0); s.w = V3(rr(-9, 9), rr(-6, 6), 0); s.size = rr(0.05f, 0.20f) * (i % 4 ? 1.0f : 1.6f); s.age = rr(-0.6f, 0); s.kind = i % 3; s.lies = false; }
    for (int i = 0; i < (World::LITE ? 4 : 14); i++) spawn(from + V3(rr(-0.2f, 0.2f), rr(-0.2f, 0.2f), rr(-0.2f, 0.2f)), dir * rr(0.5f, 3) + V3(rr(-1.5f, 1.5f), rr(-0.5f, 2), rr(-1.5f, 1.5f)), rr(0.25f, 0.6f), rr(0.012f, 0.03f), 0, V3(1.5f, 1.8f, 2.0f), 0.8f, 1, -9);   // (glitter)
}
// ---- a shot: how far it goes, whole panes not in its way, and which it met; then those before where it ended broken
static struct { int k; float t; } met[8]; static int metN = 0;
static float ray(V3 o, V3 d, float maxT, bool cars, int* what) {
    ready(); metN = 0; int w = 0; float t0 = 0; for (;;) { const V3 p = o + d * t0; const float left = maxT - t0, t = rayWorld(p, d, left, cars, &w); if (what) *what = w; if (t >= left - 1e-3f || w != 1 || metN == 8) return t0 + t;
        const V3 hit = p + d * t; const int k = at(hit + d * 0.004f, 0.012f); if (k < 0) return t0 + t; met[metN++] = { k, t0 + t };
        const Pane& q = all[k]; const float dn = fabsf(dot(d, q.n)); float on = std::min(dn > 0.02f ? 0.045f / dn : 9.0f, 2 * q.hw + 0.05f); t0 += t + on + 0.01f; if (t0 >= maxT) return maxT; }   // (out at its other side)
}
static void shot(V3 o, V3 d, float t) { for (int i = 0; i < metN; i++) if (met[i].t < t && !all[met[i].k].broken) { byShot++; smash(met[i].k, o + d * met[i].t, d * 8.0f); } metN = 0; }
static void blast(V3 p, float R) {   // the nearest first, so what is behind them is in the open
    ready(); if (W.flat) return; std::vector<std::pair<float, int>> c; for (int k = 0; k < (int)all.size(); k++) { const Pane& q = all[k]; if (q.broken || fabsf(q.c.x - p.x) > R + 8 || fabsf(q.c.z - p.z) > R + 8 || q.y0 > p.y + R || q.y1 < p.y - R) continue; const V3 d = p - q.c; const V3 e = q.c + q.u * clampf(dot(d, q.u), -q.hw, q.hw) + V3(0, clampf(p.y, q.y0, q.y1) - q.c.y, 0); const float L = len(e - p); if (L < R) c.push_back({ L, k }); }
    std::sort(c.begin(), c.end()); int n = 0; for (auto& q : c) { if (n >= (World::LITE ? 8 : 20)) break; const Pane& a = all[q.second]; const V3 d = a.c - p; const float L = len(d); if (q.first > 2.5f && rayTowers(p, d * (1 / L), L - 0.1f) < L - 0.12f) continue;   // (a wall between)
        n++; byBlast++; smash(q.second, a.c - (L > 0.1f ? norm(d) : a.n) * 0.2f, (L > 0.1f ? norm(d) : a.n) * 12.0f); }
}
static void through(V3 p, V3 v, float reach, float least, int& count) {   // something at p going v: the pane it is about to meet
    const float r = reach + 0.1f; int k1 = -1; near(p, r, p.y - 0.35f, p.y + 0.35f, [&](int k) { const Pane& q = all[k]; const V3 d = p - q.c; const float s = dot(d, q.n), vn = dot(v, q.n); if (fabsf(vn) < least || s * vn > 0 || fabsf(s) > reach || fabsf(dot(d + v * (fabsf(s) / fabsf(vn)), q.u)) > q.hw + 0.1f) return; k1 = k; });
    if (k1 >= 0) { count++; smash(k1, p, v); } }
// 7.0.1 a whole pane in front of p, within reach along dir; and one struck by a fist or the butt of a gun (yours too)
static int inFront(V3 p, V3 dir, float reach) { ready(); int got = -1; float best = reach; near(p, reach, p.y - 0.5f, p.y + 0.5f, [&](int k) { const Pane& q = all[k]; const V3 d = q.c - p; const float dn = dot(dir, q.n); if (fabsf(dn) < 0.35f) return; const float t = dot(d, q.n) / dn; if (t < -0.05f || t > best) return; if (fabsf(dot(p + dir * t - q.c, q.u)) > q.hw + 0.1f) return; best = t; got = k; }); return got; }
static bool ahead(V3 p, V3 dir, float reach, V3& c) { const int k = inFront(p, dir, reach); if (k < 0) return false; const Pane& q = all[k]; const float s = clampf(dot(p - q.c, q.u), -q.hw + 0.15f, q.hw - 0.15f); c = q.c + q.u * s; return true; }
static void punch(V3 p, V3 dir) { const int k = inFront(p, dir, 1.55f); if (k >= 0) { byBody++; smash(k, p + dir * 0.4f, dir * 7.0f); } }
static void step(float dt) {
    ready(); if (W.flat || all.empty()) return;
    for (int i = 0; i < NSLOT; i++) { const Fighter& f = fighters[i]; if (!f.on || !f.alive || f.riding) continue; if (f.mantleT >= 0 && !f.remote) { const V3 m(f.mantleB.x - f.mantleA.x, 0, f.mantleB.z - f.mantleA.z); if (len(m) > 0.1f) through(V3(f.pos.x, f.mantleB.y + 0.5f, f.pos.z), norm(m) * 6.0f, 0.7f, 2, byBody); }   // (over a sill, hands first)
        const V3 v(f.vel.x, 0, f.vel.z); if (v.x * v.x + v.z * v.z < 6.0f * 6.0f) continue; through(f.pos + V3(0, 1.3f, 0), v, FOOT_R + 0.06f + len(v) * dt * 1.5f, 5.8f, byBody); }   // (a sprint, a roll, a slide; a run bumps into it: FOOT_RUN)
    for (const Shell& s : shells) through(s.p, s.v, len(s.v) * dt * 2, 5, byShot);
    for (const nade::N& n : nade::live) through(n.p, n.v, len(n.v) * dt * 2 + 0.05f, 4, byBody);
    int tink = 0; for (int i = 0; i < MAXS; i++) { Shard& s = shards[i]; if (s.age > LIFE) continue; s.age += dt; if (s.lies) continue; s.v.y -= 11.0f * dt; s.p = s.p + s.v * dt; s.r = s.r + s.w * dt; if (s.v.y > 0) continue;
        const float g = std::max(W.ground(s.p.x, s.p.z, s.p.y), W.ctFloor(s.p.x, s.p.z, s.p.y)) + 0.012f; if (s.p.y > g) continue; s.p.y = g;
        if (s.v.y < -2.5f) { if (tink++ < 1 && rr(0, 1) < 0.35f && len(s.p - earPos()) < 25) hear(ws::HIT_GLASS, s.p, 0.35f, rr(1.2f, 1.9f)); s.v = V3(s.v.x * 0.5f, -s.v.y * 0.22f, s.v.z * 0.5f); s.w = s.w * 0.6f; } else { s.lies = true; s.r.x = 1.5708f; } }
}
// ---- the picture
static Mesh bit[3], holesM; static std::vector<gfx::Range> holeAt; static int holesFor = -1;
static void draw(Prog& p, bool lit) {
    if (!lit) return; bool any = false; for (int i = 0; i < MAXS && !any; i++) any = shards[i].age <= LIFE; if (!any) return;
    static bool made = false; if (!made) { made = true; const V3 q[3][4] = { { V3(-0.5f, -0.4f, 0), V3(0.6f, -0.2f, 0), V3(-0.1f, 0.7f, 0), V3(-0.1f, 0.7f, 0) }, { V3(-0.3f, -0.8f, 0), V3(0.25f, -0.5f, 0), V3(0.15f, 0.9f, 0), V3(-0.2f, 0.4f, 0) }, { V3(-0.6f, 0, 0), V3(0.1f, -0.5f, 0), V3(0.6f, 0.1f, 0), V3(0, 0.45f, 0) } };
        for (int k = 0; k < 3; k++) { MB m; const V3 z(0, 0, 0.03f), c(0.8f, 0.9f, 0.92f); m.quad(q[k][0] + z, q[k][1] + z, q[k][2] + z, q[k][3] + z, c, 1); m.quad(q[k][3] - z, q[k][2] - z, q[k][1] - z, q[k][0] - z, c, 1); for (int e = 0; e < 4; e++) { const V3 a = q[k][e], b = q[k][(e + 1) % 4]; if (len(b - a) > 0.01f) m.quad(a - z, b - z, b + z, a + z, c * 1.1f, 1); } bit[k].upload(m, "glass shard"); } }
    p.v3("uPaint", V3(0.42f, 0.55f, 0.58f));
    for (int i = 0; i < MAXS; i++) { const Shard& s = shards[i]; if (s.age > LIFE || len(s.p - camPos) > 60) continue; p.f1("uGone", clampf((s.age - LIFE + 1.2f) / 1.2f, 0, 1)); p.m4("uModel", mul(translate(s.p), mul(rotY(s.r.y), mul(rotX(s.r.x), scale(s.size, s.size, s.size))))); bit[s.kind].draw(); }
    p.f1("uGone", 0); p.v3("uPaint", V3(1, 1, 1));
}
// a tower's glass (towerMake's: two quads a pane, one each side) without its broken panes, and what is left of them in their frames
static int dress(int tower, MB& g) {
    std::vector<int> gone; if (worldGen == W.gen) for (int k : order) if (all[k].tower == tower) gone.push_back(k); if (gone.empty()) return 0;
    MB o; int out = 0; for (size_t i = 0; i + 3 < g.v.size(); i += 4) { const V3 c((g.v[i].px + g.v[i + 2].px) * 0.5f, (g.v[i].py + g.v[i + 2].py) * 0.5f, (g.v[i].pz + g.v[i + 2].pz) * 0.5f); bool is = false; for (int k : gone) if (len(all[k].c - c) < 0.08f) is = true; if (is) { out++; continue; } const unsigned b = (unsigned)o.v.size(); for (int q = 0; q < 4; q++) o.v.push_back(g.v[i + q]); for (unsigned q : { 0u, 1u, 2u, 0u, 2u, 3u }) o.idx.push_back(b + q); }
    const V3 tint(0.75f, 0.85f, 0.9f), edge(0.62f, 0.74f, 0.76f);
    for (int k : gone) { const Pane& q = all[k]; Rng r; r.s = 77u + (uint32_t)k * 2654435761u; r.f(); const float hw = q.hw - 0.04f, hh = (q.y1 - q.y0) * 0.5f - 0.04f;
        auto P = [&](float a, float b) { return q.c + q.u * a + V3(0, b, 0); }; auto tri = [&](V3 a, V3 b, V3 c, V3 col, float mat) { const V3 z = q.n * 0.004f; o.quad(a + z, b + z, c + z, c + z, col, mat); o.quad(c - z, c - z, b - z, a - z, col, mat); };
        for (int e = 0; e < 4; e++) { const bool side = e & 1; const float L = side ? hh : hw, D = side ? hw : hh, sg = e < 2 ? -1.0f : 1.0f; auto Q = [&](float a, float in) { return side ? P(sg * (D - in), a) : P(a, sg * (D - in)); };
            for (float a = -L; a < L - 0.06f;) { const float w = std::min(L - a, r.r(0.10f, 0.34f)), corner = 1 - fabsf(a + w * 0.5f) / L; if (r.f() < 0.72f) { const float h = std::min(D * 0.8f, r.r(0.05f, 0.24f) + 0.30f * r.f() * expf(-6 * corner)), m = a + w * r.r(0.15f, 0.85f); const V3 A = Q(a, 0), B = Q(a + w, 0), C = Q(m, h); tri(A, B, C, tint, 7); const V3 a1 = A + (C - A) * 0.02f + norm(B - A) * 0.012f, b1 = B - norm(B - A) * 0.012f; tri(A, a1, C, edge, 3); tri(b1, B, C, edge, 3); } a += w; } } }   // (each with bright broken edges)
    g = o; return out;
}
// from afar, a dark hole over the shell's painted window: one mesh, a tower's part of it in holeAt
static void holes() {
    if (holesFor == changes || worldGen != W.gen) return; holesFor = changes; holeAt.assign(W.twrs.size(), gfx::Range{ 0, 0 }); holesM.n = 0; if (order.empty()) return; std::vector<int> o = order; std::sort(o.begin(), o.end(), [](int a, int b) { return all[a].tower < all[b].tower; }); MB m;
    for (int k : o) { const Pane& q = all[k]; const World::Tower& t = W.twrs[q.tower]; const float in = World::towerIn(t, std::max(0, (int)((q.c.y - t.fy) / World::TW_F))); const V3 v = q.c - t.O; const float s = dot(v, t.a), d = -dot(v, t.n) - in, A = t.A - in, D = t.D - in; const bool across = fabsf(dot(q.n, t.n)) > 0.5f;
        V3 out; float off = 0.17f; if (across && fabsf(d - 0.14f) < 0.06f) out = t.n; else if (across && fabsf(D - d - 0.14f) < 0.06f) out = t.n * -1; else if (!across && fabsf(A - 0.14f - fabsf(s)) < 0.06f) out = t.a * (s < 0 ? -1.0f : 1.0f); else continue;   // (an inside one: not seen from there)
        if (q.c.y < t.fy + World::TW_F) off += 0.04f; const V3 c = q.c + out * off, U(out.z * q.hw, 0, -out.x * q.hw), Y(0, (q.y1 - q.y0) * 0.5f, 0); gfx::Range& r = holeAt[q.tower]; if (!r.count) r.first = (int)m.idx.size(); m.quad(c - U - Y, c + U - Y, c + U + Y, c - U + Y, V3(0.02f, 0.02f, 0.025f), 3); r.count += 6; }
    if (!m.idx.empty()) holesM.upload(m);
}
static void drawHole(int tower) { if (holesM.n && tower < (int)holeAt.size() && holeAt[tower].count) gfx::drawMeshRange(holesM.buf, holeAt[tower].first, holeAt[tower].count); }
}   // namespace panes
// (called from below: foot.h, netshd.h, showdown.h, which name them first)
static float glassRay(V3 o, V3 d, float maxT, bool cars, int* what) { return panes::ray(o, d, maxT, cars, what); }
static void glassShot(V3 o, V3 d, float t) { panes::shot(o, d, t); }
static void glassBlast(V3 p, float r) { panes::blast(p, r); }
static void roundReset() { panes::reset(); interior::resetLifts(); }   // 6.2 a new match, race or trip: the glass whole, the lifts at the street
