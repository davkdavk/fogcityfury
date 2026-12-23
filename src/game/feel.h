// feel.h - how it feels: camera springs and moments, flashes, skid marks, rumble; and the tests' measurements
// 6.0 out of game.cpp, word for word. Part of the one translation unit: it uses what is included above it (docs/MODULES.md).
#pragma once
static_assert(net::TRACKS == NTRACKS, "server and client disagree on the number of tracks");
#ifndef FCF_XENOS_LOD_NEAR
#define FCF_XENOS_LOD_NEAR 120
#endif
#ifndef FCF_XENOS_LOD_FAR
#define FCF_XENOS_LOD_FAR 300
#endif
#ifndef FCF_XENOS_LOD_ULTRA
#define FCF_XENOS_LOD_ULTRA 600
#endif
#ifndef FCF_XENOS_ROAD_LOD0
#define FCF_XENOS_ROAD_LOD0 120
#endif
// feel: camera springs, screen effects, gear-shift cut, skid marks
static float frameDt = 1 / 60.f, slowT = 0, flashT = 0, caT = 0, fovKick = 0, shiftCut = 0, camRoll = 0, camLag = 0, camDip = 0, camDipV = 0, gasHold = 0, whooshCD[NAI] = {};
// 6.2.2 (the user: "explosions need to rumble the camera a bit, as well as bullet impacts need slight camera shake and a hint of
// disorientation"). quake: a blast's low rumble, about a second of it, less the further off. daze: being hit rolls the view, then
// it swims a little for a second or so. Only the picture moves: where you aim does not. Its own clock, no dice
static float quakeK = 0, dazeK = 0, dazeRoll = 0, joltT = 0;
static void quake(float k) { quakeK = std::max(quakeK, std::min(1.0f, k)); }
static void daze(float k, float side) { dazeK = std::min(1.0f, dazeK + k); dazeRoll = clampf(dazeRoll + side * k, -1, 1); }
static void stepJolt(float dt) { joltT += dt; quakeK *= expf(-2.4f * dt); dazeK *= expf(-1.7f * dt); dazeRoll *= expf(-5 * dt); if (dazeK > 0.02f) caT = std::max(caT, 0.35f * dazeK); }
static void joltCam(V3& eye, V3& tgt, V3& up, float k) {   // k: how much of it (less down a scope)
    if (quakeK < 0.004f && dazeK < 0.004f && fabsf(dazeRoll) < 0.004f) return; const V3 f = tgt - eye; const float L = len(f); if (L < 0.01f) return; const V3 r = norm(cross(up, f)); const float t = joltT, q = quakeK * k, z = dazeK * k;
    const float qx = sinf(t * 61) * 0.6f + sinf(t * 97 + 1) * 0.4f, qy = sinf(t * 73 + 2) * 0.6f + sinf(t * 113) * 0.4f; eye = eye + r * (0.055f * q * qx) + up * (0.075f * q * qy);
    tgt = tgt + r * (L * (0.007f * q * qy + 0.020f * z * sinf(t * 5.1f))) + up * (L * (0.009f * q * qx + 0.014f * z * sinf(t * 6.7f + 1))); up = norm(up + r * (0.012f * q * qx + 0.045f * z * sinf(t * 3.9f) + 0.09f * dazeRoll * k));
}
// 3.6.10.52 the landing thud (the user: a very subtle shake when a car or a jetski hits the surface): a stiff spring the
// camera rides, about 9 Hz, so a landing knocks it down a few cm and rolls it a fraction of a degree, two or three
// bounces gone in a third of a second (update.h steps it, hud.h adds it to the chase view and the rider's)
static float camThud = 0, camThudV = 0, camThudR = 0, camThudRV = 0; static int camThuds = 0;
// 3.6.10.60 the camera's moments (the user: make the camera add to the feel): a wreck near you is seen from the side for
// a beat (crashCam, real seconds left; crashAt where; crashSide which side), a long jump eased back and up looking at
// the landing (camAir), a slide shown from its outside (camSlide), a wall between camera and car pulled in front of
// (camPull: how much nearer). Camera only: the race runs exactly as before (its slow motion is the wreck's own, as ever)
static float crashCam = 0, crashSide = 1, camAir = 0, camSlide = 0, camPull = 0; static V3 crashAt; static int crashCams = 0, camPulls = 0;
static void camKick(float imp, float side) { if (imp < 2.5f) return; camThuds++; camThudV -= clampf((imp - 2.5f) * 0.22f, 0, 2.2f); camThudRV += side * clampf((imp - 2.5f) * 0.045f, 0, 0.45f); }
static V3 flashCol(1, 1, 1);
static std::vector<float> marks; static bool marksDirty = false, markOn[2] = { false, false }; static V3 markLast[2]; static gfx::Buf markBuf = 0;
static gfx::Target sceneFBO = 0, resFBO = 0, blFBO[2] = {}; static gfx::Tex sceneCol = 0, sceneDep = 0, resTex = 0, blTex[2] = {}; static int postW = 0, postH = 0;
static Prog pMark, pPost, pGlass;   // pGlass: the undersea tunnel's glass
static std::vector<float> cliGroundAt;   // (3.6.10.66 --groundat)
static float facadeMs = 0;   // (3.6.10.66 how long drawing the façades took)
static Prog pVol, pVolC; static bool volPass = false, volPassOff = false; static int volFrames = 0;   // 3.6.10.66 the volumetric fog pass (PC, HIGH): its programs, whether this frame's main view has it, --novolfog, frames drawn with it
// test instrumentation (see docs/TESTING.md)
static struct Metrics {
    float maxBeta = 0, maxSlipF = 0, maxSlipR = 0, maxSpeed = 0, dist = 0, heading = 0, maxYawRate = 0, simT = 0, boostT = 0, minNitro = 1;
    float floatSecs = 0;   // (3.6.10.23 how long the player's car has floated)
    int wrecks = 0, sinks = 0, camOffAxis = 0, bigAirs = 0, boosts = 0, rocketsFired = 0, rocketHits = 0, rocketWrecks = 0, rocketDmg = 0, aiAtMinis = 0, aiAtWardens = 0, aiShieldsUp = 0, aiMiniKills = 0, pickups = 0, resets = 0, aiBranch = 0,
        shields = 0, shieldSaves = 0, aiShields = 0, aiShieldSaves = 0, aiCrates = 0, aiRocketsFired = 0, aiRocketHits = 0, rocketsAtMe = 0,
        bumps = 0, stomps = 0;
    float maxShove = 0, maxWob = 0, mechFootErr = 0;
    float maxWrongT = 0;
    float maxDeck = 0, maxGap = 0, offroadT = 0, gridDrift = 0;
} tm;
struct ScriptKey { float t; float steer, gas, brake; bool hb, nitro; };
static std::vector<ScriptKey> script; static bool simMode = false;
static std::vector<V3> waypoints; static size_t wpNext = 0; static float wpSpeed = 14;   // --waypoints: drive through a list of points
static void rumble(float s, int ms) { if (pad) plat::padRumble(pad, (uint16_t)(clampf(s, 0, 1) * 65535), (uint16_t)(clampf(s, 0, 1) * 45000), ms); }
static void addMark(int w, V3 p, float alpha) {
    if (markOn[w]) {
        V3 d = p - markLast[w]; float l = len(d); if (l < 0.35f) return;
        if (l < 4) {
            V3 sd = norm(cross(V3(0, 1, 0), d)) * 0.14f, a = markLast[w]; V3 q[6] = { a - sd, a + sd, p + sd, a - sd, p + sd, p - sd }; static const float u[6] = { -1, 1, 1, -1, 1, -1 };
            for (int k = 0; k < 6; k++) { float v[11] = { q[k].x, q[k].y, q[k].z, u[k], 0, 0.012f, 0.012f, 0.014f, alpha, 0, 0 }; marks.insert(marks.end(), v, v + 11); }
            if (marks.size() > 66u * 6000) marks.erase(marks.begin(), marks.begin() + 66 * 1500);
            marksDirty = true;
        }
    }
    markLast[w] = p; markOn[w] = true;
}
