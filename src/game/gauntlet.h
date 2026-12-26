// gauntlet.h - 5.0 THE GAUNTLET (the user: "If you are downed once, you go to a quake 2 level gauntlet ... the player
// will wait for a second player to be downed and then they get a countdown. 2 random weapons placed in the level and the
// winner gets redeployed on a parachute"; "eliminated players can watch gauntlets").
// Included by game.cpp after q2mon.h. The battle royale only (br.h, mode 0), offline (online: the server's, later).
//
// The first time anyone (you or a bot) is downed in a match, they are not out: they wake in the gauntlet, a 1v1 Quake 2
// map (q2level.h loads it far under the island; solid through the triangle collider) with nothing but their fists. The
// first one there waits. When a second is downed the duel starts: both are put at the two spawn points furthest apart,
// a countdown of three, and two random guns (with rounds) lie at two of the map's item spots. The winner is dropped back
// over the island on a canopy, inside the safe zone, with what they took; the loser is out for good. Downed a second
// time, out. Nobody comes to fight the one waiting before the island is down to one: they are out too. A duel that runs
// past DUEL_MAX goes to whoever has more health. Out of the match, you watch the gauntlet's duel when there is one.
//
// The maps: every .bsp in a "gauntlet" folder beside the game (or where it is run from), Quake 2's (IBSP 38) with at
// least two info_player_deathmatch. Their textures come from your Quake 2 if the game knows where it is (--q2 DIR or
// FCF_Q2); without one, a stand-in for each made from its name. A match picks one map at random.
#pragma once
#ifndef FCF_GFX_XSDK
namespace gnt {
static std::vector<std::string> maps; static bool looked = false, ready = false; static int mapNo = -1;
static int rescues = 0;   // (5.0.5 tests: fighters put back after falling out of the map)
static std::vector<V3> spawns, spots;   // the map's deathmatch starts; where its items lay (the guns go on two of these)
static bool used[NSLOT] = {}; static std::vector<int> wq; static int duel[2] = { -1, -1 }; static float countT = 0, duelT = 0;   // (5.0.2 wq: the queue, first come first in; the next two go in when a duel is over)
static int turns = 0, maxQ = 0; static bool qWatch = false;   // (tests: duels started from the queue; its longest. qWatch: you, queued, watching the duel on)
static int kerbHops = 0, givenUp = 0, gapJumps = 0, escapes = 0;   // (givenUp, 5.8.3 tests: goals bots gave up as out of reach)
   // (5.8.3 tests: kerbs jumped by bots)
static int duels = 0, redeploys = 0, outs = 0, pathed = 0, straight = 0, unreachable = 0;   // (tests; pathed / straight: bot steps the way was found on the mesh / not)
static uint8_t lastG[net::BR_MAX] = {}; static int laidDuel = 0;   // (online: each place's gauntlet as the server said last; the duels whose guns are laid)
static const float COUNT = 3; static float& DUEL_MAX = cv::f("gauntlet_most", 90, 10, 900, "seconds a duel can last"); static float& SUDDEN = cv::f("gauntlet_sudden", 45, 5, 900, "seconds before sudden death"); static bool sudden = false;   // (5.0 no one hurt by SUDDEN: both set down face to face, pistols; at DUEL_MAX the one with less health is out, level: both)
static int cliNow = 0, cliMap = -1; static void setCli(int n) { cliNow = n; } static void setMap(int n) { cliMap = n; }   // (--gauntletmap N: that map, of them sorted by name)   // (--gauntlet N, tests and shots: you straight in at the start; 2: a bot too, a duel)
static bool closed = false; static int closedAtPhase = -1, refused = 0;   // 5.8.1 (the user: "gauntlet has to close on second to last phase"): shut when the zone's second-to-last phase begins (refused: downed after, out as usual)
static bool queued(int i) { return std::find(wq.begin(), wq.end(), i) != wq.end(); }
static bool in(int i) { return ready && i >= 0 && i < NSLOT && (queued(i) || i == duel[0] || i == duel[1]); }
static bool live() { return duel[0] >= 0 && duel[1] >= 0; }
static int waiting() { return wq.empty() ? -1 : wq[0]; }
static const float GY = -2000; static bool here(V3 p) { return p.y < -1500 && p.y > -2450; }   // (6.6 the gauntlet's own depth: the bunkers' levels are under it)
static bool parked(const Fighter& f) { return f.pos.y < GY - 100 && f.pos.y > -2450; }
static V3 parkAt(int i) { return V3(0, GY, 0) + V3((i % 5) * 4.0f, -300, (i / 5) * 4.0f); }   // (queued while a duel is on: kept out of it, out of sight under the map)
static int nBuiltIn = 0;   // (maps: those built in first, then yours)
static std::string baseName(const std::string& m) { size_t s = m.find_last_of("/\\"); return s == std::string::npos ? m : m.substr(s + 1); }
static std::string lower(std::string n) { for (auto& c : n) c = (char)tolower((unsigned char)c); return n; }
// 6.0 (the user: "there are embedded gauntlets and loose gauntlets. i need the menu to list all"): every map there is. Before,
// only the first gauntlet folder with anything in it was read, and a loose map with a built-in one's name (amap3.bsp with
// your own textures) could not be told from it, so the menu's row stuck there and never came to the ones after
static void findMaps() {
    if (looked) return; looked = true; maps.clear();
    std::vector<std::string> homes = { "" }; if (char* b = SDL_GetBasePath()) { homes.push_back(b); SDL_free(b); }
    { std::string h = savePath(); size_t s = h.find_last_of("/\\"); if (s != std::string::npos) {   // (and gauntlet beside your tracks: the one place a phone has)
        homes.push_back(h.substr(0, s + 1) + (h.find("/.fogcityfury.sav") != std::string::npos ? ".fogcityfury/" : h.find("\\fogcityfury.sav") != std::string::npos ? "fogcityfury\\" : "")); } }
    auto same = [](const std::vector<uint8_t>& b, const uint8_t* d, size_t n) { return b.size() == n && !memcmp(b.data(), d, n); };
    for (const auto& h : homes) for (const char* sub : { "gauntlet", "Gauntlet", "maps", "" }) {   // ("": beside the game itself, a duel map only: a Quake 2 level left there is not one)
        if (!*sub && &h == &homes.back() && homes.size() > 1) continue;
        const std::string d = h + sub; DIR* dp = opendir(d.empty() ? "." : d.c_str()); if (!dp) continue; std::vector<std::string> here;
        while (dirent* e = readdir(dp)) { std::string n = e->d_name; if (n.size() > 4 && lower(n.substr(n.size() - 4)) == ".bsp") here.push_back(n); }
        closedir(dp);
        for (const auto& n : here) { bool had = false; for (const auto& m : maps) had = had || lower(baseName(m)) == lower(n); if (had) continue;   // (the same folder by another road)
            const std::string f = *sub ? d + "/" + n : h + n; std::vector<uint8_t> b; if (!q2::readAll(f, b)) { maps.push_back(f); continue; }   // (it says why when it is picked)
            if (same(b, GRIND_BSP, GRIND_BSP_LEN) || same(b, AMAP3_BSP, AMAP3_BSP_LEN) || same(b, SPIRIT2DM1_BSP, SPIRIT2DM1_BSP_LEN)) continue;   // 5.7.2 a copy of one built in, under any name, is the same map
            if (!*sub) { const std::string t((const char*)b.data(), b.size()); const char* k = "info_player_deathmatch"; size_t a = t.find(k); if (a == std::string::npos || t.find(k, a + 1) == std::string::npos) continue; }
            maps.push_back(f); } }
    std::sort(maps.begin(), maps.end(), [](const std::string& a, const std::string& b) { const std::string x = lower(baseName(a)), y = lower(baseName(b)); return x != y ? x < y : a < b; });
    maps.insert(maps.begin(), q2::BUILTIN_SPIRIT); maps.insert(maps.begin(), q2::BUILTIN_AMAP3); maps.insert(maps.begin(), q2::BUILTIN_GRIND); nBuiltIn = 3;   // (5.7.2 Grind first, 5.8.4 amap3 second)
}
// 5.8.7 (the user: "i want to set the gauntlet map") the battle royale's menu picks one, or leaves it to chance. Kept in the
// settings by its file's name; a built-in one with "(built in) " before it (6.0; a plain name from 5.8.7 that no loose map has is the built-in one)
static int chosen() {
    findMaps(); if (optGauntlet.empty()) return -1;   // (-1: random)
    for (int i = 0; i < (int)maps.size(); i++) if (baseName(maps[i]) == optGauntlet) return i;
    for (int i = 0; i < nBuiltIn && i < (int)maps.size(); i++) if (maps[i] == "(built in) " + optGauntlet) return i;
    return -1;
}
static bool builtIn(int i) { return i >= 0 && i < nBuiltIn; }
static std::string nameAt(int i) { if (i < 0 || i >= (int)maps.size()) return "RANDOM"; std::string n = baseName(maps[i]); if (builtIn(i)) n = n.substr(11); n = n.substr(0, n.size() - 4); for (auto& c : n) c = (char)toupper((unsigned char)c); return n; }
static std::string chosenName() { const int c = chosen(); std::string n = nameAt(c); if (c >= 0) for (int i = 0; i < (int)maps.size(); i++) if (i != c && nameAt(i) == n) return n + (builtIn(c) ? " (BUILT IN)" : " (YOURS)"); return n; }   // (two of one name: which)
static void setMapTo(int i) { findMaps(); optGauntlet = i >= 0 && i < (int)maps.size() ? baseName(maps[i]) : ""; }
static void chooseMap(int d) { findMaps(); const int n = (int)maps.size() + 1; setMapTo((chosen() + 1 + d + n) % n - 1); }
// 6.0 the whole list (titlePage 2): random, then every map, one a line, a screenful at a time
static const int LISTROWS = 12; static int listAt = 0;   // (0: random; then maps[listAt - 1])
static void openList() { looked = false; listAt = chosen() + 1; }
static void drawList(float Wd) {
    findMaps(); const int n = (int)maps.size() + 1; listAt = std::max(0, std::min(n - 1, listAt)); const V3 white(1, 1, 1), yel(1, 0.82f, 0.15f), dim(0.62f, 0.64f, 0.7f); const float w = std::min(820.0f, Wd - 40), x = Wd / 2 - w / 2;
    ui.rect(x, 84, w, 590, V3(0.03f, 0.04f, 0.07f), 0.94f); ui.text(Wd / 2, 100, 4.4f, yel, "GAUNTLET MAP", 1); char b[96]; snprintf(b, sizeof b, "%d BUILT IN, %d IN YOUR FOLDERS", nBuiltIn, n - 1 - nBuiltIn); ui.text(Wd / 2, 142, 2.0f, dim, b, 1);
    const int top = std::max(0, std::min(n - LISTROWS, listAt - LISTROWS / 2)), cur = chosen() + 1;
    for (int r = top; r < n && r < top + LISTROWS; r++) { const bool on = r == listAt; const float y = 176 + (r - top) * 37; ui.rect(x + 16, y - 4, w - 32, 33, on ? V3(0.10f, 0.32f, 0.55f) : V3(0.06f, 0.07f, 0.11f), 0.95f);
        std::string nm = nameAt(r - 1); if (nm.size() > 30) nm = nm.substr(0, 28) + "..."; ui.text(x + 34, y + 3, 2.5f, r == cur ? yel : on ? white : V3(0.8f, 0.82f, 0.86f), nm.c_str());
        ui.text(x + w - 230, y + 5, 2.0f, on ? white : dim, r == 0 ? "ANY OF THEM" : builtIn(r - 1) ? "BUILT IN" : "YOURS"); if (r == cur) ui.text(x + w - 80, y + 5, 2.0f, yel, "SET"); }
    if (top > 0) ui.text(x + w - 40, 142, 2.0f, white, "MORE", 1); if (top + LISTROWS < n) { snprintf(b, sizeof b, "%d MORE BELOW", n - top - LISTROWS); ui.text(Wd / 2, 622, 2.0f, white, b, 1); }
    if (!touchOn) ui.text(Wd / 2, 646, 2.3f, V3(0.75f, 0.8f, 0.9f), P("UP / DOWN: CHOOSE     ENTER: SET IT     ESC: BACK", "{DPAD} CHOOSE     {A} SET IT     {B} BACK"), 1);
}
static V3 origin(const q2::Ent& e) { float q[3] = { 0, 0, 0 }; sscanf(q2::str(e, "origin").c_str(), "%f %f %f", &q[0], &q[1], &q[2]); return q2::toWorld(q); }
static V3 floorAt(V3 p) { float y = W.ctFloor(p.x, p.z, p.y + 0.5f); return V3(p.x, y > p.y - 4 ? y : p.y, p.z); }
// a match begins (br::start): a map at random, read and its spots found. Not there, or not a duel map: no gauntlet
static void begin() {
    closed = false; closedAtPhase = -1; refused = 0;
    for (bool& u : used) u = false; for (auto& g : lastG) g = 0; laidDuel = 0; pathed = straight = unreachable = 0; wq.clear(); turns = maxQ = 0; qWatch = false; duel[0] = duel[1] = -1; countT = duelT = 0; duels = redeploys = outs = 0; ready = false;
    looked = false; findMaps(); if (maps.empty()) return;   // (5.8.7 looked for again each match: one put in the folder since is found)
    { const int n = br::net ? nBuiltIn : (int)maps.size(); mapNo = (int)(grng.f() * n) % n; mapcfg::read(); if (!br::net && !mapcfg::duels.empty()) { std::vector<int> ok; for (int i = 0; i < n; i++) { std::string b = maps[i]; const size_t c = b.find_last_of("/\\"); if (c != std::string::npos) b = b.substr(c + 1); if (b.compare(0, 11, "(built in) ") == 0) b = b.substr(11); for (const auto& d : mapcfg::duels) if (mapcfg::low(b) == d) { ok.push_back(i); break; } } if (!ok.empty()) mapNo = ok[mapNo % ok.size()]; } }   // (6.6 maps.cfg's own list)   // (6.0 online one everyone has: folders differ, and the players of a duel must be in the same map)
    { const int c = br::net ? -1 : chosen(); if (c >= 0) mapNo = c; } if (cliMap >= 0) mapNo = cliMap % (int)maps.size();
    deep::use(deep::GNT); deep::sweep(); deep::forget(); q2::moreMaps = false; q2tex::hill = false; q2::hillDoors.clear();
    if (q2::dir.empty() && !getenv("FCF_Q2")) q2::dir = "gauntlet";   // (no Quake 2: the loader finds no textures there and makes stand-ins)
    q2::mapName = maps[mapNo]; q2::mapGiven = true; q2::loaded = false; q2::load();
    if (!q2::loaded) { fprintf(stderr, "gauntlet: %s: %s\n", maps[mapNo].c_str(), q2::why.c_str()); ::say(("GAUNTLET MAP " + nameAt(mapNo) + ": " + q2::why).c_str(), SAY_WARN, 6); return; }
    spawns.clear(); spots.clear();
    for (const auto& e : q2::mapEnts) { std::string c = q2::str(e, "classname");
        if (c == "info_player_deathmatch") spawns.push_back(floorAt(origin(e) + V3(0, 0.6f, 0)));
        else if (c.compare(0, 7, "weapon_") == 0 || c.compare(0, 5, "item_") == 0 || c.compare(0, 5, "ammo_") == 0) spots.push_back(floorAt(origin(e) + V3(0, 0.4f, 0))); }
    if (spawns.size() < 2) { fprintf(stderr, "gauntlet: %s has %d deathmatch starts\n", maps[mapNo].c_str(), (int)spawns.size()); ::say(("GAUNTLET MAP " + nameAt(mapNo) + " NEEDS TWO DEATHMATCH STARTS").c_str(), SAY_WARN, 6); return; }
    if (spots.size() < 2) spots = spawns;
    if (!getenv("FCF_Q2_NONAV")) nav::buildQ2(q2::mapGen);   // 5.0.1 the bots' way round its rooms, corridors and stairs (nav.h)
    if (nav::okQ2()) {   // 5.0.1 the guns only where they can be walked to (from most of the starts): not on a ledge, a crate's top or up a lift
        std::vector<V3> keep; for (const V3& p : spots) { int n = 0; for (const V3& s : spawns) n += nav::reachQ2(s, p); if (n * 2 >= (int)spawns.size()) keep.push_back(p); }
        unreachable = (int)(spots.size() - keep.size()); if (keep.size() >= 2) spots = keep; }
    ready = true;
    if (cliNow == 3) { for (int v : { 1, 2, 0 }) { br::air_[v] = br::Air(); take(v); } return; }   // (3: two bots in a duel, you queued behind them)
    if (cliNow >= 1) { br::air_[0] = br::Air(); take(0); } if (cliNow >= 2) { br::air_[1] = br::Air(); take(1); }
}
static void put(Fighter& f, V3 p, float yaw) { f.pos = p; f.lastPos = p; f.vel = V3(); f.yaw = yaw; if (&f == &me) { footYaw = yaw; footPitch = 0.15f; camInit = false; } }
static void clearGuns() { drops.erase(std::remove_if(drops.begin(), drops.end(), [](const Drop& d) { return here(d.p); }), drops.end()); }   // (the last duel's leftovers: not for the next two)
// 5.8.4 (the user: "need 2 more guns and some health in the gauntlet") four guns, no two alike, each with its rounds, and two medkits, on the spots in idx's order
static void layDuel(const std::vector<int>& idx, Rng& r, bool rolled) {
    int pool[6] = { G_PISTOL, G_SMG, G_SHOTGUN, G_RIFLE, G_SNIPER, G_LAUNCHER }; for (int k = 5; k > 0; k--) std::swap(pool[k], pool[(int)(r.f() * (k + 1)) % (k + 1)]);
    const int n = (int)idx.size(); if (n == 0) return;
    for (int k = 0; k < 4; k++) { const V3 p = spots[idx[k % n]] + V3(0, 0, k >= n ? 1.8f : 0.0f); Drop d = { p, pool[k] }; d.rar = rolled ? dropRar(d) : (int)R_COMMON; drops.push_back(d);
        Drop am = { p + V3(0.9f, 0, 0), (int)D_AMMO }; drops.push_back(am); }
    for (int k = 0; k < 2; k++) { const int i = 4 + k; const V3 p = spots[idx[i % n]] + V3(i >= n ? -0.9f : 0.0f, 0, i >= n ? -1.8f : 0.0f); Drop m = { p, (int)D_MED }; drops.push_back(m); }   // (a small map: beside the guns)
}
// a duel: the two starts furthest apart; fists; four guns and two medkits (5.8.4), each with its rounds
static void startDuel(int a, int b) {
    duel[0] = a; duel[1] = b; countT = COUNT; duelT = 0; duels++; sudden = false; clearGuns();
    int s0 = 0, s1 = 1; float bd = -1; for (size_t i = 0; i < spawns.size(); i++) for (size_t j = i + 1; j < spawns.size(); j++) { float d = len(spawns[i] - spawns[j]); if (d > bd) { bd = d; s0 = (int)i; s1 = (int)j; } }
    for (int k = 0; k < 2; k++) { Fighter& g = fighters[duel[k]]; const V3 me2 = spawns[k ? s1 : s0], other = spawns[k ? s0 : s1]; put(g, me2, atan2f(other.x - me2.x, other.z - me2.z));
        for (int q = 0; q < NGUNS; q++) g.ammo[q] = 0; g.gun = G_FISTS; g.hp = 100; g.armour = 0; fillMags(g); br::brain[duel[k]] = br::Brain(); }
    std::vector<int> idx(spots.size()); for (size_t i = 0; i < idx.size(); i++) idx[i] = (int)i;
    for (size_t i = idx.size(); i > 1; i--) std::swap(idx[i - 1], idx[(size_t)(grng.f() * i) % i]);
    { auto score = [&](int i) { return (nav::reachQ2(spawns[s0], spots[i]) ? 1 : 0) + (nav::reachQ2(spawns[s1], spots[i]) ? 1 : 0); };   // 5.8.3 (on the user's own map the bots "dont know where to go": a gun had been laid on a spot no one could walk to) the guns where both can get to them, else one, last anywhere
      std::stable_sort(idx.begin(), idx.end(), [&](int x, int y) { return score(x) > score(y); }); }
    layDuel(idx, grng, true);
    if (a == 0 || b == 0) { say("THE GAUNTLET  -  YOUR TURN.  WIN AND YOU'RE BACK IN", SAY_WARN, 3); if (qWatch) { shdSpectate = false; qWatch = false; } footYaw = me.yaw; camInit = false; }
}
// the next two in the queue, when no duel is on
static void next() {
    wq.erase(std::remove_if(wq.begin(), wq.end(), [](int i) { return !fighters[i].alive; }), wq.end());
    if (live() || wq.size() < 2) return; size_t k = 1; while (k < wq.size() && br::ally(wq[0], wq[k])) k++; if (k >= wq.size()) return;   // (6.5 duos: never against your partner)
    int a = wq[0], b = wq[k]; wq.erase(wq.begin() + k); wq.erase(wq.begin()); turns++; startDuel(a, b);
}
// downed for the first time (br::killed): into the gauntlet. False: not this time (out as usual)
static const int QCAP = 6;   // (5.4.2 the most waiting their turn)
static bool canTake(int v) { return ready && !closed && v >= 0 && v < br::players && !used[v] && (v == 0 || (int)wq.size() < QCAP); }   // (5.6.0 br.h: it would take them, once they have fallen)
static bool take(int v) {
    if (!ready || v < 0 || v >= br::players || used[v]) return false;
    if (closed) { refused++; return false; }   // (5.8.1 the gauntlet shut: downed now is out)
    if (v != 0 && (int)wq.size() >= QCAP) return false;   // 5.4.2 fifty bots: a bot downed with the queue full is out (you always get your place). Uncapped, the island emptied into the queue and a match ran 18 minutes
    Fighter& f = fighters[v]; used[v] = true;
    if (v == 0 && br::myVeh >= 0 && br::myVeh < (int)br::vehs.size()) { br::Veh& c = br::vehs[br::myVeh]; if (c.kind == br::V_CAR) { c.p = player.pos; c.yaw = player.yaw; } c.rider = -1; br::myVeh = -1; br::hideCar(); }   // (downed at the wheel: out of the car first)
    const char* nm = f.name; int paint = f.paint, kills = f.kills; bool bot = f.bot;
    f = Fighter(); f.id = v; f.name = nm; f.paint = paint; f.kills = kills; f.bot = bot; f.on = true; f.alive = true; f.hp = 100; f.gun = G_FISTS; fillMags(f); f.strafe = (v % 2) ? 1.0f : -1.0f;
    br::air_[v] = br::Air(); br::brain[v] = br::Brain();
    const V3 s = spawns[(size_t)(grng.f() * spawns.size()) % spawns.size()]; put(f, live() ? parkAt(v) : s, grng.r(0, 6.28f));
    wq.push_back(v); maxQ = std::max(maxQ, (int)wq.size());   // 5.0.2 (the user: "each player needs to queue in the gauntlet until they get a turn with their opponent. 2 finish, 1 deploy, 1 dead. next 2 get a turn")
    if (v == 0) say(live() ? "THE GAUNTLET  -  IN THE QUEUE FOR A TURN" : "THE GAUNTLET  -  WAITING FOR SOMEONE TO FIGHT", SAY_COOL, 3);
    next(); return true;
}
// the winner: back over the island on a canopy, somewhere on land inside the safe zone
static void redeploy(int w) {
    Fighter& f = fighters[w]; V3 p = br::zoneC;
    for (int tr = 0; tr < 200; tr++) { float an = grng.r(0, 6.2832f), r = sqrtf(grng.f()) * std::max(10.0f, br::zoneR * 0.7f); V3 q = br::zoneC + V3(cosf(an) * r, 0, sinf(an) * r); if (br::land(q)) { p = q; break; } }
    if (const int m = br::mateOf(w); m >= 0 && fighters[m].alive && !in(m)) for (int tr = 0; tr < 40; tr++) { float an = grng.r(0, 6.2832f), r = grng.r(8, 30); V3 q = fighters[m].pos + V3(cosf(an) * r, 0, sinf(an) * r); if (br::land(q)) { p = q; break; } }   // (6.5 by their partner)
    p.y = W.ground(p.x, p.z, W.H(p.x, p.z) + 1.0f) + 170; put(f, p, f.yaw); f.air = true; f.hp = std::max(f.hp, 60.0f); if (f.ammo[G_PISTOL] <= 0) { f.ammo[G_PISTOL] = 1; fillMag(f, G_PISTOL); }   // (6.1 a pistol at least: back in with bare hands, a third of them fell again before they found one)
    br::Air& A = br::air_[w]; A = br::Air(); A.ph = br::P_CHUTE; A.chuteK = 1; A.aim = p; redeploys++;
    if (w == 0) say("YOU WON THE GAUNTLET  -  BACK IN", SAY_GOOD, 3); else { char b[64]; snprintf(b, sizeof b, "%s WON THE GAUNTLET", f.name); br::addFeed(b, false); }
}
static void out(int v) { Fighter& f = fighters[v]; if (!f.alive) return; outs++; killFighter(f, -1); }   // (used: the next downing is for good)
// ---- online (netbr.h): the server says who is in the gauntlet (BrSlot::gaunt: 1 waiting, 2 in the duel with partner).
// Our own fighters (ours, and the bots if our game hosts) are moved in and out here as it says; the others are wherever
// their games report them. Each game lays the duel's two guns the same way (seeded by the match and the duel's number)
static void netSync(float dt) {
    const int NP = brn::NP; wq.clear(); duel[0] = duel[1] = -1; int dn = 0;
    for (int s = 0; s < NP; s++) { const net::BrSlot& o = brn::st.p[s]; const int i = brn::localOfSlot(s); if (i < 0) continue;
        if (o.gaunt == 1) wq.push_back(i); else if (o.gaunt == 2) { duel[dn < 2 ? dn : 1] = i; dn++; } }
    for (int s = 0; s < NP; s++) {
        const net::BrSlot& o = brn::st.p[s]; const int i = brn::localOfSlot(s); const uint8_t g = o.gaunt, was = lastG[s]; lastG[s] = g; if (i < 0) continue;
        Fighter& f = fighters[i]; if (f.remote) continue;
        if (g != 0 && was == 0) {   // into the gauntlet: standing again in the map, fists only
            const char* nm = f.name; int paint = f.paint, kills = f.kills; bool bot = f.bot;
            f = Fighter(); f.id = i; f.name = nm; f.paint = paint; f.kills = kills; f.bot = bot; f.on = true; f.alive = true; f.hp = 100; f.gun = G_FISTS; fillMags(f); br::air_[i] = br::Air(); br::brain[i] = br::Brain();
            put(f, spawns[(size_t)(s * 7 + brn::st.duelNo) % spawns.size()], 0); used[i] = true;
            if (i == 0) say(g == 1 ? "THE GAUNTLET  -  WAITING FOR SOMEONE TO FIGHT" : "THE GAUNTLET  -  WIN AND YOU'RE BACK IN", SAY_COOL, 3); }
        if (g == 2 && was != 2) {   // the duel: the two starts furthest apart (the lower place the first), fists, the countdown
            int s0 = 0, s1 = 1; float bd = -1; for (size_t a = 0; a < spawns.size(); a++) for (size_t b = a + 1; b < spawns.size(); b++) { float d = len(spawns[a] - spawns[b]); if (d > bd) { bd = d; s0 = (int)a; s1 = (int)b; } }
            const bool first = s < (int)o.partner; const V3 at = spawns[first ? s0 : s1], other = spawns[first ? s1 : s0];
            put(f, at, atan2f(other.x - at.x, other.z - at.z)); for (int q = 0; q < NGUNS; q++) f.ammo[q] = 0; f.gun = G_FISTS; f.hp = 100; fillMags(f); countT = COUNT; duelT = 0; }
        if (g == 0 && was != 0 && f.alive) { if (o.place == 0) redeploy(i); else out(i); }   // (won: back to the island; lost, or nobody came, or time: out. The server says which: a place means out)
    }
    if (brn::st.duelNo > laidDuel && dn >= 2) {   // a new duel's guns, the same in every game
        laidDuel = brn::st.duelNo; clearGuns(); Rng r; r.s = brn::st.seed * 2654435761u + laidDuel * 7919u + 3u; duels++;
        std::vector<int> idx(spots.size()); for (size_t k = 0; k < idx.size(); k++) idx[k] = (int)k; for (size_t k = idx.size(); k > 1; k--) std::swap(idx[k - 1], idx[(size_t)(r.f() * k) % k]);
        layDuel(idx, r, false); }
    if (countT > 0) countT -= dt;   // (the countdown: frozen till it is over)
    if (getenv("FCF_TRACE") && dn >= 2 && fmodf(T, 5.0f) < dt) for (int k = 0; k < 2; k++) { const Fighter& g = fighters[duel[k]]; fprintf(stderr, "net duel %d: %d remote %d hp %.0f gun %d best %d pos %.1f %.1f %.1f count %.1f drops %d\n", brn::st.duelNo, duel[k], (int)g.remote, g.hp, g.gun, bestGun(g), g.pos.x, g.pos.y, g.pos.z, countT, (int)std::count_if(drops.begin(), drops.end(), [](const Drop& d) { return here(d.p); })); }
    for (int i : wq) { Fighter& f = fighters[i]; if (f.remote) continue; if (dn >= 2) { f.pos = f.lastPos = parkAt(i); f.vel = V3(); } else if (parked(f)) put(f, spawns[(size_t)i % spawns.size()], 0); }   // (5.0.2 ours in the queue: kept out of a duel on; none on, back on the map's floor to wait)
    maxQ = std::max(maxQ, (int)wq.size());
}
static void step(float dt) {
    if (!ready || !br::on || br::mode != 0) return; const deep::Lend its(V3(0, GY, 0)); if (its.was >= 0) { q2::step(dt); q2w::step(dt); q2tele::step(dt); }   // (6.6 you are in or by a bunker: this level's doors, lifts and water go on all the same)
    if (br::net) { netSync(dt); q2::inside = in(0); q2In = q2::inside; if (countT > 0 && live()) for (int k = 0; k < 2; k++) { Fighter& g = fighters[duel[k]]; if (!g.remote) { g.vel = V3(); g.pos = g.lastPos; } } return; }   // (online: the server runs it)
    q2::inside = in(0) || deep::below(); q2In = q2::inside;   // (you in the gauntlet: its light, its walls)
    if (!closed && br::phase >= br::NPHASE - 2) {   // 5.8.1 the zone's second-to-last phase: the gauntlet closes. Nobody new; those still queued never get a turn and are out, a duel on finishes and its winner is still dropped back
        closed = true; closedAtPhase = br::phase; std::vector<int> q = wq; wq.clear(); for (int i : q) out(i);
        say(in(0) ? "THE GAUNTLET IS CLOSING  -  WIN THIS ONE" : "THE GAUNTLET HAS CLOSED  -  NO MORE SECOND CHANCES", SAY_WARN, 3); }
    next();
    if (live()) for (int k = 0; k < 2; k++) { Fighter& g = fighters[duel[k]]; if (g.remote || !g.alive) continue; float lo = 1e9f; for (const V3& p : spawns) lo = std::min(lo, p.y);   // 5.0.5 out through the floor (a wall missed): back at the nearest start, not falling for ever
        if (lo < 1e8f && g.pos.y < lo - 30) { V3 b = spawns[0]; for (const V3& p : spawns) if (len(p - g.pos) < len(b - g.pos)) b = p; g.pos = b; g.vel = V3(); g.air = false; g.lastPos = b; rescues++; } }
    if (!live() && br::duos && !wq.empty()) {   // (6.5 only one team waiting, and one other team at most on the island: they are out)
        const int t = wq[0] / 2; bool same = true, own = false; for (int i : wq) same = same && i / 2 == t; int n = 0, last = -1; for (int i = 0; i < br::players; i++) if (br::in_(i) && !in(i)) { if (i / 2 == t) own = true; else if (i / 2 != last) { last = i / 2; n++; } }
        if (same && !own && n <= 1) { std::vector<int> q = wq; wq.clear(); for (int i : q) out(i); }
    } else if (!live() && wq.size() == 1) {   // nobody to fight before the island is down to one: out
        int island = 0; for (int i = 0; i < br::players; i++) if (fighters[i].alive && !in(i)) island++;
        if (island <= 1) { int w = wq[0]; wq.clear(); out(w); }
    }
    if (!live()) { for (int i : wq) if (parked(fighters[i])) put(fighters[i], spawns[(size_t)i % spawns.size()], 0); return; }   // (5.0.2 the one left in the queue: back on the floor to wait)
    for (int i : wq) { Fighter& g = fighters[i]; g.pos = g.lastPos = parkAt(i); g.vel = V3(); }   // (5.0.2 the queue, a duel on: kept out of it)
    Fighter& A = fighters[duel[0]]; Fighter& B = fighters[duel[1]];
    if (countT > 0) { countT -= dt; for (Fighter* g : { &A, &B }) { g->vel = V3(); g->pos = g->lastPos; } if (countT <= 0 && in(0)) say("FIGHT!", SAY_WARN, 1.2f); return; }
    duelT += dt;
    if (A.alive && B.alive && !sudden && duelT > SUDDEN) {   // sudden death: the two starts nearest each other in sight, a pistol each if unarmed
        sudden = true; int s0 = 0, s1 = 1; float bd = 1e9f;
        for (size_t i = 0; i < spawns.size(); i++) for (size_t j = i + 1; j < spawns.size(); j++) { float d = len(spawns[i] - spawns[j]); if (d > 4 && d < bd && canSee(spawns[i] + V3(0, 1.4f, 0), spawns[j] + V3(0, 1.4f, 0), true)) { bd = d; s0 = (int)i; s1 = (int)j; } }
        for (int k = 0; k < 2; k++) { Fighter& g = fighters[duel[k]]; const V3 at = spawns[k ? s1 : s0], other = spawns[k ? s0 : s1]; put(g, at, atan2f(other.x - at.x, other.z - at.z));
            if (bestGun(g) == G_FISTS) { g.ammo[G_PISTOL] = GUNS[G_PISTOL].clip ? GUNS[G_PISTOL].clip * 2 : 1; fillMag(g, G_PISTOL); selectGun(g, G_PISTOL); } }
        countT = 2; if (in(0)) say("SUDDEN DEATH", SAY_WARN, 2); return; }
    if (A.alive && B.alive && duelT > DUEL_MAX) { if (fabsf(A.hp - B.hp) < 0.5f) { int a = duel[0], b = duel[1]; duel[0] = duel[1] = -1; out(a); out(b); if (a == 0 || b == 0) say("NOBODY WON THE GAUNTLET", SAY_WARN, 3); return; } if (A.hp > B.hp) out(duel[1]); else out(duel[0]); }
    if (!A.alive || !B.alive) { int w = A.alive ? duel[0] : B.alive ? duel[1] : -1, l = A.alive ? duel[1] : duel[0];
        if (getenv("FCF_TRACE")) fprintf(stderr, "gauntlet: duel over at %.1f s: winner %d (hp %.0f, y %.1f), loser %d hitBy %d y %.1f\n", duelT, w, w >= 0 ? fighters[w].hp : 0.0f, w >= 0 ? fighters[w].pos.y : 0.0f, l, fighters[l].hitBy, fighters[l].pos.y);
        duel[0] = duel[1] = -1; if (w >= 0) redeploy(w); }
}
// a bot in the gauntlet: no gun, to the nearest one lying there; armed, at its opponent (straight at them when not in
// sight, circling when it is); waiting, it stands
static FootIn think(Fighter& f, float dt) {
    FootIn in; if (!live() || countT > 0 || !f.alive || (f.id != duel[0] && f.id != duel[1])) return in;   // (queued: it waits its turn)
    const int o = duel[0] == f.id ? duel[1] : duel[0]; const Fighter& op = fighters[o]; br::Brain& b = br::brain[f.id];
    V3 eye = f.pos + V3(0, 1.45f, 0); const bool see = op.alive && canSee(eye, op.pos + V3(0, 1.1f, 0), true); const float td = flatDist(f.pos, op.pos);
    V3 go = op.pos;
    if (bestGun(f) == G_FISTS) { float bd = 1e9f; for (const Drop& d : drops) { if (d.back > 0 || d.kind >= NGUNS || !here(d.p)) continue; float dd = len(d.p - f.pos); if (dd < bd && nav::reachQ2(f.pos, d.p) && !(b.coverT > 0 && flatDist(d.p, b.cover) < 2.5f)) { bd = dd; go = d.p; } } }   // (5.8.3 only a gun it can walk to: none, and it goes at them with its fists rather than standing at a wall)
    else if (bestGun(f) != f.gun && f.swapT <= 0) selectGun(f, bestGun(f));
    if (bestGun(f) != G_FISTS && f.hp < 50 && !(see && td < 8)) { float bd = 25; for (const Drop& d : drops) { if (d.back > 0 || d.kind != D_MED || !here(d.p)) continue; float dd = len(d.p - f.pos); if (dd < bd && nav::reachQ2(f.pos, d.p) && !(b.coverT > 0 && flatDist(d.p, b.cover) < 2.5f)) { bd = dd; go = d.p; } } }   // (5.8.4 hurt and armed: a medkit within 25 m it can walk to, unless the fight is on top of it)
    b.wanderT = std::max(0.0f, b.wanderT - dt); b.coverT = std::max(0.0f, b.coverT - dt); if (b.wanderT > 0 && !see) go = b.wander;   // (5.8.3 given up on a goal it couldn't get to: somewhere else for a while)
    {   // 5.8.3 no nearer its goal in 3 s (shuffling at the lip of a pit, say, which a stand-still test misses): give that goal up for 15 s, and make for a start it can walk to
        const float gd = len(go - f.pos); if (flatDist(go, b.lastSeen) > 2.0f) { b.lastSeen = go; b.progBest = gd; b.progT = 0; }
        else if (gd < b.progBest - 1.0f) { b.progBest = gd; b.progT = 0; } else if ((b.progT += dt) > 3.0f && gd > 2.0f && !(see && f.gun != G_FISTS)) {
            b.cover = go; b.coverT = 15; b.progT = 0; givenUp++; for (int k = 0; k < (int)spawns.size(); k++) { const V3& sp = spawns[(k + f.id + givenUp) % spawns.size()]; if (flatDist(sp, f.pos) > 6 && nav::reachQ2(f.pos, sp)) { b.wander = sp; b.wanderT = 5; go = sp; break; } } } }
    f.target = see ? o : -1;
    V3 d(go.x - f.pos.x, 0, go.z - f.pos.z); float L = len(d); if (L > 0.01f) d = d * (1 / L);
    if (see && f.gun != G_FISTS && td < 14) d = V3(d.z, 0, -d.x) * f.strafe;   // (in range: round them)
    else if (!see || bestGun(f) == G_FISTS) { V3 nd; if (nav::wayQ2(f.id, f.pos, go, nd)) { if (len(nd) > 0.01f) d = nd; pathed++; } else { straight++; V3 best; float bd = 1e9f; for (int k = 0; k < 24; k++) { const float a = (k & 7) * 0.7854f, r = 1.5f * (1 + k / 8); const V3 u(sinf(a), 0, cosf(a)); V3 q; if (r > bd || !nav::nearQ2(f.pos + u * r, q) || fabsf(q.y - f.pos.y) > 1.2f || W.ctRay(f.pos + V3(0, 0.9f, 0), u, r) < r - 0.01f) continue; const float c = r + 0.1f * len(q - go); if (c < bd) { bd = c; best = u; } } if (bd < 1e8f) d = best; } }   // 5.0.1 not in sight, or after a gun: the way there through the map's rooms (its own mesh), not straight into a wall. 6.4 stood where that mesh is not (on the level's own small lift, under it): to the nearest place it is, not at them through the wall
    {   // 5.8.3 trapped: within a metre of one spot for 4 s however it tries (perched on the lip of a pit on the user's own map, neither up
        // nor down): out the first clear way with floor beyond, a drop included, for 1.5 s; its way is found again from wherever that is
        static V3 trapAt[NSLOT]; static float trapT[NSLOT], escT[NSLOT]; static int tries[NSLOT]; static V3 escD[NSLOT]; const int i = f.id;
        if (i >= 0 && i < NSLOT) {
            if (escT[i] > 0) { escT[i] -= dt; d = escD[i]; }
            else if (flatDist(f.pos, trapAt[i]) > 1.0f || (see && f.gun != G_FISTS)) { trapAt[i] = f.pos; trapT[i] = 0; tries[i] = 0; }   // (not f.air: one standing on a lift counts as in the air)
            else if ((trapT[i] += dt) > 4.0f && ++tries[i] > 2) { trapT[i] = 0; tries[i] = 0; V3 sb = spawns[0]; for (const V3& sp : spawns) if (len(sp - f.pos) < len(sb - f.pos)) sb = sp; put(f, sb, f.yaw); qClimb[i] = 0; rescues++; }   // (still there after two tries: back to the nearest start, as one fallen out of the map is)
            else if (trapT[i] > 4.0f) { trapT[i] = 0; for (int k = 0; k < 8; k++) { const float a = 6.2832f * ((k * 3 + i) % 8) / 8; const V3 dn(sinf(a), 0, cosf(a));
                    if (W.ctRay(f.pos + V3(0, 0.9f, 0), dn, 1.6f) < 1.5f) continue; const V3 q = f.pos + dn * 1.4f; const float fl = W.ctFloor(q.x, q.z, f.pos.y + 0.3f); if (fl < f.pos.y - 8.0f) continue;
                    escD[i] = dn; escT[i] = 1.5f; d = dn; qClimb[i] = 0; escapes++; break; } } } }
    if (f.id >= 0 && f.id < NSLOT && qClimb[f.id] != 0) b.stuckT = 0;   // (5.0.5 on a ladder or waiting for a lift: not stuck)
    // 5.8.3 (the user: "they seem to get stuck ... jiggling left and right without moving"): the map's mesh steps up 0.8 m, more
    // than a stride takes, so a way can run over a knee-high kerb. Something knee high just ahead with room above it: jump it,
    // straight on. Stuck all the same: first a jump straight on, only then (still stuck) a step to the side and back the other way
    if (len(d) > 0.1f && !f.air && b.jumpT <= 0) { const V3 dn = norm(V3(d.x, 0, d.z)); if (W.ctRay(f.pos + V3(0, 0.3f, 0), dn, 0.9f) < 0.85f && W.ctRay(f.pos + V3(0, 1.25f, 0), dn, 1.2f) > 1.15f) { b.jumpT = 0.25f; kerbHops++; }
        else { const float near = W.ctFloor(f.pos.x + dn.x * 0.8f, f.pos.z + dn.z * 0.8f, f.pos.y + 0.3f), far = W.ctFloor(f.pos.x + dn.x * 2.0f, f.pos.z + dn.z * 2.0f, f.pos.y + 0.6f);   // (5.8.3 a gap: the ground just ahead falls away, the floor beyond at about this height: jump across, as a bot on a narrow ledge must)
            if (near < f.pos.y - 1.0f && fabsf(far - f.pos.y) < 0.7f && W.ctRay(f.pos + V3(0, 1.0f, 0), dn, 2.2f) > 2.1f) { b.jumpT = 0.3f; gapJumps++; } } }
    b.stuckT += dt; if (b.stuckT > 0.7f) { if (flatDist(f.pos, b.last) < 0.4f) { if (++b.stuckN % 2) b.jumpT = 0.3f; else { f.strafe = -f.strafe; b.jumpT = 0.3f; b.sideT = 0.8f; }
            if (b.stuckN >= 4) {   // 5.8.3 still stuck after jumping and stepping both ways (some 3 s): give that goal up for 15 s and make for a start it can walk to
                b.cover = go; b.coverT = 15; b.stuckN = 0; givenUp++; for (int k = 0; k < (int)spawns.size(); k++) { const V3& sp = spawns[(k + f.id + givenUp) % spawns.size()]; if (flatDist(sp, f.pos) > 6 && nav::reachQ2(f.pos, sp)) { b.wander = sp; b.wanderT = 5; break; } } } } else b.stuckN = 0; b.last = f.pos; b.stuckT = 0; }
    b.sideT = std::max(0.0f, b.sideT - dt); b.jumpT = std::max(0.0f, b.jumpT - dt); if (b.sideT > 0) d = norm(d + V3(d.z, 0, -d.x) * (f.strafe * 1.4f));
    in.mx = d.x; in.mz = d.z; in.sprint = !see; in.jump = b.jumpT > 0; f.wantMove = true;
    if (see && td < GUNS[f.gun].range * 0.9f && (f.gun != G_FISTS || td < 2.2f)) in.fire = f.gun == G_SMG ? fmodf(T + f.id * 0.37f, 1.2f) < 0.7f : true;
    if (q2w::botIn(f, in, op, dt)) { V3 sb = spawns[0]; for (const V3& sp : spawns) if (len(sp - f.pos) < len(sb - f.pos)) sb = sp; put(f, sb, f.yaw); rescues++; return FootIn(); }   // (6.2 out of the pools, and not into them: q2water.h)
    return in;
}
// the HUD: what is happening to you in it, or the duel you watch
static void hud(float Wd, float Hd) {
    if (!ready || !br::on) return; char b[96]; V3 yel(1, 0.82f, 0.15f), white(1, 1, 1);
    if (in(0) && queued(0) && !live()) { ui.text(Wd / 2, 140, 3.4f, yel, "THE GAUNTLET", 1, 1, 0.12f); ui.text(Wd / 2, 186, 2.4f, white, "WAITING FOR THE NEXT ONE DOWNED.  WIN AND YOU'RE BACK IN", 1); return; }
    if (!live()) return;
    const bool mine2 = in(0) && !queued(0), watching = shdSpectate && (!me.alive || queued(0));
    if (queued(0)) { int ahead = (int)(std::find(wq.begin(), wq.end(), 0) - wq.begin()); snprintf(b, sizeof b, ahead <= 1 ? "IN THE QUEUE:  YOUR TURN NEXT" : "IN THE QUEUE:  %d AHEAD OF YOU", ahead); ui.text(Wd / 2, 262, 2.2f, yel, b, 1); }
    if (!mine2 && !watching) return;
    snprintf(b, sizeof b, "THE GAUNTLET:  %s  V  %s", fighters[duel[0]].name, fighters[duel[1]].name); ui.text(Wd / 2, 140, 3.0f, yel, b, 1, 1, 0.12f); ui.text(Wd / 2, 252, 1.7f, V3(0.75f, 0.8f, 0.9f), ("MAP: " + nameAt(mapNo)).c_str(), 1);   // (5.8.7 which map this is)
    if (countT > 0) { snprintf(b, sizeof b, "%d", (int)ceilf(countT)); ui.text(Wd / 2, Hd / 2 - 80, 12, white, b, 1, 1, 0.14f); }
    else { snprintf(b, sizeof b, sudden ? "SUDDEN DEATH   %d" : "%d", (int)ceilf(std::max(0.0f, DUEL_MAX - duelT))); ui.text(Wd / 2, 176, 2.6f, sudden ? V3(1, 0.4f, 0.3f) : white, b, 1);
        if (mine2 && bestGun(me) == G_FISTS) ui.text(Wd / 2, 206, 2.2f, white, "FOUR GUNS LIE IN HERE.  FIND ONE", 1);
        if (mine2) { const Fighter& op = fighters[duel[0] == 0 ? duel[1] : duel[0]]; snprintf(b, sizeof b, "%s  %d HP", op.name, (int)op.hp); ui.text(Wd / 2, 232, 2.0f, V3(1, 0.6f, 0.5f), b, 1); } }
}
// out of the match: watch the duel when there is one (the camera on its first fighter standing)
static void spectate() {
    if (qWatch && (!queued(0) || !live() || !me.alive)) { qWatch = false; if (me.alive) { shdSpectate = false; camInit = false; } }   // (5.0.2 your turn, or nothing on to watch: back to you)
    if (!ready || !br::on || !live() || (me.alive && !queued(0))) return;
    if (me.alive && !qWatch) { qWatch = true; shdSpectate = false; }   // (queued: watch the duel on till your turn)
    if (!shdSpectate || (shdWatch != duel[0] && shdWatch != duel[1])) { shdSpectate = true; shdWatch = fighters[duel[0]].alive ? duel[0] : duel[1]; camInit = false; }
}
static void end() { nav::clearQ2(); if (q2::dir == "gauntlet") q2::dir.clear(); q2::loaded = false; q2::inside = false; q2In = false; q2::avail = -1; q2::tried = false; ready = false; wq.clear(); if (qWatch) { qWatch = false; shdSpectate = false; } duel[0] = duel[1] = -1; }   // (the match over: the level put away, and no portal to it in a shop)
static void json(FILE* o) { int stuck = 0; for (int i = 0; i < br::players; i++) if (fighters[i].alive && !in(i) && fighters[i].pos.y < -500) stuck++;   // (stuck: standing under the island but not in the gauntlet: should be none)
    fprintf(o, "\"gauntlet\":[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d]", (int)ready, (int)maps.size(), duels, redeploys, outs, waiting(), duel[0], duel[1], (int)in(0), stuck); fprintf(o, ",\"gauntletShut\":[%d,%d,%d]", (int)closed, closedAtPhase, refused); fprintf(o, ",\"liftIn\":[%d,%d,%.2f,%d]", q2::liftFrames, q2::liftInside, q2::liftDeep, q2::liftTurned); fprintf(o, ",\"liftDrop\":[%d,%d,%d,%d]", q2::liftDropped, q2::deadDropped, q2::deadOn, q2::liftKills); fprintf(o, ",\"liftMe\":[%d,%d,%d]", q2::meRides, q2::meUp, q2::liftSlid); { int g = 0, m = 0, kinds = 0; for (const Drop& d : drops) { if (!here(d.p)) continue; if (d.kind < NGUNS) { g++; kinds |= 1 << d.kind; } else if (d.kind == D_MED) m++; } fprintf(o, ",\"gauntletLaid\":[%d,%d,%d]", g, m, __builtin_popcount(kinds)); } fprintf(o, ",\"gauntletQ\":[%d,%d,%d,%d,%d]", (int)wq.size(), maxQ, turns, (int)(shdSpectate && (shdWatch == duel[0] || shdWatch == duel[1])), (int)(otherWorld(earPos()) || earPos().y > -1500 ? 0 : 1)); fprintf(o, ",\"gauntletNav\":[%d,%d,%d,%.0f,%d,%d,%d]", nav::q2Polys, pathed, straight, nav::q2Ms, unreachable, (int)spots.size(), nav::q2Drops); { int lifts = 0, liftUp = 0; for (const auto& m : q2::movers) if (m.kind == 2) { lifts++; if (m.state != 0 || m.pos > 0.01f) liftUp++; }   // (5.8.4 the duel's guns, medkits and kinds of gun, those still lying there)
      fprintf(o, ",\"gauntletLevel\":[%d,%d,%d,%.1f,%d,%.1f,%d,%d]", (int)q2::ladders.size(), lifts, liftUp, fmv.climbs, nav::q2Links, q2BotClimb, rescues, q2BotLifts); } q2w::json(o, true); }   // (5.0.5 its ladder brushes, its lifts, lifts off their start now, metres climbed by you, ladder and lift links on its mesh, metres climbed by bots, fighters put back after falling out, bots carried up a lift)
}   // namespace gnt
#else
namespace gnt { static int listAt = 0; static std::vector<std::string> maps; static void openList() {} static void drawList(float) {} static void setMapTo(int) {} static bool looked = false; static int mapNo = -1; static int chosen() { return -1; } static std::string chosenName() { return "RANDOM"; } static void chooseMap(int) {} static void setCli(int) {} static void setMap(int) {} static void end() {} static bool in(int) { return false; } static bool take(int) { return false; } static bool canTake(int) { return false; } static void begin() {} static void step(float) {} static FootIn think(Fighter&, float) { return FootIn(); } static void hud(float, float) {} static void spectate() {} static void json(FILE*) {} }
#endif
