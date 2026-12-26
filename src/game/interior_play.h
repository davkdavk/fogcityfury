// interior_play.h - the interiors at play: doors that swing open, light switches
// 6.0 part of the one translation unit: it uses what is included above it (docs/MODULES.md).
#pragma once
namespace interior {
// ---- 4.1 the interiors at play: their doors swing open as anyone on foot comes to them (away from them) and shut behind,
// solid while shut (a moving set in the triangle collider); a light switch, walked up to, turns its room's lamps off or
// on (scene.h leaves them out of the room's light); their stock is placed by physobj.h. Built again for each world
struct Door { V3 hinge, along; float w = 0.9f, h = 2.1f, t = 0.05f, ang = 0, target = 0, held = 0; V3 col; int dyn = -1; };
struct Switch { V3 p, face; bool armed = true; int zone = -1; };
// 6.2 a tower's lift (engine/towers.h), with buttons (the user: "elevators need a button system"; before, it went from floor to
// floor by itself). A call button by the doors on every floor, a panel inside to choose the floor. It takes the stops ahead of
// it first, then turns round; the doors wait for whoever stands in them; empty and not called, it stays where it is and shuts
struct Lift { V3 c, out; float h = 1; std::vector<float> at; float y = 0, v = 0, wait = 99, door = 0; int stop = 0, dir = 0, cab = -1; bool moving = false; std::vector<int> gate;   // (stop: the floor it stands at, or is going to. wait: since it got there. door: 0 shut, 1 open)
    uint32_t calls = 0, goes = 0; std::vector<int> stops; float botT = 0, offT = 0, stillT = 0, gy = 0; int follow = -1; uint64_t with = 0; float frontT = 0; };   // (calls, goes: the floors asked for, from the landings and from inside, a bit each. stops: tests, the floors stopped at, in order. follow, offT, stillT, gy, with: somebody else's game's rider, liftFollow)
static std::vector<Lift> lifts; static int liftRides = 0, liftChimes = 0; static Mesh cabMesh, gateMesh;   // (liftRides: tests, stops reached with someone aboard)
static int myLift = -1, mySel = 0, callLift = -1, callK = 0, pressed = 0;   // (the lift you are in, the floor chosen; the one whose call button is in reach, on which floor; buttons pressed)
static const float LIFT_HOLD = 2.6f, LIFT_V = 5.0f, LIFT_A = 4.0f;   // (s the doors stay open at a stop, m/s, m/s2)
static std::vector<Door> doors; static std::vector<Switch> switches; static int worldGen = -1, opened = 0, toggles = 0; static Mesh slab, plate; static bool meshes = false;
static World::CTri ctri(V3 a, V3 b, V3 c) { V3 n = norm(cross(b - a, c - a)); World::CTri q; q.a = a; q.b = b; q.c = c; q.n = n; q.y0 = std::min(a.y, std::min(b.y, c.y)); q.y1 = std::max(a.y, std::max(b.y, c.y)); return q; }
static int zoneOf(V3 p) { const std::vector<float>& Z = W.zones; for (size_t i = 0; i + 10 < Z.size(); i += 11) { float dx = p.x - Z[i], dz = p.z - Z[i + 2], lx = dx * Z[i + 7] + dz * Z[i + 8], lz = dx * Z[i + 9] + dz * Z[i + 10];
    if (fabsf(lx) < Z[i + 3] + 0.2f && fabsf(lz) < Z[i + 4] + 0.2f && p.y > Z[i + 5] - 0.5f && p.y < Z[i + 6] + 0.5f) return (int)(i / 11); } return -1; }
static void rebuild() {
    doors.clear(); switches.clear(); opened = toggles = 0; g_zoneOff.assign(W.zones.size() / 11, 0); g_zoneEpoch++;
    const std::vector<float>& D = W.idoors;
    for (size_t i = 0; i + 10 < D.size(); i += 11) { Door d; d.hinge = V3(D[i], D[i + 1], D[i + 2]); d.along = norm(V3(D[i + 3], 0, D[i + 4])); d.w = D[i + 5]; d.h = D[i + 6]; d.t = std::max(0.03f, D[i + 7]); d.col = V3(D[i + 8], D[i + 9], D[i + 10]);
        V3 n(-d.along.z, 0, d.along.x), a = d.hinge + n * (d.t * 0.5f), b = d.hinge - n * (d.t * 0.5f), e = d.along * d.w, u(0, d.h, 0);
        World::CDyn cd; for (V3 o : { a, b }) { cd.tris.push_back(ctri(o, o + e, o + e + u)); cd.tris.push_back(ctri(o, o + e + u, o + u)); }
        cd.off = V3(); cd.lo = V3(std::min(std::min(a.x, b.x), std::min(a.x + e.x, b.x + e.x)), d.hinge.y, std::min(std::min(a.z, b.z), std::min(a.z + e.z, b.z + e.z))) - V3(0.05f, 0, 0.05f);
        cd.hi = V3(std::max(std::max(a.x, b.x), std::max(a.x + e.x, b.x + e.x)), d.hinge.y + d.h, std::max(std::max(a.z, b.z), std::max(a.z + e.z, b.z + e.z))) + V3(0.05f, 0, 0.05f);
        d.dyn = (int)W.ctDyn.size(); cd.fixed = true; W.ctDyn.push_back(cd); doors.push_back(d); }
    lifts.clear(); liftRides = liftChimes = pressed = 0; myLift = callLift = -1;
    for (size_t i = 0; i + 6 < W.lifts.size(); i += 7) { const float* L = &W.lifts[i]; Lift l; l.c = V3(L[0], 0, L[1]); l.out = V3(L[2], 0, L[3]); l.h = L[4]; for (int k = 0; k < (int)L[5]; k++) l.at.push_back(L[6] + k * World::TW_F); if (l.at.size() < 2) continue; l.y = l.at[0];
        const V3 u(-l.out.z, 0, l.out.x), o = l.out; auto Q = [&](float s, float d, float y) { return V3(l.c.x + u.x * s + o.x * d, y, l.c.z + u.z * s + o.z * d); };
        auto add = [&](std::vector<World::CTri> tr) { World::CDyn cd; cd.tris = tr; cd.lo = V3(1e9f, 1e9f, 1e9f); cd.hi = V3(-1e9f, -1e9f, -1e9f); for (auto& t : tr) for (V3 p : { t.a, t.b, t.c }) { cd.lo = V3(std::min(cd.lo.x, p.x), std::min(cd.lo.y, p.y), std::min(cd.lo.z, p.z)); cd.hi = V3(std::max(cd.hi.x, p.x), std::max(cd.hi.y, p.y), std::max(cd.hi.z, p.z)); }
            cd.lo = cd.lo - V3(0.05f, 0.05f, 0.05f); cd.hi = cd.hi + V3(0.05f, 0.05f, 0.05f); cd.fixed = true; W.ctDyn.push_back(cd); return (int)W.ctDyn.size() - 1; };
        const float h = l.h; l.cab = add({ ctri(Q(-h, -h, 0.02f), Q(h, -h, 0.02f), Q(h, h + 0.15f, 0.02f)), ctri(Q(-h, -h, 0.02f), Q(h, h + 0.15f, 0.02f), Q(-h, h + 0.15f, 0.02f)) }); W.ctDyn[l.cab].off = V3(0, l.y, 0);
        for (float y : l.at) l.gate.push_back(add({ ctri(Q(-h, h + 0.07f, y), Q(h, h + 0.07f, y), Q(h, h + 0.07f, y + 2.2f)), ctri(Q(-h, h + 0.07f, y), Q(h, h + 0.07f, y + 2.2f), Q(-h, h + 0.07f, y + 2.2f)) }));
        lifts.push_back(l); }
    W.dynBuilt = (size_t)-1;
    const std::vector<float>& S = W.iswitches;
    for (size_t i = 0; i + 4 < S.size(); i += 5) { Switch w; w.p = V3(S[i], S[i + 1], S[i + 2]); w.face = norm(V3(S[i + 3], 0, S[i + 4])); w.zone = zoneOf(w.p); switches.push_back(w); }
}
// ---- the lifts
static bool liftGone(const Lift& l) { return fall::n && fall::gone(V3(l.c.x, l.at[0] + 0.5f, l.c.z)); }   // (6.9.6)
static V3 liftU(const Lift& l) { return V3(-l.out.z, 0, l.out.x); }   // (across the doors)
static void liftName(const Lift& l, int k, char* b) { if (k == 0) strcpy(b, "G"); else if (k == (int)l.at.size() - 1) strcpy(b, "R"); else snprintf(b, 4, "%d", k); }   // (G the street, R the roof)
static int liftFloor(const Lift& l) { int b = 0; for (int k = 1; k < (int)l.at.size(); k++) if (fabsf(l.at[k] - l.y) < fabsf(l.at[b] - l.y)) b = k; return b; }
static bool liftIn(const Lift& l, V3 p, float pad) { const V3 d = p - l.c, u = liftU(l); return fabsf(d.x * u.x + d.z * u.z) < l.h + pad && fabsf(d.x * l.out.x + d.z * l.out.z) < l.h + 0.1f + pad && p.y > l.y - 0.5f && p.y < l.y + 2.0f; }
static V3 liftButton(const Lift& l, int k) { return l.c + l.out * (l.h + 0.15f) - liftU(l) * 1.3f + V3(0, l.at[k] + 1.15f, 0); }   // (on the steel beside the doors)
static bool liftDoorway(const Lift& l, V3 p) { const V3 d = p - l.c, u = liftU(l); const float q = d.x * l.out.x + d.z * l.out.z; return fabsf(d.x * u.x + d.z * u.z) < 1.4f && q > l.h - 0.35f && q < l.h + 0.55f && p.y > l.y - 0.5f && p.y < l.y + 2.0f; }
static void liftMove(Lift& l, float dy) { for (int i = 0; i < NSLOT; i++) { Fighter& f = fighters[i]; if (f.on && f.alive && !f.remote && liftIn(l, f.pos, 0.05f)) { f.pos.y += dy; f.lastPos.y += dy; } } l.y += dy; }   // (it, and whoever this game moves in it)
static int liftNext(Lift& l) {   // the stop to make next: the nearest ahead, else the nearest behind
    const uint32_t w = l.calls | l.goes; int best[2] = { -1, -1 }; for (int k = 0; k < (int)l.at.size(); k++) if (w >> k & 1) { const float d = l.at[k] - l.y; int& b = best[d < 0]; if (b < 0 || fabsf(d) < fabsf(l.at[b] - l.y)) b = k; }
    const int up = best[0], dn = best[1]; int to = l.dir > 0 ? (up >= 0 ? up : dn) : l.dir < 0 ? (dn >= 0 ? dn : up) : up < 0 ? dn : dn < 0 ? up : l.at[up] - l.y <= l.y - l.at[dn] ? up : dn;
    if (to >= 0) l.dir = l.at[to] > l.y ? 1 : -1; return to; }
// Online each game runs its lifts for itself. Somebody else's rider goes up their shaft in their game: here the cab goes
// with them, so they do not float in it. Never with one of ours in its doors, nor away with one of ours aboard, unless
// they got in together and ours has asked for nothing (ours are then carried, the doors shut). True: it has the cab
static bool liftFollow(Lift& l, float dt, bool ours, bool oursInDoor) {
    int who = -1; const float top = l.at.back() + 1.5f; const V3 u = liftU(l);
    for (int i = 0; i < NSLOT && who < 0; i++) { const Fighter& f = fighters[i]; if (!f.remote || !f.on || !f.alive) continue; const V3 d = f.pos - l.c; if (fabsf(d.x * u.x + d.z * u.z) > l.h || fabsf(d.x * l.out.x + d.z * l.out.z) > l.h || f.pos.y < l.at[0] - 0.5f || f.pos.y > top) continue; if (l.follow >= 0 ? i == l.follow : fabsf(f.pos.y - l.y) > 0.35f) who = i; }
    if (oursInDoor || (ours && (l.goes || who < 0 || !(l.with >> (who & 63) & 1)))) who = -1;
    if (who < 0) { if (l.follow >= 0) { l.follow = -1; l.moving = true; l.v = 0; l.stop = liftFloor(l); } l.offT = 0; return false; }   // (they got out or are gone: on to the nearest floor, as ever)
    const float py = fighters[who].pos.y;
    if (l.follow < 0) { l.offT += dt; if (l.offT < 0.9f && py - l.y < 1.7f && py - l.y > -0.45f) return false; l.follow = who; l.moving = true; l.door = 0; l.gy = py; l.stillT = 0; }   // (0.9 s: longer than a jump)
    l.stillT = fabsf(py - l.gy) < 0.4f * dt ? l.stillT + dt : 0; l.gy = py; liftMove(l, clampf(py - l.y, -9 * dt, 9 * dt)); l.stop = liftFloor(l);
    if (l.stillT > 0.25f && fabsf(l.y - l.at[l.stop]) < 0.15f) { liftMove(l, l.at[l.stop] - l.y); l.moving = false; l.follow = -1; l.offT = 0; l.wait = 0; l.dir = 0; }
    return true;
}
static void stepLift(Lift& l, float dt) {
    bool aboard = false, ours = false, you = false, bot = false, doorway = false, oursInDoor = false; uint64_t with = 0;
    for (int i = 0; i < NSLOT; i++) { const Fighter& f = fighters[i]; if (!f.on || !f.alive || fabsf(f.pos.x - l.c.x) > 5 || fabsf(f.pos.z - l.c.z) > 5) continue;
        if (liftIn(l, f.pos, 0)) { aboard = true; if (f.remote) with |= 1ull << (i & 63); else { ours = true; (f.bot ? bot : you) = true; } } if (liftDoorway(l, f.pos)) { doorway = true; if (!f.remote) oursInDoor = true; } }
    // 6.4 (the user: "cant get into some elevators") the button was the only way to have one, off to one side: whoever stops in front
    // of the doors has it too. Here, they open; elsewhere, it comes
    { int at = -1; const V3 u = liftU(l); for (int i = 0; i < NSLOT; i++) { const Fighter& f = fighters[i]; if (!f.on || !f.alive || f.bot || f.remote || f.riding) continue; const V3 d = f.pos - l.c; const float q = d.x * l.out.x + d.z * l.out.z; if (fabsf(d.x * u.x + d.z * u.z) > 1.5f || q < l.h || q > l.h + 1.7f) continue; for (int k = 0; k < (int)l.at.size(); k++) if (fabsf(f.pos.y - l.at[k]) < 1.0f) at = k; }
      if (at < 0) l.frontT = 0; else if ((l.frontT += dt) > 0.3f) { if (!l.moving && l.stop == at) { if (!(l.calls | l.goes)) l.wait = std::min(l.wait, 0.5f); } else l.calls |= 1u << at; } }
    if (!l.moving) l.with = with;
    if (bot && !you && !l.moving && !(l.calls | l.goes) && l.stop != 0) { if ((l.botT += dt) > 3) { l.goes |= 1; l.botT = 0; } } else l.botT = 0;   // (a bot that has wandered in: down to the street, where it can walk out)
    if (liftFollow(l, dt, ours, oursInDoor)) { }
    else if (l.moving) {
        const float brake = l.v * l.v / (2 * LIFT_A) + 0.1f; const uint32_t w = l.calls | l.goes;   // (one asked for on the way, if it can still stop there)
        for (int k = 0; k < (int)l.at.size(); k++) if ((w >> k & 1) && (l.at[k] - l.y) * l.dir > brake && (l.at[k] - l.at[l.stop]) * l.dir < 0) l.stop = k;
        const float to = l.at[l.stop] - l.y, d = fabsf(to); l.v = std::min(std::min(LIFT_V, l.v + LIFT_A * dt), sqrtf(2 * LIFT_A * d) + 0.1f); liftMove(l, clampf(to, -l.v * dt, l.v * dt));
        if (fabsf(l.at[l.stop] - l.y) < 0.004f) { liftMove(l, l.at[l.stop] - l.y); l.moving = false; l.v = 0; l.wait = 0; l.door = 0; if (l.stops.size() < 16) l.stops.push_back(l.stop); if (aboard) liftRides++; liftChimes++;
            const V3 at(l.c.x, l.y + 1.8f, l.c.z); if (len(at - earPos()) < 25) { hear(ws::CHIME, at, 0.35f, 0.394f); hear(ws::CHIME, at, 0.35f, 0.295f, 0.28f); hear(ws::SLIDE, at, 0.5f, 0.9f, 0.35f); } } }   // (ding, dong)
    else {
        const uint32_t here = 1u << l.stop; if ((l.calls | l.goes) & here) { l.calls &= ~here; l.goes &= ~here; l.wait = std::min(l.wait, 0.0f); }
        if (doorway && l.wait > LIFT_HOLD - 0.7f) l.wait = LIFT_HOLD - 0.7f; else l.wait += dt;   // (they stay open for someone in them, and open again)
        const uint32_t w = l.calls | l.goes; if (!w) l.dir = 0; const bool leave = w && l.wait > LIFT_HOLD, shut = leave || (!aboard && l.wait > 6);
        if (shut && l.door == 1) hear(ws::SLIDE, V3(l.c.x, l.y + 1, l.c.z), 0.5f, 0.9f);
        l.door = clampf(l.door + (shut ? -1.8f : 1.6f) * dt, 0, 1);
        if (leave && l.door <= 0) { l.stop = liftNext(l); l.moving = true; l.v = 0; hear(ws::LIFT, V3(l.c.x, l.y + 1, l.c.z), 0.4f, 0.9f); } }
    W.ctDyn[l.cab].off = V3(0, l.y, 0); for (int k = 0; k < (int)l.gate.size(); k++) W.ctDyn[l.gate[k]].off = k == l.stop && !l.moving && l.door > 0.4f ? V3(0, -900, 0) : V3();
}
static void liftYou() {   // which lift you are in, or whose button you stand at
    const int was = myLift; myLift = callLift = -1; if (!me.on || !me.alive || me.riding || me.remote || shdSpectate || state != RACE) return; float bd = 1.35f;
    for (int i = 0; i < (int)lifts.size(); i++) { const Lift& l = lifts[i]; if (fabsf(me.pos.x - l.c.x) > 5 || fabsf(me.pos.z - l.c.z) > 5 || liftGone(l)) continue;
        if (liftIn(l, me.pos, 0)) { myLift = i; if (was != i) mySel = (!l.moving && l.stop == 0) ? 1 : 0; return; }   // (chosen to start with: up from the street, else down to it)
        for (int k = 0; k < (int)l.at.size(); k++) { if (fabsf(me.pos.y - l.at[k]) > 1.0f) continue; const float d = flatDist(me.pos, liftButton(l, k)); if (d < bd) { bd = d; callLift = i; callK = k; } } }
}
static bool use() {   // the key that gets you in and out of cars: the button in reach. False: none is
    liftYou(); if (myLift < 0 && callLift < 0) return false; pressed++; gsfx::flat(ws::BUTTON, 0.6f);
    Lift& l = lifts[myLift >= 0 ? myLift : callLift]; const int k = myLift >= 0 ? mySel : callK;
    if (!l.moving && k == l.stop) { l.wait = 0; return true; }   // (it is here: the doors open)
    if (myLift >= 0) { l.goes |= 1u << k; if (!l.moving) l.wait = std::max(l.wait, LIFT_HOLD - 0.7f); } else l.calls |= 1u << k; return true;
}
static bool pick(int d) {   // the wheel, page up and down, a pad's D-pad, the touch buttons: another floor. False: you are in no lift
    liftYou(); if (myLift < 0) return false; const int n = (int)lifts[myLift].at.size(), s = std::max(0, std::min(n - 1, mySel + d)); if (s != mySel) tone(900 + 30.0f * s, 0.03f, 0.2f, 2); mySel = s; return true; }
static bool myLiftGo() { return myLift >= 0 && use(); }   // (a pad's X, in the cab)
static void resetLifts() { if (W.gen != worldGen) return; for (Lift& l : lifts) { l.y = l.at[0]; l.v = 0; l.wait = 99; l.door = l.botT = l.offT = 0; l.stop = l.dir = 0; l.stops.clear(); l.moving = false; l.calls = l.goes = 0; l.follow = -1; l.with = 0; } liftRides = liftChimes = pressed = 0; myLift = callLift = -1; }   // (a new match in the same town)
static void step(float dt) {
    if (W.gen != worldGen) { worldGen = W.gen; rebuild(); }
    // 6.9.8 a shut door with nobody within a few metres has nothing to do: the squares of town (8 m) with somebody in or beside them are marked first
    static std::vector<uint8_t> by; by.assign(256 * 256, 0); auto sq = [](float v) { return (int)floorf(v / 8) + 128; };
    for (int i = 0; i < NSLOT; i++) { const Fighter& f = fighters[i]; if (!f.on || !f.alive) continue; const int x = sq(f.pos.x), z = sq(f.pos.z); for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++) by[(size_t)((z + b) & 255) * 256 + ((x + a) & 255)] = 1; }
    for (Door& d : doors) { if (fall::n && d.dyn >= 0 && fall::gone(d.hinge)) { W.ctDyn[d.dyn].off = V3(0, -900, 0); continue; }   // (6.9.6 its building is down)
        if (d.target == 0 && d.ang == 0 && !by[(size_t)(sq(d.hinge.z) & 255) * 256 + (sq(d.hinge.x) & 255)]) { if (d.dyn >= 0 && d.dyn < (int)W.ctDyn.size()) W.ctDyn[d.dyn].off = V3(); d.held -= dt; continue; }
        V3 n(-d.along.z, 0, d.along.x), mid = d.hinge + d.along * (d.w * 0.5f); float near = 1e9f, side = 0;
        for (int i = 0; i < NSLOT; i++) { const Fighter& f = fighters[i]; if (!f.on || !f.alive || fabsf(f.pos.y - d.hinge.y) > 1.5f) continue; float dd = flatDist(f.pos, mid); if (dd < near) { near = dd; side = dot(f.pos - mid, n); } }
        if (near < 1.5f) { if (d.target == 0) { d.target = side > 0 ? -1.75f : 1.75f; opened++; if (flatDist(me.pos, mid) < 3) hear(ws::DOOR_OPEN, mid, 0.55f); } d.held = 1.2f; }   // (away from whoever comes)
        else if ((d.held -= dt) <= 0 && d.target != 0) { d.target = 0; if (flatDist(me.pos, mid) < 14) hear(ws::DOOR_SHUT, mid, 0.5f, 1, 0.4f); }
        float sp = 3.2f * dt; d.ang += clampf(d.target - d.ang, -sp, sp);
        if (d.dyn >= 0 && d.dyn < (int)W.ctDyn.size()) W.ctDyn[d.dyn].off = d.target == 0 && fabsf(d.ang) < 0.3f ? V3() : V3(0, -900, 0);   // (solid while shut. 6.4 (the user: "The Doors open, but you can't walk in") and out of your way from the moment it starts to open: it had stood solid for the first of its swing)
    }
    for (Lift& l : lifts) { if (liftGone(l)) { W.ctDyn[l.cab].off = V3(0, -900, 0); for (int g : l.gate) W.ctDyn[g].off = V3(0, -900, 0); continue; } stepLift(l, dt); } liftYou();
    for (Switch& w : switches) { if (!me.on || !me.alive || (fall::n && fall::gone(w.p))) continue; float dd = len(me.pos + V3(0, 1.0f, 0) - w.p);
        if (w.armed && dd < 0.75f) { w.armed = false; toggles++; if (w.zone >= 0 && w.zone < (int)g_zoneOff.size()) { g_zoneOff[w.zone] ^= 1; g_zoneEpoch++; } hear(ws::BUTTON, w.p, 0.6f, 1.2f); }
        else if (dd > 1.3f) w.armed = true; }
}
// ---- their buttons, the panel in the cab, the floor over the doors: little letters of blocks, lamps that light (FS_CAR 4: uBrake)
static const uint16_t GLYPH[12] = { 075557, 026227, 071747, 071717, 055711, 074717, 074757, 071122, 075757, 075717, 074557, 065655 };   // (0 to 9, G, R: five rows of three; after them two triangles, up and down)
static Mesh glyph[14], lensAmber, lensGreen, lensDark, ringMesh, panelMesh;
static void liftMeshes() {
    auto box = [&](MB& b, V3 lo, V3 hi, V3 c, float mat) { V3 q[8]; for (int i = 0; i < 8; i++) q[i] = V3(i & 1 ? hi.x : lo.x, i & 2 ? hi.y : lo.y, i & 4 ? hi.z : lo.z);
        b.quad(q[4], q[5], q[7], q[6], c, mat); b.quad(q[2], q[6], q[7], q[3], c, mat); b.quad(q[0], q[1], q[5], q[4], c * 0.7f, mat); b.quad(q[0], q[4], q[6], q[2], c * 0.85f, mat); b.quad(q[1], q[3], q[7], q[5], c * 0.85f, mat); };   // (no back: it is on a wall)
    for (int g = 0; g < 14; g++) { MB m; if (g > 11) { const float s = g == 12 ? 1.0f : -1.0f; const V3 a(-0.38f, -0.32f * s, 0), b(0.38f, -0.32f * s, 0), t(0, 0.36f * s, 0); m.tri(a, b, t, V3(1, 0.97f, 0.9f), 4); } else for (int r = 0; r < 5; r++) for (int c = 0; c < 3; c++) if (GLYPH[g] >> ((4 - r) * 3 + 2 - c) & 1) { const float x = -0.3f + c * 0.2f, y = 0.5f - (r + 1) * 0.2f; m.quad(V3(x, y, 0), V3(x + 0.2f, y, 0), V3(x + 0.2f, y + 0.2f, 0), V3(x, y + 0.2f, 0), V3(1, 0.97f, 0.9f), 4); } glyph[g].upload(m, "lift letter"); }
    const V3 lo(-0.5f, -0.5f, 0), hi(0.5f, 0.5f, 1); { MB m; box(m, lo, hi, V3(1.0f, 0.42f, 0.05f), 4); lensAmber.upload(m, "lift lamp"); } { MB m; box(m, lo, hi, V3(0.08f, 0.75f, 0.2f), 4); lensGreen.upload(m, "lift lamp"); } { MB m; box(m, lo, hi, V3(0.16f, 0.16f, 0.18f), 5); lensDark.upload(m, "lift button"); }
    { MB m; const float t = 0.12f; for (int k = 0; k < 4; k++) { const V3 a = k < 2 ? V3(-0.62f, k ? 0.62f - t : -0.62f, 0) : V3(k == 2 ? -0.62f : 0.62f - t, -0.62f, 0), b = k < 2 ? V3(0.62f, a.y + t, 1.3f) : V3(a.x + t, 0.62f, 1.3f); box(m, a, b, V3(0.95f, 0.95f, 1.0f), 4); } ringMesh.upload(m, "lift choice"); }
    { MB m; box(m, lo, hi, V3(0.38f, 0.39f, 0.42f), 5); panelMesh.upload(m, "lift panel"); }
}
static void drawLiftParts(const Lift& l, Prog& p) {   // (lit only: too small for a shadow)
    const V3 u = liftU(l); const int here = liftFloor(l), n = (int)l.at.size(); char b[4];
    auto put = [&](const Mesh& m, V3 at, V3 N, float sx, float sy, float sz, float on) { M4 q = ident(); q.m[0] = N.z * sx; q.m[2] = -N.x * sx; q.m[5] = sy; q.m[8] = N.x * sz; q.m[10] = N.z * sz; q.m[12] = at.x; q.m[13] = at.y; q.m[14] = at.z; p.f1("uBrake", on); p.m4("uModel", q); const_cast<Mesh&>(m).draw(); };
    auto word = [&](const char* s, int extra, V3 at, V3 N, float h, float on) { const V3 X(N.z, 0, -N.x); int g[4], c = 0; for (; *s && c < 3; s++) g[c++] = *s == 'G' ? 10 : *s == 'R' ? 11 : *s - '0'; if (extra) g[c++] = extra; const float w = 0.8f * h; for (int i = 0; i < c; i++) put(glyph[g[i]], at + X * ((i - 0.5f * (c - 1)) * w), N, h, h, 1, on); };
    const int arrow = l.moving ? (l.at[l.stop] > l.y ? 12 : 13) : 0; liftName(l, here, b);
    for (int k = 0; k < n; k++) { if (fabsf(l.at[k] - camPos.y + 1.5f) > 5.5f) continue;   // on the landing: the button, and over the doors where the lift is
        const V3 q = liftButton(l, k); const bool lit = l.calls >> k & 1; put(panelMesh, q, l.out, 0.15f, 0.26f, 0.012f, 0); put(lit ? lensAmber : lensDark, q + l.out * 0.012f, l.out, 0.085f, 0.085f, 0.012f, lit ? 1.0f : 0); put(glyph[k == n - 1 ? 13 : 12], q + l.out * 0.026f, l.out, 0.08f, 0.08f, 1, 0.5f);
        const V3 s = l.c + l.out * (l.h + 0.15f) + V3(0, l.at[k] + 2.62f, 0); put(panelMesh, s, l.out, 0.62f, 0.3f, 0.02f, 0); put(lensDark, s + l.out * 0.02f, l.out, 0.56f, 0.24f, 0.004f, 0); word(b, arrow, s + l.out * 0.027f, l.out, 0.17f, 1); }
    if (flatDist(l.c, camPos) < 6 && fabsf(l.y + 1.3f - camPos.y) < 4) {   // in the cab: the panel by the doors, a button a floor, G at the foot; where it is over the doors
        const V3 in = l.out * -1.0f, s = l.c + l.out * (l.h - 0.02f) + V3(0, l.y + 2.55f, 0); put(lensDark, s, in, 0.5f, 0.24f, 0.01f, 0); word(b, arrow, s + in * 0.013f, in, 0.17f, 1);
        const int cols = n <= 8 ? 1 : n <= 18 ? 2 : 3, rows = (n + cols - 1) / cols; const float sz = std::min(0.17f, 1.5f / rows); const V3 X(u.z, 0, -u.x), mid = l.c - u * (l.h - 0.045f) + l.out * 0.55f + V3(0, l.y + 1.4f, 0);
        put(panelMesh, mid, u, cols * sz + 0.08f, rows * sz + 0.08f, 0.012f, 0); const bool mine = myLift >= 0 && &lifts[myLift] == &l;
        for (int k = 0; k < n; k++) { const V3 q = mid + X * ((k % cols - 0.5f * (cols - 1)) * sz) + V3(0, (k / cols - 0.5f * (rows - 1)) * sz, 0) + u * 0.012f; const bool at = k == here, asked = l.goes >> k & 1;
            put(asked ? lensAmber : at ? lensGreen : lensDark, q, u, sz * 0.76f, sz * 0.76f, 0.012f, asked ? 0.8f : at ? 0.6f : 0); if (mine && k == mySel) put(ringMesh, q, u, sz * 0.78f, sz * 0.78f, 0.012f, 1); char c[4]; liftName(l, k, c); word(c, 0, q + u * 0.014f, u, sz * 0.42f, 1); } }
    p.f1("uBrake", 0);
}
static void hud(float Wd, float Hd) {   // what the button in reach does, by its key; in the cab the floors
    if (myLift < 0 && callLift < 0) return; const V3 white(1, 1, 1), yel(1, 0.82f, 0.15f), dim(0.6f, 0.63f, 0.7f), amber(1, 0.55f, 0.15f), green(0.35f, 1, 0.5f); char b[96], a[4]; const char* key = padUI ? "{DPAD} DOWN" : keyName(binds[B_EXIT][0] ? binds[B_EXIT][0] : binds[B_EXIT][1]);
    if (myLift < 0) { const Lift& l = lifts[callLift]; const bool coming = l.calls >> callK & 1, open = !l.moving && l.stop == callK && l.door > 0.6f; liftName(l, liftFloor(l), a);
        if (open) return; if (coming) snprintf(b, sizeof b, "THE LIFT IS COMING  -  NOW AT %s", a); else if (touchOn) return; else snprintf(b, sizeof b, "%s: CALL THE LIFT", key); ui.text(Wd / 2, Hd - 230, 3, coming ? white : yel, b, 1, 1, 0.12f); return; }
    const Lift& l = lifts[myLift]; const int n = (int)l.at.size(), here = liftFloor(l), show = std::min(n, 9), k0 = std::max(0, std::min(n - show, mySel - show / 2)); const float w = 46, x = Wd / 2 - show * w / 2, y = Hd - 262;
    ui.rect(x - 8, y - 6, show * w + 16, 48, V3(0.02f, 0.03f, 0.06f), 0.6f);
    for (int i = 0; i < show; i++) { const int k = k0 + i; liftName(l, k, a); const bool sel = k == mySel, asked = l.goes >> k & 1; if (sel) ui.rect(x + i * w + 2, y - 2, w - 4, 40, V3(0.9f, 0.92f, 1.0f), 0.28f); ui.text(x + (i + 0.5f) * w, y + 6, sel ? 3.6f : 2.8f, asked ? amber : k == here ? green : sel ? white : dim, a, 1); }
    if (touchOn) return; if (padUI) snprintf(b, sizeof b, "{DPAD} UP / DOWN: FLOOR    {X}: GO"); else snprintf(b, sizeof b, "WHEEL OR PAGE UP / DOWN: FLOOR    %s: GO", key); ui.text(Wd / 2, Hd - 206, 2.2f, yel, b, 1, 1, 0.12f);
}
static void draw(Prog& p, bool lit) {
    if (doors.empty() && switches.empty() && lifts.empty()) return;
    if (!meshes) { MB m; auto box = [&](MB& b, V3 lo, V3 hi, V3 c) { V3 q[8]; for (int i = 0; i < 8; i++) q[i] = V3(i & 1 ? hi.x : lo.x, i & 2 ? hi.y : lo.y, i & 4 ? hi.z : lo.z);
            b.quad(q[2], q[3], q[7], q[6], c, 5); b.quad(q[0], q[4], q[5], q[1], c * 0.6f, 5); b.quad(q[0], q[1], q[3], q[2], c * 0.85f, 5); b.quad(q[4], q[6], q[7], q[5], c * 0.85f, 5); b.quad(q[0], q[2], q[6], q[4], c * 0.75f, 5); b.quad(q[1], q[5], q[7], q[3], c * 0.75f, 5); };
        box(m, V3(0, 0, -0.5f), V3(1, 1, 0.5f), V3(1, 1, 1));   // (the door: 1 x 1 x 1 from its hinge, scaled to it)
        for (float zz : { -0.5f, 0.5f }) box(m, V3(0.86f, 0.47f, zz * 1.6f - 0.25f), V3(0.92f, 0.5f, zz * 1.6f + 0.25f), V3(0.25f, 0.25f, 0.27f));   // (its handles, one each side)
        slab.upload(m, "interior door"); MB s; box(s, V3(-0.04f, -0.06f, 0), V3(0.04f, 0.06f, 0.015f), V3(0.92f, 0.92f, 0.9f)); box(s, V3(-0.012f, -0.022f, 0.012f), V3(0.012f, 0.022f, 0.025f), V3(0.6f, 0.6f, 0.6f)); plate.upload(s, "light switch"); meshes = true;
        { MB c; const V3 st(0.62f, 0.64f, 0.67f); box(c, V3(-1, 0, -1), V3(1, 0.02f, 1.1f), V3(0.25f, 0.25f, 0.27f)); box(c, V3(-1, 0, -1), V3(1, 2.7f, -0.96f), st); box(c, V3(-1, 0, -1), V3(-0.96f, 2.7f, 1), st); box(c, V3(0.96f, 0, -1), V3(1, 2.7f, 1), st); box(c, V3(-1, 2.7f, -1), V3(1, 2.74f, 1), V3(1.3f, 1.25f, 1.15f)); box(c, V3(-0.9f, 0.95f, -0.93f), V3(0.9f, 1.0f, -0.9f), V3(0.2f, 0.2f, 0.22f)); cabMesh.upload(c, "lift"); }
        { MB g; box(g, V3(0, 0, -0.03f), V3(1, 2.4f, 0.03f), V3(0.50f, 0.52f, 0.55f)); gateMesh.upload(g, "lift door"); } liftMeshes(); }
    for (const Lift& l : lifts) { if (flatDist(l.c, camPos) > (lit ? drawFar(90) : 25.0f) || liftGone(l)) continue; const V3 u(-l.out.z, 0, l.out.x);
        auto place = [&](V3 at, float sx, float sz) { M4 m = ident(); m.m[0] = u.x * sx; m.m[1] = 0; m.m[2] = u.z * sx; m.m[8] = l.out.x * sz; m.m[9] = 0; m.m[10] = l.out.z * sz; m.m[12] = at.x; m.m[13] = at.y; m.m[14] = at.z; p.m4("uModel", m); };
        if (lit) p.v3("uPaint", V3(1, 1, 1)); place(V3(l.c.x, l.y, l.c.z), l.h, l.h); cabMesh.draw();
        for (int k = 0; k < (int)l.at.size(); k++) { const float o = k == l.stop && fabsf(l.y - l.at[k]) < 0.05f ? l.door : 0, half = l.h - 0.4f; for (int sd = -1; sd <= 1; sd += 2) { place(V3(l.c.x, l.at[k], l.c.z) + l.out * (l.h + 0.1f) + u * (sd * half * o * 0.92f), sd * half, 1); gateMesh.draw(); } } if (lit && flatDist(l.c, camPos) < 25) { p.v3("uPaint", V3(1, 1, 1)); drawLiftParts(l, p); } }
    for (const Door& d : doors) { if (flatDist(d.hinge, camPos) > (lit ? drawFar(90) : 30.0f) || (fall::n && fall::gone(d.hinge))) continue;
        float c = cosf(d.ang), sn = sinf(d.ang); V3 al(d.along.x * c - d.along.z * sn, 0, d.along.x * sn + d.along.z * c), n(-al.z, 0, al.x);
        M4 m = ident(); V3 X = al * d.w, Y(0, d.h, 0), Z = n * d.t; m.m[0] = X.x; m.m[1] = X.y; m.m[2] = X.z; m.m[4] = Y.x; m.m[5] = Y.y; m.m[6] = Y.z; m.m[8] = Z.x; m.m[9] = Z.y; m.m[10] = Z.z; m.m[12] = d.hinge.x; m.m[13] = d.hinge.y; m.m[14] = d.hinge.z;
        if (lit) p.v3("uPaint", d.col); p.m4("uModel", m); slab.draw(); }
    for (const Switch& w : switches) { if (flatDist(w.p, camPos) > drawFar(40) || (fall::n && fall::gone(w.p))) continue; V3 Z = w.face, X(Z.z, 0, -Z.x);
        M4 m = ident(); m.m[0] = X.x; m.m[2] = X.z; m.m[8] = Z.x; m.m[10] = Z.z; m.m[12] = w.p.x; m.m[13] = w.p.y; m.m[14] = w.p.z; if (lit) p.v3("uPaint", V3(1, 1, 1)); p.m4("uModel", m); plate.draw(); }
}
}   // namespace interior
static void stepWalkAudit(); static void stepWalkMe(float dt); static void stepWalkLift(float dt); static void stepWalkBack(float dt);
static void interiorStep(float dt) { interior::step(dt); stepWalkAudit(); stepWalkMe(dt); stepWalkLift(dt); stepWalkBack(dt); }
static void interiorDraw(Prog& p, bool lit) { interior::draw(p, lit); }
// tests (FCF_LIFTTEST=MODE:LIFT): 1 a bot shut in at the fourth floor. 2 another game's rider goes up to the sixth. 3 the same,
// with you in the cab beside them. 4 called from the seventh and the third at 2.5 s. 5 somebody stands in its doors, 2 to 6 s
static void stepLiftTest(float dt) {
    static const char* e = getenv("FCF_LIFTTEST"); if (!e || !g_noGL || state != RACE) return; const char* c = strchr(e, ':'); const int mode = atoi(e), li = c ? atoi(c + 1) : 0; if (li >= (int)interior::lifts.size()) return;
    interior::Lift& l = interior::lifts[li]; Fighter& f = fighters[4]; static float t = 0, y = 0; const float t0 = t; t += dt; auto now = [&](float a) { return t0 < a && t >= a; };
    if (mode == 4) { if (now(2.5f)) l.calls |= 1u << 7 | 1u << 3; return; }
    if (now(1)) { f.on = f.alive = true; f.hp = 100; f.bot = mode == 1; f.remote = mode == 2 || mode == 3; f.vel = V3(); y = l.at[mode == 1 ? 4 : 0]; f.pos = l.c + V3(0, y, 0) - interior::liftU(l) * 0.7f; if (mode == 1) { l.y = y; l.stop = 4; l.wait = 0; } }
    if (mode == 5) { f.on = f.alive = t > 2 && t < 6; f.pos = l.c + l.out * (l.h + 0.1f) + V3(0, l.at[0], 0); }
    if ((mode == 2 || mode == 3) && t > 1) { f.on = f.alive = f.remote = true; f.pos.x = l.c.x - interior::liftU(l).x * 0.7f; f.pos.z = l.c.z - interior::liftU(l).z * 0.7f; f.pos.y = y; }
    if (f.remote && t > 3) { y = std::min(l.at[6], y + 3 * dt); f.pos.y = y; }
}
// 6.4 tests (FCF_WALKAUDIT): a body walked through every inner door, both ways, and into every lift at every floor and out again; the
// ones it is stopped at are listed. (the user: "cant get into some elevators", "some doors in glass walls dont work")
static int walkAudit[10] = {};   // and then: towers' front doors, blocked; shops' doorways, blocked; doors that did not open for someone walking up, lifts that did not let someone in
//   // doors, doors blocked, lift stops, lift stops blocked
static bool auditWalk(V3 p, V3 to, V3* where, float rise = 0.5f) {
    V3 v; float imp = 0; const float y0 = p.y; for (int i = 0; i < 160; i++) { V3 d = to - p; d.y = 0; if (len(d) < 0.25f) return fabsf(p.y - y0) < rise; const V3 was = p; p = p + norm(d) * 0.06f; v = norm(d) * 4.0f; W.collide(p, v, FOOT_R, imp); W.ctPush(p, FOOT_R, v); p.y = footGround(p, p.y + 0.3f); if (i > 40 && flatDist(p, was) < 0.004f) break; } *where = p;
    if (getenv("FCF_WALKWHY")) { V3 a = p, b = p, n = norm(V3(to.x - p.x, 0, to.z - p.z)) * 0.1f; a = a + n; b = b + n; const V3 a0 = a; V3 q = v; const bool ha = W.collide(a, q, FOOT_R, imp), hb = W.ctPush(b, FOOT_R, q); fprintf(stderr, "  why: boxes %d by %.2f, triangles %d by %.2f;", ha, flatDist(a, a0), hb, flatDist(b, a0)); int k = 0;
        W.ctNear(a0.x - 0.4f, a0.z - 0.4f, a0.x + 0.4f, a0.z + 0.4f, [&](const World::CTri& t) { const V3 c = a0 + V3(0, 1, 0), w = World::ctClosest(t, c); if (len(w - c) < 0.75f && w.y > a0.y + 0.6f && k++ < 3) fprintf(stderr, " tri (%.2f %.2f %.2f)(%.2f %.2f %.2f)(%.2f %.2f %.2f)", t.a.x - to.x, t.a.y - p.y, t.a.z - to.z, t.b.x - to.x, t.b.y - p.y, t.b.z - to.z, t.c.x - to.x, t.c.y - p.y, t.c.z - to.z); });
        for (int bi : W.cell(a0.x, a0.z)) { const Box& B = W.boxes[bi]; if (W.hullOf(bi) >= 0 || B.top < a0.y + 0.9f || B.y0 > a0.y + 1.7f) continue; const float dx = a0.x - B.cx, dz = a0.z - B.cz; if (fabsf(dx * B.ca - dz * B.sa) < B.hx + 0.4f && fabsf(dx * B.sa + dz * B.ca) < B.hz + 0.4f) fprintf(stderr, " box %.2f x %.2f, %.1f to %.1f", B.hx, B.hz, B.y0 - a0.y, B.top - a0.y); } fprintf(stderr, "\n"); }
    return false; }
static void stepWalkAudit() {
    static bool done = false; if (done || !g_noGL || state != RACE || !getenv("FCF_WALKAUDIT") || W.gen != interior::worldGen) return;
    if (const char* e = getenv("FCF_WALKTWICE")) { static int stage = 0; static int home = W.id; if (stage < 2) { W.build(stage++ ? home : atoi(e)); return; } }   // (another town in this one's place first, and back)
    done = true; using namespace interior; V3 at; const bool say = atoi(getenv("FCF_WALKAUDIT")) > 1;
    for (Door& d : doors) { if (d.dyn < 0) continue; const V3 n(-d.along.z, 0, d.along.x), m = d.hinge + d.along * (d.w * 0.5f); W.ctDyn[d.dyn].off = V3(0, -900, 0); walkAudit[0]++; bool bad = false; for (int s = -1; s <= 1; s += 2) if (!auditWalk(m + n * (1.2f * s), m - n * (1.2f * s), &at)) { bad = true; if (say) fprintf(stderr, "AUDIT door at %.1f %.1f %.1f side %d w %.2f: stopped at %.2f along, %.2f through, %.2f up\n", m.x, m.y, m.z, s, d.w, dot(at - m, d.along), dot(at - m, n) * s, at.y - m.y); } walkAudit[1] += bad; W.ctDyn[d.dyn].off = V3(); }
    for (size_t i = 0; i < lifts.size(); i++) { Lift& l = lifts[i]; for (int k = 0; k < (int)l.at.size(); k++) { W.ctDyn[l.cab].off = V3(0, l.at[k], 0); for (int g : l.gate) W.ctDyn[g].off = V3(0, -900, 0); walkAudit[2]++; const V3 in = l.c + V3(0, l.at[k] + 0.02f, 0), out = l.c + l.out * (l.h + 1.3f) + V3(0, l.at[k] + 0.02f, 0); bool bad = false;
            for (int s = 0; s < 2; s++) if (!auditWalk(s ? in : out, s ? out : in, &at)) { bad = true; if (say) fprintf(stderr, "AUDIT lift %zu floor %d of %zu (tower %.1f %.1f) %s: stopped %.2f across, %.2f out, %.2f up\n", i, k, l.at.size() - 1, l.c.x, l.c.z, s ? "out" : "in", dot(at - l.c, liftU(l)), dot(at - l.c, l.out), at.y - l.at[k]); } walkAudit[3] += bad; }
        W.ctDyn[l.cab].off = V3(0, l.y, 0); for (int g : l.gate) W.ctDyn[g].off = V3(); }
    for (const World::Tower& t : W.twrs) { const V3 in = t.O - t.n * 1.6f + V3(0, t.fy, 0); const int ns = std::max(0, (int)ceilf((t.fy - t.front) / 0.19f)); const V3 o0 = t.O + t.n * (ns * 0.3f + 1.6f); const V3 out(o0.x, footGround(V3(o0.x, 0, o0.z), t.fy + 1.0f), o0.z); walkAudit[4]++; bool bad = false; for (int s = 0; s < 2; s++) { const V3 a = s ? in : out, b = s ? out : in; if (!auditWalk(a, b, &at, 9)) { bad = true; if (say) fprintf(stderr, "AUDIT front of tower %.1f %.1f look %d %s: stopped %.2f across, %.2f out, %.2f up (the street %.2f)\n", t.O.x, t.O.z, t.look, s ? "out" : "in", dot(at - t.O, t.a), dot(at - t.O, t.n), at.y - t.fy, out.y - t.fy); } } walkAudit[5] += bad; }
    for (size_t i = 0; i + 4 < W.shopWays.size(); i += 5) { const float* q = &W.shopWays[i]; const V3 c(q[0], q[1], q[2]), n(q[3], 0, q[4]); const V3 o0 = c - n * 1.6f; const V3 out(o0.x, footGround(o0, c.y + 1.0f), o0.z), in = c + n * 1.3f; walkAudit[6]++; bool bad = false; for (int s = 0; s < 2; s++) if (!auditWalk(s ? in : out, s ? out : in, &at, 9)) { bad = true; if (say) fprintf(stderr, "AUDIT shop %.1f %.1f %.1f %s: stopped %.2f in, %.2f along, %.2f up (the street %.2f)\n", c.x, c.y, c.z, s ? "out" : "in", dot(at - c, n), dot(at - c, V3(-n.z, 0, n.x)), at.y - c.y, out.y - c.y); } walkAudit[7] += bad; }
    // and live: somebody walks up to every other door, and to every lift at its first three stops, the doors and lifts running
    Fighter& f = fighters[4]; const Fighter keep = f; const V3 meP = me.pos; me.pos = V3(0, -500, 0); f.on = f.alive = true; f.bot = f.remote = false; f.hp = 100; f.riding = false;
    auto walkTo = [&](V3 to) { V3 d = to - f.pos; d.y = 0; if (len(d) < 0.1f) return true; f.pos = f.pos + norm(d) * std::min(len(d), 0.05f); V3 v = norm(d) * 3.0f; float imp; W.collide(f.pos, v, FOOT_R, imp); W.ctPush(f.pos, FOOT_R, v); f.pos.y = footGround(f.pos, f.pos.y + 0.3f); return false; };
    for (size_t i = 0; i < doors.size(); i += 2) { const Door d = doors[i]; const V3 n(-d.along.z, 0, d.along.x), m = d.hinge + d.along * (d.w * 0.5f); f.pos = m + n * 1.8f; bool ok = false; for (int k = 0; k < 150 && !ok; k++) { step(1 / 60.0f); walkTo(m - n * 1.2f); ok = dot(f.pos - m, n) < -0.8f; } if (!ok) { walkAudit[8]++; if (say) fprintf(stderr, "AUDIT live door %.1f %.1f %.1f w %.2f: %.2f through\n", m.x, m.y, m.z, d.w, -dot(f.pos - m, n)); } }
    for (size_t i = 0; i < lifts.size(); i++) for (int k = 0; k < std::min(3, (int)lifts[i].at.size()); k++) { const V3 c = lifts[i].c + V3(0, lifts[i].at[k], 0), o = lifts[i].out; f.pos = c + o * (lifts[i].h + 1.6f); bool ok = false; for (int q = 0; q < 1500 && !ok; q++) { step(1 / 60.0f); walkTo(c); ok = flatDist(f.pos, c) < 0.4f; } if (!ok) { walkAudit[9]++; if (say) fprintf(stderr, "AUDIT live lift %zu floor %d: never in\n", i, k); } }
    f = keep; me.pos = meP; resetLifts();
}
// 6.4 tests (FCF_WALKME, with --hold 1:W): you yourself, by the game's own walking, through every inner door both ways, every tower's front
// door and every shop's: put down before each, 1.4 s to be through it
static int walkMe[6] = {};   // doors tried, not got through; fronts; shops
static void stepWalkMe(float dt) {
    static int at = -1; static float t = 0; static V3 from, dir, base; static int kind = 0; if (!g_noGL || !getenv("FCF_WALKME") || state != RACE || !me.on || W.gen != interior::worldGen || T < 1.2f || br::air(0)) return; const int every = std::max(1, atoi(getenv("FCF_WALKME")));
    me.hp = 100; if (at >= (1 << 28)) return; if (at >= 0) { t += dt; const float g = dot(me.pos - base, dir); const float need = kind == 1 ? 1.0f : 0.7f; const bool ok = g > need; if (!ok && t < (kind ? 2.4f : 1.4f)) return; walkMe[kind * 2]++; if (!ok) { walkMe[kind * 2 + 1]++; fprintf(stderr, "WALKME %s %.1f %.1f %.1f dir %.2f %.2f: %.2f through, %.2f along, %.2f up%s\n", kind == 0 ? "door" : kind == 1 ? "front" : "shop", base.x, base.y, base.z, dir.x, dir.z, g, dot(me.pos - base, V3(-dir.z, 0, dir.x)), me.pos.y - base.y, me.mantleT >= 0 ? " climbing" : ""); } }
    using namespace interior; at += every; t = 0; const int nd = (int)doors.size() * 2, nf = (int)W.twrs.size(), ns = (int)W.shopWays.size() / 5; int k = at;
    if (k < nd) { const Door& d = doors[k / 2]; kind = 0; dir = V3(-d.along.z, 0, d.along.x) * (k & 1 ? 1.0f : -1.0f); base = d.hinge + d.along * (d.w * 0.5f); from = base - dir * 1.6f; }
    else if ((k -= nd) < nf) { const World::Tower& w = W.twrs[k]; kind = 1; dir = w.n * -1.0f; base = w.O + V3(0, w.fy, 0); const int st = std::max(0, (int)ceilf((w.fy - w.front) / 0.19f)); from = w.O + w.n * (st * 0.3f + 2.0f); from.y = footGround(V3(from.x, 0, from.z), w.fy + 1); }
    else if ((k -= nf) < ns) { const float* q = &W.shopWays[k * 5]; kind = 2; base = V3(q[0], q[1], q[2]); dir = V3(q[3], 0, q[4]); from = base - dir * 1.8f; from.y = footGround(from, base.y + 1); }
    else { if (at < (1 << 28)) fprintf(stderr, "WALKMEDONE %d %d %d %d %d %d\n", walkMe[0], walkMe[1], walkMe[2], walkMe[3], walkMe[4], walkMe[5]); at = 1 << 28; from = me.pos; kind = 0; base = me.pos; dir = V3(); t = -1e9f; return; }
    { static const float off = getenv("FCF_WALKOFF") ? (float)atof(getenv("FCF_WALKOFF")) : 0.0f, ang = getenv("FCF_WALKANG") ? (float)atof(getenv("FCF_WALKANG")) : 0.0f; const V3 side(-dir.z, 0, dir.x); from = from + side * off; if (ang != 0) { from = base + side * off - (dir * cosf(ang) + side * sinf(ang)) * 1.6f; from.y = kind ? footGround(from, base.y + 1) : base.y; } me.yaw = footYaw = ang != 0 ? atan2f(dir.x * cosf(ang) + side.x * sinf(ang), dir.z * cosf(ang) + side.z * sinf(ang)) : atan2f(dir.x, dir.z); }   // (to one side of the middle, or at a slant)
    me.pos = from; me.lastPos = from; me.vel = V3(); me.mantleT = -1; me.air = false;
}
// 6.4 tests (FCF_WALKLIFT, with --hold 1:W): you yourself into every lift at its first four floors, its button pressed: FCF_WALKOFF to one side, FCF_WALKANG at a slant
static int walkLift[2] = {};
static void stepWalkLift(float dt) {
    static int at = -1, li = 0, fl = -1; static float t = 0; if (!g_noGL || !getenv("FCF_WALKLIFT") || state != RACE || !me.on || W.gen != interior::worldGen || T < 1.2f || br::air(0) || li < 0) return; using namespace interior; me.hp = 100;
    if (at >= 0) { t += dt; const Lift& l = lifts[li]; const V3 d = me.pos - V3(l.c.x, l.at[fl], l.c.z); const bool ok = flatDist(me.pos, l.c) < 0.75f && fabsf(me.pos.y - l.y) < 0.5f; if (!ok && t < 14) return; walkLift[0]++; if (!ok) { walkLift[1]++; fprintf(stderr, "WALKLIFT %d floor %d of %d at %.1f %.1f %.1f: %.2f out, %.2f across, %.2f up; cab at %.2f door %.2f stop %d moving %d\n", li, fl, (int)l.at.size() - 1, l.c.x, l.at[fl], l.c.z, dot(d, l.out), dot(d, liftU(l)), d.y, l.y - l.at[fl], l.door, l.stop, (int)l.moving); } }
    at++; t = 0; if (li >= (int)lifts.size() || ++fl >= std::min(4, (int)lifts[li].at.size())) { fl = 0; if (at > 0) li++; if (li >= (int)lifts.size()) { fprintf(stderr, "WALKLIFTDONE %d %d\n", walkLift[0], walkLift[1]); li = -1; return; } }
    Lift& l = lifts[li]; static const float off = getenv("FCF_WALKOFF") ? (float)atof(getenv("FCF_WALKOFF")) : 0.0f, ang = getenv("FCF_WALKANG") ? (float)atof(getenv("FCF_WALKANG")) : 0.0f; const V3 in = l.out * -1.0f, sd = liftU(l), dr = in * cosf(ang) + sd * sinf(ang); me.pos = l.c + l.out * l.h + sd * off - dr * 1.3f; me.pos.y = l.at[fl]; me.lastPos = me.pos; me.vel = V3(); me.mantleT = -1; me.air = false; me.yaw = footYaw = atan2f(dr.x, dr.z); l.calls |= 1u << fl;
}
// 6.4 tests (FCF_WALKBACK, with --hold 1:W --hold 1:Space): at every tower's back and side walls from outside, running and jumping: nobody gets in (the user: "can jump through the back wall in buildings into the elevator stairwell")
static void stepWalkBack(float dt) {
    static int at = -1, in = 0; static float t = 0; if (!g_noGL || !getenv("FCF_WALKBACK") || state != RACE || !me.on || W.gen != interior::worldGen || T < 1.2f || at >= (int)W.twrs.size() * 3) return; me.hp = 100; t += dt;
    if (at >= 0) { const World::Tower& w = W.twrs[at / 3]; const V3 d = me.pos - w.O; const float n = -dot(d, w.n), a = dot(d, w.a); const bool inside = n > 0.5f && n < w.D - 0.5f && fabsf(a) < w.A - 0.5f && me.pos.y < w.fy + 8; if (inside) { in++; fprintf(stderr, "WALKBACK tower %d wall %d at %.1f %.1f: in at %.2f deep of %.2f, %.2f along of %.2f, %.2f up after %.1f s\n", at / 3, at % 3, w.O.x, w.O.z, n, w.D, a, w.A, me.pos.y - w.fy, t); } else if (t < 3) return; }
    at++; t = 0; if (at >= (int)W.twrs.size() * 3) { fprintf(stderr, "WALKBACKDONE %d %d\n", at, in); return; }
    const World::Tower& w = W.twrs[at / 3]; const int k = at % 3; const V3 dir = k == 0 ? w.n : w.a * (k == 1 ? 1.0f : -1.0f); V3 p = k == 0 ? w.O - w.n * (w.D + 1.2f) + w.a * (w.A * 0.3f * (at % 5 - 2) * 0.5f) : w.O - w.n * (w.D * 0.7f) - dir * (w.A + 1.2f); p.y = W.H(p.x, p.z) + 0.05f; me.pos = me.lastPos = p; me.vel = V3(); me.mantleT = -1; me.air = false; me.yaw = footYaw = atan2f(dir.x, dir.z);
}
static bool liftUse() { return state == RACE && interior::use(); }   // (input.h, game.cpp: before footToggle)
static bool liftPick(int d) { return state == RACE && interior::pick(d); }
static int liftTouch() { return interior::myLift >= 0 ? 2 : interior::callLift >= 0 && !(interior::lifts[interior::callLift].calls >> interior::callK & 1) ? 1 : 0; }   // (settings.h: which touch buttons to show)
static const char* liftGoLabel() { static char b[12] = "GO"; if (interior::myLift >= 0) { char a[4]; interior::liftName(interior::lifts[interior::myLift], interior::mySel, a); snprintf(b, sizeof b, "GO %s", a); } return b; }
