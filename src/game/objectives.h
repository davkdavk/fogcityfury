// objectives.h - 3.6.10.46 free roam's objectives: three for each track, shown on screen; done, the portal (portal.h)
// opens. Part of game.cpp, which includes it after campaign.h and before portal.h.
//
// Each track's list is made from what it has: its keys if it has them, Wardens to take down, a jump, a top speed, its
// own monsters (the Sand Elemental in the desert, polar bears on the ice), the jetski on a lake or the water, and on a
// water track, your car. A visit's counts start when you start roaming; keys you found before still count. In a
// campaign district's roam event the list is the event's: six Wardens.
#pragma once
static void panel(float x, float y, float w, float h, float a);   // (hud.h)
namespace obj {
enum Kind { KEYS, WARDENS, JUMP, SPEED, SKI_AIR, SKI_SPEED, CAR_DRIVE, BEARS, ELEMENTAL, CACTUS };   // (3.6.10.52 CACTUS: the desert's last, once the rest are done)
struct Obj { Kind k; float need; };
static std::vector<Obj> list; static bool was = false, opened = false;
static int killBase = 0, bearBase = 0, elemBase = 0, cactusBase = 0;
static int wardensDown() { return mini::killed + jetdrop::downed; }   // 3.6.10.48 every Warden: the roaming minis and those that jet in (roof snipers, the track's triggers)
static float bestAir = 0, bestKmh = 0, bestSkiAir = 0, bestSkiKmh = 0, carDrive = 0;
static int cliDone = 0;   // (tests: --objdone, the list done straight away)

static int keysHave() { int n = 0; for (int k = 0; k < (int)W.keys.size() && k < 32; k++) n += (keysGot[W.id] >> k) & 1; return n; }
static float have(const Obj& o) {
    switch (o.k) {
    case KEYS: return (float)keysHave();
    case WARDENS: return (float)(wardensDown() - killBase);
    case JUMP: return bestAir;
    case SPEED: return bestKmh;
    case SKI_AIR: return bestSkiAir;
    case SKI_SPEED: return bestSkiKmh;
    case CAR_DRIVE: return carDrive;
    case BEARS: return (float)(polar::downed - bearBase);
    case ELEMENTAL: return (float)(sandel::downed - elemBase);
    case CACTUS: return (float)(cactus::downed - cactusBase);
    }
    return 0;
}
static bool done(const Obj& o) { return cliDone || have(o) >= o.need - 1e-3f; }
static bool allDone() { if (list.empty()) return false; for (const Obj& o : list) if (!done(o)) return false; return true; }
static bool needWardens() { for (const Obj& o : list) if (o.k == WARDENS && !done(o)) return true; return false; }
static const char* name(const Obj& o) {
    switch (o.k) {
    case KEYS: return "FIND THE KEYS"; case WARDENS: return "TAKE DOWN WARDENS"; case JUMP: return "A BIG JUMP";
    case SPEED: return "TOP SPEED"; case SKI_AIR: return "JETSKI JUMP"; case SKI_SPEED: return "JETSKI SPEED";
    case CAR_DRIVE: return "DRIVE YOUR CAR"; case BEARS: return W.desert() ? "SAND MINIS DOWN" : "POLAR BEARS DOWN"; case ELEMENTAL: return "SAND ELEMENTAL DOWN"; case CACTUS: return "LAST: THE GIANT CACTUS";
    }
    return "";
}
static void progress(const Obj& o, char* b, size_t n) {
    float h = std::min(have(o), o.need);
    switch (o.k) {
    case JUMP: case SKI_AIR: snprintf(b, n, "%.1f / %.1f S", h, o.need); break;
    case SPEED: case SKI_SPEED: snprintf(b, n, "%d / %d KM/H", (int)h, (int)o.need); break;
    case CAR_DRIVE: snprintf(b, n, "%d / %d M", (int)h, (int)o.need); break;
    default: snprintf(b, n, "%d / %d", (int)h, (int)o.need);
    }
}
static void make() {   // the track's three
    list.clear();
    if (camp::on && camp::curD >= 0) { list.push_back({ WARDENS, (float)camp::KILLS }); return; }   // (a campaign roam event: its own)
    const bool wet = W.def && W.def->water, lake = W.id == 1, keys = !W.keys.empty();
    if (wet) { list = { { SKI_SPEED, 75 }, { SKI_AIR, 0.5f }, { CAR_DRIVE, 150 } }; return; }
    // (3.6.10.52 a jump only where there are ramps, as long as the steepest of them gives at about 145 km/h, 1.2 s at most:
    // Dust Bowl has none, and 1.5 s was beyond even Hilltop's on its racing line)
    float steep = 0; for (const Ramp& r : W.ramps) if (!r.sea && r.thick > 1e8f) steep = std::max(steep, r.rise / r.len);
    const float jumpNeed = std::min(1.2f, std::floor(2 * steep * 40 / GRAV * 0.85f * 10) / 10);
    const Obj jumpOrSpeed = jumpNeed >= 0.6f ? Obj{ JUMP, jumpNeed } : Obj{ SPEED, 170 };
    if (W.desert()) { list = { { ELEMENTAL, 1 }, { WARDENS, 6 }, jumpOrSpeed, { CACTUS, 1 } }; return; }   // (3.6.10.52 the user: the Giant Cactus, the last challenge before the portal)
    if (W.icy()) { list = { { BEARS, 3 }, { WARDENS, 6 }, { SPEED, 200 } }; return; }
    if (keys) list.push_back({ KEYS, (float)std::min((int)W.keys.size(), 32) });
    list.push_back({ WARDENS, 6 });
    if (lake) list.push_back({ SKI_SPEED, 60 });
    else if (W.id == 3) list.push_back({ SPEED, 190 });   // (Midnight Mile: its long straights)
    else list.push_back(jumpOrSpeed);
    if (list.size() < 3) list.push_back({ SPEED, 170 });
}
static bool roaming() { State st = viewState(); return st == RACE && exploreMode && !lessonOn && !netRace && !W.space && W.n > 0; }
static void step(float dt) {   // each frame (update.h)
    if (!roaming()) { was = false; cactus::want = false; return; }
    if (!was) {   // a new visit: its counts from here
        was = true; opened = false; killBase = wardensDown(); bearBase = polar::downed; elemBase = sandel::downed; cactusBase = cactus::downed;
        bestAir = bestKmh = bestSkiAir = bestSkiKmh = carDrive = 0; make();
    }
    if (state != RACE || countdown > 0) return;
    const bool onSkiNow = (W.def && W.def->water) ? marine::onSki() && !me.on : jet::riding && !me.on;
    if (!me.on && !onSkiNow) { bestAir = std::max(bestAir, player.grounded ? 0.0f : player.airT); bestKmh = std::max(bestKmh, len(V3(player.vel.x, 0, player.vel.z)) * 3.6f); }
    if (onSkiNow) { bestSkiAir = std::max(bestSkiAir, jet::mine.inAir ? jet::mine.airT : 0.0f); bestSkiKmh = std::max(bestSkiKmh, len(V3(jet::mine.vel.x, 0, jet::mine.vel.z)) * 3.6f); }
    if (marine::inCar && !me.on) carDrive += len(V3(player.vel.x, 0, player.vel.z)) * dt;
    { bool rest = !list.empty(); for (const Obj& o : list) if (o.k != CACTUS && !done(o)) rest = false; bool has = false; for (const Obj& o : list) if (o.k == CACTUS && !done(o)) has = true;
      cactus::want = rest && has; }   // (3.6.10.52 the rest done: up it comes)
    if (!opened && allDone()) { opened = true; tone(520, 0.2f, 0.45f, 2); tone(780, 0.25f, 0.4f, 2, 0, 0.12f); tone(1040, 0.4f, 0.4f, 2, 0, 0.24f); say("OBJECTIVES DONE: THE PORTAL IS OPEN", SAY_GOOD, 3); }
}
static void hud(float Wd) {   // top right, under the lap times and keys
    if (!roaming() || list.empty()) return; char b[64];
    const float w = 330, x = Wd - w - 20, y = 118, h = 40 + 30 * (float)list.size();
    panel(x, y, w, h, 0.72f);
    ui.text(x + 14, y + 10, 2.2f, allDone() ? V3(0.4f, 1, 0.55f) : V3(1, 0.5f, 0.85f), allDone() ? "THE PORTAL IS OPEN" : "OPEN THE PORTAL");
    for (int i = 0; i < (int)list.size(); i++) {
        const Obj& o = list[i]; bool dn = done(o); float yy = y + 40 + i * 30;
        ui.text(x + 14, yy, 1.9f, dn ? V3(0.45f, 1, 0.55f) : V3(0.85f, 0.87f, 0.92f), dn ? "+" : "-");
        ui.text(x + 34, yy, 1.9f, dn ? V3(0.45f, 1, 0.55f) : V3(0.85f, 0.87f, 0.92f), name(o));
        progress(o, b, sizeof b); ui.text(x + w - 14, yy, 1.9f, dn ? V3(0.45f, 1, 0.55f) : V3(1, 0.82f, 0.3f), b, 2);
    }
}
}   // namespace obj
static bool objNeedWardens() { return obj::roaming() && obj::needWardens(); }
// 3.6.10.51 flowers for air on the jetski (the user: collect flowers by getting air off the rolls): landing after half a
// second or more of air, one flower and one more each 0.4 s past it, five at most
namespace obj { static int airFlowers = 0; static bool wasAir = false; static float airFor = 0;
static void stepAirFlowers() {
    const jet::Ski& s = jet::mine; bool riding = (marine::onSki() || jet::riding) && !me.on && state == RACE && countdown <= 0;
    if (!riding) { wasAir = false; airFor = 0; return; }
    if (s.inAir) { wasAir = true; airFor = std::max(airFor, s.airT); return; }
    if (wasAir && airFor >= 0.5f) {
        int n = std::min(5, 1 + (int)((airFor - 0.5f) / 0.4f)); mini::flowers += n; ::roamFlowersEver += n; airFlowers += n;
        char b[48]; snprintf(b, sizeof b, "+%d FLOWER%s  AIR %.1f S", n, n > 1 ? "S" : "", airFor); say(b, SAY_GOOD, 1.4f); tone(1320, 0.08f, 0.3f, 2); tone(1760, 0.1f, 0.25f, 2, 0, 0.07f);
    }
    wasAir = false; airFor = 0;
} }
