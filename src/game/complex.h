// complex.h - 6.5 the places under the hills (the user: "a blending of both BSP and our world ... our hilly environment but you can
// also go into places that are BSP and strogg/futuristic"). Part of the one translation unit (docs/MODULES.md).
//
// Two bunkers stand in each island's hillsides (World::shafts, world.h buildShafts: concrete, solid, in the town's own mesh). In each
// is a lift, and in the BSP level (q2level.h, 2 km under the town, where everything already knows how to treat it) stands
// the same lift again, turned the same way. You step in, the doors shut, it goes down; halfway, with nothing to be seen but the lift,
// you, the camera and all it remembers are moved from the one to the other (hop). Nobody should see it. The other bunker's
// lift stands elsewhere in the level: another way out, somewhere else on the island.
// Free roam only so far; anywhere else the doors stay shut.
#pragma once
#ifndef FCF_GFX_XSDK
static void setCommon(Prog& p, const M4& VP, V3 cam, float hdr);
namespace deep {
using namespace deepart;
static const float R = 1.6f, H = 2.75f, DOORW = 0.95f;   // (half the cab inside, its height, half its doorway)
static const float SHUT_T = 1.1f, RIDE_T = 6.0f;         // (s: the doors, the ride)
struct Way { V3 top, bot; float yaw = 0; bool ok = false; float doorT = 0, doorB = 0; int dynT = -1, dynB = -1; };   // (doors: 0 shut, 1 open; the two shut leaves' solids)
static std::vector<Way> ways; static unsigned gen = ~0u; static bool ready = false, given = false;
static int riding = -1; static bool goingDown = true, hopped = false, left = true; static float t = 0, inT = 0, dark = 0; static int trips = 0; static float ringY = 0; static float loadMs = 0;
static bool active() { return obj::roaming() && !br::on && !nc.on && !ways.empty(); }
static V3 F(const Way& w) { return V3(sinf(w.yaw), 0, cosf(w.yaw)); }   // (out of its door)
static V3 U(const Way& w) { return V3(cosf(w.yaw), 0, -sinf(w.yaw)); }
static int solid(V3 c, float yaw, const std::vector<std::array<float, 6>>& bs) {   // (boxes in the lift's own frame: x0 x1 y0 y1 z0 z1)
    World::CDyn d; d.lo = V3(1e9f, 1e9f, 1e9f); d.hi = V3(-1e9f, -1e9f, -1e9f); const V3 u(cosf(yaw), 0, -sinf(yaw)), f(sinf(yaw), 0, cosf(yaw));
    for (const auto& b : bs) { V3 p[8]; for (int k = 0; k < 8; k++) { p[k] = c + u * b[k & 1] + V3(0, b[2 + (k >> 1 & 1)], 0) + f * b[4 + (k >> 2 & 1)]; d.lo = V3(std::min(d.lo.x, p[k].x), std::min(d.lo.y, p[k].y), std::min(d.lo.z, p[k].z)); d.hi = V3(std::max(d.hi.x, p[k].x), std::max(d.hi.y, p[k].y), std::max(d.hi.z, p[k].z)); }
        static const int Q[6][4] = { { 0, 1, 3, 2 }, { 4, 6, 7, 5 }, { 0, 2, 6, 4 }, { 1, 5, 7, 3 }, { 2, 3, 7, 6 }, { 0, 4, 5, 1 } }; for (auto& q : Q) { d.tris.push_back(interior::ctri(p[q[0]], p[q[1]], p[q[2]])); d.tris.push_back(interior::ctri(p[q[0]], p[q[2]], p[q[3]])); } }
    d.lo = d.lo - V3(0.05f, 0.05f, 0.05f); d.hi = d.hi + V3(0.05f, 0.05f, 0.05f); W.ctDyn.push_back(d); W.dynBuilt = (size_t)-1; return (int)W.ctDyn.size() - 1; }
static void setUp() {   // a new island: the bunkers' doors
    gen = W.gen; ways.clear(); ready = given = false; riding = -1; left = true; t = inT = dark = 0;
    for (const auto& s : W.shafts) { Way w; w.top = V3(s.x, s.y, s.z); w.yaw = s.yaw; w.dynT = solid(w.top, w.yaw, { { -DOORW, DOORW, 0, H, R + 0.02f, R + 0.12f } }); ways.push_back(w); } }
// where in the level a cab can stand: near where someone may start, room all round it and more before its door
static bool fits(V3 c, float yaw) {
    if (q2::waterAt(c + V3(0, 0.3f, 0))) return false; const V3 f(sinf(yaw), 0, cosf(yaw)); for (float y : { 0.7f, 1.6f, 2.9f }) { const V3 o = c + V3(0, y, 0); for (int k = 0; k < 16; k++) { const float a = k * 0.3927f; if (W.ctRay(o, V3(sinf(a), 0, cosf(a)), 2.7f) < 2.69f) return false; } if (y < 2 && W.ctRay(o, f, 5.0f) < 4.99f) return false; }
    if (W.ctRay(c + V3(0, 0.5f, 0), V3(0, 1, 0), 3.1f) < 3.09f) return false; for (int k = 0; k < 9; k++) { const V3 q = c + V3((k % 3 - 1) * 1.8f, 0, (k / 3 - 1) * 1.8f); if (fabsf(W.ctFloor(q.x, q.z, c.y + 0.5f) - c.y) > 0.06f) return false; }
    for (float d = 2.2f; d < 4.6f; d += 0.4f) if (fabsf(W.ctFloor(c.x + f.x * d, c.z + f.z * d, c.y + 0.5f) - c.y) > 0.3f) return false;
    for (const auto& m : q2::movers) if (c.x > m.lo.x - 3 && c.x < m.hi.x + 3 && c.z > m.lo.z - 3 && c.z < m.hi.z + 3 && m.kind != 3) return false; return true; }
static void prepare() { q2::hillDraw = deepart::levelDraw;   // the level read, and each bunker's other cab stood in it
    if (ready && q2::loaded && q2::loadGen == W.gen) return; const double t0 = plat::nowSec(); q2::keepFor(true); q2::loaded = false; if (!q2::load()) { ways.clear(); return; } ready = true;
    std::vector<V3> at; for (const auto& e : q2::mapEnts) { const std::string c = q2::str(e, "classname"); if (c.compare(0, 11, "info_player") && c.compare(0, 4, "item") && c.compare(0, 6, "weapon") && c.compare(0, 4, "ammo")) continue; float o[3] = {}; if (sscanf(q2::str(e, "origin").c_str(), "%f %f %f", &o[0], &o[1], &o[2]) != 3) continue; V3 p = q2::toWorld(o); const float y = W.ctFloor(p.x, p.z, p.y); if (y < p.y - 3) continue; p.y = y; at.push_back(p); }
    std::vector<V3> had; for (Way& w : ways) { V3 best; float bs = -1; for (const V3& a : at) for (int i = -3; i <= 3; i++) for (int j = -3; j <= 3; j++) { const V3 c0(a.x + i * 1.2f, a.y, a.z + j * 1.2f), dd = c0 - a; const float L = len(dd); if (L > 0.1f && W.ctRay(a + V3(0, 1, 0), dd * (1 / L), L) < L - 0.01f) continue; float s = 1; if (!had.empty()) { s = 1e9f; for (const V3& h : had) s = std::min(s, len(h - c0)); if (s < 8) continue; } if (s <= bs) continue; if (!fits(c0, w.yaw)) continue; bs = s; best = c0; }
        w.ok = bs > 0; if (!w.ok) continue; w.bot = best; had.push_back(best); const float A = 1.72f, O = 1.86f; solid(w.bot, w.yaw, { { -O, -A, 0, H, -O, O }, { A, O, 0, H, -O, O }, { -O, O, 0, H, -O, -A }, { -O, -DOORW, 0, H, A, O }, { DOORW, O, 0, H, A, O }, { -O, O, H, H + 0.2f, -O, O } }); w.dynB = solid(w.bot, w.yaw, { { -DOORW, DOORW, 0, H, R + 0.02f, R + 0.12f } }); }
    if (!given) { given = true; for (const auto& e : q2::mapEnts) { const std::string c = q2::str(e, "classname"); int k = -1; if (c == "weapon_railgun") k = G_SNIPER; else if (c == "weapon_rocketlauncher") k = G_LAUNCHER; else if (c == "weapon_chaingun" || c == "weapon_hyperblaster") k = G_RIFLE; else if (c == "weapon_grenadelauncher") k = G_SMG; else if (c.find("shotgun") != std::string::npos) k = G_SHOTGUN; else if (c.compare(0, 4, "ammo") == 0) k = D_AMMO; else if (c.find("health") != std::string::npos) k = D_MED; else if (c == "item_armor_body" || c == "item_armor_combat" || c == "item_armor_jacket") k = D_ARMOUR; if (k < 0) continue;
            float o[3] = {}; if (sscanf(q2::str(e, "origin").c_str(), "%f %f %f", &o[0], &o[1], &o[2]) != 3) continue; V3 p = q2::toWorld(o); const float y = W.ctFloor(p.x, p.z, p.y); if (y < p.y - 3) continue; p.y = y; bool under = false; for (const Way& w : ways) if (w.ok && flatDist(p, w.bot) < 2.6f) under = true; if (under) continue; Drop d = { p, k }; d.rar = k < NGUNS ? std::max((int)R_RARE, dropRar(d)) : dropRar(d); drops.push_back(d); } }   // (what the map's maker laid out; its guns are good ones)
    loadMs = (float)((plat::nowSec() - t0) * 1000);
}
static void hop(V3 d) { me.pos = me.pos + d; me.lastPos = me.lastPos + d; camHop = camHop + d; camPos = camPos + d; hopped = true; }
static bool inCab(const V3& c, const Way& w, float m) { const V3 d = me.pos - c; return fabsf(dot(d, U(w))) < R - m && fabsf(dot(d, F(w))) < R - m && d.y > -0.6f && d.y < 2; }
static void step(float dt) {
    if (gen != W.gen) setUp(); if (ways.empty()) return; const bool on = active() && me.on && me.alive && !me.riding; const bool below = q2Deep(me.pos);
    if (riding >= 0 && !on) { riding = -1; left = true; }
    if (on && !below && !ready) for (const Way& w : ways) if (flatDist(me.pos, w.top) < 9) { prepare(); break; }
    if (const char* e = getenv("FCF_DEEPSEE")) { static bool done = false; if (on && !done && T > 0.8f) { done = true; prepare(); int n = atoi(e); for (const auto& m : q2::mapEnts) if (q2::str(m, "classname") == "info_player_deathmatch" && n-- == 0) { float o[3] = {}; sscanf(q2::str(m, "origin").c_str(), "%f %f %f", &o[0], &o[1], &o[2]); V3 p = q2::toWorld(o); p.y = W.ctFloor(p.x, p.z, p.y); hop(p - me.pos); const float a = q2::num(m, "angle", 0) * 0.0174533f; me.yaw = footYaw = atan2f(cosf(a), -sinf(a)); } return; } }   // (tests: at the map's n-th start)
    if (on) { q2::inside = below; if (q2::cool < 0.1f) q2::cool = 0.1f; }
    if (riding >= 0) { Way& w = ways[riding]; const float t0 = t; t += dt; w.doorT = w.doorB = clampf(w.doorT - dt / SHUT_T, 0, 1);
        if (t0 < SHUT_T && t >= SHUT_T) { tone(70, 0.5f, 0.5f, 1, -20); tone(46, RIDE_T - 0.6f, 0.30f, 1, goingDown ? -10.0f : 10.0f, 0.3f); quake(0.25f); }
        if (t > SHUT_T && t < SHUT_T + RIDE_T) { const float u = t - SHUT_T; ringY += clampf(std::min(u, RIDE_T - u) / 0.8f, 0, 1) * 4.6f * dt * (goingDown ? 1.0f : -1.0f); }
        const float mid = SHUT_T + RIDE_T * 0.5f; if (!hopped && t >= mid) hop(goingDown ? w.bot - w.top : w.top - w.bot);
        if (t >= SHUT_T + RIDE_T) { tone(880, 0.18f, 0.35f, 2); tone(660, 0.3f, 0.3f, 2, 0, 0.16f); trips++; riding = -1; left = false; if (goingDown) say("UNDER THE HILL", SAY_COOL, 2.0f); } }
    else for (Way& w : ways) { const V3 c = below ? w.bot : w.top; const bool here = on && w.ok && flatDist(me.pos, c) < 4.2f && fabsf(me.pos.y - c.y) < 2.5f; float& d = below ? w.doorB : w.doorT; const float was = d; d = clampf(d + (here ? dt : -dt) / SHUT_T, 0, 1); if (was == 0 && d > 0) { tone(120, 0.5f, 0.35f, 1, 40); } (below ? w.doorT : w.doorB) = 0;
        if (on && w.ok) { const bool in = inCab(c, w, 0.15f); if (!in && here && !inCab(c, w, -0.4f)) left = true; if (in && left && d > 0.95f) { if ((inT += dt) > 0.7f) { inT = 0; riding = (int)(&w - ways.data()); goingDown = !below; hopped = false; left = false; t = 0; tone(300, 0.15f, 0.3f, 2); } } } }
    { bool any = false; for (const Way& w : ways) if (on && w.ok && inCab(below ? w.bot : w.top, w, 0.15f)) any = true; if (!any) inT = 0; }
    for (Way& w : ways) { if (w.dynT >= 0 && w.dynT < (int)W.ctDyn.size()) W.ctDyn[w.dynT].off = V3(0, w.doorT > 0.7f ? -900.0f : 0.0f, 0); if (w.dynB >= 0 && w.dynB < (int)W.ctDyn.size()) W.ctDyn[w.dynB].off = V3(0, w.doorB > 0.7f ? -900.0f : 0.0f, 0); }
    dark = 0; if (on) for (const Way& w : ways) if (w.ok && inCab(q2Deep(me.pos) ? w.bot : w.top, w, 0)) dark = 1 - (q2Deep(me.pos) ? w.doorB : w.doorT);   // (asked again: he may just have been moved. The old answer was a frame of daylight)
}
// the light in the lift: its own red lamps as the doors shut, the same at both ends. how much of it there is
static float light(V3& c) { c = V3(0.95f, 0.42f, 0.24f) * (0.92f + 0.08f * sinf(T * 9)); return dark; }
// ---- the picture
static Mesh cab, shellM, leaf, strip, front, blink; static bool built = false;
static void build() {
    built = true; const V3 w(1, 1, 1), g(0.8f, 0.8f, 0.8f), red(1.0f, 0.16f, 0.05f), amb(1.0f, 0.42f, 0.12f), cop(1.5f, 0.85f, 0.55f); const float O = R + 0.11f, r = R - 0.02f;
    { MB m; box(m, -O, O, -0.05f, 0.025f, -O, O, w, TREAD); box(m, -O, O, H, H + 0.12f, -O, O, g, DARK);
        for (int s = -1; s <= 1; s += 2) { const float a = s > 0 ? r : -O, b = s > 0 ? O : -r; box(m, a, b, 0, H, -O, O, g, DARK);   // the sides: a kick plate, a rib every 1.05 m, panels between, a recessed lamp along the middle
            for (int k = 0; k < 4; k++) { const float z = -1.56f + k * 1.0f; box(m, s > 0 ? r - 0.09f : -r, s > 0 ? r : -r + 0.09f, 0, H, z, z + 0.12f, w, RUST); if (k < 3) { const float p0 = z + 0.16f, p1 = z + 0.96f; box(m, s > 0 ? r - 0.05f : -r, s > 0 ? r : -r + 0.05f, 0.30f, 1.20f, p0, p1, w, k == 1 ? RUST : PANEL); box(m, s > 0 ? r - 0.05f : -r, s > 0 ? r : -r + 0.05f, 1.46f, 2.46f, p0, p1, w, k == 1 ? GRILLE : PANEL); box(m, s > 0 ? r - 0.03f : -r, s > 0 ? r : -r + 0.03f, 1.28f, 1.38f, p0, p1, red, LAMP); } }
            box(m, s > 0 ? r - 0.07f : -r, s > 0 ? r : -r + 0.07f, 0.0f, 0.24f, -r, r, w, HAZARD); pipe(m, V3(s * (r - 0.13f), 2.56f, -r), V3(s * (r - 0.13f), 2.56f, r), 0.055f, cop, RUST); pipe(m, V3(s * (r - 0.26f), 2.62f, -r), V3(s * (r - 0.26f), 2.62f, r), 0.035f, g, DARK); }
        box(m, -O, -0.62f, 0, H, -O, -r, w, PANEL); box(m, 0.62f, O, 0, H, -O, -r, w, PANEL); box(m, -0.62f, 0.62f, 0, 0.35f, -O, -r + 0.03f, w, HAZARD); box(m, -0.62f, 0.62f, 2.35f, H, -O, -r + 0.03f, w, RUST); box(m, -0.7f, 0.7f, 0, H, -O - 0.12f, -O - 0.10f, V3(0.25f, 0.25f, 0.25f), DARK);   // the back: open to the shaft between bars
        for (int k = 0; k < 5; k++) pipe(m, V3(-0.5f + k * 0.25f, 0.35f, -r - 0.01f), V3(-0.5f + k * 0.25f, 2.35f, -r - 0.01f), 0.022f, w, RUST); for (int s = -1; s <= 1; s += 2) { box(m, s * 0.70f - 0.08f, s * 0.70f + 0.08f, 0, H, -r, -r + 0.12f, w, RUST); pipe(m, V3(s * 1.12f, 0, -r + 0.07f), V3(s * 1.12f, H, -r + 0.07f), 0.06f, cop, RUST); }
        box(m, -O, -DOORW, 0, H, r - 0.02f, O, w, RUST); box(m, DOORW, O, 0, H, r - 0.02f, O, w, RUST); for (int s = -1; s <= 1; s += 2) box(m, s > 0 ? DOORW : -DOORW - 0.20f, s > 0 ? DOORW + 0.20f : -DOORW, 0, H, r - 0.05f, r, w, HAZARD);
        box(m, 1.22f, 1.48f, 1.15f, 1.62f, r - 0.10f, r - 0.02f, g, DARK); box(m, 1.27f, 1.43f, 1.42f, 1.55f, r - 0.115f, r - 0.09f, amb, LAMP); box(m, 1.29f, 1.34f, 1.24f, 1.30f, r - 0.115f, r - 0.09f, red, LAMP);   // (its panel)
        box(m, -0.42f, 0.42f, H - 0.10f, H, -0.42f, 0.42f, w, RUST); box(m, -0.30f, 0.30f, H - 0.125f, H - 0.09f, -0.30f, 0.30f, amb * 1.1f, LAMP); for (int k = -1; k <= 1; k++) { box(m, -R, R, H - 0.09f, H, k * 1.2f - 0.05f, k * 1.2f + 0.05f, w, RUST); } cab.upload(m, "deep cab"); }
    { MB m; const float E = O + 0.16f; for (int s = -1; s <= 1; s += 2) { box(m, s > 0 ? O : -E, s > 0 ? E : -O, 0, H + 0.12f, -E, E, w, PANEL); for (int q = -1; q <= 1; q += 2) taper(m, s * E - 0.17f, s * E + 0.17f, 0, H + 0.45f, q * E - 0.17f, q * E + 0.17f, 0.05f, 0.05f, 0.05f, w, RUST); box(m, s > 0 ? DOORW : -E, s > 0 ? E : -DOORW, 0, H, O, E, w, RUST); box(m, s > 0 ? DOORW : -DOORW - 0.18f, s > 0 ? DOORW + 0.18f : -DOORW, 0, H, E, E + 0.03f, w, HAZARD); }
        box(m, -E, E, 0, H + 0.12f, -E, -O, w, PANEL); box(m, -E, E, H + 0.12f, H + 0.36f, -E, E, w, RUST); box(m, -E, E, H, H + 0.3f, O, E + 0.05f, w, DARK); box(m, -0.55f, 0.55f, H + 0.08f, H + 0.2f, E + 0.05f, E + 0.08f, red, LAMP); for (int k = -1; k <= 1; k++) pipe(m, V3(k * 0.5f, H + 0.3f, k * 0.2f), V3(k * 0.5f, H + 1.6f, k * 0.2f), 0.11f, cop, RUST); shellM.upload(m, "deep cab outside"); }
    { MB m; const float X = DOORW + 0.03f; box(m, 0, X, 0.02f, H - 0.01f, -0.045f, 0.045f, w, RUST); for (int s = -1; s <= 1; s += 2) { const float a = s > 0 ? 0.045f : -0.085f, b = s > 0 ? 0.085f : -0.045f; box(m, 0.14f, X - 0.08f, 0.30f, 1.05f, a, b, w, PANEL); box(m, 0.14f, X - 0.08f, 1.55f, 2.45f, a, b, w, PANEL); box(m, 0.0f, X, 1.14f, 1.44f, a, b, w, HAZARD); box(m, 0.0f, 0.09f, 0.02f, H - 0.01f, a, b, g, DARK); for (int k = 0; k < 3; k++) box(m, 0.0f, 0.24f, 0.45f + k * 0.92f, 0.56f + k * 0.92f, s > 0 ? 0.085f : -0.115f, s > 0 ? 0.115f : -0.085f, w, RUST); } leaf.upload(m, "deep door"); }
    { MB m; box(m, -0.62f, 0.62f, -0.04f, 0.04f, 0, 0.02f, amb * 1.5f, LAMP); strip.upload(m, "deep shaft light"); }
    { MB m; box(m, -0.12f, 0.12f, 0, 0.20f, -0.12f, 0.12f, red * 1.3f, LAMP); blink.upload(m, "deep lamp"); }
    { MB m; const float A = R + 0.10f, T = 3.9f, Z = 2.2f;   // the front in the hillside, leaning back a little; a deep portal round the door; buttresses, wing walls that step down into the bank
        box(m, -5.6f, 5.6f, -3.0f, 0.0f, -5.6f, 4.4f, w, CONC); box(m, -2.2f, 2.2f, -0.02f, 0.02f, 2.0f, 4.1f, w, TREAD); box(m, -2.3f, 2.3f, 0.0f, 0.025f, 4.1f, 4.4f, w, HAZARD);
        for (int s = -1; s <= 1; s += 2) { taper(m, s > 0 ? A : -5.6f, s > 0 ? 5.6f : -A, 0, T, -5.6f, Z + 0.10f, s > 0 ? 0 : 0.35f, s > 0 ? 0.35f : 0, 0.55f, w, CONC); taper(m, s > 0 ? 2.30f : -3.15f, s > 0 ? 3.15f : -2.30f, 0, 4.5f, 1.0f, 3.6f, s > 0 ? 0.10f : 0.20f, s > 0 ? 0.20f : 0.10f, 1.35f, w, CONC);
            taper(m, s > 0 ? 4.6f : -5.3f, s > 0 ? 5.3f : -4.6f, 0, 3.5f, 1.0f, 3.1f, 0.10f, 0.10f, 1.05f, w, CONC); taper(m, s > 0 ? 5.5f : -7.6f, s > 0 ? 7.6f : -5.5f, -3, 3.0f, 1.0f, 2.2f, 0, 0, 0.25f, g * 1.1f, CONC); taper(m, s > 0 ? 7.6f : -9.7f, s > 0 ? 9.7f : -7.6f, -3, 2.0f, 1.0f, 2.1f, 0, 0, 0.20f, g * 1.1f, CONC);
            box(m, s > 0 ? 0.97f : -A, s > 0 ? A : -0.97f, 0, 2.8f, A, Z, w, RUST); box(m, s > 0 ? 0.97f : -1.22f, s > 0 ? 1.22f : -0.97f, 0, 2.75f, Z, Z + 0.10f, w, HAZARD); box(m, s > 0 ? 1.22f : -2.3f, s > 0 ? 2.3f : -1.22f, 0, 3.0f, Z - 0.2f, Z + 0.06f, w, PANEL);   // (jambs)
            box(m, s > 0 ? 3.35f : -4.40f, s > 0 ? 4.40f : -3.35f, 0.9f, 2.3f, 1.9f, 2.13f, g, GRILLE); box(m, s > 0 ? 3.27f : -4.48f, s > 0 ? 4.48f : -3.27f, 0.80f, 0.92f, 1.9f, 2.24f, w, RUST); box(m, s > 0 ? 3.27f : -4.48f, s > 0 ? 4.48f : -3.27f, 2.28f, 2.40f, 1.8f, 2.12f, w, RUST);   // (its vents)
            pipe(m, V3(s * 3.27f, 0, 2.36f), V3(s * 3.27f, 3.95f, 1.90f), 0.10f, cop, RUST); pipe(m, V3(s * 3.50f, 0, 2.30f), V3(s * 3.50f, 0.75f, 2.22f), 0.07f, g, DARK);
            box(m, s * 1.76f - 0.13f, s * 1.76f + 0.13f, 1.75f, 2.35f, Z + 0.06f, Z + 0.17f, g, DARK); box(m, s * 1.76f - 0.08f, s * 1.76f + 0.08f, 1.82f, 2.28f, Z + 0.17f, Z + 0.20f, amb * 1.2f, LAMP); }
        box(m, -A, A, 2.8f, T, -5.6f, Z - 0.1f, w, CONC); box(m, -2.35f, 2.35f, 2.95f, 3.25f, Z - 0.3f, Z + 0.55f, w, RUST); taper(m, -2.5f, 2.5f, 3.25f, 4.35f, -1.0f, Z + 0.75f, 0.15f, 0.15f, 0.50f, w, CONC); box(m, -1.5f, 1.5f, 3.42f, 3.92f, Z + 0.30f, Z + 0.72f, w, PANEL); box(m, -1.2f, 1.2f, 2.86f, 2.93f, Z + 0.15f, Z + 0.35f, amb * 1.3f, LAMP);   // (the lintel, the plate over it, the light under it)
        for (int s = -1; s <= 1; s += 2) { pipe(m, V3(s * 1.55f, 4.2f, 0.4f), V3(s * 1.55f, 5.7f, 0.4f), 0.22f, w, RUST); pipe(m, V3(s * 1.55f, 5.55f, 0.4f), V3(s * 1.55f, 5.85f, 0.4f), 0.30f, g, DARK); } pipe(m, V3(0, 4.2f, 0.9f), V3(0, 6.6f, 0.9f), 0.05f, g, DARK);
        front.upload(m, "deep front"); }
}
static M4 frameOf(V3 c, float yaw) { return mul(translate(c), rotY(yaw)); }
// where: 0 the town, 1 the level; each with whatever program is on (the picture's, or a shadow's)
static void shapes(Prog& p, V3 cam, bool below, bool lit) {
    for (size_t i = 0; i < ways.size(); i++) { const Way& w = ways[i]; if (below && !w.ok) continue; const V3 c = below ? w.bot : w.top; if (len(c - cam) > (below ? 120 : 420)) continue; const M4 B = frameOf(c, w.yaw); const float d = below ? w.doorB : w.doorT, open = d * d * (3 - 2 * d) * (DOORW - 0.10f);
        const bool in = fabsf(dot(cam - c, U(w))) < R + 0.05f && fabsf(dot(cam - c, F(w))) < R + 0.05f && fabsf(cam.y - c.y - 1.4f) < 1.6f;
        if (lit) { float l[16] = {}; int n = 0; auto lamp = [&](float x, float y, float z, float k) { const V3 q = c + U(w) * x + V3(0, y, 0) + F(w) * z; l[n * 4] = q.x; l[n * 4 + 1] = q.y; l[n * 4 + 2] = q.z; l[n * 4 + 3] = k; n++; }; lamp(0, H - 0.35f, 0, 0.75f); lamp(-R + 0.3f, 1.33f, 0, 0.22f); lamp(R - 0.3f, 1.33f, 0, 0.22f); if ((int)i == riding && t > SHUT_T && t < SHUT_T + RIDE_T) lamp(0, fmodf(fmodf(ringY, 2.7f) + 2.7f, 2.7f), -R + 0.25f, 0.5f);
            p.v4n("uLampAt", 4, l); p.v3("uLampCol", V3(1.0f, 0.40f, 0.16f) * (0.94f + 0.06f * sinf(T * 9))); p.f1("uIn", below ? 1.0f : 1 - 0.75f * d); }
        p.m4("uModel", B); cab.draw(); if (below && !in) { if (lit) { p.f1("uIn", 0.0f); } shellM.draw(); if (lit) p.f1("uIn", 1.0f); }
        p.m4("uModel", mul(B, translate(V3(open, 0, R + 0.12f)))); leaf.draw(); p.m4("uModel", mul(B, mul(translate(V3(-open, 0, R + 0.12f)), rotY((float)M_PI)))); leaf.draw();
        if (lit && (int)i == riding && t > SHUT_T && t < SHUT_T + RIDE_T) for (int k = 0; k < 2; k++) { const float y = fmodf(fmodf(ringY + k * 1.35f, 2.7f) + 2.7f, 2.7f); if (y < 0.4f || y > 2.3f) continue; p.m4("uModel", mul(B, translate(V3(0, y, -R - 0.06f)))); strip.draw(); }
        if (!below && !in) { if (lit) { float l[16] = {}; const float at[4][4] = { { -1.76f, 2.05f, 2.75f, 0.9f }, { 1.76f, 2.05f, 2.75f, 0.9f }, { 0, 2.7f, 2.75f, 1.1f }, { 0, 6.6f, 0.9f, 0 } }; for (int k = 0; k < 4; k++) { const V3 q = c + U(w) * at[k][0] + V3(0, at[k][1], 0) + F(w) * at[k][2]; l[k * 4] = q.x; l[k * 4 + 1] = q.y; l[k * 4 + 2] = q.z; l[k * 4 + 3] = at[k][3]; } p.v4n("uLampAt", 4, l); p.f1("uIn", 0); }
            p.m4("uModel", B); front.draw(); if (lit && fmodf(T, 1.8f) < 0.9f) { p.m4("uModel", mul(B, translate(V3(0, 6.6f, 0.9f)))); blink.draw(); } } }
    p.m4("uModel", ident());
}
static bool closeBy(V3 cam, bool below) { if (g_noGL || ways.empty() || gen != W.gen) return false; for (const Way& w : ways) if (len((below ? w.bot : w.top) - cam) < (below ? 120 : 420)) return true; return false; }
static void draw(const M4& VP, V3 cam, float hdr) { const bool below = q2Deep(cam); if (!closeBy(cam, below)) return; if (!built) build(); deepart::ready(); if (!prog.id) return; setCommon(prog, VP, cam, hdr); gfx::bind(10, tex); prog.i1("uArt", 10); shapes(prog, cam, below, true); }
static void shadow(Prog& p, V3 cam) { if (q2Deep(cam) || !closeBy(cam, false)) return; if (!built) build(); shapes(p, cam, false, false); }
static void hud() { if (!active() || !me.on || q2Deep(me.pos)) return; for (const Way& w : ways) if (flatDist(me.pos, w.top) < 40 && riding < 0 && w.doorT < 0.1f) { ui.text(ui.W / 2, 150, 2.4f, V3(1, 0.5f, 0.25f), "THERE IS A DOOR IN THE HILLSIDE", 1); return; } }
static void json(FILE* o) { fprintf(o, "\"deep\":[%d,%d,%d,%d,%.0f],", (int)ways.size(), (int)std::count_if(ways.begin(), ways.end(), [](const Way& w) { return w.ok; }), trips, q2Deep(me.pos) ? 1 : 0, loadMs); if (!ways.empty()) { fprintf(o, "\"deepAt\":["); for (size_t i = 0; i < ways.size(); i++) { const Way& w = ways[i]; fprintf(o, "%s[%.2f,%.2f,%.2f,%.3f,%.2f,%.2f,%.2f]", i ? "," : "", w.top.x, w.top.y, w.top.z, w.yaw, w.bot.x, w.bot.y, w.bot.z); } fprintf(o, "],"); } }
}   // namespace deep
#else
namespace deep { static void step(float) {} static void hud() {} static void json(FILE*) {} static float light(V3&) { return 0; } static void draw(const M4&, V3, float) {} static void shadow(Prog&, V3) {} }
#endif
