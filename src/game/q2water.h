// q2water.h - 6.2 what moves a Quake 2 level's water, and what its water, slime and lava do to people (engine/q2pool.h: the
// pools, their ripples and how they are drawn)
//   - whoever goes in, wades, swims or climbs out; rockets, grenades and what a body leaves, as they go through the surface
//     (rounds and blasts tell it themselves: foot.h shootLine, explodeShell);
//   - slime and lava hurt whoever is in them, by how deep: at the feet, the waist, the head (Quake 2's three levels);
//   - bots: none steps off into deep water, slime or lava, and one that is in swims for the nearest way out. (The level's
//     walking mesh leaves those floors out too: nav.h.)
#pragma once
#ifndef FCF_GFX_XSDK
namespace q2w {
static const float LAVA_HP = 24, SLIME_HP = 7, BITE = 0.25f;   // (a second, at each of the three depths; a bite this often)
struct Who { bool in = false; float y = 0, biteT = 0, exitT = 0, inT = 0, best = 1e9f, spray = 0; int exit = -1, pool = -1; };
static Who who[NSLOT]; static int wentIn = 0, wades = 0, cameOut = 0, things = 0, bites = 0, botOut = 0, botTurned = 0, botHeld = 0, botRescued = 0; static float burnt = 0;   // (tests)
static uint32_t under(const Fighter& f) { return q2::contentsAt(f.pos + V3(0, 0.12f, 0)); }
static void through(V3 p, V3 v, float dt, float k) {   // a thing on its way through a surface this step (p: where it is now)
    q2::pool::Pool* P = q2::pool::over(p); if (!P) return; const float was = p.y - v.y * dt; if ((was > P->y) == (p.y > P->y)) return;
    if (q2::pool::push(*P, p.x, p.z, 0.25f + 0.25f * k, -0.10f * k)) { things++; q2::plume(P->ct, V3(p.x, P->y, p.z), 0.3f * k); placedSfx(gsfx::S_STEP + 6 + (things & 1), V3(p.x, P->y, p.z), 0.5f * k); }
}
static void people(float dt) {
    for (int i = 0; i < NSLOT; i++) {
        Fighter& f = fighters[i]; Who& w = who[i]; if (!f.on || !f.alive || !q2Deep(f.pos)) { w = Who(); continue; }
        q2::pool::Pool* P = q2::pool::over(f.pos); const float dy = f.pos.y - w.y; w.y = f.pos.y; const bool in = P && f.pos.y < P->y - 0.05f && f.pos.y > P->y - 1.9f, deep = P && f.pos.y <= P->y - 1.9f && q2::waterAt(f.pos); w.spray -= dt;   // (in: through its surface; deep: wholly under it)
        const float hv = sqrtf(f.vel.x * f.vel.x + f.vel.z * f.vel.z), down = std::max(-f.vel.y, dt > 0 && fabsf(dy) < 2 ? -dy / dt : 0.0f);
        if (in) {
            if (!w.in) { const float k = clampf(down / 9, 0.12f, 1.3f); q2::pool::push(*P, f.pos.x, f.pos.z, 0.55f + 0.25f * k, -0.24f * k); q2::pool::froth(*P, f.pos.x, f.pos.z, 0.7f, k); wentIn++;
                if (k > 0.2f) { q2::plume(P->ct, V3(f.pos.x, P->y, f.pos.z), k); placedSfx(gsfx::S_STEP + 6, f.pos, 0.5f + 0.6f * k); if (P->ct == q2::C_WATER) sfx(f.pos, 140, 0.3f, 0.35f * k, 1, -60); } }
            else if (hv > 0.5f) {   // moving through it: heaped up in front, drawn down behind
                const V3 d(f.vel.x / hv, 0, f.vel.z / hv); const float a = std::min(hv, 5.0f) * dt * (f.swim ? 0.055f : 0.085f); q2::pool::push(*P, f.pos.x + d.x * 0.35f, f.pos.z + d.z * 0.35f, 0.42f, a); q2::pool::push(*P, f.pos.x - d.x * 0.4f, f.pos.z - d.z * 0.4f, 0.42f, -a); wades++;
                if (w.spray <= 0) { w.spray = f.swim ? 0.5f : 0.32f; q2::pool::froth(*P, f.pos.x, f.pos.z, 0.4f, 0.12f * std::min(hv, 4.0f)); if (!f.swim && hv > 1.5f) { q2::plume(P->ct, V3(f.pos.x, P->y, f.pos.z) + d * 0.3f, 0.12f); placedSfx(gsfx::S_STEP + 6 + (i + wades) % 2, f.pos, 0.35f); } } }
            else if (fabsf(f.vel.y) > 0.4f && w.spray <= 0) { w.spray = 0.3f; q2::pool::push(*P, f.pos.x, f.pos.z, 0.5f, clampf(f.vel.y * 0.02f, -0.05f, 0.05f)); }   // (up and down in it, treading)
        } else if (w.in && !deep && P) { q2::pool::push(*P, f.pos.x, f.pos.z, 0.5f, 0.07f); cameOut++; }
        w.in = in || deep;
        // slime and lava
        const uint32_t c = under(f); if (!(c & (q2::C_LAVA | q2::C_SLIME))) { w.biteT = 0; continue; } if (f.remote) continue;   // (someone else's: their own game hurts them)
        if ((w.biteT -= dt) > 0) continue; w.biteT = BITE; const int lv = 1 + (q2::contentsAt(f.pos + V3(0, 0.85f, 0)) != 0) + (q2::contentsAt(f.pos + V3(0, 1.55f, 0)) != 0);
        const float hp = (c == q2::C_LAVA ? LAVA_HP : SLIME_HP) * lv * BITE; bites++; burnt += hp; if (P) { q2::plume(c, V3(f.pos.x, std::min(P->y, f.pos.y + 1.7f), f.pos.z), 0.2f); q2::pool::push(*P, f.pos.x, f.pos.z, 0.5f, -0.03f); }
        damageFighter(f, hp, -1, V3(0, 1, 0), true); sfx(f.pos, c == q2::C_LAVA ? 900 : 500, 0.2f, 0.3f, 2, -300); if (i == 0 && !f.bot && f.alive && fmodf(T, 1.0f) < BITE) say(c == q2::C_LAVA ? "LAVA!  GET OUT" : "SLIME!  GET OUT", SAY_WARN, 0.9f);
    }
}
static void step(float dt) {
    if (!q2::loaded) return; q2::pool::ensure(); if (q2::waters.empty()) return;
    if (g_noGL && getenv("FCF_POOLPUT")) {   // tests: "slot x z": that fighter dropped in there (metres from the level's middle) once it has been in the level 5 s
        static float t = 0; int s = 0; float x = 0, z = 0; if (t >= 0 && sscanf(getenv("FCF_POOLPUT"), "%d %f %f", &s, &x, &z) == 3 && s >= 0 && s < NSLOT && fighters[s].on && fighters[s].alive && q2Deep(fighters[s].pos) && (t += dt) > 5) { t = -1; Fighter& f = fighters[s]; f.pos = f.lastPos = q2::AT + V3(x, 0.4f, z); f.vel = V3(); f.air = true; } }
    people(dt);
    const bool watched = q2Deep(earPos()) || q2Deep(camPos); if (!q2::pool::pools.empty() && watched) {
        for (const Shell& s : shells) if (q2Deep(s.p)) through(s.p, s.v, dt, 1.0f);
        for (nade::N& n : nade::live) if (q2Deep(n.p)) { through(n.p, n.v, dt, 0.8f); if (q2::waterAt(n.p)) { n.v = n.v * expf(-3.0f * dt); n.v.y += 8 * dt; } }   // (and it sinks slowly)
        for (Gib& g : gibs) if (q2Deep(g.p)) { through(g.p, g.v, dt, g.kind == K_COG || g.kind == K_MEAT ? 0.3f : 0.7f); if (q2::waterAt(g.p)) { g.v = g.v * expf(-3.5f * dt); g.v.y += 15 * dt; g.spinX *= expf(-2 * dt); g.spinY *= expf(-2 * dt); } }
    }
    q2::pool::step(dt, q2Deep(camPos) ? camPos : earPos());
}
// ---- the bots. The way out of the pool under one: the nearest, a little nearer still if it is on the way to `goal`
static int wayOut(const q2::pool::Pool& P, V3 p, V3 goal, int not_) { int b = -1; float bd = 1e9f; for (int i = 0; i < (int)P.exits.size(); i++) { if (i == not_) continue; const float d = flatDist(P.exits[i].in, p) + 0.3f * flatDist(P.exits[i].out, goal); if (d < bd) { bd = d; b = i; } } return b; }
static bool bad(V3 p) { const float fl = W.ctFloor(p.x, p.z, p.y + 0.4f); return fl > -1e8f && q2::badFloor(V3(p.x, fl, p.z)); }
// a bot's step as it means to take it, put right (gauntlet.h think): in a pool, out of it; beside one, not into it; and no
// rounds wasted on someone too far under for them
static bool botIn(Fighter& f, FootIn& in, const Fighter& foe, float dt) {   // (true: in it 15 s and no way out found: gauntlet.h puts it at a start)
    if (!q2::loaded || q2::waters.empty() || f.id < 0 || f.id >= NSLOT) return false; Who& w = who[f.id]; const uint32_t c = under(f);
    if (in.fire && f.target >= 0) { const V3 o = f.pos + V3(0, 1.4f, 0), t = foe.pos + V3(0, foe.swim ? 1.5f : 1.1f, 0); const float L = len(t - o); if (L > 0.5f && q2::shotStop(o, (t - o) * (1 / L), L) < L - 0.3f) { q2::shotsSpent--; in.fire = false; botHeld++; } }
    if (f.swim || (c && (c != q2::C_WATER || q2::contentsAt(f.pos + V3(0, 1.2f, 0))))) {
        int k = -1; float bd = 1e9f; for (int i = 0; i < (int)q2::pool::pools.size(); i++) { const auto& P = q2::pool::pools[i]; if (P.ct != c && c) continue; const float dx = std::max({ P.x0 - f.pos.x, 0.0f, f.pos.x - P.x1 }), dz = std::max({ P.z0 - f.pos.z, 0.0f, f.pos.z - P.z1 }), d = dx * dx + dz * dz; if (d < bd && !P.exits.empty()) { bd = d; k = i; } }
        if ((w.inT += dt) > 15) { w.inT = 0; botRescued++; return true; }
        if (k < 0) return false; const auto& P = q2::pool::pools[k];
        if (w.exit < 0 || w.pool != k || w.exit >= (int)P.exits.size()) { w.exit = wayOut(P, f.pos, foe.pos, -1); w.pool = k; w.exitT = 0; w.best = 1e9f; } if (w.exit < 0) return false;
        const float d0 = flatDist(P.exits[w.exit].out, f.pos); if (d0 < w.best - 0.3f) { w.best = d0; w.exitT = 0; } else if ((w.exitT += dt) > 3) { w.exit = wayOut(P, f.pos, foe.pos, w.exit); if (w.exit < 0) return false; w.exitT = 0; w.best = 1e9f; }   // (no nearer in 3 s: another)
        const q2::pool::Exit& e = P.exits[w.exit]; const V3 go = flatDist(f.pos, e.in) > 0.5f && d0 > flatDist(e.in, e.out) ? e.in : e.out; V3 d(go.x - f.pos.x, 0, go.z - f.pos.z); const float L = len(d); if (L > 0.01f) d = d * (1 / L);
        in.mx = d.x; in.mz = d.z; in.sprint = true; in.jump = f.under || (d0 < 1.6f && fmodf(T, 0.4f) < 0.2f); in.crouch = false; in.fire = false; f.wantMove = true; return false; }
    w.inT = 0; if (w.exit >= 0) { w.exit = -1; botOut++; }
    if (f.air || f.qLadder || qClimb[f.id] != 0) return false; const V3 d(in.mx, 0, in.mz); const float L = len(d); if (L < 0.1f) return false; const V3 n = d * (1 / L);
    auto ok = [&](V3 u) { return !bad(f.pos + u * 0.7f) && !bad(f.pos + u * 1.3f); }; if (ok(n)) return false;
    if (in.jump && !bad(f.pos + n * 2.0f) && W.ctFloor(f.pos.x + n.x * 2, f.pos.z + n.z * 2, f.pos.y + 0.6f) > f.pos.y - 0.7f) return false;   // (a jump across it, with floor to land on)
    botTurned++; in.jump = false; f.strafe = -f.strafe; for (float a : { 0.6f, -0.6f, 1.1f, -1.1f, 1.6f, -1.6f, 2.2f, -2.2f, 3.14f }) { const float s = sinf(a), k = cosf(a); const V3 u(n.x * k + n.z * s, 0, -n.x * s + n.z * k); if (ok(u) && W.ctRay(f.pos + V3(0, 0.9f, 0), u, 0.9f) > 0.85f) { in.mx = u.x * L; in.mz = u.z * L; return false; } }
    in.mx = in.mz = 0; return false;
}
// ---- the test (FCF_POOLTEST; --sim): one drop in the middle of the first pool of water, on a copy of it. Its height there
// just after, once the ring has gone, and when the ring is back off the walls; the furthest wall's highest; how long till it is still; then hammered
static void json(FILE* o, bool lead = false) {   // (lead: the comma goes in front, as the battle royale's report has it)
    const char* a = lead ? "," : ""; const char* z = lead ? "" : ",";
    int cells = 0, awake = 0, exits = 0; float top = 0; for (const auto& P : q2::pool::pools) { cells += P.cells; awake += P.awake; exits += (int)P.exits.size(); for (float h : P.h) top = std::max(top, fabsf(h)); }
    fprintf(o, "%s\"q2water\":[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.4f,%.4f]%s", a, (int)q2::pool::pools.size(), cells, exits, q2::pool::steps, q2::pool::pushes, wentIn, wades, q2::shotsIn, things, q2::blastsIn, awake, q2::pool::peak, top, z);
    fprintf(o, "%s\"q2liquid\":[%d,%.1f,%d,%d,%d,%d,%d]%s", a, bites, burnt, botOut, botTurned, botHeld, q2::shotsSpent, botRescued, z);
    fprintf(o, "%s\"q2pools\":[", a); for (size_t i = 0; i < q2::pool::pools.size(); i++) { const auto& P = q2::pool::pools[i]; const V3 m(P.x0 + (P.cell[P.cells / 2] % P.nx + 0.5f) * P.c, P.y, P.z0 + (P.cell[P.cells / 2] / P.nx + 0.5f) * P.c), r = m - q2::AT; fprintf(o, "%s[%d,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f]", i ? "," : "", (int)P.ct, r.x, r.y, r.z, P.x1 - P.x0, P.z1 - P.z0, P.depth[P.cell[P.cells / 2]]); } fprintf(o, "]%s", z);   // (each: its kind, a spot in it from the level's middle, its size, how deep there)
    if (!getenv("FCF_POOLTEST")) return; const q2::pool::Pool* S = nullptr; for (const auto& P : q2::pool::pools) if (P.ct == q2::C_WATER && (!S || P.cells > S->cells)) S = &P; if (!S) return;
    q2::pool::Pool P; P.ct = S->ct; P.c = S->c; P.nx = S->nx; P.nz = S->nz; P.x0 = S->x0; P.z0 = S->z0; P.x1 = S->x1; P.z1 = S->z1; P.cells = S->cells; P.wet = S->wet; P.cell = S->cell; P.nb = S->nb; P.h.assign(S->h.size(), 0); P.v = P.foam = P.h;
    const float cx = (P.x0 + P.x1) / 2, cz = (P.z0 + P.z1) / 2, back = std::min(P.x1 - P.x0, P.z1 - P.z0) / q2::pool::SPEED; float early = 0, quiet = 0, echo = 0, wall = 0, still = -1; bool fin = true; q2::pool::push(P, cx, cz, 0.6f, -0.2f); const int edge = P.at(P.x0 + P.c * 0.5f, cz);
    for (int n = 0; n < 3600; n++) { q2::pool::tick(P); const float t = (n + 1) * q2::pool::DT, h = fabsf(q2::pool::heightAt(P, cx, cz)); if (t < 0.5f) early = std::max(early, h); else if (t > back * 0.45f && t < back * 0.7f) quiet = std::max(quiet, h); else if (t > back * 0.85f && t < back * 1.3f) echo = std::max(echo, h);
        if (edge >= 0) wall = std::max(wall, fabsf(P.h[edge])); if (!P.awake) { still = t; break; } }
    Rng r; float most = 0; for (int n = 0; n < 1200; n++) { q2::pool::push(P, r.r(P.x0, P.x1), r.r(P.z0, P.z1), r.r(0.1f, 2), r.r(-50, 50)); if (n % 100 == 7) q2::pool::push(P, cx, cz, 1, NAN); q2::pool::tick(P); for (int k : P.cell) { fin = fin && std::isfinite(P.h[k]) && std::isfinite(P.v[k]); most = std::max(most, fabsf(P.h[k])); } }
    float after = -1; for (int n = 0; n < 6000; n++) { q2::pool::tick(P); if (!P.awake) { after = n * q2::pool::DT; break; } }
    fprintf(o, "%s\"q2pool\":[%.4f,%.4f,%.4f,%.4f,%.1f,%d,%.2f,%.1f,%.2f]%s", a, early, quiet, echo, wall, still, (int)fin, most, after, back, z);
}
}   // namespace q2w
#else
namespace q2w { static void step(float) {} static void json(FILE*, bool = false) {} }
#endif
