// state.h - the game's shared state: which screen, the world, the cars, what is drawn into, the menus' choices
// 6.0 out of game.cpp, word for word. Part of the one translation unit: it uses what is included above it (docs/MODULES.md).
#pragma once
// ------------------------------------------------------------------ game state
enum State { TITLE, CARSEL, TRACKSEL, RACE, PAUSED, RESULTS, NETJOIN, NETLOBBY, OPTS, EDIT, EVEDIT, GARAGE, CAMPMAP };   // CAMPMAP (3.6.10.40): the campaign's district map (campaign.h)   // GARAGE (2.9.8.3): a track's garage, its five races (career.h)   // EVEDIT: the event editor (fcfedit)   // OPTS: the options screens (controls, video)
static State state = TITLE;
static World W;
// 3.6.10.68 the calm behind a shoal (shaders.h shelter(), the same sums). How much a shoal shelters: the shallower the more,
// rocks and reefs a little more than sand. The four nearest you each frame are the ones the water shader is given, and these
// sums use the same four, so what you see and what your jetski rides agree
static float shoalSel[4][6] = {};   // middle x z, half its length along it x z, half-width, how much it shelters
static float shoalStrength(const float* s) { return clampf((1.8f - s[5]) / 1.5f, 0.1f, 0.92f) * (s[6] < 0.5f ? 0.9f : 1.0f); }
static void pickShoals(V3 at) {
    for (auto& q : shoalSel) for (float& v : q) v = 0;
    if (!W.def || W.def->shoals.empty()) return; const std::vector<float>& S = W.def->shoals; int n = (int)S.size() / 7, idx[8]; float dd[8];
    for (int i = 0; i < n && i < 8; i++) { idx[i] = i; dd[i] = (S[i * 7] - at.x) * (S[i * 7] - at.x) + (S[i * 7 + 1] - at.z) * (S[i * 7 + 1] - at.z); }
    for (int i = 0; i < n && i < 8; i++) for (int j = i + 1; j < n && j < 8; j++) if (dd[idx[j]] < dd[idx[i]]) std::swap(idx[i], idx[j]);
    for (int i = 0; i < 4 && i < n; i++) { const float* s = &S[idx[i] * 7]; float h = s[2] * 0.5f; shoalSel[i][0] = s[0]; shoalSel[i][1] = s[1]; shoalSel[i][2] = sinf(s[3]) * h; shoalSel[i][3] = cosf(s[3]) * h; shoalSel[i][4] = s[4]; shoalSel[i][5] = shoalStrength(s); }
}
static float shoalCalm(const float* q, float x, float z, float ux, float uz) {
    if (q[5] <= 0) return 1; float vx = -uz, vz = ux, rx = x - q[0], rz = z - q[1], t = rx * ux + rz * uz, b = fabsf(rx * vx + rz * vz), hs = fabsf(q[2] * vx + q[3] * vz) + q[4];
    float al = smooth(-q[4], 0, t) * (1 - smooth(60, 250, t)), la = 1 - smooth(hs * 0.7f, hs + 0.25f * std::max(t, 0.0f) + 12, b); return 1 - q[5] * al * la;
}
static float lakeCalm(float x, float z, float kx, float kz) { float l = sqrtf(kx * kx + kz * kz); if (l < 1e-5f) return 1; float r = 1; for (auto& q : shoalSel) r *= shoalCalm(q, x, z, kx / l, kz / l); return r; }
static float lakeDepthK(float x, float z) { return W.rollDepthK(x, z); }
float World::swellShelter(float x, float z) const {   // (the swell's way, fixed: mostly +x. Every shoal, baked into the water's mesh)
    if (!def || def->shoals.empty()) return 1; float r = 1;
    for (size_t k = 0; k + 6 < def->shoals.size(); k += 7) { const float* s = &def->shoals[k]; float h = s[2] * 0.5f, q[6] = { s[0], s[1], sinf(s[3]) * h, cosf(s[3]) * h, s[4], shoalStrength(s) }; r *= shoalCalm(q, x, z, 0.988f, -0.156f); }
    return r;
}
static float trackWaves() { return W.def ? W.def->waves : 1.0f; }
static float seaNearShore() { float x = 1500; while (x > 0 && W.seaAmp(x, 0) > 0) x -= 5; return W.seaAmp(x + 60, 0); }   // (tests: the swell's weight 60 m off the shore, east of the middle)
static Car player, ai[NAI];
static Mesh carMesh[NCARS], wheelMesh, keyMesh;
static Mesh carWheel[NCARS][2];               // a Blender car's own wheel: [0] the +X side, [1] mirrored for -X
static gfx::Tex carTex[NCARS] = {}, whiteTex = 0;   // its baked shading (unit 9; white: none)
static Prog pGrass, pWorld, pCar, pSky, pWater, pPart, pDepth, pUI;
static Prog pGbuf;   // 3.6.10.73 the ray-tracing G-buffer (rt.h; FCF_RT builds)
static gfx::Target refrFBO = 0; static gfx::Tex refrTex = 0, refrDep = 0;   // 3.6.10.13 what is behind the sea, for its refraction (HIGH, OpenGL 4.x)
static gfx::Target camDepFBO = 0; static gfx::Tex camDep = 0;   // 3.6.10.56 the scene's depth each frame, for motion blur and depth of field (OpenGL 4.x)
#if !defined(FCF_GLES) && !defined(FCF_GFX_XSDK) && !defined(__EMSCRIPTEN__)
static bool depthCopyOK() { return gl4on; }
#else
static bool depthCopyOK() { return false; }
#endif
static Prog pCarT;     // 3.6.10.24 the cars' bodies tessellated (HIGH, OpenGL 4.x)
static Prog pWaterT;   // 3.6.10.3 the sea tessellated, with the simulated ripples (HIGH, OpenGL 4.x)
#ifdef FCF_XENOS_LEAN
static Prog pGround, pRoad, pRoadWet, pWall, pMisc, pGroundN, pRoadN, pRoadWetN, pWallN, pMiscN;   // (3.3 ...N: the night programs, with the headlights)
// (the 360's own world shaders, one per kind of surface: xenon/lean_shaders.py)
static Prog pSkySpace;   // 3.3 the space sky
static Prog pSlime, pPlanet;   // the space track's see-through road and its planet (xenon/lean_shaders.py)
#endif
static UI ui;
static gfx::Target shadowFBO = 0, cubeFBO = 0; static gfx::Tex shadowTex = 0, cubeTex = 0, cubeDepth = 0; static gfx::Buf partBuf = 0;   // shadow map, reflection cube, particles (and anything else drawn as L_PART triangles)
#ifdef FCF_GFX_XSDK  // keep each eDRAM pass within Xenos's 2048-tile memory
static const int CUBE = 64, SHADOW = 512, CUBE_FACES = 1;
#elif defined(FCF_MOBILE)   // phones (and `make gles`, which tests the same settings): smaller shadow and reflection maps, one reflection face a frame
static const int CUBE = 128, SHADOW = 1024, CUBE_FACES = 1;
#else
static const int CUBE = 256, SHADOW = 2048, CUBE_FACES = 2;
#endif
enum DrawMaskBits { DM_SKY=1, DM_TERRAIN=2, DM_PROPS=4, DM_WATER=8, DM_CARS=16, DM_EFFECTS=32, DM_UI=64, DM_SINGLE_CAR=128, DM_WRECKAGE=256 };
#ifndef DRAW_MASK
#define DRAW_MASK 383
#endif
static M4 lightVP;
// 3.7.1 the far shadow map (the user: a line across the grass where the sunlight starts, just past the bonnet). The sun's
// shadow map covers ~105 m round the car (46 m on foot); past it everything was sunlit, so in a hill's or a building's
// shadow the light switched on in a line. A second map, coarse (0.4 m a texel) and 840 m across round where you look,
// takes over where the near one ends. A PC only (FCF_HIGH shaders); on unit 3, the menu font's, free while the scene is drawn
#if !defined(FCF_GFX_XSDK) && !defined(FCF_MOBILE) && !defined(__EMSCRIPTEN__) && !defined(__ANDROID__) && !defined(FCF_GLES)
#define FCF_FAR_SHADOW 1
#endif
static gfx::Target farFBO = 0; static gfx::Tex farTex = 0; static M4 lightVPFar; static bool farOn = false, g_noFar = false;
static const float FAR_R = 420.0f;
static float T = 0, raceT = 0, countdown = 0, timeLeft = 0, lapStart = 0, bestLapRace = 0, lastLap = 0, msgT = 0, wrongT = 0, shake = 0, resultsT = 0;
static char msg[96] = ""; static V3 msgCol(1, 1, 1);
static int selLaps = LAPS;   // laps for an offline race (1..9), chosen on the track screen
static int selWeather = W_CLEAR, selRow = 0, weatherOf[MAXT] = {};
static int titleSel = 0, titlePage = 0, brRow = 0;   // 5.0 the front menu: 0 RACING, 1 BATTLE ROYALE; page 1: the battle royale's menu (brRow: its row)
static int selCourse = 0;   // 5.0 the course raced on the track: 0 the road, 1 gravel, 2 the rally circuit (World::setCourse)
static int selCar = 0, selPaint = 0, selTrack = 0, selMode = 0, camMode = 0, aiFinished = 0, finalPlace = 0, place = 1, gear = 1, cubeFace = 0, frameNo = 0;
static bool noSave = false; static float maxAir = 0; static int gasOnly = 0;
#ifdef FCF_GFX_XSDK
static int xsdkPasses = 0;   // debug bring-up: 0 direct, 1 post, 2 shadows, 3 reflection cube
#else
static int xsdkPasses = 3;
#endif
static const int NMODES = 6;   // 0 race, 1 roam, 2 rampage (race with guns, then the showdown), 3 championship (four rampage races), 4 manic, 5 career (2.9.8.3: a track's garage and its five races)
// Manic (2.5; 2.6.1: against your own ghost): a time trial, your laps against the clock, alone on the track from the
// middle of the start line. A see-through ghost car drives your best lap on this track (kept in the save's .ghostN file,
// recorded 20 times a second) in step with your lap; no rockets or shields, nobody fires, no countdown clock. Each lap's
// time, the split at each checkpoint against your best lap, and the best total for that track and lap count (.trial)
struct GhostS { float x, y, z, yaw, pitch, roll; };
static std::vector<GhostS> ghostCur, ghostBest; static float ghostBestT = 0; static int ghostTrack = -1;
static bool trialMode = false;
// how far into its lap the ghost was where you are now (seconds), searching near `hint` (its own clock): -1 none
static float ghostTimeAt(float x, float z, float hint) {
    if (ghostBest.size() < 20) return -1; int c = (int)(hint * 20), best = -1; float bd = 1e18f;
    for (int k = std::max(0, c - 200); k < std::min((int)ghostBest.size(), c + 200); k++) { float dx = ghostBest[k].x - x, dz = ghostBest[k].z - z, d = dx * dx + dz * dz; if (d < bd) { bd = d; best = k; } }
    return best >= 0 && bd < 30 * 30 ? best / 20.0f : -1;
} static std::vector<float> trialLaps; static float trialSplit[8] = {}, trialBestSplit[8] = {}, trialRecord = 0; static bool trialNewRecord = false;
static void miniReset();   // minis.h
static bool delAsk = false;   // the track screen is asking whether to delete the custom track shown
static std::vector<std::pair<std::string, unsigned>> customKeysSaved;   // from the config: keys found on custom tracks, by file name (applied once they are loaded)
static bool cliSurvey = false;   // --survey: print where a track has open sea and tall buildings by the road (making event files), and quit
static std::string cliEvScript; static bool cliEvEdit = false;   // --evedit: straight into the event editor
// 2.9.9.9 fcfedit: the whole editor. It opens on the track screen, the hub: F4 the track editor (a built-in track in
// place, SHIFT+F4 a copy), F6 a new track, F7 the track's events, ENTER a test drive; F7 in either editor opens the other
static const bool edApp =
#ifdef FCF_EVEDIT_APP
    true;
#else
    false;
#endif
static bool cliCacheFill = false, cliFromServer = false;   // 3.6.9 --cachefill, --fromserver
static std::string cliTrackFile, cliEdScript; static bool cliEdit = false, cliEdNew = false, cliEdCopy = false; static int cliEdTool = 0;   // --trackfile, --edit, --edtool
static bool champOn = false, champDone = false, cliChamp = false; static int champRound = 0; static int champPts[NAI + 1];   // championship: running, all four rounds done, round 0-3, points (0: you, 1 + k: ai[k])
static const int CHAMP_COURSE[4] = { 0, 1, 2, 0 };   // (5.0 the road, gravel, the rally, the road)
static const int CHAMP_TRACK[4] = { 0, 1, 2, 3 }, CHAMP_LAPS[4] = { 1, 2, 2, 3 }, CHAMP_PTS[10] = { 25, 18, 15, 12, 10, 8, 6, 4, 2, 1 };
static bool rampage = false, showdownOn = false;
