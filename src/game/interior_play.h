// interior_play.h - the interiors at play: doors that swing open, light switches
// 6.0 part of the one translation unit: it uses what is included above it (docs/MODULES.md).
#pragma once
namespace interior {
// ---- 4.1 the interiors at play: their doors swing open as anyone on foot comes to them (away from them) and shut behind,
// solid while shut (a moving set in the triangle collider); a light switch, walked up to, turns its room's lamps off or
// on (scene.h leaves them out of the room's light); their stock is placed by physobj.h. Built again for each world
struct Door { V3 hinge, along; float w = 0.9f, h = 2.1f, t = 0.05f, ang = 0, target = 0, held = 0; V3 col; int dyn = -1; };
struct Switch { V3 p, face; bool armed = true; int zone = -1; };
// 6.1 a tower's lift (engine/towers.h): it goes from stop to stop, waits with its doors open, and turns round at the top and at the
// bottom: get in, get out where you like. Empty, it comes to whoever stands before a door, or stays where it is
struct Lift { V3 c, out; float h = 1; std::vector<float> at; float y = 0, wait = 0, door = 1; int stop = 0, dir = 1, cab = -1; bool moving = false; std::vector<int> gate; };
static std::vector<Lift> lifts; static int liftRides = 0; static Mesh cabMesh, gateMesh;   // (liftRides: tests, stops reached with someone aboard)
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
    lifts.clear(); liftRides = 0;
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
static void step(float dt) {
    if (W.gen != worldGen) { worldGen = W.gen; rebuild(); }
    for (Door& d : doors) {
        V3 n(-d.along.z, 0, d.along.x), mid = d.hinge + d.along * (d.w * 0.5f); float near = 1e9f, side = 0;
        for (int i = 0; i < NSLOT; i++) { const Fighter& f = fighters[i]; if (!f.on || !f.alive || fabsf(f.pos.y - d.hinge.y) > 1.5f) continue; float dd = flatDist(f.pos, mid); if (dd < near) { near = dd; side = dot(f.pos - mid, n); } }
        if (near < 1.5f) { if (d.target == 0) { d.target = side > 0 ? -1.75f : 1.75f; opened++; if (flatDist(me.pos, mid) < 3) sfx(mid, 180, 0.2f, 0.18f, 0, -60); } d.held = 1.2f; }   // (away from whoever comes)
        else if ((d.held -= dt) <= 0) d.target = 0;
        float sp = 3.2f * dt; d.ang += clampf(d.target - d.ang, -sp, sp);
        if (d.dyn >= 0 && d.dyn < (int)W.ctDyn.size()) W.ctDyn[d.dyn].off = fabsf(d.ang) < 0.3f ? V3() : V3(0, -900, 0);   // (solid while shut)
    }
    for (Lift& l : lifts) {
        const V3 u(-l.out.z, 0, l.out.x); auto in = [&](const Fighter& f, float pad) { const V3 d = f.pos - l.c; return fabsf(d.x * u.x + d.z * u.z) < l.h + pad && fabsf(d.x * l.out.x + d.z * l.out.z) < l.h + 0.1f + pad && f.pos.y > l.y - 0.5f && f.pos.y < l.y + 2.0f; };
        bool aboard = false, doorway = false; for (int i = 0; i < NSLOT; i++) { const Fighter& f = fighters[i]; if (!f.on || !f.alive) continue; if (in(f, 0)) { aboard = true; const V3 d = f.pos - l.c; if (d.x * l.out.x + d.z * l.out.z > l.h - 0.3f) doorway = true; } }
        if (!l.moving) {
            l.door = std::min(1.0f, l.door + dt * 1.6f); l.wait += dt; int want = -1;
            if (aboard) { if (l.wait > 1.7f && !doorway) want = l.stop + l.dir; }
            else { float bd = 2.6f; for (int i = 0; i < NSLOT; i++) { const Fighter& f = fighters[i]; if (!f.on || !f.alive) continue; const V3 g = l.c + l.out * (l.h + 0.9f); const float d = flatDist(f.pos, g); if (d < bd) for (int k = 0; k < (int)l.at.size(); k++) if (fabsf(f.pos.y - l.at[k]) < 1.0f && k != l.stop) { bd = d; want = k; } else if (fabsf(f.pos.y - l.at[k]) < 1.0f) { bd = d; want = -1; } } if (want >= 0 && l.wait < 1.0f) want = -1; }
            if (want >= 0) { if (want >= (int)l.at.size()) { l.dir = -1; want = l.stop - 1; } else if (want < 0) want = 1; l.stop = want; l.moving = true; sfx(V3(l.c.x, l.y + 1, l.c.z), 220, 0.12f, 0.2f, 0, -40); }
        } else if (l.door > 0) l.door = std::max(0.0f, l.door - dt * 1.8f);
        else { const float to = l.at[l.stop], dy = clampf(to - l.y, -4.5f * dt, 4.5f * dt); for (int i = 0; i < NSLOT; i++) { Fighter& f = fighters[i]; if (f.on && f.alive && in(f, 0.05f)) { f.pos.y += dy; f.lastPos.y += dy; } } l.y += dy;
            if (fabsf(to - l.y) < 0.004f) { l.y = to; l.moving = false; l.wait = 0; if (l.stop == 0) l.dir = 1; else if (l.stop == (int)l.at.size() - 1) l.dir = -1; if (aboard) liftRides++; if (flatDist(me.on ? me.pos : player.pos, l.c) < 12) { sfx(V3(l.c.x, l.y + 1, l.c.z), 990, 0.25f, 0.25f, 2); } } }
        W.ctDyn[l.cab].off = V3(0, l.y, 0); for (int k = 0; k < (int)l.gate.size(); k++) W.ctDyn[l.gate[k]].off = k == l.stop && !l.moving && l.door > 0.6f ? V3(0, -900, 0) : V3();
    }
    for (Switch& w : switches) { if (!me.on || !me.alive) continue; float dd = len(me.pos + V3(0, 1.0f, 0) - w.p);
        if (w.armed && dd < 0.75f) { w.armed = false; toggles++; if (w.zone >= 0 && w.zone < (int)g_zoneOff.size()) { g_zoneOff[w.zone] ^= 1; g_zoneEpoch++; } sfx(w.p, 1800, 0.04f, 0.2f, 2, -400); }
        else if (dd > 1.3f) w.armed = true; }
}
static void draw(Prog& p, bool lit) {
    if (doors.empty() && switches.empty() && lifts.empty()) return;
    if (!meshes) { MB m; auto box = [&](MB& b, V3 lo, V3 hi, V3 c) { V3 q[8]; for (int i = 0; i < 8; i++) q[i] = V3(i & 1 ? hi.x : lo.x, i & 2 ? hi.y : lo.y, i & 4 ? hi.z : lo.z);
            b.quad(q[2], q[3], q[7], q[6], c, 5); b.quad(q[0], q[4], q[5], q[1], c * 0.6f, 5); b.quad(q[0], q[1], q[3], q[2], c * 0.85f, 5); b.quad(q[4], q[6], q[7], q[5], c * 0.85f, 5); b.quad(q[0], q[2], q[6], q[4], c * 0.75f, 5); b.quad(q[1], q[5], q[7], q[3], c * 0.75f, 5); };
        box(m, V3(0, 0, -0.5f), V3(1, 1, 0.5f), V3(1, 1, 1));   // (the door: 1 x 1 x 1 from its hinge, scaled to it)
        for (float zz : { -0.5f, 0.5f }) box(m, V3(0.86f, 0.47f, zz * 1.6f - 0.25f), V3(0.92f, 0.5f, zz * 1.6f + 0.25f), V3(0.25f, 0.25f, 0.27f));   // (its handles, one each side)
        slab.upload(m, "interior door"); MB s; box(s, V3(-0.04f, -0.06f, 0), V3(0.04f, 0.06f, 0.015f), V3(0.92f, 0.92f, 0.9f)); box(s, V3(-0.012f, -0.022f, 0.012f), V3(0.012f, 0.022f, 0.025f), V3(0.6f, 0.6f, 0.6f)); plate.upload(s, "light switch"); meshes = true;
        { MB c; const V3 st(0.62f, 0.64f, 0.67f); box(c, V3(-1, 0, -1), V3(1, 0.02f, 1.1f), V3(0.25f, 0.25f, 0.27f)); box(c, V3(-1, 0, -1), V3(1, 2.7f, -0.96f), st); box(c, V3(-1, 0, -1), V3(-0.96f, 2.7f, 1), st); box(c, V3(0.96f, 0, -1), V3(1, 2.7f, 1), st); box(c, V3(-1, 2.7f, -1), V3(1, 2.74f, 1), V3(1.3f, 1.25f, 1.15f)); box(c, V3(-0.9f, 0.95f, -0.93f), V3(0.9f, 1.0f, -0.9f), V3(0.2f, 0.2f, 0.22f)); cabMesh.upload(c, "lift"); }
        { MB g; box(g, V3(0, 0, -0.03f), V3(1, 2.4f, 0.03f), V3(0.50f, 0.52f, 0.55f)); gateMesh.upload(g, "lift door"); } }
    for (const Lift& l : lifts) { if (flatDist(l.c, camPos) > (lit ? 70.0f : 25.0f)) continue; const V3 u(-l.out.z, 0, l.out.x);
        auto place = [&](V3 at, float sx, float sz) { M4 m = ident(); m.m[0] = u.x * sx; m.m[1] = 0; m.m[2] = u.z * sx; m.m[8] = l.out.x * sz; m.m[9] = 0; m.m[10] = l.out.z * sz; m.m[12] = at.x; m.m[13] = at.y; m.m[14] = at.z; p.m4("uModel", m); };
        if (lit) p.v3("uPaint", V3(1, 1, 1)); place(V3(l.c.x, l.y, l.c.z), l.h, l.h); cabMesh.draw();
        for (int k = 0; k < (int)l.at.size(); k++) { const float o = k == l.stop && fabsf(l.y - l.at[k]) < 0.05f ? l.door : 0, half = l.h - 0.4f; for (int sd = -1; sd <= 1; sd += 2) { place(V3(l.c.x, l.at[k], l.c.z) + l.out * (l.h + 0.1f) + u * (sd * half * o * 0.92f), sd * half, 1); gateMesh.draw(); } } }
    for (const Door& d : doors) { if (flatDist(d.hinge, camPos) > (lit ? 60.0f : 30.0f)) continue;
        float c = cosf(d.ang), sn = sinf(d.ang); V3 al(d.along.x * c - d.along.z * sn, 0, d.along.x * sn + d.along.z * c), n(-al.z, 0, al.x);
        M4 m = ident(); V3 X = al * d.w, Y(0, d.h, 0), Z = n * d.t; m.m[0] = X.x; m.m[1] = X.y; m.m[2] = X.z; m.m[4] = Y.x; m.m[5] = Y.y; m.m[6] = Y.z; m.m[8] = Z.x; m.m[9] = Z.y; m.m[10] = Z.z; m.m[12] = d.hinge.x; m.m[13] = d.hinge.y; m.m[14] = d.hinge.z;
        if (lit) p.v3("uPaint", d.col); p.m4("uModel", m); slab.draw(); }
    for (const Switch& w : switches) { if (flatDist(w.p, camPos) > 30) continue; V3 Z = w.face, X(Z.z, 0, -Z.x);
        M4 m = ident(); m.m[0] = X.x; m.m[2] = X.z; m.m[8] = Z.x; m.m[10] = Z.z; m.m[12] = w.p.x; m.m[13] = w.p.y; m.m[14] = w.p.z; if (lit) p.v3("uPaint", V3(1, 1, 1)); p.m4("uModel", m); plate.draw(); }
}
}   // namespace interior
static void interiorStep(float dt) { interior::step(dt); }
static void interiorDraw(Prog& p, bool lit) { interior::draw(p, lit); }
