// brplan.h - 7.0 the battle royale bots' battle plans (the user: "the AI needs to be more devicive with there battle plan. they need to
// weapon up and then plan to snipe you and other players"). Part of the one translation unit (docs/MODULES.md), in the middle of br.h.
//
// Before, a bot looted till it saw somebody, then fought. Now each has a plan and keeps to it. First ARM: guns, rounds, armour and a medkit,
// and out of any fight it need not have. Then, by what it carries, who it is and who it knows about, one of
//   SNIPE   a mark, and a roof or a rise with a clear line to where they are; settle, shoot, move, shoot again
//   HUNT    a mark, come at from the side
//   AMBUSH  lie up by a crate nobody has opened, and wait for whoever comes for it
//   FELL    the mark is in a building and it has rockets: bring the building down on them
//   HOLD    into the next circle first, and the best spot in it
// What it knows of others is what anybody could: a shot without a suppressor shows on everyone's map. You are one of fifty to it, no more
// and no less, and no more than two are ever after the same person (br_marks)
#pragma once
static int& MARKS = cv::i("bot_marks", 2, 1, 50, "how many bots may be after the same person at once");
static float& SNIPERS = cv::f("bot_snipers", 0.34f, 0, 1, "the share of those left who may be lying in wait at once");
enum { PL_ARM, PL_SNIPE, PL_HUNT, PL_AMBUSH, PL_FELL, PL_HOLD, PL_N };
static const char* PLAN_NAME[PL_N] = { "ARMING UP", "SNIPING", "HUNTING", "IN AMBUSH", "BRINGING IT DOWN", "TAKING POSITION" };
static int planN[PL_N] = {}, planKills[PL_N] = {}, planMine = 0, planRockets = 0, planGlints = 0, planRuns = 0; static float planArmT = 0; static int planArmed = 0;   // (tests: plans made, marks down by them, times you were the mark, rockets put into buildings on purpose, glints of a scope on you, bots running from a building about to fall; seconds to arm)
struct Known { V3 p; float t = -999; }; static Known known[NSLOT];   // where each was last given away by a shot
static void planReset() { for (Known& k : known) k = Known(); for (int& v : planN) v = 0; for (int& v : planKills) v = 0; planMine = planRockets = planGlints = planRuns = planArmed = 0; planArmT = 0; }
static void planStep() { for (int i = 0; i < players && i < 64; i++) if (fighters[i].alive && pingAt[i] > known[i].t && pingAt[i] <= T && T - pingAt[i] < 1) { known[i].p = fighters[i].pos; known[i].t = pingAt[i]; }
    static const char* w = getenv("FCF_WATCHPLAN"); if (!w) return; const int k = atoi(w); auto good = [&](int i) { const Brain& b = brain[i]; return i > 0 && i < players && fighters[i].alive && b.plan == k && (k != 1 && k != 3 ? true : b.nestIn) && (k != 1 && k != 2 && k != 4 ? true : b.mark >= 0); };   // (tests: watch whoever is at plan k)
    if (matchT < 60 || (shdSpectate && good(shdWatch))) return; for (int i = 1; i < players; i++) if (good(i)) { me.alive = false; me.on = false; me.deadT = 9; shdSpectate = true; shdWatch = i; footYaw = fighters[i].yaw; camInit = false; return; } }

static bool has(const Fighter& f, int g, int n) { return f.ammo[g] >= n; }
static bool goodGun(const Fighter& f) { return has(f, G_RIFLE, 25) || has(f, G_SMG, 25) || has(f, G_SHOTGUN, 6) || has(f, G_SNIPER, 4) || has(f, G_LAUNCHER, 2); }
static bool kitted(const Fighter& f) { return goodGun(f) && f.hp >= 60 && (f.armour > 20) + (f.helmet > 0) + (f.pants > 0) + (f.meds > 0) >= 1; }
static int inWait() { int n = 0; for (int i = 1; i < players; i++) n += fighters[i].alive && brain[i].campT > 0; return n; }
static bool mayWait() { int l = 0; for (int i = 0; i < players; i++) l += fighters[i].alive; return inWait() < std::max(1, (int)(l * SNIPERS)); }

// who to go for: somebody heard of within the last `age` seconds, near the distance wanted, that no more than MARKS are after already
static int pickMark(const Fighter& f, float want, float far_, float age) {
    int best = -1; float bs = 1e9f; for (int i = 0; i < players; i++) { const Fighter& o = fighters[i]; if (i == f.id || !o.alive || air(i) || ally(f.id, i) || gnt::in(i)) continue; const float a = T - known[i].t; if (a > age) continue;
        const float d = flatDist(f.pos, known[i].p); if (d > far_ || flatDist(known[i].p, zoneC) > zoneR + 5) continue; int on_ = 0; for (int j = 1; j < players; j++) on_ += j != f.id && fighters[j].alive && brain[j].mark == i; if (on_ >= MARKS) continue;
        const float s = a * 1.2f + fabsf(d - want) * 0.5f + on_ * 12 + wfx::R01((uint32_t)i, (uint32_t)f.id, (uint32_t)(T * 0.1f), 7u) * 30; if (s < bs) { bs = s; best = i; } }
    return best;
}
// a place to shoot from with a clear line to `at`: a roof first, the higher the better, or a spot on the ground with something to hide by
static bool findVantage(const Fighter& f, V3 at, V3 notBy, float near_, float far_, V3& out, float& yaw) {
    struct C { V3 p; float s; }; std::vector<C> cs; const bool next = nextR > 25; const V3 zc = next ? nextC : zoneC; const float zr = std::max(30.0f, next ? nextR - 8 : zoneR - 8); const V3 aim = at + V3(0, 1.2f, 0);
    auto put = [&](V3 p, float s) { const float d = flatDist(p, at); if (d < near_ || d > far_ || flatDist(p, zc) > zr || flatDist(p, notBy) < 15) return;
        for (int i = 1; i < players; i++) if (i != f.id && fighters[i].alive && brain[i].campT > 0 && flatDist(brain[i].nest, p) < 10) return; cs.push_back({ p, s - fabsf(d - 65) * 0.05f - flatDist(f.pos, p) * 0.05f }); };
    for (size_t t = 0; t < W.twrs.size(); t++) { const World::Tower& w = W.twrs[t]; if (w.N > 10 || w.look == World::LK_HOME || flatDist(w.O, f.pos) > 120 || flatDist(w.O, at) > far_ + 20) continue; const float in = World::towerIn(w, w.N);
        for (float q : { -0.5f, 0.5f }) for (float dp : { in + 0.85f, w.D - in - 0.85f }) { V3 p = w.O + w.a * (q * (w.A - in)) - w.n * dp; p.y = w.fy + w.N * World::TW_F; if (solidAt(p + V3(0, 1.2f, 0), false) || fabsf(W.ground(p.x, p.z, p.y + 0.5f) - p.y) > 0.3f) continue; put(p, 8.0f + w.N * 0.45f); } }
    for (float r : { 8.0f, 18.0f, 30.0f, 45.0f, 62.0f }) for (int k = 0; k < 12; k++) { const float a = k * 0.5236f + r; V3 q = f.pos + V3(sinf(a), 0, cosf(a)) * r; if (!land(q) || W.HW(q.x, q.z) < 0.3f || W.RD(q.x, q.z) < ROADW + 1) continue;
        const float g = W.ground(q.x, q.z, f.pos.y + 1.0f); if (fabsf(g - f.pos.y) > 12 || fabsf(g - W.H(q.x, q.z)) > 1.2f) continue; q.y = g; put(q, clampf((g - at.y) * 0.3f, -2, 5)); }
    for (float r : { 38.0f, 55.0f, 75.0f }) if (r > near_ && r < far_) for (int k = 0; k < 10; k++) { const float a = k * 0.6283f + r; V3 q = at + V3(sinf(a), 0, cosf(a)) * r; if (flatDist(q, f.pos) < 40 || flatDist(q, f.pos) > 130 || !land(q) || W.HW(q.x, q.z) < 0.3f || W.RD(q.x, q.z) < ROADW + 1) continue;   // (round where they are, too)
        q.y = W.ground(q.x, q.z, W.H(q.x, q.z) + 1.0f); if (fabsf(q.y - W.H(q.x, q.z)) > 1.2f) continue; put(q, clampf((q.y - at.y) * 0.3f, -2, 6)); }
    std::sort(cs.begin(), cs.end(), [](const C& a, const C& b) { return a.s != b.s ? a.s > b.s : a.p.x < b.p.x; });
    int looks = 0, ok = 0; float best = -1e9f; for (const C& c : cs) { if (++looks > 44 || ok >= 3) break; if (solidAt(c.p + V3(0, 1.0f, 0), true) || solidAt(c.p + V3(0, 0.4f, 0), true) || (!canSee(c.p + V3(0, 1.45f, 0), aim, false) && !canSee(c.p + V3(0, 1.45f, 0), aim + toward(f, at) * -7.0f, false))) continue;
        int hid = 0; for (int j = 0; j < 8; j++) { const float b = j * 0.7854f; const V3 d(sinf(b), 0, cosf(b)); if (std::min(rayWorld(c.p + V3(0, 0.7f, 0), d, 3.5f, false), W.ctRay(c.p + V3(0, 0.7f, 0), d, 3.5f)) < 3.4f) hid++; }   // (something close by, to get down behind)
        ok++; const float s = c.s + std::min(hid, 5) * 0.8f; if (s > best) { best = s; out = c.p; yaw = atan2f(at.x - c.p.x, at.z - c.p.z); } }
    return ok > 0;
}
// a crate nobody has opened, and a spot by it with a line to it, out of the way
static bool findAmbush(const Fighter& f, V3& out, float& yaw) {
    int bait = -1; float bs = 1e9f; for (size_t i = 0; i < crates.size(); i++) { const Crate& c = crates[i]; if (c.openT >= 0 || c.falling || c.high || c.room >= 0) continue; const float d = flatDist(f.pos, c.p); if (d > 110 || flatDist(c.p, nextC) > std::max(nextR - 8, 20.0f)) continue; const float s = d - (c.supply ? 70.0f : c.tier ? 30.0f : 0.0f); if (s < bs) { bs = s; bait = (int)i; } }
    if (bait < 0) return false; return findVantage(f, crates[bait].p, brain[f.id].nestWas, 9, 32, out, yaw); }
static void nestAt(Fighter& f, Brain& b, float secs) {   // off to the nest just chosen (thinkCore does the rest: there, down, wait, shoot)
    b.campT = secs; b.nestGo = 0; b.nestShots = 0; b.nestIn = false; camps++; b.nestMax = 14 + flatDist(f.pos, b.nest) / 3.0f; if (b.nest.y > f.pos.y + 5) { b.campT += 5 * (b.nest.y - f.pos.y) / World::TW_F; towerNests++; } b.campT += flatDist(f.pos, b.nest) / 4; }

static void setPlan(const Fighter& f, Brain& b, int k, int mark, float secs) { b.plan = k; b.planT = secs; b.mark = mark; b.planStage = 0; b.planN++; if (k != PL_ARM || b.planWas != PL_ARM || b.planN == 1) planN[k]++; b.planWas = k; if (mark == 0) planMine++; if (mark >= 0) b.planAt = known[mark].p; b.flank = (f.id + b.planN) & 1 ? 1.1f : -1.1f; }
// the next plan, from what it carries, who it is and who it has heard of. One bot a step (a few rays each)
static void choosePlan(Fighter& f, Brain& b, const Q3Bot& q) {
    static float at = -99; if (at == T) return; at = T;
    if (!kitted(f) || (f.hp < 55 && f.meds <= 0)) { if (b.plan != PL_ARM || b.planT <= 0) setPlan(f, b, PL_ARM, -1, goodGun(f) ? 22.0f : 60.0f); return; }
    if (!b.armedUp) { b.armedUp = true; planArmed++; planArmT += matchT; }
    const float p = q.patience; const bool sn = has(f, G_SNIPER, 4), rf = has(f, G_RIFLE, 25), cl = has(f, G_SMG, 25) || has(f, G_SHOTGUN, 6); const int far1 = pickMark(f, 75, 190, 30), near1 = pickMark(f, 30, 120, 25); const bool wait = mayWait() && !f.swim && !f.air;
    float w[PL_N] = {}; w[PL_SNIPE] = !wait ? 0.0f : sn ? 4.0f + 2 * p : rf ? 1.2f + 2.0f * p : 0.0f; if (far1 < 0) w[PL_SNIPE] *= 0.5f;
    w[PL_HUNT] = near1 < 0 ? 0.0f : 1.0f + 1.2f * (1 - p) + (cl ? 0.8f : 0.0f) + (f.armour > 40 ? 0.5f : 0.0f); w[PL_AMBUSH] = wait && (cl || rf) ? 0.3f + 1.3f * p : 0.0f; w[PL_HOLD] = !wait || b.plan == PL_HOLD ? 0.15f : 0.5f + 0.25f * std::min(phase, 4);
    const int in_ = near1 >= 0 ? near1 : far1; int tw = -1; if (has(f, G_LAUNCHER, 2) && in_ >= 0 && (tw = towerAt(known[in_].p)) >= 0) w[PL_FELL] = 5;
    if (b.planN > 2 && (f.armour < 25 || f.meds < 1)) w[PL_ARM] = 0.7f;   // (now and then the shops again, for what it still lacks)
    for (int tries = 0; tries < 3; tries++) { float sum = 0; for (float v : w) sum += v; if (sum <= 0) break; float r = grng.f() * sum; int k = 0; for (; k < PL_N - 1; k++) { if (r < w[k]) break; r -= w[k]; } w[k] = 0;
        if (k == PL_SNIPE) { const V3 at2 = far1 >= 0 ? known[far1].p : nextC; V3 g = at2; if (far1 < 0) { float bd = 150; for (const Crate& c : crates) if (c.openT < 0 && !c.falling && (c.supply || c.tier)) { const float d = flatDist(c.p, f.pos); if (d < bd && d > 25) { bd = d; g = c.p; } } g.y = W.ground(g.x, g.z, g.y + 1); }   // (nobody heard of: over the best thing lying about, where they will come)
            const bool okv = findVantage(f, g, b.nestWas, sn ? 28 : 20, sn ? 135 : 75, b.nest, b.nestYaw); if (!okv) continue; setPlan(f, b, k, far1, 90); b.planAt = g; nestAt(f, b, 20 + 30 * p); return; }
        if (k == PL_AMBUSH) { if (!findAmbush(f, b.nest, b.nestYaw)) continue; setPlan(f, b, k, -1, 70); nestAt(f, b, 22 + 26 * p); return; }
        if (k == PL_HUNT) { setPlan(f, b, k, near1, 45); return; }
        if (k == PL_FELL) { setPlan(f, b, k, in_, 40); b.planTw = tw; return; }
        if (k == PL_HOLD) { setPlan(f, b, k, -1, 60); return; }
        setPlan(f, b, PL_ARM, -1, 20); return; }
    if (b.plan == PL_ARM && b.planT <= 0) b.planT = 6;   // (nothing for it just now: a little more loot, then again)
    else if (b.plan != PL_ARM) setPlan(f, b, PL_ARM, -1, 8);
}
// each step: is the plan still good? Then the next. Returns whether it is out of fights it need not have (arming)
static bool planThink(Fighter& f, Brain& b, const Q3Bot& q, bool see, bool needMove, float dt) {
    if (!PLANS || mode != 0 || leadOf(f.id) >= 0 || stage != S_FIGHT) return false;
    b.planT -= dt; b.planCD = std::max(0.0f, b.planCD - dt);
    if (b.mark >= 0) { const Fighter& m = fighters[b.mark]; if (!m.alive) { if (m.hitBy == f.id) planKills[b.plan]++; b.mark = -1; b.planT = std::min(b.planT, 1.5f); }
        else { if (known[b.mark].t > b.planKnown) b.planKnown = known[b.mark].t; if (b.tg == b.mark && T - b.seenT < 0.5f) { known[b.mark].p = m.pos; known[b.mark].t = T; } } }
    if (b.plan == PL_SNIPE && b.mark >= 0 && b.nestIn && !see && T - b.seenT > 8 && flatDist(known[b.mark].p, b.planAt) > 28 && b.planCD <= 0) { b.planCD = 6; leaveNest(b, 0); b.nestWas = V3(1e6f, 0, 0); b.planAt = known[b.mark].p; }   // (the mark has gone somewhere else: after them)
    const bool waits = b.plan == PL_SNIPE || b.plan == PL_AMBUSH || (b.plan == PL_HOLD && b.planStage == 1); if (waits && b.campT <= 0 && !see && b.planCD <= 0) {   // out of its nest: found, or shot its few
        if (b.plan == PL_SNIPE && b.planT > 12 && kitted(f) && !needMove && mayWait()) { b.planCD = 2.5f; const bool sn = has(f, G_SNIPER, 4); if (!sn && !has(f, G_RIFLE, 25)) b.planT = 0; else if (findVantage(f, b.planAt, b.nestWas, sn ? 28 : 20, sn ? 135 : 75, b.nest, b.nestYaw)) nestAt(f, b, 18 + 26 * q.patience); else b.planT = 0; }
        else b.planT = 0; }
    if (b.plan == PL_HOLD && b.planStage == 0 && !see && flatDist(f.pos, nextC) < std::max(12.0f, nextR * 0.75f) && b.planCD <= 0) { b.planCD = 3; if (mayWait() && !f.swim && !f.air && findNest(f, b.nestWas, b.nest, b.nestYaw)) { b.planStage = 1; nestAt(f, b, 20 + 25 * q.patience); } else b.planT = 0; }
    if (b.plan == PL_FELL && (!has(f, G_LAUNCHER, 1) || b.planTw < 0)) b.planT = 0;
    if (b.plan == PL_HUNT && b.mark < 0) b.planT = std::min(b.planT, 1.5f);
    if (b.plan == PL_ARM && kitted(f) && b.planN <= 1) b.planT = 0;   // (armed at last: to it)
    if (b.planT <= 0 && !see && b.campT <= 0 && !needMove) choosePlan(f, b, q);
    return b.plan == PL_ARM && !kitted(f);
}
// where the plan takes it when nobody is in its way (false: the shops)
static bool planMove(Fighter& f, Brain& b, const Q3Bot& q, FootIn& in, V3& mv) {
    if (!PLANS || mode != 0 || leadOf(f.id) >= 0 || b.plan == PL_ARM) return false;
    if (b.plan == PL_HUNT && b.mark >= 0) { const V3 at = known[b.mark].p; const float d = flatDist(f.pos, at); if (d < 7) { b.planT = 0; return false; }   // (there, and nobody: the next plan)
        if (b.planStage == 0) { const V3 back = toward(f, at) * -1.0f; const float c = cosf(b.flank), s = sinf(b.flank), r = std::min(30.0f, d * 0.6f); const V3 side = at + V3(back.x * c + back.z * s, 0, back.z * c - back.x * s) * r; if (d < 24 || flatDist(f.pos, side) < 7 || !land(side) || flatDist(side, zoneC) > zoneR - 6 || solidAt(V3(side.x, W.H(side.x, side.z) + 1, side.z), true)) b.planStage = 1; else { mv = goTo(f, side); in.sprint = d > 30; return true; } }   // (round to its side first)
        mv = goTo(f, at); in.sprint = d > 40; in.crouch = d < 22 && q.patience > 0.45f; return true; }
    if (b.plan == PL_HOLD && b.planStage == 0) { mv = goCircle(f, nextC); in.sprint = true; return true; }
    if (b.plan == PL_FELL && b.planTw >= 0 && b.planTw < (int)W.twrs.size()) { const World::Tower& w = W.twrs[b.planTw]; const V3 mid = w.O - w.n * (w.D * 0.5f) + V3(0, w.fy - w.O.y + 2.5f, 0); const float d = flatDist(f.pos, mid), reach = std::max(w.A, w.D * 0.5f);   // the building they are in: a stand 24 m off its walls, and the rockets into it
        if (d > reach + 30 || !canSee(f.pos + V3(0, 1.45f, 0), mid + norm(V3(f.pos.x - mid.x, 0, f.pos.z - mid.z)) * (reach + 1.5f), true)) { mv = goTo(f, w.O + w.n * 22.0f); in.sprint = true; if (flatDist(f.pos, w.O + w.n * 22.0f) < 3) b.planT = 0; return true; }
        if (d < reach + 11) { mv = toward(f, mid) * -1.0f; return true; }
        if (f.gun != G_LAUNCHER) { if (f.swapT <= 0) selectGun(f, G_LAUNCHER); return true; } const float want = atan2f(mid.x - f.pos.x, mid.z - f.pos.z); f.yaw = wrapPi(f.yaw + clampf(wrapPi(want - f.yaw), -0.12f, 0.12f)); suppAt[f.id] = mid; suppT[f.id] = T + 0.3f;
        if (fabsf(wrapPi(want - f.yaw)) < 0.05f && f.cd <= 0 && f.reloadT <= 0) { in.fire = true; planRockets++; } return true; }
    return false;
}
// 7.0 out of a building that is about to come down (it is told as you are)
static bool runFromFall(Fighter& f, FootIn& in, V3& mv) {
    if (fall::doomed.empty()) return false; const int t = towerAt(f.pos); if (t < 0) return false;
    for (const fall::Doomed& d : fall::doomed) { const World::Lot& l = W.lots[d.lot]; if (flatDist(V3(l.x, 0, l.z), W.twrs[t].O) > std::max(l.hx, l.hz) + 4) continue; const World::Tower& w = W.twrs[t]; mv = goTo(f, w.O + w.n * 18.0f); in.sprint = true; if (brain[f.id].campT > 0) leaveNest(brain[f.id], 8); if (T - brain[f.id].ranAt > 5) planRuns++; brain[f.id].ranAt = T; return true; }
    return false;
}
// a scope on you, from a way off, glints before it shoots: so you know, and where from
static void glint(const Fighter& f, int tg, float td) { if (tg != (shdSpectate ? shdWatch : 0) || td < 30 || f.gun != G_SNIPER || f.aimT < 0.15f || fmodf(T + f.id * 0.31f, 0.22f) > 0.018f) return; const V3 o = f.pos + V3(0, f.crouchK > 0.5f ? 1.05f : 1.5f, 0) + toward(f, fighters[tg].pos) * 0.5f; spawn(o, V3(), 0.16f, 0.10f + td * 0.0035f, 0.5f, V3(5, 5.2f, 6), 1, 1, 0); planGlints++; }
// for whoever is watching: what this one is up to ("SNIPING DAVE")
static const char* planOf(int id) {
    static char b[96]; if (!on || !PLANS || net || mode != 0 || id <= 0 || id >= players || !fighters[id].alive || leadOf(id) >= 0 || air(id) || gnt::in(id)) return nullptr; const Brain& q = brain[id];
    if (q.plan != PL_ARM && q.mark >= 0 && q.mark < players) snprintf(b, sizeof b, q.plan == PL_FELL ? "%s ON %s" : "%s %s", PLAN_NAME[q.plan], q.mark == 0 ? "YOU" : fighters[q.mark].name); else snprintf(b, sizeof b, "%s", PLAN_NAME[q.plan]); return b; }
