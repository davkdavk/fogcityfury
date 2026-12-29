// world.h - track definitions, terrain generation, colliders, scenery, hidden-key "secrets"
#pragma once
#include <map>
#include "../base/base.h"
#include "trees.h"   // 6.4 the PC's trees

static const float HALF = 768, CELL = 3, ROADW = 8.0f, GCELL = 48, BRANCH_W = 5.5f;   // BRANCH_W: half the alternate route's width   // world is 1536 m square; collider grid cells are 48 m
static const int GN = 513, GCN = 32, NCP = 8, NKEYS = 5, NTRACKS = 7, NTRACKS_ORIG = 4, NTRACKS_KEYS = 6;   // NTRACKS_KEYS: the tracks with hidden keys (the endurance track has none)   // NTRACKS_ORIG: the first four (chrome is for their keys)

#include <string>
struct Gauss { float x, z, a, s; };
struct TS { float x, z, y, tx, tz, curv; bool br = false, tun = false; };   // br: this sample is on a bridge deck, not on the ground; tun: inside the undersea tunnel
struct Box { float cx, cz, hx, hz, ca, sa, y0, top; };
struct Ladder { float x, z, nx, nz, y0, y1; };
// 4.0 interiors (interior.h fills these at start-up, from the .glb files built into the game; docs/INTERIORS.md): what a
// room needs (fit: x wide, y high, z deep), its shell's materials (floor, walls, ceiling: their layers in the world
// shader's textured material, 9.505 + layer / 100), the rest as triangles in its own metres (x across, centred; z in from
// the street, its back wall at fitD), each with its material and tint; its lamps. g_interiorLayers: their textures, in order
struct ITri { V3 p[3], n[3]; float uv[6]; float mat; V3 col; };
struct IMark { std::string name; V3 pos, scale{ 1, 1, 1 }, col{ 0.42f, 0.30f, 0.20f }; float yaw = 0; };   // (4.0 a door, a switch, a crate...: where, which way it faces (about +Y), its size)
struct InteriorTpl { std::string name, kind; float fitW = 0, fitH = 3, fitD = 0, floorMat = 0, wallMat = 0, ceilMat = 0; std::vector<ITri> tris; std::vector<V3> lights, lightCol; std::vector<IMark> marks; };
static bool inZone(const float* z, V3 p, float pad) { float dx = p.x - z[0], dz = p.z - z[2]; float lx = dx * z[7] + dz * z[8], lz = dx * z[9] + dz * z[10];
    return fabsf(lx) < z[3] + pad && fabsf(lz) < z[4] + pad && p.y > z[5] - 0.3f && p.y < z[6] + 0.3f; }
static std::vector<uint8_t> g_zoneDark;   // 6.1 rooms with the power cut (the battle royale's, br.h): pitch black, their lamps out, the switch does nothing
static std::vector<uint8_t> g_zoneOff; static int g_zoneEpoch = 0;   // (4.1 rooms whose lamps a switch turned off; bumped when one does)
static std::map<std::string, float> g_kit;   // (6.1 the interiors' textures by name (wood, steel, fabric_grey ...): the shader's material for each, for what is built here in code: towers.h)
static std::vector<InteriorTpl> g_interiors; static std::vector<std::vector<uint8_t>> g_interiorLayers; static int g_interiorShops = 0; static float g_interiorAt[5] = {};   // (g_interiorShops: tests, shops fitted with one this build)   // (3.9.4 where a person stands to climb it, the wall's outward way, its foot, the roof it reaches)
struct Ramp { float x, z, ca, sa, len, hw, base, rise; float thick = 1e9f; bool sea = false; };   // (3.6.10.52 sea: a jump standing in a water track's sea, its lip under the calm water: jetski.h rides it)   // thick: bridge decks are this deep and open underneath; ordinary ramps are solid
static const int GRID_SLOTS = 10; static float gridS(int k) { return -8.0f * (k + 1); } static float gridLat(int k) { return (k % 2) ? 3.2f : -3.2f; }   // starting grid: slot 0 is pole
// the space track: the road's height (it rises and falls a little round the ring); far below (no ground); the edge of
// the strip of rock each side (past it a car falls off); the planet in the middle of the ring
static const float SPACE_Y = 60, SPACE_DEEP = -400, SPACE_EDGE = ROADW + 2.9f, PLANET_R = 300;
static const float TUBE_W = ROADW + 1.2f, TUBE_SILL = 1.4f, TUBE_TOP = 8.6f, TUBE_TH = 0.5f; static const int TUBE_ARC = 14;   // the tunnel: inside half-width, a low wall (the sill), then a round arch to the apex; its thickness; facets in the arch
static const float BR_LIFT = 7.5f; static const int BR_LW = 85, BR_SPAN = 38;   // bridge: height over the lower road, length of the climb, half-length of the deck (samples)
struct Excl { float x, z, r; };
// How a scripted driver collects a key: start pose, waypoints, speed. Used by --keyrun and the tests,
// so key tests follow the level when it is edited.
struct Recipe { const char* kind; float x, z, yaw, speed, secs; std::vector<V3> wps; };
#ifdef FCF_XENOS_CULL
static const int WCELLS = 16, WCELL = 96, NCELL = WCELLS * WCELLS;
struct MeshRange { int first = 0, count = 0; };
struct CellBounds {
    float x0 = 1e9f, y0 = 1e9f, z0 = 1e9f, x1 = -1e9f, y1 = -1e9f, z1 = -1e9f;
    bool valid = false;
    void include(const Vtx& v) { x0 = std::min(x0, v.px); y0 = std::min(y0, v.py); z0 = std::min(z0, v.pz); x1 = std::max(x1, v.px); y1 = std::max(y1, v.py); z1 = std::max(z1, v.pz); valid = true; }
};
// props and small: the cell's triangles of each mesh; propsBy and smallBy split the same triangles by material class,
// laid out one after another inside them: 0 road (vMat < 1.5), 1 building wall (vMat 2), 2 everything else.
struct WorldCell { CellBounds bounds, smallBounds; MeshRange terrain[4], props, small, propsBy[3], smallBy[3]; bool road = false; };
#endif
struct TrackDef {
    const char* name; const char* sub;
    std::vector<float> ctrl; std::vector<Gauss> hills;
    float baseH, noiseAmp, landR, cityThr; V3 sun, sunCol, skyTop, skyHor; float fogDen; int seed; float night;
    // Alternate routes, each { a, b, x1, z1, x2, z2, ... }. One leaves the loop at fraction a of its length and rejoins it
    // at fraction b (a < b, both inside one checkpoint stretch, so no gate is skipped), through the points between. With
    // no points between: one smooth curve that leaves and rejoins along the loop's own heading (no kink at either end).
    std::vector<std::vector<float>> branches;
    // 5.0 the other courses on the same island (race 2 and race 3): closed loops, x z pairs, each with its surface first:
    // { kind, x1, z1, x2, z2, ... }, kind 1 gravel, 2 a rally circuit with jumps. None given: World::genCourses lays
    // them out itself, across the island away from the main road (the same every build: from the track's seed)
    std::vector<std::vector<float>> courses;
    // An undersea tunnel: { a, b, depth, g0, g1 }. Between fractions a and b of the loop the road dives to `depth` (m,
    // below the sea) and comes back up; wherever it is below 0.8 m it runs in a tube, glass-roofed between g0 and g1.
    std::vector<float> tunnel;
    // Shortcuts that dive under the sea: { k, depth } each, k being the shortcut's place in branches. The shortcut's
    // road dips to depth like a tunnel on the loop, in a tube wherever it is below 0.8 m.
    std::vector<float> cutTun;
    // Custom tracks (made in the editor, loaded from .fcft files: see trackfile.h). deco: which built-in track's set of
    // hidden keys it has (-1: none). song: its tune (-1: the built-in one for its place in the list). wx: its usual weather.
    int deco = -1, song = -1, wx = 0; std::string nameS, subS, file;
    // islands: {x, z, radius} each. Empty: one island of radius landR round the middle. tunnel: five numbers for each
    // tunnel (a track can have several). wardens: how many walk the track (0 to 4).
    std::vector<float> islands; int wardens = 2; float waves = 1; int theme = 0;   // (2.9.9.17 theme: 0 as usual, 1 desert: sand, cacti, ruins, dust devils; 2.9.9.19 2 ice: snow, snowy pines, white roofs, polar bears)   // (2.9.9.16 waves: the swell's size on this track, 1 as usual)
    int lapMul = 1;   // an endurance track races this many times the laps picked
    // a custom track's own jumps and hidden keys (the editor's JUMPS and KEYS tools). jumps: five numbers each: where
    // along the lap (0-1), how far off the middle of the road (m), length, height, and 1 facing the way you drive or
    // -1 the other way. keyPts: three each: x, z, and height above the ground
    std::vector<float> jumps, keyPts;
    // 3.6.10.23 islets: four each: x, z, the radius of its flat top, 1 for a lighthouse on it. A small island off the
    // shore with a sandbar of shallow water (a hand deep: cars and people cross it) from the nearest land
    std::vector<float> islets;
    bool deleted = false;   // a custom track deleted on the track screen (its file is gone; it stays in the list, hidden, so no other track moves)
    bool fromServer = false;   // 3.6.9 sent by a server: kept built in the track cache (remix), loaded when the server names it
    bool space = false;     // the secret space track (spaceTrack()): a ring of slime round a planet, nothing under it but stars
    // 3.6.10.36 a water track (Marine Mayhem): the racing line is the sea's surface, everyone on a jetski (marine.h). The
    // line is dug WATER_DEPTH under the sea (a channel wherever it meets land); no road, kerbs, grid paint or gantries:
    // buoys mark it
    bool water = false;
    // 3.6.10.52 the sea's kinds (the editor's SEA tool; game.cpp LakeWaves): seas, four each: x, z, radius, kind (0 calm,
    // 1 swell, 2 slow rolls, 3 fast rolls, 4 mixed); seaDef the kind everywhere else (-1: a water race mixed, roaming
    // and other water the swell). jumpDepth, one a jump: on a water track a jump in the sea has its lip this far under
    // the calm water (m), so the rolls cover and bare it
    std::vector<float> seas, jumpDepth; int seaDef = -1;
    // 3.6.10.66 (the user: channels through land, and sandbars and things). chanW, one a road point (or none): on a water track
    // how wide the channel is there (half, m; 0 the usual 10.5, 8 to 40), blended along the course between the points.
    // shoals, seven each: x, z, length, angle (rad), half-width, depth (m under the calm sea, 0.1 to 3; a rock's peaks break
    // it), kind (0 sandbar, 1 reef, 2 rocks): a bar of the seabed raised to that depth, the swell dying and foaming over it
    std::vector<float> chanW, shoals;
};
static const float WATER_DEPTH = 2.6f;
static const float CHAN_HW = ROADW + 2.5f;   // (3.6.10.66 a water track's channel, half its width at full depth, where chanW says nothing)
static const char* const SHOAL_NAME[3] = { "SANDBAR", "REEF", "ROCKS" };
static const int MAXCUSTOM = 40, MAXT = NTRACKS + 1 + MAXCUSTOM;   // (+1: the space track, made with the built-in ones)   // (the list never grows past MAXT, so a TrackDef never moves once made)
static std::vector<TrackDef> TRACKS;

static void initTracks() {
    if (!TRACKS.empty()) return;
    TRACKS.reserve(MAXT);
    TrackDef a;
    a.name = "HILLTOP HEIGHTS"; a.sub = "FIGURE 8 - STEEP STREETS, ONE BRIDGE";
    a.branches = { { 0.7516f, 0.964f }, { 0.4582f, 0.6063f } };   // two shortcuts, shaped by World::branchCurve (found with --branchscan)
    a.ctrl = { -460,-240, -290,-325, -120,-120, 120,120, 300,315, 480,215, 540,-30, 460,-270, 290,-330, 120,-120, -120,120, -300,315, -480,215, -540,-30 };
    a.hills = { {300,318,16,45}, {-300,318,15,45}, {545,-40,7,40}, {290,-332,15,42}, {300,-10,34,95}, {-300,-10,20,90}, {-205,-218,16,38}, {205,218,14,38} };
    a.baseH = 10; a.noiseAmp = 3; a.landR = 562; a.cityThr = 0.40f; a.night = 0;
    a.sun = norm(V3(0.45f, 0.62f, 0.38f)); a.sunCol = V3(2.5f, 2.3f, 1.95f);
    a.skyTop = V3(0.07f, 0.22f, 0.62f); a.skyHor = V3(0.40f, 0.56f, 0.80f); a.fogDen = 0.0008f; a.seed = 3;
    TRACKS.push_back(a);
    TrackDef b;
    b.name = "BAYSIDE BREAKER"; b.sub = "SUNSET CAUSEWAY - FAST SWEEPERS";
    b.ctrl = { -510,-360, -210,-480, 135,-435, 270,-255, 255,60, 270,345, 90,495, -225,465, -480,330, -540,30, -375,-135 };
    b.hills = { {300,60,-28,150}, {630,60,-28,180}, {-210,-480,13,40}, {-225,468,14,45}, {-180,30,26,135}, {-517,180,9,38}, {-440,-250,10,38} };
    b.baseH = 6.5f; b.noiseAmp = 2.2f; b.landR = 577; b.cityThr = 0.50f; b.night = 0;
    b.sun = norm(V3(-0.72f, 0.24f, 0.45f)); b.sunCol = V3(3.0f, 1.55f, 0.72f);
    b.skyTop = V3(0.10f, 0.13f, 0.42f); b.skyHor = V3(0.95f, 0.50f, 0.28f); b.fogDen = 0.0010f; b.seed = 11;
    b.branches = {{0.8647f, 0.9622f, -461.7f, -60.4f, -439.6f, -96.5f, -427.6f, -137.0f, -426.7f, -179.3f, -436.8f, -220.4f},
            {0.1312f,
                    0.3499f}}; // the backstreet cut, inside the bend before the start: one steady 160 m-radius arc, tangent to the road where it leaves and rejoining it 6 degrees off, so it can be taken flat out (no kink). The gate at 7/8 is passed within reach on it
    TRACKS.push_back(b);
    TrackDef c;
    c.name = "SUMMIT SWITCHBACKS"; c.sub = "MISTY MOUNTAIN PASS - LONG CLIMB";
    c.branches = { { 0.7243f, 0.9535f }, { 0.4065f, 0.5501f } };   // two shortcuts, shaped by World::branchCurve (found with --branchscan)
    c.ctrl = { 0,-520, 300,-450, 525,-235, 520,100, 345,335, 60,410, -70,230, -40,40, -150,-120, -330,-100, -480,-230, -400,-420, -230,-540, -110,-470 };
    c.hills = { {0,0,75,190}, {528,-60,13,40}, {-450,-330,12,38}, {200,378,14,42}, {-330,330,18,110}, {150,-490,12,38} };
    c.baseH = 8; c.noiseAmp = 3.2f; c.landR = 590; c.cityThr = 0.62f; c.night = 0;
    c.sun = norm(V3(0.35f, 0.50f, -0.60f)); c.sunCol = V3(2.0f, 2.02f, 2.05f);
    c.skyTop = V3(0.20f, 0.30f, 0.44f); c.skyHor = V3(0.60f, 0.66f, 0.70f); c.fogDen = 0.0017f; c.seed = 23;
    TRACKS.push_back(c);
    TrackDef d;
    d.name = "MIDNIGHT MILE"; d.sub = "NIGHT CITY - DOUBLE FIGURE 8, TWO BRIDGES";
    d.branches = { { 0.2682f, 0.4322f }, { 0.755f, 0.8982f } };   // two shortcuts, shaped by World::branchCurve (found with --branchscan)
    d.ctrl = { -370,-250, -250,-100, -120,100, 0,225, 120,100, 250,-100, 370,-250, 520,-150, 535,130, 380,255, 250,100, 120,-100, 0,-225, -120,-100, -250,100, -380,255, -535,130, -520,-150 };
    d.hills = { {0,228,13,40}, {380,258,13,40}, {0,-228,12,38}, {-380,258,13,40} };
    d.baseH = 8; d.noiseAmp = 1.5f; d.landR = 600; d.cityThr = 0.30f; d.night = 1;
    d.sun = norm(V3(-0.40f, 0.70f, 0.30f)); d.sunCol = V3(0.42f, 0.52f, 0.85f);
    d.skyTop = V3(0.004f, 0.008f, 0.025f); d.skyHor = V3(0.045f, 0.055f, 0.11f); d.fogDen = 0.0011f; d.seed = 41;
    TRACKS.push_back(d);
    TrackDef e;
    e.name = "HARBOUR DEEP"; e.sub = "UNDER THE HARBOUR - GLASS TUNNEL OR THE CAUSEWAY";
    e.ctrl = { -450,-150, -380,-400, -180,-460, 180,-460, 380,-400, 460,-150, 440,180, 300,420, 0,470, -300,420, -440,180 };
    e.hills = { {0,-480,-62,150}, {350,230,22,95}, {-290,210,15,85}, {-470,-260,9,40}, {60,180,10,120} };
    e.tunnel = { 300.0f / 3166, 1000.0f / 3166, -19, 480.0f / 3166, 800.0f / 3166 };   // under the harbour mouth, glass over the deepest part
    e.branches = { { 130.0f / 3166, 1190.0f / 3166, -350, -280, -190, -255, 0, -250, 190, -255, 345, -270 }, { 0.7107f, 0.9507f } };   // the causeway across the inner harbour, 200 m inside the tunnel; and a cut through the west side
    e.baseH = 8; e.noiseAmp = 2.4f; e.landR = 600; e.cityThr = 0.42f; e.night = 0;
    e.sun = norm(V3(0.30f, 0.66f, 0.55f)); e.sunCol = V3(2.6f, 2.35f, 1.95f);
    e.skyTop = V3(0.06f, 0.25f, 0.60f); e.skyHor = V3(0.45f, 0.62f, 0.82f); e.fogDen = 0.0008f; e.seed = 57;
    e.deleted = true;   // 2.9.9.30 taken off the track screen (Dust Bowl races its roads now); kept in the list, hidden like Space Ring, so no other track moves and saves, events and keys stay put
    TRACKS.push_back(e);
    TrackDef f;
    f.name = "LAGOON LOOP"; f.sub = "TROPIC ISLAND - UNDER THE LAGOON";
    f.ctrl = { 20,430, -280,400, -470,260, -480,40, -420,-300, -150,-430, 80,-320, 180,-120, 300,120, 430,330, 300,480 };
    f.hills = { {270,90,-55,120}, {-250,-200,26,110}, {-380,330,12,60}, {40,-430,10,50}, {-80,140,14,90} };
    f.tunnel = { 1780.0f / 2926, 2480.0f / 2926, -19, 2010.0f / 2926, 2290.0f / 2926 };   // diagonally under the lagoon
    f.branches = { { 1700.0f / 2926, 2560.0f / 2926, 230, -215, 380, -120, 470, 40, 495, 200, 465, 345 }, { 0.3008f, 0.5605f } };   // the causeway round the lagoon's seaward side; and a cut across the north
    f.baseH = 7; f.noiseAmp = 2.0f; f.landR = 590; f.cityThr = 0.55f; f.night = 0;
    f.sun = norm(V3(-0.25f, 0.80f, 0.40f)); f.sunCol = V3(2.9f, 2.6f, 2.1f);
    f.skyTop = V3(0.02f, 0.30f, 0.62f); f.skyHor = V3(0.50f, 0.75f, 0.85f); f.fogDen = 0.0007f; f.seed = 71;
    TRACKS.push_back(f);
    TrackDef g;   // two islands; two undersea tunnels and a causeway between them; four Wardens
    g.name = "TWIN ISLES"; g.sub = "ENDURANCE - TWO ISLANDS, TWO TUNNELS";
    // (made by a script: each island's road is a rounded triangle; the two straights between them run under the channel.
    //  The SE island's points are mirrored through the middle for the NW one)
    g.ctrl = { 540,175, 560,320, 520,470, 400,560, 270,560, 180,470, 120,346, -35,191, -191,35, -346,-120, -540,-175, -560,-320, -520,-470, -400,-560, -270,-560, -180,-470, -120,-346, 35,-191, 191,-35, 346,120 };
    g.islands = { -330, -330, 320,  330, 330, 320 }; g.waves = 1.35f;   // (2.9.9.16 open sea all round: a bigger swell)
    g.hills = { {-400,-400,14,110}, {400,400,12,110} };
    g.tunnel = { 0.2494f, 0.4408f, -19, 0.2877f, 0.4025f,     // B: north-west under the channel
                 0.7494f, 0.9408f, -19, 0.7877f, 0.9025f };   // A: south-east under the channel, to the finish
    g.branches = { { 0.0232f, 0.1903f, 390, 385 },                                                        // across the SE island, over its hill
                   { 0.2285f, 0.5000f, 200, 320, 100, 100, 0, 0, -100, -100, -250, -200 },             // the causeway between the islands (the other way to tunnel B)
                   { 0.5232f, 0.6903f, -390, -385 } };                                                  // across the NW island, over its hill
    g.baseH = 8; g.noiseAmp = 2.2f; g.landR = 600; g.cityThr = 0.48f; g.night = 0; g.wardens = 4; g.lapMul = 2;
    g.sun = norm(V3(-0.35f, 0.55f, -0.45f)); g.sunCol = V3(2.7f, 2.2f, 1.7f);
    g.skyTop = V3(0.10f, 0.20f, 0.52f); g.skyHor = V3(0.62f, 0.58f, 0.62f); g.fogDen = 0.0007f; g.seed = 83;
    TRACKS.push_back(g);
    for (int i = 0; i < NTRACKS_KEYS; i++) TRACKS[i].deco = i;
}
// The space track: made the first time it is wanted, at the end of the list (after the custom tracks loaded so far;
// trackAdd always leaves room for it, so the list never grows past MAXT). Hidden like a deleted track: the golden UFO
// in free roam leads to it
static int spaceTrack() {
    for (int t = 0; t < (int)TRACKS.size(); t++) if (TRACKS[t].space) return t;
    TrackDef s; s.name = "SPACE RING"; s.sub = "THE SECRET TRACK - DON'T FALL OFF"; s.space = true; s.deleted = true;
        for (int k = 0; k < 18; k++) { float a = k * 6.2832f / 18, r = 430 + 22 * sinf(3 * a) + 12 * sinf(5 * a + 2); s.ctrl.push_back(cosf(a) * r); s.ctrl.push_back(sinf(a) * r); }
        s.baseH = -400; s.noiseAmp = 0; s.landR = 0; s.cityThr = 2; s.night = 1; s.seed = 77; s.wardens = 0; s.song = 5; s.wx = 0; s.deco = -1;
        s.sun = norm(V3(0.45f, 0.75f, 0.30f)); s.sunCol = V3(2.7f, 2.55f, 2.35f); s.skyTop = V3(0.035f, 0.04f, 0.09f); s.skyHor = V3(0.05f, 0.045f, 0.09f); s.fogDen = 0.00002f;
    TRACKS.push_back(s); return (int)TRACKS.size() - 1;
}

static float distSeg(float x, float z, float x0, float z0, float x1, float z1) {
    float dx = x1 - x0, dz = z1 - z0, l2 = dx * dx + dz * dz; float t = l2 > 0 ? clampf(((x - x0) * dx + (z - z0) * dz) / l2, 0, 1) : 0;
    float px = x0 + dx * t - x, pz = z0 + dz * t - z; return sqrtf(px * px + pz * pz);
}

// 3.1 a checksum of what a build made (the tests: the same world on any number of threads). Only when asked (--sim):
// it reads every byte of the world's meshes, which is time a player's load doesn't need
static bool buildSumOn = false;
static void (*worldBuildGuard)() = nullptr;   // (3.6.4 combat.h: before a build on the main thread, the background build is finished with first)
static std::atomic<unsigned> worldBuilds{ 0 };   // (3.6.4 every build of either world object gets its own gen: caches keyed on W.gen stay right after a swap)
static void sumIn(unsigned& k, const void* p, size_t n) {   // FNV-1a over 32-bit words (and the bytes left over)
    const unsigned char* b = (const unsigned char*)p; size_t w = n / 4;
    for (size_t q = 0; q < w; q++) { uint32_t x; memcpy(&x, b + q * 4, 4); k = (k ^ x) * 16777619u; }
    for (size_t q = w * 4; q < n; q++) k = (k ^ b[q]) * 16777619u;
}
struct World {
    std::vector<float> neon;   // 3.7 the neon signs and bands as lights for ray tracing (rt.h): x, y, z, r, g, b each
    std::vector<float> zones;   // 4.0 the rooms indoors (shop rooms): 11 floats each, BOut::zones
    std::vector<float> idoors, iswitches, iprops;   // 4.0 the interiors' doors, switches and stock (BOut's): interior.h works them, physobj.h places the stock
    std::vector<float> lampY;   // 3.6 the street lamps: the ground's height under lamp (i, j) of the 49 x 49 grid, NaN where there is none
    int id = -1, gen = 0; const TrackDef* def = nullptr;   // gen: counts builds (the editor rebuilds the same track: anything cached per track goes by this)
    std::vector<float> h, hr, rd; std::vector<TS> ts; int n = 0;
    std::vector<float> chanHW;   // 3.6.10.66 a water track: the channel's half-width at each road sample
    // 5.0 the other courses have their own grids, apart from rd/rdi: the town, the rows of buildings, the lanes and the
    // paving are all laid out from how far the MAIN road is, and must not be redrawn round a gravel track that only
    // crosses them. crd: how far the nearest course; crdi: its sample ((100 + course) * 1000000 + index, -1 none)
    std::vector<float> crd; std::vector<int> crdi;
    float CRD(float x, float z) const { return crd.empty() ? 999.0f : sampleGrid(crd, x, z); }
    float routeD(float x, float z) const { return curCourse > 0 ? CRD(x, z) : RD(x, z); }   // (5.0.2 how far from the route being raced: the course's own, on a gravel or rally course)
    std::vector<int> rdi;   // 2.9.9.3 each ground node's nearest road sample (route * 1000000 + index; route 0 the loop, b + 1 branch b; -1 none)
    // Custom tracks: metres from each point of the ground to the nearest water (up to 30), so the ground types agree
    // with the land as it was shaped: a beach of sand along every shore and lagoon, however high the bank, with no
    // paving, buildings or grass tufts on it. Empty on the built-in tracks (their sand goes by height alone)
    std::vector<float> shoreD; static constexpr float BEACH = 13;
    int beachLand() const { int n = 0; for (size_t i = 0; i < shoreD.size(); i++) if (shoreD[i] > 0 && shoreD[i] < BEACH) n++; return n; }   // cells of beach (custom tracks only)
    bool beach(float x, float z) const { return !shoreD.empty() && sampleGrid(shoreD, x, z) < BEACH; }
    void buildShore() {
        shoreD.clear(); if (id < NTRACKS || flat) return;
        shoreD.assign(GN * GN, 30.0f); std::vector<int> q;
        for (int i = 0; i < GN * GN; i++) if (h[i] < 0.25f) { shoreD[i] = 0; q.push_back(i); }
        for (size_t k = 0; k < q.size(); k++) {   // spread outwards, straight and diagonal steps
            int c = q[k], x = c % GN, y = c / GN;
            for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) { int nx = x + dx, ny = y + dy; if ((!dx && !dy) || nx < 0 || ny < 0 || nx >= GN || ny >= GN) continue;
                float d = shoreD[c] + CELL * (dx && dy ? 1.4142f : 1.0f); int n2 = ny * GN + nx; if (d < shoreD[n2] - 0.01f && d < 30) { shoreD[n2] = d; q.push_back(n2); } }
        }
    }
    struct Branch {
        std::vector<TS> ts; int a = -1, b = -1, def = -1;   // def: its place in the track's list of shortcuts
        float len = 0, scale = 1;
        float S(float u) const { return a + clampf(u, 0, len) * scale; }   // the matching point of the loop
        void at(float u, float lat, V3& p, float& yaw) const {
            int m = (int)ts.size(); float fu = clampf(u, 0, (float)(m - 1) - 0.001f); int i = (int)fu; float t = fu - i; const TS& p0 = ts[i], & p1 = ts[i + 1];
            float tx = lerpf(p0.tx, p1.tx, t), tz = lerpf(p0.tz, p1.tz, t);
            p = V3(lerpf(p0.x, p1.x, t) + tz * lat, lerpf(p0.y, p1.y, t), lerpf(p0.z, p1.z, t) - tx * lat); yaw = atan2f(tx, tz);
        }
        int nearest(float x, float z, float& d2) const {
            int r = -1; d2 = 1e18f; for (int i = 0; i < (int)ts.size(); i++) { float dx = ts[i].x - x, dz = ts[i].z - z, d = dx * dx + dz * dz; if (d < d2) { d2 = d; r = i; } }
            return r;
        }
    };
    // the alternate routes: centre lines at 1 m, where each leaves and rejoins the loop (main sample indices a < b), its
    // length. A car on one counts as being on the loop at the matching point: a + u * scale.
    std::vector<Branch> brs;
    bool hasBranch() const { return !brs.empty(); }
    // the undersea tunnel: the stretch of loop samples that run in the tube (tunA..tunB), its glass-roofed part, the
    // ground cells inside it (dry: the sea is not there), and the glass itself (triangles in the particle layout, 11 floats
    // a vertex: position, metres along and up the glass, colour, depth below the sea, 0) for the glass program
    // A track can have several: tuns lists them all, and tunA..glassB are the one in use (useTun: the first, except
    // while each is built in turn, and the one nearest the camera when the fish are drawn)
    int tunA = -1, tunB = -1, glassA = -1, glassB = -1; std::vector<uint8_t> dryMask; std::vector<float> glassV;
    // br: -1 for a tunnel on the loop (a..gb are loop samples), else brs[br], a shortcut in a tunnel (its own samples)
    struct Tun { int a, b, ga, gb; int br = -1; }; std::vector<Tun> tuns; int tunBr = -1;
    bool hasTunnel() const { return !tuns.empty(); }
    void useTun(int k) { if (k < 0 || k >= (int)tuns.size()) { tunA = tunB = glassA = glassB = -1; tunBr = -1; return; } tunA = tuns[k].a; tunB = tuns[k].b; glassA = tuns[k].ga; glassB = tuns[k].gb; tunBr = tuns[k].br; }
    const std::vector<TS>& tunPath(const Tun& t) const { return t.br < 0 ? ts : brs[t.br].ts; }
    const std::vector<TS>& curTun() const { return tunBr < 0 ? ts : brs[tunBr].ts; }   // the samples of the tunnel in use
    void tunAt(float s, float lat, V3& p, float& yaw) const { if (tunBr < 0) at(s, lat, p, yaw); else brs[tunBr].at(s, lat, p, yaw); }
    bool inTun(int i, int margin = 0) const { for (const Tun& t : tuns) if (t.br < 0 && i >= t.a - margin && i <= t.b + margin) return true; return false; }   // (loop sample i)
    // 5.0 THE COURSES: every track has its main road (course 0) and up to two more loops on the same island (crs): race 2
    // on gravel, race 3 a rally circuit with jumps. All are built into the world at once (stamped into the ground, kept
    // clear of buildings and trees, drawn), so the island is the same whichever is raced. setCourse(c) makes course c
    // "the loop": its samples are swapped into ts, so everything that follows the loop (the cars, the AI, the
    // checkpoints, the map, the progress) follows it. The main road's shortcuts and tunnels are put away meanwhile.
    struct Course { std::vector<TS> ts; int kind = 1; int startGate = -1; };
    std::vector<Course> crs; int curCourse = 0; std::vector<Branch> brsHeld; std::vector<Tun> tunsHeld;
    int courses() const { return 1 + (int)crs.size(); }
    int courseKind(int c) const { return c <= 0 || c > (int)crs.size() ? 0 : crs[c - 1].kind; }   // 0 the road, 1 gravel, 2 rally
    void setCourse(int c) {
        if (c < 0 || c > (int)crs.size()) c = 0; if (c == curCourse) return;
        if (curCourse > 0) { std::swap(ts, crs[curCourse - 1].ts); brs.swap(brsHeld); brsHeld.clear(); tuns.swap(tunsHeld); tunsHeld.clear(); }
        curCourse = 0; n = (int)ts.size();
        if (c > 0) { std::swap(ts, crs[c - 1].ts); brsHeld.swap(brs); brs.clear(); tunsHeld.swap(tuns); tuns.clear(); curCourse = c; n = (int)ts.size(); }
        useTun(tuns.empty() ? -1 : 0);
    }
    // the samples a road code (rdi) means: 0 the main road, 1..: a shortcut, 100..: a course (wherever each is kept now)
    const std::vector<TS>* routeTs(int route, bool& loop) const {
        loop = true;
        if (route == 0) return curCourse > 0 ? &crs[curCourse - 1].ts : &ts;
        if (route >= 100) { int k = route - 100; if (k >= (int)crs.size()) return nullptr; return k + 1 == curCourse ? &ts : &crs[k].ts; }
        loop = false; const std::vector<Branch>& B = curCourse > 0 ? brsHeld : brs; return route - 1 < (int)B.size() ? &B[route - 1].ts : nullptr;
    }
    // the tunnel sample a point is in (the nearest sample of the loop, or of a shortcut in a tunnel, if that one is in a tube), else null
    const TS* tubeAt(V3 c) const {
        int i = nearest(c.x, c.z, c.y); const TS* best = &ts[i]; float bd = (ts[i].x - c.x) * (ts[i].x - c.x) + (ts[i].z - c.z) * (ts[i].z - c.z);
        for (const Tun& t : tuns) if (t.br >= 0) for (const TS& s : brs[t.br].ts) { float d = (s.x - c.x) * (s.x - c.x) + (s.z - c.z) * (s.z - c.z); if (d < bd && fabsf(s.y - c.y) < 12) { bd = d; best = &s; } }
        return best->tun ? best : nullptr;
    }
    bool dry(float x, float z) const { if (dryMask.empty()) return false; int i = (int)clampf(roundf((x + HALF) / CELL), 0, GN - 1), j = (int)clampf(roundf((z + HALF) / CELL), 0, GN - 1); return dryMask[j * GN + i] != 0; }
    // the ground's height for "is this the sea?": inside the tunnel it is dry whatever the height
    float HW(float x, float z) const { return dry(x, z) ? 50.0f : H(x, z); }
    // where a car at (x, y, z) is along the loop, in main samples (fractional): on an alternate route, the matching point
    // (onBranch: the sample along it, or -1; whichBranch: which route)
    float loopPos(float x, float z, float y, int* onBranch = nullptr, int* whichBranch = nullptr) const {
        int i = nearest(x, z, y); if (onBranch) *onBranch = -1; if (whichBranch) *whichBranch = -1; if (!hasBranch()) return (float)i;
        float dx = ts[i].x - x, dz = ts[i].z - z, best = std::min(dx * dx + dz * dz, (ROADW + 12) * (ROADW + 12)); int bj = -1, bk = -1;
        for (int k = 0; k < (int)brs.size(); k++) { float db; int j = brs[k].nearest(x, z, db); if (j >= 0 && db < best) { best = db; bj = j; bk = k; } }
        if (bk < 0) return (float)i;
        if (onBranch) *onBranch = bj; if (whichBranch) *whichBranch = bk; return brs[bk].S((float)bj);
    }
    struct Disc { float x, z, r, y0, top; }; std::vector<Disc> discs;   // round solids the game sets each frame (World::collide; foot.h solidAt)
    // 3.9.8 the triangle collider (the user: "I want the player to traverse the world properly and jump up on rocks"): solid
    // things that aren't boxes, as their own triangles (the rocks; more as they come), in a grid of 8 m cells made when
    // first asked. On foot they are floor to stand, land and mantle on (ctFloor) and walls to be pushed from (ctPush)
    struct CTri { V3 a, b, c, n; float y0 = -1e9f, y1 = 1e9f; };   // (y0..y1 its height: 3.9.12 a quick no, with half a million of them)
    std::vector<CTri> ctris; std::unordered_map<int, std::vector<int>> ctGrid; size_t ctBuilt = (size_t)-1; mutable std::vector<unsigned> ctStamp; mutable unsigned ctNow = 0;
    // 3.9.10 moving solids (a Quake 2 level's doors, buttons and lifts): each its own triangles where it was built, carried
    // by off, inside lo..hi there
    struct CDyn { std::vector<CTri> tris; V3 off, lo, hi; bool fixed = false; };   // (fixed: 6.2 it only goes up and down: a tower's doors and lifts, a thousand of them, found by where they are)
    std::vector<CDyn> ctDyn; std::vector<int> dynLoose; std::vector<int> dynCell[48 * 48]; size_t dynBuilt = (size_t)-1; bool dynSome = false;
    // 6.4 (the user: "The Doors open, but you can't walk in") nothing emptied this when a world was built or read again in the same
    // place: the last town's doors and lift gates stood in the new one, shut for good and unseen
    void clearDyn() { if (getenv("FCF_KEEPDYN")) return;   /* (tests: as it was) */ ctDyn.clear(); dynBuilt = (size_t)-1; }
    static int dynKey(float v) { return std::max(0, std::min(47, (int)floorf((v + HALF) / 32.0f))); }
    void dynGrid() { dynLoose.clear(); if (dynSome) for (auto& c : dynCell) c.clear(); dynSome = false; dynBuilt = ctDyn.size();
        for (int i = 0; i < (int)ctDyn.size(); i++) { const CDyn& D = ctDyn[i]; if (!D.fixed) { dynLoose.push_back(i); continue; } dynSome = true; for (int x = dynKey(D.lo.x - 1); x <= dynKey(D.hi.x + 1); x++) for (int z = dynKey(D.lo.z - 1); z <= dynKey(D.hi.z + 1); z++) dynCell[x * 48 + z].push_back(i); } }
    template <class Fn> void dynNear(float x0, float z0, float x1, float z1, Fn fn) { if (dynBuilt != ctDyn.size()) dynGrid(); for (int i : dynLoose) fn(ctDyn[i]); if (dynSome) for (int x = dynKey(x0); x <= dynKey(x1); x++) for (int z = dynKey(z0); z <= dynKey(z1); z++) for (int i : dynCell[x * 48 + z]) fn(ctDyn[i]); }
    static constexpr float CT_CELL = 8.0f; float ctRock[4] = {};   // (tests: a rock to jump onto, alone: its middle x z, its top, the ground round it)
    static int ctKey(int i, int j) { return i * 8192 + j; }
    void addColBox(float cx, float cz, float hx, float hz, float y0, float y1) {   // (an upright box's sides and top)
        V3 p[4] = { V3(cx - hx, 0, cz - hz), V3(cx + hx, 0, cz - hz), V3(cx + hx, 0, cz + hz), V3(cx - hx, 0, cz + hz) };
        for (int k = 0; k < 4; k++) { V3 a = p[k], b = p[(k + 1) & 3]; addColTri(V3(a.x, y0, a.z), V3(b.x, y0, b.z), V3(b.x, y1, b.z)); addColTri(V3(a.x, y0, a.z), V3(b.x, y1, b.z), V3(a.x, y1, a.z)); }
        addColTri(V3(p[0].x, y1, p[0].z), V3(p[2].x, y1, p[2].z), V3(p[1].x, y1, p[1].z)); addColTri(V3(p[0].x, y1, p[0].z), V3(p[3].x, y1, p[3].z), V3(p[2].x, y1, p[2].z)); }
    void addColTri(V3 a, V3 b, V3 c) { V3 n = ::cross(b - a, c - a); float l = len(n); if (l < 1e-6f) return; ctris.push_back({ a, b, c, n * (1 / l), std::min(a.y, std::min(b.y, c.y)), std::max(a.y, std::max(b.y, c.y)) }); }
    void ctBuild() {
        ctGrid.clear(); ctBuilt = ctris.size(); ctStamp.assign(ctris.size(), 0);
        for (int t = 0; t < (int)ctris.size(); t++) { const CTri& q = ctris[t];
            float x0 = std::min(q.a.x, std::min(q.b.x, q.c.x)), x1 = std::max(q.a.x, std::max(q.b.x, q.c.x)), z0 = std::min(q.a.z, std::min(q.b.z, q.c.z)), z1 = std::max(q.a.z, std::max(q.b.z, q.c.z));
            for (int i = (int)floorf((x0 + HALF) / CT_CELL); i <= (int)floorf((x1 + HALF) / CT_CELL); i++) for (int j = (int)floorf((z0 + HALF) / CT_CELL); j <= (int)floorf((z1 + HALF) / CT_CELL); j++) ctGrid[ctKey(i, j)].push_back(t); }
    }
    template <class Fn> void ctNear(float x0, float z0, float x1, float z1, Fn fn) {   // each triangle whose cells meet the box, once
        if (ctris.empty()) return; if (ctBuilt != ctris.size()) ctBuild(); ctNow++;
        for (int i = (int)floorf((x0 + HALF) / CT_CELL); i <= (int)floorf((x1 + HALF) / CT_CELL); i++) for (int j = (int)floorf((z0 + HALF) / CT_CELL); j <= (int)floorf((z1 + HALF) / CT_CELL); j++) {
            auto it = ctGrid.find(ctKey(i, j)); if (it == ctGrid.end()) continue;
            for (int t : it->second) { if (ctStamp[t] == ctNow) continue; ctStamp[t] = ctNow; fn(ctris[t]); } }
    }
    // the highest floor (a face you can stand on: less steep than about 45 degrees) under x z for someone at curY: as
    // ground() takes a box's top, one no more than 0.9 m above them. -1e9: none
    float ctFloor(float x, float z, float curY) {
        float best = -1e9f;
        ctNear(x, z, x, z, [&](const CTri& q) { if (fabsf(q.n.y) < 0.7f || q.y0 > curY + 0.9f || q.y1 < best) return;
            float d = (q.b.x - q.a.x) * (q.c.z - q.a.z) - (q.c.x - q.a.x) * (q.b.z - q.a.z); if (fabsf(d) < 1e-9f) return;
            float u = ((x - q.a.x) * (q.c.z - q.a.z) - (q.c.x - q.a.x) * (z - q.a.z)) / d, v = ((q.b.x - q.a.x) * (z - q.a.z) - (x - q.a.x) * (q.b.z - q.a.z)) / d;
            if (u < 0 || v < 0 || u + v > 1) return; float y = q.a.y + (q.b.y - q.a.y) * u + (q.c.y - q.a.y) * v;
            if (curY >= y - 0.9f && y > best) best = y; });
        dynNear(x, z, x, z, [&](const CDyn& D) { float lx = x - D.off.x, lz = z - D.off.z; if (lx < D.lo.x || lx > D.hi.x || lz < D.lo.z || lz > D.hi.z) return;
            for (const CTri& q : D.tris) { if (fabsf(q.n.y) < 0.7f) continue;
                float d = (q.b.x - q.a.x) * (q.c.z - q.a.z) - (q.c.x - q.a.x) * (q.b.z - q.a.z); if (fabsf(d) < 1e-9f) continue;
                float u = ((lx - q.a.x) * (q.c.z - q.a.z) - (q.c.x - q.a.x) * (lz - q.a.z)) / d, v = ((q.b.x - q.a.x) * (lz - q.a.z) - (lx - q.a.x) * (q.b.z - q.a.z)) / d;
                if (u < 0 || v < 0 || u + v > 1) continue; float y = q.a.y + (q.b.y - q.a.y) * u + (q.c.y - q.a.y) * v + D.off.y;
                if (curY >= y - 0.9f && y > best) best = y; } });
        return best;
    }
    // 3.9.9 how far along a ray (d unit) to the first triangle, maxT if none (the camera in a Quake 2 level's corridors)
    float ctRay(V3 o, V3 d, float maxT) {
        V3 e = o + d * maxT; float best = maxT;
        ctNear(std::min(o.x, e.x), std::min(o.z, e.z), std::max(o.x, e.x), std::max(o.z, e.z), [&](const CTri& q) {
            V3 e1 = q.b - q.a, e2 = q.c - q.a, h = ::cross(d, e2); float a = dot(e1, h); if (fabsf(a) < 1e-8f) return; float f = 1 / a; V3 s = o - q.a;
            float u = f * dot(s, h); if (u < 0 || u > 1) return; V3 qq = ::cross(s, e1); float v = f * dot(d, qq); if (v < 0 || u + v > 1) return;
            float t = f * dot(e2, qq); if (t > 0 && t < best) best = t; });
        dynNear(std::min(o.x, e.x), std::min(o.z, e.z), std::max(o.x, e.x), std::max(o.z, e.z), [&](const CDyn& D) { if (D.fixed && (D.off.y < -500 || std::max(o.y, e.y) < D.lo.y + D.off.y || std::min(o.y, e.y) > D.hi.y + D.off.y)) return; for (const CTri& q0 : D.tris) { CTri q = q0; q.a = q.a + D.off; q.b = q.b + D.off; q.c = q.c + D.off;
            V3 e1 = q.b - q.a, e2 = q.c - q.a, h = ::cross(d, e2); float a = dot(e1, h); if (fabsf(a) < 1e-8f) continue; float f = 1 / a; V3 s = o - q.a;
            float u = f * dot(s, h); if (u < 0 || u > 1) continue; V3 qq = ::cross(s, e1); float v = f * dot(d, qq); if (v < 0 || u + v > 1) continue;
            float t = f * dot(e2, qq); if (t > 0 && t < best) best = t; } });
        return best;
    }
    static V3 ctClosest(const CTri& t, V3 p) {   // the point of a triangle nearest p (Ericson)
        V3 ab = t.b - t.a, ac = t.c - t.a, ap = p - t.a; float d1 = dot(ab, ap), d2 = dot(ac, ap); if (d1 <= 0 && d2 <= 0) return t.a;
        V3 bp = p - t.b; float d3 = dot(ab, bp), d4 = dot(ac, bp); if (d3 >= 0 && d4 <= d3) return t.b;
        float vc = d1 * d4 - d3 * d2; if (vc <= 0 && d1 >= 0 && d3 <= 0) return t.a + ab * (d1 / (d1 - d3));
        V3 cp = p - t.c; float d5 = dot(ab, cp), d6 = dot(ac, cp); if (d6 >= 0 && d5 <= d6) return t.c;
        float vb = d5 * d2 - d1 * d6; if (vb <= 0 && d2 >= 0 && d6 <= 0) return t.a + ac * (d2 / (d2 - d6));
        float va = d3 * d6 - d5 * d4; if (va <= 0 && (d4 - d3) >= 0 && (d5 - d6) >= 0) return t.b + (t.c - t.b) * ((d4 - d3) / ((d4 - d3) + (d5 - d6)));
        float den = 1 / (va + vb + vc); return t.a + ab * (vb * den) + ac * (vc * den);
    }
    // push someone standing at feet p out of the triangles' sides: spheres of radius r at the knee, the waist and the chest.
    // What touches lower than a step (0.6 m: Quake 2's own, 18 units) is left to the ground, which takes you up it. Sideways
    // only; vel loses what ran into it. true on contact
    bool ctPush(V3& p, float r, V3& vel, float tall = 1.0f) {
        bool hit = false; const float ys[3] = { 0.55f, 1.0f * tall, 1.45f * tall };
        for (int it = 0; it < 2; it++) {
            auto one = [&](const CTri& q, V3 sh) {
                for (float yo : ys) { V3 c = p + V3(0, yo, 0) - sh, k = ctClosest(q, c); c = c + sh; k = k + sh; if (k.y < p.y + 0.6f) continue; V3 d = c - k; d.y = 0; float L = len(d);
                    if ((c - k).x * (c - k).x + (c - k).y * (c - k).y + (c - k).z * (c - k).z >= r * r) continue;
                    V3 nh = L > 1e-4f ? d * (1 / L) : V3(q.n.x, 0, q.n.z); float ln = len(nh); if (ln < 1e-4f) continue; nh = nh * (1 / ln);
                    float pen = r - L; if (pen <= 0) continue; p.x += nh.x * pen; p.z += nh.z * pen;
                    float vn = vel.x * nh.x + vel.z * nh.z; if (vn < 0) { vel.x -= nh.x * vn; vel.z -= nh.z * vn; } hit = true; } };
            ctNear(p.x - r, p.z - r, p.x + r, p.z + r, [&](const CTri& q) { if (q.y1 < p.y + 0.6f || q.y0 > p.y + 1.45f * tall + r) return; one(q, V3()); });
            dynNear(p.x - r, p.z - r, p.x + r, p.z + r, [&](const CDyn& D) { V3 l = p - D.off; if (l.x < D.lo.x - r || l.x > D.hi.x + r || l.z < D.lo.z - r || l.z > D.hi.z + r || l.y + 2 < D.lo.y || l.y > D.hi.y) return;
                for (const CTri& q : D.tris) one(q, D.off); }); }
        return hit;
    }
    enum { MK_CONCRETE, MK_BRICK, MK_GLASS, MK_STONE, MK_TIMBER, MK_IRON, MK_EARTH, MK_N };   // 7.0.3 what a building is made of: how it comes down (collapse.h MADE)
    struct Lot { float x, z, hx, hz, gy, top; V3 col; float ang = 0; int made = 0, front = -1, ct = 0; float px = 0, pz = 0, phx = 0, phz = 0, ht = 0, uOff = 0; V3 pcol; };   // (made: MK_. front to pcol, 7.0.3: what it was built from, cityBuilding's own numbers, to build it once more as it falls)
    // (3.6.10.71 ang: turned with its building, MB::box's sense)   // a town building, for bringing it down (collapse.h): its lot, ground, roof, colour
    std::vector<Lot> lots;
    std::vector<Ladder> ladders; int skyWalks = 0; float skyWalk0[3] = {};   // (3.9.4 ladders up buildings, boardwalks between their roofs)
    std::vector<Box> boxes; std::vector<Ramp> ramps; std::vector<V3> keys; std::vector<Recipe> recipes; std::vector<Excl> excl; std::vector<int> cross;   // cross: middle sample of each bridge
    std::vector<float> keyStreet;   // x0, z0, x1, z1 of the backstreet that leads to the warehouse (empty if it stands by the road)
    std::vector<int> grid[GCN * GCN];
    Mesh terrain, props, water; gfx::Tex htex = 0; MB mb, smallMb; Rng rng; bool smallMode = false, propsMade = false;
    // 3.6.4 a world built off the main thread (the track select's background build) can't talk to the graphics chip:
    // with deferGPU set, its uploads wait here and finishGPU() does them on the main thread, before it is swapped in
    // 3.6.4 a preview (the track select): everything that decides what goes where is worked out for the whole map, so the
    // window round the start comes out exactly as in the full build, but meshes are made only inside the window (pvR
    // metres round the start line). stopFlag: the build gives up at its next step when set (the player moved on)
    bool preview = false; float pvX = 0, pvZ = 0, pvR = 320; const std::atomic<bool>* stopFlag = nullptr;
    bool stopNow() const { return stopFlag && stopFlag->load(); }
    bool inWin(float x, float z, float margin = 0) const { if (!preview) return true; float dx = x - pvX, dz = z - pvZ, r = pvR + margin; return dx * dx + dz * dz < r * r; }
    bool deferGPU = false; struct PendingUp { Mesh* m; gfx::MeshPrep prep; const char* label; int n; }; std::vector<PendingUp> pendingUp; size_t pendingAt = 0; bool pendingH = false; int pendingHRow = 0;
    void upMesh(Mesh& m, const MB& b, const char* label = nullptr) {   // (3.6.4 off the main thread: the mesh is prepared (on the 360: cut into chunks) here, committed in finishGPU)
#ifdef FCF_XENOS_CULL
        if (!deferGPU && &m == &terrain && g_rtUpload && terrainLod0.count > 0 && terrainLod0.first + terrainLod0.count <= (int)b.idx.size()) {   // (5.1.6 the ray tracer: the finest ground only, as in finishGPUStep)
            auto up = g_rtUpload; g_rtUpload = nullptr; m.upload(b, label); g_rtUpload = up; if (!g_noGL) up(m.rtNew(), b.v.data(), (int)b.v.size(), b.idx.data() + terrainLod0.first, terrainLod0.count); return; }
#endif
        if (!deferGPU) { m.upload(b, label); return; }
        m.n = (int)b.idx.size(); pendingUp.push_back({ &m, gfx::MeshPrep(), label, m.n });
        if (!g_noGL) gfx::meshPrepare(pendingUp.back().prep, b.v.data(), (int)b.v.size(), b.idx.data(), m.n);
    }
    // 3.6.6 the uploads a few milliseconds a frame (budget > 0), so a handover never stops the game for long: true when
    // all are in. budget <= 0: all of them now (the race needs the world this frame)
    bool finishGPUStep(double budget) {
        uint64_t end = prof::now() + (uint64_t)(std::max(0.0, budget) * prof::freq());
        while (pendingAt < pendingUp.size()) {
            PendingUp& p = pendingUp[pendingAt];
            p.m->n = p.n;
            if (!g_noGL) {
#ifdef FCF_XENOS_CULL
                if (g_rtUpload && p.m == &terrain && p.prep.ni == p.n && terrainLod0.count > 0 && terrainLod0.first + terrainLod0.count <= p.prep.ni)   // 5.1.6 (the user: "the ray tracing shadows dont even look like the shape of the buildings"): the cell build's ground buffer holds every LOD stacked; the ray tracer gets the finest only, as the shadow map does, or the coarser copies of the hills stood above the ground and cast blobs
                    g_rtUpload(p.m->rtNew(), (const Vtx*)p.prep.v.data(), p.prep.nv, p.prep.i.data() + terrainLod0.first, terrainLod0.count);
                else
#endif
                if (g_rtUpload && p.prep.ni == p.n && !p.prep.i.empty()) g_rtUpload(p.m->rtNew(), (const Vtx*)p.prep.v.data(), p.prep.nv, p.prep.i.data(), p.prep.ni);   // (3.6.10.73 rt.h: before the commit empties prep)
                if (!gfx::meshCommitSome(p.m->buf, p.prep, budget > 0 ? 2 : 1 << 30)) { if (budget > 0 && prof::now() >= end) return false; continue; }
            }
            pendingAt++;
            if (budget > 0 && prof::now() >= end && pendingAt < pendingUp.size()) return false;
        }
        if (pendingH && !g_noGL) {   // (3.6.10.6 the heights' texture a few rows at a time under the same budget)
            if (budget <= 0 && pendingHRow == 0) gfx::tex2D(htex, gfx::R16F, GN, GN, h.data(), gfx::Sampler());
            else while (!gfx::tex2DSome(htex, gfx::R16F, GN, GN, h.data(), gfx::Sampler(), pendingHRow, budget > 0 ? 12 : GN)) if (budget > 0 && prof::now() >= end) return false;
        }
        pendingUp.clear(); pendingUp.shrink_to_fit(); pendingAt = 0;
        pendingH = false; pendingHRow = 0; deferGPU = false;
        return true;
    }
    void finishGPU() { finishGPUStep(0); }
    // 3.6.10.6 what a build that will never be drawn holds, given back: the meshes waiting to be uploaded, the build's scratch
    void dropBuild() { std::vector<PendingUp>().swap(pendingUp); pendingAt = 0; pendingH = false; pendingHRow = 0; mb = MB(); smallMb = MB(); }
#ifdef FCF_XENOS_CULL
    Mesh smallProps; WorldCell worldCells[NCELL]; MeshRange terrainLod0;   // terrainLod0: all the finest ground, one block
#endif
    bool flat = false;   // test mode: an endless level tarmac plane (no walls, no water)
    // the space track: no ground but a strip each side of the road; a car below spaceFall has fallen off. slime: the
    // see-through road (drawn after everything solid; on the Xbox 360 it is solid and in the props instead)
    bool space = false, hasSlime = false; float spaceFall = 0; Mesh slime;
    bool hasPlanet = false; Mesh planetM;   // (the Xbox 360's lean build: the planet on its own, for its own program; on the PC it is in the props)
    // the golden UFO (free roam on the ordinary tracks): parked over a clearing off the road, its beam up into the sky
    bool hasUfo = false; V3 ufoAt;

    float baseHeight(float x, float z) const { return islandH(*def, x, z); }
    static float islandH(const TrackDef& d, float x, float z) {
        float hh = d.baseH + (fbm(x * 0.006f + d.seed * 13.7f, z * 0.006f, 4) - 0.47f) * 2 * d.noiseAmp;
        for (auto& g : d.hills) hh += g.a * expf(-((x - g.x) * (x - g.x) + (z - g.z) * (z - g.z)) / (2 * g.s * g.s));
        float wob = (fbm(x * 0.012f + 5, z * 0.012f + 9, 3) - 0.5f) * 60;
        if (d.islands.size() >= 3) {   // several islands: how far past the nearest one's shore
            float e = 1e9f; for (size_t k = 0; k + 2 < d.islands.size(); k += 3) e = std::min(e, sqrtf((x - d.islands[k]) * (x - d.islands[k]) + (z - d.islands[k + 1]) * (z - d.islands[k + 1])) - d.islands[k + 2]);
            hh -= smooth(0, 110, e + wob) * 45; return hh;
        }
        float r = sqrtf(x * x + z * z) + wob;
        hh -= smooth(d.landR, d.landR + 110, r) * 45; return hh;
    }
    float sampleGrid(const std::vector<float>& a, float x, float z) const {
        float fx = clampf((x + HALF) / CELL, 0, GN - 1.001f), fz = clampf((z + HALF) / CELL, 0, GN - 1.001f);
        int i = (int)fx, j = (int)fz; fx -= i; fz -= j;
        return lerpf(lerpf(a[j * GN + i], a[j * GN + i + 1], fx), lerpf(a[(j + 1) * GN + i], a[(j + 1) * GN + i + 1], fx), fz);
    }
    // Height of the ground exactly as it is drawn: each grid square is two triangles split along the same diagonal as the
    // terrain mesh. (Blending the four corners smoothly instead left cars hovering or sinking by up to half a metre on rough ground.)
    float sampleTri(const std::vector<float>& a, float x, float z) const {
        float fx = clampf((x + HALF) / CELL, 0, GN - 1.001f), fz = clampf((z + HALF) / CELL, 0, GN - 1.001f);
        int i = (int)fx, j = (int)fz; fx -= i; fz -= j; float h00 = a[j * GN + i], h10 = a[j * GN + i + 1], h01 = a[(j + 1) * GN + i], h11 = a[(j + 1) * GN + i + 1];
        return fx + fz <= 1 ? h00 + fx * (h10 - h00) + fz * (h01 - h00) : h11 + (1 - fx) * (h01 - h11) + (1 - fz) * (h10 - h11);
    }
    float H(float x, float z) const { return flat ? 5.0f : sampleTri(h, x, z); }
    bool desert() const { return def && def->theme == 1; }
    bool icy() const { return def && def->theme == 2; }
    struct TreeSpot { float x, y, z, s, wide, yaw, tint; int32_t kind, var; float close = 1; };   // (close: 6.6 how far off its finer shapes are drawn, of the usual. A forest's trees hide one another)
    std::vector<TreeSpot> treeList;   // 6.4 where the PC's trees stand (trees.h; scene.h draws them): empty on phones and in the desert
    int cacti = 0;   // (tests) the cacti planted (a desert track's trees)
    float drawnH(float x, float z) const { return flat ? 5.0f : sampleTri(hr, x, z); }   // the terrain mesh's own surface (tests)
    // 5.0 the loose surface under you: 0 tarmac (or not a road), 1 gravel, 2 the rally circuit's dirt (from the nearest road's code)
    int surface(float x, float z) const { if (crdi.empty() || RD(x, z) < ROADW + 0.5f || CRD(x, z) > ROADW + 1.0f) return 0; int i = (int)clampf(roundf((x + HALF) / CELL), 0, GN - 1), j = (int)clampf(roundf((z + HALF) / CELL), 0, GN - 1); int c = crdi[j * GN + i]; if (c < 0) return 0; int r = c / 1000000; return r >= 100 && r - 100 < (int)crs.size() ? crs[r - 100].kind : 0; }   // (on the tarmac where they cross: tarmac)
    float RD(float x, float z) const { return flat ? 0.0f : sampleGrid(rd, x, z); }
    bool rawCity(float x, float z) const { return vnoise(x * 0.0055f + def->seed * 3.1f, z * 0.0055f + 1.7f) > def->cityThr; }
    // Town or not. Built-in tracks: straight from the noise, point by point (their hidden keys sit on its buildings). Custom
    // tracks: a whole city block at a time, tidied (tidyTown), so paving, backstreets and buildings agree block for block:
    // no half-paved blocks, no lone paving in the fields, no bites of grass out of town
    std::vector<uint8_t> townBlk; static constexpr int TBN = 64, TBO = 4;   // blocks across; block k is the lot centred on GRID0 + (k - TBO) * GRID
    bool city(float x, float z) const {
        if (townBlk.empty()) return rawCity(x, z);
        int i = (int)roundf((x - GRID0) / GRID) + TBO, j = (int)roundf((z - GRID0) / GRID) + TBO;
        return i >= 0 && j >= 0 && i < TBN && j < TBN && townBlk[j * TBN + i];
    }
    // a custom track's town, block by block: the noise at each block's middle, then twice a block is town if most of the
    // nine round it are (smooths the edge onto the grid and drops single blocks), then patches of town under six blocks
    // become fields and holes in it under four blocks are filled in
    void tidyTown() {
        townBlk.clear(); if (id < NTRACKS) return;
        auto ctr = [](int k) { return GRID0 + (k - TBO) * GRID; };
        std::vector<uint8_t> a(TBN * TBN), b(TBN * TBN);
        for (int j = 0; j < TBN; j++) for (int i = 0; i < TBN; i++) a[j * TBN + i] = rawCity(ctr(i), ctr(j));
        for (int pass = 0; pass < 2; pass++) {
            for (int j = 0; j < TBN; j++) for (int i = 0; i < TBN; i++) { int c = 0; for (int dj = -1; dj <= 1; dj++) for (int di = -1; di <= 1; di++) { int x = i + di, y = j + dj; if (x >= 0 && y >= 0 && x < TBN && y < TBN) c += a[y * TBN + x]; } b[j * TBN + i] = c >= 5; }
            a.swap(b);
        }
        std::vector<int> comp(TBN * TBN, -1), stack;
        for (int s0 = 0; s0 < TBN * TBN; s0++) {
            if (comp[s0] >= 0) continue; uint8_t v = a[s0]; std::vector<int> cells; bool edge = false; stack.push_back(s0); comp[s0] = s0;
            while (!stack.empty()) { int q = stack.back(); stack.pop_back(); cells.push_back(q); int x = q % TBN, y = q / TBN; if (x == 0 || y == 0 || x == TBN - 1 || y == TBN - 1) edge = true;
                const int nb[4] = { x > 0 ? q - 1 : -1, x < TBN - 1 ? q + 1 : -1, y > 0 ? q - TBN : -1, y < TBN - 1 ? q + TBN : -1 };
                for (int r : nb) if (r >= 0 && comp[r] < 0 && a[r] == v) { comp[r] = s0; stack.push_back(r); } }
            if ((v && cells.size() < 6) || (!v && !edge && cells.size() < 4)) for (int q : cells) a[q] = !v;
        }
        townBlk = a;
    }
    // nearest centre-line sample. Give y where the road crosses itself, so the car on the bridge finds the bridge
    int nearest(float x, float z, float y = NAN) const {
        int b = 0; float bd = 1e18f; bool hy = !std::isnan(y);
        for (int i = 0; i < n; i++) { float dx = ts[i].x - x, dz = ts[i].z - z, dy = hy ? (ts[i].y - y) * 4 : 0, d = dx * dx + dz * dz + dy * dy; if (d < bd) { bd = d; b = i; } }
        return b;
    }
    // interpolated centre-line sample at arc length s (metres, wraps), offset `lat` metres to the left
    void at(float s, float lat, V3& p, float& yaw) const {
        float fs = fmodf(s, (float)n); if (fs < 0) fs += n; int i = (int)fs; float t = fs - i; const TS& a = ts[i % n], & b = ts[(i + 1) % n];
        float tx = lerpf(a.tx, b.tx, t), tz = lerpf(a.tz, b.tz, t);
        p = V3(lerpf(a.x, b.x, t) + tz * lat, lerpf(a.y, b.y, t), lerpf(a.z, b.z, t) - tx * lat); yaw = atan2f(tx, tz);
    }
    std::vector<int>& cell(float x, float z) { int i = (int)clampf((x + HALF) / GCELL, 0, GCN - 1), j = (int)clampf((z + HALF) / GCELL, 0, GCN - 1); return grid[j * GCN + i]; }
    MB& geometry() {
#ifdef FCF_XENOS_CULL
        return smallMode ? smallMb : mb;
#else
        return mb;
#endif
    }

#ifdef FCF_XENOS_CULL
    static int worldCell(float x, float z) {
        int i = (int)clampf(floorf((x + HALF) / WCELL), 0, WCELLS - 1), j = (int)clampf(floorf((z + HALF) / WCELL), 0, WCELLS - 1); return j * WCELLS + i;
    }
    static int setCellTag(MB& m, float x, float z) { int old = m.cellTag; m.cellTag = worldCell(x, z); return old; }
    // the props sorted into the world's cells (and within a cell by material class), for drawing and culling by cell.
    // 3.1 on the workers, the same bytes as one triangle after another: each triangle's cell worked out in parallel; a
    // counting sort that keeps their order; then each cell writes its own stretch of the index list and its own bounds
    void arrangeProps(MB& src, bool small) {
        const int nt = (int)(src.idx.size() / 3); std::vector<int> cellOf(nt);
        jobs::parallelFor(nt, 4096, [&](int a, int b) { for (int t = a; t < b; t++) {
            const Vtx& va = src.v[src.idx[t * 3]], &vb = src.v[src.idx[t * 3 + 1]], &vc = src.v[src.idx[t * 3 + 2]];
            int tag = t < (int)src.triTags.size() ? src.triTags[t] : -1;
            cellOf[t] = tag >= 0 ? tag : worldCell((va.px + vb.px + vc.px) / 3, (va.pz + vb.pz + vc.pz) / 3); } });
        std::vector<int> count(NCELL + 1, 0); for (int t = 0; t < nt; t++) count[cellOf[t] + 1]++;
        for (int c = 0; c < NCELL; c++) count[c + 1] += count[c];   // (now: where each cell's triangles start)
        std::vector<int> order(nt); { std::vector<int> at(count.begin(), count.end() - 1); for (int t = 0; t < nt; t++) order[at[cellOf[t]]++] = t; }
        std::vector<unsigned> out(src.idx.size());
        auto cls = [&](unsigned ia) { float m = src.v[ia].mat; return m < 1.5f ? 0 : m < 2.5f ? 1 : 2; };
        jobs::parallelFor(NCELL, 4, [&](int a, int b) { for (int c = a; c < b; c++) {
            CellBounds& bounds = small ? worldCells[c].smallBounds : worldCells[c].bounds;
            MeshRange& r = small ? worldCells[c].small : worldCells[c].props; r.first = count[c] * 3; r.count = (count[c + 1] - count[c]) * 3;
            MeshRange* by = small ? worldCells[c].smallBy : worldCells[c].propsBy; int w = count[c] * 3;
            for (int q = count[c]; q < count[c + 1]; q++) { int t = order[q]; for (int j = 0; j < 3; j++) bounds.include(src.v[src.idx[t * 3 + j]]); }
            for (int cl = 0; cl < 3; cl++) {   // the same triangles, a material class at a time
                by[cl].first = w;
                for (int q = count[c]; q < count[c + 1]; q++) { int t = order[q]; if (cls(src.idx[t * 3]) == cl) { out[w] = src.idx[t * 3]; out[w + 1] = src.idx[t * 3 + 1]; out[w + 2] = src.idx[t * 3 + 2]; w += 3; } }
                by[cl].count = w - by[cl].first;
            }
        } });
        src.idx.swap(out);
    }
    // index layout: every cell's finest ground first, then every cell's next level, and so on, so the whole finest
    // ground is one block (terrainLod0) and neighbouring cells of one level are neighbours in the buffer too (a run of
    // them is one draw)
    void buildTerrainCells(MB& t) {   // (3.1 on the workers: every cell's skirt and indices go to places fixed beforehand, so the same bytes as one cell after another)
        const size_t base = t.v.size(); t.v.resize(base + (size_t)NCELL * 4 * 33);
        jobs::parallelFor(NCELL, 4, [&](int a, int b) { for (int ci = a; ci < b; ci++) {
            int cx = ci % WCELLS, cz = ci / WCELLS, x0 = cx * 32, z0 = cz * 32; WorldCell& c = worldCells[ci];
            for (int z = 0; z <= 32; z++) for (int x = 0; x <= 32; x++) c.bounds.include(t.v[(z0 + z) * GN + x0 + x]);
            size_t n = base + (size_t)ci * 4 * 33;   // (the order the skirts' vertices were added in: per cell, k, then edges 0 to 3)
            for (int k = 0; k <= 32; k++) { const unsigned tops[4] = { (unsigned)(z0 * GN + x0 + k), (unsigned)((z0 + 32) * GN + x0 + k), (unsigned)((z0 + k) * GN + x0), (unsigned)((z0 + k) * GN + x0 + 32) };
                for (int e = 0; e < 4; e++) { Vtx v = t.v[tops[e]]; v.py -= 24.0f; c.bounds.include(v); t.v[n++] = v; } }
        } });
        auto skirtAt = [&](int ci, int e, int k) { return (unsigned)(base + (size_t)ci * 132 + (size_t)k * 4 + e); };
        for (int lod = 0; lod < 4; lod++) {
            const int step = 1 << lod, per = (32 / step) * (32 / step) * 6 + 4 * (32 / step) * 6;   // (indices a cell at this level: its squares and its four skirts)
            const size_t i0 = t.idx.size(); t.idx.resize(i0 + (size_t)per * NCELL);
            if (lod == 0) terrainLod0.first = (int)i0;
            jobs::parallelFor(NCELL, 8, [&](int a, int b) { for (int ci = a; ci < b; ci++) {
                int cx = ci % WCELLS, cz = ci / WCELLS, x0 = cx * 32, z0 = cz * 32; WorldCell& c = worldCells[ci];
                MeshRange& r = c.terrain[lod]; r.first = (int)(i0 + (size_t)ci * per); unsigned* o = &t.idx[r.first];
                if (preview && !inWin(-HALF + (cx + 0.5f) * WCELL, -HALF + (cz + 0.5f) * WCELL, 70)) { r.count = 0; continue; }   // (a preview: the window's cells only; their vertices were made)
                for (int z = 0; z < 32; z += step) for (int x = 0; x < 32; x += step) {
                    unsigned a = (z0 + z) * GN + x0 + x, b = a + step * GN, d = a + step, e = b + step;
                    *o++ = a; *o++ = b; *o++ = d; *o++ = d; *o++ = b; *o++ = e;
                }
                for (int e = 0; e < 4; e++) for (int k = 0; k < 32; k += step) {
                    unsigned a, b;
                    if (e < 2) { int z = z0 + (e ? 32 : 0); a = z * GN + x0 + k; b = a + step; }
                    else { int x = x0 + (e == 3 ? 32 : 0); a = (z0 + k) * GN + x; b = a + step * GN; }
                    unsigned d = skirtAt(ci, e, k), f = skirtAt(ci, e, k + step);
                    if (e == 0 || e == 3) { *o++ = a; *o++ = b; *o++ = d; *o++ = b; *o++ = f; *o++ = d; } else { *o++ = a; *o++ = d; *o++ = b; *o++ = b; *o++ = d; *o++ = f; }   // each skirt faces out of its cell (the ground is drawn with back faces dropped)
                }
                r.count = per;
            } });
            if (lod == 0) terrainLod0.count = (int)t.idx.size() - terrainLod0.first;
        }
    }
#endif

    // 2.9.9.3 on the ribbon: the road exactly as it is drawn (flat across, from its centre line), not the 3 m height field
    // under it, which near the edges on a grade or a bend is up to half a metre off and bumpy: those bumps were what flung
    // cars up at the road's edge. Where that is not the road under you (a bridge, a tunnel, a crossing), the height field
    float ribbonH(float x, float z, float curY) const {
        float g = H(x, z); if (rdi.empty()) return g;
        int ci = (int)floorf((x + HALF) / CELL), cj = (int)floorf((z + HALF) / CELL); bool any = false; float out = g; int seen[32], ns = 0;
        for (int e2 = 0; e2 < (crdi.empty() ? 1 : 2); e2++) for (int e = 0; e < 16; e++) {   // the ground nodes round you (4 x 4): their nearest roads (two stretches can share the spot); 5.0 then their nearest courses
            int ii = ci - 1 + (e & 3), jj = cj - 1 + (e >> 2); if (ii < 0 || jj < 0 || ii >= GN || jj >= GN) continue;
            int code = e2 ? crdi[jj * GN + ii] : rdi[jj * GN + ii]; if (code < 0) continue; bool dup = false; for (int q = 0; q < ns; q++) dup |= seen[q] == code; if (dup) continue; seen[ns++] = code;
            int route = code / 1000000, idx = code % 1000000; bool loop; const std::vector<TS>* RP = routeTs(route, loop); if (!RP) continue; const std::vector<TS>& R = *RP; int m = (int)R.size();
            if (m < 2) continue;
            int b = idx; float bd = 1e18f;
            for (int k = -8; k <= 8; k++) { int q = idx + k; if (loop) q = (q % m + m) % m; else if (q < 0 || q >= m) continue;
                float dx = R[q].x - x, dz = R[q].z - z, d = dx * dx + dz * dz; if (d < bd) { bd = d; b = q; } }
            const TS& a = R[b]; if (a.tun || a.br) continue;
            float u = (x - a.x) * a.tx + (z - a.z) * a.tz, lat = fabsf((x - a.x) * a.tz - (z - a.z) * a.tx);
            int o = u >= 0 ? b + 1 : b - 1; if (loop) o = (o % m + m) % m; else if (o < 0 || o >= m) o = b;
            const TS& c = R[o]; if (c.tun || c.br) continue;
            float seg = sqrtf((c.x - a.x) * (c.x - a.x) + (c.z - a.z) * (c.z - a.z)), y = a.y + (seg > 1e-3f ? (c.y - a.y) * clampf(fabsf(u) / seg, 0, 1) : 0);
            // on its ribbon, and not far off the height field (else not this road under you after all). Where two stretches
            // overlap (a fork, a bend doubling back) you stay on the one you are on: the one nearest your height
            if (lat <= ROADW + 0.75f && fabsf(y - g) < 0.9f && (!any || fabsf(y - curY) < fabsf(out - curY))) { any = true; out = y; }
        }
        return out;
    }
    static float rampH(const Ramp& r, float x, float z, bool& inside) {
        float dx = x - r.x, dz = z - r.z, u = dx * r.sa + dz * r.ca, v = dx * r.ca - dz * r.sa;
        inside = u >= 0 && u <= r.len && fabsf(v) <= r.hw; return r.base + r.rise * clampf(u / r.len, 0, 1);
    }
    // ground height under (x,z) for something currently at height curY (roofs and ramps count if you are above them)
    float ground(float x, float z, float curY) {
        if (flat) return H(x, z);
        if (space && RD(x, z) > SPACE_EDGE + 0.5f) return SPACE_DEEP;   // off the edge of the space track: nothing under you
        float g = RD(x, z) > ROADW + 0.7f && CRD(x, z) > ROADW + 0.7f ? drawnH(x, z) : ribbonH(x, z, curY);   // off the ribbon, stand on the terrain exactly as it is drawn (it dips a little beside the road)
        for (int bi : cell(x, z)) {
            if (const int h = hullOf(bi); h >= 0) { const HullGrid& hg = hgrid[h]; const Box& hb = boxes[bi]; const float hx = x - hb.cx, hz = z - hb.cz; if (fabsf(hx * hb.ca - hz * hb.sa) > hb.hx + 1 || fabsf(hx * hb.sa + hz * hb.ca) > hb.hz + 1) continue;
                for (float yy = std::min(curY + 0.9f, hg.y0 + (hg.ny - 0.5f) * TW_F); yy > hg.y0 - TW_F; yy -= TW_F) { const float g0 = g; hullNear(h, x, z, 0, yy, yy, [&](const Box& b) { if (curY < b.top - 0.9f || b.top < g) return; const float dx = x - b.cx, dz = z - b.cz; if (fabsf(dx * b.ca - dz * b.sa) <= b.hx && fabsf(dx * b.sa + dz * b.ca) <= b.hz) g = b.top; }); if (g > g0) break; }   // (a storey down at a time, till there is a floor)
                continue; }
            const Box& b = boxes[bi]; if (curY < b.top - 0.9f || b.top < g) continue;
            float dx = x - b.cx, dz = z - b.cz, lx = dx * b.ca - dz * b.sa, lz = dx * b.sa + dz * b.ca;
            if (fabsf(lx) <= b.hx && fabsf(lz) <= b.hz) g = b.top;
        }
        for (auto& r : ramps) { bool in; float rh = rampH(r, x, z, in); if (in && curY >= rh - 1.3f && rh > g) g = rh; }
        return g;
    }
    // push a circle out of walls. returns true on contact; impact = closing speed
    bool collide(V3& p, V3& vel, float rad, float& impact) {
        bool hit = false; if (flat) return false;
        auto resolve = [&](float cx, float cz, float ca, float sa, float hx, float hz, float ox, float oz) {
            float dx = p.x - cx, dz = p.z - cz, lx = dx * ca - dz * sa - ox, lz = dx * sa + dz * ca - oz;
            float qx = clampf(lx, -hx, hx), qz = clampf(lz, -hz, hz), ex = lx - qx, ez = lz - qz, d2 = ex * ex + ez * ez;
            if (d2 >= rad * rad) return;
            float nx, nz, pen;
            if (d2 < 1e-6f) {   // centre is inside: leave by the nearest face
                float px = hx - fabsf(lx), pz = hz - fabsf(lz);
                if (px < pz) { nx = lx > 0 ? 1 : -1; nz = 0; pen = px + rad; } else { nx = 0; nz = lz > 0 ? 1 : -1; pen = pz + rad; }
            } else { float d = sqrtf(d2); nx = ex / d; nz = ez / d; pen = rad - d; }
            float wx = ca * nx + sa * nz, wz = -sa * nx + ca * nz;
            p.x += wx * pen; p.z += wz * pen;
            float vn = vel.x * wx + vel.z * wz;
            if (vn < 0) { impact = std::max(impact, -vn); vel.x -= wx * vn * 1.2f; vel.z -= wz * vn * 1.2f; vel.x *= 0.985f; vel.z *= 0.985f; }
            hit = true;
        };
        for (int bi : cell(p.x, p.z)) {
            if (const int h = hullOf(bi); h >= 0) { hullNear(h, p.x, p.z, rad, p.y + 0.9f, p.y + 1.7f, [&](const Box& b) { if (b.top < p.y + 0.9f || b.y0 > p.y + 1.7f) return; resolve(b.cx, b.cz, b.ca, b.sa, b.hx, b.hz, 0, 0); }); continue; }
            const Box& b = boxes[bi]; if (b.top < p.y + 0.9f || b.y0 > p.y + 1.7f) continue; resolve(b.cx, b.cz, b.ca, b.sa, b.hx, b.hz, 0, 0); }
        for (const Disc& d : discs) {   // round things that move or come and go (the Wardens' feet, wrecked UFOs)
            if (d.top < p.y + 0.4f || d.y0 > p.y + 1.7f) continue; float dx = p.x - d.x, dz = p.z - d.z, rr = d.r + rad, d2 = dx * dx + dz * dz; if (d2 >= rr * rr) continue;
            float L = sqrtf(d2); float nx = L > 1e-4f ? dx / L : 1, nz = L > 1e-4f ? dz / L : 0; p.x += nx * (rr - L); p.z += nz * (rr - L);
            float vn = vel.x * nx + vel.z * nz; if (vn < 0) { impact = std::max(impact, -vn); vel.x -= nx * vn * 1.2f; vel.z -= nz * vn * 1.2f; vel.x *= 0.985f; vel.z *= 0.985f; }
            hit = true;
        }
        if (barSolid && !bars.empty()) { auto it = barGrid.find(barKey(p.x, p.z)); if (it != barGrid.end()) for (int k : it->second) { const Bar& b = bars[k];   // 5.0.2 a race's barriers
            if (p.y > b.top || p.y + 1.7f < b.y0) continue; resolve(b.cx, b.cz, b.ca, b.sa, b.hx, 1.2f, 0, 0); } }   // (2.4 m deep: not passed through between two steps at full speed)
        for (auto& r : ramps) {
            float dx = p.x - r.x, dz = p.z - r.z, u = clampf(dx * r.sa + dz * r.ca, 0, r.len);
            float rh = r.base + r.rise * u / r.len; if (rh < p.y + 1.3f || p.y + 1.7f < rh - r.thick) continue;
            resolve(r.x, r.z, r.ca, r.sa, r.hw, r.len / 2, 0, r.len / 2);
        }
        return hit;
    }

    // ---- 5.0.2 RACE BARRIERS (the user: "there needs to be a barrier like this in the races so the track is the track",
    // with a picture of Need for Speed Underground 2's glowing red chevrons; "widish from the track so that its not too
    // confined"; "can they be a green transparent style like NFS"). In a race, a fence of see-through glowing green panes with
    // chevrons runs down both sides of the route, 14 m out from
    // its edge, the chevrons pointing the way the race goes. It is solid to cars. It stands across every other road,
    // course, street or field that leads away, and leaves gaps only where the route comes near itself or its own
    // shortcuts, and over water, by bridges and over tunnels (where the ground is not at the road's height). A building,
    // tree or rock on its line moves it in (or out) a little, never leaves a gap.
    // Built for each race (setupCars), none in free roam, the battle royale or on the water and space tracks.
    struct Bar { float cx, cz, ca, sa, hx, y0, top; };
    bool barSolid = false;   // (set round a car's own collision only: a rocket, a bullet, someone on foot or a crate passes the fences)
    std::vector<Bar> bars; std::unordered_map<int, std::vector<int>> barGrid; Mesh barM; int barPosts = 0, joins = 0, strays = 0;
    static int barKey(float x, float z) { return (int)floorf((x + HALF) / 16) * 4096 + (int)floorf((z + HALF) / 16); }
    static constexpr float BAR_OUT = 3.5f, BAR_GAP = 4.0f;   // (5.0.2 the user: "a clean line of chevron next to the track following the sausage curb and other track edges 1.5m or 2 cars widths parallel to the edge": metres past the kerb's edge; a post every 4 m)
    void clearBarriers() { bars.clear(); barGrid.clear(); barPosts = joins = strays = 0; barM.n = 0; }
    void buildBarriers() {
        clearBarriers(); if (ts.size() < 8 || space || (def && def->water) || flat || getenv("FCF_NOBARRIERS")) return;   // (FCF_NOBARRIERS: tests, to compare)
        // the route: the loop raced, and (on the main road) its shortcuts, hashed by 16 m cell
        struct RP { float x, z, tx, tz; int run, i; }; std::vector<RP> rp; std::unordered_map<int, std::vector<int>> rg; int nRun = 0;
        auto addRoute = [&](const std::vector<TS>& v) { int i = 0; for (const TS& q : v) { rg[barKey(q.x, q.z)].push_back((int)rp.size()); rp.push_back({ q.x, q.z, q.tx, q.tz, nRun, i++ }); } nRun++; };
        addRoute(ts); for (const Branch& b : brs) addRoute(b.ts);
        auto nearRoute = [&](float x, float z, float r) { const int c0 = barKey(x, z); for (int di = -2; di <= 2; di++) for (int dj = -2; dj <= 2; dj++) { auto it = rg.find(c0 + di * 4096 + dj); if (it == rg.end()) continue;
            for (int k : it->second) { float dx = rp[k].x - x, dz = rp[k].z - z; if (dx * dx + dz * dz < r * r) return true; } } return false; };
        // near another stretch of the race (not this one's own samples within 80 of it: a fork's other road, the loop passing
        // back by, a shortcut)
        auto nearOther = [&](float x, float z, float r, int run, int idx, int m, bool loop) { const int c0 = barKey(x, z); const int cr = (int)ceilf(r / 16) + 1;
            for (int di = -cr; di <= cr; di++) for (int dj = -cr; dj <= cr; dj++) { auto it = rg.find(c0 + di * 4096 + dj); if (it == rg.end()) continue;
                for (int k : it->second) { const RP& q = rp[k]; if (q.run == run) { int d = abs(q.i - idx); if (loop) d = std::min(d, m - d); if (d < 80) continue; }
                    const float dx = q.x - x, dz = q.z - z; if (dx * dx + dz * dz < r * r) return true; } } return false; };
        auto inBuilding = [&](float x, float z) { for (int bi : cell(x, z)) { const Box& b = boxes[bi]; float dx = x - b.cx, dz = z - b.cz, lx = dx * b.ca - dz * b.sa, lz = dx * b.sa + dz * b.ca; if (fabsf(lx) < b.hx + 1.5f && fabsf(lz) < b.hz + 1.5f) return true; } return false; };
        // (the user: "make sure they arent through trees, etc"): no board within 3 m of anything solid standing there (a
        // trunk, rock, lamp post, sign, wall: the triangle collider), on or by a ramp
        auto trunk = [&](float x, float z, float gy) { bool hit = false; ctNear(x - 1.5f, z - 1.5f, x + 1.5f, z + 1.5f, [&](const CTri& q) { if (hit || q.y1 < gy + 0.3f || q.y0 > gy + 2.0f) return;
                float cx = (q.a.x + q.b.x + q.c.x) / 3, cz = (q.a.z + q.b.z + q.c.z) / 3; if (hypotf(cx - x, cz - z) < 1.2f) hit = true; }); return hit; };   // (something solid standing right on the line)
        // 5.0.2 (the user: "can they be a green transparent style like NFS"): see-through glowing green, added over the
        // scene: a faint pane, a bright rail top and bottom, bright chevrons
        MB mb; const V3 pane(0.0f, 0.05f, 0.025f), rail(0.05f, 0.55f, 0.22f), chev(0.10f, 0.95f, 0.38f);
        // (the user: "the maligned chevrons need to be fixed"): one pane from each post to the next, along the fence's own line
        // (not turned to the road's heading at each post), its foot on the ground at both ends; the chevrons even along it,
        // pointing ahead (a to b: the way the race goes)
        auto both = [&](V3 a2, V3 b2, V3 c2, V3 d2, V3 col) { mb.quad(a2, b2, c2, d2, col, 6); mb.quad(d2, c2, b2, a2, col, 6); };   // (both ways round: seen whichever way faces are culled)
        auto fence = [&](V3 a, V3 b, float s0, bool flip) {   // (s0: how far along its run a is, flip: the race goes b to a)
            V3 d = b - a; const float L = hypotf(d.x, d.z); if (L < 0.5f) return; const V3 dir(d.x / L, 0, d.z / L);
            auto P = [&](float u, float h) { return V3(a.x + dir.x * u, a.y + (b.y - a.y) * (u / L) + h, a.z + dir.z * u); };
            both(P(0, 0.15f), P(L, 0.15f), P(L, 1.65f), P(0, 1.65f), pane);
            both(P(0, 1.57f), P(L, 1.57f), P(L, 1.65f), P(0, 1.65f), rail); both(P(0, 0.15f), P(L, 0.15f), P(L, 0.23f), P(0, 0.23f), rail);
            // 5.1.7 (the user: "chevrons need tidying around the tracks") one even beat along the whole run, every 2 m measured
            // from its start, not started again at each post (the 4 to 6 m panes put 2 or 3 in each, unevenly). One that would
            // straddle a post is left out
            const float SP = 2.0f, sg = flip ? -1.0f : 1.0f;
            for (float c = ceilf((s0 + 0.5f) / SP) * SP; c <= s0 + L - 0.5f; c += SP) { const float uc = flip ? L - (c - s0) : c - s0, u0 = uc - 0.42f * sg, u1 = u0 + 0.55f * sg, t = 0.3f * sg;
                both(P(u0, 1.42f), P(u0 + t, 1.42f), P(u1 + t, 0.9f), P(u1, 0.9f), chev); both(P(u1, 0.9f), P(u1 + t, 0.9f), P(u0 + t, 0.38f), P(u0, 0.38f), chev); }
        };
        // the posts, run by run (a run: posts each within 18 m of the last), then the runs' ends joined where they meet (the
        // two inner fences at a fork into one point; a break round a tree), short runs dropped, and each joined pair a pane
        struct Run { std::vector<V3> p; bool closed = false; }; std::vector<Run> runs;
        auto run = [&](const std::vector<TS>& v, float halfW, bool loop, int runId) {
            const int m = (int)v.size(); if (m < 4) return; const float out = halfW + 0.7f + BAR_OUT;   // (the kerb's outer edge, 0.7 m past the half-width, then BAR_OUT)
            for (int side = -1; side <= 1; side += 2) {
                const size_t r0 = runs.size(); bool prev = false; V3 pp; float acc = BAR_GAP;
                for (int i = 0; i < m; i++) {
                    const TS& q = v[i]; const int j = (i + 1) % m; if (!loop && i + 1 >= m) break;
                    const float nx = q.tz * side, nz = -q.tx * side;
                    { const TS& r = v[j]; acc += hypotf((r.x + r.tz * side * out) - (q.x + nx * out), (r.z - r.tx * side * out) - (q.z + nz * out)); }   // (spaced along the barrier's own line: as close round the outside of a bend)
                    if (acc < BAR_GAP) continue; acc = 0;
                    // where it stands: always the same distance out, a clean line parallel to the edge. Not where the water, a
                    // bridge or tunnel (the ground not at the road's height), another stretch of the race, a building or a tree
                    // trunk is (a gap there: the trunk or the wall stands in it)
                    const float x = q.x + nx * out, z = q.z + nz * out;   // (side +1: the right of the way the race goes)
                    bool ok = fabsf(x) < HALF - 10 && fabsf(z) < HALF - 10 && HW(x, z) > 0.3f && !nearRoute(x, z, out - 2.5f) && !nearOther(x, z, out + 7, runId, i, m, loop) && !inBuilding(x, z);   // (5.0.2 a fork's inner fences start only once the roads are well apart, their point deep in the wedge: the racing line that cuts across into a shortcut stays open)
                    const float gy = ok ? ground(x, z, q.y + 3) : 0; if (ok && (fabsf(gy - q.y) > 3 || trunk(x, z, gy))) ok = false;
                    if (!ok) { prev = false; continue; }
                    V3 p(x, gy, z); barPosts++;
                    if (!(prev && hypotf(pp.x - p.x, pp.z - p.z) < 18)) runs.push_back(Run());
                    runs.back().p.push_back(p); prev = true; pp = p;
                }
                if (loop && runs.size() > r0) {   // (a loop: its last run joined to its first, or itself closed)
                    Run& L = runs.back(); Run& F = runs[r0]; const V3 e = L.p.back(), f = F.p.front();
                    if (hypotf(e.x - f.x, e.z - f.z) < 18) { if (runs.size() - 1 == r0) L.closed = true; else { L.p.insert(L.p.end(), F.p.begin(), F.p.end()); F.p.clear(); } }
                }
            }
        };
        run(ts, ROADW, true, 0); { int k = 1; for (const Branch& b : brs) run(b.ts, BRANCH_W, false, k++); }
        // the ends joined: nearest pairs first, up to 30 m apart, if the line between crosses no road raced (a fork's two
        // inner fences meet in a point set back from it)
        auto crossesRoute = [&](V3 a, V3 b) { const float L = hypotf(b.x - a.x, b.z - a.z); for (float e = 0; e <= L; e += 2) { const float t = L > 0 ? e / L : 0, x = a.x + (b.x - a.x) * t, z = a.z + (b.z - a.z) * t;
            if (nearRoute(x, z, BRANCH_W + 3) || inBuilding(x, z) || HW(x, z) <= 0.3f) return true; } return false; };   // (nor through a building, nor over water)
        for (int pass = 0; pass < 64; pass++) {
            float best = 24; int bi = -1, bj = -1, be = 0, bf = 0;
            for (int i = 0; i < (int)runs.size(); i++) { if (runs[i].p.empty() || runs[i].closed) continue;
                for (int j = i + 1; j < (int)runs.size(); j++) { if (runs[j].p.empty() || runs[j].closed) continue;
                    for (int e = 0; e < 2; e++) for (int f = 0; f < 2; f++) { const V3 a = e ? runs[i].p.back() : runs[i].p.front(), b = f ? runs[j].p.back() : runs[j].p.front(); const float d = hypotf(a.x - b.x, a.z - b.z);
                        if (d < best && !crossesRoute(a, b)) { best = d; bi = i; bj = j; be = e; bf = f; } } } }
            if (bi < 0) break;
            std::vector<V3>& A = runs[bi].p; std::vector<V3>& B = runs[bj].p;
            if (!be) std::reverse(A.begin(), A.end()); if (bf) std::reverse(B.begin(), B.end());   // (A ends at the join, B starts at it)
            A.insert(A.end(), B.begin(), B.end()); B.clear(); joins++;
        }
        // the race's way at a point (for which way the chevrons point)
        auto wayAt = [&](float x, float z) { V3 w(0, 0, 1); float bd = 1e9f; const int c0 = barKey(x, z); for (int di = -3; di <= 3; di++) for (int dj = -3; dj <= 3; dj++) { auto it = rg.find(c0 + di * 4096 + dj); if (it == rg.end()) continue;
            for (int k : it->second) { const float dx = rp[k].x - x, dz = rp[k].z - z, d = dx * dx + dz * dz; if (d < bd) { bd = d; w = V3(rp[k].tx, 0, rp[k].tz); } } } return w; };
        auto seg = [&](V3 a, V3 b, float s0) {
            const V3 w = wayAt((a.x + b.x) * 0.5f, (a.z + b.z) * 0.5f); fence(a, b, s0, (b.x - a.x) * w.x + (b.z - a.z) * w.z < 0);
            V3 c = (a + b) * 0.5f, d = b - a; float L = hypotf(d.x, d.z), an = atan2f(d.x, d.z);
            Bar bb{ c.x, c.z, cosf(an + 1.5707963f), sinf(an + 1.5707963f), L * 0.5f + 0.3f, std::min(a.y, b.y) - 0.5f, std::max(a.y, b.y) + 1.65f };
            const int k = (int)bars.size(); bars.push_back(bb);
            for (float e = 0; e <= L; e += 4) { V3 q2 = a + d * (L > 0 ? e / L : 0); auto& cl = barGrid[barKey(q2.x, q2.z)]; if (cl.empty() || cl.back() != k) cl.push_back(k); }
            for (int di = -1; di <= 1; di++) for (int dj = -1; dj <= 1; dj++) { auto& cl = barGrid[barKey(c.x, c.z) + di * 4096 + dj]; if (std::find(cl.begin(), cl.end(), k) == cl.end()) cl.push_back(k); }
        };
        for (const Run& r : runs) {   // (a run under 40 m long: a stray bit, left out)
            float len = 0; for (size_t i = 1; i < r.p.size(); i++) len += hypotf(r.p[i].x - r.p[i - 1].x, r.p[i].z - r.p[i - 1].z);
            if (len < 30 && !r.closed) { if (!r.p.empty()) strays++; continue; }
            float s0 = 0; for (size_t i = 1; i < r.p.size(); i++) { seg(r.p[i - 1], r.p[i], s0); s0 += hypotf(r.p[i].x - r.p[i - 1].x, r.p[i].z - r.p[i - 1].z); } if (r.closed && r.p.size() > 2) seg(r.p.back(), r.p.front(), s0); }
        barM.n = (int)mb.idx.size(); if (!g_noGL && barM.n) gfx::mesh(barM.buf, mb.v.data(), (int)mb.v.size(), mb.idx.data(), barM.n);   // (not to the ray tracer: a glow, not a wall that throws shadows)
    }

    // ---- construction helpers ----
    void addExcl(float x, float z, float r) { excl.push_back({ x, z, r }); }
    void lane(V3 a, V3 b, float r) { float L = len(b - a); for (float e = 0; e <= L; e += r * 0.9f) { V3 p = a + (b - a) * (L > 0 ? e / L : 0); addExcl(p.x, p.z, r); } }
    // 3.6.10.39 a water track: where your car parks, on the bank nearest the start (marine.h), worked out from the
    // heights alone so the build can keep trees and buildings off it (and the menus' camera round it clear)
    bool parkSpot(V3& p, float& yaw) const {
        if (!def || !def->water || space || ts.empty()) return false;
        V3 s(ts[0].x, 0, ts[0].z), dir; float bd = 1e9f; bool have = false;
        for (int a = 0; a < 72; a++) { V3 d(sinf(a * 0.0872665f), 0, cosf(a * 0.0872665f));
            for (float r = 4; r <= 300; r += 1.5f) { V3 q = s + d * r; if (HW(q.x, q.z) > 0.6f) { if (r < bd) { bd = r; dir = d; } break; } } }
        float bestSl = 1e9f;
        if (bd < 300) for (float in = 5; in <= 30; in += 1) {
            V3 q = s + dir * (bd + in);
            float sl = std::max(fabsf(H(q.x + 2.5f, q.z) - H(q.x - 2.5f, q.z)), fabsf(H(q.x, q.z + 2.5f) - H(q.x, q.z - 2.5f))) / 5 + in * 0.004f;
            if (sl < bestSl) { bestSl = sl; p = V3(q.x, H(q.x, q.z), q.z); yaw = atan2f(-dir.x, -dir.z) + 0.7f; have = true; }
        }
        return have;
    }
    bool excluded(float x, float z, float pad) const { if (CRD(x, z) < ROADW + 2 + pad) return true; return excludedRaw(x, z, pad); }   // (5.0 nothing is put on a course or beside it)
    bool excludedRaw(float x, float z, float pad) const { for (auto& e : excl) { float dx = x - e.x, dz = z - e.z; if (dx * dx + dz * dz < (e.r + pad) * (e.r + pad)) return true; } return false; }
    void addBox(float cx, float cz, float hx, float hz, float ang, float y0, float top) {
        boxes.push_back({ cx, cz, hx, hz, cosf(ang), sinf(ang), y0, top }); int bi = (int)boxes.size() - 1;
        float r = sqrtf(hx * hx + hz * hz) + 3;
        int i0 = (int)clampf((cx - r + HALF) / GCELL, 0, GCN - 1), i1 = (int)clampf((cx + r + HALF) / GCELL, 0, GCN - 1), j0 = (int)clampf((cz - r + HALF) / GCELL, 0, GCN - 1), j1 = (int)clampf((cz + r + HALF) / GCELL, 0, GCN - 1);
        for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) grid[j * GCN + i].push_back(bi);
    }
    // 3.6.10.52 the lowest and highest ground under a footprint, every 2.5 m across it and along its edges (its corners
    // and middle alone missed a dip under a wall, which left the wall standing on air: the user)
    void footRange(float cx, float cz, float hx, float hz, float ang, float& mn, float& mx) const {
        float ca = cosf(ang), sa = sinf(ang); int nx = std::max(1, (int)ceilf(hx / 1.25f)), nz = std::max(1, (int)ceilf(hz / 1.25f)); nx = std::min(nx, 24); nz = std::min(nz, 24); mn = 1e9f; mx = -1e9f;
        for (int i = 0; i <= nx; i++) for (int j = 0; j <= nz; j++) { float lx = -hx + 2 * hx * i / nx, lz = -hz + 2 * hz * j / nz; float hh = H(cx + ca * lx + sa * lz, cz - sa * lx + ca * lz); mn = std::min(mn, hh); mx = std::max(mx, hh); }
    }
    // 5.0 does this footprint (a rectangle, turned) stand on one of the other courses, or within a metre and a half of it?
    bool onCourse(float cx, float cz, float hx, float hz, float ang) const {
        if (crd.empty()) return false; const float c = cosf(ang), sn = sinf(ang);
        for (float u = -1; u <= 1.01f; u += 0.5f) for (float v = -1; v <= 1.01f; v += 0.5f) { float lx = u * hx, lz = v * hz; if (CRD(cx + c * lx + sn * lz, cz - sn * lx + c * lz) < ROADW + 2.2f) return true; }
        return false;
    }
    bool courseJumpNow = false;   // (courseJumps: its own ramps go on the course)
    float building(float cx, float cz, float hx, float hz, float ang, float height, bool absTop, V3 col, float wallMat = 2) {
        if (onCourse(cx, cz, hx, hz, ang)) return 0;   // (5.0 nothing stands on a course: the scenery that would is left out)
        float mn, mx; footRange(cx, cz, hx, hz, ang, mn, mx);
        float y0 = mn - 1.5f, top = absTop ? height : mx + height;
#ifdef FCF_XENOS_CULL
        int oldTag = setCellTag(mb, cx, cz);
#endif
        mb.box(cx, cz, hx, hz, ang, y0, top, col, wallMat, col * 0.45f, 3, (mn + mx) * .5f, rng.f() * 20);
#ifdef FCF_XENOS_CULL
        mb.cellTag = oldTag;
#endif
        addBox(cx, cz, hx, hz, ang, y0, top); return top;
    }
    void ramp(float x, float z, float ang, float L, float hw, float rise, float lipAt = 1e9f) {   // (lipAt: 3.6.10.52 its lip at this height, in the sea)
        if (!courseJumpNow && onCourse(x + sinf(ang) * L * 0.5f, z + cosf(ang) * L * 0.5f, hw, L * 0.5f, ang)) return;   // (5.0 no ramp on a course but its own jumps)
        float ca = cosf(ang), sa = sinf(ang), base = lipAt < 1e8f ? lipAt - rise : H(x, z) - 0.15f;
        ramps.push_back({ x, z, ca, sa, L, hw, base, rise }); if (lipAt < 1e8f) ramps.back().sea = true;
#ifdef FCF_XENOS_CULL
        int oldTag = setCellTag(mb, x + sa * L * 0.5f, z + ca * L * 0.5f);
#endif
        auto P = [&](float u, float v, float y) { return V3(x + sa * u + ca * v, y, z + ca * u - sa * v); };
        V3 a = P(0, -hw, base), b = P(0, hw, base), c = P(L, hw, base + rise), d = P(L, -hw, base + rise);
        float lo = std::min(base, H(x + sa * L, z + ca * L)) - 2; V3 c0 = P(L, hw, lo), d0 = P(L, -hw, lo), a0 = P(0, -hw, lo), b0 = P(0, hw, lo);
        V3 steel(0.33f, 0.34f, 0.37f);
        mb.quad(a, b, c, d, V3(1, 1, 1), 5, 0, 0, 1, L / 6);
        mb.quad(d, c, c0, d0, steel, 3); mb.quad(a, d, d0, a0, steel, 3); mb.quad(b, c, c0, b0, steel, 3);
#ifdef FCF_XENOS_CULL
        mb.cellTag = oldTag;
#endif
    }
    // 3.1 a tree (a saguaro in the desert) into o, its random numbers from R. With o null only the random numbers are
    // drawn (the same ones, in the same order): the trees' draws run in order first, then each tree is built on a worker
    // from where the numbers stood for it. *cactus: set when it is a saguaro
    void treeInto(float x, float z, float s, Rng& R, MB* o, bool* cactus) const {
#ifdef FCF_XENOS_CULL
        if (o) o->cellTag = worldCell(x, z);
#endif
        float y = H(x, z);
        if (desert()) {   // 2.9.9.17 a saguaro: a ribbed trunk and an arm or two, bent up (fewer than trees: four in ten)
            if (R.f() > 0.4f) return;
            if (cactus) *cactus = true;
            V3 cg(R.r(0.18f, 0.26f), R.r(0.34f, 0.44f), R.r(0.16f, 0.22f)); float r = 0.32f * s, ht = R.r(3.2f, 5.5f) * s;
            if (o) o->box(x, z, r, r, 0.785f, y - 0.5f, y + ht, cg, 3, cg * 1.1f, 3);
            int arms = R.f() < 0.25f ? 0 : R.f() < 0.6f ? 1 : 2; float a0 = (float)(int)R.r(0, 3.99f) * 1.5708f;   // (arms along the axes: the boxes fit them)
            for (int k = 0; k < arms; k++) { float a = a0 + k * 3.14159f, ax = cosf(a), az = sinf(a), ay = y + ht * R.r(0.35f, 0.6f), out = R.r(0.9f, 1.4f) * s, up = R.r(1.2f, 2.2f) * s, rr = r * 0.75f;
                if (o) o->box(x + ax * out * 0.5f, z + az * out * 0.5f, std::max(out * 0.5f, rr) * fabsf(ax) + rr * fabsf(az), std::max(out * 0.5f, rr) * fabsf(az) + rr * fabsf(ax), 0, ay - rr, ay + rr, cg * 0.95f, 3, cg, 3);
                if (o) o->box(x + ax * out, z + az * out, rr, rr, 0.785f, ay - rr, ay + up, cg * 0.95f, 3, cg * 1.05f, 3); }
            return;
        }
#ifdef FCF_TREES
        o = nullptr;   // (6.4 the PC grows its own: treeList. The numbers are drawn all the same)
#endif
        V3 tc(0.22f, 0.15f, 0.09f); if (o) o->box(x, z, 0.22f * s, 0.22f * s, 0, y - 0.5f, y + 2.2f * s, tc, 3, tc, 3);
        V3 g(R.r(0.07f, 0.14f), R.r(0.26f, 0.42f), R.r(0.07f, 0.13f)); int N = 7;
        if (icy()) g = g * 0.45f + V3(0.88f, 0.91f, 0.95f) * 0.55f;   // (2.9.9.19 snow on the branches)
        for (int L = 0; L < 2; L++) {
            float yb = y + (1.5f + L * 1.9f) * s, r = (2.0f - L * 0.6f) * s; V3 apex(x, yb + 3.2f * s, z);
            for (int i = 0; i < N; i++) {
                float a0 = i * 2 * M_PI / N, a1 = (i + 1) * 2 * M_PI / N;
                if (o) o->tri(V3(x + cosf(a0) * r, yb, z + sinf(a0) * r), V3(x + cosf(a1) * r, yb, z + sinf(a1) * r), apex, g * (0.8f + 0.4f * (i % 2)), 3);
            }
        }
    }
    void gate(int i, bool start) {
        const TS& s = ts[i]; float yaw = atan2f(s.tx, s.tz), lx = s.tz, lz = -s.tx; V3 pc(0.75f, 0.75f, 0.78f), bc = start ? V3(1, 1, 1) : V3(0.95f, 0.75f, 0.05f);
#ifdef FCF_XENOS_CULL
        int oldTag = setCellTag(mb, s.x, s.z);
#endif
        for (int sd = -1; sd <= 1; sd += 2) { float x = s.x + lx * sd * (ROADW + 2.4f), z = s.z + lz * sd * (ROADW + 2.4f); mb.box(x, z, 0.4f, 0.4f, yaw, H(x, z) - 1, s.y + 8.2f, pc, 3, pc, 3); }
        mb.box(s.x, s.z, ROADW + 2.8f, 0.3f, yaw, s.y + 6.6f, s.y + 8.2f, bc, start ? 4 : 3, bc * 0.5f, 3, s.y + 6.6f);
        if (start) { V3 l(lx * ROADW, 0, lz * ROADW), t(s.tx * 1.4f, 0, s.tz * 1.4f), c(s.x, s.y + 0.07f, s.z); mb.quad(c - l - t, c + l - t, c + l + t, c - l + t, V3(1, 1, 1), 4, 0, 0, ROADW * 2, 2.8f); }
#ifdef FCF_XENOS_CULL
        mb.cellTag = oldTag;
#endif
    }
    void towers(int i) {
        const TS& s = ts[i]; float yaw = atan2f(s.tx, s.tz), lx = s.tz, lz = -s.tx; V3 c(0.85f, 0.22f, 0.10f);
#ifdef FCF_XENOS_CULL
        int oldTag = setCellTag(mb, s.x, s.z);
#endif
        for (int sd = -1; sd <= 1; sd += 2) { float x = s.x + lx * sd * (ROADW + 3.5f), z = s.z + lz * sd * (ROADW + 3.5f); mb.box(x, z, 1.6f, 1.6f, yaw, H(x, z) - 3, s.y + 46, c, 3, c, 3); addBox(x, z, 1.6f, 1.6f, yaw, -30, s.y + 46); }
        for (float yy : { 16.f, 30.f, 43.f }) mb.box(s.x, s.z, ROADW + 3.5f, 1.2f, yaw, s.y + yy, s.y + yy + 2.6f, c, 3, c, 3);
#ifdef FCF_XENOS_CULL
        mb.cellTag = oldTag;
#endif
    }
    // blend terrain towards height y around a segment (never touches the road corridor). y = NAN keeps the height at the first point
    void flatten(V3 a, V3 b, float y, float rin, float rout) {
        if (std::isnan(y)) y = H(a.x, a.z);
        for (int j = 0; j < GN; j++) for (int i = 0; i < GN; i++) {
            float x = -HALF + i * CELL, z = -HALF + j * CELL; if (fabsf(x - (a.x + b.x) / 2) > fabsf(b.x - a.x) / 2 + rout || fabsf(z - (a.z + b.z) / 2) > fabsf(b.z - a.z) / 2 + rout) continue;
            float w = (1 - smooth(rin, rout, distSeg(x, z, a.x, a.z, b.x, b.z))) * smooth(ROADW + 12, ROADW + 34, rd[j * GN + i]); int q = j * GN + i;
            if (!crd.empty()) w *= smooth(ROADW + 3.5f, ROADW + 17, crd[q]);   // (5.0 a course's bed is left as it is)
            hr[q] += (y - h[q]) * w; h[q] += (y - h[q]) * w;
        }
    }
    // walk from p along dir until the sea; returns the shoreline point
    V3 shore(V3 p, V3 dir) const { for (int k = 0; k < 700; k++) { if (H(p.x, p.z) < 0.25f) break; p = p + dir * 1.5f; } return p; }
    struct JumpOb { int si; float lat, r; }; std::vector<JumpOb> jumpObs;   // a custom track's jumps on the road: what the bots steer round
    // a custom track's own jumps and keys (TrackDef::jumps, keyPts). A key just after a jump is reached off it: the
    // scripted driver for that key goes up the jump
    void buildCustom() {
        const std::vector<float>& J = def->jumps;
        struct Placed { V3 start, dir; float len; }; std::vector<Placed> placed;
        for (size_t q = 0; q + 4 < J.size(); q += 5) {
            int i = ((int)(J[q] * n) % n + n) % n; const TS& s = ts[i]; float lat = J[q + 1], L = J[q + 2], rise = J[q + 3], dir = J[q + 4] < 0 ? -1.0f : 1.0f;
            V3 fw(s.tx * dir, 0, s.tz * dir), mid(s.x + s.tz * lat, 0, s.z - s.tx * lat), st = mid - fw * (L * 0.5f);
            // 4.2 (the user: "the jump wasnt working when placed on a sand bar ... they sit too low in the water and only the end
            // tip is exposed") on a water track every jump is the jetski's: its foot that far under the calm water (dep), or on
            // the sand where a bar comes up higher, and its lip its full rise above that. It was a road ramp on a bar (the
            // jetski rides only the sea's), and in the sea its lip was put under the water, the rest of it sloping down below
            float dep = q / 5 < def->jumpDepth.size() ? def->jumpDepth[q / 5] : 0.3f; bool inSea = def->water;
            float foot = std::max(-dep, H(st.x, st.z) - 0.15f);   // (its foot: dep under the calm water (under 0: out of it), or on the sand)
            ramp(st.x, st.z, atan2f(fw.x, fw.z), L, 4.0f, rise, inSea ? foot + rise : 1e9f); addExcl(mid.x, mid.z, L * 0.5f + 10); if (!inSea) lane(st - fw * 40, st + fw * (L + 30), 9);   // (depth 0: a hull planing on calm water meets the lip; deeper, only when the water under it drops that much; 3.6.10.66 the clearing round it and its run-up had been swallowed by this note since 3.6.10.52)
            if (fabsf(lat) < ROADW + 5) for (int k = -1; k <= 1; k++) jumpObs.push_back({ ((int)(i + k * L * 0.5f * dir) % n + n) % n, lat, 4.6f });
            placed.push_back({ st, fw, L });
        }
        // 3.6.10.23 islets: from the nearest land (looked for all round, up to 300 m off) a sandbar 32 cm under the
        // water runs out to a flat-topped islet; a key on the islet is reached along the bar
        struct Islet { V3 c, s, dir; float r; }; std::vector<Islet> isl;
        const std::vector<float>& I = def->islets;
        for (size_t q = 0; q + 3 < I.size(); q += 4) {
            V3 c(I[q], 0, I[q + 1]); float r = I[q + 2], best = 1e9f; V3 s = c; bool found = false;
            if (H(c.x, c.z) > 0.25f) continue;   // (it stands in the sea, or it is not built)
            for (int a = 0; a < 48; a++) { V3 dv(cosf(a * 0.1309f), 0, sinf(a * 0.1309f));
                for (float e = r; e < 300 && e < best; e += 2.0f) if (H(c.x + dv.x * e, c.z + dv.z * e) > 0.25f) { best = e; s = c + dv * e; found = true; break; } }
            if (!found) continue;
            V3 dir = norm(c - s);
            flatten(s - dir * 18, c, -0.32f, 5, 11); flatten(c, c, 2.4f, r, r + 9);
            if (I[q + 3] > 0.5f) { V3 l = c + dir * (r * 0.45f); building(l.x, l.z, 2.3f, 2.3f, 0.4f, 17, false, V3(0.9f, 0.9f, 0.88f), 3); building(l.x, l.z, 3.0f, 3.0f, 0.4f, 3.0f, false, V3(0.75f, 0.12f, 0.1f), 3); }
            addExcl(c.x, c.z, r + 11); lane(s - dir * 60, s, 11); isl.push_back({ c, s, dir, r });
        }
        const std::vector<float>& K = def->keyPts;
        for (size_t q = 0; q + 2 < K.size() && keys.size() < (size_t)NKEYS; q += 3) {
            float x = K[q], z = K[q + 1], h = K[q + 2]; V3 kp(x, std::max(H(x, z), 0.0f) + h, z); if (h < 6) addExcl(x, z, 12);
            { const Islet* on = nullptr; for (const Islet& t : isl) if (len(V3(x - t.c.x, 0, z - t.c.z)) < t.r + 4) on = &t;
              if (on) { addKey(kp, "islet", on->s - on->dir * 48, atan2f(on->dir.x, on->dir.z), 15, 16 + len(on->c - on->s) / 12, { on->s - on->dir * 12, on->c, kp }); continue; } }
            const Placed* via = nullptr; float bd = 1e9f;   // a jump that points at it, not far before it?
            for (const Placed& p : placed) { V3 d = kp - p.start; d.y = 0; float u = d.x * p.dir.x + d.z * p.dir.z, side = fabsf(d.x * p.dir.z - d.z * p.dir.x); if (u > 0 && u < p.len + 70 && side < 6 && u < bd) { bd = u; via = &p; } }
            if (via) addKey(kp, "jump", via->start - via->dir * 70, atan2f(via->dir.x, via->dir.z), 34, 10, { via->start, kp });
            else { int i = nearest(x, z); const TS& s = ts[((i - 60) % n + n) % n]; addKey(kp, "custom", V3(s.x, 0, s.z), atan2f(s.tx, s.tz), 14, 30, { V3(ts[i].x, 0, ts[i].z), kp }); }
        }
    }
    void addKey(V3 k, const char* kind, V3 start, float yaw, float speed, float secs, std::vector<V3> wps) { keys.push_back(k); recipes.push_back({ kind, start.x, start.z, yaw, speed, secs, wps }); }

    // ================= secrets: each builds its scenery, its key, and the recipe a scripted driver uses to reach it =================
    // ramp beside the road on to a roof (two roofs if roofs == 2; the key is on the last one)
    void rooftop(float px, float pz, float side, int roofs) {
        V3 brick(0.55f, 0.27f, 0.20f), steel(0.45f, 0.50f, 0.55f);
        int i = nearest(px, pz); const TS& s = ts[i]; float yaw = atan2f(s.tx, s.tz), lat = side * (ROADW + 11.5f);
        V3 r0(s.x + s.tz * lat, 0, s.z - s.tx * lat), t(s.tx, 0, s.tz); float base = H(r0.x, r0.z);
        ramp(r0.x, r0.z, yaw, 20, 3.6f, 6.2f);
        float u = 20, top = base + 5.6f; V3 kp; std::vector<V3> wps = { r0 - t * 10, r0 + t * 19 };
        for (int r = 0; r < roofs; r++) {   // later roofs follow the road's curve
            float hl = r == 0 ? 16 : 13; u += hl; V3 c; float ry; at((float)i + u, lat, c, ry);
            if (r == 0) { c = r0 + t * u; ry = yaw; }
            building(c.x, c.z, 7.5f, hl, ry, top, true, r ? steel : brick);
            kp = V3(c.x, top + 1.3f, c.z); if (r + 1 < roofs) wps.push_back(r0 + t * (u + 6)); u += hl + 8; top -= 1.6f;
        }
        wps.push_back(kp);
        for (float e = -75; e < u + 30; e += 10) { V3 c; float ry; at((float)i + e, lat, c, ry); addExcl(c.x, c.z, 11); }
        lane(r0 - t * 75, r0, 9);
        addKey(kp, roofs > 1 ? "rooftops" : "rooftop", r0 - t * 60, yaw, roofs > 1 ? 20 : 22, 11, wps);
    }
    // walled yard; the gate is on the local -Z side (th = heading you drive in on). With containers it is a tighter warehouse yard
    void courtyard(float cx, float cz, float th, bool containers) {
        V3 conc(0.52f, 0.50f, 0.47f), brick(0.55f, 0.27f, 0.20f), steel(0.45f, 0.50f, 0.55f), rust(0.5f, 0.42f, 0.36f); float ca = cosf(th), sa = sinf(th);
        auto P = [&](float lx, float lz) { return V3(cx + ca * lx + sa * lz, 0, cz - sa * lx + ca * lz); };
        flatten(P(0, 0), P(0, -60), NAN, 34, 58);
        V3 p; p = P(-22, 0); building(p.x, p.z, 4.5f, 27, th, 17, false, containers ? steel : brick); p = P(22, 0); building(p.x, p.z, 4.5f, 27, th, 21, false, containers ? rust : conc);
        p = P(0, 22); building(p.x, p.z, 18, 4.5f, th, 15, false, containers ? steel : conc);
        p = P(-12.5f, -22); building(p.x, p.z, 7, 4.5f, th, 19, false, containers ? rust : brick); p = P(12.5f, -22); building(p.x, p.z, 7, 4.5f, th, 14, false, containers ? steel : conc);
        V3 c0 = P(0, 0); float g = H(c0.x, c0.z); addExcl(cx, cz, 38); lane(P(0, -95), P(0, -30), 13);
        if (containers) {
            p = P(4, -4); building(p.x, p.z, 2.4f, 6, th + 0.3f, 2.6f, false, V3(0.7f, 0.25f, 0.1f), 3); p = P(-8, 6); building(p.x, p.z, 2.4f, 6, th + 1.3f, 2.6f, false, V3(0.1f, 0.3f, 0.6f), 3);
            V3 k = P(6, 12); addKey(V3(k.x, g + 1.3f, k.z), "yard", P(-3.5f, -36), th, 9, 12, { P(-3.5f, -22), P(-3.5f, 0), P(3, 9), k });
        } else { V3 k = P(0, 6); addKey(V3(k.x, g + 1.3f, k.z), "courtyard", P(0, -88), th, 12, 14, { P(0, -24), k }); }
    }
    // lighthouse island reached over a shallow sandbar. p = a point on land, dir = towards the sea
    void island(V3 p, V3 dir) {
        dir = norm(dir); V3 s = shore(p, dir), c = s + dir * 76, side(dir.z, 0, -dir.x);
        flatten(s - dir * 18, s + dir * 64, -0.32f, 5, 11); flatten(c, c, 2.4f, 13, 22);
        V3 l = c + dir * 8 + side * 7; building(l.x, l.z, 2.3f, 2.3f, 0.4f, 17, false, V3(0.9f, 0.9f, 0.88f), 3); building(l.x, l.z, 3.0f, 3.0f, 0.4f, 3.0f, false, V3(0.75f, 0.12f, 0.1f), 3);
        addExcl(c.x, c.z, 24); lane(s - dir * 60, s, 11);
        addKey(V3(c.x, H(c.x, c.z) + 1.3f, c.z), "island", s - dir * 48, atan2f(dir.x, dir.z), 15, 16, { s - dir * 12, c });
    }
    // launch ramp at the shore, key in mid-air, islet to land on, sandbar back
    void waterJump(V3 p, V3 dir) {
        dir = norm(dir); V3 s = shore(p, dir), r0 = s - dir * 12, side(dir.z, 0, -dir.x), isl = r0 + dir * 74; float yaw = atan2f(dir.x, dir.z);
        flatten(r0 - dir * 78, r0 + dir * 3, 3.2f, 7, 24); ramp(r0.x, r0.z, yaw, 17, 4, 4.2f);   // level run-up cut down to the waterline
        flatten(isl, isl, 2.2f, 28, 36); flatten(isl + side * 26 - dir * 8, r0 + side * 42 - dir * 16, -0.3f, 4.5f, 10);
        addExcl(r0.x, r0.z, 22); addExcl(isl.x, isl.z, 30); lane(r0 - dir * 105, r0, 12);
        addKey(V3(r0.x + dir.x * 34, H(r0.x, r0.z) + 7.0f, r0.z + dir.z * 34), "waterjump", r0 - dir * 70, yaw, 36, 9, { r0 - dir * 4, isl });
    }
    // long pier out over the water with the key at the far end
    void pier(V3 p, V3 dir) {
        dir = norm(dir); V3 s = shore(p, dir), c = s + dir * 28, side(dir.z, 0, -dir.x), e = s + dir * 77; float yaw = atan2f(dir.x, dir.z);
        flatten(s - dir * 62, s - dir * 20, 2.5f, 7, 24);   // level approach cut down to deck height
        building(c.x, c.z, 4.2f, 55, yaw, 2.6f, true, V3(0.36f, 0.25f, 0.16f), 3);
        // 5.4.0 (the user: "The players need proper swimming mechanics") a swim ladder down each side near the far end, into
        // the sea: swim to one and climb out, or down one off the deck. Its foot is under the water (y0 < -0.5): no way for
        // the bots' map (nav.h)
        if (!onCourse(c.x, c.z, 4.2f, 55, yaw)) for (int sd = -1; sd <= 1; sd += 2) {
            const V3 n = side * (float)sd, wall = s + dir * 72 + n * 4.2f, base = wall + n * 0.16f; const float y0 = -1.9f, top = 2.6f, ty = top + 1.0f, wdt = 0.26f, a = atan2f(dir.x, dir.z);
            const V3 steel(0.30f, 0.31f, 0.33f), rung(0.55f, 0.56f, 0.58f);
            for (int r = -1; r <= 1; r += 2) { V3 p = base + dir * (wdt * r); mb.box(p.x, p.z, 0.025f, 0.025f, 0, y0 - 0.6f, ty, steel, 3, steel, 3); }
            for (float y = y0 + 0.3f; y < ty - 0.05f; y += 0.3f) mb.box(base.x, base.z, 0.015f, wdt, a, y, y + 0.03f, rung, 3, rung, 3);
            { V3 p = base + n * 0.05f; mb.box(p.x, p.z, wdt + 0.03f, 0.04f, atan2f(n.x, n.z), ty - 0.06f, ty, steel, 3, steel, 3); }
            const V3 st = wall + n * 0.42f; ladders.push_back({ st.x, st.z, n.x, n.z, y0, top }); }
        V3 post = e + side * 3.2f; building(post.x, post.z, 0.6f, 0.6f, yaw, 5.4f, true, V3(0.45f, 0.50f, 0.55f), 3);
        lane(s - dir * 70, s + dir * 85, 12);
        addKey(V3(e.x, 3.9f, e.z), "pier", s - dir * 55, yaw, 18, 11, { s - dir * 24, e });
    }
    // hill top ringed by boulders; the gap faces -X
    void summit(float x, float z) {
        float sy = H(x, z);
        for (int k = 0; k < 7; k++) { float a = k * 0.9f + 0.3f; if (k == 3) continue; building(x + cosf(a) * 9.5f, z + sinf(a) * 9.5f, 2.2f, 1.8f, a * 1.7f, 2.4f + (k % 3), false, V3(0.33f, 0.31f, 0.29f), 3); }
        addExcl(x, z, 17); lane(V3(x - 85, 0, z + 2), V3(x, 0, z), 9);
        addKey(V3(x, sy + 1.4f, z), "summit", V3(x - 72, 0, z + 2), (float)M_PI / 2, 14, 13, { V3(x - 15, 0, z + 1.3f), V3(x, 0, z) });
    }
    // deck, railings and piers for the bridge whose middle is sample j
    void bridge(int j) {
        V3 conc(0.50f, 0.49f, 0.47f), dark(0.30f, 0.30f, 0.32f); const int SP = BR_SPAN + 6;
        for (int d = -SP; d < SP; d += 6) {
            const TS& a = ts[(j + d + n) % n], & b = ts[(j + d + 6 + n) % n]; float dx = b.x - a.x, dz = b.z - a.z, L = sqrtf(dx * dx + dz * dz), yaw = atan2f(dx, dz), ca = cosf(yaw), sa = sinf(yaw);
#ifdef FCF_XENOS_CULL
            int oldTag = setCellTag(mb, (a.x + b.x) * 0.5f, (a.z + b.z) * 0.5f);
#endif
            Ramp r = { a.x, a.z, ca, sa, L, ROADW + 0.7f, a.y, b.y - a.y }; r.thick = 1.1f; ramps.push_back(r);
            float mx = (a.x + b.x) / 2, mz = (a.z + b.z) / 2, lo = std::min(a.y, b.y), hi = std::max(a.y, b.y);
            if (abs(d + 3) <= BR_SPAN) mb.box(mx, mz, ROADW + 0.7f, L / 2 + 0.05f, yaw, lo - 1.0f, lo - 0.12f, conc, 3, dark, 3);
            for (int sd = -1; sd <= 1; sd += 2) {
                float x = mx + ca * sd * (ROADW + 1.0f), z = mz - sa * sd * (ROADW + 1.0f);
                mb.box(x, z, 0.3f, L / 2 + 0.05f, yaw, lo - 1.0f, hi + 0.95f, conc, 3, conc, 3); addBox(x, z, 0.3f, L / 2, yaw, lo - 1.2f, hi + 1.0f);
            }
#ifdef FCF_XENOS_CULL
            mb.cellTag = oldTag;
#endif
        }
        for (int d : { -BR_SPAN + 2, -20, 20, BR_SPAN - 2 }) {
            const TS& s = ts[(j + d + n) % n]; float yaw = atan2f(s.tx, s.tz), y0 = H(s.x, s.z) - 2;
#ifdef FCF_XENOS_CULL
            int oldTag = setCellTag(mb, s.x, s.z);
#endif
            mb.box(s.x, s.z, ROADW - 0.5f, 0.9f, yaw, y0, s.y - 0.9f, conc, 3, conc, 3); addBox(s.x, s.z, ROADW - 0.5f, 0.9f, yaw, y0, s.y - 0.9f);
#ifdef FCF_XENOS_CULL
            mb.cellTag = oldTag;
#endif
        }
    }
    // ---- city grid: building lots are GRID m apart, with a backstreet on every line half-way between them ----
    static constexpr float FRONT0 = 17.6f, LANE0 = 41, LANE1 = 47;   // 3.6.10.70 fronts of the row along the road; the service lane behind it (metres from the road's middle)
    int frontN = 0;   // (tests) buildings in those rows
    static constexpr float GRID = 27, GRID0 = -660, ALLEY = 4, LOT = 8.2f;      // ALLEY: half-width kept clear of buildings; LOT: half-size of a building (kerb is 9.6 m from the lot centre)
    std::vector<float> keyLot;                                                  // x0, z0, x1, z1: the warehouse's plot, paved as one yard
    bool inKeyLot(float x, float z) const { return keyLot.size() == 4 && x >= keyLot[0] && x <= keyLot[2] && z >= keyLot[1] && z <= keyLot[3]; }
    static float alleyLine(int k) { return GRID0 + GRID * (k + 0.5f); }        // centre line number k (the same in x and z)
    // 3.6.10.70 every third backstreet goes on through the row along the road and meets it: a side street (the rest end
    // at the service lane). The same rule as the terrain shader's (mod(floor((v + 660) / 27), 3) == 1)
    static bool throughLine(float v) { int k = (int)floorf((v - GRID0) / GRID); return ((k % 3) + 3) % 3 == 1; }
    static bool sideStreet(float x, float z) { return (alleyDist(x) < ALLEY + 0.6f && throughLine(x)) || (alleyDist(z) < ALLEY + 0.6f && throughLine(z)); }
    static float alleyDist(float v) { float c = fmodf(v - GRID0, GRID); if (c < 0) c += GRID; return fabsf(c - GRID * 0.5f); }   // distance from v to the nearest centre line
    // where the terrain shader paves town: right up to the main road's kerb (cityGround's backstreets stop short of it,
    // in the shader: see vUV.y on the terrain)
    // 6.9.3 metres from a spot to the nearest building's wall, 12 if none is so near: the buildings the paving is laid round (scene.h's ground
    // map: not posts, rooftop walks or a bunker), measured as it measures them
    float toBuilding(float x, float z) const {
        float best = 12; int i0 = (int)clampf((x - best + HALF) / GCELL, 0, GCN - 1), i1 = (int)clampf((x + best + HALF) / GCELL, 0, GCN - 1), j0 = (int)clampf((z - best + HALF) / GCELL, 0, GCN - 1), j1 = (int)clampf((z + best + HALF) / GCELL, 0, GCN - 1);
        for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) for (int k : grid[j * GCN + i]) { const Box& b = boxes[k]; if (b.top - b.y0 < 2.5f || b.hx < 1.0f || b.hz < 1.0f) continue;
            const float dx = x - b.cx, dz = z - b.cz, lx = std::max(fabsf(dx * b.ca - dz * b.sa) - b.hx, 0.0f), lz = std::max(fabsf(dx * b.sa + dz * b.ca) - b.hz, 0.0f), d2 = lx * lx + lz * lz; if (d2 >= best * best || b.y0 > H(b.cx, b.cz) + 3.0f || nearShaft(b.cx, b.cz)) continue; best = sqrtf(d2); }
        return best; }
    // Grass: is this spot grass (not road, shoulder, paving, sand, rock or water)? col: the ground's colour there.
    // mow: 1 in the fields, about half on the verge between the kerb and the promenade in town (kept short)
    bool grassAt(float x, float z, V3& col, float& y, float* mow = nullptr) const {
        if (flat || space || desert() || icy() || fabsf(x) > HALF - 8 || fabsf(z) > HALF - 8) return false;
        y = H(x, z); float d = RD(x, z); if (y < 2.3f || d < ROADW + 1.3f || excluded(x, z, 3) || (!shoreD.empty() && sampleGrid(shoreD, x, z) < BEACH + 3)) return false;
        for (size_t q = 0; q + 11 <= zones.size(); q += 11) { const float* Z = &zones[q]; float dx = x - Z[0], dz = z - Z[2]; if (fabsf(dx) > Z[3] + Z[4] + 0.5f || fabsf(dz) > Z[3] + Z[4] + 0.5f) continue;   // (4.4 not in a room)
            if (fabsf(dx * Z[7] + dz * Z[8]) < Z[3] + 0.3f && fabsf(dx * Z[9] + dz * Z[10]) < Z[4] + 0.3f) return false; }
        bool verge = false;
        if (city(x, z) && nearBuilt(x, z)) { if (d > 12.7f || !pavedGround(x, z) || !openStrip(x, z)) return false; verge = true; }   // in town: only the verge along the main road
        else if (d < ROADW + 6.5f) return false;                                                                   // out of town: the gravel shoulder
        // 6.9.3 (the user: "grass grows through pavers"): the paving runs 6.5 m out from a building, 8.5 in town and up to 11 along its
        // streets; the grass had kept 3 clear. A little more than that, as the mow map's edge is a metre soft
        if (!verge) { const float w = toBuilding(x, z); if (w < 7.6f || (w < 11.7f && (city(x, z) || city(x + 4, z) || city(x - 4, z) || city(x, z + 4) || city(x, z - 4)))) return false; }
        float sx = H(x + 1.5f, z) - H(x - 1.5f, z), sz = H(x, z + 1.5f) - H(x, z - 1.5f); if (sx * sx + sz * sz > 1.1f) return false;   // steeper than about 19 degrees: rock
        float nz = fbm(x * 0.02f, z * 0.02f, 3); col = V3(0.20f, 0.36f, 0.12f) * (1 - nz) + V3(0.42f, 0.40f, 0.18f) * nz; if (mow) *mow = verge ? 0.5f : 1.0f; return true;
    }
    // 6.8 how tall the grass stands at a spot, in metres (0: none): short by the road and in town, knee high in the fields, and in places
    // tall enough to hide in (game/meadow.h draws it so; the bots' eyes go by it too)
    float grassTall(float x, float z) const {
        V3 c; float y, mow = 1; if (!grassAt(x, z, c, y, &mow)) return 0; if (mow < 0.9f) return 0.16f; const float edge = clampf((RD(x, z) - ROADW - 6) / 7, 0, 1), n = vnoise(x * 0.034f + 7, z * 0.034f), m = vnoise(x * 0.13f, z * 0.13f);
        const float deep = clampf((n - 0.52f) / 0.16f, 0, 1); return (0.24f + 0.20f * m + 0.62f * deep * deep * (3 - 2 * deep)) * (0.35f + 0.65f * edge);
    }
    // one tuft: blades leaning apart, dark at the root and light at the tip, lit like the ground under it. k: a number
    // for this tuft, which fixes its shape. Plain colour (material 3). mode 0: one flat triangle a blade, normal up
    // (Xbox 360: baked into the world, no sway). 1: each blade bends over in two steps (three triangles). 2: flat, for
    // far away. In 1 and 2 the grass program draws it: u = how far up the blade a corner is, v = a number of the
    // blade's own, and the normal holds the corner's offset from the tuft's root (the program shrinks blades with
    // distance by it, and lights them with a normal of its own: straight up)
    static void grassTuft(MB& m, V3 p, V3 col, uint32_t k, float size, int mode, int blades = 3) {
        auto rnd = [&k] { k = k * 1664525u + 1013904223u; return (k >> 8) / 16777216.0f; };
        V3 root = p + V3(0, -0.04f, 0); auto N = [&](V3 v) { return mode ? v - root : V3(0, 1, 0); };
        for (int b = 0; b < blades; b++) {
            float a = rnd() * 6.2832f, h = size * (0.30f + 0.38f * rnd()), w = size * (0.07f + 0.05f * rnd()) * (mode == 2 ? 1.5f : 1.0f), lean = size * (0.10f + 0.22f * rnd());
            V3 dir(sinf(a), 0, cosf(a)), side(dir.z, 0, -dir.x), base = root + dir * (size * 0.12f * rnd()); float t = 0.85f + 0.3f * rnd(), ph = rnd() * 6.2832f;
            V3 c0 = col * (0.78f * t), c1 = (col * 1.4f + V3(0.06f, 0.08f, 0.01f)) * t, tip = base + dir * lean + V3(0, h, 0), l = base - side * w, r = base + side * w;
            unsigned i = m.add(l, N(l), c0, 0, ph, 3); m.add(r, N(r), c0, 0, ph, 3);
            if (mode == 1) {
                V3 mid = base + dir * (lean * 0.28f) + V3(0, h * 0.58f, 0), cm = c0 * 0.45f + c1 * 0.55f, ml = mid - side * (w * 0.62f), mr = mid + side * (w * 0.62f);   // (most of the lean is in the top half: a blade bending over)
                m.add(ml, N(ml), cm, 0.34f, ph, 3); m.add(mr, N(mr), cm, 0.34f, ph, 3); m.add(tip, N(tip), c1, 1, ph, 3);
                unsigned q[9] = { i, i + 1, i + 2, i + 1, i + 3, i + 2, i + 2, i + 3, i + 4 }; for (unsigned v : q) m.idx.push_back(v);
            } else { m.add(tip, N(tip), c1, mode ? 1.0f : 0.0f, mode ? ph : 0.0f, 3); m.idx.push_back(i); m.idx.push_back(i + 1); m.idx.push_back(i + 2); }
#ifdef FCF_XENOS_CULL
            for (int n = mode == 1 ? 3 : 1; n > 0; n--) m.triTags.push_back(m.cellTag);
#endif
        }
    }
    // the tufts of one square of ground (x0, z0, side long), a jittered grid `step` apart, thinned in patches
    int grassSquare(MB& m, float x0, float z0, float side, float step, float size, int mode, float maxRD = 1e9f, int blades = 3) const {
        int n = (int)(side / step), made = 0;
        for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) {
            float gx = x0 + i * step, gz = z0 + j * step; uint32_t k = (uint32_t)((int)floorf(gx * 8) * 73856093) ^ (uint32_t)((int)floorf(gz * 8) * 19349663) ^ (def->seed * 83492791u);
            auto rnd = [&k] { k = k * 1664525u + 1013904223u; return (k >> 8) / 16777216.0f; };
            float x = gx + rnd() * step, z = gz + rnd() * step, thin = rnd();
            V3 c; float y, mow = 1; if (!grassAt(x, z, c, y, &mow) || RD(x, z) > maxRD) continue;
            if (mow > 0.9f && thin > 0.35f + 0.9f * vnoise(x * 0.11f, z * 0.11f)) continue;   // patchy in the fields; the verge is a lawn
            float sz2 = size * mow;
            grassTuft(m, V3(x, y, z), c, k, sz2 * (0.8f + 0.5f * rnd()), mode, blades); made++;
        }
        return made;
    }
    // 5.0 (the user: "the terrain needs to look like its naturally there, not bits of different landscape everywhere"): the
    // town's ground (paving, the backstreets, the service lane, the promenade, short grass) only where buildings really
    // stand, within 34 m of one; the rest of the town's blocks are the island's own fields. Made once the buildings are up
    std::vector<uint8_t> builtNear;
    void findBuilt() {
        builtNear.assign(GN * GN, 0);
        for (const Box& b : boxes) { if (b.top - b.y0 < 4 || std::max(b.hx, b.hz) < 2.5f) continue; const float R = 34 + std::max(b.hx, b.hz); int ci = (int)((b.cx + HALF) / CELL), cj = (int)((b.cz + HALF) / CELL), r = (int)(R / CELL) + 1;
            for (int j = std::max(0, cj - r); j <= std::min(GN - 1, cj + r); j++) for (int i = std::max(0, ci - r); i <= std::min(GN - 1, ci + r); i++) { float dx = -HALF + i * CELL - b.cx, dz = -HALF + j * CELL - b.cz; if (dx * dx + dz * dz < R * R) builtNear[j * GN + i] = 1; } }
    }
    bool nearBuilt(float x, float z) const { if (builtNear.empty()) return true; int i = (int)clampf(roundf((x + HALF) / CELL), 0, GN - 1), j = (int)clampf(roundf((z + HALF) / CELL), 0, GN - 1); return builtNear[j * GN + i] != 0; }
    bool pavedGround(float x, float z) const { return !nearShaft(x, z) && city(x, z) && RD(x, z) > ROADW + 0.4f && H(x, z) > 1.5f && !excludedRaw(x, z, 4) && !beach(x, z); }   // (5.0 the town's paving runs up to a course crossing it: no hole in it)
    bool cityGround(float x, float z) const { return city(x, z) && RD(x, z) > ROADW + 8 && H(x, z) > 1.5f && !excluded(x, z, 4); }   // where the terrain shader paves blocks and backstreets
    // The open strip along the main road: nearby lots and backstreets become a grass verge and brick promenade.
    bool openStrip(float x, float z) const { return RD(x, z) < FRONT0 + 0.4f; }   // 3.6.10.70 up to the fronts of the row along the road (it was the grid's first lots, so its edge stepped)
    // the warehouse with the fifth key: door at local (0,0) facing -Z, th = the heading you drive in on. Its roller door is up.
    void warehouse(float cx, float cz, float th, float floorY, V3 from) {
        float ca = cosf(th), sa = sinf(th); auto P = [&](float lx, float lz) { return V3(cx + ca * lx + sa * lz, 0, cz - sa * lx + ca * lz); };
#ifdef FCF_XENOS_CULL
        int oldTag = setCellTag(mb, cx, cz);
#endif
        flatten(P(0, -14), P(0, 27), floorY, 17, 27); V3 c = P(0, 13); float g = H(c.x, c.z), top = g + 9;
        V3 wall(0.46f, 0.30f, 0.22f), steel(0.40f, 0.44f, 0.50f), yel(0.95f, 0.72f, 0.05f), dark(0.16f, 0.16f, 0.18f), lampc(1.0f, 0.62f, 0.25f), q;
        q = P(-11.75f, 12.9f); building(q.x, q.z, 0.75f, 13.65f, th, top, true, wall); q = P(11.75f, 12.9f); building(q.x, q.z, 0.75f, 13.65f, th, top, true, wall);
        q = P(0, 25.8f); building(q.x, q.z, 12.5f, 0.75f, th, top, true, wall);
        q = P(-8.6f, 0); building(q.x, q.z, 3.9f, 0.75f, th, top, true, wall); q = P(8.6f, 0); building(q.x, q.z, 3.9f, 0.75f, th, top, true, wall);
        { V3 rc = P(0, 12.9f); mb.box(rc.x, rc.z, 12.6f, 13.8f, th, top, top + 0.5f, dark, 3, dark, 3); }                                    // roof (no collider: the car is never up there)
        q = P(0, 0); mb.box(q.x, q.z, 4.7f, 0.75f, th, g + 5.4f, top, wall, 3, wall, 3);                             // wall over the doorway
        q = P(0, 0.2f); mb.box(q.x, q.z, 4.6f, 0.12f, th, g + 4.3f, g + 5.4f, steel, 3, steel, 3);                    // the roller door, rolled up
        q = P(0, -0.9f); mb.box(q.x, q.z, 5.4f, 0.15f, th, g + 5.4f, g + 6.1f, yel, 3, yel, 3);
        for (int k = -1; k <= 1; k += 2) { q = P(k * 5.05f, -0.9f); mb.box(q.x, q.z, 0.35f, 0.15f, th, g - 1, g + 5.4f, yel, 3, yel, 3); }
        for (int k = -1; k <= 1; k += 2) { q = P(k * 5.5f, 12.5f); mb.box(q.x, q.z, 0.25f, 10, th, top - 0.45f, top - 0.2f, V3(1.0f, 0.86f, 0.62f), 6, V3(1.0f, 0.86f, 0.62f), 6); }   // strip lights
        q = P(0, -1.05f); mb.box(q.x, q.z, 2.2f, 0.12f, th, g + 6.4f, g + 6.9f, lampc, 6, lampc, 6);                 // the lamp over the door: the same orange as the lamps down its backstreet
        q = P(-6.5f, 19); building(q.x, q.z, 2.0f, 2.0f, th + 0.25f, 2.3f, false, V3(0.55f, 0.42f, 0.22f), 3); q = P(6.5f, 9); building(q.x, q.z, 2.2f, 1.6f, th - 0.3f, 1.9f, false, V3(0.20f, 0.36f, 0.55f), 3);
        { V3 f0 = P(-11, 0.75f), f1 = P(11, 0.75f), f2 = P(11, 25.05f), f3 = P(-11, 25.05f), fc(0.34f, 0.34f, 0.35f); f0.y = f1.y = f2.y = f3.y = g + 0.05f; mb.quad(f0, f1, f2, f3, fc, 3); }   // concrete floor
        V3 k = P(0, 19); addExcl(c.x, c.z, 8);
        addKey(V3(k.x, g + 1.3f, k.z), "garage", from, th, 10, (len(P(0, 0) - from) + 30) / 10 + 4, { P(0, -6), P(0, 8), k });
#ifdef FCF_XENOS_CULL
        mb.cellTag = oldTag;
#endif
    }
    // a line of orange lamps on both sides of a backstreet from a to b: follow them to the warehouse
    void lampTrail(V3 a, V3 b) {
        bool wasSmall = smallMode; smallMode = true;
#ifdef FCF_XENOS_CULL
        int oldTag = smallMb.cellTag;
#endif
        V3 d = norm(b - a), sd(d.z, 0, -d.x), pc(0.22f, 0.22f, 0.24f), lampc(1.0f, 0.62f, 0.25f); float L = len(b - a), yaw = atan2f(d.x, d.z); int n = 0;
        for (float e = 4; e < L - 3; e += 9, n++) {
            V3 p = a + d * e + sd * ((n & 1 ? 1 : -1) * 3.55f); float y = H(p.x, p.z); if (RD(p.x, p.z) < ROADW + 3) continue;
#ifdef FCF_XENOS_CULL
            geometry().cellTag = worldCell(p.x, p.z);
#endif
            geometry().box(p.x, p.z, 0.08f, 0.08f, yaw, y - 0.5f, y + 4.6f, pc, 3, pc, 3); V3 h = p - sd * ((n & 1 ? 1 : -1) * 0.5f); geometry().box(h.x, h.z, 0.5f, 0.16f, yaw + (float)M_PI / 2, y + 4.5f, y + 4.66f, lampc, 6, lampc, 6);
        }
        smallMode = wasSmall;
#ifdef FCF_XENOS_CULL
        smallMb.cellTag = oldTag;
#endif
    }
    // The fifth key. In town: the warehouse stands across the end of a backstreet that starts at the main road, a few blocks in.
    // (i0 picks where round the lap to start looking.) Where there is no town to speak of it stands beside the road instead.
    void garage(int i0) {
        static const int DX[4] = { 0, 0, 1, -1 }, DZ[4] = { 1, -1, 0, 0 };
        for (int blocks = 2; blocks <= 4; blocks++) for (int tr = 0; tr < n; tr += 9) {
            const TS& s = ts[(i0 + tr) % n]; int si = (i0 + tr) % n; if (s.br || si < 100 || si > n - 100) continue;
            for (int dk = 0; dk < 4; dk++) {
                V3 dir((float)DX[dk], 0, (float)DZ[dk]), side(dir.z, 0, -dir.x); if (fabsf(s.tx * dir.x + s.tz * dir.z) > 0.6f) continue;   // the backstreet should leave the road, not run along it
                // the backstreet whose centre line passes this bit of road, and its first crossing at least 22 m from the road centre
                bool ax = DX[dk] != 0; int sg = DX[dk] + DZ[dk]; float along = ax ? s.x : s.z, across = ax ? s.z : s.x;
                float line = alleyLine((int)floorf((across - GRID0) / GRID)); if (fabsf(line - across) > 5) continue;
                float t = (along + sg * 22.0f - GRID0) / GRID - 0.5f, start = alleyLine(sg > 0 ? (int)ceilf(t) : (int)floorf(t));
                V3 m = ax ? V3(along, 0, line) : V3(line, 0, along), a = ax ? V3(start, 0, line) : V3(line, 0, start);
                V3 door = a + dir * (GRID * blocks - ALLEY);                    // the door stands where the street would have met its next crossing
                bool ok = true; float mn = 1e9f, mx = -1e9f;
                for (float e = 0; e <= GRID * blocks + 30 && ok; e += 4.5f) for (float l = -13.5f; l <= 13.5f; l += 4.5f) {
                    if (fabsf(l) > 5 && e < GRID * blocks - 8) continue;       // the street itself, then the whole plot
                    V3 q = a + dir * e + side * l; float hh = H(q.x, q.z); mn = std::min(mn, hh); mx = std::max(mx, hh);
                    if (!city(q.x, q.z) || hh < 3.2f || excluded(q.x, q.z, 16) || RD(q.x, q.z) < std::min(ROADW + 9 + e * 0.8f, 46.0f)) ok = false;
                }
                if (!ok || mx - mn > 6.5f) continue;
                lane(m + dir * (ROADW + 3), door - dir * 2, 3);   // (3.6.10.70 the street to it stays open through the row of buildings along the road)
                lampTrail(m + dir * (ROADW + 3), door); warehouse(door.x, door.z, atan2f(dir.x, dir.z), NAN, a); keyStreet = { a.x, a.z, door.x, door.z };
                {   // its plot: from the door to the kerb of the next cross street, and out to the kerbs of the two parallel streets. No street is painted inside it.
                    V3 p0 = door - dir * 0.1f - side * 23.1f, p1 = door + dir * 27.1f + side * 23.1f; keyLot = { std::min(p0.x, p1.x), std::min(p0.z, p1.z), std::max(p0.x, p1.x), std::max(p0.z, p1.z) };
                }
                return;
            }
        }
        for (int tr = 0; tr < n; tr += 15) for (int sd = -1; sd <= 1; sd += 2) {     // no town: a level plot beside the road
            int i = (i0 + tr) % n; const TS& s = ts[i]; if (s.curv > 0.004f || s.br || i < 80 || i > n - 80) continue;
            V3 dir(s.tz * sd, 0, -s.tx * sd); float th = atan2f(dir.x, dir.z), ca = cosf(th), sa = sinf(th), cx = s.x + dir.x * 44, cz = s.z + dir.z * 44;
            auto P = [&](float lx, float lz) { return V3(cx + ca * lx + sa * lz, 0, cz - sa * lx + ca * lz); };
            bool ok = true; float mn = 1e9f, mx = -1e9f;
            for (float lz = -30; lz <= 36; lz += 6) for (float lx = -18; lx <= 18; lx += 6) { V3 q = P(lx, lz); float hh = H(q.x, q.z); mn = std::min(mn, hh); mx = std::max(mx, hh); if (RD(q.x, q.z) < 44 + lz - 10) ok = false; }
            V3 c = P(0, 14); if (!ok || mn < 3.5f || mx - mn > 5 || excluded(c.x, c.z, 42)) continue;
            lane(P(0, -40), P(0, 0), 10); warehouse(cx, cz, th, s.y, P(0, -24));
            return;
        }
    }
    // ---- the undersea tunnel ----
    // the road's profile: between a and b it eases down to the depth and back up (a cosine ease over the first and last
    // 36%: no steeper than about 12%), then every sample below 0.8 m is in the tube
    void applyTunnel() {
        tuns.clear(); useTun(-1); glassV.clear(); for (TS& t : ts) t.tun = false;
        const std::vector<float>& tdAll = def->tunnel; if (tdAll.size() < 5 || flat) return;
        for (size_t q = 0; q + 4 < tdAll.size(); q += 5) {
            const float* td = &tdAll[q]; tunA = tunB = glassA = glassB = -1;
            int a = (int)(td[0] * n), b = (int)(td[1] * n); if (a <= 0 || b <= a || b >= n || inTun(a, 40) || inTun(b, 40)) continue;
            for (int i = a; i <= b; i++) { float u = (float)(i - a) / (b - a), w = smooth(0, 0.36f, u) * (1 - smooth(0.64f, 1, u)); ts[i].y = lerpf(ts[i].y, td[2], w); }
            for (int i = a; i <= b; i++) if (ts[i].y < 0.8f) { if (tunA < 0) tunA = i; tunB = i; ts[i].tun = true; }
            if (tunA < 0) continue;
            // the glass: everywhere the sea is outside it, from the shoreline to the shoreline (the natural ground under the tube
            // below the sea). Near the shores the arch stands up out of the water, and the glass shows the waterline climbing it
            // as you go under. Under land it is concrete. td[3], td[4] are kept for the record but no longer limit it
            for (int i = tunA; i <= tunB; i++) if (baseHeight(ts[i].x, ts[i].z) < -0.5f) { if (glassA < 0) glassA = i; glassB = i; }
            if (glassB - glassA < 40) glassA = glassB = -1;
            tuns.push_back({ tunA, tunB, glassA, glassB });
        }
        useTun(0);
    }
    // the tube: round. A low concrete wall each side (the sill), then one arch (half an ellipse) over the road, concrete
    // with strip lights, or in the glass stretch all glass (its window joins are drawn by the glass shader). Inside and outside faces; portals
    // with a headwall round each mouth. Its walls are solid (boxes every 8 m)
    void buildTube() { for (int k = 0; k < (int)tuns.size(); k++) { useTun(k); buildOneTube(); } useTun(0); }
    void buildOneTube() {
        const std::vector<TS>& ts = curTun();   // (the loop's samples, or a shortcut's)
        const V3 CIN(0.60f, 0.59f, 0.57f), COUT(0.40f, 0.42f, 0.43f), LAMP(1.0f, 0.92f, 0.75f);
        auto P = [&](const TS& t, float x, float y) { return V3(t.x + t.tz * x, t.y + y, t.z - t.tx * x); };
        auto arc = [&](int k, float grow, float& x, float& y) { float th = 3.14159265f * k / TUBE_ARC; x = (TUBE_W + grow) * cosf(th); y = TUBE_SILL + (TUBE_TOP - TUBE_SILL + grow) * sinf(th); };
        auto glassy = [&](int i) { return glassA >= 0 && i >= glassA && i < glassB; };
        auto gv = [&](V3 p, float u, float v) { float d[11] = { p.x, p.y, p.z, u, v, 1, 1, 1, 1, std::max(0.0f, -p.y), 0 }; glassV.insert(glassV.end(), d, d + 11); };
        const int ST = 4;   // 4 m segments: the tunnels run nearly straight, and the glass is streamed every frame it is in view
        for (int i = tunA; i < tunB; i += ST) {
            int k2 = std::min(i + ST, tunB); const TS& a = ts[i], & b = ts[k2]; bool gl = glassy(i);
            const V3 SILL(0.36f, 0.47f, 0.54f), SILLO(0.24f, 0.33f, 0.38f);   // under the glass the sills take the sea's light: a cool blue-grey
            for (int sd = -1; sd <= 1; sd += 2) {   // the sills: concrete, inside and out, and their top
                float x = sd * TUBE_W, ox = sd * (TUBE_W + TUBE_TH);
                mb.quad(P(a, x, 0), P(b, x, 0), P(b, x, TUBE_SILL), P(a, x, TUBE_SILL), gl ? SILL : CIN, 3);
                mb.quad(P(b, ox, -0.6f), P(a, ox, -0.6f), P(a, ox, TUBE_SILL), P(b, ox, TUBE_SILL), gl ? SILLO : COUT, 3);
                mb.quad(P(a, x, TUBE_SILL), P(b, x, TUBE_SILL), P(b, ox, TUBE_SILL), P(a, ox, TUBE_SILL), gl ? SILL * 0.85f : CIN, 3);   // the sill's top, under the glass
            }
            for (int k = 0; k < TUBE_ARC; k++) {   // the arch, facet by facet
                float x0, y0, x1, y1, ox0, oy0, ox1, oy1; arc(k, 0, x0, y0); arc(k + 1, 0, x1, y1); arc(k, TUBE_TH, ox0, oy0); arc(k + 1, TUBE_TH, ox1, oy1);
                if (gl) { float v0 = (float)k / TUBE_ARC, v1 = (float)(k + 1) / TUBE_ARC, u0 = (float)i, u1 = (float)k2;
                    V3 g0 = P(a, x0, y0), g1 = P(b, x0, y0), g2 = P(b, x1, y1), g3 = P(a, x1, y1);
                    gv(g0, u0, v0); gv(g1, u1, v0); gv(g2, u1, v1); gv(g0, u0, v0); gv(g2, u1, v1); gv(g3, u0, v1); continue; }
                mb.quad(P(a, x0, y0), P(b, x0, y0), P(b, x1, y1), P(a, x1, y1), CIN, 3);
                mb.quad(P(b, ox0, oy0), P(a, ox0, oy0), P(a, ox1, oy1), P(b, ox1, oy1), COUT, 3);
            }
            if (!gl) for (int sd = -1; sd <= 1; sd += 2) {   // strip lights along each side of the arch
                float x0, y0, x1, y1; arc(sd > 0 ? 3 : TUBE_ARC - 3, -0.03f, x0, y0); arc(sd > 0 ? 4 : TUBE_ARC - 4, -0.03f, x1, y1);
                V3 m0 = P(a, x0 + (x1 - x0) * 0.35f, y0 + (y1 - y0) * 0.35f), m1 = P(b, x0 + (x1 - x0) * 0.35f, y0 + (y1 - y0) * 0.35f), n0 = P(a, x0 + (x1 - x0) * 0.6f, y0 + (y1 - y0) * 0.6f), n1 = P(b, x0 + (x1 - x0) * 0.6f, y0 + (y1 - y0) * 0.6f);
                mb.quad(m0, m1, n1, n0, LAMP, 6);
            }
            if ((i - tunA) % 8 == 0) for (int sd = -1; sd <= 1; sd += 2) {   // the walls are solid
                int m = std::min(i + 4, tunB); const TS& c = ts[m]; V3 w = P(c, sd * (TUBE_W + TUBE_TH * 0.5f), 0);
                addBox(w.x, w.z, TUBE_TH * 0.5f + 0.3f, 4.4f, atan2f(c.tx, c.tz), c.y - 1.0f, c.y + TUBE_TOP + TUBE_TH);
            }
        }
        for (int end = 0; end < 2; end++) {   // the portals: a solid headwall round each mouth, 1.6 m thick, the arch lined through it
            const TS& t = ts[end ? tunB : tunA]; float fx = end ? 1.0f : -1.0f; V3 f(t.tx * fx, 0, t.tz * fx);   // f: out of the tunnel
            const float HW2 = TUBE_W + 5.0f, HT = TUBE_TOP + 2.4f, D = 1.6f;
            for (int face = 0; face < 2; face++) {   // the outer face (in front of the mouth) and the back (over the tube)
                float o = face ? -D : 0.05f; auto Q = [&](float x, float y) { return P(t, x, y) + f * o; };
                for (int k = 0; k < TUBE_ARC; k++) { float x0, y0, x1, y1; arc(k, 0, x0, y0); arc(k + 1, 0, x1, y1);
                    if (face) mb.quad(Q(x1, y1), Q(x0, y0), Q(x0, HT), Q(x1, HT), COUT, 3); else mb.quad(Q(x0, y0), Q(x1, y1), Q(x1, HT), Q(x0, HT), COUT, 3); }
                if (face) { mb.quad(Q(HW2, 0), Q(TUBE_W, 0), Q(TUBE_W, HT), Q(HW2, HT), COUT, 3); mb.quad(Q(-TUBE_W, 0), Q(-HW2, 0), Q(-HW2, HT), Q(-TUBE_W, HT), COUT, 3); }
                else { mb.quad(Q(TUBE_W, 0), Q(HW2, 0), Q(HW2, HT), Q(TUBE_W, HT), COUT, 3); mb.quad(Q(-HW2, 0), Q(-TUBE_W, 0), Q(-TUBE_W, HT), Q(-HW2, HT), COUT, 3); }
            }
            auto F = [&](float x, float y) { return P(t, x, y) + f * 0.05f; }; auto B = [&](float x, float y) { return P(t, x, y) - f * D; };
            for (int k = 0; k < TUBE_ARC; k++) { float x0, y0, x1, y1; arc(k, 0, x0, y0); arc(k + 1, 0, x1, y1); mb.quad(F(x1, y1), F(x0, y0), B(x0, y0), B(x1, y1), CIN, 3); }   // the arch's lining
            for (int sd = -1; sd <= 1; sd += 2) { float x = sd * TUBE_W; mb.quad(F(x, 0), F(x, TUBE_SILL), B(x, TUBE_SILL), B(x, 0), CIN, 3);                      // the sills' ends
                float e = sd * HW2; mb.quad(F(e, -0.6f), B(e, -0.6f), B(e, HT), F(e, HT), COUT, 3); }                                                                 // the two ends
            mb.quad(F(-HW2, HT), F(HW2, HT), B(HW2, HT), B(-HW2, HT), COUT * 1.15f, 3);                                                                               // the top
            for (int sd = -1; sd <= 1; sd += 2) mb.quad(F(sd * (TUBE_W + 0.6f), HT - 1.4f) + f * 0.02f, F(sd * (TUBE_W + 4.2f), HT - 1.4f) + f * 0.02f, F(sd * (TUBE_W + 4.2f), HT - 0.5f) + f * 0.02f, F(sd * (TUBE_W + 0.6f), HT - 0.5f) + f * 0.02f, V3(0.95f, 0.65f, 0.05f), 5);   // hazard bands
        }
    }
    // the sea's surface: one big sheet, but with a hole wherever the tube's inside reaches up through the waterline
    // (near its ends, where the road is less than the tube's height under the sea), or the sea would show inside it.
    // There the sheet is laid in 1.5 m squares and the squares over the tube's inside are left out; the roof covers them.
    // How much of the swell (shaders.h VS_WATER) the sea gets at a point: none in the shallows (it builds over the first
    // ten metres of depth), none over a tunnel's patch of sea (it fades in over 14 m round it), none far out (past 650 m,
    // gone by 800: the fine mesh ends there). The sea mesh carries it in each vertex's colour; game.cpp seaY uses it too
    std::vector<float> patch;   // the tunnels' patches: x0 x1 z0 z1 each
    // 2.9.9.16 the swell's size here: none at the shore, full a little out, and growing the further it is from land (to 2.6
    // times, 700 m out), so out to sea it heaves; it dies away only at the edge of the moving sheet (SEA_FAR)
    std::vector<float> landD; static constexpr float LD_CELL = 25, SEA_FAR = 2000; static constexpr int LD_N = 2 * (int)(SEA_FAR / LD_CELL) + 1;
    void buildLandD() {
        landD.assign(LD_N * LD_N, 1e9f); std::vector<int> q; q.reserve(LD_N * LD_N);
        for (int j = 0; j < LD_N; j++) for (int i = 0; i < LD_N; i++) { float x = -SEA_FAR + i * LD_CELL, z = -SEA_FAR + j * LD_CELL; if (H(x, z) > -1.0f) { landD[j * LD_N + i] = 0; q.push_back(j * LD_N + i); } }
        for (size_t h = 0; h < q.size(); h++) { int c = q[h], i = c % LD_N, j = c / LD_N;   // (breadth first: near enough to the distance, in cells)
            static const int DI[8] = { 1, -1, 0, 0, 1, 1, -1, -1 }, DJ[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
            for (int k = 0; k < 8; k++) { int a = i + DI[k], b = j + DJ[k]; if (a < 0 || b < 0 || a >= LD_N || b >= LD_N) continue; float nd = landD[c] + (k < 4 ? LD_CELL : LD_CELL * 1.4142f); if (nd < landD[b * LD_N + a]) { landD[b * LD_N + a] = nd; q.push_back(b * LD_N + a); } } }
    }
    float landDist(float x, float z) const {
        if (landD.empty()) return 0; float fx = (x + SEA_FAR) / LD_CELL, fz = (z + SEA_FAR) / LD_CELL; int i = (int)floorf(fx), j = (int)floorf(fz);
        if (i < 0 || j < 0 || i >= LD_N - 1 || j >= LD_N - 1) return 1e9f; float u = fx - i, v = fz - j; auto g = [&](int a, int b) { return std::min(landD[b * LD_N + a], 3000.0f); };
        return (g(i, j) * (1 - u) + g(i + 1, j) * u) * (1 - v) + (g(i, j + 1) * (1 - u) + g(i + 1, j + 1) * u) * v;
    }
    float rollDepthK(float x, float z) const { return clampf((-H(x, z) - 0.3f) / 1.3f, 0, 1); }   // (3.6.10.68 the rolls and the lake's swell die in shallows: full at 1.6 m, none under 30 cm; the mesh's aC.z)
    // 3.6.10.68 the swell's lee behind a shoal (the swell's way is fixed: the mesh bakes it, seaAmp)
    float swellShelter(float x, float z) const;
    float seaAmp(float x, float z) const {
        if (dry(x, z)) return 0; float a = clampf((-H(x, z) - 0.5f) / 9.5f, 0, 1) * swellShelter(x, z);
        a *= 1 + 1.6f * clampf((landDist(x, z) - 60) / 640, 0, 1);
        a *= clampf((SEA_FAR - std::max(fabsf(x), fabsf(z))) / 250, 0, 1);
        for (size_t k = 0; k + 3 < patch.size(); k += 4) { float dx = std::max(std::max(patch[k] - x, x - patch[k + 1]), 0.0f), dz = std::max(std::max(patch[k + 2] - z, z - patch[k + 3]), 0.0f); a *= clampf(sqrtf(dx * dx + dz * dz) / 14, 0, 1); }
        return a;
    }
    void seaSurface(MB& w) {
        std::vector<float> rx0, rx1, rz0, rz1; std::vector<std::pair<int, int>> runs;
        std::vector<Tun> runTun;   // (the tunnel each run belongs to)
        for (const Tun& tn : tuns) {
            const std::vector<TS>& ts = tunPath(tn);
            int s = -1;
            for (int i = tn.a; i <= tn.b + 1; i++) {
                bool in = i <= tn.b && ts[i].y > -(TUBE_TOP + TUBE_TH + 0.3f);
                if (in && s < 0) s = i;
                if (!in && s >= 0) {
                    runs.push_back({s, i - 1});
                    runTun.push_back(tn);
                    s = -1;
                }
            }
        }
        for (size_t rk = 0; rk < runs.size(); rk++) {
            auto& r = runs[rk];
            const std::vector<TS>& ts = tunPath(runTun[rk]);
            float a0 = 1e9f, a1 = -1e9f, b0 = 1e9f, b1 = -1e9f;
            for (int i = r.first; i <= r.second; i++) {
                a0 = std::min(a0, ts[i].x);
                a1 = std::max(a1, ts[i].x);
                b0 = std::min(b0, ts[i].z);
                b1 = std::max(b1, ts[i].z);
            }
            const float M = TUBE_W + 3; rx0.push_back(floorf((a0 - M) / 1.5f) * 1.5f); rx1.push_back(ceilf((a1 + M) / 1.5f) * 1.5f); rz0.push_back(floorf((b0 - M) / 1.5f) * 1.5f); rz1.push_back(ceilf((b1 + M) / 1.5f) * 1.5f);
        }
        patch.clear(); for (size_t k = 0; k < rx0.size(); k++) { patch.push_back(rx0[k]); patch.push_back(rx1[k]); patch.push_back(rz0[k]); patch.push_back(rz1[k]); }
        // the rest of the sheet, in rectangles round the patches: within 800 m a fine grid (8 m) the swell can move, beyond
        // that one flat quad each
        buildLandD();
        std::vector<float> xs = { -5000, -SEA_FAR, -800, 800, SEA_FAR, 5000 }, zs = { -5000, -SEA_FAR, -800, 800, SEA_FAR, 5000 }; for (size_t k = 0; k < rx0.size(); k++) { xs.push_back(rx0[k]); xs.push_back(rx1[k]); zs.push_back(rz0[k]); zs.push_back(rz1[k]); }
        std::sort(xs.begin(), xs.end()); std::sort(zs.begin(), zs.end());
        // (3.1 each rectangle of the sheet into its own mesh on the workers, joined on in order)
        const size_t nzs = zs.size() - 1, nrect = (xs.size() - 1) * nzs; std::vector<MB> rects(nrect);
        jobs::parallelFor((int)nrect, 1, [&](int ra, int rb) { for (int rr = ra; rr < rb; rr++) { const size_t i = rr / nzs, j = rr % nzs; MB& W_ = rects[rr];
          [&] {
            float x0 = xs[i], x1 = xs[i + 1], z0 = zs[j], z1 = zs[j + 1]; if (x1 - x0 < 0.01f || z1 - z0 < 0.01f) return; float cx = (x0 + x1) / 2, cz = (z0 + z1) / 2; bool inPatch = false;
            for (size_t k = 0; k < rx0.size(); k++) if (cx > rx0[k] && cx < rx1[k] && cz > rz0[k] && cz < rz1[k]) inPatch = true;
            if (inPatch) return;
            if (fabsf(cx) > SEA_FAR || fabsf(cz) > SEA_FAR) { W_.quad(V3(x0, 0, z0), V3(x0, 0, z1), V3(x1, 0, z1), V3(x1, 0, z0), V3(0, 1, 1), 0); return; }
            bool fine = fabsf(cx) < 800 && fabsf(cz) < 800; float cell = fine ? 8.0f : 25.0f;   // (2.9.9.16 out past 800 m: a coarser grid for the long swells; aC.y 0 there drops the short ones)
            int nx = std::max(1, (int)ceilf((x1 - x0) / cell)), nz = std::max(1, (int)ceilf((z1 - z0) / cell)); unsigned base = (unsigned)W_.v.size();
            for (int b = 0; b <= nz; b++) for (int a = 0; a <= nx; a++) { float x = x0 + (x1 - x0) * a / nx, z = z0 + (z1 - z0) * b / nz; W_.add(V3(x, 0, z), V3(0, 1, 0), V3(seaAmp(x, z), fine ? 1.0f : 0.0f, rollDepthK(x, z)), 0, 0, 0); }
            for (int b = 0; b < nz; b++) for (int a = 0; a < nx; a++) {
                unsigned i0 = base + b * (nx + 1) + a, i1 = i0 + 1, i2 = i0 + (nx + 1), i3 = i2 + 1;
                W_.idx.push_back(i0); W_.idx.push_back(i2); W_.idx.push_back(i3); W_.idx.push_back(i0); W_.idx.push_back(i3); W_.idx.push_back(i1);
#ifdef FCF_XENOS_CULL
                W_.triTags.push_back(-1); W_.triTags.push_back(-1);
#endif
            }
          }(); } });
        { std::vector<const MB*> src; for (MB& m : rects) src.push_back(&m); joinMeshes(w, src); }
        for (size_t k = 0; k < runs.size(); k++) for (float x = rx0[k]; x < rx1[k] - 0.01f; x += 1.5f) for (float z = rz0[k]; z < rz1[k] - 0.01f; z += 1.5f) {
            const std::vector<TS>& ts = tunPath(runTun[k]); float cx = x + 0.75f, cz = z + 0.75f, bd = 1e18f; int bi = runs[k].first;   // over the tube's inside? (nearest sample of the run, and the patch's own overlap)
            for (int i = std::max(runTun[k].a, runs[k].first - 20); i <= std::min(runTun[k].b, runs[k].second + 20); i++) { float dx = ts[i].x - cx, dz = ts[i].z - cz, d = dx * dx + dz * dz; if (d < bd) { bd = d; bi = i; } }
            bool inside = false; for (size_t q = 0; q < rx0.size(); q++) if (q < k && cx > rx0[q] && cx < rx1[q] && cz > rz0[q] && cz < rz1[q]) inside = true;   // (overlapping patches: laid once)
            if (inside) continue;
            // the edge: the tube's inside at the waterline (half an ellipse above the sills). Where the sea crosses the arch
            // near its crown that width changes fast along the tube, so the square is cut in 0.375 m cells, and each corner
            // is measured against its own nearest sample: the sea meets the arch in a clean line, never inside it
            auto edgeAt = [&](V3 q, float& lat) {   // the tube's half-width at the waterline beside q (0: none), and q's offset
                int b2 = bi; float d2 = 1e18f; for (int i = std::max(runTun[k].a, bi - 8); i <= std::min(runTun[k].b, bi + 8); i++) { float dx = ts[i].x - q.x, dz = ts[i].z - q.z, d = dx * dx + dz * dz; if (d < d2) { d2 = d; b2 = i; } }
                const TS& t = ts[b2]; lat = (q.x - t.x) * t.tz - (q.z - t.z) * t.tx; float hgt = -t.y, e = 0;
                if (t.tun) { if (hgt <= TUBE_SILL) e = TUBE_W; else if (hgt < TUBE_TOP) { float r = (hgt - TUBE_SILL) / (TUBE_TOP - TUBE_SILL); e = TUBE_W * sqrtf(1 - r * r); } }
                return e > 0 ? e + 0.08f : 0.0f;
            };
            float latC; float eC = edgeAt(V3(cx, 0, cz), latC);
            if (eC <= 0 && fabsf(latC) > TUBE_W + 3) { w.quad(V3(x, 0, z), V3(x, 0, z + 1.5f), V3(x + 1.5f, 0, z + 1.5f), V3(x + 1.5f, 0, z), V3(0, 1, 1), 0); continue; }
            const int NS = 4; const float cs = 1.5f / NS;
            for (int sj = 0; sj < NS; sj++) for (int si = 0; si < NS; si++) {
                float x0 = x + si * cs, z0 = z + sj * cs; V3 c[4] = { V3(x0, 0, z0), V3(x0, 0, z0 + cs), V3(x0 + cs, 0, z0 + cs), V3(x0 + cs, 0, z0) };
                float kv[4]; bool any = false, all = true; float lm; edgeAt(V3(x0 + cs * 0.5f, 0, z0 + cs * 0.5f), lm); float sd = lm >= 0 ? 1.0f : -1.0f;   // which side of the tube this cell is on: keep sd*lat >= e
                for (int q = 0; q < 4; q++) { float la, e = edgeAt(c[q], la); kv[q] = sd * la - e; if (kv[q] >= 0) any = true; else all = false; }
                if (all) { w.quad(c[0], c[1], c[2], c[3], V3(0, 1, 1), 0); continue; }
                if (!any) continue;
                std::vector<V3> poly;
                for (int q = 0; q < 4; q++) { V3 a = c[q], b = c[(q + 1) % 4]; float ka = kv[q], kb = kv[(q + 1) % 4];
                    if (ka >= 0) poly.push_back(a);
                    if ((ka >= 0) != (kb >= 0)) { float u = ka / (ka - kb); poly.push_back(a + (b - a) * u); } }
                for (size_t q = 1; q + 1 < poly.size(); q++) w.tri(poly[0], poly[q], poly[q + 1], V3(0, 1, 1), 0);   // (V3(0,..): no swell over a tunnel)
            }
        }
    }
    void decorate();
    // 6.4 two bunkers cut into the hillsides, well off the road: one near the start, one as far from it as there is. The ground is cut
    // level at the door and rises behind; concrete round a lift 3.2 m square (complex.h draws it, and its doors)
    bool nearShaft(float x, float z) const { for (const Shaft& q : shafts) { const float dx = x - q.x, dz = z - q.z, f = dx * sinf(q.yaw) + dz * cosf(q.yaw); if (dx * dx + dz * dz < 26 * 26 && f < 9) return true; } return false; }   // (grass over it, not the town's paving)
#ifdef FCF_TREES
    // 6.6 (the user: "bigger tree varietes and small forrest areas away from the cities"): a handful of woods to an island, out of town and off every
    // road, each mostly of one kind, the tallest in its middle, ferns under them; and a few giants standing alone. The PC's only
    int woods = 0;
    void forests() {
        woods = 0; if (space || flat) return; using namespace treegen; Rng r; r.s = 0x51F0A3u + (unsigned)id * 7919u + (unsigned)(def ? def->seed : 0) * 104729u; r.f(); std::vector<V3> at; const size_t had = treeList.size();
        std::unordered_map<int, std::vector<V3>> g; auto cellOf = [](float x, float z) { return (int)floorf((x + 1000) / 12) * 4096 + (int)floorf((z + 1000) / 12); }; for (const TreeSpot& t : treeList) g[cellOf(t.x, t.z)].push_back(V3(t.x, 1.6f, t.z));
        auto room = [&](float x, float z, float gap) { const int i = (int)floorf((x + 1000) / 12), j = (int)floorf((z + 1000) / 12); for (int a = i - 1; a <= i + 1; a++) for (int b = j - 1; b <= j + 1; b++) { auto it = g.find(a * 4096 + b); if (it != g.end()) for (const V3& p : it->second) { const float dx = p.x - x, dz = p.z - z, k = (gap + p.y) * 0.5f; if (dx * dx + dz * dz < k * k) return false; } } return true; };
        auto ok = [&](float x, float z, float off) { if (fabsf(x) > 715 || fabsf(z) > 715 || H(x, z) < 1.8f || HW(x, z) < 0.8f || dry(x, z) || RD(x, z) < ROADW + off || excluded(x, z, 5) || (city(x, z) && nearBuilt(x, z)) || onCourse(x, z, 3, 3, 0)) return false; for (const Shaft& s : shafts) if (hypotf(x - s.x, z - s.z) < 24) return false; for (int bi : cell(x, z)) { const Box& b = boxes[bi]; if (hypotf(x - b.cx, z - b.cz) < std::max(b.hx, b.hz) + 6) return false; } return true; };
        auto grow = [&](float x, float z, float s, int k, float close) { const float y = H(x, z); TreeSpot t = { x, y - (k == T_FERN ? 0.03f : 0.10f), z, s, r.r(0.90f, 1.10f), r.r(0, 6.2832f), r.r(0.84f, 1.14f), k, (int32_t)(r.f() * 2.999f) }; t.close = close; treeList.push_back(t); if (k == T_FERN) return; const float w = DIM[k].trunk * s; addColBox(x, z, w, w, y - 0.5f, y + 3.0f * s); g[cellOf(x, z)].push_back(V3(x, k == T_OAK ? 9.0f * s : 3.6f * s, z)); };
        static const uint8_t MIX[8][3] = { { T_REDWOOD, T_OAK, T_BIRCH }, { T_OAK, T_GUM, T_REDWOOD }, { T_REDWOOD, T_BIRCH, T_PINE }, { T_REDWOOD, T_OAK, T_BIRCH }, { T_REDWOOD, T_OAK, T_GUM }, { T_OAK, T_GUM, T_REDWOOD }, { T_BIRCH, T_REDWOOD, T_OAK }, { T_REDWOOD, T_OAK, T_BIRCH } }; const uint8_t* M = MIX[id >= 0 && id < 7 ? id : 7];
        for (int tries = 0; tries < 12000 && woods < (tries < 6000 ? 9 : tries < 9000 ? 7 : 4); tries++) { const float off = tries < 3000 ? 45.0f : tries < 6000 ? 28.0f : 15.0f, cx = r.r(-650, 650), cz = r.r(-650, 650), R = tries < 3000 ? r.r(34, 58) : r.r(25, 46); if (!ok(cx, cz, 26)) continue; if (tries < 9000) { bool town = false; for (int k = 0; k < 40 && !town; k++) { const float a = k * 2.39996f, d = (R + off) * sqrtf((k + 0.5f) / 40), x = cx + cosf(a) * d, z = cz + sinf(a) * d; town = city(x, z) && nearBuilt(x, z); for (int bi : cell(x, z)) if (boxes[bi].hx > 3 && boxes[bi].hz > 3) town = true; } if (town) continue; }   // (well clear of the streets: 45 m where an island has the room, 15 on most; on the two that are nearly all town, wherever there is open ground)
            bool far_ = true; for (const V3& p : at) far_ = far_ && hypotf(p.x - cx, p.z - cz) > 130; if (!far_) continue;
            int in = 0; for (int k = 0; k < 24; k++) { const float a = k * 2.39996f, d = R * sqrtf((k + 0.5f) / 24); in += ok(cx + cosf(a) * d, cz + sinf(a) * d, 12); } if (in < 17) continue; at.push_back(V3(cx, R, cz)); const int kind = M[woods % 3], other = M[(woods + 1) % 3]; woods++;   // (most of it on open ground)
            const float gap = kind == T_REDWOOD ? 6.2f : kind == T_OAK ? 10.5f : kind == T_BIRCH ? 4.4f : 6.0f; const int want = (int)(0.62f * R * R * 3.14159f / (gap * gap)); int n = 0;
            for (int k = 0; k < want * 6 && n < want; k++) { const float a = r.r(0, 6.2832f), u = sqrtf(r.f()), d = R * u * (1 + 0.16f * sinf(a * 3 + cx)), x = cx + cosf(a) * d, z = cz + sinf(a) * d; const bool odd = r.f() < 0.16f + 0.25f * smooth(0.7f, 1.0f, u); const int kd = odd ? (r.f() < 0.5f ? other : (int)T_PINE) : kind; const float big = 1.18f - 0.42f * u * u, s = big * r.r(0.80f, 1.12f) * (kd == T_PINE || kd == T_GUM ? 1.75f : 1.0f); if (!ok(x, z, 10) || !room(x, z, gap)) continue; grow(x, z, s, kd, 0.5f); n++; }
            for (int k = 0; k < (int)(R * 3.4f); k++) { const float a = r.r(0, 6.2832f), d = R * 1.04f * sqrtf(r.f()), x = cx + cosf(a) * d, z = cz + sinf(a) * d; if (ok(x, z, 8)) grow(x, z, r.r(0.7f, 1.35f), T_FERN, 0.45f); } }
        for (int k = 0, n = 0; k < 900 && n < 46; k++) { const float x = r.r(-690, 690), z = r.r(-690, 690); const int kd = r.f() < 0.55f ? T_OAK : r.f() < 0.5f ? T_REDWOOD : T_BIRCH; if (!ok(x, z, kd == T_OAK ? 14.0f : 9.0f) || !room(x, z, 13)) continue; grow(x, z, r.r(0.75f, 1.15f), kd, 1); n++; }   // (standing alone)
        forestTrees = (int)(treeList.size() - had); if (getenv("FCF_WOODS")) { for (const V3& p : at) fprintf(stderr, "FOREST %.0f %.1f %.0f r %.0f\n", p.x, H(p.x, p.z), p.z, p.y); fprintf(stderr, "FOREST trees %d were %d\n", forestTrees, (int)had); } }   // (tests, pictures)
    int forestTrees = 0;
#endif
    void buildShafts() {
        shafts.clear(); if (space || flat || def->water || ts.empty() || id >= NTRACKS) return; struct Cand { V3 c, f; float s, y; }; std::vector<Cand> cs;
        for (int low = 0; low < 2; low++)   // (6.5 the user: "why cant those tracks get a bunker?" no hillside to cut into, as on Bayside and Midnight: on level ground, under a mound of its own)
        for (int i = 0; i < n; i += 6) for (int sd = -1; sd <= 1; sd += 2) for (float off : { 46.0f, 54.0f, 64.0f, 76.0f }) { const TS& a = ts[i]; const V3 out(a.tz * sd, 0, -a.tx * sd), c(a.x + out.x * off, 0, a.z + out.z * off), f = out * -1.0f;   // (its door faces the road)
            if (fabsf(c.x) > 690 || fabsf(c.z) > 690 || RD(c.x, c.z) < 44 || excluded(c.x, c.z, 13)) continue; const float y = H(c.x + f.x * 4, c.z + f.z * 4), b = H(c.x - f.x * 9, c.z - f.z * 9) - y, m = H(c.x, c.z) - y; if (HW(c.x + f.x * 7, c.z + f.z * 7) < (low ? 1.2f : 3.0f) || y < (low ? 1.5f : 3.0f) || b < (low ? -1.2f : 1.6f) || b > 11 || m < (low ? -0.8f : -0.4f) || m > 5) continue;
            const float l = H(c.x + f.z * 7, c.z - f.x * 7) - y, r = H(c.x - f.z * 7, c.z + f.x * 7) - y; if (fabsf(l - r) > 4 || std::min(l, r) < -2.5f) continue; const float way = H(c.x + f.x * 14, c.z + f.z * 14) - y; if (fabsf(way) > 3.2f) continue; cs.push_back({ c, f, std::min(b, 5.0f) - 0.4f * fabsf(l - r) - 0.5f * fabsf(way) - (low ? 80.0f : 0.0f), y }); }   // (a hillside first, if there is one)
        for (int k = 0; k < 3 && !cs.empty(); k++) {   /* (6.5 the user: "3 bunkers per track") */ float bs = -1e9f; const Cand* b = nullptr; for (const Cand& q : cs) { float d = k ? 1e9f : -hypotf(q.c.x - ts[0].x, q.c.z - ts[0].z); for (const Shaft& o : shafts) d = std::min(d, hypotf(q.c.x - o.x, q.c.z - o.z)); if (k && d < 200) continue; const float s = q.s * 25 + std::min(d, k == 2 ? 380.0f : 1e9f); if (s > bs) { bs = s; b = &q; } } if (!b) break;
            const V3 c = b->c, f = b->f, u(f.z, 0, -f.x); const float yaw = atan2f(f.x, f.z), y = b->y + 0.12f; flatten(c - f * 0.5f, c + f * 7.0f, b->y, 4.2f, 9.5f); addExcl(c.x, c.z, 12); lane(c, c + f * 16, 5); shafts.push_back({ c.x, y, c.z, yaw });
            // the ground: dug out where it stands, banked up over its back and sides to its roof, held back at the front by its walls (deepart.h draws those)
            for (int j = 0; j < GN; j++) for (int i = 0; i < GN; i++) { const float dx = -HALF + i * CELL - c.x, dz = -HALF + j * CELL - c.z; if (fabsf(dx) > 34 || fabsf(dz) > 34) continue; const float lx = dx * u.x + dz * u.z, lz = dx * f.x + dz * f.z; const int q = j * GN + i; float to = h[q];
                if (fabsf(lx) < 5.4f && lz > -8.4f && lz < 3.0f) to = b->y - 0.35f; else if (lz < -0.9f) { const float ox = std::max(0.0f, fabsf(lx) - 5.4f), oz = std::max(0.0f, -8.4f - lz), d = hypotf(ox, oz), side = smooth(8.0f, 17.0f, fabsf(lx)); to = std::max(h[q], b->y + (4.1f - 0.22f * d) * (1 - side) + (h[q] - b->y) * side); }
                hr[q] += to - h[q]; h[q] = to; }
            auto solid = [&](float x0, float x1, float y0, float y1, float z0, float z1) { const V3 m = c + u * ((x0 + x1) / 2) + f * ((z0 + z1) / 2); addBox(m.x, m.z, (x1 - x0) / 2, (z1 - z0) / 2, yaw, y + y0, y + y1); };
            const float A = 1.72f, T = 3.9f; solid(-5.6f, 5.6f, -3, 0, -8.6f, 4.4f); solid(-5.6f, -A, 0, T, -8.6f, 2.2f); solid(A, 5.6f, 0, T, -8.6f, 2.2f); solid(-A, A, 2.8f, T, -8.6f, 2.2f); solid(-A, -0.97f, 0, 2.8f, A, 2.2f); solid(0.97f, A, 0, 2.8f, A, 2.2f);   // (the slab, the mass either side, the roof, the door's jambs; the passage between them goes right through: complex.h)
            for (int s = -1; s <= 1; s += 2) { solid(s > 0 ? 5.6f : -9.6f, s > 0 ? 9.6f : -5.6f, -3, 2.2f, 1.3f, 2.1f); solid(s > 0 ? 2.3f : -3.1f, s > 0 ? 3.1f : -2.3f, 0, 3.4f, 2.2f, 3.5f); } }   // (the wing walls; the buttresses)
    }

    // 5.0 a closed loop through control points (x z pairs), resampled at 1 m, its heights the ground's smoothed along it
    // (sm samples either side, three passes), tangents and curvature as the main road's
    std::vector<TS> loopFrom(const std::vector<float>& c, int first, int sm) const {
        std::vector<TS> out; int m = ((int)c.size() - first) / 2; if (m < 4) return out;
        auto C = [&](int k) { k = ((k % m) + m) % m; return V3(c[first + k * 2], 0, c[first + k * 2 + 1]); };
        std::vector<V3> dense; for (int i = 0; i < m; i++) { V3 p0 = C(i - 1), p1 = C(i), p2 = C(i + 1), p3 = C(i + 2);
            for (int k = 0; k < 40; k++) { float t = k / 40.f, t2 = t * t, t3 = t2 * t; dense.push_back((p1 * 2 + (p2 - p0) * t + (p0 * 2 - p1 * 5 + p2 * 4 - p3) * t2 + (p1 * 3 - p0 - p2 * 3 + p3) * t3) * 0.5f); } }
        float L = 0; for (size_t i = 0; i < dense.size(); i++) L += len(dense[(i + 1) % dense.size()] - dense[i]);
        int nn = (int)L; if (nn < 50) return out; out.resize(nn); float step = L / nn, acc = 0; size_t di = 0;
        for (int i = 0; i < nn; i++) { float target = i * step;
            while (true) { float sl = len(dense[(di + 1) % dense.size()] - dense[di]);
                if (acc + sl >= target || di + 1 >= dense.size()) { float t = sl > 0 ? clampf((target - acc) / sl, 0, 1) : 0; V3 p = dense[di] + (dense[(di + 1) % dense.size()] - dense[di]) * t; out[i].x = p.x; out[i].z = p.z; break; }
                acc += sl; di++; } }
        for (int i = 0; i < nn; i++) { const TS& a = out[(i + nn - 1) % nn], & b = out[(i + 1) % nn]; V3 t = norm(V3(b.x - a.x, 0, b.z - a.z)); out[i].tx = t.x; out[i].tz = t.z; out[i].y = std::max(H(out[i].x, out[i].z), 2.2f); }
        for (int pass = 0; pass < 3; pass++) { std::vector<float> y(nn); for (int i = 0; i < nn; i++) { float a = 0; for (int k = -sm; k <= sm; k++) a += out[(i + k + nn) % nn].y; y[i] = a / (2 * sm + 1); } for (int i = 0; i < nn; i++) out[i].y = y[i]; }
        for (int i = 0; i < nn; i++) { const TS& a = out[(i + nn - 6) % nn], & b = out[(i + 6) % nn]; out[i].curv = fabsf(wrapPi(atan2f(b.tx, b.tz) - atan2f(a.tx, a.tz))) / 12; }
        return out;
    }
    // 5.0 lay out the island's other two courses when the track names none: for each, hundreds of tries at a loop (a
    // wobbly ring of 9 to 15 points round a spot on land), each judged: all of it on dry land and off the sea's edge, no
    // steep grade, never near itself across the loop, little of it along the main road (it is meant to show another part
    // of the island), a sensible length; the best kept. Gravel first (wider sweeps), then the rally circuit (tighter, more
    // turns, a different spot: it is judged against the gravel one too). The track's seed: the same every build
    // 5.0 where decorate() will put each track's secrets (x, z, radius): the courses keep clear of them, so every key can
    // still be reached as its route expects (the same places as decorate(), below)
    std::vector<V3> secretSpots() const {
        std::vector<V3> o; const int id = def->deco; if (id < 0) return o;
        auto at = [&](int i) { const TS& t = ts[((i % n) + n) % n]; return V3(t.x, 0, t.z); };
        auto add = [&](float x, float z, float r) { o.push_back(V3(x, r, z)); }; auto addI = [&](int i, float r) { V3 p = at(i); add(p.x, p.z, r); };
        if (id == 0) { add(0, 290, 70); addI(nearest(-512, 95), 110); add(290, -420, 90); add(300, -10, 70); addI(n * 3 / 10, 60); }
        else if (id == 1) { add(393, 440, 90); add(410, -395, 70); add(-60, -540, 90); addI(nearest(90, 495), 120); addI(nearest(264, -105), 70); addI(nearest(258, 225), 70); addI(n * 6 / 10, 60); }
        else if (id == 2) { add(0, 0, 70); add(-300, 430, 90); add(130, -590, 90); add(-250, 250, 70); addI(n * 2 / 10, 60); }
        else if (id == 4) { add(350, 230, 70); add(-515, 60, 90); add(520, 20, 90); add(60, 150, 70); addI(n * 55 / 100, 60); }
        else if (id == 5) { add(-250, -200, 70); add(-400, -400, 90); add(-150, 480, 90); add(-80, 150, 70); addI(n * 15 / 100, 60); }
        else { addI(nearest(-532, 20), 120); add(430, 330, 90); add(0, 20, 70); add(0, 430, 90); addI(n * 45 / 100, 60); }
        return o;
    }
    std::vector<std::vector<float>> genCourses() const {
        const std::vector<V3> secrets = secretSpots();
        std::vector<std::vector<float>> out; if (flat || space || def->water || n < 100) return out;
        std::vector<V3> land; for (float z = -HALF + 30; z < HALF - 30; z += 24) for (float x = -HALF + 30; x < HALF - 30; x += 24) if (baseHeight(x, z) > 4) land.push_back(V3(x, 0, z));
        if (land.size() < 200) return out;
        float area = land.size() * 24.0f * 24.0f, R = sqrtf(area / 3.14159f);
        Rng g; g.s = def->seed * 2654435761u + 977u;
        std::vector<std::vector<TS>> laid;
        for (int kind = 1; kind <= 2; kind++) { std::vector<float> bc;
          for (int relax = 0; relax < 2 && bc.empty(); relax++) {   // (a second, looser go if nothing fits: a small or crowded island)
            float best = 1e18f;
            for (int tr = 0; tr < 700; tr++) {
                const V3 c0 = land[(size_t)(g.f() * land.size()) % land.size()];
                const int M = kind == 1 ? 9 + (int)(g.f() * 3) : 12 + (int)(g.f() * 4);
                const float r = R * (relax ? g.r(0.2f, 0.4f) : kind == 1 ? g.r(0.28f, 0.52f) : g.r(0.22f, 0.4f)), asp = g.r(0.65f, 1.35f), rot = g.f() * 6.283f, wob = kind == 1 ? 0.22f : 0.38f;
                std::vector<float> c = { (float)kind };
                for (int i = 0; i < M; i++) { float a = 6.283f * (i + g.r(-0.25f, 0.25f)) / M, rr = r * g.r(1 - wob, 1 + wob * 0.6f), lx = cosf(a) * rr * asp, lz = sinf(a) * rr / asp;
                    c.push_back(c0.x + lx * cosf(rot) - lz * sinf(rot)); c.push_back(c0.z + lx * sinf(rot) + lz * cosf(rot)); }
                // quick look first, at 4 m (before resampling at 1 m): on land, off the edges of the map
                bool ok = true; for (size_t k = 1; k < c.size(); k += 2) if (fabsf(c[k]) > HALF - 60 || fabsf(c[k + 1]) > HALF - 60 || baseHeight(c[k], c[k + 1]) < 5) { ok = false; break; }
                if (!ok) continue;
                std::vector<TS> t = loopFrom(c, 1, kind == 1 ? 12 : 7); const int nn = (int)t.size();
                const float Lmin = relax ? 800.0f : kind == 1 ? 1300 : 1000, Lmax = kind == 1 ? 3400 : 2700; if (nn < Lmin || nn > Lmax) continue;
                float pen = 0; int nearMain = 0, crossMain = 0, townN = 0;
                // 5.8.8 the same loops chosen, sooner: any one failed test drops the try and none draws a random number, so
                // the cheap tests go first, and the dear one (the sea near it) last, only for a loop that would be the best
                for (int i = 0; i < nn && ok; i += 4) { const TS& a = t[i];
                    for (const V3& q : secrets) if ((a.x - q.x) * (a.x - q.x) + (a.z - q.z) * (a.z - q.z) < q.y * q.y) { ok = false; break; }   // (not through a secret)
                    if (fabsf(t[(i + 20) % nn].y - a.y) / 20 > (relax ? 0.17f : kind == 1 ? 0.13f : 0.15f)) ok = false; }   // (not too steep)
                for (int i = 0; i < nn && ok; i += 4) if (baseHeight(t[i].x, t[i].z) < 3.5f) ok = false;   // (on land)
                for (int i = 0; i < nn && ok; i += 4) { const TS& a = t[i];
                    float gr = fabsf(t[(i + 20) % nn].y - a.y) / 20;
                    pen += gr * 40 + a.curv * (kind == 1 ? 60 : -25);   // (gravel: sweeping; the rally circuit: corners wanted)
                    if (city(a.x, a.z)) { pen += 60; townN++; }   // (5.0 out in the country, not through the town's streets: buildings would have to make way)
                    float dm = 1e9f; for (int j = 0; j < n; j += 3) { float dx = ts[j].x - a.x, dz = ts[j].z - a.z, d2 = dx * dx + dz * dz; dm = std::min(dm, d2); if ((ts[j].br || ts[j].tun) && d2 < 28 * 28) ok = false; }   // (5.0 not by a bridge or a tunnel of the main road)
                    if (!ok) break;
                    dm = sqrtf(dm); if (dm < 30) nearMain++; if (dm < 9) crossMain++;
                    for (int j = i + 90; j < nn - 90 + i && ok; j += 6) { const TS& b = t[j % nn]; float dx = b.x - a.x, dz = b.z - a.z; if (dx * dx + dz * dz < 40 * 40) ok = false; }
                    for (const auto& o : laid) for (size_t j = 0; j < o.size() && ok; j += 6) { float dx = o[j].x - a.x, dz = o[j].z - a.z; float d2 = dx * dx + dz * dz; if (d2 < 30 * 30) pen += 25; } }
                if (!ok) continue;
                if (!relax && townN * 4.0f / nn > 0.12f) continue;   // (at most an eighth of it in town)
                const float alongMain = nearMain * 4.0f / nn; if (alongMain > (relax ? 0.55f : 0.3f) || crossMain / 3 > (relax ? 10 : 6)) continue;   // (at most four crossings, and under a fifth of it beside the main road)
                pen += alongMain * 4000 + fabsf(nn - (kind == 1 ? 2300.0f : 1700.0f)) * 0.3f;
                if (!(pen < best)) continue;
                for (int i = 0; i < nn && ok; i += 4) if (seaNear(t[i].x, t[i].z)) ok = false;
                if (ok) { best = pen; bc = c; }
            } }
            if (bc.empty()) continue;
            laid.push_back(loopFrom(bc, 1, bc[0] == 1 ? 12 : 7)); out.push_back(bc);
        }
        return out;
    }
    bool seaNear(float x, float z) const {   // (5.0 genCourses: is there water within 22 m, roughly: 16 rays, 6, 12 and 18 m out)   // (5.8.8 it looked out to 60 m, and only "under 22" was ever asked)
        for (float r = 6; r < 22; r += 6) for (int a = 0; a < 16; a++) { float an = a * 0.3927f; if (baseHeight(x + cosf(an) * r, z + sinf(an) * r) < 0.5f) return true; }
        return false;
    }
    // 5.0 build the courses: their loops, their heights met to the main road's where they cross it (so the two meet flush),
    // and kept clear of buildings (exclusion all along: the trees keep off by the road distance)
    void buildCourses() {
        crs.clear(); curCourse = 0; brsHeld.clear(); tunsHeld.clear(); if (flat || space || def->water) return;
        std::vector<std::vector<float>> defs = def->courses.empty() ? genCourses() : def->courses;
        for (const auto& c : defs) { if (c.size() < 9) continue; Course k; k.kind = c[0] >= 1.5f ? 2 : 1; k.ts = loopFrom(c, 1, k.kind == 1 ? 12 : 7); if (k.ts.size() < 400) continue;
            for (TS& a : k.ts) {   // where it meets the main road or a shortcut: at its height
                float bd = 1e9f, by = a.y; for (int j = 0; j < n; j++) { float dx = ts[j].x - a.x, dz = ts[j].z - a.z, d = dx * dx + dz * dz; if (d < bd) { bd = d; by = ts[j].y; } }
                for (const Branch& br : brs) for (const TS& b : br.ts) { float dx = b.x - a.x, dz = b.z - a.z, d = dx * dx + dz * dz; if (d < bd) { bd = d; by = b.y; } }
                bd = sqrtf(bd); if (bd < 45) a.y = lerpf(a.y, by, 1 - smooth(16, 45, bd)); a.curv = bd < ROADW + 2 ? -1.0f : a.curv; }   // (curv -1 for now: pinned, on another road)
            {   // smoothed along its length, but not where it lies on another road: no step where the nearest road changes
                const int m = (int)k.ts.size(); std::vector<float> y(m);
                for (int pass = 0; pass < 6; pass++) { for (int i = 0; i < m; i++) { if (k.ts[i].curv < 0) { y[i] = k.ts[i].y; continue; } float s2 = 0; for (int d = -6; d <= 6; d++) s2 += k.ts[(i + d + m) % m].y; y[i] = s2 / 13; } for (int i = 0; i < m; i++) k.ts[i].y = y[i]; }
                for (int i = 0; i < m; i++) if (k.ts[i].curv < 0) { const TS& a2 = k.ts[(i + m - 6) % m], & b2 = k.ts[(i + 6) % m]; k.ts[i].curv = fabsf(wrapPi(atan2f(b2.tx, b2.tz) - atan2f(a2.tx, a2.tz))) / 12; } }
            crs.push_back(std::move(k)); }
    }
    // 5.0 a course's road: gravel (or the rally's dirt), the main road's width, no kerbs; its colour's green 0 tells the
    // world shader it is loose stuff, not tarmac
    void courseRibbon(const std::vector<TS>& t, int kind) {
        const int m = (int)t.size(); const float w = ROADW + 0.7f; V3 nrm(0, 1, 0), edge = kind == 2 ? V3(0.36f, 0.27f, 0.18f) : V3(0.42f, 0.38f, 0.32f);
        for (int i = 0; i < m; i++) { const TS& a = t[i], & b = t[(i + 1) % m];
            V3 al(a.x + a.tz * w, a.y + 0.015f, a.z - a.tx * w), ar(a.x - a.tz * w, a.y + 0.015f, a.z + a.tx * w), bl(b.x + b.tz * w, b.y + 0.015f, b.z - b.tx * w), br(b.x - b.tz * w, b.y + 0.015f, b.z + b.tx * w);
            for (V3* v : { &al, &ar, &bl, &br }) if (RD(v->x, v->z) < ROADW + 1.0f) v->y -= 0.12f;   // (5.0 where it meets the tarmac: just under it, so the tarmac runs through unbroken)   // (a little under the tarmac's 0.03: where they overlap, the tarmac is on top)
#ifdef FCF_XENOS_CULL
            int oldTag = setCellTag(mb, (a.x + b.x) * 0.5f, (a.z + b.z) * 0.5f);
#endif
            V3 col(1, 0, kind == 2 ? 0.5f : 1.0f);
            unsigned q = mb.add(ar, nrm, col, -w, (float)i, 1); mb.add(al, nrm, col, w, (float)i, 1); mb.add(bl, nrm, col, w, (float)i + 1, 1); mb.add(br, nrm, col, -w, (float)i + 1, 1);
            mb.idx.insert(mb.idx.end(), { q, q + 1, q + 2, q, q + 2, q + 3 });
#ifdef FCF_XENOS_CULL
            mb.triTags.push_back(oldTag); mb.triTags.push_back(oldTag);
#endif
            V3 dn(0, -0.9f, 0); mb.quad(al, bl, bl + dn + V3(b.tz, 0, -b.tx) * 0.4f, al + dn + V3(a.tz, 0, -a.tx) * 0.4f, edge, 0); mb.quad(ar, br, br + dn - V3(b.tz, 0, -b.tx) * 0.4f, ar + dn - V3(a.tz, 0, -a.tx) * 0.4f, edge, 0);
#ifdef FCF_XENOS_CULL
            mb.cellTag = oldTag;
#endif
        }
    }
    // 5.0 the rally circuit's jumps: on its straightest stretches (not near a corner, not on a grade, not where it meets
    // another road), a ramp across the full width, 14 m long, 1.6 to 2.4 m high; five at most, 180 m apart at least
    void courseJumps(const Course& k) {
        if (k.kind != 2) return; const std::vector<TS>& t = k.ts; const int m = (int)t.size(); std::vector<int> at;
        for (int i = 120; i < m - 60 && (int)at.size() < 5; i += 7) {
            bool ok = true; for (int d = -45; d <= 55 && ok; d += 5) { const TS& a = t[(i + d + m) % m]; if (a.curv > 0.02f) ok = false; if (fabsf(a.y - t[i].y) > 4.0f) ok = false; }
            for (int j = 0; j < n && ok; j += 4) { float dx = ts[j].x - t[i].x, dz = ts[j].z - t[i].z; if (dx * dx + dz * dz < 60 * 60) ok = false; }
            for (int a : at) if (abs(a - i) < 150 || m - abs(a - i) < 150) ok = false;
            if (!ok) continue; at.push_back(i);
            const TS& a = t[i]; courseJumpNow = true; ramp(a.x, a.z, atan2f(a.tx, a.tz), 14, ROADW, 1.6f + 0.2f * (float)(at.size() % 5)); courseJumpNow = false; }
    }
    // The alternate route's centre line: a Catmull-Rom from the loop at bA, through the def's points, back to the loop at
    // bB, its end tangents taken from the loop 30 m either side so it leaves and joins it smoothly; at 1 m, its height the
    // ground's, blended into the loop's at both ends.
    void buildBranches() {
        brs.clear(); if (flat) return;
        for (size_t k = 0; k < def->branches.size(); k++) { Branch br; br.def = (int)k; if (buildBranch(def->branches[k], br)) brs.push_back(std::move(br)); }
    }
    // shortcuts in a tunnel (def->cutTun): the road dips to the depth and back like a tunnel on the loop (applyTunnel), in
    // a tube wherever it is below 0.8 m. Too short (under 260 m: no room to get down and up) and it stays on the surface
    void applyBranchTunnels() {
        const std::vector<float>& c = def->cutTun; if (flat) return;
        for (size_t q = 0; q + 1 < c.size(); q += 2) {
            int bi = -1; for (size_t k = 0; k < brs.size(); k++) if (brs[k].def == (int)c[q]) bi = (int)k;
            if (bi < 0) continue; bool dup = false; for (const Tun& t : tuns) if (t.br == bi) dup = true; if (dup) continue;
            std::vector<TS>& b = brs[bi].ts; int m = (int)b.size(); if (m < 260) continue;
            // across the sea: down from 60 m before the shore, back up 60 m after the far one (on land the cutting would be an
            // open trench). All on land: the whole way, like a tunnel on the loop
            int s0 = -1, s1 = -1; for (int i = 0; i < m; i++) if (baseHeight(b[i].x, b[i].z) < -0.5f) { if (s0 < 0) s0 = i; s1 = i; }
            // each ramp long enough that it is no steeper than about 12% at its steepest (a smoothstep is 1.5 times its mean
            // slope there), started so the road is a few metres under the sea at the shore: the tube's portal stands near it
            auto rampFor = [&](int at) { return clampf(1.5f * (b[std::max(0, std::min(m - 1, at))].y - c[q + 1]) / 0.12f, 120.0f, 420.0f); };
            int da = 0, db = m - 1; float La, Lb;
            if (s0 >= 0) { La = rampFor(s0 - 60); Lb = rampFor(s1 + 60); da = std::max(25, s0 - (int)(0.45f * La)); db = std::min(m - 26, s1 + (int)(0.45f * Lb)); }
            else { La = Lb = (m - 1) * 0.36f; }
            if (db - da < 200) continue;
            if (La + Lb > db - da) { float k = (db - da) / (La + Lb); La *= k; Lb *= k; }
            for (int i = da; i <= db; i++) { float w = smooth((float)da, da + La, (float)i) * (1 - smooth(db - Lb, (float)db, (float)i)); b[i].y = lerpf(b[i].y, c[q + 1], w); }
            int ta = -1, tb = -1, ga = -1, gb = -1;
            for (int i = 0; i < m; i++) if (b[i].y < 0.8f) { if (ta < 0) ta = i; tb = i; }
            if (ta < 0) continue;
            for (int i = ta; i <= tb; i++) b[i].tun = true;
            for (int i = ta; i <= tb; i++) if (baseHeight(b[i].x, b[i].z) < -0.5f) { if (ga < 0) ga = i; gb = i; }
            if (gb - ga < 40) ga = gb = -1;
            Tun t = { ta, tb, ga, gb }; t.br = bi; tuns.push_back(t);
            if (!def->islands.empty()) for (int i = ta; i <= tb; i += 8) addExcl(b[i].x, b[i].z, 40);
        }
        useTun(0);
    }
    // a shortcut cannot leave or rejoin the road inside a tunnel (the tube's wall is in the way, and under the sea there
    // is nowhere to go): the nearest place on the road clear of every tunnel and its ramps
    int offTunnel(int i) const {
        const std::vector<float>& t = def->tunnel;
        for (size_t q = 0; q + 4 < t.size(); q += 5) { int a = (int)(t[q] * n) - 15, b = (int)(t[q + 1] * n) + 15; if (i > a && i < b) i = (i - a <= b - i) ? a : b; }
        return i;
    }
    bool buildBranch(const std::vector<float>& bd, Branch& br) {
        if (bd.size() < 2) return false;
        int bA = offTunnel((int)(bd[0] * n)), bB = offTunnel((int)(bd[1] * n)); if (bA <= 0 || bB <= bA + 40 || bB >= n) return false;
        std::vector<V3> dense; auto T = [&](int i) { i = ((i % n) + n) % n; return V3(ts[i].x, 0, ts[i].z); };
        if (bd.size() >= 4) {   // through the given points: a Hermite spline that leaves and rejoins along the loop's own
            // heading (so a car turning on or off it follows a curve, never a kink); between the points a Catmull-Rom
            std::vector<V3> P; P.push_back(T(bA)); for (size_t k = 2; k + 1 < bd.size(); k += 2) P.push_back(V3(bd[k], 0, bd[k + 1])); P.push_back(T(bB));
            int np = (int)P.size(); std::vector<V3> M(np);
            for (int i = 1; i + 1 < np; i++) M[i] = (P[i + 1] - P[i - 1]) * 0.5f;
            M[0] = V3(ts[bA].tx, 0, ts[bA].tz) * len(P[1] - P[0]); M[np - 1] = V3(ts[bB].tx, 0, ts[bB].tz) * len(P[np - 1] - P[np - 2]);
            for (int i = 0; i + 1 < np; i++) for (int k = 0; k < 60; k++) { float t = k / 60.f, t2 = t * t, t3 = t2 * t;
                dense.push_back(P[i] * (2 * t3 - 3 * t2 + 1) + M[i] * (t3 - 2 * t2 + t) + P[i + 1] * (3 * t2 - 2 * t3) + M[i + 1] * (t3 - t2)); }
            dense.push_back(P[np - 1]);
        } else dense = branchCurve(bA, bB);
        float L = 0; for (size_t i = 0; i + 1 < dense.size(); i++) L += len(dense[i + 1] - dense[i]);
        int m = std::max(2, (int)L); float step = L / (m - 1), acc = 0; size_t di = 0; std::vector<TS>& bts = br.ts; bts.resize(m);
        for (int i = 0; i < m; i++) {   // resample at even spacing
            float target = i * step;
            while (di + 2 < dense.size() && acc + len(dense[di + 1] - dense[di]) < target) { acc += len(dense[di + 1] - dense[di]); di++; }
            float sl = len(dense[di + 1] - dense[di]), t = sl > 0 ? clampf((target - acc) / sl, 0, 1) : 0; V3 p = dense[di] + (dense[di + 1] - dense[di]) * t;
            bts[i].x = p.x; bts[i].z = p.z;
        }
        for (int i = 0; i < m; i++) { const TS& a = bts[std::max(0, i - 1)], & b = bts[std::min(m - 1, i + 1)]; V3 t = norm(V3(b.x - a.x, 0, b.z - a.z)); bts[i].tx = t.x; bts[i].tz = t.z; bts[i].y = std::max(H(bts[i].x, bts[i].z), 2.2f); }
        for (int pass = 0; pass < 3; pass++) { std::vector<float> y(m); for (int i = 0; i < m; i++) { float s = 0; int c = 0; for (int k = -5; k <= 5; k++) { int q = i + k; if (q >= 0 && q < m) { s += bts[q].y; c++; } } y[i] = s / c; } for (int i = 0; i < m; i++) bts[i].y = y[i]; }
        for (int i = 0; i < m; i++) {   // meet the loop's own height at both ends, and wherever it runs alongside the loop:
            // there the two share their ground, so they must agree on its height (or the ground at the loop's edge buckles)
            float wa = 1 - smooth(0, 25, (float)i), wb = 1 - smooth(0, 25, (float)(m - 1 - i));
            bts[i].y = lerpf(lerpf(bts[i].y, ts[bA].y, wa), ts[bB].y, wb);
            float bd = 1e18f;
            int bk = bA;
            for (int k = bA - 60; k <= bB + 60; k++) {
                const TS& q = ts[((k % n) + n) % n];
                if (q.tun) continue;
                float dx = q.x - bts[i].x, dz = q.z - bts[i].z, d = dx * dx + dz * dz;
                if (d < bd) {
                    bd = d;
                    bk = k;
                }
            } // (not the road down in a tunnel: a shortcut passing over or beside one keeps to the ground)
            float w = 1 - smooth(ROADW + BRANCH_W + 2, ROADW + BRANCH_W + 30, sqrtf(bd)); bts[i].y = lerpf(bts[i].y, ts[((bk % n) + n) % n].y, w);
        }
        for (int i = 0; i < m; i++) { const TS& a = bts[std::max(0, i - 6)], & b = bts[std::min(m - 1, i + 6)]; bts[i].curv = fabsf(wrapPi(atan2f(b.tx, b.tz) - atan2f(a.tx, a.tz))) / 12; }
        br.a = bA; br.b = bB; br.len = (float)(m - 1); br.scale = (bB - bA) / br.len;
#ifdef FCF_XENOS_CULL
        for (const TS& s : bts) for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) worldCells[worldCell(s.x + dx * 8.0f, s.z + dz * 8.0f)].road = true;
#endif
        return true;
    }
    // a shortcut's own shape: a cubic from the loop at bA to the loop at bB that sets off and arrives along the loop's own
    // heading, its handles a third of the way along, so it peels away and back in smoothly
    std::vector<V3> branchCurve(int bA, int bB) const {
        V3 p0(ts[bA].x, 0, ts[bA].z), p3(ts[bB].x, 0, ts[bB].z), t0(ts[bA].tx, 0, ts[bA].tz), t1(ts[bB].tx, 0, ts[bB].tz); float k = len(p3 - p0) * 0.38f;
        V3 p1 = p0 + t0 * k, p2 = p3 - t1 * k; std::vector<V3> d;
        for (int i = 0; i <= 600; i++) { float t = i / 600.f, u = 1 - t; d.push_back(p0 * (u * u * u) + p1 * (3 * u * u * t) + p2 * (3 * u * t * t) + p3 * (t * t * t)); }
        return d;
    }
    // its road: narrower than the loop (a centre line and lane dashes, no edge lines), laid a hair under the loop's so
    // that where the two overlap at the ends the loop's markings stay on top
    // the alternate route's surface: the road shader paints by u, metres from the centre on the main road's 8 m half
    // width (lines at 0.17, 4 and 7.5, red and white kerbs from 8 to 8.7). The branch is narrower (BRANCH_W), so its
    // tarmac carries u from -8 to 8 across its own width and its kerbs 8 to 8.7: the same markings and kerbs, scaled
    void branchRibbon(const std::vector<TS>& bts) {
        int m = (int)bts.size(); if (m < 2) return; const float w = BRANCH_W + 0.7f; V3 kerb(0.5f, 0.5f, 0.5f), nrm(0, 1, 0);
        const float X[4] = { -w, -BRANCH_W, BRANCH_W, w }, U[4] = { -8.7f, -8.0f, 8.0f, 8.7f };
        for (int i = 0; i + 1 < m; i++) {
            const TS& a = bts[i], & b = bts[i + 1];
            auto at = [&](const TS& t, float x) { return V3(t.x - t.tz * x, t.y + 0.02f, t.z + t.tx * x); };   // x > 0: the side ar was on
#ifdef FCF_XENOS_CULL
            int oldTag = setCellTag(mb, (a.x + b.x) * 0.5f, (a.z + b.z) * 0.5f);
#endif
            for (int k = 0; k < 3; k++) {   // kerb, tarmac, kerb
                V3 ca(1, 1, a.tun ? 0.0f : 1.0f), cb(1, 1, b.tun ? 0.0f : 1.0f);   // (blue 0: in a tunnel, the road stays dry)
                unsigned q = mb.add(at(a, X[k + 1]), nrm, ca, U[k + 1], (float)i, 1); mb.add(at(a, X[k]), nrm, ca, U[k], (float)i, 1);
                mb.add(at(b, X[k]), nrm, cb, U[k], (float)i + 1, 1); mb.add(at(b, X[k + 1]), nrm, cb, U[k + 1], (float)i + 1, 1);
                mb.idx.insert(mb.idx.end(), { q, q + 1, q + 2, q, q + 2, q + 3 });
#ifdef FCF_XENOS_CULL
                mb.triTags.push_back(oldTag); mb.triTags.push_back(oldTag);
#endif
            }
            V3 al = at(a, -w), ar = at(a, w), bl = at(b, -w), br = at(b, w);
            V3 dn(0, -0.9f, 0); mb.quad(al, bl, bl + dn + V3(b.tz, 0, -b.tx) * 0.4f, al + dn + V3(a.tz, 0, -a.tx) * 0.4f, kerb, 3); mb.quad(ar, br, br + dn - V3(b.tz, 0, -b.tx) * 0.4f, ar + dn - V3(a.tz, 0, -a.tx) * 0.4f, kerb, 3);
#ifdef FCF_XENOS_CULL
            mb.cellTag = oldTag;
#endif
        }
    }

    // the starting grid: a painted box for every slot, staggered left and right behind the line
    void paintGrid() {
        for (int k = 0; k < GRID_SLOTS; k++) {   // starting grid: a painted box for every slot, staggered left and right behind the line
            float s = gridS(k), lat = gridLat(k); V3 w(0.88f, 0.88f, 0.86f);
            auto Q = [&](float s0, float l0, float s1, float l1) { V3 a, b, c2, d; float yw; at(s0, l0, a, yw); at(s0, l1, b, yw); at(s1, l1, c2, yw); at(s1, l0, d, yw); a.y += 0.07f; b.y += 0.07f; c2.y += 0.07f; d.y += 0.07f;
#ifdef FCF_XENOS_CULL
                int oldTag = setCellTag(mb, (a.x + b.x + c2.x + d.x) * 0.25f, (a.z + b.z + c2.z + d.z) * 0.25f);
#endif
                mb.quad(a, b, c2, d, w, 3);
#ifdef FCF_XENOS_CULL
                mb.cellTag = oldTag;
#endif
            };
            Q(s + 2.55f, lat - 1.45f, s + 2.80f, lat + 1.45f);                                            // the line the nose stops at
            Q(s + 0.4f, lat - 1.45f, s + 2.55f, lat - 1.27f); Q(s + 0.4f, lat + 1.27f, s + 2.55f, lat + 1.45f);   // and a short bracket down each side
        }
    }
    // ---- the space track ----
    // ---- the planet ----
    // A globe of ocean seen from a few kilometres up: the seven islands of the ordinary tracks (twice over: once along
    // the equator under the ring, once more further north and south, turned) at 1/22 of their size, each its own patch
    // of ground with its beaches, fields, towns, road and buildings standing up off it. The rest is sea, with ice at the
    // poles. On the Xbox 360: the equator's seven only, in less detail
    static constexpr float PLANET_K = 0.045f, PLANET_UP = 2.0f;   // island metres to planet metres; heights exaggerated this much more
    static const std::vector<V3>& islandRoad(int k) {   // track k's road as a fine line of points
        static std::vector<std::vector<V3>> roads;
        if (roads.empty()) for (int q = 0; q < NTRACKS; q++) {
            const TrackDef& t = TRACKS[q]; std::vector<V3> r; int m = (int)t.ctrl.size() / 2;
            auto C = [&](int i) { i = ((i % m) + m) % m; return V3(t.ctrl[i * 2], 0, t.ctrl[i * 2 + 1]); };
            for (int i = 0; i < m; i++) { V3 p0 = C(i - 1), p1 = C(i), p2 = C(i + 1), p3 = C(i + 2);
                for (int u6 = 0; u6 < 8; u6++) { float u = u6 / 8.f, u2 = u * u, u3 = u2 * u; r.push_back((p1 * 2 + (p2 - p0) * u + (p0 * 2 - p1 * 5 + p2 * 4 - p3) * u2 + (p1 * 3 - p0 - p2 * 3 + p3) * u3) * 0.5f); } }
            roads.push_back(r);
        }
        return roads[k];
    }
    static float islandRoadDist(int k, float x, float z) { const std::vector<V3>& r = islandRoad(k); float m = 1e9f; for (size_t i = 0; i < r.size(); i++) { const V3& a = r[i], & b = r[(i + 1) % r.size()]; m = std::min(m, distSeg(x, z, a.x, a.z, b.x, b.z)); } return m; }
    static V3 planetColor(V3 d) {   // the open ocean and the ice
        V3 c = V3(0.02f, 0.07f, 0.24f) * (0.85f + 0.3f * fbm(d.x * 4 + 3, d.z * 4 + d.y * 2, 3));
        float ice = smooth(1.18f, 1.30f, fabsf(asinf(clampf(d.y, -1, 1))) + 0.08f * (vnoise(d.x * 9, d.z * 9) - 0.5f)); return c * (1 - ice) + V3(0.92f, 0.95f, 1.0f) * ice;
    }
    // island k's ground at (x, z) (its own metres): colour as on the track itself
    static V3 islandColor(int k, float x, float z, float hh, float rdist, bool& town) {
        const TrackDef& t = TRACKS[k]; town = false;
        if (hh < 0) return V3(0.10f, 0.42f, 0.52f) * (1 - clampf(-hh / 8, 0, 1)) + V3(0.03f, 0.12f, 0.30f) * clampf(-hh / 8, 0, 1);
        if (rdist < ROADW + 2) return V3(0.10f, 0.10f, 0.11f);
        float nz = fbm(x * 0.02f, z * 0.02f, 3); V3 g = V3(0.20f, 0.36f, 0.12f) * (1 - nz) + V3(0.42f, 0.40f, 0.18f) * nz;
        if (hh < 2) return V3(0.52f, 0.45f, 0.31f);
        if (vnoise(x * 0.0055f + t.seed * 3.1f, z * 0.0055f + 1.7f) > t.cityThr) { town = true; return V3(0.23f, 0.23f, 0.245f); }
        if (hh > 55) g = V3(0.36f, 0.33f, 0.28f);
        return g * (0.85f + 0.3f * vnoise(x * 0.05f, z * 0.05f));   // (woods and fields)
    }
    // One island on the planet: a patch of ground following the globe (shallows and land; the deep sea is the globe's
    // own), its road as a dark ribbon, and its buildings as boxes on the town lots (the same 27 m grid, sizes and
    // colours as on the track: their windows light up as the track's do). lat, lon: where; rot: how it is turned
    void planetIsland(int k, float lat, float lon, float rot, int N) {
        const TrackDef& t = TRACKS[k]; const float R = PLANET_R, K = PLANET_K / R; V3 pc(0, SPACE_Y, 0);
        float la = lat * 0.017453f, lo = lon * 0.017453f, cr = cosf(rot), sr = sinf(rot);
        V3 cc(cosf(la) * cosf(lo), sinf(la), cosf(la) * sinf(lo)), e(-sinf(lo), 0, cosf(lo)), nn = ::cross(e, cc);
        auto P = [&](float x, float z, float up) { float xr = x * cr - z * sr, zr = x * sr + z * cr; V3 d = norm(cc + e * (xr * K) - nn * (zr * K)); return pc + d * (R + 0.2f + up * PLANET_K * PLANET_UP); };
        auto Hs = [&](float x, float z) { return islandH(t, x, z); };
        auto Q = [](MB& m, V3 a, V3 b, V3 c, V3 d, V3 col, float mat, V3 want, float u0 = 0, float v0 = 0, float u1 = 1, float v1 = 1) { if (dot(::cross(b - a, d - a), want) < 0) m.quad(a, d, c, b, col, mat, u0, v0, u1, v1); else m.quad(a, b, c, d, col, mat, u0, v0, u1, v1); };
#ifdef FCF_XENOS_CULL
        int oldTag = setCellTag(mb, (pc + cc * R).x, (pc + cc * R).z);
#endif
        // the ground
        const float S = 2 * HALF / N; std::vector<V3> pos((N + 1) * (N + 1)); std::vector<float> hh((N + 1) * (N + 1)); std::vector<V3> col((N + 1) * (N + 1)); std::vector<uint8_t> twn((N + 1) * (N + 1));
        for (int j = 0; j <= N; j++) for (int i = 0; i <= N; i++) {
            float x = -HALF + i * S, z = -HALF + j * S, h0 = Hs(x, z), rdist = islandRoadDist(k, x, z); int q = j * (N + 1) + i;
            if (rdist < ROADW + 30 && h0 > 0) h0 = h0 * smooth(ROADW, ROADW + 30, rdist) + std::max(h0, 2.2f) * (1 - smooth(ROADW, ROADW + 30, rdist));
            bool tw; hh[q] = h0; col[q] = islandColor(k, x, z, h0, rdist, tw); twn[q] = tw; pos[q] = P(x, z, std::max(h0, 0.0f));
        }
        unsigned base = (unsigned)mb.v.size();
        for (int j = 0; j <= N; j++) for (int i = 0; i <= N; i++) {
            int q = j * (N + 1) + i, i0 = std::max(i - 1, 0), i1 = std::min(i + 1, N), j0 = std::max(j - 1, 0), j1 = std::min(j + 1, N);
            V3 nr = norm(::cross(pos[j1 * (N + 1) + i] - pos[j0 * (N + 1) + i], pos[j * (N + 1) + i1] - pos[j * (N + 1) + i0])); if (dot(nr, pos[q] - pc) < 0) nr = nr * -1;
            mb.add(pos[q], nr, col[q], twn[q] ? 1.0f : 0.0f, 0, 11);
        }
        for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) {
            int q = j * (N + 1) + i; if (hh[q] < -6 && hh[q + 1] < -6 && hh[q + N + 1] < -6 && hh[q + N + 2] < -6) continue;   // (the deep is the globe's)
            unsigned a = base + q, b = a + N + 1; mb.idx.insert(mb.idx.end(), { a, b, a + 1, a + 1, b, b + 1 });
#ifdef FCF_XENOS_CULL
            mb.triTags.push_back(mb.cellTag); mb.triTags.push_back(mb.cellTag);
#endif
        }
        // the road
        const std::vector<V3>& r = islandRoad(k); const V3 tar(0.09f, 0.09f, 0.10f);
        for (size_t i = 0; i < r.size(); i++) {
            const V3& a = r[i], & b = r[(i + 1) % r.size()]; V3 d = b - a; float L = len(d); if (L < 0.01f) continue; V3 sd = V3(d.z, 0, -d.x) * (ROADW / L);
            float ya = std::max(Hs(a.x, a.z), 2.2f) + 0.6f, yb = std::max(Hs(b.x, b.z), 2.2f) + 0.6f;
            Q(mb, P(a.x + sd.x, a.z + sd.z, ya), P(b.x + sd.x, b.z + sd.z, yb), P(b.x - sd.x, b.z - sd.z, yb), P(a.x - sd.x, a.z - sd.z, ya), tar, 3, P(a.x, a.z, ya) - pc);
        }
        // the buildings
        static const V3 pal[8] = { {0.62f,0.52f,0.38f},{0.40f,0.46f,0.55f},{0.66f,0.36f,0.26f},{0.36f,0.44f,0.38f},{0.70f,0.64f,0.52f},{0.30f,0.28f,0.29f},{0.55f,0.34f,0.22f},{0.36f,0.50f,0.66f} };
        Rng br; br.s = t.seed * 7919u + 17;
        for (float gz = -660; gz <= 660; gz += 27) for (float gx = -660; gx <= 660; gx += 27) {
            float r1 = br.f(), r2 = br.f(), r3 = br.f(), sh = br.f(), x = gx, z = gz;
            float d = islandRoadDist(k, x, z); bool ct = vnoise(x * 0.0055f + t.seed * 3.1f, z * 0.0055f + 1.7f) > t.cityThr;
            if (!((d < 75 && r1 < 0.62f) || (ct && r1 < 0.85f))) continue;
            float hx = LOT - (sh < 0.3f ? 1.2f : 0.0f), hz = hx; if (d < ROADW + 5 + hx * 1.25f) continue;
            float mn = 1e9f, mx = -1e9f; for (int c = 0; c < 4; c++) { float y = Hs(x + (c & 1 ? hx : -hx), z + (c & 2 ? hz : -hz)); mn = std::min(mn, y); mx = std::max(mx, y); }
            if (mn < 2.6f || mx - mn > 7) continue;
            float ht = ct ? 11 + r2 * r2 * 52 : 7 + r2 * 11; V3 wc = pal[(int)(r3 * 7.99f)] * (0.8f + 0.3f * br.f()), rc = wc * 0.55f;
            float y0 = mn - 0.5f, y1 = mn + ht / PLANET_UP;   // (PLANET_UP exaggerates the ground, not the buildings)
            V3 g[4], top[4]; float cx[4] = { -hx, hx, hx, -hx }, cz[4] = { -hz, -hz, hz, hz };
            for (int c = 0; c < 4; c++) { g[c] = P(x + cx[c], z + cz[c], y0); top[c] = P(x + cx[c], z + cz[c], y1); }
            V3 mid = P(x, z, y0);
            for (int c = 0; c < 4; c++) { int c2 = (c + 1) & 3; V3 out = (g[c] + g[c2]) * 0.5f - mid; float wl = (c & 1 ? hz : hx) * 2;
                Q(mb, g[c], g[c2], top[c2], top[c], wc, 2, out, 0, 0, wl, ht); }   // walls: u, v in the track's own metres, so the windows are the track's
            Q(mb, top[0], top[1], top[2], top[3], rc, 3, top[0] - pc);
        }
#ifdef FCF_XENOS_CULL
        mb.cellTag = oldTag;
#endif
    }
    int slimeTris = 0;
    // A ring of road made of see-through green slime (gold and silver stars inside it: FS_WORLD material 9), a strip of
    // dark rock each side with a glowing edge, then a drop into nothing; the planet (material 10) in the middle of the ring
    void spaceGeometry() {
        cross.clear(); applyTunnel(); buildBranches(); applyBranchTunnels(); dryMask.clear();
        // the ground is level with the road out to 18 m (so the grid never slopes away under the road); ground() makes
        // the real edge, just past the rock
        std::vector<float> by(GN * GN, SPACE_DEEP), rdh(GN * GN, 999); const int R = (int)(30 / CELL);
        for (const TS& sk : ts) {
            int ci = (int)((sk.x + HALF) / CELL), cj = (int)((sk.z + HALF) / CELL);
            for (int j = std::max(0, cj - R); j <= std::min(GN - 1, cj + R); j++) for (int i = std::max(0, ci - R); i <= std::min(GN - 1, ci + R); i++) {
                int q = j * GN + i; float dx = -HALF + i * CELL - sk.x, dz = -HALF + j * CELL - sk.z, d = sqrtf(dx * dx + dz * dz);
                if (d < rd[q]) rd[q] = d; if (d < rdh[q]) { rdh[q] = d; by[q] = sk.y; }
            }
        }
        for (int q = 0; q < GN * GN; q++) h[q] = hr[q] = rdh[q] < ROADW + 10 ? by[q] : SPACE_DEEP;
        spaceFall = SPACE_Y - 40;
        auto Q = [](MB& m, V3 a, V3 b, V3 c, V3 d, V3 col, float mat, V3 want) { if (dot(::cross(b - a, d - a), want) < 0) m.quad(a, d, c, b, col, mat); else m.quad(a, b, c, d, col, mat); };   // (facing `want`)
        MB sm; const float SW = ROADW + 0.3f, E = SPACE_EDGE; const V3 up(0, 1, 0), rock(0.11f, 0.10f, 0.14f), glow(0.05f, 0.55f, 0.22f);
        for (int i = 0; i < n; i++) {
            const TS& a = ts[i], & b = ts[(i + 1) % n]; V3 sa(a.tz, 0, -a.tx), sb(b.tz, 0, -b.tx), pa(a.x, a.y, a.z), pb(b.x, b.y, b.z);
#ifdef FCF_XENOS_CULL
            int oldTag = setCellTag(mb, (a.x + b.x) * 0.5f, (a.z + b.z) * 0.5f); sm.cellTag = mb.cellTag;
#endif
            MB& S = sm; const float SM = 9; V3 gc(0.15f, 0.85f, 0.30f);
            { unsigned q = S.add(pa - sa * SW + up * 0.03f, up, gc, -SW, (float)i, SM); S.add(pa + sa * SW + up * 0.03f, up, gc, SW, (float)i, SM); S.add(pb + sb * SW + up * 0.03f, up, gc, SW, (float)i + 1, SM); S.add(pb - sb * SW + up * 0.03f, up, gc, -SW, (float)i + 1, SM);
              S.idx.insert(S.idx.end(), { q, q + 1, q + 2, q, q + 2, q + 3 });
#ifdef FCF_XENOS_CULL
              S.triTags.push_back(S.cellTag); S.triTags.push_back(S.cellTag);
#endif
            }
            {
                V3 dn(0, -1, 0), lo = up * -0.9f;
                unsigned q = S.add(pa - sa * SW + lo, dn, gc * 0.7f, -SW, (float)i, SM);
                S.add(pa + sa * SW + lo, dn, gc * 0.7f, SW, (float)i, SM);
                S.add(pb + sb * SW + lo, dn, gc * 0.7f, SW, (float)i + 1, SM);
                S.add(pb - sb * SW + lo, dn, gc * 0.7f, -SW, (float)i + 1, SM);
                S.idx.insert(S.idx.end(), {q, q + 2, q + 1, q, q + 3, q + 2}); // the slab's underside, seen through it and from below
#ifdef FCF_XENOS_CULL
              S.triTags.push_back(S.cellTag); S.triTags.push_back(S.cellTag);
#endif
            }
            for (int sd = -1; sd <= 1; sd += 2) {   // the rock each side: its top, its outer face, its underside, its face under the slime; a glowing line along the edge
                V3 ia = pa + sa * (SW * sd), oa = pa + sa * (E * sd), ib = pb + sb * (SW * sd), ob = pb + sb * (E * sd), t0(0, -0.02f, 0), lo(0, -1.6f, 0), out = sa * (float)sd;
                V3 rc = rock * (0.8f + 0.4f * vnoise(i * 0.11f, sd * 5.0f + 1)) + V3(0.02f, 0, 0.03f) * vnoise(i * 0.5f, sd * 3.0f);
                Q(mb, ia + t0, ib + t0, ob + t0, oa + t0, rc, 3, up); Q(mb, oa + t0, ob + t0, ob + lo, oa + lo, rc * 0.7f, 3, out);
                Q(mb, oa + lo, ob + lo, ib + lo, ia + lo, rc * 0.5f, 3, up * -1); Q(mb, ia + t0, ib + t0, ib + lo, ia + lo, rc * 0.6f, 3, out * -1);
                V3 g0 = pa + sa * ((E - 0.45f) * sd), g1 = pa + sa * ((E - 0.15f) * sd), h0 = pb + sb * ((E - 0.45f) * sd), h1 = pb + sb * ((E - 0.15f) * sd), gu(0, 0.005f, 0);
                Q(mb, g0 + gu, h0 + gu, h1 + gu, g1 + gu, glow, 6, up);
            }
#ifdef FCF_XENOS_CULL
            mb.cellTag = oldTag;
#endif
        }
        for (int c = 0; c < NCP; c++) gate(c * n / NCP, c == 0);
        paintGrid();
        {   // the planet: a globe of sea and ice, then the islands on it
            const int SEG = 240, RING = 120, NI = 14, NG = 96;
            V3 pc(0, SPACE_Y, 0); unsigned base = (unsigned)mb.v.size();
            for (int j = 0; j <= RING; j++) for (int i = 0; i <= SEG; i++) {
                float la = -1.5708f + 3.14159f * j / RING, lo = 6.28318f * i / SEG; V3 d(cosf(la) * cosf(lo), sinf(la), cosf(la) * sinf(lo));
                mb.add(pc + d * PLANET_R, d, planetColor(d), (float)i / SEG, (float)j / RING, 10);
            }
            for (int j = 0; j < RING; j++) for (int i = 0; i < SEG; i++) {
                unsigned a = base + j * (SEG + 1) + i, b = a + SEG + 1;
#ifdef FCF_XENOS_CULL
                const Vtx& v = mb.v[a]; int oldTag = setCellTag(mb, v.px, v.pz);
#endif
                mb.idx.insert(mb.idx.end(), { a, b, a + 1, a + 1, b, b + 1 });
#ifdef FCF_XENOS_CULL
                mb.triTags.push_back(mb.cellTag); mb.triTags.push_back(mb.cellTag); mb.cellTag = oldTag;
#endif
            }
            static const float ISL[14][4] = { {0,0,0,0}, {1,8,51,0.6f}, {2,-6,103,1.2f}, {3,4,154,2.0f}, {4,-8,206,2.7f}, {5,6,257,3.3f}, {6,-4,308,4.1f},
                                              {0,38,25,1.0f}, {1,-40,77,2.2f}, {2,42,128,3.0f}, {3,-35,180,0.4f}, {4,36,231,1.7f}, {5,-38,283,2.9f}, {6,40,334,0.9f} };
            for (int k = 0; k < NI; k++) planetIsland((int)ISL[k][0], ISL[k][1], ISL[k][2], ISL[k][3], NG);
        }
#ifdef FCF_XENOS_CULL
        { V3 far(0, -20000, 0); smallMb.tri(far, far + V3(1, 0, 0), far + V3(0, 0, 1), V3(0, 0, 0), 3); }   // (the small props are never empty)
        arrangeProps(mb, false); arrangeProps(smallMb, true);
        upMesh(props, mb, "props"); upMesh(smallProps, smallMb, "small-props");
#else
        upMesh(props, mb);
#endif
        slimeTris = (int)sm.idx.size() / 3; hasSlime = slimeTris > 0; if (hasSlime) upMesh(slime, sm);
    }
    // the golden UFO: over a level clearing out of town, 35 to 150 m from the road, as high up as can be (so its beam is
    // seen from far off). No tree grows under it
    void findUfoSpot() {
        hasUfo = false; if (flat) return; float best = -1e9f;
        for (float z = -HALF + 40; z < HALF - 40; z += 12) for (float x = -HALF + 40; x < HALF - 40; x += 12) {
            float d = RD(x, z); if (d < 35 || d > 150) continue; float y = H(x, z); if (y < 4 || dry(x, z) || city(x, z) || excluded(x, z, 10)) continue;
            float lo = 1e9f, hi = -1e9f; for (int k = 0; k < 8; k++) { float a = k * 0.785f, hh = H(x + cosf(a) * 12, z + sinf(a) * 12); lo = std::min(lo, hh); hi = std::max(hi, hh); }
            if (hi - lo > 3.5f || lo < 3) continue;
            bool blocked = false;
            for (int oz = -1; oz <= 1 && !blocked; oz++)
                for (int ox = -1; ox <= 1 && !blocked; ox++)
                    for (int bi : cell(x + ox * GCELL, z + oz * GCELL)) {
                        const Box& b = boxes[bi];
                        float r = std::max(b.hx, b.hz) + 14;
                        if ((b.cx - x) * (b.cx - x) + (b.cz - z) * (b.cz - z) < r * r) {
                            blocked = true;
                            break;
                        }
                    }
            if (blocked) continue;
            float score = y * 0.6f - d * 0.05f + 6 * vnoise(x * 0.013f + def->seed, z * 0.013f);
            if (score > best) { best = score; ufoAt = V3(x, y, z); hasUfo = true; }
        }
        if (hasUfo) addExcl(ufoAt.x, ufoAt.z, 16);
    }
    // ---- town buildings ----
    // A building on a lot: one of seven kinds, each with its roof and (in town) its street front. Its own random numbers
    // come from where it stands, so adding any of this never moved a building, a tree or anything else: the only draw from
    // the world's stream is the one building() always made. Walls are material 2 (the window shader: a window every
    // 3.4 m across, a floor every 3.3 m up, bigger windows on the ground floor); uScale packs the windows closer (glass
    // offices). The small things (roof plant, awnings, signs, balconies) go in the small props: on the Xbox 360 they are
    // only drawn within 300 m, and some are left out there.
    enum { B_PLAIN, B_SETBACK, B_PODIUM, B_GLASS, B_ROUND, B_FLATS, B_SHED };
    struct BOut {   // 3.1 what one building adds to the world, made apart from it (buildings on the workers)
        MB mb, small; std::vector<Box> boxes; std::vector<Lot> lots; int kinds[7] = {};
        std::vector<float> roofJunk;   // (5.2.1 what stands on its roofs with nothing solid to it: x, z, reach, top; 4 each. A room on a roof keeps off them)
        float door[8] = {};   // (3.8.5 the first shop door: its middle at the floor x y z, the way in x z, a point in a pane of glass x y z... see shopFront)
        int doors = 0; std::vector<float> ways;   // (6.4 ways: every shop's doorway)
        unsigned shopFaces = 0;   // (3.9.5 the faces the last windowedBox opened into shops: the base course leaves them out)
        bool shopFronts = false;   // (4.5 it has shopfronts: no lobby cut into them)
        MB shop, glass, fac; int shops = 0, pcTris = 0; float facX = 0, facZ = 0;   // (3.8.2 pcTris: what the PC's shopfronts and real windows add to mb over the plain walls they replace: none on the 360)
          // (3.8.0 fac: the façade's sills, heads and frames; facX, facZ: where, for its square)
        float spot[5] = {};   // (spot: one shop window's middle x y z, and the way out of it x z)   // (3.7.3 the shops behind its windows, and their glass: a PC only)
        std::vector<float> neon;   // (3.7 its neon lights: x, y, z, r, g, b each)
        std::vector<V3> col; int fitted = 0; float fitAt[5] = {}; std::vector<float> idoors, iswitches, iprops, tspots, tstock, tlift; bool tower = false, styled = false; int style = 0;   // (6.1 towers.h; styled: a district's own style)   // (4.0 its interiors' doors (hinge x y z, along x z, width, height, thickness, r g b: 11 each), switches (x y z, facing x z: 5), stock (kind, x y z, yaw: 5))
        std::vector<float> zones;   // (4.0 its rooms, indoors: middle x y z (on the floor), half width, half depth, floor, ceiling, along x z, in x z: 11 each)   // (4.0 an interior's furniture, solid on foot: three corners a triangle; shops fitted with one)
        void light(float x, float y, float z, V3 c) { neon.insert(neon.end(), { x, y, z, c.x, c.y, c.z }); }
        void box(float cx, float cz, float hx, float hz, float ang, float y0, float top) { boxes.push_back({ cx, cz, hx, hz, ang, 0, y0, top }); }   // (ca holds the angle until it is joined)
    };
    // 3.1 joins built pieces on, in order, as if each had been built in place one after another: every piece's vertices
    // and indices go to an offset worked out beforehand, so the copying runs on the workers too; then the collision boxes
    // (each into the box grid) and the lots, in order
    static void joinMeshes(MB& dst, const std::vector<const MB*>& src) {
        std::vector<size_t> v0(src.size() + 1), i0(src.size() + 1);
        v0[0] = dst.v.size(); i0[0] = dst.idx.size();
        for (size_t k = 0; k < src.size(); k++) { v0[k + 1] = v0[k] + src[k]->v.size(); i0[k + 1] = i0[k] + src[k]->idx.size(); }
        dst.v.resize(v0.back()); dst.idx.resize(i0.back());
#ifdef FCF_XENOS_CULL
        std::vector<size_t> t0(src.size() + 1); t0[0] = dst.triTags.size(); for (size_t k = 0; k < src.size(); k++) t0[k + 1] = t0[k] + src[k]->triTags.size(); dst.triTags.resize(t0.back());
#endif
        jobs::parallelFor((int)src.size(), 16, [&](int a, int b) { for (int k = a; k < b; k++) {
            const MB& m = *src[k]; std::copy(m.v.begin(), m.v.end(), dst.v.begin() + v0[k]); unsigned base = (unsigned)v0[k];
            for (size_t q = 0; q < m.idx.size(); q++) dst.idx[i0[k] + q] = base + m.idx[q];
#ifdef FCF_XENOS_CULL
            std::copy(m.triTags.begin(), m.triTags.end(), dst.triTags.begin() + t0[k]);
#endif
        } });
    }
    // 3.9.4 (the user: "where are the building internals, ladders, sky boardwalks"). Ladders: a third of the town's
    // buildings 5 to 40 m tall get one, up a wall onto a lane or a yard (not the road, not against another building),
    // from the ground to over the roof's edge. Boardwalks: between the roofs of two buildings 8 m tall or more, 4 to 22 m
    // apart, roofs within a metre of each other's height, nothing in the way: a deck of planks 1.6 m wide on beams with a
    // rail each side, solid to walk on, the rails to lean on. Each building has one of each at most; laid out in lot order
    // from its own numbers, so the same world each time
    static bool inAnyBox(const std::vector<BOut>& outs, float x, float z, float y, float pad, int skip) {
        for (int k = 0; k < (int)outs.size(); k++) { if (k == skip) continue; for (const Box& b : outs[k].boxes) if (inBox(b, x, z, y, pad)) return true; }
        return false; }
    static bool inBox(const Box& b, float x, float z, float y, float pad) { float r = b.hx + b.hz + pad;
        if (fabsf(x - b.cx) > r || fabsf(z - b.cz) > r || y > b.top || y < b.y0 - 0.5f) return false; float dx = x - b.cx, dz = z - b.cz, c = cosf(b.ca), sn = sinf(b.ca);   // (a BOut's box holds its turn in ca until joined)
        return fabsf(dx * c - dz * sn) < b.hx + pad && fabsf(dx * sn + dz * c) < b.hz + pad; }
    // 5.8.8 the boxes that could hold any point within `reach` of x, z (a little to spare): found once, then only those
    // are tested, where many points close together are asked about (the look before a door: 84 of them)
    static void boxesNear(const std::vector<BOut>& outs, float x, float z, float reach, int skip, std::vector<const Box*>& to) {
        for (int k = 0; k < (int)outs.size(); k++) { if (k == skip) continue; for (const Box& b : outs[k].boxes) { float r = b.hx + b.hz + reach; if (fabsf(x - b.cx) <= r && fabsf(z - b.cz) <= r) to.push_back(&b); } } }
    // 4.4 (the user: "interiors for every building") every building that isn't a row of shops gets a ground floor you
    // can walk into: an office or a block of flats a lobby behind its door, a warehouse a hall. The door goes in the
    // face nearest the road with level, open ground before it (no ladder there, nothing built against it). The
    // building's ground box is cut into walls round the room and a block over it, a doorway is cut out of its walls'
    // triangles, and the room is built: the template's shell (floor, walls, ceiling), its fittings (solid on foot),
    // its lamps and stock, and a zone so the shaders and the sound treat it as indoors.
    std::vector<float> walkIns;   // (tests: per room x y z of the doorway's middle at the floor, the way in x z, kind 0 lobby 1 hall)
    int walkInRooms[2] = {}; float walkInWorst = 0;
    // cut a doorway out of a mesh: triangles in the face's plane (within tol of it) lose the rectangle s0..s1 across,
    // y0..y1 up; small parts standing off the wall over it (sills, frames) go
    // 6.1 (a mesh drawn by cells, Vulkan's and the phones', has a cell for each triangle: what is cut keeps its own)
    static void retag(MB& m, const std::vector<int>& from) {
#ifdef FCF_XENOS_CULL
        if (m.triTags.empty()) return; std::vector<int> t(from.size()); for (size_t k = 0; k < from.size(); k++) t[k] = from[k] >= 0 && from[k] < (int)m.triTags.size() ? m.triTags[from[k]] : m.triTags[0]; m.triTags.swap(t);
#else
        (void)m; (void)from;
#endif
    }
    static void cutDoor(MB& m, V3 O, V3 n, V3 a, float s0, float s1, float y0, float y1, float tol) {
        std::vector<unsigned> keep; keep.reserve(m.idx.size()); size_t nt = m.idx.size() / 3;
        auto sy = [&](const Vtx& v, float& ss, float& yy, float& dd) { V3 d(v.px - O.x, v.py - O.y, v.pz - O.z); ss = dot(d, a); yy = v.py; dd = dot(d, n); };
        auto lerp = [](const Vtx& p, const Vtx& q, float t) { Vtx r; const float* A = &p.px; const float* B = &q.px; float* R = &r.px; for (int i = 0; i < 12; i++) R[i] = A[i] + (B[i] - A[i]) * t; r.mat = p.mat; return r; };
        std::vector<int> from; for (size_t t = 0; t < nt; t++) { while (from.size() * 3 < keep.size()) from.push_back((int)t - 1);
            unsigned i0 = m.idx[t * 3], i1 = m.idx[t * 3 + 1], i2 = m.idx[t * 3 + 2]; const Vtx V[3] = { m.v[i0], m.v[i1], m.v[i2] };
            float S[3], Y[3], Dd[3]; bool near = true; for (int c = 0; c < 3; c++) { sy(V[c], S[c], Y[c], Dd[c]); if (fabsf(Dd[c]) > tol) near = false; }
            float smin = std::min({ S[0], S[1], S[2] }), smax = std::max({ S[0], S[1], S[2] }), ymin = std::min({ Y[0], Y[1], Y[2] }), ymax = std::max({ Y[0], Y[1], Y[2] });
            // 6.2 (the user, a shed's rails across its doorway) a rail round the whole building is one box: its top and underside run from
            // front to back, not "near" the wall, and the strip of them in the doorway was left
            const bool across = !near && ymax - ymin < 0.02f && std::max({ Dd[0], Dd[1], Dd[2] }) > -0.35f && std::min({ Dd[0], Dd[1], Dd[2] }) < tol;
            if ((!near && !across) || smax <= s0 || smin >= s1 || ymax <= y0 || ymin >= y1) { keep.insert(keep.end(), { i0, i1, i2 }); continue; }
            float area = fabsf((S[1] - S[0]) * (Y[2] - Y[0]) - (S[2] - S[0]) * (Y[1] - Y[0]));
            const bool flat = ymax - ymin < 0.02f;   // (a ledge's top, a sill: lies across the doorway; what is left of it either side stays)
            if (area < 1e-4f && !flat) { float cs = (S[0] + S[1] + S[2]) / 3, cy = (Y[0] + Y[1] + Y[2]) / 3; if (!(cs > s0 && cs < s1 && cy > y0 && cy < y1)) keep.insert(keep.end(), { i0, i1, i2 }); continue; }   // (edge-on to the wall: in the doorway or not)
            // what is left of it outside the rectangle: four regions (left, right, over, under), each the triangle clipped by half-planes
            struct HP { int ax; float v; int sgn; };   // keep where sgn * (coord - v) >= 0; ax 0 s, 1 y, 2 out from the wall
            std::vector<std::vector<HP>> regions = { { { 0, s0, -1 } }, { { 0, s1, 1 } }, { { 0, s0, 1 }, { 0, s1, -1 }, { 1, y1, 1 } }, { { 0, s0, 1 }, { 0, s1, -1 }, { 1, y0, -1 } } };
            if (flat) regions.resize(2); if (across) { regions.push_back({ { 0, s0, 1 }, { 0, s1, -1 }, { 2, tol, 1 } }); regions.push_back({ { 0, s0, 1 }, { 0, s1, -1 }, { 2, -0.35f, -1 } }); }
            for (const auto& reg : regions) {
                std::vector<Vtx> poly(V, V + 3);
                for (const HP& h : reg) { std::vector<Vtx> out; size_t np = poly.size(); if (!np) break;
                    for (size_t i = 0; i < np; i++) { const Vtx& P0 = poly[i]; const Vtx& P1 = poly[(i + 1) % np]; float a0, b0, c0, a1, b1, c1; sy(P0, a0, b0, c0); sy(P1, a1, b1, c1);
                        float f0 = h.sgn * ((h.ax == 2 ? c0 : h.ax ? b0 : a0) - h.v), f1 = h.sgn * ((h.ax == 2 ? c1 : h.ax ? b1 : a1) - h.v);
                        if (f0 >= 0) out.push_back(P0); if ((f0 >= 0) != (f1 >= 0)) out.push_back(lerp(P0, P1, f0 / (f0 - f1))); }
                    poly.swap(out); }
                if (poly.size() < 3) continue; unsigned b = (unsigned)m.v.size(); m.v.insert(m.v.end(), poly.begin(), poly.end());
                for (size_t i = 1; i + 1 < poly.size(); i++) keep.insert(keep.end(), { b, b + (unsigned)i, b + (unsigned)i + 1 });
            }
        }
        while (from.size() * 3 < keep.size()) from.push_back((int)nt - 1);
        m.idx.swap(keep); retag(m, from);
    }
    // what the building had made inside where the room now is (the rooms behind its windows, their blinds): gone
    // what the building had made inside where the room now is (the rooms behind its windows, their blinds, a pane): cut away.
    // 4.5 by clipping: a triangle that reaches into the room keeps only what lies outside it (the box taken out of it as six
    // slabs round it), so a room upstairs whose walls dipped below the lobby's ceiling keeps the part above it, and the
    // lobby is clear (by its middle alone, big triangles were left across it: the blue rooms)
    static void clearInside(MB& m, V3 O, V3 n, V3 a, float s0, float s1, float d0, float d1, float y0, float y1) {
        auto co = [&](const Vtx& v, int ax) { V3 d(v.px - O.x, v.py - O.y, v.pz - O.z); return ax == 0 ? dot(d, a) : ax == 1 ? -dot(d, n) : v.py; };
        auto lerp = [](const Vtx& p, const Vtx& q, float t) { Vtx r; const float* A = &p.px; const float* B = &q.px; float* R = &r.px; for (int i = 0; i < 12; i++) R[i] = A[i] + (B[i] - A[i]) * t; r.mat = p.mat; return r; };
        struct HP { int ax; float v; int sgn; };
        const std::vector<std::vector<HP>> regions = { { { 0, s0, -1 } }, { { 0, s1, 1 } }, { { 0, s0, 1 }, { 0, s1, -1 }, { 1, d0, -1 } }, { { 0, s0, 1 }, { 0, s1, -1 }, { 1, d1, 1 } },
            { { 0, s0, 1 }, { 0, s1, -1 }, { 1, d0, 1 }, { 1, d1, -1 }, { 2, y0, -1 } }, { { 0, s0, 1 }, { 0, s1, -1 }, { 1, d0, 1 }, { 1, d1, -1 }, { 2, y1, 1 } } };
        std::vector<unsigned> keep; keep.reserve(m.idx.size()); const size_t nt = m.idx.size() / 3;
        std::vector<int> from; for (size_t t = 0; t < nt; t++) { while (from.size() * 3 < keep.size()) from.push_back((int)t - 1);
            unsigned i0 = m.idx[t * 3], i1 = m.idx[t * 3 + 1], i2 = m.idx[t * 3 + 2]; const Vtx V[3] = { m.v[i0], m.v[i1], m.v[i2] };
            float lo[3], hi[3]; for (int e = 0; e < 3; e++) { lo[e] = 1e9f; hi[e] = -1e9f; for (int c = 0; c < 3; c++) { float u = co(V[c], e); lo[e] = std::min(lo[e], u); hi[e] = std::max(hi[e], u); } }
            if (hi[0] <= s0 || lo[0] >= s1 || hi[1] <= d0 || lo[1] >= d1 || hi[2] <= y0 || lo[2] >= y1) { keep.insert(keep.end(), { i0, i1, i2 }); continue; }
            for (const auto& reg : regions) {
                std::vector<Vtx> poly(V, V + 3);
                for (const HP& h : reg) { std::vector<Vtx> out; size_t np = poly.size(); if (!np) break;
                    for (size_t i = 0; i < np; i++) { const Vtx& P0 = poly[i]; const Vtx& P1 = poly[(i + 1) % np]; float f0 = h.sgn * (co(P0, h.ax) - h.v), f1 = h.sgn * (co(P1, h.ax) - h.v);
                        if (f0 >= 0) out.push_back(P0); if ((f0 >= 0) != (f1 >= 0)) out.push_back(lerp(P0, P1, f0 / (f0 - f1))); }
                    poly.swap(out); }
                if (poly.size() < 3) continue; unsigned b0 = (unsigned)m.v.size(); m.v.insert(m.v.end(), poly.begin(), poly.end());
                for (size_t i = 1; i + 1 < poly.size(); i++) keep.insert(keep.end(), { b0, b0 + (unsigned)i, b0 + (unsigned)i + 1 });
            }
        }
        while (from.size() * 3 < keep.size()) from.push_back((int)nt - 1);
        m.idx.swap(keep); retag(m, from);
    }
    void walkInsBuild(std::vector<BOut>& outs, std::vector<BOut>& furn) {
        walkIns.clear(); walkInRooms[0] = walkInRooms[1] = 0; walkInWorst = 0;
        if (g_interiors.empty() || getenv("FCF_NO_WALKINS")) return;
        int made = 0; std::vector<const Box*> nearB;
        for (size_t k = 0; k < outs.size() && made < 220; k++) {
            BOut& bo = outs[k]; if (bo.shops > 0 || bo.fitted > 0 || bo.doors > 0 || bo.boxes.empty() || bo.shopFronts) continue;   // (not one with shops, nor shopfronts painted on (4.5 real windows above are fine))
            // its ground box: the biggest that starts at the ground
            int bi = -1; float best = 0; for (int i = 0; i < (int)bo.boxes.size(); i++) { const Box& b = bo.boxes[i]; float g = H(b.cx, b.cz); if (b.y0 > g + 0.6f || b.top < g + 4.2f) continue; float ar = b.hx * b.hz; if (ar > best) { best = ar; bi = i; } }
            if (bi < 0) continue; const Box b = bo.boxes[bi];
            const bool shed = bo.kinds[B_SHED] > 0 || (b.top - H(b.cx, b.cz) < 12.5f && b.hx * b.hz > 70);
            const float bc = cosf(b.ca), bs = sinf(b.ca); const V3 ax(bc, 0, -bs), az(bs, 0, bc), ctr(b.cx, 0, b.cz);
            // the template: the widest of its kind that fits this footprint, picked by the place
            int bf = -1; float bestRd = 1e9f; const InteriorTpl* tp = nullptr; float gy = 0;
            for (int f = 0; f < 4; f++) {
                V3 n = f == 0 ? ax : f == 1 ? ax * -1 : f == 2 ? az : az * -1; float h = f < 2 ? b.hx : b.hz, A = f < 2 ? b.hz : b.hx; V3 a(-n.z, 0, n.x);
                const InteriorTpl* pick = nullptr; for (const InteriorTpl& q : g_interiors) if (q.kind == (shed ? "hall" : "lobby") && q.fitW + 0.6f <= 2 * A && q.fitD + 0.6f <= 2 * h && (!pick || q.fitW > pick->fitW)) pick = &q;
                if (!pick) continue; V3 O = ctr + n * h;
                float g0 = H(O.x + n.x * 2, O.z + n.z * 2), rd = RD(O.x + n.x * 3, O.z + n.z * 3); bool ok = g0 > -0.3f;   // (not over the sea)
                nearB.clear(); if (ok) { boxesNear(outs, O.x, O.z, 5.0f, (int)k, nearB); boxesNear(furn, O.x, O.z, 5.0f, -1, nearB); }   // (5.8.8 the points below are within 3.7 m of O, and ask 0.3 m round them)
                for (float d = 0.3f; d <= 3.4f && ok; d += 0.3f) for (float sx = -1.2f; sx <= 1.21f && ok; sx += 0.4f) { V3 p = O + n * d + a * sx; if (fabsf(H(p.x, p.z) - g0) > 0.5f) ok = false; for (size_t q = 0; q < nearB.size() && ok; q++) if (inBox(*nearB[q], p.x, p.z, g0 + 1.0f, 0.3f)) ok = false; }   // (4.5 looked for closely, and the street's furniture too: a planter or a thin wall stood before some doors)
                // 4.5 (the user: the ground and its grass still came up through the floor) the floor goes over the highest ground anywhere in the room, its walls and its doorway, looked for every quarter metre; not a room whose ground climbs more than a step
                float top = g0, low = g0; for (float d = -0.6f; d <= pick->fitD + 0.9f && ok; d += 0.25f) for (float sx = -pick->fitW * 0.5f - 0.5f; sx <= pick->fitW * 0.5f + 0.5f; sx += 0.25f) { V3 p = O - n * d + a * sx; float hh = H(p.x, p.z); top = std::max(top, hh); low = std::min(low, hh); }
                if (top - g0 > 0.4f || top - low > 1.2f) ok = false;
                for (const Ladder& L : ladders) if (ok && (L.x - O.x) * (L.x - O.x) + (L.z - O.z) * (L.z - O.z) < (A + 2) * (A + 2) && fabsf((L.x - O.x) * n.x + (L.z - O.z) * n.z) < 1.0f) ok = false;   // (a ladder up this face)
                if (ok && rd < bestRd) { bestRd = rd; bf = f; tp = pick; gy = top; }
            }
            if (bf < 0 || !tp) continue;
            const int f = bf; const V3 n = f == 0 ? ax : f == 1 ? ax * -1 : f == 2 ? az : az * -1; const float h = f < 2 ? b.hx : b.hz, A = f < 2 ? b.hz : b.hx; const V3 a(-n.z, 0, n.x);
            const V3 O = ctr + n * h; const float W = tp->fitW, D = tp->fitD, t = 0.3f, fy = gy + 0.06f, cy = fy + tp->fitH + (shed ? 0.4f : 0.3f), slab = cy + 0.3f;
            if (slab > b.top - 0.5f) continue;
            // 4.5 (the user: "I can no longer enter buildings") some builders give a building its ground box twice: every copy goes, or the copy left filled the lobby, unseen. Any other box of the building standing in the room or its doorway: no lobby here
            std::vector<int> same; bool blocked = false;
            for (int i = 0; i < (int)bo.boxes.size() && !blocked; i++) { const Box& o = bo.boxes[i];
                if (i == bi || (fabsf(o.cx - b.cx) < 0.06f && fabsf(o.cz - b.cz) < 0.06f && fabsf(o.hx - b.hx) < 0.06f && fabsf(o.hz - b.hz) < 0.06f && fabsf(o.ca - b.ca) < 0.01f && o.y0 < fy + 0.3f && o.top > cy - 0.3f && o.top <= b.top + 0.01f)) { same.push_back(i); continue; }
                if (o.top < fy + 0.15f || o.y0 > cy - 0.1f) continue; const float oc = cosf(o.ca), os = sinf(o.ca);
                for (float d = -0.4f; d <= t + D && !blocked; d += 0.3f) for (float sx = -W * 0.5f; sx <= W * 0.5f + 0.01f; sx += 0.3f) { if (d < t && fabsf(sx) > 0.9f) continue; V3 q = O + a * sx - n * d; float dx = q.x - o.cx, dz = q.z - o.cz;
                    if (fabsf(dx * oc - dz * os) < o.hx && fabsf(dx * os + dz * oc) < o.hz) { blocked = true; break; } } }
            if (blocked) continue;
            // 4.5 a building that has glass or shop rooms where the lobby would go (a podium's shops: their panes hung across the room and turned it blue) gets none
            auto crosses = [&](const MB& m) { for (size_t q = 0; q + 2 < m.idx.size(); q += 3) { float lo[3] = { 1e9f, 1e9f, 1e9f }, hi[3] = { -1e9f, -1e9f, -1e9f };
                    for (int c = 0; c < 3; c++) { const Vtx& v = m.v[m.idx[q + c]]; V3 d = V3(v.px, v.py, v.pz) - O; float u[3] = { dot(d, a), -dot(d, n), v.py }; for (int e = 0; e < 3; e++) { lo[e] = std::min(lo[e], u[e]); hi[e] = std::max(hi[e], u[e]); } }
                    if (hi[0] > -W * 0.5f && lo[0] < W * 0.5f && hi[1] > -0.2f && lo[1] < t + D && hi[2] > fy - 0.2f && lo[2] < cy + 0.2f) return true; } return false; };
            if (bo.kinds[B_PODIUM] > 0 || crosses(bo.glass) || crosses(bo.shop)) continue;
            if (getenv("FCF_WALKIN_LOG")) { for (const Box& ob : bo.boxes) fprintf(stderr, "  other %.1f %.1f h %.1f %.1f y %.1f..%.1f\n", ob.cx, ob.cz, ob.hx, ob.hz, ob.y0, ob.top); fprintf(stderr, "  shops %d flag %d shopidx %zu glass %zu doors %d\n", bo.shops, (int)bo.shopFronts, bo.shop.idx.size(), bo.glass.idx.size(), bo.doors); fprintf(stderr, "walkin %zu box %.1f %.1f h %.1f %.1f ang %.2f y %.1f..%.1f boxes %zu kinds", k, b.cx, b.cz, b.hx, b.hz, b.ca, b.y0, b.top, bo.boxes.size()); for (int q = 0; q < 7; q++) fprintf(stderr, " %d", bo.kinds[q]); fprintf(stderr, " door %.1f %.1f\n", O.x, O.z); }
            const float dw = shed ? 3.6f : 1.6f, dh = shed ? 3.4f : 2.4f;   // (a warehouse's roller door, an office's double door)
            // the ground box cut round the room: the walls either side, behind, the front either side of the door and over it, and the block above
            std::vector<Box> nb;
            auto rect = [&](float s0, float s1, float d0, float d1, float y0, float y1) { if (s1 - s0 < 0.05f || d1 - d0 < 0.05f || y1 - y0 < 0.05f) return; V3 c = O + a * ((s0 + s1) * 0.5f) - n * ((d0 + d1) * 0.5f);
                float ha = (s1 - s0) * 0.5f, hn = (d1 - d0) * 0.5f; nb.push_back({ c.x, c.z, f < 2 ? hn : ha, f < 2 ? ha : hn, b.ca, 0, y0, y1 }); };
            rect(-A, -W * 0.5f, 0, 2 * h, b.y0, slab); rect(W * 0.5f, A, 0, 2 * h, b.y0, slab); rect(-W * 0.5f, W * 0.5f, t + D, 2 * h, b.y0, slab);
            rect(-W * 0.5f, -dw * 0.5f, 0, t, b.y0, slab); rect(dw * 0.5f, W * 0.5f, 0, t, b.y0, slab); rect(-dw * 0.5f, dw * 0.5f, 0, t, fy + dh, slab);
            rect(-W * 0.5f, W * 0.5f, t, t + D, b.y0, fy); rect(-dw * 0.5f, dw * 0.5f, 0, t, b.y0, fy);   // (its floor, and the sill under the door)
            rect(-A, A, 0, 2 * h, slab, b.top);
            for (int q = (int)same.size() - 1; q >= 0; q--) bo.boxes.erase(bo.boxes.begin() + same[q]);
            bo.boxes.insert(bo.boxes.end(), nb.begin(), nb.end());
            // the doorway out of the walls (and the façade's frames and sills)
            cutDoor(bo.mb, O, n, a, -dw * 0.5f, dw * 0.5f, fy, fy + dh, 0.5f); cutDoor(bo.fac, O, n, a, -dw * 0.5f, dw * 0.5f, fy, fy + dh, 0.6f); cutDoor(bo.small, O, n, a, -dw * 0.5f, dw * 0.5f, fy, fy + dh, 0.6f);
            if (k < furn.size()) for (MB* m : { &furn[k].mb, &furn[k].fac, &furn[k].small }) clearInside(*m, O, n, a, -W * 0.5f + 0.02f, W * 0.5f - 0.02f, t + 0.02f, t + D - 0.02f, fy - 0.3f, cy + 0.04f);   // (its awnings and signs, where they came through the wall)
            for (MB* m : { &bo.mb, &bo.fac, &bo.small, &bo.shop, &bo.glass }) clearInside(*m, O, n, a, -W * 0.5f + 0.02f, W * 0.5f - 0.02f, t + 0.02f, t + D - 0.02f, fy - 0.3f, cy + 0.04f);
            // the room
            MB& room = LITE ? bo.fac : bo.shop; const V3 up(0, 1, 0);
            auto P = [&](float x, float z, float y) { return O + a * x - n * (t + z) + V3(0, y, 0); };   // (the template's frame: x across, z in from the street, y up)
            const V3 rc = P(0, D * 0.5f, fy + 1.2f);
            auto tv = [&](V3 p, V3 nn, V3 c, float u, float v, float mtl) { Vtx x; x.px = p.x; x.py = p.y; x.pz = p.z; x.nx = nn.x; x.ny = nn.y; x.nz = nn.z; x.r = c.x; x.g = c.y; x.b = c.z; x.u = u; x.v = v; x.mat = mtl; room.v.push_back(x); };
            auto rq = [&](V3 p0, V3 p1, V3 p2, V3 p3, float u1, float v1, float mtl, V3 c, V3 toward) {   // (a quad of the shell facing `toward`: uvs 0..u1, 0..v1)
                V3 nn = norm(::cross(p1 - p0, p3 - p0)); bool sw = dot(nn, toward - p0) < 0; if (sw) { std::swap(p1, p3); nn = nn * -1; }
                unsigned q = (unsigned)room.v.size(); tv(p0, nn, c, 0, 0, mtl); tv(p1, nn, c, sw ? 0 : u1, sw ? v1 : 0, mtl); tv(p2, nn, c, u1, v1, mtl); tv(p3, nn, c, sw ? u1 : 0, sw ? 0 : v1, mtl); for (unsigned i : { 0u, 1u, 2u, 0u, 2u, 3u }) room.idx.push_back(q + i); };   // (the uvs stay with their corners when it is turned round)
            const float rh = cy - fy; const V3 white(1, 1, 1), paint = shed ? V3(0.95f, 0.95f, 0.95f) : V3(1.0f, 0.97f, 0.92f);
            rq(P(-W / 2, 0, fy), P(W / 2, 0, fy), P(W / 2, D, fy), P(-W / 2, D, fy), W, D, tp->floorMat, white, rc);
            rq(P(-W / 2, 0, cy), P(W / 2, 0, cy), P(W / 2, D, cy), P(-W / 2, D, cy), W * 0.5f, D * 0.5f, tp->ceilMat, white, rc);
            rq(P(-W / 2, D, fy), P(W / 2, D, fy), P(W / 2, D, cy), P(-W / 2, D, cy), W * 0.5f, rh * 0.5f, tp->wallMat, paint, rc);
            rq(P(-W / 2, 0, fy), P(-W / 2, D, fy), P(-W / 2, D, cy), P(-W / 2, 0, cy), D * 0.5f, rh * 0.5f, tp->wallMat, paint, rc);
            rq(P(W / 2, 0, fy), P(W / 2, D, fy), P(W / 2, D, cy), P(W / 2, 0, cy), D * 0.5f, rh * 0.5f, tp->wallMat, paint, rc);
            rq(P(-W / 2, 0, fy), P(-dw / 2, 0, fy), P(-dw / 2, 0, cy), P(-W / 2, 0, cy), (W - dw) * 0.25f, rh * 0.5f, tp->wallMat, paint, rc);   // (the inside of the front)
            rq(P(dw / 2, 0, fy), P(W / 2, 0, fy), P(W / 2, 0, cy), P(dw / 2, 0, cy), (W - dw) * 0.25f, rh * 0.5f, tp->wallMat, paint, rc);
            rq(P(-dw / 2, 0, fy + dh), P(dw / 2, 0, fy + dh), P(dw / 2, 0, cy), P(-dw / 2, 0, cy), dw * 0.5f, (cy - fy - dh) * 0.5f, tp->wallMat, paint, rc);
            {   // 4.5 the shell's other side, plain: seen through a window upstairs or beside it, the lobby is a box, not a hole
                const V3 oc = paint * 0.7f; const float e = 0.04f;
                rq(P(-W / 2, D + e, fy), P(W / 2, D + e, fy), P(W / 2, D + e, cy), P(-W / 2, D + e, cy), 1, 1, 3, oc, P(0, D + 9, fy + 1));
                rq(P(-W / 2 - e, 0, fy), P(-W / 2 - e, D, fy), P(-W / 2 - e, D, cy), P(-W / 2 - e, 0, cy), 1, 1, 3, oc, P(-W, D / 2, fy + 1));
                rq(P(W / 2 + e, 0, fy), P(W / 2 + e, D, fy), P(W / 2 + e, D, cy), P(W / 2 + e, 0, cy), 1, 1, 3, oc, P(W, D / 2, fy + 1));
                rq(P(-W / 2, 0, cy + e), P(W / 2, 0, cy + e), P(W / 2, D, cy + e), P(-W / 2, D, cy + e), 1, 1, 3, oc, P(0, D / 2, cy + 9)); }
            {   // the doorway's reveals: its sides and head through the wall's thickness, and a frame round it outside
                const V3 frame = shed ? V3(0.85f, 0.55f, 0.12f) : V3(0.14f, 0.14f, 0.15f); V3 o0 = O + V3(0, fy, 0);
                auto Q = [&](float s, float d, float y) { return O + a * s - n * d + V3(0, y, 0); };
                rq(Q(-dw / 2, -0.02f, fy), Q(-dw / 2, t, fy), Q(-dw / 2, t, fy + dh), Q(-dw / 2, -0.02f, fy + dh), 1, 1, 3, frame, Q(0, t * 0.5f, fy + 1));
                rq(Q(dw / 2, -0.02f, fy), Q(dw / 2, t, fy), Q(dw / 2, t, fy + dh), Q(dw / 2, -0.02f, fy + dh), 1, 1, 3, frame, Q(0, t * 0.5f, fy + 1));
                rq(Q(-dw / 2, -0.02f, fy + dh), Q(dw / 2, -0.02f, fy + dh), Q(dw / 2, t, fy + dh), Q(-dw / 2, t, fy + dh), 1, 1, 3, frame, Q(0, t * 0.5f, fy));
                for (int sd = -1; sd <= 1; sd += 2) rq(Q(sd * (dw / 2 + 0.12f), -0.03f, fy), Q(sd * dw / 2, -0.03f, fy), Q(sd * dw / 2, -0.03f, fy + dh + 0.12f), Q(sd * (dw / 2 + 0.12f), -0.03f, fy + dh + 0.12f), 1, 1, 3, frame, Q(0, -3, fy + 1));
                rq(Q(-dw / 2, -0.03f, fy + dh), Q(dw / 2, -0.03f, fy + dh), Q(dw / 2, -0.03f, fy + dh + 0.12f), Q(-dw / 2, -0.03f, fy + dh + 0.12f), 1, 1, 3, frame, Q(0, -3, fy + 1));
                if (shed) rq(Q(-dw / 2, t - 0.02f, fy + dh - 0.5f), Q(dw / 2, t - 0.02f, fy + dh - 0.5f), Q(dw / 2, t - 0.02f, fy + dh), Q(-dw / 2, t - 0.02f, fy + dh), 1, 1, 3, V3(0.32f, 0.33f, 0.35f), Q(0, -3, fy + 1));   // (the roller door, rolled up)
                (void)o0;
            }
            // the fittings, solid on foot (what reaches the top of the fit reaches this ceiling)
            for (const ITri& q : tp->tris) { V3 w[3], nn[3];
                for (int c = 0; c < 3; c++) { float yy = q.p[c].y >= tp->fitH - 0.02f ? cy - fy : q.p[c].y; w[c] = P(q.p[c].x, q.p[c].z, fy + yy); nn[c] = norm(a * q.n[c].x - n * q.n[c].z + up * q.n[c].y); }
                unsigned q0 = (unsigned)room.v.size(); for (int c = 0; c < 3; c++) tv(w[c], nn[c], q.col, q.uv[c * 2], q.uv[c * 2 + 1], q.mat); room.idx.push_back(q0); room.idx.push_back(q0 + 1); room.idx.push_back(q0 + 2);
                if (q.mat > 9.0f && std::max({ w[0].y, w[1].y, w[2].y }) > fy + 0.06f && len(::cross(w[1] - w[0], w[2] - w[0])) > 0.004f) { bo.col.push_back(w[0]);   // (not what lies flat on the floor: a mat is walked over)
                     bo.col.push_back(w[1]); bo.col.push_back(w[2]); } }
            for (const IMark& mk : tp->marks) { V3 w = P(mk.pos.x, mk.pos.z, fy + mk.pos.y);
                if (mk.name == "switch") { V3 wz = a * sinf(mk.yaw) - n * cosf(mk.yaw); bo.iswitches.insert(bo.iswitches.end(), { w.x, w.y, w.z, wz.x, wz.z }); }
                else { int kk = mk.name == "crate" ? 2 : mk.name == "drum" ? 3 : mk.name == "bin" ? 1 : mk.name == "cone" ? 0 : -1; if (kk >= 0) bo.iprops.insert(bo.iprops.end(), { (float)kk, w.x, w.y, w.z, atan2f(a.z, a.x) }); } }
            // 4.5 the building's own lights that stood where the room now is (a podium's shop lights, blue-white: they lit the lobby blue) go
            for (std::vector<float>* nv : { &bo.neon, k < furn.size() ? &furn[k].neon : &bo.neon }) { std::vector<float> kept; for (size_t q = 0; q + 5 < nv->size(); q += 6) { V3 d = V3((*nv)[q], 0, (*nv)[q + 2]) - O; float ss = dot(d, a), dd = -dot(d, n), yy = (*nv)[q + 1];
                if (fabsf(ss) < W * 0.5f + 0.3f && dd > -0.1f && dd < t + D + 0.3f && yy > fy - 0.5f && yy < cy + 0.5f) continue; kept.insert(kept.end(), nv->begin() + q, nv->begin() + q + 6); } nv->swap(kept); }
            // its lamps: panels in the ceiling, lit, and lights for the shaders
            int nl = std::max(1, (int)roundf(W / 3.2f)), nd = std::max(1, (int)roundf(D / 3.5f));
            for (int i = 0; i < nl; i++) for (int j = 0; j < nd; j++) { float sc = -W / 2 + W * (i + 0.5f) / nl, tc = D * (j + 0.5f) / nd;
                rq(P(sc - 0.55f, tc - 0.18f, cy - 0.02f), P(sc + 0.55f, tc - 0.18f, cy - 0.02f), P(sc + 0.55f, tc + 0.18f, cy - 0.02f), P(sc - 0.55f, tc + 0.18f, cy - 0.02f), 1, 1, 6.0f, V3(1.0f, 0.96f, 0.88f), P(sc, tc, fy));
                if (j == nd / 2 || nd == 1) { V3 lp = P(sc, tc, cy - 0.4f); bo.light(lp.x, lp.y, lp.z, V3(1.0f, 0.88f, 0.70f) * 0.75f); } }
            { V3 c = P(0, D * 0.5f, 0); c.y = fy; V3 in = n * -1; bo.zones.insert(bo.zones.end(), { c.x, c.y, c.z, W * 0.5f, D * 0.5f, fy, cy, a.x, a.z, in.x, in.z }); }
            { float worst = 0; for (float d = 0.0f; d <= D; d += 0.25f) for (float sx = -W * 0.5f; sx <= W * 0.5f; sx += 0.25f) { V3 p = O - n * (t + d) + a * sx; worst = std::max(worst, H(p.x, p.z) - fy); } walkInWorst = std::max(walkInWorst, worst); }   // (tests: the ground's highest over a floor)
            if (getenv("FCF_WALKIN_CROSS")) { auto cr = [&](const MB& m) { int c = 0; for (size_t q = 0; q + 2 < m.idx.size(); q += 3) { float lo[3] = { 1e9f, 1e9f, 1e9f }, hi[3] = { -1e9f, -1e9f, -1e9f };
                    for (int c2 = 0; c2 < 3; c2++) { const Vtx& v = m.v[m.idx[q + c2]]; V3 d = V3(v.px, v.py, v.pz) - O; float u[3] = { dot(d, a), -dot(d, n), v.py }; for (int e = 0; e < 3; e++) { lo[e] = std::min(lo[e], u[e]); hi[e] = std::max(hi[e], u[e]); } }
                    if (hi[0] > -W * 0.5f + 0.3f && lo[0] < W * 0.5f - 0.3f && hi[1] > t + 0.3f && lo[1] < t + D - 0.3f && hi[2] > fy + 0.3f && lo[2] < cy - 0.3f) { c++; if (getenv("FCF_WALKIN_CROSS")[0] == '2') { fprintf(stderr, "  tri"); for (int c2 = 0; c2 < 3; c2++) { const Vtx& v = m.v[m.idx[q + c2]]; fprintf(stderr, " (%.2f %.2f %.2f)", v.px, v.py, v.pz); } fprintf(stderr, " mat %.2f col %.2f %.2f %.2f\n", m.v[m.idx[q]].mat, m.v[m.idx[q]].r, m.v[m.idx[q]].g, m.v[m.idx[q]].b); } } } return c; };
                for (size_t j = 0; j < outs.size(); j++) { int c[5] = { cr(outs[j].mb), cr(outs[j].fac), cr(outs[j].small), j == k ? 0 : cr(outs[j].shop), cr(outs[j].glass) }; int f2[3] = { j < furn.size() ? cr(furn[j].mb) : 0, j < furn.size() ? cr(furn[j].fac) : 0, j < furn.size() ? cr(furn[j].small) : 0 };
                    if (c[0] + c[1] + c[2] + c[3] + c[4] + f2[0] + f2[1] + f2[2]) fprintf(stderr, "cross room %.1f %.1f: building %zu%s mb %d fac %d small %d shop %d glass %d furn %d %d %d\n", O.x, O.z, j, j == k ? " (own)" : "", c[0], c[1], c[2], c[3], c[4], f2[0], f2[1], f2[2]); } }
            walkIns.insert(walkIns.end(), { O.x, fy, O.z, -n.x, -n.z, shed ? 1.0f : 0.0f }); walkInRooms[shed ? 1 : 0]++; made++;
        }
    }
#include "towers.h"   // 6.1 towers you can go up
    // 5.2.1 (the user: "The ladders and boardwalks actually need to make sense and lead to rooms with extra power ups")
    // a way up is a route now, and every route ends in a room. A boardwalk is built only with a ladder up to one end of
    // it, and a room on the roof at the other: ladder, roof, boardwalk, room. A ladder of its own leads to a room on its
    // own roof. A room: a hut of concrete on the roof, 3.8 by 3.2 m, its door toward the way you arrive (the ladder's top,
    // the boardwalk's end), lit amber over the door; roofRooms keeps each (the battle royale puts a stash crate in it).
    // Nothing is built that cannot be reached or leads nowhere
    std::vector<float> roofRooms;   // (x, y of its floor, z, the door's way out x z: 5 each)
    void skyways(const std::vector<BOut>& outs, BOut& sky) {
        Rng r; r.s = 0x51ad0e5u ^ ((uint32_t)def->seed * 2654435761u); r.f();
        const V3 steel(0.30f, 0.31f, 0.33f), wood(0.46f, 0.33f, 0.21f), rung(0.55f, 0.56f, 0.58f), wallC(0.47f, 0.46f, 0.44f), amber(1.0f, 0.62f, 0.15f);
        std::vector<int> tall(outs.size(), -1);   // (each building's tallest box)
        for (size_t k = 0; k < outs.size(); k++) { float best = -1e9f; for (int i = 0; i < (int)outs[k].boxes.size(); i++) if (outs[k].boxes[i].top > best) { best = outs[k].boxes[i].top; tall[k] = i; } if (outs[k].tower) tall[k] = -1; }   // (6.1 not on a tower: it has its own stairs, and a parapet)
        int nLad = 0, nWalk = 0; std::vector<char> walked(outs.size(), 0), laddered(outs.size(), 0), roomed(outs.size(), 0);
        // a ladder up building k (build false: only whether one fits). top: where you step off it onto the roof
        auto ladder = [&](size_t k, int face0, bool build, V3& top) {
            const Box& b = outs[k].boxes[tall[k]]; float g = H(b.cx, b.cz), ht = b.top - g; if (ht < 5 || ht > 40 || nLad >= 90) return false;
            const float bc = cosf(b.ca), bs = sinf(b.ca); const V3 ax(bc, 0, -bs), az(bs, 0, bc);
            for (int q = 0; q < 4; q++) { int fq = (face0 + q) % 4;
                V3 n = fq == 0 ? ax : fq == 1 ? ax * -1 : fq == 2 ? az : az * -1; float h = fq < 2 ? b.hx : b.hz, along = (fq < 2 ? b.hz : b.hx) * 0.45f;
                V3 side = fq < 2 ? az : ax; V3 wall = V3(b.cx, 0, b.cz) + n * h + side * along, out = wall + n * 1.2f;
                float gy = H(out.x, out.z); if (!cityGround(out.x, out.z) || RD(out.x, out.z) < ROADW + 1.5f || fabsf(gy - H(wall.x, wall.z)) > 0.5f) continue;
                if (inAnyBox(outs, out.x, out.z, gy + 1, 0.3f, -1) || inAnyBox(outs, wall.x + n.x * 0.4f, wall.z + n.z * 0.4f, gy + 1, 0.0f, (int)k)) continue;
                top = wall - n * 0.8f; top.y = b.top;
                { bool blocked = false; for (float in2 : { 0.8f, 1.6f, 2.6f, 3.4f, 4.2f }) { V3 q = wall - n * in2; if (inAnyBox(outs, q.x, q.z, b.top + 0.5f, 0.3f, -1)) blocked = true;   // (5.2.1 the top steps off onto the roof itself, not into a parapet or a raised deck over it)
                      for (size_t jk = 0; jk + 3 < outs[k].roofJunk.size(); jk += 4) { const float* J = &outs[k].roofJunk[jk]; if (J[3] > b.top - 0.5f && hypotf(q.x - J[0], q.z - J[1]) < J[2] + 0.3f) blocked = true; } }
                  if (blocked) continue; }
                if (!build) return true;
                const float off = 0.16f, wdt = 0.26f, ty = b.top + 1.0f; V3 base = wall + n * off;
                for (int s = -1; s <= 1; s += 2) { V3 p = base + side * (wdt * s); sky.mb.box(p.x, p.z, 0.025f, 0.025f, 0, gy - 0.1f, ty, steel, 3, steel, 3); }   // (its rails)
                for (float y = gy + 0.3f; y < ty - 0.05f; y += 0.3f) { float a = atan2f(side.x, side.z); sky.mb.box(base.x, base.z, 0.015f, wdt, a, y, y + 0.03f, rung, 3, rung, 3); }   // (its rungs)
                { V3 p = base + n * 0.05f; float a = atan2f(n.x, n.z); sky.mb.box(p.x, p.z, wdt + 0.03f, 0.04f, a, ty - 0.06f, ty, steel, 3, steel, 3); }   // (the grab bar over the top)
                V3 st = wall + n * 0.42f; ladders.push_back({ st.x, st.z, n.x, n.z, gy, b.top }); nLad++; laddered[k] = 1; return true; }
            return false; };
        // a room on building k's roof, its door toward arrive (build false: only whether one fits, clear of everything)
        const float RX = 1.9f, RZ = 1.6f, RH = 2.6f, TW = 0.12f, DW = 0.6f, DH = 2.1f;
        auto room = [&](size_t k, V3 arrive, bool build) {
            if (roomed[k] || roofRooms.size() / 5 >= 40) return false;
            const Box& b = outs[k].boxes[tall[k]]; if (b.hx < RX + 1.6f || b.hz < RZ + 1.6f) return false;   // (room round it to walk, and the ladder's or the boardwalk's landing clear)
            const float bc = cosf(b.ca), bs = sinf(b.ca); const V3 ax(bc, 0, -bs), az(bs, 0, bc); V3 c(b.cx, b.top, b.cz);
            auto clearAt = [&](V3 cc) { for (int i = -2; i <= 2; i++) for (int j = -2; j <= 2; j++) { V3 q = cc + ax * (i * (RX + 0.5f) * 0.5f) + az * (j * (RZ + 0.5f) * 0.5f);
                    for (float hy : { 0.3f, 1.2f, 2.4f }) if (inAnyBox(outs, q.x, q.z, b.top + hy, 0.15f, -1)) return false;
                    for (size_t jk = 0; jk + 3 < outs[k].roofJunk.size(); jk += 4) { const float* J = &outs[k].roofJunk[jk]; if (J[3] > b.top - 0.5f && hypotf(q.x - J[0], q.z - J[1]) < J[2] + 0.4f) return false; } }   // (nor in its air-conditioning, its stair house, its tank)
                return hypotf(cc.x - arrive.x, cc.z - arrive.z) > std::max(RX, RZ) + 3.6f; };   // (and well off the landing: room to step off the ladder or the boardwalk and turn)
            // where on the roof: the middle, else toward a corner or a side, whichever is clear (clear of everything over the
            // roof, its own building's stair house and tanks too)
            const float mu = b.hx - RX - 1.3f, mv = b.hz - RZ - 1.3f; bool found = false;
            for (int t = 0; t < 10 && !found; t++) { const int iu = t == 0 ? 0 : (t - 1) % 3 - 1, iv = t == 0 ? 0 : (t - 1) / 3 - 1; if (t > 0 && iu == 0 && iv == 0) continue;
                V3 cc = V3(b.cx, b.top, b.cz) + ax * (iu * mu) + az * (iv * mv); if (clearAt(cc)) { c = cc; found = true; } }
            if (!found) return false;
            auto P = [&](float u, float v) { return c + ax * u + az * v; };
            V3 d = arrive - c; float lu = dot(d, ax), lv = dot(d, az);
            const int side = fabsf(lu) / RX > fabsf(lv) / RZ ? (lu > 0 ? 0 : 1) : (lv > 0 ? 2 : 3);   // (the wall facing the way you come)
            if (!build) return true;
            const float y0 = b.top, a = b.ca;
            auto piece = [&](float u, float v, float hx, float hz, float ya, float yb, V3 col) { V3 q = P(u, v); sky.mb.box(q.x, q.z, hx, hz, a, ya, yb, col, 3, col, 3); sky.box(q.x, q.z, hx, hz, a, ya, yb); };
            for (int s = 0; s < 4; s++) { const bool xs = s < 2; const float sg = (s == 0 || s == 2) ? 1.0f : -1.0f, h = xs ? RZ : RX;   // (along the wall: half its length)
                auto at = [&](float along, float half, float ya, float yb, V3 col) { if (xs) piece(sg * (RX - TW), along, TW, half, ya, yb, col); else piece(along, sg * (RZ - TW), half, TW, ya, yb, col); };
                if (s != side) at(0, h, y0, y0 + RH, wallC);
                else { at(-(h + DW) * 0.5f, (h - DW) * 0.5f, y0, y0 + RH, wallC); at((h + DW) * 0.5f, (h - DW) * 0.5f, y0, y0 + RH, wallC);   // (either side of the door,
                    at(0, DW, y0 + DH, y0 + RH, wallC);   // over it,
                    { V3 q = xs ? P(sg * (RX + 0.02f), 0) : P(0, sg * (RZ + 0.02f)); sky.mb.box(q.x, q.z, xs ? 0.03f : DW + 0.1f, xs ? DW + 0.1f : 0.03f, a, y0 + DH + 0.05f, y0 + DH + 0.2f, amber, 3, amber, 3); } }   // and a lamp over it)
            }
            piece(0, 0, RX + 0.08f, RZ + 0.08f, y0 + RH, y0 + RH + 0.15f, wallC);   // (its roof)
            const V3 dn = side == 0 ? ax : side == 1 ? ax * -1 : side == 2 ? az : az * -1;
            roofRooms.insert(roofRooms.end(), { c.x, y0, c.z, dn.x, dn.z }); roomed[k] = 1; return true; };
        // the routes with a boardwalk: two roofs near the same height, nothing between; a ladder up one, the room on the other
        for (size_t k = 0; k < outs.size(); k++) {
            if (tall[k] < 0) continue; const Box& b = outs[k].boxes[tall[k]]; float g = H(b.cx, b.cz), ht = b.top - g;
            const float rw = r.f(); const int face0 = (int)(r.f() * 3.999f);
            if (!(rw < 0.5f && ht >= 8 && !walked[k] && nWalk < 30)) continue;
            int bestK = -1; float bestD = 1e9f; V3 pa, pb; float deckY = 0;
            for (size_t m = 0; m < outs.size(); m++) { if (m == k || walked[m] || tall[m] < 0) continue; const Box& c = outs[m].boxes[tall[m]];
                float dx = c.cx - b.cx, dz = c.cz - b.cz, d = sqrtf(dx * dx + dz * dz); if (d < 8 || d > 48 || d > bestD || fabsf(c.top - b.top) > 1.0f || c.top - H(c.cx, c.cz) < 8) continue;
                V3 dir(dx / d, 0, dz / d);
                auto exitAt = [&](const Box& bx, V3 from, V3 dd) { float t = 0, c = cosf(bx.ca), sn = sinf(bx.ca); for (; t < 60; t += 0.1f) { float x = from.x + dd.x * t, z = from.z + dd.z * t, ex = x - bx.cx, ez = z - bx.cz;
                    if (fabsf(ex * c - ez * sn) >= bx.hx || fabsf(ex * sn + ez * c) >= bx.hz) break; } return from + dd * t; };
                V3 e1 = exitAt(b, V3(b.cx, 0, b.cz), dir), e2 = exitAt(c, V3(c.cx, 0, c.cz), dir * -1); float gap = len(e2 - e1);
                if (gap < 4 || gap > 22 || dot(e2 - e1, dir) <= 0) continue;
                float y = std::min(b.top, c.top); bool clear = true;
                    for (float t = 0.5f; t < gap - 0.5f && clear; t += 1.0f) for (int s = -1; s <= 1; s++) { V3 p = e1 + dir * t + V3(-dir.z, 0, dir.x) * (0.8f * s); if (inAnyBox(outs, p.x, p.z, y - 0.6f, 0.2f, -1) || inAnyBox(outs, p.x, p.z, y + 1.5f, 0.2f, -1) || RD(p.x, p.z) < ROADW + 8 || sideStreet(p.x, p.z)) clear = false; }   // (not over the main road or a side street through to it: only the backstreets)
                if (!clear) continue; bestK = (int)m; bestD = d; pa = e1; pb = e2; deckY = y; }
            if (bestK < 0) continue;
            // the ladder on one end, the room on the other, either way round. Neither: no boardwalk
            const size_t m = (size_t)bestK; V3 top; size_t up = k, far = m; V3 land = pb;
            bool ok = !laddered[k] && ladder(k, face0, false, top) && room(m, pb, false);
            if (!ok) { up = m; far = k; land = pa; ok = !laddered[m] && ladder(m, face0, false, top) && room(k, pa, false); }
            if (!ok) continue;
            ladder(up, face0, true, top); room(far, land, true);
            walked[k] = walked[m] = 1; nWalk++; if (nWalk == 1) { skyWalk0[0] = (pa.x + pb.x) * 0.5f; skyWalk0[1] = deckY; skyWalk0[2] = (pa.z + pb.z) * 0.5f; }   // (the first one's middle, for tests)
            V3 dir = norm(pb - pa); V3 a0 = pa - dir * 0.8f, b0 = pb + dir * 0.8f; V3 mid = (a0 + b0) * 0.5f; float hl = len(b0 - a0) * 0.5f, ang = atan2f(dir.x, dir.z); V3 sd(-dir.z, 0, dir.x);
            sky.mb.box(mid.x, mid.z, 0.8f, hl, ang, deckY - 0.1f, deckY + 0.04f, wood, 3, wood, 3); sky.box(mid.x, mid.z, 0.8f, hl, ang, deckY - 0.12f, deckY + 0.04f);   // (the deck)
            for (int s = -1; s <= 1; s += 2) { V3 p = mid + sd * (0.72f * s); sky.mb.box(p.x, p.z, 0.06f, hl, ang, deckY - 0.45f, deckY - 0.1f, steel, 3, steel, 3);   // (a beam under each edge,
                V3 rr = mid + sd * (0.84f * s); sky.mb.box(rr.x, rr.z, 0.03f, hl - 0.8f, ang, deckY + 0.98f, deckY + 1.04f, steel, 3, steel, 3); sky.box(rr.x, rr.z, 0.05f, hl - 0.8f, ang, deckY + 0.04f, deckY + 1.05f);   // a rail along it,
                for (float t = -hl + 0.8f; t <= hl - 0.8f + 1e-3f; t += 1.5f) { V3 pp = rr + dir * t; sky.mb.box(pp.x, pp.z, 0.03f, 0.03f, ang, deckY + 0.04f, deckY + 1.0f, steel, 3, steel, 3); } }   // its posts)
        }
        // the ladders of their own: a third of the rest, each up to a room on its own roof
        Rng r2; r2.s = 0x1add3e5u ^ ((uint32_t)def->seed * 2246822519u); r2.f();
        for (size_t k = 0; k < outs.size(); k++) {
            if (tall[k] < 0) continue; const float rl = r2.f(); const int face0 = (int)(r2.f() * 3.999f);
            if (rl >= 0.34f || laddered[k] || walked[k]) continue; V3 top;
            if (!ladder(k, face0, false, top) || !room(k, top, false)) continue;
            ladder(k, face0, true, top); room(k, top, true);
        }
        skyWalks = nWalk;
    }
    // 3.9.4 a ladder to climb from p going dir: at its foot facing the wall, or on the roof at its top walking off the edge.
    // -1: none; top: from the roof
    int ladderNear(V3 p, V3 dir, bool& top) const {
        for (int i = 0; i < (int)ladders.size(); i++) { const Ladder& L = ladders[i]; V3 n(L.nx, 0, L.nz);
            float d = sqrtf((p.x - L.x) * (p.x - L.x) + (p.z - L.z) * (p.z - L.z));
            if (d < 0.7f && p.y > L.y0 - 0.4f && p.y < L.y1 - 1.3f && dot(dir, n) < -0.6f) { top = false; return i; }
            float rx = L.x - n.x * 0.8f, rz = L.z - n.z * 0.8f, dr = sqrtf((p.x - rx) * (p.x - rx) + (p.z - rz) * (p.z - rz));
            if (dr < 0.7f && fabsf(p.y - L.y1) < 0.4f && dot(dir, n) > 0.6f) { top = true; return i; } }
        return -1; }
    void joinAll(const std::vector<const BOut*>& parts) {
        std::vector<const MB*> a, b; a.reserve(parts.size()); b.reserve(parts.size()); for (const BOut* o : parts) { a.push_back(&o->mb); b.push_back(&o->small); }
        joinMeshes(mb, a); joinMeshes(smallMb, b);
        {   // 3.8.0 the façades, square by square (96 m): each square's triangles together, so the near ones are drawn alone
            std::vector<const BOut*> fp; for (const BOut* o : parts) if (!o->fac.idx.empty()) fp.push_back(o);
            auto sq = [](const BOut* o) { return std::make_pair((int)floorf(o->facX / 96.0f), (int)floorf(o->facZ / 96.0f)); };
            std::stable_sort(fp.begin(), fp.end(), [&](const BOut* p, const BOut* q) { return sq(p) < sq(q); });
            std::vector<const MB*> f; size_t at = facMb.idx.size(); for (const BOut* o : fp) f.push_back(&o->fac); joinMeshes(facMb, f);
            for (const BOut* o : fp) { auto k = sq(o); int n = (int)o->fac.idx.size();
                if (!facCells.empty() && facCells.back().kx == k.first && facCells.back().kz == k.second) facCells.back().count += n;
                else facCells.push_back({ k.first, k.second, (int)at, n }); at += n; }
        }
        { std::vector<const MB*> c, d; for (const BOut* o : parts) { c.push_back(&o->shop); d.push_back(&o->glass); shopRooms += o->shops; propPc += o->pcTris; shopDoors += o->doors; shopWays.insert(shopWays.end(), o->ways.begin(), o->ways.end()); if (o->doors && shopDoor[3] == 0 && shopDoor[4] == 0) for (int q = 0; q < 8; q++) shopDoor[q] = o->door[q]; if (o->shops && shopSpot[3] == 0 && shopSpot[4] == 0) for (int q = 0; q < 5; q++) shopSpot[q] = o->spot[q]; for (size_t q = 0; q + 2 < o->col.size(); q += 3) addColTri(o->col[q], o->col[q + 1], o->col[q + 2]); if ((o->fitAt[3] || o->fitAt[4]) && !g_interiorAt[3] && !g_interiorAt[4]) for (int q = 0; q < 5; q++) g_interiorAt[q] = o->fitAt[q]; g_interiorShops += o->fitted; zones.insert(zones.end(), o->zones.begin(), o->zones.end()); idoors.insert(idoors.end(), o->idoors.begin(), o->idoors.end()); iswitches.insert(iswitches.end(), o->iswitches.begin(), o->iswitches.end()); iprops.insert(iprops.end(), o->iprops.begin(), o->iprops.end()); } joinMeshes(shopMb, c); joinMeshes(glassMb, d); }   // (3.7.3)
        for (const BOut* o : parts) { for (const Box& x : o->boxes) addBox(x.cx, x.cz, x.hx, x.hz, x.ca, x.y0, x.top); lots.insert(lots.end(), o->lots.begin(), o->lots.end()); neon.insert(neon.end(), o->neon.begin(), o->neon.end()); for (int k = 0; k < 7; k++) kinds[k] += o->kinds[k]; }
    }
    struct Shaft { float x, y, z, yaw; }; std::vector<Shaft> shafts;   // 6.4 the bunkers in the hillsides (buildShafts; complex.h works their lifts): the lift's floor, the way out of it
    std::vector<float> shopWays;   // (6.4 every shop's doorway: its middle at the floor, the way in)
    int shopDoors = 0; float shopDoor[8] = {};   // (3.8.5 the shops' doors, and the first: its middle at the floor, the way in, a point in the glass beside it)
    int kinds[7] = {}, propTris = 0, propPc = 0;   // (3.8.2 propPc: of the props, the PC's alone: shopfronts, real windows)   // (tests) how many of each kind this track has; the props' triangles
    // 3.7.3 real shops behind the street-level windows (the user: build the real interior, so the glass can be seen
    // through and traced). A PC only: the 360's props have a budget, a phone's GPU and the web too little to spare
    static constexpr bool SHOPS = true;   // (3.8.5 phones and the web too, lighter: LITE)
    // 3.8.5 phones and the web (the user: "phones and 360 too"): the shops, their doors and the real windows, lighter. One
    // real floor of windows, the shops' rooms in the façade's squares (drawn near you only, as the chunked world is),
    // their shelves without the rows of goods on them
#if defined(FCF_GLES) || defined(FCF_MOBILE) || defined(__EMSCRIPTEN__) || defined(__ANDROID__)
    static constexpr bool LITE = true;
#else
    static constexpr bool LITE = false;
#endif
    Mesh shopIn, shopGlass; MB shopMb, glassMb; int shopTris = 0, shopRooms = 0;
    struct FacCell { int kx, kz, first, count; };   // 3.8.0 the façades' squares (96 m): their triangles in facade, drawn near you
    Mesh facade; MB facMb; std::vector<FacCell> facCells; int facTris = 0; float shopSpot[5] = {};
    Rng fr;   // the street furniture's own random numbers (build)
    void furniture(float x, float z, float hx, float hz, bool ct, BOut& bo) {   // a dumpster or a stack of pallets by a town building (into bo; its own random numbers, fr, in lot order)
        if (ct && fr.f() < 0.30f) {   // a dumpster or a stack of pallets against one wall, on the backstreet side (it leaves the middle of the street clear)
            int sdn = (int)(fr.f() * 4) & 3; float ox = sdn == 0 ? hx + 0.85f : sdn == 1 ? -hx - 0.85f : fr.r(-hx + 2, hx - 2), oz = sdn == 2 ? hz + 0.85f : sdn == 3 ? -hz - 0.85f : fr.r(-hz + 2, hz - 2);
            float px = x + ox, pz = z + oz, py = H(px, pz); bool bin = fr.f() < 0.65f; V3 col = bin ? (fr.f() < 0.5f ? V3(0.10f, 0.26f, 0.16f) : V3(0.12f, 0.18f, 0.32f)) : V3(0.50f, 0.38f, 0.22f);
            if (cityGround(px, pz) && py > 2.6f && (!SHOPS || RD(px, pz) > ROADW + 5.0f)) { float bx = sdn < 2 ? 0.7f : 1.3f, bz = sdn < 2 ? 1.3f : 0.7f;   // (3.8.5 a PC: never on a street side, where the shops' doors are)
#ifdef FCF_XENOS_CULL
                bo.small.cellTag = worldCell(px, pz);
#endif
                
#ifdef FCF_XENOS_CULL
                bo.small.box(
#else
                bo.mb.box(
#endif
                    px, pz, bx, bz, 0, py - 0.6f, py + (bin ? 1.35f : 0.9f), col, 3, col * 0.6f, 3);
#ifdef FCF_XENOS_CULL
#endif
                bo.box(px, pz, bx, bz, 0, py - 0.6f, py + (bin ? 1.35f : 0.9f)); }
        }
    }
    // 3.1 one town building, into bo (its own meshes, collision boxes and lot): built on a worker, joined on in order
    // (the lot loop in build). uOff: its windows' offset, drawn from the world's random numbers in the lot loop, in order
    // ---- 3.6.10.49 the districts' own buildings: each part of Fog City built its own way (they had all been the same
    // boxes and window grids). By the track's set (def->deco: a custom track takes its base's) and its land:
    //   Hilltop Heights   painted Victorian row houses on the steep streets, gables to the street, bay windows
    //   Midnight Mile     art deco: towers stepping back as they rise, fins, a stepped crown and spire, neon at every step
    //   Bayside, harbours warehouses (sawtooth or curved roofs, roller doors), stacked containers, cranes by the water
    //   the ice           log cabins under snow, orange research huts with masts
    //   the desert        adobe pueblos among the ruins (cityBuilding's desert branch)
    // Each keeps a collision box over its walls (the roofs' slopes are for the eye). Returns false for the town's usual.
    enum { ST_NONE, ST_VICTORIAN, ST_DECO, ST_DOCKS, ST_COLD, ST_ADOBE };
    static inline std::atomic<int> styledN[6] = {};   // (tests: buildings of each district style, every build)
    int districtStyle(bool ct, float ht, bool nearSea) const {
        if (!def || space) return ST_NONE;
        if (icy()) return ct && ht > 24 ? ST_NONE : ST_COLD;
        if (desert()) return ST_NONE;
        const int dc = def->deco;
        if (dc == 0) return ht < 26 ? ST_VICTORIAN : ST_NONE;
        if (dc == 3) return ST_DECO;
        if (dc == 1 || dc == 4 || def->water) return (nearSea || !ct) ? ST_DOCKS : ST_NONE;
        return ST_NONE;
    }
    // a gabled roof over a box: its ridge along the depth axis (dz: 1 the ridge runs along z, 0 along x)
    static void gable(MB& m, float cx, float cz, float hx, float hz, float y, float rise, bool alongZ, V3 roofC, V3 endC, float over) {
        float w = alongZ ? hx : hz, d = alongZ ? hz : hx;
        auto P = [&](float u, float v, float yy) { return alongZ ? V3(cx + u, yy, cz + v) : V3(cx + v, yy, cz + u); };   // (u across the ridge, v along it)
        for (int sd = -1; sd <= 1; sd += 2) {   // the two slopes, overhanging
            V3 a = P(sd * (w + over), -d - over, y - over * rise / w), b = P(sd * (w + over), d + over, y - over * rise / w), c = P(0, d + over, y + rise), e = P(0, -d - over, y + rise);
            if ((sd > 0) == alongZ) m.quad(a, b, c, e, roofC, 3); else m.quad(b, a, e, c, roofC, 3);
            m.quad(c, b, a, e, roofC * 0.8f, 3);   // (its underside)
        }
        for (int e = -1; e <= 1; e += 2) {   // the gable ends: triangles of wall
            V3 l = P(-w, e * d, y), r = P(w, e * d, y), t = P(0, e * d, y + rise);
            m.tri(l, r, t, endC, 3);
        }
    }
    void billboard(MB& S, float cx, float cz, float y, float yaw, Rng& br) const {   // a Warden poster on legs: black, a red ring round a white eye
        V3 blk(0.05f, 0.05f, 0.06f), red(0.85f, 0.06f, 0.05f), wht(0.92f, 0.9f, 0.86f), steel(0.3f, 0.3f, 0.32f); float W2 = 4.2f, H2 = 2.2f, lift = 2.4f;
        V3 f(sinf(yaw), 0, cosf(yaw)), a(cosf(yaw), 0, -sinf(yaw)); V3 c = V3(cx, y + lift + H2, cz);
        for (int k = -1; k <= 1; k += 2) S.box(cx + a.x * k * W2 * 0.7f, cz + a.z * k * W2 * 0.7f, 0.12f, 0.12f, yaw, y, y + lift + 0.2f, steel, 3, steel, 3);
        S.box(cx, cz, W2, 0.12f, yaw, y + lift, y + lift + 2 * H2, blk, 3, blk, 3);
        V3 fc = c + f * 0.14f; const int N = 20; float r0 = 1.45f, r1 = 1.85f;
        for (int k = 0; k < N; k++) { float a0 = k * 6.2831853f / N, a1 = (k + 1) * 6.2831853f / N;
            auto Q = [&](float r, float t) { return fc + a * (cosf(t) * r) + V3(0, sinf(t) * r, 0); };
            S.quad(Q(r0, a0), Q(r1, a0), Q(r1, a1), Q(r0, a1), red, 3); }
        S.quad(fc + a * 1.2f, fc + V3(0, 0.62f, 0), fc - a * 1.2f, fc - V3(0, 0.62f, 0), wht, 3);   // the eye
        { const int M = 10; for (int k = 0; k < M; k++) { float a0 = k * 6.2831853f / M, a1 = (k + 1) * 6.2831853f / M; V3 p = fc + f * 0.01f;
            S.tri(p, p + a * (cosf(a1) * 0.42f) + V3(0, sinf(a1) * 0.42f, 0), p + a * (cosf(a0) * 0.42f) + V3(0, sinf(a0) * 0.42f, 0), red, 3); } }
        S.box(cx - a.x * 0.0f, cz, W2, 0.14f, yaw, y + lift, y + lift + 0.35f, red, 3, red, 3);   // (the red strip along its foot)
        for (int k = -1; k <= 1; k += 2) S.box(cx + a.x * k * W2 * 0.5f + f.x * 0.5f, cz + a.z * k * W2 * 0.5f + f.z * 0.5f, 0.15f, 0.15f, yaw, y + lift + 2 * H2, y + lift + 2 * H2 + 0.15f, V3(1, 0.9f, 0.7f), 6, V3(1, 0.9f, 0.7f), 6);   // its lamps
        (void)br;
    }
    // 3.8.1 a windowed block (a town building's, or a styled one's on the same window grid: the art deco's): its walls,
    // its box for the collisions, on level ground in town its street walls opened into shops (shopFront), and its
    // façade modelled (facadeFace). (3.7.3-3.8.0 this was the plain blocks' own; the art deco's tiers use it too)
    void windowedBox(BOut& bo, float cx, float cz, float bx, float bz, float b0, float b1, V3 c, V3 roofC, float uScale, float ref, float uOff,
                 bool ct, float y0, float gy, float mn, float mx, const bool street[4]) const {
        // 3.7.3 a town building's ground block on level ground: its street walls opened into shops (shopFront)
        bo.shopFaces = 0;
        unsigned skip = 0; float vs = 1, uS[4] = {}, dU[4] = {}; V3 pc[4];
        const bool grid = SHOPS && uScale == 1 && !icy();   // (3.8.0 the window grid of its faces, worked out as MB::box does: for the shops and the façade)
        if (grid) {
            { float hg = b1 - ref; if (hg > 1) vs = std::max(1.0f, roundf(hg / 3.3f)) * 3.3f / hg; }
            float lx[4] = { -bx, bx, bx, -bx }, lz[4] = { -bz, -bz, bz, bz }; for (int i = 0; i < 4; i++) pc[i] = V3(cx + lx[i], 0, cz + lz[i]);
            float u = floorf(uOff / 3.4f) * 3.4f;
            for (int i = 0; i < 4; i++) { float L = len(pc[(i + 1) % 4] - pc[i]); uS[i] = u; dU[i] = std::max(1.0f, roundf(L / 3.4f)) * 3.4f; u += dU[i]; }
        }
        if (grid && ct && b0 == y0 && mx - mn < 0.35f && b1 > ref + 4.0f) {
            static const int FACE[4] = { 1, 3, 2, 0 };   // (street side f: the box's face)
            for (int f = 0; f < 4; f++) { int i = FACE[f]; float deep = 2 * (i == 0 || i == 2 ? bz : bx);
                if (street[f] && roundf(dU[i] / 3.4f) >= 3 && deep >= 5.0f && ref + 0.78f * 3.3f / vs - (gy + 0.9f) > 1.2f) skip |= 1u << i; }
        }
        // 3.8.2 the street faces' lower floors with real windows (windowFace): holes in the wall, a room behind each
        unsigned real = 0; const float FL = 3.3f / vs; const int kTop = std::min(REAL_FLOORS, (int)floorf((b1 - ref) / FL - 0.9f));
        if (grid && ct && kTop >= 1 && b1 - b0 > FL && b0 < ref + kTop * FL) { static const int FACE[4] = { 1, 3, 2, 0 };
            for (int f = 0; f < 4; f++) { int i = FACE[f]; if (street[f] && 2 * (i == 0 || i == 2 ? bz : bx) >= 4.0f && roundf(dU[i] / 3.4f) >= 1) real |= 1u << i; } }   // (the street faces: 4.5 every floor of them)
        bo.shopFaces = skip; const int wf = __builtin_popcount(skip) == 1 ? __builtin_ctz(skip) : -1;   // (3.8.5 a building with shops on one face only: you can walk into them, its collision boxes made by shopFront)
        bo.mb.box(cx, cz, bx, bz, 0, b0, b1, c, 2, roofC, 3, ref, uOff, uScale, skip | real); if (wf < 0) bo.box(cx, cz, bx, bz, 0, b0 > y0 + 0.5f ? b0 : y0, b1);   // (3.8.5 a step set back on top starts where it starts: it filled the shops under it)
        for (int i = 0; i < 4; i++) if (real >> i & 1) { Rng wr; wr.s = ((uint32_t)(int)(cx * 5 + 7000) * 2246822519u) ^ ((uint32_t)(int)(cz * 5 + 7000) * 3266489917u) ^ ((uint32_t)i * 668265263u) ^ ((uint32_t)def->seed * 374761393u); wr.f();
            float fl1 = ref + FL; windowFace(bo, pc[i], pc[(i + 1) % 4], V3(cx, 0, cz), uS[i], dU[i], vs, ref, (skip >> i & 1) ? fl1 : b0, b1, c, 2 * (i == 0 || i == 2 ? bz : bx), wr, std::max(1, (int)ceilf((b0 - ref) / FL - 0.01f)), kTop); }
        for (int i = 0; i < 4; i++) if (skip >> i & 1) { Rng sr; sr.s = ((uint32_t)(int)(cx * 7 + 9000) * 2654435761u) ^ ((uint32_t)(int)(cz * 7 + 9000) * 40503u) ^ ((uint32_t)i * 0x9e3779b9u) ^ ((uint32_t)def->seed * 2246822519u); sr.f();
            shopFront(bo, pc[i], pc[(i + 1) % 4], V3(cx, 0, cz), uS[i], dU[i], vs, ref, b0, (real >> i & 1) ? ref + FL : b1, gy, c, 2 * (i == 0 || i == 2 ? bz : bx), sr, 2, i == wf ? b1 : -1.0f); }   // (3.8.2 up to the first floor when windowFace builds the rest)
        if (grid) { V3 trim = (c * 0.35f + V3(0.62f, 0.6f, 0.56f)); static const int FACE[4] = { 1, 3, 2, 0 }; for (int i = 0; i < 4; i++) { bool st = false; for (int f = 0; f < 4; f++) if (FACE[f] == i && street[f]) st = true;
            if (!LITE || st) facadeFace(bo.fac, pc[i], pc[(i + 1) % 4], V3(cx, 0, cz), uS[i], dU[i], vs, ref, b0, LITE ? std::min(b1, ref + 4.9f * FL) : b1, trim); }   // (3.8.5 phones: the street faces' lowest four floors)
            bo.facX = cx; bo.facZ = cz; }
    }
    bool styledBuilding(int style, float x, float z, float hx, float hz, float ht, V3 col, bool ct, float uOff, BOut& bo, MB& S, Rng& br,
                        float y0, float gy, float ref, const bool street[4], bool nearSea, bool rich) const {
        // the street face: the first that looks onto a road (else +x)
        int sf = 0; for (int f = 0; f < 4; f++) if (street[f]) { sf = f; break; }
        const bool sAlongX = sf < 2; const float sgn = (sf == 0 || sf == 2) ? 1.f : -1.f;   // the street's normal: along x for faces 0, 1
        const V3 n = sAlongX ? V3(sgn, 0, 0) : V3(0, 0, sgn), along = V3(n.z, 0, -n.x); const float hn = sAlongX ? hx : hz, ha = sAlongX ? hz : hx;
        auto at = [&](float u, float v) { return V3(x, 0, z) + n * u + along * v; };   // (u toward the street, v along it)
        auto lbox = [&](MB& m, float u, float v, float bu, float bv, float b0, float b1, V3 wc, float wm, V3 rc, float rm, bool hit, float uS = 1) {   // a box in street terms
            V3 c = at(u, v); float bx = sAlongX ? bu : bv, bz = sAlongX ? bv : bu;
            if (b0 < gy + 0.2f && bu > 0.1f && bv > 0.1f) { float lo, hi; footRange(c.x, c.z, bx, bz, 0, lo, hi); b0 = std::min(b0, lo - 0.4f); }   // (3.6.10.52 a piece standing on the ground, as its steps, a container: down to the ground under it on a slope, not stood on air)
            m.box(c.x, c.z, bx, bz, 0, b0, b1, wc, wm, rc, rm, ref, uOff, uS); if (hit) bo.box(c.x, c.z, bx, bz, 0, y0, b1); };
        // 3.8.1 the main box with its street face opened into shops (shopFront, a plain wall round them), in town on level
        // ground (or a gentle slope: the docks' and the desert's lots lean, their floor
        // a step up at the low end) when the face is three bays wide or more and the box 5 m deep: else the box whole. True if it opened
        auto shopBox = [&](float b1, V3 wc, V3 rc, float wm) -> bool {   // (wm: 3.8.4 the wall's material: 3.3 adobe, 3.35 iron)
            static const int FACE[4] = { 1, 3, 2, 0 }; const int i = FACE[sf];
            const float lx[4] = { -hx, hx, hx, -hx }, lz[4] = { -hz, -hz, hz, hz }; V3 a(x + lx[i], 0, z + lz[i]), b(x + lx[(i + 1) % 4], 0, z + lz[(i + 1) % 4]);
            float L = len(b - a), du = std::max(1.0f, roundf(L / 3.4f)) * 3.4f, deep = 2 * (i == 0 || i == 2 ? hz : hx), vs = 1;
            { float hg = b1 - ref; if (hg > 1) vs = std::max(1.0f, roundf(hg / 3.3f)) * 3.3f / hg; }
            bool open = SHOPS && ct && !icy() && street[sf] && gy - ref < 0.45f && roundf(du / 3.4f) >= 3 && deep >= 5.0f && b1 > ref + 3.2f && ref + 0.78f * 3.3f / vs - (gy + 0.9f) > 1.2f;
            bo.mb.box(x, z, hx, hz, 0, y0, b1, wc, wm, rc, 3, ref, uOff, 1, open ? 1u << i : 0u); if (!open) bo.box(x, z, hx, hz, 0, y0, b1);   // (3.8.5 opened: you can walk in, shopFront makes its boxes)
            if (open) { Rng sr; sr.s = ((uint32_t)(int)(x * 7 + 9000) * 2654435761u) ^ ((uint32_t)(int)(z * 7 + 9000) * 40503u) ^ ((uint32_t)i * 0x9e3779b9u) ^ ((uint32_t)def->seed * 2246822519u); sr.f();
                shopFront(bo, a, b, V3(x, 0, z), 0, du, vs, ref, y0, b1, gy, wc, deep, sr, wm, b1); }
            return open; };
        if (style == ST_VICTORIAN) {
            static const V3 PASTEL[8] = { {0.74f,0.86f,0.78f},{0.84f,0.76f,0.88f},{0.95f,0.87f,0.58f},{0.94f,0.68f,0.60f},{0.62f,0.78f,0.92f},{0.92f,0.64f,0.72f},{0.78f,0.89f,0.66f},{0.97f,0.93f,0.84f} };
            const V3 trim(0.96f, 0.95f, 0.91f), slate(0.22f, 0.22f, 0.27f);
            int nh = ha > 7 ? 3 : 2; float w = ha / nh;
            for (int k = 0; k < nh; k++) {
                float v = -ha + w * (2 * k + 1), hw = w - 0.15f, eave = gy + 8.5f + br.f() * 4.5f; V3 pc = PASTEL[(int)(br.f() * 7.99f)], acc = br.f() < 0.5f ? trim : PASTEL[(int)(br.f() * 7.99f)] * 0.6f;
                const float HOME = 2.25f;   // 3.6.10.72 a house's windowed wall: the shader gives it no shopfront (its ground floor is a parlour, not a shop)
                static const V3 DOOR[6] = { {0.42f,0.08f,0.10f},{0.08f,0.22f,0.16f},{0.07f,0.12f,0.28f},{0.10f,0.10f,0.11f},{0.55f,0.35f,0.10f},{0.30f,0.12f,0.30f} };
                lbox(bo.mb, 0, v, hn, hw, y0, eave, pc, HOME, slate, 3, true);
                lbox(S, 0, v, hn + 0.18f, hw + 0.18f, eave - 0.35f, eave, trim, 3, trim, 3, false);   // the cornice
                V3 c = at(0, v); gable(S, c.x, c.z, sAlongX ? hn : hw, sAlongX ? hw : hn, eave, hw * 0.85f, !sAlongX, slate, pc, 0.35f); bo.roofJunk.insert(bo.roofJunk.end(), { c.x, c.z, hn + hw, eave + hw + 2 });   // (5.2.1 a pitched roof: no room on it)
                float bw = std::min(1.5f, hw * 0.4f);   // the bay window: out on to the pavement, a storey off the ground to under the eave
                lbox(bo.mb, hn + 0.5f, v + hw * 0.3f, 0.5f, bw, gy + 1.6f, eave - 1.4f, pc, HOME, trim, 3, false);   // (3.6.10.72 its house's own colour: the shader picks a wall's finish from it, and pc * 1.05 had given the bay another)
                lbox(S, hn + 0.55f, v + hw * 0.3f, 0.6f, bw + 0.12f, eave - 1.4f, eave - 1.1f, trim, 3, acc, 3, false);
                lbox(S, hn + 0.55f, v + hw * 0.3f, 0.6f, bw + 0.12f, gy + 1.3f, gy + 1.6f, trim, 3, trim, 3, false);
                if (rich) {   // 3.6.10.72 the front door: a painted door in a white surround with a fanlight over it, up stone steps (it was a pale slab the steps' colour, standing out like a headstone)
                    const V3 stone(0.58f, 0.56f, 0.53f), dc = DOOR[(int)(br.f() * 5.99f)]; const float dv = v - hw * 0.45f;
                    for (int st = 0; st < 3; st++) lbox(S, hn + 0.45f + st * 0.4f, dv, 0.2f, 0.75f, gy - 0.5f, gy + 1.0f - st * 0.35f, stone, 3, stone * 1.08f, 3, false);
                    lbox(S, hn + 0.06f, dv - 0.66f, 0.08f, 0.1f, gy + 1.0f, gy + 3.85f, trim, 3, trim, 3, false);   // (the surround: two jambs and a head)
                    lbox(S, hn + 0.06f, dv + 0.66f, 0.08f, 0.1f, gy + 1.0f, gy + 3.85f, trim, 3, trim, 3, false);
                    lbox(S, hn + 0.06f, dv, 0.1f, 0.78f, gy + 3.75f, gy + 4.05f, trim, 3, trim, 3, false);
                    lbox(S, hn + 0.03f, dv, 0.04f, 0.56f, gy + 3.25f, gy + 3.75f, V3(0.16f, 0.2f, 0.24f), 3, trim, 3, false);   // (the fanlight's glass)
                    lbox(S, hn + 0.03f, dv, 0.04f, 0.56f, gy + 1.0f, gy + 3.2f, dc, 3, dc, 3, false);   // (the door, painted)
                }
            }
            return true;
        }
        if (style == ST_DECO) {
            static const V3 STONE[5] = { {0.86f,0.80f,0.66f},{0.78f,0.66f,0.50f},{0.24f,0.36f,0.38f},{0.22f,0.22f,0.26f},{0.50f,0.20f,0.24f} };
            static const V3 NEON[4] = { {1.0f,0.15f,0.6f},{0.1f,0.9f,1.0f},{1.0f,0.7f,0.1f},{0.6f,0.3f,1.0f} };
            V3 sc = STONE[(int)(br.f() * 4.99f)] * br.r(0.92f, 1.06f), fin = sc * 1.18f + V3(0.04f, 0.04f, 0.04f), neon = NEON[(int)(br.f() * 3.99f)], gold(0.85f, 0.66f, 0.25f);
            float top = gy + ht, tiers[4] = { y0, gy + ht * (ht > 20 ? 0.55f : 1.0f), gy + ht * 0.82f, top }; float shrink[3] = { 1.0f, 0.78f, 0.56f };
            int nt = ht > 20 ? 3 : 1;
            for (int t = 0; t < nt; t++) {
                float b0 = t == 0 ? y0 : tiers[t], b1 = t == nt - 1 ? top : tiers[t + 1], bx = hx * shrink[t], bz = hz * shrink[t];
                windowedBox(bo, x, z, bx, bz, b0, b1, sc, sc * 0.5f, 1, ref, uOff, ct, y0, gy, y0 + 1.5f, gy, street);   // (3.8.0 its shops and its façade, as a plain block's)
                if (rich && t < 2) for (int f = 0; f < 4; f++) {   // fins up the faces (not on the 360, nor the top step: most of the triangles)
                    bool fx = f < 2; float s2 = (f == 0 || f == 2) ? 1.f : -1.f, span = fx ? bz : bx, out = fx ? bx : bz; int nf = std::max(2, (int)(span / 3.6f));
                    for (int k = 0; k < nf; k++) { float o = -span + (2 * span) * (k + 0.5f) / nf; float px = fx ? x + s2 * (out + 0.15f) : x + o, pz = fx ? z + o : z + s2 * (out + 0.15f);
                        S.box(px, pz, fx ? 0.15f : 0.22f, fx ? 0.22f : 0.15f, 0, t == 0 && ct ? ref + 3.4f : b0 + 1.0f, b1 + 0.6f, fin, 3, fin, 3); } }   // (3.8.0 in town from over the shops: they cut across their windows)
                S.box(x, z, bx + 0.28f, bz + 0.28f, 0, b1 - 0.14f, b1 + 0.06f, neon, 6, neon, 6);   // neon round the top of the step
                bo.light(x + bx + 0.9f, b1 - 0.04f, z, neon); bo.light(x - bx - 0.9f, b1 - 0.04f, z, neon); bo.light(x, b1 - 0.04f, z + bz + 0.9f, neon); bo.light(x, b1 - 0.04f, z - bz - 0.9f, neon);   // (3.7 as lights: the middle of each side, just off it)
                S.box(x, z, bx + 0.2f, bz + 0.2f, 0, b1 + 0.06f, b1 + 0.7f, sc * 0.8f, 3, sc * 0.6f, 3);   // and its parapet
            }
            float cs = std::min(hx, hz) * shrink[nt - 1];
            for (int k = 0; k < 3; k++) { float s2 = cs * (0.55f - 0.15f * k), b0 = top + 0.7f + k * 1.4f; S.box(x, z, s2, s2, 0, b0, b0 + 1.4f, k == 2 ? gold : sc * 1.08f, 3, gold, 3); }   // the stepped crown
            if (ht > 30) S.box(x, z, 0.18f, 0.18f, 0.785f, top + 4.9f, top + 4.9f + ht * 0.16f, gold, 3, gold, 3);   // and its spire
            if (street[sf]) {   // a neon blade sign over the pavement
                V3 c = at(hn + 0.9f, ha * 0.5f), d(0.06f, 0.06f, 0.07f); float sx = sAlongX ? 0.9f : 0.16f, sz = sAlongX ? 0.16f : 0.9f;
                S.box(c.x, c.z, sx, sz, 0, gy + 4.0f, gy + 11.0f, d, 3, d, 3);
                S.box(c.x, c.z, sx * 0.8f + (sAlongX ? 0 : 0.04f), sz * 0.8f + (sAlongX ? 0.04f : 0), 0, gy + 4.3f, gy + 10.7f, neon * 0.9f, 6, neon * 0.9f, 6);
                { V3 l1 = at(hn + 0.9f, ha * 0.5f - 0.8f), l2 = at(hn + 0.9f, ha * 0.5f + 0.8f); bo.light(l1.x, gy + 7.5f, l1.z, neon * 1.6f); bo.light(l2.x, gy + 7.5f, l2.z, neon * 1.6f); }   // (3.7 lights each side of the blade)
            }
            return true;
        }
        if (style == ST_DOCKS) {
            static const V3 IND[5] = { {0.55f,0.26f,0.16f},{0.22f,0.42f,0.45f},{0.52f,0.54f,0.56f},{0.18f,0.24f,0.36f},{0.62f,0.52f,0.30f} };
            static const V3 BOXC[6] = { {0.75f,0.16f,0.12f},{0.15f,0.30f,0.65f},{0.18f,0.50f,0.25f},{0.90f,0.50f,0.10f},{0.85f,0.85f,0.82f},{0.45f,0.47f,0.50f} };
            float r = br.f();
            if (r < 0.3f) {   // a container yard: stacks two and three high
                int cols = std::max(1, (int)(2 * hn / 2.7f)), rows = std::max(1, (int)(2 * ha / 6.4f));
                for (int i = 0; i < cols; i++) for (int j = 0; j < rows; j++) { int hgt = 1 + (int)(br.f() * 2.99f); float u = -hn + 2 * hn * (i + 0.5f) / cols, v = -ha + 2 * ha * (j + 0.5f) / rows;
                    for (int l = 0; l < hgt; l++) { V3 cc = BOXC[(int)(br.f() * 5.99f)]; lbox(bo.mb, u, v, 1.2f, 3.0f, gy - 0.3f + l * 2.6f, gy + 2.3f + l * 2.6f, cc, 3, cc * 0.8f, 3, false);
                        lbox(S, u + 1.21f, v, 0.02f, 2.9f, gy + 0.1f + l * 2.6f, gy + 2.2f + l * 2.6f, cc * 0.6f, 3, cc * 0.6f, 3, false); }   // (the doors' dark seam)
                    V3 c = at(u, v); bo.box(c.x, c.z, sAlongX ? 1.2f : 3.0f, sAlongX ? 3.0f : 1.2f, 0, y0, gy + 2.3f + (hgt - 1) * 2.6f); }   // (the stack's collision box)
                if (nearSea && br.f() < 0.4f) {   // a gantry crane over the yard
                    V3 yel(0.95f, 0.72f, 0.08f), dark(0.15f, 0.15f, 0.16f); float H = gy + 18 + br.f() * 6;
                    for (int k = 0; k < 4; k++) { float u = (k & 1 ? 1 : -1) * (hn - 0.6f), v = (k & 2 ? 1 : -1) * (ha * 0.5f); lbox(bo.mb, u, v, 0.45f, 0.45f, y0, H, yel, 3, yel, 3, true); }
                    for (int k = -1; k <= 1; k += 2) lbox(bo.mb, 0, k * ha * 0.5f, hn + 9.0f, 0.5f, H, H + 1.2f, yel, 3, yel, 3, false);
                    lbox(S, 0, 0, hn + 9.0f, ha * 0.5f + 0.5f, H + 1.2f, H + 1.5f, yel * 0.85f, 3, yel * 0.85f, 3, false);
                    lbox(S, hn * 0.4f, 0, 1.6f, 1.6f, H - 2.6f, H, dark, 3, dark, 3, false);   // its cab
                }
                return true;
            }
            // a warehouse: walls in one colour, roller doors to the street, a sawtooth or a curved roof
            V3 wc = IND[(int)(br.f() * 4.99f)] * br.r(0.9f, 1.08f), roofC(0.40f, 0.41f, 0.43f), door(0.32f, 0.33f, 0.35f), glass(0.12f, 0.18f, 0.26f);
            float eave = gy + std::min(ht, 6.5f + br.f() * 3.5f);
            const bool shop = br.f() < 0.5f && shopBox(eave, wc, roofC, 3.35f);   // (3.8.1 half of them on a street in town: a harbour shop row, a chandler's, a fish market)
            if (!shop) lbox(bo.mb, 0, 0, hn, ha, y0, eave, wc, 3.35f, roofC, 3, true);   // (3.8.4 corrugated iron)
            for (int k = shop ? 1 : 0; k < 4; k++) lbox(S, 0, 0, hn + 0.06f, ha + 0.06f, gy + 1.2f + k * (eave - gy) * 0.22f, gy + 1.32f + k * (eave - gy) * 0.22f, wc * 0.72f, 3, wc * 0.72f, 3, false);   // (the cladding's rails)
            int nd = std::max(1, (int)(ha / 4.5f));
            for (int k = 0; k < nd && !shop; k++) { float v = -ha + 2 * ha * (k + 0.5f) / nd; lbox(S, hn + 0.05f, v, 0.06f, 1.9f, gy - 0.2f, gy + 4.2f, door, 3, door, 3, false);
                lbox(S, hn + 0.12f, v, 0.1f, 2.05f, gy + 4.2f, gy + 4.5f, wc * 0.6f, 3, wc * 0.6f, 3, false); }
            if (br.f() < 0.55f) {   // the sawtooth: teeth along the street, their glass facing it
                int nt = std::max(2, (int)(ha / 3.0f)); float tw = ha / nt;
                for (int k = 0; k < nt; k++) { float v0 = -ha + 2 * tw * k, v1 = v0 + 2 * tw; float yA = eave, yB = eave + 2.4f;
                    V3 a = at(-hn, v0), b = at(hn, v0), c = at(hn, v1), d = at(-hn, v1);
                    V3 a2 = a + V3(0, yA, 0), b2 = b + V3(0, yA, 0), c2 = c + V3(0, yB, 0), d2 = d + V3(0, yB, 0), c3 = c + V3(0, yA, 0), d3 = d + V3(0, yA, 0);
                    S.quad(a2, b2, c2, d2, roofC, 3);
                    S.quad(d3, c3, c2, d2, glass, 3);
                    S.tri(b2, c3, c2, wc * 0.85f, 3); S.tri(a2, d3, d2, wc * 0.85f, 3); }
            } else {   // a curved roof, a half cylinder along the depth
                const int SG = rich ? 10 : 6; float R = ha;
                for (int k = 0; k < SG; k++) { float t0 = 3.14159265f * k / SG, t1 = 3.14159265f * (k + 1) / SG;
                    float v0 = -cosf(t0) * R, v1 = -cosf(t1) * R, y0r = eave + sinf(t0) * R * 0.45f, y1r = eave + sinf(t1) * R * 0.45f;
                    V3 a = at(-hn - 0.2f, v0) + V3(0, y0r, 0), b = at(hn + 0.2f, v0) + V3(0, y0r, 0), c = at(hn + 0.2f, v1) + V3(0, y1r, 0), d = at(-hn - 0.2f, v1) + V3(0, y1r, 0);
                    S.quad(a, b, c, d, roofC, 3);   // (4.2 once: drawn two-sided, a second copy facing the other way sat in the same place and the two fought, flickering)
                    for (int e = -1; e <= 1; e += 2) { V3 base = at(e * hn, 0) + V3(0, eave, 0), p0 = at(e * hn, v0) + V3(0, y0r, 0), p1 = at(e * hn, v1) + V3(0, y1r, 0); S.tri(base, p0, p1, wc * 0.9f, 3); } }
            }
            return true;
        }
        if (style == ST_COLD) {
            const V3 snow(0.9f, 0.92f, 0.96f);
            if (br.f() < 0.6f) {   // a log cabin: dark log bands, a snowy roof, a stone chimney, warm windows
                V3 logC = V3(0.46f, 0.31f, 0.19f) * br.r(0.85f, 1.1f); float eave = gy + 3.6f + br.f() * 1.8f, cw = std::min(ha, 5.5f), cn = std::min(hn, 4.5f);
                lbox(bo.mb, 0, 0, cn, cw, y0, eave, logC, 3, logC, 3, true);
                for (float yy = gy + 0.4f; yy < eave - 0.2f; yy += 0.55f) lbox(S, 0, 0, cn + 0.07f, cw + 0.07f, yy, yy + 0.1f, logC * 0.55f, 3, logC * 0.55f, 3, false);
                V3 c = at(0, 0); gable(S, c.x, c.z, sAlongX ? cn : cw, sAlongX ? cw : cn, eave, std::min(cn, cw) * 0.8f, !sAlongX, snow, logC, 0.5f); bo.roofJunk.insert(bo.roofJunk.end(), { c.x, c.z, cn + cw, eave + cn + 2 });   // (5.2.1 a pitched roof: no room on it)
                lbox(S, -cn * 0.5f, cw * 0.55f, 0.55f, 0.55f, eave - 1, eave + std::min(cn, cw) * 0.8f + 0.9f, V3(0.42f, 0.42f, 0.44f), 3, V3(0.25f, 0.25f, 0.26f), 3, false);
                for (int k = -1; k <= 1; k += 2) lbox(S, cn + 0.06f, k * cw * 0.5f, 0.05f, 0.6f, gy + 1.0f, gy + 2.0f, V3(1.0f, 0.62f, 0.25f) * 0.7f, 6, V3(1.0f, 0.62f, 0.25f), 6, false);
                lbox(S, cn + 0.06f, 0, 0.05f, 0.55f, gy - 0.1f, gy + 2.2f, logC * 0.45f, 3, logC * 0.45f, 3, false);
                return true;
            }
            // a research hut: a half cylinder, orange and white, a mast and a dish
            V3 orange(0.95f, 0.42f, 0.10f), grey(0.55f, 0.56f, 0.58f); float R = std::min(hn, 4.5f), L = std::min(ha, 7.0f); const int SG = rich ? 10 : 6;
            for (int k = 0; k < SG; k++) { float t0 = 3.14159265f * k / SG, t1 = 3.14159265f * (k + 1) / SG; V3 cc = (k & 1) ? snow : orange;
                V3 a = at(-cosf(t0) * R, -L) + V3(0, gy - 0.3f + sinf(t0) * R, 0), b = at(-cosf(t0) * R, L) + V3(0, gy - 0.3f + sinf(t0) * R, 0), c = at(-cosf(t1) * R, L) + V3(0, gy - 0.3f + sinf(t1) * R, 0), d = at(-cosf(t1) * R, -L) + V3(0, gy - 0.3f + sinf(t1) * R, 0);
                S.quad(a, b, c, d, cc, 3);
                for (int e = -1; e <= 1; e += 2) { V3 base = at(0, e * L) + V3(0, gy - 0.3f, 0), p0 = at(-cosf(t0) * R, e * L) + V3(0, gy - 0.3f + sinf(t0) * R, 0), p1 = at(-cosf(t1) * R, e * L) + V3(0, gy - 0.3f + sinf(t1) * R, 0);
                    S.tri(base, p0, p1, grey, 3); } }
            { V3 c = at(0, 0); bo.box(c.x, c.z, sAlongX ? R : L, sAlongX ? L : R, 0, y0, gy - 0.3f + R * 0.85f); }
            lbox(S, 0, 0, R + 0.15f, L + 0.15f, y0, gy - 0.25f, grey * 0.7f, 3, grey * 0.8f, 3, false);   // (3.6.10.52 its footing, down to the ground on a slope)
            lbox(S, R * 0.3f, -L * 0.6f, 0.1f, 0.1f, gy + R - 0.5f, gy + R + 7.0f, grey, 3, grey, 3, false);   // the mast
            lbox(S, R * 0.3f, -L * 0.6f, 0.9f, 0.9f, gy + R + 3.0f, gy + R + 3.15f, grey * 1.2f, 3, grey * 1.2f, 3, false);   // and a dish on it
            return true;
        }
        if (style == ST_ADOBE) {   // a pueblo: smooth earth walls, a smaller storey stepped back on top, beams poking out under the roofs, small dark windows
            static const V3 EARTH[3] = { {0.80f,0.62f,0.44f},{0.74f,0.55f,0.40f},{0.86f,0.70f,0.52f} };
            V3 ec = EARTH[(int)(br.f() * 2.99f)] * br.r(0.92f, 1.05f), wood(0.30f, 0.20f, 0.12f), hole(0.06f, 0.05f, 0.04f), door(0.18f, 0.36f, 0.40f);
            float e1 = gy + 3.4f + br.f() * 1.2f; const bool shop = shopBox(e1, ec, ec * 0.9f, 3.3f);   // (3.8.1 a market row on a street in town)
            if (!shop) lbox(bo.mb, 0, 0, hn, ha, y0, e1, ec, 3.3f, ec * 0.9f, 3, true);   // (3.8.4 earth render)
            lbox(S, 0, 0, hn + 0.05f, ha + 0.05f, e1, e1 + 0.6f, ec * 0.95f, 3, ec * 0.85f, 3, false);   // the parapet
            float e2 = e1 + 3.0f; bool two = br.f() < 0.65f;
            if (two) { lbox(bo.mb, -hn * 0.35f, ha * 0.2f, hn * 0.55f, ha * 0.6f, e1 - 0.2f, e2, ec * 1.03f, 3.3f, ec * 0.9f, 3, true); lbox(S, -hn * 0.35f, ha * 0.2f, hn * 0.55f + 0.05f, ha * 0.6f + 0.05f, e2, e2 + 0.5f, ec, 3, ec * 0.85f, 3, false); }
            int nb = std::max(3, (int)(ha / 1.4f));
            for (int k = 0; k < nb; k++) { float v = -ha + 2 * ha * (k + 0.5f) / nb; lbox(S, hn + 0.35f, v, 0.4f, 0.11f, e1 - 0.55f, e1 - 0.33f, wood, 3, wood, 3, false); }
            for (int k = -1; k <= 1 && !shop; k += 2) lbox(S, hn + 0.03f, k * ha * 0.55f, 0.04f, 0.45f, gy + 1.1f, gy + 2.0f, hole, 3, hole, 3, false);
            if (!shop) lbox(S, hn + 0.03f, 0, 0.04f, 0.6f, gy - 0.1f, gy + 2.2f, door, 3, door, 3, false);
            if (two) lbox(S, -hn * 0.35f + hn * 0.55f + 0.03f, ha * 0.2f, 0.04f, 0.4f, e1 + 0.9f, e1 + 1.7f, hole, 3, hole, 3, false);
            return true;
        }
        (void)col; (void)ct;
        return false;
    }
    // ---- 3.6.10.49 what lies about between the roads: rocks, plants and wreckage, by the land. Its own random numbers
    // (nothing else moves); built after the trees, kept off the roads, the buildings and the parking spot
    static void rockInto(MB& m, V3 c, V3 sc, Rng& r, V3 col, bool snowTop) {   // an icosahedron, its corners pushed about, flat faces
        static const float T = 1.618034f; static const V3 P[12] = { {-1,T,0},{1,T,0},{-1,-T,0},{1,-T,0},{0,-1,T},{0,1,T},{0,-1,-T},{0,1,-T},{T,0,-1},{T,0,1},{-T,0,-1},{-T,0,1} };
        static const int F[20][3] = { {0,11,5},{0,5,1},{0,1,7},{0,7,10},{0,10,11},{1,5,9},{5,11,4},{11,10,2},{10,7,6},{7,1,8},{3,9,4},{3,4,2},{3,2,6},{3,6,8},{3,8,9},{4,9,5},{2,4,11},{6,2,10},{8,6,7},{9,8,1} };
        V3 q[12]; float yaw = r.r(0, 6.283f), cy = cosf(yaw), sy = sinf(yaw);
        for (int k = 0; k < 12; k++) { V3 p = P[k] * (0.53f * r.r(0.75f, 1.2f)); p = V3(p.x * sc.x, p.y * sc.y, p.z * sc.z); q[k] = c + V3(p.x * cy - p.z * sy, p.y, p.x * sy + p.z * cy); }
        for (int f = 0; f < 20; f++) { V3 a = q[F[f][0]], b = q[F[f][1]], d = q[F[f][2]]; V3 nn = ::cross(b - a, d - a); float up = nn.y / (len(nn) + 1e-6f);
            V3 cc = snowTop && up > 0.55f ? V3(0.9f, 0.92f, 0.96f) : col * r.r(0.82f, 1.12f); m.tri(a, b, d, cc, 3); }
    }
    static inline bool noScatter = false;   // (--noscatter, tests)
    static inline std::atomic<int> scattered[3] = {};   // (tests: rock clusters, plants, wrecks placed, the last build)
    void scatter() {
        scattered[0] = scattered[1] = scattered[2] = 0;
        Rng pr; pr.s = def->seed * 7919u + 13u;
        const float few = 1.0f;
#ifdef FCF_XENOS_CULL
        MB& dst = smallMb;
#else
        MB& dst = mb;
#endif
        V3 pk; float pky; const bool park = parkSpot(pk, pky);
        auto clear = [&](float x, float z, float pad) {
            if (park && (x - pk.x) * (x - pk.x) + (z - pk.z) * (z - pk.z) < 16 * 16) return false;
            for (const V3& k : keys) if ((x - k.x) * (x - k.x) + (z - k.z) * (z - k.z) < (18 + pad) * (18 + pad)) return false;   // (clear of the keys and the ways to them)
            for (const Recipe& r : recipes) { if ((x - r.x) * (x - r.x) + (z - r.z) * (z - r.z) < (10 + pad) * (10 + pad)) return false; for (const V3& w : r.wps) if ((x - w.x) * (x - w.x) + (z - w.z) * (z - w.z) < (9 + pad) * (9 + pad)) return false; }
            for (const Ramp& rp : ramps) if ((x - rp.x) * (x - rp.x) + (z - rp.z) * (z - rp.z) < (rp.len + rp.hw + 8 + pad) * (rp.len + rp.hw + 8 + pad)) return false;
            for (size_t q = 0; q + 4 < def->jumps.size() && n > 0; q += 5) {   // (3.6.10.52 a custom track's jumps aren't built yet: clear of each, its run-up and landing too; a rock stood at one's foot)
                const TS& s = ts[((int)(def->jumps[q] * n) % n + n) % n]; float lat = def->jumps[q + 1], mx = s.x + s.tz * lat, mz = s.z - s.tx * lat, R = def->jumps[q + 2] * 0.5f + 45 + pad;
                if ((x - mx) * (x - mx) + (z - mz) * (z - mz) < R * R) return false; }
            if (excluded(x, z, pad + 2)) return false;
            for (int bi : cell(x, z)) { const Box& b = boxes[bi]; float dx = x - b.cx, dz = z - b.cz; if (fabsf(dx * b.ca - dz * b.sa) < b.hx + pad && fabsf(dx * b.sa + dz * b.ca) < b.hz + pad) return false; }
            return true; };
        auto town = [&](float x, float z, float r) {   // (any of it on the town's ground, or near: a backstreet is a way through)
            for (int k = 0; k < 9; k++) { float px = x + (k % 3 - 1) * (r + 4), pz = z + (k / 3 - 1) * (r + 4); if (city(px, pz) || cityGround(px, pz)) return true; }
            return false; };
        auto tag = [&](float x, float z) { (void)x; (void)z;
#ifdef FCF_XENOS_CULL
            setCellTag(dst, x, z);
#endif
        };
        const bool dry = desert(), ice = icy(), grassy = !dry && !ice;
        // where to try: mostly beside the track (10 to 70 m off it, where they're seen), the rest anywhere
        auto spot = [&](float& x, float& z, float lo, float hi, float anywhere) {
            if (ts.empty() || pr.f() < anywhere) { x = pr.r(-700, 700); z = pr.r(-700, 700); pr.f(); return; }
            const TS& t = ts[(size_t)(pr.f() * 0.9999f * ts.size())]; float off = pr.r(lo, hi) * (pr.f() < 0.5f ? -1.f : 1.f);
            x = t.x + t.tz * off; z = t.z - t.tx * off; };
        const V3 stone = dry ? V3(0.62f, 0.38f, 0.24f) : ice ? V3(0.50f, 0.55f, 0.62f) : V3(0.50f, 0.49f, 0.47f);
        // rocks: clusters of one to four, now and then a big outcrop you can hit
        int nRock = (int)(1400 * few); std::vector<V3> rockAt;   // (3.9.8 each cluster's first rock's middle and size, for tests)
        for (int k = 0; k < nRock; k++) {
            float x, z; spot(x, z, 12, 70, 0.25f); bool big = pr.f() < 0.12f; int n = 1 + (int)(pr.f() * 3.99f); float base = big ? pr.r(2.4f, 4.2f) : pr.r(0.5f, 1.4f);
            Rng rr = pr; pr.f(); pr.f(); pr.f();   // (each cluster's own numbers; three steps on)
            float h0 = H(x, z); if (h0 < 0.4f || RD(x, z) < ROADW + 3 + base || town(x, z, big ? base : 0) || !clear(x, z, base + 1)) continue;   // (not in town: one stood in a backstreet)
            if (!inWin(x, z, 20)) continue;
            tag(x, z); scattered[0]++;
            for (int j = 0; j < n; j++) { float s = j == 0 ? base : base * rr.r(0.35f, 0.7f), a = rr.r(0, 6.283f), d = j == 0 ? 0 : base * rr.r(0.8f, 1.6f);
                float px = x + cosf(a) * d, pz = z + sinf(a) * d, g = ground(px, pz, h0 + 10);
                if (j == 0) rockAt.push_back(V3(px, s, pz)); size_t i0 = dst.idx.size(); rockInto(dst, V3(px, g + s * 0.18f, pz), V3(s, s * rr.r(0.55f, 0.85f), s * rr.r(0.8f, 1.2f)), rr, stone, ice);
                for (size_t q = i0; q + 2 < dst.idx.size(); q += 3) { const Vtx &a = dst.v[dst.idx[q]], &b = dst.v[dst.idx[q + 1]], &c = dst.v[dst.idx[q + 2]]; addColTri(V3(a.px, a.py, a.pz), V3(b.px, b.py, b.pz), V3(c.px, c.py, c.pz)); } }   // (3.9.8 solid: stood on, climbed, bumped into)
            if (big) addBox(x, z, base * 0.6f, base * 0.6f, 0, h0 - 1, h0 + base * 0.45f);
        }
        for (float& q : ctRock) q = 0;   // 3.9.8 (tests) a lone rock between 0.9 and 1.25 m tall, on level ground, nothing else within 6 m
        for (const V3& r : rockAt) { float g = H(r.x, r.z), top = ctFloor(r.x, r.z, 1e9f); if (top - g < 0.9f || top - g > 1.25f) continue;
            if (fabsf(H(r.x + 3, r.z) - g) > 0.3f || fabsf(H(r.x - 3, r.z) - g) > 0.3f || fabsf(H(r.x, r.z + 3) - g) > 0.3f || fabsf(H(r.x, r.z - 3) - g) > 0.3f) continue;
            bool alone = true; for (const V3& o : rockAt) if (&o != &r && (o.x - r.x) * (o.x - r.x) + (o.z - r.z) * (o.z - r.z) < 36) alone = false;
            if (!alone || !clear(r.x, r.z, 4)) continue; ctRock[0] = r.x; ctRock[1] = r.z; ctRock[2] = top; ctRock[3] = g; break; }
        // plants: bushes on the grass, dry shrubs in the desert and on the ice, reeds at the water's edge
        int nPlant = (int)(1800 * few);
        for (int k = 0; k < nPlant; k++) {
            float x, z; spot(x, z, 10, 60, 0.25f); float s = pr.r(0.7f, 1.6f); Rng rr = pr; pr.f(); pr.f();
            float h0 = H(x, z); bool shore = h0 > 0.1f && h0 < 1.3f && HW(x, z) > 0.1f;
            if (h0 < 0.1f || RD(x, z) < ROADW + 2.5f || city(x, z) || !clear(x, z, 1.5f)) continue;
            if (!inWin(x, z, 20)) continue;
            float g = ground(x, z, h0 + 10); tag(x, z); scattered[1]++;
            if (shore && !ice) {   // reeds: thin blades in a clump
                V3 rc(0.36f, 0.46f, 0.22f); for (int j = 0; j < 9; j++) { float a = rr.r(0, 6.283f), d = rr.r(0, 0.8f), hgt = rr.r(1.0f, 1.9f) * s, lean = rr.r(-0.25f, 0.25f);
                    V3 b = V3(x + cosf(a) * d, g - 0.1f, z + sinf(a) * d), side(cosf(a + 1.57f) * 0.05f, 0, sinf(a + 1.57f) * 0.05f), tip = b + V3(lean, hgt, lean);
                    dst.tri(b - side, b + side, tip, rc * rr.r(0.8f, 1.15f), 3); dst.tri(b + side, b - side, tip, rc * rr.r(0.8f, 1.15f), 3); }
            } else if (grassy) {   // a bush: two or three soft green lumps
                V3 gc = V3(0.20f, 0.40f, 0.16f) * rr.r(0.8f, 1.2f); int n = 2 + (int)(rr.f() * 1.99f);
                for (int j = 0; j < n; j++) { float a = rr.r(0, 6.283f), d = j ? s * 0.5f : 0, sz = s * rr.r(0.6f, 1.0f);
                    rockInto(dst, V3(x + cosf(a) * d, g + sz * 0.3f, z + sinf(a) * d), V3(sz, sz * 0.75f, sz), rr, gc, false); }
            } else {   // a dry shrub: bare twigs
                V3 tw = dry ? V3(0.42f, 0.32f, 0.22f) : V3(0.28f, 0.24f, 0.22f);
                for (int j = 0; j < 7; j++) { float a = rr.r(0, 6.283f), up = rr.r(0.5f, 1.1f) * s, out = rr.r(0.3f, 0.8f) * s; V3 b(x, g - 0.05f, z), tip = b + V3(cosf(a) * out, up, sinf(a) * out), side(cosf(a + 1.57f) * 0.04f, 0, sinf(a + 1.57f) * 0.04f);
                    dst.tri(b - side, b + side, tip, tw, 3); dst.tri(b + side, b - side, tip, tw, 3); }
            }
        }
        // wreckage: burnt-out cars by the roads, Warden drones brought down, each in a scorched patch
        int nWreck = (int)(70 * few);
        for (int k = 0; k < nWreck; k++) {
            float x, z; spot(x, z, 11, 40, 0.0f); float yaw = pr.r(0, 6.283f); bool drone = pr.f() < 0.4f; Rng rr = pr; pr.f(); pr.f();
            float d = RD(x, z); if (H(x, z) < 1.0f || d < ROADW + 3 || d > ROADW + (drone ? 60 : 16) || town(x, z, drone ? 2.2f : 2.2f) || !clear(x, z, 3)) continue;   // (never in town: a backstreet is a way through)
            if (!inWin(x, z, 20)) continue;
            float g = ground(x, z, H(x, z) + 10); tag(x, z); scattered[2]++; V3 burnt(0.07f, 0.065f, 0.06f), rust(0.36f, 0.18f, 0.09f);
            { const int N = 10; float R = drone ? 4.5f : 3.4f; for (int j = 0; j < N; j++) { float a0 = j * 6.2831853f / N, a1 = (j + 1) * 6.2831853f / N, r0 = R * rr.r(0.7f, 1.0f);   // the scorch
                dst.tri(V3(x, g + 0.04f, z), V3(x + cosf(a1) * r0, g + 0.04f, z + sinf(a1) * r0), V3(x + cosf(a0) * r0, g + 0.04f, z + sinf(a0) * r0), V3(0.05f, 0.045f, 0.04f), 3); } }
            if (!drone) {   // a car's shell: body and cabin, burnt black and rust, wheels gone, on its belly
                dst.box(x, z, 0.95f, 2.1f, yaw, g - 0.1f, g + 0.75f, rr.f() < 0.5f ? burnt : rust, 3, burnt, 3);
                float cx = x + sinf(yaw) * -0.3f, cz = z + cosf(yaw) * -0.3f; dst.box(cx, cz, 0.8f, 1.05f, yaw, g + 0.75f, g + 1.35f, burnt, 3, rust * 0.7f, 3);
                addBox(x, z, 0.95f, 2.1f, yaw, g - 1, g + 1.3f);
            } else {   // a Warden drone, nose down in the ground: its disc, a broken arm, its red eye gone dim
                V3 hull(0.16f, 0.16f, 0.18f), red(0.7f, 0.05f, 0.04f); const int N = 12; float R = 2.2f, tilt = 0.45f; V3 f(sinf(yaw), 0, cosf(yaw)), up(0, 1, 0);
                V3 ax(cosf(yaw), 0, -sinf(yaw)), nrm = up * cosf(tilt) + f * sinf(tilt), fw = f * cosf(tilt) - up * sinf(tilt), c(x, g + 0.5f, z);
                for (int j = 0; j < N; j++) { float a0 = j * 6.2831853f / N, a1 = (j + 1) * 6.2831853f / N; V3 p0 = c + (ax * cosf(a0) + fw * sinf(a0)) * R, p1 = c + (ax * cosf(a1) + fw * sinf(a1)) * R;
                    V3 t = c + nrm * 0.45f, b = c - nrm * 0.3f; dst.tri(t, p1, p0, j % 3 == 0 ? red : hull, 3); dst.tri(b, p0, p1, hull * 0.7f, 3); }
                V3 arm = c + ax * 1.6f; dst.box(arm.x + 1.6f * ax.x, arm.z + 1.6f * ax.z, 0.12f, 1.5f, yaw + 0.6f, g - 0.05f, g + 0.2f, hull, 3, hull, 3);
                V3 eye = c + nrm * 0.48f; dst.box(eye.x, eye.z, 0.3f, 0.3f, yaw, eye.y - 0.1f, eye.y + 0.12f, V3(0.5f, 0.03f, 0.02f), 6, V3(0.5f, 0.03f, 0.02f), 6);
                addBox(x, z, 2.0f, 2.0f, yaw, g - 1, g + 1.2f);
            }
        }
#ifdef FCF_XENOS_CULL
        dst.cellTag = -1;
#endif
        propsMade = true;
    }
    // 3.6.10.70 front >= 0: the face that looks onto the road (0 +x, 1 -x, 2 +z, 3 -z), not worked out from the road;
    // ang: the building is turned by this much round its centre once built (MB::box's sense), so it lines up with the road
    void cityBuilding(float x, float z, float hx, float hz, float ht, V3 col, bool ct, float uOff, BOut& bo, int front = -1, float ang = 0) const {
        cityBuilding0(x, z, hx, hz, ht, col, ct, uOff, bo, front, ang);
        if (ang != 0) turnOut(bo, x, z, ang);
    }
    // 7.0.3 what it is made of, as it looks (the wall shader's own rule for a plain block: a warm colour is brick or cut stone)
    int madeOf(const BOut& bo, const Lot& l) const {
        if (desert() || bo.style == ST_ADOBE) return MK_EARTH; if (bo.style == ST_VICTORIAN) return MK_TIMBER; if (bo.style == ST_DECO) return MK_STONE; if (bo.style == ST_DOCKS) return MK_IRON;
        if (bo.style == ST_COLD) return bo.roofJunk.empty() ? MK_IRON : MK_TIMBER;   // (a hut of sheet; a log cabin, with its pitched roof)
        if (bo.kinds[B_GLASS] > 0 || bo.kinds[B_ROUND] > 0) return MK_GLASS; if (bo.kinds[B_SHED] > 0) return MK_IRON; if (bo.kinds[B_FLATS] > 0) return MK_BRICK;
        if (l.col.x <= l.col.z * 1.25f) return MK_CONCRETE; const float d = (floorf(l.col.x * 91) + 5.7f) * 127.1f + (floorf(l.col.y * 91) + 5.7f) * 311.7f, h = sinf(d) * 43758.5453f; return h - floorf(h) < 0.6f ? MK_BRICK : MK_STONE; }   // (shaders.h: kind 0, kind 1)
    void buildAgain(const Lot& l, BOut& bo) const { cityBuilding(l.px, l.pz, l.phx, l.phz, l.ht, l.pcol, l.ct != 0, l.uOff, bo, l.front, l.ang); }
    // turns everything in bo round (cx, cz) by ang: vertices, normals, collision boxes, lots
    static void turnOut(BOut& bo, float cx, float cz, float ang) {
        float c = cosf(ang), sn = sinf(ang);
        auto tv = [&](MB& m) { for (Vtx& v : m.v) { float lx = v.px - cx, lz = v.pz - cz; v.px = cx + c * lx + sn * lz; v.pz = cz - sn * lx + c * lz;
                                                  float nx = v.nx, nz = v.nz; v.nx = c * nx + sn * nz; v.nz = -sn * nx + c * nz; } };
        tv(bo.mb); tv(bo.small); tv(bo.shop); tv(bo.glass); tv(bo.fac);
        for (size_t q = 0; q + 4 < bo.ways.size(); q += 5) { float* w = &bo.ways[q]; const float lx = w[0] - cx, lz = w[2] - cz, ox = w[3], oz = w[4]; w[0] = cx + c * lx + sn * lz; w[2] = cz - sn * lx + c * lz; w[3] = c * ox + sn * oz; w[4] = -sn * ox + c * oz; }   // (6.4 every shop's way in)
        if (bo.doors) { float lx = bo.door[0] - cx, lz = bo.door[2] - cz, ox = bo.door[3], oz = bo.door[4], gx = bo.door[5] - cx, gz = bo.door[7] - cz;   // (3.8.5 the door)
            bo.door[0] = cx + c * lx + sn * lz; bo.door[2] = cz - sn * lx + c * lz; bo.door[3] = c * ox + sn * oz; bo.door[4] = -sn * ox + c * oz; bo.door[5] = cx + c * gx + sn * gz; bo.door[7] = cz - sn * gx + c * gz; }
        if (bo.shops) { float lx = bo.spot[0] - cx, lz = bo.spot[2] - cz, ox = bo.spot[3], oz = bo.spot[4]; bo.spot[0] = cx + c * lx + sn * lz; bo.spot[2] = cz - sn * lx + c * lz; bo.spot[3] = c * ox + sn * oz; bo.spot[4] = -sn * ox + c * oz; }
        for (auto& b : bo.boxes) { float lx = b.cx - cx, lz = b.cz - cz; b.cx = cx + c * lx + sn * lz; b.cz = cz - sn * lx + c * lz; b.ca += ang; }
        for (auto& l : bo.lots) { float lx = l.x - cx, lz = l.z - cz; l.x = cx + c * lx + sn * lz; l.z = cz - sn * lx + c * lz; l.ang += ang; }
        for (size_t i = 0; i + 5 < bo.neon.size(); i += 6) { float lx = bo.neon[i] - cx, lz = bo.neon[i + 2] - cz; bo.neon[i] = cx + c * lx + sn * lz; bo.neon[i + 2] = cz - sn * lx + c * lz; }   // (3.6.10.71 turned, not the square round it: a fall flattened the next building's corners)
    }
    // 3.7.3 a shopfront opened up, and the shops behind it (the user: build the real interior). The wall's face from a to
    // b (u0 + du its window shader's u along it, vs its stretch up, vRef where its v starts) is built again with real
    // openings where the shader drew the ground floor's shop windows (a bay's middle 84%, from the stone base to the
    // window's head), each with a reveal 0.3 m deep and a pane of glass (material 7, drawn see-through); the wall round
    // them keeps the shader's look (its u and v as before). Behind, shops two or three bays wide, depth metres deep at
    // most: floor, ceiling, walls, lights, and what each kind of shop has in it. Their surfaces are material 3.1 (shut)
    // or 3.15 (open: lit), so the shader knows them for rooms. Everything here comes from its own numbers (sr), so no
    // building or anything else changes
    // 3.8.2 real windows (the user: "are we moving away from shaders and actually having textures and walls in the
    // buildings. at the moment it looks like glass distortion"). The wall's face from a to b, from y0 to y1, built again
    // with the window shader's look (its u and v as MB::box gives them) but on floors kLo to kHi a real hole where the
    // shader paints each window's glass (a bay's middle 60%, 28% to 82% of the floor up), each with a reveal 0.25 m deep,
    // a pane of glass, and a room behind: an office, a flat or a hotel room (floor, ceiling, walls, a lamp in the ceiling
    // lit or not, furniture, blinds or curtains now and then). The wall and each room's back wall go in the world's mesh,
    // so nothing is seen through from afar; the rest of the room in the façade's (bo.fac), drawn near you
    static constexpr int REAL_FLOORS = 0;   // 6.9.2 none (the user: "the windows that dont have floors behind them ... needs a better texture in place of the windows or window bars on buildings you cant get into"): the shader draws blinds, curtains, shutters and bars on their flat panes, the same from any distance. They had been boxes 3 m deep whose insides came and went as you neared
    //   // (phones: the first floor above the shops; 4.5 a PC: every floor, the user: "actual rooms and floors on all levels")
    void windowFace(BOut& bo, V3 a, V3 b, V3 ctr, float u0, float du, float vs, float vRef, float y0, float y1, V3 wc, float depth, Rng sr, int kLo, int kHi) const {
        V3 e = b - a; float L = len(e); if (L < 1) return; V3 al = e * (1 / L), mid = (a + b) * 0.5f, out = norm(V3(mid.x - ctr.x, 0, mid.z - ctr.z)), in = out * -1;
        const size_t i0 = bo.mb.idx.size(); struct Cnt { BOut& o; const size_t& i; ~Cnt() { o.pcTris += (int)((o.mb.idx.size() - i) / 3) - 2; } } cnt{ bo, i0 };   // (3.8.2 counted for the 360's budget: the PC's alone)
        const int nb = std::max(1, (int)roundf(du / 3.4f)); const float w = L / nb, FL = 3.3f / vs, T = 0.25f, D = clampf(depth * 0.5f - 0.3f, 2.0f, 3.6f);
        auto P = [&](float s, float t, float y) { return a + al * s + in * t + V3(0, y, 0); };
        auto piece = [&](float s0, float s1, float ya, float yb) { if (s1 - s0 < 1e-3f || yb - ya < 1e-3f) return;
            bo.mb.quad(P(s1, 0, ya), P(s0, 0, ya), P(s0, 0, yb), P(s1, 0, yb), wc, 2, u0 + du * s1 / L, (ya - vRef) * vs, u0 + du * s0 / L, (yb - vRef) * vs); };
        auto in4 = [&](MB& m, float sa, float sb, float t, float ya, float yb, V3 c, float mt) { m.quad(P(sb, t, ya), P(sa, t, ya), P(sa, t, yb), P(sb, t, yb), c, mt); };   // (across, facing the street)
        auto boxIn = [&](float sa, float sb, float ta, float tb, float ya, float yb, V3 c, float mt) {   // (a box in the room: its front, top and two sides)
            MB& m = bo.fac; m.quad(P(sb, ta, ya), P(sa, ta, ya), P(sa, ta, yb), P(sb, ta, yb), c, mt); m.quad(P(sa, ta, yb), P(sa, tb, yb), P(sb, tb, yb), P(sb, ta, yb), c * 1.08f, mt);
            m.quad(P(sa, ta, ya), P(sa, tb, ya), P(sa, tb, yb), P(sa, ta, yb), c * 0.85f, mt); m.quad(P(sb, tb, ya), P(sb, ta, ya), P(sb, ta, yb), P(sb, tb, yb), c * 0.85f, mt); };
        static const V3 PAINT[6] = { {0.80f,0.74f,0.62f}, {0.64f,0.71f,0.75f}, {0.72f,0.76f,0.64f}, {0.82f,0.66f,0.58f}, {0.86f,0.85f,0.82f}, {0.70f,0.66f,0.74f} };
        const int kind = (int)(sr.f() * 2.999f);   // 0 offices, 1 flats, 2 a hotel: the building's, all its rooms alike in kind
        float cur = y0; V3 rv = wc * 0.62f, gl(0.5f, 0.55f, 0.58f);
        for (int k = kLo; k <= kHi; k++) {
            const float yb = vRef + k * FL, wy0 = yb + 0.28f * FL, wy1 = yb + 0.82f * FL; if (wy0 < cur + 0.05f || wy1 > y1 - 0.1f) continue;
            piece(0, L, cur, wy0); float prev = 0;
            for (int j = 0; j < nb; j++) {
                const float s0 = (j + 0.2f) * w, s1 = (j + 0.8f) * w; piece(prev, s0, wy0, wy1); prev = s1;
                bo.fac.quad(P(s0, 0, wy0), P(s0, 0, wy1), P(s0, T, wy1), P(s0, T, wy0), rv, 3); bo.fac.quad(P(s1, T, wy0), P(s1, T, wy1), P(s1, 0, wy1), P(s1, 0, wy0), rv, 3);   // (the reveal's sides,
                bo.fac.quad(P(s0, 0, wy0), P(s0, T, wy0), P(s1, T, wy0), P(s1, 0, wy0), rv * 0.9f, 3); bo.fac.quad(P(s1, 0, wy1), P(s1, T, wy1), P(s0, T, wy1), P(s0, 0, wy1), rv * 0.8f, 3);   // its sill, its head)
                bo.glass.quad(P(s1, 0.12f, wy0), P(s0, 0.12f, wy0), P(s0, 0.12f, wy1), P(s1, 0.12f, wy1), gl, 7, 1, 0, 0, 1);
                // the room: a bay wide, behind the wall's thickness
                const bool lit = sr.f() < 0.45f; const float mt = lit ? 3.15f : 3.1f, ra = j * w + 0.04f, rb = (j + 1) * w - 0.04f, fy = yb + 0.02f, cy = yb + FL - 0.22f;
                V3 paint = PAINT[(int)(sr.f() * 5.999f)], floorC = kind == 0 ? V3(0.32f, 0.33f, 0.37f) : sr.f() < 0.5f ? V3(0.42f, 0.28f, 0.17f) : V3(0.50f, 0.44f, 0.38f);
                if (kind == 0) paint = V3(0.84f, 0.84f, 0.82f);
                in4(bo.fac, ra, rb, D, fy, cy, paint, mt);   // (its back wall: near; the world's mesh has one along the floor behind it, below)
                bo.fac.quad(P(ra, T, fy), P(ra, D, fy), P(rb, D, fy), P(rb, T, fy), floorC, mt); bo.fac.quad(P(ra, D, cy), P(ra, T, cy), P(rb, T, cy), P(rb, D, cy), V3(0.9f, 0.9f, 0.88f), mt);
                bo.fac.quad(P(ra, D, fy), P(ra, T, fy), P(ra, T, cy), P(ra, D, cy), paint * 0.9f, mt); bo.fac.quad(P(rb, T, fy), P(rb, D, fy), P(rb, D, cy), P(rb, T, cy), paint * 0.9f, mt);
                { float sc = (ra + rb) * 0.5f, tc = (T + D) * 0.5f; bo.fac.quad(P(sc - 0.5f, tc - 0.25f, cy - 0.02f), P(sc + 0.5f, tc - 0.25f, cy - 0.02f), P(sc + 0.5f, tc + 0.25f, cy - 0.02f), P(sc - 0.5f, tc + 0.25f, cy - 0.02f),
                    lit ? V3(1.0f, 0.93f, 0.82f) : V3(0.6f, 0.6f, 0.6f), lit ? 6.0f : mt); }   // (the lamp in the ceiling)
                // what is in it
                const float r = sr.f(), sm = ra + (rb - ra) * (0.2f + 0.6f * sr.f());
                if (kind == 0) { boxIn(ra + 0.3f, rb - 0.3f, D - 1.6f, D - 0.9f, fy, fy + 0.74f, V3(0.62f, 0.58f, 0.52f), mt);   // a desk, a screen on it
                    boxIn(sm - 0.25f, sm + 0.25f, D - 1.3f, D - 1.25f, fy + 0.74f, fy + 1.1f, V3(0.08f, 0.08f, 0.1f), mt); }
                else if (kind == 2) boxIn(ra + 0.5f, rb - 0.5f, D - 2.0f, D - 0.05f, fy, fy + 0.55f, V3(0.92f, 0.9f, 0.86f), mt);   // a bed
                else if (r < 0.5f) boxIn(ra + 0.3f, rb - 0.3f, D - 0.9f, D - 0.05f, fy, fy + 0.8f, V3(0.35f + 0.3f * sr.f(), 0.22f, 0.18f), mt);   // a sofa
                else boxIn(sm - 0.5f, sm + 0.5f, D - 0.5f, D - 0.05f, fy, fy + 1.9f, V3(0.42f, 0.30f, 0.20f), mt);   // a bookcase
                const float dr = sr.f();
                if (dr < 0.3f) { float low = wy1 - (wy1 - wy0) * (0.2f + 0.7f * sr.f()); in4(bo.fac, s0, s1, T + 0.04f, low, wy1, V3(0.78f, 0.78f, 0.74f), mt); }   // a blind, part down
                else if (dr < 0.55f && kind != 0) { V3 cl = sr.f() < 0.5f ? V3(0.55f, 0.20f, 0.18f) : V3(0.75f, 0.70f, 0.58f); float cw = (s1 - s0) * (0.15f + 0.2f * sr.f());   // curtains, drawn back
                    in4(bo.fac, s0 - 0.1f, s0 + cw, T + 0.06f, wy0 - 0.1f, wy1 + 0.1f, cl, mt); in4(bo.fac, s1 - cw, s1 + 0.1f, T + 0.06f, wy0 - 0.1f, wy1 + 0.1f, cl, mt); }
            }
            piece(prev, L, wy0, wy1); cur = wy1;
            in4(bo.mb, 0.04f, L - 0.04f, D + 0.02f, yb + 0.02f, yb + FL - 0.22f, wc * 0.3f, 3.1f);   // (the floor's back wall, all its rooms in one: in the world's mesh, so a far window is never a hole; 2 triangles, the 360's props budget)
        }
        piece(0, L, cur, y1);
    }
    void shopFront(BOut& bo, V3 a, V3 b, V3 ctr, float u0, float du, float vs, float vRef, float y0, float y1, float gy, V3 wc, float depth, Rng sr, float wm = 2, float walkTop = -1) const {   // (walkTop: 3.8.5 the shops you can walk into: the building's top, and its collision boxes made here, its face's own left out)   // (wm: 3.8.1 the wall's material: 2 the window shader's, 3 plain for the docks and the desert)
        bo.shopFronts = true;
        V3 e = b - a; float L = len(e); V3 al = e * (1 / L), mid = (a + b) * 0.5f, out = norm(V3(mid.x - ctr.x, 0, mid.z - ctr.z)), in = out * -1;
        const size_t i0 = bo.mb.idx.size(); struct Cnt { BOut& o; const size_t& i; ~Cnt() { o.pcTris += (int)((o.mb.idx.size() - i) / 3) - 2; } } cnt{ bo, i0 };   // (3.8.2 counted for the 360's budget: the PC's alone)
        int nb = std::max(1, (int)roundf(du / 3.4f)); float w = L / nb, h0 = gy + 0.9f, h1 = vRef + 0.78f * 3.3f / vs, fl = vRef + 3.3f / vs;
        auto P = [&](float s, float t, float y) { return a + al * s + in * t + V3(0, y, 0); };
        // the wall: below the openings, above them, and between them
        auto piece = [&](float s0, float s1, float ya, float yb, float dv = 0) { if (s1 - s0 < 1e-3f || yb - ya < 1e-3f) return;
            bo.mb.quad(P(s1, 0, ya), P(s0, 0, ya), P(s0, 0, yb), P(s1, 0, yb), wc, wm, u0 + du * s1 / L, (ya - vRef) * vs + dv, u0 + du * s0 / L, (yb - vRef) * vs + dv); };
        // 3.8.5 the shops shared out first (two or three bays each, their own numbers), so each one's door is known: in its
        // last bay, 1.1 m wide (a person, not a car), from the floor to the window's head
        const bool walk = walkTop > 0; const float fy0 = gy + 0.03f;
        std::vector<std::pair<int, int>> spans; { Rng spR = sr; spR.s ^= 0x6a09e667u; spR.f(); for (int k = 1; k <= nb - 2;) { int left = nb - 1 - k, span = left <= 3 ? left : (spR.f() < 0.5f ? 2 : 3); spans.push_back({ k, k + span - 1 }); k += span; } }
        auto doorAt = [&](int k, float& dl, float& dr) { if (!walk) return false; for (auto& sp : spans) if (sp.second == k) { float dc = (k + 0.5f) * w; dl = dc - 0.55f; dr = dc + 0.55f; return true; } return false; };
        { float cur = 0; for (int k = 1; k <= nb - 2; k++) { float dl, dr; if (doorAt(k, dl, dr)) { piece(cur, dl, y0, h0, -3.3f); piece(dl, dr, y0, fy0, -3.3f); cur = dr; } } piece(cur, L, y0, h0, -3.3f); }
        piece(0, L, h1, y1);   // (3.8.0 under the openings a floor down in the shader's grid, where it paints no window: it painted the strip
                                                            //  between its window's foot and the real sill as a room, a floor in checks under the glass: the user's render)
        float prev = 0; const float T = 0.3f; V3 rv = wc * 0.62f, gl(0.5f, 0.55f, 0.58f);
        for (int k = 1; k <= nb - 2; k++) {
            float s0 = (k + 0.08f) * w, s1 = (k + 0.92f) * w; piece(prev, s0, h0, h1); prev = s1;
            bo.mb.quad(P(s0, 0, h0), P(s0, 0, h1), P(s0, T, h1), P(s0, T, h0), rv, 3); bo.mb.quad(P(s1, T, h0), P(s1, T, h1), P(s1, 0, h1), P(s1, 0, h0), rv, 3);   // (the reveal: its sides,
            bo.mb.quad(P(s1, 0, h1), P(s1, T, h1), P(s0, T, h1), P(s0, 0, h1), rv * 0.8f, 3);   // the head)
            float dl, dr;
            if (doorAt(k, dl, dr)) {   // 3.8.5 the door: the sill and the glass either side of it, its jambs, its threshold
                bo.mb.quad(P(s0, 0, h0), P(s0, T, h0), P(dl, T, h0), P(dl, 0, h0), rv * 0.9f, 3); bo.mb.quad(P(dr, 0, h0), P(dr, T, h0), P(s1, T, h0), P(s1, 0, h0), rv * 0.9f, 3);
                bo.glass.quad(P(dl, 0.14f, h0), P(s0, 0.14f, h0), P(s0, 0.14f, h1), P(dl, 0.14f, h1), gl, 7, 1, 0, 0, 1); bo.glass.quad(P(s1, 0.14f, h0), P(dr, 0.14f, h0), P(dr, 0.14f, h1), P(s1, 0.14f, h1), gl, 7, 1, 0, 0, 1);
                V3 jc = rv * 0.75f; bo.mb.quad(P(dl, T, fy0), P(dl, T, h1), P(dl, 0, h1), P(dl, 0, fy0), jc, 3); bo.mb.quad(P(dr, 0, fy0), P(dr, 0, h1), P(dr, T, h1), P(dr, T, fy0), jc, 3);
                bo.mb.quad(P(dl, 0, fy0), P(dl, T, fy0), P(dr, T, fy0), P(dr, 0, fy0), V3(0.5f, 0.48f, 0.45f), 3);
                if (!bo.doors) { V3 c = P((dl + dr) * 0.5f, 0, fy0), g = P((s0 + dl) * 0.5f, 0.14f, (h0 + h1) * 0.5f); float d8[8] = { c.x, c.y, c.z, in.x, in.z, g.x, g.y, g.z }; for (int q = 0; q < 8; q++) bo.door[q] = d8[q]; }
                { const V3 c = P((dl + dr) * 0.5f, 0, fy0); for (float q : { c.x, c.y, c.z, in.x, in.z }) bo.ways.push_back(q); }   // (6.4)
                bo.doors++;
            } else {
                bo.mb.quad(P(s0, 0, h0), P(s0, T, h0), P(s1, T, h0), P(s1, 0, h0), rv * 0.9f, 3);   // (the sill)
                bo.glass.quad(P(s1, 0.14f, h0), P(s0, 0.14f, h0), P(s0, 0.14f, h1), P(s1, 0.14f, h1), gl, 7, 1, 0, 0, 1);
            }
            if (k == 1) { V3 c = P((s0 + s1) * 0.5f, 0, (h0 + h1) * 0.5f); bo.spot[0] = c.x; bo.spot[1] = c.y; bo.spot[2] = c.z; bo.spot[3] = out.x; bo.spot[4] = out.z; }
        }
        piece(prev, L, h0, h1);
        // the shops: the opened bays shared out two or three to a shop
        const float t0 = T, t1 = std::min(7.5f, depth - 1.0f), fy = gy + 0.03f, cy = std::min(h1 + 0.55f, fl - 0.25f);
        MB& room = LITE ? bo.fac : bo.shop;   // (3.8.5 phones and the web: the rooms drawn near you only)
        if (LITE) { bo.facX = ctr.x; bo.facZ = ctr.z; }   // (their square: the building's)
        static const V3 PAINT[6] = { {0.90f,0.88f,0.83f}, {0.82f,0.88f,0.86f}, {0.93f,0.86f,0.76f}, {0.78f,0.80f,0.86f}, {0.95f,0.93f,0.90f}, {0.70f,0.78f,0.70f} };
        static const V3 GOODS[8] = { {0.85f,0.18f,0.12f}, {0.95f,0.75f,0.15f}, {0.15f,0.45f,0.80f}, {0.20f,0.65f,0.25f}, {0.92f,0.90f,0.85f}, {0.55f,0.25f,0.60f}, {0.95f,0.50f,0.15f}, {0.30f,0.20f,0.15f} };
        auto bx = [&](MB& m, float sa, float sb, float ta, float tb, float ya, float yb, V3 c, float mt) {   // (a box by shop coordinates: s along, t in, y up)
            V3 p = P(sa, ta, 0), q = P(sb, tb, 0); m.box((p.x + q.x) * 0.5f, (p.z + q.z) * 0.5f, fabsf(p.x - q.x) * 0.5f, fabsf(p.z - q.z) * 0.5f, 0, ya, yb, c, mt, c * 0.9f, mt);
            if (walk && yb - ya > 0.5f && fabsf(sb - sa) > 0.15f && fabsf(tb - ta) > 0.15f) bo.box((p.x + q.x) * 0.5f, (p.z + q.z) * 0.5f, fabsf(p.x - q.x) * 0.5f, fabsf(p.z - q.z) * 0.5f, 0, ya, yb); };   // (3.8.5 a counter, a gondola: solid)
        auto cbox = [&](float sa, float sb, float ta, float tb, float ya, float yb) { if (sb - sa < 1e-3f || tb - ta < 1e-3f || yb - ya < 1e-3f) return; V3 p = P(sa, ta, 0), q = P(sb, tb, 0);
            bo.box((p.x + q.x) * 0.5f, (p.z + q.z) * 0.5f, fabsf(p.x - q.x) * 0.5f, fabsf(p.z - q.z) * 0.5f, 0, ya, yb); };   // (3.8.5 a collision box by shop coordinates)
        auto face = [&](float sa, float sb, float t, float ya, float yb, V3 c, float mt, bool front) {   // (a flat face across, at depth t, facing the street (front) or back)
            if (front) room.quad(P(sb, t, ya), P(sa, t, ya), P(sa, t, yb), P(sb, t, yb), c, mt); else room.quad(P(sa, t, ya), P(sb, t, ya), P(sb, t, yb), P(sa, t, yb), c, mt); };
        if (walk) {   // 3.8.5 the building's collision boxes, now you can walk in: behind the shops, the bays at either end, over them, the front's glass and wall each side of the doors, the floor
            const float top = walkTop, e0 = w, e1 = (nb - 1) * w;
            cbox(0, L, t1, depth, y0, top); cbox(0, e0, 0, t1, y0, top); cbox(e1, L, 0, t1, y0, top);
            cbox(e0, e1, 0, T, h1, top); cbox(e0, e1, T, t1, cy, top); cbox(e0, e1, T, t1, y0, fy);
            for (int k = 1; k <= nb - 2; k++) { float dl, dr; if (doorAt(k, dl, dr)) { cbox(k * w, dl, 0, T, y0, h1); cbox(dr, (k + 1) * w, 0, T, y0, h1); cbox(dl, dr, 0, T, y0, fy); } else cbox(k * w, (k + 1) * w, 0, T, y0, h1); }
            for (size_t i = 0; i + 1 < spans.size(); i++) { float s = (spans[i].second + 1) * w; cbox(s - 0.06f, s + 0.06f, T, t1, fy, cy); }   // (the wall between two shops)
        }
        for (const auto& spn : spans) {
            int ka = spn.first, kb = spn.second;
            const float sA = ka * w + 0.02f, sB = (kb + 1) * w - 0.02f, W = sB - sA, D = t1 - t0;
            const bool open = sr.f() < 0.8f; const float mt = open ? 3.15f : 3.1f; int kind = (int)(sr.f() * 2.999f);   // 0 a grocer, 1 a cafe, 2 clothes
            V3 paint = PAINT[(int)(sr.f() * 5.999f)], fa = kind == 1 ? V3(0.45f, 0.30f, 0.20f) : V3(0.78f, 0.76f, 0.72f), fb = kind == 1 ? V3(0.38f, 0.25f, 0.17f) : V3(0.36f, 0.37f, 0.40f);
            // 4.0 an interior made for a shop this size, if there is one: its shell's textures over the room, its fittings in
            // place of the made ones (picked by the shop's place, not its dice, so the rest of the town comes out as before)
            const InteriorTpl* tp = nullptr;
            { std::vector<const InteriorTpl*> fit; for (const InteriorTpl& q : g_interiors) if (q.kind == "shop" && q.fitW <= W + 0.05f && q.fitD <= D + 0.05f && q.fitH <= cy - fy + 0.1f) fit.push_back(&q);
              float wmax = 0; for (const InteriorTpl* q : fit) wmax = std::max(wmax, q->fitW);   // (4.1 the widest that fits: a wide shop is not left half empty)
              fit.erase(std::remove_if(fit.begin(), fit.end(), [&](const InteriorTpl* q) { return q->fitW < wmax - 0.01f; }), fit.end());
              if (!fit.empty()) { V3 c = P((sA + sB) * 0.5f, t0, 0); uint32_t h = (uint32_t)(int)floorf(c.x * 7.1f) * 73856093u ^ (uint32_t)(int)floorf(c.z * 7.1f) * 19349663u; tp = fit[(h >> 7) % fit.size()]; } }
            auto tv = [&](V3 p, V3 n, V3 c, float u, float v, float mtl) { Vtx x; x.px = p.x; x.py = p.y; x.pz = p.z; x.nx = n.x; x.ny = n.y; x.nz = n.z; x.r = c.x; x.g = c.y; x.b = c.z; x.u = u; x.v = v; x.mat = mtl; room.v.push_back(x); };
            auto tq = [&](V3 a0, V3 b0, V3 c0, V3 d0, float u0, float v0, float u1, float v1, float mtl, V3 c) {   // (a textured quad: uvs in metres over its two sides)
                V3 n = norm(::cross(b0 - a0, d0 - a0)); unsigned k = (unsigned)room.v.size(); tv(a0, n, c, u0, v0, mtl); tv(b0, n, c, u1, v0, mtl); tv(c0, n, c, u1, v1, mtl); tv(d0, n, c, u0, v1, mtl);
                for (unsigned q : { 0u, 1u, 2u, 0u, 2u, 3u }) room.idx.push_back(k + q); };
            // the room: its floor in tiles, its ceiling, its back and side walls, and the inside of the shopfront
            int nx = std::max(1, (int)ceilf(W / 1.2f)), nz = std::max(1, (int)ceilf(D / 1.2f));
            if (tp) {   // 4.0 the interior's shell: its floor in metres, its walls and ceiling at two metres a tile, the shop's paint in the walls
                tq(P(sA, t0, fy), P(sA, t1, fy), P(sB, t1, fy), P(sB, t0, fy), 0, 0, D, W, tp->floorMat, V3(1, 1, 1));
                tq(P(sA, t0, cy), P(sB, t0, cy), P(sB, t1, cy), P(sA, t1, cy), 0, 0, W * 0.5f, D * 0.5f, tp->ceilMat, V3(1, 1, 1));
                tq(P(sB, t1, fy), P(sA, t1, fy), P(sA, t1, cy), P(sB, t1, cy), 0, 0, W * 0.5f, (cy - fy) * 0.5f, tp->wallMat, paint * 1.05f);
                tq(P(sA, t1, fy), P(sA, t0, fy), P(sA, t0, cy), P(sA, t1, cy), 0, 0, D * 0.5f, (cy - fy) * 0.5f, tp->wallMat, paint);
                tq(P(sB, t0, fy), P(sB, t1, fy), P(sB, t1, cy), P(sB, t0, cy), 0, 0, D * 0.5f, (cy - fy) * 0.5f, tp->wallMat, paint);
            } else {
            for (int i = 0; i < nx; i++) for (int j = 0; j < nz; j++) { float a0 = sA + W * i / nx, a1 = sA + W * (i + 1) / nx, b0 = t0 + D * j / nz, b1 = t0 + D * (j + 1) / nz;
                room.quad(P(a0, b0, fy), P(a0, b1, fy), P(a1, b1, fy), P(a1, b0, fy), (i + j) & 1 ? fb : fa, mt); }
            room.quad(P(sA, t0, cy), P(sB, t0, cy), P(sB, t1, cy), P(sA, t1, cy), V3(0.92f, 0.92f, 0.90f), mt);
            face(sA, sB, t1, fy, cy, paint, mt, true);
            room.quad(P(sA, t1, fy), P(sA, t0, fy), P(sA, t0, cy), P(sA, t1, cy), paint * 0.94f, mt); room.quad(P(sB, t0, fy), P(sB, t1, fy), P(sB, t1, cy), P(sB, t0, cy), paint * 0.94f, mt);
            }
            { float dl, dr; if (doorAt(kb, dl, dr)) { face(sA, dl, t0, fy, h0, paint * 0.8f, mt, false); face(dr, sB, t0, fy, h0, paint * 0.8f, mt, false); } else face(sA, sB, t0, fy, h0, paint * 0.8f, mt, false); }
            face(sA, sB, t0, h1, cy, paint * 0.8f, mt, false);
            for (int q = ka; q <= kb + 1; q++) { float pa = std::max(sA, (q - 0.08f) * w), pb = std::min(sB, (q + 0.08f) * w); if (pb > pa) face(pa, pb, t0, h0, h1, paint * 0.8f, mt, false); }
            // its lights: panels in the ceiling (lit: they glow, and at night light the room for the ray tracer)
            int nl = std::max(1, (int)roundf(W / 2.6f)); V3 lc = open ? V3(1.0f, 0.95f, 0.86f) : V3(0.55f, 0.55f, 0.55f);
            for (int i = 0; i < nl; i++) { float sc = sA + W * (i + 0.5f) / nl, tc = t0 + D * 0.45f;
                room.quad(P(sc - 0.55f, tc - 0.18f, cy - 0.02f), P(sc + 0.55f, tc - 0.18f, cy - 0.02f), P(sc + 0.55f, tc + 0.18f, cy - 0.02f), P(sc - 0.55f, tc + 0.18f, cy - 0.02f), lc, open ? 6.0f : mt);
                if (open) { V3 lp = P(sc, tc, cy - 0.4f); bo.light(lp.x, lp.y, lp.z, V3(1.0f, 0.86f, 0.66f) * 0.75f); } }
            // what is in it
            auto goods = [&](float sa, float sb, float t, bool front, float ya, float yb) {   // (a row of goods on a shelf: their faces, packed)
                if (LITE) { face(sa, sb, t, ya, ya + 0.6f * (yb - ya), GOODS[(int)(sr.f() * 7.999f)] * 0.8f, mt, front); return; }   // (3.8.5 phones: one block of colour)
                float s = sa; while (s < sb - 0.1f) { float wd = sr.r(0.14f, 0.42f), ht = sr.r(0.45f, 0.9f) * (yb - ya); float se = std::min(sb, s + wd);
                    face(s, se - 0.03f, t, ya, ya + ht, GOODS[(int)(sr.f() * 7.999f)] * sr.r(0.75f, 1.05f), mt, front); s = se; } };
            V3 wood(0.42f, 0.30f, 0.20f), steel(0.55f, 0.56f, 0.58f), dark(0.10f, 0.10f, 0.11f);
            if (tp) {   // 4.0 the interior's fittings: its back to the back wall, centred across; solid on foot
                float sm = (sA + sB) * 0.5f, tb = t1 - tp->fitD; V3 o = P(0, 0, 0);
                for (const ITri& q : tp->tris) { V3 w[3], nn[3];
                    for (int c = 0; c < 3; c++) { float yy = q.p[c].y >= tp->fitH - 0.02f ? cy - fy : q.p[c].y;   // (4.1 what reaches the top of its fit reaches this room's ceiling)
                        w[c] = P(sm + q.p[c].x, tb + q.p[c].z, fy + yy); nn[c] = norm(P(q.n[c].x, q.n[c].z, q.n[c].y) - o); }
                    unsigned k = (unsigned)room.v.size(); for (int c = 0; c < 3; c++) tv(w[c], nn[c], q.col, q.uv[c * 2], q.uv[c * 2 + 1], q.mat); room.idx.push_back(k); room.idx.push_back(k + 1); room.idx.push_back(k + 2);
                    if (walk && q.mat > 9.0f && len(::cross(w[1] - w[0], w[2] - w[0])) > 0.004f) { bo.col.push_back(w[0]); bo.col.push_back(w[1]); bo.col.push_back(w[2]); } }
                if (walk) for (const IMark& mk : tp->marks) {   // 4.0 its doors, switch and stock, in the world (4.1 a shop you can walk into)
                    V3 w = P(sm + mk.pos.x, tb + mk.pos.z, fy + mk.pos.y); V3 ax(cosf(mk.yaw), 0, -sinf(mk.yaw)), az(sinf(mk.yaw), 0, cosf(mk.yaw)); V3 wa = norm(P(ax.x, ax.z, 0) - o), wz = norm(P(az.x, az.z, 0) - o);
                    if (mk.name == "door") { V3 h = w - wa * (mk.scale.x * 0.5f); bo.idoors.insert(bo.idoors.end(), { h.x, h.y, h.z, wa.x, wa.z, mk.scale.x, mk.scale.y, mk.scale.z, mk.col.x, mk.col.y, mk.col.z }); }
                    else if (mk.name == "switch") bo.iswitches.insert(bo.iswitches.end(), { w.x, w.y, w.z, wz.x, wz.z });
                    else { int k = mk.name == "crate" ? 2 : mk.name == "drum" ? 3 : mk.name == "bin" ? 1 : mk.name == "cone" ? 0 : -1; if (k >= 0) bo.iprops.insert(bo.iprops.end(), { (float)k, w.x, w.y, w.z, atan2f(wa.z, wa.x) }); } }
                if (walk && !bo.fitAt[3] && !bo.fitAt[4]) { V3 c = P(sm, t0 + 0.8f, fy); bo.fitAt[0] = c.x; bo.fitAt[1] = c.y; bo.fitAt[2] = c.z; bo.fitAt[3] = in.x; bo.fitAt[4] = in.z; }   // (tests: just inside its window, and the way in)
                if (getenv("FCF_FIT_LOG")) { V3 c = P(sm, t0 + 0.9f, fy + 1.6f), e = P(sm, t1 - 1.0f, fy + 1.0f); fprintf(stderr, "fitted %s %.2f %.2f %.2f %.2f %.2f %.2f %d\n", tp->name.c_str(), c.x, c.y, c.z, e.x, e.y, e.z, (int)walk); }   // (a camera just inside the window, looking to the back)
                bo.fitted++;
            } else if (kind == 0) {   // a grocer: shelves along the back, a gondola down the middle, the till by the window
                for (int r = 0; r < 4; r++) { float y = fy + 0.2f + r * 0.48f; bx(room, sA + 0.1f, sB - 0.1f, t1 - 0.5f, t1, y - 0.03f, y, steel, mt); goods(sA + 0.15f, sB - 0.15f, t1 - 0.46f, true, y, y + 0.44f); }
                if (D > 4.2f) { float tm = t0 + D * 0.55f, gs = sA + W * 0.2f, ge = sB - W * 0.2f; bx(room, gs, ge, tm - 0.25f, tm + 0.25f, fy, fy + 1.35f, steel * 0.9f, mt);
                    for (int r = 0; r < 3; r++) { float y = fy + 0.15f + r * 0.4f; goods(gs + 0.05f, ge - 0.05f, tm - 0.26f, true, y, y + 0.36f); goods(gs + 0.05f, ge - 0.05f, tm + 0.26f, false, y, y + 0.36f); } }
                bx(room, sA + 0.2f, sA + 1.6f, t0 + 0.9f, t0 + 1.5f, fy, fy + 0.95f, wood, mt); bx(room, sA + 0.5f, sA + 0.85f, t0 + 1.0f, t0 + 1.3f, fy + 0.95f, fy + 1.15f, dark, mt);
            } else if (kind == 1) {   // a cafe: a counter along the back with its machine and a menu over it, tables and chairs by the window
                bx(room, sA + 0.3f, sB - 0.3f, t1 - 1.1f, t1 - 0.5f, fy, fy + 1.0f, wood * 0.8f, mt); bx(room, sA + 0.3f, sB - 0.3f, t1 - 1.15f, t1 - 0.45f, fy + 1.0f, fy + 1.05f, V3(0.75f, 0.72f, 0.68f), mt);
                bx(room, sA + W * 0.3f, sA + W * 0.3f + 0.6f, t1 - 0.95f, t1 - 0.6f, fy + 1.05f, fy + 1.55f, steel, mt);
                face(sA + W * 0.2f, sB - W * 0.2f, t1 - 0.02f, cy - 0.9f, cy - 0.25f, dark * 1.6f, mt, true);
                for (int i = 0; i < 4 && (i + 0.5f) * 1.7f < W; i++) { float sc = sA + 0.9f + i * 1.7f; if (sc > sB - 0.6f) break; float tc = t0 + 1.0f + (i & 1) * 0.9f;
                    { float dl, dr; if (doorAt(kb, dl, dr) && fabsf(sc - (dl + dr) * 0.5f) < 1.5f) continue; }   // (3.8.5 none in the way in)
                    bx(room, sc - 0.35f, sc + 0.35f, tc - 0.35f, tc + 0.35f, fy + 0.70f, fy + 0.74f, V3(0.88f, 0.86f, 0.82f), mt); bx(room, sc - 0.04f, sc + 0.04f, tc - 0.04f, tc + 0.04f, fy, fy + 0.70f, dark, mt);
                    for (int c = -1; c <= 1; c += 2) bx(room, sc + c * 0.62f - 0.2f, sc + c * 0.62f + 0.2f, tc - 0.2f, tc + 0.2f, fy, fy + 0.45f, wood, mt); }
            } else {   // clothes: rails along the walls hung with clothes, a table of folded things, the till at the back
                for (int sd = 0; sd < 2; sd++) { float sw = sd ? sB - 0.35f : sA + 0.35f; V3 p = P(sw, t0 + 0.6f, 0), q = P(sw, t1 - 0.6f, 0);
                    room.box((p.x + q.x) * 0.5f, (p.z + q.z) * 0.5f, std::max(0.02f, fabsf(p.x - q.x) * 0.5f), std::max(0.02f, fabsf(p.z - q.z) * 0.5f), 0, fy + 1.55f, fy + 1.59f, steel, mt, steel, mt);
                    for (float t = t0 + 0.7f; t < t1 - 0.6f; t += 0.16f) { V3 c = GOODS[(int)(sr.f() * 7.999f)] * sr.r(0.6f, 1.0f); float lo = fy + sr.r(0.75f, 1.0f);
                        room.quad(P(sw - 0.25f, t, lo), P(sw + 0.25f, t, lo), P(sw + 0.25f, t, fy + 1.55f), P(sw - 0.25f, t, fy + 1.55f), c, mt); } }
                float tm = t0 + D * 0.45f; bx(room, sA + W * 0.35f, sB - W * 0.35f, tm - 0.45f, tm + 0.45f, fy, fy + 0.8f, wood, mt);
                for (int i = 0; i < 5; i++) { float sc = sA + W * 0.35f + 0.2f + i * 0.3f; if (sc > sB - W * 0.35f - 0.2f) break; bx(room, sc - 0.12f, sc + 0.12f, tm - 0.3f, tm + 0.3f, fy + 0.8f, fy + 0.8f + sr.r(0.08f, 0.3f), GOODS[(int)(sr.f() * 7.999f)], mt); }
                bx(room, sB - 2.2f, sB - 0.4f, t1 - 1.2f, t1 - 0.6f, fy, fy + 1.0f, wood * 0.85f, mt);
            }
            { V3 c = P((sA + sB) * 0.5f, (t0 + t1) * 0.5f, fy); bo.zones.insert(bo.zones.end(), { c.x, c.y, c.z, W * 0.5f, D * 0.5f, fy, cy, al.x, al.z, in.x, in.z }); }   // (4.0 indoors: shaders.h indoorK)
            bo.shops++;
        }
    }
    // 3.8.0 the façade modelled (the user: proper buildings). On a windowed wall (material 2) the shader paints a window in
    // each bay (3.4 m of its u) of each floor (3.3 m of its v), a frame round it and a sill under it. Here those stand off
    // the wall as geometry, on the same grid, so each painted window gets a real sill, a head over it and its sides,
    // which catch the light, cast shadows (and the ray tracer's) and stand out against the sky at the corner. The face from
    // a to b, u0 + du of the shader's u along it, vs its stretch up, vRef where its v starts; floors from y0 to y1; the
    // ground floor's shop row left to the shopfront. Into its own mesh, in squares, drawn near you (scene.h drawFacade)
    void facadeFace(MB& m, V3 a, V3 b, V3 ctr, float u0, float du, float vs, float vRef, float y0, float y1, V3 trim) const {
        V3 e = b - a; float L = len(e); if (L < 2) return; V3 al = e * (1 / L), mid = (a + b) * 0.5f, out = norm(V3(mid.x - ctr.x, 0, mid.z - ctr.z));
        int nb = std::max(1, (int)roundf(du / 3.4f)); float w = L / nb, fl = 3.3f / vs, vb = (y0 - vRef) * vs, vt = (y1 - vRef) * vs;
        auto P = [&](float s, float d, float y) { return a + al * s + out * d + V3(0, y, 0); };
        // a block standing off the wall: s along it, y up, d out; its front, top, bottom and ends (its back is the wall)
        auto slab = [&](float sa, float sb, float ya, float yb, float d, V3 c, bool top) {   // (3.8.0 its front, its underside, and its top if asked: the small ends left off, a third of the triangles)
            m.quad(P(sa, d, ya), P(sb, d, ya), P(sb, d, yb), P(sa, d, yb), c, 3);
            if (top) m.quad(P(sa, 0, yb), P(sa, d, yb), P(sb, d, yb), P(sb, 0, yb), c * 1.06f, 3);
            m.quad(P(sa, d, ya), P(sa, 0, ya), P(sb, 0, ya), P(sb, d, ya), c * 0.7f, 3); };
        for (int k = std::max(1, (int)ceilf(vb / 3.3f)); (k + 0.9f) * 3.3f <= vt - 0.05f && k <= 12; k++) {   // (3.8.0 to the 12th floor: higher, too small to see from the street; the frame's sides are the shader's)
            float yf = vRef + k * fl;
            for (int j = 0; j < nb; j++) {
                float s = j * w;
                slab(s + 0.15f * w, s + 0.85f * w, yf + 0.205f * fl, yf + 0.245f * fl, 0.13f, trim, true);   // the sill
                slab(s + 0.165f * w, s + 0.835f * w, yf + 0.855f * fl, yf + 0.9f * fl, 0.07f, trim * 0.96f, false);   // the head
            }
        }
    }
    void cityBuilding0(float x, float z, float hx, float hz, float ht, V3 col, bool ct, float uOff, BOut& bo, int frontF, float ang) const {
        Rng br; br.s = ((uint32_t)(int)(x + 2000) * 73856093u) ^ ((uint32_t)(int)(z + 2000) * 19349663u) ^ ((uint32_t)def->seed * 83492791u) ^ 0x5bd1e995u;
        br.f(); br.f();
        float mn, mx; footRange(x, z, hx + 1.0f, hz + 1.0f, ang, mn, mx);   // (3.6.10.52 the whole footprint and a metre round it: its steps, bays and porches stand there)
        if (desert()) ht = std::min(ht, 7.0f + br.f() * 15.0f);   // (2.9.9.17 ruins: nothing stands tall)
        const float y0 = mn - 1.5f, ref = (mn + mx) * 0.5f, gy = mx; float top = mx + ht;
        bo.lots.push_back({ x, z, hx, hz, gy, top, col });
        const bool rich = true;
#ifdef FCF_XENOS_CULL
        int oldTag = setCellTag(bo.mb, x, z), oldSmall = setCellTag(bo.small, x, z); MB& S = bo.small;
#else
        MB& S = bo.mb;
#endif
        // which faces look onto a road (the street front): 0 +x, 1 -x, 2 +z, 3 -z
        if (desert() && br.f() < 0.45f) {   // 3.6.10.49 an adobe pueblo standing whole among the ruins
            bool st4[4]; float dc4 = RD(x, z);
            for (int f = 0; f < 4; f++) { float nx = f == 0 ? 1.f : f == 1 ? -1.f : 0.f, nz = f == 2 ? 1.f : f == 3 ? -1.f : 0.f; st4[f] = frontF >= 0 ? f == frontF : RD(x + nx * (hx + 7), z + nz * (hz + 7)) < dc4 - 3; }
            styledBuilding(ST_ADOBE, x, z, hx, hz, ht, col, ct, uOff, bo, S, br, y0, gy, ref, st4, false, rich); bo.kinds[B_PLAIN]++; bo.styled = true; bo.style = ST_ADOBE; styledN[ST_ADOBE]++;
#ifdef FCF_XENOS_CULL
            bo.mb.cellTag = oldTag; bo.small.cellTag = oldSmall;
#endif
            return;
        }
        if (desert()) {   // 2.9.9.17 a ruin: its walls broken off short, burnt black at the break, stubs of wall standing up
            // from the edge, dark holes where the windows were (no glass), and rubble at its foot
            V3 c = col * 0.5f + V3(0.66f, 0.55f, 0.42f) * 0.5f, burnt = c * 0.32f, hole(0.045f, 0.04f, 0.035f);
            float cut = std::max(gy + 3.0f, top - (2.5f + br.f() * 4));
            bo.mb.box(x, z, hx, hz, 0, y0, cut, c, 3, burnt, 3); bo.box(x, z, hx, hz, 0, y0, cut);
            bo.mb.box(x, z, hx + 0.05f, hz + 0.05f, 0, cut - 1.2f, cut, burnt, 3, burnt, 3);   // (the scorched band at the break)
            int ns = 3 + (int)(br.f() * 2.99f);
            for (int k = 0; k < ns; k++) { int sd = (int)(br.f() * 3.99f); float t = br.r(-0.75f, 0.75f), w = br.r(1.2f, 3.5f), hh = br.r(1.5f, std::max(2.0f, top - cut + 3));
                bool ax = sd < 2; float cx = ax ? x + (sd == 0 ? hx - 0.5f : -hx + 0.5f) : x + t * hx, cz = ax ? z + t * hz : z + (sd == 2 ? hz - 0.5f : -hz + 0.5f);
                float bx = ax ? 0.5f : std::min(w, hx * 0.5f), bz = ax ? std::min(w, hz * 0.5f) : 0.5f;
                bo.mb.box(cx, cz, bx, bz, 0, cut - 0.2f, cut + hh, c * 0.92f, 3, burnt, 3); bo.box(cx, cz, bx, bz, 0, cut - 0.2f, cut + hh); }
            V3 o[4] = { V3(x - hx, 0, z - hz), V3(x + hx, 0, z - hz), V3(x + hx, 0, z + hz), V3(x - hx, 0, z + hz) };
            for (int f = 0; f < 4; f++) { V3 a = o[f], b = o[(f + 1) & 3], e = b - a; float L = len(e); V3 nrm = norm(V3(e.z, 0, -e.x)); if (dot(nrm, a - V3(x, 0, z)) < 0) nrm = nrm * -1;
                int na = std::max(1, (int)(L / 3.4f));
                for (float yy = gy + 1.0f; yy + 1.7f < cut - 1.3f; yy += 3.3f) for (int i = 0; i < na; i++) { if (br.f() < 0.12f) continue;
                    float u0 = (i + 0.5f) / na - 0.7f / L, u1 = (i + 0.5f) / na + 0.7f / L; V3 p0 = a + e * u0 + nrm * 0.04f, p1 = a + e * u1 + nrm * 0.04f;
                    S.quad(V3(p1.x, yy, p1.z), V3(p0.x, yy, p0.z), V3(p0.x, yy + 1.6f, p0.z), V3(p1.x, yy + 1.6f, p1.z), hole, 3); } }
            int nr = 3 + (int)(br.f() * 3.99f);
            for (int k = 0; k < nr; k++) { float ang = br.r(0, 6.283f), rr = br.r(0.5f, 3.0f), px = x + cosf(ang) * (hx + rr), pz = z + sinf(ang) * (hz + rr), s = br.r(0.5f, 1.6f);
                S.box(px, pz, s, s * br.r(0.6f, 1.2f), br.r(0, 1.5f), H(px, pz) - 0.3f, H(px, pz) + s * 0.8f, c * br.r(0.7f, 0.95f), 3, c * 0.8f, 3); }
            bo.kinds[B_PLAIN]++;
#ifdef FCF_XENOS_CULL
            bo.mb.cellTag = oldTag; bo.small.cellTag = oldSmall;
#endif
            return;
        }
        bool street[4]; float dc = RD(x, z);
        for (int f = 0; f < 4; f++) { float nx = f == 0 ? 1.f : f == 1 ? -1.f : 0.f, nz = f == 2 ? 1.f : f == 3 ? -1.f : 0.f; street[f] = frontF >= 0 ? f == frontF : RD(x + nx * (hx + 7), z + nz * (hz + 7)) < dc - 3; }
        bool nearSea = false; for (int k = 0; k < 8 && !nearSea; k++) { float a = k * 0.785f; if (H(x + cosf(a) * 55, z + sinf(a) * 55) < -0.5f) nearSea = true; }
        {   // 3.6.10.49 the district's own
            int style = districtStyle(ct, ht, nearSea);
            if (style != ST_NONE && styledBuilding(style, x, z, hx, hz, ht, col, ct, uOff, bo, S, br, y0, gy, ref, street, nearSea, rich)) {
                bo.kinds[B_PLAIN]++; bo.styled = true; bo.style = style; styledN[style]++;
#ifdef FCF_XENOS_CULL
                bo.mb.cellTag = oldTag; bo.small.cellTag = oldSmall;
#endif
                return;
            }
        }
        int kind = B_PLAIN; float r = br.f();
        if (!ct) kind = nearSea && r < 0.7f ? B_SHED : B_PLAIN;
        else if (ht > 30 && r < 0.28f) kind = B_SETBACK;
        else if (ht > 22 && r < 0.48f) kind = B_PODIUM;
        else if (ht > 26 && r < 0.60f) kind = B_GLASS;
        else if (ht > 34 && r < 0.66f && std::fabs(hx - hz) < 0.1f) kind = B_ROUND;
        else if (ht < 32 && r < 0.86f) kind = B_FLATS;
        else if (nearSea && ht < 20) kind = B_SHED;
        bo.kinds[kind]++;
        float vs = 1; { float hg = top - ref; if (hg > 1) vs = std::max(1.0f, roundf(hg / 3.3f)) * 3.3f / hg; } const float FL = 3.3f / vs;   // (the floor height the window shader will draw)
        auto block = [&](float cx, float cz, float bx, float bz, float b0, float b1, V3 c, float uScale) {
            windowedBox(bo, cx, cz, bx, bz, b0, b1, c, icy() ? V3(0.86f, 0.89f, 0.94f) : c * 0.45f, uScale, ref, uOff, ct, y0, gy, mn, mx, street); };   // (2.9.9.19 ice: snow on the roofs)
        // a low wall round the edge of a roof
        auto parapet = [&](float cx, float cz, float bx, float bz, float y, V3 c) {
            if (!rich && bx < 7) return; V3 pc = c * 0.75f, tc = c * 0.55f;   // (its outer face and a band on top: 16 triangles)
            V3 o[4] = { V3(cx - bx, 0, cz - bz), V3(cx + bx, 0, cz - bz), V3(cx + bx, 0, cz + bz), V3(cx - bx, 0, cz + bz) };
            for (int k = 0; k < 4; k++) { V3 a = o[k], b = o[(k + 1) & 3], in = norm(V3(cx, 0, cz) - (a + b) * 0.5f) * 0.4f;
                S.quad(V3(b.x, y - 0.1f, b.z), V3(a.x, y - 0.1f, a.z), V3(a.x, y + 0.8f, a.z), V3(b.x, y + 0.8f, b.z), pc, 3);
                S.quad(V3(b.x, y + 0.8f, b.z), V3(a.x, y + 0.8f, a.z), V3(a.x, y + 0.8f, a.z) + in, V3(b.x, y + 0.8f, b.z) + in, tc, 3); } };
        // what stands on a roof: air-conditioning boxes, a stair and lift house, a water tank on legs, on tall towers a
        // mast with red warning lights, and now and then a helipad instead
        auto roof = [&](float cx, float cz, float bx, float bz, float y, bool tall, bool tank) {
            V3 steel(0.42f, 0.43f, 0.45f), dark(0.16f, 0.16f, 0.17f), red(1.0f, 0.06f, 0.03f);
            if (tall && bx >= 6.5f && br.f() < 0.22f) {   // a helipad: a dark square, a yellow ring and H, lights at the corners
                V3 pad(0.12f, 0.12f, 0.13f), yel(0.95f, 0.75f, 0.10f); float s = std::min(bx, bz) - 1.2f;
                S.box(cx, cz, s, s, 0, y, y + 0.12f, pad, 3, pad, 3); bo.roofJunk.insert(bo.roofJunk.end(), { cx, cz, s * 1.42f, y + 0.5f });   // (5.2.1 not a room on the helipad)
                for (int k = 0; k < 16; k++) { float a0 = k * 0.3927f, a1 = a0 + 0.3927f, r0 = s * 0.70f, r1 = s * 0.84f, yy = y + 0.14f;   // the ring: flat quads
                    S.quad(V3(cx + cosf(a0) * r0, yy, cz + sinf(a0) * r0), V3(cx + cosf(a0) * r1, yy, cz + sinf(a0) * r1), V3(cx + cosf(a1) * r1, yy, cz + sinf(a1) * r1), V3(cx + cosf(a1) * r0, yy, cz + sinf(a1) * r0), yel, 3); }
                S.box(cx - 1.4f, cz, 0.35f, 2.2f, 0, y + 0.12f, y + 0.17f, yel, 3, yel, 3); S.box(cx + 1.4f, cz, 0.35f, 2.2f, 0, y + 0.12f, y + 0.17f, yel, 3, yel, 3); S.box(cx, cz, 1.1f, 0.3f, 0, y + 0.12f, y + 0.17f, yel, 3, yel, 3);
                for (int k = 0; k < 4; k++) S.box(cx + (k & 1 ? s : -s) * 0.95f, cz + (k & 2 ? s : -s) * 0.95f, 0.15f, 0.15f, 0, y + 0.1f, y + 0.4f, V3(0.4f, 1.0f, 0.5f), 6, V3(0.4f, 1.0f, 0.5f), 6);
                return;
            }
            if (bx >= 5.5f && bz >= 5.5f && br.f() < 0.14f) { billboard(S, cx, cz, y, br.r(0, 6.283f), br); bo.roofJunk.insert(bo.roofJunk.end(), { cx, cz, 5.0f, y + 8 }); return; }   // 3.6.10.49 a Warden poster instead
            int n = 1 + (int)(br.f() * (rich ? 3.0f : 1.5f));
            for (int k = 0; k < n; k++) {   // air-conditioning: a grey box with a dark fan on top
                float ax = cx + br.r(-bx + 2, bx - 2), az = cz + br.r(-bz + 2, bz - 2), w = br.r(0.8f, 1.4f);
                S.box(ax, az, w, w * 0.7f, 0, y, y + 1.2f, steel, 3, steel * 0.8f, 3); bo.roofJunk.insert(bo.roofJunk.end(), { ax, az, w * 1.25f, y + 1.3f }); if (rich) S.box(ax, az, w * 0.5f, w * 0.5f, 0.785f, y + 1.2f, y + 1.28f, dark, 3, dark, 3);
            }
            if (br.f() < 0.6f) { float ax = cx + br.r(-bx + 2.5f, bx - 2.5f) * 0.5f, az = cz + br.r(-bz + 2.5f, bz - 2.5f) * 0.5f;   // the stair and lift house
                S.box(ax, az, 1.8f, 2.2f, 0, y, y + 3.0f, col * 0.8f, 3, col * 0.5f, 3); bo.roofJunk.insert(bo.roofJunk.end(), { ax, az, 2.9f, y + 3.0f }); }
            if (tank && (rich || br.f() < 0.3f)) {   // a water tank on four legs, with a cone for a lid
                float ax = cx + br.r(-bx + 2.5f, bx - 2.5f), az = cz + br.r(-bz + 2.5f, bz - 2.5f); V3 wood(0.42f, 0.28f, 0.17f); bo.roofJunk.insert(bo.roofJunk.end(), { ax, az, 1.7f, y + 5.0f });
                for (int k = 0; k < 4; k++) S.box(ax + (k & 1 ? 1.0f : -1.0f), az + (k & 2 ? 1.0f : -1.0f), 0.1f, 0.1f, 0, y, y + 1.6f, dark, 3, dark, 3);
                const int SG = rich ? 10 : 7; float rr = 1.45f, yb = y + 1.6f, yt = y + 4.0f;
                for (int k = 0; k < SG; k++) { float a0 = k * 6.2832f / SG, a1 = (k + 1) * 6.2832f / SG; V3 p0(ax + cosf(a0) * rr, 0, az + sinf(a0) * rr), p1(ax + cosf(a1) * rr, 0, az + sinf(a1) * rr);
                    S.quad(V3(p0.x, yb, p0.z), V3(p0.x, yt, p0.z), V3(p1.x, yt, p1.z), V3(p1.x, yb, p1.z), wood * (0.9f + 0.2f * (k & 1)), 3);
                    S.tri(V3(p0.x, yt, p0.z), V3(ax, yt + 0.9f, az), V3(p1.x, yt, p1.z), wood * 0.6f, 3); S.tri(V3(p0.x, yb, p0.z), V3(p1.x, yb, p1.z), V3(ax, yb, az), dark, 3); }
            }
            if (tall) {   // a mast, with red lights for aircraft
                float ax = cx + br.r(-bx + 2, bx - 2) * 0.4f, az = cz + br.r(-bz + 2, bz - 2) * 0.4f, mh = br.r(6, 13);
                S.box(ax, az, 0.12f, 0.12f, 0, y, y + mh, steel, 3, steel, 3); S.box(ax, az, 0.6f, 0.06f, 0, y + mh * 0.6f, y + mh * 0.6f + 0.1f, steel, 3, steel, 3);
                S.box(ax, az, 0.25f, 0.25f, 0, y + mh, y + mh + 0.45f, red, 6, red, 6); S.box(ax, az, 0.2f, 0.2f, 0, y + mh * 0.55f, y + mh * 0.55f + 0.35f, red, 6, red, 6);
            }
        };
        // the street front of the ground floor: a sign band (it glows at night) and an awning over the shop windows
        static const V3 AWN[6] = { {0.60f,0.10f,0.08f}, {0.08f,0.35f,0.18f}, {0.10f,0.20f,0.45f}, {0.75f,0.55f,0.10f}, {0.35f,0.12f,0.35f}, {0.85f,0.85f,0.82f} };
        static const V3 NEON[5] = { {1.0f,0.25f,0.55f}, {0.25f,0.85f,1.0f}, {1.0f,0.65f,0.15f}, {0.45f,1.0f,0.35f}, {0.85f,0.4f,1.0f} };
        auto front = [&](float cx, float cz, float bx, float bz, bool awnings) {
            for (int f = 0; f < 4; f++) { if (!street[f]) continue;
                V3 n(f == 0 ? 1.f : f == 1 ? -1.f : 0.f, 0, f == 2 ? 1.f : f == 3 ? -1.f : 0.f), along(n.z, 0, -n.x); float half = (f < 2 ? bz : bx) - 0.8f, out = f < 2 ? bx : bz;
                V3 c0 = V3(cx, 0, cz) + n * (out + 0.06f);
                V3 nc = NEON[(int)(br.f() * 4.99f)] * 0.32f, ac = AWN[(int)(br.f() * 5.99f)];
                S.quad(c0 - along * half + V3(0, gy + 3.55f, 0), c0 + along * half + V3(0, gy + 3.55f, 0), c0 + along * half + V3(0, gy + 4.25f, 0), c0 - along * half + V3(0, gy + 4.25f, 0), nc, 6);
                if (!awnings) continue;
                for (float s = -half + 0.3f; s < half - 1.0f; s += 3.4f) { float e = std::min(s + 3.0f, half - 0.3f); V3 a = c0 + along * s, b = c0 + along * e;   // one canvas a shop window, sloping out over the pavement
                    S.quad(a + V3(0, gy + 3.45f, 0), b + V3(0, gy + 3.45f, 0), b + n * 1.6f + V3(0, gy + 2.85f, 0), a + n * 1.6f + V3(0, gy + 2.85f, 0), ac, 3);
                    S.quad(a + n * 1.6f + V3(0, gy + 2.85f, 0), b + n * 1.6f + V3(0, gy + 2.85f, 0), b + n * 1.6f + V3(0, gy + 2.55f, 0), a + n * 1.6f + V3(0, gy + 2.55f, 0), ac * 0.8f, 3); }
            } };
        // balconies on the street side of a block of flats: a slab and a railing at every other window, every floor
        auto balconies = [&](float cx, float cz, float bx, float bz, float b1) {
            if (!rich) return; V3 sl(0.55f, 0.55f, 0.56f), rl(0.20f, 0.21f, 0.23f);
            for (int f = 0; f < 4; f++) { if (!street[f]) continue;
                V3 n(f == 0 ? 1.f : f == 1 ? -1.f : 0.f, 0, f == 2 ? 1.f : f == 3 ? -1.f : 0.f), along(n.z, 0, -n.x); float half = f < 2 ? bz : bx, out = f < 2 ? bx : bz;
                int bays = std::max(1, (int)roundf(2 * half / 3.4f)); float bw = 2 * half / bays;
                for (float yf = ref + 2 * FL; yf < b1 - 1.5f; yf += FL) for (int k = (int)(br.f() * 2); k < bays; k += 2) {
                    V3 c = V3(cx, yf, cz) + n * (out + 0.7f) + along * (-half + (k + 0.5f) * bw);
                    S.box(c.x, c.z, n.x != 0 ? 0.7f : bw * 0.42f, n.z != 0 ? 0.7f : bw * 0.42f, 0, yf - 0.15f, yf + 0.02f, sl, 3, sl, 3);
                    V3 o = c + n * 0.68f, s0 = along * (bw * 0.42f);
                    S.quad(o - s0, o + s0, o + s0 + V3(0, 1.0f, 0), o - s0 + V3(0, 1.0f, 0), rl, 3);
                } } };
        // ---- 3.6.10.62 architecture (the user: the buildings need to look a lot better architecturally, on the 360 and the
        // PC). The walls had no relief and every top was a flat line: now a stone base, a band over the shops, bands up an
        // older building every few floors, corner pilasters, a cornice that throws a shadow; mansard roofs with dormers;
        // crowns on the towers; fins and spandrels on the glass. All geometry, so both platforms (the 360 a little less:
        // rich). Bands sit on the floor lines (FL), so the window shader's rows stay between them
        V3 stoneBase = col * 0.55f + V3(0.36f, 0.35f, 0.33f) * 0.45f;
        // a band round a block: only a ring outside the wall, its face, its top and an underside (dark: the shadow line).
        // (3.6.10.63 the user: roof tops flickering on the 360. These were whole boxes, so the cornice's lid lay over the
        // entire roof 6 cm above it, and a crown's ledge lid sat level with its step's roof: on the 360's coarser depth
        // the two fought. A ring covers nothing of the roof, and a thin band (a spandrel) is just its face)
        auto ledge = [&](float cx, float cz, float bx, float bz, float ya, float yb, float out, V3 c, unsigned leave = 0) {   // (leave: 3.9.5 faces left out)
            float ox = bx + out, oz = bz + out; V3 in[4], ot[4]; float ix[4] = { -bx, bx, bx, -bx }, iz[4] = { -bz, -bz, bz, bz }, sx[4] = { -ox, ox, ox, -ox }, sz[4] = { -oz, -oz, oz, oz };
            for (int k = 0; k < 4; k++) { in[k] = V3(cx + ix[k], 0, cz + iz[k]); ot[k] = V3(cx + sx[k], 0, cz + sz[k]); }
            auto at = [](V3 v, float y) { return V3(v.x, y, v.z); };
            for (int k = 0; k < 4; k++) { int j = (k + 1) & 3; if (leave >> k & 1) continue;
                S.quad(at(ot[j], ya), at(ot[k], ya), at(ot[k], yb), at(ot[j], yb), c, 3);
                if (out < 0.12f) continue;
                S.quad(at(in[k], yb), at(in[j], yb), at(ot[j], yb), at(ot[k], yb), c * 0.92f, 3);
                S.quad(at(ot[k], ya), at(ot[j], ya), at(in[j], ya), at(in[k], ya), c * 0.45f, 3); } };
        auto relief = [&](float cx, float cz, float bx, float bz, float b0, float b1, V3 c, int old, bool base, bool cornice) {
            V3 st = c * 0.5f + stoneBase * 0.5f;
            if (base) ledge(cx, cz, bx, bz, y0, gy + 0.85f, 0.14f, stoneBase * 0.8f, bo.shopFaces);   // the base, darker stone (3.9.5 not across the shops: it ran through their doors, the user)
            if (b0 <= gy + 0.5f && b1 > ref + FL + 1.5f) ledge(cx, cz, bx, bz, ref + FL - 0.2f, ref + FL + 0.12f, 0.18f, st);   // the band over the shops
            if (old) for (float y = ref + FL * 4; y < b1 - FL * 1.5f; y += FL * (rich ? 3 : 6)) ledge(cx, cz, bx, bz, y - 0.1f, y + 0.06f, 0.09f, st);
            if (old) for (int k = 0; k < 4; k++) S.box(cx + (k & 1 ? bx : -bx), cz + (k & 2 ? bz : -bz), 0.42f, 0.42f, 0, std::max(b0, gy + 0.85f), b1 - 0.35f, st * 0.95f, 3, st, 3);   // pilasters at the corners
            if (cornice) { ledge(cx, cz, bx, bz, b1 - 0.6f, b1 - 0.28f, 0.26f, st); ledge(cx, cz, bx, bz, b1 - 0.28f, b1 + 0.06f, 0.55f, st * 1.06f); } };
        // a mansard: the top floor sloping back under a darker roof, dormers through it on the street sides
        auto mansard = [&](float cx, float cz, float bx, float bz, float b, float h, V3 rc) {
            bo.roofJunk.insert(bo.roofJunk.end(), { cx, cz, bx + bz, b + h + 2 });   // (5.2.1 a sloped roof: no room on it)
            float in = 1.3f; V3 lo[4] = { V3(cx - bx, b, cz - bz), V3(cx + bx, b, cz - bz), V3(cx + bx, b, cz + bz), V3(cx - bx, b, cz + bz) };
            V3 hi[4] = { V3(cx - bx + in, b + h, cz - bz + in), V3(cx + bx - in, b + h, cz - bz + in), V3(cx + bx - in, b + h, cz + bz - in), V3(cx - bx + in, b + h, cz + bz - in) };
            for (int k = 0; k < 4; k++) bo.mb.quad(lo[(k + 1) & 3], lo[k], hi[k], hi[(k + 1) & 3], rc, 3);
            bo.mb.quad(hi[0], hi[3], hi[2], hi[1], rc * 0.8f, 3); bo.box(cx, cz, bx - 0.6f, bz - 0.6f, 0, b, b + h * 0.7f);
            for (int f = 0; f < 4; f++) { if (!street[f]) continue;
                V3 n(f == 0 ? 1.f : f == 1 ? -1.f : 0.f, 0, f == 2 ? 1.f : f == 3 ? -1.f : 0.f), along(n.z, 0, -n.x); float half = f < 2 ? bz : bx, out = f < 2 ? bx : bz;
                int bays = std::max(1, (int)roundf(2 * half / 3.4f)); float bw = 2 * half / bays;
                for (int k = 0; k < bays; k += rich ? 1 : 2) { V3 c = V3(cx, 0, cz) + n * (out - in * 0.55f) + along * (-half + (k + 0.5f) * bw);   // a dormer: a little box with its own window and a gable
                    float dw = 0.75f, yb = b + 0.35f, yt = b + h * 0.72f;
                    bo.mb.box(c.x, c.z, n.x != 0 ? in * 0.55f : dw, n.z != 0 ? in * 0.55f : dw, 0, yb, yt, col * 1.05f, 3, rc, 3);
                    V3 wc = c + n * (in * 0.55f + 0.06f); S.quad(wc - along * 0.5f + V3(0, yb + 0.25f, 0), wc + along * 0.5f + V3(0, yb + 0.25f, 0), wc + along * 0.5f + V3(0, yt - 0.25f, 0), wc - along * 0.5f + V3(0, yt - 0.25f, 0), V3(0.05f, 0.06f, 0.08f), 3);   // (3.6.10.63 the glass and gable 6 cm proud of the dormer, not 1: on the 360 it flickered)
                    S.tri(wc - along * (dw + 0.1f) + V3(0, yt, 0), wc + along * (dw + 0.1f) + V3(0, yt, 0), wc + V3(0, yt + 0.6f, 0), rc * 0.9f, 3); } } };
        // a tower's crown: a pyramid cap, a lantern under a spire, or a stepped top
        auto crown = [&](float cx, float cz, float bx, float bz, float b, V3 c) {
            bo.roofJunk.insert(bo.roofJunk.end(), { cx, cz, bx + bz, b + 8 });   // (5.2.1 a crown: no room in it)
            float r = br.f(); V3 dk = c * 0.55f, cop(0.30f, 0.50f, 0.42f);
            if (r < 0.34f) {   // a pyramid, copper gone green
                V3 o[4] = { V3(cx - bx, b, cz - bz), V3(cx + bx, b, cz - bz), V3(cx + bx, b, cz + bz), V3(cx - bx, b, cz + bz) }; V3 t(cx, b + std::min(bx, bz) * 1.1f, cz);
                for (int k = 0; k < 4; k++) bo.mb.tri(o[(k + 1) & 3], o[k], t, cop * (0.85f + 0.1f * (k & 1)), 3);
                S.box(cx, cz, 0.12f, 0.12f, 0, t.y, t.y + 4, dk, 3, dk, 3);
            } else if (r < 0.67f) {   // a lantern: a lit glass box, a spire over it
                float s = std::min(bx, bz) * 0.45f; bo.mb.box(cx, cz, s, s, 0, b, b + 5, V3(1.0f, 0.85f, 0.55f), 6, dk, 3);
                for (int k = 0; k < 4; k++) S.box(cx + (k & 1 ? s : -s), cz + (k & 2 ? s : -s), 0.25f, 0.25f, 0, b, b + 5.2f, c * 0.8f, 3, c * 0.8f, 3);
                bo.mb.box(cx, cz, s + 0.4f, s + 0.4f, 0, b + 4.95f, b + 5.6f, c * 0.8f, 3, dk, 3);   // (each part sunk a little into the one below: no two faces level)
                V3 o[4] = { V3(cx - s, b + 5.6f, cz - s), V3(cx + s, b + 5.6f, cz - s), V3(cx + s, b + 5.6f, cz + s), V3(cx - s, b + 5.6f, cz + s) }; V3 t(cx, b + 5.6f + s * 4.0f, cz);
                for (int k = 0; k < 4; k++) bo.mb.tri(o[(k + 1) & 3], o[k], t, dk * (0.9f + 0.15f * (k & 1)), 3);
            } else {   // stepped back in three rings
                for (int k = 0; k < 3; k++) { float sx = bx * (0.8f - 0.2f * k), sz = bz * (0.8f - 0.2f * k); bo.mb.box(cx, cz, sx, sz, 0, b + k * 2.2f - 0.05f, b + (k + 1) * 2.2f, c * (1.02f + 0.04f * k), 3, dk, 3); ledge(cx, cz, sx, sz, b + (k + 1) * 2.2f - 0.25f, b + (k + 1) * 2.2f, 0.25f, c * 0.8f); }
            } };
        // a glass tower's skin: thin fins up each face at every bay, a spandrel band at every floor (rich: the 360 every other)
        auto glassSkin = [&](float cx, float cz, float bx, float bz, float b0, float b1, V3 gc) {
            V3 fin = gc * 0.5f + V3(0.55f, 0.57f, 0.60f) * 0.5f;
            for (int f = 0; f < 4; f++) { V3 n(f == 0 ? 1.f : f == 1 ? -1.f : 0.f, 0, f == 2 ? 1.f : f == 3 ? -1.f : 0.f), along(n.z, 0, -n.x); float half = f < 2 ? bz : bx, out = f < 2 ? bx : bz;
                int bays = std::max(1, (int)roundf(2 * half / 3.4f)); float bw = 2 * half / bays;
                for (int k = 0; k <= bays; k += rich ? 1 : 2) { V3 c = V3(cx, 0, cz) + n * (out + 0.18f) + along * (-half + k * bw);
                    S.box(c.x, c.z, n.x != 0 ? 0.18f : 0.07f, n.z != 0 ? 0.18f : 0.07f, 0, b0 - 0.05f, b1, fin, 3, fin, 3); } }
            for (float y = ref + FL; y < b1 - 0.5f; y += FL * (rich ? 1 : 2)) ledge(cx, cz, bx, bz, y - 0.32f, y + 0.08f, 0.06f, gc * 0.7f); };
        switch (kind) {
        case B_SETBACK: {   // two or three tiers, each stepped in from the one below
            int nt = ht > 45 ? 3 : 2; float t1 = ref + roundf((ht * (nt == 3 ? 0.45f : 0.55f)) / FL) * FL, t2 = nt == 3 ? ref + roundf(ht * 0.75f / FL) * FL : top;
            block(x, z, hx, hz, y0, t1, col, 1); parapet(x, z, hx, hz, t1, col); roof(x, z, hx, hz, t1, false, false); relief(x, z, hx, hz, y0, t1, col, 1, true, true);
            block(x, z, hx - 2.2f, hz - 2.2f, t1, t2, col * 1.04f, 1); relief(x, z, hx - 2.2f, hz - 2.2f, t1, t2, col * 1.04f, 0, false, true);
            if (nt == 3) { parapet(x, z, hx - 2.2f, hz - 2.2f, t2, col); block(x, z, hx - 4.4f, hz - 4.4f, t2, top, col * 1.08f, 1); relief(x, z, hx - 4.4f, hz - 4.4f, t2, top, col * 1.08f, 0, false, true);
                if (br.f() < 0.6f) crown(x, z, hx - 4.4f, hz - 4.4f, top - 0.05f, col); else roof(x, z, hx - 4.4f, hz - 4.4f, top, true, false); }
            else if (br.f() < 0.5f) crown(x, z, hx - 2.2f, hz - 2.2f, top - 0.05f, col); else roof(x, z, hx - 2.2f, hz - 2.2f, top, true, false);
            front(x, z, hx, hz, true); break; }
        case B_PODIUM: {   // three floors of shops filling the lot, an office tower set back on top
            float p = ref + 3 * FL; block(x, z, hx, hz, y0, p, col * 0.9f, 1); parapet(x, z, hx, hz, p, col * 0.9f); roof(x, z, hx, hz, p, false, false); relief(x, z, hx, hz, y0, p, col * 0.9f, 1, true, true);
            bool glassT = br.f() < 0.5f; V3 tc = glassT ? V3(0.24f, 0.31f, 0.38f) : col; block(x, z, hx - 3.2f, hz - 3.2f, p, top, tc, glassT ? 2.4f : 1.0f);
            if (glassT) glassSkin(x, z, hx - 3.2f, hz - 3.2f, p, top, tc); else relief(x, z, hx - 3.2f, hz - 3.2f, p, top, tc, 0, false, true);
            parapet(x, z, hx - 3.2f, hz - 3.2f, top, tc); roof(x, z, hx - 3.2f, hz - 3.2f, top, ht > 38, false); front(x, z, hx, hz, true); break; }
        case B_GLASS: {   // an office block: blue-grey glass in close-set strips, a lighter crown, a canopy over the door
            V3 gc = V3(0.22f, 0.30f, 0.38f) * br.r(0.85f, 1.15f); block(x, z, hx, hz, y0, top, gc, 2.4f); glassSkin(x, z, hx, hz, y0 + (gy - y0), top - 1.4f, gc); ledge(x, z, hx, hz, y0, gy + 0.9f, 0.16f, V3(0.32f, 0.33f, 0.35f));
            bo.mb.box(x, z, hx + 0.12f, hz + 0.12f, 0, top - 1.4f, top + 0.4f, gc * 1.6f, 3, gc * 0.8f, 3);
            roof(x, z, hx - 0.5f, hz - 0.5f, top + 0.4f, ht > 38, false); front(x, z, hx, hz, false);
            for (int f = 0; f < 4; f++) if (street[f]) { V3 n(f == 0 ? 1.f : f == 1 ? -1.f : 0.f, 0, f == 2 ? 1.f : f == 3 ? -1.f : 0.f); V3 c = V3(x, 0, z) + n * ((f < 2 ? hx : hz) + 1.2f);
                S.box(c.x, c.z, n.x != 0 ? 1.2f : 3.0f, n.z != 0 ? 1.2f : 3.0f, 0, gy + 3.2f, gy + 3.45f, V3(0.75f, 0.76f, 0.78f), 3, V3(0.6f, 0.6f, 0.62f), 3); break; }
            break; }
        case B_ROUND: {   // a round tower of glass on a square plinth
            float rr = std::min(hx, hz) - 0.4f, p = ref + 2 * FL; block(x, z, hx, hz, y0, p, col * 0.85f, 1); parapet(x, z, hx, hz, p, col * 0.85f);
            int nw = std::max(12, (int)roundf(6.2832f * rr / 3.4f)); V3 gc = V3(0.26f, 0.33f, 0.40f) * br.r(0.9f, 1.1f);
            for (int k = 0; k < nw; k++) { float a0 = k * 6.2832f / nw, a1 = (k + 1) * 6.2832f / nw; V3 q0(x + cosf(a0) * rr, 0, z + sinf(a0) * rr), q1(x + cosf(a1) * rr, 0, z + sinf(a1) * rr);
                bo.mb.quad(V3(q1.x, p, q1.z), V3(q0.x, p, q0.z), V3(q0.x, top, q0.z), V3(q1.x, top, q1.z), gc, 2, (k + 1) * 3.4f, (p - ref) * vs, k * 3.4f, (top - ref) * vs);
                bo.mb.tri(V3(q0.x, top, q0.z), V3(x, top, z), V3(q1.x, top, q1.z), gc * 0.5f, 3); }
            bo.box(x, z, rr * 0.8f, rr * 0.8f, 0, y0, top); roof(x, z, rr * 0.6f, rr * 0.6f, top, true, false); front(x, z, hx, hz, true); break; }
        case B_FLATS: {   // a block of flats: brick, balconies on the street, a water tank on the roof, shops on the ground floor half the time
            V3 bc = col * 0.6f + V3(0.30f, 0.14f, 0.09f) * (br.f() < 0.6f ? 1.0f : 0.4f);
            bool man = top - gy < 26 && br.f() < 0.45f; float tb = man ? top - FL : top;
            if (!man && hx > 9 && hz > 9 && br.f() < 0.4f) {   // an L: the street wing full height, the back wing lower
                bool ax = br.f() < 0.5f; float wx = ax ? hx : hx * 0.5f, wz = ax ? hz * 0.5f : hz, ox = ax ? 0 : (br.f() < 0.5f ? hx * 0.5f : -hx * 0.5f), oz = ax ? (br.f() < 0.5f ? hz * 0.5f : -hz * 0.5f) : 0;
                float back = ref + std::max(2.0f, roundf((top - ref) * 0.6f / FL)) * FL; block(x, z, hx, hz, y0, back, bc, 1); relief(x, z, hx, hz, y0, back, bc, 1, true, true); roof(x, z, hx, hz, back, false, true);
                block(x + ox, z + oz, wx, wz, back, top, bc, 1); relief(x + ox, z + oz, wx, wz, back, top, bc, 1, false, true); parapet(x + ox, z + oz, wx, wz, top, bc);
            } else {
                block(x, z, hx, hz, y0, tb, bc, 1); relief(x, z, hx, hz, y0, tb, bc, 1, true, !man);
                if (man) mansard(x, z, hx, hz, tb, FL + 0.8f, V3(0.24f, 0.25f, 0.28f)); else { parapet(x, z, hx, hz, top, bc); roof(x, z, hx, hz, top, false, true); }
            }
            balconies(x, z, hx, hz, tb); front(x, z, hx, hz, br.f() < 0.5f); break; }
        case B_SHED: {   // a warehouse by the water: low, plain walls, big roller doors, a sawtooth roof with skylights
            top = mx + std::min(std::max(ht, 7.0f), 11.0f); V3 wc = col * 0.5f + V3(0.20f, 0.21f, 0.22f), door(0.30f, 0.31f, 0.33f), sky(0.45f, 0.62f, 0.72f);
            bo.mb.box(x, z, hx, hz, 0, y0, top, wc, 3, wc * 0.6f, 3); bo.box(x, z, hx, hz, 0, y0, top);
            for (int f = 0; f < 4; f++) if (street[f] || f == 0) { V3 n(f == 0 ? 1.f : f == 1 ? -1.f : 0.f, 0, f == 2 ? 1.f : f == 3 ? -1.f : 0.f), along(n.z, 0, -n.x); V3 c = V3(x, 0, z) + n * ((f < 2 ? hx : hz) + 0.05f);
                for (int k = -1; k <= 1; k += 2) { V3 dc2 = c + along * (k * 4.0f); S.quad(dc2 - along * 2.0f + V3(0, gy, 0), dc2 + along * 2.0f + V3(0, gy, 0), dc2 + along * 2.0f + V3(0, gy + 4.6f, 0), dc2 - along * 2.0f + V3(0, gy + 4.6f, 0), door, 3); } }
            for (int k = 0; k < 3; k++) { float zz = z - hz + (k + 0.5f) * (2 * hz / 3), w = hz / 3;   // the teeth of the roof, glass on the north side
                V3 a(x - hx, top, zz - w), b(x + hx, top, zz - w), c(x + hx, top + 2.2f, zz + w), d(x - hx, top + 2.2f, zz + w), e(x + hx, top, zz + w), g(x - hx, top, zz + w);
                bo.mb.quad(a, b, c, d, wc * 0.7f, 3); bo.mb.quad(g, e, c, d, sky, 3); bo.mb.tri(a, d, g, wc * 0.6f, 3); bo.mb.tri(b, e, c, wc * 0.6f, 3); }
            break; }
        default: {   // a plain block (out of town: a smaller one, often with a water tank)
            bool man = ct && top - gy < 24 && br.f() < 0.35f; float tb = man ? top - FL : top;
            block(x, z, hx, hz, y0, tb, col, 1); relief(x, z, hx, hz, y0, tb, col, ct && top - gy < 30 ? 1 : 0, ct, ct && !man);
            if (man) mansard(x, z, hx, hz, tb, FL + 0.8f, V3(0.26f, 0.27f, 0.30f));
            else { parapet(x, z, hx, hz, top, col); if (ct && ht > 40 && br.f() < 0.5f) crown(x, z, hx, hz, top - 0.05f, col); else roof(x, z, hx, hz, top, ct && ht > 40, !ct || br.f() < 0.3f); }
            if (ct) front(x, z, hx, hz, br.f() < 0.6f); break; }
        }
#ifdef FCF_XENOS_CULL
        bo.mb.cellTag = oldTag; bo.small.cellTag = oldSmall;
#endif
    }
    int bldTris = 0;   // (3.6.10.62)
    uint64_t buildT0 = 0; float buildMs = 0; unsigned buildSum = 0, propSum = 0;   // (3.1 how long the last build took; a checksum of its ground: tests)
    // 3.6.4 how long each part of the last build took, for the load log (combat.h logLoad)
    struct LoadMark { const char* name; uint64_t t; }; std::vector<LoadMark> loadMarks;
    void lmark(const char* name) { loadMarks.push_back({ name, prof::now() }); phaseAt.push_back({ name, (unsigned)mb.idx.size() }); }
    // 3.9.12 the collision probe (--colprobe): the props' triangles kept after the build, with where each phase of it began
    int colProps = 0; struct PhaseAt { const char* name; unsigned idx; }; std::vector<PhaseAt> phaseAt; bool keepProps = false; MB keptProps;
    void build(int id_) {
        if (!deferGPU) { if (worldBuildGuard) worldBuildGuard(); preview = false; stopFlag = nullptr; }   // (on the main thread: always the full map)   // (two builds never at once: the static caches and the job pool are shared)
        pendingUp.clear(); pendingAt = 0; pendingH = false; pendingHRow = 0;   // (3.6.6 a stopped build's uploads were kept and done with the next one's: wasted time at every handover after a flick)
        loadMarks.clear(); phaseAt.clear(); lmark("start");
        id = id_; gen = ++worldBuilds; def = &TRACKS[id]; rng.s = def->seed * 7919u + 17; mb = MB(); space = def->space && !flat; hasSlime = false; hasPlanet = false; hasUfo = false; for (int& k : kinds) k = 0;
        lmark("heights");
        tidyTown();
        clearDyn(); g_interiorShops = 0; for (float& q : g_interiorAt) q = 0; ladders.clear(); roofRooms.clear(); walkUps.clear(); lifts.clear(); shopWays.clear(); shafts.clear(); treeList.clear(); twrs.clear(); towerSpots.clear(); towerStock.clear(); hulls.clear(); tboxes.clear(); hullAt.clear(); hgrid.clear(); skyWalks = 0; zones.clear();   /* (5.4.1 the rooms on the roofs too: kept from the last world, the battle royale put stash boxes in the sky where its buildings had been, and the cap of 40 left the new world without its own) */   /* (4.5 the ladders too: a world built again kept the last one's, invisible ladders to climb where none stood) */ idoors.clear(); iswitches.clear(); iprops.clear(); boxes.clear(); ctDyn.clear(); ctris.clear(); ctGrid.clear(); ctBuilt = (size_t)-1; lots.clear(); neon.clear(); shopMb = MB(); glassMb = MB(); shopRooms = 0; facMb = MB(); facCells.clear(); for (float& q : shopSpot) q = 0; ramps.clear(); keys.clear(); recipes.clear(); jumpObs.clear(); excl.clear(); ts.clear(); keyStreet.clear(); keyLot.clear(); smallMode = false; for (auto& g : grid) g.clear();
#ifdef FCF_XENOS_CULL
        for (auto& c : worldCells) c = WorldCell();
#endif
        smallMb = MB();
        h.assign(GN * GN, 0); hr.assign(GN * GN, 0); rd.assign(GN * GN, 999); rdi.assign(GN * GN, -1);
        buildT0 = plat::ticks();
        jobs::parallelFor(GN, 8, [&](int j0, int j1) { for (int j = j0; j < j1; j++) for (int i = 0; i < GN; i++) h[j * GN + i] = baseHeight(-HALF + i * CELL, -HALF + j * CELL); });   // (3.1 the island's shape, a band of rows a job)
        lmark("centre line");
        // --- centre line: closed Catmull-Rom, resampled at 1 m ---
        std::vector<V3> dense; int m = (int)def->ctrl.size() / 2;
        auto C = [&](int k) { k = ((k % m) + m) % m; return V3(def->ctrl[k * 2], 0, def->ctrl[k * 2 + 1]); };
        for (int i = 0; i < m; i++) { V3 p0 = C(i - 1), p1 = C(i), p2 = C(i + 1), p3 = C(i + 2);
            for (int k = 0; k < 60; k++) { float t = k / 60.f, t2 = t * t, t3 = t2 * t;
                dense.push_back((p1 * 2 + (p2 - p0) * t + (p0 * 2 - p1 * 5 + p2 * 4 - p3) * t2 + (p1 * 3 - p0 - p2 * 3 + p3) * t3) * 0.5f); } }
        float L = 0; for (size_t i = 0; i < dense.size(); i++) L += len(dense[(i + 1) % dense.size()] - dense[i]);
        n = (int)L; float step = L / n, acc = 0; size_t di = 0; ts.resize(n);
        for (int i = 0; i < n; i++) {
            float target = i * step;
            while (true) {
                float sl = len(dense[(di + 1) % dense.size()] - dense[di]);
                if (acc + sl >= target || di + 1 >= dense.size()) {
                    float t = sl > 0 ? clampf((target - acc) / sl, 0, 1) : 0;
                    V3 p = dense[di] + (dense[(di + 1) % dense.size()] - dense[di]) * t;
                    ts[i].x = p.x;
                    ts[i].z = p.z;
                    if (def->water) {   // (3.6.10.66 the channel's width here, from the road points either side (chanW), eased between them)
                        float cp = (di + t) / 60.0f; int k0 = (int)cp % m, k1 = (k0 + 1) % m; float u = cp - floorf(cp);
                        auto cw = [&](int k) { return k < (int)def->chanW.size() && def->chanW[k] > 0 ? def->chanW[k] : CHAN_HW; };
                        if (i == 0) chanHW.assign(n, CHAN_HW); chanHW[i] = cw(k0) + (cw(k1) - cw(k0)) * u * u * (3 - 2 * u);
                    }
                    break;
                }
                acc += sl;
                di++;
            }
        }
        for (int i = 0; i < n; i++) {
            const TS &a = ts[(i + n - 1) % n], &b = ts[(i + 1) % n];
            V3 t = norm(V3(b.x - a.x, 0, b.z - a.z));
            ts[i].tx = t.x;
            ts[i].tz = t.z;
            ts[i].y = space ? SPACE_Y + 6 * sinf(3 * atan2f(ts[i].z, ts[i].x) + 0.4f) + 3.5f * sinf(7 * atan2f(ts[i].z, ts[i].x) + 1.3f)
                            : def->water ? 0.0f : std::max(H(ts[i].x, ts[i].z), 2.2f);   // (3.6.10.36 a water track: the line is the sea's surface)
        }
        for (int pass = 0; pass < 3; pass++) { std::vector<float> y(n); for (int i = 0; i < n; i++) { float s = 0; for (int k = -5; k <= 5; k++) s += ts[(i + k + n) % n].y; y[i] = s / 11; } for (int i = 0; i < n; i++) ts[i].y = y[i]; }
        for (int i = 0; i < n; i++) { const TS& a = ts[(i + n - 6) % n], & b = ts[(i + 6) % n]; ts[i].curv = fabsf(wrapPi(atan2f(b.tx, b.tz) - atan2f(a.tx, a.tz))) / 12; }
#ifdef FCF_XENOS_CULL
        for (const TS& s : ts) for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
            int c = worldCell(s.x + dx * 8.0f, s.z + dz * 8.0f); worldCells[c].road = true;
        }
#endif
        if (space) spaceGeometry(); else {
        // --- crossings: where the road meets itself, the later pass climbs over the earlier one on a bridge ---
        cross.clear();
        for (int i = 0; i < n; i++) for (int j = i + 150; j < n; j++) {
            if (j - i > n - 150) break;
            float ex = ts[j].x - ts[i].x, ez = ts[j].z - ts[i].z, dd = sqrtf(ex * ex + ez * ez); if (dd > 3) { j += (int)dd - 3; continue; }
            const TS& a = ts[i], & b = ts[(i + 1) % n], & c = ts[j], & d = ts[(j + 1) % n];
            float rx = b.x - a.x, rz = b.z - a.z, sx = d.x - c.x, sz = d.z - c.z, den = rx * sz - rz * sx; if (fabsf(den) < 1e-6f) continue;
            float t = ((c.x - a.x) * sz - (c.z - a.z) * sx) / den, u = ((c.x - a.x) * rz - (c.z - a.z) * rx) / den;
            if (t >= 0 && t < 1 && u >= 0 && u < 1) cross.push_back(j);
        }
        for (int j : cross) for (int d = -BR_LW; d <= BR_LW; d++) { TS& s = ts[(j + d + n) % n]; s.y += BR_LIFT * (0.5f + 0.5f * cosf((float)M_PI * d / BR_LW)); if (abs(d) <= BR_SPAN) s.br = true; }
        applyTunnel();
        if (!def->islands.empty())   // islands: no buildings over the tunnels' land ends (the Wardens walk over them, along the road's line)
            for (const Tun& tn : tuns) for (int i = tn.a; i <= tn.b; i += 8) addExcl(ts[i].x, ts[i].z, 40);
        if (preview && !ts.empty()) { pvX = ts[0].x; pvZ = ts[0].z; }
        if (stopNow()) return;
        lmark("branches");
        buildBranches(); applyBranchTunnels();
        lmark("courses"); buildCourses();   // (5.0 race 2 and race 3, before the road stamp: they are roads too)
        lmark("road stamp");
        // --- stamp the road into the height field (bridge decks are not ground: they only count for "how far is the road") ---
        std::vector<float> by(GN * GN, 0), rdh(GN * GN, 999); const int R = (int)(76 / CELL);
        std::vector<const TS*> all; for (const TS& t : ts) all.push_back(&t); for (const Branch& br : brs) for (const TS& t : br.ts) all.push_back(&t);
        std::vector<int> allCode; for (int i = 0; i < n; i++) allCode.push_back(i); for (int b = 0; b < (int)brs.size(); b++) for (int i = 0; i < (int)brs[b].ts.size(); i++) allCode.push_back((b + 1) * 1000000 + i);
        std::vector<float> tubeY(GN * GN, 0), tubeD(GN * GN, 999);   // the tunnel: its floor is dug (and under the sea, banked up) to the road, nothing more
        std::vector<int> rdhK(GN * GN, 0x7fffffff), tubeK(GN * GN, 0x7fffffff);   // (3.2 which sample set rdh / tubeD: a tie goes to the earlier, as when they were taken in order)
        jobs::parallelFor(GN, 16, [&](int jA, int jB) {   // (3.1 a band of rows a job)
        // 3.2 every 8th sample first, then the rest: the first pass finds each square's nearest roughly, so in the second
        // most squares are passed over four at a time (below). The winner of each square is the nearest sample, the
        // earlier on a tie, so the order taken doesn't change a byte
        for (int pass = 0; pass < 2; pass++)
        for (size_t k = 0; k < all.size(); k++) {   // the loop, then the alternate routes
            if (((k & 7) == 0) != (pass == 0)) continue;
            const TS& sk = *all[k];
            int ci = (int)((sk.x + HALF) / CELL), cj = (int)((sk.z + HALF) / CELL);
            auto cellAt = [&](int i, int j) {   // the exact test: this square against this sample
                float dx = -HALF + i * CELL - sk.x, dz = -HALF + j * CELL - sk.z, d = sqrtf(dx * dx + dz * dz);
                const int q = j * GN + i, kk = (int)k;
                if (d < rd[q]) rd[q] = d;
                if (sk.tun) { if (d < tubeD[q] || (d == tubeD[q] && kk < tubeK[q])) { tubeD[q] = d; tubeY[q] = sk.y; tubeK[q] = kk; } }
                else if (!sk.br && (d < rdh[q] || (d == rdh[q] && kk < rdhK[q]))) { rdh[q] = d; by[q] = sk.y; rdi[q] = allCode[k]; rdhK[q] = kk; }
            };
            const int i0 = std::max(0, ci - R), i1 = std::min(GN - 1, ci + R);
            // 3.2 four squares at a time: their squared distance (no square root) against the nearest so far, with a
            // little to spare; only a square this sample might be nearer to gets the exact test above. Most get none (a
            // nearer sample came first), so the world is the same bytes as testing every square exactly
            const std::vector<float>& near = sk.tun ? tubeD : sk.br ? rd : rdh;   // (rd <= rdh and rd <= tubeD everywhere, so this one decides)
            for (int j = std::max(jA, cj - R); j <= std::min(jB - 1, cj + R); j++) {
                int i = i0;
                if (simdOn) {
                    const float dz = -HALF + j * CELL - sk.z; const F4 dz2 = splatF(dz * dz), x0 = splatF(-HALF - sk.x), cell = splatF(CELL), one = splatF(1.0001f), eps = splatF(1e-3f);
                    for (; i + 3 <= i1; i += 4) {
                        F4 dx = x0 + toF(I4{ i, i + 1, i + 2, i + 3 }) * cell, d2 = dx * dx + dz2, t; memcpy(&t, &near[j * GN + i], sizeof t);
                        I4 m = (I4)(d2 <= t * t * one + eps);
                        if (m[0] | m[1] | m[2] | m[3]) for (int q = 0; q < 4; q++) if (m[q]) cellAt(i + q, j);
                    }
                }
                for (; i <= i1; i++) cellAt(i, j);
            }
        } });
        if (!def->water) chanHW.clear();
        // 5.0 the courses' own grids: for every ground node within 20 m of a course, how far and which sample; its height
        std::vector<float> cby; crd.clear(); crdi.clear();
        if (!crs.empty()) { crd.assign(GN * GN, 999); crdi.assign(GN * GN, -1); cby.assign(GN * GN, 0); const int RC = (int)(20 / CELL) + 1;
            for (int c = 0; c < (int)crs.size(); c++) for (int k = 0; k < (int)crs[c].ts.size(); k++) { const TS& sk = crs[c].ts[k]; int ci = (int)((sk.x + HALF) / CELL), cj = (int)((sk.z + HALF) / CELL);
                for (int j = std::max(0, cj - RC); j <= std::min(GN - 1, cj + RC); j++) for (int i = std::max(0, ci - RC); i <= std::min(GN - 1, ci + RC); i++) { float dx = -HALF + i * CELL - sk.x, dz = -HALF + j * CELL - sk.z, d = sqrtf(dx * dx + dz * dz); int q = j * GN + i; if (d < crd[q]) { crd[q] = d; crdi[q] = (100 + c) * 1000000 + k; cby[q] = sk.y; } } } }
        for (int q = 0; q < GN * GN; q++) {
            if (def->water) { int c = rdi[q]; float cw = c >= 0 && c < (int)chanHW.size() ? chanHW[c] : CHAN_HW;   // (3.6.10.66 the channel as wide here as chanW says, its banks 31.5 m on)
                if (rdh[q] < cw + 31.5f) h[q] = lerpf(h[q], std::min(h[q], -WATER_DEPTH), 1 - smooth(cw, cw + 31.5f, rdh[q])); }
            else if (rdh[q] < ROADW + 34) h[q] = lerpf(h[q], by[q], 1 - smooth(ROADW + 2.5f, ROADW + 34, rdh[q]));   // (3.6.10.36 a water track: dug under the sea, never raised)
            if (!def->shoals.empty()) {   // 3.6.10.66 shoals: the seabed raised to their depth (never land lowered), a reef lumpy, rocks with peaks out of the water
                const float x = -HALF + (q % GN) * CELL, z = -HALF + (q / GN) * CELL;
                for (size_t k = 0; k + 6 < def->shoals.size(); k += 7) { const float* s = &def->shoals[k];
                    float ca = cosf(s[3]), sa = sinf(s[3]), dx = x - s[0], dz = z - s[1], along = dx * sa + dz * ca, across = dx * ca - dz * sa;
                    float o = std::max(0.0f, fabsf(along) - s[2] * 0.5f), dist = sqrtf(o * o + across * across); if (dist > s[4]) continue;
                    float w = 1 - smooth(s[4] * 0.55f, s[4], dist), top = -s[5]; int kind = (int)s[6];
                    if (kind == 1) top += 0.55f * (vnoise(x * 0.11f + k, z * 0.11f) - 0.5f) + 0.3f * (vnoise(x * 0.31f, z * 0.31f + k) - 0.5f);
                    if (kind == 2) { float pk = vnoise(x * 0.09f + k * 3.1f, z * 0.09f); top = pk > 0.68f ? 0.5f + (pk - 0.68f) * 4 : top + 0.4f * (pk - 0.5f); }
                    if (def->water && rdh[q] < CHAN_HW) top = std::min(top, -0.6f);   // (never a bar the racers can't skim over, across the course)
                    if (top > h[q]) h[q] += (top - h[q]) * w;
                } }
            // the drawn terrain dips under the road ribbon so the two never fight (ground() knows about the dip just outside the ribbon's edge)
            if (!crd.empty() && crd[q] < ROADW + 17) h[q] = lerpf(h[q], cby[q], (1 - smooth(ROADW + 3.5f, ROADW + 17, crd[q])) * (crd[q] <= rdh[q] ? 1.0f : smooth(ROADW + 2.5f, ROADW + 14, rdh[q])));   // (the nearer road owns the ground)   // (5.0 a course: the ground brought to it over 12 m; the main road's own bed left alone)
            hr[q] = h[q] - 0.28f * (1 - smooth(ROADW - 1.6f, ROADW + 0.6f, crd.empty() ? rdh[q] : std::min(rdh[q], crd[q])));
        }
        if (hasTunnel()) {   // the tube: its floor is the road; under the sea a bank of sand rises under it; under land it is bored
            dryMask.assign(GN * GN, 0);
            for (int q = 0; q < GN * GN; q++) { float d = tubeD[q]; if (d > ROADW + 24 || d > rdh[q] + 0.01f) continue;   // (where the open road is nearer, at the mouths, it shapes the ground)
                if (d < TUBE_W + 4.6f) h[q] = tubeY[q];   // dug out a full grid square (3 m, 4.2 across) past the walls, so no slope of ground between grid points reaches inside the tube
                else if (h[q] < tubeY[q]) h[q] = lerpf(h[q], tubeY[q], 1 - smooth(TUBE_W + 4.6f, ROADW + 24, d));
                hr[q] = h[q] - 0.28f * (1 - smooth(ROADW - 1.6f, ROADW + 0.6f, std::min(d, rdh[q])));
                if (d < TUBE_W + 2.6f) dryMask[q] = 1;   // (out to the walls and a grid square past them: nearest-square lookups near the walls still land inside)
            }
        } else dryMask.clear();
        if (stopNow()) return;
        lmark("ribbon");
        // --- road ribbon ---
        V3 kerb(0.5f, 0.5f, 0.5f);
        for (int i = 0; i < (def->water ? 0 : n); i++) {   // (3.6.10.36 a water track: none)
            const TS& a = ts[i], & b = ts[(i + 1) % n]; float w = ROADW + 0.7f;
            V3 al(a.x + a.tz * w, a.y + 0.03f, a.z - a.tx * w), ar(a.x - a.tz * w, a.y + 0.03f, a.z + a.tx * w), bl(b.x + b.tz * w, b.y + 0.03f, b.z - b.tx * w), br(b.x - b.tz * w, b.y + 0.03f, b.z + b.tx * w);
            V3 nrm(0, 1, 0);
#ifdef FCF_XENOS_CULL
            int oldTag = setCellTag(mb, (a.x + b.x) * 0.5f, (a.z + b.z) * 0.5f);
#endif
            V3 ca(1, 1, a.tun ? 0.0f : 1.0f), cb(1, 1, b.tun ? 0.0f : 1.0f);   // (colour blue: 0 in the tunnel, where the road stays dry; the road shaders scale the wet by it)
            unsigned q = mb.add(ar, nrm, ca, -w, (float)i, 1); mb.add(al, nrm, ca, w, (float)i, 1); mb.add(bl, nrm, cb, w, (float)i + 1, 1); mb.add(br, nrm, cb, -w, (float)i + 1, 1);
            mb.idx.insert(mb.idx.end(), { q, q + 1, q + 2, q, q + 2, q + 3 });
#ifdef FCF_XENOS_CULL
            mb.triTags.push_back(oldTag); mb.triTags.push_back(oldTag);
#endif
            V3 dn(0, -0.9f, 0); mb.quad(al, bl, bl + dn + V3(b.tz, 0, -b.tx) * 0.4f, al + dn + V3(a.tz, 0, -a.tx) * 0.4f, kerb, 3); mb.quad(ar, br, br + dn - V3(b.tz, 0, -b.tx) * 0.4f, ar + dn - V3(a.tz, 0, -a.tx) * 0.4f, kerb, 3);
#ifdef FCF_XENOS_CULL
            mb.cellTag = oldTag;
#endif
        }
        for (const Branch& br : brs) branchRibbon(br.ts);
        for (const Course& k : crs) courseRibbon(k.ts, k.kind);
        for (int j : cross) bridge(j);
        buildTube();
        if (!def->water) {   // (3.6.10.36 a water track: no gantries or grid paint; marine.h floats a start gate and buoys)
        for (int c = 0; c < NCP; c++) if (!ts[c * n / NCP].tun) gate(c * n / NCP, c == 0);   // (no gantry inside a tunnel: it would stand through the roof; the checkpoint still counts)
        paintGrid();
        for (Course& k : crs) { std::swap(ts, k.ts); const int n0 = n; n = (int)ts.size(); gate(0, true); paintGrid(); n = n0; std::swap(ts, k.ts); }   // (5.0 each course's start and grid)
        for (const Course& k : crs) courseJumps(k); }
        lmark("shore");
        buildShore(); decorate();
        if (stopNow()) return;
        buildShafts();   // (6.4)
        lmark("buildings");
        for (size_t q = 0; q + 4 < def->jumps.size() && n > 0; q += 5) {   // 3.6.10.52 a custom track's jumps, kept clear before the town goes up (built later, in buildCustom: street furniture once stood at one's foot)
            const TS& s = ts[((int)(def->jumps[q] * n) % n + n) % n]; float lat = def->jumps[q + 1], L = def->jumps[q + 2], dir = def->jumps[q + 4] < 0 ? -1.0f : 1.0f;
            V3 fw(s.tx * dir, 0, s.tz * dir), mid(s.x + s.tz * lat, 0, s.z - s.tx * lat), st = mid - fw * (L * 0.5f); addExcl(mid.x, mid.z, L * 0.5f + 10); lane(st - fw * 40, st + fw * (L + 30), 9); }
        V3 bPk; float bPky; const bool bPark = parkSpot(bPk, bPky);   // (3.6.10.41 once: it was worked out again for every building tried)
        // --- random buildings ---
        static const V3 pal[8] = { {0.62f,0.52f,0.38f},{0.40f,0.46f,0.55f},{0.66f,0.36f,0.26f},{0.36f,0.44f,0.38f},{0.70f,0.64f,0.52f},{0.30f,0.28f,0.29f},{0.55f,0.34f,0.22f},{0.36f,0.50f,0.66f} };
        fr.s = def->seed * 977u + 5;   // street furniture has its own random stream, so adding some never moves a building or a tree
        struct Plan { float x, z, hx, hz, ht; V3 col; float uOff; bool ct; int front = -1; float ang = 0; }; std::vector<Plan> plan, rural;   // (3.1 the lots that get a building)
        for (float gz = -660; gz <= 660; gz += 27) for (float gx = -660; gx <= 660; gx += 27) {
            float j1 = rng.f(), j2 = rng.f(), x = gx, z = gz, hx = LOT - (rng.f() < 0.3f ? 1.2f : 0.0f), hz = LOT - (rng.f() < 0.3f ? 1.2f : 0.0f), r1 = rng.f(), r2 = rng.f(), r3 = rng.f(); (void)j1; (void)j2;
            // every building stands square in the middle of its lot, so its walls are parallel to the kerb with an even pavement all round (some are set back a little further)
            float d = RD(x, z); bool ct = city(x, z);
            if (!((d < 75 && r1 < 0.62f) || (ct && r1 < 0.85f))) continue;
            if (!townBlk.empty() && (!ct || (!shoreD.empty() && sampleGrid(shoreD, x, z) < BEACH + 14))) continue;   // custom tracks: buildings only in town (out in the fields they stood on bare grass, no paving)
            if (d < ROADW + 5 + std::max(hx, hz) * 1.25f || excluded(x, z, 13) || (bPark && (x - bPk.x) * (x - bPk.x) + (z - bPk.z) * (z - bPk.z) < (14 + std::max(hx, hz)) * (14 + std::max(hx, hz)))) continue;
            float mn = 1e9f, mx = -1e9f; for (int k = 0; k < 4; k++) { float hh = H(x + (k & 1 ? hx : -hx), z + (k & 2 ? hz : -hz)); mn = std::min(mn, hh); mx = std::max(mx, hh); }
            if (mn < 2.6f || mx - mn > 7) continue;
            float ht = ct ? 11 + r2 * r2 * 52 : 7 + r2 * 11; 
#ifdef FCF_PLAIN_BUILDINGS   // (a build switch: the plain boxes of 2.23, if the town is ever too much for a machine)
            building(x, z, hx, hz, 0, ht, false, pal[(int)(r3 * 7.99f)] * rng.r(0.8f, 1.1f));
            furniture(x, z, hx, hz, ct);
#else
            V3 col = pal[(int)(r3 * 7.99f)] * rng.r(0.8f, 1.1f); float uOff = rng.f() * 20;   // (the same draws, in the same order, as building it here)
            if (ct && d >= LANE1 + 1 + std::max(hx, hz) * 1.42f) plan.push_back({ x, z, hx, hz, ht, col, uOff, ct }); else rural.push_back({ x, z, hx, hz, ht, col, uOff, ct });   // (3.6.10.70 by the road or out of town: turned to face the road, below, where the rows left room)
#endif
        }
#ifndef FCF_PLAIN_BUILDINGS
        // 3.6.10.70 the buildings along the road stand in a row facing it, turned to its line: fronts on the promenade
        // (FRONT0 from the road's middle), a passage between every two (wider every few), backs short of the service
        // lane (LANE0..LANE1) that runs behind them all the way along. The 27 m grid only fills in behind the lane.
        // Their own random numbers, so the grid's draws are as they were
        { Rng fq; fq.s = def->seed * 6151u + 101u; frontN = 0;
          struct R { float x, z, hx, hz, ang; }; std::vector<R> placed;   // (rows on the two sides of a bend, or of two roads, must not cross)
          auto apart = [](const R& p, const R& q) {   // two turned rectangles: is there a line between them (separating axes)?
              const R* r2[2] = { &p, &q };
              for (int o = 0; o < 2; o++) for (int ax = 0; ax < 2; ax++) {
                  float a = r2[o]->ang, ux = ax ? sinf(a) : cosf(a), uz = ax ? cosf(a) : -sinf(a), lo[2], hi[2];
                  for (int w = 0; w < 2; w++) { const R& r = *r2[w]; float c = r.x * ux + r.z * uz, ca = cosf(r.ang), sa = sinf(r.ang);
                      float e = fabsf(r.hx * (ca * ux - sa * uz)) + fabsf(r.hz * (sa * ux + ca * uz)) + 0.6f; lo[w] = c - e; hi[w] = c + e; }
                  if (hi[0] < lo[1] || hi[1] < lo[0]) return true; }
              return false; };
          for (int side = -1; side <= 1; side += 2) {
              float s = fq.f() * 6, hx = fq.r(4.6f, 9.0f); int run = 0;
              for (int i = 0; i < n; i++) {
                  const TS& a = ts[i]; const TS& b = ts[(i + 1) % n]; float seg = len(V3(b.x - a.x, 0, b.z - a.z)); if (seg > 40) continue;
                  s -= seg; if (s > 0) continue;
                  float hz = fq.r(6.0f, 9.6f), r1 = fq.f(), r2 = fq.f(), r3 = fq.f(), cu = fq.f() * 20;
                  float gap = (run % 4 == 3) ? fq.r(5.0f, 7.0f) : fq.r(2.2f, 3.6f); s = 2.0f;   // (no room here: try again a little further on)
                  if (a.br || a.tun) continue;
                  V3 t = norm(V3(a.tx, 0, a.tz)), nrm = V3(t.z, 0, -t.x) * (float)side;
                  bool ct = city(a.x + nrm.x * (FRONT0 + hz), a.z + nrm.z * (FRONT0 + hz)); const float f0 = ct ? FRONT0 : FRONT0 + 6;   // (out of town set further back: a verge where wrecks and scrub lie)
                  float x = a.x + nrm.x * (f0 + hz), z = a.z + nrm.z * (f0 + hz), ang = atan2f(nrm.x, nrm.z);   // (local +z: away from the road; -z, face 3, onto it)
                  if (!ct && r1 > 0.62f) { s = 2 * hx + 8; continue; }   // out of town: fewer, with gaps
                  if (desert() && r1 > 0.5f) { s = 2 * hx + 6; continue; }   // (the desert's ruins: a broken row, with gaps you can see through)
                  if (!townBlk.empty() && (!ct || (!shoreD.empty() && sampleGrid(shoreD, x, z) < BEACH + 14))) continue;
                  float ca = cosf(ang), sa = sinf(ang); bool ok = true;
                  for (int k = 0; k < 4 && ok; k++) { float lx = k & 1 ? hx : -hx, lz = k & 2 ? hz : -hz, px = x + ca * lx + sa * lz, pz = z - sa * lx + ca * lz, d = RD(px, pz);
                      ok = d > f0 - 0.6f && d < (city(px, pz) ? LANE0 - 0.5f : LANE0 + 6) && !excluded(px, pz, 6); }
                  for (int k = 0; k < 81 && ok; k++) { float lx = (hx + 1.6f) * ((k % 9) / 4.0f - 1), lz = (hz + 1.6f) * ((k / 9) / 4.0f - 1), px = x + ca * lx + sa * lz, pz = z - sa * lx + ca * lz; ok = !(sideStreet(px, pz) && city(px, pz)); }   // (in town: off the side streets, porches and all)
                  if (!ok || RD(x - nrm.x * hz, z - nrm.z * hz) < f0 - 0.6f || excluded(x, z, std::min(hx, hz) + 1)) continue;
                  R me{ x, z, hx, hz, ang }; for (const R& q : placed) if (!apart(me, q)) { ok = false; break; } if (!ok) continue;
                  float rad = sqrtf(hx * hx + hz * hz) + 1.0f;
                  if (bPark && (x - bPk.x) * (x - bPk.x) + (z - bPk.z) * (z - bPk.z) < (14 + rad) * (14 + rad)) continue;
                  float mn, mx; footRange(x, z, hx, hz, ang, mn, mx); if (mn < 2.6f || mx - mn > 6) continue;
                  float ht = ct ? 9 + r2 * r2 * 46 : 6 + r2 * 8;
                  V3 col = pal[(int)(r3 * 7.99f)] * fq.r(0.8f, 1.1f);
                  placed.push_back(me); plan.push_back({ x, z, hx, hz, ht, col, cu, ct, 3, ang }); frontN++; run++;
                  float nx = fq.r(4.6f, 9.0f); s = hx + gap + nx; hx = nx;   // (centre to centre: its half, the passage, the next one's half)
              }
          }
          for (const Plan& p : rural) {   // the grid's lots out of town, each turned to face the nearest bit of road, where it fits
              int bi = 0; float bd = 1e18f; for (int i = 0; i < n; i++) { float dx = ts[i].x - p.x, dz = ts[i].z - p.z, dd = dx * dx + dz * dz; if (dd < bd) { bd = dd; bi = i; } }
              V3 to(p.x - ts[bi].x, 0, p.z - ts[bi].z); if (len(to) < 1) continue; to = norm(to);
              V3 t = norm(V3(ts[bi].tx, 0, ts[bi].tz)); float sd = to.x * t.z - to.z * t.x; V3 nrm = V3(t.z, 0, -t.x) * (sd < 0 ? -1.0f : 1.0f);   // (square to the road, not to the line to it)
              float ang = atan2f(nrm.x, nrm.z), ca = cosf(ang), sa = sinf(ang); bool ok = true;
              for (int k = 0; k < 16 && ok; k++) { float lx = p.hx * ((k & 3) / 1.5f - 1), lz = p.hz * ((k >> 2) / 1.5f - 1), px = p.x + ca * lx + sa * lz, pz = p.z - sa * lx + ca * lz;   // (a 4 x 4 of points over it)
                  float dd = RD(px, pz); ok = dd > (city(px, pz) ? FRONT0 : FRONT0 + 6) - 0.6f && !excluded(px, pz, 6) && (!city(px, pz) || dd < LANE0 - 0.5f); }   // (in town: in the row, short of the service lane: behind it are the grid's streets)
              for (int k = 0; k < 81 && ok; k++) { float lx = (p.hx + 1.6f) * ((k % 9) / 4.0f - 1), lz = (p.hz + 1.6f) * ((k / 9) / 4.0f - 1), px = p.x + ca * lx + sa * lz, pz = p.z - sa * lx + ca * lz; ok = !(sideStreet(px, pz) && city(px, pz)); }   // (in town: off the side streets, porches and all)
              if (!ok || excluded(p.x, p.z, std::min(p.hx, p.hz) + 1)) continue;
              R me{ p.x, p.z, p.hx, p.hz, ang }; for (const R& q : placed) if (!apart(me, q)) { ok = false; break; } if (!ok) continue;
              float mn, mx; footRange(p.x, p.z, p.hx, p.hz, ang, mn, mx); if (mn < 2.6f || mx - mn > 7) continue;
              placed.push_back(me); Plan q = p; q.front = 3; q.ang = ang; plan.push_back(q);
          }
        }
#endif
#ifndef FCF_PLAIN_BUILDINGS
        // 3.1 every building on the workers, each into its own meshes; then joined on, each followed by its street
        // furniture, in lot order: the same world, byte for byte, on any number of threads
        { std::vector<BOut> outs(plan.size());
          jobs::parallelFor((int)plan.size(), 4, [&](int a, int b) { for (int k = a; k < b; k++) { const Plan& p = plan[k]; if (inWin(p.x, p.z, 40)) { cityBuilding(p.x, p.z, p.hx, p.hz, p.ht, p.col, p.ct, p.uOff, outs[k], p.front, p.ang); for (Lot& l : outs[k].lots) { l.made = madeOf(outs[k], l); l.front = p.front; l.ct = p.ct; l.px = p.x; l.pz = p.z; l.phx = p.hx; l.phz = p.hz; l.ht = p.ht; l.uOff = p.uOff; l.pcol = p.col; } } } });   // (a preview: only the window's)
          bldTris = 0; for (const BOut& o : outs) bldTris += (int)((o.mb.idx.size() + o.small.idx.size()) / 3);   // (3.6.10.62 the buildings' triangles: tests watch the cost)
          std::vector<BOut> furn(plan.size()); for (size_t k = 0; k < plan.size(); k++) { furniture(plan[k].x, plan[k].z, plan[k].hx, plan[k].hz, plan[k].ct, furn[k]); if (plan[k].ang != 0) turnOut(furn[k], plan[k].x, plan[k].z, plan[k].ang); }   // (its numbers in lot order)
          std::vector<const BOut*> parts; parts.reserve(plan.size() * 2 + 1); for (size_t k = 0; k < plan.size(); k++) { parts.push_back(&outs[k]); parts.push_back(&furn[k]); }
          BOut sky;   // (3.9.4 ladders and boardwalks, from every building's boxes; not on the 360, whose props budget they'd break)
          towersBuild(outs, furn);   // (6.1 before the ladders and lobbies, which go by what stands there. On Vulkan and phones too: they had none of the lobbies either, a different town from everyone else's online)
          skyways(outs, sky); sky.pcTris = (int)(sky.mb.idx.size() / 3);
          walkInsBuild(outs, furn);   // (4.4 a ground floor to walk into in every building that isn't shops)
          parts.push_back(&sky);
          joinAll(parts);
          hullsFind(); hullsGrid(); }   // (6.1 the towers' pieces)
#endif
        lampY.assign(49 * 49, NAN);   // (3.6 where the lamps are, for HIGH's lights: scene.h uLamps)
        lmark("lamps");
        { std::vector<MB> lm(49);   // street lamps (the terrain shader lights the ground under these at night). (3.1 a row a job, joined on in order)
          jobs::parallelFor(49, 1, [&](int a, int b) { for (int j = a; j < b; j++) for (int i = 0; i < 49; i++) if (((i + j) & 1) == 0) {
              float x = alleyLine(i) + 3.6f, z = alleyLine(j) + 3.6f; if (!inWin(x, z, 20) || !cityGround(x, z) || !cityGround(x - 3.6f, z - 3.6f) || RD(x, z) < LANE1 + 1) continue;   // (3.6.10.70 behind the service lane: the row stands in front of it)
              float y = H(x, z); lampY[j * 49 + i] = y; V3 pc(0.22f, 0.22f, 0.24f), lc(0.85f, 0.92f, 1.0f); MB& m = lm[j];
#ifdef FCF_XENOS_CULL
              m.cellTag = worldCell(x, z);
#endif
              m.box(x, z, 0.08f, 0.08f, 0, y - 0.5f, y + 5.2f, pc, 3, pc, 3); m.box(x - 0.45f, z - 0.45f, 0.5f, 0.16f, (float)M_PI / 4, y + 5.1f, y + 5.26f, lc, 6, lc, 6);
          } });
          std::vector<const MB*> src; for (MB& m : lm) src.push_back(&m);
#ifdef FCF_XENOS_CULL
          joinMeshes(smallMb, src);
#else
          joinMeshes(mb, src);
#endif
        }
        findUfoSpot();
        findBuilt();   // (5.0 where the town's ground goes: before the trees and grass, which keep off it)
        lmark("trees");
        // --- trees ---
        struct TreeAt { float x, z, s; Rng r; }; std::vector<TreeAt> trees;   // (3.1 each tree, and where the random numbers stood for it)
        V3 pk; float pky; const bool park = parkSpot(pk, pky);   // (3.6.10.39 none round where your car parks on a water track)
        for (int k = 0; k < 5500; k++) {
            float x = rng.r(-720, 720), z = rng.r(-720, 720), s = rng.r(0.9f, 1.9f);
            if (park && (x - pk.x) * (x - pk.x) + (z - pk.z) * (z - pk.z) < 13 * 13) continue;
            if (H(x, z) < 1.6f || RD(x, z) < ROADW + 4 || (city(x, z) && nearBuilt(x, z) && rng.f() < 0.8f) || excluded(x, z, 3)) continue;
            if (city(x, z) && nearBuilt(x, z) && std::min(alleyDist(x), alleyDist(z)) < ALLEY + 1.5f) continue;   // never in a backstreet
            bool in = false; for (int bi : cell(x, z)) { const Box& b = boxes[bi]; float dx = x - b.cx, dz = z - b.cz; if (fabsf(dx * b.ca - dz * b.sa) < b.hx + 2.5f && fabsf(dx * b.sa + dz * b.ca) < b.hz + 2.5f) in = true; }
            if (!in) { trees.push_back({ x, z, s, rng }); bool cactus = false; treeInto(x, z, s, rng, nullptr, &cactus); if (cactus) cacti++; }   // (its draws, in order)
        }
        { std::vector<MB> tm(trees.size());   // 3.1 the trees' meshes on the workers, each from its own place in the numbers; joined on in order
          jobs::parallelFor((int)trees.size(), 64, [&](int a, int b) { for (int k = a; k < b; k++) { if (!inWin(trees[k].x, trees[k].z, 20)) continue; Rng r = trees[k].r; treeInto(trees[k].x, trees[k].z, trees[k].s, r, &tm[k], nullptr); } });
#ifdef FCF_XENOS_CULL
          MB& dst = smallMb;
#else
          MB& dst = mb;
#endif
          for (MB& m : tm) { dst.append(m); MB().v.swap(m.v); } }
        if (!desert()) for (const auto& t : trees) { float y = H(t.x, t.z); addColBox(t.x, t.z, 0.22f * t.s, 0.22f * t.s, y - 0.5f, y + 2.2f * t.s); }   // 3.9.8 the trunks: solid on foot (cars still pass through: the racing's as it was)
#ifdef FCF_TREES
        treeList.clear(); if (!desert()) for (const auto& t : trees) { uint32_t h = (uint32_t)(int)(t.x * 37) * 73856093u ^ (uint32_t)(int)(t.z * 41) * 19349663u; h ^= h >> 15; h *= 2654435761u; h ^= h >> 13; const float y = H(t.x, t.z); const bool town = city(t.x, t.z) && nearBuilt(t.x, t.z);
            const int k = treegen::kindAt(icy() ? 2 : id, t.x, t.z, y, town, h); treeList.push_back({ t.x, y, t.z, t.s * (k == treegen::T_PALM ? 0.92f : 1.0f), (town ? 0.74f : 0.95f) + 0.12f * ((h >> 8 & 255) / 255.0f), 6.2832f * ((h >> 16 & 1023) / 1023.0f), 0.86f + 0.28f * ((h >> 3 & 255) / 255.0f), k, (int32_t)((h >> 26) % treegen::VARS) }); }   // (narrower between houses)
        if (!desert()) forests();
#endif
        lmark("scatter"); if (!space && !flat && !noScatter) scatter();   // 3.6.10.49 rocks, plants and wreckage
        lmark("grass");
 #ifdef FCF_XENOS_CULL
#ifndef FCF_VK_CULL
        // grass for the cell renderer (the Xbox 360): sparse, bigger tufts, only in the band beside the road where they are
        // seen from the car, as part of the small props (drawn within 300 m, culled by cell). About 20,000 tufts a track
        { const int rows = (int)(2 * HALF / 24); std::vector<MB> gm(rows);   // (3.1 a row of squares a job, each into its own mesh; joined on in order)
          jobs::parallelFor(rows, 2, [&](int a, int b) { for (int r = a; r < b; r++) { float gz = -HALF + r * 24; MB& m = gm[r];
              for (float gx = -HALF; gx < HALF; gx += 24) {
                  float d = RD(gx + 12, gz + 12); if (d > ROADW + 8 + 26 + 17 || !inWin(gx + 12, gz + 12, 30)) continue;
                  m.cellTag = worldCell(gx + 12, gz + 12); grassSquare(m, gx, gz, 24, 2.4f, 1.5f, 0, ROADW + 8 + 26);
              } } });
          std::vector<const MB*> src; for (MB& m : gm) src.push_back(&m); joinMeshes(smallMb, src); }
#endif
        propTris = (int)((mb.idx.size() + smallMb.idx.size()) / 3);
        arrangeProps(mb, false); arrangeProps(smallMb, true);
 #endif
        lmark("props");
        if (buildSumOn) {   // (3.1 tests: every building, tree and prop, and every collision box, in order)
            unsigned k = 2166136261u; sumIn(k, mb.v.data(), mb.v.size() * sizeof(Vtx)); sumIn(k, mb.idx.data(), mb.idx.size() * sizeof(unsigned));
            sumIn(k, smallMb.v.data(), smallMb.v.size() * sizeof(Vtx)); sumIn(k, smallMb.idx.data(), smallMb.idx.size() * sizeof(unsigned));
            sumIn(k, boxes.data(), boxes.size() * sizeof(Box)); for (const Lot& l : lots) sumIn(k, &l, sizeof(Lot)); propSum = k;
        }
#ifdef FCF_XENOS_CULL
        upMesh(props, mb, "props"); upMesh(smallProps, smallMb, "small-props");
#else
        propTris = (int)(mb.idx.size() / 3); upMesh(props, mb);
#endif
        facTris = (int)(facMb.idx.size() / 3); upMesh(facade, facMb); facMb = MB();   // (3.8.0)
        shopTris = (int)(shopMb.idx.size() / 3); upMesh(shopIn, shopMb); upMesh(shopGlass, glassMb); shopMb = MB(); glassMb = MB();   // (3.7.3)
        }
        // 3.9.12 (the user: collision everywhere) every solid thing built into the props is solid on foot: the houses' pitched
        // roofs, their steps and bays, lamp posts, sea walls, wreckage. Not the trees (their trunks are in already, their
        // leaves are walked under) nor anything leafy (plants, hedges: green), nor the road's own paint
        { unsigned from = 0, to = 0; bool on = false; size_t n0 = ctris.size();
          for (size_t k = 0; k < phaseAt.size(); k++) { const char* nm = phaseAt[k].name; if (!strcmp(nm, "terrain mesh")) break;
              unsigned a0 = phaseAt[k].idx, a1 = k + 1 < phaseAt.size() && strcmp(phaseAt[k + 1].name, "terrain mesh") ? phaseAt[k + 1].idx : (unsigned)mb.idx.size();
              on = !strcmp(nm, "buildings") || !strcmp(nm, "lamps") || !strcmp(nm, "shore") || !strcmp(nm, "scatter") || !strcmp(nm, "ribbon"); if (!on) continue; from = a0; to = std::min(a1, (unsigned)mb.idx.size());
              for (unsigned t = from; t + 2 < to + 0u + 2 && t + 2 < mb.idx.size(); t += 3) { const Vtx &A = mb.v[mb.idx[t]], &B = mb.v[mb.idx[t + 1]], &C = mb.v[mb.idx[t + 2]];
                  if (A.g > A.r * 1.25f && A.g > A.b * 1.25f) continue;   // (leafy)
                  V3 pa(A.px, A.py, A.pz), pb(B.px, B.py, B.pz), pc(C.px, C.py, C.pz); V3 nn = ::cross(pb - pa, pc - pa); float ar = len(nn);
                  if (ar < 1e-5f) continue; if (nn.y / ar > 0.97f && pa.y < this->H(pa.x, pa.z) + 0.15f) continue;   // (flat on the ground: paint, paving)
                  addColTri(pa, pb, pc); } }
          colProps = (int)(ctris.size() - n0); }
        if (keepProps) keptProps = mb;
        mb = MB(); smallMb = MB();
        if (stopNow()) return;
        lmark("terrain mesh");
        // --- terrain mesh ---
        MB t; t.v.resize(GN * GN);
        // 5.0 (the user: "the terrain needs to look like its naturally there, not bits of different landscape everywhere"):
        // the town's ground (paving, the backstreets, the service lane, the promenade) only where buildings really stand,
        // within 34 m of one; the rest of the town's blocks are the island's own grass, like the fields round it
        jobs::parallelFor(GN, 8, [&](int jA, int jB) { for (int j = jA; j < jB; j++) for (int i = 0; i < GN; i++) {   // (3.1 the ground's mesh: each vertex to its own slot, a band of rows a job)
            float x = -HALF + i * CELL, z = -HALF + j * CELL; if (!inWin(x, z, 110)) continue; int i0 = std::max(i - 1, 0), i1 = std::min(i + 1, GN - 1), j0 = std::max(j - 1, 0), j1 = std::min(j + 1, GN - 1);   // (a preview: only the window's ground, and the cells round it)
            V3 nrm = norm(V3(-(hr[j * GN + i1] - hr[j * GN + i0]) / ((i1 - i0) * CELL), 1, -(hr[j1 * GN + i] - hr[j0 * GN + i]) / ((j1 - j0) * CELL)));
            float hh = h[j * GN + i], d = rd[j * GN + i], slope = 1 - nrm.y; const bool bt = builtNear.empty() || builtNear[j * GN + i] != 0; bool paved = bt && pavedGround(x, z), open = paved && openStrip(x, z); float nz = fbm(x * 0.02f, z * 0.02f, 3);
            V3 c = V3(0.20f, 0.36f, 0.12f) * (1 - nz) + V3(0.42f, 0.40f, 0.18f) * nz;
            if (desert()) { float dn = fbm(x * 0.006f + 3.1f, z * 0.006f, 3); c = V3(0.74f, 0.58f, 0.38f) * (1 - nz) + V3(0.62f, 0.45f, 0.28f) * nz; c = c * (0.9f + 0.2f * dn); }   // (2.9.9.17 sand)
            if (icy()) { c = V3(0.84f, 0.87f, 0.92f) * (0.93f + 0.1f * nz); }   // (2.9.9.19 snow)
            // 5.0.2 (the user: "everywhere else nice and paved or grass"): the town keeps the island's own ground colour (grass,
            // sand or snow) under it, not a grey wash that showed past the paving; the terrain shader lays paving, streets and kerbs
            float sw = open ? 0.0f : 1 - smooth(ROADW + 3, ROADW + 7, d); c = c * (1 - sw) + V3(0.27f, 0.265f, 0.26f) * sw;
            float rk = smooth(0.10f, 0.22f, slope) * (1 - sw); c = c * (1 - rk) + (desert() ? V3(0.55f, 0.30f, 0.18f) : icy() ? V3(0.42f, 0.45f, 0.52f) : V3(0.36f, 0.33f, 0.30f)) * rk;
            float sn = 1 - smooth(0.8f, 2.0f, hh); if (!shoreD.empty() && d > ROADW + 3) sn = std::max(sn, 1 - smooth(BEACH - 5, BEACH + 2, shoreD[j * GN + i]));   // (custom tracks: a beach along every shore)
            c = c * (1 - sn) + (icy() ? V3(0.80f, 0.85f, 0.90f) : V3(0.52f, 0.45f, 0.31f)) * sn;   // (2.9.9.19 on ice: the shore is snow too)
            if (hh < 0) c = c * clampf(1 + hh * 0.12f, 0.35f, 1);
            t.v[j * GN + i] = { x, space ? -20000.0f : hr[j * GN + i], z, nrm.x, nrm.y, nrm.z, c.x, c.y, c.z, nearShaft(x, z) ? 0.0f : open ? 2.0f : paved ? 1.0f : 0.0f, std::min(d, 60.0f), 0 };   // u: 1 town, 2 the open strip along the road; v = metres to the road
        } });
        if (buildSumOn) { unsigned k = propSum;   // (3.1 tests: the ground, the distance-to-road map, the terrain mesh, after the props)
          sumIn(k, h.data(), h.size() * sizeof(float)); sumIn(k, hr.data(), hr.size() * sizeof(float)); sumIn(k, rd.data(), rd.size() * sizeof(float)); sumIn(k, rdi.data(), rdi.size() * sizeof(int)); sumIn(k, t.v.data(), t.v.size() * sizeof(Vtx)); buildSum = k; }
#ifdef FCF_XENOS_CULL
        buildTerrainCells(t);
#else
        for (int j = 0; j < GN - 1; j++) for (int i = 0; i < GN - 1; i++) { if (!inWin(-HALF + (i + 0.5f) * CELL, -HALF + (j + 0.5f) * CELL, 100)) continue; unsigned a = j * GN + i; t.idx.insert(t.idx.end(), { a, a + GN, a + 1, a + 1, a + GN, a + GN + 1 }); }
#endif
#ifdef FCF_XENOS_CULL
        upMesh(terrain, t, "terrain");
#else
        upMesh(terrain, t);
#endif
        lmark("sea");
        MB w; seaSurface(w); if (space) for (Vtx& q : w.v) q.py = -20000; upMesh(water, w);   // (space: no sea, no ground: both far out of sight)
        lmark("textures");
        buildMs = (float)((plat::ticks() - buildT0) * 1000.0 / plat::tickFreq());
        if (deferGPU) { pendingH = true; lmark("end"); return; }
        if (g_noGL) return;
        gfx::tex2D(htex, gfx::R16F, GN, GN, h.data(), gfx::Sampler());   // half float: linear filtering of it is guaranteed on GLES 3 too
        lmark("end");
    }
};

// Where the five keys of each track live. Order matters: key k is bit k in the save file.
void World::decorate() {
    const int id = def->deco;
    if (id < 0) { buildCustom(); return; }   // a custom track: its own jumps and keys (the built-in tracks' places belong to their layouts)
    if (id == 0) {
        courtyard(0, 290, 0, false);                           // between the two loops, gate facing the crossing
        rooftop(-512, 95, -1, 1);
        island(V3(290, 0, -420), V3(0, 0, -1));
        summit(300, -10);
        garage(n * 3 / 10);
    } else if (id == 1) {
        pier(V3(393, 0, 440), V3(0, 0, -1));                   // from the north shore into the bay
        courtyard(410, -395, 0, true);
        waterJump(V3(-60, 0, -540), V3(0, 0, -1));
        rooftop(90, 495, -1, 2);
        towers(nearest(264, -105)); towers(nearest(258, 225));
        garage(n * 6 / 10);
    } else if (id == 2) {
        summit(0, 0);                                          // the very top of the mountain, just off the pass
        island(V3(-300, 0, 430), V3(-0.55f, 0, 0.83f));
        waterJump(V3(130, 0, -590), V3(0.1f, 0, -1));
        courtyard(-250, 250, 2.2f, false);
        garage(n * 2 / 10);
    } else if (id == 4) {
        summit(350, 230);                                      // the hill on the east side
        island(V3(-515, 0, 60), V3(-1, 0, 0.15f));             // off the west coast
        waterJump(V3(520, 0, 20), V3(1, 0, 0));                // off the east shore
        courtyard(60, 150, 0, false);
        garage(n * 55 / 100);
    } else if (id == 5) {
        summit(-250, -200);                                    // the island's peak
        island(V3(-400, 0, -400), V3(-0.7f, 0, -0.7f));
        waterJump(V3(-150, 0, 480), V3(0, 0, 1));              // off the south shore
        courtyard(-80, 150, 0, false);
        garage(n * 15 / 100);
    } else {
        rooftop(-532, 20, -1, 2);
        pier(V3(430, 0, 330), V3(0.55f, 0, 0.83f));
        courtyard(0, 20, 0, true);
        waterJump(V3(0, 0, 430), V3(0, 0, 1));
        garage(n * 45 / 100);
    }
}
