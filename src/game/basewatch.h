// basewatch.h - 6.5 who guards the base under the hills (complex.h). The user: "I'm thinking of making the bunkers an area where you
// can get the sniper. I think have warden minis in there as well ... The bunkers needs an eyeball that sees you and spawns warden
// minis". Part of the one translation unit (docs/MODULES.md), before complex.h, which calls settle() when it has read its level.
//
// The rifle lies where the map's maker put a railgun (or, on a map without one, in the place farthest from the doors). The Eye
// (eyeball.h) hangs in sight of it. Mini Wardens (ordinary ones: minis.h, slots of fighters[]) stand about it, looking round, until
// one sees or hears you, is shot, or the Eye's alarm goes; then they come by the level's own mesh (nav.h). They never leave the base,
// and stand still while you are out of it.
//
// 6.7 (the user: "What can we do with bot AI and enemy AI") a squad, after the ones in F.E.A.R. (Jeff Orkin, "Three States and a Plan", GDC 2006:
// the ideas, no code): what one sees all know, by radio, and nobody knows where you are otherwise. One keeps you down with long bursts, at where you
// were if you hide; the others go from cover to cover, nearer, and best to a side of you he is not on. Two shoot at once, no more. Stay in one
// place and a grenade comes. Out of their sight and hearing for a few seconds and they spread out to search; not found, they go back to
// their posts. They say what they do, out loud.
#pragma once
namespace guard {
static int& POSTED = cv::i("bunker_guards", 4, 0, 20, "mini Wardens standing guard over the rifle"); static int& MOST = cv::i("bunker_most", 7, 0, 24, "the most there at once, with those the alarm brings"); static int& ALARM = cv::i("bunker_alarm", 3, 0, 20, "how many an alarm brings"); static float& SEE_R = cv::f("bunker_sight", 24, 1, 100, "how far a guard sees you, metres"); static float& REST = cv::f("bunker_rest", 120, 1, 3600, "seconds you must be away before the dead are replaced");   // (how many stand there; the most at once; how far one sees; seconds before the dead are replaced, and only while you are out)
static std::vector<V3> spots, doorsIn; static V3 prize; static bool set = false; static float emptyT = 0, navMs = 0; static std::vector<uint8_t> seenSpot; static int called = 0, woken = 0, shotsN = 0; static bool cliOff = false;
static bool awake[NSLOT] = {}; static float lookT[NSLOT] = {}, lookY[NSLOT] = {}, seenT[NSLOT] = {};
static int& NADES = cv::i("bunker_grenades", 1, 0, 9, "grenades the guards may have in the air at once (0: none)"); static float& NADE_EVERY = cv::f("bunker_grenade_every", 11, 1, 300, "seconds between the guards' grenades"); static float& SEARCH_T = cv::f("bunker_search_time", 26, 1, 600, "seconds they look for you before they give up"); static int& SHOOTERS = cv::i("bunker_shooters", 2, 1, 20, "how many guards shoot at once");
enum Mode { CALM, HUNT, SEARCH }; static int mode = CALM, supp = -1, looked[NSLOT] = {}; static V3 spot, still, post_[NSLOT], goal[NSLOT]; static float spotT = -99, stillT = 0, searchT = 0, tickT = 0, nadeT = 0, suppSince = 0, sawT[NSLOT] = {}, goalT[NSLOT] = {}, peekT[NSLOT] = {}, saidT = -99, saidAt[gsfx::NS] = {}; static bool hasGoal[NSLOT] = {}, there[NSLOT] = {}; static int sayN = -1, sayWho = 0;
static int nSupp = 0, nCover = 0, nFlank = 0, nNade = 0, nSearch = 0, nCalm = 0, nSaid = 0, nHeard = 0; static float suppSecs = 0;   // tests
static bool one(const Fighter& f) { return f.on && f.mini && q2Deep(f.pos); }
static int alive() { int n = 0; for (int i = 1; i < NSLOT; i++) if (one(fighters[i]) && fighters[i].alive) n++; return n; }
static void forget() { mode = CALM; supp = -1; spotT = -99; stillT = 0; nadeT = 4; for (int i = 0; i < NSLOT; i++) { hasGoal[i] = there[i] = false; sawT[i] = -99; peekT[i] = 0; suppT[i] = 0; } }
static void clear() { forget(); spots.clear(); doorsIn.clear(); set = false; emptyT = 0; for (int i = 1; i < NSLOT; i++) if (one(fighters[i])) { fighters[i] = Fighter(); fighters[i].id = i; } eyes::reset(); }
static int put(V3 p, bool up) { const int k = mini::place(p); if (k < 0) return 0; Fighter& f = fighters[k]; f.pos = f.lastPos = p; awake[k] = up; lookT[k] = 0; lookY[k] = f.yaw; f.gun = G_CHAIN; post_[k] = p; hasGoal[k] = there[k] = false; sawT[k] = -99; return 1; }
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
static void rouse(int k) { if (!awake[k]) { awake[k] = true; woken++; lookT[k] = 0; hasGoal[k] = false; } }
static void bark(int k, int line, float every = 6) {   // one says it, if nobody has just spoken
    if (saidT > T) saidT = -99; if (k < 0 || T - saidT < 1.3f || (saidAt[line] > 0 && T - saidAt[line] < every && T >= saidAt[line])) return; saidT = saidAt[line] = T; sayN = line; sayWho = k; nSaid++; placedSfx(line, fighters[k].pos + V3(0, 1.6f, 0), 1.7f); }
static bool up(int i) { return one(fighters[i]) && fighters[i].alive && awake[i]; }
static void sighted(int k, V3 at) {   // (k sees you: everybody knows)
    if (mode == CALM) bark(k, gsfx::V_CONTACT); else if (mode == SEARCH) bark(k, gsfx::V_FOUND); mode = HUNT; spot = at; spotT = sawT[k] = T; }
static bool hides(V3 q) { return !canSee(me.pos + V3(0, 1.45f, 0), q + V3(0, 0.9f, 0), false); }
static bool pickCover(int k) {   // out of your sight, nearer you than it is, off to a side of you the one shooting is not on; and a step from somewhere it can shoot from
    const Fighter& f = fighters[k]; const float dn = flatDist(f.pos, spot); struct C { V3 p; float s; bool side; }; std::vector<C> cs; const V3 sv = supp >= 0 && supp != k ? fighters[supp].pos - spot : V3();
    auto add = [&](V3 p) { V3 q; if (!nav::nearQ2(p, q) || flatDist(p, q) > 1.6f || fabsf(q.y - p.y) > 4) return; const float d = flatDist(q, spot); if (d < 4.5f || d > std::max(dn + 2, 12.0f) || flatDist(q, f.pos) < 1.5f) return; for (int i = 1; i < NSLOT; i++) if (i != k && up(i) && (flatDist(fighters[i].pos, q) < 2.5f || (hasGoal[i] && flatDist(goal[i], q) < 3.5f))) return;
        float a = 0; if (len(sv) > 0.1f) a = fabsf(wrapPi(atan2f(q.x - spot.x, q.z - spot.z) - atan2f(sv.x, sv.z))); float s = -0.30f * flatDist(q, f.pos) - 0.35f * fabsf(d - 9) + 5 * std::min(a, 2.0f); if (hides(q)) s += 9; const V3 t = norm(V3(spot.x - q.x, 0, spot.z - q.z)), sd(t.z, 0, -t.x);
        for (float e : { -1.5f, 1.5f }) if (canSee(q + sd * e + V3(0, 1.4f, 0), spot + V3(0, 1.2f, 0), false)) { s += 3; break; } cs.push_back({ q, s, a > 0.9f }); };
    for (float r : { 6.5f, 10.0f, 14.0f }) for (int j = 0; j < 9; j++) { const float a = j * 0.6981f + r + k; add(spot + V3(sinf(a), 0, cosf(a)) * r); } for (const V3& p : spots) if (flatDist(p, spot) < 18) add(p);
    std::sort(cs.begin(), cs.end(), [](const C& a, const C& b) { return a.s > b.s; }); for (size_t n = 0; n < cs.size() && n < 5; n++) if (nav::reachQ2(f.pos, cs[n].p)) { goal[k] = cs[n].p; hasGoal[k] = true; there[k] = false; goalT[k] = T; nCover++; if (cs[n].side) { nFlank++; bark(k, gsfx::V_FLANK, 9); } else bark(k, gsfx::V_MOVE, 7); return true; } return false; }
static bool spotLooked = false;
static bool nextLook(int k) {   // searching: the place nearest where you were that nobody has looked at yet
    if (!spotLooked && nav::reachQ2(fighters[k].pos, spot)) { spotLooked = true; goal[k] = spot; hasGoal[k] = true; there[k] = false; goalT[k] = T; return true; }   // (the place itself, first)
    float bd = 1e9f; int b = -1; for (size_t n = 0; n < spots.size(); n++) { if (seenSpot.size() > n && seenSpot[n]) continue; bool taken = false; for (int i = 1; i < NSLOT; i++) if (i != k && up(i) && hasGoal[i] && flatDist(goal[i], spots[n]) < 4) taken = true; const float d = len(spots[n] - spot) + 0.5f * len(spots[n] - fighters[k].pos); if (!taken && d < bd && nav::reachQ2(fighters[k].pos, spots[n])) { bd = d; b = (int)n; } }
    if (b < 0) return false; seenSpot[b] = 1; goal[k] = spots[b]; hasGoal[k] = true; there[k] = false; goalT[k] = T; return true; }
static void throwOne() {   // you have been in one place too long: one near enough, with a clear throw and nobody of theirs by you
    if (NADES <= 0 || nadeT > 0 || T - spotT > 5 || stillT < 3.5f) return; int air = 0; for (const nade::N& n : nade::live) air += n.by != 0; if (air >= NADES) return; for (int i = 1; i < NSLOT; i++) if (one(fighters[i]) && fighters[i].alive && len(fighters[i].pos - spot) < 6) return;
    for (int i = 1; i < NSLOT; i++) if (up(i) && i != supp) { Fighter& f = fighters[i]; const float d = flatDist(f.pos, spot); if (d < 8 || d > 24) continue; V3 v; const V3 to = spot + norm(V3(f.pos.x - spot.x, 0, f.pos.z - spot.z)) * 0.8f; if (!nade::lob(f.pos + V3(0, 1.5f, 0), to + V3(0, 0.15f, 0), v)) continue;
        f.yaw = atan2f(to.x - f.pos.x, to.z - f.pos.z); saidT = -99; bark(i, gsfx::V_NADE, 0); nade::lobFrom(f, v); nadeT = NADE_EVERY; nNade++; return; } nadeT = 1; }
static void squad(float dt) {
    nadeT = std::max(0.0f, nadeT - dt); if (len(me.pos - still) > 3) { still = me.pos; stillT = 0; } else stillT += dt; if (supp >= 0) suppSecs += dt;
    static bool was[NSLOT] = {}; for (int i = 1; i < NSLOT; i++) { const bool a = one(fighters[i]) && fighters[i].alive; if (was[i] && !a) { for (int j = 1; j < NSLOT; j++) if (up(j) && len(fighters[j].pos - fighters[i].pos) < 25) { bark(j, gsfx::V_DOWN, 4); break; } } was[i] = a; }
    if ((tickT -= dt) > 0) return; tickT = 0.25f; int n = 0, any = -1; for (int i = 1; i < NSLOT; i++) if (up(i)) { n++; any = i; }
    for (int i = 1; i < NSLOT; i++) if (one(fighters[i]) && fighters[i].alive) { sense::Noise q; if (!sense::hear(i, fighters[i].pos, q, [](int, int w) { return w != 0; })) continue; if (mode == HUNT && T - spotT < 1) continue;   // yours: it comes to look, with whoever stands by it
            nHeard++; const float err = std::min(3.0f, len(q.p - fighters[i].pos) * 0.1f); V3 at = q.p + V3(grng.r(-err, err), 0, grng.r(-err, err)), g; if (!nav::nearQ2(at, g)) g = q.p; if (mode == CALM) { bark(i, gsfx::V_HEARD); mode = HUNT; } spot = g; spotT = std::max(spotT, T - 3.5f); if (mode == SEARCH) spotLooked = false; rouse(i); if (q.shot) for (int j = 1; j < NSLOT; j++) if (one(fighters[j]) && len(fighters[j].pos - fighters[i].pos) < 14) rouse(j); }
    if (!n) { mode = CALM; supp = -1; return; }
    if (mode == CALM) { mode = HUNT; spot = me.pos; spotT = T; }   // (roused by a round in it, or the Eye)
    if (mode == HUNT && T - spotT > 7) { mode = SEARCH; spotLooked = false; searchT = SEARCH_T; supp = -1; nSearch++; seenSpot.assign(spots.size(), 0); for (bool& h : hasGoal) h = false; bark(any, gsfx::V_LOST); }
    if (mode == SEARCH) { if ((searchT -= 0.25f) <= 0) { mode = CALM; nCalm++; bark(any, gsfx::V_CLEAR); for (int i = 1; i < NSLOT; i++) if (up(i)) { awake[i] = false; hasGoal[i] = false; } return; } for (int i = 1; i < NSLOT; i++) if (up(i) && (!hasGoal[i] || (there[i] && T - goalT[i] > 2.2f) || (!there[i] && T - goalT[i] > 12))) if (!nextLook(i)) { hasGoal[i] = false; } return; }
    // who keeps you down: whoever has seen you just now, longest at it six seconds; then another
    if (supp >= 0 && (!up(supp) || T - sawT[supp] > 3.0f || T - suppSince > 6.5f)) supp = -1;
    if (supp < 0) { float bs = -1; for (int i = 1; i < NSLOT; i++) if (up(i) && T - sawT[i] < 0.6f) { const float s = flatDist(fighters[i].pos, spot) + (peekT[i] > 0 ? 4.0f : 0.0f); if (s > bs) { bs = s; supp = i; } } if (supp >= 0) { suppSince = T; nSupp++; hasGoal[supp] = false; if (n > 1) bark(supp, gsfx::V_COVER, 8); } }
    int planned = 0; for (int i = 1; i < NSLOT; i++) if (up(i) && i != supp) { if (hasGoal[i] && there[i] && T - goalT[i] > 1.3f && peekT[i] <= 0) { peekT[i] = grng.r(1.6f, 2.6f); hasGoal[i] = false; continue; }   // (its breath got, out it comes)
            if (peekT[i] > 0) { peekT[i] -= 0.25f; continue; } if ((!hasGoal[i] || (!there[i] && T - goalT[i] > 7)) && planned < 2) { planned++; if (!pickCover(i)) peekT[i] = 1.5f; } }
    throwOne(); }
static int shooting(int k) { int n = 0; for (int i = 1; i < NSLOT; i++) n += i != k && up(i) && fighters[i].target == 0 && fighters[i].sinceShot < 0.8f; return n; }
static void step(float dt) {
    if (!set) return; const bool in = me.on && q2In; for (int i = 1; i < NSLOT; i++) if (one(fighters[i])) seenT[i] += dt; if (alive() >= POSTED) emptyT = 0; else if (!in && (emptyT += dt) > REST) { emptyT = 0; post(); }
    if (!in) { if (mode != CALM || supp >= 0) forget(); for (int i = 1; i < NSLOT; i++) if (awake[i] && one(fighters[i])) { awake[i] = false; } } else if (me.alive) squad(dt); }   // (you are gone: they settle down)
static void hud() {   // what was just said, under the middle of the screen
    static const char* W[] = { "WHAT WAS THAT?", "CONTACT!", "COVERING FIRE!", "MOVING UP!", "FLANKING!", "GRENADE OUT!", "LOST HIM. SPREAD OUT.", "THERE HE IS!", "UNIT DOWN!", "ALL CLEAR.", "CLOSING IN!" }; if (sayN < gsfx::V_HEARD || T - saidT > 1.8f || T < saidT || len(fighters[sayWho].pos - me.pos) > 45) return;
    char b[64]; snprintf(b, sizeof b, "WARDEN: %s", W[sayN - gsfx::V_HEARD]); ui.text(ui.W / 2, ui.H - 150, 1.8f, V3(1.0f, 0.55f, 0.35f), b, 1); }
}   // namespace guard
namespace eyes { static int alarm(V3 from) {   // every guard after you; three more come running in from places you can't see
    using namespace guard; int n = 0; for (int i = 1; i < NSLOT; i++) if (one(fighters[i])) rouse(i); if (n == 0) { spot = me.pos; spotT = T; mode = HUNT; } std::vector<V3> s; const V3 at = me.pos + V3(0, 1.4f, 0);
    for (const V3& p : spots) { const float d = len(p - me.pos); if (d > 9 && !canSee(at, p + V3(0, 1.2f, 0), false) && !canSee(at, p + V3(0, 0.3f, 0), false)) s.push_back(p); } std::sort(s.begin(), s.end(), [](V3 a, V3 b) { return len(a - me.pos) < len(b - me.pos); });
    for (const V3& p : s) { if (n >= ALARM || guard::alive() >= MOST) break; if (!miniNear(p + V3(0, 1, 0), 1.5f)) n += put(p, true); } called += n; (void)from; return n; } }
namespace mini { static FootIn baseThink(Fighter& f, float dt) {
    using namespace guard; FootIn in; const int k = f.id; f.target = -1; if (!me.on || !q2In || !me.alive) { f.wantMove = false; return in; }
    const V3 eye = f.pos + V3(0, 1.4f, 0), to = me.pos - f.pos; const float d = len(to), flat = flatDist(f.pos, me.pos); const bool line = d < 60 && canSee(eye, me.pos + V3(0, me.crouchK > 0.5f ? 0.8f : 1.2f, 0), false);
    auto go = [&](V3 p, V3& dir) { V3 nd; dir = norm(V3(p.x - f.pos.x, 0, p.z - f.pos.z) + V3(0.0001f, 0, 0)); if (nav::wayQ2(k, f.pos, p, nd) && len(nd) > 0.01f) dir = nd; };
    auto face = [&](float y, float rate) { f.yaw = wrapPi(f.yaw + clampf(wrapPi(y - f.yaw), -rate * dt, rate * dt)); };
    f.stuckT += dt; if (f.stuckT > 0.6f) { if (f.wantMove && flatDist(f.pos, f.lastPos) < 0.25f) { f.strafe = -f.strafe; f.sideT = 0.6f; } f.lastPos = f.pos; f.stuckT = 0; } f.sideT = std::max(0.0f, f.sideT - dt);
    if (!awake[k]) {   // at its post: it looks one way, then another; you before it and near enough, or a round in it, and it is after you, with whoever stands by
        if (f.hp < 70 || (line && (d < 3.5f || (d < SEE_R && sense::sees(f.pos, f.yaw, me.pos, SEE_R))))) { rouse(k); tone(880, 0.07f, 0.25f, 2, 200); for (int i = 1; i < NSLOT; i++) if (one(fighters[i]) && len(fighters[i].pos - f.pos) < 9) rouse(i); f.hp = std::min(f.hp, 69.0f); if (line) sighted(k, me.pos); f.wantMove = false; return in; }
        if (len(f.pos - post_[k]) > 1.6f) { V3 dir; go(post_[k], dir); if (f.sideT > 0) dir = V3(dir.z, 0, -dir.x) * f.strafe; in.mx = dir.x * 0.5f; in.mz = dir.z * 0.5f; f.wantMove = true; return in; }   // (6.7 back to it, at a walk)
        if ((lookT[k] -= dt) <= 0) { lookT[k] = grng.r(1.8f, 4.0f); lookY[k] = f.yaw + grng.r(-2.2f, 2.2f); } face(lookY[k], 1.6f); f.wantMove = false; return in; }
    const bool see = line && (T - sawT[k] < 1.5f || sense::sees(f.pos, f.yaw, me.pos, 60)); if (see) { sighted(k, me.pos); seenT[k] = 0; } f.strafeT -= dt; if (f.strafeT <= 0) { f.strafe = -f.strafe; f.strafeT = grng.r(0.9f, 2.2f); }
    f.burstT += dt; f.gun = d < 2.0f && see ? G_FISTS : G_CHAIN; const V3 at = see ? me.pos : spot; V3 dir; const V3 fw = norm(V3(at.x - f.pos.x, 0, at.z - f.pos.z) + V3(0.0001f, 0, 0)), side(fw.z, 0, -fw.x); V3 mv; const float far_ = flatDist(f.pos, at);
    if (mode == SEARCH && !see) {   // room by room
        if (hasGoal[k]) { const float gd = len(goal[k] - f.pos); if (gd < 1.8f && !there[k]) { there[k] = true; goalT[k] = T; lookY[k] = f.yaw; } if (!there[k]) { go(goal[k], dir); mv = dir; } else face(lookY[k] + 1.9f * sinf((T - goalT[k]) * 2.6f), 3.5f); } }
    else if (see && flat < 2.6f) { mv = flat > 1.4f ? fw : side * f.strafe; f.target = 0; in.fire = d < 2.1f; }   // (within reach: its fists)
    else if (k == supp || (peekT[k] > 0 && see)) {   // standing its ground, shooting: at you, or at where you went
        const bool main = k == supp; if (see) { f.target = 0; suppAt[k] = me.pos + V3(0, 1.1f, 0); } else if (main && T - spotT < 3) { suppAt[k] = spot + V3(0, 1.1f, 0); suppT[k] = T + 0.2f; face(atan2f(fw.x, fw.z), 9); }
        if (far_ > 22 && see) mv = fw; else if (far_ < 6) mv = fw * -0.7f; else mv = side * (f.strafe * (main ? 0.35f : 0.8f)); if (f.sideT > 0) mv = side * f.strafe;
        const bool turn = shooting(k) < SHOOTERS; in.fire = turn && (see ? f.aimT > 0.45f : main && suppT[k] > T) && fmodf(f.burstT + k * 0.7f, main ? 2.8f : 2.6f) < (main ? (see ? 0.95f : 1.3f) : 0.75f); shotsN += in.fire; }
    else if (peekT[k] > 0) { go(spot, dir); mv = far_ > 2 ? dir : V3(); }   // out from cover, to where it can see
    else if (hasGoal[k]) { const float gd = len(goal[k] - f.pos); if (gd < 1.1f) { if (!there[k]) { there[k] = true; goalT[k] = T; } in.crouch = true; face(atan2f(fw.x, fw.z), 8); } else { go(goal[k], dir); mv = dir; in.sprint = gd > 4; } }   // to its cover, and down in it
    else { go(spot, dir); mv = far_ > 7 ? dir : see ? side * f.strafe : V3(); if (see) f.target = 0; else face(atan2f(fw.x, fw.z), 5); }
    if (f.sideT > 0 && len(mv) > 0.1f) mv = mv * 0.4f + V3(mv.z, 0, -mv.x) * f.strafe;
    in.mx = mv.x; in.mz = mv.z; f.wantMove = len(mv) > 0.1f; return in; }
}
namespace guard { static void json(FILE* o) { debrisJson(o); int up = 0; for (int i = 1; i < NSLOT; i++) up += one(fighters[i]) && fighters[i].alive && awake[i]; fprintf(o, "\"squad\":[%d,%d,%d,%d,%d,%d,%d,%d,%d,%.1f],", mode, nSupp, nCover, nFlank, nNade, nSearch, nCalm, nSaid, nHeard, suppSecs); fprintf(o, "\"guards\":[%d,%d,%d,%d,%d,%.0f],\"guardPrize\":[%.1f,%.1f,%.1f],", alive(), up, called, woken, (int)spots.size(), navMs, prize.x, prize.y, prize.z); } }
