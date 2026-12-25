// basewatch.h - 6.5 who guards the base under the hills (complex.h). The user: "I'm thinking of making the bunkers an area where you
// can get the sniper. I think have warden minis in there as well ... The bunkers needs an eyeball that sees you and spawns warden
// minis". Part of the one translation unit (docs/MODULES.md), before complex.h, which calls settle() when it has read its level.
//
// The rifle lies where the map's maker put a railgun (or, on a map without one, in the place farthest from the doors). The Eye
// (eyeball.h) hangs in sight of it. Mini Wardens (ordinary ones: minis.h, slots of fighters[]) stand about it, looking round, until
// one sees you, is shot, or the Eye's alarm goes; then they come by the level's own mesh (nav.h). One in three rushes you with
// its fists, the others shoot. They never leave the base, and stand still while you are out of it.
#pragma once
namespace guard {
static int& POSTED = cv::i("bunker_guards", 4, 0, 20, "mini Wardens standing guard over the rifle"); static int& MOST = cv::i("bunker_most", 7, 0, 24, "the most there at once, with those the alarm brings"); static int& ALARM = cv::i("bunker_alarm", 3, 0, 20, "how many an alarm brings"); static float& SEE_R = cv::f("bunker_sight", 24, 1, 100, "how far a guard sees you, metres"); static float& REST = cv::f("bunker_rest", 120, 1, 3600, "seconds you must be away before the dead are replaced");   // (how many stand there; the most at once; how far one sees; seconds before the dead are replaced, and only while you are out)
static std::vector<V3> spots, doorsIn; static V3 prize; static bool set = false; static float emptyT = 0, navMs = 0; static int called = 0, woken = 0, shotsN = 0; static bool cliOff = false;
static bool awake[NSLOT] = {}; static float lookT[NSLOT] = {}, lookY[NSLOT] = {}, seenT[NSLOT] = {};
static bool one(const Fighter& f) { return f.on && f.mini && q2Deep(f.pos); }
static int alive() { int n = 0; for (int i = 1; i < NSLOT; i++) if (one(fighters[i]) && fighters[i].alive) n++; return n; }
static void clear() { spots.clear(); doorsIn.clear(); set = false; emptyT = 0; for (int i = 1; i < NSLOT; i++) if (one(fighters[i])) { fighters[i] = Fighter(); fighters[i].id = i; } eyes::reset(); }
static int put(V3 p, bool up) { const int k = mini::place(p); if (k < 0) return 0; Fighter& f = fighters[k]; f.pos = f.lastPos = p; awake[k] = up; lookT[k] = 0; lookY[k] = f.yaw; f.gun = k % 3 == 0 ? G_FISTS : G_PISTOL; return 1; }
static float doorDist(V3 p) { float d = 1e9f; for (const V3& q : doorsIn) d = std::min(d, len(q - p)); return d; }
static void post() {   // the guards at their posts: the places nearest the rifle, none by a door, none on top of another, none where you are looking
    std::vector<V3> s = spots; std::sort(s.begin(), s.end(), [](V3 a, V3 b) { return len(a - prize) < len(b - prize); }); std::vector<V3> took; for (int i = 1; i < NSLOT; i++) if (one(fighters[i]) && fighters[i].alive) took.push_back(fighters[i].pos);
    for (const V3& p : s) { if (alive() >= POSTED) break; if (doorDist(p) < 11 || (me.on && q2In && len(me.pos - p) < 12)) continue; bool room = true; for (const V3& q : took) room = room && len(q - p) > 5; if (room && put(p, false)) took.push_back(p); } }
static void settle(const std::vector<V3>& doors) {
    clear(); doorsIn = doors; if (doors.empty() || cliOff) return; const double t0 = plat::nowSec(); nav::buildQ2(q2::mapGen); navMs = (float)((plat::nowSec() - t0) * 1000);
    V3 from = doors[0]; { V3 q; if (nav::nearQ2(from, q)) from = q; }
    for (const auto& e : q2::mapEnts) { const std::string c = q2::str(e, "classname"); if (c.compare(0, 11, "info_player") && c.compare(0, 7, "weapon_") && c.compare(0, 5, "ammo_") && c.compare(0, 5, "item_")) continue; float o[3] = {}; if (sscanf(q2::str(e, "origin").c_str(), "%f %f %f", &o[0], &o[1], &o[2]) != 3) continue;
        V3 p = q2::toWorld(o), q; p.y = W.ctFloor(p.x, p.z, p.y); if (!nav::nearQ2(p, q) || flatDist(p, q) > 1.5f || fabsf(p.y - q.y) > 1.5f || !nav::reachQ2(from, q)) continue; bool near = false; for (const V3& s : spots) near = near || len(s - q) < 2; if (!near) spots.push_back(q); }
    if (spots.empty()) return; bool got = false; for (const Drop& d : drops) if (d.kind == G_SNIPER && q2Deep(d.p) && fabsf(d.p.y - q2::AT.y) < 300) { prize = d.p; got = true; }
    if (!got) { prize = spots[0]; for (const V3& p : spots) if (doorDist(p) > doorDist(prize)) prize = p; Drop d = { prize, (int)G_SNIPER }; d.rar = R_EPIC; drops.push_back(d); }
    // the Eye: 2.5 m over open floor, or as high as the roof lets it, with room round it for its tentacles; where it overlooks the most of the places people go, near the rifle, and the rifle itself if it can
    V3 best; float bs = -1, bf = 0; for (const V3& at : spots) for (int k = 0; k < 7; k++) { if (len(at - prize) > 34) break; const float a = k * 2.39996f, r = k ? 1.5f + 0.7f * k : 0.0f; V3 p = at + V3(sinf(a) * r, 0.3f, cosf(a) * r), q; if (!nav::nearQ2(p, q) || flatDist(p, q) > 1.2f || doorDist(q) < 10) continue;
        const float roof = W.ctRay(q + V3(0, 0.5f, 0), V3(0, 1, 0), 9) + 0.5f; if (roof < 2.7f) continue; const float h = std::min(2.5f, roof - 1.15f); const V3 c = q + V3(0, h, 0); float clear = 6; for (int j = 0; j < 12 && clear >= 1.3f; j++) { const float b = j * 0.5236f; clear = std::min(clear, W.ctRay(c, V3(sinf(b), 0, cosf(b)), 6)); }
        if (clear < 1.3f) continue; float sc = clear - 0.25f * len(q - prize) + (canSee(c, prize + V3(0, 0.6f, 0), false) ? 8.0f : 0.0f); for (const V3& s : spots) if (len(s - c) < 26 && canSee(c, s + V3(0, 1.2f, 0), false)) sc += 1; sc += 20; if (sc > bs) { bs = sc; best = c; bf = q.y; } }
    if (bs > 0 && !br::on) eyes::post(best, bf); if (getenv("FCF_GUARDS")) fprintf(stderr, "eye %.1f %.1f %.1f score %.1f, rifle %.1f %.1f %.1f, %.0f ms\n", best.x, best.y, best.z, bs, prize.x, prize.y, prize.z, (plat::nowSec() - t0) * 1000); set = !br::on; if (set) post(); }   /* (6.6 a match has no fighter's place to spare for a guard: what is down there is yours for the finding) */
static void rouse(int k) { if (!awake[k]) { awake[k] = true; woken++; lookT[k] = 0; } }
static void step(float dt) {
    if (!set) return; const bool in = me.on && q2In; for (int i = 1; i < NSLOT; i++) if (one(fighters[i])) seenT[i] += dt; if (alive() >= POSTED) emptyT = 0; else if (!in && (emptyT += dt) > REST) { emptyT = 0; post(); }
    if (!in) for (int i = 1; i < NSLOT; i++) if (awake[i] && one(fighters[i])) awake[i] = false; }   // (you are gone: they settle down)
}   // namespace guard
namespace eyes { static int alarm(V3 from) {   // every guard after you; three more come running in from places you can't see
    using namespace guard; int n = 0; for (int i = 1; i < NSLOT; i++) if (one(fighters[i])) rouse(i); std::vector<V3> s; const V3 at = me.pos + V3(0, 1.4f, 0);
    for (const V3& p : spots) { const float d = len(p - me.pos); if (d > 9 && !canSee(at, p + V3(0, 1.2f, 0), false) && !canSee(at, p + V3(0, 0.3f, 0), false)) s.push_back(p); } std::sort(s.begin(), s.end(), [](V3 a, V3 b) { return len(a - me.pos) < len(b - me.pos); });
    for (const V3& p : s) { if (n >= ALARM || guard::alive() >= MOST) break; if (!miniNear(p + V3(0, 1, 0), 1.5f)) n += put(p, true); } called += n; (void)from; return n; } }
namespace mini { static FootIn baseThink(Fighter& f, float dt) {
    using namespace guard; FootIn in; const int k = f.id; f.target = -1; if (!me.on || !q2In || !me.alive) { f.wantMove = false; return in; }
    const V3 eye = f.pos + V3(0, 1.4f, 0), to = me.pos - f.pos; const float d = len(to), flat = flatDist(f.pos, me.pos); const bool see = d < 60 && canSee(eye, me.pos + V3(0, me.crouchK > 0.5f ? 0.8f : 1.2f, 0), false);
    if (!awake[k]) {   // at its post: it looks one way, then another; you before it and near enough, or a round in it, and it is after you, with whoever stands by
        if ((lookT[k] -= dt) <= 0) { lookT[k] = grng.r(1.8f, 4.0f); lookY[k] = f.yaw + grng.r(-2.2f, 2.2f); } f.yaw = wrapPi(f.yaw + clampf(wrapPi(lookY[k] - f.yaw), -1.6f * dt, 1.6f * dt));
        const float ahead = (to.x * sinf(f.yaw) + to.z * cosf(f.yaw)) / std::max(flat, 0.01f); if (f.hp < 70 || (see && (d < 3.5f || (d < SEE_R && ahead > 0.4f)))) { rouse(k); tone(880, 0.07f, 0.25f, 2, 200); for (int i = 1; i < NSLOT; i++) if (one(fighters[i]) && len(fighters[i].pos - f.pos) < 9) rouse(i); } f.wantMove = false; return in; }
    if (see) seenT[k] = 0; f.strafeT -= dt; if (f.strafeT <= 0) { f.strafe = -f.strafe; f.strafeT = grng.r(0.9f, 2.2f); }
    f.stuckT += dt; if (f.stuckT > 0.6f) { if (f.wantMove && flatDist(f.pos, f.lastPos) < 0.25f) { f.strafe = -f.strafe; f.sideT = 0.6f; } f.lastPos = f.pos; f.stuckT = 0; } f.sideT = std::max(0.0f, f.sideT - dt);
    const bool rush = k % 3 == 0; f.gun = rush || d < 2.0f ? G_FISTS : G_PISTOL; V3 dir = V3(to.x, 0, to.z) * (1 / std::max(flat, 0.01f)); const V3 side(dir.z, 0, -dir.x); V3 mv; f.burstT += dt;
    if (!see || (rush && flat > 3)) { V3 nd; if (nav::wayQ2(k, f.pos, me.pos, nd) && len(nd) > 0.01f) dir = nd; }   // (round the corners to you)
    if (rush) { mv = flat > 1.4f || !see ? dir : V3(); if (f.sideT > 0 || (see && d < 3 && fmodf(f.burstT, 3.0f) > 2.4f)) mv = mv + side * f.strafe; if (see && d < 4) f.target = 0; in.fire = see && d < 2.1f; in.sprint = d > 6; }
    else { mv = !see ? dir : flat > 16 ? dir : flat < 6 ? dir * -0.6f + side * (f.strafe * 0.7f) : side * f.strafe; if (f.sideT > 0) mv = side * f.strafe; in.sprint = !see && d > 14;
        if (see) { f.target = 0; in.fire = d < 2.1f || (f.aimT > 0.45f && fmodf(f.burstT + k * 0.7f, 2.6f) < 1.0f); shotsN += in.fire; } }
    in.mx = mv.x; in.mz = mv.z; f.wantMove = true; return in; }
}
namespace guard { static void json(FILE* o) { int up = 0; for (int i = 1; i < NSLOT; i++) up += one(fighters[i]) && fighters[i].alive && awake[i]; fprintf(o, "\"guards\":[%d,%d,%d,%d,%d,%.0f],\"guardPrize\":[%.1f,%.1f,%.1f],", alive(), up, called, woken, (int)spots.size(), navMs, prize.x, prize.y, prize.z); } }
