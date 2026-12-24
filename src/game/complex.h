// complex.h - 6.4 the places under the hills (the user: "a blending of both BSP and our world ... our hilly environment but you can
// also go into places that are BSP and strogg/futuristic"). Part of the one translation unit (docs/MODULES.md).
//
// Up to two bunkers stand in each island's hillsides (World::shafts, world.h buildShafts). Behind the door is a passage 6.6 m long, and
// it leads straight into a BSP level (q2level.h, 2 km under the town, where everything already knows how to treat it), through a
// doorway cut in one of its walls. The same passage stands at both ends, so you can be moved from the one to the other
// anywhere along it and nothing changes: from the town the level is seen through its far end, from the level the hillside
// through the door (views(): the other place drawn into a picture first). No lift, no fade, no loading at the door.
// Free roam only so far; anywhere else the doors stay shut.
#pragma once
#ifndef FCF_GFX_XSDK
static void setCommon(Prog& p, const M4& VP, V3 cam, float hdr);
static void drawScene(const M4& V, const M4& P, V3 cam, bool mainPass);
namespace deep {
using namespace deepart;
static const float R = 1.6f, H = 2.75f, DOORW = 0.95f;   // (half the passage's width inside, its height, half the outer doorway)
static const float ZI = -4.4f, ZO = 2.2f, SHUT_T = 0.9f;   // (where the passage meets the level's wall and the outside, along it; s for the doors)
struct Way { V3 top, bot; float yaw = 0, yawB = 0;   /* the way out of its door, in the town and in the level: the BSP keeps its own north, and whoever crosses is turned */  bool ok = false; float door = 0, sill = 0; int dynT = -1, dynB = -1; };   // (door: 0 shut, 1 open, the same at both ends; the shut leaves' solids)
static std::vector<Way> ways; static unsigned gen = ~0u; static bool ready = false, given = false, outPass = false, inPass = false;   // (outPass: the town is being drawn as seen from the level; inPass: the level from the town)
static int trips = 0; static float dark = 0, loadMs = 0;
static bool active() { return obj::roaming() && !br::on && !nc.on && !ways.empty(); }
static V3 F(const Way& w, bool below) { const float a = below ? w.yawB : w.yaw; return V3(sinf(a), 0, cosf(a)); }   // (out of its door)
static V3 U(const Way& w, bool below) { const float a = below ? w.yawB : w.yaw; return V3(cosf(a), 0, -sinf(a)); }
static Crossing over(const Way& w, bool toBelow) { Crossing c; c.on = true; c.from = toBelow ? w.top : w.bot; c.to = toBelow ? w.bot : w.top; c.turn = toBelow ? w.yawB - w.yaw : w.yaw - w.yawB; return c; }
static int solid(V3 c, float yaw, const std::vector<std::array<float, 6>>& bs) {   // (boxes in the lift's own frame: x0 x1 y0 y1 z0 z1)
    World::CDyn d; d.lo = V3(1e9f, 1e9f, 1e9f); d.hi = V3(-1e9f, -1e9f, -1e9f); const V3 u(cosf(yaw), 0, -sinf(yaw)), f(sinf(yaw), 0, cosf(yaw));
    for (const auto& b : bs) { V3 p[8]; for (int k = 0; k < 8; k++) { p[k] = c + u * b[k & 1] + V3(0, b[2 + (k >> 1 & 1)], 0) + f * b[4 + (k >> 2 & 1)]; d.lo = V3(std::min(d.lo.x, p[k].x), std::min(d.lo.y, p[k].y), std::min(d.lo.z, p[k].z)); d.hi = V3(std::max(d.hi.x, p[k].x), std::max(d.hi.y, p[k].y), std::max(d.hi.z, p[k].z)); }
        static const int Q[6][4] = { { 0, 1, 3, 2 }, { 4, 6, 7, 5 }, { 0, 2, 6, 4 }, { 1, 5, 7, 3 }, { 2, 3, 7, 6 }, { 0, 4, 5, 1 } }; for (auto& q : Q) { d.tris.push_back(interior::ctri(p[q[0]], p[q[1]], p[q[2]])); d.tris.push_back(interior::ctri(p[q[0]], p[q[2]], p[q[3]])); } }
    d.lo = d.lo - V3(0.05f, 0.05f, 0.05f); d.hi = d.hi + V3(0.05f, 0.05f, 0.05f); W.ctDyn.push_back(d); W.dynBuilt = (size_t)-1; return (int)W.ctDyn.size() - 1; }
static void setUp() {   // a new island: the bunkers' doors
    gen = W.gen; ways.clear(); ready = given = false; dark = 0;
    for (const auto& s : W.shafts) { Way w; w.top = V3(s.x, s.y, s.z); w.yaw = s.yaw; w.dynT = solid(w.top, w.yaw, { { -DOORW, DOORW, 0, H, R + 0.02f, R + 0.12f } }); ways.push_back(w); } }
// the level: your own, if there is one: a folder called base beside the game (or beside your tracks, where a phone has it) with
// hilltop.bsp, summit.bsp, harbour.bsp, lagoon.bsp or twin.bsp for that island's, or base.bsp for them all. Else amap3, built in
static bool own = false; static std::string ownName;
static std::string levelFile() {
    if (getenv("FCF_HILLMAP")) return ""; static const char* N[] = { "hilltop", "bayside", "summit", "midnight", "harbour", "lagoon", "twin" }; std::vector<std::string> homes = q2::gameDirs(); for (auto& h : homes) if (!h.empty() && h.back() != '/' && h.back() != '\\') h += "/";
    { std::string h = savePath(); size_t s = h.find_last_of("/\\"); if (s != std::string::npos) { h = h.substr(0, s + 1); homes.push_back(h); homes.push_back(h + ".fogcityfury/"); homes.push_back(h + "fogcityfury/"); } }
    for (int k = 0; k < 2; k++) { if (k == 0 && (W.id < 0 || W.id > 6)) continue; for (const auto& h : homes) for (const char* d : { "base/", "Base/" }) { const std::string f = h + d + (k == 0 ? N[W.id] : "base") + ".bsp"; std::vector<uint8_t> b; if (q2::readAll(f, b) && b.size() > 160) return f; } } return ""; }
static void prepare() { q2::hillDraw = deepart::levelDraw;   // the level read, and each bunker's passage joined on to it
    if (ready && q2::loaded && q2::loadGen == W.gen) return; const double t0 = plat::nowSec(); q2::keepFor(true); q2::loaded = false; q2::hillDoors.clear(); for (const Way& w : ways) q2::hillDoors.push_back({ w.yaw, V3(), false }); const std::string file = levelFile(); own = false; ownName = file.substr(file.find_last_of('/') + 1); if (!getenv("FCF_HILLMAP")) q2::mapName = file.empty() ? q2::BUILTIN_AMAP3 : file; bool got = q2::load();
    if (!file.empty()) { bool any = false; for (const auto& h : q2::hillDoors) any = any || h.ok; if (got && any) own = true; else { say(got ? "BASE MAP: NO WALL FOR THE DOOR" : "BASE MAP: NOT READ", SAY_WARN, 4); fprintf(stderr, "base: %s: %s; the built-in one instead\n", file.c_str(), got ? "no flat wall 3 m wide with floor before it and nothing for 7 m behind it" : q2::why.c_str()); q2::loaded = false; q2::mapName = q2::BUILTIN_AMAP3; got = q2::load(); } }
    if (!got) { ways.clear(); return; } ready = true;
    for (size_t i = 0; i < ways.size(); i++) { Way& w = ways[i]; w.ok = q2::hillDoors[i].ok; if (!w.ok) continue; w.yawB = q2::hillDoors[i].yaw; w.bot = q2::hillDoors[i].at - F(w, true) * ZI; w.sill = q2::hillDoors[i].sill; if (w.sill > 0) solid(w.bot, w.yawB, { { -1.72f, 1.72f, 0, w.sill, ZI, ZI + 0.32f } }); const float A = 1.72f, O = 1.9f;
        solid(w.bot, w.yawB, { { -O, -A, -0.3f, 2.9f, ZI, ZO }, { A, O, -0.3f, 2.9f, ZI, ZO }, { -O, O, 2.8f, 3.0f, ZI, ZO }, { -O, O, -0.3f, 0, ZI, ZO + 1 }, { -A, -0.97f, 0, 2.8f, A, ZO }, { 0.97f, A, 0, 2.8f, A, ZO } }); w.dynB = solid(w.bot, w.yawB, { { -DOORW, DOORW, 0, H, R + 0.02f, R + 0.12f } }); }
    if (!given) { given = true; for (const auto& e : q2::mapEnts) { const std::string c = q2::str(e, "classname"); int k = -1; if (c == "weapon_railgun") k = G_SNIPER; else if (c == "weapon_rocketlauncher") k = G_LAUNCHER; else if (c == "weapon_chaingun" || c == "weapon_hyperblaster") k = G_RIFLE; else if (c == "weapon_grenadelauncher") k = G_SMG; else if (c.find("shotgun") != std::string::npos) k = G_SHOTGUN; else if (c.compare(0, 4, "ammo") == 0) k = D_AMMO; else if (c.find("health") != std::string::npos) k = D_MED; else if (c == "item_armor_body" || c == "item_armor_combat" || c == "item_armor_jacket") k = D_ARMOUR; if (k < 0) continue;
            float o[3] = {}; if (sscanf(q2::str(e, "origin").c_str(), "%f %f %f", &o[0], &o[1], &o[2]) != 3) continue; V3 p = q2::toWorld(o); const float y = W.ctFloor(p.x, p.z, p.y); if (y < p.y - 3) continue; p.y = y; bool under = false; for (const Way& w : ways) if (w.ok && flatDist(p, w.bot) < 2.6f) under = true; if (under) continue; Drop d = { p, k }; d.rar = k < NGUNS ? std::max((int)R_RARE, dropRar(d)) : dropRar(d); drops.push_back(d); } }   // (what the map's maker laid out; its guns are good ones)
    loadMs = (float)((plat::nowSec() - t0) * 1000);
}
static void hop(const Crossing& c) { me.pos = c.at(me.pos); me.lastPos = c.at(me.lastPos); me.vel = c.way(me.vel); me.slideDir = c.way(me.slideDir); me.mantleA = c.at(me.mantleA); me.mantleB = c.at(me.mantleB); me.yaw = wrapPi(me.yaw + c.turn); me.rollYaw += c.turn; footYaw = wrapPi(footYaw + c.turn); camPos = c.at(camPos); camTgt = c.at(camTgt); camHop = c; }
static void putAt(V3 p, float yaw) { Crossing c; c.on = true; c.from = me.pos; c.to = p; hop(c); me.yaw = footYaw = yaw; }   // (tests)
static V3 local(const Way& w, bool below, V3 p) { const V3 d = p - (below ? w.bot : w.top); return V3(dot(d, U(w, below)), d.y, dot(d, F(w, below))); }   // (a point in the passage's own frame: z along it, out of the hill)
static bool within(V3 l) { return fabsf(l.x) < R + 0.2f && l.y > -1 && l.y < 3; }
static void backAt(const Way& w) { q2::start = w.bot + F(w, true) * (ZI + 1.6f); q2::start.y += 0.02f; q2::startYaw = wrapPi(w.yawB + (float)M_PI); }   // (dead down there, you are back in the passage you came by. It had been the middle of the island)
static void step(float dt) {
    if (gen != W.gen) setUp(); if (ways.empty()) return; const bool on = active() && me.on && me.alive && !me.riding;
    if (on && !ready) for (const Way& w : ways) if (flatDist(me.pos, w.top) < 70) { prepare(); break; }
    if (const char* e = getenv("FCF_DEEPSEE")) { static bool done = false; if (on && !done && T > 0.8f) { done = true; prepare(); int n = atoi(e); if (n < 0 && !ways.empty() && ways[0].ok) { const Way& w = ways[0]; V3 p = w.bot + F(w, true) * (ZI - 4); p.y = W.ctFloor(p.x, p.z, p.y + 0.5f); putAt(p, w.yawB); q2Under = w.top; backAt(w); } for (const auto& m : q2::mapEnts) if (q2::str(m, "classname") == "info_player_deathmatch" && n-- == 0) { float o[3] = {}; sscanf(q2::str(m, "origin").c_str(), "%f %f %f", &o[0], &o[1], &o[2]); V3 p = q2::toWorld(o); p.y = W.ctFloor(p.x, p.z, p.y); const float a = q2::num(m, "angle", 0) * 0.0174533f; putAt(p, atan2f(cosf(a), -sinf(a))); q2Under = ways[0].top; backAt(ways[0]); } return; } }   // (tests: at the map's n-th start; -1 before the first doorway, looking out)
    if (on) for (Way& w : ways) { if (!w.ok) continue; const bool below = q2Deep(me.pos); const V3 p = local(w, below, me.pos), e = local(w, below, camPos); if (!within(p) || p.z < ZI - 5 || p.z > ZO + 5) continue; const bool eye = within(e) && fabsf(e.z - p.z) < 6;   // the passage is the same at both ends and longer than the camera is behind you: one end or the other always holds you both
        if (!below && p.z > ZI && (p.z < -3.6f || (eye && e.z < -3.9f && p.z < 1.0f))) { hop(over(w, true)); trips++; q2Under = w.top; backAt(w); for (int i = 1; i < NSLOT; i++) { Fighter& f = fighters[i]; const V3 q = local(w, false, f.pos); if (f.on && f.mini && within(q) && q.z > ZI - 4 && q.z < ZO + 2) { f.pos = w.top + F(w, false) * (5 + i * 0.4f) + U(w, false) * ((i & 1) ? 1.5f : -1.5f); f.pos.y = footGround(f.pos, w.top.y + 1); f.lastPos = f.pos; } } }   // (whoever had followed you in stands before the door: seen through it, not in the end of the passage you no longer see)
        else if (below && p.z < ZO && (p.z > 1.4f || (eye && e.z > 1.7f && p.z > -3.2f))) { hop(over(w, false)); trips++; } }
    if (on && getenv("FCF_DEEPDIE")) { static bool done = false; if (!done && T > 4 && q2Deep(me.pos)) { done = true; damageFighter(me, 9999, -1, V3(0, 0, 1)); } }   // (tests)
    const bool below = q2Deep(me.pos); if (on) { q2::inside = below; if (q2::cool < 0.1f) q2::cool = 0.1f; }
    dark = 0; for (Way& w : ways) { const V3 p = local(w, below, me.pos); const bool here = on && w.ok && fabsf(p.y) < 3 && (below ? p.z > -14 && p.z < 3 && fabsf(p.x) < 9 : p.z > -5 && p.z < 13 && fabsf(p.x) < 8); const float was = w.door; w.door = clampf(w.door + (here ? dt : -dt) / SHUT_T, 0, 1); if (was == 0 && w.door > 0) tone(90, 0.6f, 0.35f, 1, 40); if (was == 1 && w.door < 1) tone(130, 0.6f, 0.30f, 1, -50);
        if (w.dynT >= 0 && w.dynT < (int)W.ctDyn.size()) W.ctDyn[w.dynT].off = V3(0, w.door > 0.6f ? -900.0f : 0.0f, 0); if (w.dynB >= 0 && w.dynB < (int)W.ctDyn.size()) W.ctDyn[w.dynB].off = V3(0, w.door > 0.6f ? -900.0f : 0.0f, 0);
        if (on && w.ok && within(p)) dark = std::max(dark, clampf((ZO - p.z) / 2, 0, 1) * clampf((p.z + 5.6f) / 1.4f, 0, 1)); }
}
// the light on you in the passage: its own lamps, the same at both ends. how much of it there is
static float light(V3& c) { c = V3(1.0f, 0.62f, 0.40f); return dark; }
// ---- the picture
static Mesh sillM, cab, inner, leaf, front, rear, blink, holeI, holeO; static bool built = false;
static void build() {
    built = true; const V3 w(1, 1, 1), g(0.8f, 0.8f, 0.8f), red(1.0f, 0.16f, 0.05f), amb(1.0f, 0.42f, 0.12f), cop(1.5f, 0.85f, 0.55f); const float O = R + 0.11f, r = R - 0.02f, Z0 = ZI + 0.01f, Z1 = R + 0.02f; const int N = 5; const float P = (Z1 - Z0) / N;
    { MB m; box(m, -O, O, -0.05f, 0.025f, Z0, O, w, TREAD); box(m, -O, O, H, H + 0.12f, Z0, O, g, DARK); box(m, -0.30f, 0.30f, 0.0f, 0.03f, Z0, Z1, w, GRILLE); for (int s = -1; s <= 1; s += 2) box(m, s * 0.34f - 0.04f, s * 0.34f + 0.04f, 0.0f, 0.04f, Z0, Z1, w, RUST);
        for (int s = -1; s <= 1; s += 2) { auto side = [&](float d, float y0, float y1, float z0, float z1, V3 c, int l) { box(m, s > 0 ? r - d : -O, s > 0 ? O : -r + d, y0, y1, z0, z1, c, l); };   // the sides: a kick plate, a rib every 1.2 m leaning in to the roof, panels between, a thin lamp along them
            side(0, 0, H, Z0, O, g, DARK); side(0.07f, 0, 0.24f, Z0, Z1, w, HAZARD);
            for (int k = 0; k <= N; k++) { const float z = Z0 + k * P; side(0.13f, 0, H, std::max(Z0, z - 0.09f), std::min(Z1, z + 0.09f), w, RUST); if (k == N) continue; const float p0 = z + 0.13f, p1 = z + P - 0.13f; side(0.05f, 0.30f, 1.18f, p0, p1, w, k & 1 ? RUST : PANEL); side(0.05f, 1.46f, 2.42f, p0, p1, w, k == 1 || k == 3 ? GRILLE : PANEL); side(0.03f, 1.27f, 1.36f, p0, p1, amb, LAMP); }
            pipe(m, V3(s * (r - 0.13f), 2.56f, Z0), V3(s * (r - 0.13f), 2.56f, Z1), 0.055f, cop, RUST); pipe(m, V3(s * (r - 0.27f), 2.62f, Z0), V3(s * (r - 0.27f), 2.62f, Z1), 0.035f, g, DARK); }
        for (int k = 0; k <= N; k++) { const float z = Z0 + k * P; box(m, -R, R, H - 0.13f, H, std::max(Z0, z - 0.09f), std::min(Z1, z + 0.09f), w, RUST); if (k < N && !(k & 1)) { box(m, -0.42f, 0.42f, H - 0.08f, H, z + P / 2 - 0.34f, z + P / 2 + 0.34f, w, RUST); box(m, -0.32f, 0.32f, H - 0.10f, H - 0.07f, z + P / 2 - 0.24f, z + P / 2 + 0.24f, amb * 1.1f, LAMP); } }
        box(m, -O, -DOORW, 0, H, r - 0.02f, O, w, RUST); box(m, DOORW, O, 0, H, r - 0.02f, O, w, RUST); for (int s = -1; s <= 1; s += 2) box(m, s > 0 ? DOORW : -DOORW - 0.20f, s > 0 ? DOORW + 0.20f : -DOORW, 0, H, r - 0.05f, r, w, HAZARD);
        for (int s = -1; s <= 1; s += 2) box(m, s > 0 ? q2::HD_X : -O, s > 0 ? O : -q2::HD_X, 0, H, Z0, Z0 + 0.16f, w, RUST); box(m, -O, O, q2::HD_Y, H, Z0, Z0 + 0.16f, w, RUST); cab.upload(m, "deep passage"); }
    { MB m; const float X = q2::HD_X, Y = q2::HD_Y, a = ZI - 0.16f, b = ZI + 0.02f;   // round the opening on the level's side: a heavy frame, a lamp over it
        for (int s = -1; s <= 1; s += 2) { box(m, s > 0 ? X : -X - 0.34f, s > 0 ? X + 0.34f : -X, 0, Y + 0.34f, a, b, w, RUST); box(m, s > 0 ? X : -X - 0.13f, s > 0 ? X + 0.13f : -X, 0, Y, a - 0.02f, a, w, HAZARD); } box(m, -X, X, Y, Y + 0.34f, a, b, w, RUST); box(m, -0.7f, 0.7f, Y + 0.12f, Y + 0.22f, a - 0.03f, a, amb * 1.2f, LAMP); inner.upload(m, "deep inner frame"); }
    { MB m; box(m, -1.6f, 1.6f, 0.0f, 1.0f, ZI + 0.002f, ZI + 0.32f, w, TREAD); box(m, -1.6f, 1.6f, 0.0f, 1.0f, ZI + 0.32f, ZI + 0.335f, w, HAZARD); sillM.upload(m, "deep sill"); }   // (a step up over the ledge along the wall's foot, if it has one: a metre high, drawn as high as that is)
    { MB m; const float X = q2::HD_X, Y = q2::HD_Y; face(m, V3(-X, 0, ZI), V3(X, 0, ZI), V3(X, Y, ZI), V3(-X, Y, ZI), w, 0); holeI.upload(m, "deep way in"); }
    { MB m; face(m, V3(0.98f, -0.05f, ZO), V3(-0.98f, -0.05f, ZO), V3(-0.98f, 2.85f, ZO), V3(0.98f, 2.85f, ZO), w, 0); holeO.upload(m, "deep way out"); }
    { MB m; box(m, -5.6f, 5.6f, -3.0f, 3.9f, -8.6f, ZI - 0.05f, w, CONC); rear.upload(m, "deep back"); }
    { MB m; const float X = DOORW + 0.03f; box(m, 0, X, 0.02f, H - 0.01f, -0.045f, 0.045f, w, RUST); for (int s = -1; s <= 1; s += 2) { const float a = s > 0 ? 0.045f : -0.085f, b = s > 0 ? 0.085f : -0.045f; box(m, 0.14f, X - 0.08f, 0.30f, 1.05f, a, b, w, PANEL); box(m, 0.14f, X - 0.08f, 1.55f, 2.45f, a, b, w, PANEL); box(m, 0.0f, X, 1.14f, 1.44f, a, b, w, HAZARD); box(m, 0.0f, 0.09f, 0.02f, H - 0.01f, a, b, g, DARK); for (int k = 0; k < 3; k++) box(m, 0.0f, 0.24f, 0.45f + k * 0.92f, 0.56f + k * 0.92f, s > 0 ? 0.085f : -0.115f, s > 0 ? 0.115f : -0.085f, w, RUST); } leaf.upload(m, "deep door"); }
    { MB m; box(m, -0.12f, 0.12f, 0, 0.20f, -0.12f, 0.12f, red * 1.3f, LAMP); blink.upload(m, "deep lamp"); }
    { MB m; const float A = R + 0.10f, T = 3.9f, Z = 2.2f;   // the front in the hillside, leaning back a little; a deep portal round the door; buttresses, wing walls that step down into the bank
        box(m, -5.6f, 5.6f, -3.0f, -0.05f, ZI + 0.02f, 4.4f, w, CONC); box(m, -2.0f, 2.0f, -0.06f, 0.0f, 1.7f, 4.4f, w, CONC); box(m, -2.2f, 2.2f, -0.02f, 0.02f, 2.0f, 4.1f, w, TREAD); box(m, -2.3f, 2.3f, 0.0f, 0.025f, 4.1f, 4.4f, w, HAZARD);
        for (int s = -1; s <= 1; s += 2) { taper(m, s > 0 ? A : -5.6f, s > 0 ? 5.6f : -A, 0, T, ZI + 0.02f, Z + 0.10f, s > 0 ? 0 : 0.35f, s > 0 ? 0.35f : 0, 0.55f, w, CONC); taper(m, s > 0 ? 2.30f : -3.15f, s > 0 ? 3.15f : -2.30f, 0, 4.5f, 1.0f, 3.6f, s > 0 ? 0.10f : 0.20f, s > 0 ? 0.20f : 0.10f, 1.35f, w, CONC);
            taper(m, s > 0 ? 4.6f : -5.3f, s > 0 ? 5.3f : -4.6f, 0, 3.5f, 1.0f, 3.1f, 0.10f, 0.10f, 1.05f, w, CONC); taper(m, s > 0 ? 5.5f : -7.6f, s > 0 ? 7.6f : -5.5f, -3, 3.0f, 1.0f, 2.2f, 0, 0, 0.25f, g * 1.1f, CONC); taper(m, s > 0 ? 7.6f : -9.7f, s > 0 ? 9.7f : -7.6f, -3, 2.0f, 1.0f, 2.1f, 0, 0, 0.20f, g * 1.1f, CONC);
            box(m, s > 0 ? 0.97f : -A, s > 0 ? A : -0.97f, 0, 2.8f, A, Z, w, RUST); box(m, s > 0 ? 0.97f : -1.22f, s > 0 ? 1.22f : -0.97f, 0, 2.75f, Z, Z + 0.10f, w, HAZARD); box(m, s > 0 ? 1.22f : -2.3f, s > 0 ? 2.3f : -1.22f, 0, 3.0f, Z - 0.2f, Z + 0.06f, w, PANEL);   // (jambs)
            box(m, s > 0 ? 3.35f : -4.40f, s > 0 ? 4.40f : -3.35f, 0.9f, 2.3f, 1.9f, 2.13f, g, GRILLE); box(m, s > 0 ? 3.27f : -4.48f, s > 0 ? 4.48f : -3.27f, 0.80f, 0.92f, 1.9f, 2.24f, w, RUST); box(m, s > 0 ? 3.27f : -4.48f, s > 0 ? 4.48f : -3.27f, 2.28f, 2.40f, 1.8f, 2.12f, w, RUST);   // (its vents)
            pipe(m, V3(s * 3.27f, 0, 2.36f), V3(s * 3.27f, 3.95f, 1.90f), 0.10f, cop, RUST); pipe(m, V3(s * 3.50f, 0, 2.30f), V3(s * 3.50f, 0.75f, 2.22f), 0.07f, g, DARK);
            box(m, s * 1.76f - 0.13f, s * 1.76f + 0.13f, 1.75f, 2.35f, Z + 0.06f, Z + 0.17f, g, DARK); box(m, s * 1.76f - 0.08f, s * 1.76f + 0.08f, 1.82f, 2.28f, Z + 0.17f, Z + 0.20f, amb * 1.2f, LAMP); }
        box(m, -A, A, 2.88f, T, ZI + 0.02f, Z - 0.1f, w, CONC); box(m, -2.35f, 2.35f, 2.95f, 3.25f, Z - 0.3f, Z + 0.55f, w, RUST); taper(m, -2.5f, 2.5f, 3.25f, 4.35f, -1.0f, Z + 0.75f, 0.15f, 0.15f, 0.50f, w, CONC); box(m, -1.5f, 1.5f, 3.42f, 3.92f, Z + 0.30f, Z + 0.72f, w, PANEL); box(m, -1.2f, 1.2f, 2.86f, 2.93f, Z + 0.15f, Z + 0.35f, amb * 1.3f, LAMP);   // (the lintel, the plate over it, the light under it)
        for (int s = -1; s <= 1; s += 2) { pipe(m, V3(s * 1.55f, 4.2f, 0.4f), V3(s * 1.55f, 5.7f, 0.4f), 0.22f, w, RUST); pipe(m, V3(s * 1.55f, 5.55f, 0.4f), V3(s * 1.55f, 5.85f, 0.4f), 0.30f, g, DARK); } pipe(m, V3(0, 4.2f, 0.9f), V3(0, 6.6f, 0.9f), 0.05f, g, DARK);
        front.upload(m, "deep front"); }
}
static M4 frameOf(V3 c, float yaw) { return mul(translate(c), rotY(yaw)); }
// at either end; with whatever program is on (the picture's, or a shadow's)
static void lamps(Prog& p, const Way& w, bool below, const float (*at)[4], int n, float in) { float l[16] = {}; for (int k = 0; k < n; k++) { const V3 q = (below ? w.bot : w.top) + U(w, below) * at[k][0] + V3(0, at[k][1], 0) + F(w, below) * at[k][2]; l[k * 4] = q.x; l[k * 4 + 1] = q.y; l[k * 4 + 2] = q.z; l[k * 4 + 3] = at[k][3]; } p.v4n("uLampAt", 4, l); p.v3("uLampCol", V3(1.0f, 0.55f, 0.28f)); p.f1("uIn", in); }
static void shapes(Prog& p, V3 cam, bool below, bool lit) {
    static const float LI[4][4] = { { 0, 2.35f, -3.7f, 0.9f }, { 0, 2.35f, -1.3f, 0.9f }, { 0, 2.35f, 1.0f, 0.9f }, { 0, 0, 0, 0 } }, LO[4][4] = { { -1.76f, 2.05f, 2.75f, 0.9f }, { 1.76f, 2.05f, 2.75f, 0.9f }, { 0, 2.7f, 2.75f, 1.1f }, { 0, 6.6f, 0.9f, 0 } }, LR[4][4] = { { 0, 2.55f, ZI - 0.6f, 0.9f }, { 0, 2.35f, -3.7f, 0.5f }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } };
    for (const Way& w : ways) { if (below && !w.ok) continue; const V3 c = below ? w.bot : w.top; if (len(c - cam) > (below ? 120 : 420)) continue; const M4 B = frameOf(c, below ? w.yawB : w.yaw); const float d = w.door, open = d * d * (3 - 2 * d) * (DOORW - 0.10f);
        if (lit) lamps(p, w, below, LI, 4, 1);
        p.m4("uModel", B); cab.draw(); if (w.sill > 0) { p.m4("uModel", mul(B, scale(1, w.sill, 1))); sillM.draw(); } p.m4("uModel", mul(B, translate(V3(open, 0, R + 0.12f)))); leaf.draw(); p.m4("uModel", mul(B, mul(translate(V3(-open, 0, R + 0.12f)), rotY((float)M_PI)))); leaf.draw(); p.m4("uModel", B);
        if (below) { if (lit) lamps(p, w, below, LR, 4, 1); inner.draw(); }
        if (lit) lamps(p, w, below, LO, 4, below ? 0.6f : 0.0f); front.draw(); if (below) continue; rear.draw(); if (lit && fmodf(T, 1.8f) < 0.9f) { p.m4("uModel", mul(B, translate(V3(0, 6.6f, 0.9f)))); blink.draw(); } }
    p.m4("uModel", ident());
}
// ---- the other place through the doorway
static gfx::Target viewFBO = 0; static gfx::Tex viewTex = 0, viewDep = 0; static int viewW = 0, viewH = 0, viewWay = -1; static int viewsIn = 0, viewsOut = 0;
static int seenWay(V3 eye) {   // the open doorway the eye may be looking through, -1 none
    if (g_noGL || gen != W.gen || !ready || !q2::loaded || !active()) return -1; const bool below = q2Deep(eye); float bd = below ? 60.0f : 160.0f; int k = -1;
    for (size_t i = 0; i < ways.size(); i++) { const Way& w = ways[i]; if (!w.ok || w.door <= 0) continue; const V3 e = local(w, below, eye); if (below ? e.z > ZO - 0.05f : e.z < ZI + 0.05f) continue; const float D = len(e); if (D < bd) { bd = D; k = (int)i; } } return k; }
static V3 outside(V3 eye, V3 p) { const int k = q2Deep(eye) ? seenWay(eye) : -1; return k < 0 ? p : over(ways[k], false).at(p); }   // (where on the island a point down there is, by the door you see out of: the shadow maps are drawn there)
static void loot(const M4& VP, V3 cam, int only) { const V3 cp = camPos; camPos = cam; setCommon(pCar, VP, cam, 1); pCar.i1("uEnv", 1); drawDrops(pCar, true, only); if (only == 0) for (Fighter& f : fighters) if (f.on && f.mini && !q2Deep(f.pos)) drawFighter(pCar, f, true); dropBeams(VP, cam, 1, only); camPos = cp; }   // (what lies about there)
static void views(const M4& V, const M4& P, V3 eye, int rw, int rh) {
    viewWay = seenWay(eye); if (viewWay < 0) return; const bool below = q2Deep(eye);
    if (!viewFBO || rw != viewW || rh != viewH) { viewW = rw; viewH = rh; gfx::renderbuffer(viewDep, gfx::DEPTH24, rw, rh, 0); gfx::tex2D(viewTex, hdrOK ? gfx::RGBA16F : gfx::RGBA8, rw, rh, nullptr, gfx::Sampler()); gfx::target(viewFBO, viewTex, -1, viewDep); }
    const Way& w = ways[viewWay]; const Crossing x = over(w, !below); const V3 e = x.at(eye); const M4 V2 = mul(V, mul(translate(x.from), mul(rotY(-x.turn), translate(x.to * -1.0f)))); const V3 at = (below ? w.top + F(w, false) * (ZO - 0.02f) : w.bot + F(w, true) * (ZI + 0.03f)); const M4 P2 = deepart::cutAt(P, V2, at, F(w, !below) * (below ? 1.0f : -1.0f));
    gfx::use(viewFBO, rw, rh); gfx::clear(true, true);
    if (below) { viewsOut++; outPass = true; const bool zs = g_zoneEyeSet; const V3 ze = g_zoneEye; g_zoneEye = e; g_zoneEyeSet = true; drawScene(V2, P2, e, false); loot(mul(P2, V2), e, 0); g_zoneEye = ze; g_zoneEyeSet = zs; outPass = false; }
    else { viewsIn++; inPass = true; deepart::levHdr = 1; q2::draw(mul(P2, V2), e); if (deepart::prog.id && built) { setCommon(deepart::prog, mul(P2, V2), e, 1); gfx::bind(10, deepart::tex); deepart::prog.i1("uArt", 10); shapes(deepart::prog, e, true, true); } q2::drawGlass(mul(P2, V2), e); loot(mul(P2, V2), e, 1); inPass = false; }
}
static void doorway(const M4& VP, bool below) { if (viewWay < 0) return; if (!doorP.id) doorP = makeProg("deepdoor", deepart::DVS, "", deepart::DFS); if (!doorP.id) return; const Way& w = ways[viewWay]; doorP.use(); doorP.m4("uVP", mul(VP, frameOf(below ? w.bot : w.top, below ? w.yawB : w.yaw))); gfx::bind(10, viewTex); doorP.i1("uView", 10); doorP.f2("uPx", 1.0f / viewW, 1.0f / viewH); (below ? holeO : holeI).draw(); }
static bool closeBy(V3 cam, bool below) { if (g_noGL || ways.empty() || gen != W.gen) return false; for (const Way& w : ways) if (len((below ? w.bot : w.top) - cam) < (below ? 120 : 420)) return true; return false; }
static void draw(const M4& VP, V3 cam, float hdr) { const bool below = q2Deep(cam); if (!closeBy(cam, below)) return; if (!built) build(); deepart::ready(); if (!prog.id) return; setCommon(prog, VP, cam, hdr); gfx::bind(10, tex); prog.i1("uArt", 10); shapes(prog, cam, below, true); if (!outPass) doorway(VP, below); }
static void shadow(Prog& p, V3 cam) { if (q2Deep(cam) || !closeBy(cam, false)) return; if (!built) build(); shapes(p, cam, false, false); }
static void hud() { if (!active() || !me.on || q2Deep(me.pos)) return; for (const Way& w : ways) if (flatDist(me.pos, w.top) < 40 && w.door < 0.1f) { ui.text(ui.W / 2, 150, 2.4f, V3(1, 0.5f, 0.25f), "THERE IS A DOOR IN THE HILLSIDE", 1); return; } }
static void json(FILE* o) { fprintf(o, "\"deep\":[%d,%d,%d,%d,%.0f],", (int)ways.size(), (int)std::count_if(ways.begin(), ways.end(), [](const Way& w) { return w.ok; }), trips, q2Deep(me.pos) ? 1 : 0, loadMs); fprintf(o, "\"deepOwn\":[%d],", (int)own); fprintf(o, "\"deepDoors\":[%d,%d,%d],", q2::doorSpots, viewsIn, viewsOut); if (!ways.empty()) { fprintf(o, "\"deepAt\":["); for (size_t i = 0; i < ways.size(); i++) { const Way& w = ways[i]; fprintf(o, "%s[%.2f,%.2f,%.2f,%.3f,%.2f,%.2f,%.2f,%.3f]", i ? "," : "", w.top.x, w.top.y, w.top.z, w.yaw, w.bot.x, w.bot.y, w.bot.z, w.yawB); } fprintf(o, "],"); } }
}   // namespace deep
#else
namespace deep { static void step(float) {} static void hud() {} static void json(FILE*) {} static bool outPass = false, inPass = false; static V3 outside(V3, V3 p) { return p; } static float light(V3&) { return 0; } static void draw(const M4&, V3, float) {} static void shadow(Prog&, V3) {} }
#endif
