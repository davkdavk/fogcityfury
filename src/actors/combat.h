// combat.h - wreckage and debris, crates, shields, the multiplayer race start and leave, splashes, explosions, rockets.
// Part of game.cpp, which includes it at this point: one translation unit, so this uses whatever is declared
// above its #include there, and what follows the #include can use what is declared here.
#pragma once
// ---- wreckage: every car that blows up leaves its burnt shell and some parts on the road ----
static int wrecksMade = 0;   // (2.9.9.3 tests: every shell left, now they are gone in 5 s)
static const int NCRATES = 6, CRATE_ROCKETS = 2; static const float ROCKET_RANGE = 170, WRECK_R = 2.2f, WRECK_LIFE = 5.0f, WRECK_FADE = 2.0f;   // (2.9.9.3: a ghost, gone in 5 s)   // a wreck lasts WRECK_LIFE seconds and fades over the last WRECK_FADE
struct Wreck { V3 pos; float yaw, pitch, roll, age; int type; unsigned wheels; int si; float lat; };   // si, lat: where it lies along and across the road
struct Debris { V3 p, v, rot, spin, sc; int kind; bool rest; float age = 0; };   // kind 0: a wheel, 1: a body panel, 2: a slab of a fallen building
struct Rocket {
    V3 p, v;
    float life;
    int target;
    int owner = -1;
    int lob = 0;
    float cruise = 0;
    V3 aim; bool aimed = false, fells = false, shieldRoll = false;   // (2.9.9.15 shieldRoll: the bot it's after has had its chance to raise a shield) aimed: no car, it flies to a point (the race director's rockets: events.h); fells: and brings down the building there
}; // lob: 1 climbing, 2 across at cruise height, 3 diving: a Warden's rocket that goes over the town (see wardenLob)          // target: 0..NAI-1 an opponent, TGT_ME us, 16+id another player, -1 none. owner: -1 us, 0.. a bot
static const int TGT_ME = 15;
static int lobHits = 0;   // test metric: Warden lob rockets that hit
// A Warden's rocket fired from wherever it stands, seen or not: up above everything between it and the target, across,
// then straight down on it. cruise: 30 m over the highest roof or hill on the way (and at least 45 m over either end)
static float lobCruise(V3 a, V3 b) {
    float top = std::max(a.y, b.y) + 45; V3 d = b - a; d.y = 0; float L = len(d); int n = std::max(2, (int)(L / 8));
    for (int i = 0; i <= n; i++) { V3 q = a + d * ((float)i / n); top = std::max(top, W.ground(q.x, q.z, 900) + 30); }
    return top;
}
struct Crate { V3 p; float cd; int lapTaken = -99; int fromLap = 1; };   // (2.9.8.4 fromLap: there from this lap on)   // (2.9.8.3 each crate on its own: the lap you took it, and it's back for you on the next)
static std::vector<Wreck> wrecks; static std::vector<Debris> debris; static std::vector<Rocket> rockets; static std::vector<Crate> crates;
static int ammo = 0, startAmmo = 0, lockTgt = -1, rocketLap = -1;
static int keyJingles = 0;   // test metric: key jingles played
static int spaceFalls = 0; static bool cliSpace = false, cliUfoGo = false;   // (the space track: cars that fell off; --space, --ufogo)
static bool fxaaOff = false, grassOff = false, ripAt = false; static float ripX = 0, ripZ = 0; static int grassTufts(); static bool cliEdTouch = false; static std::string edTouchResult;
static bool touchHasAmmo() { return ammo > 0; }
static bool selIsCustom();   // rocketLap: the lap on which we last took a crate (one set of rockets per lap)
static const float CRATE_BACK = 3.0f;   // 2.9.9.15 seconds a taken crate is gone
static bool cratesOn() { for (const Crate& c : crates) if (c.cd <= 0 && std::max(player.lap, 1) >= c.fromLap) return true; return false; }   // (2.9.8.3 any crate still there for you this lap)
// 2.9.8.3 held items: shields and ghosts you pick up are kept (up to 3 of each) and used when you choose; one is selected.
// A ghost: 7 s when nothing hits you and you hit nothing (other racers, other players) - you pass through them
static const int MAXHELD = 3; static const float GHOST_TIME = 7;
static int heldShields = 0, heldGhosts = 0, itemSel = 0, ghostsUsed = 0, shieldsUsed = 0; static float ghostT = 0, itemFlash = 0;
struct GhostPU { V3 p; int lapTaken = -99; int fromLap = 1; }; static const int MAXGHOSTPU = 8; static GhostPU ghostPU[MAXGHOSTPU]; static int nGhostPU = 0;
static bool ghosting() { return ghostT > 0; }
static int touchItems() { int sel = itemSel; if ((sel == 0 ? heldShields : heldGhosts) == 0) sel ^= 1; return (heldShields > 0 ? 1 : 0) | (heldGhosts > 0 ? 2 : 0) | (sel ? 4 : 0); }   // (touch: what to show; bit 4 the ghost is the one a tap uses)
// 0 solid .. 1 faded away. 2.9.9.3 a wreck is a ghost from the start: it flickers (cars drive through it), then fades out
static float goneOf(float age) { float f = clampf((age - (WRECK_LIFE - WRECK_FADE)) / WRECK_FADE, 0, 1); float flick = fmodf(age * 9.0f, 1.0f) < 0.5f ? 0.3f : 0.62f; return std::max(f, flick * (1 - f) + f); }
static float fireCD = 0, resetCD = 0, resetHint = 0, ammoFlash = 0; static V3 boltDir(0, 0.5f, 1), rainRel;
static std::vector<float> fireAt, resetAt;                                   // --fire T / --reset T (tests)
static Mesh boxMesh, rocketMesh, crateMesh, shieldMesh, jetMesh;
// the shield: one pick-up halfway down a track's alternate route, there once a lap. It lasts SHIELD_TIME seconds and
// takes the next thing that would blow the car up (a hard crash, or a rocket from another player) in its place
static const float SHIELD_TIME = 15; static float shieldFx = 0, shieldPopT = 0;
// two shields on the route. The first car through takes one, and it stays gone until that car has come round again
// (a whole lap later), so on any lap one car at most gets each
struct ShieldPU { V3 p; int holder; float at; int fromLap = 1; };   // holder: -2 nobody yet, -1 us, 0.. a bot; at: the holder's race progress when it took it
static const int MAXSHIELDPU = 8; static ShieldPU shieldPU[MAXSHIELDPU]; static int nShieldPU = 0;
static int carLap(int who) { return who == -1 ? player.lap : (int)floorf(ai[who].stot / W.n); }
static float carDist(int who) { return who == -1 ? player.progress : ai[who].stot; }
static bool puHere(const ShieldPU& u) { return u.holder == -2 || carDist(u.holder) > u.at + W.n * 0.9f || (u.holder >= 0 && ai[u.holder].finishT >= 0); }
#include "../game/mech.h"
static float mechT = 0;   // the mech's clock: the race clock in a race (the same on every machine), else the game's
static bool startShield = false; static int startBotAmmo = 0; static bool botGuns = true;
static float botPace = 1;   // (--botpace K, tests: the bots' top speed times K)
static bool raceGuns = true;   // 5.0 races had no weapons; 5.1.7 (the user: "bring back rockets to races") they have their rocket crates, shields and bots' rockets again (--noraceguns: none). Rampage stays gone
   // --nobotguns: bots never fire (driving tests)   // --botrockets N: every bot starts with N (for tests)   // --shield: start every race with one up (for tests)
static float introT = 0, introHeld = 0; static const float INTRO_LEN = 3.4f;   // race intro: the camera starts high above the grid and comes down behind the car; the countdown waits for it
static V3 aiGrid[NAI]; static bool fullCountdown = false;   // where each opponent was put on the grid; --countdown keeps the real countdown with --state 3
static void placeOnGrid(Car& c, float s, float lat) {
    V3 p; float yaw; W.at(s, lat, p, yaw); c.pos = V3(p.x, W.ground(p.x, p.z, p.y + 1), p.z); c.yaw = yaw; c.vel = V3(); c.pitch = c.roll = c.lean = c.steer = c.vf = c.slip = 0;
    c.dead = false;
    c.hp = 100;
    c.grounded = true;
    c.latV = c.wob = c.wobV = c.pitchV = c.floatT = c.deadT = c.airT = c.landT = c.slipF = c.slipR = c.wheelRot = c.ride = 0; for (float& w : c.wy) w = 0;   // nothing left over from the last race (a bot knocked sideways
    c.afloat = c.sunk = c.braking = c.wheelspin = c.offroad = c.wet = c.hardKnock = false; c.aiLatV = c.aiHead = c.aiPassT = c.offT = c.hurtShow = 0; c.aiPassing = -1; c.aiPassSide = 0;   // went on drifting on the new grid)
    c.heave = c.heaveV = c.squat = c.accS = c.prevVf = c.droop = c.yawRate = c.brakeS = c.boost = c.squatV = c.leanV = c.hbK = 0;
    c.nitro = 1;
    c.nitroLock = false;
    c.stot = s;
    c.lat = c.latT = lat;
    c.speed = 0;
    c.lap = 0;
    c.nextCp = 0;
    c.finishT = -1;
    c.progress = s;
    c.brOn = false;
    c.bu = 0;
}
static void footReset();
static void setupWorldSide();
namespace marine { static bool parkCar(Car& c); static void resetCar(); static bool drivingCar(); }   // (3.6.10.38 marine.h)
// 5.0.2 (tests) how far from the route raced you have got, at the most: where, and how far along
static float barFar = 0, barFarX = 0, barFarZ = 0, barFarS = 0;
static void barTrack() {
    if (W.bars.empty() || player.dead || countdown > 0 || raceT < 1) return; float d = 1e9f; int bi = 0;   // (from the start: not where the car stood before the grid)
    for (int i = 0; i < (int)W.ts.size(); i += 2) { float e = hypotf(W.ts[i].x - player.pos.x, W.ts[i].z - player.pos.z); if (e < d) { d = e; bi = i; } }
    for (const auto& b : W.brs) for (const TS& q : b.ts) d = std::min(d, hypotf(q.x - player.pos.x, q.z - player.pos.z));
    if (d > 23 && barFar <= 23) { barFarX = player.pos.x; barFarZ = player.pos.z; barFarS = (float)bi; }   // (where it first got past where the barrier stands)
    barFar = std::max(barFar, d);
}
static void setupCars(bool race) {
    W.setCourse(race && !exploreMode ? selCourse : 0);   // (5.0 the course raced: its loop is the loop from here on; roaming, the main road)
    if (race && !exploreMode) W.buildBarriers(); else W.clearBarriers();   // (5.0.2 the race's barriers: the track is the track)
    footReset(); marine::resetCar();   // (3.6.10.44 back on your ski)
    for (int k = 0; k < NAI; k++) { ai[k].type = (selCar + 1 + k) % NBASECARS; ai[k].paint = (selPaint + 1 + k) % 7; placeOnGrid(ai[k], gridS(k), gridLat(k)); aiGrid[k] = ai[k].pos; ai[k].aiTop = SPECS[selCar].top * (0.995f - 0.014f * k) * botPace; }
    player.type = selCar; player.paint = selPaint; placeOnGrid(player, race ? (trialMode ? -3.0f : gridS(NAI)) : -6.0f, race && !trialMode ? gridLat(NAI) : 0);   // (manic: alone, the middle of the start line)
    if (!race && !exploreMode) marine::parkCar(player);   // (3.6.10.46 not when starting free roam: your jetski started on the beach, stuck)   // (3.6.10.38 a water track's menus: your car on the shore by the start, not on the seabed)
    camInit = false; parts.clear(); marks.clear(); marksDirty = true; markOn[0] = markOn[1] = false;
    heldShields = heldGhosts = cliHeld > 0 ? std::min(MAXHELD, cliHeld) : 0; itemSel = 0; ghostT = 0; ghostsUsed = shieldsUsed = 0;   // (2.9.8.3 nothing held at the start)
    wrecks.clear(); debris.clear(); rockets.clear(); crates.clear(); ammo = std::min(startAmmo, rocketCap()); lockTgt = -1; resetHint = 0; rocketLap = -1;
    player.shield = startShield ? SHIELD_TIME : 0; shieldPopT = 0; for (auto& a : ai) { a.shield = 0; a.botAmmo = startBotAmmo; a.botRLap = -99; a.botSLap = -99; a.botShields = 0; a.botFireCD = 3; }
    setupWorldSide();
}
// 3.6.4 the parts of a race's setup that need the whole map (the Wardens' routes, the pick-ups round the lap, the track's
// events): done again when the full world takes over from a preview during the intro, without touching the cars
static void setupWorldSide() {
    const bool guns = exploreMode || raceGuns;   // (5.0 a race: none)
    nShieldPU = W.hasBranch() && !trialMode && guns ? 2 : 0;   // (time trial: no shields on the track)
    if (trialMode) { ammo = 0; for (auto& a : ai) a.botAmmo = 0; }
    for (int k = 0; k < nShieldPU; k++) {
        float yaw;
        const World::Branch& sb = W.brs[k % W.brs.size()];
        W.brs.size() > 1 ? sb.at(sb.len * 0.5f, 0, shieldPU[k].p, yaw) : sb.at(sb.len * (k ? 0.68f : 0.32f), 0, shieldPU[k].p, yaw);
        shieldPU[k].p.y += 1.0f;
        shieldPU[k].holder = -2;
        shieldPU[k].at = 0; shieldPU[k].fromLap = 1;
    }
    director::reset(); fall::reset(); dolphin::reset(); jetdrop::reset();   // the track's scripted events (events.h), all unfired; every building standing again
    mech::setup(); director::placeWardens(); if (mech::fixed) mech::unit[0].at.y = mech::groundAt(mech::unit[0].at.x, mech::unit[0].at.z);
    for (int k = 0; k < (trialMode || !guns ? 0 : NCRATES * 2); k++) { V3 p; float yaw; W.at(W.n * (k / 2 + 0.55f) / NCRATES, (k % 2) ? 3.3f : -3.3f, p, yaw); crates.push_back({ V3(p.x, p.y + 1.0f, p.z), 0 }); }   // rocket pick-ups: a pair side by side at six places round the lap
    nGhostPU = 0; if (!trialMode) for (int k = 0; k < 2; k++) { V3 p; float yaw; W.at(W.n * (k ? 0.68f : 0.18f), 0, p, yaw); ghostPU[nGhostPU++] = { V3(p.x, p.y + 1.0f, p.z), -99 }; }   // 2.9.8.3 two ghosts round the lap
    director::placePickups(); if (!guns) { crates.clear(); nShieldPU = 0; }   // 2.9.6 the crates and shields placed in fcfedit, in place of the track's own (events.h)
}
static void netLoadingNotice();   // (netclient.h) online: tell the server we are about to go quiet while the track builds
static float loadStall = 0;   // --loadstall S (tests): online, each track build takes S seconds longer, as on a slow machine
// 3.6.4 one line a track load: the total, each part of the world's build, the cars, and how many chunks of work each
// thread did (main, w1..w5): workers at 0 are not working. On the 360 in dbgprint.txt; on a PC with --loadlog
static bool cliLoadLog = false;
static void logLoad(int track, uint64_t t0, uint64_t tWorld, uint64_t tEnd, bool built) {
    if (!cliLoadLog
#ifdef FCF_GFX_XSDK
        && false
#endif
        ) { char ck[160]; jobs::chunkReport(ck, sizeof ck); return; }
    const double ms = 1000.0 / prof::freq(); char line[1024]; size_t p = 0;
    p += snprintf(line + p, sizeof line - p, "load: track %d %.0f ms: world %.0f", track, (tEnd - t0) * ms, (tWorld - t0) * ms);
    if (built) {
        p += snprintf(line + p, sizeof line - p, " (");
        const auto& L = W.loadMarks;
        for (size_t i = 1; i < L.size() && p + 40 < sizeof line; i++) { uint64_t next = i + 1 < L.size() ? L[i + 1].t : tWorld; p += snprintf(line + p, sizeof line - p, "%s%s %.0f", i > 1 ? ", " : "", L[i].name, (next - L[i].t) * ms); }
        p += snprintf(line + p, sizeof line - p, ")");
    }
    char ck[160]; jobs::chunkReport(ck, sizeof ck);
    p += snprintf(line + p, sizeof line - p, ", cars %.0f; threads %d, chunks %s", (tEnd - tWorld) * ms, jobs::threads(), ck);
#ifdef FCF_GFX_XSDK
    {   // the 360's memory (512 MB in all): what is free, and what the game holds (pages of 4 KB)
        MM_QUERY_STATISTICS_RESULT st; memset(&st, 0, sizeof st); st.size = sizeof st;
        if (MmQueryStatistics(&st) == 0) { const MM_QUERY_STATISTICS_SECTION& g = st.title; const double mb = 4096.0 / (1024 * 1024);
            snprintf(line + p, sizeof line - p, "; memory free %.0f MB, game %.0f MB (code %.0f, heap %.0f, allocated %.0f, stacks %.0f)", g.available_pages * mb,
                     (g.image_pages + g.heap_pages + g.virtual_pages + g.stack_pages + g.pool_pages) * mb, g.image_pages * mb, g.heap_pages * mb, g.virtual_pages * mb, g.stack_pages * mb); }
    }
#endif
#ifdef FCF_GFX_XSDK
    xsdk_log_write("%s", line);
#else
    fprintf(stderr, "%s\n", line);
#endif
}
namespace bgbuild { static void settle(int t); }
// 3.6.9 a track wanted now, at once: read from the cache if it's kept there, else built (the cache is filled in the
// background, in the menus)
static void buildOrLoad(int t) {
    if (tcache::keeps(t) && tcache::fulls()) {
        uint64_t k = tcache::key(t, TRACKS[t], false, W.flat); std::string p = tcache::path(t, k, false); std::vector<uint8_t> f;
        if (tcache::fresh(p, k)) {
            if (worldBuildGuard) worldBuildGuard();
            uint64_t a = prof::now(); tcache::lowFree = -1; double fb = tcache::freeMB(); tcache::noteFree();
            size_t sz = 0;
            if (tcache::readFile(p, f) && (sz = f.size(), tcache::unpack(W, t, k, f))) {
                if (t >= NTRACKS) tcache::used(k, 0);
                W.preview = false; W.stopFlag = nullptr; uint64_t b = prof::now(); W.finishGPU();
                char m[320]; snprintf(m, sizeof m, "cache: track %d read from the drive at once: %.1f MB in %.0f ms, unpacked in %.0f ms, uploaded in %.0f ms", t, sz / 1048576.0,
                    tcache::lastReadMs, tcache::lastUnpackMs, (prof::now() - b) * 1000.0 / prof::freq()); (void)a;
                if (fb >= 0) { size_t n = strlen(m); snprintf(m + n, sizeof m - n, "; memory free %.0f MB before, %.0f MB at the lowest", fb, tcache::lowFree); }
                plat::logLine(m);
                return;
            }
            plat::logLine("cache: a kept track could not be read back: built instead");
        }
    }
    W.build(t);
}
// 3.6.9 --viacache (tests): every track load goes through the cache's packing: built (meshes prepared, not uploaded),
// packed, unpacked into the game's world, packed again (it must come out byte for byte the same), then uploaded. A race
// on it must go exactly as on the track built the usual way
static bool cliViaCache = false;
static void buildViaCache(int t) {
    World* b = new World(); b->flat = W.flat; b->deferGPU = true; b->build(t);
    uint64_t k = tcache::key(t, TRACKS[t], false, b->flat); std::vector<uint8_t> f, f2; tcache::pack(*b, k, f); delete b;
    double packMs = tcache::lastPackMs; size_t packed = f.size(); std::vector<uint8_t> keep = f;
    bool ok = tcache::unpack(W, t, k, f); double unMs = tcache::lastUnpackMs; if (ok) tcache::pack(W, k, f2);
    fprintf(stderr, "cache: track %d: %.2f MB of data packed to %.2f MB (%.0f ms), unpacked in %.0f ms; loaded %s; packed again the same: %s\n", t,
        tcache::lastRaw / 1048576.0, packed / 1048576.0, packMs, unMs, ok ? "yes" : "NO", ok && keep == f2 ? "yes" : "NO");
    if (!ok) { W.deferGPU = false; W.build(t); return; }
    W.finishGPU();
}
static void loadTrack(int t) { bgbuild::settle(t); if (stockOnline(nc.on) && W.id >= 0 && W.id < NTRACKS) W.id = -1;   /* (2.9.8.4 the list changed under a built track) */ uint64_t t0 = prof::now(); bool built = W.id != t || W.preview; if (built) { netLoadingNotice(); if (cliViaCache) buildViaCache(t); else buildOrLoad(t); if (loadStall > 0 && nc.on) net::sleepMs((int)(loadStall * 1000)); } uint64_t t1 = prof::now(); setupCars(false); if (built) logLoad(t, t0, t1, prof::now(), built); }
// Track select builds the track you stop on, not every one you scroll past: building a city takes a moment (seconds on
// the 360), so each left/right only marks it, and it is built once the choice has rested a moment, or at once on start.
static const int TRACK_SONG[NTRACKS] = { 1, 2, 3, 4, 6, 7, 8 };
static int trackSong(int t) { t = ((t % (int)TRACKS.size()) + (int)TRACKS.size()) % (int)TRACKS.size(); return TRACKS[t].song > 0 ? TRACKS[t].song : TRACK_SONG[t % NTRACKS]; }   // (a custom track can name its own)
static const int TRACK_SONG_KEEP_ = 0;   // which song goes with each track (mus::SONGS)
static int pendingTrack = -1; static float pendingT = 0;
// 3.6.4 tracks built in the background, so the track select never freezes. Resting on a track starts a preview: the
// whole map's plan (ground, road, where every building and tree goes) but meshes only round the start line, about half
// the work. Moving on stops it at its next step and starts the next. Picking the track starts the race on the preview
// and builds the full map during the fly-in and countdown; the fly-in waits for it if it has to. A second world object
// is built on a thread of its own (with the workers), its uploads left for the main thread, then swapped in.
namespace bgbuild {
static World* spare = nullptr; static std::atomic<int> st{ 0 };   // 0 idle, 1 building, 2 built (or stopped)
static std::atomic<bool> stop{ false };
static int bTrack = -1; static bool bPreview = false;   // what the thread is building
static int wTrack = -1; static bool wPreview = false;   // what is wanted
static bool fullPending = false;   // a race started on a preview: the full map comes in when it is built
static uint64_t t0 = 0, t1 = 0;
static double spreadMs = 0, spreadMax = 0; static int spreadN = 0;   // (the uploads of the handover in progress: in all, the worst frame, frames)
static const double HANDOVER_MS = 3, HANDOVER_MENU_MS = 10;   // the uploads' share of a frame while a built track is handed over
// 3.6.9 the track cache: what the thread did last, for the log
static int bFrom = 0;   // 0 built, 1 read from the cache, 2 built and stored
static std::atomic<bool> bFill{ false };   // a build only for the cache (nobody waiting for it)
static std::vector<uint8_t> filled;   // per track: bit 0 its preview is kept (or known kept), bit 1 its full map
static void fillDone(int t, bool preview) { if ((int)filled.size() <= t) filled.resize(t + 1, 0); filled[t] |= preview ? 1 : 2; }
static void fill();
static bool bRam = false;   // (3.6.10.25 the preview came from memory)
static double bReadMs = 0, bUnpackMs = 0, bPackMs = 0, bWriteMs = 0, bFreeBefore = -1; static size_t bBytes = 0;
static void body() {
#ifdef FCF_GFX_XSDK
    xsdk_thread_move(2);   // (off the game's hardware thread)
#endif
    bFrom = 0; bRam = false; bReadMs = bUnpackMs = bPackMs = bWriteMs = 0; bBytes = 0; tcache::lowFree = -1; tcache::noteFree(); bFreeBefore = tcache::freeMB();
    if (tcache::keeps(bTrack) && (bPreview || tcache::fulls())) {
        uint64_t k = tcache::key(bTrack, TRACKS[bTrack], bPreview, spare->flat); std::string p = tcache::path(bTrack, k, bPreview);
        std::vector<uint8_t> f;
        if (bFill && tcache::fresh(p, k)) { bFrom = 1; t1 = prof::now(); st = 2; return; }   // (already kept: nothing to do)
        size_t sz = 0;
        bool inRam = false;
        if (!bFill && bPreview) inRam = tcache::ramGet(p, f);   // (3.6.10.25 a preview already in memory: nothing read)
        if (!bFill && (inRam || tcache::readFile(p, f))) {
            sz = f.size(); if (bPreview && !inRam) tcache::ramPut(p, f);
            bool got = tcache::unpack(*spare, bTrack, k, f, &stop);
            if (!got && tcache::lastStopped) { bFrom = 3; t1 = prof::now(); st = 2; return; }   // (another track wanted: given up, and nothing built)
            if (!got) goto build;
            bRam = inRam;
            if (bTrack >= NTRACKS) tcache::used(k, 0);
            spare->preview = bPreview; spare->stopFlag = &stop; bFrom = 1; bReadMs = tcache::lastReadMs; bUnpackMs = tcache::lastUnpackMs; bBytes = sz; t1 = prof::now(); st = 2; return; }
    build:
        spare->build(bTrack);
        // 3.6.10.6 only a build nobody is waiting for is packed and written: a wanted one is handed over at once (it was
        // packed and written first: seconds more before a picked track or the race's map arrived on the 360)
        if (!stop && bFill) {   // (a stopped build is half a world: never kept)
            tcache::pack(*spare, k, f, true); uint64_t w0 = prof::now();
            if (bPreview) tcache::ramPut(p, f);
            if (tcache::writeFile(p, f)) { bFrom = 2; bPackMs = tcache::lastPackMs; bWriteMs = (prof::now() - w0) * 1000.0 / prof::freq(); bBytes = f.size(); if (bTrack >= NTRACKS) tcache::used(k, f.size()); }
        }
        t1 = prof::now(); st = 2; return;
    }
    spare->build(bTrack); t1 = prof::now(); st = 2;
}
static void logCache(const char* what) {
    char m[420];
    if (bFrom == 1 && bBytes && bRam) snprintf(m, sizeof m, "cache: %s of track %d from memory: %.1f MB, unpacked in %.0f ms (%.0f MB kept)", what, bTrack, bBytes / 1048576.0, bUnpackMs, tcache::ramBytes / 1048576.0);
    else if (bFrom == 1 && bBytes) snprintf(m, sizeof m, "cache: %s of track %d read from the drive: %.1f MB in %.0f ms, unpacked in %.0f ms", what, bTrack, bBytes / 1048576.0, bReadMs, bUnpackMs);
    else if (bFrom == 2) snprintf(m, sizeof m, "cache: %s of track %d built and kept: %.1f MB packed in %.0f ms, written in %.0f ms (built in %.0f ms)", what, bTrack, bBytes / 1048576.0, bPackMs, bWriteMs, (t1 - t0) * 1000.0 / prof::freq() - bPackMs - bWriteMs);
    else return;
    if (bFreeBefore >= 0) { size_t n = strlen(m); snprintf(m + n, sizeof m - n, "; memory free %.0f MB before, %.0f MB at the lowest", bFreeBefore, tcache::lowFree); }
    plat::logLine(m);
}
#if defined(FCF_GFX_XSDK)
static std::thread th;
#elif !defined(__EMSCRIPTEN__)
static SDL_Thread* th = nullptr;
static int run(void*) { body(); return 0; }
#endif
static bool usable() {
#ifdef __EMSCRIPTEN__
    return false;   // (no threads on the web)
#else
    return !simMode && !g_noGL && jobs::threads() > 1;
#endif
}
static void join() {
#if defined(FCF_GFX_XSDK)
    if (th.joinable()) th.join();
#elif !defined(__EMSCRIPTEN__)
    if (th) { SDL_WaitThread(th, nullptr); th = nullptr; }
#endif
}
static bool have(int t, bool preview) { return W.id == t && (!W.preview || preview); }   // (a full world will do for a preview)
static void launch(int t, bool preview) {
    if (!spare) spare = new World();
#ifdef FCF_GFX_XSDK
    gfx::upStats = gfx::UpStats();   // (counted from here to the handover)
#endif
    bFill = false;
    bTrack = t; bPreview = preview; spare->preview = preview; spare->stopFlag = &stop; stop = false; spare->deferGPU = true; st = 1; t0 = prof::now();
#if defined(FCF_GFX_XSDK)
    th = std::thread(body);
#elif !defined(__EMSCRIPTEN__)
    th = SDL_CreateThread(run, "fcf-build", nullptr); if (!th) body();
#endif
}
static void want(int t, bool preview) {   // what the player wants now; a build of anything else is stopped
    wTrack = t; wPreview = preview;
    if (st == 1) { if (bFill || bTrack != t || bPreview != preview) stop = true; return; }   // (a build for the cache, even of this one, is stopped: the wanted one starts when it has)
    if (st == 0 && !have(t, preview)) launch(t, preview);
}
// (3.6.10.6 never a build made only for the cache: when its file is already there nothing was built at all, and the
// spare world, empty or an old one, was swapped into the game as the wanted track: the crash on the 360)
static bool builtWanted() { return st == 2 && !stop && !bFill && bTrack == wTrack && bPreview == wPreview; }
// the built world in: its uploads, then the swap (the old one becomes the spare for next time)
static void adopt() {
    join(); logCache(spare->preview ? "the preview" : "the full map"); if (bFrom) fillDone(bTrack, bPreview); bFill = false;
    uint64_t a = prof::now(); spare->finishGPU(); std::swap(W, *spare); st = 0;
    uint64_t b = prof::now();
    if (!W.preview && fullPending && state == RACE) setupWorldSide(); else setupCars(false);
    if (!W.preview) fullPending = false;
    logLoad(W.id, t0, t1, t1 + (prof::now() - b), true);
    double last = (prof::now() - a) * 1000.0 / prof::freq();   // (3.6.6 the handover's last frame: the rest of the uploads, the swap, the cars)
    char msg[256]; snprintf(msg, sizeof msg, "load: %s of track %d built in the background; uploads over %d frames before (%.0f ms in all, at most %.0f a frame), then one frame of %.0f ms (uploads %.0f)",
        W.preview ? "the preview" : "the full map", W.id, spreadN, spreadMs, spreadMax, last, (b - a) * 1000.0 / prof::freq());
    spreadMs = spreadMax = 0; spreadN = 0;
#ifdef FCF_GFX_XSDK
    { const double f = 1000.0 / prof::freq(); auto& u = gfx::upStats;
      xsdk_log_write("load: the uploads: %.1f MB in %u allocations; asking for memory %.0f ms, copying %.0f ms, flushing %.0f ms", u.bytes / 1048576.0, (unsigned)u.allocs, u.alloc * f, u.copy * f, u.inval * f); u = gfx::UpStats(); }
#endif
#ifdef FCF_GFX_XSDK
    xsdk_log_write("%s", msg);
#else
    if (cliLoadLog) fprintf(stderr, "%s\n", msg);
#endif
}
static void poll() {   // each frame: take a finished build in, or start the one wanted since (or fill the cache)
    tcache::ramCheck();
    if (st == 0) { fill(); return; }
    if (st != 2) return;
    if (builtWanted()) {   // (3.6.6 its uploads a few ms a frame first, so the handover never stops the game: the menu or the fly-in carries on)
        // (3.6.10.25 on the track screen a frame can give more: a menu that runs at 40 fps for a moment is not a race)
        uint64_t s = prof::now(); bool done = !spare->deferGPU || spare->finishGPUStep((state == RACE ? HANDOVER_MS : HANDOVER_MENU_MS) / 1000.0);
        double ms = (prof::now() - s) * 1000.0 / prof::freq(); spreadMs += ms; spreadMax = std::max(spreadMax, ms); spreadN++;
        if (!done) return;
        adopt(); return; }
    join(); st = 0; spreadMs = spreadMax = 0; spreadN = 0;
    if (bFrom == 3) spare->dropBuild();   // (3.6.10.25 an unpack given up: half a world, let go)
    if (bFill) {   // (3.6.10.6 a build only for the cache leaves nothing behind in memory: its meshes and its data were held until the next build, 100 MB and more of the 360's 512 after a full map)
        if (!stop) { logCache(bPreview ? "the preview" : "the full map"); fillDone(bTrack, bPreview); }
        spare->dropBuild(); }
    if (wTrack >= 0 && !have(wTrack, wPreview)) launch(wTrack, wPreview);
}
// --cachefill (tests): every track the cache keeps, built and kept now, on this thread
static void fillNow() {
    if (!tcache::on()) return; if (!spare) spare = new World();
    for (int t = 0; t < (int)TRACKS.size(); t++) if (tcache::keeps(t)) for (int p = 1; p >= (tcache::fulls() ? 0 : 1); p--) {
        bTrack = t; bPreview = p == 1; spare->preview = bPreview; spare->stopFlag = &stop; stop = false; spare->deferGPU = true; bFill = true; t0 = prof::now();
        body(); st = 0; logCache(bPreview ? "the preview" : "the full map"); fillDone(t, bPreview); spare->dropBuild();
    }
    bFill = false;
}
// 3.6.9 the cache filled while nobody needs the thread: each built-in track's preview and full map (and a server's
// tracks) built and kept once for this build of the game, in the menus (not in a race: the workers are the game's then)
static void fill() {
    // (3.6.10.6 only on the quiet screens: not the track select, where it held up the track you flicked to; not a race)
    if (st != 0 || !tcache::on() || !usable() || !(state == TITLE || state == CARSEL || state == OPTS || state == GARAGE) || fullPending || (wTrack >= 0 && !have(wTrack, wPreview))) return;
    { double f = tcache::freeMB(); if (f >= 0 && f < 220) return; }   // (the 360: only with memory to spare. Its first run with the cache ran out during one)
    for (int t = 0; t < (int)TRACKS.size(); t++) {
        if (!tcache::keeps(t)) continue;
        for (int p = 1; p >= (tcache::fulls() ? 0 : 1); p--) {   // (previews first: they make the track select instant)
            if (t < (int)filled.size() && (filled[t] & (p ? 1 : 2))) continue;
            launch(t, p == 1); bFill = true; return;
        }
    }
}
static void settle(int t) {   // before track t is needed in full now: take its full build in, or stop what is building
    if (st == 0) return;
    if (st == 1 && (bFill || !(bTrack == t && !bPreview))) stop = true;
    join();
    if (st == 2 && !stop && !bFill && bTrack == t && !bPreview) { wTrack = t; wPreview = false; adopt(); } else { st = 0; if (bFill) { spare->dropBuild(); bFill = false; } }
}
// the race start from the track select: on the preview, with the full map built meanwhile
static bool raceOnPreview(int t) {
    if (!usable()) return false;
    if (st != 0 && bFill) { stop = true; join(); st = 0; spare->dropBuild(); bFill = false; }   // (3.6.10.6 a build for the cache is never the race's world)
    if (st != 0 && bTrack == t && bPreview) { join(); if (builtWanted() || (st == 2 && !stop)) { wTrack = t; wPreview = true; adopt(); } else st = 0; }
    else if (st != 0) { stop = true; join(); st = 0; }
    if (W.id != t) { launch(t, true); join(); wTrack = t; wPreview = true; adopt(); }   // (no preview yet: one now, the short way)
    if (W.preview) { fullPending = true; want(t, false); }
    return true;
}
}  // namespace bgbuild
static void flushPendingTrack() { int t = pendingTrack >= 0 ? pendingTrack : bgbuild::st != 0 ? bgbuild::wTrack : W.preview ? W.id : -1; pendingTrack = -1; if (t >= 0) loadTrack(t); }
static void startRace() {
    netRace = false;
    raceLaps = champOn ? CHAMP_LAPS[champRound] : selLaps * std::max(1, W.def->lapMul);
    weather = selWeather; settleWeather();
    exploreMode = selMode == 1;
    rampage = false && (selMode == 2 || champOn); trialMode = selMode == 4 && !champOn;   // (5.0 no rampage: a race is a race. 5.1.7 rockets are back, rampage is not. 5.5.0 trialMode had gone into that comment: MANIC was a plain race since 5.1.7)
    trialLaps.clear(); for (int k = 0; k < 8; k++) trialSplit[k] = trialBestSplit[k] = 0; trialNewRecord = false;
    if (trialMode) { static bool loaded = false; if (!loaded) { loaded = true; loadTrial(); } trialRecord = trialBestFor(W.id, raceLaps); loadGhost(W.id); ghostCur.clear(); }
    setupCars(!exploreMode);
    raceT = 0;
    countdown = exploreMode ? 0 : 3.6f;
    timeLeft = 45;
    lapStart = 0;
    bestLapRace = 0;
    lastLap = 0;
    aiDmgTaken = aiOffT = 0; aiDmgWrecks = aiCrashes = 0;
    aiPasses = 0; aiHeadErr = aiLatMax = 0; aiHeadErrN = 0; for (auto& a : ai) { a.hp = 100; a.hurtShow = a.offT = 0; a.aiLatV = a.aiHead = a.aiPassT = 0; a.aiPassing = -1; a.aiPassSide = 0; }
    aiFinished = 0; finalPlace = 0; timeUp = false; wrongT = 0; sayClear(); state = RACE; place = exploreMode ? 1 : NAI + 1; introT = exploreMode ? 0 : INTRO_LEN;   // we start from the back of the grid, after the fly-in
    miniReset();
    if (exploreMode) say("FREE ROAM  -  FIND THE KEYS", SAY_INFO, 3.5f);
    if (champOn) { char cb[64]; snprintf(cb, sizeof cb, "CHAMPIONSHIP  -  ROUND %d OF 4", champRound + 1); say(cb, SAY_INFO, 3.5f); }
    else if (rampage) say("RAMPAGE  -  TOP 5 GO TO THE SHOWDOWN", SAY_INFO, 3.5f);
    else if (trialMode) say(ghostBest.empty() ? "MANIC  -  SET A LAP FOR YOUR GHOST" : "MANIC  -  BEAT YOUR GHOST", SAY_COOL, 3.5f);
}

// ---- multiplayer: react to what the server says ----
static void footReset(); static void netShdEnter(); static int netBotOf(int id); static void netStartRoam();
static void netStartRace() {
    if (nc.track < 0) return;   // (a custom track still on its way)
    footReset(); exploreMode = false; trialMode = false; raceLaps = nc.laps; if (stockOnline(true) || W.id != nc.track) buildOrLoad(nc.track);
    setupCars(true); int slot = 0; for (int i = 0; i < nc.id && i < net::MAXP; i++) if (nc.r[i].present && nc.r[i].racing) slot++;
    placeOnGrid(player, gridS(slot), gridLat(slot));
    raceT = 0; countdown = nc.phase == net::COUNTDOWN ? std::max(0.05f, nc.phaseT) : 0.01f; timeLeft = 999; lapStart = 0; bestLapRace = 0; lastLap = 0; introT = clampf(countdown - 0.6f, 0, INTRO_LEN);   // online: fly in while the server counts down
    aiFinished = 0; finalPlace = 0; timeUp = false; wrongT = 0; sayClear(); state = RACE; netRace = true; nc.finished = false; nc.finishT = 0;
}
static void netLeave(const char* why) { footReset(); netClose(why); netRace = false; raceLaps = LAPS; state = TITLE; if (stockOnline(false) || W.id != 0) buildOrLoad(0); selTrack = 0; setupCars(true); }
static void netReact() {
    if (!nc.on) { if (state == NETLOBBY || (netRace && (state == RACE || state == PAUSED || state == RESULTS))) netLeave(nc.error); return; }
    if (!nc.connected) return;
    if (state == NETJOIN) { state = nc.skipMenus ? NETLOBBY : CARSEL; if (nc.track >= 0) loadTrack(nc.track); }
    if (!nc.gotSnap) return;
    bool inRace = state == RACE || state == PAUSED || state == RESULTS;
    if ((nc.phase == net::COUNTDOWN || nc.phase == net::RACE) && nc.racing && (!(netRace && inRace) || (exploreMode && nc.track >= 0 && W.id != nc.track))) netStartRace();   // (from roaming: the space race)
    if (nc.phase == net::RACE && netRace && state == RACE && countdown > 0.3f) countdown = 0.02f;      // the server's clock wins
    if (nc.phase == net::SHOWDOWN && nc.sdGot && netRace && !netShd && inRace &&
            (nc.sd.siteKind != net::SITE_UNKNOWN || nc.sdSlotOf(nc.id) == 0 || (nc.sd.fighter[0] < net::MAXP && netBotOf(nc.sd.fighter[0]) >= 0)))
        netShdEnter(); // the podium gets out and fights; everyone else watches
    if (nc.phase == net::RESULTS && netRace && (state == RACE || state == PAUSED)) { state = RESULTS; resultsT = 0; }
    if (nc.phase == net::LOBBY && (nc.prevPhase != net::LOBBY || (netRace && inRace))) { footReset(); netRace = false; nc.ready = nc.autoReady; nc.finished = false; if (inRace || state == NETLOBBY) { state = NETLOBBY; if (nc.track >= 0) loadTrack(nc.track); } }
    if (state == NETLOBBY && nc.track >= 0 && W.id != nc.track) loadTrack(nc.track);
    if (nc.phase == net::ROAM && nc.track >= 0 && (state == NETLOBBY || (netRace && inRace && W.id != nc.track))) netStartRoam();   // a roam server: straight in (and on to the next track when it moves on)
    nc.prevPhase = nc.phase;
}

static bool showAI();
static void fireball(V3 p, V3 vel) {
    for (int i = 0; i < 46; i++) { V3 d = norm(V3(grng.r(-1, 1), grng.r(0, 1.4f), grng.r(-1, 1))); spawn(p + d * 0.5f, d * grng.r(3, 16) + vel * 0.25f, grng.r(0.5f, 1.1f), grng.r(0.8f, 1.6f), 2.5f, V3(2.4f, grng.r(0.5f, 1.3f), 0.12f), 0.6f, 1, 2.5f); }
    for (int i = 0; i < 26; i++) { V3 d = norm(V3(grng.r(-1, 1), grng.r(0.2f, 1.5f), grng.r(-1, 1))); spawn(p + d, d * grng.r(1, 6) + vel * 0.15f, grng.r(1.4f, 2.6f), grng.r(1.2f, 2.2f), 2.8f, V3(0.05f, 0.05f, 0.05f), 0.8f, 0, 2.0f); }
}
// an explosion at p, as loud and as violent as it is close (k = 1 is our own car)
// Rings on the water: where something hits or moves through it, a ring spreads out and fades (the water shader bends
// its surface by them). The newest eight are kept. amp: about 0.4 for a wading car, 1.5 for a blast
namespace ripple {
struct R { float x = 0, z = 0, t0 = -99, amp = 0; }; static R rs[8]; static int next = 0, made = 0; static const float LIFE = 2.6f;
static void add(float x, float z, float amp) { if (W.HW(x, z) > -0.03f) return; rs[next] = { x, z, T, amp }; next = (next + 1) % 8; made++;
    wsim::splash(x, z, 1.0f + 0.6f * amp, 0.30f * amp); }   // (3.6.10.3 and a push on the simulated water)
// 3.6.10.34 the rings' height there, as FS_WATER's rip() draws them (the options' WATER RINGS at their usual 100): what the jetski feels
static float h(float x, float z) {
    float s = 0;
    for (const R& r : rs) { float age = T - r.t0; if (age < 0 || age >= LIFE || r.amp <= 0) continue;
        float dx = x - r.x, dz = z - r.z, d = sqrtf(dx * dx + dz * dz) + 0.001f, rad = age * (3.0f + 1.6f * r.amp), life = clampf(1 - age / 2.6f, 0, 1);
        if ((d - rad) * (d - rad) > 9 * (1 + age * 1.4f)) continue;   // (3.6.10.43 well off its ring: under a ten-thousandth of it, no expf or sinf)
        float w = expf(-(d - rad) * (d - rad) / (1 + age * 1.4f)) * life * life * r.amp * RINGS_GAIN * 0.05f; s += sinf((d - rad) * 4.2f) * w; }
    return s;
}
}
// Something lands in the water: a column of mist thrown up (white, hanging a moment before it drifts down), a low
// skirt of spray thrown outward, and a ring on the water. k: about 0.4 for a car rolling in, 1.2 from a height, 2.5 for
// a UFO. No random numbers: the same splash every time
static void waterSplash(V3 p, float k) {
    ripple::add(p.x, p.z, clampf(0.6f + k * 0.7f, 0.5f, 2.5f)); if (g_noGL) return;
    int n = (int)((22 + 26 * std::min(k, 2.5f)) * optMist * 0.01f * MIST_GAIN); V3 w(0.88f, 0.94f, 1.0f); float r0 = 0.6f + 0.9f * k;   // (optMist: the options' SPLASH MIST)
    for (int i = 0; i < n && parts.size() < 5200; i++) {
        float a = i * 2.39996f, u = (i + 0.5f) / n, r = r0 * sqrtf(u);
        V3 at(p.x + cosf(a) * r, 0.15f, p.z + sinf(a) * r);
        if (i % 3) spawn(at, V3(cosf(a) * (0.6f + 1.4f * u), (7 + 9 * (1 - u)) * sqrtf(k) + (i % 5) * 0.6f, sinf(a) * (0.6f + 1.4f * u)), 1.2f + (i % 4) * 0.3f, 0.3f + 0.3f * k, 1.1f + 0.5f * k, w, 0.30f, 0, -6.5f);   // the column
        else spawn(at, V3(cosf(a) * (5 + 4 * k), 2.5f + (i % 3), sinf(a) * (5 + 4 * k)), 0.8f + (i % 3) * 0.2f, 0.4f + 0.3f * k, 2.0f, w, 0.5f, 0, -11);                                                          // the skirt
    }
    for (int i = 0; i < (int)(8 * optMist * 0.01f * MIST_GAIN + 0.5f) && parts.size() < 5200; i++) { float a = i * 0.785f; spawn(V3(p.x + cosf(a) * r0, 0.3f, p.z + sinf(a) * r0), V3(cosf(a) * 1.2f, 1.6f, sinf(a) * 1.2f), 2.4f, 1.2f * (0.6f + 0.4f * k), 1.6f, w, 0.10f, 0, 0.15f); }   // mist that hangs
}
static V3 earPos();   // (foot.h)
static bool otherWorld(V3 p) { return (p.y < -1500) != (earPos().y < -1500); }   // 5.0.2 (the user: "you can hear sound from the gauntlet in the city"): the Quake 2 level, 2 km under the island, and the island: not heard, felt or seen from one in the other
static void placedSfx(int s, V3 at, float vol);   // (foot.h)
static void blast(V3 p, V3 vel, float k) {
    physBlast(p, 4 + 6 * k); fireball(p, vel); if (otherWorld(p)) return; if (p.y < 2.5f && W.HW(p.x, p.z) < -0.03f) waterSplash(p, 1.0f); placedSfx(k > 0.75f ? gsfx::S_BOOM_BIG : ((int)(p.x * 7 + p.z * 3) & 1) ? gsfx::S_BOOM : gsfx::S_BOOM2, p, 1.5f); tone(70, 0.6f, 0.45f * k, 0, -40);   // (5.8.3 a recorded explosion, the big one up close; under it the old rumble, softer)
    { const float n = clampf(1.15f - len(p - camPos) / 85, 0, 1); quake((0.35f + 0.65f * std::min(1.0f, k)) * n * n); }   // (6.2.2)
    shake = std::max(shake, k); flashT = std::max(flashT, 0.7f * k * k); flashCol = V3(1, 0.8f, 0.5f); caT = std::max(caT, k); rumble(k, (int)(600 * k));
}
static float nearK(V3 p) { return clampf(1.3f - len(p - player.pos) / 80, 0.12f, 1); }
static void leaveWreck(const Car& c) {
    if (W.HW(c.pos.x, c.pos.z) < -0.2f && c.pos.y < 0.6f) return;            // it went into the water (the tunnel is dry)
    const CarSpec& S = SPECS[c.type]; V3 f(sinf(c.yaw), 0, cosf(c.yaw)), sd(cosf(c.yaw), 0, -sinf(c.yaw));
    Wreck w; w.pos = V3(c.pos.x, W.ground(c.pos.x, c.pos.z, c.pos.y + 0.6f), c.pos.z); w.yaw = c.yaw + grng.r(-0.3f, 0.3f); w.pitch = grng.r(-0.04f, 0.04f); w.roll = grng.r(-0.09f, 0.09f); w.age = 0; w.type = c.type; w.wheels = 0;
    w.si = W.nearest(w.pos.x, w.pos.z, w.pos.y); w.lat = (w.pos.x - W.ts[w.si].x) * W.ts[w.si].tz - (w.pos.z - W.ts[w.si].z) * W.ts[w.si].tx;
    for (int k = 0; k < 4; k++) {
        if (grng.f() < 0.4f) { w.wheels |= 1u << k; continue; }             // this wheel stays on the shell, the others fly off
        V3 wp = c.pos + sd * ((k & 1 ? 1 : -1) * S.tw) + f * (k < 2 ? S.wbF : -S.wbR) + V3(0, S.wr, 0), out = norm(wp - c.pos + V3(0, 0.6f, 0));
        debris.push_back({ wp, c.vel * 0.55f + out * grng.r(5, 11) + V3(0, grng.r(4, 9), 0), V3(grng.r(0, 6), grng.r(0, 6), 0), V3(grng.r(-9, 9), grng.r(-3, 3), 0), V3(0.17f, S.wr, S.wr), 0, false });
    }
    for (int k = 0; k < 7; k++) {
        V3 d = norm(V3(grng.r(-1, 1), grng.r(0.3f, 1.2f), grng.r(-1, 1)));
        debris.push_back({ c.pos + V3(0, 0.7f, 0) + d * 0.8f, c.vel * 0.5f + d * grng.r(4, 13), V3(grng.r(0, 6), grng.r(0, 6), grng.r(0, 6)), V3(grng.r(-8, 8), grng.r(-8, 8), grng.r(-8, 8)), V3(grng.r(0.35f, 0.95f), grng.r(0.025f, 0.05f), grng.r(0.25f, 0.6f)), 1, false });
    }
    wrecks.push_back(w); wrecksMade++;
}
// is there a wreck in our lane within `ahead` metres of sample i? If so, `lat` is the offset that clears it
#include "../game/wardenfx.h"
static bool dodge(int i, float myLat, float ahead, float& lat) {
    // everything in the way within `ahead` samples: wrecked cars, Warden feet, wrecked UFOs. If the line we're on is clear
    // of all of them, nothing to do; if not, the nearest line across the road that is (so dodging one never steers into another)
    struct Ob { float lat, r; }; Ob ob[24]; int no = 0;
    // (2.9.9.3 wrecks are ghosts now: nothing to steer round)
    for (auto& o : wfx::obs) { float d = (float)((o.si - i + W.n) % W.n); if (d < ahead && no < 24) ob[no++] = { o.lat, o.r + 0.6f }; }
    for (auto& o : W.jumpObs) { float d = (float)((o.si - i + W.n) % W.n); if (d < ahead && no < 24) ob[no++] = { o.lat, o.r }; }   // (a custom track's jumps: the bots go round)
    auto clear = [&](float l) { for (int k = 0; k < no; k++) if (fabsf(ob[k].lat - l) < ob[k].r + 1.4f) return false; return true; };
    if (!no || clear(myLat)) return false;
    float best = 1e9f;
    for (float l = -ROADW + 1.2f; l <= ROADW - 1.2f; l += 0.4f) if (clear(l) && fabsf(l - myLat) < fabsf(best - myLat)) best = l;
    if (best > 1e8f) {   // nowhere quite clear: the line with the most room
        float room = -1e9f; for (float l = -ROADW + 1.2f; l <= ROADW - 1.2f; l += 0.4f) { float m = 1e9f; for (int k = 0; k < no; k++) m = std::min(m, fabsf(ob[k].lat - l) - ob[k].r); if (m > room) { room = m; best = l; } }
    }
    lat = best; return true;
}
static void shieldPop(Car& c) {   // the shield breaks, taking the hit
    c.shield = 0; bool me = &c == &player; float nk = me ? 1 : clampf(1 - len(c.pos - player.pos) / 150, 0, 1);
    if (me) { shieldPopT = 1; tm.shieldSaves++; say("SHIELD SAVED YOU!", SAY_COOL, 1.8f); rumble(0.7f, 250); shake = std::max(shake, 0.3f); } else tm.aiShieldSaves++;
    if (nk > 0) { tone(880, 0.3f, 0.5f * nk, 2, -500); tone(1320, 0.2f, 0.35f * nk, 2, -700, 0.05f);
        for (int i = 0; i < 40; i++) { float a = i * 2.39996f, e = 1 - 2 * (i + 0.5f) / 40, r = sqrtf(1 - e * e); V3 d(cosf(a) * r, e, sinf(a) * r);
            spawn(c.pos + V3(0, 0.8f, 0) + d * 2.4f, c.vel + d * 9, 0.5f, 0.24f, 0, V3(0.6f, 2.4f, 4), 1, 1, 0); } }
}
static void explode(Car& c) {
    if (&c == &player && godOn()) { c.hp = 100; return; }   // (6.6)
    if ((&c == &player || (c.pos.x - player.pos.x) * (c.pos.x - player.pos.x) + (c.pos.z - player.pos.z) * (c.pos.z - player.pos.z) < 3600) && !me.on && crashCam <= 0) { crashCam = 1.0f; crashAt = c.pos; crashCams++;   // (3.6.10.60 seen from the side for a beat)
        V3 v = len(c.vel) > 1 ? norm(V3(c.vel.x, 0, c.vel.z)) : V3(sinf(c.yaw), 0, cosf(c.yaw)); V3 sd(v.z, 0, -v.x); crashSide = dot(sd, player.pos - c.pos) > 0 ? 1.0f : -1.0f; }
    tm.wrecks++; c.dead = true; c.sunk = false; c.deadT = 1.7f; blast(c.pos + V3(0, 0.8f, 0), c.vel, 1); placedSfx((rand() & 1) ? gsfx::S_GLASS : gsfx::S_GLASS2, c.pos + V3(0, 1.0f, 0), 1.0f); leaveWreck(c);   /* (5.8.3 its windows going) */ c.vel = V3(); c.vf = 0; slowT = 0.5f;
}
static void remoteWreck(const Car& c) { if (len(c.pos - player.pos) < 400) { blast(c.pos + V3(0, 0.8f, 0), c.vel, nearK(c.pos)); leaveWreck(c); } }
// ---- 2.6.3 car damage: in an offline race your car wears down. Knocks off walls and other cars, the bursts of
// rockets that miss (a mini Warden's shot ahead of you too) and cars blowing up beside you take its health (player.hp,
// the CAR meter on the HUD). Hurt, it smokes; badly hurt, it burns, and it loses top speed and pick-up as it gets
// worse; at none it is wrecked, and back on the road whole after the usual wait. It mends a little as you drive, all
// the way at the start/finish line or with a shield. Not in MANIC, online or free roam (which has its own rules), and
// a shield keeps every knock off. Only your car: the bots race on rails, and a rocket still wrecks them outright.
static float carDmgTaken = 0, carPerfMin = 1, carFix = 0, carDmgK = 1, cliCarHp = -1, cliBotHp = -1; static int carDmgWrecks = 0, carRepairs = 0;   // test metrics; carFix: the meter's flash on a repair; carDmgK: --cardmg K (tests); cliCarHp: --carhp N
static const float CAR_MEND = 0.8f;   // health a second it mends by itself
static bool carDamageOn() { return state == RACE && !netRace && !trialMode && !exploreMode && !showdownOn && countdown <= 0; }
static float carWear() { return carDamageOn() ? clampf((70 - player.hp) / 70, 0, 1) : 0.0f; }   // 0 fine (70 and up) .. 1 about to go
static float carTopK() { return 1 - 0.30f * carWear(); }     // top speed: down to 70%
static float carAccK() { return 1 - 0.40f * carWear(); }     // pick-up: down to 60%
static int dmgKindNow = 0; static std::vector<float> g_trouble;   // (4.2 the track audit: what hurt the car (1 a wall, 2 a car, 3 a gun, 0 the rest), where along the lap, how much: 3 floats each)
static void damageCar(float d) {
    if (godOn() || !carDamageOn() || player.dead || me.on || d <= 0 || player.shield > 0) return;
    if (g_trouble.size() < 600) { int br = -1; g_trouble.insert(g_trouble.end(), { W.loopPos(player.pos.x, player.pos.z, player.pos.y, &br), (float)dmgKindNow, d }); }
    d *= carDmgK; player.hp -= d; carDmgTaken += d; carPerfMin = std::min(carPerfMin, carTopK());
    if (player.hp <= 0) { player.hp = 0; carDmgWrecks++; explode(player); }   // (respawn() brings it back whole)
}
// 2.9.2 the computer drivers' cars take damage the same way: knocks, bursts beside them, and anything they are knocked
// into off the road. Their health shows over them when it is down; at none they are wrecked and come back after the
// usual wait. A hurt car is NOT slower (that is the player's alone). Same rule for when damage counts as the player's
static void damageBot(Car& a, float d, bool byMe) {
    if (!carDamageOn() || a.dead || d <= 0 || a.shield > 0) return;
    d *= carDmgK; if (d <= 0) return; a.hp -= d; a.hurtShow = 3; aiDmgTaken += d;   // (2.9.9.15 --cardmg scales theirs too)
    if (a.hp <= 0) { a.hp = 0; aiDmgWrecks++; explode(a); tm.wrecks--; if (byMe) say("WRECKED!", SAY_GOOD, 1.5f); }   // (tm.wrecks stays the player's own count: these are aiDmgWrecks)
}
static void repairCar() { if (carDamageOn() && player.hp < 100) { player.hp = 100; carRepairs++; carFix = 1; tone(660, 0.08f, 0.3f, 2); tone(990, 0.12f, 0.3f, 2, 0, 0.07f); } }
// 2.9.9.15 a rocket takes 30% of a car's health (four of them wreck it, sooner if it is already hurt), and knocks it about.
// Online as well: the car's health counts for rockets there too (other knocks don't)
static const float ROCKET_DMG = 30;
static void rocketKnock(Car& c) { c.vel = c.vel * 0.55f + V3(0, 3.5f, 0); c.vf *= 0.55f; c.yawRate += (grng.f() < 0.5f ? -1 : 1) * 2.2f; c.latV += grng.r(-4, 4); }
static void rocketMe() {
    if (player.dead) return; bool out = player.hp <= ROCKET_DMG + 0.5f; player.hp = std::max(0.0f, player.hp - ROCKET_DMG); rocketKnock(player); shake = std::max(shake, 0.6f); rumble(0.9f, 300);
    if (out) { player.hp = 0; carDmgWrecks++; explode(player); say("ROCKET HIT! WRECKED", SAY_WARN, 2); }
    else { char b[48]; snprintf(b, sizeof b, "ROCKET HIT!  CAR %d%%", (int)player.hp); say(b, SAY_WARN, 2); blast(player.pos + V3(0, 0.8f, 0), player.vel, 0.7f); }
}
static void netHitMe() { if (state == RACE && !player.dead && countdown <= 0 && player.shield > 0) { shieldPop(player); return; } if (state == RACE && !player.dead && countdown <= 0) rocketMe(); }
// a burst at p: how much of it reaches the car (none past r)
static void blastCar(V3 p, float r, float dmg) { float L = len(player.pos + V3(0, 0.6f, 0) - p); if (L < r) damageCar(dmg * (1 - L / r));
    for (auto& a : ai) { float La = len(a.pos + V3(0, 0.6f, 0) - p); if (La < r && La > 0.5f) damageBot(a, dmg * (1 - La / r), false); } }   // (2.9.2 the bots' cars too; not the one that went up: La > 0.5)
// smoke from under the bonnet once it is hurt, flames as well when it is badly hurt: looks only, its own dice
static void botDamageFx(float dt) {   // 2.9.2 a hurt bot smokes, a badly hurt one burns (looks only: its own dice)
    if (!carDamageOn() || g_noGL) return; static Rng fr; static float acc[NAI] = {};
    for (int q = 0; q < NAI; q++) { const Car& c = ai[q]; if (c.dead || c.hp >= 55 || len(c.pos - player.pos) > 220) continue; float k = clampf((55 - c.hp) / 55, 0, 1); V3 hood = c.pos + V3(sinf(c.yaw), 0, cosf(c.yaw)) * 1.4f + V3(0, 0.9f, 0);
        for (acc[q] += dt * (6 + 20 * k); acc[q] >= 1; acc[q] -= 1) { if (parts.size() > 5000) break; float life = 0.9f + 0.7f * fr.f();
            parts.push_back({ hood, V3(fr.r(-0.6f, 0.6f), fr.r(1.5f, 3.0f), fr.r(-0.6f, 0.6f)) + c.vel * 0.3f, life, life, 0.35f + 0.5f * k, 1.6f + k, V3(0.30f, 0.30f, 0.32f) * (1 - 0.7f * k), 0.5f, 0, fr.f(), 0.4f, 0 });
            if (c.hp < 25 && fr.f() < 0.7f) { float fl = 0.25f + 0.2f * fr.f(); parts.push_back({ hood + V3(0, 0.1f, 0), V3(fr.r(-0.5f, 0.5f), fr.r(2.0f, 4.0f), fr.r(-0.5f, 0.5f)) + c.vel * 0.6f, fl, fl, 0.3f + 0.2f * fr.f(), 0.5f, V3(3.2f, 1.1f + 0.6f * fr.f(), 0.2f), 0.9f, 1, fr.f(), 0.6f, 0 }); } } }
}
static void carDamageFx(float dt) {
    botDamageFx(dt);
    if (!carDamageOn() || player.dead || player.hp >= 55 || g_noGL) return;
    static Rng fr; static float acc = 0; float k = clampf((55 - player.hp) / 55, 0, 1); V3 hood = player.pos + V3(sinf(player.yaw), 0, cosf(player.yaw)) * 1.4f + V3(0, 0.9f, 0);
    for (acc += dt * (8 + 26 * k); acc >= 1; acc -= 1) {
        if (parts.size() > 5200) break; float sz = 0.35f + 0.5f * k, life = 0.9f + 0.7f * fr.f();
        parts.push_back({ hood + V3(fr.r(-0.3f, 0.3f), 0, fr.r(-0.3f, 0.3f)), V3(fr.r(-0.6f, 0.6f), fr.r(1.5f, 3.0f), fr.r(-0.6f, 0.6f)) + player.vel * 0.3f, life, life, sz, 1.6f + k,
                          V3(0.30f, 0.30f, 0.32f) * (1 - 0.7f * k), 0.5f, 0, fr.f(), 0.4f, 0 });
        if (player.hp < 25 && fr.f() < 0.7f) { float fl = 0.25f + 0.2f * fr.f();   // fire
            parts.push_back({ hood + V3(fr.r(-0.35f, 0.35f), 0.1f, fr.r(-0.35f, 0.35f)), V3(fr.r(-0.5f, 0.5f), fr.r(2.0f, 4.0f), fr.r(-0.5f, 0.5f)) + player.vel * 0.6f, fl, fl, 0.3f + 0.2f * fr.f(), 0.5f,
                              V3(3.2f, 1.1f + 0.6f * fr.f(), 0.2f), 0.9f, 1, fr.f(), 0.6f, 0 }); }
    }
}
static void stepWreckage(float dt, bool driving) {
    for (auto& w : wrecks) w.age += dt; for (auto& d : debris) d.age += dt;
    wrecks.erase(std::remove_if(wrecks.begin(), wrecks.end(), [](const Wreck& w) { return w.age >= WRECK_LIFE; }), wrecks.end());       // burnt out and gone
    debris.erase(std::remove_if(debris.begin(), debris.end(), [](const Debris& d) { return d.age >= WRECK_LIFE; }), debris.end());
    for (auto& w : wrecks) {
        if (len(w.pos - player.pos) > 260) continue;
        V3 at = w.pos + V3(grng.r(-0.9f, 0.9f), grng.r(0.5f, 1.1f), grng.r(-1.4f, 1.4f));
        if (w.age < 6 && grng.f() < dt * 30 * (1 - w.age / 6)) spawn(at, V3(grng.r(-0.4f, 0.4f), grng.r(1.5f, 3.5f), grng.r(-0.4f, 0.4f)), grng.r(0.35f, 0.7f), grng.r(0.35f, 0.7f), 0.8f, V3(2.6f, grng.r(0.7f, 1.4f), 0.15f), 0.55f, 1, 2.5f);
        if (w.age < 8.5f && grng.f() < dt * (w.age < 6 ? 9.0f : 4.0f)) spawn(at + V3(0, 0.5f, 0), V3(grng.r(-0.5f, 0.5f) + wx().wind * 4, grng.r(1.5f, 3.0f), grng.r(-0.5f, 0.5f)), grng.r(1.6f, 3.0f), grng.r(0.8f, 1.4f), 1.6f, V3(0.04f, 0.04f, 0.045f), 0.5f, 0, 1.6f);
        float dx = player.pos.x - w.pos.x, dz = player.pos.z - w.pos.z, d = sqrtf(dx * dx + dz * dz);
        if (false && driving && !player.dead && w.age < WRECK_LIFE - 1 && d < WRECK_R && d > 0.01f && fabsf(player.pos.y - w.pos.y) < 2) {   // (2.9.9.3 no longer solid: a ghost to drive through)
            float nx = dx / d, nz = dz / d, rv = player.vel.x * nx + player.vel.z * nz; player.pos.x += nx * (WRECK_R - d); player.pos.z += nz * (WRECK_R - d);
            if (rv < 0) { player.vel.x -= nx * rv * 1.2f; player.vel.z -= nz * rv * 1.2f; player.vel = player.vel * 0.9f; if (rv < -4) { tone(120, 0.25f, 0.5f, 1, 250); shake = std::max(shake, 0.4f); rumble(0.6f, 180); } }
        }
    }
    for (auto& d : debris) {
        V3 rel = d.p - player.pos; float sp = len(player.vel);
        if (driving && !player.dead && sp > 4 && dot(rel, rel) < 1.7f * 1.7f) {
            d.v = player.vel * 0.7f + norm(V3(rel.x, 0, rel.z) + V3(1e-3f, 0, 0)) * 3 + V3(0, 2.5f + sp * 0.05f, 0);
            d.spin = V3(grng.r(-8, 8), grng.r(-8, 8), grng.r(-8, 8));
            if (d.rest) tone(grng.r(900, 1500), 0.08f, 0.25f, 1, -500);
            d.rest = false;
        } // kick it down the road
        if (d.rest) continue;
        d.v.y -= GRAV * dt; d.p = d.p + d.v * dt; d.rot = d.rot + d.spin * dt;
        float g = W.ground(d.p.x, d.p.z, d.p.y + 0.5f) + (d.kind == 0 ? 0.17f : 0.04f);
        if (d.p.y < g) {
            d.p.y = g; d.v.y = fabsf(d.v.y) > 2 ? -d.v.y * 0.38f : 0; d.v.x *= 0.72f; d.v.z *= 0.72f; d.spin = d.spin * 0.6f;
            if (len(d.v) < 0.7f) { d.rest = true; d.v = V3(); d.rot.x = 0; d.rot.z = d.kind == 0 ? (float)M_PI / 2 : 0; }   // wheels end up on their side, panels flat
        }
    }
}
// ---- rockets ----
static Car* tgtCar(int t) {
    if (t >= 0 && t < NAI) return showAI() && state != TITLE ? &ai[t] : nullptr;
    if (t == TGT_ME) return state != TITLE ? &player : nullptr;
    if (t >= 16 && t < 16 + net::MAXP) { Remote& r = nc.r[t - 16]; return netRace && r.present && r.racing ? &r.car : nullptr; }
    return nullptr;
}
// 2.9.9.12 what a rocket of ours locks on to: only what is in front of us (the half ahead, 180 degrees), and a mini Warden
// there before any car (the nearest of them); else the nearest car there. TGT_MINI: it homes on the nearest mini as it flies
static const int TGT_MINI = 99; static V3 lockAt;   // (lockAt: where the HUD draws the lock on a mini)
static bool miniInFront(V3 from, V3 f, float range, V3& at);   // (minis.h)
static int pickTarget() {
    V3 f(sinf(player.yaw), 0, cosf(player.yaw)); int best = -1; float bd = 1e9f;
    if (miniInFront(player.pos, f, ROCKET_RANGE, lockAt)) return TGT_MINI;
    for (int t = 0; t < 16 + net::MAXP; t++) {
        if (t == TGT_ME) continue;
        Car* c = tgtCar(t); if (!c || c->dead) continue; V3 d = c->pos - player.pos; float l = len(d); if (l > ROCKET_RANGE || l < 0.01f) continue;
        if (dot(d, f) <= 0) continue;   // (behind us: never)
        if (l < bd) { bd = l; best = t; }
    }
    return best;
}
// 2.9.8.3 the held items: use the selected one (or the other, if that's all you have), switch between them
static void useItem() {
    if (state != RACE || player.dead || me.on || showdownOn || countdown > 0) return;
    int pick = itemSel; if ((pick == 0 ? heldShields : heldGhosts) == 0) pick ^= 1;
    if (pick == 0 && heldShields > 0 && player.shield <= 0) { heldShields--; shieldsUsed++; player.shield = SHIELD_TIME; repairCar(); say("SHIELD UP", SAY_COOL, 1.5f); tone(523, 0.12f, 0.45f, 2); tone(784, 0.12f, 0.45f, 2, 0, 0.09f); tone(1047, 0.25f, 0.45f, 2, 0, 0.18f); rumble(0.4f, 200); }
    else if (pick == 1 && heldGhosts > 0 && ghostT <= 0) { heldGhosts--; ghostsUsed++; ghostT = GHOST_TIME; say("GHOST: 7 SECONDS, NOTHING HITS YOU", SAY_COOL, 1.8f); tone(330, 0.5f, 0.4f, 1, 900); tone(660, 0.5f, 0.3f, 1, -500, 0.1f); rumble(0.3f, 300); }
    else tone(180, 0.08f, 0.3f, 2);   // (nothing to use, or one already on)
}
static void switchItem() { if (state != RACE || me.on) return; itemSel ^= 1; itemFlash = 1; tone(700, 0.06f, 0.3f, 2); }
static void stepItems(float dt) {   // update(): the ghost's clock, the ghost pick-ups (in a race, not while roaming)
    itemFlash = std::max(0.0f, itemFlash - dt * 2);
    if (ghostT > 0) { ghostT = std::max(0.0f, ghostT - dt); if (ghostT == 0) { say("GHOST OFF", SAY_COOL, 1.2f); tone(500, 0.2f, 0.3f, 2, -300); } }
    if (state != RACE || player.dead || me.on || showdownOn || exploreMode || trialMode) return;
    for (int k = 0; k < nGhostPU; k++) {
        GhostPU& g = ghostPU[k]; if (g.lapTaken == player.lap || heldGhosts >= MAXHELD || std::max(player.lap, 1) < g.fromLap) continue; V3 d = g.p - (player.pos + V3(0, 0.8f, 0)); if (dot(d, d) > 3.3f * 3.3f) continue;
        g.lapTaken = player.lap; heldGhosts++; itemSel = 1; itemFlash = 1; say(heldGhosts > 1 ? "ANOTHER GHOST HELD" : "GHOST HELD - USE IT TO PASS THROUGH THEM", SAY_COOL, 1.8f); tone(392, 0.15f, 0.4f, 2); tone(784, 0.3f, 0.35f, 1, 0, 0.1f); rumble(0.3f, 200);
        for (int i = 0; i < 20; i++) { float a = i * 2.39996f; spawn(g.p, V3(cosf(a) * 5, 2 + (i % 4), sinf(a) * 5), 0.7f, 0.25f, 0, V3(0.7f, 0.9f, 1.4f), 1, 1, -2); }
    }
}
static void fireRocket() {
    if (state != RACE || player.dead || countdown > 0 || fireCD > 0) return;
    if (ammo <= 0) { tone(180, 0.08f, 0.3f, 2); return; }
    V3 f(sinf(player.yaw), 0, cosf(player.yaw)); ammo--; fireCD = 0.35f; tm.rocketsFired++;
    rockets.push_back({ player.pos + f * 2.3f + V3(0, 0.75f, 0), f * (std::max(player.vf, 0.0f) + 42) + V3(0, 1.5f, 0), 5.0f, pickTarget() });
    tone(420, 0.55f, 0.6f, 1, 3800); tone(110, 0.25f, 0.5f, 0, -50); shake = std::max(shake, 0.25f); rumble(0.6f, 200);
}
static bool miniNear(V3 p, float r); static void blastMinis(V3 p, float r, float dmg, int by = 0); static bool miniAhead(V3 p, V3 dir, V3& at); static bool miniNearest(V3 p, float range, V3& at);   // (minis.h) 2.6.3: our rockets go off at a mini Warden and hurt the ones near the burst
static const float ROCKET_BLAST_R = 7.0f, ROCKET_BLAST_DMG = 90;
static void rocketHit(int t, V3 at, int owner) {
    Car* c = tgtCar(t); if (!c) return;
    if (c->shield > 0) { shieldPop(*c); blast(at, V3(), nearK(at) * 0.5f); return; }   // a shield takes the rocket
    if (owner == -1) { tm.rocketHits++; say("DIRECT HIT!", SAY_GOOD, 1.6f); blastMinis(at, ROCKET_BLAST_R, ROCKET_BLAST_DMG); } else tm.aiRocketHits++;
    if (t == TGT_ME) { rocketMe(); return; }
    blast(c->pos + V3(0, 0.8f, 0), c->vel, nearK(at) * 0.7f);
    if (t < NAI) {   // (2.9.9.15 30% of its health; at none it is wrecked, out for three seconds)
        if (owner == -1) tm.rocketDmg += (int)ROCKET_DMG;
        bool out = c->hp <= ROCKET_DMG + 0.5f; c->hp = std::max(0.0f, c->hp - ROCKET_DMG); c->hurtShow = 3; rocketKnock(*c);
        if (out) { c->hp = 0; blastCar(c->pos, 6.0f, 25); leaveWreck(*c); c->dead = true; c->deadT = 3.0f; c->speed = 0; c->vel = V3(); if (owner == -1) { tm.rocketWrecks++; say("WRECKED!", SAY_GOOD, 1.5f); } }
    }
    else { nc.hitId = (uint8_t)(t - 16); nc.hitSeq++; netHitBot(t - 16); }                             // another player: their own game blows them up (a bot we drive: ours does)
}
static void grabShield(int who, Car& c) {   // drive through a shield that is there: it is ours, and gone for everyone else until our next lap
    for (int k = 0; k < nShieldPU; k++) {
        ShieldPU& u = shieldPU[k]; if (!puHere(u)) continue; V3 d = u.p - (c.pos + V3(0, 0.8f, 0)); if (dot(d, d) > 3.3f * 3.3f) continue;
        if ((who == -1 ? std::max(player.lap, 1) : carLap(who) + 1) < u.fromLap) continue;   // (2.9.8.4 not out yet for this car)
        if (who == -1 && heldShields >= MAXHELD) continue;   // (2.9.8.3 your hands are full: it stays for someone else)
        u.holder = who; u.at = carDist(who); if (who != -1) c.shield = SHIELD_TIME; float nk = who == -1 ? 1 : clampf(1 - len(c.pos - player.pos) / 150, 0, 1);
        if (who == -1) { tm.shields++; heldShields++; itemSel = 0; itemFlash = 1; say(heldShields > 1 ? "ANOTHER SHIELD HELD" : "SHIELD HELD - USE IT WHEN YOU NEED IT", SAY_COOL, 1.8f); rumble(0.4f, 200); } else tm.aiShields++;   // (2.9.8.3 kept, not used at once)
        if (nk > 0) { tone(523, 0.12f, 0.45f * nk, 2); tone(784, 0.12f, 0.45f * nk, 2, 0, 0.09f); tone(1047, 0.25f, 0.45f * nk, 2, 0, 0.18f);
            for (int i = 0; i < 24; i++) { float a = i * 2.39996f; spawn(u.p, V3(cosf(a) * 6, 3 + (i % 5), sinf(a) * 6), 0.6f, 0.22f, 0, V3(0.6f, 2.4f, 4), 1, 1, -3); } }
        return;
    }
}
static void shieldSparks(const Car& c, float dt, float& acc) {   // a ring of sparks circling the car; it flickers in its last three seconds
    bool show = c.shield > 3 || fmodf(c.shield, 0.25f) < 0.15f;
    static unsigned seq = 0;   // each spark a golden-angle step round from the last, so the shell is all round the car
    for (acc += dt * 120; acc >= 1; acc -= 1) if (show) {
        seq++; float a = seq * 2.39996f + T * 3, e = (((seq * 37) % 101) / 50.0f - 1) * 0.85f, r = sqrtf(1 - e * e);
        if (parts.size() < 5200)
            parts.push_back({c.pos + V3(cosf(a) * r * 2.4f, 0.8f + e * 1.6f, sinf(a) * r * 2.4f), c.vel, 0.12f, 0.12f, 0.2f, 0, V3(0.5f, 2.0f, 3.4f),
                    0.9f, 1, (seq % 97) / 97.0f, 0, 0}); // (not spawn(): no draw from the race's random numbers, so a shield changes nothing else)
    }
}
// 2.6.3 INCOMING: a rocket fired at you (a Warden's revenge rocket, a bot's) flashes INCOMING! with a warning tone,
// and while any is in flight an arrow round the middle of the screen points at the nearest. Looks and sound only
static int incomingSaid = 0, incomingMax = 0; static float incomingT = 0, incomingFlight = 0;   // incomingT: the flash; test metrics: warnings, most at once, seconds an arrow was up
static void incoming() { incomingT = 1.6f; incomingSaid++; tone(1180, 0.09f, 0.45f, 2); tone(1180, 0.09f, 0.45f, 2, 0, 0.14f); tone(1580, 0.16f, 0.45f, 2, 0, 0.28f); rumble(0.3f, 120); }
static int incomingNow() { int n = 0; for (const Rocket& r : rockets) if (r.target == TGT_ME) n++; return n; }
static void incomingStep(float dt) { incomingT = std::max(0.0f, incomingT - dt); int n = state == RACE && !player.dead ? incomingNow() : 0; incomingMax = std::max(incomingMax, n); if (n) incomingFlight += dt; }
// bots: one rocket each lap (2.9.9.3: given, not picked up; they take no crates, shields or ghosts), fired at a car
// close ahead of them, us included. 2.9.9.31 none in free roam (they aren't racing anyone: bunched at the start they
// fired at each other and the rockets flew on into buildings), and only with a clear line to the target, no wall between.
static float rayWorld(V3 o, V3 d, float maxT, bool cars, int* what);   // (foot.h)
static void botWeapons(float dt) {
    static float sparkAcc[NAI] = {};
    for (int k = 0; k < NAI; k++) {
        Car& c = ai[k]; if (c.dead || c.finishT >= 0) continue;
        int lap = carLap(k);
        if (c.botRLap != lap) { c.botRLap = lap; c.botAmmo = exploreMode || !raceGuns ? 0 : 1; if (!exploreMode && raceGuns) tm.aiCrates++; }   // a new lap: its one rocket (one unfired is not kept for later)
        if (c.botSLap != lap) { c.botSLap = lap; c.botShields = 1; }   // 2.9.9.15 and its one shield
        for (Rocket& r : rockets) if (r.target == k && r.owner != k && !r.shieldRoll && len(r.p - c.pos) < 30) {   // a rocket coming for it: about half the time it gets its shield up in time
            r.shieldRoll = true; if (c.botShields > 0 && c.shield <= 0 && grng.f() < 0.55f) { c.botShields--; c.shield = SHIELD_TIME; tm.aiShieldsUp++; float nk = clampf(1 - len(c.pos - player.pos) / 150, 0, 1); if (nk > 0) tone(523, 0.12f, 0.4f * nk, 2); }
        }
        if (c.shield > 0) { c.shield = std::max(0.0f, c.shield - dt); if (len(c.pos - player.pos) < 150) shieldSparks(c, dt, sparkAcc[k]); }
        c.botFireCD = std::max(0.0f, c.botFireCD - dt);
        if (c.botAmmo <= 0 || c.botFireCD > 0) continue;
        V3 f(sinf(c.yaw), 0, cosf(c.yaw)); int best = -1; float bd = 110; V3 at;
        if (!exploreMode && miniInFront(c.pos, f, 110, at)) best = TGT_MINI;   // 2.9.9.15 a mini Warden ahead: it goes for that first, as yours do (in a race: free roam's minis are yours to fight)
        else for (int t = 0; t <= NAI; t++) {   // t == NAI: us
            Car* o = t == NAI ? (exploreMode || player.dead || me.on ? nullptr : &player) : t == k ? nullptr : &ai[t];
            if (!o || o->dead) continue; V3 d = o->pos - c.pos; float l = len(d); if (l < 4 || l > bd || dot(d, f) < 0.85f * l) continue;
            if (rayWorld(c.pos + V3(0, 1.2f, 0), d * (1 / l), l, false, nullptr) < l - 3) continue;   // (2.9.9.31 a wall between: not this one)
            best = t == NAI ? TGT_ME : t; bd = l;
        }
        int wu = -1; V3 wa;   // 2.9.9.15 nothing else ahead: a Warden close by and ahead gets one (it bursts on it: nothing brings a Warden down)
        if (best < 0 && !exploreMode) { float wd = 130; for (int u = 0; u < mech::count(); u++) { V3 a, d; mech::muzzle(mech::unit[u], mechT, a, d); a.y -= 3; V3 to = a - c.pos; float l = len(to); if (l < wd && l > 20 && dot(to, f) > 0.8f * l) { wd = l; wu = u; wa = a; } } }
        if ((best < 0 && wu < 0) || grng.f() > dt * (wu >= 0 ? 0.25f : 0.5f)) continue;   // a moment's aim before it lets go
        c.botAmmo--; c.botFireCD = 2.5f; tm.aiRocketsFired++; if (best == TGT_ME) { tm.rocketsAtMe++; incoming(); }
        if (best == TGT_MINI) tm.aiAtMinis++;
        Rocket r{ c.pos + f * 2.3f + V3(0, 0.75f, 0), f * (std::max(c.speed, 0.0f) + 42) + V3(0, 1.5f, 0), 5.0f, best }; r.owner = k;
        if (wu >= 0) { r.target = -1; r.aimed = true; r.aim = wa; r.life = 6.0f; tm.aiAtWardens++; }
        rockets.push_back(r);
        float nk = clampf(1 - len(c.pos - player.pos) / 160, 0, 1); if (nk > 0) { tone(420, 0.55f, 0.5f * nk, 1, 3800); tone(110, 0.25f, 0.4f * nk, 0, -50); }
    }
}
static void stepRockets(float dt) {
    fireCD = std::max(0.0f, fireCD - dt);
    for (size_t i = 0; i < rockets.size();) {
        Rocket& r = rockets[i]; Car* c = tgtCar(r.target); if (c && c->dead) c = nullptr;
        float sp = std::min(len(r.v) + 75 * dt, 115.0f); V3 dir = norm(r.v), tp; bool done = false;
        if (c && r.lob > 0 && r.lob < 3) {   // a lob: climb, then across at the cruise height, then down
            tp = c->pos + V3(0, 0.6f, 0); V3 h(tp.x - r.p.x, 0, tp.z - r.p.z); float hd = len(h); h = hd > 0.01f ? h * (1 / hd) : V3(0, 0, 0);
            if (r.lob == 1 && r.p.y >= r.cruise - 3) r.lob = 2;
            if (r.lob == 2 && hd < (r.p.y - tp.y) * 0.55f + 8) r.lob = 3;
            V3 want = r.lob == 1 ? norm(V3(0, 1, 0) + h * 0.45f) : norm(h + V3(0, clampf((r.cruise - r.p.y) * 0.08f, -0.4f, 0.4f), 0));
            float cs = clampf(dot(dir, want), -1, 1), a = acosf(cs), th = 2.8f * dt; if (a <= th || a < 1e-3f) dir = want; else dir = norm(dir * sinf(a - th) + want * sinf(th));
            sp = std::min(sp, 80.0f);
        } else if (!c && !r.aimed && r.owner >= -1 && r.target == TGT_MINI && miniNearest(r.p, 200, tp)) {   // (2.9.9.15 a bot's too)   // 2.9.9.12 locked on a mini: the nearest one, wherever it went
            V3 want = norm(tp - r.p); float cs = clampf(dot(dir, want), -1, 1), a = acosf(cs), th = 4.5f * dt;
            if (a <= th || a < 1e-3f) dir = want; else dir = norm(dir * sinf(a - th) + want * sinf(th));
        } else if (!c && !r.aimed && r.owner == -1 && miniAhead(r.p, dir, tp)) {   // ours with no car to go for: it homes on a mini Warden ahead (2.6.3)
            V3 want = norm(tp - r.p); float cs = clampf(dot(dir, want), -1, 1), a = acosf(cs), th = 3.5f * dt;
            if (a <= th || a < 1e-3f) dir = want; else dir = norm(dir * sinf(a - th) + want * sinf(th));
        } else if (!c && r.aimed) {   // to a point: turn towards it like at a car, and go off when there
            tp = r.aim; V3 want = norm(tp - r.p); float cs = clampf(dot(dir, want), -1, 1), a = acosf(cs), th = 3.5f * dt;
            if (a <= th || a < 1e-3f) dir = want; else dir = norm(dir * sinf(a - th) + want * sinf(th));
            sp = std::min(sp, 95.0f);
        } else if (c) {   // turn towards where the target will be, at up to 4.5 rad/s, shedding speed in a hard turn (so it can come about for a car behind us)
            tp = c->pos + V3(0, 0.6f, 0); V3 want = norm(tp + c->vel * std::min(len(tp - r.p) / sp, 0.6f) - r.p);
            float cs = clampf(dot(dir, want), -1, 1), a = acosf(cs), th = (r.lob ? 7.0f : 4.5f) * dt;   // (a lob's dive turns hard: it comes down on the car)
            if (a > 3.0f) { want = norm(want + V3(dir.z, 0, -dir.x) * 0.3f); cs = clampf(dot(dir, want), -1, 1); a = acosf(cs); }
            if (a <= th || a < 1e-3f) dir = want; else dir = norm(dir * sinf(a - th) + want * sinf(th));
            sp = std::min(sp, 115.0f * (0.45f + 0.55f * std::max(cs, 0.0f)));
        }
        r.v = dir * sp; r.p = r.p + r.v * dt; r.life -= dt;
        if (getenv("FCF_TRACE")) fprintf(stderr, "rocket life %.2f p %.0f %.1f %.0f sp %.0f tgt %d dist %.1f ground %.1f\n", r.life, r.p.x, r.p.y, r.p.z, sp, r.target, c ? len(tp - r.p) : -1.0f, W.ground(r.p.x, r.p.z, r.p.y + 1.5f));
        spawn(r.p - dir * 0.6f, dir * -6 + V3(grng.r(-1, 1), grng.r(-1, 1), grng.r(-1, 1)), 0.12f, 0.22f, 0.5f, V3(6, 3.2f, 0.8f), 1, 1, 0);
        for (int k = 0; k < 2; k++) spawn(r.p - dir * (0.8f + k * 0.9f), V3(grng.r(-0.6f, 0.6f), grng.r(0.2f, 1.0f), grng.r(-0.6f, 0.6f)), grng.r(0.7f, 1.2f), 0.22f, 1.3f, V3(0.75f, 0.75f, 0.78f), 0.35f);
        if (c && len(tp - r.p) < 2.9f) { if (r.lob) lobHits++; rocketHit(r.target, r.p, r.owner); done = true; }
        else if ((r.owner == -1 || r.target == TGT_MINI) && !r.aimed && miniNear(r.p, 1.6f)) { blast(r.p, V3(), nearK(r.p) * 0.8f); blastMinis(r.p, ROCKET_BLAST_R, ROCKET_BLAST_DMG, r.owner == -1 ? 0 : -1); done = true; }   // ours, at a mini Warden: it goes off
        else if (!c && r.aimed && len(r.aim - r.p) < 2.5f) { Rng keep = grng; blast(r.p, V3(), nearK(r.p)); blastCar(r.p, 7.0f, 35); grng = keep; if (r.fells) fall::collapse(r.aim); done = true; }   // (a scripted rocket's burst: its sparks must not change the race's dice)
        else {
            // it skims the ground like a cruise missile, so crests and dips do not stop it; walls and cliffs do
            V3 q = r.p, vv = r.v; float imp = 0, g = W.ground(r.p.x, r.p.z, r.p.y + 1.5f);
            if (r.life <= 0 || r.p.y < g - 1.2f || W.collide(q, vv, 0.35f, imp)) { Rng keep = grng; blast(r.p, V3(), nearK(r.p) * 0.7f); if (r.owner == -1) { blastMinis(r.p, ROCKET_BLAST_R, ROCKET_BLAST_DMG); } else { if (r.target == TGT_MINI) blastMinis(r.p, ROCKET_BLAST_R, ROCKET_BLAST_DMG, -1); blastCar(r.p, 7.0f, 35); } if (r.aimed) grng = keep; if (r.aimed && r.fells) fall::collapse(r.aim); done = true; }
            else if (r.p.y < g + 0.8f) { r.p.y = g + 0.8f; r.v.y = std::max(r.v.y, 0.0f); }
        }
        if (done) { rockets[i] = rockets.back(); rockets.pop_back(); } else i++;
    }
}
