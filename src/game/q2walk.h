// q2walk.h - a Quake 2 level at play: the portals to it and back, its doors, buttons and lifts, its light on you
// 6.0 part of the one translation unit: it uses what is included above it (docs/MODULES.md).
#pragma once
#ifndef FCF_GFX_XSDK
namespace q2 {
// ---- the portals: one in the first shop (inside its door), one behind you at the level's start
static V3 shopPortal() { const float* d = W.shopDoor; return V3(d[0] + d[3] * 2.2f, d[1] + 1.25f, d[2] + d[4] * 2.2f); }
static float shopYaw() { return atan2f(W.shopDoor[3], W.shopDoor[4]); }
static V3 backPortal() { return start + V3(-sinf(startYaw), 0, -cosf(startYaw)) * 2.0f + V3(0, 1.25f, 0); }
static bool shopHas() { return W.shopDoors > 0 && (W.shopDoor[3] != 0 || W.shopDoor[4] != 0); }
// the light where you stand: the floor under you, its light there (as the faces show it: twice), eased
static void stepLight(float dt) {
    V3 p = me.pos; float best = -1e9f; V3 col(1, 1, 1); bool got = false; const int LW = 1024;
    for (const LTri& t : lfloor) { if (t.turned) continue;
        float d = (t.b.x - t.a.x) * (t.c.z - t.a.z) - (t.c.x - t.a.x) * (t.b.z - t.a.z); if (fabsf(d) < 1e-9f) continue;
        float u = ((p.x - t.a.x) * (t.c.z - t.a.z) - (t.c.x - t.a.x) * (p.z - t.a.z)) / d, v = ((t.b.x - t.a.x) * (p.z - t.a.z) - (p.x - t.a.x) * (t.b.z - t.a.z)) / d;
        if (u < 0 || v < 0 || u + v > 1) continue; float y = t.a.y + (t.b.y - t.a.y) * u + (t.c.y - t.a.y) * v; if (y > p.y + 0.5f || y < best) continue;
        float lu = t.u[0] + (t.u[1] - t.u[0]) * u + (t.u[2] - t.u[0]) * v, lv = t.v[0] + (t.v[1] - t.v[0]) * u + (t.v[2] - t.v[0]) * v;
        int x = std::clamp((int)(lu * LW), 0, LW - 1), z = std::clamp((int)(lv * LW), 0, LW - 1); const uint8_t* c = &lmCPU[((size_t)z * LW + x) * 4];
        col = V3(c[0], c[1], c[2]) * (2.0f / 255); best = y; got = true; }
    if (got) lightNow = lightNow + (col - lightNow) * (1 - expf(-6 * dt));
}
static bool hillOn = false; static float cool = 0; static bool rearmed = true;
// ---- 3.9.10 its moving parts, as Quake 2 runs them
static void openMover(Mover& m) {
    if (m.kind == 2) return; if (m.state == 0 || m.state == 3) { m.state = 1; if (m.kind == 0) opened++; hear(m.kind == 1 ? ws::BUTTON : ws::BLAST_DOOR, (m.lo + m.hi) * 0.5f, 0.8f); }
}
static void fire(const std::string& t) { if (t.empty()) return; for (auto& m : movers) if (m.targetname == t && m.kind != 3) openMover(m); }
// 5.0.5 who can open a door, press a button or ride a lift: you in free roam; in the gauntlet, everyone standing in the level
// (the bots too, and the other one online)
static std::vector<V3> who;
static bool playerIn(V3 lo, V3 hi, float pad) { for (const V3& f : who) if (f.x > lo.x - pad && f.x < hi.x + pad && f.z > lo.z - pad && f.z < hi.z + pad && f.y + 1.8f > lo.y - pad && f.y < hi.y + pad) return true; return false; }
// 6.9.2 (the user: "bots are clipping through teh gauntley elevator") how far a body is inside a lift's slab: 0 not at all. Its middle, from ankle to crown
static int liftTurned = 0, liftFrames = 0, liftInside = 0; static float liftDeep = 0;
static float inSlab(const Fighter& f, V3 lo, V3 hi) { const float R = 0.24f, x = std::min(f.pos.x + R - lo.x, hi.x - f.pos.x + R), z = std::min(f.pos.z + R - lo.z, hi.z - f.pos.z + R), y = std::min(f.pos.y + 1.7f * bodyK(f) - lo.y, hi.y - f.pos.y); return x > 0 && z > 0 && y > 0.12f ? std::min(y, std::min(x, z)) : 0.0f; }
static int wentThrough = 0;
// 6.9.3 and who has dropped through one: over its top the frame before, under it now, and still within its outline. The living, and the dead (their hips)
static int liftDropped = 0, deadDropped = 0, deadOn = 0, liftKills = 0;
static void liftDrops() {
    static int8_t up[2][NSLOT]; static const bool kill = getenv("FCF_LIFTKILL") != nullptr;   // (tests: whoever stands on one as it moves dies there)
    int at = 0; for (const Mover& m : movers) if (m.kind == 2) { at++; const float top = m.hi.y + m.move.y * m.pos; const bool going = (m.state & 1) && m.pos > 0.2f && m.pos < 0.8f;
        for (int i = 0; i < NSLOT; i++) { Fighter& f = fighters[i]; if (!f.on || !q2Deep(f.pos)) { up[0][i] = up[1][i] = 0; continue; } const bool dead = !f.alive; if (dead && !ualb::doll::dolls[i].on) { up[1][i] = 0; continue; } const V3 p = dead ? ualb::doll::where(i) : f.pos;
            int8_t& u = up[dead][i]; if (!dead) up[1][i] = 0; else up[0][i] = 0; if (!liftOver(m, p.x, p.z, dead ? 0 : 0.05f)) { if (u == at) u = 0; continue; } const float over = p.y - top; if (over > (dead ? 0.02f : -0.12f) && over < 1.2f) { u = (int8_t)at; if (dead) deadOn++; }
            else if (u == at && over < -0.35f) { u = 0; (dead ? deadDropped : liftDropped)++; if (getenv("FCF_LIFTLOG")) fprintf(stderr, "dropped %s id %d at %.2f %.2f %.2f top %.2f state %d pos %.2f air %d climb %d\n", dead ? "dead" : "alive", i, p.x, p.y, p.z, top, m.state, m.pos, f.air ? 1 : 0, qClimb[i]); }
            if (kill && !dead && going && fabsf(over) < 0.1f && i != 0 && liftOver(m, p.x, p.z) ) { liftKills++; if (getenv("FCF_LIFTLOG")) fprintf(stderr, "killed id %d at %.2f %.2f %.2f, %.0f m from the eye\n", i, f.pos.x, f.pos.y, f.pos.z, len(f.pos - avatarPos())); damageFighter(f, 1000, -1, V3(0, 0, 0.3f), true); } } }
}
static void liftAudit() {
    static V3 was[NSLOT]; static bool had[NSLOT]; for (int i = 0; i < NSLOT; i++) { const Fighter& f = fighters[i]; const bool in = f.on && f.alive && q2Deep(f.pos); if (in && had[i]) { const V3 a = was[i] + V3(0, 0.95f, 0), d = f.pos - was[i]; const float L = len(d); if (L > 0.01f && L < 1.5f && W.ctRay(a, d * (1 / L), L) < L * 0.98f) { wentThrough++; if (getenv("FCF_LIFTLOG")) fprintf(stderr, "through id %d from %.2f %.2f %.2f to %.2f %.2f %.2f climb %d air %d mantle %.2f\n", i, was[i].x, was[i].y, was[i].z, f.pos.x, f.pos.y, f.pos.z, qClimb[i], f.air ? 1 : 0, f.mantleT); } } was[i] = f.pos; had[i] = in; }
    for (const Mover& m : movers) if (m.kind == 2) { const V3 off = m.move * m.pos; for (int i = 0; i < NSLOT; i++) { const Fighter& f = fighters[i]; if (!f.on || !f.alive || !q2Deep(f.pos)) continue; liftFrames++; const bool on = liftOver(m, f.pos.x, f.pos.z); const float d = on || (m.hi.y + off.y > f.pos.y + 0.62f && liftOver(m, f.pos.x, f.pos.z, 0.24f)) ? inSlab(f, m.lo + off, m.hi + off) : 0.0f; if (d > 0.06f) { liftInside++; liftDeep = std::max(liftDeep, d); if (getenv("FCF_LIFTLOG")) fprintf(stderr, "in lift %.2f id %d at %.2f %.2f %.2f lift y %.2f..%.2f state %d pos %.2f climb %d box %.1f %.1f %.1f %.1f\n", d, i, f.pos.x, f.pos.y, f.pos.z, m.lo.y + off.y, m.hi.y + off.y, m.state, m.pos, qClimb[i], m.lo.x, m.hi.x, m.lo.z, m.hi.z); } } } }
static bool standingOn(const Mover& m, V3 hi) { for (const V3& f : who) if (liftOver(m, f.x, f.z) && fabsf(f.y - hi.y) < 0.35f) return true; return false; }
// 6.9.4 (the user, on Grind: "the elevator stops working .goes up but doesnt lift you") whoever stands where a lift comes down is slid out from
// under it, the shortest clear way, and it waits over their head meanwhile. (6.9.2 had it go back up: stand and wait for it there, and it never came.
// That is left for whoever has no way out, or won't go, in two seconds.) True: it waits
static int liftSlid = 0;
static bool clearUnder(Mover& m, V3 lo, float dt) {
    static float wait[1] = {}; static const Mover* of = nullptr; if (of != &m) { of = &m; wait[0] = 0; } bool under = false;
    for (int i = 0; i < NSLOT; i++) { Fighter& f = fighters[i]; if (!f.on || !f.alive || f.pos.y > lo.y - 0.3f || f.pos.y < lo.y - 9 || !liftOver(m, f.pos.x, f.pos.z, 0.38f)) continue;
        const float gap = lo.y - (f.pos.y + 1.85f); if (gap > 2.2f) continue; if (gap < m.speed * dt) under = true; if (f.remote) continue;
        V3 best; float bd = 1e9f; for (int k = 0; k < 16; k++) { const V3 d(cosf(k * 0.3927f), 0, sinf(k * 0.3927f)); for (float r = 0.2f; r < 7 && r < bd; r += 0.2f) { const V3 q = f.pos + d * r; const float g = W.ctFloor(q.x, q.z, f.pos.y + 0.1f); if (fabsf(g - f.pos.y) > 0.95f || (q2SolidFn && q2SolidFn(V3(q.x, f.pos.y + 0.95f, q.z)))) break;
            if (liftOver(m, q.x, q.z, 0.5f)) continue; if (canSee(f.pos + V3(0, 0.95f, 0), V3(q.x, f.pos.y + 0.95f, q.z) + d * 0.3f, false)) { bd = r; best = d; } break; } }
        if (bd > 100) continue; const V3 mv = best * std::min(bd, 6.0f * dt); f.pos = f.pos + mv; f.lastPos = f.lastPos + mv; const float in = dot(f.vel, best); if (in < 0) f.vel = f.vel - best * in; liftSlid++; }
    if (!under) { wait[0] = 0; return false; } if ((wait[0] += dt) > 2) { wait[0] = 0; m.state = 3; liftTurned++; } return true; }
// 6.9.4 (tests: FCF_LIFTME) you on each ride of the first lift: on it while it is down (odd turns), under it while it is up (even), carried to its top or not
static int meRides = 0, meUp = 0;
static void liftMe(float dt) {
    static const char* const e = getenv("FCF_LIFTME"); if (!e || !me.on || !me.alive || !q2Deep(me.pos)) return; static float t = 0; static int turn = 0; static bool set = false, was = false; me.hp = 100; t += dt; if (T < 5) return;
    for (const Mover& m : movers) if (m.kind == 2) { const V3 c = liftMid(0), top = c + m.move * m.pos; const float yTop = m.hi.y + m.move.y * m.pos, yDown = m.hi.y + m.move.y;
        if (!set && (turn % 2 == 0 ? m.state == 2 : m.state == 0 && m.pos <= 0)) { set = true; was = false; t = 0; meRides++; me.vel = V3(); me.air = false; me.pos = me.lastPos = V3(c.x, turn % 2 == 0 ? yTop : W.ctFloor(c.x, c.z, yDown), c.z); fprintf(stderr, "LIFTME turn %d %s: you %.2f, lift top %.2f (down %.2f up %.2f thick %.2f tris %d)\n", turn, turn % 2 ? "under" : "on", me.pos.y, yTop, yDown, m.hi.y, m.hi.y - m.lo.y, m.dyn < (int)W.ctDyn.size() ? (int)W.ctDyn[m.dyn].tris.size() : -1); }
        if (set && turn % 2 && m.state == 2 && t > 1 && !liftOver(m, me.pos.x, me.pos.z)) { me.pos = me.lastPos = V3(c.x, yTop, c.z); me.vel = V3(); }   // (it has come down beside you: on to it)
        if (set) { static float lt = 0; if ((lt += dt) > 0.4f && atoi(e) > 1) { lt = 0; fprintf(stderr, "  %.1f you %.2f %.2f %.2f top %.2f state %d air %d\n", t, me.pos.x, me.pos.y, me.pos.z, yTop, m.state, (int)me.air); } if (!was && fabsf(me.pos.y - m.hi.y) < 0.15f) { was = true; meUp++; } if (t > (turn % 2 ? 14 : 5)) { fprintf(stderr, "LIFTME turn %d: %s\n", turn, was ? "carried up" : "NOT CARRIED"); set = false; turn++; if (turn % 2) { me.pos.x += 400; } } (void)top; }
        return; } }
static void stepMovers(float dt) {
    liftMe(dt);
    for (auto& m : movers) {
        V3 off = m.move * m.pos, lo = m.lo + off, hi = m.hi + off; m.msgCool = std::max(0.0f, m.msgCool - dt);
        bool onTop = m.kind == 2 && standingOn(m, hi);
        if (m.kind == 0) {   // a door: opens as you come to it (one with a name only when it is told to; touched, it says why not)
            if (m.targetname.empty() && playerIn(lo, hi, 1.5f)) openMover(m);
            else if (!m.targetname.empty() && m.state == 0 && !m.message.empty() && m.msgCool <= 0 && playerIn(lo, hi, 0.45f)) { say(m.message.c_str(), SAY_INFO, 2.0f); m.msgCool = 3; }
        } else if (m.kind == 1) { if (m.state == 0 && playerIn(lo, hi, 0.45f)) { openMover(m); pressed++; fire(m.target); } }   // a button: pressed by walking into it
        else if (m.kind == 2) {   // a lift: down to start; stood on, it rises; left at the top a while, it goes down
            static const bool busy = getenv("FCF_LIFTBUSY") != nullptr; if (busy && m.state == 2 && fmodf(T, 5.0f) < dt) onTop = true;   // (tests: as if somebody else rode it, on their own time)
            if (m.state == 2 && onTop) { m.state = 3; hear(ws::LIFT, m.lo + off, 0.7f); }
            if (m.state == 0) { if (onTop) m.timer = 3; else if ((m.timer -= dt) <= 0) m.state = 1; }
        } else {   // a trigger: walked into, what it points at goes
            if (playerIn(lo, hi, 0) && m.timer <= 0) { fire(m.target); if (!m.message.empty()) say(m.message.c_str(), SAY_INFO, 2.0f); m.timer = 1.5f; } else m.timer = std::max(0.0f, m.timer - dt);
            continue; }
        const bool held = m.kind == 2 && m.state == 1 && clearUnder(m, lo, dt);
        float L = std::max(len(m.move), 1e-3f), dp = m.speed * dt / L; const float pos0 = m.pos;
        if (held) {}
        else if (m.state == 1) { m.pos += dp; if (m.pos >= 1) { m.pos = 1; m.state = 2; m.timer = m.wait; } }
        else if (m.state == 3) { m.pos -= dp; if (m.pos <= 0) { m.pos = 0; m.state = 0; m.timer = 3; } }
        else if (m.state == 2 && m.kind != 2 && m.wait >= 0) { if ((m.timer -= dt) <= 0 && !(m.kind == 0 && m.targetname.empty() && playerIn(lo, hi, 1.5f))) m.state = 3; }
        if (m.dyn >= 0 && m.dyn < (int)W.ctDyn.size()) W.ctDyn[m.dyn].off = m.move * m.pos;
        // 5.1.9 (the user: "fix feet sinking through the floor on gauntlet on stairs and lifts") whoever stands on a lift goes
        // with it the same step: it had moved first and they were put back on top of it only on their own next step, a
        // frame under its floor going up (and drawn still lower, the body easing up as after a stair)
        if (m.kind == 2 && m.pos != pos0) { const float dy = m.move.y * (m.pos - pos0);
            for (int i = 0; i < NSLOT; i++) { Fighter& f = fighters[i]; if (!f.on || !f.alive || f.air) continue;
                if (liftOver(m, f.pos.x, f.pos.z) && fabsf(f.pos.y - hi.y) < 0.35f) { f.pos.y += dy; f.lastPos.y += dy; q2LiftCarried++; } } }
    }
    liftAudit();
    liftDrops();
}
static void step(float dt) {
    who.clear();
    if (br::on) {   // (5.0 the gauntlet runs the level: no portals, gauntlet.h moves people in and out. 5.0.5 but its doors and lifts work, for whoever is in it)
        if (!loaded) return; for (const Fighter& f : fighters) if (f.on && f.alive && f.pos.y < AT.y + 400) who.push_back(f.pos);
        bool any = !who.empty(); for (const Fighter& f : fighters) any = any || (f.on && !f.alive && f.deadT < 12 && f.pos.y < AT.y + 400); if (any) stepMovers(dt); return; }   // (6.9.3 and while there are dead: the lift had stopped short at a duel's last shot)
    if (me.on) who.push_back(me.pos);
    cool = std::max(0.0f, cool - dt);
    if (loaded && W.gen != loadGen) { loaded = false; bool was = inside; load(); if (!loaded) inside = false; (void)was; }   // (the town built again: its solids with it)
    if (loaded && inside) { stepMovers(dt); stepLight(dt); }
    if (hillOn) return;   // (6.4 complex.h: its lifts are the way in and out)
    if (!me.on || !me.alive || me.riding || cool > 0) { inside = inside && me.on; return; }
    if (!inside) {
        if (!rearmed) { if (flatDist(me.pos, shopPortal()) > 2.4f) rearmed = true; else return; }   // (4.1 back out of the level: not straight in again, still walking; first walk away from it)
        if (!shopHas() || flatDist(me.pos, shopPortal()) > 0.9f || fabsf(me.pos.y + 1.25f - shopPortal().y) > 1.5f) return;
        if (!tried) load(); if (!loaded) { say(why.c_str(), SAY_INFO, 2.5f); cool = 3; return; }
        me.pos = start; me.yaw = footYaw = startYaw; me.vel = V3(); inside = true; entered++; cool = 1.0f;
        tone(300, 0.5f, 0.5f, 2, 1400); tone(900, 0.6f, 0.35f, 2, -500, 0.1f); say("INTO QUAKE 2", SAY_COOL, 1.5f);
    } else if (flatDist(me.pos, backPortal()) < 0.9f && fabsf(me.pos.y + 1.25f - backPortal().y) < 1.5f) {
        V3 p = shopPortal(); me.pos = V3(p.x - W.shopDoor[3] * 1.4f, W.shopDoor[1], p.z - W.shopDoor[4] * 1.4f); me.yaw = footYaw = shopYaw() + 3.14159265f; me.vel = V3(); inside = false; left++; cool = 1.0f; rearmed = false;
        tone(300, 0.5f, 0.5f, 2, 1400); say("BACK TO FOG CITY", SAY_COOL, 1.5f);
    }
}
static bool in(V3 p) { return loaded && p.y < AT.y + 400; }   // (somewhere in the level: the town's ground, water and buildings aren't there)
static bool goNow = false; static float goAt[3] = { NAN, 0, 0 };   // (--q2go, tests: straight in once you're on foot; --q2at X Z YAW: there, metres from its start, standing on its floor)
// the portals seen: only once a Quake 2 is found (no portal that goes nowhere); the shop's from 60 m, the level's in it
static int avail = -1;
static bool shopShown() { if (br::on || hillOn) return false; if (avail < 0) avail = findDir() ? 1 : 0; return avail == 1 && shopHas() && me.on && !inside && flatDist(shopPortal(), camPos) < 60; }
static bool backShown() { if (br::on || hillOn) return false; return inside && loaded; }
// 3.9.10 (the user: "i dont want to hunt for it"): a column of light over the portal shop's door, seen from anywhere on the track
static V3 beaconAt() { const float* d = W.shopDoor; return V3(d[0] - d[3] * 1.2f, d[1], d[2] - d[4] * 1.2f); }
static float beaconT = 0; static int beaconN = 0; static unsigned beaconSeed = 777u;
static float beaconR() { beaconSeed = beaconSeed * 1664525u + 1013904223u; return (beaconSeed >> 8) * (1.0f / 16777216.0f); }   // (its own dice: the race's must not change)
static void beacon(float dt) {
    if (avail < 0) avail = findDir() ? 1 : 0;
    if (br::on || hillOn || avail != 1 || !shopHas() || inside || flatDist(beaconAt(), camPos) > 900) return;   // (5.0 the battle royale: no portal to it, no beacon)
    for (beaconT += dt; beaconT > 1 / 90.0f; beaconT -= 1 / 90.0f) { beaconN++;
        spawn(beaconAt() + V3(beaconR() - 0.5f, 3 + beaconR() * 160, beaconR() - 0.5f), V3(0, 5, 0), 1.2f, 3.0f, 0, V3(3.0f, 0.7f, 3.2f), 0.9f, 1, 0); }
}
static const float PR = 0.9f;   // (their opening's radius: the free roam portal's, a seventh)
static void drawPortals(Prog& p, bool lit) {
    for (int k = 0; k < 2; k++) { if (!(k ? backShown() : shopShown())) continue; if (!portal::built) portal::build();
        V3 at = k ? backPortal() : shopPortal(); float yw = k ? startYaw : shopYaw();
        if (lit) { p.v3("uPaint", V3(0.6f, 0.2f, 0.55f)); p.f1("uChrome", 0.3f); p.f1("uBrake", 0); }
        p.m4("uModel", mul(translate(at), mul(rotY(yw), scale(PR / portal::R_IN, PR / portal::R_IN, PR / portal::R_IN)))); portal::frame.draw(); }
}
static void fx(std::vector<float>& pv, V3 R, V3 U) {
    if (shopShown()) portal::fxRing(pv, R, U, shopPortal(), shopYaw(), PR, true, 0.045f);   // (small: dimmer, or it blooms over the shopfront)
    if (backShown() && len(backPortal() - camPos) > 2.5f) portal::fxRing(pv, R, U, backPortal(), startYaw, PR, true, 0.045f);   // (not when the camera is right at it: it looked through it, all pink)
}
}   // namespace q2
static void q2step(float dt) { if (q2::goNow && me.on && !q2::inside) { q2::goNow = false; if (!q2::tried) q2::load(); if (q2::loaded) { me.pos = q2::start; me.yaw = footYaw = q2::startYaw;
        if (std::isfinite(q2::goAt[0])) { V3 p = q2::start + V3(q2::goAt[0], 0, q2::goAt[1]); p.y = W.ctFloor(p.x, p.z, q2::start.y + 1.0f); me.pos = p; me.yaw = footYaw = q2::goAt[2]; }
        me.vel = V3(); q2::inside = true; q2::entered++; q2::cool = 1; } } q2::step(dt); q2::beacon(dt); q2mon::step(dt); q2In = q2::inside; }
static void q2draw(const M4& VP, V3 cam) { q2::draw(VP, cam); q2mon::draw(VP, cam); }
static bool q2light(V3& c) { if (!q2::inside || !q2::loaded) return false; c = q2::lightNow; return true; }   // (3.9.10 in the level: its light, for you)
static void q2drawPortals(Prog& p, bool lit) { q2::drawPortals(p, lit); }
static bool q2fxOn() { return q2::shopShown() || q2::backShown(); }
static void q2fx(std::vector<float>& pv, V3 R, V3 U) { q2::fx(pv, R, U); }
#else
static void q2step(float) {}
static void q2draw(const M4&, V3) {}
static bool q2light(V3&) { return false; }
static void q2drawPortals(Prog&, bool) {}
static bool q2fxOn() { return false; }
static void q2fx(std::vector<float>&, V3, V3) {}
#endif
