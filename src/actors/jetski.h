#pragma once
// jetski.h - 3.6.10.25 a jetski on Bayside Breaker's lake, there to ride in free roam.
// Part of game.cpp, which includes it after crafted.h and before scene.h (which draws it).
//
// Bayside Breaker (track 2 in the menu, TRACKS[1]) has a lake in its middle, between the town and the causeway. In
// free roam a jetski is moored at its edge, on the side nearest the road, bobbing on the swell. Get out of the car, walk
// to it and press GET OUT / IN (G; the D-pad's down) to ride it: accelerate, brake and steer as in the car. It rides on
// the simulated water's surface and leaves a wake in it (on HIGH), spray at speed, and stops where the water ends.
// GET OUT / IN again near the shore: you step off onto it (out on the lake you are told to ride to the shore). It stays where you left it until
// free roam ends or the track changes; then it is back at its mooring.
// Offline free roam only for now (online, the others' games would not show it).
// 3.6.10.41 the 360: each jetski step logged the first time it is taken (Bayside Breaker and Marine Mayhem locked it up)
#ifdef FCF_GFX_XSDK
#define JET_ONCE(what) do { static bool said = false; if (!said) { said = true; xsdk_log_write("jetski: %s", what); } } while (0)
#else
#define JET_ONCE(what) do {} while (0)
#endif
namespace jet {
static const int TRACK = 1;   // Bayside Breaker
static bool have = false, riding = false; static int worldGen = -1;
static V3 home; static float homeYaw = 0;   // the mooring
// 3.6.10.36 a jetski: everything one is, so a race can have ten (marine.h) and each rides the same physics, ride(). Yours
// is `mine`; the names below (pos, yaw, ...) are yours, as they were before there could be more than one
struct Ski {
    V3 pos, vel; float yaw = 0, vf = 0, wakeT = 0, roll = 0;
    float steerS = 0, bumpS = 0, lastVy = 0;   // (3.6.10.26 for the rider: the bars, the bumps)
    float pitchRate = 0, rollRate = 0;          // (3.6.10.26 afloat)
    float vy = 0, yawRate = 0, pitch = 0, gasS = 0, airT = 0, boostT = 0, plane = 0; bool inAir = false; int airs = 0; float maxAirT = 0;
    float leanS = 0, wipeT = 0;                 // (3.6.10.32 the rider's weight fore and aft, smoothed; a wipeout's time left)
    int landings = 0, cleanLandings = 0, stuffs = 0, wipeouts = 0; float yawMax = 0, travelled = 0, topSpeed = 0; int beachings = 0; float wakeFelt = 0, wobble = 0;   // (tests)
    int trail = 0;     // its wake: wake::trails[trail]
    int spec = 0;      // which ski it is (SKIS: its top speed, thrust, turn, grip)
    bool mine = false; // yours: you hear its landings, see WIPEOUT, and the tests measure it
};
static Ski mine = [] { Ski k; k.mine = true; return k; }();
static V3 shownAt(const Ski& s);   // 3.6.10.69 where it is drawn
static V3& pos = mine.pos; static float& yaw = mine.yaw; static float& vf = mine.vf; static float& wakeT = mine.wakeT; static float& roll = mine.roll; static float sprayT = 0;
// 3.6.10.25 the handling: velocity apart from the heading (it slides in a hard turn), a yaw rate with inertia, the
// hull up on the plane above about 7 m/s, the throttle steering it (a jet steers with its thrust: off the throttle it
// barely turns), boost on the nitro, riding the swell and the wake, airborne off a crest, nose up under power
static float& steerS = mine.steerS; static float& bumpS = mine.bumpS; static float& lastVy = mine.lastVy; static float& pitchRate = mine.pitchRate; static float& rollRate = mine.rollRate;
static V3& vel = mine.vel; static float& vy = mine.vy; static float& yawRate = mine.yawRate; static float& pitch = mine.pitch; static float& gasS = mine.gasS; static float& airT = mine.airT;
static float& boostT = mine.boostT; static float& plane = mine.plane; static bool& inAir = mine.inAir; static int& airs = mine.airs; static float& maxAirT = mine.maxAirT;
static float& leanS = mine.leanS; static float& wipeT = mine.wipeT;
static int& landings = mine.landings; static int& cleanLandings = mine.cleanLandings; static int& stuffs = mine.stuffs; static int& wipeouts = mine.wipeouts; static float& yawMax = mine.yawMax;
static bool drawn = false; static int seenGun = -1, gunShots = 0, holsters = 0;   // 3.6.10.33 a gun out on it (tests: shots from the seat, holsters and draws)
static float cliLeanAir = 2;
static const float OWN_WAKE = 0.5f; static float& wakeFelt = mine.wakeFelt; static bool cliNoWakeFeel = false, cliCalmLake = false;   // (tests: the most wake under it, m; --nowakefeel: the water as before; 3.6.10.38 --calmlake: no roaming sets, to feel a wake alone)   // 3.6.10.34 s before its own wake is under it to feel (younger, the stern would sit on its own crest)   // --jetlean F (tests): the autopilot's lean in the air held at F (else it sets up its landings)

// ---- how it floats: every setting in one place (3.6.10.27 after Kerner's water model for boats in games; tuned in
// .28 so it lies on the waves at speed, and .30 so its roll is the lean the turn asks for) ----
namespace hull {
// (3.6.10.32 not const: models/jetski.cfg can set any of these, read each time you get on; see docs/jetski.cfg)
static float MASS = 420;          // kg, the ski and you
static float IP = 340, IR = 75;   // kg m^2: pitch (its 3.1 m length) and roll (its width and you on it)
// its bottom as 15 patches, 5 along and 3 across, each pushed up by the water over it
static const float XS[3] = { -0.5f, 0, 0.5f }, ZS[5] = { -1.3f, -0.65f, 0, 0.65f, 1.3f };
static float K = 6000;            // N/m a patch: it answers the water at about 2.3 Hz, well above the waves it meets
                                  // at speed, so it lies on them instead of lagging and rocking to its own beat
static float C = 570;             // N s/m a patch: about 0.7 of critical, so it settles without overshooting
static float KEEL = 0.134f;       // m, the patches above its middle, so it still sits about 18 cm deep
static float DEPTH_MAX = 0.5f;    // m: deeper than this a patch pushes no harder
static float LIFT_OUT = 0.6f;     // the water's hold on a hull rising out of it, against 1 going in: let go a little,
                                  // so it leaves the water off a crest
static float PLANE_LIFT = 0.16f, BOOST_LIFT = 0.05f, BOW_LIFT = 0.25f;   // m: up on the plane, the bow the most
static float DRAW_SINK = -0.17f, DRAW_SINK_PLANE = 0.12f;   // 3.6.10.69 drawn this far lower than it floats (less up on the plane): it sat on the water, not in it (the user). 3.8.6 the user's own tuning (their jetski.cfg): drawn 17 cm higher, the hull out of the water
static float PLANE_BITE = 0.3f;   // more damping on the plane (more and it lags the waves)
// what you do to it: the lean into a turn and the nose up under power
static float BANK_PER = 0.045f, BANK_MAX = 0.55f;   // rad of lean per m/s^2 sideways, and the most
static float NOSE_GAS = 0.15f, NOSE_PLANE = 0.6f, NOSE_BOOST = 0.05f;   // rad
// the rider on the plane: the waves' side slope tips it this much less, and the rider holds the lean
static float SKIM = 0.65f, HOLD_K = 80, HOLD_C = 14;
// in the air: the nose drops, and the rider levels it so it lands flat
static float AIR_NOSE = -0.45f, AIR_PITCH_DAMP = 0.2f, AIR_LEVEL_K = 14, AIR_LEVEL_C = 5;
static float PITCH_MAX = 0.7f, ROLL_MAX = 0.8f;   // rad
static float STEP = 0.008f;       // s: small steps for a slow frame
// 3.6.10.32 the rider's weight, fore and aft (left stick up and down; I and K): forward, the nose goes down and digs
// in, so it carves tighter and grips; back, the nose comes up, a little faster and looser, more air off a crest. In
// the air it is how you set up the landing
static float LEAN_NOSE = 0.12f;   // rad the nose goes down (forward) or up (back) on the water
static float LEAN_CARVE = 0.35f;  // forward: this much more turn; back: this much less
static float LEAN_GRIP = 0.5f;    // forward: this much more sideways grip
static float LEAN_DRAG = 0.04f;   // forward: drag this much up (it is digging in); back: down
static float AIR_LEAN = 6.0f;     // rad/s^2 of pitch from your weight in the air (quick: most hops are under half a second)
// 3.6.10.32 landings, judged as it touches down after at least LAND_AIR s in the air, by its nose against the water's
// slope (rad) and its roll: flat keeps your speed and a little more; nose in costs speed; very crooked, a wipeout
static float LAND_AIR = 0.3f, LAND_FLAT = 0.2f, LAND_FLAT_ROLL = 0.25f, LAND_GAIN = 1.06f;
static float LAND_STUFF = 0.2f, LAND_STUFF_KEEP = 0.6f, LAND_TAIL_KEEP = 0.9f;
static float WIPE_NOSE = 0.45f, WIPE_ROLL = 0.45f, WIPE_KEEP = 0.1f, WIPE_TIME = 1.2f;
// its stiffness on flat water, which the pushes above are scaled to
static float KP() { return 3 * K * (2 * 1.69f + 2 * 0.4225f); }
static float KR() { return 10 * K * 0.25f; }
// every setting by its name in the file
struct Setting { const char* name; float* v; };
static const Setting ALL[] = {
    { "MASS", &MASS }, { "IP", &IP }, { "IR", &IR }, { "K", &K }, { "C", &C }, { "KEEL", &KEEL }, { "DEPTH_MAX", &DEPTH_MAX },
    { "LIFT_OUT", &LIFT_OUT }, { "PLANE_LIFT", &PLANE_LIFT }, { "BOOST_LIFT", &BOOST_LIFT }, { "BOW_LIFT", &BOW_LIFT },
    { "PLANE_BITE", &PLANE_BITE }, { "DRAW_SINK", &DRAW_SINK }, { "DRAW_SINK_PLANE", &DRAW_SINK_PLANE }, { "BANK_PER", &BANK_PER }, { "BANK_MAX", &BANK_MAX }, { "NOSE_GAS", &NOSE_GAS },
    { "NOSE_PLANE", &NOSE_PLANE }, { "NOSE_BOOST", &NOSE_BOOST }, { "SKIM", &SKIM }, { "HOLD_K", &HOLD_K }, { "HOLD_C", &HOLD_C },
    { "AIR_NOSE", &AIR_NOSE }, { "AIR_PITCH_DAMP", &AIR_PITCH_DAMP }, { "AIR_LEVEL_K", &AIR_LEVEL_K }, { "AIR_LEVEL_C", &AIR_LEVEL_C },
    { "PITCH_MAX", &PITCH_MAX }, { "ROLL_MAX", &ROLL_MAX }, { "STEP", &STEP },
    { "LEAN_NOSE", &LEAN_NOSE }, { "LEAN_CARVE", &LEAN_CARVE }, { "LEAN_GRIP", &LEAN_GRIP }, { "LEAN_DRAG", &LEAN_DRAG }, { "AIR_LEAN", &AIR_LEAN },
    { "LAND_AIR", &LAND_AIR }, { "LAND_FLAT", &LAND_FLAT }, { "LAND_FLAT_ROLL", &LAND_FLAT_ROLL }, { "LAND_GAIN", &LAND_GAIN },
    { "LAND_STUFF", &LAND_STUFF }, { "LAND_STUFF_KEEP", &LAND_STUFF_KEEP }, { "LAND_TAIL_KEEP", &LAND_TAIL_KEEP },
    { "WIPE_NOSE", &WIPE_NOSE }, { "WIPE_ROLL", &WIPE_ROLL }, { "WIPE_KEEP", &WIPE_KEEP }, { "WIPE_TIME", &WIPE_TIME },
};
static const int NALL = (int)(sizeof ALL / sizeof ALL[0]);
static float DEF[NALL]; static bool defKept = false;   // (the built-in values, so a line taken out of the file goes back)
static int cfgRead = 0, cfgSkipped = 0; static std::string cfgFrom;   // (what the file set and skipped, where it was: tests, the log)
// models/jetski.cfg: "NAME = value" a line, # for notes. Read each time you get on, so you edit it, get off and on,
// and ride it. A name it doesn't know, or a value that isn't a number, is skipped and logged
static void loadCfg() {
    if (!defKept) { for (int i = 0; i < NALL; i++) DEF[i] = *ALL[i].v; defKept = true; }
    for (int i = 0; i < NALL; i++) *ALL[i].v = DEF[i];
    cfgRead = cfgSkipped = 0; cfgFrom.clear(); std::vector<uint8_t> f;
    for (const std::string& d : modelload::dirs()) if (modelload::readAll(modelload::in(d, "jetski.cfg"), f)) { cfgFrom = modelload::in(d, "jetski.cfg"); break; }
    if (cfgFrom.empty()) return;
    std::string s((const char*)f.data(), f.size()); size_t i = 0; int line = 0;
    while (i < s.size()) {
        size_t e = s.find('\n', i); if (e == std::string::npos) e = s.size(); std::string l = s.substr(i, e - i); i = e + 1; line++;
        size_t h = l.find('#'); if (h != std::string::npos) l.resize(h);
        if (l.find_first_not_of(" \t\r") == std::string::npos) continue;
        char name[64]; float v; char b[200];
        if (sscanf(l.c_str(), " %63[A-Za-z_] = %f", name, &v) != 2) { cfgSkipped++; snprintf(b, sizeof b, "jetski.cfg line %d: not NAME = number, skipped", line); plat::logLine(b); continue; }
        int k = 0; while (k < NALL && strcmp(ALL[k].name, name)) k++;
        if (k == NALL) { cfgSkipped++; snprintf(b, sizeof b, "jetski.cfg line %d: no setting called %s, skipped", line, name); plat::logLine(b); continue; }
        *ALL[k].v = v; cfgRead++;
    }
    STEP = clampf(STEP, 0.001f, 0.05f); MASS = std::max(MASS, 1.0f); IP = std::max(IP, 1.0f); IR = std::max(IR, 1.0f);   // (nothing that would hang or blow up)
    char b[300]; snprintf(b, sizeof b, "jetski: %d settings from %s (%d lines skipped)", cfgRead, cfgFrom.c_str(), cfgSkipped); plat::logLine(b);
}
// the settings as a file (--jetcfg prints it; docs/jetski.cfg is this)
static void dumpCfg(FILE* o) { for (int i = 0; i < NALL; i++) fprintf(o, "%s = %g\n", ALL[i].name, *ALL[i].v); }
}   // namespace hull
static V3 shownAt(const Ski& s) { return s.pos - V3(0, hull::DRAW_SINK - hull::DRAW_SINK_PLANE * clampf(s.plane, 0, 1), 0); }

// ---- measuring it (tests): how the hull follows the water, and its roll the lean ----
struct Corr {   // a running correlation of a with b
    double n = 0, a = 0, b = 0, aa = 0, bb = 0, ab = 0;
    void add(float x, float y) { n++; a += x; b += y; aa += x * x; bb += y * y; ab += x * y; }
    float r() const { return n > 10 ? (float)((ab / n - a * b / (n * n)) / sqrt(std::max(1e-9, (aa / n - a * a / (n * n)) * (bb / n - b * b / (n * n))))) : 0.0f; }
    float rmsA() const { return n > 0 ? (float)sqrt(aa / n) : 0.0f; }
    float rmsB() const { return n > 0 ? (float)sqrt(bb / n) : 0.0f; }
};
static Corr follow;   // the water's pitch under the hull, and the hull's
static Corr lean;     // the lean the turn asks for, and its roll
static double leanOff = 0;   // summed |roll - lean asked for|
static float& wobble = mine.wobble;     // pitch and roll turned through, radians
static float leanErr() { return lean.n > 0 ? (float)(leanOff / lean.n) : 0.0f; }
static Mesh mesh, meshLo; static bool meshBuilt = false;   // (3.6.10.42 meshLo: the game's own, for a far-off ski when the licensed one is in use)
static bool cliOn = false;   // --onjet (tests): out of the car and on the jetski once free roam is on
static int rides = 0; static float rideT = 0; static float& topSpeed = mine.topSpeed; static float& travelled = mine.travelled; static int& beachings = mine.beachings;   // (tests)

static bool isRiding() { return riding; }
namespace course { static void show(); static void hide(); }   // (the buoy course, below)
static bool active() { return br::on ? state == RACE && !W.space : state == RACE && exploreMode && !netRace && !nc.on && !showdownOn && countdown <= 0 && W.id == TRACK && !W.space; }   // (Pub Dick's BG: jetskis at the shore of every island, br.h)
static float skimT = 0;   // (3.6.10.66 tests: seconds yours has scraped over shallows)
// 5.5.4 (the user: "you cant pass over the water tunnels with the jetski"): the tunnel's strip is dry for the cars in the
// tube (World::dry), and it had been dry for the jetski too, a wall across the harbour. Over it the jetski's floor is the
// tube's roof (its floor, H there, and the tube's height): water wherever that is under the surface, land at the mouths
// where the roof comes out of the sea
static float skiFloor(float x, float z) { return W.dry(x, z) ? W.H(x, z) + TUBE_TOP + TUBE_TH : W.H(x, z); }
static bool water(float x, float z) { return skiFloor(x, z) < -0.35f; }

// the lake: its middle from the water inside the island west of the causeway, then the shore towards the nearest stretch
// of road, the jetski 4 m out from it on the water, nose to the lake
static bool findHome() {
    double sx = 0, sz = 0; int n = 0;
    for (float x = 40; x <= 250; x += 8) for (float z = -260; z <= 280; z += 8) if (water(x, z)) { sx += x; sz += z; n++; }
    if (n < 40) return false;
    V3 c((float)(sx / n), 0, (float)(sz / n)); if (!water(c.x, c.z)) return false;
    int best = 0; float bd = 1e18f; for (int i = 0; i < W.n; i += 4) { float d = flatDist(V3(W.ts[i].x, 0, W.ts[i].z), c); if (d < bd) { bd = d; best = i; } }
    V3 dir = V3(W.ts[best].x, 0, W.ts[best].z) - c; dir.y = 0; dir = norm(dir);
    float e = 0; while (e < 400 && water(c.x + dir.x * e, c.z + dir.z * e)) e += 1.0f;
    if (e >= 400) return false;
    home = c + dir * std::max(0.0f, e - 4.0f); homeYaw = atan2f(-dir.x, -dir.z);
    return water(home.x, home.z);
}
static void reset();
// (Pub Dick's BG, br.h: the jetski walked up to is moved here, to be got on; leave: off it and out of the way)
static void placeAt(V3 p, float y) { home = p; homeYaw = y; have = true; reset(); }
static void leave() { if (riding) { riding = false; me.riding = false; me.rideGun = false; drawn = false; } if (br::on || have) reset(); }
static void reset() { course::hide(); riding = false; me.riding = false; drawn = false; me.rideGun = false; vf = 0; roll = 0; pos = home; pos.y = seaY(home.x, home.z, T, W.seaAmp(home.x, home.z)) - 0.2f; yaw = homeYaw; vel = V3(); vy = yawRate = pitch = gasS = airT = plane = pitchRate = rollRate = 0; inAir = false; }

// a small one of our own: a white hull with a red stripe, a seat, the handlebars
static bool fromLicensed = false;
static float SEAT_Y = 0.90f, SEAT_Z = -0.30f; static const float SEAT_Y_LIC = 0.90f, SEAT_Z_LIC = -0.45f;   // the seat's top, on the jetski (the licensed model's is set when it is loaded)
// 3.6.10.27 your own licensed jetski: the zip you bought, in a "models" folder (modelload.h), read when the game
// starts, whichever build you run. 3.6.10.37 or built into the game (tools/bake_models.py writes src/private/
// model_jetski.h, which git ignores: the release builds make it from the owner's private repository; never the web
// build, whose files are too easy to take apart). Without either, the game's own
#if defined(__has_include) && !defined(__EMSCRIPTEN__) && !defined(FCF_NO_BAKED)
#if __has_include("../private/model_jetski.h")
#include "../private/model_jetski.h"
#define FCF_BAKED_JETSKI 1
#endif
#endif
static MB licensed; static bool licensedTried = false, licensedBaked = false; static std::string licensedFrom;
static bool loadBaked(MB& m) {
#ifdef FCF_BAKED_JETSKI
    JET_ONCE("loadBaked: unscrambling");
    using namespace baked_jetski; m = MB(); m.v.resize(NV); m.idx.resize(NI); uint32_t k = KEY; size_t w = 0;
    auto next = [&]() { k = k * 1664525u + 1013904223u; return D[w++] ^ k; };
    for (unsigned i = 0; i < NV; i++) { float f[9]; for (int j = 0; j < 9; j++) { uint32_t u = next(); memcpy(&f[j], &u, 4); }
        Vtx& v = m.v[i]; memset(&v, 0, sizeof v); v.px = f[0]; v.py = f[1]; v.pz = f[2]; v.nx = f[3]; v.ny = f[4]; v.nz = f[5]; v.r = f[6]; v.g = f[7]; v.b = f[8]; v.mat = 5; }
    for (unsigned i = 0; i < NI; i++) { uint32_t u = next(); if (u >= NV) { m = MB(); return false; } m.idx[i] = u; }
    return NV > 0;
#else
    (void)m; return false;
#endif
}
static void loadLicensed() {
    if (licensedTried) return; licensedTried = true;
    JET_ONCE("loadLicensed: a models folder?");
    if (modelload::load("jetski", "+x", 3.1f, licensed, licensedFrom)) {
        fromLicensed = true; SEAT_Y = SEAT_Y_LIC; SEAT_Z = SEAT_Z_LIC;
        char b[300]; snprintf(b, sizeof b, "jetski: your model from %s (%d triangles)", licensedFrom.c_str(), (int)licensed.idx.size() / 3); plat::logLine(b);
    } else if (loadBaked(licensed)) {
        fromLicensed = licensedBaked = true; SEAT_Y = SEAT_Y_LIC; SEAT_Z = SEAT_Z_LIC; licensedFrom = "built in";
        char b[120]; snprintf(b, sizeof b, "jetski: the licensed model built into this build (%d triangles)", (int)licensed.idx.size() / 3); plat::logLine(b);
    }
}
static void buildMesh() {
    JET_ONCE("buildMesh");
    MB m; V3 white(0.86f, 0.87f, 0.88f), red(0.78f, 0.10f, 0.08f), dark(0.10f, 0.10f, 0.11f), grey(0.45f, 0.46f, 0.48f);
    mech::rbox(m, V3(0, 0.22f, 0.05f), V3(0.55f, 0.22f, 1.30f), 0, 0, white, 5, 0.18f);           // the hull
    mech::rbox(m, V3(0, 0.20f, 1.38f), V3(0.36f, 0.16f, 0.22f), 0, 0.35f, white, 5, 0.15f);        // the bow, rising
    mech::rbox(m, V3(0, 0.27f, 0.05f), V3(0.57f, 0.05f, 1.22f), 0, 0, red, 5, 0.04f);              // the stripe round it
    mech::rbox(m, V3(0, 0.68f, -0.35f), V3(0.24f, 0.22f, 0.62f), 0, 0, dark, 5, 0.08f);            // the seat (its top 0.90 m up: the footwells either side of it are the hull's top)
    mech::rbox(m, V3(0, 0.80f, 0.58f), V3(0.30f, 0.22f, 0.22f), 0, -0.4f, white, 5, 0.10f);        // the console
    mech::rbox(m, V3(0, 1.08f, 0.62f), V3(0.36f, 0.025f, 0.025f), 0, 0, grey, 5, 0.02f);           // the handlebars
    for (float s : { -1.0f, 1.0f }) mech::rbox(m, V3(s * 0.36f, 1.08f, 0.62f), V3(0.06f, 0.035f, 0.035f), 0, 0, dark, 5, 0.02f);   // the grips
    meshLo.upload(m, "jetski-lo");
    if (fromLicensed) { JET_ONCE("buildMesh: uploading the licensed model"); mesh.upload(licensed, "jetski"); JET_ONCE("buildMesh: uploaded"); } else mesh.upload(m, "jetski");
    meshBuilt = true;
}
static const float LO_FROM = 45;   // m from the camera: past this, another rider's ski is the game's own (a few pixels tall there)
static int loDrawn = 0, hiDrawn = 0;   // (tests)

// the water it rides: the swell and the lake's waves, and (3.6.10.34) the wakes in it, its own once it has left it, and
// the rings from splashes: what is drawn
// 3.6.10.42 a computer rider well away from you (wakeFar) rides the swell and the lake's sets alone: the wakes' ripples
// on a ski 70 m off can't be seen, and feeling them was most of a water race's physics (the 360: a few frames a second)
static bool wakeFar[wake::TRAILS] = {};
static float surfaceFor(int trail, float x, float z) { return seaY(x, z, T, W.seaAmp(x, z)) + (cliNoWakeFeel || (trail >= 0 && trail < wake::TRAILS && wakeFar[trail]) ? 0.0f : wake::h(x, z, T, trail, OWN_WAKE) + ripple::h(x, z)); }
static float surface(float x, float z) { return surfaceFor(mine.trail, x, z); }   // (yours)
static void mount() {
    hull::loadCfg();   // (3.6.10.32 models/jetski.cfg, read again each time you get on)
    riding = true; rides++; vf = 0; drawn = false; seenGun = me.gun; footYaw = yaw; vy -= 0.9f; rollRate += 0.6f; leanS = 0; wipeT = 0; if (!br::on) course::show();   // (3.6.10.26 it dips and rocks as you climb on)
    say(padUI ? "ON THE JETSKI  -  {Y}: GUN  -  STICK UP AND DOWN: LEAN" : "ON THE JETSKI  -  Q: GUN  -  I AND K: LEAN", SAY_COOL, 2.5f); tone(520, 0.1f, 0.3f, 2); tone(780, 0.12f, 0.3f, 2, 0, 0.08f);
}
// off it onto the nearest dry ground within 9 m; out on the lake you are told to ride to the shore (a step off there
// is down to the lake's bed)
// the nearest dry ground within 9 m of p (false: none; out on the water)
static bool shoreBy(V3 p, V3& best) {
    float bd = 1e9f;
    for (int a = 0; a < 32; a++) { V3 d(sinf(a * 0.19635f), 0, cosf(a * 0.19635f));
        for (float r = 1.5f; r <= 9.0f; r += 0.5f) { V3 q = p + d * r; if (skiFloor(q.x, q.z) > 0.05f) { if (r < bd) { bd = r; best = q; } break; } } }
    return bd <= 9;
}
static bool dismount() {
    V3 best;
    if (!shoreBy(pos, best)) { say("RIDE TO THE SHORE TO GET OFF", SAY_INFO, 1.4f); return false; }
    riding = false; me.riding = false; drawn = false; me.rideGun = false; me.rideRoll = me.ridePitch = me.rideSteer = me.rideBump = me.rideAimRel = 0; course::hide(); vf = 0; me.pos = best + norm(best - pos) * 0.8f; me.pos.y = W.ground(me.pos.x, me.pos.z, pos.y + 4); me.vel = V3(); me.crouch = false; me.crouchK = me.slideK = 0;
    say("OFF THE JETSKI", SAY_INFO, 1.2f); return true;
}
// GET OUT / IN on foot: on or off it, if it is near (true: it was this, not the car)
static bool toggle() {
    if (!have || !active() || !me.on || !me.alive) return false;
    if (riding) { dismount(); return true; }   // (refused out on the lake: still this, not the car)
    if (!q2Deep(me.pos) && flatDist(me.pos, pos) < 3.2f && flatDist(me.pos, player.pos) > 2.5f) { mount(); return true; }
    return false;
}

// ---- 3.6.10.25 the buoy course: it appears when you get on the jetski. A loop round the lake 20 m in from its shore
// all the way round (the shore's distance from the lake's middle every 5 degrees, less 20 m, smoothed), 24 m wide,
// its edges marked with buoys every 14 m, red on your left and yellow on your right; a start gate across it at the
// 35 m on from the point nearest the mooring, so you start behind it. Three laps, the way the gate faces; the clock
// starts as you cross the line. Leaving the
// buoys: a second added for each second outside, and it slows you. A lap counts only once it has been round every
// eighth of the loop in order. Your best time is kept ----
// 3.6.10.26 the lake's waves for the course (game.cpp lakeH draws and floats them): a light chop while you wait, then a
// new set each lap, bigger lap by lap like Wave Race's weather turning: random directions, lengths 12 to 30 m. They
// grow and fade over a few seconds
namespace lake {
static float tA0 = 0, tA1 = 0, tA2 = 0, tA3 = 0; static uint32_t rng = 12345; static int sets = 0;
static float rnd() { rng = rng * 1664525u + 1013904223u; return (rng >> 8) * (1.0f / 16777216.0f); }
static void wave(float amp, float& a, float& kx, float& kz, float& w) {
    float dir = rnd() * 6.2831853f, L = 12 + 18 * rnd(), k = 6.2831853f / L; kx = k * sinf(dir); kz = k * cosf(dir); w = sqrtf(GRAV * k); (void)a; (void)amp; }
// lap 0: waiting at the line; 1..3 the laps
static void setFor(int lap, V3 mid, float rx, float rz) {
    LakeWaves& L = lakeW; L.cx = mid.x; L.cz = mid.z; L.rx = rx; L.rz = rz; sets++; L.defK = 1; for (float& v : L.sea) v = 0;   // (3.6.10.52 the course: the swell everywhere)
    rng ^= (uint32_t)(T * 1000) + (uint32_t)lap * 7919u;
    float lo = lap == 0 ? 0.15f : lap == 1 ? 0.18f : lap == 2 ? 0.32f : 0.48f, hi = lap == 0 ? 0.22f : lap == 1 ? 0.32f : lap == 2 ? 0.55f : 0.85f;   // (the course, off for now, keeps its own)
    tA0 = lo + (hi - lo) * rnd(); tA1 = tA0 * (0.45f + 0.35f * rnd());
    wave(tA0, L.a0, L.kx0, L.kz0, L.w0); wave(tA1, L.a1, L.kx1, L.kz1, L.w1);
}
static void off() { tA0 = tA1 = tA2 = tA3 = 0; }
// 3.6.10.35 roaming: rolling sets of the size the course's last laps had, there all the time on the lake while you roam
// (riding or not). Every 25 to 50 s one of its two waves dies away and comes back from a new way, a new length and a
// new size, so the lake keeps changing; one at a time, and only once it has died away, so the water never jumps.
// 3.6.10.38 half the size (0.15 to 0.4 m), and each set surges and lulls: every 3 to 8 s its height is drawn again,
// half to one and a half times its own, so no two passes over it are the same
static float rA[2] = { 0, 0 }, rBase[2] = { 0, 0 }, rSurge[2] = { 0, 0 }, rT = 0; static int rWhich = 0; static bool rOut = false, rOn = false;
static void pick(int k) {
    JET_ONCE("lake: the first rolling set");
    // (3.6.10.50 a water race rolls on the demo's sets, 0.3 to 0.8 m: the user found them just right to race on; roaming and
    // the lake keep the calmer 0.15 to 0.4)
    const bool racing = W.def && W.def->water && !exploreMode && (state == RACE || state == PAUSED);
    LakeWaves& L = lakeW; float amp = racing ? 0.30f + 0.50f * rnd() : 0.15f + 0.25f * rnd(), dir = rnd() * 6.2831853f, len = 15 + 20 * rnd(), kk = 6.2831853f / len;
    float& kx = k ? L.kx1 : L.kx0; float& kz = k ? L.kz1 : L.kz0; float& w = k ? L.w1 : L.w0;
    kx = kk * sinf(dir); kz = kk * cosf(dir); w = sqrtf(GRAV * kk); rA[k] = rBase[k] = amp; rSurge[k] = 3 + 5 * rnd(); sets++;
}
// 3.6.10.51 a water race's rolls (the user: slow and fast, single and double rolls across the racing lane). 3.6.10.52
// two trains of them, the slow (28 m apart, 6.6 m/s) and the fast (70 m, 10.4 m/s, higher), each one crest or two close
// together; one set at a time from whichever trains the sea's kinds want (game.cpp LakeWaves: the track's own kind and
// its zones), 14 to 20 s of it, then 4 to 8 s of calm. Each set aimed across the racing line where it is wanted: at the
// zone of its kind nearest you, else 50 m ahead of you, from one side or the other
static int rollKind = -1, rolls = 0, rollTrain = 0; static float rollT = 0, rollAmp = 0; static bool rollCalm = true;
static int cliRoll = -1;   // (tests: --roll K: every set that kind, 0 slow, 1 slow double, 2 fast, 3 fast double)
static int seaDefault() { if (W.def && W.def->seaDef >= 0) return W.def->seaDef; return W.def && W.def->water ? 4 : 1; }   // (a water track rolls roaming too: on the swell alone its JETSKI JUMP objective was out of reach, 0.37 s at best)
static void seaKinds() {   // (the track's kinds into LakeWaves, for lakeH and VS_WATER)
    LakeWaves& L = lakeW; L.defK = (float)seaDefault(); for (int i = 0; i < 16; i++) L.sea[i] = 0;
    if (W.def) for (size_t k = 0; k < W.def->seas.size() && k < 16; k++) L.sea[k] = W.def->seas[k];
}
static bool wants(int train) {   // (1 swell, 2 slow rolls, 3 fast: does any place want it)
    auto has = [&](int k) { return k == train || (k == 4 && train >= 2); };
    if (has((int)lakeW.defK)) return true; for (int i = 0; i < 4; i++) if (lakeW.sea[i * 4 + 2] > 0 && has((int)lakeW.sea[i * 4 + 3])) return true; return false;
}
static void rollRoam(float dt) {
    LakeWaves& L = lakeW; bool slow = wants(2), fast = wants(3);
    if (cliRoll >= 0) { slow = !(cliRoll & 2); fast = !slow; }
    if (!slow && !fast) { tA2 = tA3 = 0; rollCalm = true; rollT = 0; return; }
    rollT -= dt;
    if (rollT > 0) { tA2 = !rollCalm && rollTrain == 2 ? rollAmp : 0; tA3 = !rollCalm && rollTrain == 3 ? rollAmp : 0; return; }
    if (!rollCalm) { rollCalm = true; rollT = 4 + 4 * rnd(); tA2 = tA3 = 0; return; }
    if (L.a2 > 0.03f || L.a3 > 0.03f) { tA2 = tA3 = 0; rollT = 0.5f; return; }   // (the last set gone first: a new one takes its place, not on top of it)
    rollKind = cliRoll >= 0 ? cliRoll : (slow && fast ? (int)(rnd() * 3.999f) : (fast ? 2 : 0) + (rnd() < 0.5f ? 1 : 0));
    rollTrain = (rollKind & 2) ? 3 : 2; rollCalm = false; rollT = 14 + 6 * rnd(); rolls++; sets++;
    bool fs = rollTrain == 3; float len = fs ? 70.0f : 28.0f, kk = 6.2831853f / len; rollAmp = fs ? 0.9f + 0.4f * rnd() : 0.65f + 0.35f * rnd();
    V3 at = mine.pos; bool z = false; float zd = 1e18f;   // (where it is wanted: the nearest zone of its kind)
    for (int i = 0; i < 4; i++) { const float* q = L.sea + i * 4; int k = (int)q[3]; if (q[2] <= 0 || !(k == rollTrain || k == 4)) continue; float e = (q[0] - mine.pos.x) * (q[0] - mine.pos.x) + (q[1] - mine.pos.z) * (q[1] - mine.pos.z); if (e < zd) { zd = e; at = V3(q[0], 0, q[1]); z = true; } }
    V3 d(0, 0, 1);
    if (W.n > 0) { int bi = 0; float bd = 1e18f; for (int i = 0; i < W.n; i += 4) { float e = (W.ts[i].x - at.x) * (W.ts[i].x - at.x) + (W.ts[i].z - at.z) * (W.ts[i].z - at.z); if (e < bd) { bd = e; bi = i; } }
        const TS& t = W.ts[z ? bi : (bi + 50) % W.n]; float sd = rnd() < 0.5f ? 1.f : -1.f; d = V3(t.tz * sd, 0, -t.tx * sd); }
    float& kx = fs ? L.kx3 : L.kx2; float& kz = fs ? L.kz3 : L.kz2; float& w = fs ? L.w3 : L.w2; float& dd = fs ? L.d3 : L.d2;
    kx = kk * d.x; kz = kk * d.z; w = sqrtf(GRAV * kk); dd = (rollKind & 1) ? 1.0f : 0.0f;
    tA2 = fs ? 0 : rollAmp; tA3 = fs ? rollAmp : 0;
}
static void roam(float dt, bool want, V3 mid, float rx, float rz) {
    if (cliCalmLake) want = false;
    if (!want) { if (rOn) { rOn = false; rOut = false; rA[0] = rA[1] = 0; tA0 = tA1 = 0; } tA2 = tA3 = 0; return; }
    LakeWaves& L = lakeW; L.cx = mid.x; L.cz = mid.z; L.rx = rx; L.rz = rz; seaKinds();
    rollRoam(dt);   // (3.6.10.51, 3.6.10.52 the rolls, where they are wanted)
    if (!wants(1)) { rA[0] = rA[1] = 0; tA0 = tA1 = 0; if (L.a0 < 0.01f && L.a1 < 0.01f) rOn = false; return; }   // (no swell anywhere: let it die away)
    if (!rOn) { rOn = true; rng ^= (uint32_t)(T * 1000) + 77u; if (L.a0 < 0.01f) pick(0); if (L.a1 < 0.01f) pick(1); rT = 25 + 25 * rnd(); }
    rT -= dt;
    if (rT <= 0 && !rOut) { rOut = true; rWhich ^= 1; rA[rWhich] = 0; }                                  // (one dies away...)
    if (rOut && (rWhich ? L.a1 : L.a0) < 0.01f) { pick(rWhich); rOut = false; rT = 25 + 25 * rnd(); }   // (...and comes back new)
    for (int k = 0; k < 2; k++) { if (rOut && k == rWhich) continue; rSurge[k] -= dt; if (rSurge[k] <= 0) { rA[k] = rBase[k] * (0.5f + rnd()); rSurge[k] = 3 + 5 * rnd(); } }   // (surge and lull)
    tA0 = rA[0]; tA1 = rA[1];
}
static void ease(float dt) { LakeWaves& L = lakeW; float k = 1 - expf(-0.6f * dt); float* a[4] = { &L.a0, &L.a1, &L.a2, &L.a3 }; float t[4] = { tA0, tA1, tA2, tA3 };
    for (int i = 0; i < 4; i++) { *a[i] += (t[i] - *a[i]) * k; if (*a[i] < 0.002f && t[i] == 0) *a[i] = 0; } }
static float now() { return lakeW.a0 + lakeW.a1 + lakeW.a2 + lakeW.a3; }
}   // namespace lake

namespace course {
static const int LAPS = 3; static const float HALFW = 12.0f, BUOY_EVERY = 14.0f;
static std::vector<V3> c;             // the centre line, a closed loop (1 m or so apart)
static std::vector<float> cum;        // the distance along it to each point
static float total = 0; static int startI = 0; static bool built = false, shown = false;
static V3 mid; static float lrx = 100, lrz = 100;   // (the lake's ellipse for its waves)
static float countT = -1, linedT = 0; static int falseStarts = 0, counts = 0; static bool cliGrid = false;   // (3.6.10.26 the countdown; --jetgrid: put on the grid at once)
static std::vector<V3> buoys; static std::vector<int> buoySide;   // (0 left: red; 1 right: yellow)
static Mesh mBuoy[2], mGate; static bool meshes = false;
static int lap = 0, nextSeg = 1, near = 0; static bool running = false; static float t = 0, lapT = 0, outT = 0, pen = 0, lastLap = 0;
static float& best = jetBestSaved; static float bestLap = 0;   // (best: saved as jetbest)
static int laps = 0, finishes = 0, outs = 0;   // (tests)
static bool cliAuto = false;   // --jetauto (tests): the throttle on and the bars steered along the line
static bool on = false;   // 3.6.10.33 the course is off for now (the user: the jetski as a vehicle to ride); --jetcourse turns it on (--jetauto and --jetgrid too)
static bool build() {
    V3 mid; { double sx = 0, sz = 0; int n = 0; for (float x = 40; x <= 250; x += 8) for (float z = -260; z <= 280; z += 8) if (water(x, z)) { sx += x; sz += z; n++; } if (n < 40) return false; mid = V3((float)(sx / n), 0, (float)(sz / n)); }
    const int NA = 72; std::vector<float> r(NA);
    for (int a = 0; a < NA; a++) { V3 d(sinf(a * 6.2831853f / NA), 0, cosf(a * 6.2831853f / NA)); float e = 0; while (e < 600 && water(mid.x + d.x * e, mid.z + d.z * e)) e += 1.0f; r[a] = e - 20.0f - HALFW; }
    for (int pass = 0; pass < 6; pass++) { std::vector<float> q(NA); for (int a = 0; a < NA; a++) q[a] = std::min(r[a], (r[(a + NA - 1) % NA] + 2 * r[a] + r[(a + 1) % NA]) / 4); r = q; }
    for (float v : r) if (v < 25) return false;   // (a lake too small, or not a loop)
    { float maxx = 0, maxz = 0; for (int a = 0; a < NA; a++) { float ang = a * 6.2831853f / NA; maxx = std::max(maxx, fabsf(sinf(ang)) * (r[a] + HALFW)); maxz = std::max(maxz, fabsf(cosf(ang)) * (r[a] + HALFW)); }
      course::mid = mid; lrx = maxx + 40; lrz = maxz + 40; }
    std::vector<V3> pts; for (int a = 0; a < NA; a++) { float ang = a * 6.2831853f / NA; pts.push_back(mid + V3(sinf(ang), 0, cosf(ang)) * r[a]); }
    c.clear(); for (int a = 0; a < NA; a++) {   // (Catmull-Rom between the points: a smooth loop)
        V3 p0 = pts[(a + NA - 1) % NA], p1 = pts[a], p2 = pts[(a + 1) % NA], p3 = pts[(a + 2) % NA]; int k = std::max(2, (int)(len(p2 - p1) / 1.5f));
        for (int i = 0; i < k; i++) { float u = i / (float)k, u2 = u * u, u3 = u2 * u;
            c.push_back((p1 * 2 + (p2 - p0) * u + (p0 * 2 - p1 * 5 + p2 * 4 - p3) * u2 + (p1 * 3 - p0 - p2 * 3 + p3) * u3) * 0.5f); } }
    cum.assign(c.size() + 1, 0); for (size_t i = 0; i < c.size(); i++) cum[i + 1] = cum[i] + len(c[(i + 1) % c.size()] - c[i]); total = cum[c.size()];
    float bd = 1e9f; for (size_t i = 0; i < c.size(); i++) { float d = flatDist(c[i], home); if (d < bd) { bd = d; startI = (int)i; } }
    { int n = (int)c.size(), i = startI; float d0 = cum[i]; while (true) { int j = (i + 1) % n; float d = cum[j] - d0; if (d < 0) d += total; if (d >= 35) { startI = j; break; } i = j; } }   // (35 m on from the mooring: you start behind the line)
    // the buoys along both edges (none closer than 9 m to the shore: where the loop is tight to it they are left out)
    buoys.clear(); buoySide.clear(); float next = 0;
    for (size_t i = 0; i < c.size(); i++) {
        if (cum[i] < next) continue; next = cum[i] + BUOY_EVERY;
        V3 t3 = norm(c[(i + 1) % c.size()] - c[i]), lft(t3.z, 0, -t3.x);
        for (int sd = 0; sd < 2; sd++) { V3 b = c[i] + lft * (sd ? -HALFW : HALFW); if (water(b.x, b.z)) { buoys.push_back(b); buoySide.push_back(sd); } }
    }
    return true;
}
static float along(int i) { float d = cum[i] - cum[startI]; return d < 0 ? d + total : d; }   // (metres from the start line)
// where you are on it: the nearest centre point (looked for near the last), and how far off the line, to the left
static void locate(V3 p, float& lat) {
    int n = (int)c.size(), b = near; float bd = 1e18f;
    for (int k = -60; k <= 60; k++) { int i = ((near + k) % n + n) % n; float d = flatDist(c[i], p); if (d < bd) { bd = d; b = i; } }
    if (bd > 40) for (int i = 0; i < n; i++) { float d = flatDist(c[i], p); if (d < bd) { bd = d; b = i; } }
    near = b; V3 t3 = norm(c[(b + 1) % n] - c[b]), lft(t3.z, 0, -t3.x); lat = dot(p - c[b], lft);
}
static void buildMeshes() {
    JET_ONCE("course::buildMeshes");
    V3 red(0.85f, 0.12f, 0.08f), yel(0.98f, 0.78f, 0.10f), white(0.92f, 0.92f, 0.92f), dark(0.10f, 0.10f, 0.11f);
    for (int k = 0; k < 2; k++) { MB m; V3 col = k ? yel : red;
        mech::cyl(m, V3(0, -0.4f, 0), V3(0, 0.55f, 0), 0.55f, 0.48f, 12, col, 5); mech::cyl(m, V3(0, 0.55f, 0), V3(0, 1.15f, 0), 0.48f, 0.05f, 12, col, 5);
        mech::cyl(m, V3(0, 0.30f, 0), V3(0, 0.42f, 0), 0.535f, 0.53f, 12, white, 5, false); mBuoy[k].upload(m, k ? "buoy yellow" : "buoy red"); }
    {   // the start gate: two floats and posts, a banner across in black and white squares (built 2 * HALFW + 4 wide, x across)
        MB m; float hw = HALFW + 2;
        for (float sx : { -1.0f, 1.0f }) { mech::cyl(m, V3(sx * hw, -0.5f, 0), V3(sx * hw, 0.6f, 0), 1.1f, 1.0f, 14, white, 5); mech::cyl(m, V3(sx * hw, 0.6f, 0), V3(sx * hw, 6.2f, 0), 0.22f, 0.18f, 10, dark, 5); }
        int nsq = 28; for (int i = 0; i < nsq; i++) for (int j = 0; j < 2; j++) { float w = 2 * hw / nsq; mech::rbox(m, V3(-hw + (i + 0.5f) * w, 5.3f + j * 0.7f, 0), V3(w * 0.5f, 0.35f, 0.06f), 0, 0, ((i + j) & 1) ? white : dark, 5); }
        mGate.upload(m, "jetski gate"); }
    meshes = true;
}
static void start() { running = false; lap = 0; nextSeg = 1; t = lapT = pen = outT = 0; countT = -1; linedT = 0; lake::setFor(0, mid, lrx, lrz); }
static void show() {
    if (!built) built = build(); if (!built) return;
    if (!on) return;   // (3.6.10.33 no course; 3.6.10.35 the lake's roaming sets are there anyway: lake::roam)
    shown = true; start();
    int n = (int)c.size(); locate(pos, outT); outT = 0; (void)n;
    if (cliGrid) {   // (tests: straight onto the grid, 15 m behind the line, facing it)
        int i = startI; float back = 0; while (back < 15) { int j = (i - 1 + n) % n; back += len(c[i] - c[j]); i = j; }
        V3 t3 = norm(c[(i + 1) % n] - c[i]); pos.x = c[i].x; pos.z = c[i].z; yaw = atan2f(t3.x, t3.z); vel = V3(); yawRate = 0; near = i; }
    char b[96]; snprintf(b, sizeof b, best > 0 ? "BUOY COURSE: %d LAPS  -  BEST %d:%05.2f  -  LINE UP BEHIND THE GATE" : "BUOY COURSE: %d LAPS  -  LINE UP BEHIND THE GATE", LAPS, (int)(best / 60), fmodf(best, 60));
    say(b, SAY_INFO, 3.0f);
}
static void hide() { if (shown) lake::off(); shown = false; running = false; countT = -1; }
static void finish() {
    finishes++; float total_ = t + pen; bool nb = best <= 0 || total_ < best; if (nb) best = total_;
    char b[96]; snprintf(b, sizeof b, nb ? "FINISHED  %d:%05.2f  -  A NEW BEST" : "FINISHED  %d:%05.2f  -  BEST %d:%05.2f", (int)(total_ / 60), fmodf(total_, 60), (int)(best / 60), fmodf(best, 60));
    say(b, nb ? SAY_GOOD : SAY_INFO, 4.0f); tone(880, 0.15f, 0.4f, 2); tone(1320, 0.25f, 0.4f, 2, 0, 0.12f); saveCfg(); start();   // (line up again for another go)
}
// each frame while you ride it; out: how far outside the buoys you are (0 inside)
static float stepCourse(float dt, float prevAlong) {
    if (!shown || c.empty()) return 0;
    float lat; locate(pos, lat); float out = std::max(0.0f, fabsf(lat) - HALFW), a = along(near);
    bool crossed = prevAlong > total - 40 && a < 40 && vf > 0;   // (over the line, going the right way)
    if (!running) {
        // 3.6.10.26 the start: stopped behind the gate (up to 35 m back), in the lane, facing along it: 3, 2, 1, GO. Away
        // before GO (over the line, or out of the box) is a false start, and you line up again
        int n = (int)c.size(); V3 t3 = norm(c[(near + 1) % n] - c[near]); V3 fw(sinf(yaw), 0, cosf(yaw));
        bool box = a > total - 35 && a < total - 2 && fabsf(lat) < HALFW - 1;
        bool lined = box && dot(fw, t3) > 0.82f && len(vel) < 2.5f;
        if (countT < 0) {
            linedT = lined ? linedT + dt : 0;
            if (linedT > 0.6f) { countT = 3.0f; counts++; say("3", SAY_INFO, 0.9f); tone(660, 0.15f, 0.4f, 2); }
        } else {
            int before = (int)ceilf(countT); countT -= dt; int now_ = (int)ceilf(countT);
            if (crossed || !box) { countT = -1; linedT = 0; falseStarts++; say("FALSE START  -  LINE UP AGAIN", SAY_WARN, 1.8f); tone(200, 0.3f, 0.4f, 2); return out; }
            if (countT <= 0) { countT = -1; running = true; lap = 1; nextSeg = 1; t = lapT = pen = 0; say("GO!", SAY_GOOD, 1.0f); tone(1320, 0.3f, 0.45f, 2); lake::setFor(1, mid, lrx, lrz); }
            else if (now_ != before) { char b[8]; snprintf(b, sizeof b, "%d", now_); say(b, SAY_INFO, 0.9f); tone(660, 0.15f, 0.4f, 2); }
        }
        return out;
    }
    if (crossed && nextSeg >= 8) {
        laps++; lastLap = lapT; if (bestLap <= 0 || lapT < bestLap) bestLap = lapT;
        if (lap >= LAPS) { finish(); return out; }
        lap++; nextSeg = 1; lapT = 0; lake::setFor(lap, mid, lrx, lrz);
        char b[48]; snprintf(b, sizeof b, lap == LAPS ? "FINAL LAP  -  THE WAVES ARE UP" : "LAP %d  -  NEW WAVES", lap); say(b, SAY_INFO, 1.4f); tone(660, 0.1f, 0.3f, 2);
    }
    if (running) {
        t += dt; lapT += dt; int seg = (int)(a / total * 8); if (seg == nextSeg) nextSeg++;
        if (out > 0) { if (outT <= 0) { outs++; say("BACK INSIDE THE BUOYS", SAY_WARN, 1.0f); } outT += dt; pen += dt; } else outT = 0;
    }
    return out;
}
static void draw(Prog& p, bool lit) {
    if (!shown || !built) return; if (!meshes) buildMeshes(); p.v3("uPaint", V3(1, 1, 1));
    for (size_t i = 0; i < buoys.size(); i++) { const V3& b = buoys[i]; if (lit && flatDist(b, camPos) > 500) continue;
        float y = surface(b.x, b.z); p.m4("uModel", mul(translate(V3(b.x, y, b.z)), rotZ(0.06f * sinf(T * 1.3f + i)))); mBuoy[buoySide[i]].draw(); }
    int n = (int)c.size(); V3 a = c[startI], t3 = norm(c[(startI + 1) % n] - a);
    p.m4("uModel", mul(translate(V3(a.x, surface(a.x, a.z), a.z)), rotY(atan2f(t3.x, t3.z)))); mGate.draw();
}
static void hud(float Wd, float Hd) {
    if (!shown) return; char b[96];
    panel(Wd / 2 - 210, 20, 420, running ? 92 : 50, 0.6f);
    if (!running) {
        if (countT > 0) { char n[4]; snprintf(n, sizeof n, "%d", (int)ceilf(countT)); ui.text(Wd / 2, 30, 4.0f, V3(1, 0.85f, 0.3f), n, 1); ui.text(Wd / 2, Hd / 2 - 60, 14.0f, V3(1, 0.85f, 0.3f), n, 1); }
        else ui.text(Wd / 2, 36, 2.1f, V3(0.5f, 0.9f, 1), "STOP BEHIND THE GATE, IN THE LANE, FACING IT", 1);
        return; }
    snprintf(b, sizeof b, "LAP %d / %d     %d:%05.2f", lap, LAPS, (int)((t + pen) / 60), fmodf(t + pen, 60)); ui.text(Wd / 2, 34, 3.0f, V3(1, 1, 1), b, 1);
    if (best > 0) snprintf(b, sizeof b, "BEST %d:%05.2f%s", (int)(best / 60), fmodf(best, 60), pen > 0.05f ? "" : ""); else snprintf(b, sizeof b, "NO BEST YET");
    ui.text(Wd / 2 - 190, 72, 1.9f, V3(0.75f, 0.8f, 0.9f), b);
    if (pen > 0.05f) { snprintf(b, sizeof b, "+%.1f S OUTSIDE", pen); ui.text(Wd / 2 + 190, 72, 1.9f, V3(1, 0.4f, 0.3f), b, 2); }
}
}   // namespace course

// ---- 3.6.10.33 a gun on the jetski: Y (Q on a keyboard) draws and holsters whatever you have. Out, it is held in the
// right hand while the left keeps the bars: it points where you look (to about 110 degrees either side, not behind you),
// RB (the mouse, F) fires it, with the lock-on you have on foot and a wider spread. LB held (the right mouse button) is
// down the sights with both hands: the bars let go, so it coasts straight, and a sniper's scope comes up ----
static bool gunOut() { return riding && drawn && me.gun != G_FISTS; }
static void holster() {
    if (!riding || !me.alive) return;
    if (drawn) { drawn = false; sfx(me.pos, 380, 0.05f, 0.22f, 1, 400); holsters++; return; }
    if (me.gun == G_FISTS) { int g = bestGun(me); if (g != G_FISTS) selectGun(me, g); }
    if (me.gun == G_FISTS) { say("NO GUN", SAY_INFO, 0.9f); tone(180, 0.06f, 0.25f, 2); return; }
    drawn = true; me.swapT = std::max(me.swapT, SWAP_UP); seenGun = me.gun; placedSfx(gsfx::raiseOf(me.gun), me.pos + V3(0, 1.3f, 0), 0.6f); holsters++;
}
static const float ONE_HAND_BLOOM = 0.35f;   // (one-handed from a moving ski: never settled)
static void stepGun(FootIn in, float dt, bool canFire) {
    Fighter& f = me;
    f.sinceShot += dt; if (f.sinceShot > 0.18f) f.bloom = std::max(0.0f, f.bloom - dt * FEEL[f.gun].bloomBack * 0.6f);
    f.cd = std::max(0.0f, f.cd - dt); f.hurtT = std::max(0.0f, f.hurtT - dt); f.kick = std::max(0.0f, f.kick - dt * 7);
    stepHandling(f, dt);
    if (f.gun != seenGun) { if (seenGun >= 0 && f.gun != G_FISTS) drawn = true; seenGun = f.gun; }   // (a gun picked, by its number or the next: it comes out)
    if (f.gun == G_FISTS || !f.alive) drawn = false;
    f.rideGun = drawn;
    if (!drawn) { f.aim *= expf(-10 * dt); f.target = -1; f.aimHold = 0; f.rideAimRel *= expf(-6 * dt); footAdsNow = false; return; }
    bool ads = in.ads, trigger = in.fire && canFire; float aimYaw = footYaw;
    if (ads) f.target = -1; else if (trigger || f.aimHold > 0) f.target = pickFoe(f, footYaw, 1.05f); else f.target = -1;
    if (f.target >= 0 && !tgtAlive(f.target)) f.target = -1;
    if (f.target >= 0) { V3 d = tgtPos(f.target) - f.pos; aimYaw = atan2f(d.x, d.z); }
    if (trigger) f.aimHold = 0.6f; else f.aimHold = std::max(0.0f, f.aimHold - dt);
    bool aiming = trigger || f.aimHold > 0 || ads;
    { float want = aiming ? footPitch * 0.8f : 0.0f; if (!ads && f.target >= 0) { V3 d = tgtPos(f.target) - (f.pos + V3(0, 1.4f * bodyK(f), 0)); want = -atan2f(d.y, sqrtf(d.x * d.x + d.z * d.z)); }
      f.aimPitch += (clampf(want, -0.8f, 0.8f) - f.aimPitch) * (1 - expf(-14 * dt)); }
    f.aim += ((aiming ? 1.0f : 0.0f) - f.aim) * (1 - expf(-24 * dt));
    float rel = wrapPi(aimYaw - yaw);
    f.rideAimRel = aiming ? clampf(rel, -1.9f, 1.9f) : f.rideAimRel * expf(-6 * dt);   // (put up: back to pointing ahead)
    bool ready = f.cd <= 0 && f.aim > 0.45f && fabsf(rel) <= 1.9f;
    if (trigger && ready && f.reloadT > 0 && MAG[f.gun].shells && f.mag[f.gun] > 0) f.reloadT = 0;
    if (trigger && ready && f.reloadT <= 0 && f.swapT <= 0 && (!usesMag(f) || f.mag[f.gun] > 0)) {
        if (!ads) f.bloom = std::max(f.bloom, ONE_HAND_BLOOM + 0.015f * fabsf(vf));
        float sy = f.yaw; f.yaw = aimYaw; fireGun(f, aimYaw); f.yaw = sy; gunShots++;
    }
    if (usesMag(f) && f.mag[f.gun] <= 0 && f.reloadT <= 0 && f.swapT <= 0) startReload(f);
}
// 3.6.10.32 its own spray as it hits the water: two low sheets thrown out to the sides and back from where it lands,
// gone in under a second, with no mist left hanging. (combat.h's waterSplash is for an explosion or a car going in:
// a column 15 m high and mist that hangs for seconds, which the ski then drove straight through, the camera with it)
static void spray(const Ski& sk, V3 p, float k) {
    if (g_noGL) return;
    ripple::add(p.x, p.z, clampf(0.6f + k * 0.7f, 0.5f, 2.0f));
    V3 fw(sinf(sk.yaw), 0, cosf(sk.yaw)), sd(cosf(sk.yaw), 0, -sinf(sk.yaw)), w(0.88f, 0.94f, 1.0f);
    int n = (int)((10 + 16 * std::min(k, 2.0f)) * optMist * 0.01f * MIST_GAIN); float y = surfaceFor(sk.trail, p.x, p.z) + 0.1f;
    for (int i = 0; i < n && parts.size() < 5200; i++) {
        float side = (i & 1) ? 1.0f : -1.0f, u = (i + 0.5f) / n, out = 3.0f + 4.0f * k * (0.5f + 0.5f * u);
        V3 at = p + sd * (side * (0.5f + 0.3f * u)) - fw * (0.8f * u); at.y = y;
        ::spawn(at, sd * (side * out) - fw * (1.5f + 2.0f * u) + sk.vel * 0.3f + V3(0, 2.0f + 2.5f * k * (1 - u), 0), 0.45f + 0.25f * u, 0.25f + 0.15f * k, 1.4f, w, 0.45f, 0, -9.0f);
    }
}
static void spray(V3 p, float k) { spray(mine, p, k); }   // (yours)
// the water's own pitch under the hull (rad, nose up +): what a landing is judged against
static float waterPitch(const Ski& k) { V3 f(sinf(k.yaw), 0, cosf(k.yaw)); return (surfaceFor(k.trail, k.pos.x + f.x * 1.3f, k.pos.z + f.z * 1.3f) - surfaceFor(k.trail, k.pos.x - f.x * 1.3f, k.pos.z - f.z * 1.3f)) / 2.6f; }
static float waterPitch() { return waterPitch(mine); }
// 3.6.10.36 its physics, given what you do: steering, thrust, the hull afloat, landings, the shore, its wake. The jetski
// on Bayside Breaker's lake rides it from step(); a water race (marine.h) rides your jetski with it (raceRide)
static bool raceRide = false;
// 3.6.10.36 the skis there are: as the car screen's cars, each its own top speed, thrust, turn and grip (times the
// physics' own; yours on Bayside Breaker's lake is the first)
struct SkiSpec { const char* name; float top, thrust, turn, grip; };
static const SkiSpec SKIS[] = {
    { "WAVE RUNNER", 1.00f, 1.00f, 1.00f, 1.00f },   // all-round
    { "RIPTIDE",     1.06f, 1.06f, 0.92f, 0.88f },   // fast, loose in the turns
    { "SURGE",       0.97f, 1.14f, 1.00f, 1.05f },   // punches out of the corners
    { "MANTA",       0.98f, 0.96f, 1.12f, 1.16f },   // carves
};
static const int NSKIS = (int)(sizeof SKIS / sizeof SKIS[0]);
// a sound from a ski: yours as it was; another's from where it is on the water
static void skiTone(const Ski& s, float f, float d, float v, int type) { if (s.mine) tone(f, d, v, type); else sfx(s.pos, f, d, v, type); }
// 3.6.10.52 a jump standing in the sea (World::Ramp sea): where its deck is above the water it is ground the hull rides up,
// and off its lip it flies; under a crest the hull skims over it. Its deck under (x, z) for a hull at y, or -1e9 (none,
// or the hull is well under it: from behind or the side it is not climbed)
static int seaDecks = 0, seaLaunches = 0, seaBlocks = 0; static float seaDeckGen = -1;   // (3.8.6 seaBlocks: yours run into one from its end or side)
static float deckAt(float x, float z, float y) {
    float best = -1e9f; if (!seaDecks) return best;
    for (const Ramp& r : W.ramps) { if (!r.sea) continue; float dx = x - r.x, dz = z - r.z, R = r.len + r.hw; if (dx * dx + dz * dz > R * R) continue;
        bool in; float h = World::rampH(r, x, z, in); if (in && y > h - 0.6f && h > best) best = h; }
    return best;
}
static void ride(Ski& s, Input in, float dt, bool rd) {
    const SkiSpec& SS = SKIS[s.spec];
    if (seaDeckGen != (float)W.gen) { seaDeckGen = (float)W.gen; seaDecks = 0; for (const Ramp& r : W.ramps) if (r.sea) seaDecks++; }
    if (!cliNoWakeFeel && !(s.trail >= 0 && s.trail < wake::TRAILS && wakeFar[s.trail])) wake::focus(s.pos.x, s.pos.z, 4.5f, T, s.trail, OWN_WAKE);   // (3.6.10.42 its hull's rings, once)
    if (s.wipeT > 0) { s.wipeT -= dt; in = Input(); }   // (3.6.10.32 wiped out: a moment back on the seat before you can go again)
    s.leanS += (clampf(in.lean, -1, 1) - s.leanS) * (1 - expf(-6 * dt));
    V3 fw(sinf(s.yaw), 0, cosf(s.yaw)), side(cosf(s.yaw), 0, -sinf(s.yaw));
    float f = dot(s.vel, fw), l = dot(s.vel, side), sp = fabsf(f);
    s.gasS += (in.gas - s.gasS) * (1 - expf(-8 * dt));
    bool boost = in.nitro && in.gas > 0.2f && !s.inAir; s.boostT = boost ? std::min(1.0f, s.boostT + dt * 3) : std::max(0.0f, s.boostT - dt * 2);
    s.plane += (clampf((sp - 5.0f) / 4.0f, 0, 1) - s.plane) * (1 - expf(-3 * dt));   // (up on the plane: less of the hull in the water)
    if (!s.inAir) {
        float top = 24 * SS.top + 7 * s.boostT, thrust = in.gas * (8.5f + 4.0f * s.plane) * SS.thrust * (1 + 0.45f * s.boostT) * clampf((top - f) / 6.0f, 0, 1);
        float drag = (f * (0.50f * (1 - s.plane) + 0.10f * s.plane) + 0.006f * f * fabsf(f)) * (1 + hull::LEAN_DRAG * s.leanS);
        float rev = in.brake * (f > 0.5f ? 9.0f : 3.0f) * (f > -4 ? 1 : 0);   // (the reverse bucket: slows it, then backs it off)
        f += (thrust - drag - rev) * dt;
        l *= expf(-(1.4f + 3.6f * s.plane * (0.5f + 0.5f * s.gasS)) * (1 + hull::LEAN_GRIP * std::max(0.0f, s.leanS)) * SS.grip * dt);   // (the hull bites when it is driven; off the throttle it slides)
    } else { f *= expf(-0.05f * dt); l *= expf(-0.3f * dt); }
    s.vel = fw * f + side * l; sp = fabsf(f);
    if (!rd && s.mine) { V3 to = home - s.pos; to.y = 0; s.vel = s.vel + (to * 0.5f - s.vel * 0.8f) * dt; s.yawRate += wrapPi(homeYaw - s.yaw) * 0.3f * dt; }   // (moored: its line holds it)
    // steering: a jet steers with its thrust; tighter at middle speed, a little less flat out; it carries on turning
    float auth = (0.30f + 0.70f * s.gasS) * clampf(sp / 3.0f, 0.15f, 1.0f) * (s.inAir ? 0.15f : 1.0f);
    // (full lock driven hard: a circle about 4 m + 0.6 s of travel across, so 10 m at 10 m/s, 16 m flat out)
    float want = in.steer * std::max(sp, 2.0f) / (4.0f + 0.6f * sp) * 1.6f * SS.turn * auth * (f < -0.5f ? -1.0f : 1.0f) * (s.inAir ? 1.0f : 1 + hull::LEAN_CARVE * s.leanS);
    s.yawRate += (want - s.yawRate) * (1 - expf(-(s.inAir ? 1.0f : 5.0f) * dt)); s.yaw += s.yawRate * dt; if (rd && !s.inAir) s.yawMax = std::max(s.yawMax, fabsf(s.yawRate));
    fw = V3(sinf(s.yaw), 0, cosf(s.yaw));
    // afloat (hull:: above): each patch pushed up by the water over it and held back by the water as it moves, the
    // whole as heavy and as long as a ski, so it averages out chop shorter than itself and settles at once
    float newY = s.pos.y;
    {
        using namespace hull;
        float lift = PLANE_LIFT * s.plane + BOOST_LIFT * s.boostT, bite = 1 + PLANE_BITE * s.plane;
        float bankTo = clampf(-s.yawRate * sp * BANK_PER, -BANK_MAX, BANK_MAX), noseTo = NOSE_GAS * s.gasS * (1 - NOSE_PLANE * s.plane) + NOSE_BOOST * s.boostT - LEAN_NOSE * s.leanS;
        int n = std::max(1, (int)ceilf(dt / STEP)); float h = dt / n, sub = 0;
        const float sink = std::max(0.0f, DRAW_SINK - DRAW_SINK_PLANE * clampf(s.plane, 0, 1));   // (3.8.6 how far the hull is drawn below where it floats: a sea jump's deck meets the hull you see (the user: "i can ride through the jumps"))
        for (int st = 0; st < n; st++) {
            M4 hb = mul(mul(mul(translate(V3(s.pos.x, newY, s.pos.z)), rotY(s.yaw)), rotX(-s.pitch)), rotZ(s.roll));
            float Fy = 0, Tp = 0, Tr = 0; sub = 0;
            for (int zi = 0; zi < 5; zi++) for (int xi = 0; xi < 3; xi++) {
                float x = XS[xi], z = ZS[zi]; V3 q = xfP(hb, V3(x, KEEL, z));
                float d = surfaceFor(s.trail, q.x, q.z) + lift * (1 + BOW_LIFT * z / 1.3f) - q.y;
                if (seaDecks) { float dd = deckAt(q.x, q.z, q.y - sink) + sink - q.y; if (dd > -0.05f && dd >= d) { sub += 1.0f / 15; continue; } }   // (3.6.10.52 on a sea jump's bared deck: held by it (below), not the water)
                if (d <= 0) continue;
                float spin = s.pitchRate * z + s.rollRate * x;   // (its rocking: held back both ways; the whole hull: stopped hard going in, let go coming out)
                float F = std::max(0.0f, K * std::min(d, DEPTH_MAX) - C * bite * spin - C * (s.vy < 0 ? bite : LIFT_OUT) * s.vy);
                Fy += F; Tp += F * z; Tr += F * x; sub += 1.0f / 15;
            }
            if (sub > 0) {
                Tp += KP() * noseTo * sub;
                Tr = Tr * (1 - SKIM * s.plane) + KR() * bankTo * sub * (1 - SKIM * s.plane) + IR * s.plane * (HOLD_K * (bankTo - s.roll) - HOLD_C * s.rollRate);
                s.vy += (Fy / MASS - GRAV) * h; s.pitchRate += Tp / IP * h; s.rollRate += Tr / IR * h;
            } else { s.vy -= GRAV * h; s.pitchRate += (AIR_NOSE - AIR_LEAN * s.leanS - s.pitchRate * AIR_PITCH_DAMP) * h; s.rollRate += (-AIR_LEVEL_K * s.roll - AIR_LEVEL_C * s.rollRate) * h; }
            newY += s.vy * h; s.pitch = clampf(s.pitch + s.pitchRate * h, -PITCH_MAX, PITCH_MAX); s.roll = clampf(s.roll + s.rollRate * h, -ROLL_MAX, ROLL_MAX);
            s.wobble += (fabsf(s.pitchRate) + fabsf(s.rollRate)) * h;
        }
        if (rd && s.mine && sub > 0) {   // (measuring: tests)
            V3 f3(sinf(s.yaw), 0, cosf(s.yaw));
            float wp = (surfaceFor(s.trail, s.pos.x + f3.x * 1.3f, s.pos.z + f3.z * 1.3f) - surfaceFor(s.trail, s.pos.x - f3.x * 1.3f, s.pos.z - f3.z * 1.3f)) / 2.6f;
            lean.add(bankTo, s.roll); leanOff += fabsf(s.roll - bankTo); follow.add(wp, s.pitch);
        }
        if (seaDecks) {   // (3.6.10.52 on a sea jump's deck it follows the deck up: the keel never in it, rising as fast as the deck under it does)
            float dk = deckAt(s.pos.x, s.pos.z, newY + KEEL - sink);   // (the hull's patches sit KEEL above its middle; 3.8.6 the hull you see, sink lower)
            if (dk > -1e8f && newY + KEEL - sink < dk) { newY = dk - KEEL + sink; for (const Ramp& r : W.ramps) { if (!r.sea) continue; bool in; World::rampH(r, s.pos.x, s.pos.z, in); if (!in) continue;
                    float up = dot(s.vel, V3(r.sa, 0, r.ca)) * r.rise / r.len; if (up > s.vy) { s.vy = up; if (rd && s.mine) seaLaunches++; } float want = atanf(r.rise / r.len) * (dot(fw, V3(r.sa, 0, r.ca)) > 0 ? 1 : -1); s.pitch += (want - s.pitch) * std::min(1.0f, 12 * dt); s.pitchRate *= expf(-20 * dt); } sub = std::max(sub, 1.0f / 15); }   // (it lies along the deck, leaving it as it lies)
        }
        bool out = sub <= 0;
        if (!out && s.inAir && rd && s.mine && s.airT > 0.2f) camKick(std::max(-s.vy, GRAV * s.airT * 0.5f) + 1.5f, s.roll > 0 ? 1.f : -1.f);   // (3.6.10.52 the camera's thud as it hits the water)
        if (!out && s.inAir && rd && s.airT >= LAND_AIR) {   // 3.6.10.32 how it came down
            float wp = waterPitch(s), rel = s.pitch - wp; s.landings++;
            if (rel < -WIPE_NOSE || fabsf(s.roll) > WIPE_ROLL) {   // a wipeout: thrown, the ski stopped, a moment to get back on
                s.wipeouts++; s.vel = s.vel * WIPE_KEEP; s.wipeT = WIPE_TIME; spray(s, s.pos, 2.0f); skiTone(s, 110, 0.25f, 0.4f, 2); if (s.mine) say("WIPEOUT", SAY_INFO, 1.2f);
                s.pitch = wp; s.pitchRate = s.rollRate = 0; s.roll *= 0.3f;
            } else if (rel < -LAND_STUFF) { s.stuffs++; s.vel = s.vel * LAND_STUFF_KEEP; spray(s, s.pos + V3(sinf(s.yaw), 0, cosf(s.yaw)) * 1.3f, 0.9f); }   // nose in: it digs and stops hard
            else if (fabsf(rel) <= LAND_FLAT && fabsf(s.roll) <= LAND_FLAT_ROLL) { s.cleanLandings++; s.vel = s.vel * LAND_GAIN; skiTone(s, 880, 0.06f, 0.18f, 2); }   // flat: it keeps going, and a little more
            else if (rel > LAND_FLAT) s.vel = s.vel * LAND_TAIL_KEEP;   // tail first: it slaps down
        }
        if (!out && s.inAir) { if (s.airT > 0.25f) { spray(s, s.pos, 0.35f + 0.4f * clampf(s.airT, 0, 1.5f)); skiTone(s, 140, 0.1f, 0.3f, 2); wsim::splash(s.pos.x, s.pos.z, 3.5f, 0.4f * clampf(s.airT, 0, 1.5f)); } s.inAir = false; s.airT = 0; }
        if (out) { if (!s.inAir) { s.inAir = true; s.airT = 0; } s.airT += dt; s.maxAirT = std::max(s.maxAirT, s.airT); if (s.airT > 0.3f && s.airT - dt <= 0.3f) s.airs++; }
    }
    V3 np = s.pos + s.vel * dt; np.y = newY;
    if (seaDecks) for (const Ramp& r : W.ramps) {   // 3.8.6 a sea jump from its end or its sides is a steel block, not a ghost (the user: "i can ride through the jumps"): run into it and stop, as at the shore
        if (!r.sea) continue; bool in; float h = World::rampH(r, np.x, np.z, in);
        if (in && np.y + hull::KEEL < h - 0.3f) { bool was; World::rampH(r, s.pos.x, s.pos.z, was); if (!was || s.pos.y + hull::KEEL >= h - 0.3f - 0.2f) {
            if (fabsf(f) > 6) { s.beachings++; skiTone(s, 150, 0.12f, 0.35f, 2); spray(s, s.pos + fw * 1.2f, 0.6f); }
            s.vel = s.vel * -0.15f; s.yawRate *= 0.3f; np.x = s.pos.x; np.z = s.pos.z; if (rd && s.mine) seaBlocks++; break; } }
    }
    {   // the shore: it runs aground and stops
        V3 ah = np + fw * (f >= 0 ? 1.6f : -1.6f);
        if (!water(np.x, np.z) || !water(ah.x, ah.z)) {
            if (sp > 6) { s.beachings++; skiTone(s, 160, 0.12f, 0.35f, 2); spray(s, s.pos + fw * 1.2f, 0.6f); }
            s.vel = s.vel * -0.15f; s.yawRate *= 0.3f; np.x = s.pos.x; np.z = s.pos.z;
        } else {   // 3.6.10.66 over a shoal (or any shallows) the hull scrapes: under 75 cm of water it drags, the shallower the more, spray off the bar
            float dep = -skiFloor(np.x, np.z), k = clampf((0.75f - dep) / 0.4f, 0, 1);
            if (k > 0 && sp > 2) { s.vel = s.vel * expf(-1.8f * k * dt); if (grng.f() < k * 0.5f) spray(s, s.pos - fw * 0.8f, 0.35f * k); if (&s == &mine) skimT += dt; }
        }
    }
    s.travelled += len(V3(np.x - s.pos.x, 0, np.z - s.pos.z)); s.pos = np; s.pos.y = std::max(s.pos.y, surfaceFor(s.trail, s.pos.x, s.pos.z) - 0.9f);
    s.topSpeed = std::max(s.topSpeed, sp); s.vf = f;
    // its wake in the simulated water
    // 3.6.10.34 its wake (game.cpp wake::): a point from the stern every wake::STEP s while it moves on the water, and the
    // stern itself, where the churned trail starts
    if (wake::cliLine && s.mine && rd && sp > 8) { wake::cliLine = false; wake::layLine(T); }   // (tests: a wake laid across it once it is going)
    { V3 st = s.pos - fw * 1.45f; bool on = sp > 1.5f && !s.inAir && rd;
      wake::Trail& tr = wake::trails[s.trail]; tr.sternX = st.x; tr.sternZ = st.z; tr.sternA = on ? clampf(0.025f + 0.011f * sp, 0, 0.3f) : 0;
      s.wakeT -= dt; if (s.wakeT <= 0 && on) { s.wakeT = wake::STEP; wake::drop(s.trail, st.x, st.z, sp, T); }
      if (rd) s.wakeFelt = std::max(s.wakeFelt, fabsf(wake::h(s.pos.x, s.pos.z, T, s.trail, OWN_WAKE))); }
    wake::unfocus();
}
static void ride(Input in, float dt) { ride(mine, in, dt, riding || raceRide); }   // (yours)
static void step(float dt) {
    JET_ONCE("step: first");
    if (W.gen != worldGen) { worldGen = W.gen; if (br::on) loadLicensed(); else { have = W.id == TRACK && !W.space && findHome(); if (have) loadLicensed(); } reset(); }
    pickShoals(riding ? mine.pos : me.on ? me.pos : player.pos);   // (3.6.10.68 the four shoals nearest you shelter the water: shaders.h shelter())
    lake::ease(dt);
    if (!have) {   // (3.6.10.36 a water race: the same rolling sets over its course, which is all water)
        bool wt = W.def && W.def->water && !W.space && (state == RACE || state == RESULTS || state == TITLE);
        static V3 wm; static float wr = 1; static int wg = -1;
        if (wt && wg != W.gen && W.n > 0) { wg = W.gen; float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f; for (const TS& t : W.ts) { x0 = std::min(x0, t.x); x1 = std::max(x1, t.x); z0 = std::min(z0, t.z); z1 = std::max(z1, t.z); }
            wm = V3((x0 + x1) * 0.5f, 0, (z0 + z1) * 0.5f); wr = std::max(x1 - x0, z1 - z0) * 0.75f + 60; }
        lake::roam(dt, wt, wm, wr, wr); return; }
    if (!br::on) {   // (Pub Dick's BG: no buoy course and no lake sets, the sea as it is)
        if (!course::built) course::built = course::build();
        lake::roam(dt, active() && course::built && !course::shown, course::mid, course::lrx, course::lrz); }   // (3.6.10.35 the roaming sets)
    if (!active()) { if (riding || (len(pos - home) > 0.1f && !br::on)) reset(); return; }
    if (cliOn && me.on && !riding) { cliOn = false; me.pos = pos; mount(); }
    if (riding && (!me.on || !me.alive)) { riding = false; me.riding = false; drawn = false; me.rideGun = false; course::hide(); }
    Input in; if (riding) { in = readInput(); rideT += dt; }
    if (riding && course::cliAuto && course::built && !course::c.empty()) {   // (tests: wait for GO, then round the course on its line)
        int n = (int)course::c.size(); V3 tg = course::c[(course::near + 14) % n]; float want = atan2f(tg.x - pos.x, tg.z - pos.z);
        in = Input(); if (course::running) { in.gas = 1; in.steer = clampf(wrapPi(want - yaw) * 2.5f, -1, 1); }
        if (inAir) { const float w = 6, a = hull::AIR_LEAN; in.lean = cliLeanAir <= 1 ? cliLeanAir : clampf(((pitch - waterPitch()) * w * w + pitchRate * 2 * w + hull::AIR_NOSE) / a, -1, 1); } }   // (3.6.10.32 in the air: its nose to the water's slope below, for a flat landing; --jetlean F: held at F)
    if (riding && pad) { const Uint8* k = con::keys(); auto key = [&](int sc) { if (!sc) return false; for (int h : heldKeys) if (h == sc) return true; return k[sc] != 0; };
        in.nitro = key(binds[B_NITRO][0]) || key(binds[B_NITRO][1]) || plat::padButton(pad, plat::BT_A); }   // (3.6.10.33 on a pad A boosts: RB fires the gun)
    if (gunOut() && footAdsNow) { in.steer = 0; in.gas = 0; in.nitro = false; in.lean = 0; }   // (3.6.10.33 both hands on the gun: nothing on the bars, it coasts)
    float prevAlong = course::shown && !course::c.empty() ? course::along(course::near) : 0;
    ride(in, dt);
    V3 fw(sinf(yaw), 0, cosf(yaw));
    if (!riding) return;
    if (!br::on) { float out = course::stepCourse(dt, prevAlong); if (out > 0) vel = vel * expf(-0.9f * dt); }   // (outside the buoys: the course slows you as well as the clock)
    // (no spray thrown up behind it: from the camera, just behind, it was a wall of mist over the view)
    {   // you, sat on it: your hips on the seat (foot.h RIDE_HIP), carried with its pitch and bank; leaning into the turn
        M4 b = mul(mul(mul(translate(shownAt(mine)), rotY(yaw)), rotX(-pitch)), rotZ(roll)); V3 seat = xfP(b, V3(0, SEAT_Y, SEAT_Z));
        ualb::skiRef = V3(0, SEAT_Y, SEAT_Z);   // 3.9.7 where the animated rider sits, sets his feet and holds the grips (ualbody.h), measured from the model drawn (the user: "sit forward and down slightly with knees bent more")
        if (fromLicensed) { ualb::skiBum = V3(0, 0.76f, -0.16f); ualb::skiGrip = V3(0.33f, 0.92f, 0.48f); ualb::skiFoot = V3(0.34f, 0.30f, 0.20f); }
        else { ualb::skiBum = V3(0, 0.90f, -0.30f); ualb::skiGrip = V3(0.36f, 1.08f, 0.62f); ualb::skiFoot = V3(0.34f, 0.47f, 0.15f); }
        me.pos = seat - V3(0, RIDE_HIP, 0); me.vel = V3(); me.yaw = yaw; me.crouch = false; me.crouchK = clampf(gasS, 0, 1); me.slideK = 0; me.run = 0; me.riding = true;
        steerS += (in.steer - steerS) * (1 - expf(-7 * dt)); float acc = dt > 0 ? (vy - lastVy) / dt : 0; lastVy = vy;
        bumpS += (clampf(acc / 25.0f, -1, 1) - bumpS) * (1 - expf(-12 * dt)); bumpS *= expf(-3 * dt);
        me.rideRoll = roll * 1.5f; me.ridePitch = pitch; me.rideSteer = steerS; me.rideBump = bumpS; }
    if (!gunOut() || (me.aimHold <= 0 && !footAdsNow)) footYaw += wrapPi(yaw - footYaw) * (1 - expf(-3 * dt));   // (3.6.10.33 the view stays where you aim)
}
static void draw(Prog& p, bool lit) {
    JET_ONCE("draw: first");
    if (!have || !active() || (br::on && !riding)) return; course::draw(p, lit); if (lit && flatDist(pos, camPos) > 700) return; if (!meshBuilt) buildMesh();   // (Pub Dick's BG: parked ones are br.h's to draw)
    p.v3("uPaint", V3(1, 1, 1)); p.m4("uModel", mul(mul(mul(translate(shownAt(mine)), rotY(yaw)), rotX(-pitch)), rotZ(roll))); mesh.draw();
}
// its engine: a small three-cylinder that screams, over-revving in the air (eng::in[0], in place of the car's)
static void sound(eng::In& e) {
    if (!riding) return;
    float r = 0.16f + 0.50f * gasS + 0.28f * clampf(fabsf(vf) / 25, 0, 1) + (inAir ? 0.18f * gasS : 0) + 0.06f * boostT;
    e.on = true; e.type = 4; e.rpm = clampf(r, 0.12f, 1.0f); e.load = clampf(gasS, 0, 1); e.gain = 0.85f; e.boost = boostT; e.dop = 1; e.pan = 0;
}
// a hint when you are near it on foot
static void hud(float Wd, float Hd) {
    if (riding && active()) {   // (its speed, where the car's speedometer is; BOOST while the nitro is on)
        float up = gunOut() ? 150.0f : 0.0f;   // (3.6.10.33 a gun out: its panel takes the corner, this goes above it)
        char b[48]; snprintf(b, sizeof b, "%d KM/H", (int)(fabsf(vf) * 3.6f + 0.5f)); panel(Wd - 270, Hd - 120 - up, 250, 96, 0.6f);
        ui.text(Wd - 145, Hd - 108 - up, 2.0f, V3(0.5f, 0.9f, 1), "JETSKI", 1); ui.text(Wd - 145, Hd - 80 - up, 4.2f, V3(1, 1, 1), b, 1);
        if (boostT > 0.05f) ui.text(Wd - 145, Hd - 40 - up, 2.0f, V3(0.6f, 0.85f, 1), "BOOST", 1);
        else ui.text(Wd - 145, Hd - 40 - up, 1.7f, V3(0.6f, 0.62f, 0.68f), padUI ? "{A} BOOST" : "SHIFT: BOOST", 1);
        {   // 3.6.10.33 the controls, along the bottom
            char h[200]; bool g = gunOut();
            if (padUI) snprintf(h, sizeof h, g ? "{Y}: AWAY    {RB}: FIRE    {LB}: AIM, BOTH HANDS" : "{Y}: GUN    {A}: BOOST    STICK UP / DOWN: LEAN    {DPAD} DOWN: GET OFF");
            else snprintf(h, sizeof h, g ? "Q: AWAY    MOUSE: FIRE    RIGHT MOUSE: AIM, BOTH HANDS" : "Q: GUN    SHIFT: BOOST    I / K: LEAN    %s: GET OFF", keyName(binds[B_EXIT][0] ? binds[B_EXIT][0] : binds[B_EXIT][1]));
            if (!touchOn) ui.text(Wd / 2, Hd - 84, 1.8f, V3(0.7f, 0.72f, 0.78f), h, 1);
        }
        course::hud(Wd, Hd); return;
    }
    if (!have || !active() || !me.on || q2Deep(me.pos) || flatDist(me.pos, pos) > 6 || br::on) return;   // (Pub Dick's BG: br.h says GET IN by every one)
    char b[80]; snprintf(b, sizeof b, "%s  RIDE THE JETSKI", padUI ? "{DPAD}" : keyName(binds[B_EXIT][0] ? binds[B_EXIT][0] : binds[B_EXIT][1]));
    ui.text(Wd / 2, Hd - 190, 2.6f, V3(0.5f, 0.9f, 1), b, 1);
}
}   // namespace jet
