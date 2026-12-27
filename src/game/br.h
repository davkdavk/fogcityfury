// br.h - Pub Dick's BG: the battle royale, the game's only mode. Included by game.cpp after minis.h: it is built on the
// showdown's fighters (fighter.h, foot.h), its guns and pick-ups and its ring (showdown.h), and the Quake bots' fight.
//
//   THE PLANE   a transport crosses the island on a line that is new every match. Everyone is aboard. The door opens
//               once it is over land; jump when you like. At the far coast anyone still aboard is thrown out.
//   THE DROP    freefall: steer, push forward to dive faster. The canopy opens by itself low down (or when you press
//               jump again); under it you drift slowly and can steer a long way. Land, and you are on foot.
//   THE LOOT    crates lie beside the buildings and out in the open. Walk into one and it bursts open: a gun (the
//               rarer, the better), a box of rounds, sometimes a medkit or body armour. Twice a match a supply drop
//               comes down on a parachute somewhere inside the safe zone, with the best of everything in it.
//   THE FOG     the safe zone is a circle. Outside it is the fog, and the fog hurts, more each phase. The next
//               circle is shown on the map; after a wait the fog closes in to it, then a new one is picked inside.
//   THE END     last one standing shouts the bar.
//
// Everything that decides how a match goes uses grng and fixed steps, so a --sim run is the same every time.
#pragma once
namespace brc { static void step(float dt); static void reset(); static void json(FILE* o); static void hud(float Wd, float Hb); static void rideAll(float dt); }   // (6.2 brcars.h)
namespace brw { static void botShoot(Fighter& f, FootIn& in); static void step(float dt); static void reset(); static void json(FILE* o); static bool killing = false; }   // (6.2 brwardens.h)
static void drawMap(float cx, float cy, float sc, bool cars);   // (hud.h)
namespace br {
static bool night = false;   // (5.7.2 this match is at night: start)
enum Ph { P_PLANE, P_FALL, P_CHUTE, P_GROUND };
enum Stage { S_OFF, S_PLANE, S_FIGHT, S_OVER };
static const int PLAYERS_DEF = NSLOT;
static int players = PLAYERS_DEF;   // you and the bots (--brplayers N)
static const float PLANE_V = 64; static float& FALL_V = cv::f("br_fall", 46, 5, 200, "metres a second, falling"); static float& DIVE_V = cv::f("br_dive", 64, 5, 300, "metres a second, diving"); static float& FALL_H = cv::f("br_fall_steer", 26, 0, 200, "metres a second across, falling"); static float& CHUTE_V = cv::f("br_chute", 6, 0.5f, 60, "metres a second down, under a canopy"); static float& CHUTE_DIVE = cv::f("br_chute_dive", 9, 0.5f, 90, "and pushing forward"); static float& CHUTE_H = cv::f("br_chute_steer", 12, 0, 100, "metres a second across, under a canopy"); static const float CHUTE_AUTO = 95, CHUTE_MIN = 22;
static int& KEYS = cv::i("br_keys", 24, 0, 300, "how many of a match's crates have a bunker key in them"); static float& BR_NIGHT = cv::f("br_night", 75, 0, 100, "how many matches in a hundred are at night");
static int& PLANS = cv::i("bot_plans", 1, 0, 1, "battle royale bots make battle plans (0: they loot, and fight whoever they meet)");
static float& HUNT = cv::f("bot_hunt", 0.45f, 0, 2, "how ready bots are to go and see about gunfire (0: never)"); static float& SIGHT = cv::f("bot_sight", 75, 5, 400, "how far a battle royale bot looks for a fight, metres");   // how far a bot looks for someone to fight
static const char* NAMES[NSLOT] = { "YOU", "BAZZA", "SHAZZA", "KEVO", "DAZZA", "TRACE", "MICK", "BRUCE", "SHEILA", "WAZZA", "GAZZA", "STEVO", "JONNO",
                                    "THOMMO", "ROBBO", "NUGGET", "SKIP", "DIGGER", "CHOOK", "SPUD", "MACCA", "HAZZA", "TOFFY", "FITZY", "COOPS",
                                    "MATTO", "DUSTY", "CURLY", "DUKESY", "SMITHY", "JACKO", "MOZZA", "BROWNY", "LACHIE", "BAZZER", "TEZZA", "LEGGO", "NIPPER",
                                    "BUSHY", "SANGA", "WOMBAT", "GOANNA", "CRIKEY", "STUMPY", "SCOTTY", "SPARKY", "DOOGIE", "HOLLO", "PADDO", "WILSO", "JOEY" };
static_assert(NSLOT == 51, "a name for each fighter");

struct Air { int ph = P_GROUND; float t = 0, jumpS = 0, chuteK = 0; V3 aim; bool prevJump = true, cut = false; };   // (5.2.2 cut: the canopy cut away, falling again; space opens a fresh one)
// 5.2.2 a canopy cut away: it drifts off untethered (its lines gone), turns to TV static and goes out a block at a time
struct CutChute { V3 p, v; float yaw, t = 0; uint32_t seed; }; static std::vector<CutChute> cutChutes; static int chuteCuts = 0, chuteRedeploys = 0, airShots = 0, roofEscapes = 0;   // (tests)
static const float CUT_FREE = 0.45f, CUT_STATIC = 0.30f, CUT_FADE = 1.30f;   // (seconds: drifting off as it was, then static, then going out)
static Air air_[NSLOT];
struct Brain { bool goIn = false; V3 fleeTo; float fleeAt = -99, shyT = -99; int plan = 0, mark = -1, planStage = 0, planN = 0, planTw = -1, planWas = -1; float planT = 60, planCD = 0, planKnown = -999, flank = 1, ranAt = -999; V3 planAt; bool armedUp = false;   // 7.0 its battle plan (brplan.h): which, who it is after, how far on, how many so far, the building; seconds left of it, before it may change its spot; which side it comes round
    V3 huntAt; float huntT = 0, huntCD = 0, lookY = 0, lookT = -99;   // (6.7 a noise: where, how long it goes to see, how soon it may again; which way it turned to look, till when)
    V3 cover; float coverT = 0, coverCD = 0, stashT = 0;   // (5.2.3 a spot out of its foe's sight it is making for; seconds it keeps to it; seconds before it looks for another; seconds on its way to a roof's stash)
    V3 nest, nestWas; float nestYaw = 0, campT = 0, campCD = 0, nestGo = 0; int nestShots = 0; bool nestIn = false; float nestMax = 16;   // 6.1 sniping from hiding: where, where the last was, the way it looks out, seconds left of it, before it may again, spent getting there; shots fired from it; there yet
    int tg = -1, crate = -1, drop = -1; float fleeT = 0, scanT = 0, lootT = 0, stuckT = 0, sideT = 0, wanderT = 0, seenT = -99; V3 last, wander, lastSeen;
    V3 anchor, steerDir, pinAt; float pinT = 0, anchorT = 0, steerAt = -99; int steerSide = 1;   // (steer*: 5.0.5 its way round what is in the way, off the walking mesh)
      // (5.0.5 where it last was 4 m from: a bot on its way somewhere more than 6 m off that has not got 4 m in 8 s is wedged)
    V3 outPos; float outAt = -99; int outN = 0;   // (6.0 let out of hopping on the spot: where, when, times running)
    V3 skipAt[4]; float skipUntil[4] = { -99, -99, -99, -99 }; int skipN = 0;   // (5.0.5 places it could not get to a crate: none near them for a while)
    int stuckN = 0, skipCrate = -1, progFor = -1; float jumpT = 0, skipT = 0, progT = 0, progBest = 1e9f;
    V3 goal; float goalT = -99; int veh = -1; float carStuck = 0, carSpd = 0, noCarT = 0, driveT = 0; float carTurn = 0, carHead = 0, carEvalT = 0, carRevT = 0, carSlowT = 0, carClear = 99, carBest = 1e9f, carProgT = 0; int carRevN = 0; };   // (5.4.1 driving: the heading it has chosen, seconds to the next choice, backing out, seconds held up, metres clear ahead, nearest it has been to the goal and seconds since, times backed out)   // (5.0 goal: where it is heading, set by goTo; veh: a car it is walking to or driving; carSpd: its speed in it)   // (0.67 stuck on the solid world: jump, then give up on that crate a while)
static Brain brain[NSLOT];
struct Crate { V3 p; float yaw = 0, openT = -1; int tier = 0; bool supply = false, falling = false; int room = -1; bool high = false, key = false; Tumble tum = {}; };   // (room: 6.2 the building it is in, rooms[])
// 6.1 (the user: "move the loot boxes there, 1 or 2 per building. have some buildings dark inside for BR so that you need the IR
// goggles to find the loot") the ground floors that can be walked into: the doorway, the way in, the indoor zone, dark or not
struct Room { V3 door, in; int zone = -1; bool dark = false, tower = false; }; static std::vector<Room> rooms; static int towerCrates = 0, roomCrates = 0, darkRooms = 0, doorWays = 0, roomOpened = 0;     // tier 0 a crate, 1 a better one, 2 (5.2.1) a stash in a room on a roof; supply: a supply drop (falling: still on its way down)
static std::vector<Crate> crates; static int roofStash = 0, roofOpened = 0;   // (5.2.1 tests: stashes laid in roof rooms)
struct Feed { char text[64]; float t; bool mine; };
static std::vector<Feed> feed;
// 5.0 DOMINATION (the same match, another mode): two sides of twelve or so (you and the even places BLUE, the odd RED),
// three flags round the island. Stand by one with none of the other side near and it turns yours (faster with more of
// you); every second each flag you hold scores a point; the first side to DOM_WIN wins. No fog. Downed, you come back
// after DOM_BACK seconds on a canopy over a flag your side holds (else your side's end), armed
static int mode = 0;   // 0 the battle royale, 1 domination
static int stashFloat = 0;   // (5.4.1 tests: roof stashes with no floor under them)
static int botDrives = 0; static float botDriven = 0; static int carHits = 0, carReverses = 0, carBails = 0, carArrived = 0; static float carDriveT = 0;   // (5.0 bots that got in a car: tests. 5.0.5 botDriven: metres their cars went. 5.4.1 frames a bot's car hit something, times it backed out, got out stuck, got out there, seconds driven)   // (5.0 bots that got in a car: tests. 5.0.5 botDriven: metres their cars went)
static int& DOM_WIN = cv::i("dom_score", 300, 10, 5000, "the score that wins domination"); static float& DOM_BACK = cv::f("dom_back", 6, 0, 60, "seconds before you are back in"); static const float CAP_R = 12, CAP_TIME = 15, SCORE_EVERY = 4, DOM_R = 240;   // (a flag from theirs to yours: 15 s, down then up; a point a flag every 4 s; the ring's radius)
struct Flag { V3 p; int owner = -1; float prog = 0; };   // prog: -1 (RED's) .. 1 (BLUE's)
static Flag flags[3]; static int score[2] = {}, domWinner = -1, domCaps = 0, domBacks = 0; static float scoreT = 0, backAt[NSLOT];
static int team(int i) { return i & 1; }
}  namespace deep { static bool below(); static void matchStart(); static void unlock(); static void onMap(float cx, float cy, float sc); static void brJson(FILE* o); }  namespace br {
static V3 domGoal(const Fighter& f); static void domStep(float dt); static bool brn_hosting(); static void freeCar(int v);
// 6.5 DUOS (the user: "Duos mode as well"): the battle royale in teams of two, offline: you and slot 1, then 2 and 3, and so on. No
// shot, blast or car of theirs hurts a partner. The odd one of each two follows the other: out of the plane after them, down beside
// them, never far off, onto whoever shoots them. Each has the gauntlet once, as ever (never against their partner), and comes down
// by their partner after it. The last team with anyone standing wins, and a team has one place, taken when the second falls
}  namespace gnt { static bool live(); }  namespace br {
static bool duos = false, wantDuos = false; static int mateLeads = 0, mateHelps = 0; static float mateFar = 0, mateT = 0;   // (the last four: tests)
static int mateOf(int i) { const int m = i ^ 1; return on && duos && i >= 0 && m < players ? m : -1; }
static bool ally(int a, int b) { if (!on || a < 0 || b < 0 || a >= NSLOT || b >= NSLOT || a == b) return false; return mode == 1 ? team(a) == team(b) : duos && (a ^ 1) == b; }
struct Phase { float wait, shrink, r, dmg; };   // seconds before the fog moves, seconds it takes, the radius it closes to, health lost each half second in it
// (1.1: the waits and closes four fifths of 1.0's, for Fog City Fury 3.6's automatic AK, grenades and quicker feet: fights end sooner, so the fog moves sooner)
static Phase PHASES[] = { { 210, 80, 560, 1 }, { 100, 60, 330, 2 }, { 58, 44, 190, 3 }, { 36, 32, 105, 5 }, { 26, 25, 50, 8 }, { 24, 23, 18, 11 }, { 18, 29, 0, 15 } };   // (6.2 the user: "the rounds are too short and theres not enough exploration time": 12 minutes to the last ring, not 9; the time is before the first two)   // (5.8.3 the user: "put slightly more time on the rings": each wait and shrink a fifth longer)
static const int NPHASE = sizeof(PHASES) / sizeof(PHASES[0]);

static int stage = S_OFF, phase = 0, track = 0, winner = -1, supplies = 0, cratesOpened = 0, fogDeaths = 0, landedN = 0, waterSaves = 0;
static float endAt = -1;   // (5.0.2 --brend S, tests and shots: the match decided S seconds in, you first, the rest in order)
static int fistDowns = 0, earlyDowns = 0, fled = 0; static float firstLandT = -1; static V3 landAt[NSLOT];   // (5.0.2 tests: downed by fists; downed in the first 90 s after the first landing; where each landed)
static bool shrinking = false, finished = false;
static float matchT = 0, phaseT = 0, overT = 0, fogTick = 0, planeS = 0, planeLen = 0, planeY = 300, myPlaceT = -1;
static V3 planeA, planeDir(0, 0, 1), zoneC, zoneFromC, nextC; static float zoneR = 1150, zoneFromR = 1150, nextR = 560;
static MB chuteCanopy; static Mesh cutMesh;   // (5.2.2 the canopy alone, kept: a cut one is drawn from it as static)
static Mesh planeMesh, propMesh, chuteMesh, crateMesh, lidMesh, supplyMesh, poleMesh, bannerMesh[2];
static float planeYaw() { return atan2f(planeDir.x, planeDir.z); }
static V3 planePos() { return planeA + planeDir * planeS + V3(0, planeY, 0); }
static bool overMap(V3 p) { return fabsf(p.x) < HALF - 60 && fabsf(p.z) < HALF - 60; }
static bool planeOverMap() { return overMap(planePos()); }

// online (netbr.h): the server's match. Every game builds the same plane line, crates, circles and supply drops from its
// seed (grng seeded afresh before each, by what it is for), and the match's clock is the server's
static uint32_t netSeed = 0;   // (net: fighter.h)
static void reseed(uint32_t salt) { if (net) grng.s = (netSeed ^ (salt * 0x9E3779B9u)) * 2654435761u + salt * 7919u + 1u; }
static float netClock(float dt); static void netClaim(int i, int crate); static void netJSON(FILE* o); static void netHud(); static int netSlotOf(int i);   // (netbr.h)
static int lootLaid = 0, bodyDrops = 0, shopAmmo = 0;   // test metrics
static bool driving(int i); static bool inVehicle(int i);
static bool hidden(int i) { return on && i >= 0 && i < NSLOT && air_[i].ph == P_PLANE; }
static bool air(int i) { return on && i >= 0 && i < NSLOT && air_[i].ph != P_GROUND; }
static bool over() { return on && stage == S_OVER; }   // the match is decided: nobody is hurt any more (a shell still in the air cannot take the win away)
// 5.6.0 (the user: "fallen bots players need to fall over and have a death sequence"): downed, a fighter falls and lies a
// moment (its death plays out where it fell) before the gauntlet takes it; till then it still counts as in the match
static const float FALL_SHOW = 3.0f; static float takeAt[NSLOT];
static int alive() { int n = 0; for (int i = 0; i < players; i++) if (((fighters[i].on || driving(i)) && fighters[i].alive) || takeAt[i] > 0) n++; return n; }
static V3 upAt(int i) { return i == 0 && deep::below() ? q2Under : fighters[i].pos; }   // 6.6 where someone is as the island goes: you in a bunker, at its door
static bool in_(int i) { return (fighters[i].alive && (fighters[i].on || driving(i))) || takeAt[i] > 0; }
static int teams() { int n = 0; for (int i = 0; i < players; i += 2) if (in_(i) || (i + 1 < players && in_(i + 1))) n++; return n; }
static int left() { return duos ? teams() : alive(); }
static int fieldOf() { return duos ? (players + 1) / 2 : players; }
static int leadOf(int i) { const int m = (i & 1) ? mateOf(i) : -1; return m >= 0 && fighters[m].alive && (fighters[m].on || driving(m)) && !gnt::in(m) && air_[m].ph != P_PLANE ? m : -1; }   // (whom it follows, if they are about)
static void outForGood(int v) { const int m = mateOf(v); if (m < 0) return; if (in_(m)) { if (v == 0) say("YOUR PARTNER IS STILL IN IT", SAY_INFO, 3); else if (m == 0) say("YOUR PARTNER IS OUT", SAY_WARN, 3); return; } fighters[v].place = fighters[m].place = teams() + 1; }
static bool land(V3 p) { return W.H(p.x, p.z) > 0.6f && !W.dry(p.x, p.z) && overMap(p); }   // dry ground a person can stand on, in the map

// what a downed fighter drops, round where they fell: each gun they carried, a box of rounds, their armour. Online each
// has its number (net::BR_BODY + their place * 8 + k), the same in every game, so the server can give it to one
static void dropBody(Fighter& f) {
    std::vector<int> kinds; for (int g = G_PISTOL; g < NGUNS && kinds.size() < 6; g++) if (f.ammo[g] > 0) kinds.push_back(g);
    if (!kinds.empty()) kinds.push_back(D_AMMO); if (f.armour > 10) kinds.push_back(D_ARMOUR); if (f.helmet > 10) kinds.push_back(D_HELMET); if (f.pants > 10) kinds.push_back(D_PANTS); if (f.boots) kinds.push_back(D_BOOTS);   // (5.6.1 what armour they wore)
    if (f.bag & 1) kinds.push_back(D_HOLO); if (f.bag & 8) kinds.push_back(D_GOGGLES); if (f.meds > 0) kinds.push_back(D_MED);   // (5.7.0 and their attachments)
    int slot = net ? netSlotOf(f.id) : -1;
    for (size_t k = 0; k < kinds.size() && k < 8; k++) {
        float a = f.yaw + 0.4f + k * (2 * (float)M_PI / kinds.size()); V3 p = f.pos + V3(sinf(a), 0, cosf(a)) * 1.4f; p.y = W.ground(p.x, p.z, f.pos.y + 1.0f);
        if (fabsf(p.y - f.pos.y) > 1.5f || solidAt(p + V3(0, 0.8f, 0), false)) p = f.pos;
        Drop d = { p, kinds[k] }; d.rar = kinds[k] < NGUNS && !f.remote ? f.rar[kinds[k]] : dropRar(d); d.idx = slot >= 0 ? net::BR_BODY + slot * 8 + (int)k : -1; drops.push_back(d); bodyDrops++;
    }
    for (int g = 0; g < NGUNS; g++) f.ammo[g] = 0; f.armour = 0; f.helmet = f.pants = 0; f.boots = false; f.optic = 0; f.suppressor = false; f.bag = 0; f.meds = 0; f.irOff = 0; f.goggles = false; f.strikes = 0;
}
static void addFeed(const char* t, bool mine) { if (feed.size() >= 6) feed.erase(feed.begin()); Feed f; snprintf(f.text, sizeof f.text, "%s", t); f.t = T; f.mine = mine; feed.push_back(f); }
static int roomAt(V3 p, float pad); static int towerAt(V3 p);
static void killed(int v, int by) {
    if (!on) return; freeCar(v); dropBody(fighters[v]); const Fighter& t = fighters[v]; char b[64]; static const char* GN[NGUNS] = { "FISTS", "PISTOL", "AK", "SMG", "SHOTGUN", "ROCKET", "SNIPER" };   // (5.0 freeCar: downed at the wheel, out, and the car stops)
    if (by >= 0 && by != v && fighters[by].gun == G_FISTS) fistDowns++; if (firstLandT >= 0 && matchT - firstLandT < 90) earlyDowns++;
    if (by >= 0 && by != v) snprintf(b, sizeof b, "%s  (%s)  %s", fighters[by].name, GN[fighters[by].gun % NGUNS], t.name);
    else if (brw::killing) snprintf(b, sizeof b, "SNIPER WARDEN  %s", t.name);
    else { snprintf(b, sizeof b, "%s WAS TAKEN BY THE FOG", t.name); fogDeaths++; if (getenv("FCF_BRSTATS")) { const Brain& b = brain[v]; fprintf(stderr, "FOG %.0f id %d gun %d to edge %.0f phase %d shrinking %d room %d tower %d up %.0f sp %.1f anchor %.1f goal %.0f veh %d tg %d hp0 %d swim %d wedge %.1f at %.0f %.0f\n", T, v, bestGun(t), flatDist(t.pos, zoneC) - zoneR, phase, (int)shrinking, roomAt(t.pos, 0), towerAt(t.pos), t.pos.y - W.H(t.pos.x, t.pos.z), len(t.vel), b.anchorT, flatDist(t.pos, b.goal), b.veh, b.tg, (int)gnt::in(v), (int)t.swim, b.pinT, t.pos.x, t.pos.z); } }
    addFeed(b, v == 0 || by == 0);
    if (by == 0 && v != 0) { char k[48]; snprintf(k, sizeof k, "YOU DOWNED %s", t.name); say(k, SAY_GOOD, 1.6f); }
    if (mode == 0 && !net && gnt::canTake(v)) { takeAt[v] = matchT + FALL_SHOW + lz::extra(fighters[v]); if (v && mateOf(v) == 0) say("YOUR PARTNER IS DOWN  -  TO THE GAUNTLET", SAY_WARN, 2.6f); return; }   // (5.0 downed once: the gauntlet; 5.6.0 once it has fallen: step)
    if (duos) outForGood(v);
    if (mode == 1) backAt[v] = matchT + DOM_BACK;   // (domination: back in a moment)
    if (v == 0) { myPlaceT = T; tone(160, 0.6f, 0.5f, 2, -60); }
}
static void takeFallen() {   // (5.6.0 the fallen whose moment is up: to the gauntlet, or out if it can't take them now)
    for (int v = 0; v < players; v++) { if (takeAt[v] <= 0 || matchT < takeAt[v]) continue; takeAt[v] = 0;
        if (gnt::take(v)) { char g[64]; snprintf(g, sizeof g, "%s GOES TO THE GAUNTLET", fighters[v].name); addFeed(g, v == 0); }
        else { if (duos) outForGood(v); if (v == 0) { myPlaceT = T; tone(160, 0.6f, 0.5f, 2, -60); } } }
}

// ---- the loot ----
// a crate's contents: a gun (the better crate, the better the odds of a good one), a box of rounds, maybe a medkit or armour
static int towerClimbs = 0, towerLoot = 0, towerNests = 0;   // (tests: storeys climbed; crates opened upstairs; roofs lain on)
// (online, to: the fighter the server gave the crate, if this game runs them: the contents go straight to them; others see it burst)
static void openCrate(Crate& c, Fighter* to = nullptr) {
    c.openT = T; cratesOpened++; if (c.room >= 0) roomOpened++; if (c.high) towerLoot++; if (c.tier == 2) roofOpened++; hear(ws::PICKUP, c.p, 0.9f); hear(ws::DOOR_OPEN, c.p, 0.5f, 1.4f);
    reseed(1000 + (uint32_t)(&c - crates.data()));   // (online: the same contents whoever opens it)
    std::vector<int> kinds; int r = (int)(grng.f() * 100);
    float s = grng.f();   // (the sniper rifle, from Fog City Fury 2.9.9.29: rare in a crate, likelier in a supply drop)
    const bool best = c.supply || c.tier == 2;   // (5.2.1 a roof room's stash: as good as a supply drop, and more)
    int gun = best ? (s < 0.40f ? G_RIFLE : s < 0.65f ? G_SNIPER : s < 0.85f ? G_SMG : G_LAUNCHER)
                       : r < 24 ? G_PISTOL : r < 46 ? G_SMG : r < 66 ? G_SHOTGUN : r < 88 ? G_RIFLE : r < 95 ? G_SNIPER : G_LAUNCHER;
    kinds.push_back(gun); kinds.push_back(D_AMMO);
    if (best) { kinds.push_back(D_ARMOUR); kinds.push_back(D_MED); kinds.push_back(D_AMMO); kinds.push_back(grng.f() < 0.5f ? D_HELMET : D_PANTS); { float a = grng.f(); kinds.push_back(a < 0.5f ? D_GOGGLES : D_HOLO);   /* (5.8.3 the suppressor and IR scope come on the crate's gun instead) */ } }   // (5.6.1 and a piece of armour; 5.7.0 an attachment)
    if (c.tier == 2) { kinds.push_back(D_ARMOUR); kinds.push_back(D_MED); kinds.push_back(grng.f() < 0.5f ? G_LAUNCHER : G_SNIPER); }   // (the climb is worth it: a second gun, more armour, another medkit)
    else { float u = grng.f(); if (u < 0.40f) kinds.push_back(D_MED); else if (u < 0.70f) { static const int PIECE[4] = { D_ARMOUR, D_HELMET, D_BOOTS, D_PANTS }; kinds.push_back(PIECE[(int)(grng.f() * 3.999f)]); } else if (u < 0.79f) { float a = grng.f(); kinds.push_back(a < 0.45f ? D_HOLO : D_GOGGLES); } }   // (6.1 goggles likelier: there are dark buildings)   // (5.6.1 the armour: any of the four; 5.7.1 an attachment in one crate in twenty: a holo most often, the IR scope least)
    if (c.key) kinds.push_back(D_KEY);   // (6.6 the bunkers')
    for (size_t k = 0; k < kinds.size(); k++) {
        float a = c.yaw + 0.6f + k * (2 * (float)M_PI / kinds.size()); V3 p = c.p + V3(sinf(a), 0, cosf(a)) * (c.tier == 2 ? 0.9f : 1.7f); p.y = W.ground(p.x, p.z, c.p.y + 1.0f);   // (5.2.1 in a roof room: inside it)
        if (fabsf(p.y - c.p.y) > 1.5f || solidAt(p + V3(0, 0.8f, 0), false)) { p = c.p; }
        Drop d = { p, kinds[k] }; d.rar = dropRar(d);
        if (kinds[k] < NGUNS) { if (best) d.rar = grng.f() < 0.5f ? R_LEGEND : R_EPIC; else if (c.tier) d.rar = std::max(d.rar, (int)R_RARE); }
        if (net) { if (to) { d.p = to->pos; takeDrop(*to, d); } continue; }
        drops.push_back(d);
    }
    for (int k = 0; k < 18; k++) { V3 dd = norm(V3(grng.r(-1, 1), grng.r(0.3f, 1), grng.r(-1, 1))); spawn(c.p + V3(0, 0.8f, 0), dd * grng.r(2, 6), grng.r(0.4f, 0.8f), 0.12f, 0, c.supply ? V3(4, 1, 0.6f) : V3(3.5f, 2.8f, 0.8f), 1, 1, -4); }
}
static void countRockets() {   // (tests: FCF_LOOTCOUNT, what the match's crates hold)
    if (!getenv("FCF_LOOTCOUNT")) return; const auto kd = drops; const auto kc = crates; const Rng kr = grng; const int o0 = cratesOpened; int launch = 0, boxes = 0, stash = 0; for (size_t i = 0; i < kc.size(); i++) { drops.clear(); stash += crates[i].tier == 2; openCrate(crates[i]); for (const Drop& d : drops) { launch += d.kind == G_LAUNCHER; boxes += d.kind == D_AMMO; } }
    int fa = 0; for (const Drop& d : kd) fa += d.kind == D_AMMO; fprintf(stderr, "LOOT crates %d (%d stashes): launchers %d, ammo %d; ammo on the floor %d; rockets a launcher %d, a box %d\n", (int)kc.size(), stash, launch, boxes, fa, (GUNS[G_LAUNCHER].clip * 2 + 2) / 3, GUNS[G_LAUNCHER].clip); drops = kd; crates = kc; grng = kr; cratesOpened = o0; }
static bool crateFree(V3 p, float gap) {
    if (!land(p) || solidAt(p + V3(0, 1.0f, 0), false) || solidAt(p + V3(0, 0.3f, 0), false)) return false;
    for (const Crate& c : crates) if (flatDist(c.p, p) < gap) return false;
    return true;
}
static bool inRoom(const Room& r, V3 p, float pad) { return r.zone >= 0 && fabsf(p.y - r.door.y) < 2.2f && flatDist(p, r.door) < 40 && inZone(&W.zones[r.zone * 11], p, pad); }
static int roomAt(V3 p, float pad = 0) { for (int i = 0; i < (int)rooms.size(); i++) if (inRoom(rooms[i], p, pad)) return i; return -1; }
static void findRooms() {
    rooms.clear(); g_zoneDark.assign(W.zones.size() / 11, 0); g_zoneEpoch++; darkRooms = 0;
    auto add = [&](V3 door, V3 in, bool tower) { Room r; r.door = door; r.in = in; r.tower = tower; const V3 q = door + in * 1.6f + V3(0, 1, 0); for (size_t z = 0; z + 10 < W.zones.size(); z += 11) if (fabsf(W.zones[z] - q.x) < 40 && fabsf(W.zones[z + 2] - q.z) < 40 && inZone(&W.zones[z], q, 0)) { r.zone = (int)(z / 11); break; } if (r.zone >= 0) rooms.push_back(r); };
    for (size_t i = 0; i + 5 < W.walkIns.size(); i += 6) { const float* w = &W.walkIns[i]; add(V3(w[0], w[1], w[2]), V3(w[3], 0, w[4]), false); }
    for (size_t i = 0; i + 7 < W.walkUps.size(); i += 8) { const float* w = &W.walkUps[i]; add(V3(w[0], w[2], w[1]), V3(w[3], 0, w[4]), true); }
    for (size_t i = 0; i < rooms.size(); i++) if (grng.f() < (rooms[i].tower ? 0.2f : 0.33f) || getenv("FCF_ALLDARK")) {   /* (FCF_ALLDARK: tests) */ rooms[i].dark = true; g_zoneDark[rooms[i].zone] = 1; darkRooms++; }
}
static void layCrates() {
    reseed(1); crates.clear(); roofStash = 0; stashFloat = 0; roomCrates = towerCrates = 0; findRooms();
    // 6.1 in the buildings, one or two to each (it was beside them, out in the street): a clear bit of floor away from the door
    std::vector<int> ord(rooms.size()); for (size_t i = 0; i < ord.size(); i++) ord[i] = (int)i; for (size_t i = ord.size(); i > 1; i--) std::swap(ord[i - 1], ord[(int)(grng.f() * i) % i]);   // (6.1 more buildings than a match can number crates: a different lot of them each time)
    for (int i : ord) { const Room& R = rooms[i]; const float* z = &W.zones[R.zone * 11]; if ((int)crates.size() >= 230) break; int want = (int)rooms.size() > 260 ? 1 : !R.tower && grng.f() < 0.4f ? 2 : 1;
        for (int tries = 0; tries < 60 && want > 0; tries++) { const float lx = grng.r(-1, 1) * std::max(0.0f, z[3] - 0.9f), lz = grng.r(-1, 1) * std::max(0.0f, z[4] - 0.9f); V3 p(z[0] + z[7] * lx + z[9] * lz, R.door.y, z[2] + z[8] * lx + z[10] * lz);
            const V3 v = p - R.door; const float deep = dot(v, R.in), side = fabsf(v.x * R.in.z - v.z * R.in.x); if (deep < 1.8f || (side < 0.9f && deep < 3.5f) || fabsf(W.ground(p.x, p.z, p.y + 0.4f) - p.y) > 0.25f || solidAt(p + V3(0, 0.9f, 0), false)) continue;
            bool ok = true; for (int k = 0; k < 8 && ok; k++) { const float a = k * 0.7854f; for (float h : { 0.35f, 0.9f }) if (W.ctRay(p + V3(0, h, 0), V3(sinf(a), 0, cosf(a)), 0.75f) < 0.74f) ok = false; } if (!ok) continue;   // (not in a desk)
            for (const Crate& c : crates) if (c.room == i && flatDist(c.p, p) < 2.2f) ok = false; if (!ok) continue;
            Crate c; c.p = p; c.yaw = atan2f(-R.in.x, -R.in.z); c.room = i; c.tier = grng.f() < (R.dark ? 0.45f : 0.16f) ? 1 : 0; crates.push_back(c); roomCrates++; want--; } }   // (the dark ones hold better: worth the goggles)
    // 6.1 a tower has two: one in its lobby or on the first floors (laid with the rooms'), one further up, on a floor or the roof, the better the higher
    { std::vector<std::vector<int>> by(W.twrs.size()); for (size_t q = 0; q + 5 < W.towerSpots.size(); q += 6) by[(int)W.towerSpots[q + 5]].push_back((int)q);
      std::vector<int> od(by.size()); for (size_t i = 0; i < od.size(); i++) od[i] = (int)i; for (size_t i = od.size(); i > 1; i--) std::swap(od[i - 1], od[(int)(grng.f() * i) % i]);
      for (int t : od) { if (by[t].empty() || (int)crates.size() >= net::BR_LOOT - 24) continue; const int w = (int)(grng.f() * by[t].size()) % (int)by[t].size(); const float* R = &W.towerSpots[by[t][w]]; const float up = (R[1] - W.twrs[t].fy) / World::TW_F; Crate c; c.p = V3(R[0] - R[3] * 0.4f, R[1], R[2] - R[4] * 0.4f); c.yaw = atan2f(R[3], R[4]); c.high = true; c.tier = up >= 6 ? 2 : grng.f() < 0.3f + 0.1f * up ? 1 : 0; crates.push_back(c); towerCrates++; } }
    // 5.2.1 a stash in every room on a roof (world.h roofRooms), at the back of the room, facing the door
for (size_t q = 0; q + 4 < W.roofRooms.size(); q += 5) { if ((int)crates.size() >= net::BR_LOOT - 12) break;   // (6.1 room for the supply drops: past 384 a crate would have a pick-up's number online)
        const float* R = &W.roofRooms[q];
        Crate c; c.p = V3(R[0] - R[3] * 0.7f, R[1], R[2] - R[4] * 0.7f); c.yaw = atan2f(R[3], R[4]); c.tier = 2; crates.push_back(c); roofStash++; if (fabsf(W.ground(c.p.x, c.p.z, c.p.y + 0.5f) - c.p.y) > 0.4f) stashFloat++; }   // (5.4.1 tests: one with no floor under it)
    // out in the open: the countryside has some too
    for (int tries = 0; tries < 4000 && (int)crates.size() < 300; tries++) {
        V3 p(grng.r(-HALF + 70, HALF - 70), 0, grng.r(-HALF + 70, HALF - 70)); p.y = W.ground(p.x, p.z, W.H(p.x, p.z) + 1.0f);
        if (!crateFree(p, 45)) continue;
        Crate c; c.p = p; c.yaw = grng.r(0, 6.28f); c.tier = grng.f() < 0.25f ? 1 : 0; crates.push_back(c);
    }
}
// medkits and body armour lying about: by the buildings and out in the open (online, numbered from net::BR_LOOT)
static void layLoot() {
    reseed(3); int n = 0, nb = (int)W.boxes.size();
    auto clear = [&](V3 p) { if (!crateFree(p, 6)) return false; for (const Drop& d : drops) if (flatDist(d.p, p) < 20) return false; return true; };
    for (int tries = 0; tries < 6000 && n < 100; tries++) {
        V3 p;
        if (nb && tries % 2 == 0) { const Box& b = W.boxes[(int)(grng.f() * nb) % nb]; if (b.top - b.y0 < 3.0f) continue; float a = grng.r(0, 6.2832f); p = V3(b.cx + cosf(a) * (std::max(b.hx, b.hz) + 2.5f), 0, b.cz + sinf(a) * (std::max(b.hx, b.hz) + 2.5f)); }
        else p = V3(grng.r(-HALF + 70, HALF - 70), 0, grng.r(-HALF + 70, HALF - 70));
        p.y = W.ground(p.x, p.z, W.H(p.x, p.z) + 1.0f); if (!clear(p)) continue;
        static const int LOOT[9] = { D_MED, D_MED, D_MED, D_MED, D_MED, D_ARMOUR, D_HELMET, D_BOOTS, D_PANTS };   // (5.7.1 the attachments rarer: of the hundred, four holo sights, three suppressors, two IR scopes)   // (5.6.1 medkits, the four pieces of armour; 5.7.0 the three attachments)
        Drop d = { p, n % 25 == 12 ? D_HOLO : n % 10 == 9 || (night && n % 50 == 31) ? D_GOGGLES : LOOT[n % 9] }; d.rar = R_COMMON; d.idx = net ? net::BR_LOOT + n : -1; drops.push_back(d); n++;   // (5.8.0 two IR goggles, four at night; 6.2 ten: dark buildings)
    }
    // 6.1 and a gun on the floor of some of the buildings that have no crate: with one crate to a building, a fifth were still bare-handed after two minutes
    { std::vector<uint8_t> has(rooms.size(), 0); for (const Crate& c : crates) if (c.room >= 0) has[c.room] = 1;
      for (int tries = 0; tries < 900 && n < net::BR_SHOP - net::BR_LOOT; tries++) { if (rooms.empty()) break; const int i = (int)(grng.f() * rooms.size()) % (int)rooms.size(); if (has[i]) continue; const Room& R = rooms[i]; V3 p = R.door + R.in * grng.r(2.5f, 4.0f) + V3(R.in.z, 0, -R.in.x) * grng.r(-1.5f, 1.5f); p.y = W.ground(p.x, p.z, R.door.y + 0.5f); if (fabsf(p.y - R.door.y) > 0.3f || solidAt(p + V3(0, 0.6f, 0), false)) continue;
          has[i] = 1; const float u = grng.f(); Drop d = { p, u < 0.4f ? G_PISTOL : u < 0.75f ? G_SMG : G_SHOTGUN }; d.rar = R_COMMON; d.idx = net ? net::BR_LOOT + n : -1; drops.push_back(d); n++; } }
    lootLaid = n;
    // 5.0 the shops sell nothing but keep their stock: a box of rounds on the floor of every shop room at street level
    // (W.zones: middle x y z on the floor, half width and depth, floor, ceiling, ...: 11 each), up to 128 (online, numbered
    // from net::BR_SHOP)
    shopAmmo = 0;
    for (size_t z = 0; z + 10 < W.zones.size() && shopAmmo < 128; z += 11) { const float* Z = &W.zones[z]; V3 c(Z[0], Z[5], Z[2]);
        if (fabsf(Z[5] - W.H(c.x, c.z)) > 2.5f) continue;   // (ground floor only)
        V3 p = c + V3(Z[9], 0, Z[10]) * std::min(1.5f, Z[4] * 0.5f); p.y = W.ground(p.x, p.z, Z[5] + 1.0f);
        Drop d = { p, (int)D_AMMO }; d.rar = R_COMMON; d.idx = net ? net::BR_SHOP + shopAmmo : -1; drops.push_back(d); shopAmmo++; }
}
// ---- 0.62 vehicles: cars parked by the roads, jetskis at the shore. Walk up to one and press GET IN (G). A car you
// drive is the game's own car (player), moved to where that one stood; a jetski, the free roam's (jetski.h), likewise.
// Get out and it stays where you left it. In a car you can still be shot (through it); on a jetski you can shoot back.
// Online each game says which one it is in (BrFoot::veh) and every game draws it with them
enum VehKind { V_CAR, V_SKI };
struct Veh { int kind = V_CAR, type = 0, paint = 0; V3 p; float yaw = 0; int rider = -1; bool wrecked = false; static constexpr float HP = 300; float hp = HP, spin = 0, hurtT = 0; V3 vel; int hitBy = -1; };   // (6.2 hp: brcars.h; vel, spin: shoved)   // rider: the fighter in it, -1 none
static std::vector<Veh> vehs; static int myVeh = -1;   // myVeh: the one we are in (ours, fighters[0])
static int vehRides = 0, vehCars = 0, vehSkis = 0;      // test metrics
static int cliNearVeh = -1;   // --brnearveh K (tests): once you have landed, set down beside vehicle K
static V3 vehStart;   // (tests: where the one you got in stood)
static int carRiderOf(int i) { for (size_t k = 0; k < vehs.size(); k++) if (vehs[k].rider == i) return (int)k; return -1; }
static bool inVehicle(int i) { return on && i >= 0 && carRiderOf(i) >= 0; }
static bool driving(int i) { int k = on ? carRiderOf(i) : -1; return k >= 0 && vehs[k].kind == V_CAR; }
static bool shallow(float x, float z) { float h = W.HW(x, z); return h < -0.5f && h > -1.6f && !W.dry(x, z); }
static void layVehicles() {
    reseed(4); vehs.clear(); myVeh = -1;
    // 5.4.2 (the user: "other vehicles need to be sporadically placed around the map, not parked neatly"; "i want them
    // randomly in the fields etc") left about anyhow: one in four somewhere near a road (beside it to 30 m off), the
    // rest anywhere on open land, fields and all, at any angle; twenty
    // of them (5.0 fourteen, at the road's edge in line with it), for fifty bots. Each where the whole car fits, at
    // street level (not up on a roof), on ground near enough flat, 60 m from the next
    auto fits = [](V3 p, float yaw) { const V3 fw(sinf(yaw), 0, cosf(yaw)), rt(fw.z, 0, -fw.x); const float g = W.ground(p.x, p.z, W.H(p.x, p.z) + 1.0f);
        if (fabsf(g - W.H(p.x, p.z)) > 0.6f) return false;
        for (float u : { -1.7f, 0.0f, 1.7f }) { V3 q = p + fw * u, vv; q.y = g; float imp = 0; if (W.collide(q, vv, 1.25f, imp)) return false; }
        for (int k = 0; k < 4; k++) { const V3 q = p + fw * ((k & 1) ? 2.1f : -2.1f) + rt * ((k & 2) ? 1.0f : -1.0f); if (!land(q) || fabsf(W.ground(q.x, q.z, g + 1.0f) - g) > 0.55f) return false; }
        return true; };
    for (int tries = 0; tries < 3000 && vehCars < 20; tries++) {
        if (W.n <= 0) break; V3 p;
        if (vehCars % 4 == 0) { Car c = player; placeOnGrid(c, grng.f() * W.n, (grng.f() < 0.5f ? -1 : 1) * (ROADW + grng.r(-2.0f, 30.0f))); p = c.pos; }
        else p = V3(grng.r(-HALF + 60, HALF - 60), 0, grng.r(-HALF + 60, HALF - 60));
        if (!land(p) || !overMap(p)) continue; p.y = W.ground(p.x, p.z, W.H(p.x, p.z) + 1.0f);
        const float yaw = grng.r(-(float)M_PI, (float)M_PI); if (!fits(p, yaw)) continue;
        bool near = false; for (const Veh& v : vehs) if (flatDist(v.p, p) < 60) near = true; if (near) continue;
        Veh v; v.kind = V_CAR; v.type = (int)(grng.f() * NBASECARS) % NBASECARS; v.paint = (int)(grng.f() * 7) % 7; v.p = p; v.yaw = yaw; vehs.push_back(v); vehCars++;
    }
    for (int tries = 0; tries < 6000 && vehSkis < 6; tries++) {   // jetskis: in the shallows just off a beach, nose out to sea
        V3 p(grng.r(-HALF + 60, HALF - 60), 0, grng.r(-HALF + 60, HALF - 60)); if (!shallow(p.x, p.z)) continue;
        V3 shore; bool got = false; for (int a = 0; a < 16 && !got; a++) { V3 d(sinf(a * 0.3927f), 0, cosf(a * 0.3927f)); for (float r = 2; r <= 7; r += 1) if (W.HW(p.x + d.x * r, p.z + d.z * r) > 0.1f) { shore = d; got = true; break; } }
        if (!got) continue; bool near = false; for (const Veh& v : vehs) if (flatDist(v.p, p) < 150) near = true; if (near) continue;
        Veh v; v.kind = V_SKI; v.p = p; v.yaw = atan2f(-shore.x, -shore.z); vehs.push_back(v); vehSkis++;
    }
}
static void hideCar() { carHidden = true; player.pos = V3(HALF + 400, -50, HALF + 400); player.vel = V3(); player.vf = 0; }
static bool vehToggle() {   // GET IN / OUT (G): true when it did something here (so G does not also throw a grenade)
    vehActed = false; if (q2Deep(me.pos) || !on || state != RACE || !me.alive || air(0) || me.remote) return false;
    if (myVeh >= 0) {
        Veh& v = vehs[myVeh];
        if (v.kind == V_CAR) {
            if (fabsf(player.vf) > 6 && !player.dead) { say("SLOW DOWN TO GET OUT", SAY_INFO, 1.2f); return vehActed = true; }
            v.p = player.pos; v.yaw = player.yaw; v.rider = -1; myVeh = -1; v.wrecked = player.dead;
            V3 out = player.pos - yawRight(player.yaw) * 2.2f; if (solidAt(out + V3(0, 1, 0), false)) out = player.pos + yawRight(player.yaw) * 2.2f;
            me.on = true; me.pos = V3(out.x, W.ground(out.x, out.z, player.pos.y + 2), out.z); me.vel = V3(); me.lastPos = me.pos; footYaw = player.yaw; footPitch = 0.2f; camInit = false; hideCar();
            tone(420, 0.1f, 0.35f, 2); say("ON FOOT", SAY_INFO, 1.2f); return vehActed = true;
        }
        if (jet::isRiding()) { if (jet::toggle()) { if (!jet::isRiding()) { v.p = jet::pos; v.yaw = jet::yaw; v.rider = -1; myVeh = -1; } return vehActed = true; } }
        return false;
    }
    int best = -1; float bd = 1e9f;
    for (size_t k = 0; k < vehs.size(); k++) { const Veh& v = vehs[k]; if (v.rider >= 0 || v.wrecked) continue; float d = flatDist(me.pos, v.p); if (d < (v.kind == V_CAR ? 3.6f : 3.2f) && d < bd) { bd = d; best = (int)k; } }
    if (best < 0) return false;
    Veh& v = vehs[best];
    if (v.kind == V_CAR) {
        player.type = v.type; player.paint = v.paint; player.pos = v.p; player.yaw = v.yaw; player.vel = V3(); player.vf = 0; player.yawRate = 0; player.steer = 0; player.pitch = player.roll = 0;
        player.dead = false; player.hp = 100; player.boost = 0; carHidden = false;
        me.on = false; footMouseFire = footMouseAds = footAdsNow = false; camInit = false; v.rider = 0; myVeh = best; vehRides++; vehStart = v.p;
        tone(640, 0.1f, 0.35f, 2); say(padUI ? "DRIVING  -  {DPAD} DOWN: GET OUT" : "DRIVING  -  G: GET OUT", SAY_COOL, 1.6f); return vehActed = true;
    }
    jet::placeAt(v.p, v.yaw); if (jet::toggle() && jet::isRiding()) { v.rider = 0; myVeh = best; vehRides++; vehStart = v.p; return vehActed = true; }
    return false;
}
// each frame: you in your car (where the car is, for the others' aim and the fog); out if it is wrecked or you go down
static void stepVehicles() {
    if (cliNearVeh >= 0 && cliNearVeh < (int)vehs.size() && me.alive && me.on && !air(0) && matchT > 74.5f) {   // (just before a test presses G at 75 s)
        const Veh& v = vehs[cliNearVeh]; V3 q = v.kind == V_CAR ? v.p - yawRight(v.yaw) * 2.0f : v.p; if (v.kind == V_SKI) { V3 s; if (jet::shoreBy(v.p, s)) q = v.p + norm(s - v.p) * 1.5f; }
        me.pos = q; me.pos.y = v.kind == V_CAR ? W.ground(q.x, q.z, v.p.y + 2) : std::max(W.ground(q.x, q.z, 3.0f), -0.5f); me.vel = V3(); footYaw = v.yaw; cliNearVeh = -1; }
    if (myVeh < 0) return; Veh& v = vehs[myVeh];
    if (v.kind == V_CAR) {
        if (!me.alive || player.dead) {   // wrecked, or you were shot in it: out you come, where it stopped
            v.p = player.pos; v.yaw = player.yaw; v.rider = -1; v.wrecked = player.dead; myVeh = -1; me.on = true; me.pos = player.pos + V3(0, 0.3f, 0); me.pos.y = W.ground(me.pos.x, me.pos.z, player.pos.y + 2); camInit = false; hideCar();
            if (me.alive) { damageFighter(me, 35, -1, V3(0, 1, 0), true); say("WRECKED", SAY_WARN, 1.6f); }
            return;
        }
        me.pos = player.pos; me.vel = player.vel; me.yaw = player.yaw; v.p = player.pos; v.yaw = player.yaw;
    } else if (!jet::isRiding()) { v.p = jet::pos; v.yaw = jet::yaw; v.rider = -1; myVeh = -1; }   // (off it: thrown, or down)
    else { v.p = jet::pos; v.yaw = jet::yaw; }
}
// a supply drop: somewhere on land inside the next circle, coming down from the sky on its own canopy
static void supplyDrop() {
    for (int tries = 0; tries < 200; tries++) {
        float a = grng.r(0, 6.2832f), r = sqrtf(grng.f()) * std::max(10.0f, nextR * 0.8f); V3 p = nextC + V3(cosf(a) * r, 0, sinf(a) * r);
        p.y = W.ground(p.x, p.z, W.H(p.x, p.z) + 1.0f); if (!crateFree(p, 4)) continue;
        Crate c; c.p = p + V3(0, 260, 0); c.yaw = grng.r(0, 6.28f); c.tier = 1; c.supply = c.falling = true; crates.push_back(c); supplies++;
        say("SUPPLY DROP INCOMING", V3(1, 0.4f, 0.2f), 3); tone(392, 0.3f, 0.5f, 2); tone(523, 0.4f, 0.5f, 2, 0, 0.2f); return;
    }
}

// ---- the zone ----
static V3 pickNext(V3 c, float R, float r) {   // a centre for the next circle: inside the current one, its middle on land
    for (int tries = 0; tries < 300; tries++) {
        float a = grng.r(0, 6.2832f), d = sqrtf(grng.f()) * std::max(0.0f, R - r) * (phase == 0 ? 0.55f : 1.0f); V3 p = c + V3(cosf(a) * d, 0, sinf(a) * d);
        if (land(p) && fabsf(p.x) < HALF - r * 0.5f - 40 && fabsf(p.z) < HALF - r * 0.5f - 40) return p;
    }
    return c;
}
static void beginPhase() {
    reseed(100 + (uint32_t)phase); const Phase& PH = PHASES[std::min(phase, NPHASE - 1)]; zoneFromC = zoneC; zoneFromR = zoneR; nextR = PH.r; nextC = pickNext(zoneC, zoneR, nextR); phaseT = 0; shrinking = false;
    if (nextR <= 120) nav::build(V3(nextC.x, W.ground(nextC.x, nextC.z, W.H(nextC.x, nextC.z) + 1.0f), nextC.z));   // the last circles: the bots find their way round things
    if (phase == 1 || phase == 3) { reseed(200 + (uint32_t)phase); supplyDrop(); }
}
static void burn(float dt, float dmg);
static void stepZone(float dt) {
    const Phase& PH = PHASES[std::min(phase, NPHASE - 1)]; phaseT += dt;
    if (!shrinking && phaseT >= PH.wait) { shrinking = true; phaseT = 0; say("THE FOG IS CLOSING IN", V3(0.6f, 0.75f, 1), 2.5f); tone(196, 0.6f, 0.5f, 1, -30); }
    if (shrinking) {
        float u = clampf(phaseT / PH.shrink, 0, 1); zoneC = zoneFromC + (nextC - zoneFromC) * u; zoneR = zoneFromR + (nextR - zoneFromR) * u;
        if (u >= 1 && phase < NPHASE - 1) { phase++; beginPhase(); }
    }
    burn(dt, PH.dmg);
    shdSite = zoneC; shdRing = zoneR; shdRingTgt = shrinking ? nextR : zoneR;   // (the ring's wall and the map draw these)
}
static void burn(float dt, float dmg) {   // outside the ring: hurt every half second
    fogTick += dt; bool tick = fogTick >= 0.5f; if (tick) fogTick = 0;
    for (int i = 0; i < players; i++) {
        Fighter& f = fighters[i]; if ((!f.on && !driving(i)) || !f.alive || f.remote || hidden(i) || gnt::in(i) || flatDist(upAt(i), zoneC) <= zoneR) { f.ringT = 0; continue; }   // (online: each game burns its own)
        f.ringT += dt; if (tick) damageFighter(f, dmg, -1, V3(), true);
    }
}

// ---- the plane and the drop ----
static void startPlane() {
    reseed(2); float maxH = 0; for (int j = -12; j <= 12; j++) for (int i = -12; i <= 12; i++) maxH = std::max(maxH, W.H(i * 60.0f, j * 60.0f));
    planeY = std::max(320.0f, maxH + 230);
    float a = grng.r(0, 6.2832f), off = grng.r(-260, 260); planeDir = V3(sinf(a), 0, cosf(a)); V3 side(planeDir.z, 0, -planeDir.x);
    planeA = side * off - planeDir * 1180; planeLen = 2360; planeS = 0;
    for (int i = 0; i < players; i++) {   // each bot picks a crate near enough the line to glide to, and jumps when the plane comes level with it
        Air& a2 = air_[i]; a2 = Air(); a2.ph = P_PLANE;
        if (i == 0 && !fighters[0].bot) { if (std::isfinite(footAtX)) a2.ph = P_GROUND; continue; }   // (--footat, tests: there already)
        V3 aim; float s = -1, bestSc = -1e9f;
        for (int tries = 0; tries < 60; tries++) {   // 5.0.2 (the user: "they need to spread out over the map"): of the crates it could reach, the one furthest from where the others already mean to land
            const Crate& c = crates.empty() ? Crate() : crates[(int)(grng.f() * crates.size()) % std::max<size_t>(1, crates.size())];
            if (c.tier == 2 || c.high) continue;   // (5.2.2 not a roof's stash: they land on the roof and cannot get down)
            V3 d = c.p - planeA; float along = dot(d, planeDir), lat = fabsf(dot(d, side));
            if (!(lat < 250 && along > 200 && along < planeLen - 200 && overMap(planeA + planeDir * along))) continue;
            float near = 400; for (int j = 1; j < i; j++) near = std::min(near, flatDist(c.p, air_[j].aim));
            const float sc = std::min(near, 160.0f) + grng.r(0, 25); if (sc > bestSc) { bestSc = sc; aim = c.room >= 0 ? rooms[c.room].door - rooms[c.room].in * 4.0f : c.p; s = along - lat * 0.25f - grng.r(0, 60); }
        }
        if (s < 0) { s = grng.r(500, planeLen - 500); aim = planeA + planeDir * (s + 80); }
        a2.aim = aim; a2.jumpS = s; if (duos && (i & 1) && (i > 1 || fighters[0].bot)) { a2.aim = air_[i - 1].aim + V3(grng.r(-6, 6), 0, grng.r(-6, 6)); a2.jumpS = air_[i - 1].jumpS + grng.r(8, 25); }   // (6.5 a team drops together)
    }
}
static void jump(Fighter& f) {
    if (mine(f) && forceGun > G_FISTS && f.id == 0) { f.ammo[forceGun] = GUNS[forceGun].clip * 20; f.gun = forceGun; f.mag[forceGun] = MAG[forceGun].size; }   // (5.2.2 --gun N, tests: out of the plane with it)
    Air& a = air_[f.id]; a.ph = P_FALL; a.t = 0; f.pos = planePos() - V3(0, 4.5f, 0) - planeDir * 6; f.vel = planeDir * (PLANE_V * 0.35f); f.yaw = planeYaw(); f.air = true;
    if (mine(f)) { footPitch = 0.55f; footYaw = f.yaw; tone(240, 0.5f, 0.4f, 1, 500); rumble(0.3f, 150); }
}
// nearest dry land to p (for anyone who came down in deep water: washed ashore)
static V3 ashore(V3 p) {
    for (float r = 4; r < 400; r += 4) for (int k = 0; k < 24; k++) { float a = k * 0.2618f; V3 q = p + V3(cosf(a) * r, 0, sinf(a) * r); if (land(q) && !solidAt(V3(q.x, W.H(q.x, q.z) + 1, q.z), false)) { q.y = W.ground(q.x, q.z, W.H(q.x, q.z) + 1); return q; } }
    return p;
}
// 5.2.2 on foot, falling from a height (off a roof, a boardwalk, a ladder's top): space opens a canopy
static bool maybeChute(Fighter& f, const FootIn& in) {
    if (!on || state != RACE || f.bot || !mine(f) || f.id < 0 || f.id >= NSLOT) return false; Air& a = air_[f.id]; const bool jumpHit = in.jump && !a.prevJump; a.prevJump = in.jump;
    if (a.ph != P_GROUND || !f.air || f.vel.y > -3 || !jumpHit || f.riding || f.ladder >= 0 || f.swim) return false;
    if (f.pos.y - W.ground(f.pos.x, f.pos.z, f.pos.y) < 8) return false;
    a.ph = P_CHUTE; a.t = 0; a.chuteK = 0; a.cut = false; chuteRedeploys++; hear(ws::WHOOSH, f.pos, 0.9f); hear(ws::CLOTH, f.pos, 1.0f, 0.7f, 0.1f); rumble(0.5f, 200); return true;
}
static void stepAir(Fighter& f, const FootIn& in, float dt) {
    Air& a = air_[f.id]; a.t += dt; bool jumpHit = in.jump && !a.prevJump; a.prevJump = in.jump;
    if (a.ph == P_PLANE) {
        f.pos = planePos(); f.vel = planeDir * PLANE_V; f.yaw = planeYaw();
        bool want = f.bot ? planeS >= a.jumpS : jumpHit; if (duos && f.id == 1 && !fighters[0].bot && fighters[0].alive) want = air_[0].ph != P_PLANE && air_[0].t > 0.35f;   // (6.5 your partner jumps after you)
        if ((want && planeOverMap() && planeS > 200) || planeS > planeLen - 150 || (planeS > planeLen * 0.5f && !planeOverMap())) jump(f);
        return;
    }
    V3 m(in.mx, 0, in.mz); float ml = std::min(1.0f, len(m));
    float g = W.ground(f.pos.x, f.pos.z, f.pos.y), h = f.pos.y - g;
    if (a.ph == P_FALL) {
        float wantVy = -(FALL_V + (DIVE_V - FALL_V) * ml); V3 wantH = m * FALL_H;
        f.vel.y += (wantVy - f.vel.y) * (1 - expf(-1.6f * dt)); f.vel.x += (wantH.x - f.vel.x) * (1 - expf(-1.2f * dt)); f.vel.z += (wantH.z - f.vel.z) * (1 - expf(-1.2f * dt));
        bool early = jumpHit && (a.cut ? a.t > 0.25f && h > 3 : a.t > 1.0f && h < 650);   // (5.2.2 cut away: space, a fresh canopy, any height)
        const float autoH = a.cut ? CHUTE_MIN + 6 : CHUTE_AUTO;   // (after a cut it opens itself only near the ground)
        if (h < autoH || early || (f.bot && h < CHUTE_AUTO + 40)) { if (a.cut) chuteRedeploys++; a.ph = P_CHUTE; a.t = 0; a.chuteK = 0; a.cut = false; hear(ws::WHOOSH, f.pos, 0.9f); hear(ws::CLOTH, f.pos, 1.0f, 0.7f, 0.1f); if (mine(f)) { rumble(0.5f, 200); shake = std::max(shake, 0.3f); } }
    } else {
        // 5.2.2 (the user: "I want the parachute able to be cut and redeployable") space under the canopy cuts it away
        if (jumpHit && a.t > 0.4f && a.chuteK > 0.6f && h > CHUTE_MIN && !f.bot) {
            CutChute c; c.p = f.pos; c.v = V3(f.vel.x * 0.6f, 1.5f, f.vel.z * 0.6f) - yawDir(f.yaw) * 1.2f; c.yaw = f.yaw; c.seed = (uint32_t)(T * 1000) ^ (uint32_t)f.id * 2654435761u; cutChutes.push_back(c); chuteCuts++;
            a.ph = P_FALL; a.t = 0; a.cut = true; f.vel.y = std::min(f.vel.y, -4.0f);
            hear(ws::SLING, f.pos, 0.9f, 1.2f); hear(ws::WHOOSH, f.pos, 0.6f, 1.2f); if (mine(f)) { rumble(0.4f, 90); say("CHUTE CUT  -  SPACE FOR A FRESH ONE", SAY_INFO, 1.6f); }
        }
    }
    if (a.ph == P_CHUTE) {
        a.chuteK = std::min(1.0f, a.chuteK + dt * 2.5f);
        float wantVy = -(CHUTE_V + (CHUTE_DIVE - CHUTE_V) * ml); V3 wantH = m * CHUTE_H;
        if (h < CHUTE_MIN && a.chuteK < 1) wantVy = -CHUTE_V;   // (opened late: it still slows you before the ground)
        f.vel.y += (wantVy - f.vel.y) * (1 - expf(-3.0f * dt)); f.vel.x += (wantH.x - f.vel.x) * (1 - expf(-1.5f * dt)); f.vel.z += (wantH.z - f.vel.z) * (1 - expf(-1.5f * dt));
    }
    if (ml > 0.1f) { float want = atan2f(m.x, m.z); f.yaw = wrapPi(f.yaw + clampf(wrapPi(want - f.yaw), -2.5f * dt, 2.5f * dt)); }
    // 5.2.2 (the user: "need to be able to shoot from the air") falling or under the canopy, the gun in hand fires: the
    // way you look (you turn to it), as on the ground
    f.cd = std::max(0.0f, f.cd - dt); f.sinceShot += dt; f.kick = std::max(0.0f, f.kick - dt * 7);
    if (in.fire && f.gun != G_FISTS && f.cd <= 0 && f.reloadT <= 0 && f.swapT <= 0 && (!usesMag(f) || f.mag[f.gun] > 0)) {
        float ay = mine(f) ? footYaw : f.yaw; f.yaw = ay; f.aim = 1; fireGun(f, ay); airShots++; }
    stepReload(f, dt);
    V3 np = f.pos + f.vel * dt;
    if (h < 40) { V3 hv(f.vel.x, 0, f.vel.z); float imp = 0; V3 q = np; if (W.collide(q, hv, FOOT_R, imp)) { np.x = q.x; np.z = q.z; f.vel.x = hv.x; f.vel.z = hv.z; } }   // walls, low down
    np.x = clampf(np.x, -HALF + 20, HALF - 20); np.z = clampf(np.z, -HALF + 20, HALF - 20);
    float ng = W.ground(np.x, np.z, f.pos.y + 0.5f); f.pos = np; f.stride += dt;
    if (f.pos.y <= ng + 0.02f) {   // down
        f.pos.y = ng; f.vel = V3(); a.ph = P_GROUND; f.air = false; f.landK = 1; f.lastPos = f.pos; landedN++; landAt[f.id] = f.pos; if (firstLandT < 0) firstLandT = matchT;
        // (5.4.0 a bot down in the sea swims for the shore now: showdown.h botSwim. 5.2.2 it was washed ashore)
        hear(ws::LAND, f.pos, 1.0f, 0.9f); if (mine(f)) { rumble(0.4f, 120); footPitch = 0.2f; }
    }
}

// ---- the bots ----
static int wedged = 0, steered = 0, fielded = 0, unpinned = 0, hopsOut = 0; static std::vector<V3> wedgedAt;   // (5.0.5 tests: bots stuck in one place 8 s while wanting to go)
static V3 toward(const Fighter& f, V3 p) { V3 d(p.x - f.pos.x, 0, p.z - f.pos.z); float L = len(d); return L > 0.01f ? d * (1 / L) : V3(); }
// 5.0.5 (the user: "ai is getting stuck in buildings still. they need to be way smarter") off the walking mesh a bot no
// longer walks straight at a wall: it looks a couple of metres ahead along the way it wants, and failing that along ways
// turned further and further to one side (the side it has been going round by, first), and takes the first that is
// clear: no building, no deep water, no step too high. Along a wall that hugs it, round a corner it turns back to the goal
static bool stepClear(V3 from, V3 dir, float dist) {
    if (W.ctRay(from + V3(0, 0.9f, 0), dir, dist) < dist || W.ctRay(from + V3(0, 1.3f, 0), dir, dist) < dist) return false;   // (rocks, trunks, walls and fences: the triangle collider, above a step that can be climbed)
    V3 last = from; for (float t = std::min(0.8f, dist); t <= dist + 0.01f; t += 0.9f) { V3 q = from + dir * t;
        if (W.HW(q.x, q.z) < -0.8f || solidAt(V3(q.x, last.y + 1.0f, q.z), true) || solidAt(V3(q.x, last.y + 1.6f, q.z), true)) return false;
        const float g = footGround(q, last.y + 0.8f); if (g > last.y + 0.8f || g < last.y - 5) return false; last = V3(q.x, g, q.z); }
    return true; }
static V3 steer(Fighter& f, V3 want) {
    Brain& b = brain[f.id]; if (len(want) < 0.5f) return want; if (T - b.steerAt < 0.15f && dot(b.steerDir, want) > -0.2f) return b.steerDir;
    b.steerAt = T; const float a0 = atan2f(want.x, want.z);
    for (int k = 0; k <= 8; k++) for (int sd = 0; sd < (k == 0 || k == 8 ? 1 : 2); sd++) { const int side = sd == 0 ? b.steerSide : -b.steerSide; const float a = a0 + side * k * 0.3927f; V3 d(sinf(a), 0, cosf(a));
        if (!stepClear(f.pos, d, 2.2f)) continue; if (k > 0) { b.steerSide = side; steered++; } b.steerDir = d; return d; }
    b.steerDir = want; return want; }
// 5.0.5 the way to the next circle from anywhere on the island: 2 m cells (an alley between two buildings is one), each holding how many steps it is to the circle
// going round buildings, rocks, walls, deep water and steps over 0.8 m (showdown.h's ring field, the whole island). Built
// when first asked after the circle is picked. Bots running for the circle follow it, so none is left against the far side
// of a building or in a yard with one way out
static const int BF_N = 768; static const float BF_CELL = 2.0f;
static std::vector<uint16_t> bfDist; static V3 bfFor(1e9f, 0, 1e9f); static float bfMs = 0; static int bfBuilds = 0;
static inline bool bfCellOf(V3 p, int& i, int& j) { i = (int)floorf((p.x + HALF) / BF_CELL); j = (int)floorf((p.z + HALF) / BF_CELL); return i >= 0 && j >= 0 && i < BF_N && j < BF_N; }
static inline V3 bfCentre(int i, int j) { return V3(-HALF + (i + 0.5f) * BF_CELL, 0, -HALF + (j + 0.5f) * BF_CELL); }
static std::vector<float> bfG; static std::vector<uint8_t> bfOk; static std::vector<int> bfQ; static size_t bfHead = 0; static int bfStage = 0, bfRow = 0; static float bfStepT = -1; static double bfT0 = 0;
static void bfBuild() {   // (started here, finished a slice a frame by bfStep: no hitch when the circle is picked)
    bfT0 = plat::nowSec(); bfFor = nextC; bfBuilds++; const int N = BF_N * BF_N; bfDist.assign(N, 0xFFFF); bfG.assign(N, 0); bfOk.assign(N, 0); bfQ.clear(); bfQ.reserve(N); bfHead = 0; bfRow = 0; bfStage = 1;
}
static void bfStep() {
    if (bfStage == 0 || bfStepT == T) return; bfStepT = T; const int N = BF_N * BF_N;
    if (bfStage == 1) {   // the ground and what stands on it, 128 rows a frame
        const int r0 = bfRow, r1 = std::min(BF_N, bfRow + 128); bfRow = r1;
        jobs::parallelFor(r1 - r0, 8, [&](int ja, int jb) { for (int j = r0 + ja; j < r0 + jb; j++) for (int i = 0; i < BF_N; i++) {
            const V3 c = bfCentre(i, j); const float h = W.H(c.x, c.z), y = W.ground(c.x, c.z, std::max(h, 0.0f) + 0.6f); const int k = j * BF_N + i;
            bfG[k] = y; bfOk[k] = W.HW(c.x, c.z) >= -0.8f && fabsf(c.x) < HALF - 6 && fabsf(c.z) < HALF - 6 && !solidAt(V3(c.x, y + 1.0f, c.z), false) && !solidAt(V3(c.x, y + 0.5f, c.z), false); } });
        if (bfRow >= BF_N) { bfRow = 0; bfStage = 2; } return; }
    if (bfStage == 2) {   // on a rock: its top; in one: not a cell (96 rows a frame)
        for (int r = 0; r < 96 && bfRow < BF_N; r++, bfRow++) for (int i = 0; i < BF_N; i++) { const int k = bfRow * BF_N + i; if (!bfOk[k]) continue; const V3 c = bfCentre(i, bfRow);
            const float cy = W.ctFloor(c.x, c.z, bfG[k] + 0.8f); if (cy > bfG[k] + 0.8f) bfOk[k] = 0; else if (cy > bfG[k]) bfG[k] = cy; }
        if (bfRow < BF_N) return;
        // 6.1 not through a building: its walls are thin enough to fall between two cells, and it sent people at them. (In one, they go by its door first: viaDoor)
        { auto shut = [&](V3 c, V3 ax, V3 az, float hx, float hz) { const float R = hypotf(hx, hz); int i0, j0, i1, j1; if (!bfCellOf(c - V3(R, 0, R), i0, j0) || !bfCellOf(c + V3(R, 0, R), i1, j1)) return; for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) { const V3 d = bfCentre(i, j) - c; if (fabsf(d.x * ax.x + d.z * ax.z) < hx && fabsf(d.x * az.x + d.z * az.z) < hz) bfOk[j * BF_N + i] = 0; } };
          for (const World::Tower& t : W.twrs) shut(t.O - t.n * (t.D * 0.5f), t.a, t.n, t.A + 0.2f, t.D * 0.5f + 0.2f);
          for (const Room& r : rooms) if (!r.tower) { const float* z = &W.zones[r.zone * 11]; shut(V3(z[0], 0, z[2]), V3(z[7], 0, z[8]), V3(z[9], 0, z[10]), z[3] + 0.3f, z[4] + 0.3f); } }
        const float seedR = std::max(8.0f, nextR * 0.5f);
        for (int k = 0; k < N; k++) if (bfOk[k] && flatDist(bfCentre(k % BF_N, k / BF_N), nextC) < seedR) { bfDist[k] = 0; bfQ.push_back(k); }
        bfStage = 3; return; }
    static const int DI[8] = { 1, -1, 0, 0, 1, 1, -1, -1 }, DJ[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
    for (int budget = 0; budget < 20000 && bfHead < bfQ.size(); budget++, bfHead++) { const int c = bfQ[bfHead], ci = c % BF_N, cj = c / BF_N;   // outward from the circle: n joins if a runner can go from n into c
        for (int d = 0; d < 8; d++) { const int ni = ci + DI[d], nj = cj + DJ[d]; if (ni < 0 || nj < 0 || ni >= BF_N || nj >= BF_N) continue; const int n = nj * BF_N + ni;
            if (!bfOk[n] || bfDist[n] != 0xFFFF || bfG[c] - bfG[n] > 0.75f * (d < 4 ? 1.0f : 1.41f)) continue;
            if (d >= 4 && (!bfOk[cj * BF_N + ni] || !bfOk[nj * BF_N + ci])) continue;   // (no cutting a corner past a wall)
            const V3 a = bfCentre(ni, nj), b2 = bfCentre(ci, cj), m = (a + b2) * 0.5f; const float my = std::max(bfG[c], bfG[n]);
            if (solidAt(V3(m.x, my + 1.0f, m.z), false)) continue;   // (a thin wall between two clear cells)
            V3 dd = b2 - a; const float L = len(dd); if (W.ctRay(V3(a.x, bfG[n] + 1.0f, a.z), dd * (1 / L), L) < L) continue;   // (a rock face, a fence)
            bfDist[n] = (uint16_t)(bfDist[c] + 1); bfQ.push_back(n); } }
    if (bfHead >= bfQ.size()) { bfStage = 0; bfMs = (float)((plat::nowSec() - bfT0) * 1000.0); std::vector<float>().swap(bfG); std::vector<uint8_t>().swap(bfOk); std::vector<int>().swap(bfQ); }
}
static bool bfWay(Fighter& f, V3& dir) {
    if (flatDist(bfFor, nextC) > 0.5f) bfBuild(); bfStep(); if (bfStage != 0) return false;   // (till it is done: round things as before)
    int i, j; if (!bfCellOf(f.pos, i, j)) return false; const uint16_t here = bfDist[j * BF_N + i]; if (here == 0) return false;   // (in a cell that is not one, a wall through its middle: any near it that is)
    struct Cand { uint16_t v; float x, z; }; Cand cs[24]; int nc = 0;   // (the cells two out nearer the circle, nearest first; the first that can be walked to straight from here)
    for (int dj = -2; dj <= 2; dj++) for (int di = -2; di <= 2; di++) { const int ni = i + di, nj = j + dj; if ((!di && !dj) || ni < 0 || nj < 0 || ni >= BF_N || nj >= BF_N) continue;
        const uint16_t v = bfDist[nj * BF_N + ni]; if (v >= here) continue; const V3 c = bfCentre(ni, nj); cs[nc++] = { v, c.x, c.z }; }
    std::sort(cs, cs + nc, [&](const Cand& a, const Cand& b2) { return a.v != b2.v ? a.v < b2.v : (a.x - f.pos.x) * (a.x - f.pos.x) + (a.z - f.pos.z) * (a.z - f.pos.z) < (b2.x - f.pos.x) * (b2.x - f.pos.x) + (b2.z - f.pos.z) * (b2.z - f.pos.z); });
    for (int k = 0; k < nc; k++) { V3 d(cs[k].x - f.pos.x, 0, cs[k].z - f.pos.z); const float L = len(d); if (L < 0.05f) continue; d = d * (1 / L);
        if (k < nc - 1 && !stepClear(f.pos, d, L)) continue; dir = d; fielded++; return true; }
    return false; }
// 6.1 the bots on the stairs (towers.h): which tower a place is in (-1 none), and the way from floor to floor: out to the
// front of the well, up the flight on the one side, round the half landing, up the other; and down the same way back
static int towerAt(V3 p) { for (int bi : W.cell(p.x, p.z)) { const int h = W.hullOf(bi); if (h < 0) continue; const Box& b = W.boxes[bi]; const float dx = p.x - b.cx, dz = p.z - b.cz; if (fabsf(dx * b.ca - dz * b.sa) < b.hx && fabsf(dx * b.sa + dz * b.ca) < b.hz && p.y > W.twrs[h].fy - 0.6f) return h; } return -1; }
#include "brway.h"   // 7.0.1 a way through buildings, doors and windows
static bool towerWay(Fighter& f, V3& to, V3& d) {
    if (W.twrs.empty()) return false; const int h = towerAt(f.pos), ht = towerAt(to);
    if (h < 0) { if (ht >= 0) { const World::Tower& t = W.twrs[ht]; if (to.y > t.fy + 2) to = t.O - t.n * 2.0f + V3(0, t.fy - t.O.y, 0); } return false; }   // (outside: to its lobby first)
    const World::Tower& t = W.twrs[h]; const float F = World::TW_F, y = f.pos.y - t.fy, ty = ht == h ? to.y - t.fy : 0.0f; const int j = (int)floorf((y + 0.4f) / F), K = std::max(0, (int)floorf((ty + 0.4f) / F)); const V3 v = f.pos - t.O; const float s = dot(v, t.a), dd = -dot(v, t.n), c0 = t.D - World::TW_CORE;
    bool well = dd > c0 - 0.1f && s > -5.3f && s < -0.4f; if (WAYS && well && j == K && fabsf(y - j * F) < 0.4f) well = false;   // (7.0.1 only past the foot of them, on its own floor: it was turned back out, came on, and was turned back)
    if (!well && j == K) { if (WAYS) { ways[f.id].inT = T; return false; } if (ht != h) to = t.O + t.n * 2.4f + V3(0, t.fy - t.O.y, 0); return false; }
    auto P = [&](float a, float b) { return t.O + t.a * a - t.n * b; }; V3 want; bool straight = true;
    if (!well) { const float lane = K > j ? -3.9f : -1.7f; if (fabsf(s - lane) > 0.5f || dd < c0 - 1.4f) { want = P(lane, c0 - 0.9f); straight = false; } else want = P(lane, c0 + 1.2f); }
    else { const bool up = ty > y - 0.3f, left = s < -2.8f, end = dd > t.D - 1.6f; if (up) want = !left ? P(-1.7f, c0 - 1.0f) : end ? P(-1.7f, t.D - 1.0f) : P(-3.9f, t.D - 0.9f); else want = left ? P(-3.9f, c0 - 1.0f) : end ? P(-3.9f, t.D - 1.0f) : P(-1.7f, t.D - 0.9f); }
    { static int last[NSLOT]; if (last[f.id] != j) { if (well) towerClimbs++; last[f.id] = j; } }
    const V3 w = toward(f, want); if (!straight) { V3 q = want; q.y = t.fy + j * F; if (wayTo(f, q, d)) return true; } d = straight ? w : steer(f, w); return true;
}
// 6.1 in and out by the door: from outside to the front of it, then straight in; from inside the other way about
static bool viaDoor(Fighter& f, V3 to, V3& d) {
    if (rooms.empty()) return false; static int at[NSLOT], gen = -1; static float atT[NSLOT]; if (gen != W.gen) { gen = W.gen; for (int i = 0; i < NSLOT; i++) { at[i] = -1; atT[i] = -99; } }
    if (fabsf(T - atT[f.id]) > 0.15f) { atT[f.id] = T; at[f.id] = roomAt(f.pos, 0.1f); } const int here = at[f.id], there = roomAt(to); if (here == there || (here >= (int)rooms.size())) return false;
    const Room& r = rooms[here >= 0 ? here : there]; const V3 v = f.pos - r.door, along(r.in.z, 0, -r.in.x); const float deep = dot(v, r.in), side = dot(v, along); V3 want; doorWays++;
    if (here >= 0) want = fabsf(side) > 0.45f && deep > 0.7f ? r.door + r.in * std::min(deep, 1.5f) : r.door - r.in * 2.2f;
    else if (deep > -0.7f && fabsf(side) < 0.7f) want = r.door + r.in * 1.8f;   // (in the doorway)
    else if (fabsf(side) < 0.45f && deep < 0 && deep > -5) want = r.door + r.in * 1.8f; else want = r.door - r.in * 2.4f;
    if (flatDist(f.pos, want) > 30 || (here < 0 && fabsf(f.pos.y - r.door.y) > 2.5f)) return false;   // (still a way off: the usual way, to the front of the door: goTo)
    const V3 w = toward(f, want); d = flatDist(f.pos, r.door) < 3.5f && fabsf(side) < 0.8f ? w : steer(f, w); return true;
}
static V3 doorFor(V3 p) { const int r = roomAt(p); return r >= 0 ? rooms[r].door - rooms[r].in * 2.4f : p; }
// to the circle: by the walking mesh where it is, else by the field, else straight (round what is in the way)
static V3 goCircle(Fighter& f, V3 p) {
    brain[f.id].goal = p; brain[f.id].goalT = T; V3 d; if (towerWay(f, p, d)) return d; if (WAYS) { if (towerAt(f.pos) >= 0 || roomAt(f.pos, 0.1f) >= 0 || brain[f.id].anchorT > 1.5f) ways[f.id].inT = T; if ((T - ways[f.id].inT > 5 && bfWay(f, d)) || wayTo(f, p, d)) return d; }   // (out of doors the circle's own field; in, and a while after coming out, its own way)
    if (viaDoor(f, p, d)) return d;
    if (nav::ok && flatDist(f.pos, nav::site) < nav::HALF_SIZE - 4 && flatDist(p, nav::site) < nav::HALF_SIZE - 4 && nav::way(f.id, f.pos, p, d)) return d;
    if (bfWay(f, d)) return d; return steer(f, toward(f, p)); }
static V3 goTo(Fighter& f, V3 p) {
    brain[f.id].goal = p; brain[f.id].goalT = T;
    V3 d; if (towerWay(f, p, d)) return d; if (WAYS && wayTo(f, p, d)) return d; if (viaDoor(f, p, d)) return d; if (roomAt(f.pos, 0.1f) < 0) p = doorFor(p);
    if (nav::ok && flatDist(f.pos, nav::site) < nav::HALF_SIZE - 4 && flatDist(p, nav::site) < nav::HALF_SIZE - 4 && nav::way(f.id, f.pos, p, d)) return d;
    { Brain& b = brain[f.id]; if (b.anchorT > 3 && bfWay(f, d)) return d; }   // (5.0.5 getting nowhere: out the way the circle's field goes, which leads out of any yard)
    return steer(f, toward(f, p));
}
static bool walkable(V3 from, V3 to) { return !solidAt(to + V3(0, 1.0f, 0), true) && W.HW(to.x, to.z) > -0.8f && flatDist(to, zoneC) < zoneR - 2 && fabsf(W.ground(to.x, to.z, from.y + 0.8f) - from.y) < 1.0f; }
// the Quake bots' circle-strafe (showdown.h q3AttackMove), here kept to open ground inside the fog
static V3 attackMove(Fighter& f, Q3Bot& q, int tg, float dist, FootIn& in, float dt) {
    static const float IDEAL[NGUNS] = { 1.0f, 14, 26, 11, 6, 20, 48 }; float k = dt * 10.0f, ideal = IDEAL[f.gun] * (PLANS && f.gun != G_SNIPER && f.gun != G_LAUNCHER && f.hp > 45 && (fighters[tg].reloadT > 0.4f || fighters[tg].hp + fighters[tg].armour < 45) ? 0.55f : 1.0f) /* 7.0 they are hurt, or caught reloading: in on them */, range = f.gun == G_FISTS ? 0.3f : f.gun == G_SNIPER ? 18.0f : 3.0f;   // (6.1 the sniper rifle had no number here: 0, so it ran right up to them with it)
    V3 fw = toward(f, fighters[tg].pos), back = fw * -1.0f; if (len(fw) < 0.5f) fw = yawDir(f.yaw);
    if (f.gun == G_SNIPER && dist > 25 && q.patience > 0.3f && f.sinceShot > 0.8f && f.hitByT > 1.5f && q.backUntil < T) { in.crouch = true; return V3(); }   // 6.1 a patient one kneels for the shot, and moves between shots
    if (q.crouchUntil < T - 1 && f.gun != G_FISTS) { if (grng.f() < q.jumper * k) { if (q.jumpUntil < T) { in.jump = true; q.jumpUntil = T + 1; } } else if (grng.f() < q.croucher * k) q.crouchUntil = T + q.croucher * 5; }
    if (q.crouchUntil > T) in.crouch = true;
    if (q.skill <= 0.4f) return dist > ideal + range ? fw : dist < ideal - range ? back : V3();
    q.strafeAcc += dt; float change = 0.4f + (1 - q.skill) * 0.2f;
    if (q.strafeAcc > change && grng.f() < 0.065f * k) { f.strafe = -f.strafe; q.strafeAcc = 0; }
    if (grng.f() < 0.1f * k) q.backUntil = T + 0.15f;
    if (f.gun != G_FISTS && dist < ideal * 0.6f && q.backUntil < T) q.backUntil = T + 0.7f + 0.5f * grng.f();   // 5.1.7 (the user: "the bots also run in a circle around each other when close, they need to step back away and re engage") too close: a step back out, then in again
    for (int i = 0; i < 2; i++) {
        V3 mv = V3(fw.z, 0, -fw.x) * (f.strafe * (q.backUntil > T || dist < ideal - range ? 0.35f : 1.0f));   // (backing off: mostly back, not round them)
        if (q.backUntil > T) mv = mv + back; else if (dist > ideal + range) mv = mv + fw; else if (dist < ideal - range) mv = mv + back;
        float ml = len(mv); if (ml > 0.01f) mv = mv * (1 / ml);
        if (walkable(f.pos, f.pos + mv * 1.6f)) return mv * (f.gun == G_FISTS && dist < 1.6f ? 0.2f : 1.0f);
        f.strafe = -f.strafe; q.strafeAcc = 0;
    }
    return dist > ideal + range ? fw : V3();
}
// 6.1 the gun for the distance (it was whichever came last in the list: a shotgun at sixty metres before a rifle)
static int gunFor(const Fighter& f, float d) {
    int best = G_FISTS; float bs = 0; for (int g = G_PISTOL; g < NGUNS; g++) { if (f.ammo[g] + f.mag[g] <= 0 || f.ammo[g] <= 0) continue; float s = 0;
        switch (g) { case G_PISTOL: s = d < 45 ? 0.45f : 0.3f; break; case G_RIFLE: s = d < 12 ? 0.78f : d < 70 ? 1.0f : 0.6f; break; case G_SMG: s = d < 16 ? 1.0f : d < 32 ? 0.76f : d < 45 ? 0.58f : 0.36f; break; case G_SHOTGUN: s = d < 10 ? 1.12f : d < 16 ? 0.74f : 0.1f; break;
            case G_LAUNCHER: s = d < 12 ? 0.0f : d < 50 ? 0.9f : 0.3f; break; default: s = d < 14 ? 0.2f : d < 30 ? 0.62f : 1.1f; }
        if (g == f.gun) s += 0.12f; if (s > bs) { bs = s; best = g; } }
    return best;
}
// 6.2 (the user: "boxes need to have an audible hum when you are near the building they are in") the nearest unopened box, heard
// through walls and floors from about 38 m (one upstairs counts a little further): louder, and its throb quicker, the nearer;
// a better box a higher note. Not up in the air, nor in the gauntlet; faint from a car
static int humFrom = -1;
static void hum() {
    humFrom = -1; const int w = shdSpectate ? shdWatch : 0; if (!on || over() || stage == S_PLANE || w < 0 || w >= NSLOT || !fighters[w].alive || air(w) || gnt::in(w)) return; const V3 ear = earPos(); float bd = 38;
    for (size_t i = 0; i < crates.size(); i++) { const Crate& c = crates[i]; if (c.openT >= 0 || c.falling) continue; const float dx = c.p.x - ear.x, dz = c.p.z - ear.z; if (dx * dx + dz * dz > bd * bd) continue; const float d = sqrtf(dx * dx + dz * dz) + 0.8f * fabsf(c.p.y - ear.y); if (d < bd) { bd = d; humFrom = (int)i; } }
    if (humFrom < 0) return; const Crate& c = crates[humFrom]; const float k = 1 - bd / 38; snd.hum = (0.10f + 0.90f * k * k) * std::min(1.0f, k * 6) * (driving(w) ? 0.4f : 1.0f);
    snd.humF = c.tier == 2 ? 196.0f : c.tier || c.supply ? 165.0f : 131.0f; snd.humB = 0.9f + 3.2f * k * k; V3 d(c.p.x - ear.x, 0, c.p.z - ear.z); const float L = len(d); const float yw = me.on || shdSpectate ? footYaw : player.yaw; snd.humP = L > 1.5f ? clampf(dot(d * (1 / L), V3(-cosf(yw), 0, sinf(yw))), -1, 1) : 0.0f;
}
static float lootValue(const Fighter& f, const Drop& d) {
    if (d.back > 0 || !canTake(f, d)) return 0;
    if (d.kind == D_MED) return f.hp < 35 ? 5.0f : f.hp < 60 ? 3.0f : f.hp < 90 ? 0.8f : 0.0f;
    if (d.kind == D_ARMOUR) return f.armour < 25 ? 1.5f : 0.0f;
    if (d.kind == D_HELMET || d.kind == D_PANTS || d.kind == D_BOOTS || isKit(d.kind)) return 1.1f;   // (5.6.1 canTake says if it is wanted)
    if (d.kind == D_AMMO) { bool low = false, any = false; for (int g = G_PISTOL + 1; g < NGUNS; g++) if (f.ammo[g] > 0) { any = true; if (f.ammo[g] < GUNS[g].clip * 2) low = true; } return !any ? 0.2f : low ? 2.4f : 0.3f; }   // (5.0 rounds matter: short of two magazines, worth a run)
    int best = bestGun(f); return f.ammo[d.kind] > 0 ? 0.3f : d.kind > best || best == G_FISTS ? 2.0f + 0.5f * d.kind : 0.4f;
}
static FootIn thinkCore(Fighter& f, float dt);
// 5.0 enough to fight with: a gun better than the pistol with over half a magazine's worth in all. Short of that, a bot goes shopping first
static bool stocked(const Fighter& f) { int g = bestGun(f); return g > G_PISTOL && f.ammo[g] * 2 > GUNS[g].clip; }

// ---- 5.0 bots in cars: a bot whose goal (a crate, a flag, the safe zone) is far off, with a free car near it that is
// nearer that goal, walks to it and drives there (kinematic: it turns toward the goal, keeps to the ground, slows for
// turns, stops at anything solid). Out again near the goal, when someone is shooting at it or in sight close by, when
// stuck, or at the water's edge. Offline (the host's game online) only; everyone draws the car (BrFoot::veh)
static bool botWantsCar(const Fighter& f, const Brain& b) { if (leadOf(f.id) >= 0) return false;   /* (6.5 not off without its partner) */ return f.bot && !f.remote && f.alive && f.on && !air(f.id) && T - b.goalT < 0.5f && flatDist(f.pos, b.goal) > 170 && b.noCarT <= 0 && (b.tg < 0 || T - b.seenT > 4); }
static void botCarIn(Fighter& f, int k) { Veh& v = vehs[k]; v.rider = f.id; f.on = false; brain[f.id].veh = k; brain[f.id].carStuck = 0; brain[f.id].carSpd = 0; brain[f.id].driveT = 0; { Brain& b = brain[f.id]; b.carHead = v.yaw; b.carTurn = 0; b.carEvalT = 0; b.carRevT = 0; b.carSlowT = 0; b.carClear = 99; b.carBest = 1e9f; b.carProgT = 0; b.carRevN = 0; } botDrives++; sfx(v.p, 640, 0.1f, 0.3f, 2); }
static void botCarOut(Fighter& f) {
    Brain& b = brain[f.id]; int k = b.veh; b.veh = -1; b.noCarT = 12; if (k < 0 || k >= (int)vehs.size()) { f.on = true; return; }
    Veh& v = vehs[k]; if (v.rider == f.id) v.rider = -1; V3 side(cosf(v.yaw), 0, -sinf(v.yaw)); V3 out = v.p + side * 2.3f; if (solidAt(out + V3(0, 1, 0), false)) out = v.p - side * 2.3f;
    f.on = true; f.pos = V3(out.x, W.ground(out.x, out.z, v.p.y + 2), out.z); f.lastPos = f.pos; f.vel = V3(); f.yaw = v.yaw;
}
static void freeCar(int v) { if (v > 0 && brain[v].veh >= 0 && brain[v].veh < (int)vehs.size() && vehs[brain[v].veh].rider == v) { vehs[brain[v].veh].rider = -1; brain[v].veh = -1; fighters[v].on = true; } }
// 5.4.1 (the user: "bots also need to drive better, lol": 53 of 60 drives ended stuck against something) how far a car
// can go from p along dir before a wall, the water, a drop or the map's edge (its middle and both sides, every 1.5 m)
static float carClearAlong(V3 p, V3 dir, float look) {
    float gy = p.y;
    for (float d = 1.5f; d <= look; d += 1.5f) { const V3 c = p + dir * d; const float g = W.ground(c.x, c.z, gy + 1.6f);
        if (!overMap(c) || W.HW(c.x, c.z) < 0.4f || fabsf(g - gy) > 1.3f) return d - 1.5f;
        for (const Veh& o : vehs) if (o.kind == V_CAR && fabsf(o.p.x - c.x) < 3 && fabsf(o.p.z - c.z) < 3 && flatDist(o.p, p) > 1.0f && flatDist(o.p, c) < 2.9f && fabsf(o.p.y - g) < 2) return d - 1.5f;   // (6.2 another car)
        { V3 q(c.x, g, c.z), vv; float imp = 0; if (W.collide(q, vv, 1.65f, imp) || solidAt(V3(c.x, g + 1.0f, c.z), false)) return d - 1.5f; }   // (what the car itself would hit: the same test, a little wider)
        gy = g; }
    return look;
}
static FootIn botCar(Fighter& f, float dt) {   // the step of a bot that is driving: the car moves, the bot rides in it
    FootIn in; Brain& b = brain[f.id]; Veh& v = vehs[b.veh];
    const bool threat = (f.hitBy >= 0 && f.hitByT < 2) || (b.tg >= 0 && T - b.seenT < 0.5f && flatDist(f.pos, fighters[b.tg].pos) < 45);
    const float dg = flatDist(v.p, b.goal);
    if (flatDist(b.goal, nextC) > nextR && flatDist(v.p, nextC) > nextR * 0.8f) b.goal = nextC;   // 5.0.5 (the user: "Bots just sit in cars and don't drive") it drives on to where it got in for, or to the circle
    b.goalT = T; b.driveT += dt;
    if (dg < b.carBest - 8) { b.carBest = dg; b.carProgT = 0; } else b.carProgT += dt;
    const bool stuck = b.carRevN >= 4 || b.carProgT > 14;
    if (!f.alive || v.wrecked || (threat && (v.hp < 190 || fabsf(b.carSpd) < 6)) || dg < 28 || stuck || b.driveT > 75) { if (dg < 28) carArrived++; else if (stuck || b.driveT > 75) carBails++; botCarOut(f); return in; }
    carDriveT += dt;
    const V3 fw(sinf(v.yaw), 0, cosf(v.yaw)); const float spd = b.carSpd;
    // a few times a second it picks a heading: the way to the goal, as clear as it can see ahead, on the road if there is
    // one, without swinging round much
    if ((b.carEvalT -= dt) <= 0 && b.carRevT <= 0) { b.carEvalT = 0.2f;
        const float look = clampf(10 + fabsf(spd) * 1.3f, 12, 36), want = atan2f(b.goal.x - v.p.x, b.goal.z - v.p.z); float best = -1e9f, bestA = v.yaw, bestC = 0;
        for (int k = -8; k <= 9; k++) { const float a = k == 9 ? want : wrapPi(v.yaw + k * 0.2f); if (k == 9 && fabsf(wrapPi(want - v.yaw)) > 1.7f) continue;
            const V3 d(sinf(a), 0, cosf(a)); const float c = carClearAlong(v.p, d, look), ahead = std::min(c, 12.0f); const V3 r = v.p + d * ahead;
            const float sc = dot(d, V3(sinf(want), 0, cosf(want))) * 1.0f + (c / look) * 1.8f + clampf(1 - W.RD(r.x, r.z) / 14, 0, 1) * 0.35f - fabsf(wrapPi(a - v.yaw)) * 0.18f - (c < 7 ? 2.0f : 0.0f);
            if (sc > best) { best = sc; bestA = a; bestC = c; } }
        b.carHead = bestA; b.carClear = bestC; }
    // held up (a wall, a tree, a car in the way): back out, swinging the other way, then try again
    if (b.carRevT <= 0 && (b.carStuck > 0.5f || (b.carClear < 3.5f && fabsf(spd) < 1.5f))) { if ((b.carSlowT += dt) > 0.6f) { b.carRevT = 1.4f; b.carRevN++; carReverses++; b.carSlowT = 0; b.carStuck = 0; } }
    else b.carSlowT = 0;
    float top, steer;
    if (b.carRevT > 0) { b.carRevT -= dt; top = -5.5f; steer = -clampf(wrapPi(b.carHead - v.yaw), -1, 1) * 1.0f; if (b.carRevT <= 0) b.carEvalT = 0;
        if (carClearAlong(v.p, fw * -1.0f, 4.5f) < 3) { b.carRevT = 0; b.carEvalT = 0; } }   // (nothing behind it to back into)
    else { const float err = wrapPi(b.carHead - v.yaw); steer = clampf(err * 1.6f, -1, 1);
        top = clampf(dg * 0.35f, 9, 24); top = std::min(top, sqrtf(2 * 9.0f * std::max(0.0f, b.carClear - 4.0f)) + 2.0f);   // (slow enough to stop short of what is ahead)
        if (fabsf(err) > 0.5f) top *= clampf(1.25f - fabsf(err) * 0.7f, 0.35f, 1.0f); }   // (and for a sharp turn)
    b.carSpd += clampf(top - b.carSpd, (b.carSpd > top ? -14.0f : -6.0f) * dt, (top > b.carSpd && b.carSpd >= 0 ? 6.5f : 9.0f) * dt);
    const float rate = std::min(1.35f, 0.12f * fabsf(b.carSpd) + 0.05f);   // (a car turns as it rolls: not on the spot)
    b.carTurn += (steer * rate * (b.carSpd >= 0 ? 1.0f : -1.0f) - b.carTurn) * std::min(1.0f, 7 * dt); v.yaw = wrapPi(v.yaw + b.carTurn * dt);   // (7.0 the wheel turned, not snapped over)
    const V3 fw2(sinf(v.yaw), 0, cosf(v.yaw)), np = v.p + fw2 * (b.carSpd * dt);
    if (W.HW(np.x, np.z) < 0.4f || !overMap(np)) { b.carSpd = 0; b.carStuck += dt * 2; }   // (the water's edge: no further)
    else { V3 q = np, vel = fw2 * b.carSpd; float imp = 0; if (W.collide(q, vel, 1.5f, imp)) { b.carSpd *= 0.3f; b.carStuck += dt; carHits++; } else b.carStuck = std::max(0.0f, b.carStuck - dt * 0.5f); v.p = V3(q.x, W.ground(q.x, q.z, v.p.y + 1.5f), q.z); }
    f.pos = v.p; f.yaw = v.yaw; f.vel = fw2 * b.carSpd; f.lastPos = f.pos;
    return in;
}
// 0.67 Fog City Fury 4's world is solid everywhere on foot (rocks, trunks, props): a bot that has not moved for a while
// jumps; stuck three times running, it leaves the crate it was going for (for 12 s) and picks another
static FootIn think(Fighter& f, float dt) {
    if (gnt::in(f.id)) return gnt::think(f, dt);   // (5.0 in the gauntlet)
    Brain& b = brain[f.id]; b.noCarT = std::max(0.0f, b.noCarT - dt);
    if (b.veh >= 0 && b.veh < (int)vehs.size() && vehs[b.veh].rider == f.id) return botCar(f, dt);   // (5.0 driving)
    FootIn in = thinkCore(f, dt); b.jumpT = std::max(0.0f, b.jumpT - dt); b.skipT = std::max(0.0f, b.skipT - dt);
    if (!net || !f.remote) {   // (5.0 a car to the goal: the nearest free one within 70 m, not out of the way)
        if (b.veh >= 0 && (b.veh >= (int)vehs.size() || vehs[b.veh].rider >= 0 || vehs[b.veh].wrecked || !botWantsCar(f, b))) b.veh = -1;
        const bool upIn = towerAt(f.pos) >= 0; if (upIn && b.veh >= 0) b.veh = -1;   // 7.0 out of the building first: it walked straight at the car, into the wall, till the fog had it
        if (b.veh < 0 && !upIn && botWantsCar(f, b) && fmodf(T + f.id * 0.13f, 1.0f) < dt * 1.5f) { float bd = flatDist(f.pos, b.goal) > 300 ? 110.0f : 70.0f;   /* (5.4.2 cars out in the fields now: further for a long way) */
            for (size_t k = 0; k < vehs.size(); k++) { const Veh& v = vehs[k]; if (v.kind != V_CAR || v.rider >= 0 || v.wrecked) continue; float d = flatDist(f.pos, v.p); if (d < bd && flatDist(v.p, b.goal) < flatDist(f.pos, b.goal) + 30) { bd = d; b.veh = (int)k; } } }
        if (b.veh >= 0) { const Veh& v = vehs[b.veh]; if (flatDist(f.pos, v.p) < 3.4f) { botCarIn(f, b.veh); return FootIn(); }
            const V3 g0 = b.goal; V3 d = goTo(f, v.p); b.goal = g0; in.mx = d.x; in.mz = d.z; in.sprint = true; f.wantMove = true; } }
    if (b.jumpT > 0) in.jump = true;
    // getting no nearer the crate it is going for (pressed against something, or it is out of reach): leave it for 20 s
    const bool forCrate = b.crate >= 0 && b.crate < (int)crates.size(), forDrop = !forCrate && b.drop >= 0 && b.drop < (int)drops.size();   // (5.0.5 and a pick-up the same: one behind a wall was a bot stood at the wall)
    if ((forCrate || forDrop) && f.alive && !air(f.id) && b.tg < 0) { const V3 at = forCrate ? crates[b.crate].p : drops[b.drop].p; const int key = forCrate ? b.crate : 100000 + b.drop;
        float d = flatDist(f.pos, at) + fabsf(f.pos.y - at.y);
        if (b.progFor != key) { b.progFor = key; b.progBest = d; b.progT = 0; }
        else if (d < b.progBest - 1.5f) { b.progBest = d; b.progT = 0; }
        else if ((b.progT += dt) > (T - ways[f.id].useT < 0.5f && !ways[f.id].none ? 26 : forCrate && crates[b.crate].high ? 30 : forCrate && crates[b.crate].room >= 0 ? 11 : 4)) {   // (6.1 round to the door first: longer)
             if (forCrate) { b.skipCrate = b.crate; b.skipT = 20; } b.skipAt[b.skipN % 4] = at; b.skipUntil[b.skipN % 4] = T + 45; b.skipN++; b.crate = b.drop = -1; b.lootT = 0; b.progFor = -1; b.jumpT = 0.25f;
            float an = grng.r(0, 6.2832f); b.wander = f.pos + V3(cosf(an), 0, sinf(an)) * 25.0f; b.wanderT = 3; }
    } else b.progFor = -1;
    return in;
}
// 5.0.2 is that crate (or pick-up) already some nearer bot's goal?
static bool claimed(int me2, int crate, int drop, float d) {
    for (int j = 1; j < players; j++) { if (j == me2 || !fighters[j].alive || !fighters[j].bot || gnt::in(j)) continue; const Brain& o = brain[j];
        if ((crate >= 0 && o.crate == crate) || (drop >= 0 && o.drop == drop)) { V3 p = crate >= 0 ? crates[crate].p : drops[drop].p; if (flatDist(fighters[j].pos, p) < d) return true; } }
    return false;
}
// 5.2.3 (the user: "The AI needs to be smarter") cover: a spot within 12 m it can stand on, as level as where it is,
// from where the foe at th cannot be seen (nor see it), the nearest such, and not toward them
static int hunts = 0, turns = 0, unseen = 0;   // (6.7 tests: gone to see about a shot; turned to a noise; somebody in the clear it was not looking at)
static int coverRuns = 0, domRoles[3] = {}; static float domRoleT = -1;   // (tests: runs to cover; domination: defenders, attackers, second attackers)
static bool findCover(const Fighter& f, V3 th, V3& out) {
    const V3 aw = toward(f, th) * -1.0f; float best = 1e9f; bool ok = false;
    for (float r : { 4.0f, 7.0f, 10.0f, 12.5f }) for (int k = 0; k < 16; k++) { const float a = k * 0.3927f; const V3 d(sinf(a), 0, cosf(a)); V3 q = f.pos + d * r;
        const float g = W.ground(q.x, q.z, f.pos.y + 1.0f); if (fabsf(g - f.pos.y) > 1.5f || !land(q) || W.HW(q.x, q.z) < -0.5f) continue; q.y = g;
        if (solidAt(q + V3(0, 1.0f, 0), true) || solidAt(q + V3(0, 0.4f, 0), true)) continue;
        if (canSee(q + V3(0, 1.45f, 0), th + V3(0, 1.4f, 0), false)) continue;   // (they would still see it there)
        const float sc = r - 3.0f * dot(d, aw); if (sc < best) { best = sc; out = q; ok = true; } }   // (nearer, and away from them, first)
    return ok;
}
// 6.1 (the user: "the bots need to camp and hide when sniping, not all the time but have it as a skill") a nest: within 40 m,
// inside the next circle, something solid close by on several sides of it and a long clear view on some other; a low wall to
// duck behind and higher ground are better. yaw: the longest view, the circle's side of it first
static int camps = 0, campShots = 0, campMoves = 0; static float campSecs = 0; static const bool cliSnipers = getenv("FCF_SNIPERS") != nullptr;   // (tests: camps taken up, shots from them, left after being found or having shot; everyone given the rifle)
static bool findNest(const Fighter& f, V3 notBy, V3& out, float& yaw) {
    struct C { V3 p; float s; }; std::vector<C> cs; auto clear = [](V3 o, V3 d, float m) { return std::min(rayWorld(o, d, m, false), W.ctRay(o, d, m)); };
    const bool next = nextR > 25; const V3 zc = next ? nextC : zoneC; const float zr = next ? nextR - 10 : zoneR - 8;
    for (float r : { 5.0f, 12.0f, 20.0f, 30.0f, 40.0f }) for (int k = 0; k < 14; k++) { const float a = k * 0.4488f + r; V3 q = f.pos + V3(sinf(a), 0, cosf(a)) * r;
        if (flatDist(q, zc) > zr || !land(q) || W.HW(q.x, q.z) < 0.3f || flatDist(q, notBy) < 18 || W.RD(q.x, q.z) < ROADW + 1) continue;
        const float g = W.ground(q.x, q.z, f.pos.y + 1.0f); if (fabsf(g - f.pos.y) > 8 || fabsf(g - W.H(q.x, q.z)) > 1.2f) continue; q.y = g;
        if (solidAt(q + V3(0, 1.0f, 0), true) || solidAt(q + V3(0, 0.4f, 0), true)) continue;
        bool taken = false; for (int i = 1; i < players; i++) if (i != f.id && fighters[i].alive && brain[i].campT > 0 && flatDist(brain[i].nest, q) < 12) taken = true; if (taken) continue;
        int hid = 0; float low = 0; for (int j = 0; j < 12; j++) { const float b = j * 0.5236f; const V3 d(sinf(b), 0, cosf(b)); const bool hi = clear(q + V3(0, 1.4f, 0), d, 3.5f) < 3.4f; if (hi) hid++; else if (clear(q + V3(0, 0.6f, 0), d, 2.5f) < 2.4f) low = 2.5f; }
        if (hid < 3 || hid > 10) continue; cs.push_back({ q, hid + low + (g - f.pos.y) * 0.35f - r * 0.06f }); }
    for (size_t t = 0; t < W.twrs.size(); t++) { const World::Tower& w = W.twrs[t]; if (w.N > 9 || w.look == World::LK_HOME || flatDist(w.O, f.pos) > 65) continue; const float in = World::towerIn(w, w.N);   // (6.1 a roof: at its front edge, behind the parapet; a pitched one has no view)
        for (float q : { -0.5f, 0.5f }) { V3 p = w.O + w.a * (q * (w.A - in)) - w.n * (in + 0.85f); p.y = w.fy + w.N * World::TW_F; if (flatDist(p, zc) > zr || flatDist(p, notBy) < 18 || solidAt(p + V3(0, 1.2f, 0), false) || fabsf(W.ground(p.x, p.z, p.y + 0.5f) - p.y) > 0.3f) continue; cs.push_back({ p, 9.0f + w.N * 0.3f - flatDist(w.O, f.pos) * 0.05f }); } }
    std::sort(cs.begin(), cs.end(), [](const C& a, const C& b) { return a.s != b.s ? a.s > b.s : a.p.x < b.p.x; });
    float best = -1e9f; for (size_t i = 0; i < cs.size() && i < 6; i++) { const V3 q = cs[i].p, in = norm(V3(zc.x - q.x, 0, zc.z - q.z) + V3(0.01f, 0, 0)); int lng = 0; float by = 0, bs = -1;
        for (int j = 0; j < 12; j++) { const float b = j * 0.5236f; const V3 d(sinf(b), 0, cosf(b)); const float L = clear(q + V3(0, 1.4f, 0), d, 80); if (L > 40) lng++; const float s = L * (1 + 0.35f * dot(d, in)); if (s > bs) { bs = s; by = b; } }
        if (!lng) continue; const float s = cs[i].s + std::min(lng, 3) * 1.3f; if (s > best) { best = s; out = q; yaw = by; } }
    return best > -1e8f;
}
static void leaveNest(Brain& b, float cd) { if (b.campT <= 0) return; b.campT = 0; b.campCD = cd; b.nestWas = b.nest; b.nestIn = false; }
#include "brplan.h"   // 7.0 the bots' battle plans
static FootIn thinkCore(Fighter& f, float dt) {
    FootIn in; Air& a = air_[f.id]; Brain& b = brain[f.id];
    if (!on || stage == S_OVER || !f.alive || a.ph == P_PLANE) return in;
    if (a.ph != P_GROUND) {   // gliding to the spot it chose
        if (const int m = leadOf(f.id); m == 0) a.aim = fighters[0].pos + V3(5, 0, 4);   // (6.5 or to wherever you are going)
        V3 d(a.aim.x - f.pos.x, 0, a.aim.z - f.pos.z); float L = len(d); if (L > 3) { d = d * (1 / L); float k = clampf(L / 25, 0, 1); in.mx = d.x * k; in.mz = d.z * k; }
        return in;
    }
    V3 eye = f.pos + V3(0, 1.45f, 0);
    b.stuckT += dt; if (b.stuckT > 0.6f) {
        if (T - ways[f.id].useT < 0.7f) b.stuckN = 0;   // (7.0.1 it is on a way, which sees to it)
        else if (f.wantMove && flatDist(f.pos, b.last) < 0.4f) {
            f.strafe = -f.strafe; b.sideT = 0.9f; b.jumpT = 0.25f;
            if (++b.stuckN >= 3) { if (b.crate >= 0) { b.skipCrate = b.crate; b.skipT = 12; } b.crate = b.drop = -1; b.lootT = 0; b.stuckN = 0; float an = grng.r(0, 6.2832f); b.wander = f.pos + V3(cosf(an), 0, sinf(an)) * 25.0f; b.wanderT = 3; }
        } else b.stuckN = 0;
        b.last = f.pos; b.stuckT = 0; }
    if (flatDist(f.pos, b.pinAt) > 0.15f || !f.wantMove) { b.pinAt = f.pos; b.pinT = 0; }   // 5.0.5 caught in something (a rock, a tree, a gap it fell into) and not moving at all for its trying: out, to the nearest clear spot
    else if ((b.pinT += dt) > 2.5f) { b.pinT = 0; for (float r = 1.0f; r <= 6.0f; r += 1.0f) { bool done = false; for (int k = 0; k < 12 && !done; k++) { const float a = k * 0.5236f; V3 q = f.pos + V3(sinf(a), 0, cosf(a)) * r; const float g = footGround(q, f.pos.y + 1.0f);
            if (g < f.pos.y - 3 || g > f.pos.y + 1.0f || W.HW(q.x, q.z) < -0.8f || solidAt(V3(q.x, g + 1.0f, q.z), true) || solidAt(V3(q.x, g + 0.4f, q.z), true) || W.ctRay(V3(q.x, g + 0.3f, q.z), V3(0, 1, 0), 1.6f) < 1.6f) continue;
            int ci, cj; if (bfStage == 0 && !bfDist.empty() && bfCellOf(q, ci, cj) && bfDist[cj * BF_N + ci] == 0xFFFF) continue;
            f.pos = V3(q.x, g, q.z); f.lastPos = f.pos; f.vel = V3(); unpinned++; done = true; } if (done) break; } b.pinAt = f.pos; }
    // 5.2.2 stuck 4 s on a roof with no way down it can find (the canopy brought it there): over the parapet at the
    // nearest edge toward where it wants to go, and down on a canopy
    if (b.anchorT > (towerAt(f.pos) >= 0 ? 12 : 4) && f.wantMove && !f.air && f.pos.y - W.H(f.pos.x, f.pos.z) > 6 && air_[f.id].ph == P_GROUND) {
        const float ga = atan2f(b.goal.x - f.pos.x, b.goal.z - f.pos.z); bool done = false;
        for (int k = 0; k < 16 && !done; k++) { const float a = ga + ((k & 1) ? 1 : -1) * ((k + 1) / 2) * 0.3927f; const V3 d(sinf(a), 0, cosf(a));
            for (float r = 1.5f; r <= 12 && !done; r += 0.5f) { const V3 q = f.pos + d * r; const float gq = W.ground(q.x, q.z, f.pos.y + 0.5f);
                if (gq > f.pos.y + 1.6f) break;   // (a wall higher than the parapet: not that way)
                if (gq < f.pos.y - 4 && !solidAt(V3(q.x, f.pos.y + 1.0f, q.z), true)) { f.pos = V3(q.x, f.pos.y + 0.6f, q.z); f.lastPos = f.pos; f.vel = d * 2; f.air = true;
                    Air& a2 = air_[f.id]; a2.ph = P_CHUTE; a2.t = 0; a2.chuteK = 0.5f; a2.cut = false; roofEscapes++; b.anchor = f.pos; b.anchorT = 0; done = true; } } }
    }
    // 6.0 hopping on the spot for 5 s (between a tree and a wall, on a ledge it slides back off): the rule above never sees it,
    // for each hop moves it a little, and a bot could be there for minutes. Out to clear ground that the island's field
    // reaches, nearer the way on if there is any, a little further off each time; no further than a step while you look on
    if (b.anchorT > 5 && b.outAt < T - 2.5f && f.wantMove && bfStage == 0 && !bfDist.empty() && air_[f.id].ph == P_GROUND && f.pos.y - W.H(f.pos.x, f.pos.z) < 4) {
        if (flatDist(f.pos, b.outPos) > 12) b.outN = 0; b.outPos = f.pos; b.outAt = T; b.outN++;
        int ci, cj; const int here = bfCellOf(f.pos, ci, cj) ? bfDist[cj * BF_N + ci] : 0xFFFF; const bool seen = me.alive && flatDist(me.pos, f.pos) < 60 && canSee(me.pos + V3(0, 1.5f, 0), f.pos + V3(0, 1.2f, 0), false);
        const float r0 = seen ? 1.0f : 1.0f + 1.5f * std::min(b.outN, 5), r1 = seen ? 3.0f : r0 + 5; V3 to; float best = 1e9f;
        for (float r = r0; r <= r1; r += 1.0f) for (int k = 0; k < 16; k++) { const float a = k * 0.3927f; const V3 q = f.pos + V3(sinf(a), 0, cosf(a)) * r; if (!bfCellOf(q, ci, cj) || bfDist[cj * BF_N + ci] == 0xFFFF) continue;
            const float g = footGround(q, W.H(f.pos.x, f.pos.z) + 1.5f); if (fabsf(g - W.H(f.pos.x, f.pos.z)) > 3 || W.HW(q.x, q.z) < -0.8f || solidAt(V3(q.x, g + 1.0f, q.z), true) || solidAt(V3(q.x, g + 0.4f, q.z), true) || W.ctRay(V3(q.x, g + 0.3f, q.z), V3(0, 1, 0), 1.6f) < 1.6f) continue;
            const float sc = r + (here == 0xFFFF ? 0 : clampf((float)bfDist[cj * BF_N + ci] - here, -4, 8)); if (sc < best) { best = sc; to = V3(q.x, g, q.z); } }
        if (best < 1e8f) { f.pos = to; f.lastPos = to; f.vel = V3(); hopsOut++; }
    }
    if (flatDist(f.pos, b.anchor) + 1.5f * fabsf(f.pos.y - b.anchor.y) > 4 || !f.wantMove || T - b.goalT > 0.5f || flatDist(f.pos, b.goal) < 6) { b.anchor = f.pos; b.anchorT = 0; } else if ((b.anchorT += dt) > 8) { wedged++; b.anchor = f.pos; b.anchorT = 0; if (wedgedAt.size() < 40) wedgedAt.push_back(f.pos); }
    b.sideT = std::max(0.0f, b.sideT - dt);
    // who to fight: whoever is shooting at it, else the nearest in sight (looked for a few times a second, not every step)
    b.scanT -= dt;
    if (b.scanT <= 0) {
        const float looking = T < b.lookT ? b.lookY : f.yaw + (b.tg < 0 ? 0.7f * sinf(T * 0.9f + f.id * 1.7f) : 0.0f);   // 6.7 it looks where it faces, and about it as it goes; to a noise, for a second
        b.scanT = 0.22f + 0.03f * (f.id % 5); int best = -1; const bool nested = b.campT > 0 && b.nestIn; float bd = nested ? (b.plan == PL_AMBUSH ? 45.0f : f.gun == G_SNIPER ? 135.0f : 90.0f) : SIGHT * (mode == 0 ? 0.5f + 0.5f * clampf((matchT - 90) / 200, 0, 1) : 1.0f);   /* 6.2 early on they are looting, not hunting: they start on someone only close by */   // (6.1 in its nest it watches further out)
        for (int i = 0; i < players; i++) {
            const Fighter& o = fighters[i]; if (i == f.id || (!o.on && !driving(i)) || !o.alive || air(i) || ally(f.id, i)) continue; float d = flatDist(f.pos, o.pos);
            if (d > 7 && d < bd && !(f.bag & 8) && darkRooms) { const int r = roomAt(o.pos); if (r >= 0 && rooms[r].dark) continue; }   // (6.1 nobody sees far into a dark room without goggles)
            if (d < bd && fabsf(o.pos.y - f.pos.y) < 30) { if (!(i == b.tg && T - b.seenT < 2.5f) && !sense::sees(f.pos, looking, o.pos, bd)) { unseen++; continue; } if (d > 7 && inGrass(o)) { sense::hidden++; continue; } if (d < 3 || canSee(eye, tgtPos(i), true)) { bd = d; best = i; } }
        }
        if (const int m = b.mark; PLANS && m >= 0 && m != best && fighters[m].alive && !air(m) && (best < 0 || bd > 18)) { const float d = flatDist(f.pos, fighters[m].pos); if (d < (nested ? 135.0f : SIGHT * 1.2f) && fabsf(fighters[m].pos.y - f.pos.y) < 40 && sense::sees(f.pos, looking, fighters[m].pos, 150) && !inGrass(fighters[m]) && canSee(eye, tgtPos(m), true)) best = m; }   // 7.0 its mark before whoever is nearest, but for one right on it
        if (f.hitBy >= 0 && f.hitBy < players && f.hitByT < 3 && !ally(f.id, f.hitBy) && fighters[f.hitBy].alive && !air(f.hitBy) && flatDist(f.pos, fighters[f.hitBy].pos) < (nested ? 150.0f : SIGHT * 1.3f)) best = f.hitBy;
        if (const int m = mateOf(f.id); m >= 0 && fighters[m].alive && fighters[m].hitBy >= 0 && fighters[m].hitBy < players && fighters[m].hitByT < 3 && !ally(f.id, fighters[m].hitBy)) { const int e = fighters[m].hitBy; if (e != best && fighters[e].alive && !air(e) && flatDist(f.pos, fighters[e].pos) < SIGHT * 1.2f && canSee(eye, tgtPos(e), true)) { best = e; mateHelps++; } }   // (6.5 whoever is on its partner)
        { sense::Noise nz; if (sense::hear(f.id, f.pos, nz, [](int a, int w) { return ally(a, w); }) && best < 0) {   // 6.7 a shot, a step behind it: it turns to look; and a shot, with a gun in hand and nothing better on, it may go and see about
              b.lookY = atan2f(nz.p.x - f.pos.x, nz.p.z - f.pos.z); b.lookT = T + 1.1f; b.scanT = 0.1f; turns++; const float d = flatDist(nz.p, f.pos);
              if (nz.shot && b.huntCD <= 0 && b.campT <= 0 && d > 10 && f.hp > 55 && bestGun(f) != G_FISTS && f.ammo[bestGun(f)] + f.mag[bestGun(f)] > 0 && (mode != 0 || matchT > 100) && flatDist(nz.p, zoneC) < zoneR - 6) { b.huntCD = 14; if (grng.f() < HUNT * (1.2f - q3bot(f).patience)) { b.huntAt = nz.p; b.huntT = clampf(d / 4, 5, 16); hunts++; } } } }
        if (best >= 0) { b.tg = best; b.seenT = T; b.lastSeen = fighters[best].pos; } else if (b.tg >= 0 && (!fighters[b.tg].alive || T - b.seenT > 6)) b.tg = -1;
    }
    int tg = b.tg; bool see = tg >= 0 && T - b.seenT < 0.5f && fighters[tg].alive; float td = tg >= 0 ? flatDist(f.pos, fighters[tg].pos) : 1e9f;
    // 5.0.2 (the user: "bots need to be way more intelligent all around ... so they dont all kill each other by punching in
    // the first 30 seconds") a fight only worth having: with a gun; with fists only against bare fists that started it, close.
    // Unarmed, someone in sight is kept away from (on with the looting, away from them); hurt and outgunned, it breaks off
    const bool armed = bestGun(f) != G_FISTS && f.ammo[bestGun(f)] + f.mag[bestGun(f)] > 0, tgArmed = tg >= 0 && bestGun(fighters[tg]) != G_FISTS;
    const bool hitByTg = tg >= 0 && f.hitBy == tg && f.hitByT < 3;
    const bool arming = PLANS && mode == 0 && b.plan == PL_ARM && !kitted(f) && leadOf(f.id) < 0;   // 7.0 not armed yet: no fight it need not have
    const bool fight0 = !arming && armed;   // (7.0.1 it would have it out with them if it saw them)
    bool fight = see && (armed || (hitByTg && !tgArmed && td < 8) || (mode == 1 && td < 3));
    if (fight && arming && !hitByTg && td > (tgArmed ? 16.0f : 28.0f)) fight = false;
    if (fight && armed && tgArmed && f.hp < 40 && f.hp + f.armour < fighters[tg].hp + fighters[tg].armour - 20 && td > 6) { fight = false; b.fleeT = 4; }   // (5.2.3 at 40, not 30: it breaks off while it still can)   // (hurt, outgunned: away, to a medkit if there is one)
    if (see && !fight && ((tgArmed && td < 45) || td < 12)) b.fleeT = std::max(b.fleeT, 1.5f);
    b.fleeT = std::max(0.0f, b.fleeT - dt); const bool flee = !fight && b.fleeT > 0 && tg >= 0 && fighters[tg].alive;
    if (!fight) see = false;   // (not its fight: it does not aim, chase or shoot)
    f.target = see ? tg : -1;
    { const int want = b.campT > 0 && !(see && td < 16) ? (b.plan == PL_AMBUSH ? gunFor(f, 13) : f.ammo[G_SNIPER] > 0 ? (int)G_SNIPER : gunFor(f, 40)) : gunFor(f, see ? td : 28);
      if (want != f.gun && f.swapT <= 0 && !(PLANS && b.plan == PL_FELL && !see && f.gun == G_LAUNCHER)) selectGun(f, want); }
    if (!see && usesMag(f) && f.mag[f.gun] * 2 < MAG[f.gun].size) startReload(f);
    Q3Bot& q = q3bot(f);
    if (see) { if (T - q.visT > 1.0f) q.sightT = T; q.visT = T; }
    float dNow = flatDist(f.pos, zoneC), dNext = flatDist(f.pos, nextC); const Phase& PH = PHASES[std::min(phase, NPHASE - 1)];
    float need = 30; { if (PLANS) need += b.campT > 0 ? 10 : 5; need = std::max(need, (PLANS ? 22 : 14) + std::max(0.0f, dNext - nextR) / 2.4f - PH.shrink * 0.35f); if (towerAt(f.pos) >= 0) need += 4 + 7 * (f.pos.y - W.twrs[towerAt(f.pos)].fy) / World::TW_F; }   // (6.1 in time for how far it is, and how many stairs: nine a match were left to the fog)
    bool soon = shrinking || PH.wait - phaseT < need, outside = dNow > zoneR - 4, needMove = mode == 0 ? (outside || (soon && dNext > nextR - 8)) : outside;
    if (WAYS && mode == 0) { if (needMove) b.goIn = true; else if (dNext < std::max(4.0f, nextR * 0.8f - 6) || (!soon && !outside)) b.goIn = false; if (b.goIn) needMove = true; }   // (7.0.1 well in, once it has set out: it dithered at the edge)
    V3 mv; static bool come[NSLOT] = {}; const int lead = leadOf(f.id); if (lead >= 0) {   // 6.5 with its partner: 20 m off (40 while it has no gun) and it comes, till it is by them
        const float d = flatDist(f.pos, upAt(lead)); if (d > (armed ? 20.0f : 40.0f)) come[f.id] = true; else if (d < 8) come[f.id] = false; if (lead == 0 && f.alive && !gnt::in(f.id) && air_[0].ph == P_GROUND) { mateT += dt; mateFar += d * dt; } } else if (f.id >= 0 && f.id < NSLOT) come[f.id] = false;
    // 5.2.3 (the user: "The AI needs to be smarter") into cover: hit and hurt, or reloading with them near, it runs for a
    // spot out of their sight (shooting as it goes while it still sees them), crouches there till it has reloaded or got
    // its breath, then comes back out. Not again for a few seconds
    b.huntCD = std::max(0.0f, b.huntCD - dt); b.huntT = flatDist(f.pos, b.huntAt) <= 7 ? 0.0f : std::max(0.0f, b.huntT - dt);
    b.coverT = std::max(0.0f, b.coverT - dt); b.coverCD = std::max(0.0f, b.coverCD - dt);
    if (see && armed && b.coverT <= 0 && b.coverCD <= 0 && ((f.hp < 55 && f.hitByT < 1.0f) || (f.reloadT > 0 && td < 30))) { V3 c; if (findCover(f, fighters[tg].pos, c)) { b.cover = c; b.coverT = f.reloadT > 0 ? std::max(1.6f, f.reloadT + 0.7f) : 3.2f; b.coverCD = 6.5f; coverRuns++; } }
    // 6.1 sniping from hiding: with the rifle and nobody on it, now and then (its patience) it makes for a nest and lies in
    // wait there. It leaves when the fog comes, its time is up, someone gets close, it is hit, or it has shot a few times
    // from there (they know where it is now); a quarter of those left at the most are at it
    b.campCD = std::max(0.0f, b.campCD - dt); if (cliSnipers && f.ammo[G_SNIPER] < 5) { f.ammo[G_SNIPER] = 20; fillMag(f, G_SNIPER); }
    planThink(f, b, q, see, needMove, dt);
    if (b.campT > 0) { b.campT -= dt; campSecs += b.nestIn ? dt : 0;
        if (b.nestIn && f.sinceShot < dt * 1.5f) { b.nestShots++; campShots++; }
        if (b.campT <= 0) { b.campT = 1; leaveNest(b, 25 + 40 * (1 - q.patience)); }
        else if (needMove || !armed || (see && td < 16) || (!PLANS && bestGun(f) != G_SNIPER)) leaveNest(b, 15);
        else if (f.hitByT < 0.5f || b.nestShots >= 3 + (int)(3 * q.patience)) { campMoves++; leaveNest(b, 3); }   // (another nest, somewhere else)
        else if (!b.nestIn && (b.nestGo += dt) > (PLANS ? b.nestMax : 16.0f) + 6 * fabsf(b.nest.y - W.H(b.nest.x, b.nest.z)) / World::TW_F) leaveNest(b, 12); }
    else if (!PLANS && mode == 0 && lead < 0 && b.campCD <= 0 && !needMove && !see && !flee && armed && bestGun(f) == G_SNIPER && f.hp > 45 && b.coverT <= 0 && !f.swim && !f.air && f.pos.y - W.H(f.pos.x, f.pos.z) < 2) {
        b.campCD = 4; int at = 0, left = 0; for (int i = 1; i < players; i++) if (fighters[i].alive) { left++; at += brain[i].campT > 0; }
        if (at < std::max(1, left / 4) && grng.f() < 0.04f + 0.75f * q.patience * q.patience) { if (findNest(f, b.nestWas, b.nest, b.nestYaw)) { b.campT = 18 + 45 * q.patience * grng.r(0.6f, 1.2f); b.nestGo = 0; b.nestShots = 0; b.nestIn = false; camps++; if (b.nest.y > f.pos.y + 5) { b.campT += 5 * (b.nest.y - f.pos.y) / World::TW_F; towerNests++; } } else b.campCD = 8; } }
    const bool camping = b.campT > 0;
    const bool inCover = b.coverT > 0 && tg >= 0 && fighters[tg].alive && !(needMove && outside);
    if (runFromFall(f, in, mv)) {}   // 7.0 the building it is in is going
    else if (needMove && !(see && td < 22 && !outside)) { mv = goCircle(f, outside && !shrinking ? zoneC : nextC); in.sprint = true; }   // the fog comes first
    else if (inCover) { const float cd = flatDist(f.pos, b.cover); if (cd > 1.0f) { mv = goTo(f, b.cover); in.sprint = cd > 3; } else in.crouch = true; }
    else if (camping) { const float cd = flatDist(f.pos, b.nest) + (fabsf(f.pos.y - b.nest.y) > 1.2f ? 20.0f : 0.0f); if (cd < 0.9f) b.nestIn = true; else if (cd > 2.5f) b.nestIn = false;
        if (!b.nestIn) { mv = goTo(f, b.nest); in.sprint = cd > 8; in.crouch = cd < 3; }
        else { in.crouch = !(see && f.sinceShot > 1.0f && f.reloadT <= 0 && !canSee(f.pos + V3(0, 1.0f, 0), tgtPos(tg), true));   // (down; up only to shoot over what it is behind, and down again after)
            if (!see) f.yaw = wrapPi(f.yaw + clampf(wrapPi(b.nestYaw + 0.5f * sinf(T * 0.35f + f.id) - f.yaw), -1.5f * dt, 1.5f * dt)); } }   // (looking slowly across its view)
    else if (see && armed && fighters[tg].swim && td > 15) { mv = toward(f, fighters[tg].pos); in.sprint = true; swimChase[f.id] = T; }   // 5.4.0 after them into the water (they cannot shoot back there; nor can it once it swims)
    else if (see) mv = attackMove(f, q, tg, td, in, dt);
    else if (flee && flatDist(f.pos, fighters[tg].pos) < (T - b.fleeAt < 3 ? 58 : 45)) {   // (7.0.1 well off, once it runs)
        b.shyT = T;   // 5.0.2 away from them: toward the loot it wants if that is away, else straight off (kept on land, in the zone)
        V3 away = toward(f, fighters[tg].pos) * -1.0f, goal = f.pos + away * 20;
        if (b.drop >= 0 && b.drop < (int)drops.size() && dot(toward(f, drops[b.drop].p), away) > 0.2f) goal = drops[b.drop].p;
        else if (b.crate >= 0 && b.crate < (int)crates.size() && dot(toward(f, crates[b.crate].p), away) > 0.2f) goal = crates[b.crate].p;
        if (!land(goal) || flatDist(goal, zoneC) > zoneR - 6) goal = f.pos + norm(away + toward(f, zoneC)) * 20;
        if (T - b.fleeAt < 2.5f && flatDist(f.pos, b.fleeTo) > 3) goal = b.fleeTo; else { b.fleeAt = T; b.fleeTo = goal; }   // (7.0.1 one way, and off: it had thought again each step)
        mv = goTo(f, goal); in.sprint = true; fled++; }
    else if (lead >= 0 && come[f.id]) { mateLeads++; mv = goTo(f, upAt(lead)); in.sprint = flatDist(f.pos, fighters[lead].pos) > 11; }
    else if (armed && tg >= 0 && T - b.shyT > 9 && T - b.seenT < 6 && fight0 && flatDist(f.pos, b.lastSeen) > 2) mv = goTo(f, b.lastSeen);   // where they were last seen (5.0.2 armed only)
    else if (b.huntT > 0 && armed && flatDist(f.pos, b.huntAt) > 7) { mv = goTo(f, b.huntAt); in.sprint = flatDist(f.pos, b.huntAt) > 35; }   // 6.7 toward the shots
    else if (planMove(f, b, q, in, mv)) {}   // 7.0 what it has set out to do
    else if (mode == 1 && stocked(f)) { V3 at = domGoal(f); mv = goTo(f, at); in.sprint = flatDist(f.pos, at) > 20; }   // (domination: the flags)
    else {   // shopping: the crate or the pick-up most worth the run; else a wander about the safe part of the map
        b.lootT -= dt;
        if (b.lootT <= 0) {
            b.lootT = 1.0f + 0.1f * (f.id % 4); const int was = b.crate; b.crate = b.drop = -1; float bs = 0; bool armed = bestGun(f) != G_FISTS;
            for (size_t i = 0; i < crates.size(); i++) { const Crate& c = crates[i]; if (c.openT >= 0 || c.falling) continue; float d = flatDist(f.pos, c.p); if (d > 160 || flatDist(c.p, nextC) > std::max(nextR, zoneR * 0.7f)) continue;
                if (lead >= 0 && flatDist(c.p, upAt(lead)) > (armed ? 22.0f : 45.0f)) continue;   // (6.5 not off on its own)
                if ((int)i == b.skipCrate && b.skipT > 0) continue;   // (the one it could not reach)
                { bool near = false; for (int k = 0; k < 4; k++) if (b.skipUntil[k] > T && flatDist(c.p, b.skipAt[k]) < 14) near = true; if (near) continue; }   // (5.0.5 nor any by it: the same building's)
                if (claimed(f.id, (int)i, -1, d)) continue;   // (5.0.2 another bot nearer it is already on its way: another)
                const float upBy = c.high ? fabsf(c.p.y - f.pos.y) : 0; if (upBy > 2 && (d > 70 || upBy > 26)) continue;   // (6.1 up a tower: when it is near, and not too high)
                if (c.tier == 2 && !c.high && fabsf(c.p.y - f.pos.y) > 2.0f && (!armed || !nav::ok || d > 80 || b.stashT > 40)) continue;   // (5.2.1 a roof's stash: from the roof. 5.2.3 or an armed bot near enough climbs to it, up the ladders its walking mesh knows; given up after 40 s)
                float sc = (c.supply ? 9.0f : armed ? (arming ? 4.5f : 2.0f) : 6.0f) * 14 + (c.tier ? 10.0f : 0.0f) - d - upBy * (armed ? 2.2f : 4.0f) + ((int)i == was ? 22.0f : 0.0f);   // (6.1 and it sticks to the one it is going for)
                if (sc > bs) { bs = sc; b.crate = (int)i; } }
            for (size_t i = 0; i < drops.size(); i++) { if (drops[i].p.y < -1500) continue; float v = lootValue(f, drops[i]); if (v <= 0) continue; { bool near = false; for (int k = 0; k < 4; k++) if (b.skipUntil[k] > T && flatDist(drops[i].p, b.skipAt[k]) < 14) near = true; if (near) continue; } float d = flatDist(f.pos, drops[i].p); if (d > 60 || claimed(f.id, -1, (int)i, d)) continue; float sc = v * 14 - d; if (sc > bs) { bs = sc; b.crate = -1; b.drop = (int)i; } }
        }
        { const V3 at = b.crate >= 0 && b.crate < (int)crates.size() ? crates[b.crate].p : b.drop >= 0 && b.drop < (int)drops.size() ? drops[b.drop].p : V3(1e6f, 0, 0); if (wayNone(f, at)) { b.skipAt[b.skipN % 4] = at; b.skipUntil[b.skipN % 4] = T + 40; b.skipN++; b.crate = b.drop = -1; b.lootT = 0; } }   // 7.0.1 no way there: something else
        if (b.crate >= 0 && b.crate < (int)crates.size() && crates[b.crate].openT < 0) { mv = goTo(f, crates[b.crate].p); in.sprint = flatDist(f.pos, crates[b.crate].p) > 12; if (crates[b.crate].tier == 2) b.stashT += dt; }
        else if (b.drop >= 0 && b.drop < (int)drops.size() && drops[b.drop].back <= 0) { mv = goTo(f, drops[b.drop].p); }
        else {
            b.wanderT -= dt;
            if (b.wanderT <= 0 || flatDist(f.pos, b.wander) < 3 || b.anchorT > 6) { b.wanderT = grng.r(12, 25); for (int k = 0; k < 20; k++) { float ang = grng.r(0, 6.2832f), r = sqrtf(grng.f()) * std::max(5.0f, nextR * 0.7f); V3 p = nextC + V3(cosf(ang) * r, 0, sinf(ang) * r); if (land(p)) { b.wander = p; break; } } }
            mv = goTo(f, b.wander);
        }
    }
    if (b.sideT > 0) mv = mv + V3(mv.z, 0, -mv.x) * (f.strafe * 1.3f);
    if (len(mv) < 0.1f && f.target < 0 && T < b.lookT) f.yaw = wrapPi(f.yaw + clampf(wrapPi(b.lookY - f.yaw), -7 * dt, 7 * dt));   // (6.7 standing: round it turns)
    float L = len(mv); f.wantMove = L > 0.1f; if (L > 1) mv = mv * (1 / L); in.mx = mv.x; in.mz = mv.z;
    if (see && td < GUNS[f.gun].range * 0.9f && (f.gun != G_FISTS || td < 2.2f) && q3CheckAttack(f, q) && !(camping && (!b.nestIn || f.aimT < 0.5f || (T - q.sightT < 1.6f - 0.8f * q.skill && td > 30)))) in.fire = f.gun == G_SMG ? fmodf(T + f.id * 0.37f, 1.2f) < 0.7f : true;
    if (see && armed) glint(f, tg, td);
    if (!see && armed && b.plan != PL_FELL) brw::botShoot(f, in);   // (6.2 a sniper Warden on a roof)
    if (see && td < 1.7f && f.gun != G_FISTS) in.melee = fmodf(T + f.id * 0.29f, 1.1f) < 0.08f;   // 5.2.1 right on them with a gun: a punch now and then
    if (f.hurtT > 0 && !f.flinched) { f.flinched = true; if (f.rollCD <= 0 && grng.f() < 0.35f) in.roll = true; }
    if (f.hurtT <= 0) f.flinched = false;
    in.jump = in.jump || b.sideT > 0.78f; wayHands(f, in, see);
    return in;
}

// ---- the match ----
// 5.7.2 (the user: "some night and different weather events in BR"): a match is at night one time in four (the night
// island's sky borrowed, the island's own given back after), and offline the weather turns every two minutes or so,
// as the race director's does: clear to fog or rain, rain to a storm or clearing, a storm easing back to rain
static int wxTurns = 0; static float wxNextT = 0; static int cliNight = -1;   // (--brnight 0/1, tests)
static TrackDef skyKeep; static int skyKept = -1;
static void skyBack() { if (skyKept < 0 || skyKept >= (int)TRACKS.size()) { skyKept = -1; return; } TrackDef& d = TRACKS[skyKept];
    d.sun = skyKeep.sun; d.sunCol = skyKeep.sunCol; d.skyTop = skyKeep.skyTop; d.skyHor = skyKeep.skyHor; d.fogDen = skyKeep.fogDen; d.night = skyKeep.night; skyKept = -1; }
static void skyNight(int t) { skyBack(); TrackDef& d = TRACKS[t]; const TrackDef& n = TRACKS[3]; skyKeep = d; skyKept = t;
    d.sun = n.sun; d.sunCol = n.sunCol; d.skyTop = n.skyTop; d.skyHor = n.skyHor; d.fogDen = n.fogDen; d.night = 1; }
static void darkHint() {   // 6.1 the first dark building you walk into: what to do about it
    static float t = 0; static int said = -1; static float lastT = 0; if (matchT < lastT) said = -1; lastT = matchT; if (said >= 0 || T - t < 0.3f || !me.on || !me.alive) return; t = T;
    const int r = roomAt(me.pos); if (r < 0 || !rooms[r].dark) return; said = r; if (!kit::gogglesOn(me)) say((me.bag & 8) ? "NO POWER IN HERE: GOGGLES ON" : "NO POWER IN HERE: IR GOGGLES WOULD HELP", SAY_COOL, 3.0f);
}
static void stepWeather() {
    if (net || W.space || stage == S_OVER || matchT < wxNextT) return;
    Rng r; r.s = (uint32_t)wxTurns * 2654435761u ^ (uint32_t)(matchT * 1000) ^ 0x51ED270Bu; r.f();
    int to; float u = r.f();
    switch (weather) {   // (5.8.3 mostly wet: clear doesn't last, and comes back only now and then)
    case W_CLEAR: to = u < 0.4f ? W_RAIN : u < 0.75f ? W_FOG : W_STORM; break;
    case W_RAIN: to = u < 0.4f ? W_STORM : u < 0.75f ? W_FOG : W_CLEAR; break;
    case W_FOG: to = u < 0.5f ? W_RAIN : u < 0.75f ? W_STORM : W_CLEAR; break;
    default: to = u < 0.6f ? W_RAIN : u < 0.85f ? W_FOG : W_CLEAR; }
    turnWeather(to, 15); wxTurns++; wxNextT = matchT + 100 + 60 * r.f();
    static const char* SAYS[4] = { "THE SKY IS CLEARING", "HERE COMES THE RAIN", "FOG IS ROLLING IN", "A STORM IS BREAKING" }; say(SAYS[to % 4], SAY_COOL, 2.4f);
}
static void lightsBack() { rooms.clear(); g_zoneDark.clear(); g_zoneEpoch++; }
static void stop() { skyBack(); lightsBack(); night = false; gnt::end(); if (myVeh >= 0 && !me.on) me.on = true; myVeh = -1; vehs.clear(); jet::leave(); on = false; net = false; stage = S_OFF; crates.clear(); feed.clear(); for (auto& a : air_) a = Air(); }
// (online, netbr.h: the server's island, weather and seed; players is already its count)
static void start(int t = -1, int wx = -1, uint32_t seed = 0) {
    static const int POOL[4] = { 0, 1, 5, 4 };   // day tracks with towns: Hilltop Heights, Bayside Breaker, Lagoon Loop, Harbour Deep
    net = seed != 0; netSeed = seed; mode = 0; duos = wantDuos && !net; wantDuos = false; mateLeads = mateHelps = 0; mateFar = mateT = 0; wedged = steered = fielded = unpinned = hopsOut = 0; coverRuns = 0; camps = campShots = campMoves = 0; towerClimbs = towerLoot = towerNests = 0; campSecs = 0; domRoleT = -1; botDriven = 0; wedgedAt.clear(); bfFor = V3(1e9f, 0, 1e9f); bfStage = 0;
    track = t >= 0 ? t : POOL[(int)(grng.f() * 4) % 4];
    selMode = 0; exploreMode = false; rampage = trialMode = false; netRace = false;
    loadTrack(track);   // (builds the world if it is a new one; setupCars: everything reset, footReset among it)
    { float u = wx >= 0 ? 0.0f : grng.f(); weather = wx >= 0 ? wx % NWX : u < 0.15f ? W_CLEAR : u < 0.45f ? W_RAIN : u < 0.75f ? W_FOG : W_STORM; } settleWeather();   // (5.8.3 the user: "rain/fog/stormy and occasionally clear")
    { uint32_t h = net ? netSeed * 2654435761u : grng.s ^ 0x9E3779B9u; h ^= h >> 15; h *= 2246822519u; h ^= h >> 13;   // (5.7.2 night: from the seed online, so everyone has it; offline without taking a number from grng)
      night = cliNight >= 0 ? cliNight == 1 : (float)(h % 100) < BR_NIGHT;   // (5.8.3 the user: "make night BR 75 likelyhood")
      skyBack(); if (night) skyNight(track); wxTurns = 0; wxNextT = 90 + (float)(h >> 8 & 63); }
    raceT = 0; countdown = 0; introT = 0; timeUp = false; wrongT = 0; sayClear(); state = RACE; mech::on = false;
    for (auto& a : ai) { a.dead = true; a.deadT = 1e9f; }   // (no racers: an island of people)
    player.pos = V3(HALF + 400, -50, HALF + 400); player.vel = V3(); carHidden = true;   // (your car is out of the way, out of sight)
    showdownOn = true; shdCut = true; shdPhase = SH_FIGHT; shdResult = false; shdSpectate = false; drops.clear(); rockets.clear(); shells.clear();
    brw::reset(); brc::reset(); q3Reset(); planReset(); wayReset(); for (auto& b : brain) b = Brain(); feed.clear(); nav::clear();
    for (float& t : takeAt) t = 0; shotPings.clear(); pingsNear = pingsFar = 0; for (float& t : pingAt) t = -9; on = true; stage = S_PLANE; phase = 0; winner = -1; supplies = cratesOpened = fogDeaths = landedN = waterSaves = 0; fistDowns = earlyDowns = fled = 0; firstLandT = -1; finished = false; matchT = 0; overT = 0; fogTick = 0; myPlaceT = -1;
    layCrates(); layLoot(); countRockets(); bodyDrops = 0; vehCars = vehSkis = 0; layVehicles(); jet::leave();
    for (int i = 0; i < NSLOT; i++) {
        Fighter& f = fighters[i]; f = Fighter(); f.id = i; f.name = NAMES[i]; f.paint = i == 0 ? player.paint : ((duos ? i & ~1 : i) * 3 + 1) % NPAINT; if (duos && i == 1) f.paint = player.paint;   // (6.5 a team wears one colour)
        f.strafe = (i % 2) ? 1.0f : -1.0f;
        f.on = i < players; f.alive = i < players; f.bot = i > 0 || footAuto; f.gun = G_FISTS; fillMags(f);
    }
    startPlane();
    for (int i = 0; i < players; i++) { fighters[i].pos = planePos(); fighters[i].lastPos = fighters[i].pos; }
    footYaw = planeYaw() + 0.6f; footPitch = 0.35f; camInit = false;
    zoneC = V3(0, 0, 0); zoneR = 1150; beginPhase();
    say("THE DOOR OPENS OVER LAND", SAY_INFO, 3);
    if (!net) { Rng kr; kr.s = grng.s ^ 0x6B8B4567u; for (int n = 0, tries = 0; n < KEYS && tries < 4000 && !crates.empty(); tries++) { Crate& c = crates[(size_t)(kr.f() * crates.size()) % crates.size()]; if (!c.key) { c.key = true; n++; } } }   // 6.6 the bunkers' keys
    gnt::begin(); deep::matchStart();   // (5.0 a gauntlet map for the match, if there are any)
}

static void startDuos(int t = -1, int wx = -1) { wantDuos = true; start(t, wx); say("DUOS  -  YOU AND YOUR PARTNER, THE LAST TEAM STANDING", SAY_INFO, 3.5f); }

// ---- 5.0 domination ----
static void layFlags() {   // the ring: round the stretch of the main road with the most land about it; the three flags a third of the way round each, 0.55 of the way out
    V3 bc; int bl = -1;
    for (int k = 0; k < 16; k++) { V3 c; float yaw; W.at(W.n * (k + grng.f()) / 16.0f, 0, c, yaw); int l = 0; for (int a = 0; a < 24; a++) for (float r = 40; r <= DOM_R; r += 50) { V3 q = c + V3(cosf(a * 0.2618f) * r, 0, sinf(a * 0.2618f) * r); if (land(q) && W.H(q.x, q.z) > 2.5f) l++; } if (l > bl) { bl = l; bc = c; } }
    zoneC = nextC = zoneFromC = V3(bc.x, 0, bc.z); zoneR = nextR = zoneFromR = DOM_R; shrinking = false; shdSite = zoneC; shdRing = shdRingTgt = DOM_R;
    const float a0 = grng.r(0, 6.2832f);
    for (int k = 0; k < 3; k++) { Flag& F = flags[k]; F = Flag(); V3 best = bc; bool got = false;
        for (int tr = 0; tr < 240 && !got; tr++) { float a = a0 + k * 2.0944f + (tr % 12) * 0.08f * ((tr & 1) ? 1 : -1), r = DOM_R * 0.55f + ((tr / 12) % 10) * 7.0f * (((tr / 12) & 1) ? 1 : -1); V3 p = bc + V3(cosf(a) * r, 0, sinf(a) * r);
            p.y = W.ground(p.x, p.z, W.H(p.x, p.z) + 1.0f); if (!land(p) || p.y < 2.5f || fabsf(p.y - W.H(p.x, p.z)) > 1.0f) continue;
            bool clear = true; for (int q = 0; q < 8 && clear; q++) { V3 o = p + V3(cosf(q * 0.785f), 0, sinf(q * 0.785f)) * 4.0f; if (solidAt(o + V3(0, 1.0f, 0), false) || !land(o)) clear = false; } if (solidAt(p + V3(0, 1.0f, 0), false) || solidAt(p + V3(0, 3.0f, 0), false)) clear = false;
            if (!clear) continue; best = p; got = true; }
        if (!got) best.y = W.ground(best.x, best.z, W.H(best.x, best.z) + 1.0f);
        F.p = best; }
}
static V3 sideEnd(int t) { return flags[t == 0 ? 0 : 2].p; }   // (each side starts at its end: BLUE the first flag, RED the third)
static void deploy(int i, V3 at) {   // (domination) at `at` on foot, armed: a pistol and a sub-machine gun
    Fighter& f = fighters[i]; const int paint = f.paint; const char* nm = f.name; const int kills = f.kills;
    f = Fighter(); f.id = i; f.name = nm; f.paint = paint; f.kills = kills; f.on = true; f.alive = true; f.bot = i > 0 || footAuto; f.strafe = (i % 2) ? 1.0f : -1.0f;
    // 5.0.2 (the user: "DOM respawns need to be at a captured flag or start position"): on your feet there, a few metres
    // off it (on land, clear of anything solid), not on a canopy that drifts
    V3 p = at; for (int tr = 0; tr < 40; tr++) { float a = grng.r(0, 6.2832f), r = grng.r(2.5f, 4.0f + tr * 0.3f); V3 q = at + V3(cosf(a) * r, 0, sinf(a) * r); q.y = W.ground(q.x, q.z, W.H(q.x, q.z) + 1.0f);
        if (land(q) && !solidAt(q + V3(0, 1.0f, 0), false)) { p = q; break; } }
    if (p.y == at.y) p.y = W.ground(p.x, p.z, W.H(p.x, p.z) + 1.0f);
    f.pos = p; f.lastPos = p; f.vel = V3(); f.air = false; f.gun = G_FISTS;
    f.ammo[G_PISTOL] = 1; f.ammo[G_SMG] = GUNS[G_SMG].clip; fillMags(f); selectGun(f, G_SMG);   // (5.0 one magazine: the rest is to be found)
    Air& A = air_[i]; A = Air(); A.ph = P_GROUND; A.aim = at; brain[i] = Brain(); backAt[i] = -1; landAt[i] = p;
    if (i == 0) { V3 look = flags[1].p; footYaw = atan2f(look.x - p.x, look.z - p.z); footPitch = 0.1f; camInit = false; }
}
static V3 backSpot(int i) {   // where someone comes back: over a flag their side holds (the one nearest the fighting), else their end
    int t = team(i); std::vector<int> held; for (int k = 0; k < 3; k++) if (flags[k].owner == t) held.push_back(k);
    if (held.empty()) return sideEnd(t); return flags[held[(size_t)(grng.f() * held.size()) % held.size()]].p;
}
static void startDom(int t = -1, int wx = -1, uint32_t seed = 0) {
    start(t, wx, seed); mode = 1; stage = S_FIGHT; planeS = planeLen + 2000; layFlags();   // (the plane: long gone; nobody in it)
    score[0] = score[1] = 0; domWinner = -1; domCaps = domBacks = 0; scoreT = 0;
    for (int i = 0; i < NSLOT; i++) backAt[i] = -1;
    for (int i = 0; i < players; i++) { fighters[i].name = NAMES[i]; fighters[i].paint = team(i) ? 0 : 1; deploy(i, sideEnd(team(i))); }   // (paint: RED, BLUE)
    vehs.clear(); vehCars = vehSkis = 0;   // 5.0.2 (the user: "remove cars in there"): domination is on foot
    say("DOMINATION  -  TAKE AND HOLD THE FLAGS", SAY_INFO, 3.5f);
}
// 5.2.3 (the user: "The AI needs to be smarter") domination as a team: every second each side gives its bots roles. A flag
// it holds that the other side is at gets its two nearest; a quiet one, its nearest to keep it; the rest attack the flag
// the other side holds most weakly (fewest of them by it, nearest the team), a third of them the next one so the other
// side cannot stack one. Held all three: the one most threatened
static int domRole[NSLOT];
static void domRoles_() {
    if (T - domRoleT < 1.0f) return; domRoleT = T; for (int& r : domRole) r = -1; domRoles[0] = domRoles[1] = domRoles[2] = 0;
    for (int t = 0; t < 2; t++) {
        std::vector<int> mine_; for (int i = 0; i < players; i++) { const Fighter& f = fighters[i]; if (team(i) == t && f.on && f.alive && f.bot && !air(i)) mine_.push_back(i); }
        int foes[3] = {}; for (int k = 0; k < 3; k++) for (int i = 0; i < players; i++) { const Fighter& o = fighters[i]; if (team(i) != t && o.alive && !air(i) && (o.on || driving(i)) && flatDist(o.pos, flags[k].p) < 30) foes[k]++; }
        std::vector<char> used(players, 0);
        auto nearest = [&](int k) { int b = -1; float bd = 1e9f; for (int i : mine_) if (!used[i]) { float d = flatDist(fighters[i].pos, flags[k].p); if (d < bd) { bd = d; b = i; } } return b; };
        for (int k = 0; k < 3; k++) if (flags[k].owner == t) { const int n = foes[k] > 0 ? 2 : 1; for (int j = 0; j < n; j++) { int i = nearest(k); if (i < 0) break; used[i] = 1; domRole[i] = k; domRoles[0]++; } }
        V3 cen; int nc = 0; for (int i : mine_) { cen = cen + fighters[i].pos; nc++; } if (nc) cen = cen * (1.0f / nc);
        int order[3] = { 0, 1, 2 }; float sc[3]; for (int k = 0; k < 3; k++) sc[k] = (flags[k].owner == t ? 1e6f : 0) + foes[k] * 60.0f + flatDist(cen, flags[k].p);
        std::sort(order, order + 3, [&](int x, int y) { return sc[x] < sc[y]; });
        int left = 0; for (int i : mine_) if (!used[i]) left++; int second = flags[order[1]].owner != t ? left / 3 : 0, k1 = 0;
        for (int i : mine_) if (!used[i]) { const bool two = k1 < second; domRole[i] = two ? order[1] : order[0]; domRoles[two ? 2 : 1]++; k1++; }
    }
}
static V3 domGoal(const Fighter& f) {   // a bot's flag: its role's (5.2.3), round the pole
    domRoles_(); int best = f.id >= 0 && f.id < NSLOT ? domRole[f.id] : -1;
    if (best < 0) { float bd = 1e9f; for (int k = 0; k < 3; k++) { float d = flatDist(f.pos, flags[k].p); if (d < bd) { bd = d; best = k; } } }
    V3 p = flags[best].p; float a = f.id * 2.399f; return p + V3(cosf(a), 0, sinf(a)) * 5.0f;   // (round it, not all on the pole)
}
static void domStep(float dt) {
    if (stage == S_OVER) return;
    for (int k = 0; k < 3; k++) {   // the flags: who stands by each
        Flag& F = flags[k]; int n[2] = {};
        for (int i = 0; i < players; i++) { const Fighter& f = fighters[i]; if (!f.alive || air(i) || (!f.on && !driving(i))) continue; if (flatDist(f.pos, F.p) < CAP_R && fabsf(f.pos.y - F.p.y) < 6) n[team(i)]++; }
        if ((n[0] > 0) == (n[1] > 0)) continue;   // (nobody, or both sides: it stays as it is)
        const int t = n[0] ? 0 : 1; const float want = t == 0 ? 1.0f : -1.0f; if (F.owner == t && F.prog == want) continue;
        F.prog = clampf(F.prog + want * (2.0f / CAP_TIME) * dt, -1, 1);   // (theirs comes down, then yours goes up: 15 s end to end)
        if (F.owner >= 0 && F.owner != t && F.prog * want >= 0) { F.owner = -1; char b[64]; snprintf(b, sizeof b, "FLAG %c IS DOWN", 'A' + k); addFeed(b, t == team(0)); }
        if (F.prog == want && F.owner != t) { F.owner = t; domCaps++; char b[64]; snprintf(b, sizeof b, "%s TAKES FLAG %c", t ? "RED" : "BLUE", 'A' + k); say(b, t == team(0) ? SAY_GOOD : SAY_WARN, 2.2f); addFeed(b, t == team(0)); tone(t == team(0) ? 660 : 300, 0.25f, 0.4f, 2); }
    }
    burn(dt, 6);   // (outside the ring)
    scoreT += dt; while (scoreT >= SCORE_EVERY) { scoreT -= SCORE_EVERY; if (!net || brn_hosting()) for (int k = 0; k < 3; k++) if (flags[k].owner >= 0) score[flags[k].owner]++; }   // (online: the host's game counts; the rest show the server's)
    for (int i = 0; i < players; i++) { Fighter& f = fighters[i]; if (f.alive || f.remote || backAt[i] < 0 || matchT < backAt[i]) continue; deploy(i, backSpot(i)); domBacks++; if (i == 0) say("BACK IN", SAY_INFO, 1.2f); }
    for (int t = 0; t < 2 && !net; t++) if (score[t] >= DOM_WIN && score[t] > score[1 - t]) {   // (online the server calls it)   // (level at the line: on until one side is ahead)
        stage = S_OVER; overT = 0; domWinner = t; winner = -1;
        for (int i = 0; i < players; i++) fighters[i].place = team(i) == t ? 1 : 2;
        say(t == team(0) ? "YOUR SIDE WINS!" : "RED WINS", t == team(0) ? SAY_GOOD : SAY_WARN, 6); break; }
}
static void finish() { if (state != RACE) return; finished = true; shdResult = true; state = RESULTS; resultsT = 0; footMouseFire = false; }
static void skip() { if ((stage == S_OVER && overT > 1.5f) || (!me.alive && me.deadT > 1.5f + lz::extra(me) && takeAt[0] <= 0)) finish(); }
static void step(float dt) {
    extraCars.clear();   // 5.1.7 (the user: "stop the ability to clip into the cars in BR") its cars are solid to walk into and stand on, as the race's are
    for (CutChute& c : cutChutes) { c.t += dt; c.v.y += (1.2f - c.v.y) * (1 - expf(-2.0f * dt)); c.v.x *= expf(-0.5f * dt); c.v.z *= expf(-0.5f * dt); c.p = c.p + c.v * dt; }   // 5.2.2 a cut canopy: no weight under it, it lifts and drifts
    cutChutes.erase(std::remove_if(cutChutes.begin(), cutChutes.end(), [](const CutChute& c) { return c.t > CUT_FREE + CUT_STATIC + CUT_FADE; }), cutChutes.end());
    if (!on || state != RACE) return;
    for (const Veh& v : vehs) if (v.kind == V_CAR && !v.wrecked && v.rider != 0) { extraCars.emplace_back(); Car& c = extraCars.back(); c.pos = v.p; c.yaw = v.yaw; c.dead = false; }
    for (float adv = net ? netClock(dt) : dt; adv > 1e-6f;) {   // (online: as far as the server's clock has gone; in steps, so a late joiner's fog catches up phase by phase)
        float d = std::min(adv, 0.25f); adv -= d; matchT += d; planeS += PLANE_V * d;   // (the plane flies on out of sight)
        if (stage != S_OVER && mode == 0) { stepZone(d); stepWeather(); darkHint(); }   // (the winner is not burned while they cheer)
    }
    for (int i = 0; i < players; i++) { Fighter& f = fighters[i]; const Brain& b = brain[i];   // 5.0.5 a bot at the wheel drives: the foot loop (showdown.h) passes over anyone not on foot, so its car never moved and it never got out
        if (f.bot && !f.remote && !f.on && b.veh >= 0 && b.veh < (int)vehs.size() && vehs[b.veh].rider == i && vehs[b.veh].kind == V_CAR) { const int k = b.veh; const V3 p0 = vehs[k].p; botCar(f, dt); botDriven += flatDist(p0, vehs[k].p); } }
    if (stage == S_PLANE) { bool any = false; for (int i = 0; i < players; i++) if (air_[i].ph == P_PLANE) any = true; if (!any) stage = S_FIGHT; }
    planStep(); wayStep(); brw::step(dt); stepVehicles(); brc::step(dt); brc::rideAll(dt); gnt::step(dt); if (!getenv("FCF_WATCHPLAN")) gnt::spectate();   // (5.0 the gauntlet; out, watch its duel)
    // crates: walk into one and it bursts open; a supply drop comes down first
    for (Crate& c : crates) {
        if (c.falling) { float g = W.ground(c.p.x, c.p.z, c.p.y); c.p.y -= 11 * dt; if (c.p.y <= g) { c.p.y = g; c.falling = false; hear(ws::CRASH, c.p, 0.6f, 0.9f); } continue; }
        if (c.supply && c.openT < 0 && grng.f() < dt * 12) spawn(c.p + V3(0, 1.2f, 0), V3(grng.r(-0.5f, 0.5f), grng.r(3, 5), grng.r(-0.5f, 0.5f)), 3.5f, 0.9f, 2.5f, V3(1.6f, 0.15f, 0.1f), 0.6f, 0, 0.4f);   // red smoke
        if (c.openT >= 0) continue;
        for (int i = 0; i < players; i++) { const Fighter& f = fighters[i]; if (!f.on || !f.alive || air(i) || flatDist(f.pos, c.p) > 1.5f || fabsf(f.pos.y - c.p.y) > 1.6f) continue;
            if (net) { if (!f.remote) netClaim(i, (int)(&c - crates.data())); continue; }   // (online: the server says who gets it)
            openCrate(c); if (i == 0) { say(c.supply ? "SUPPLY DROP!" : c.tier == 2 ? "ROOF STASH!" : c.tier ? "A GOOD CRATE" : "CRATE", c.supply || c.tier == 2 ? V3(1, 0.5f, 0.2f) : SAY_GOOD, 1.0f); rumble(0.3f, 90); } break; }
    }
    { size_t w = 0; for (size_t i = 0; i < drops.size(); i++) if (drops[i].back <= 0) drops[w++] = drops[i]; drops.resize(w); }   // (taken: gone for good)
    for (auto& b : brain) { if (b.drop >= (int)drops.size()) b.drop = -1; }
    takeFallen(); int n = left();
    if (duos && getenv("FCF_DUOS")) { static float at = 0; if (matchT < at - 11) at = 0; if (matchT > at) { at = matchT + 10; const Fighter& p = fighters[1]; const Brain& b = brain[1]; fprintf(stderr, "duos %.0f: you %d ph %d at %.0f %.0f %.0f hp %.0f | partner ph %d at %.0f %.0f %.0f hp %.0f on %d lead %d tg %d veh %d swim %d gun %d camp %.0f | %d teams\n", matchT, (int)me.alive, air_[0].ph, me.pos.x, me.pos.y, me.pos.z, me.hp, air_[1].ph, p.pos.x, p.pos.y, p.pos.z, p.hp, (int)p.on, leadOf(1), b.tg, b.veh, (int)p.swim, bestGun(p), b.campT, teams()); } }
    if (duos && !me.alive && takeAt[0] <= 0 && stage != S_OVER && !gnt::live() && me.deadT > 3 && fighters[1].alive && fighters[1].on && (!shdSpectate || shdWatch != 1)) { shdSpectate = true; shdWatch = 1; camInit = false; }   // (6.5 out: you watch your partner)
    if (mode == 1) domStep(dt);
    if (!net && mode == 0 && stage != S_OVER && n <= 1 && stage != S_PLANE) {   // (online the server calls it: netbr.h)
        stage = S_OVER; overT = 0; winner = -1; for (int i = players - 1; i >= 0; i--) if (fighters[i].alive) { winner = i; fighters[i].place = 1; if (mateOf(i) >= 0) fighters[mateOf(i)].place = 1; }
        if (winner == 0 || (duos && winner == 1)) { say("WINNER WINNER, PUB DINNER!", SAY_GOOD, 6); for (int i = 0; i < 6; i++) tone(523 * powf(1.26f, (float)(i % 4)), 0.3f, 0.45f, 2, 0, i * 0.12f); }
        else if (winner > 0) { char b[96]; if (mateOf(winner) >= 0) snprintf(b, sizeof b, "%s AND %s SHOUT THE BAR", fighters[winner & ~1].name, fighters[winner | 1].name); else snprintf(b, sizeof b, "%s SHOUTS THE BAR", fighters[winner].name); say(b, SAY_WARN, 5); }
    }
    if (endAt >= 0 && matchT > endAt && stage != S_OVER) { endAt = -1; for (int i = 1; i < players; i++) { fighters[i].alive = false; fighters[i].place = i + 1; fighters[i].kills = (players - i) % 7; } me.place = 1; winner = 0; if (getenv("FCF_BRLOSE")) { me.alive = false; me.place = 9; fighters[8].alive = true; fighters[8].place = 1; winner = 8; } stage = S_OVER; overT = 6.9f; }
    if (stage == S_OVER) { overT += dt; if (winner >= 0) fighters[winner].cheer = std::min(1.0f, overT * 3); if (const int m = mateOf(winner); m >= 0 && fighters[m].alive) fighters[m].cheer = std::min(1.0f, overT * 3); if (overT > 7) finish(); }
    // (0.61 no longer: 20 s after you went down it went to the results by itself, and the next A or ENTER, still being
    // pressed to jump or to watch, dropped you straight into a new match. You watch on; ENTER takes you to the results)   // you are out: the results, if you have not asked for them (tests watch on to the end)
}

// ---- the camera: in the plane, out behind it and a little above, turned with the stick or the mouse ----
static bool inPlane() { return air_[0].ph == P_PLANE && me.alive; }
static V3 planeVel() { static V3 was; static float at = -9; static V3 v; const V3 p = planePos(); if (T > at + 1e-4f) { v = T - at < 0.3f ? (p - was) * (1 / (T - at)) : V3(); was = p; at = T; } return v; }
static bool camera(V3& eye, V3& tgt, V3& up, float& fov, float dt) {
    if (!on || air_[0].ph != P_PLANE || !me.alive) return false;
    V3 pp = planePos(); float yaw = footYaw, pitch = clampf(footPitch, -0.2f, 0.9f);
    V3 D(sinf(yaw) * cosf(pitch), -sinf(pitch), cosf(yaw) * cosf(pitch)); eye = pp - D * 48 + V3(0, 6, 0); tgt = pp + V3(0, 2, 0); up = V3(0, 1, 0); fov = 58; (void)dt;
    return true;
}
// the sound: the plane's four engines droning; the wind rushing as you fall
static void sound() {
    if (!on) return; float d = len(planePos() - earPos()), k = clampf(1.15f - d / 900, 0, 1); bool inside = air_[0].ph == P_PLANE && me.alive;
    snd.engF = inside ? 58 : 66; snd.engV = (inside ? 0.85f : 0.6f) * k;
    if (air_[0].ph == P_FALL) snd.wind = clampf(-me.vel.y / 60, 0, 1) * 0.95f; else if (air_[0].ph == P_CHUTE) snd.wind = 0.3f;
}

// ---- drawing ----
static void build() {
    { MB m; V3 body(0.30f, 0.34f, 0.25f), belly(0.22f, 0.24f, 0.20f), dark(0.05f, 0.05f, 0.06f), eng(0.18f, 0.19f, 0.17f);   // a big four-engined transport, built from boxes
      m.abox(V3(0, 0, 0), V3(2.1f, 2.2f, 13.5f), body, 0); m.abox(V3(0, -1.7f, 0), V3(2.0f, 0.6f, 13.0f), belly, 0);
      m.abox(V3(0, -0.2f, 14.6f), V3(1.7f, 1.8f, 1.4f), body, 0); m.abox(V3(0, -0.4f, 16.2f), V3(1.2f, 1.2f, 0.7f), body, 0); m.abox(V3(0, 0.8f, 15.3f), V3(1.35f, 0.45f, 0.75f), dark, 5);
      m.abox(V3(0, 0.6f, -15.2f), V3(1.5f, 1.5f, 2.2f), body, 0); m.abox(V3(0, 1.3f, -18.4f), V3(0.8f, 0.8f, 1.6f), body, 0);
      m.abox(V3(0, 1.9f, 1.5f), V3(19.0f, 0.32f, 3.0f), body, 0); m.abox(V3(0, 1.85f, 1.5f), V3(19.2f, 0.18f, 3.1f), belly, 0);
      for (float x : { -11.5f, -5.8f, 5.8f, 11.5f }) { m.abox(V3(x, 1.0f, 3.2f), V3(0.85f, 0.85f, 2.4f), eng, 0); m.abox(V3(x, 1.0f, 5.75f), V3(0.35f, 0.35f, 0.2f), dark, 5); }
      m.abox(V3(0, 4.4f, -18.2f), V3(0.22f, 3.0f, 1.9f), body, 0); m.abox(V3(0, 1.8f, -18.6f), V3(6.8f, 0.22f, 1.5f), body, 0);
      for (int i = 0; i < 6; i++) m.abox(V3(2.12f, 0.6f, 9.0f - i * 3.2f), V3(0.02f, 0.3f, 0.35f), dark, 5), m.abox(V3(-2.12f, 0.6f, 9.0f - i * 3.2f), V3(0.02f, 0.3f, 0.35f), dark, 5);
      planeMesh.upload(m); kit::jetMesh = &planeMesh; }   // (5.7.0 the airstrike's jet: the same plane, smaller, quicker)
    { MB m; V3 c(0.12f, 0.12f, 0.13f); m.abox(V3(0, 0, 0), V3(1.9f, 0.14f, 0.05f), c, 5); m.abox(V3(0, 0, 0), V3(0.14f, 1.9f, 0.05f), c, 5); propMesh.upload(m); }
    {   // 0.6 the canopy: a ram-air wing of nine cells on an arc, an airfoil in section (open mouths at the front, a thin
        // trailing edge), alternate cells orange and cream; three rows of lines from its underside to the risers over each
        // shoulder, and the brakes from the outer trailing edge. Local: feet at 0, facing +z
        MB m; const int NR = 10, NS = 10; const float S[NS] = { 0, 0.04f, 0.1f, 0.2f, 0.35f, 0.5f, 0.65f, 0.8f, 0.92f, 1 };
        const float R = 5.2f, HC = 6.3f, SPAN = 0.62f; V3 org(0.95f, 0.42f, 0.06f), crm(0.93f, 0.90f, 0.82f), mouth(0.06f, 0.05f, 0.05f), lineC(0.80f, 0.80f, 0.78f), web(0.10f, 0.10f, 0.12f);
        V3 T[NR][NS], Bt[NR][NS];
        for (int k = 0; k < NR; k++) {
            float th = (-1 + 2.0f * k / (NR - 1)) * SPAN; V3 n(sinf(th), cosf(th), 0), base = V3(0, HC - R, 0) + n * R;
            for (int j = 0; j < NS; j++) {
                float s = S[j], t = 0.36f * 2.6f * sqrtf(s) * powf(1 - s, 1.2f) + 0.10f * powf(1 - s, 4), camber = 0.05f * sinf((float)M_PI * s);
                V3 p = base + V3(0, 0, 1.25f - 2.5f * s); T[k][j] = p + n * (0.55f * t + camber); Bt[k][j] = p - n * (0.45f * t - camber * 0.5f);
            }
        }
        for (int k = 0; k + 1 < NR; k++) {
            V3 c = k % 2 ? crm : org, cb = c * 0.72f;
            for (int j = 0; j + 1 < NS; j++) { m.quad(T[k][j], T[k + 1][j], T[k + 1][j + 1], T[k][j + 1], c, 0); m.quad(Bt[k][j], Bt[k][j + 1], Bt[k + 1][j + 1], Bt[k + 1][j], cb, 0); }
            m.quad(Bt[k][0], Bt[k + 1][0], T[k + 1][0], T[k][0], mouth, 5);   // the cell's open mouth
        }
        for (int j = 0; j + 1 < NS; j++) { m.quad(T[0][j], T[0][j + 1], Bt[0][j + 1], Bt[0][j], org * 0.85f, 0); m.quad(T[NR - 1][j], Bt[NR - 1][j], Bt[NR - 1][j + 1], T[NR - 1][j + 1], org * 0.85f, 0); }   // the tips
        auto strand = [&](V3 a, V3 b, float r, V3 col) {   // a line from a to b: a thin box along it
            V3 d = b - a; float L = len(d); if (L < 1e-3f) return; V3 ay = d * (1 / L), ref = fabsf(ay.y) < 0.9f ? V3(0, 1, 0) : V3(1, 0, 0), ax = norm(cross(ref, ay)), az = cross(ax, ay);
            mech::obox(m, (a + b) * 0.5f, ax, ay, az, V3(r, L * 0.5f, r), col, 0);
        };
        chuteCanopy = m;   // (5.2.2 before its lines)
        V3 conf[2] = { V3(-0.30f, 2.45f, 0.05f), V3(0.30f, 2.45f, 0.05f) }, shoulder[2] = { V3(-0.19f, 1.42f, 0.02f), V3(0.19f, 1.42f, 0.02f) };
        for (int k = 0; k < NR; k++) {
            int side = k < NR / 2 ? 0 : 1;
            for (int j : { 2, 5, 7 }) strand(Bt[k][j], conf[side], 0.010f, lineC);   // the A, B and C lines
            if (k <= 1 || k >= NR - 2) strand(Bt[k][NS - 1], conf[side] + V3(0, -0.05f, -0.12f), 0.008f, lineC);   // the brakes
        }
        for (int i = 0; i < 2; i++) { strand(conf[i], shoulder[i], 0.022f, web); strand(conf[i] + V3(0, 0, 0.06f), shoulder[i] + V3(0, 0, 0.06f), 0.018f, web); }   // the risers, front and back
        chuteMesh.upload(m); }
    { MB m; V3 wood(0.36f, 0.28f, 0.14f), band(0.16f, 0.18f, 0.20f);   // a crate: timber, steel bands, a glowing strip that says it is still shut
      m.abox(V3(0, 0.34f, 0), V3(0.55f, 0.34f, 0.40f), wood, 0); for (float x : { -0.42f, 0.42f }) m.abox(V3(x, 0.34f, 0), V3(0.05f, 0.35f, 0.41f), band, 5);
      m.abox(V3(0, 0.34f, 0.405f), V3(0.30f, 0.05f, 0.01f), V3(1.0f, 0.75f, 0.2f), 3); crateMesh.upload(m); }
    { MB m; m.abox(V3(0, 3.6f, 0), V3(0.07f, 3.6f, 0.07f), V3(0.6f, 0.6f, 0.62f), 5); m.abox(V3(0, 0.15f, 0), V3(0.5f, 0.15f, 0.5f), V3(0.3f, 0.3f, 0.32f), 0); poleMesh.upload(m); }   // (5.0 domination's flag: a pole, a base)
    for (int c = 0; c < 2; c++) { MB m; m.abox(V3(1.1f, 0, 0), V3(1.1f, 0.75f, 0.04f), c ? V3(0.95f, 0.12f, 0.08f) : V3(0.15f, 0.4f, 1.0f), 5); bannerMesh[c].upload(m); }   // (its banners: BLUE's and RED's)
    { MB m; V3 wood(0.40f, 0.31f, 0.16f); m.abox(V3(0, 0.04f, 0.40f), V3(0.56f, 0.04f, 0.41f), wood, 0); lidMesh.upload(m); }   // (the lid: hinged along its back edge, z = 0)
    { MB m; V3 blu(0.12f, 0.22f, 0.55f), red(0.9f, 0.12f, 0.08f), band(0.15f, 0.15f, 0.16f);   // a supply drop: a big blue case, red stripes
      m.abox(V3(0, 0.6f, 0), V3(0.8f, 0.6f, 0.8f), blu, 0); m.abox(V3(0, 0.6f, 0), V3(0.82f, 0.12f, 0.82f), red, 3); m.abox(V3(0, 1.22f, 0), V3(0.5f, 0.04f, 0.5f), band, 5); supplyMesh.upload(m); }
}
static bool near(V3 p, float r) { return flatDist(p, camPos) < r; }
static void draw(Prog& p, bool lit) {
    if (!on && state != TITLE) return;
    if (lit) { p.f1("uChrome", 0); p.f1("uBrake", 0); p.f1("uGone", 0); p.v3("uPaint", V3(0.5f, 0.5f, 0.5f)); }
    {   // the plane: on its line in a match; round the island on the title screen
        V3 pp; float yaw;
        if (on) { pp = planePos(); yaw = planeYaw(); } else { float a = T * 0.11f; pp = V3(cosf(a) * 520, 330, sinf(a) * 520); yaw = atan2f(-sinf(a), cosf(a)); }
        if (!on || planeS < planeLen + 400) {
            M4 M = mul(translate(pp), mul(rotY(yaw), rotZ(0.03f * sinf(T * 0.7f)))); p.m4("uModel", M); planeMesh.draw();
            for (float x : { -11.5f, -5.8f, 5.8f, 11.5f }) { p.m4("uModel", mul(M, mul(translate(V3(x, 1.0f, 5.95f)), rotZ(T * 40 + x)))); propMesh.draw(); }
        }
    }
    if (!on) return;
    // 5.2.2 (the user: "the discarded chute needs to untether and then have a TV static replace the yellow and white
    // texture and fade off digitally") a cut canopy: its lines gone, drifting off as it was; then every little piece of it
    // flickers grey to white (static, lit by itself), then goes out a piece at a time, in blocks, till none is left. Its
    // triangles are each cut into 16 for a fine enough grain
    for (const CutChute& c : cutChutes) {
        const M4 M = mul(translate(c.p), mul(rotY(c.yaw), mul(rotX(-0.12f + 0.25f * std::min(1.0f, c.t)), rotZ(0.15f * sinf(c.t * 2.3f)))));
        if (c.t < CUT_FREE) { p.m4("uModel", M); MB m; m.v = chuteCanopy.v; m.idx = chuteCanopy.idx; cutMesh.upload(m); cutMesh.draw(); continue; }
        const float fade = clampf((c.t - CUT_FREE - CUT_STATIC) / CUT_FADE, 0, 1); const uint32_t frame = (uint32_t)(c.t * 30);   // (static at 30 Hz)
        auto hash = [](uint32_t x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return x; };
        MB m; const std::vector<Vtx>& V = chuteCanopy.v; const std::vector<unsigned>& I = chuteCanopy.idx; uint32_t piece = 0;
        for (size_t t = 0; t + 2 < I.size(); t += 3) {
            const V3 a(V[I[t]].px, V[I[t]].py, V[I[t]].pz), b(V[I[t + 1]].px, V[I[t + 1]].py, V[I[t + 1]].pz), cc(V[I[t + 2]].px, V[I[t + 2]].py, V[I[t + 2]].pz);
            for (int i = 0; i < 4; i++) for (int j = 0; j < 4 - i; j++) for (int up = 0; up < 2; up++) {   // (16 small ones)
                if (up && i + j > 2) continue; piece++;
                const float u0 = i / 4.0f, v0 = j / 4.0f, d = 0.25f;
                V3 q0, q1, q2; if (!up) { q0 = a + (b - a) * u0 + (cc - a) * v0; q1 = q0 + (b - a) * d; q2 = q0 + (cc - a) * d; } else { q0 = a + (b - a) * (u0 + d) + (cc - a) * v0; q1 = q0 + (cc - a) * d - (b - a) * d + (b - a) * d; q2 = a + (b - a) * u0 + (cc - a) * (v0 + d); q1 = a + (b - a) * (u0 + d) + (cc - a) * (v0 + d); }
                const uint32_t block = hash(c.seed ^ (piece / 6) * 0x9e3779b9u);   // (blocks of six go out together: digital, not a dissolve)
                if ((block & 0xFFFF) / 65535.0f < fade) continue;
                const float g = (hash(c.seed ^ piece * 0x85ebca6bu ^ frame * 0xc2b2ae35u) & 0xFF) / 255.0f, lv = 0.18f + 0.82f * g;   // (grey to white, as a dead channel)
                const float mt = V[I[t]].mat; m.tri(q0, q1, q2, V3(lv, lv, lv * 1.04f), mt); m.tri(q0, q2, q1, V3(lv, lv, lv * 1.04f), mt);   // (both sides; the canopy's own material, its colour the static's)
            }
        }
        if (!m.idx.empty()) { p.m4("uModel", M); cutMesh.upload(m); cutMesh.draw(); }
    }
    for (int i = 0; i < players; i++) {   // canopies over everyone under one
        const Fighter& f = fighters[i]; const Air& a = air_[i]; if (!f.on || !f.alive || a.ph != P_CHUTE) continue;
        float k = a.chuteK; k = k * k * (3 - 2 * k); p.m4("uModel", mul(translate(f.pos), mul(rotY(f.yaw), mul(rotX(-0.12f), scale(0.3f + 0.7f * k, 0.25f + 0.75f * k, 0.3f + 0.7f * k))))); chuteMesh.draw();
    }
    if (mode == 1) for (int k = 0; k < 3; k++) { const Flag& F = flags[k];   // 5.0 domination's flags: a pole and a banner in the holder's colour
        p.m4("uModel", translate(F.p)); poleMesh.draw();
        if (F.prog != 0) { const float up = 1.2f + 5.2f * fabsf(F.prog); p.m4("uModel", mul(translate(F.p + V3(0, up, 0)), rotY(sinf(T * 1.3f + k) * 0.35f))); bannerMesh[F.prog > 0 ? 0 : 1].draw(); } }   // (down the pole as it is taken, the taker's up it)
    kit::temp(p, 0.66f);   // (6.1 warm in the heat views: found in the dark)
    for (const Crate& c : crates) {
        if (!near(c.p, c.supply ? 900 : drawFar(220))) continue;
        M4 M = mul(translate(c.p), rotY(c.yaw));
        if (c.supply || c.tier == 2) { p.m4("uModel", M); supplyMesh.draw(); if (c.falling) { p.m4("uModel", mul(translate(c.p + V3(0, -0.6f, 0)), scale(1.4f, 1.4f, 1.4f))); chuteMesh.draw(); } continue; }
        p.m4("uModel", M); crateMesh.draw();
        float open = c.openT < 0 ? 0.0f : clampf((T - c.openT) * 4, 0, 1); p.m4("uModel", mul(M, mul(translate(V3(0, 0.68f, -0.40f)), rotX(-1.9f * open)))); lidMesh.draw();
    }
    kit::temp(p, kit::ambient());
}

// ---- the HUD ----
static void mmss(char* b, float t) { t = std::max(0.0f, t); snprintf(b, 16, "%d:%02d", (int)t / 60, (int)t % 60); }
static void circle(float cx, float cy, float sc, V3 c, float r, V3 col, float w, float a) {
    float px = 0, py = 0, lim = HALF * sc * 0.98f; auto in = [&](float x, float y) { return fabsf(x - cx) < lim && fabsf(y - cy) < lim; };   // (only what lies on the map's square)
    for (int i = 0; i <= 64; i++) { float an = 2 * (float)M_PI * i / 64, qx = cx + (c.x + cosf(an) * r) * sc, qy = cy + (c.z + sinf(an) * r) * sc; if (i && in(px, py) && in(qx, qy)) ui.line(px, py, qx, qy, w, col, a); px = qx; py = qy; }
}
// 6.5 your partner: a card under the count (name, health, how far or what they are at), and a green mark over them, seen through walls
static void mateHud(float Wd) {
    const Fighter& f = fighters[1]; const V3 grn(0.35f, 1, 0.5f), dim(0.65f, 0.68f, 0.74f); char b[48]; const float x = Wd - 250, y = 100; const bool up = in_(1) && f.alive; panel(x, y, 230, 58, 0.55f); ui.text(x + 14, y + 10, 2.4f, up ? grn : dim, f.name);
    const char* at = nullptr; if (!in_(1)) at = "OUT"; else if (!f.alive) at = "DOWN"; else if (gnt::in(1)) at = "GAUNTLET"; else if (hidden(1)) at = "ABOARD"; if (!at) snprintf(b, sizeof b, "%dM", (int)flatDist(f.pos, hidden(0) ? planePos() : me.pos)); ui.text(Wd - 34, y + 11, 2.2f, dim, at ? at : b, 2);
    ui.rect(x + 14, y + 38, 202, 9, V3(0.12f, 0.16f, 0.20f), 0.9f); if (up) { ui.rect(x + 14, y + 38, 202 * clampf(f.hp / 100, 0, 1), 9, f.hp > 50 ? grn : f.hp > 25 ? V3(1, 0.8f, 0.2f) : V3(1, 0.3f, 0.2f), 1); if (f.armour > 1) ui.rect(x + 14, y + 35, 202 * clampf(f.armour / 100, 0, 1), 3, V3(0.4f, 0.75f, 1), 1); }
    if (!me.alive || at || gnt::in(0) || hidden(0)) return; float sx, sy, cw; if (!project(f.pos + V3(0, 2.25f, 0), sx, sy, cw) || sx < 0 || sx > Wd || sy < 0) return; const float d = flatDist(f.pos, me.pos), k = clampf(1.2f - d / 120, 0.55f, 1);
    for (int r = 0; r < 5; r++) ui.rect(sx - (5 - r) * 1.6f * k, sy - 12 * k + r * 2.2f * k, (5 - r) * 3.2f * k, 2.4f * k, grn, 0.9f); ui.text(sx, sy - 32 * k, 1.9f * k, grn, f.name, 1); }
static void domHud(float Wd, float Hb) {   // 5.0 domination: the score, the three flags, a marker over each
    (void)Hb; char b[64]; float sx, sy, cw; V3 blue(0.35f, 0.6f, 1), red(1, 0.3f, 0.25f), white(1, 1, 1);
    panel(Wd / 2 - 240, 14, 480, 74, 0.6f);
    snprintf(b, sizeof b, "%d", score[0]); ui.text(Wd / 2 - 70, 24, 5, blue, b, 2, 1, 0.12f); snprintf(b, sizeof b, "%d", score[1]); ui.text(Wd / 2 + 70, 24, 5, red, b, 0, 1, 0.12f);
    for (int k = 0; k < 3; k++) { const Flag& F = flags[k]; V3 c = F.owner == 0 ? blue : F.owner == 1 ? red : V3(0.75f, 0.75f, 0.78f); char fl[2] = { (char)('A' + k), 0 };
        ui.rect(Wd / 2 - 42 + k * 30, 26, 24, 24, c, 0.9f); ui.text(Wd / 2 - 30 + k * 30, 30, 2.0f, V3(0, 0, 0), fl, 1);
        ui.rect(Wd / 2 - 42 + k * 30, 54, 24 * (fabsf(F.prog)), 4, F.prog > 0 ? blue : red, 0.9f);
        if (project(F.p + V3(0, 7, 0), sx, sy, cw)) { snprintf(b, sizeof b, "%c  %dM", 'A' + k, (int)flatDist(F.p, me.pos)); ui.text(sx, sy, 2.2f, c, b, 1, 0.95f); } }
    snprintf(b, sizeof b, "FIRST TO %d", DOM_WIN); ui.text(Wd / 2, 66, 1.6f, V3(0.65f, 0.68f, 0.74f), b, 1);
    for (int k = 0; k < 3; k++) if (me.alive && flatDist(me.pos, flags[k].p) < CAP_R) { const Flag& F = flags[k]; const float mine2 = F.prog * (team(0) == 0 ? 1 : -1);   // (-1 theirs .. 1 ours)
        if (F.owner == team(0) && mine2 >= 1) snprintf(b, sizeof b, "HOLDING FLAG %c", 'A' + k); else if (mine2 < 0) snprintf(b, sizeof b, "LOWERING THEIR FLAG %c  %d%%", 'A' + k, (int)((1 + mine2) * 100)); else snprintf(b, sizeof b, "RAISING YOURS ON %c  %d%%", 'A' + k, (int)(mine2 * 100));
        ui.text(Wd / 2, 100, 2.6f, white, b, 1); ui.rect(Wd / 2 - 150, 128, 300, 8, V3(0.1f, 0.1f, 0.12f), 0.8f); ui.rect(Wd / 2 - 150, 128, 300 * (mine2 + 1) * 0.5f, 8, team(0) == 0 ? blue : red, 0.95f); }
    (void)white;
}
static void hud(float Hb) {
    if (!on) return;
    float Wd = ui.W, Hd = ui.H, sx, sy, cw; char b[96], t[16]; V3 white(1, 1, 1), yel(1, 0.82f, 0.15f), red(1, 0.25f, 0.15f), fog(0.6f, 0.75f, 1), dim(0.6f, 0.62f, 0.68f);
    const Air& my = air_[0]; const Phase& PH = PHASES[std::min(phase, NPHASE - 1)];
    bool inFog = me.alive && !hidden(0) && !gnt::in(0) && flatDist(upAt(0), zoneC) > zoneR;
    if (inFog) { float a = 0.22f + 0.06f * sinf(T * 5); ui.rect(0, 0, Wd, Hd, V3(0.55f, 0.62f, 0.75f), a); if (fmodf(T, 0.7f) < 0.45f) ui.text(Wd / 2, 300, 4.5f, fog, "YOU ARE IN THE FOG", 1, 1, 0.12f); }
    brc::hud(Wd, Hb);
    // name tags: only on those you can see, close by
    for (int i = 1; i < players; i++) {
        const Fighter& f = fighters[i]; if (!f.on || !f.alive || hidden(i) || !project(f.pos + V3(0, 2.1f, 0), sx, sy, cw) || cw > 45) continue;
        if (!canSee(camPos, f.pos + V3(0, 1.5f, 0), true)) continue;
        float w = clampf(700 / cw, 34, 90), a = clampf(1.6f - cw / 30, 0.35f, 1); V3 c = PAINTS[f.paint] * 0.6f + V3(0.4f, 0.4f, 0.4f);
        ui.text(sx, sy - 22, 1.8f, c, f.name, 1, a); ui.rect(sx - w / 2 - 1, sy - 6, w + 2, 7, V3(0, 0, 0), 0.6f * a); ui.rect(sx - w / 2, sy - 5, w * clampf(f.hp / 100, 0, 1), 5, hpCol(f.hp), a);
    }
    // supply drops: a marker you can see from afar
    for (const Crate& c : crates) if (c.supply && c.openT < 0 && project(c.p + V3(0, 3, 0), sx, sy, cw)) { snprintf(b, sizeof b, "SUPPLY  %dM", (int)len(c.p - me.pos)); ui.text(sx, sy, 2, V3(1, 0.45f, 0.25f), b, 1, 0.9f); }
    // the map: the roads, the fog's edge (orange), where it closes to next (white), the plane's line, you
    { float cx = 125, cy = Hb - 125, sc = 0.128f; panel(20, Hb - 230, 210, 210, 0.55f); drawMap(cx, cy, sc, false);
      if (mode == 0) { circle(cx, cy, sc, zoneC, zoneR, V3(0.55f, 0.7f, 1), 2.5f, 0.95f); circle(cx, cy, sc, nextC, nextR, white, 2, 0.9f); } else circle(cx, cy, sc, zoneC, zoneR, V3(0.55f, 0.7f, 1), 2.5f, 0.95f);
      if (mode == 1) for (int k = 0; k < 3; k++) { const Flag& F = flags[k]; V3 c = F.owner == 0 ? V3(0.35f, 0.6f, 1) : F.owner == 1 ? V3(1, 0.3f, 0.25f) : V3(0.85f, 0.85f, 0.85f); char fl[2] = { (char)('A' + k), 0 }; ui.rect(cx + F.p.x * sc - 6, cy + F.p.z * sc - 6, 12, 12, c, 0.9f); ui.text(cx + F.p.x * sc, cy + F.p.z * sc - 5, 1.4f, V3(0, 0, 0), fl, 1); }
      if (stage == S_PLANE) { float s0 = 0, s1 = planeLen; while (s0 < planeLen && !overMap(planeA + planeDir * s0)) s0 += 10; while (s1 > s0 && !overMap(planeA + planeDir * s1)) s1 -= 10;   // (the line over the map)
          V3 a = planeA + planeDir * s0, e = planeA + planeDir * s1; ui.line(cx + a.x * sc, cy + a.z * sc, cx + e.x * sc, cy + e.z * sc, 1.5f, V3(0.6f, 0.9f, 1), 0.6f);
          V3 pp = planePos(); ui.rect(cx + pp.x * sc - 3, cy + pp.z * sc - 3, 6, 6, V3(0.6f, 0.9f, 1)); }
      for (const Crate& c : crates) if (c.supply && c.openT < 0) ui.rect(cx + c.p.x * sc - 3, cy + c.p.z * sc - 3, 6, 6, V3(1, 0.3f, 0.15f));
      for (const Veh& v : vehs) if (!v.wrecked) ui.rect(cx + v.p.x * sc - 2.5f, cy + v.p.z * sc - 2.5f, 5, 5, v.kind == V_CAR ? V3(0.3f, 1, 0.5f) : V3(0.4f, 0.8f, 1));
      for (const ShotPing& q : shotPings) { float age = T - q.t; if (age < 0 || age > 3 || q.who == 0 || !pingHeard(q.p)) continue;   // 5.7.0 gunfire heard: a red ring where it came from, pulsing, fading in three seconds
          float a = 1 - age / 3, rr = 4 + 5 * fmodf(age * 2.2f, 1.0f); circle(cx, cy, sc, q.p, rr / sc, V3(1, 0.25f, 0.2f), 1.8f, 0.9f * a); ui.rect(cx + q.p.x * sc - 2, cy + q.p.z * sc - 2, 4, 4, V3(1, 0.3f, 0.25f), a); }
      deep::onMap(cx, cy, sc); V3 mp = hidden(0) ? planePos() : upAt(0), fw = yawDir(footYaw); float mx = cx + mp.x * sc, my2 = cy + mp.z * sc;
      ui.line(mx, my2, mx + fw.x * 12, my2 + fw.z * 12, 2.5f, yel, 1); ui.rect(mx - 4, my2 - 4, 8, 8, V3(0, 0, 0)); ui.rect(mx - 3, my2 - 3, 6, 6, yel);
      if (mateOf(0) >= 0 && fighters[1].alive && !gnt::in(1) && !hidden(1)) { const V3 q = fighters[1].pos; ui.rect(cx + q.x * sc - 4, cy + q.z * sc - 4, 8, 8, V3(0, 0, 0)); ui.rect(cx + q.x * sc - 3, cy + q.z * sc - 3, 6, 6, V3(0.35f, 1, 0.5f)); }   // (6.5 your partner)
      if (mode == 0 && me.alive && !hidden(0) && flatDist(upAt(0), nextC) > nextR) { snprintf(b, sizeof b, "SAFE ZONE %dM", (int)(flatDist(upAt(0), nextC) - nextR)); ui.text(125, Hb - 254, 2.2f, white, b, 1); } }
    // the count, and your kills
    if (mode == 0) { panel(Wd - 250, 20, 230, 72, 0.55f); snprintf(b, sizeof b, "%d", left()); }
    if (mode == 0) { ui.text(Wd - 160, 32, 6, white, b, 2, 1, 0.12f); ui.text(Wd - 150, 40, duos ? 2.2f : 2.6f, dim, duos ? "TEAMS" : "ALIVE"); } else panel(Wd - 130, 20, 110, 72, 0.55f);
    snprintf(b, sizeof b, "%d", me.kills); ui.text(Wd - 40, 32, 6, yel, b, 2, 1, 0.12f); ui.text(Wd - 92, 72, 1.8f, dim, "KILLS");
    if (mode == 1) domHud(Wd, Hb);
    // the fog's clock
    if (mode == 0) { if (!shrinking) { mmss(t, PH.wait - phaseT); snprintf(b, sizeof b, phase == 0 && stage == S_PLANE ? "THE FOG MOVES IN %s" : "THE FOG CLOSES IN %s", t); ui.text(Wd / 2, 22, 3, white, b, 1, 1, 0.12f); }
      else { mmss(t, PH.shrink - phaseT); snprintf(b, sizeof b, "THE FOG IS CLOSING  %s", t); ui.text(Wd / 2, 22, 3, fmodf(T, 0.8f) < 0.5f ? fog : white, b, 1, 1, 0.12f); }
      snprintf(b, sizeof b, "PHASE %d", phase + 1); ui.text(Wd / 2, 52, 1.8f, dim, b, 1); }
    // 5.7.0 (the user: "there needs to be a compass"): the way you face, as on the map (north up): a strip of 140 degrees under
    // the fog's clock, marks every 15, the points named, your bearing under it; the gunfire heard in the last three seconds a red tick
    if (me.on && !hidden(0)) {
        V3 fw = myVeh >= 0 ? yawDir(vehs[myVeh].yaw) : yawDir(footYaw); float hd = atan2f(fw.x, -fw.z) * 57.2958f; if (hd < 0) hd += 360;
        const float cxp = Wd / 2, cyp = 78, half = 230, span = 70; ui.rect(cxp - half, cyp - 2, half * 2, 26, V3(0.02f, 0.03f, 0.06f), 0.45f);
        static const char* PT[8] = { "N", "NE", "E", "SE", "S", "SW", "W", "NW" };
        for (int d = 0; d < 360; d += 15) { float rel = d - hd; while (rel > 180) rel -= 360; while (rel < -180) rel += 360; if (fabsf(rel) > span) continue;
            float x = cxp + rel / span * half, a = 1 - fabsf(rel) / span * 0.7f;
            if (d % 45 == 0) ui.text(x, cyp + 2, d % 90 == 0 ? 2.2f : 1.7f, d == 0 ? V3(1, 0.45f, 0.3f) : white, PT[d / 45], 1, a); else ui.rect(x - 1, cyp + 8, 2, 8, white, 0.6f * a); }
        for (const ShotPing& q : shotPings) { float age = T - q.t; if (age < 0 || age > 3 || q.who == 0 || !pingHeard(q.p)) continue; V3 d = q.p - me.pos; float b2 = atan2f(d.x, -d.z) * 57.2958f - hd; while (b2 > 180) b2 -= 360; while (b2 < -180) b2 += 360;
            if (fabsf(b2) <= span) ui.rect(cxp + b2 / span * half - 2, cyp - 2, 4, 26, V3(1, 0.25f, 0.2f), 0.8f * (1 - age / 3)); }
        ui.rect(cxp - 1, cyp - 6, 2, 34, yel, 0.95f); snprintf(b, sizeof b, "%03d", ((int)(hd + 0.5f)) % 360); ui.text(cxp, cyp + 28, 1.6f, yel, b, 1, 0.95f);
    }
    // the kill feed
    for (size_t i = 0; i < feed.size(); i++) { float age = T - feed[i].t; if (age > 7) continue; float a = clampf((7 - age) * 2, 0, 1);
        ui.text(Wd - 24, 110 + i * 24.0f, 2.0f, feed[i].mine ? yel : white, feed[i].text, 2, a); }
    if (net) netHud();   // (online: whom you are watching)
    gnt::hud(Wd, Hd);
    if (me.alive && me.on && myVeh < 0 && !air(0)) if (!q2Deep(me.pos)) for (const Veh& v : vehs) if (v.rider < 0 && !v.wrecked && flatDist(me.pos, v.p) < (v.kind == V_CAR ? 3.6f : 3.2f)) {
        snprintf(b, sizeof b, padUI ? "{DPAD} DOWN: %s" : "%s: %s", padUI ? (v.kind == V_CAR ? "DRIVE" : "RIDE THE JETSKI") : keyName(binds[B_EXIT][0] ? binds[B_EXIT][0] : binds[B_EXIT][1]), v.kind == V_CAR ? "DRIVE" : "RIDE THE JETSKI"); ui.text(Wd / 2, Hd - 230, 3, yel, b, 1, 1, 0.12f); break; }
    if (driving(0)) ui.text(Wd / 2, Hd - 84, 1.8f, dim, padUI ? "{DPAD} DOWN: GET OUT" : "G: GET OUT", 1);   // (the car's own dials show the speed)
    if (mateOf(0) >= 0 && stage != S_OVER) mateHud(Wd);
    // the plane and the drop
    if (me.alive && my.ph == P_PLANE) {
        if (planeOverMap() && planeS > 200) { if (fmodf(T, 1.0f) < 0.7f) ui.text(Wd / 2, Hd - 190, 4, yel, P("SPACE: JUMP", "{A} JUMP"), 1, 1, 0.12f); }
        else ui.text(Wd / 2, Hd - 190, 3, white, planeS < planeLen * 0.5f ? "THE DOOR OPENS OVER LAND" : "LAST CHANCE  -  OUT YOU GO", 1, 1, 0.12f);
        snprintf(b, sizeof b, "%d STILL ABOARD", [] { int n = 0; for (int i = 0; i < players; i++) if (air_[i].ph == P_PLANE) n++; return n; }()); ui.text(Wd / 2, Hd - 140, 2.2f, dim, b, 1);
    } else if (me.alive && (my.ph == P_FALL || my.ph == P_CHUTE)) {
        float h = me.pos.y - W.ground(me.pos.x, me.pos.z, me.pos.y); snprintf(b, sizeof b, "%d M", (int)h); ui.text(Wd - 60, Hd / 2 - 20, 5, white, b, 2, 1, 0.12f);
        ui.rect(Wd - 40, Hd / 2 - 160, 8, 320, V3(0, 0, 0), 0.5f); ui.rect(Wd - 40, Hd / 2 + 160 - 320 * clampf(h / planeY, 0, 1), 8, 4, yel, 1);
        ui.text(Wd / 2, Hd - 190, 2.6f, white, my.ph == P_FALL ? P("STEER: WASD   FORWARD: DIVE   SPACE: OPEN THE CANOPY", "{LS} STEER   PUSH FORWARD TO DIVE   {A} OPEN THE CANOPY") : P("STEER: WASD   FORWARD: DROP FASTER", "{LS} STEER   PUSH FORWARD TO DROP FASTER"), 1);
    }
    if (mode == 1 && !me.alive && backAt[0] >= 0 && stage != S_OVER) { snprintf(b, sizeof b, "BACK IN %d", (int)ceilf(std::max(0.0f, backAt[0] - matchT))); ui.text(Wd / 2, 260, 6, red, b, 1, 1, 0.12f); }
    else if (mode == 0 && !me.alive && myPlaceT >= 0 && T - myPlaceT > 1.5f && stage != S_OVER) {
        if (mateOf(0) >= 0 && in_(1)) ui.text(Wd / 2, 270, 5, yel, "YOUR PARTNER FIGHTS ON", 1, 1, 0.12f); else {
        snprintf(b, sizeof b, "#%d OF %d", std::max(1, me.place), fieldOf()); ui.text(Wd / 2, 260, 9, red, b, 1, 1, 0.12f); }
        if (fmodf(T, 1.0f) < 0.65f) ui.text(Wd / 2, 360, 3, white, P("ENTER: RESULTS     (OR WATCH THEM FIGHT IT OUT)", "{A} RESULTS     (OR WATCH THEM FIGHT IT OUT)"), 1);
    }
}
static void results() {
    float Wd = ui.W, Hd = ui.H; char b[96], t[16]; V3 white(1, 1, 1), yel(1, 0.82f, 0.15f), dim(0.65f, 0.68f, 0.74f);
    ui.rect(0, 0, Wd, Hd, V3(0, 0, 0), 0.5f); panel(Wd / 2 - 380, 70, 760, 580, 0.8f);
    if (mode == 1) { const bool won = domWinner == team(0); ui.text(Wd / 2, 100, 6.5f, won ? yel : V3(1, 0.4f, 0.3f), won ? "YOUR SIDE WINS" : domWinner >= 0 ? "RED WINS" : "NO WINNER", 1, 1, 0.12f); snprintf(b, sizeof b, "BLUE %d   -   RED %d", score[0], score[1]); ui.text(Wd / 2, 180, 4, white, b, 1); }
    else if ((me.alive && winner == 0) || (duos && winner >= 0 && winner < 2)) { ui.text(Wd / 2, 100, 6.5f, yel, "WINNER WINNER", 1, 1, 0.12f); ui.text(Wd / 2, 170, 6.5f, yel, "PUB DINNER!", 1, 1, 0.12f); }
    else { snprintf(b, sizeof b, "#%d", std::max(1, me.place ? me.place : 1)); ui.text(Wd / 2, 96, 12, white, b, 1, 1, 0.12f); snprintf(b, sizeof b, duos ? "OF %d TEAMS" : "OF %d", fieldOf()); ui.text(Wd / 2, 200, 3, dim, b, 1); }
    mmss(t, matchT); snprintf(b, sizeof b, "KILLS %d     HITS %d     HEADSHOTS %d     TIME %s", me.kills, me.hits, me.heads, t); ui.text(Wd / 2, 250, 2.6f, white, b, 1);
    ui.text(Wd / 2, 300, 3, yel, mode == 1 ? "THE MOST KILLS" : duos ? "THE LAST TEAMS STANDING" : "THE LAST ONES STANDING", 1);
    if (mode == 1) { std::vector<int> o; for (int i = 0; i < players; i++) o.push_back(i); std::stable_sort(o.begin(), o.end(), [](int a, int b2) { return fighters[a].kills > fighters[b2].kills; });
        for (int r = 0; r < 8 && r < (int)o.size(); r++) { const Fighter& f = fighters[o[r]]; snprintf(b, sizeof b, "%-8s %-4s %2d KILLS", f.name, team(o[r]) ? "RED" : "BLUE", f.kills); ui.rect(Wd / 2 - 250, 342 + r * 30.0f, 10, 22, team(o[r]) ? V3(1, 0.3f, 0.25f) : V3(0.35f, 0.6f, 1)); ui.text(Wd / 2 - 230, 344 + r * 30.0f, 2.8f, o[r] == 0 ? yel : white, b); } }
    else
    for (int pl = 1, row = 0; pl <= players && row < 8; pl++) for (int i = 0; i < players; i++) {
        const Fighter& f = fighters[i]; int fp = f.alive ? 1 : f.place; if (fp != pl) continue;
        snprintf(b, sizeof b, "#%-3d %-8s %2d KILLS", pl, f.name, f.kills); ui.rect(Wd / 2 - 250, 342 + row * 30.0f, 10, 22, PAINTS[f.paint] * 0.8f + V3(0.2f, 0.2f, 0.2f));
        ui.text(Wd / 2 - 230, 344 + row * 30.0f, 2.8f, i == 0 ? yel : white, b); row++;
    }
    if (fmodf(T, 1.0f) < 0.65f && !touchOn) ui.text(Wd / 2, 610, 3, white, net ? P("ENTER: THE LOBBY      ESC: LEAVE THE SERVER", "{A} THE LOBBY      {B} LEAVE THE SERVER") : P("ENTER: DROP AGAIN      ESC: TITLE", "{A} DROP AGAIN      {B} TITLE"), 1);
}
static void titleScreen() {
    float Wd = ui.W; V3 white(1, 1, 1), yel(1, 0.82f, 0.15f), org(1, 0.5f, 0.1f);
    ui.text(Wd / 2, 100, 12, yel, "PUB DICK'S", 1, 1, 0.12f); ui.text(Wd / 2, 210, 24, org, "BG", 1, 1, 0.12f);
    ui.text(Wd / 2, 410, 3, white, (std::to_string(players) + " DROP IN.  LAST ONE STANDING SHOUTS THE BAR.").c_str(), 1);
    if (fmodf(T, 1.0f) < 0.65f && !touchOn) ui.text(Wd / 2, 520, 5, white, P("PRESS ENTER TO DROP IN", "PRESS {A} TO DROP IN"), 1);
    if (!touchOn) ui.text(Wd / 2, 580, 3.2f, V3(1, 0.82f, 0.15f), P("O: PLAY ONLINE  (25 A MATCH)", "{Y} PLAY ONLINE  (25 A MATCH)"), 1);
    if (!touchOn) ui.text(Wd / 2, 630, 2.6f, V3(0.5f, 0.9f, 1), P("F1: OPTIONS AND CONTROLS      M: MUSIC      ESC: QUIT", "{X} OPTIONS AND CONTROLS"), 1);
}
// the title screen's view: high over the island, turning slowly, the plane going round
static void titleCam(V3& eye, V3& tgt, float& fov) { float a = T * 0.05f; eye = V3(cosf(a) * 700, 300, sinf(a) * 700); tgt = V3(0, 40, 0); fov = 55; }

// the --sim report (tests)
static void printJSON(FILE* o, bool open = false) {   // (open: without its closing brace, for more fields after)
    int jumped = 0; for (int i = 0; i < players; i++) if (air_[i].ph != P_PLANE) jumped++;
    int armed = 0; for (int i = 0; i < players; i++) if (bestGun(fighters[i]) != G_FISTS) armed++;
    fprintf(o, "{\"br\":%d,\"stage\":%d,\"state\":%d,\"players\":%d,\"alive\":%d,\"jumped\":%d,\"landed\":%d,\"armed\":%d,\"crates\":%d,\"cratesOpened\":%d,\"drops\":%d,"
               "\"phase\":%d,\"zoneR\":%.1f,\"nextR\":%.1f,\"fogDeaths\":%d,\"supplies\":%d,\"winner\":%d,\"myPlace\":%d,\"myKills\":%d,\"myHp\":%.1f,\"matchT\":%.1f,\"waterSaves\":%d,"
               "\"shopAmmo\":%d,\"meX\":%.1f,\"meY\":%.1f,\"meZ\":%.1f,\"myPh\":%d,\"track\":%d,\"navOk\":%d,\"lootLaid\":%d,\"bodyDrops\":%d,\"myArmour\":%.0f,\"vehCars\":%d,\"vehSkis\":%d,\"vehRides\":%d,\"myVeh\":%d,\"carSpeed\":%.1f,\"skiRiding\":%d,\"skiSpeed\":%.1f,\"vehMoved\":%.1f",
            (int)on, stage, (int)state, players, alive(), jumped, landedN, armed, (int)crates.size(), cratesOpened, (int)drops.size(), phase, zoneR, nextR, fogDeaths, supplies, winner, me.place, me.kills, me.hp, matchT, waterSaves,
            shopAmmo, me.pos.x, me.pos.y, me.pos.z, air_[0].ph, track, (int)nav::ok, lootLaid, bodyDrops, me.armour, vehCars, vehSkis, vehRides, myVeh, fabsf(player.vf), (int)jet::isRiding(), fabsf(jet::vf), myVeh >= 0 && myVeh < (int)vehs.size() ? flatDist(vehs[myVeh].p, vehStart) : 0.0f);
    fprintf(o, ",\"duos\":[%d,%d,%d,%d,%.1f,%d]", (int)duos, duos ? teams() : 0, mateLeads, mateHelps, mateT > 0 ? mateFar / mateT : 0.0f, fighters[1].place); fprintf(o, ",\"mode\":%d,\"domScore\":[%d,%d],\"domFlags\":[%d,%d,%d],\"domCaps\":%d,\"domBacks\":%d,\"domWinner\":%d,\"botDrives\":%d,\"botDriven\":%.0f", mode, score[0], score[1], flags[0].owner, flags[1].owner, flags[2].owner, domCaps, domBacks, domWinner, botDrives, botDriven); fprintf(o, ",\"botDrive\":[%d,%d,%d,%d,%.0f]", carHits, carReverses, carBails, carArrived, carDriveT); { int off = 0, skew = 0; for (const Veh& v : vehs) if (v.kind == V_CAR) { if (W.RD(v.p.x, v.p.z) > 30) off++; float best = 9; for (int k = 0; k < W.n; k += 8) if (flatDist(V3(W.ts[k].x, 0, W.ts[k].z), v.p) < 40) { const V3 d(W.ts[(k + 1) % W.n].x - W.ts[k].x, 0, W.ts[(k + 1) % W.n].z - W.ts[k].z); best = std::min(best, fabsf(sinf(v.yaw - atan2f(d.x, d.z)))); } if (best > 0.25f) skew++; }   // 5.4.2 tests: cars more than 30 m from a road; cars not in line with the road by them
        fprintf(o, ",\"vehSpread\":[%d,%d]", off, skew); } if (!vehs.empty()) fprintf(o, ",\"veh0\":[%.2f,%.2f,%.2f,%.3f]", vehs[0].p.x, vehs[0].p.y, vehs[0].p.z, vehs[0].yaw); fputc(',', o); deep::brJson(o); gnt::json(o); fprintf(o, ",\"domFlagP\":[%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f]", flags[0].p.x, flags[0].p.y, flags[0].p.z, flags[1].p.x, flags[1].p.y, flags[1].p.z, flags[2].p.x, flags[2].p.y, flags[2].p.z);   // (5.0)
    fprintf(o, ",\"plans\":[%d,%d,%d,%d,%d,%d],\"planKills\":[%d,%d,%d,%d,%d,%d]", planN[0], planN[1], planN[2], planN[3], planN[4], planN[5], planKills[0], planKills[1], planKills[2], planKills[3], planKills[4], planKills[5]);   // (7.0)
    fprintf(o, ",\"ways\":[%d,%d,%d,%d,%d,%d,%.2f]", waysMade, waysNone, waysCut, waySquares, wayPanes, wayVaults, wayMs);
    fprintf(o, ",\"planWho\":[%d,%d,%d,%d,%d,%.0f]", planMine, planRockets, planGlints, planRuns, planArmed, planArmed ? planArmT / planArmed : 0.0f);
    { float nn = 0; int n = 0; for (int i = 1; i < players; i++) { float bd = 1e9f; for (int j = 1; j < players; j++) if (j != i) bd = std::min(bd, flatDist(landAt[i], landAt[j])); if (bd < 1e8f) { nn += bd; n++; } }
      fprintf(o, ",\"meds\":[%d,%d,%d],\"jolt\":[%.3f,%.3f]", me.meds, medsKept, medsUsed, quakeK, dazeK); brw::json(o); brc::json(o); fprintf(o, ",\"hum\":[%.3f,%.2f,%.0f,%.2f,%d]", snd.hum, snd.humP, snd.humF, snd.humB, humFrom); fprintf(o, ",\"laser\":[%d,%d,%d,%d,%d,%.2f]", lz::fired, lz::lit, lz::booms, lz::slows, lz::cuts, lz::scaleNow);   // (6.2 beams, chests lit, bodies blown, slow ones, times the camera went, time's speed)
      fprintf(o, ",\"senses\":[%d,%d,%d,%d,%d],\"botSpread\":[%.0f,%d,%d,%d],\"botAim\":[%d,%d],\"camBlk\":[%d,%d],\"feet\":[%d,%d,%d,%.3f,%d,%d,%d],\"radio\":\"%s\",\"roofStash\":[%d,%d,%d],\"chute\":[%d,%d,%d,%d,%d],\"smarts\":[%d,%d,%d,%d],\"camps\":[%d,%d,%d,%.0f],\"rooms\":[%d,%d,%d,%d,%d,%d]", sense::made, sense::heard, turns, hunts, unseen, n ? nn / n : 0.0f, fistDowns, earlyDowns, fled, botGunHits, botHeads, camFrames, camBlocked, feetN, feetDeepB, feetDeepA, feetMaxA, q2LiftCarried, ualb::feetLifted, ualb::feetDrops, radio::status.c_str(), roofStash, roofOpened, stashFloat, chuteCuts, chuteRedeploys, airShots, (int)cutChutes.size(), roofEscapes, coverRuns, domRoles[0], domRoles[1], domRoles[2], camps, campShots, campMoves, campSecs, (int)rooms.size(), roomCrates, darkRooms, roomOpened, doorWays > 0 ? 1 : 0, (int)crates.size()); fprintf(o, ",\"botStairs\":[%d,%d,%d]", towerClimbs, towerLoot, towerNests); { const Crate* k = nullptr; for (const Crate& c : crates) if (!k && c.room >= 0 && rooms[c.room].dark) k = &c; const Crate* l = nullptr; for (const Crate& c : crates) if (!l && c.room >= 0 && !rooms[c.room].dark) l = &c; for (const Crate* c : { k, l }) { if (!c) continue; const Room& r = rooms[c->room]; fprintf(o, ",\"%s\":[%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f]", c == k ? "darkCrate" : "litCrate", c->p.x, c->p.y, c->p.z, r.door.x, r.door.y, r.door.z, r.in.x, r.in.z); } } } fprintf(o, ",\"kit\":[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d]", me.optic, me.suppressor ? 1 : 0, kit::called, kit::bombs, (int)shotPings.size(), me.streak, me.strikes, kit::thermalFrames, pingsNear, pingsFar, me.bag, kit::swaps);   /* (5.7.0 your optic and suppressor; airstrikes called, bombs dropped; gunfire marks; your streak, strikes in hand) */ fprintf(o, ",\"armour\":[%.0f,%.0f,%.0f,%d,%d,%d]", me.armour, me.helmet, me.pants, me.boots ? 1 : 0, helmetHits, helmetsOff);   /* (5.6.1 yours, and helmets hit and knocked off) */ fprintf(o, ",\"gore\":[%d,%d,%d,%d,%d,%d,%.1f,%.1f,%.1f]", gore::bursts, gore::meatThrown, gore::cogsThrown, gore::sparksThrown, headsOff, (int)gibs.size(), lastHeadAt.x, lastHeadAt.y, lastHeadAt.z);   /* (5.6.0 bursts, meat, cogs, sparks, heads blown off, gibs about) */ fprintf(o, ",\"swim\":[%d,%d,%d,%d,%d,%d,%d]", swimStrokes, swimDives, swimDrowned, swimClimbs, swimBots, swimSplash, swimRescues); fprintf(o, ",\"swimTest\":[%.0f,%.1f,%.0f,%.0f,%.2f,%.0f]", swimTest[0], swimTest[1], swimTest[2], swimTest[3], swimTest[4], swimTest[5]);   /* (5.4.0 as the general dump's first six; bots put ashore) */ fprintf(o, ",\"botWedged\":[%d,%d,%d,%d,%.0f,%d", wedged, steered, fielded, bfBuilds, bfMs, unpinned); for (const V3& p : wedgedAt) fprintf(o, ",%.0f,%.0f,%.0f", p.x, p.y, p.z); fprintf(o, "]");   // (5.0.5 times bots were wedged 8 s, times they turned off their line round something, steps by the circle field, its builds and the last one's ms, bots let out of something they were caught in, and where they were wedged)   // (5.0.2 the bots' landings: mean distance to the nearest other; downed by fists; downed early)
      fprintf(o, ",\"brSky\":[%d,%d,%d]", night ? 1 : 0, weather, wxTurns);
      fprintf(o, ",\"goggles\":[%d,%d,%d,%d,%.2f,%.2f,%.2f]", (me.bag & 8) ? 1 : 0, me.goggles ? 1 : 0, kit::irFrames, ualb::stats.goggles, me.pos.x, me.pos.y, me.pos.z);   // 5.8.0 (as input.h's)   // 5.7.2 at night, the weather now, how often it turned
    if (!open) fputs("}\n", o);
}
static void printJSONNet(FILE* o) {   // (--sim online: the match's report and netbr's, one line)
    printJSON(o, true); netJSON(o); fputs("}\n", o);
}
}
