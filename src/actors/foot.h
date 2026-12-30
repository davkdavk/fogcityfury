// foot.h - on foot. One simulation for every fighter (you and the bots take the same FootIn and obey the same rules):
// running, sprinting, the dodge roll, lock-on aiming, the four guns, damage. Then the driver's body, built from smooth
// lofted sections like the cars and posed joint by joint, and the gun in their hand.
// Included by game.cpp after the cars, the world and the particles. The match that uses all this is showdown.h.
#pragma once

static const float FOOT_R = 0.38f; static float& FOOT_RUN = cv::f("foot_run", 5.2f, 0.5f, 40, "metres a second, running"); static float& FOOT_SPRINT = cv::f("foot_sprint", 7.8f, 0.5f, 60, "metres a second, sprinting"); static float& FOOT_AIM = cv::f("foot_aim", 3.4f, 0.2f, 40, "metres a second, aiming"); static float& FOOT_ROLL = cv::f("foot_roll", 9.5f, 1, 60, "metres a second, rolling");   // speeds in m/s; body radius
static V3 q2Under;   // 6.4.1 where on the island the door is that you went under the hills by (complex.h): what looks for you up there looks there
static bool (*q2SolidFn)(V3) = nullptr;   // 6.4.1 inside a Quake 2 level's solid parts (q2level.h solidMap)
static bool q2In = false;   // 4.6 you are in the Quake 2 level now (q2level.h)
static float q2BotClimb = 0; static int q2BotLifts = 0;   // (5.0.5 tests: metres the bots have climbed the level's ladders)
namespace q2 { static float surfaceOf(V3 p, float top); static float swimRoof(V3 p); static float shotStop(V3 o, V3 d, float maxT); static bool shotRing(V3 o, V3 end, V3* at); static void waterBlast(V3 p, float k); }   // (6.2 q2pool.h: its water, for swimmers, rounds and blasts)
namespace deep { static bool hasKey(); static void unlock(); static int lend(V3 p); static void giveBack(int k); struct Lend { int was; explicit Lend(V3 p) : was(lend(p)) {} ~Lend() { if (was >= 0) giveBack(was); } Lend(const Lend&) = delete; }; }   // 6.6 while one of these stands, "the level" is the one under p: a duel goes on in the gauntlet's while you are in a bunker's (complex.h)
namespace q2 { static int ladderAt(V3 p, float* top, V3* mid); static bool liftBox(int i, V3* lo, V3* hi, V3* move); static float liftPos(int i); static V3 liftMid(int i); }   // (5.0.5 q2level.h: a Quake 2 ladder within reach)
static float& BOT_SPREAD = cv::f("bot_spread", 2.3f, 0, 20, "how much worse than the gun a bot shoots"); static float& BOT_REACT = cv::f("bot_react", 0.45f, 0, 5, "seconds before a bot fires at someone new");                    // how much worse than the gun a bot shoots; seconds before it fires at a new target
static const char* DRIVER[NAI] = { "VEGA", "MOSS", "KATO", "REYES", "DUKE", "NOVAK", "IBARRA", "QUINN", "OKORO" };
static bool footAuto = false, faceAi = false;                                // tests: --footai (a bot plays for you), --faceai (get out facing the nearest racer)
static float hitFlash = 0, hurtFlash = 0, hurtAng = 0, footKick = 0;        // HUD: hit marker, the red edge and where the shot came from; camera recoil
// 2.6 the feel of a hit: a headshot (head flash, a bright tink), a kill (a bigger marker, a two-note sting), damage
// numbers rising off whatever you hit (white body, yellow head, blue armour; a shotgun's pellets add up into one),
// and the view's recoil (footRecoil: how far it has been thrown up, drifting back)
static float headFlash = 0, killFlash = 0, footRecoil = 0; static int headshots = 0, dmgNumCount = 0, recoilShots = 0;
struct DmgNum { V3 p; float v, age; int kind, who; }; static std::vector<DmgNum> dmgNums;   // kind 0 body, 1 head, 2 armour
static bool headHit = false;   // (the shot being dealt is a headshot)
static bool footLookMouse = false, footStrafeOnly = false;   // the mouse has been used to look, set in game.cpp. Sideways is a pure strafe, a test metric
static int botGunHits = 0, botHeads = 0;   // (5.1.7 tests)
static int meleeThrown = 0, seaSwims = 0;   // (5.2.1 tests; 5.2.2 frames someone swam in the sea)
static bool shotNoHead = false;   // 5.1.7 (the user: "you can no scope and headshot everyone. make aiming actually aiming, including for bots") a shot the aim assist pointed, or a bot's before it has settled its aim: the body only
static const float HIP_SPREAD[NGUNS] = { 0, 0.030f, 0.040f, 0.045f, 0.085f, 0, 0.080f };   // 5.1.7 from the hip (not down the sights): never tighter than this, radians (a no-scoped sniper is a guess)
static void dmgNum(V3 at, float v, int kind, int who) {
    for (auto& d : dmgNums) if (d.who == who && d.kind == kind && d.age < 0.12f) { d.v += v; return; }   // (a shotgun's pellets: one number)
    dmgNums.push_back({ at + V3(0, 0.3f, 0), v, 0, kind, who }); dmgNumCount++; if (dmgNums.size() > 24) dmgNums.erase(dmgNums.begin());
}
static int footPickups = 0, forceGun = -1;                                    // forceGun: --gun N (tests): you step out holding it
static void nadeDraw(Prog& p);   // (grenade.h, 2.9.9.29)
struct Shell { V3 p, v; float life, age; int by; bool fake = false; };     // a launcher round in flight (fake: somebody else's online, drawn but harmless here)
static float& ROCKET_V = cv::f("gun_rocket_speed", 48, 5, 300, "metres a second"); static const float ROCKET_LIFE = 3.0f;   // 3.9.6 the rocket launcher's rocket: its speed, how long it flies
static std::vector<Shell> shells;
// blood: a spray where a shot lands, splats on the ground that fade, and (after a grenade) the pieces
struct Splat { V3 p; float r, age; };
enum { K_PART = 0, K_MEAT = 2, K_COG = 3, K_HEAD = 4, K_HELMET = 5 };   // (5.6.1 a helmet shot off)   // (5.6.0 a gib's kind: a body part, a chunk of meat, a cog, a blown-off head)
struct Gib { V3 p, v; float rx = 0, ry = 0, spinX = 0, spinY = 0, age = 0; int part = 0, paint = 0; bool robot = false; V3 col; int kind = K_PART; };   // (5.6.0 each field its default: a burst's pieces left paint unset, and PAINTS[] was read past its end)   // robot: a mini Warden's piece (part: a mech::P_ part, col its paint)   // part: 0 torso, 1 helmet, 2 upper arm, 3 forearm, 4 thigh, 5 shin
static std::vector<Splat> splats; static std::vector<Gib> gibs; static int gibCount = 0;   // gibCount: test metric
static const V3 BLOOD(0.42f, 0.015f, 0.02f);

static V3 yawDir(float yaw) { return V3(sinf(yaw), 0, cosf(yaw)); }
static V3 yawRight(float yaw) { return V3(-cosf(yaw), 0, sinf(yaw)); }      // to the right of someone facing `yaw`
static int shdAlive() { int n = 0; for (auto& f : fighters) if (f.on && f.alive) n++; return n; }
static V3 earPos() { if (shdSpectate && shdWatch >= 0 && shdWatch < NSLOT && fighters[shdWatch].on) return fighters[shdWatch].pos; return me.on ? me.pos : player.pos; }   // where sounds are heard from (5.0.2 watching someone: where they are)
static bool canSee(V3 a, V3 b, bool cars);
// 6.9.2 one of a group of recordings (sounds_world.h), placed: a small sound, gone by 70 m, muffled round a corner
static void hear(int g, V3 at, float vol, float rate = 1, float delay = 0) {
    if (otherWorld(at)) return; const V3 d = at - earPos(); const float dist = len(d); float k = clampf(1.15f - dist / 70, 0, 1) * vol; if (k < 0.03f || !adev) return; k /= 1 + dist / 22;
    const float pan = dist > 0.8f ? dot(d * (1 / dist), yawRight(me.on ? footYaw : player.yaw)) : 0; float lp = clampf(1.05f - dist / 80, 0.15f, 1); if (dist > 3 && k > 0.05f && !canSee(earPos() + V3(0, 1.4f, 0), at + V3(0, 0.6f, 0), false)) { k *= 0.55f; lp *= 0.35f; }
    gsfx::play(gsfx::pick(g), k * sqrtf(1 - 0.75f * pan), k * sqrtf(1 + 0.75f * pan), lp, rate * gsfx::wobble(), pan, delay); }
static void sfx(V3 at, float f, float dur, float vol, int type = 0, float slide = 0, float delay = 0) { if (otherWorld(at)) return; gsfx::Rec r; if (adev && gsfx::asRecorded(f, dur, type, slide, r)) { hear(r.g, at, vol * r.k, r.rate, delay); return; } float k = clampf(1.15f - len(at - earPos()) / 70, 0, 1); if (k > 0.03f) tone(f, dur, vol * k, type, slide, delay); }
#include "gore.h"   // 5.6.0 meat, cogs, sparks; the heart
// 2.9.9.30 a sample from gunsfx.h, placed: by your ear, louder and on its side, duller further off (heard out to 180 m)
static int sndOccluded = 0;   // (4.4 the tests: sounds heard through a wall)
static void placedSfx(int s, V3 at, float vol = 1) {
    if (s < 0 || otherWorld(at)) return; V3 d = at - earPos(); float dist = len(d); if (dist > 180) return;
    float g = vol / (1 + dist / 16), pan = dist > 0.8f ? dot(d * (1 / dist), yawRight(me.on ? footYaw : player.yaw)) : 0;
    float lpK = clampf(1.05f - dist / 150, 0.10f, 1), rate = 0.96f + 0.08f * (float)(rand() % 1000) / 1000;
    if (dist > 3 && dist < 120 && !canSee(earPos() + V3(0, 1.4f, 0), at + V3(0, 0.6f, 0), false)) { g *= 0.5f; lpK *= 0.3f; sndOccluded++; }   // (4.4 round a corner, behind a wall: quieter and muffled)
    gsfx::play(s, g * sqrtf(0.5f * (1 - 0.75f * pan)) * 1.41f * 0.55f, g * sqrtf(0.5f * (1 + 0.75f * pan)) * 1.41f * 0.55f, lpK, rate, pan);
}
static void gunSound(int g, V3 at) {
    static const int S[NGUNS] = { gsfx::S_FISTS, gsfx::S_PISTOL, gsfx::S_RIFLE, gsfx::S_SMG, gsfx::S_SHOTGUN, gsfx::S_LAUNCHER, gsfx::S_SNIPER };
    if (!gsfx::smp[S[g]].empty()) { placedSfx(S[g], at); return; }   // (2.9.9.30 the guns' own sounds; below, the old tones, before they're made)
    if (g == G_FISTS) { sfx(at, 700, 0.09f, 0.30f, 1, -500); }
    else if (g == G_PISTOL) { sfx(at, 2600, 0.10f, 0.50f, 1, -1800); sfx(at, 160, 0.08f, 0.45f, 0, -60); }
    else if (g == G_RIFLE) { sfx(at, 3000, 0.16f, 0.60f, 1, -2300); sfx(at, 130, 0.12f, 0.55f, 0, -50); }
    else if (g == G_SMG) { sfx(at, 3400, 0.06f, 0.32f, 1, -1500); sfx(at, 210, 0.05f, 0.25f, 0, -80); }
    else if (g == G_SHOTGUN) { sfx(at, 1500, 0.28f, 0.75f, 1, -900); sfx(at, 90, 0.20f, 0.6f, 0, -30); }
    else if (g == G_SNIPER) { sfx(at, 2400, 0.22f, 0.8f, 1, -2000); sfx(at, 95, 0.30f, 0.7f, 0, -25); sfx(at, 600, 0.6f, 0.12f, 1, -500); }   // (2.9.9.29 a crack, a boom, a long tail)
    else { sfx(at, 700, 0.5f, 0.5f, 1, 1500); sfx(at, 120, 0.25f, 0.5f, 0, -50); }
}
static bool suppressed(const Fighter& f);
static void gunSoundOf(const Fighter& f, int g, V3 at) {   // (5.7.0 suppressed: a soft cough, a quarter as loud, dull)
    if (suppressed(f)) { hear(ws::SUPPRESSED, at, g == G_SNIPER || g == G_SHOTGUN ? 1.0f : 0.7f, g == G_SNIPER || g == G_SHOTGUN ? 0.8f : 1.0f); return; } gunSound(g, at); }
static int fakeKeys = -1;                                                    // --keys N (tests): as if that many keys had been found
static int totalKeys() { if (fakeKeys >= 0) return fakeKeys; int n = 0; for (int t = 0; t < NTRACKS_KEYS; t++) n += keyCount(t); return n; }
static bool gunUnlocked(int g) { return br::on || totalKeys() >= GUNS[g].keys; }   // (5.0 the battle royale, Pub Dick's BG: no keys to find; every gun can be picked up)
static int gunsUnlocked() { int n = 0; for (int g = 0; g < NGUNS; g++) if (gunUnlocked(g)) n++; return n; }
static V3 avatarPos() { return me.on ? me.pos : player.pos; }                // you, wherever you are: on foot or in the car
static bool racersAreTargets() { return !showdownOn && state == RACE && !netRace && showAI(); }   // out of the car in a race: the racers can be shot

// ---- what stops a bullet or a body: the ground, buildings, and the cars standing about (cover, in a showdown) ----
static std::vector<Car> extraCars;   // (5.1.7 the battle royale's cars, parked or driven, that you would walk through: br::step fills it each frame)
template <class F> static void eachCar(F fn) {
    if (!player.dead && !carHidden) fn(player); if (showAI()) for (auto& a : ai) if (!a.dead) fn(a);
    for (auto& c : extraCars) fn(c);
    if (netRace) for (auto& r : nc.r) if (r.present && r.racing && !r.car.dead) fn(r.car);
}
static bool carAt(V3 p) {
    bool hit = false;
    eachCar([&](const Car& c) { float dy = p.y - c.pos.y; if (dy < -0.2f || dy > 1.4f) return; float dx = p.x - c.pos.x, dz = p.z - c.pos.z, cy = cosf(c.yaw), sy = sinf(c.yaw);
        if (fabsf(dx * cy - dz * sy) < 1.0f && fabsf(dx * sy + dz * cy) < 2.4f) hit = true; });
    return hit;
}
// 0 nothing, 1 ground or building, 2 a car
static int solidAt(V3 p, bool cars) {
    if (p.y < W.H(p.x, p.z) && !q2Deep(p)) return 1;
    if (!W.flat) for (int bi : W.cell(p.x, p.z)) {
        if (const int h = W.hullOf(bi); h >= 0) { bool in = false; W.hullNear(h, p.x, p.z, 0, p.y, p.y, [&](const Box& b) { if (in || p.y > b.top || p.y < b.y0) return; const float dx = p.x - b.cx, dz = p.z - b.cz; in = fabsf(dx * b.ca - dz * b.sa) < b.hx && fabsf(dx * b.sa + dz * b.ca) < b.hz; }); if (in) return 1; continue; }   // (6.1 a tower: its pieces)
        const Box& b = W.boxes[bi]; if (p.y > b.top || p.y < b.y0) continue; float dx = p.x - b.cx, dz = p.z - b.cz;
        if (fabsf(dx * b.ca - dz * b.sa) < b.hx && fabsf(dx * b.sa + dz * b.ca) < b.hz) return 1;
    }
    for (const World::Disc& d : W.discs) if (p.y >= d.y0 && p.y <= d.top && (p.x - d.x) * (p.x - d.x) + (p.z - d.z) * (p.z - d.z) < d.r * d.r) return 1;
    return cars && carAt(p) ? 2 : 0;
}
// distance to the first solid thing along a ray (maxT if it is clear all the way)
// 6.1 along a ray to the first solid box of a tower (engine/towers.h), exactly: the walk below looks every 0.6 m, and a tower's
// walls are 0.3 m thick outside and 0.12 inside: the camera and shots went through them. maxT if none
static float rayTowers(V3 o, V3 d, float maxT) {
    float best = maxT; const float dl = d.x * d.x + d.z * d.z;
    for (size_t t = 0; t < W.hgrid.size(); t++) { const World::HullGrid& g = W.hgrid[t]; if (!g.nx) continue; const float R = 0.75f * World::HG * (g.nx + g.nz), fx = g.cx - o.x, fz = g.cz - o.z, u = dl > 1e-8f ? clampf((fx * d.x + fz * d.z) / dl, 0, best) : 0, ex = fx - d.x * u, ez = fz - d.z * u; if (ex * ex + ez * ez > R * R) continue;   // (it goes nowhere near)
        const float ylo = std::min(o.y, o.y + d.y * best), yhi = std::max(o.y, o.y + d.y * best); if (yhi < g.y0 || ylo > g.y0 + g.ny * World::TW_F) continue;
        // along the ray through the tower's squares, one after another, till something is hit before the next
        const float ox = o.x - g.cx, oz = o.z - g.cz, lx = ox * g.ca - oz * g.sa - g.x0, lz = ox * g.sa + oz * g.ca - g.z0, dx = d.x * g.ca - d.z * g.sa, dz = d.x * g.sa + d.z * g.ca, X = g.nx * World::HG, Z = g.nz * World::HG;
        float t0 = 0, t1 = best; { const float P0[2] = { lx, lz }, D0[2] = { dx, dz }, M[2] = { X, Z }; bool in = true; for (int k = 0; k < 2 && in; k++) { if (fabsf(D0[k]) < 1e-7f) { in = P0[k] >= 0 && P0[k] <= M[k]; continue; } float a = -P0[k] / D0[k], e = (M[k] - P0[k]) / D0[k]; if (a > e) std::swap(a, e); t0 = std::max(t0, a); t1 = std::min(t1, e); in = t0 <= t1; } if (!in) continue; }
        int i = std::max(0, std::min(g.nx - 1, (int)((lx + dx * t0) / World::HG))), j = std::max(0, std::min(g.nz - 1, (int)((lz + dz * t0) / World::HG)));
        for (int guard = 0; guard < 64; guard++) {
            const float tx = dx > 1e-7f ? ((i + 1) * World::HG - lx) / dx : dx < -1e-7f ? (i * World::HG - lx) / dx : 1e9f, tz = dz > 1e-7f ? ((j + 1) * World::HG - lz) / dz : dz < -1e-7f ? (j * World::HG - lz) / dz : 1e9f, tn = std::min(std::min(tx, tz), t1);
            const float ya = o.y + d.y * t0, yb = o.y + d.y * tn; const int k0 = World::hgy(g, std::min(ya, yb)), k1 = World::hgy(g, std::max(ya, yb));
            for (int k = k0; k <= k1; k++) { const int c = (k * g.nz + j) * g.nx + i; for (int q = g.start[c]; q < g.start[c + 1]; q++) { const Box& b = W.tboxes[g.item[q]]; if (b.top < ylo || b.y0 > yhi) continue; const float bx = o.x - b.cx, bz = o.z - b.cz;
                const float ro[3] = { bx * b.ca - bz * b.sa, o.y, bx * b.sa + bz * b.ca }, rd[3] = { d.x * b.ca - d.z * b.sa, d.y, d.x * b.sa + d.z * b.ca }, lo[3] = { -b.hx, b.y0, -b.hz }, hi[3] = { b.hx, b.top, b.hz };
                float s0 = 0, s1 = best; bool hit = true; for (int m = 0; m < 3 && hit; m++) { if (fabsf(rd[m]) < 1e-7f) { hit = ro[m] >= lo[m] && ro[m] <= hi[m]; continue; } float a = (lo[m] - ro[m]) / rd[m], e = (hi[m] - ro[m]) / rd[m]; if (a > e) std::swap(a, e); s0 = std::max(s0, a); s1 = std::min(s1, e); hit = s0 <= s1; }
                if (hit && s0 > 1e-4f && s0 < best) best = s0; } }   // (one it starts in is left to the walk)
            if (best <= tn || tn >= t1 - 1e-5f) break; t0 = tn; if (tx < tz) i += dx > 0 ? 1 : -1; else j += dz > 0 ? 1 : -1; if (i < 0 || j < 0 || i >= g.nx || j >= g.nz) break; } }
    return best;
}
static float rayWalk(V3 o, V3 d, float maxT, bool cars, int* what) {
    const float step = 0.6f; if (what) *what = 0;
    for (float t = step; t < maxT + step; t += step) {
        float tt = std::min(t, maxT); int s = solidAt(o + d * tt, cars); if (!s) continue;
        float lo = tt - step, hi = tt; for (int k = 0; k < 5; k++) { float m = (lo + hi) * 0.5f; if (solidAt(o + d * m, cars)) hi = m; else lo = m; }
        if (what) *what = s; return std::max(hi, 0.0f);
    }
    return maxT;
}
static float rayWorld(V3 o, V3 d, float maxT, bool cars, int* what = nullptr) {
    const float tw = rayTowers(o, d, maxT), r = rayWalk(o, d, tw, cars, what); if (tw < maxT && r >= tw - 1e-3f) { if (what) *what = 1; return tw; } return r;
}
static bool canSee(V3 a, V3 b, bool cars) { V3 d = b - a; float L = len(d); if (L < 1.2f) return true; if (q2Deep(a) && W.ctRay(a, d * (1 / L), L - 0.8f) < L - 0.81f) return false; return rayWorld(a, d * (1 / L), L - 0.8f, cars) >= L - 0.81f; }   // (4.6 in a Quake 2 level its walls are the collider's triangles: they hide too)
// 4.4 what the place you're in sounds like (audio.h acou): rays out from your ear, a dozen round and one up. Walls all
// round and a roof: a tunnel or a hall; walls either side and open sky: a street that echoes; in a shop: a small room
static float acouT = 0; static float acouRays[3] = {};   // (the tests: walls hit, their mean distance, a roof)
static V3 sndTestAt(0, -1e9f, 0);   // (--sndat X Y Z, tests: a rifle shot from there, 0.6 s in, to hear whether it is through a wall)
static void acoustics(float dt) {
    { static float tt = 0; static bool done = false; tt += dt; if (!done && tt > 0.6f && sndTestAt.y > -1e8f) { done = true; placedSfx(gsfx::S_RIFLE, sndTestAt); } }
    acouT -= dt; if (acouT > 0) return; acouT = 0.12f;
    V3 ear = earPos() + V3(0, me.on ? 1.5f : 1.1f, 0); int hits = 0; float sum = 0;
    for (int k = 0; k < 12; k++) { float a = k * 0.5236f; float t = rayWorld(ear, V3(sinf(a), 0, cosf(a)), 60, false); if (t < 59.5f) { hits++; sum += t; } }
    float up = rayWorld(ear, V3(0, 1, 0), 30, false); bool roof = up < 29.5f || W.dry(ear.x, ear.z);
    bool room = false; for (size_t z = 0; z + 11 <= W.zones.size() && !room; z += 11) { const float* q = &W.zones[z]; float dx = ear.x - q[0], dz = ear.z - q[2];
        float lx = dx * q[7] + dz * q[8], lz = dx * q[9] + dz * q[10]; room = fabsf(lx) < q[3] + 0.1f && fabsf(lz) < q[4] + 0.1f && ear.y > q[5] - 0.3f && ear.y < q[6] + 0.3f; }
    float md = hits ? sum / hits : 60; acouRays[0] = (float)hits; acouRays[1] = md; acouRays[2] = roof ? 1.0f : 0.0f;
    if (room) { acou.kind = 2; acou.wet = 0.32f; acou.t60 = 0.45f; acou.pre = 0.004f; acou.damp = 0.25f; acou.echoG = 0; }
    else if (roof && hits >= 6) { acou.kind = 3; acou.wet = 0.42f; acou.t60 = clampf(1.2f + md * 0.08f, 1.2f, 3.2f); acou.pre = 0.018f; acou.damp = 0.45f; acou.echoT = clampf(2 * md / 343, 0.02f, 0.35f); acou.echoG = 0.18f; }
    else if (hits >= 4) { acou.kind = 1; acou.wet = 0.10f + 0.01f * hits; acou.t60 = 0.9f; acou.pre = 0.012f; acou.damp = 0.5f; acou.echoT = clampf(2 * md / 343, 0.03f, 0.35f); acou.echoG = 0.12f + 0.02f * hits; }
    else { acou.kind = 0; acou.wet = 0.04f; acou.t60 = 0.5f; acou.pre = 0.01f; acou.damp = 0.6f; acou.echoG = 0; }
}
// 2.8 how high a car's top is at a point in its own axes (lx across, lz forward): the roof over the cabin, else the bonnet and boot
static float carTopLocal(float lx, float lz) { return lz > -1.15f && lz < 0.15f && fabsf(lx) < 0.8f ? 1.32f : 0.95f; }
static void pushFromCars(V3& p, V3& vel, float rad) {
    eachCar([&](const Car& c) {
        if (fabsf(p.y - c.pos.y) > 1.6f) return; float cy = cosf(c.yaw), sy = sinf(c.yaw), dx = p.x - c.pos.x, dz = p.z - c.pos.z, lx = dx * cy - dz * sy, lz = dx * sy + dz * cy;
        float qx = clampf(lx, -1.0f, 1.0f), qz = clampf(lz, -2.4f, 2.4f), ex = lx - qx, ez = lz - qz, d2 = ex * ex + ez * ez; if (d2 >= rad * rad) return;
        if (p.y > c.pos.y + carTopLocal(qx, qz) - 0.3f) return;   // (up on it, or as good as: they stand on it instead)
        float nx, nz, pen;
        if (d2 < 1e-6f) { float px = 1.0f - fabsf(lx), pz = 2.4f - fabsf(lz); if (px < pz) { nx = lx > 0 ? 1.0f : -1.0f; nz = 0; pen = px + rad; } else { nx = 0; nz = lz > 0 ? 1.0f : -1.0f; pen = pz + rad; } }
        else { float d = sqrtf(d2); nx = ex / d; nz = ez / d; pen = rad - d; }
        float wx = cy * nx + sy * nz, wz = -sy * nx + cy * nz; p.x += wx * pen; p.z += wz * pen;
        float vn = vel.x * wx + vel.z * wz; if (vn < 0) { vel.x -= wx * vn; vel.z -= wz * vn; }
    });
}

// ---- 2.8 standing on things, and climbing: car tops count as ground; a ledge in front can be mantled ----
// the top of a car under p, for someone at height curY (-1e9: no car there, or its top is well above them)
static float carTopAt(V3 p, float curY) {
    float g = -1e9f;
    eachCar([&](const Car& c) { float dx = p.x - c.pos.x, dz = p.z - c.pos.z, cy = cosf(c.yaw), sy = sinf(c.yaw), lx = dx * cy - dz * sy, lz = dx * sy + dz * cy;
        if (fabsf(lx) > 0.95f || fabsf(lz) > 2.3f) return; float top = c.pos.y + carTopLocal(lx, lz); if (curY >= top - 0.9f && top > g) g = top; });
    return g;
}
static float footGround(V3 p, float curY) { if (q2Deep(p)) return W.ctFloor(p.x, p.z, curY); return std::max(std::max(W.ground(p.x, p.z, curY), carTopAt(p, curY)), W.ctFloor(p.x, p.z, curY)); }   // (3.9.8 and the triangle collider's floors: rocks)
static float fGround(const Fighter& f, V3 p, float curY) { return f.mini && !q2Deep(p) ? W.ground(p.x, p.z, curY) : footGround(p, curY); }   // (a mini Warden with its jetpack keeps off the cars, as before)
// 3.9.12 the collision probe (--colprobe): short level rays at knee and chest height from points round you; where one meets
// a drawn triangle of the props but nothing solid stops a body before it, that's something walked through. Grouped by
// the phase of the build that made the triangle; a few of each with where they are and their colour
static const int Q2_LAD = 10000, Q2_LIFT = 20000, Q2_DROP = 30000;   // (5.8.3 Q2_DROP up: a way down off a ledge, nav.h: walked off, not climbed)
   // (5.0.5 nav.h: a link's id from Q2_LAD up is one of the Quake 2 level's ladders, its box id + Q2_LAD; from Q2_LIFT up one of its lifts)
static int navWantLad[NSLOT] = {}; static int qClimb[NSLOT] = {}; static V3 navLadEnd[NSLOT], navLadFrom[NSLOT], qEnd[NSLOT], qFrom[NSLOT]; static float qClimbT[NSLOT] = {}; static int qLift[NSLOT] = {}; static int botLadders = 0;   // (5.4.2 NSLOT long, for fifty bots: 32 before. 3.9.15 nav.h: the ladder each walker's way goes up (+(i+1)) or down (-(i+1)). Bots that took one. 5.0.5 qClimb, qEnd, qClimbT: a bot on a Quake 2 ladder, which way, to where (navLadEnd, from nav.h), how long)
static bool colProbeOn = false; static int colProbeRes[4] = {};   // (rays, met something drawn, walked through something solid-looking, the fullest cell)
static void colProbe() {
    const MB& m = W.keptProps; if (m.idx.empty()) { fprintf(stderr, "colprobe: no props kept\n"); return; }
    const float CS = 4; std::unordered_map<long long, std::vector<unsigned>> g;
    auto key = [&](int i, int j) { return (long long)i * 100000 + j; };
    for (unsigned t = 0; t + 2 < m.idx.size(); t += 3) { const Vtx &a = m.v[m.idx[t]], &b = m.v[m.idx[t + 1]], &c = m.v[m.idx[t + 2]];
        float x0 = std::min({ a.px, b.px, c.px }), x1 = std::max({ a.px, b.px, c.px }), z0 = std::min({ a.pz, b.pz, c.pz }), z1 = std::max({ a.pz, b.pz, c.pz });
        if (x1 - x0 > 60 || z1 - z0 > 60) continue;
        for (int i = (int)floorf(x0 / CS); i <= (int)floorf(x1 / CS); i++) for (int j = (int)floorf(z0 / CS); j <= (int)floorf(z1 / CS); j++) g[key(i, j)].push_back(t); }
    auto phase = [&](unsigned t) { const char* n = "?"; for (const auto& p : W.phaseAt) { if (!strcmp(p.name, "terrain mesh")) break; if (p.idx <= t) n = p.name; } return n; };
    std::unordered_map<std::string, int> hits, rays, kinds; std::unordered_map<std::string, V3> kindAt; std::unordered_map<std::string, std::vector<std::string>> ex; Rng r; r.s = 4242; int total = 0;
    V3 c0 = avatarPos();
    for (int k = 0; k < 60000; k++) {
        float a = r.f() * 6.2832f, d = sqrtf(r.f()) * 300; float x = c0.x + cosf(a) * d, z = c0.z + sinf(a) * d;
        float gy = footGround(V3(x, 0, z), 1e9f); if (gy < -50 || solidAt(V3(x, gy + 0.5f, z), false)) continue;
        if (W.H(x, z) < 0.3f && gy <= W.H(x, z) + 0.01f) continue;   // (the sea)
        float ya = r.f() * 6.2832f; V3 dir(cosf(ya), 0, sinf(ya));
        for (float hh : { 0.45f, 1.2f }) { V3 o(x, gy + hh, z); const float L = 2.5f; total++;
            float best = L; unsigned bt = 0; bool any = false;
            for (int i = (int)floorf(std::min(o.x, o.x + dir.x * L) / CS); i <= (int)floorf(std::max(o.x, o.x + dir.x * L) / CS); i++)
                for (int j = (int)floorf(std::min(o.z, o.z + dir.z * L) / CS); j <= (int)floorf(std::max(o.z, o.z + dir.z * L) / CS); j++) {
                    auto it = g.find(key(i, j)); if (it == g.end()) continue;
                    for (unsigned t : it->second) { const Vtx &A = m.v[m.idx[t]], &B = m.v[m.idx[t + 1]], &C = m.v[m.idx[t + 2]];
                        V3 p0(A.px, A.py, A.pz), e1 = V3(B.px, B.py, B.pz) - p0, e2 = V3(C.px, C.py, C.pz) - p0, pv = cross(dir, e2); float det = dot(e1, pv);
                        if (fabsf(det) < 1e-7f) continue; float inv = 1 / det; V3 tv = o - p0; float u = dot(tv, pv) * inv; if (u < 0 || u > 1) continue;
                        V3 qv = cross(tv, e1); float v = dot(dir, qv) * inv; if (v < 0 || u + v > 1) continue; float tt = dot(e2, qv) * inv;
                        if (tt > 0.02f && tt < best) { best = tt; bt = t; any = true; } } }
            if (!any) continue;
            bool stopped = rayWorld(o, dir, best + 0.3f, true) < best + 0.3f || W.ctRay(o, dir, best + 0.3f) < best + 0.3f;
            V3 hp = o + dir * best; if (!stopped) { float fy = footGround(hp + dir * 0.05f, o.y); if (fy > o.y - 0.05f) stopped = true; }   // (a step you'd walk up)
            std::string ph = phase(bt); rays[ph]++; colProbeRes[1]++;
            if (!stopped) { const Vtx& A0 = m.v[m.idx[bt]]; char kb[96]; snprintf(kb, sizeof kb, "%s %s col %.2f %.2f %.2f", ph.c_str(), gy > W.H(x, z) + 2.5f ? "roof" : "street", A0.r, A0.g, A0.b); kinds[kb]++; kindAt[kb] = hp;
              hits[ph]++; if (ph != "trees" && !(A0.g > A0.r * 1.25f && A0.g > A0.b * 1.25f)) colProbeRes[2]++; if (ex[ph].size() < 8) { const Vtx& A = m.v[m.idx[bt]]; char b[200];
                snprintf(b, sizeof b, "[%.1f,%.2f,%.1f, %.2f,%.2f,%.2f, %.0f, %.2f]", hp.x, hp.y, hp.z, A.r, A.g, A.b, A.mat, hh); ex[ph].push_back(b); } } }
    }
    fprintf(stderr, "colprobe: %d rays\n", total);
    { if (W.ctBuilt != W.ctris.size()) W.ctBuild(); size_t mx = 0, sum = 0; for (auto& kv : W.ctGrid) { mx = std::max(mx, kv.second.size()); sum += kv.second.size(); }
      colProbeRes[0] = total; colProbeRes[3] = (int)mx; int fk = 0; for (auto& kv : W.ctGrid) if (kv.second.size() == mx) fk = kv.first;
      { float cx = (fk / 8192 + 0.5f) * World::CT_CELL - HALF, cz = (fk % 8192 + 0.5f) * World::CT_CELL - HALF; uint64_t t0 = prof::now(); int n = 2000;
        for (int i = 0; i < n; i++) { V3 p(cx + (i % 7) * 0.3f, W.ctFloor(cx, cz, 1e9f), cz); V3 v; W.ctPush(p, 0.4f, v); (void)W.ctFloor(p.x, p.z, p.y + 0.5f); }
        fprintf(stderr, "colprobe: a push and a floor in the fullest cell: %.1f us\n", (prof::now() - t0) * 1e6 / (double)prof::freq() / n); } fprintf(stderr, "colprobe: %zu triangles, %zu cells, %zu in the fullest, %.0f a cell\n", W.ctris.size(), W.ctGrid.size(), mx, W.ctGrid.empty() ? 0.0 : (double)sum / W.ctGrid.size()); }
    { std::vector<std::pair<int, std::string>> v; for (auto& kv : kinds) v.push_back({ kv.second, kv.first }); std::sort(v.rbegin(), v.rend());
      for (size_t i = 0; i < v.size() && i < 40; i++) { V3 q = kindAt[v[i].second]; fprintf(stderr, "  %5d  %-48s at %.1f %.2f %.1f\n", v[i].first, v[i].second.c_str(), q.x, q.y, q.z); } }
    for (auto& kv : rays) { fprintf(stderr, "  %-12s met %5d, walked through %5d", kv.first.c_str(), kv.second, hits[kv.first]); for (auto& e : ex[kv.first]) fprintf(stderr, "\n      %s", e.c_str()); fprintf(stderr, "\n"); }
}
// 6.1 (the user: "BR needs balancing") the guns against each other in the battle royale, from tests/br_balance.py's matches: the
// starter pistol had a third of all the kills, the SMG and the shotgun next to none. A share of each gun's usual damage
static const float BR_BOT[NGUNS] = { 1, 2.9f, 2.3f, 1.5f, 1.05f, 2.3f, 2.3f };   // (how much worse than the gun a bot shoots: one number for all had a bot's SMG and shotgun hit nothing)
static float& BR_DMG = cv::f("br_damage", 0.6f, 0.05f, 5, "battle royale: how much of its damage a gun does, whoever holds it (1: as before 7.0.2)");   // (the user: "bring the weapon damage down to 60%")
static float brGun(int g) { static const float K[NGUNS] = { 1, 0.86f, 0.84f, 1.36f, 1.15f, 1, 1.0f }; return br::on && g >= 0 && g < NGUNS ? K[g] * (g == G_FISTS ? 1.0f : BR_DMG) : 1.0f; }
static float headY(const Fighter& t) { return t.mini ? 1.62f : 1.74f - 0.46f * t.crouchK - 0.30f * t.slideK; }   // the head's centre above the feet (the headshot)
static float bodyK(const Fighter& t) { return t.mini ? 1.0f : 1 - 0.30f * t.crouchK - 0.18f * t.slideK; }        // how tall the body is (the body shots' heights scale by it)
static float footEyeY(const Fighter& t) { return 1.55f - 0.45f * t.crouchK - 0.28f * t.slideK - 0.10f * t.landK; } // the camera's pivot above the feet
// a ledge ahead along dir (flat, unit) that f can climb: its top between lo and hi metres above the feet, room to stand on it
// and nothing overhead on the way. to: the spot up there
static bool ledgeAhead(const Fighter& f, V3 dir, float lo, float hi, V3& to) {
    for (float d : { 0.30f, 0.55f, 0.80f }) {
        V3 q = f.pos + dir * (FOOT_R + d); float top = footGround(q, f.pos.y + hi), rise = top - f.pos.y;
        if (rise < lo) { if (rise > 0.45f) return false; continue; }   // (a step you walk up: nothing to climb; nothing yet: look further on)
        if (rise > hi || (!q2Deep(q) && W.HW(q.x, q.z) < -0.05f && top < 0.1f)) return false;
        // 6.4 (the user: "can jump through the back wall in buildings into the elevator stairwell") a landing beyond a wall is not a ledge: from
        // over your head and from your chest, nothing between you and the air above it
        { bool wall = false; const V3 e = q - f.pos; const float L = len(V3(e.x, 0, e.z)); const V3 fl = V3(e.x, 0, e.z) * (1 / std::max(L, 0.01f)); for (float y : { std::max(top + 0.35f, f.pos.y + 1.1f), top + 1.2f }) { const V3 o(f.pos.x, y, f.pos.z); int w = 0; if (rayTowers(o, fl, L) < L - 0.01f || (!q2Deep(q) && W.ctRay(o, fl, L) < L - 0.01f)) wall = true; (void)w; } if (wall) return false; }
        if (q2Deep(q) && q2SolidFn) { const V3 e = q - f.pos; const float L = len(V3(e.x, 0, e.z)); for (float y : { std::max(top + 0.35f, f.pos.y + 1.1f), top + 1.2f }) for (float k = 0; k <= 1.001f; k += 0.1f) if (q2SolidFn(V3(f.pos.x + e.x * k, y, f.pos.z + e.z * k))) return false; (void)L; }   // 6.4.1 (the user: "There is a pillar you can clip through"): nor in a Quake 2 level, through its walls and pillars or on to a ceiling
        V3 s = q + dir * 0.25f; if (fabsf(footGround(s, top + 0.5f) - top) > 0.2f) s = q;   // (a thin wall: stand on its edge)
        for (float h = 0.2f; h < 1.8f; h += 0.4f) if (solidAt(V3(s.x, top + h, s.z), false) || solidAt(V3(f.pos.x, f.pos.y + 1.7f + h * 0.3f, f.pos.z) + dir * 0.3f, false)) return false;
        to = V3(s.x, top, s.z); return true;
    }
    return false;
}
// what the moves did, for the tests (--sim report)
static struct FootMoves { int jumps = 0, slides = 0, mantles = 0, lands = 0, ladderTops = 0; float climbs = 0;   // (3.9.4 ladders: hauled over the top, metres climbed)
    float jumpFrom = 0, peak = 0, airT = 0, slideFrom[2] = {}, slideDist = 0, slideT = 0, mantleRise = 0, minHead = 9; } fmv;

// ---- targets: another fighter, or (out of the car in a race) a racer ----
// (100 + i: the rooftop mini Warden jetdrop::ms[i], 2.6.3: lock-on finds them too)
static bool tgtAlive(int t) { if (t >= 500) return q2mon::alive(t - 500); if (t >= 100) return t - 100 < jetdrop::count(); if (t == FT_CAR) return roamCarTarget && !me.on && !player.dead; return t >= FT_AI ? (t - FT_AI < NAI && !ai[t - FT_AI].dead && racersAreTargets()) : (t >= 0 && t < NSLOT && (fighters[t].on || br::driving(t)) && fighters[t].alive && !br::hidden(t)); }
static V3 tgtPos(int t) { if (t >= 500) return q2mon::posOf(t - 500) + V3(0, q2mon::midOf(t - 500), 0); if (t >= 100) return jetdrop::posOf(t - 100) + V3(0, 1.1f, 0); if (t == FT_CAR) return player.pos + V3(0, 0.7f, 0); return t >= FT_AI ? ai[t - FT_AI].pos + V3(0, 0.7f, 0) : fighters[t].pos + V3(0, 1.1f * bodyK(fighters[t]), 0); }
// the best target for f: close to the direction yawRef (the camera, for you), in range and in view. The one already held is preferred, so the lock does not flicker
static int pickFoe(const Fighter& f, float yawRef, float cone) {
    int best = -1; float bs = 1e9f, range = GUNS[f.gun].range * 1.1f; V3 eye = f.pos + V3(0, 1.4f, 0);
    auto consider = [&](int t, bool cars) {
        V3 d = tgtPos(t) - eye; float dist = len(d); if (dist > range) return;
        float ang = fabsf(wrapPi(atan2f(d.x, d.z) - yawRef)); if (ang > cone) return;
        float sc = ang + dist / range * 0.6f - (t == f.target ? 0.35f : 0.0f); if (sc >= bs || !canSee(eye, tgtPos(t), cars)) return;
        bs = sc; best = t;
    };
    for (int i = 0; i < NSLOT; i++) if (i != f.id && tgtAlive(i)) consider(i, true);
    if (racersAreTargets()) for (int k = 0; k < NAI; k++) if (tgtAlive(FT_AI + k)) consider(FT_AI + k, false);
    if (!f.bot) for (int k = 0; k < jetdrop::count(); k++) consider(100 + k, false);
    if (!f.bot) for (int k = 0; k < q2mon::count(); k++) if (q2mon::alive(k) && q2mon::isFoe(k)) consider(500 + k, false);   // (4.6 Quake 2's monsters)
    return best;
}

// ---- blood ----
static void splat(V3 at, float r) { if (splats.size() >= 140) splats.erase(splats.begin()); V3 q = at; q.y = W.ground(at.x, at.z, at.y + 1.0f); if (W.HW(q.x, q.z) < -0.05f && q.y < 0.1f) return; splats.push_back({ q, r, 0 }); }
// a shot has gone in at `at`, travelling along dir: red spray out the far side, and drops on the ground beyond
static void bleed(V3 at, V3 dir, float dmg) {
    int n = 5 + (int)std::min(dmg, 40.0f) / 4;
    for (int i = 0; i < n; i++) spawn(at, dir * grng.r(1.5f, 5.5f) + V3(grng.r(-1.6f, 1.6f), grng.r(-0.3f, 2.6f), grng.r(-1.6f, 1.6f)), grng.r(0.3f, 0.6f), grng.r(0.05f, 0.11f), 0, BLOOD * grng.r(0.8f, 1.5f), 1, 0, -11);
    spawn(at, dir * 1.2f, 0.28f, 0.28f, 1.2f, BLOOD * 1.3f, 0.55f, 0, 0);
    for (int i = 0; i < 1 + (dmg > 12 ? 1 : 0); i++) splat(at + dir * grng.r(0.3f, 1.8f) + V3(grng.r(-0.5f, 0.5f), 0, grng.r(-0.5f, 0.5f)), grng.r(0.14f, 0.32f));
}
// a grenade went off beside them: nothing left but pieces, a red cloud and a wide stain
static void gibFighter(Fighter& t, V3 from) {
    if (t.gibbed) return; t.gibbed = true; gibCount++; V3 c = t.pos + V3(0, 1.0f, 0);
    if (t.mini) {   // a mini Warden bursts into pieces of Warden: armour, legs, its head, its cannon; sparks and smoke, no blood
        static const int RP[13] = { mech::P_TORSO, mech::P_HEAD, mech::P_PELVIS, mech::P_THIGH, mech::P_THIGH, mech::P_SHIN, mech::P_SHIN, mech::P_FOOT, mech::P_FOOT, mech::P_UPPER, mech::P_UPPER, mech::P_CANNON, mech::P_CLAW };
        V3 col = t.paint ? V3(0.05f, 0.20f, 0.30f) : V3(0.42f, 0.07f, 0.04f);
        for (int i = 0; i < 13; i++) {
            Gib g; g.p = c + V3(grng.r(-0.3f, 0.3f), grng.r(-0.6f, 0.6f), grng.r(-0.3f, 0.3f)); V3 out = g.p - from; out.y = 0; float L = len(out); out = L > 0.05f ? out * (1 / L) : V3(grng.r(-1, 1), 0, grng.r(-1, 1));
            g.v = out * grng.r(4, 12) + V3(grng.r(-3, 3), grng.r(5, 12), grng.r(-3, 3)); g.rx = grng.r(0, 6.28f); g.ry = grng.r(0, 6.28f); g.spinX = grng.r(-14, 14); g.spinY = grng.r(-9, 9); g.age = 0; g.part = RP[i]; g.paint = 0; g.robot = true; g.col = col; gibs.push_back(g);
        }
        for (int i = 0; i < 60; i++) { V3 d = norm(V3(grng.r(-1, 1), grng.r(-0.2f, 1.3f), grng.r(-1, 1))); spawn(c, d * grng.r(3, 14), grng.r(0.3f, 0.8f), 0.08f, 0, V3(4, 2.6f, 0.8f), 1, 1, -9); }   // sparks
        for (int i = 0; i < 8; i++) spawn(c + V3(grng.r(-0.5f, 0.5f), grng.r(-0.4f, 0.6f), grng.r(-0.5f, 0.5f)), V3(grng.r(-1, 1), grng.r(0.5f, 2.5f), grng.r(-1, 1)), grng.r(0.8f, 1.4f), 1.0f, 2.8f, V3(0.25f, 0.25f, 0.27f), 0.6f, 0, 0.3f);   // smoke
        hear(ws::CRASH, t.pos, 1.0f, 0.9f); hear(ws::HIT_ROBOT, t.pos, 0.9f, 0.8f, 0.05f); placedSfx(gsfx::S_SPARKS, t.pos, 0.8f); return;
    }
    static const int PARTS[11] = { 0, 1, 2, 2, 3, 3, 4, 4, 5, 5, 0 };
    for (int i = 0; i < 11; i++) {
        Gib g; g.p = c + V3(grng.r(-0.25f, 0.25f), grng.r(-0.6f, 0.6f), grng.r(-0.25f, 0.25f)); V3 out = g.p - from; out.y = 0; float L = len(out); out = L > 0.05f ? out * (1 / L) : V3(grng.r(-1, 1), 0, grng.r(-1, 1));
        g.v = out * grng.r(2, 8) + V3(grng.r(-3, 3), grng.r(4, 10), grng.r(-3, 3)); g.rx = grng.r(0, 6.28f); g.ry = grng.r(0, 6.28f); g.spinX = grng.r(-14, 14); g.spinY = grng.r(-9, 9); g.age = 0; g.part = PARTS[i]; g.paint = t.paint; gibs.push_back(g);
    }
    for (int i = 0; i < 70; i++) { V3 d = norm(V3(grng.r(-1, 1), grng.r(-0.2f, 1.3f), grng.r(-1, 1))); spawn(c, d * grng.r(2, 12), grng.r(0.5f, 1.3f), grng.r(0.10f, 0.30f), 0, BLOOD * grng.r(0.7f, 1.6f), 1, 0, -14); }   // chunks
    for (int i = 0; i < 6; i++) spawn(c + V3(grng.r(-0.5f, 0.5f), grng.r(-0.4f, 0.6f), grng.r(-0.5f, 0.5f)), V3(grng.r(-1, 1), grng.r(0.5f, 2), grng.r(-1, 1)), grng.r(0.6f, 1.0f), 0.9f, 2.6f, BLOOD * 1.4f, 0.6f, 0, 0.2f);   // a red cloud
    splat(t.pos, 1.5f); for (int i = 0; i < 16; i++) { float a = grng.r(0, 6.28f), r = grng.r(0.6f, 4.5f); splat(t.pos + V3(cosf(a) * r, 0, sinf(a) * r), grng.r(0.2f, 0.7f)); }
    gore::burst(c, t.pos - from, 1.6f); placedSfx(gsfx::S_SQUELCH, c, 1.3f); placedSfx(gsfx::S_SPARKS, c, 0.8f);   // 5.6.0 meat, cogs and sparks with the rest (5.8.3 heard: a squelch, sparks)
    hear(ws::THUMP, t.pos, 0.9f, 0.8f); hear(ws::HIT_BODY, t.pos, 0.8f, 0.8f, 0.04f);
}
// 5.6.0 (the user: "headshots need to the head to sometimes blow off onto the ground, explode away and the bot fall to its
// knees and then fall completely down"): the head flies off the way the shot went, rolls where it lands; the neck bursts
// (meat, cogs, sparks), and the body kneels and falls (ualbody.h). Which killing headshots: most with a sniper or shotgun,
// more than half with a rifle, under half otherwise (gore's own numbers); --headoff: every one
static int headsOff = 0, helmetHits = 0, helmetsOff = 0; static bool cliHeadOff = false; static V3 lastHeadAt;   // (tests: heads blown off, helmet hits, helmets knocked off, where the last head came off)
static void popHead(Fighter& t, V3 dir) {
    t.headOff = true; headsOff++; lastHeadAt = t.pos;
    V3 h = t.pos + V3(0, 1.62f - 0.45f * t.crouchK, 0); V3 d = len(V3(dir.x, 0, dir.z)) > 0.1f ? norm(V3(dir.x, 0, dir.z)) : yawDir(t.yaw + (float)M_PI);
    Gib g; g.p = h + V3(0, 0.05f, 0); g.v = d * gore::rr(4, 7) + V3(gore::rr(-1, 1), gore::rr(3.5f, 5.5f), gore::rr(-1, 1)); g.rx = 0; g.ry = t.yaw;
    g.spinX = gore::rr(-12, 12); g.spinY = gore::rr(-8, 8); g.age = 0; g.part = 0; g.paint = t.paint; g.kind = K_HEAD; gibs.push_back(g);
    gore::burst(h - V3(0, 0.1f, 0), d, 1.0f); placedSfx(gsfx::S_SQUELCH, h, 1.1f); placedSfx(gsfx::S_SPARKS, h, 0.6f);
    for (int i = 0; i < 5; i++) splat(t.pos + d * gore::rr(0.6f, 2.8f) + V3(gore::rr(-0.6f, 0.6f), 0, gore::rr(-0.6f, 0.6f)), gore::rr(0.2f, 0.5f));
}
static void damageFighter(Fighter& t, float dmg, int by, V3 dir, bool pierce);
#include "laser.h"   // 6.2 the sniper rifle's beam, and the chest it can light
// 5.7.0 (the user: "gunfire needs to show play position on the map briefly"): each shot heard marks where it came from on
// the map for three seconds (one mark a fighter each half second; a suppressed gun leaves none)
struct ShotPing { V3 p; float t; int who; }; static std::vector<ShotPing> shotPings; static float pingAt[64];
static bool suppressed(const Fighter& f);   // (attachments)
static const float PING_HEARD = 60;   // (5.7.0 the user: "gunfire needs to only be visible in a 60m radius")
static int pingsNear = 0, pingsFar = 0;   // (tests: marks made within it of you, and beyond it)
static bool pingHeard(V3 p) { if (!me.on) return false; float dx = p.x - me.pos.x, dz = p.z - me.pos.z; return dx * dx + dz * dz <= PING_HEARD * PING_HEARD; }   // (only gunfire within 60 m shows, on the map and the compass)
static void notePing(const Fighter& f) { if (f.id < 0 || f.id >= 64 || suppressed(f) || T - pingAt[f.id] < 0.5f) return; pingAt[f.id] = T; shotPings.push_back({ f.pos, T, f.id }); if (f.id != 0) ++(pingHeard(f.pos) ? pingsNear : pingsFar); if (shotPings.size() > 200) shotPings.erase(shotPings.begin(), shotPings.begin() + 50); }
#include "senses.h"   // 6.7 what a bot can see and hear
static const int G_CHAIN = G_SMG; static float spool[NSLOT] = {}, spoolA[NSLOT] = {}; static float& SPOOL_T = cv::f("warden_spool", 0.5f, 0, 5, "seconds a mini Warden's chaingun takes to spin up"); static float& CHAIN_CD = cv::f("warden_chain_rate", 0.065f, 0.02f, 1, "seconds between its rounds"); static float& CHAIN_DMG = cv::f("warden_chain_damage", 0.4f, 0, 5, "its rounds' damage, of the SMG's");   // 6.7 (the user: "The need to use their chainguns") a mini Warden's six barrels: how fast they turn, 0..1, and how far round they are. It shoots once they are up to speed
static V3 suppAt[NSLOT]; static float suppT[NSLOT] = {};   // (6.7 a bot shooting at a place, nobody in sight: where, and till when)
namespace kit { static void step(float dt); static void call(Fighter& f, V3 at); }   // (5.7.0 kit.h, below)
static float cliKillHead = -1;   // (5.6.0 tests: --killhead S: S seconds in, you shoot the nearest one standing in the head with the sniper)
static bool cliGear = false;   // (5.6.1 tests: --gear, everyone in all four pieces of armour, once they are on their feet)
// 5.8.3 (the user: "make the suppressor and ir sight come on the higher grade weapons you find rather than a pickup"):
// a rare gun or better comes suppressed (6.2.1 the IR is the goggles'); it goes with the gun (bag 4 and 2 now
// only --supp and --optic 2). 6.2.2 (the user: "need to simplify the controls"): U, J and L are gone. A suppressor is simply on; a
// scope sees heat while you have the goggles, and the gun's own number pressed again turns that off and on (tapGun); H the goggles
static bool gunSupp(const Fighter& f) { return (f.bag & 4) || (f.gun != G_FISTS && f.gun != G_LAUNCHER && f.rar[f.gun] >= R_RARE); }   // (bag 4: --supp, whatever's in hand)
// 6.2.1 (the user: "if you have IR goggles, it only makes sense that scopes have IR. make IR goggles the only source of IR"): the
// goggles do it, on whatever sight is on the gun; no gun brings its own any more
static bool hasScope(const Fighter& f, int g) { return g == G_RIFLE || g == G_SNIPER || ((f.bag & 1) && (g == G_PISTOL || g == G_SMG || g == G_SHOTGUN)); }   // (its own, or the holographic sight you found)
static bool gunIR(const Fighter& f) { return (f.bag & 2) ? f.gun != G_FISTS && f.gun != G_LAUNCHER : (f.bag & 8) && hasScope(f, f.gun); }   // (bag 2: --optic 2)
static int opticOn(const Fighter& f) { return gunIR(f) && !(f.irOff >> f.gun & 1) ? 2 : (f.bag & 1) ? 1 : 0; }   // (the sight in use: 2 heat, 1 the holo, 0 the gun's own)
static bool suppressed(const Fighter& f) { return f.gun != G_FISTS && f.gun != G_LAUNCHER && gunSupp(f); }
static int cliOptic = -1; static bool cliSupp = false; static float cliStrike = -1;   // (5.7.0 tests: --optic N and --supp on you; --strike S: S seconds in, an airstrike on the nearest one standing)
static void stepMeds();   // (kit.h)
static void stepBlood(float dt) {
    if (me.on && me.alive) { if (cliOptic > 0 && !(me.bag & cliOptic)) me.bag |= cliOptic; if (cliSupp && !(me.bag & 4)) me.bag |= 4; }
    if (cliStrike >= 0 && T >= cliStrike && me.on && me.alive) { cliStrike = -1; int best = -1; float bd = 1e9f; for (int i = 1; i < NSLOT; i++) { const Fighter& o = fighters[i]; if (!o.on || !o.alive || o.mini) continue; float d = flatDist(o.pos, me.pos); if (d < bd) { bd = d; best = i; } }
        if (best >= 0) { me.strikes++; kit::call(me, fighters[best].pos); } }
    kit::step(dt); lz::step(dt); stepMeds();
    if (lz::cliAt >= 0 && T >= lz::cliAt && me.on && me.alive) { lz::cliAt = -1; int best = -1; float bd = 1e9f; for (int i = 1; i < NSLOT; i++) { const Fighter& o = fighters[i]; if (!o.on || !o.alive || o.mini) continue; const float d = flatDist(o.pos, me.pos); if (d < bd) { bd = d; best = i; } }
        if (best >= 0) { Fighter& a = lz::cliMe ? fighters[best] : me, & v = lz::cliMe ? me : fighters[best]; const V3 d = norm(v.pos - a.pos); lz::fire(a.pos + V3(0, 1.4f, 0) + d * 0.5f, v.pos + V3(0, 1.25f, 0), a.id); shotGun = G_SNIPER; lz::burnShot = true; damageFighter(v, lz::HURT, a.id, d, false); lz::burnShot = false; shotGun = -1; } }
    for (int i = 1; i < NSLOT; i++) { Fighter& o = fighters[i]; if (o.strikes > 0 && o.on && o.alive && !o.remote && o.target >= 0 && o.target < NSLOT && fighters[o.target].alive && flatDist(fighters[o.target].pos, o.pos) < 250) kit::call(o, fighters[o.target].pos); }   // (5.7.0 a bot with an airstrike calls it on its target)
    if (cliGear) { static bool given[NSLOT]; for (int i = 0; i < NSLOT; i++) { Fighter& o = fighters[i]; if (!o.on || !o.alive || given[i] || o.mini) continue; given[i] = true; o.armour = 50; o.helmet = o.pants = 100; o.boots = true; } }
    if (cliKillHead >= 0 && T >= cliKillHead && me.on) { cliKillHead = -1; int best = -1; float bd = 1e9f;
        for (int i = 1; i < NSLOT; i++) { const Fighter& o = fighters[i]; if (!o.on || !o.alive || o.mini) continue; float d = flatDist(o.pos, me.pos); if (d < bd) { bd = d; best = i; } }
        if (best >= 0) { fighters[best].helmet = cliGear ? 100.0f : 0.0f; V3 d = norm(fighters[best].pos - me.pos); shotGun = G_SNIPER;   // (5.6.1 a bare head, unless the test is of helmets)
                          headHit = true; damageFighter(fighters[best], 999, 0, d, false); headHit = false; shotGun = -1; } }
    for (auto& s : splats) s.age += dt; while (!splats.empty() && splats.front().age > 45) splats.erase(splats.begin());
    for (size_t i = 0; i < gibs.size();) {
        Gib& g = gibs[i]; g.age += dt; g.v.y -= 20 * dt; g.p = g.p + g.v * dt; g.rx += g.spinX * dt; g.ry += g.spinY * dt;
        float gr = (q2Deep(g.p) ? W.ctFloor(g.p.x, g.p.z, g.p.y + 0.5f) : W.ground(g.p.x, g.p.z, g.p.y + 0.5f)) + 0.07f;   // (6.2 in a Quake 2 level: its own floor. They had all gone up to the island's)
        if (g.kind == K_COG || g.kind == K_MEAT || g.kind == K_HEAD || g.kind == K_HELMET) {   // 5.6.0 (gore.h: its own numbers, not grng) a cog rings and bounces, meat and a head slap down and leave blood
            const bool cg = g.kind == K_COG || g.kind == K_HELMET;   // (a helmet rings like a cog)
            if (g.p.y < gr) { g.p.y = gr; if (!cg && g.v.y < -2.5f) splat(g.p, gore::rr(0.15f, 0.45f)); if (cg && g.v.y < -3.0f) spawn(g.p, V3(gore::rr(-2, 2), gore::rr(1, 3), gore::rr(-2, 2)), 0.2f, 0.03f, 0, V3(4, 2.6f, 0.8f), 1, 1, -10);
                g.v.y = -g.v.y * (cg ? 0.45f : 0.22f); g.v.x *= cg ? 0.7f : 0.5f; g.v.z *= cg ? 0.7f : 0.5f; g.spinX *= 0.5f; g.spinY *= 0.5f;
                if (fabsf(g.v.y) < 0.6f) { g.v = V3(g.v.x * 0.8f, 0, g.v.z * 0.8f); g.spinX = 0; g.spinY *= g.kind == K_HEAD ? 0.9f : 0.0f; if (g.kind == K_HEAD) g.rx = g.rx * 0.9f; } }   // (a head rolls a little)
            else if (!cg && g.age < (g.kind == K_HEAD ? 2.5f : 1.0f) && gore::rr(0, 1) < dt * 25) spawn(g.p, V3(), 0.35f, 0.07f, 0, BLOOD, 1, 0, -6);
            if (g.age > 14) { gibs[i] = gibs.back(); gibs.pop_back(); } else i++;
            continue;
        }
        if (g.p.y < gr) { g.p.y = gr; if (g.v.y < -2.5f) splat(g.p, grng.r(0.15f, 0.4f)); g.v.y = -g.v.y * 0.28f; g.v.x *= 0.55f; g.v.z *= 0.55f; g.spinX *= 0.4f; g.spinY *= 0.4f; if (fabsf(g.v.y) < 0.6f) { g.v = V3(g.v.x * 0.8f, 0, g.v.z * 0.8f); g.spinX = g.spinY = 0; } }
        else if (g.age < 1.2f && grng.f() < dt * 25) spawn(g.p, V3(), 0.35f, 0.07f, 0, BLOOD, 1, 0, -6);   // each piece trails drops
        if (g.age > 14) { gibs[i] = gibs.back(); gibs.pop_back(); } else i++;
    }
}

// ---- damage ----
static int baseGun() { return br::on ? G_FISTS : gunUnlocked(G_PISTOL) ? G_PISTOL : G_FISTS; }   // (the battle royale: you land with your fists; the pistol is loot like the rest)   // what you always have: the pistol once a key is found, your fists before that
static int bestGun(const Fighter& f) { for (int g = NGUNS - 1; g > (br::on ? G_PISTOL - 1 : G_PISTOL); g--) if (f.ammo[g] > 0) return g; return baseGun(); }   // (the pistol counts once picked up: ammo[G_PISTOL] 1, it never runs out)
// ---- 2.7 handling: magazines, reloads, swaps ----
static float reloadTook = -1, reloadClock = 0, swapTook = -1, swapClock = -1; static int reloadsDone = 0, botReloads = 0, swapsDone = 0, dryClicks = 0;   // test metrics (yours, except botReloads)
static float magFlash = 0;   // HUD: the magazine count lights up as a reload finishes
static bool haveGun(const Fighter& f, int g) { return g == G_FISTS || g == baseGun() || f.ammo[g] > 0; }   // (fists are always there: the mini Wardens can be punched)
static int reserveOf(const Fighter& f, int g) { if (!MAG[g].size) return 0; if (!GUNS[g].clip) return 999; return std::max(0, f.ammo[g] - f.mag[g]); }   // (the pistol never runs out)
static void fillMag(Fighter& f, int g) { if (MAG[g].size) f.mag[g] = GUNS[g].clip ? std::min(MAG[g].size, f.ammo[g]) : MAG[g].size; }
static void fillMags(Fighter& f) { for (int g = 0; g < NGUNS; g++) fillMag(f, g); }
static float reloadTime(const Fighter& f, int g) { return MAG[g].reload * RAR[f.rar[g]].reload; }
static bool usesMag(const Fighter& f) { return MAG[f.gun].size > 0 && !f.mini; }   // (a mini Warden's little gun is belt-fed)
static bool startReload(Fighter& f) {
    int g = f.gun; if (!usesMag(f) || !f.alive || f.reloadT > 0 || f.swapT > 0 || f.mag[g] >= MAG[g].size || reserveOf(f, g) <= 0) return false;
    placedSfx(gsfx::reloadOut(g), f.pos + V3(0, 1.3f, 0), 0.75f);   // (2.9.9.30 the magazine out; a shotgun's shell)
    f.reloadLen = f.reloadT = reloadTime(f, g) + (MAG[g].shells ? 0.15f : 0.0f); f.reloads++; if (f.bot) botReloads++; if (&f == &me) reloadClock = 0;
    hear(ws::SLING, f.pos, 0.5f);   // the magazine comes out
    return true;
}
// one step of a reload: a magazine goes in all at once at the end; shells go in one by one until it is full
static void stepReload(Fighter& f, float dt) {
    if (f.reloadT <= 0) return; int g = f.gun; f.reloadT -= dt; if (&f == &me) reloadClock += dt; if (f.reloadT > 0) return;
    if (MAG[g].shells) {
        f.mag[g] = std::min(MAG[g].size, f.mag[g] + 1); placedSfx(gsfx::S_SHELL, f.pos + V3(0, 1.3f, 0), 0.45f);   // a shell in
        if (f.mag[g] < MAG[g].size && reserveOf(f, g) > 0) { f.reloadLen = reloadTime(f, g); f.reloadT += f.reloadLen; return; }
        placedSfx(gsfx::S_PUMP, f.pos + V3(0, 1.3f, 0), 0.7f);   // full: rack the pump
    } else { fillMag(f, g); }   // in, and the slide goes home
    f.reloadT = 0; placedSfx(gsfx::reloadIn(f.gun), f.pos + V3(0, 1.3f, 0), 0.8f); if (&f == &me) { reloadTook = reloadClock; reloadsDone++; magFlash = 0.35f; rumble(0.2f, 50); }   // (2.9.9.30 the magazine home)
}
// change to gun g: the one in hand goes down and g comes up (SWAP_LEN). A reload under way is dropped; each gun keeps its own wait between shots
static void selectGun(Fighter& f, int g) {
    if (g == f.gun || g < 0 || g >= NGUNS) return;
    f.gunCd[f.gun] = f.cd; f.cd = f.gunCd[g]; f.lastGun = f.prevGun = f.gun; f.gun = g; f.swapT = SWAP_LEN; f.reloadT = 0;
    if (&f == &me) placedSfx(gsfx::raiseOf(g), f.pos + V3(0, 1.3f, 0), 0.6f);   // (2.9.9.30 racked as it comes up)
    hear(ws::SLING, f.pos, 0.6f);   // away, and the new one clicks up
    if (&f == &me) { swapsDone++; swapClock = 0; }
}
static void cycleGunDir(int dir) {
    if (!me.on || !me.alive) return;
    for (int k = 1; k <= NGUNS; k++) { int g = ((me.gun + dir * k) % NGUNS + NGUNS) % NGUNS; if (haveGun(me, g)) { selectGun(me, g); break; } }
}
static void cycleGun() { cycleGunDir(1); }
static const int MEDS = 3; static void tapGun();   // (kit.h: the number of the gun in hand)
static void slotGun(int slot) {   // number keys 1-5 (slot 1 is your fists until the first key is found)
    if (!me.on || !me.alive || slot < 1 || slot > NGSLOT) return; int g = slot == 1 ? baseGun() : slot;
    if (haveGun(me, g) && g == me.gun) { if (me.swapT <= 0) tapGun(); } else if (haveGun(me, g)) selectGun(me, g); else { tone(180, 0.06f, 0.25f, 2); char b[48]; snprintf(b, sizeof b, gunUnlocked(g) ? "NO %s" : "%s: LOCKED", GUNS[g].name); say(b, SAY_INFO, 0.9f); }
}
static void lastGunToggle() { if (!me.on || !me.alive) return; if (me.lastGun >= 0 && me.lastGun != me.gun && haveGun(me, me.lastGun)) selectGun(me, me.lastGun); else cycleGunDir(1); }   // Q, Y: back to the one before
static void reloadMe() { if (me.on && me.alive && !shdSpectate) startReload(me); }
// how far the gun hand is pulled down: by a reload (the gun dips, tips and comes back up; a shotgun stays down while shells go in) and by a swap
static float handDipWant(const Fighter& f) {
    if (f.reloadT <= 0 || f.reloadLen <= 0) return 0; if (MAG[f.gun].shells) return 0.7f + 0.15f * sinf(clampf(1 - f.reloadT / f.reloadLen, 0, 1) * (float)M_PI);
    float u = 1 - f.reloadT / f.reloadLen; return clampf(std::min(u / 0.16f, (1 - u) / 0.2f), 0, 1);
}
static float swapDip(const Fighter& f) { if (f.swapT <= 0) return 0; return f.swapT > SWAP_UP ? clampf(1 - (f.swapT - SWAP_UP) / SWAP_DOWN, 0, 1) : f.swapT / SWAP_UP; }   // 0 up .. 1 at the hip
static int gunInHand(const Fighter& f) { if (f.meleeT > 0 || f.swim) return G_FISTS;   /* (5.4.0 swimming: the gun put away) */ return f.swapT > SWAP_UP && f.prevGun >= 0 ? f.prevGun : f.gun; }   // (5.2.1 a quick punch: the fist, the gun lowered)   // (the old one, on its way down)
// 3.6.10.24 a reload you can watch. The left hand leaves the fore-end, takes the magazine at the well and draws it out;
// lets it fall; goes to the pouches on the belt, comes back with a full one, pushes it home and returns to the fore-end.
// A shotgun: the hand brings each shell from the belt to the port under the receiver. reloadU: how far through (0..1),
// or -1 (no reload, a gun without one of its own, or the gun in hand is the one going away)
static bool reloadShown(int g) { return g == G_PISTOL || g == G_RIFLE || g == G_SMG || g == G_SNIPER || g == G_SHOTGUN; }
static float reloadU(const Fighter& f) { return f.alive && f.reloadT > 0 && f.reloadLen > 0 && f.swapT <= 0 && reloadShown(f.gun) ? clampf(1 - f.reloadT / f.reloadLen, 0, 1) : -1.0f; }
static const float RL_GRAB = 0.14f, RL_OUT = 0.26f, RL_BELT = 0.50f, RL_TAKE = 0.56f, RL_BACK = 0.78f, RL_IN = 0.88f;   // (the moments of a magazine's reload)
static const V3 RL_BELTP(0.20f, 0.035f, 0.075f);   // the pouches on the left hip (the hips' frame)
// where the hand takes hold of each gun's magazine (a shotgun: its loading port), in the gun's frame
static V3 gunWell(int g) {
    static const V3 Wl[NGUNS] = { V3(), V3(0, -0.075f, 0.004f), V3(-0.003f, -0.085f, 0.18f), V3(-0.005f, -0.06f, 0.208f), V3(0, -0.03f, 0.10f), V3(), V3(-0.004f, -0.080f, 0.178f) };
    return Wl[g]; }
static const float RL_DRAW = 0.17f;   // how far down the magazine is drawn out before it is clear
// 0 in the gun, 1 in the left hand, 2 falling (*fall: for how many seconds), 3 none to be seen
static int magState(const Fighter& f, float u, float* fall) {
    if (u < 0 || MAG[f.gun].shells) return 0;
    if (u < RL_GRAB) return 0; if (u < RL_OUT) return 1;
    if (u < RL_TAKE) { float t = (u - RL_OUT) * f.reloadLen; if (fall) *fall = t; return t < 0.75f ? 2 : 3; }
    return u < RL_IN ? 1 : 0;
}
static void stepHandling(Fighter& f, float dt) {   // the clocks, and the dip eased so nothing pops
    f.swapT = std::max(0.0f, f.swapT - dt); for (float& c : f.gunCd) c = std::max(0.0f, c - dt);
    if (&f == &me && swapClock >= 0) { swapClock += dt; if (f.swapT <= 0) { swapTook = swapClock; swapClock = -1; } }
    if (!f.remote) stepReload(f, dt);
    f.dip += (handDipWant(f) - f.dip) * (1 - expf(-20 * dt));
}
namespace gnt { static bool in(int i); }
namespace ualb { static void dollHit(int i, V3 push, bool head); }   // (6.9 ragdoll.h)
static void fellHit(V3 p, int by);   // (6.9 collapse.h: a rocket at a building)
static void killFighter(Fighter& t, int by) {
    t.hp = 0; t.alive = false; t.deadT = 0; t.target = -1; t.rollT = 0; if (by >= 0 && by != t.id) fighters[by].kills++;
    if (br::on && getenv("FCF_BRSTATS")) { const Fighter* k = by >= 0 && by < NSLOT ? &fighters[by] : nullptr; fprintf(stderr, "%s %.1f gun %d dist %.1f vgun %d vhad %.0f up %.1f id %d by %d\n", gnt::in(t.id) ? "DUEL" : "DOWN", T, k ? k->gun : -1, k ? len(k->pos - t.pos) : 0.0f, bestGun(t), t.armour, t.pos.y - W.H(t.pos.x, t.pos.z), t.id, by); }   // (6.1 for balancing: tests/br_balance.py)
    t.streak = 0; if (by >= 0 && by < NSLOT && by != t.id && ++fighters[by].streak % 5 == 0) { fighters[by].strikes++; if (by == 0) say("AIRSTRIKE READY  [B]", SAY_GOOD, 2.0f); }   // 5.7.0 five kills in a life: an airstrike
    if (showdownOn) t.place = shdAlive() + 1;
    hear(ws::BODY_FALL, t.pos, t.mini ? 1.0f : 0.8f, t.mini ? 0.75f : 1.0f, t.mini ? 0.0f : 0.38f);   // (as it meets the ground)
    if (br::on) { br::killed(t.id, by); if (mine(t) && !lz::burnt(t)) say("YOU ARE DOWN", SAY_WARN, 2.5f); return; }   // (Pub Dick's BG: the kill feed, br.h)
    char b[64]; if (mine(t)) snprintf(b, sizeof b, showdownOn ? "YOU ARE DOWN" : "WASTED"); else snprintf(b, sizeof b, "%s IS DOWN", t.name);
    say(b, mine(t) ? SAY_WARN : SAY_GOOD, 2.5f);
}
// by: the fighter who did it (-1: the ring, a racer's bumper). dir: the way the shot was travelling
static void damageFighter(Fighter& t, float dmg, int by, V3 dir, bool pierce = false) {   // pierce: armour is no help (the ring)
    if ((!t.on && !br::driving(t.id)) || !t.alive || (&t == &me && godOn())) return;   // (Pub Dick's BG: hurt in a car too)
    if (t.mini && t.remote) {   // online roam: a mini Warden the host's game runs. Our hit (any weapon, 2.6.3) is reported to it
        for (int i = 0; i < 5; i++) spawn(t.pos + V3(0, 1.1f, 0), V3(grng.r(-4, 4), grng.r(0, 5), grng.r(-4, 4)), 0.25f, 0.06f, 0, V3(4, 3, 1.2f), 1, 1, -9);
        if (by == 0) { netRoamHit(t.id, 0, headHit ? dmg * 2 : dmg); hitFlash = 0.2f; gsfx::flat(ws::MARK, 0.35f); t.hurtT = 0.25f; } else hear(ws::HIT_ROBOT, t.pos, 0.5f);
        return;
    }
    if (t.remote) {   // online: their health is theirs to keep. Ours only adds up what it has dealt, and shows the hit
        if (by < 0 || fighters[by].remote) return; fighters[by].dealtTo[t.id] += dmg; t.hurtT = 0.25f; hear(ws::HIT_BODY, t.pos, 0.55f);
        if (by == 0) { me.hits++; hitFlash = 0.2f; gsfx::flat(ws::MARK, 0.35f); }
            bleed(t.pos + V3(0, 1.15f, 0), dir, dmg);
        return;
    }
    // (2.6.3: every weapon hurts a mini Warden: fists, every gun, grenades, rockets and a bumper. Before, rifle rounds and grenades sparked off)
    if (t.id >= 0 && t.id < NSLOT) ualb::dollHit(t.id, norm(dir + V3(0, 0.12f, 0)) * clampf(dmg / 22, 0.4f, 6.0f), headHit);
    if (br::over()) return;   // (Pub Dick's BG: the match is decided)
    if (by > 0 && by < NSLOT && fighters[by].bot && shotGun >= 0) { botGunHits++; if (headHit) botHeads++; }   // (5.1.7 tests: how often a bot's hit is the head)
    if (headHit) dmg *= 2;   // a headshot: double
    const bool helmeted = t.helmet > 0;   // (5.6.1 a helmet on as the shot lands: it takes the blow, the head stays on)
    if (headHit && !pierce && t.helmet > 0) {   // 5.6.1 a helmet: it takes most of it, and rings; worn through, it is knocked off
        float hk = std::min(t.helmet, dmg * 0.65f); dmg -= hk; t.helmet -= hk * 1.4f; helmetHits++; hear(ws::HIT_HELMET, t.pos, 0.9f);
        V3 hp = t.pos + V3(0, 1.7f - 0.45f * t.crouchK, 0); for (int i = 0; i < 8; i++) spawn(hp, V3(gore::rr(-3, 3), gore::rr(1, 4), gore::rr(-3, 3)) - dir * 2.0f, 0.25f, 0.04f, 0, V3(4, 2.6f, 0.8f), 1, 1, -10);
        if (t.helmet <= 0) { t.helmet = 0; Gib g; g.p = hp; g.v = V3(dir.x, 0, dir.z) * 4.5f + V3(gore::rr(-1, 1), 4.5f, gore::rr(-1, 1)); g.ry = t.yaw; g.spinX = gore::rr(-10, 10); g.spinY = gore::rr(-8, 8); g.kind = K_HELMET; gibs.push_back(g); helmetsOff++; }
    }
    if (!headHit && !pierce && t.pants > 0) { float pk = std::min(t.pants, dmg * 0.25f); dmg -= pk; t.pants -= pk * 1.2f; if (t.pants < 0) t.pants = 0; }   // 5.6.1 kevlar pants: a quarter off a body hit
    float a = pierce || headHit ? 0.0f : std::min(t.armour, dmg * 0.7f); t.armour -= a; t.hp -= dmg - a; t.hurtT = 0.25f;
    t.combat = std::min(1.0f, t.combat + 0.12f); if (by >= 0 && by < NSLOT && by != t.id) fighters[by].combat = std::min(1.0f, fighters[by].combat + 0.07f + (t.hp <= 0 ? 0.25f : 0.0f));   // 5.6.0 the heart: hurt, hitting, a kill   // (2.9: a vest does not cover the head)
    if (by == 0 && &t != &me) { if (a > 0.5f) dmgNum(t.pos + V3(0, 1.9f, 0), a, 2, t.id); if (dmg - a > 0.05f) dmgNum(t.pos + V3(0, 1.9f, 0), dmg - a, headHit ? 1 : 0, t.id); }
    if (by >= 0 && by != t.id) { t.hitBy = by; t.hitByT = 0; t.vel = t.vel + V3(dir.x, 0, dir.z) * 1.0f; }
    if (t.mini) { for (int i = 0; i < 6; i++) spawn(t.pos + V3(0, 1.1f, 0), V3(grng.r(-4, 4), grng.r(0, 5), grng.r(-4, 4)), 0.3f, 0.07f, 0, V3(4, 2.6f, 0.8f), 1, 1, -9); }   // a mini Warden sparks, it does not bleed
    else if (!pierce) bleed(t.pos + V3(0, 1.15f, 0), len(dir) > 0.1f ? dir : V3(0, 0.3f, 0), dmg);
    if (by == 0 && &t != &me) { me.hits++; hitFlash = 0.2f; if (headHit) { me.heads++; headshots++; headFlash = 0.3f; gsfx::flat(ws::MARK_HEAD, 0.55f); } else gsfx::flat(ws::MARK, 0.35f); }
    if (mine(t)) { hurtFlash = 0.45f; if (by >= 0 || dmg >= 8) daze(clampf(dmg / 80, 0.12f, 0.5f), dot(dir, yawRight(footYaw)) > 0 ? 1.0f : -1.0f);   /* (6.2.2 not the fog's small bites) */ if (by >= 0) hurtAng = wrapPi(atan2f(-dir.x, -dir.z) - footYaw); shake = std::max(shake, 0.22f); rumble(0.6f, 120); gsfx::flat(ws::HIT_BODY, 0.6f, 0.85f); }
    else hear(t.mini ? ws::HIT_ROBOT : ws::HIT_BODY, t.pos, 0.55f);
    if (t.hp <= 0 && headHit && !t.mini && !pierce && !t.headOff && !helmeted) { float ch = shotGun == G_SNIPER || shotGun == G_SHOTGUN ? 0.85f : shotGun == G_RIFLE ? 0.6f : 0.45f; if (cliHeadOff || gore::rr(0, 1) < ch) popHead(t, dir); }
    if (t.hp <= 0) { if (by == 0 && &t != &me) { killFlash = 0.5f; gsfx::flat(ws::MARK_KILL, 0.8f); } if (lz::burnShot && !t.mini) lz::ignite(t, by); killFighter(t, by); }
}
static void hurtCar(Car& c, float dmg, V3 at) {
    if (c.dead) return; if (&c == &player) dmg *= carArmourMul; c.hp -= dmg; c.hurtShow = 3; hitFlash = 0.2f;
    for (int i = 0; i < 5; i++) spawn(at, V3(grng.r(-4, 4), grng.r(0, 5), grng.r(-4, 4)), 0.3f, 0.07f, 0, V3(4, 2.6f, 0.8f), 1, 1, -9);
    hear(ws::HIT_METAL, at, 0.7f);
    if (c.hp <= 0) { explode(c); say("WRECKED!", &c == &player ? SAY_WARN : SAY_GOOD, 1.5f); }
}

// ---- 2.9 plating: a mini Warden's armour. Pistol and SMG rounds glance off it at range; the shotgun, the rifle, a
// grenade, fists and any round to the head go through. plateK: the share of a hit that gets past it ----
static int plateHits = 0; static bool plateTold = false; static float plateShed = 0;   // (plateHits: test metric; plateTold: the hint has been shown)
static float plateK(int gun, float dist, bool head) {
    if (head) return 1.0f;
    if (gun == G_PISTOL) return 1 - 0.65f * clampf((dist - 10) / 20, 0, 1);
    if (gun == G_SMG) return 1 - 0.70f * clampf((dist - 7) / 16, 0, 1);
    return 1.0f;
}
static void plated(V3 at, V3 dir, float shed, int who, bool yours) {   // what it shed: blue sparks, a ping, a blue number (visual only: no grng)
    plateHits++; plateShed += shed; static unsigned sd = 99u; auto r = [&]() { sd = sd * 1664525u + 1013904223u; return (sd >> 8) * (1.0f / 16777216.0f) * 2 - 1; };
    for (int i = 0; i < 5; i++) wfx::puff(at, V3(r() * 4, 1.5f + r() * 2.5f, r() * 4) - dir * 3.0f, 0.25f, 0.05f, 0, V3(1.6f, 2.6f, 4.5f), 1, 1, -9, r());
    if (!yours) return; hear(ws::HIT_METAL, at, 0.45f, 1.3f); if (shed > 0.5f) dmgNum(at, shed, 2, who);
    if (!plateTold) { plateTold = true; say("ARMOURED  -  GET CLOSE, AIM FOR THE HEAD", SAY_INFO, 2.6f); }
}

// ---- shooting ----
namespace panes { static void punch(V3 p, V3 dir); static bool ahead(V3 p, V3 dir, float reach, V3& c); }   // (glass.h)
static float glassRay(V3 o, V3 d, float maxT, bool cars, int* what); static void glassShot(V3 o, V3 d, float t); static void glassBlast(V3 p, float r);   // 6.2 the towers' glass (game/glass.h)
static bool debrisEject(const Fighter& f, int gun, V3 at, V3 fw, V3 rt); static bool debrisStrike(V3 p, V3 d, int what, float big); static void debrisBurst(V3 p, float reach); static void meadowBlow(V3 p, float reach); static bool inGrass(const Fighter& f);   // (debris.h)
static void shootLine(Fighter& f, V3 o, V3 d, const GunSpec& g) {
    const float rarDmg = RAR[f.rar[(int)(&g - GUNS)]].dmg;   // (2.7: a better gun hits a little harder)
    bool racers = racersAreTargets(); int what = 0, tg = -1; bool head = false, chest = false; const bool laser = &g == &GUNS[G_SNIPER]; float bt = glassRay(o, d, g.range, !racers, &what);
    if (q2Deep(o)) { float tq = W.ctRay(o, d, bt); if (tq < bt) { bt = tq; what = 1; } bt = q2::shotStop(o, d, bt); }   // (4.6 in a Quake 2 level: its walls stop a round)
    for (int i = 0; i < NSLOT; i++) {
        const Fighter& t = fighters[i]; if (i == f.id || (!t.on && !br::driving(i)) || !t.alive || t.rollT > 0.12f || br::hidden(i) || br::ally(f.id, i)) continue;        // a roll goes under the shot
        for (float h : { 0.45f, 0.95f, 1.45f }) { V3 q = t.pos + V3(0, h * bodyK(t), 0) - o; float tt = dot(q, d); if (tt < 0 || tt > bt) continue; if (len(q - d * tt) < 0.40f) { bt = tt; tg = i; head = false; const float hy = (o.y + d.y * tt - t.pos.y) / bodyK(t); chest = hy > 0.98f && hy < 1.56f; } }
        if (!shotNoHead) { V3 q = t.pos + V3(0, headY(t), 0) - o; float tt = dot(q, d); if (tt > 0 && tt <= bt + 0.3f && len(q - d * tt) < 0.17f) { bt = std::min(bt, tt); tg = i; head = true; } }   // the head: small, double damage
    }
    if (racers) for (int k = 0; k < NAI; k++) { if (ai[k].dead) continue; V3 q = ai[k].pos + V3(0, 0.7f, 0) - o; float tt = dot(q, d); if (tt < 0 || tt > bt) continue; if (len(q - d * tt) < 1.5f) { bt = std::max(tt - 1.2f, 0.5f); tg = FT_AI + k; } }
    { float t2; int k2; if (jetdrop::hitLine(o, d, bt, t2, k2)) { bt = t2; tg = 100 + k2; } if (dolphin::hitLine(o, d, bt, t2, k2)) { bt = t2; tg = 200 + k2; } }   // (2.4: a rooftop mini Warden, a dolphin)
    bool eyePup = false; { float t2; int k2; if (eyes::hitLine(o, d, bt, t2, k2, eyePup)) { bt = t2; tg = 300 + k2; } }
    if (&f == &me) { float t2; if (cactus::hitLine(o, d, bt, t2)) { bt = t2; tg = 400; } }
    { float t2; int k2; if (q2mon::hitLine(o, d, bt, t2, k2)) { bt = t2; tg = 500 + k2; } }   // (4.6 a Quake 2 monster or barrel)   // (3.6.10.52 the Giant Cactus: yours hit it)   // (3.6.10 Eyeball Nate: the eye, its pupil)
    if (roamCarTarget && f.mini && !me.on && !player.dead) { V3 q = player.pos + V3(0, 0.7f, 0) - o; float tt = dot(q, d); if (tt > 0 && tt < bt + 2.6f && len(q - d * tt) < 1.5f) { bt = std::max(tt - 1.2f, 0.5f); tg = FT_CAR; } }   // a mini Warden shooting at your car (+2.6: the round that stopped on its body is the hit)
    { float t2; if (tg < 0 && physHitLine(o, d, bt, t2, g.dmg)) bt = t2; }   // (3.9.13 a bin, a crate, a cone or a drum: knocked by it)
    if (&f != &me && me.on && me.alive && bt < g.range - 0.01f && len(o + d * bt - (me.pos + V3(0, 1.2f, 0))) < 3.2f) { shake = std::max(shake, 0.07f); quake(0.14f); }   // (6.2.2 a round striking close by you)
    glassShot(o, d, bt);   // (6.2 the panes it went through)
    V3 end = o + d * bt; if (q2Deep(o)) q2::shotRing(o, end, nullptr);   // (6.2 a ring where it went into a pool)
    if (o.y > 0 && end.y < 0.05f && d.y < -0.001f) { V3 w = o + d * (o.y / -d.y); ripple::add(w.x, w.z, 0.5f); }   // into the water: a ring where it went in
    if (laser && !f.mini) lz::fire(o, end, f.id); else spawn(o + d * std::min(2.0f, bt * 0.5f), d * 150, clampf(bt / 150, 0.035f, 0.13f), 0.55f, 0, V3(3.2f, 2.5f, 1.2f), 0.9f, 1, 0, 3.2f);   // tracer
    if (tg >= 500) { float dm = g.dmg * rarDmg * (&f == &me && !f.bot ? footDmgMul : 1.0f); q2mon::hurt(tg - 500, dm, d, &f == &me); if (&f == &me) dmgNum(end, dm, 0, tg); }
    else if (tg == 400) { float dm = g.dmg * rarDmg * footDmgMul; cactus::shot(dm, o + d * bt); dmgNum(o + d * bt, dm, 0, tg); }
    else if (tg >= 300) { float dm = g.dmg * rarDmg * (&f == &me && !f.bot ? footDmgMul : 1.0f); eyes::hurt(tg - 300, dm, eyePup, &f == &me); if (&f == &me) dmgNum(end, dm * (eyePup ? 3 : 1), eyePup ? 1 : 0, tg); }
    else if (tg >= 200) dolphin::laugh(tg - 200, end);
    else if (tg >= 100) {   // a rooftop mini Warden: its head too (2.6), and the numbers
        V3 hq = jetdrop::posOf(tg - 100) + V3(0, 1.75f, 0) - o; float ht = dot(hq, d); bool hh = ht > 0 && len(hq - d * ht) < 0.2f;
        float full = g.dmg * rarDmg * (&f == &me && !f.bot ? footDmgMul : 1.0f) * (hh ? 2.0f : 1.0f), dm = full * plateK((int)(&g - GUNS), bt, hh);   // (2.9: its plating)
        if (dm < full - 0.01f) plated(end, d, full - dm, 100 + tg, &f == &me);
        if (&f == &me) { dmgNum(end, dm, hh ? 1 : 0, 100 + tg); if (hh) { me.heads++; headshots++; headFlash = 0.3f; gsfx::flat(ws::MARK_HEAD, 0.55f); } }
        int before = jetdrop::downedCount(); jetdrop::hurt(tg - 100, dm, d); if (jetdrop::downedCount() > before && &f == &me) { killFlash = 0.5f; gsfx::flat(ws::MARK_KILL, 0.8f); } }
    else if (tg >= FT_AI) hurtCar(ai[tg - FT_AI], g.carDmg * rarDmg, end);
    else if (tg == FT_CAR) hurtCar(player, g.carDmg * 0.25f, end);
    else if (tg >= 0) { int gi = (int)(&g - GUNS); const GunFeel& fe = FEEL[gi]; float fall = bt <= fe.falloff ? 1.0f : 1 - (1 - fe.fallMin) * clampf((bt - fe.falloff) / std::max(g.range - fe.falloff, 1.0f), 0, 1);   // (falling off with range)
        float pk = fighters[tg].mini ? plateK(gi, bt, head) : 1.0f, full = g.dmg * rarDmg * fall * brGun(gi) * (&f == &me && !f.bot ? footDmgMul : 1.0f) * (f.mini ? CHAIN_DMG : 1.0f);   // (a mini Warden's little gun; 2.9 a mini Warden's plating)
        if (pk < 0.99f) plated(end, d, full * (1 - pk), tg, &f == &me);
        float dm = full * pk; Fighter& v = fighters[tg];
        if (laser && chest && !head && !v.mini && !f.mini) { const bool kills = v.hp + std::min(v.armour, dm * 0.7f) <= dm; const float ch = lz::cliBurn ? 1.0f : kills ? 0.6f : v.armour < 2 ? 0.25f : 0.0f; if (gore::rr(0, 1) < ch) { lz::burnShot = true; dm = lz::HURT; } }   // 6.2 in the chest: six in ten that would drop them light it, and one in four that would not, if there is no armour over it
        shotGun = gi; headHit = head; damageFighter(v, dm, f.id, d); headHit = false; shotGun = -1; lz::burnShot = false; }
    else if (bt < g.range - 0.01f && !(q2Deep(end) && q2WaterFn && q2WaterFn(end))) {   // (6.2 spent in the water: no sparks)
        if (what == 2 && br::on) br::shotCar(end, g.dmg * rarDmg * (&f == &me && !f.bot ? footDmgMul : 1.0f), f.id);   // (6.2 a battle royale car)
        V3 sv[3]; for (V3& q : sv) { q.x = grng.r(-3, 3); q.y = grng.r(0.5f, 4); q.z = grng.r(-3, 3); }   // (the dice as ever, whatever is drawn)
        if (!debrisStrike(end, d, what, g.pellets > 3 ? 0.45f : laser ? 1.8f : 1.0f)) { for (V3 q : sv) spawn(end, q - d * 2.0f, 0.25f, 0.06f, 0, V3(4, 3, 1.2f), 1, 1, -9); spawn(end, V3(0, 0.6f, 0) - d * 0.8f, 0.5f, 0.18f, 0.9f, V3(0.42f, 0.40f, 0.38f), 0.5f, 0, 0.5f); }
    }
}
static void fireGun(Fighter& f, float aimYaw) {
    const GunSpec& g = GUNS[f.gun]; int gi = f.gun; f.cd = f.mini && gi == G_CHAIN ? CHAIN_CD : g.cd; f.kick = 1; f.shots++; if (f.mini && gi == G_CHAIN) f.ammo[gi] = 999;
    V3 fw = yawDir(f.yaw), rt = yawRight(f.yaw), o = f.pos + V3(0, 1.40f * bodyK(f), 0) + fw * 0.55f + rt * 0.16f;
    if (f.mini && gi == G_CHAIN) { const V3 mz = mech::miniMuzzle(f.pos, f.yaw, f.stride, f.run, f.aim, f.id, T); if (canSee(f.pos + V3(0, 1.4f, 0), mz, false) && fabsf(mz.y - f.pos.y - 1.3f) < 0.9f) o = mz; }
    bool ads = &f == &me && !f.bot && footAdsNow;   // down the sights: to the middle of the screen, steadier
    bool tAim = &f == &me && !f.bot && footTouchAim && f.target < 0; if (tAim) touchAimShots++;   // (2.9.1 a finger on the screen: to the finger, unless it is near enough someone to lock on)
    const bool hipMouse = &f == &me && !f.bot && !ads && !tAim && footLookMouse && !footTouchAim;   // 5.1.7 from the hip with a mouse: where the crosshair is, no lock
    const bool settled = f.bot && f.aimT > 1.0f && f.run < FOOT_RUN * 0.35f && f.target >= 0;   // 5.1.7 a bot that has tracked them a second, not running: its aimed shot
    V3 d = norm((ads || tAim || hipMouse ? footAimPt : f.target >= 0 ? tgtPos(f.target) : f.bot && f.id >= 0 && f.id < NSLOT && suppT[f.id] > T ? suppAt[f.id] : o + yawDir(aimYaw) * 40) - o);
    float s = g.spread * (1 + std::min(f.run, f.slideT > 0 ? 2.0f : 99.0f) / FOOT_RUN * 1.3f + f.bloom * 2.5f) * (f.bot ? (br::on ? BR_BOT[gi] : BOT_SPREAD) : footAimMul) * (ads ? 0.3f : 1.0f) * (1 - 0.35f * f.crouchK) * (f.air ? 1.5f : 1.0f) * RAR[f.rar[gi]].spread;   // (2.8: steadier crouched or sliding, wilder in the air)
    if (ads && f.run < 0.4f && f.bloom < 0.05f && g.pellets == 1) s = 0;
    if (!ads && !settled) s = std::max(s, HIP_SPREAD[gi] * (1 - 0.3f * f.crouchK) * (f.air ? 1.5f : 1.0f) * (f.bot ? 1.0f + 1.2f * expf(-f.aimT / 0.5f) : 1.0f));   // 5.1.7 the hip is the hip (a bot that has just seen them, wilder still)
    shotNoHead = (f.bot && !settled) || (!f.bot && !ads && !tAim && !hipMouse && f.target >= 0);   // (5.1.7 the lock's shot or an unsettled bot's: never the head)   // (settled, still, down the sights: the first shot goes exactly where it points)
    f.bloom = std::min(1.0f, f.bloom + FEEL[gi].bloomAdd * (1 - 0.3f * f.crouchK)); f.sinceShot = 0; f.combat = std::min(1.0f, f.combat + 0.03f); notePing(f);   // (crouched, it opens less)
    { static const float LOUD[NGUNS] = { 4, 60, 85, 65, 80, 90, 110 }; sense::make(f.pos, LOUD[gi] * (suppressed(f) ? 0.25f : 1.0f), f.id, gi != G_FISTS); }   // 6.7 how far off it is heard
    if (gi == G_FISTS) {   // a punch: whoever is within reach in front
        f.punchN++;   // (5.2.1 jab, cross, jab: the body's arms by turns)
        gunSoundOf(f, gi, o); bool hit = false; panes::punch(f.pos + V3(0, 1.35f, 0), fw);   // (7.0.1 a window in reach: through it)
        for (auto& t : fighters) { if (&t == &f || !t.on || !t.alive || t.rollT > 0.12f || hit) continue; V3 dd = t.pos - f.pos; const float up = fabsf(dd.y); dd.y = 0; float L = len(dd);   // (6.4.1 the user: "There are invisible wardens that attack": a mini Warden on the grass had punched you in the base 2 km under it)
            if (L < g.range && up < 2.0f && fabsf(wrapPi(atan2f(dd.x, dd.z) - f.yaw)) < 0.9f) { meleeHit = true; damageFighter(t, g.dmg, f.id, L > 0.01f ? dd * (1 / L) : fw); meleeHit = false; placedSfx(gsfx::S_PUNCH + f.punchN % 3, t.pos + V3(0, 1.2f, 0), 1.2f); hit = true; } }   // (5.8.3 a recorded punch, one of three by turns)
        if (!hit) for (int k = 0; k < jetdrop::count(); k++) { V3 dd = jetdrop::posOf(k) - f.pos; float L = flatDist(jetdrop::posOf(k), f.pos);   // (a mini Warden that jetted down: a punch too)
            if (L < g.range + 0.3f && fabsf(dd.y) < 1.5f && fabsf(wrapPi(atan2f(dd.x, dd.z) - f.yaw)) < 0.9f) { jetdrop::hurt(k, g.dmg * (&f == &me && !f.bot ? footDmgMul : 1.0f), L > 0.01f ? V3(dd.x, 0, dd.z) * (1 / L) : fw); hear(ws::HIT_ROBOT, f.pos, 0.8f, 0.9f); hit = true; break; } }
        { float t2; int k2; if (!hit && q2mon::hitLine(f.pos + V3(0, 1.1f, 0), fw, g.range + 0.4f, t2, k2)) { q2mon::hurt(k2, g.dmg * footDmgMul, fw, &f == &me); hit = true; } }   // (4.6 a Quake 2 monster)
        if (!hit && racersAreTargets()) for (auto& a : ai) if (!a.dead && flatDist(a.pos, f.pos) < 2.8f) { hurtCar(a, g.carDmg, a.pos + V3(0, 0.8f, 0)); break; }
        if (&f == &me) { footKick = std::min(1.5f, footKick + g.kick * (hit ? 1.0f : 0.4f)); if (hit) { shake = std::max(shake, 0.10f); rumble(0.5f, 90); } }
        return;
    }
    if (gi == G_LAUNCHER) {   // 3.9.6 (the user: "change the grenade launcher to rocket launcher"): a rocket, straight and fast, where you aim (at whoever you are locked on to)
        V3 to = d; if (!ads && f.target >= 0) { V3 tp = f.target >= 100 ? jetdrop::posOf(f.target - 100) : f.target >= FT_AI ? ai[f.target - FT_AI].pos + V3(0, 0.7f, 0) : fighters[f.target].pos + V3(0, 0.9f, 0); to = norm(tp - o); }
        shells.push_back({ o + fw * 0.4f, to * ROCKET_V, ROCKET_LIFE, 0, f.id });
        hear(ws::LAUNCH, o, 0.6f, 1.1f);   // (the car's rocket's whoosh)
    }
    else for (int k = 0; k < g.pellets; k++) shootLine(f, o, norm(d + rt * grng.r(-s, s) + V3(0, grng.r(-s, s) * 0.7f, 0)), g);
    shotNoHead = false;
    if (usesMag(f) && --f.mag[gi] <= 0) { f.mag[gi] = 0; if (!gsfx::smp[gsfx::S_DRY].empty()) placedSfx(gsfx::S_DRY, o, 0.8f); else sfx(o, 2100, 0.025f, 0.30f, 2, -700, 0.06f); if (&f == &me) dryClicks++; }   // the last round: a dry click (the reload follows by itself)
    if (g.clip && --f.ammo[gi] <= 0) { f.ammo[gi] = 0; f.mag[gi] = 0; selectGun(f, bestGun(f)); }
    if (!(f.mini && gi == G_CHAIN && (f.shots & 1))) gunSoundOf(f, gi, o);   // (a chaingun's rounds run together: every other one is heard)
    spawn(o + fw * 0.25f, fw * 2.0f, 0.06f, 0.30f + 0.2f * g.kick, 0, V3(5, 3.6f, 1.4f), 1, 1, 0);                                            // muzzle flash
    { const V3 cv = rt * grng.r(1.5f, 2.5f) + V3(0, grng.r(1.5f, 2.5f), 0); if (!debrisEject(f, gi, o - fw * 0.2f, fw, rt)) spawn(o - fw * 0.2f, cv, 0.5f, 0.035f, 0, V3(0.9f, 0.7f, 0.25f), 1, 0, -14); }
    if (gi != G_LAUNCHER) spawn(o + fw * 0.3f, fw * 0.7f + V3(0, 0.25f, 0), 0.55f, 0.05f, 0.35f, V3(0.62f, 0.62f, 0.64f), 0.16f, 0, 0.5f);   // (6.7 a wisp of smoke)
    if (&f != &me && (gi == G_CHAIN || gi == G_RIFLE)) warp::heat(o, o + fw * 0.35f + V3(0, 0.25f, 0), 0.16f, 0.5f * f.bloom + (f.mini ? 0.5f : 0.1f));       // spent case
    if (&f == &me) { footKick = std::min(1.5f, footKick + g.kick); shake = std::max(shake, 0.07f * g.kick); rumble(0.25f + 0.3f * g.kick, 70);
        if (!f.bot) { float up = FEEL[gi].climb * (ads ? 0.7f : 1.0f); footPitch -= up; footRecoil += up; footYaw += FEEL[gi].side * ((recoilShots++ % 2) ? 1.0f : -0.6f); } }   // the view climbs; it drifts back
}
static void explodeShell(V3 p, int by, bool fake) {
    if (q2Deep(p)) q2::waterBlast(p, 1.0f);   // (6.2)
    glassBlast(p, BLAST_R); debrisBurst(p, BLAST_R); meadowBlow(p, BLAST_R); warp::ring(p, BLAST_R * 1.3f); if (!fake) fellHit(p, by);   // (6.2; 6.7)
    blast(p, V3(), clampf(1.1f - len(p - earPos()) / 60, 0.1f, 0.8f)); if (fake) return; sense::make(p, 100, by, true); float rk = by >= 0 && by < NSLOT ? RAR[fighters[by].rar[G_LAUNCHER]].dmg : 1.0f;
    for (auto& t : fighters) {   // close: killed outright and blown apart. Further out: hurt
        if ((!t.on && !br::driving(t.id)) || !t.alive || br::ally(by, t.id)) continue; V3 d = t.pos + V3(0, 0.9f, 0) - p; float L = len(d); if (L > BLAST_R) continue; V3 dir = L > 0.05f ? d * (1 / L) : V3(0, 1, 0);   // (5.0 domination: not your own side)
        const float gib = br::on ? 2.0f : by > 0 && by < NSLOT && fighters[by].mini ? 1.3f : GIB_R;   /* (6.7 a mini Warden's grenade: you have to be almost on it) */ if (L < gib) { damageFighter(t, 1000, by, dir);   // (6.1 in the battle royale nearer: one launcher had five kills to its name)
            if (!t.alive && !t.remote) gibFighter(t, p); }
        else damageFighter(t, GUNS[G_LAUNCHER].dmg * rk * (br::on ? 1.3f * BR_DMG : 1.0f) * (1 - (L - gib) / (BLAST_R - gib)), by, dir);
    }
    if (racersAreTargets()) for (auto& a : ai) { float L = len(a.pos - p); if (L < 7) hurtCar(a, GUNS[G_LAUNCHER].carDmg * (1 - L / 7), a.pos + V3(0, 0.8f, 0)); }
    if (br::on) br::blastCars(p, by);
    jetdrop::blastAt(p, BLAST_R, GUNS[G_LAUNCHER].dmg); dolphin::blastAt(p, BLAST_R); q2mon::blastAt(p, BLAST_R, GUNS[G_LAUNCHER].dmg * 2.0f);
    if (by == 0) { polar::blastAt(p, BLAST_R); sandel::blastAt(p, BLAST_R); eyes::blastAt(p, BLAST_R); cactus::blastAt(p, BLAST_R); }   // (3.6.10.52 yours, a launcher's round or a grenade: the bears, the Sand Elemental and the eyeball too, as a car's rocket does. On foot you had no way to bring the Elemental down)
}
static void stepShells(float dt) {
    for (size_t i = 0; i < shells.size();) {
        Shell& s = shells[i]; V3 np = s.p + s.v * dt; s.life -= dt; s.age += dt;   // (3.9.6 a rocket: no fall, a smoke trail and its flame)
        V3 bk = norm(s.v) * -1.0f; for (int q = 0; q < 2; q++) spawn(s.p + bk * (0.3f + 0.4f * q), bk * 2.0f + V3(grng.r(-0.4f, 0.4f), grng.r(0.2f, 0.6f), grng.r(-0.4f, 0.4f)), 0.9f, 0.22f, 0.6f, V3(0.78f, 0.78f, 0.80f), 0.55f, 0, 0.3f);
        spawn(s.p + bk * 0.25f, bk * 4.0f, 0.07f, 0.28f, 0, V3(6, 3.2f, 0.8f), 1, 1, 0);
        bool boom = s.life <= 0 || solidAt(np, !racersAreTargets());   // (in a race the cars are targets, tested below; in a showdown they are cover)
        for (auto& t : fighters) if (!boom && t.on && t.alive && (t.id != s.by || s.age > 0.3f) && len(t.pos + V3(0, 0.9f, 0) - np) < 0.9f) boom = true;
        if (!boom && q2Deep(np) && W.ctRay(s.p, norm(np - s.p), len(np - s.p) + 0.05f) < len(np - s.p) + 0.05f) boom = true;   // (4.6 a Quake 2 level's walls)
        { float t2; int k2; if (!boom && q2mon::hitLine(s.p, norm(np - s.p), len(np - s.p) + 0.4f, t2, k2)) boom = true; }
        if (!boom && racersAreTargets()) for (auto& a : ai) if (!a.dead && len(a.pos + V3(0, 0.7f, 0) - np) < 2.2f) boom = true;
        s.p = np; if (boom) { V3 p = s.p; int by = s.by; bool fake = s.fake; shells[i] = shells.back(); shells.pop_back(); explodeShell(p, by, fake); } else i++;
    }
}

// ---- one step of one fighter ----
static float& FOOT_CROUCH = cv::f("foot_crouch", 2.6f, 0.2f, 30, "metres a second, crouched"); static float& JUMP_V = cv::f("foot_jump", 7.2f, 0, 40, "how hard a jump takes off, metres a second"); static float& G_UP = cv::f("foot_gravity_up", 19, 1, 100, "gravity on the way up"); static float& G_DOWN = cv::f("foot_gravity_down", 25, 1, 100, "gravity on the way down");   // 2.8: crouched speed; a jump's take-off speed, gravity going up and coming down (3.9.0 higher and floatier, the user's Narrow One: about 1.35 m, 0.7 s)
static bool footOldMove = false, footTestAim = false; static float footAtX = NAN, footAtZ = NAN, footAtYaw = 0, footAtY = NAN;   // (3.9.4 --footat X Z YAW: out of the car you stand there, for tests)   // (footTestAim: 3.9.3 --aimhold)   // (3.9.0 --oldmove: the 3.6.10.64 run-up, stop and arcing turns, to compare)
// ---- 3.6.10.64 the feel on foot (the user: the player feels super clanky around the world now everything else is good) ----
// Before, you were at full run in a seventh of a second and stopped dead in a sixth, turned round on the spot whatever the
// speed, swung the body round at one fixed rate, popped up every kerb in a frame (and the camera with you) and ran one gait
// at every speed, feet skating at a walk. Now: a push-off and a run-up to speed, a stop that takes a step or two, a change
// of way that arcs round (tighter slow, wider fast), a hard reversal that plants and pushes back; the body turns on a
// spring and leans into the turn; kerbs and steps are taken over a few frames; each speed its own step length.
static float stepLenAt(float sp) { return 0.55f + 0.17f * sp; }   // one step's length (m) at a speed: short at a walk, long flat out
static float strideAdv(float sp, float dt) { return sp * dt * (float)M_PI / stepLenAt(sp); }   // the stride's phase (a footfall each half turn), so the feet keep pace with the ground
static struct FootFeel { float startT = -1, t90 = -1, relT = -1, tStop = -1, bank = 0, stepOff = 0, arc = 0; int plants = 0, steps[5] = {}, dust = 0; } ffeel;   // (tests: yours)
static V3 footSteer(Fighter& f, V3 hv, V3 want, bool precise, float dt) {   // precise: aiming, or sidestepping with the mouse: crisper
    float sp = len(hv), ws = len(want);
    if (ws < 0.05f) { float dec = (precise ? 34.0f : 21.0f) * dt; return sp <= dec ? V3() : hv * ((sp - dec) / sp); }   // a stop: a step or two
    if (sp < 0.6f) { V3 dv = want - hv; float dl = len(dv), a = (precise ? 34.0f : 22.0f) * dt; return dl <= a ? want : hv + dv * (a / dl); }   // the push-off
    V3 d = hv * (1 / sp), wd = want * (1 / ws); float ang = wrapPi(atan2f(wd.x, wd.z) - atan2f(d.x, d.z));
    if (!precise && fabsf(ang) > 2.3f && sp > 3.0f) {   // turned right round at speed: plant and push back
        if (f.plantT <= 0 && &f == &me) ffeel.plants++; f.plantT = 0.2f; float dec = 38 * dt; return sp <= dec ? V3() : hv * ((sp - dec) / sp); }
    float tr = (precise ? 16.0f : clampf(13.5f - 1.15f * sp, 4.5f, 12.0f)) * dt, r = clampf(ang, -tr, tr), c = cosf(r), s = sinf(r);   // (the velocity swings round: an arc)
    d = V3(d.x * c + d.z * s, 0, -d.x * s + d.z * c);
    float tgt = ws * (1 - 0.3f * clampf((fabsf(ang) - 0.7f) / 1.5f, 0, 1));   // (a sharp turn sheds a little speed into it)
    float up = std::max(9.0f, (precise ? 32.0f : 25.0f) - 2.1f * sp), nsp = sp < tgt ? std::min(tgt, sp + up * dt) : std::max(tgt, sp - 22 * dt);   // (quick off the mark, building more slowly to a sprint)
    if (&f == &me && fabsf(ang) > 0.3f) ffeel.arc = std::max(ffeel.arc, fabsf(ang) - fabsf(r));
    return d * nsp;
}
// what's underfoot: 0 hard (road, pavement, a roof), 1 grass and earth, 2 sand (or snow), 3 water, 4 a car's metal
static int footSurface(const Fighter& f, bool wading) {
    if (wading) return 3; float x = f.pos.x, z = f.pos.z; if (q2Deep(f.pos)) return 0;   // (6.9.2 under the ground: its own floors, not the grass two kilometres over them)
    if (f.pos.y > W.H(x, z) + 0.4f) return carTopAt(f.pos, f.pos.y + 0.3f) > f.pos.y - 0.25f ? 4 : 0;
    if (W.RD(x, z) < ROADW + 0.6f) return 0;
    if (W.desert() || W.icy() || W.beach(x, z)) return 2;   // (the desert's town is sand underfoot off the road; so is snow, and a beach)
    return W.city(x, z) ? 0 : 1;
}
static void footstep(Fighter& f, bool wading, int foot) {
    int k = footSurface(f, wading); bool you = &f == &me && !f.bot; float d = len(f.pos - earPos());
    if (T - f.stepSndT < 0.16f) return; f.stepSndT = T;   // 5.0.7 (the user: "the footstep sound sounds like a machine gun" on stairs) never faster than a fast run's feet
    if (you) ffeel.steps[k]++;
    sense::make(f.pos, (f.crouch ? 2.0f : f.sprinting ? 17.0f : 9.0f) + (wading ? 4.0f : 0.0f), f.id, false);   // (6.7 and heard: crouch to creep up on someone)
    float v = (you ? 0.55f : 0.40f) * (f.crouch ? 0.45f : 1.0f) * (f.sprinting ? 1.25f : 1.0f) * clampf(f.run / FOOT_RUN, 0.45f, 1.3f);
    if (you || d < 24) { hear(ws::STEP_HARD + k, f.pos, v * 0.75f, f.mini ? 0.7f : 1.0f); (void)foot; }
    if (wading) for (int i = 0; i < 3; i++) spawn(V3(f.pos.x, 0.05f, f.pos.z), V3(grng.r(-1, 1), grng.r(1, 2.5f), grng.r(-1, 1)), 0.4f, 0.12f, 0.4f, V3(0.75f, 0.85f, 0.95f), 0.6f, 0, -6);
    else if ((k == 2 || (k == 1 && f.sprinting)) && d < 60) {   // loose ground: a little dust kicked back off the heel
        V3 col = W.icy() ? V3(0.90f, 0.93f, 0.97f) : k == 2 ? V3(0.72f, 0.60f, 0.43f) : V3(0.45f, 0.38f, 0.27f), back = yawDir(f.yaw) * -1.0f, side = yawRight(f.yaw) * (foot & 1 ? -0.12f : 0.12f);
        for (int i = 0; i < (k == 2 ? 3 : 2); i++) spawn(f.pos + side + V3(0, 0.06f, 0), back * grng.r(0.4f, 1.2f) + V3(grng.r(-0.4f, 0.4f), grng.r(0.3f, 0.9f), grng.r(-0.4f, 0.4f)), grng.r(0.45f, 0.8f), 0.14f, 0.7f, col, 0.30f, 0, 0.25f);
        if (you) ffeel.dust++;
    }
}
static void plantForTests(const Fighter& f);   // (3.6.10.64, with the poses below)
// 5.4.0 (the user: "The players need proper swimming mechanics") swimming. At the surface you float with your head out,
// riding the swell, a breaststroke, or a crawl sprinting on stamina. Crouch, or looking well down as you swim on, dives;
// under it you swim the way you look, jump up, crouch down, and your breath runs out (then it hurts, till you come up).
// Swim at a pier, a wall or a bank you can reach and you pull yourself out. Guns are put away in the water. Bots follow
// whoever they are after into it and swim for the shore once they have nobody there to chase
static const float SWIM_SLOW = 2.65f, SWIM_FAST = 4.1f, SWIM_UNDER = 3.0f,   /* (5.4.1 the user: "slightly faster through the water": 15% on 2.3, 3.6, 2.6) */ SWIM_REST = 1.22f, SWIM_DEEP = 1.35f, SWIM_STAND = 1.15f, BREATH_S = 22.0f;   // (m/s; the body's root below the surface, floating; deeper than this you swim, shallower than that you stand; seconds of breath)
static int swimStrokes = 0, swimDives = 0, swimDrowned = 0, swimClimbs = 0, swimBots = 0, swimSplash = 0; static float swimDeepest = 0, swimUnderT = 0;   // (tests: the general dump's "swim")
static float swimTest[6] = { 0, 1e9f, 0, 0, 0, 0 };   // (tests, FCF_SWIMTEST: which, the bot's nearest to you, its frames swimming, swimming at the end, the ground's height where it is, alive)
static bool waterTop(V3 p, float& top) {   // in the water at p (a body standing there, its feet): its surface
    if (q2Deep(p)) { if (!q2WaterFn || !q2WaterFn(p + V3(0, 0.3f, 0))) return false;
        float lo = p.y + 0.3f, hi = lo; while (hi < p.y + 12 && q2WaterFn(V3(p.x, hi, p.z))) { lo = hi; hi += 0.5f; }   // (up to where it stops, then halved down to a centimetre)
        for (int i = 0; i < 6; i++) { float m = (lo + hi) / 2; if (q2WaterFn(V3(p.x, m, p.z))) lo = m; else hi = m; } top = q2::surfaceOf(p, lo); return true; }   // (6.2 the roof of a flooded passage is no surface to breathe at)
    if (W.HW(p.x, p.z) >= -0.05f) return false;
    top = seaY(p.x, p.z, T, W.seaAmp(p.x, p.z)); return p.y < top;
}
static V3 shoreNear(V3 p) {   // the nearest ground out of the sea (for a bot swimming with nobody to chase)
    for (float r = 3; r < 300; r += 3) for (int k = 0; k < 24; k++) { float a = k * 0.2618f; V3 q = p + V3(cosf(a) * r, 0, sinf(a) * r);
        if (W.HW(q.x, q.z) > 0.25f && !solidAt(V3(q.x, W.H(q.x, q.z) + 1, q.z), false)) { q.y = W.ground(q.x, q.z, W.H(q.x, q.z) + 1); return q; } }
    return p;
}
static float swimChase[NSLOT];   // (5.4.0 when a battle royale bot last went after a swimmer, br.h)
static bool botMaySwim(const Fighter& f) {   // in it already, or the one it is after is
    if (f.swim || (f.id >= 0 && f.id < NSLOT && T - swimChase[f.id] < 0.5f && swimChase[f.id] > 0)) return true; const int t = f.target; return t >= 0 && t < NSLOT && fighters[t].on && fighters[t].alive && fighters[t].swim && flatDist(fighters[t].pos, f.pos) < 60;
}
static float botWallT = 0, botCarT = 0;   // (tests) bot-seconds spent walking into a wall, and into a car
static void stepFighter(Fighter& f, FootIn in, float dt, bool canFire, bool canMove) {
    f.combat = std::max(0.0f, f.combat - dt * 0.033f);   // (5.6.0 the heart settles in half a minute)
    f.sinceShot += dt; if (f.sinceShot > 0.18f) f.bloom = std::max(0.0f, f.bloom - dt * FEEL[f.gun].bloomBack * (f.run < 0.5f ? 1.0f : 0.6f));   // (holding the trigger keeps it open)
    f.cd = std::max(0.0f, f.cd - dt); f.hurtT = std::max(0.0f, f.hurtT - dt); f.kick = std::max(0.0f, f.kick - dt * 7); f.rollCD = std::max(0.0f, f.rollCD - dt); f.hitByT += dt;
    stepHandling(f, dt);
    f.landK = std::max(0.0f, f.landK - dt * 4);
    float g0 = fGround(f, f.pos, f.pos.y + 0.6f);
    if (!f.alive) {   // down: slide to a stop and lie where they fell
        f.deadT += dt; f.vel = f.vel * expf(-5 * dt); f.pos.x += f.vel.x * dt; f.pos.z += f.vel.z * dt; { const float y0 = f.pos.y; f.pos.y = fGround(f, f.pos, f.pos.y + 0.6f); if (q2Deep(f.pos) && q2WaterFn && q2WaterFn(V3(f.pos.x, y0 + 0.2f, f.pos.z))) f.pos.y = std::max(f.pos.y, y0 - 1.1f * dt); } f.run = 0;   /* (6.2 in a pool: sinking, not at once on its floor) */ f.aim = 0;
        f.slideT = 0; f.mantleT = -1; f.air = false; f.crouchK *= expf(-8 * dt); f.slideK *= expf(-8 * dt); return;
    }
    if (!canMove) in = FootIn();
    if (f.cheer > 0.02f) { in = FootIn(); f.vel.x *= expf(-10 * dt); f.vel.z *= expf(-10 * dt); }   // (5.8.3 the user: "plant the feet of the winner as they can move around otherwise doing the celebratory dance": no walking, jumping, crouching or rolling while they dance)
    if (f.mini) in.jump = in.crouch = false;   // (a mini Warden has its jetpack)
    V3 mv(in.mx, 0, in.mz); float ml = len(mv); if (ml > 1) { mv = mv * (1 / ml); ml = 1; }
    if (f.bot && f.id >= 0 && f.id < NSLOT && qClimb[f.id] == 0 && navWantLad[f.id] > Q2_LIFT) { qClimb[f.id] = 2; qEnd[f.id] = navLadEnd[f.id]; qFrom[f.id] = navLadFrom[f.id]; qClimbT[f.id] = 0; qLift[f.id] = navWantLad[f.id] - Q2_LIFT - 1; }   // 5.0.5 a bot whose way goes up a Quake 2 lift: onto it, wait to be carried up, off at the top
    if (f.bot && f.id >= 0 && f.id < NSLOT && qClimb[f.id] == 2) { const int id = f.id; V3 lo, hi, lm, go = qEnd[id]; qClimbT[id] += dt;
        if ((flatDist(f.pos, qEnd[id]) < 0.5f && fabsf(f.pos.y - qEnd[id].y) < 0.6f) || qClimbT[id] > 12 || !q2Deep(f.pos) || !q2::liftBox(qLift[id], &lo, &hi, &lm)) { if (flatDist(f.pos, qEnd[id]) < 0.5f && fabsf(f.pos.y - qEnd[id].y) < 0.6f) q2BotLifts++; qClimb[id] = 0; }
        else if (f.pos.y < qEnd[id].y - 0.4f) { go = q2::liftMid(qLift[id]);   // (not up yet: to the middle of it, once it is down for you; till then, wait beside it)
            if (q2::liftPos(qLift[id]) < 0.97f && f.pos.y < hi.y + lm.y * q2::liftPos(qLift[id]) - 0.5f) go = qFrom[id]; }   // (6.9.2 beside it: at the foot of its way, never where it comes down)
        V3 d(go.x - f.pos.x, 0, go.z - f.pos.z); const float dl = len(d); mv = dl > 0.3f ? d * (1 / dl) : V3(); ml = dl > 0.3f ? 1.0f : 0.0f; }
    if (f.bot && f.id >= 0 && f.id < NSLOT && (qClimb[f.id] == 1 || qClimb[f.id] == -1)) { V3 d(qEnd[f.id].x - f.pos.x, 0, qEnd[f.id].z - f.pos.z); const float dl = len(d); if (dl > 0.05f) { mv = d * (1 / dl); ml = 1; } }   // 5.0.5 a bot on a Quake 2 ladder keeps on to where it comes out
    // 2.8 the buttons: a press is the moment it goes down. A jump pressed a little early still happens when it can
    bool crouchHit = in.crouch && !f.prevCrouch; f.jumpBuf = in.jump && !f.prevJump ? 0.12f : std::max(0.0f, f.jumpBuf - dt); f.prevJump = in.jump; f.prevCrouch = in.crouch;
    bool mantling = f.mantleT >= 0;
    if (in.roll && !f.prevRoll && f.rollT <= 0 && f.rollCD <= 0 && f.stamina > 0.25f && !mantling && !f.air && !f.swim) {
        f.rollT = ROLL_LEN; f.rollCD = 1.1f; f.stamina -= 0.25f; f.rollYaw = ml > 0.2f ? atan2f(mv.x, mv.z) : f.yaw; f.yaw = f.rollYaw; f.slideT = 0; hear(ws::SCUFF, f.pos, 0.6f);
    }
    // 3.9.4 a ladder (world.h skyways): walk into one at its foot, or off the roof's edge at its top, and you are on it.
    // Pushing at the wall climbs, pulling away goes down; at the top you haul yourself over onto the roof, at the foot you
    // step off; a jump pushes you off it. Yours only (the bots keep to the ground)
    if (&f == &me && !f.bot && std::isfinite(footAtX) && !(std::isfinite(footAtY) && footAtY < -1500 && !q2Deep(f.pos))) {   /* (5.0.5 a --footy down in the Quake 2 level: once you are in it) */ f.pos = V3(footAtX, std::isfinite(footAtY) ? footGround(V3(footAtX, footAtY, footAtZ), footAtY + 0.5f) : W.ground(footAtX, footAtZ, 1e9f), footAtZ);   // (4.0 --footy Y: on the floor near that height, not the roof)
     f.yaw = footAtYaw; footYaw = footAtYaw; f.vel = V3(); footAtX = NAN; }
    f.ladderCD = std::max(0.0f, f.ladderCD - dt);
    if (f.ladder < 0 && f.bot && !f.mini && !mantling && f.ladderCD <= 0 && f.id >= 0 && f.id < NSLOT && navWantLad[f.id] != 0) {   // 3.9.15 a bot whose way goes up or down a ladder takes it
        int li = abs(navWantLad[f.id]) - 1; bool up = navWantLad[f.id] > 0;
        if (li < (int)W.ladders.size()) { const Ladder& L = W.ladders[li]; V3 n(L.nx, 0, L.nz), roof(L.x - n.x * 0.9f, L.y1, L.z - n.z * 0.9f);
            bool at = up ? flatDist(f.pos, V3(L.x, 0, L.z)) < 1.1f && fabsf(f.pos.y - L.y0) < 1.0f : flatDist(f.pos, roof) < 1.3f && fabsf(f.pos.y - L.y1) < 1.0f;
            if (at) { f.ladder = li; f.ladDir = up ? 1 : -1; f.vel = V3(); f.air = false; f.slideT = 0; f.climbPh = 0; f.climbV = 0; f.jumpBuf = 0; if (!up) f.pos.y = L.y1 - 1.5f; f.ladderCD = 0.3f; botLadders++; } }
    }
    if (f.ladder < 0 && !mantling && !f.mini && !f.bot && &f == &me && ml > 0.3f && f.ladderCD <= 0 && f.rollT <= 0) {
        bool top = false; int li = W.ladderNear(f.pos, mv * (1 / ml), top);
        if (li >= 0) { const Ladder& L = W.ladders[li]; f.ladder = li; f.vel = V3(); f.air = false; f.swim = f.under = false;   /* (5.4.0 a pier's swim ladder, from the water) */ f.slideT = 0; f.climbPh = 0; f.climbV = 0; f.jumpBuf = 0; if (top) f.pos.y = L.y1 - 1.5f; f.ladderCD = 0.3f; }
    }
    if (f.ladder >= 0 && f.ladder < (int)W.ladders.size()) {
        const Ladder& L = W.ladders[f.ladder]; V3 n(L.nx, 0, L.nz);
        float c = ml > 0.2f ? dot(mv, n * -1.0f) : 0; if (fabsf(c) < 0.3f) c = 0;
        if (f.bot) { c = (float)f.ladDir; f.jumpBuf = 0; }   // (3.9.15 a bot climbs the way its path goes, all the way)
        float v = c * 2.6f; f.climbV = v; f.climbPh += v * dt; f.pos = V3(L.x, f.pos.y + v * dt, L.z); f.yaw = atan2f(-n.x, -n.z); f.vel = V3(); f.run = 0; f.air = false; f.aim = 0;
        f.prevRoll = in.roll; fmv.climbs += fabsf(v) * dt;
        if (f.jumpBuf > 0 && f.ladderCD <= 0) { f.ladder = -1; f.ladderCD = 0.6f; f.jumpBuf = 0; f.vel = n * 3.2f + V3(0, 3.5f, 0); f.air = true; f.airT = 0; }   // (pushed off)
        else if (v < 0 && f.pos.y <= L.y0) { f.pos.y = L.y0; f.ladder = -1; f.ladderCD = 0.6f; }   // (stepped off at the foot)
        else if (v > 0 && f.pos.y >= L.y1 - 1.0f) {   // over the top: a haul onto the roof
            f.ladder = -1; f.ladderCD = 0.6f; f.mantleT = 0; f.mantleA = f.pos; f.mantleB = V3(L.x - n.x * 0.9f, L.y1 + 0.02f, L.z - n.z * 0.9f); f.mantleLen = 0.5f; fmv.mantles++; fmv.ladderTops++;
            hear(ws::SCUFF, f.pos, 0.6f, 1.1f); }
        else if (v != 0 && fmodf(f.climbPh, 0.6f) < fabsf(v) * dt) hear(ws::RUNG, f.pos, 0.6f);   // (a rung under a hand)
        if (f.ladder >= 0) return;
    } else f.ladder = -1;
    f.prevRoll = in.roll; bool rolling = f.rollT > 0; if (rolling) f.rollT = std::max(0.0f, f.rollT - dt);
    // a slide: crouch while sprinting (or running flat out). It carries you on for SLIDE_LEN seconds, low, and you can shoot from it
    V3 hv0(f.vel.x, 0, f.vel.z); float sp0 = len(hv0);
    if (crouchHit && !f.air && !rolling && !mantling && !f.swim && f.slideT <= 0 && (f.sprinting || sp0 > FOOT_RUN + 0.8f)) {
        f.slideT = SLIDE_LEN; f.slideV = std::max(sp0, FOOT_SPRINT) * 1.25f; f.slideDir = sp0 > 0.5f ? hv0 * (1 / sp0) : yawDir(f.yaw); fmv.slides++; fmv.slideFrom[0] = f.pos.x; fmv.slideFrom[1] = f.pos.z;
        hear(ws::SCUFF, f.pos, 0.9f, 0.85f);
    }
    bool sliding = f.slideT > 0;
    f.crouch = (in.crouch || sliding) && !rolling && !mantling && !f.swim;   // (5.4.0 in the water crouch dives instead)
    // aiming: you lock on to whoever is nearest the middle of your view; a bot has already chosen
    // 2.6 the trigger, for you: a tap just before the gun is ready is kept (a fifth of a second) and fires the moment it is
    static bool prevFire = false; static float tapBuf = 0; bool you = &f == &me && !f.bot;
    if (you) { if (in.fire && !prevFire) tapBuf = 0.2f; else tapBuf = std::max(0.0f, tapBuf - dt); prevFire = in.fire; if (tapBuf > 0 && canFire) in.fire = true; }
    if (f.mini && f.id >= 0 && f.id < NSLOT) { float& s = spool[f.id]; const bool want = in.fire && canFire && f.alive && f.gun == G_CHAIN; if (want && s < 0.05f) { hear(ws::SPOOL, f.pos + V3(0, 1.2f, 0), 0.8f, clampf(0.75f / (SPOOL_T + 0.1f), 0.6f, 1.8f)); }
        s = clampf(s + (want ? dt / std::max(SPOOL_T, 0.01f) : -dt / 0.9f), 0, 1); spoolA[f.id] = fmodf(spoolA[f.id] + s * 34 * dt, 6.2832f); if (want && s < 1) { in.fire = false; f.aimHold = 0.6f; } }
    bool trigger = in.fire && canFire && !rolling && !mantling && f.meleeT <= 0 && !f.swim; float aimYaw = f.bot ? f.yaw : footYaw;
    if (you && footTouchAim) { V3 d = footAimPt - f.pos; aimYaw = atan2f(d.x, d.z); }   // (2.9.1 he turns to the finger)
    bool ads = in.ads && !f.bot && !rolling && !mantling && !f.swim;
    if (!f.bot) { if (ads) f.target = -1; else if (footTouchAim && you) f.target = trigger ? pickFoe(f, aimYaw, 0.14f) : -1; else if (footLookMouse) f.target = -1; else if (trigger || f.aimHold > 0) f.target = pickFoe(f, footYaw, 0.35f); else f.target = -1; }   // (5.1.7 a mouse aims itself; a pad's lock only near the crosshair)   // (a finger: locks only onto someone right by it)   // (down the sights: no lock, you aim)
    if (f.target >= 0 && !tgtAlive(f.target)) f.target = -1;
    if (f.target >= 0 && f.target == f.aimAt) f.aimT += dt; else { f.aimAt = f.target; f.aimT = 0; } if (f.hurtT > 0) f.aimT = std::min(f.aimT, 0.4f);   // 5.1.7 how long its aim has been on them (a hit throws it off)
    if (f.target >= 0) { V3 d = tgtPos(f.target) - f.pos; aimYaw = atan2f(d.x, d.z); }
    if (trigger) f.aimHold = 0.6f; else f.aimHold = std::max(0.0f, f.aimHold - dt);
    bool aiming = ((trigger || f.aimHold > 0 || (you && footTestAim)) && !rolling && !mantling) || ads;   // (3.9.3 footTestAim: --aimhold, held up for a test: strafing seen)
    { float want = 0; if (ads) want = footPitch * 0.8f; else if (f.target >= 0) { V3 d = tgtPos(f.target) - (f.pos + V3(0, 1.4f * bodyK(f), 0)); want = -atan2f(d.y, sqrtf(d.x * d.x + d.z * d.z)); }
      f.aimPitch += (clampf(want, -0.9f, 0.9f) - f.aimPitch) * (1 - expf(-14 * dt)); }   // (where the gun points up or down: the body follows it)
    // speed: a roll is a burst; aiming slows you to a walk; sprinting drains stamina; crouched is slow; water drags
    if (f.stamina <= 0.02f) f.winded = true; else if (f.stamina > 0.3f) f.winded = false;
    f.sprinting = in.sprint && !aiming && !rolling && !f.crouch && !mantling && ml > 0.5f && !f.winded;
    f.stamina = clampf(f.stamina + (f.sprinting ? -dt / (&f == &me ? footLungs : 4.5f) : dt / 5.0f), 0, 1);
    // 5.4.0 in the water: deeper than SWIM_DEEP with the chest under, you swim (the sea, 5.2.2, and a Quake 2 level's water,
    // 3.9.10). In it, shallower than SWIM_STAND at the surface, you stand up again. Bots only follow someone in (botMaySwim)
    float wTop = 0; const bool inWater = !f.mini && !f.riding && !mantling && waterTop(f.pos, wTop);
    if (inWater) { const float depth = wTop - g0; f.waterTop = wTop;
        if (!f.swim && depth > SWIM_DEEP && f.pos.y + 1.15f < wTop) {   // (a bot too, however it got there: botMaySwim only lets it walk in after someone)
            f.swim = true; f.under = false; f.air = false; f.slideT = 0; f.rollT = 0; f.swimT = 0;
            if (f.vel.y < -2.5f) { swimSplash++; for (int i = 0; i < (q2Deep(f.pos) ? 0 : 26); i++) { float a = grng.r(0, 6.2832f), r = grng.r(0.5f, 2.2f); spawn(V3(f.pos.x, wTop + 0.05f, f.pos.z), V3(cosf(a) * r, grng.r(2.5f, 6.0f), sinf(a) * r), 0.8f, 0.16f, 0.5f, V3(0.80f, 0.88f, 0.95f), 0.7f, 0, -7); }
                hear(ws::SPLASH, f.pos, clampf(-f.vel.y * 0.12f, 0.4f, 1.0f)); }
        } else if (f.swim && !f.under && depth < SWIM_STAND) f.swim = false;   // (wading out: on your feet)
    } else if (f.swim && !mantling) { f.swim = false; f.under = false; }
    else if (!inWater) f.under = false;
    if (f.swim) { f.swimT += dt; if (!q2Deep(f.pos)) seaSwims++; if (f.bot) swimBots++; } else f.swimT = 0;
    float top = rolling ? FOOT_ROLL : aiming ? FOOT_AIM : f.sprinting ? FOOT_SPRINT : FOOT_RUN; bool wading = !q2Deep(f.pos) && W.HW(f.pos.x, f.pos.z) < -0.05f && f.pos.y < 0.1f; if (wading) top *= clampf((f.boots ? 0.95f : 0.85f) - (f.boots ? 0.6f : 0.9f) * (seaY(f.pos.x, f.pos.z, T, W.seaAmp(f.pos.x, f.pos.z)) - f.pos.y), 0.3f, f.boots ? 0.95f : 0.85f);
    if (f.boots && !rolling) top *= 1.07f;   // (5.6.1 boots: a little quicker, and the shallows slow you less)   // (3.6.10.23 by its depth: ankle deep hardly slows you, waist deep is a slog; 32 cm as it was)
    if (f.swim) top = f.under ? SWIM_UNDER : f.sprinting ? SWIM_FAST : SWIM_SLOW;   // (5.4.0 a crawl, on stamina, or a breaststroke; under, a glide)
    if (f.crouch && !f.air && !sliding) top = std::min(top, aiming ? FOOT_CROUCH * 0.8f : FOOT_CROUCH);
    bool vyJet = false; V3 want = rolling ? yawDir(f.rollYaw) * top : mv * top, hv(f.vel.x, 0, f.vel.z), dv = want - hv; float dl = len(dv), acc = (rolling ? 70.0f : ml > 0.05f ? 38.0f : 30.0f) * dt;
    if (f.air && !rolling) acc = (ml > 0.05f ? (footOldMove ? 10.0f : 26.0f) : 2.0f) * dt;   // (in the air: control, and the run carries on. 3.9.0 a good deal of it: steer a jump where you want it)
    if (f.mini && f.jetT > 0) { f.jetT -= dt; vyJet = true; }   // (a jetpack burst: it flies, it does not run)
    else if (sliding) {   // the slide: steer it a little; it slows from a burst down to a crouch
        if (ml > 0.2f) { float a = wrapPi(atan2f(mv.x, mv.z) - atan2f(f.slideDir.x, f.slideDir.z)), r = clampf(a, -1.5f * dt, 1.5f * dt), c = cosf(r), s = sinf(r); f.slideDir = V3(f.slideDir.x * c + f.slideDir.z * s, 0, -f.slideDir.x * s + f.slideDir.z * c); }
        f.slideV = std::max(3.5f, f.slideV - dt * 7.8f); hv = f.slideDir * f.slideV; f.slideT -= dt;
        fmv.slideT += dt;
    } else if (f.swim) { const float a2 = (ml > 0.05f ? 7.5f : 2.5f) * dt; hv = dl <= a2 ? want : hv + dv * (a2 / dl); }   // (5.4.0 the water: slow to get going, a glide to a stop)
    else if (f.air || rolling || f.mini) hv = dl <= acc ? want : hv + dv * (acc / dl);
    else if (footOldMove) hv = footSteer(f, hv, want, aiming || (you && footStrafeOnly && !f.sprinting), dt);   // 3.6.10.64 a run-up, a stop, an arc
    else { float a2 = (len(want) > 0.05f ? 60.0f : 48.0f) * dt; hv = dl <= a2 ? want : hv + dv * (a2 / dl); }   // 3.9.0 (the user: "our movement is from 1998"; "make it feel like" Narrow One): at speed in a tenth of a second, stopped as fast, any way at once
    // facing: the target while aiming, otherwise the way you run (or slide)
    bool faceView = you && footStrafeOnly && !f.sprinting && ml > 0.1f;   // (2.8 with the mouse or right stick to look: he faces where you look and sidesteps, he does not turn side-on)
    float tgtYaw = rolling ? f.rollYaw : aiming || faceView ? aimYaw : sliding ? atan2f(f.slideDir.x, f.slideDir.z) : ml > 0.1f ? atan2f(mv.x, mv.z) : f.yaw, turn = (aiming ? (&f == &me && !f.bot ? 26.0f : 16.0f) : 11.0f) * dt;   // (you snap round to aim)
    float yaw0 = f.yaw;
    if ((you && aiming) || rolling) { f.yaw = wrapPi(f.yaw + clampf(wrapPi(tgtYaw - f.yaw), -turn, turn)); f.yawV = 0; }   // (you, aiming: straight round to it, as before)
    else {   // 3.6.10.64 the body turns on a spring (critically damped, exact at any frame rate): it eases into a turn and settles, no snap
        float w = aiming ? 22.0f : 15.0f, ex = expf(-w * dt), e = -wrapPi(tgtYaw - f.yaw), t = (f.yawV + w * e) * dt;
        f.yawV = clampf((f.yawV - w * t) * ex, -14, 14); e = (e + t) * ex; f.yaw = wrapPi(tgtYaw + e);
    }
    // a jump, or (a ledge or a car in front, low enough) a mantle up onto it. In the air, pushing at a ledge in reach climbs it too
    if (!mantling && !rolling && !f.mini) {
        V3 dir = ml > 0.2f ? mv * (1 / ml) : yawDir(f.yaw), to; bool want2 = f.jumpBuf > 0 && (!f.air || f.coyote > 0 || f.swim);
        if (f.swim && !f.under && (want2 || ml > 0.5f) && fabsf(f.pos.y - (f.waterTop - SWIM_REST)) < 0.5f && ledgeAhead(f, dir, 0.45f, SWIM_REST + 1.6f, to)) {   // 5.4.0 swum up to a pier, a wall or a bank you can reach: hauled out
            f.mantleT = 0; f.mantleA = f.pos; f.mantleB = to; f.mantleLen = 0.55f + 0.12f * std::max(to.y - f.pos.y, 0.0f); f.jumpBuf = 0; f.swim = false; f.under = false; f.air = false; f.vel = V3();
            mantling = true; fmv.mantles++; swimClimbs++; hear(ws::STEP_WATER, f.pos, 0.9f);
            for (int i = 0; i < 10; i++) spawn(f.pos + V3(grng.r(-0.4f, 0.4f), SWIM_REST + 0.3f, grng.r(-0.4f, 0.4f)), V3(grng.r(-0.5f, 0.5f), grng.r(-1.0f, 0.2f), grng.r(-0.5f, 0.5f)), 0.6f, 0.08f, 0.2f, V3(0.8f, 0.88f, 0.95f), 0.6f, 0, -7);
        } else if ((want2 && !f.swim && ledgeAhead(f, dir, 0.75f, 1.85f, to)) || (f.air && ml > 0.3f && f.vel.y < 4 && ledgeAhead(f, dir, 0.3f, 1.35f, to))) {
            f.mantleT = 0; f.mantleA = f.pos; f.mantleB = to; float rise = to.y - f.pos.y; f.mantleLen = 0.22f + 0.1f * std::max(rise, 0.0f); f.jumpBuf = 0; f.slideT = 0; f.air = false; f.vel = V3();
            mantling = true; sliding = false; fmv.mantles++; fmv.mantleRise = std::max(fmv.mantleRise, rise); hear(ws::SCUFF, f.pos, 0.6f, 1.1f);
        } else if (want2 && !f.swim) {
            f.vel.y = JUMP_V; f.air = true; f.coyote = 0; f.jumpBuf = 0; f.slideT = 0; sliding = false; f.airT = 0; fmv.jumps++; fmv.jumpFrom = f.pos.y; fmv.peak = 0; hear(ws::CLOTH, f.pos, 0.5f, 1.1f);
        }
    }
    float sp;
    if (mantling) {   // the climb: up first, then over onto the top, quick
        f.mantleT += dt / f.mantleLen; float u = std::min(f.mantleT, 1.0f), uy = clampf(u / 0.7f, 0, 1), ux = clampf((u - 0.3f) / 0.7f, 0, 1); uy = uy * (2 - uy); ux = ux * ux * (3 - 2 * ux);
        V3 a = f.mantleA, b = f.mantleB; f.pos = V3(a.x + (b.x - a.x) * ux, a.y + (b.y - a.y) * uy + 0.08f * sinf(u * (float)M_PI), a.z + (b.z - a.z) * ux);
        V3 d = b - a; d.y = 0; float L = len(d); f.yaw = L > 0.05f && !aiming ? wrapPi(f.yaw + clampf(wrapPi(atan2f(d.x, d.z) - f.yaw), -turn, turn)) : f.yaw;
        f.vel = V3(); sp = 0;
        if (f.mantleT >= 1) { f.mantleT = -1; f.pos = b; f.vel = L > 0.05f ? d * (2.5f / L) : V3(); f.landK = 0.4f; f.air = false; }
    } else {
        // move: walls, cars, deep water and steps too high all stop you
        V3 np = f.pos + hv * dt; float imp = 0; np.y = f.pos.y; bool hitWall = W.collide(np, hv, FOOT_R, imp); if ((!f.mini || q2Deep(np)) && W.ctPush(np, FOOT_R, hv, bodyK(f))) hitWall = true; { V3 b4 = np; pushFromCars(np, hv, FOOT_R); if (f.bot && !f.mini && showdownOn) { if (hitWall) botWallT += dt; if (flatDist(b4, np) > 1e-4f) botCarT += dt; } }
        float g = fGround(f, np, f.pos.y + 0.6f);
        if ((!vyJet && !q2Deep(np) && W.HW(np.x, np.z) < -1.0f && (f.mini || (f.bot && !botMaySwim(f)))) || g > f.pos.y + 0.8f || (q2Deep(np) && g < f.pos.y - 200 && g0 > f.pos.y - 200)) { np.x = f.pos.x; np.z = f.pos.z; hv = V3(); g = g0; }   // (5.0.5 in a Quake 2 level: no step to where there is no floor under you at all, inside a wall the collider missed)
        if (q2Deep(np) && q2SolidFn && q2SolidFn(np + V3(0, 0.95f, 0)) && !q2SolidFn(f.pos + V3(0, 0.95f, 0))) { np.x = f.pos.x; np.z = f.pos.z; hv = V3(); g = g0; }   // (6.4.1 whatever the walls let by, the map itself does not)
        if (sliding && len(hv) < 2.0f) f.slideT = 0;   // (slid into something)
        float y = f.pos.y, vy = f.vel.y; bool wasAir = f.air; if (vyJet) vy += 19 * dt;   // the jet nearly holds it up
        float moved = flatDist(np, f.pos), slopeOK = 0.05f + 0.75f * moved;   // (3.6.10.64 a kerb or a step, not a slope: the body drawn takes it over a few frames, stepOff)
        if (!wasAir && !vyJet && vy <= 0 && y > g + 0.02f && y - g < 0.6f) { if (y - g > slopeOK) f.stepOff += y - g; y = g; }   // (running down a slope, off a kerb or down a stair: stay on your feet. 5.0.7 to 0.6 m, so a Quake 2 stair, 0.5, is a step, not a fall and a thud each one)
        V3 ladMid; int qLad = q2Deep(f.pos) && !f.mini ? q2::ladderAt(f.pos, nullptr, &ladMid) : -1;   // 5.0.5 (the user: "can we fix lifts and ladders in the q2 gauntlet") on a Quake 2 ladder, as Quake 2 has it:
        float toLad = 0; if (qLad >= 0 && ml > 0.3f) { V3 d(ladMid.x - f.pos.x, 0, ladMid.z - f.pos.z); const float dl = len(d); if (dl > 1e-3f) toLad = dot(mv * (1 / ml), d * (1 / dl)); }
        int qb = 0; if (f.bot && f.id >= 0 && f.id < NSLOT) { const int id = f.id, w = navWantLad[id];   // 5.0.5 a bot takes one when its way goes up or down it, and keeps on until it is off it at the other end
            if (qClimb[id] == 0 && qLad >= 0 && abs(w) > Q2_LAD && abs(w) < Q2_LIFT) { qClimb[id] = w > 0 ? 1 : -1; qEnd[id] = navLadEnd[id]; qClimbT[id] = 0; }
            if (qClimb[id] == 1 || qClimb[id] == -1) { qClimbT[id] += dt; if (qClimbT[id] > 5 || flatDist(f.pos, qEnd[id]) < 0.4f || (qClimb[id] > 0 && qLad < 0 && qClimbT[id] > 0.2f) || (qClimb[id] < 0 && (qLad < 0 || f.pos.y < g + 0.05f) && qClimbT[id] > 0.2f)) qClimb[id] = 0; }
            qb = qClimb[id] == 2 ? 0 : qClimb[id]; }
        f.qLadder = false;
        if (qLad >= 0 && (f.bot ? qb != 0 && !(qb < 0 && f.pos.y < g + 0.05f) : toLad > 0.3f || (f.vel.y > -0.5f && !in.jump && toLad > -0.3f && f.pos.y > g + 0.3f))) {   // pushing into it climbs, pulling away climbs down, still holds on; a jump lets go
            vy = f.bot ? (qb > 0 ? 3.2f : -2.6f) : toLad > 0.3f ? 3.2f : toLad < -0.3f ? -2.6f : 0.0f; y += vy * dt; if (y < g) { y = g; vy = 0; } float top = 0; q2::ladderAt(f.pos, &top, nullptr);
            if (y > top + 0.2f) y = top + 0.2f;   // (at its top: over onto the floor beside it as you keep pushing)
            fmv.climbs += fabsf(vy) * dt; if (f.bot) q2BotClimb += fabsf(vy) * dt; f.airT = 0;   // (5.1.7 the user: no rung sound in the gauntlet)
            f.qLadder = true; f.climbV = vy; f.climbPh += vy * dt; { V3 d(ladMid.x - f.pos.x, 0, ladMid.z - f.pos.z); if (len(d) > 0.05f) f.yaw = atan2f(d.x, d.z); } }   // (5.1.7 the climbing pose, facing the ladder)
        else if (f.swim) {   // 5.4.0 floating: held at the surface on a spring (it rides the swell). Under: the way you look, jump up, crouch down, and a little lift
            const float rest = f.waterTop - SWIM_REST, look = you && !footTouchAim ? clampf((footPitch - 0.2f) * 1.8f, -1, 1) : 0.0f;   // (look: how far down past the camera's rest you look; touch has its buttons only)
            if (!f.under) { vy += ((rest - y) * 14 - vy * 5) * dt;
                if ((crouchHit || (look > 0.55f && ml > 0.3f)) && y < rest + 0.3f && rest - g > 0.4f) { f.under = true; vy = -2.2f; swimDives++; hear(ws::SPLASH, f.pos, 0.35f, 1.1f); } }   // (a dive)
            else { float w = in.jump ? 2.4f : in.crouch ? -2.3f : 0.6f; w -= look * SWIM_UNDER * ml; vy += (w - vy) * (1 - expf(-4 * dt));
                if (y >= rest - 0.05f && vy > 0) { f.under = false; y = std::min(y, rest); if (f.breath < 0.6f) hear(ws::STEP_WATER, f.pos, 0.9f, 0.85f); } }   // (surfaced: a gasp if you were short)
            y += vy * dt; if (q2Deep(f.pos)) { const float rf = q2::swimRoof(f.pos); if (y > rf) { y = std::max(rf, g); vy = std::min(vy, 0.0f); if (y < rest - 0.3f) f.under = true; } }   // (6.2 a flooded passage's roof)
            if (y < g) { y = g; vy = std::max(vy, 0.0f); }
            if (f.under && y < rest + 0.1f && look != 0) { const float k = sqrtf(std::max(0.15f, 1 - look * look * ml)); hv = hv * (1 - (1 - k) * std::min(1.0f, 6 * dt)); }   // (diving steeply: less of it along)
        }
        else if (y > g + 0.02f || vy > 0) { vy -= (f.mini || vy > 0 ? G_UP : G_DOWN) * dt; y += vy * dt; if (y <= g) { if (wasAir && f.airT > 0.12f && !f.mini) { f.landK = clampf(-vy / 10, 0.35f, 1.0f); fmv.lands++; hear(ws::LAND, f.pos, 0.85f * f.landK); } y = g; vy = 0; } }
        else { if (!wasAir && g - y > slopeOK) f.stepOff -= g - y; y = g; vy = 0; }
        f.pos = V3(np.x, y, np.z); f.vel = V3(hv.x, vy, hv.z); f.air = !f.swim && qLad < 0 && y > g + 0.02f;
        sp = sqrtf(hv.x * hv.x + hv.z * hv.z);
    }
    if (f.swim || f.breath < 1) {   // 5.4.0 breath: under, it runs out (yours goes further with the lungs you have earned), then the water hurts till you come up
        const float lungs = BREATH_S * (&f == &me ? footLungs / 4.5f : 1.0f);
        if (f.swim && f.under) { f.breath = std::max(0.0f, f.breath - dt / lungs); if (you) swimUnderT += dt;
            if (f.breath <= 0) { if ((f.drownT -= dt) <= 0) { f.drownT = 0.75f; damageFighter(f, 9, -1, V3(0, 1, 0), true); swimDrowned++; if (you) say("SURFACE FOR AIR!", V3(0.5f, 0.8f, 1), 1.0f); } } else f.drownT = 0.3f;
            if (fmodf(T + f.id * 0.37f, f.breath < 0.25f ? 0.35f : 0.9f) < dt) for (int i = 0; i < 3; i++) spawn(f.pos + V3(0, 1.5f, 0) + yawDir(f.yaw) * 0.2f, V3(grng.r(-0.2f, 0.2f), grng.r(0.6f, 1.2f), grng.r(-0.2f, 0.2f)), 1.2f, 0.05f, 0.1f, V3(0.85f, 0.95f, 1.0f), 0.55f, 0, 2.5f);   // (bubbles; faster short of breath)
            if (you) swimDeepest = std::max(swimDeepest, f.waterTop - SWIM_REST - f.pos.y); }
        else f.breath = std::min(1.0f, f.breath + dt / 3.5f);
    }
    if (f.swim) { const float vy2 = f.vel.y, hs = sqrtf(f.vel.x * f.vel.x + f.vel.z * f.vel.z); f.swimPitch += ((f.under ? clampf(atan2f(-vy2, std::max(hs, 0.4f)), -1.2f, 1.2f) : 0.0f) - f.swimPitch) * (1 - expf(-6 * dt));   // (the body tilts down a dive, up a climb)
        const float ph0 = f.strokePh; f.strokePh += hs * dt / (f.sprinting ? 1.6f : 1.3f);   // (a stroke every 1.3 m, the crawl's every 1.6)
        if (!f.under && hs > 0.6f && floorf(f.strokePh) != floorf(ph0)) { swimStrokes += &f == &me; float d = flatDist(f.pos, me.pos);
            if (d < 40) { hear(ws::STEP_WATER, f.pos, f.sprinting ? 1.0f : 0.7f, 0.9f);
                for (int sd = -1; sd <= 1; sd += 2) for (int i = 0; i < 4; i++) spawn(V3(f.pos.x, f.waterTop + 0.02f, f.pos.z) + yawDir(f.yaw) * 0.5f + yawRight(f.yaw) * (0.35f * sd), V3(grng.r(-0.6f, 0.6f), grng.r(1.2f, 2.6f), grng.r(-0.6f, 0.6f)) + f.vel * 0.3f, 0.5f, 0.07f, 0.25f, V3(0.82f, 0.9f, 0.97f), 0.6f, 0, -7); } } }
    else f.swimPitch *= expf(-8 * dt);
    if (f.air) { f.airT += dt; f.coyote = std::max(0.0f, f.coyote - dt); if (&f == &me && fmv.jumps) { fmv.peak = std::max(fmv.peak, f.pos.y - fmv.jumpFrom); fmv.airT = f.airT; } }
    else { f.airT = 0; f.coyote = 0.1f; }
    if (&f == &me && !sliding && f.slideT <= 0 && fmv.slides && fmv.slideDist == 0) fmv.slideDist = hypotf(f.pos.x - fmv.slideFrom[0], f.pos.z - fmv.slideFrom[1]);
    if (&f == &me) fmv.minHead = std::min(fmv.minHead, headY(f));
    // animation state
    f.crouchK += ((f.crouch && !f.air ? 1.0f : 0.0f) - f.crouchK) * (1 - expf(-16 * dt)); f.slideK += ((f.slideT > 0 ? 1.0f : 0.0f) - f.slideK) * (1 - expf(-14 * dt));
    f.run += (sp - f.run) * (1 - expf(-12 * dt)); f.stride += strideAdv(f.air || f.slideT > 0 ? 0.0f : sp, dt);
    f.moveAng = sp > 0.5f ? wrapPi(atan2f(f.vel.x, f.vel.z) - f.yaw) : f.moveAng * expf(-8 * dt);
    f.aim += ((aiming ? 1.0f : 0.0f) - f.aim) * (1 - expf(-(you ? 24.0f : 14.0f) * dt));   // (yours comes up quicker: no wait before the first shot)
    // 3.6.10.64 the feel's state: the drawn body catching up a step; the lean into the turn (by how fast it turns, and how fast
    // it's going); the forward push or brake (leaning into a start, back from a stop); the plant; standing still
    f.stepOff = clampf(f.stepOff * expf(-11 * dt), -0.6f, 0.4f);
    { float yr = wrapPi(f.yaw - yaw0) / std::max(dt, 1e-4f), bt = f.air || sliding || rolling || mantling || aiming || f.mini ? 0.0f : clampf(-yr * sp * 0.012f, -0.2f, 0.2f);
      f.bank += (bt - f.bank) * (1 - expf(-9 * dt)); }
    { V3 a = (V3(f.vel.x, 0, f.vel.z) - hv0) * (1 / std::max(dt, 1e-4f)); float af = f.air || rolling || sliding || mantling ? 0.0f : clampf(dot(a, yawDir(f.yaw)), -30, 30); f.accF += (af - f.accF) * (1 - expf(-9 * dt)); }
    f.plantT = std::max(0.0f, f.plantT - dt); f.idleT = sp < 0.3f && !aiming && !f.air ? f.idleT + dt : 0;
    if (&f == &me && !f.bot) {
        if (ml > 0.05f && sp0 < 0.05f && ffeel.startT < 0) ffeel.startT = T - dt; if (ffeel.startT >= 0 && ffeel.t90 < 0 && sp >= 0.9f * top) ffeel.t90 = T - ffeel.startT;
        if (ml < 0.05f && sp > 3 && ffeel.relT < 0 && ffeel.t90 >= 0) ffeel.relT = T; if (ffeel.relT >= 0 && ffeel.tStop < 0 && sp < 0.3f) ffeel.tStop = T - ffeel.relT;
        ffeel.bank = std::max(ffeel.bank, fabsf(f.bank)); ffeel.stepOff = std::max(ffeel.stepOff, fabsf(f.stepOff));
    }
    if (simMode && &f == &me) plantForTests(f);   // (tests: with nothing drawn, the feet are still set, so they can be counted)
    float ph = fmodf(f.stride, (float)M_PI);   // a footfall each half cycle
    if (ph < f.stepPh && sp > 1.0f && !rolling && !f.air && f.slideT <= 0) footstep(f, wading, (int)(f.stride / (float)M_PI));
    f.stepPh = ph;
    // the trigger: only once the gun is up and pointing the right way
    // 2.7: not while a magazine goes in or the gun is still coming up; a shot stops a shotgun's reload once a shell is in; empty, it reloads itself
    bool ready = f.cd <= 0 && f.aim > (you ? 0.45f : 0.7f) && fabsf(wrapPi(aimYaw - f.yaw)) < (you ? 0.5f : 0.3f);
    if (trigger && ready && f.reloadT > 0 && MAG[f.gun].shells && f.mag[f.gun] > 0) { f.reloadT = 0; sfx(f.pos, 420, 0.05f, 0.3f, 1, -150); }
    if (trigger && ready && f.reloadT <= 0 && f.swapT <= 0 && (!usesMag(f) || f.mag[f.gun] > 0)) { fireGun(f, aimYaw); if (you) tapBuf = 0; }
    if (usesMag(f) && f.mag[f.gun] <= 0 && f.reloadT <= 0 && f.swapT <= 0) startReload(f);
    // 5.2.1 (the user: "the player model has no punch mechanic") a quick punch (Q, PUNCH on a touch screen; a bot that is
    // right on someone) with a gun in hand: the gun lowered, a jab or a cross thrown the way you face, the gun back up
    // after it. With the fists in hand it is just a punch
    f.meleeT = std::max(0.0f, f.meleeT - dt);
    const bool meleeHit2 = in.melee && !f.prevMelee; f.prevMelee = in.melee;
    if (meleeHit2 && f.alive && !rolling && !mantling && !f.riding && !f.swim && f.meleeT <= 0 && f.cd <= (f.gun == G_FISTS ? 0.0f : 0.25f) && f.ladder < 0 && !f.qLadder) {
        const int was = f.gun; f.yaw = aimYaw; f.gun = G_FISTS; fireGun(f, aimYaw); f.gun = was;
        if (was != G_FISTS) { f.meleeT = 0.45f; f.cd = std::max(f.cd, 0.5f); f.reloadT = 0; }
        f.sinceShot = 0; f.aim = 1; meleeThrown++;
    }
}

// 2.8 online: how a fighter stands, in a byte (net::MoveBits), and somebody else's fighter shown from it (their y comes with them)
static uint8_t footMoveBits(const Fighter& f) { return (uint8_t)((f.crouch ? net::MV_CROUCH : 0) | (f.slideT > 0 ? net::MV_SLIDE : 0) | (f.mantleT >= 0 ? net::MV_MANTLE : 0)); }
static void footRemoteMove(Fighter& f, uint8_t mv, float dt) {
    float g = footGround(f.pos, f.pos.y + 0.6f); f.air = !(mv & net::MV_MANTLE) && f.pos.y > g + 0.12f; f.crouch = mv & net::MV_CROUCH; f.slideT = (mv & net::MV_SLIDE) ? 0.1f : 0.0f;
    f.crouchK += ((f.crouch && !f.air ? 1.0f : 0.0f) - f.crouchK) * (1 - expf(-16 * dt)); f.slideK += ((f.slideT > 0 ? 1.0f : 0.0f) - f.slideK) * (1 - expf(-14 * dt));
    f.mantleT = (mv & net::MV_MANTLE) ? 0.5f : -1.0f; f.airT = f.air ? f.airT + dt : 0;
    { float top = 0; f.swim = !f.riding && !(mv & net::MV_MANTLE) && waterTop(f.pos, top) && top - g > SWIM_DEEP && f.pos.y + 1.15f < top; if (f.swim) { f.air = false; f.waterTop = top; f.under = f.pos.y < top - SWIM_REST - 0.3f; } else f.under = false; }   // (5.4.0 somebody else's swimmer: in the water by where they are)
}

// your input, on foot: running is relative to the camera. `turn` is how hard the stick or keys pull sideways (the camera swings that way)
static FootIn readFootInput(float& turn, float dt) {
    FootIn in; float fwd = 0, str = 0; const Uint8* k = con::keys();
    auto key = [&](int sc) { if (!sc) return false; for (int h : heldKeys) if (h == sc) return true; return k[sc] != 0; };
    auto dn = [&](int b) { return key(binds[b][0]) || key(binds[b][1]) || touchHolds(b); };
    if (dn(B_GAS)) fwd += 1; if (dn(B_BRAKE)) fwd -= 1; if (dn(B_RIGHT)) str += 1; if (dn(B_LEFT)) str -= 1;
    // 2.8: the handbrake key (Space) jumps; C or Ctrl crouches (sprinting: slides); V or Left Alt rolls. On a touch screen DUCK and the
    // right stick's click toggle the crouch (a thumb cannot hold it); starting to sprint or jumping stands you back up
    static bool duckTog = false, prevDuck = false, prevSprint = false;
    in.sprint = dn(B_NITRO); in.jump = dn(B_HB); in.roll = key(SDL_SCANCODE_V) || key(SDL_SCANCODE_LALT) || touchHolds(H_ROLL); in.fire = dn(B_FIRE) || footMouseFire; in.ads = footMouseAds || cliAds;
    in.crouch = dn(B_CAM) || key(SDL_SCANCODE_LCTRL) || key(SDL_SCANCODE_RCTRL);
    in.melee = key(SDL_SCANCODE_Q) || touchHolds(H_MELEE);   // (5.2.1 a quick punch)
    { bool d = touchHolds(H_DUCK); if (d && !prevDuck) duckTog = !duckTog; prevDuck = d; }
    if (tstick.on) { fwd = clampf((tstick.oy - tstick.y) / 70, -1, 1); str = clampf((tstick.x - tstick.ox) / 70, -1, 1); }
    if (!me.on || !me.alive) touchAds = false; in.ads = in.ads || touchAds;   // (2.9.9.29 the AIM button, a toggle)
    footTouchAim = taim.on && !in.ads; if (taim.on && !touchAds) in.fire = true;   // 2.9.1 a finger on the screen: the trigger, and where the shot goes (2.9.9.29 not while aiming: then it looks round, and FIRE fires)
    if (pad) {
        auto ax = [&](plat::PadAxis a) { float v = plat::padAxisRaw(pad, a) / 32767.f; return fabsf(v) > 0.16f ? v : 0.0f; };
        float lx = ax(plat::AX_LX), ly = ax(plat::AX_LY); if (lx != 0 || ly != 0) { str = lx; fwd = -ly; }
        float as = optAimSens / 100.0f; footYaw -= ax(plat::AX_RX) * 2.8f * as * dt; footPitch = clampf(footPitch + ax(plat::AX_RY) * 1.6f * as * dt, FOOT_PITCH_UP, 0.9f);   // (2.9.5 AIM STICK; 2.9.9.28 up to near straight up)
        if (plat::padAxisRaw(pad, plat::AX_TRIG_R) > 9000) in.fire = true;   // (2.7.1: RB next gun, Y the last one, X reloads)
        if (plat::padAxisRaw(pad, plat::AX_TRIG_L) > 9000 || plat::padButton(pad, plat::BT_LB)) in.ads = true;   // (the left trigger, or LB held: down the sights)
        if (plat::padButton(pad, plat::BT_LSTICK)) in.sprint = true;   // (2.7/2.8 on foot: A jumps, B crouches (slide out of a sprint), the right stick rolls; X reloads, the bumpers and Y change guns)
        if (plat::padButton(pad, plat::BT_A)) in.jump = true; if (plat::padButton(pad, plat::BT_B)) in.crouch = true; if (plat::padButton(pad, plat::BT_RSTICK)) in.roll = true;
    }
    if (jet::isRiding()) {   // 3.6.10.33 on the jetski the triggers are its throttle and brake: RB fires, LB held is down the sights (both hands)
        in.fire = dn(B_FIRE) || footMouseFire || (pad && plat::padButton(pad, plat::BT_RB)); in.ads = footMouseAds || cliAds || touchAds || (pad && plat::padButton(pad, plat::BT_LB));
        in.jump = in.crouch = in.roll = in.sprint = false; if (!jet::gunOut()) in.fire = in.ads = false;
    }
    if ((in.sprint && !prevSprint) || in.jump || !me.alive) duckTog = false; prevSprint = in.sprint; if (duckTog) in.crouch = true;
    // 2.8 sideways is a pure strafe whenever something else turns the view (the mouse, a pad's right stick), so you can circle
    // someone: strafe one way, look the other. Only keys or a touch stick alone still swing the view round as you sidestep
    bool ownLook = footLookMouse || pad != nullptr;
    turn = in.ads || ownLook ? 0.0f : str; footAdsNow = in.ads; footStrafeOnly = ownLook;
    V3 m = yawDir(footYaw) * fwd + yawRight(footYaw) * str; float L = len(m); if (L > 1) m = m * (1 / L);
    in.mx = m.x; in.mz = m.z; return in;
}

// ------------------------------------------------------------------ the driver's body
// Six parts, each a smooth loft with its origin at the joint it turns about: torso (pelvis), helmet (neck), upper arm
// (shoulder), forearm and glove (elbow), thigh (hip), shin and boot (knee). The race suit takes the car's paint.
static bool fGearOn = true;   // (the belt's pouches; --nogear: without, to compare)
static Mesh gunMag[NGUNS], fGear; static bool gunMagApart[NGUNS] = {};   // 3.6.10.24 each gun's magazine (a shotgun's shell), apart from the gun where the model has it as its own piece; the pouches on the belt
static Mesh fTorso, fHead, fUpperArm, fForeArm, fThigh, fShin, gunMesh[NGUNS];   // (2.8: built by bodyMB below)
struct LoftSec { float y, rx, rz, oz; };                                    // one cross-section: height, half-width, half-depth, how far forward its centre is
static void loft(MB& m, const std::vector<LoftSec>& s, int seg, const std::function<void(int, float, V3&, float&)>& paint) {   // paint(section, angle round the body: 0 = +x, pi/2 = front)
    int R = (int)s.size(); std::vector<V3> P(R * seg);
    for (int i = 0; i < R; i++) for (int j = 0; j < seg; j++) { float a = 2 * (float)M_PI * j / seg; P[i * seg + j] = V3(s[i].rx * sgnpow(cosf(a), 0.8f), s[i].y, s[i].oz + s[i].rz * sgnpow(sinf(a), 0.8f)); }
    emitGrid(m, P, R, seg, true, [&](int i, int j, V3& col, float& mat) { paint(i, 2 * (float)M_PI * (j + 0.5f) / seg, col, mat); });
}
// 2.8 the body, reworked: broader through the chest and shoulders, a raised collar, a white panel on the back for his race
// number, a tinted visor standing proud of the helmet, gloves with cuffs, knee pads, heavier boots. Still the red suit with a
// white stripe down each side and the round helmet. Part k of FB_PARTS (FB_DIGIT + d: a digit of the number, drawn on the panel)
enum { FB_TORSO, FB_HEAD, FB_UPPER, FB_FORE, FB_THIGH, FB_SHIN, FB_PARTS, FB_DIGIT = FB_PARTS };
static Mesh fDigit[10];
static void bodyMB(int part, MB& m) {
    const V3 white(0.92f, 0.92f, 0.92f), dark(0.035f, 0.035f, 0.04f), visor(0.05f, 0.07f, 0.09f), pad(0.09f, 0.09f, 0.10f); const int SEG = 16;
    auto suit = [&](V3& c, float& mat) { c = V3(1, 1, 1); mat = 1; };
    if (part == FB_TORSO) {
        loft(m, { { -0.12f, 0.02f, 0.02f, 0 }, { -0.10f, 0.135f, 0.100f, 0 }, { 0.0f, 0.178f, 0.122f, 0 }, { 0.09f, 0.160f, 0.110f, 0 }, { 0.15f, 0.158f, 0.108f, 0 }, { 0.26f, 0.190f, 0.124f, 0.005f }, { 0.36f, 0.222f, 0.136f, 0.012f },
            { 0.45f, 0.236f, 0.128f, 0.004f }, { 0.51f, 0.180f, 0.104f, 0 }, { 0.555f, 0.080f, 0.075f, 0 }, { 0.605f, 0.066f, 0.064f, 0.004f }, { 0.615f, 0.050f, 0.050f, 0.004f } }, SEG, [&](int i, float a, V3& c, float& mat) {
                suit(c, mat); if (i == 3) { c = dark; mat = 5; }                                           // belt
                else if (fabsf(cosf(a)) > 0.9f && i < 8) { c = white; mat = 0; }                           // a stripe down each side
                else if (i >= 9) { c = i == 10 ? white : dark; mat = i == 10 ? 0 : 5; } });                 // the collar, white-edged
        m.abox(V3(0, 0.335f, -0.134f), V3(0.105f, 0.082f, 0.008f), white, 0);                              // the number's panel on the back
        m.abox(V3(0, 0.04f, 0.118f), V3(0.035f, 0.025f, 0.012f), V3(0.6f, 0.6f, 0.62f), 0);              // the belt buckle
    } else if (part == FB_HEAD) {
        loft(m, { { 0.0f, 0.05f, 0.05f, 0 }, { 0.02f, 0.090f, 0.100f, 0.005f }, { 0.07f, 0.122f, 0.136f, 0.01f }, { 0.13f, 0.132f, 0.146f, 0.01f }, { 0.19f, 0.128f, 0.140f, 0.005f }, { 0.24f, 0.100f, 0.110f, 0 }, { 0.272f, 0.050f, 0.055f, 0 }, { 0.28f, 0.004f, 0.004f, 0 } }, SEG,
            [&](int i, float a, V3& c, float& mat) { suit(c, mat); if (i <= 1) { c = dark; mat = 5; } else if (fabsf(cosf(a)) < 0.25f && i >= 4) { c = white; mat = 0; } });
        // the visor: a tinted band standing a little off the front of the helmet, with a dark rim
        const int N = 12; for (int j = 0; j < N; j++) {
            float a0 = 0.30f + 2.54f * j / N, a1 = 0.30f + 2.54f * (j + 1) / N; auto at = [&](float a, float y, float g) { return V3(cosf(a) * (0.132f + g), y, 0.01f + sinf(a) * (0.146f + g)); };
            m.quad(at(a0, 0.072f, 0.008f), at(a1, 0.072f, 0.008f), at(a1, 0.158f, 0.010f), at(a0, 0.158f, 0.010f), visor, 2);
            m.quad(at(a0, 0.158f, 0.010f), at(a1, 0.158f, 0.010f), at(a1, 0.172f, 0.0f), at(a0, 0.172f, 0.0f), dark, 5);   // the brow
            m.quad(at(a0, 0.060f, 0.0f), at(a1, 0.060f, 0.0f), at(a1, 0.072f, 0.008f), at(a0, 0.072f, 0.008f), dark, 5);
        }
    } else if (part == FB_UPPER) {
        loft(m, { { 0.04f, 0.02f, 0.02f, 0 }, { 0.025f, 0.068f, 0.066f, 0 }, { -0.04f, 0.070f, 0.068f, 0 }, { -0.16f, 0.058f, 0.060f, 0 }, { -0.28f, 0.049f, 0.049f, 0 }, { -0.31f, 0.02f, 0.02f, 0 } }, 10,
            [&](int i, float a, V3& c, float& mat) { suit(c, mat); if (i == 1 && sinf(a) < 0.5f) { c = white; mat = 0; } });   // a white band at the shoulder
    } else if (part == FB_FORE) {
        loft(m, { { 0.03f, 0.02f, 0.02f, 0 }, { 0.0f, 0.050f, 0.050f, 0 }, { -0.12f, 0.046f, 0.046f, 0 }, { -0.20f, 0.040f, 0.040f, 0 }, { -0.215f, 0.056f, 0.054f, 0 }, { -0.25f, 0.054f, 0.050f, 0 },
            { -0.265f, 0.044f, 0.040f, 0.004f }, { -0.32f, 0.050f, 0.036f, 0.008f }, { -0.365f, 0.040f, 0.030f, 0.012f }, { -0.38f, 0.006f, 0.006f, 0.012f } }, 10,
            [&](int i, float, V3& c, float& mat) { suit(c, mat); if (i >= 4) { c = dark; mat = 5; } });   // the glove and its cuff
    } else if (part == FB_THIGH) {
        loft(m, { { 0.05f, 0.03f, 0.03f, 0 }, { 0.0f, 0.090f, 0.096f, 0 }, { -0.14f, 0.086f, 0.090f, 0 }, { -0.30f, 0.070f, 0.074f, 0 }, { -0.43f, 0.058f, 0.060f, 0 }, { -0.46f, 0.03f, 0.03f, 0 } }, 12,
            [&](int i, float a, V3& c, float& mat) { suit(c, mat); if (fabsf(cosf(a)) > 0.9f && i > 0) { c = white; mat = 0; } });
    } else if (part == FB_SHIN) {
        loft(m, { { 0.03f, 0.03f, 0.03f, 0 }, { 0.0f, 0.060f, 0.062f, 0 }, { -0.14f, 0.056f, 0.064f, -0.008f }, { -0.28f, 0.046f, 0.050f, 0 }, { -0.30f, 0.056f, 0.060f, 0 },
            { -0.39f, 0.056f, 0.064f, 0.005f }, { -0.44f, 0.058f, 0.118f, 0.055f }, { -0.49f, 0.060f, 0.130f, 0.06f }, { -0.50f, 0.012f, 0.03f, 0.06f } }, 12,
            [&](int i, float, V3& c, float& mat) { suit(c, mat); if (i >= 4) { c = dark; mat = 5; } });   // the boot
        m.abox(V3(0, -0.487f, 0.06f), V3(0.064f, 0.014f, 0.135f), V3(0.02f, 0.02f, 0.02f), 5);              // its sole
        m.abox(V3(0, -0.01f, 0.062f), V3(0.052f, 0.06f, 0.016f), pad, 5); m.abox(V3(0, -0.01f, 0.079f), V3(0.03f, 0.035f, 0.004f), white, 0);   // the knee pad
    } else if (part >= FB_DIGIT && part < FB_DIGIT + 10) {   // a digit, seven segments, read from behind (its right is -x), in the plane z = 0
        static const int SEGS[10] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F }; int b = SEGS[part - FB_DIGIT];
        const float w = 0.026f, h = 0.05f, t = 0.008f;   // half width, half height, stroke
        V3 S[7][2] = { { V3(0, h, 0), V3(w, t, 0) }, { V3(-w, h / 2, 0), V3(t, h / 2, 0) }, { V3(-w, -h / 2, 0), V3(t, h / 2, 0) }, { V3(0, -h, 0), V3(w, t, 0) },
                       { V3(w, -h / 2, 0), V3(t, h / 2, 0) }, { V3(w, h / 2, 0), V3(t, h / 2, 0) }, { V3(0, 0, 0), V3(w, t, 0) } };
        for (int k = 0; k < 7; k++) if (b >> k & 1) m.abox(S[k][0], S[k][1] + V3(0, 0, 0.003f), dark, 5);
    }
}
static int fighterNumber(const Fighter& f) { static const int N[7] = { 7, 13, 21, 42, 88, 5, 99 }; return f.id < 7 ? N[(f.id + 7) % 7] : (f.id * 37 + 11) % 100; }   // the race number on his back
#include "../data/model_guns.h"   // 2.9.9.25 the guns from the CC0 pack
#include "../data/model_guns_tex.h"   // 3.4 the AK, the sniper and the grenade with their real textures; 3.6.7 all six (tools/blender/fcf_textured.py)
// 3.4 HIGH detail: a gun's own textures. They are kept as DXT in the header (what the 360 reads natively, for later);
// here each is unpacked to plain RGBA once and sent with mipmaps, so no card needs to know DXT. Three maps a gun: base
// colour, normal (x in alpha, y in green) and roughness (green) with metal (blue). In the car program (FS_CAR) a
// vertex of material 6 is shaded from them; they sit on texture units 11, 12 and 13.
namespace gtex {
struct Set { gfx::Tex base = 0, nrm = 0, mr = 0; bool on = false; };
static Set gun[NGUNS], nade; static gfx::Tex flatN = 0, flatMR = 0; static int made = 0;   // (made: tests)
static void colourBlock(const uint8_t* s, uint8_t out[16][4], bool dxt1) {
    unsigned c0 = s[0] | (s[1] << 8), c1 = s[2] | (s[3] << 8); int pal[4][4];
    auto ex = [](unsigned c, int* o) { int r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31; o[0] = (r << 3) | (r >> 2); o[1] = (g << 2) | (g >> 4); o[2] = (b << 3) | (b >> 2); o[3] = 255; };
    ex(c0, pal[0]); ex(c1, pal[1]);
    for (int k = 0; k < 3; k++) {
        if (c0 > c1 || !dxt1) { pal[2][k] = (2 * pal[0][k] + pal[1][k] + 1) / 3; pal[3][k] = (pal[0][k] + 2 * pal[1][k] + 1) / 3; }
        else { pal[2][k] = (pal[0][k] + pal[1][k]) / 2; pal[3][k] = 0; }
    }
    pal[2][3] = 255; pal[3][3] = (c0 > c1 || !dxt1) ? 255 : 0;
    uint32_t bits = s[4] | (s[5] << 8) | (s[6] << 16) | ((uint32_t)s[7] << 24);
    for (int i = 0; i < 16; i++) { const int* p = pal[(bits >> (2 * i)) & 3]; for (int k = 0; k < 4; k++) out[i][k] = (uint8_t)p[k]; }
}
static void alphaBlock(const uint8_t* s, uint8_t out[16][4]) {
    int a[8]; a[0] = s[0]; a[1] = s[1];
    if (a[0] > a[1]) for (int k = 1; k < 7; k++) a[1 + k] = ((7 - k) * a[0] + k * a[1] + 3) / 7;
    else { for (int k = 1; k < 5; k++) a[1 + k] = ((5 - k) * a[0] + k * a[1] + 2) / 5; a[6] = 0; a[7] = 255; }
    uint64_t bits = 0; for (int i = 0; i < 6; i++) bits |= (uint64_t)s[2 + i] << (8 * i);
    for (int i = 0; i < 16; i++) out[i][3] = (uint8_t)a[(bits >> (3 * i)) & 7];
}
static gfx::Tex make(const texmodel::Tex& t) {   // the top mip to RGBA, then the card makes the smaller ones
    if (!t.w || g_noGL) return 0;
    std::vector<uint8_t> all((size_t)t.bytes); if (texmodel::unpack(t, all.data()) != t.bytes) return 0;
    int w = t.w, h = t.h, bw = (w + 3) / 4, bh = (h + 3) / 4, bs = t.fmt == texmodel::DXT5 ? 16 : 8; std::vector<uint8_t> px((size_t)w * h * 4); const uint8_t* s = all.data();
    for (int by = 0; by < bh; by++) for (int bx = 0; bx < bw; bx++, s += bs) {
        uint8_t q[16][4];
        if (t.fmt == texmodel::DXT5) { colourBlock(s + 8, q, false); alphaBlock(s, q); } else colourBlock(s, q, true);
        for (int i = 0; i < 16; i++) { int x = bx * 4 + (i & 3), y = by * 4 + (i >> 2); if (x < w && y < h) memcpy(&px[((size_t)y * w + x) * 4], q[i], 4); }
    }
    gfx::Tex id = 0; gfx::Sampler sm; sm.mips = true; gfx::tex2D(id, gfx::RGBA8, w, h, px.data(), sm); made++; return id;
}
static void flats() {   // for a model without a map: a normal straight out, rough and not metal
    if (flatN || g_noGL) return; const uint8_t n[4] = { 0, 128, 0, 128 }, m[4] = { 0, 200, 0, 255 };
    gfx::tex2D(flatN, gfx::RGBA8, 1, 1, n, gfx::Sampler()); gfx::tex2D(flatMR, gfx::RGBA8, 1, 1, m, gfx::Sampler());
}
static void load(Set& s, const texmodel::Model& m) { flats(); if (!s.base) { s.base = make(m.base); s.nrm = make(m.normal); s.mr = make(m.mr); } s.on = s.base != 0; }
static void bind(const Set& s) { if (g_noGL || !s.on) return; gfx::bind(11, s.base); gfx::bind(12, s.nrm ? s.nrm : flatN); gfx::bind(13, s.mr ? s.mr : flatMR); }
}  // namespace gtex
// a textured model's mesh: its UVs, and material 6 (FS_CAR shades it from the gun's textures)
static void gunTexMB(const texmodel::Model& g, MB& m) {
    for (int i = 0; i < g.nv; i++) { V3 n = norm(V3(g.n[i * 3], g.n[i * 3 + 1], g.n[i * 3 + 2])); m.add(V3(g.p[i * 3], g.p[i * 3 + 1], g.p[i * 3 + 2]) * (1 / 4000.0f), n, V3(g.c[i * 3], g.c[i * 3 + 1], g.c[i * 3 + 2]) * (1 / 255.0f), g.uv[i * 2] / 65535.0f, g.uv[i * 2 + 1] / 65535.0f, 6); }
    unsigned base = (unsigned)m.v.size() - g.nv; for (int i = 0; i < g.ni; i++) m.idx.push_back(base + (uint32_t)g.idx[i]);
}
// 2.9.9.27 where each gun's sight line runs (its height above the grip, in the gun's frame): the top of its front sight;
// the AK's, its scope's axis. Down the sights, your eye is on this line
static float gunSightY[NGUNS] = { 0.05f, 0.05f, 0.05f, 0.05f, 0.05f, 0.2f, 0.12f };
static bool gunScoped(int g) { return g == G_RIFLE || g == G_SNIPER; }   // (the AK wears a scope; 2.9.9.29 the sniper has its own)
static float scopeFovOf(int g) { return g == G_SNIPER ? 12.0f : 24.0f; }  // (degrees through it, of the usual 60: 2.9.9.30 the AK 2.5 times, the sniper 5)
// 2.9.9.29 a model's own scope (the sniper's): its axis, a little under the scope's top over the stretch z0..z1
static void noteScope(int g, const MB& m, float z0, float z1, float r) { float top = -9; for (const Vtx& v : m.v) if (v.pz > z0 && v.pz < z1) top = std::max(top, v.py); if (top > -9) gunSightY[g] = top - r; }
static float gunTopY[NGUNS], gunEndZ[NGUNS], gunMidZ[NGUNS];   // (5.7.0 where an attachment goes: the top of the receiver, its middle, the muzzle)
static V3 gunBore[NGUNS];   // 7.0 (the user: "the supressor isnt attached properly on some guns") the middle of the barrel's end: it went by the sight's height, so it floated over a gun with a scope or a tall post, and the models' barrels are not quite in their middle
static void noteBore(int g, const MB& m) {
    float zmax = -9; for (const Vtx& v : m.v) zmax = std::max(zmax, v.pz);
    for (float w : { 0.002f, 0.010f, 0.020f }) { V3 lo(9, 9, 9), hi(-9, -9, -9); for (const Vtx& v : m.v) if (v.pz > zmax - w) { lo.x = std::min(lo.x, v.px); hi.x = std::max(hi.x, v.px); lo.y = std::min(lo.y, v.py); hi.y = std::max(hi.y, v.py); }
        gunBore[g] = V3((lo.x + hi.x) * 0.5f, (lo.y + hi.y) * 0.5f, zmax); if (hi.y - lo.y > 0.011f && hi.x - lo.x > 0.011f) break; }   // (the end's own ring; the AK's brake is cut at a slant, so a little further back)
}
static void noteSight(int g, const MB& m) {
    noteBore(g, m);
    float zmax = -9, zmin = 9; for (const Vtx& v : m.v) { zmax = std::max(zmax, v.pz); zmin = std::min(zmin, v.pz); }
    float win = 0.1f * (zmax - zmin) + 0.02f, y = -9; for (const Vtx& v : m.v) if (v.pz > zmax - win) y = std::max(y, v.py);
    if (y > -9) gunSightY[g] = y;
    float top = -9, mid = zmin + 0.45f * (zmax - zmin); for (const Vtx& v : m.v) if (fabsf(v.pz - mid) < 0.25f * (zmax - zmin)) top = std::max(top, v.py);
    gunTopY[g] = top > -9 ? top : 0.06f; gunEndZ[g] = zmax; gunMidZ[g] = mid;
}
#include "kit.h"   // 5.7.0 attachments, the airstrike (after the guns are measured)
// the AK's scope: a matte tube along the top of the receiver, its bells at either end, on two mounts
static void addScope(MB& m) {
    float top = -9; for (const Vtx& v : m.v) if (v.pz > -0.02f && v.pz < 0.22f) top = std::max(top, v.py);
    const float ay = top + 0.048f, z0 = -0.03f; const V3 matte(0.05f, 0.05f, 0.055f), glass(0.10f, 0.22f, 0.32f);
    MB t; loft(t, { { 0.0f, 0.004f, 0.004f, 0 }, { 0.002f, 0.021f, 0.021f, 0 }, { 0.05f, 0.022f, 0.022f, 0 }, { 0.075f, 0.016f, 0.016f, 0 }, { 0.20f, 0.016f, 0.016f, 0 },
                   { 0.235f, 0.026f, 0.026f, 0 }, { 0.285f, 0.026f, 0.026f, 0 }, { 0.287f, 0.004f, 0.004f, 0 } }, 14,
        [&](int i, float, V3& c, float& mat) { c = i == 0 || i == 6 ? glass : matte; mat = i == 0 || i == 6 ? 2.0f : 5.0f; });
    for (auto& v : t.v) { float y = v.py, z = v.pz, ny = v.ny, nz = v.nz; v.py = z + ay; v.pz = y + z0; v.ny = nz; v.nz = ny; }   // (the loft runs up y: along z, on the axis)
    for (size_t i = 0; i + 2 < t.idx.size(); i += 3) std::swap(t.idx[i + 1], t.idx[i + 2]);
    unsigned base = (unsigned)m.v.size(); for (auto& v : t.v) m.v.push_back(v); for (uint32_t k : t.idx) m.idx.push_back(base + k);
    for (float mz : { 0.03f, 0.16f }) m.abox(V3(0, (top + ay - 0.012f) * 0.5f, mz), V3(0.009f, (ay - 0.012f - top) * 0.5f + 0.004f, 0.012f), matte, 5);
    gunSightY[G_RIFLE] = ay;
}
static void gunModelMB(const gun_models::GunModel& g, MB& m) {
    for (int i = 0; i < g.nv; i++) { V3 n = norm(V3(g.n[i * 3], g.n[i * 3 + 1], g.n[i * 3 + 2])); m.add(V3(g.p[i * 3], g.p[i * 3 + 1], g.p[i * 3 + 2]) * (1 / 4000.0f), n, V3(g.c[i * 3], g.c[i * 3 + 1], g.c[i * 3 + 2]) * (1 / 255.0f), 0, 0, 0); }
    for (int i = 0; i < g.ni; i++) m.idx.push_back((uint32_t)g.idx[i]);
}
// 3.6.10.24 the magazine out of a gun's model: the models are made of separate pieces, and the magazine is the piece whose
// box is (y0..y1, z0..z1) in the gun's frame. Its triangles leave m and become gunMag[g], drawn in the gun, in the hand or
// falling. No such piece (a model changed): the gun stays whole and the reload shows the hand alone
// 7.0 the sniper rifle's model lies 10.7 degrees nose up in its own frame: it was held pointing over everybody's heads. Level, about the grip
static V3 snipLevel(V3 v) { const float c = 0.98251f, s = 0.18622f; return V3(v.x, v.y * c - v.z * s, v.z * c + v.y * s); }
static void snipLevel(MB& m) { for (Vtx& v : m.v) { const V3 p = snipLevel(V3(v.px, v.py, v.pz)), n = snipLevel(V3(v.nx, v.ny, v.nz)); v.px = p.x; v.py = p.y; v.pz = p.z; v.nx = n.x; v.ny = n.y; v.nz = n.z; } }
static void splitMag(int g, MB& m, float y0, float y1, float z0, float z1) {
    size_t nv = m.v.size(); std::vector<int> par(nv); for (size_t i = 0; i < nv; i++) par[i] = (int)i;
    auto root = [&](int a) { while (par[a] != a) { par[a] = par[par[a]]; a = par[a]; } return a; };
    std::unordered_map<long long, int> at;
    for (size_t i = 0; i < nv; i++) { const Vtx& v = m.v[i]; long long k = ((long long)lroundf(v.px * 4000) + 20000) * 100000LL * 100000LL + ((long long)lroundf(v.py * 4000) + 20000) * 100000LL + ((long long)lroundf(v.pz * 4000) + 20000);
        auto it = at.find(k); if (it == at.end()) at[k] = (int)i; else par[root((int)i)] = root(it->second); }
    for (size_t t = 0; t + 2 < m.idx.size(); t += 3) { par[root((int)m.idx[t])] = root((int)m.idx[t + 1]); par[root((int)m.idx[t + 1])] = root((int)m.idx[t + 2]); }
    struct Bx { float y0 = 1e9f, y1 = -1e9f, z0 = 1e9f, z1 = -1e9f; }; std::unordered_map<int, Bx> bx;
    for (unsigned i : m.idx) { Bx& b = bx[root((int)i)]; const Vtx& v = m.v[i]; b.y0 = std::min(b.y0, v.py); b.y1 = std::max(b.y1, v.py); b.z0 = std::min(b.z0, v.pz); b.z1 = std::max(b.z1, v.pz); }
    int pick = -1; const float e = 0.008f; for (auto& kv : bx) { const Bx& b = kv.second; if (fabsf(b.y0 - y0) < e && fabsf(b.y1 - y1) < e && fabsf(b.z0 - z0) < e && fabsf(b.z1 - z1) < e) pick = kv.first; }
    gunMagApart[g] = pick >= 0; if (pick < 0) return;
    MB mg; mg.v = m.v; std::vector<unsigned> keep;
    for (size_t t = 0; t + 2 < m.idx.size(); t += 3) { std::vector<unsigned>& to = root((int)m.idx[t]) == pick ? mg.idx : keep; to.push_back(m.idx[t]); to.push_back(m.idx[t + 1]); to.push_back(m.idx[t + 2]); }
    m.idx.swap(keep); if (g == G_SNIPER) snipLevel(mg); gunMag[g].upload(mg);
}
static void buildFighter() {
    const V3 dark(0.035f, 0.035f, 0.04f);
    Mesh* parts[FB_PARTS] = { &fTorso, &fHead, &fUpperArm, &fForeArm, &fThigh, &fShin };
    for (int k = 0; k < FB_PARTS; k++) { MB m; bodyMB(k, m); parts[k]->upload(m); }
    for (int d = 0; d < 10; d++) { MB m; bodyMB(FB_DIGIT + d, m); fDigit[d].upload(m); }
    // guns: grip at the origin, barrel along +z, top towards +y
    const V3 steel(0.07f, 0.07f, 0.08f), wood(0.30f, 0.16f, 0.07f), olive(0.16f, 0.22f, 0.10f), brass(0.75f, 0.55f, 0.15f);
    { MB m; m.abox(V3(0, 0.035f, 0.07f), V3(0.016f, 0.022f, 0.09f), steel, 0); m.abox(V3(0, -0.035f, 0.0f), V3(0.014f, 0.05f, 0.022f), dark, 5); gunMesh[G_PISTOL].upload(m); }
    { MB m; m.abox(V3(0, 0.04f, 0.40f), V3(0.011f, 0.011f, 0.36f), steel, 0); m.abox(V3(0, 0.035f, 0.10f), V3(0.02f, 0.03f, 0.16f), steel, 0); m.abox(V3(0, 0.015f, 0.34f), V3(0.018f, 0.018f, 0.12f), wood, 5);   // rifle: long barrel, wooden furniture, a scope
      m.abox(V3(0, 0.0f, -0.20f), V3(0.016f, 0.04f, 0.13f), wood, 5); m.abox(V3(0, -0.06f, 0.12f), V3(0.012f, 0.045f, 0.03f), dark, 5); m.abox(V3(0, 0.085f, 0.10f), V3(0.012f, 0.012f, 0.09f), dark, 2); gunMesh[G_RIFLE].upload(m); }
    { MB m; m.abox(V3(0, 0.03f, 0.10f), V3(0.022f, 0.032f, 0.17f), steel, 0); m.abox(V3(0, 0.035f, 0.33f), V3(0.011f, 0.011f, 0.07f), steel, 0); m.abox(V3(0, -0.07f, 0.12f), V3(0.013f, 0.07f, 0.022f), dark, 5);
      m.abox(V3(0, 0.03f, -0.14f), V3(0.012f, 0.022f, 0.08f), dark, 5); m.abox(V3(0, -0.035f, 0.0f), V3(0.014f, 0.05f, 0.022f), dark, 5); gunMesh[G_SMG].upload(m); }
    { MB m; m.abox(V3(0, 0.04f, 0.36f), V3(0.014f, 0.014f, 0.32f), steel, 0); m.abox(V3(0, 0.012f, 0.30f), V3(0.022f, 0.02f, 0.09f), wood, 5); m.abox(V3(0, 0.03f, 0.03f), V3(0.02f, 0.035f, 0.10f), steel, 0);
      m.abox(V3(0, 0.01f, -0.17f), V3(0.017f, 0.035f, 0.11f), wood, 5); gunMesh[G_SHOTGUN].upload(m); }
    { MB m; loft(m, { { -0.36f, 0.005f, 0.005f, 0 }, { -0.35f, 0.075f, 0.075f, 0 }, { -0.28f, 0.058f, 0.058f, 0 }, { 0.40f, 0.058f, 0.058f, 0 }, { 0.44f, 0.072f, 0.072f, 0 }, { 0.47f, 0.072f, 0.072f, 0 }, { 0.475f, 0.01f, 0.01f, 0 } }, 12,
        [&](int i, float, V3& c, float& mat) { c = i == 0 || i >= 4 ? steel : olive; mat = 5; });
      for (auto& v : m.v) { float y = v.py, z = v.pz, ny = v.ny, nz = v.nz; v.py = z + 0.09f; v.pz = y + 0.05f; v.ny = nz; v.nz = ny; }   // the loft runs up y: lay it along z, above the grip
      for (size_t i = 0; i + 2 < m.idx.size(); i += 3) std::swap(m.idx[i + 1], m.idx[i + 2]);
      m.abox(V3(0, -0.02f, 0.0f), V3(0.014f, 0.05f, 0.022f), dark, 5); m.abox(V3(0, 0.17f, 0.12f), V3(0.012f, 0.025f, 0.05f), brass, 0); gunMesh[G_LAUNCHER].upload(m); }
    // 2.9.9.25 the pistol, rifle, SMG and shotgun: real models (a Makarov, an AK-47, a Suomi KP, a shotgun) from the CC0 pack,
    // in place of the boxes above (the launcher stays as it is)
    for (auto& s : gtex::gun) s.on = false;
    // 3.6.7 HIGH: the Makarov, the Suomi and the shotgun in their real textures too (the same converter, the same pack)
    auto real = [](int g, const texmodel::Model& t, const gun_models::GunModel& lean, MB& m) { if (detailHigh()) { gunTexMB(t, m); gtex::load(gtex::gun[g], t); } else gunModelMB(lean, m); };
    { MB m; real(G_PISTOL, gun_models_tex::pistol, gun_models::pistol, m); noteSight(G_PISTOL, m); gunMesh[G_PISTOL].upload(m); }
    // 3.6.10.24 what the left hand carries in a reload: the Makarov's magazine (in the grip, so only seen out of it), a shell
    // for the shotgun; the AK's, the Suomi's and the sniper rifle's magazines are cut from their models below. The pouches
    // on the belt (two for magazines on the left hip, one behind the right)
    { const V3 steel(0.16f, 0.16f, 0.17f), brass(0.72f, 0.55f, 0.20f), red(0.62f, 0.08f, 0.06f), web(0.10f, 0.10f, 0.09f);
      { MB m; m.abox(V3(0, -0.032f, 0.004f), V3(0.0065f, 0.043f, 0.011f), steel, 5); m.abox(V3(0, -0.077f, 0.006f), V3(0.008f, 0.004f, 0.014f), steel, 0); m.abox(V3(0, 0.012f, 0.004f), V3(0.004f, 0.003f, 0.008f), brass, 0); gunMag[G_PISTOL].upload(m); }
      { MB m; m.abox(V3(0, -0.03f, 0.10f), V3(0.009f, 0.009f, 0.022f), red, 5); m.abox(V3(0, -0.03f, 0.076f), V3(0.0095f, 0.0095f, 0.005f), brass, 0); gunMag[G_SHOTGUN].upload(m); }
      { MB m; for (float z : { 0.035f, 0.105f }) { m.abox(V3(0.168f, 0.035f, z), V3(0.016f, 0.05f, 0.028f), web, 5); m.abox(V3(0.170f, 0.078f, z), V3(0.019f, 0.012f, 0.030f), web * 0.7f, 5); }
        m.abox(V3(-0.150f, 0.03f, -0.095f), V3(0.045f, 0.04f, 0.022f), web, 5); fGear.upload(m); } }
    { MB m; if (detailHigh()) { gunTexMB(gun_models_tex::rifle, m); gtex::load(gtex::gun[G_RIFLE], gun_models_tex::rifle); } else gunModelMB(gun_models::rifle, m);   // (3.4 HIGH: its real textures)
      splitMag(G_RIFLE, m, -0.147f, 0.037f, 0.106f, 0.259f); noteSight(G_RIFLE, m); addScope(m); gunMesh[G_RIFLE].upload(m); }   // (2.9.9.27 with its scope)
    { MB m; real(G_SMG, gun_models_tex::smg, gun_models::smg, m); splitMag(G_SMG, m, -0.105f, 0.037f, 0.189f, 0.227f); noteSight(G_SMG, m); gunMesh[G_SMG].upload(m); }
    { MB m; real(G_SHOTGUN, gun_models_tex::shotgun, gun_models::shotgun, m); noteSight(G_SHOTGUN, m); gunMesh[G_SHOTGUN].upload(m); }
    { MB m; if (detailHigh()) { gunTexMB(gun_models_tex::sniper, m); gtex::load(gtex::gun[G_SNIPER], gun_models_tex::sniper); } else gunModelMB(gun_models::sniper, m);
      splitMag(G_SNIPER, m, -0.072f, 0.023f, 0.149f, 0.236f); snipLevel(m); noteScope(G_SNIPER, m, 0.08f, 0.28f, 0.028f); { float z = -9; for (const Vtx& v : m.v) z = std::max(z, v.pz); gunEndZ[G_SNIPER] = z; } noteBore(G_SNIPER, m); gunMesh[G_SNIPER].upload(m); }   // (2.9.9.29 the sniper, its scope its own)
}

// every joint angle of a fighter at this instant (radians; a limb hangs along -y, negative x-rotation swings it forward).
// 2.8: a gun is held where it should be (low and ready, up at the target, shouldered down the sights) and the arms reach
// for it: the right hand to the grip, the left to the fore-end (a pistol: both on the grip). The legs bend down into a
// crouch, kick out into a slide, tuck in the air, give on landing; the hands go to the ledge in a mantle.
// [0] the left limb, [1] the right. twist turns the chest over the hips. gun: where the gun is, from the hips' frame
// (base, then up hipY), when held in both hands (gunFree false: it rides in the right hand, as it did)
static const float RIDE_HIP = 0.46f;   // (3.6.10.25 sat on the jetski: the hips this far above the feet's level, which is the seat's top less this)
struct Pose { float hipY, lean, twist, bodyX, pivotY, sink, legYaw, splay, pelvis, hipRoll, headY, bank, thigh[2], knee[2], shX[2], shY[2], elbow[2], headX; bool gunFree, oneHand; M4 gun; float handErr; float plantLow = 0; };   // (3.6.10.33 oneHand: the right hand alone on the gun, the left on the jetski's bars)
static const float ARM_L1 = 0.29f; static const V3 ARM_HAND(0, -0.335f, 0.02f);   // the upper arm's length; the palm, from the elbow
static const float LEG_L1 = 0.45f; static const V3 LEG_SOLE(0, -0.48f, 0.02f);    // the thigh; the sole under the ankle, from the knee
static V3 xfP(const M4& m, V3 p) { return V3(m.m[0] * p.x + m.m[4] * p.y + m.m[8] * p.z + m.m[12], m.m[1] * p.x + m.m[5] * p.y + m.m[9] * p.z + m.m[13], m.m[2] * p.x + m.m[6] * p.y + m.m[10] * p.z + m.m[14]); }
static V3 rotXv(V3 p, float a) { float c = cosf(a), s = sinf(a); return V3(p.x, c * p.y - s * p.z, s * p.y + c * p.z); }
// two bones in the y-z plane: the root turns by a1 (rotX), the second joint by a2 in [lo, hi]; the end point `tip` (in the
// second bone's frame) is to reach (ty, tz). Returns how far short it falls
static float ik2(float ty, float tz, float L1, V3 tip, float lo, float hi, float& a1, float& a2) {
    auto end = [&](float a) { return V3(0, -L1, 0) + rotXv(tip, a); };
    float d = sqrtf(ty * ty + tz * tz), dLo = len(end(lo)), dHi = len(end(hi)); bool grow = dHi > dLo; float mn = std::min(dLo, dHi), mx = std::max(dLo, dHi), want = clampf(d, mn, mx);
    float a = lo, b = hi; for (int k = 0; k < 18; k++) { float m = (a + b) * 0.5f; if ((len(end(m)) < want) == grow) a = m; else b = m; }
    a2 = (a + b) * 0.5f; V3 e = end(a2); a1 = wrapPi(atan2f(tz, ty) - atan2f(e.z, e.y)); return fabsf(d - want);   // (2.9.9.26 wrapped: the two angles both near +-pi, a foot right under the hip, gave 0 or a whole turn, and the crouch swung the leg round to it)
}
// an arm reaching for v (from its shoulder, in the chest's frame): swings round (shY), then forward or up (shX), elbow bent
static float ikArm(V3 v, float& shY, float& shX, float& el) {
    float hz = sqrtf(v.x * v.x + v.z * v.z); shY = hz > 1e-4f ? atan2f(v.x, v.z) : 0; return ik2(v.y, hz, ARM_L1, ARM_HAND, -2.7f, 0.0f, shX, el);
}
// where each hand holds each gun, in the gun's own frame (grip at the origin, barrel along +z)
static V3 gunGrip(int) { return V3(0, -0.025f, -0.005f); }
static V3 gunFore(int g) {   // (2.9.9.25 the rifle, SMG and shotgun: their models' fore-ends; the pistol: the other hand on the grip, as it was)
    static const V3 F[NGUNS] = { V3(), V3(0.035f, -0.05f, 0.005f), V3(0, -0.012f, 0.25f), V3(0, -0.03f, 0.19f), V3(0, -0.02f, 0.24f), V3(0, 0.025f, 0.22f), V3() };
    if (g == G_SNIPER) return snipLevel(V3(gun_models::sniper.fx, gun_models::sniper.fy, gun_models::sniper.fz)) - V3(0, 0, 0.045f);   // (7.0.2 held a little further back: level, it was out of the left hand's reach)
    if (g == G_RIFLE) return V3(gun_models::rifle.fx, gun_models::rifle.fy, gun_models::rifle.fz); if (g == G_SMG) return V3(gun_models::smg.fx, gun_models::smg.fy, gun_models::smg.fz);
    if (g == G_SHOTGUN) return V3(gun_models::shotgun.fx, gun_models::shotgun.fy, gun_models::shotgun.fz); return F[g]; }
static Pose poseOf(const Fighter& f, float adsK = -1) {
    if (adsK < 0) adsK = &f == &me && !f.bot && !shdSpectate ? footAdsK : 0.0f;
    // 3.6.10.64 three gaits, blended by speed: a walk (short steps, the hips highest as a leg passes under, arms loose), a run,
    // and a sprint (long strides, knees high, arms pumping, the hips lowest on landing). The leg's swing is set by the step's
    // length at that speed (stepLenAt, the same the stride advances by), so a foot on the ground moves with the ground
    Pose P = {}; P.gun = ident(); float s = clampf(f.run / FOOT_RUN, 0, 1.5f), ph = f.stride, A = asinf(std::min(0.92f, stepLenAt(f.run) / 1.86f)) * clampf(f.run / 0.8f, 0, 1);
    const float walkK = 1 - smooth(0.42f, 0.80f, s), sprK = smooth(1.08f, 1.42f, s);
    P.legYaw = clampf(f.moveAng, -1.2f, 1.2f) * std::min(s, 1.0f); if (fabsf(f.moveAng) > 1.7f) { P.legYaw = clampf(wrapPi(f.moveAng + (float)M_PI), -1.2f, 1.2f) * std::min(s, 1.0f); A = -A * 0.7f; }   // backing away
    { float c2 = cosf(2 * ph), run = -0.035f * std::min(s, 1.0f) * (0.5f + 0.5f * c2), spr = -0.052f * (0.5f + 0.5f * c2), walk = -0.024f * std::min(s * 2.5f, 1.0f) * (0.5f - 0.5f * c2);
      P.hipY = 0.94f + (run + (spr - run) * sprK) * (1 - walkK) + walk * walkK + 0.006f * sinf(T * 2.1f + f.id); }
    P.lean = 0.10f * s + (f.sprinting ? 0.14f : 0.0f) + clampf(f.accF * 0.02f, -0.22f, 0.17f) - 0.16f * (f.plantT / 0.2f);   // (into a start, back from a stop, back on a plant)
    for (int k = 0; k < 2; k++) {
        float th = ph + k * (float)M_PI, sw = std::max(0.0f, cosf(th)), kn = 0.12f + fabsf(A) * 1.25f * sw; kn += (0.16f + fabsf(A) * 1.65f * sw - kn) * sprK; kn += (0.05f + fabsf(A) * 0.85f * sw - kn) * walkK;
        P.thigh[k] = -A * sinf(th); P.knee[k] = kn + 0.35f * (f.plantT / 0.2f);
        float arm = 0.65f + 0.4f * sprK - 0.25f * walkK, el = 0.30f + 0.55f * std::min(s, 1.0f); el += (1.45f - el) * sprK; el += (0.18f + 0.15f * s - el) * walkK;
        P.shX[k] = A * arm * sinf(th); P.elbow[k] = -el;
    }
    // the pelvis turns with the leading leg (the shoulders stay square: they carry the gun), and drops a little on the side of the
    // swinging leg; standing a while, the weight goes from foot to foot and the head looks about
    P.pelvis = 0.16f * 0.5f * (P.thigh[0] - P.thigh[1]) * (1 - 0.5f * sprK); P.hipRoll = 0.045f * std::min(s, 1.0f) * cosf(ph) * (0.6f + 0.4f * walkK);
    if (f.idleT > 0.6f && f.alive && f.on) { float k = smooth(0.6f, 1.8f, f.idleT), w = sinf(T * 0.55f + f.id * 1.3f), look = sinf(T * 0.23f + f.id * 1.7f) * smooth(0.2f, 0.7f, fabsf(sinf(T * 0.17f + f.id)));
        P.hipRoll += 0.035f * w * k; P.knee[w > 0 ? 1 : 0] += 0.14f * fabsf(w) * k; P.thigh[w > 0 ? 1 : 0] -= 0.05f * fabsf(w) * k; P.headY = 0.55f * look * k * (1 - f.aim); }
    // the legs: down into a crouch (feet on the ground: they are reached for), out into a slide, tucked in the air, giving on landing
    float ck = clampf(f.crouchK, 0, 1), sk = clampf(f.slideK, 0, 1), airK = f.air && f.mantleT < 0 ? clampf(f.airT * 9, 0, 1) : 0.0f, lk = f.landK;
    if (ck > 0.001f) {
        float hipC = 0.60f; P.hipY += (hipC - P.hipY) * ck; P.lean += (0.28f - P.lean) * ck; float cs = std::min(s, 1.0f) * 0.5f;
        for (int k = 0; k < 2; k++) { float th = ph + k * (float)M_PI, fz = (k ? -0.10f : 0.14f) + 0.20f * cs * sinf(th) * (A < 0 ? -1.0f : 1.0f), fy = -hipC + 0.06f * cs * std::max(0.0f, cosf(th));
            float a1, a2; ik2(fy, fz, LEG_L1, LEG_SOLE, 0.0f, 2.6f, a1, a2); P.thigh[k] += (a1 - P.thigh[k]) * ck; P.knee[k] += (a2 - P.knee[k]) * ck; }
    }
    if (sk > 0.001f) {   // the slide: low, leaning back, the left leg out in front, the right tucked under
        P.hipY += (0.36f - P.hipY) * sk; P.lean += (-0.50f - P.lean) * sk; P.legYaw *= 1 - sk;
        P.thigh[0] += (-1.30f - P.thigh[0]) * sk; P.knee[0] += (0.18f - P.knee[0]) * sk; P.thigh[1] += (-0.35f - P.thigh[1]) * sk; P.knee[1] += (1.95f - P.knee[1]) * sk;
    }
    if (airK > 0.001f) {   // up: knees tucked; coming down: legs reaching for the ground
        float up = clampf(f.vel.y / 5, -1, 1) * 0.5f + 0.5f, T0[2] = { -0.25f - 0.55f * up, -0.05f - 0.25f * up }, K0[2] = { 0.35f + 0.85f * up, 0.25f + 0.45f * up };
        for (int k = 0; k < 2; k++) { P.thigh[k] += (T0[k] - P.thigh[k]) * airK; P.knee[k] += (K0[k] - P.knee[k]) * airK; } P.lean += (0.12f - P.lean) * airK;
    }
    if (lk > 0.001f) { float d = lk * lk; P.hipY -= 0.14f * d; for (int k = 0; k < 2; k++) { P.thigh[k] -= 0.30f * d; P.knee[k] += 0.62f * d; } P.lean += 0.12f * d; }
    // the arms swing with the stride (fists, or the free hand in the old one-handed poses)
    const int hg = gunInHand(f); bool longGun = hg >= G_RIFLE; float a = f.aim, kick = f.kick * GUNS[hg].kick;
    P.shX[1] = P.shX[1] * 0.3f - 0.30f; P.elbow[1] = -1.05f; P.gunFree = true;
    if (hg == G_FISTS) {   // fists up; the right one goes out with the punch
        P.shX[1] += (-1.15f - 0.55f * f.kick - P.shX[1]) * a; P.elbow[1] = P.elbow[1] * (1 - a) + (-1.9f + 1.8f * f.kick) * a; P.shX[0] += (-1.05f - P.shX[0]) * a; P.shY[0] = -0.25f * a; P.elbow[0] = P.elbow[0] * (1 - a) - 1.9f * a; P.shY[1] = 0.2f * a;
    } else {   // a gun, in both hands: where it is depends on what they are doing; the hands follow it
        float ak = std::max(a, adsK), bob = std::min(s, 1.0f) * (1 - ak) * (1 - airK);
        // low and ready (muzzle down and across), up at the target, or shouldered down the sights
        V3 lowP = longGun ? V3(-0.10f, 0.22f + 0.02f * sinf(2 * ph) * bob, 0.27f) : V3(-0.05f, 0.17f + 0.02f * sinf(2 * ph) * bob, 0.27f);
        float lowPitch = (longGun ? 0.55f : 0.85f) + (f.sprinting ? 0.25f : 0.0f) - 0.25f * airK, lowYaw = longGun ? 0.38f : 0.15f;
        V3 aimP = longGun ? V3(-0.14f, 0.37f, 0.31f) : V3(-0.06f, 0.40f, 0.43f), adsP = longGun ? V3(-0.095f, 0.50f, 0.30f) : V3(-0.035f, 0.55f, 0.44f);
        V3 up = aimP + (adsP - aimP) * adsK; V3 gp = lowP + (up - lowP) * ak; float pitchL = lowPitch * (1 - ak), yawL = lowYaw * (1 - ak);
        gp.z -= 0.045f * kick * ak; pitchL -= 0.14f * kick * ak;   // (the kick: back into the shoulder, muzzle up)
        { float r = f.dip, sw = swapDip(f); gp.y -= 0.16f * r + 0.20f * sw; gp.z -= 0.06f * r; gp.x += 0.05f * r; pitchL += 0.55f * r + 0.9f * sw; }   // 2.7: a reload brings it down and in, a swap down to the hip (the hands follow it)
        float pitch = f.aimPitch * ak; V3 piv(0, 0.455f, 0);
        P.gun = mul(translate(piv), mul(rotX(pitch * (1 - f.dip)), mul(translate(gp - piv), mul(rotY(yawL), mul(rotX(pitchL), rotZ(0.9f * f.dip))))));   // (tipped over as it reloads)
        P.twist = (longGun ? -0.42f : -0.10f) * ak + (longGun ? -0.12f : 0.0f) * (1 - ak);   // (bladed to the target: the left shoulder forward)
        P.lean = P.lean * (1 - 0.5f * ak) - 0.04f * kick * ak; P.gunFree = false;
    }
    P.lean -= 0.32f * (f.hurtT / 0.25f); P.headX = -0.25f * (f.hurtT / 0.25f) + 0.5f * f.aimPitch * a;
    if (f.mantleT >= 0) {   // the mantle: hands on the edge, up and over; the right knee comes up onto it. The gun rides in the hand
        float u = clampf(f.mantleT, 0, 1), up = sinf(u * (float)M_PI); P.gunFree = true; P.lean = 0.45f * (1 - u) + 0.15f; P.hipY -= 0.12f * up;
        P.thigh[1] = -1.5f * up - 0.2f; P.knee[1] = 1.9f * up + 0.2f; P.thigh[0] = -0.2f * up; P.knee[0] = 0.7f * up + 0.1f;
        V3 d = f.mantleB - f.mantleA; d.y = 0; float L = len(d);
        if (L > 0.05f && L < 3 && len(f.mantleB - f.pos) < 3) {   // the hands go to the edge (fixed in the world, so they push down as he rises)
            V3 dir = d * (1 / L), rt = yawRight(f.yaw); float c = cosf(-f.yaw), sn = sinf(-f.yaw);
            for (int k = 0; k < 2; k++) {
                V3 w = f.mantleB - dir * 0.22f + rt * (k ? 0.22f : -0.22f) + V3(0, 0.02f, 0) - f.pos - V3(0, P.hipY, 0), l(c * w.x + sn * w.z, w.y, -sn * w.x + c * w.z);   // into the body's own frame
                V3 tl = rotXv(l, -P.lean), sh(k ? -0.26f : 0.26f, 0.455f, 0); ikArm(tl - sh, P.shY[k], P.shX[k], P.elbow[k]);
            }
        } else for (int k = 0; k < 2; k++) { P.shX[k] = -2.4f + 0.8f * u; P.shY[k] = 0; P.elbow[k] = -0.6f; }
    }
    if (f.rollT > 0) {   // a forward somersault, tucked
        float u = 1 - f.rollT / ROLL_LEN, tuck = sinf(u * (float)M_PI); P.bodyX = 2 * (float)M_PI * u; P.pivotY = 0.55f; P.hipY -= 0.30f * tuck; P.lean = 0.5f * tuck; P.gunFree = true; P.twist = 0;
        for (int k = 0; k < 2; k++) { P.thigh[k] += (-1.7f - P.thigh[k]) * tuck; P.knee[k] += (2.2f - P.knee[k]) * tuck; P.shX[k] += (-1.0f - P.shX[k]) * tuck; P.elbow[k] += (-1.6f - P.elbow[k]) * tuck; }
    }
    if (f.cheer > 0) { float c = clampf(f.cheer, 0, 1), b = sinf(T * 9); P.gunFree = true; P.twist *= 1 - c; for (int k = 0; k < 2; k++) { P.shX[k] += (-2.9f + 0.15f * b - P.shX[k]) * c; P.elbow[k] += (-0.25f - P.elbow[k]) * c; P.shY[k] = 0; } P.hipY += 0.03f * b * c; }
    if (f.riding && f.alive) {   // 3.6.10.25 astride the jetski: sat low, knees forward and bent, feet back on the footwells, leaning to the bars
        // (the thighs forward and out round the seat, the shins straight down to the footwells either side: planted)
        // (3.6.10.26 alive on it: the shoulders turn with the bars and each arm pushes or pulls; the knees take the bumps; the
        // head stays level and looks into the turn)
        float st = clampf(f.rideSteer, -1, 1), bump = clampf(f.rideBump, -1, 1);
        P.gunFree = true; P.twist = 0.32f * st; P.bodyX = 0; P.sink = 0; P.hipY = RIDE_HIP - 0.07f * std::max(0.0f, bump); P.lean = 0.30f + 0.10f * f.crouchK + 0.08f * std::max(0.0f, bump); P.legYaw = 0; P.splay = 0.42f;
        P.headX = -0.12f + 0.25f * f.ridePitch - 0.10f * bump;
        for (int k = 0; k < 2; k++) { float pull = (k ? -1.0f : 1.0f) * st;   // (left: the left hand comes back, the right goes forward)
            P.thigh[k] = -1.30f - 0.10f * std::max(0.0f, bump); P.knee[k] = 1.22f + 0.22f * std::max(0.0f, bump); P.shX[k] = -1.05f + 0.20f * pull; P.shY[k] = k ? -0.10f : 0.10f; P.elbow[k] = -0.55f - 0.30f * pull; }
        // 3.6.10.33 a gun out on it. One-handed: the left stays on the bars, the right arm points the gun where you aim (to
        // about 110 degrees either side, the shoulders turning with it). Down the sights: both hands on it, shouldered as on
        // foot, the shoulders turned to it (the bars let go)
        if (f.rideGun && hg != G_FISTS) {
            float rel = clampf(f.rideAimRel, -1.9f, 1.9f), pit = clampf(f.aimPitch, -0.8f, 0.8f);
            if (adsK > 0.5f) {
                P.twist = clampf(0.85f * rel, -1.1f, 1.1f); P.lean = 0.12f; P.headX = -0.05f;
                V3 piv(0, 0.455f, 0); P.gun = mul(translate(piv), mul(rotY(rel), mul(translate(V3() - piv), P.gun))); P.gunFree = false;   // (turned about the chest to where you aim)
            } else {
                P.twist = clampf(0.32f * st + 0.45f * rel, -0.9f, 0.9f);
                float dip = clampf(f.dip + swapDip(f), 0, 1);   // (a reload or the draw: the arm comes down to the hip)
                V3 db(sinf(rel) * cosf(pit), -sinf(pit), cosf(rel) * cosf(pit));
                M4 chest = mul(rotX(P.lean), rotY(P.twist)), chestInv = mul(rotY(-P.twist), rotX(-P.lean));
                V3 sh(-0.26f, 0.455f, 0), dc = xfP(chestInv, db), tc = sh + dc * 0.52f;
                tc = tc + (V3(-0.20f, 0.12f, 0.18f) - tc) * dip;   // (down by the right hip while it reloads or comes out)
                V3 hand = xfP(chest, tc);
                P.gun = mul(translate(hand), mul(rotY(rel), mul(rotX(pit + 0.9f * dip), translate(V3() - gunGrip(hg)))));
                P.gunFree = false; P.oneHand = true;
            }
        }
    }
    if (!f.alive) {      // falls backwards, limbs loose, and stays down
        float u = clampf(f.deadT / 0.55f, 0, 1), e = u * u * (3 - 2 * u); P.bodyX = -1.52f * e; P.pivotY = 0.05f; P.sink = 0.13f * e; P.lean = -0.15f * e; P.headX = -0.3f * e; P.gunFree = true; P.twist = 0;
        for (int k = 0; k < 2; k++) { P.thigh[k] = (k ? -0.25f : 0.1f) * e; P.knee[k] = (k ? 0.5f : 0.15f) * e; P.shX[k] = (k ? -0.5f : -1.0f) * e; P.shY[k] = (k ? -1.0f : 1.0f) * e; P.elbow[k] = -0.4f * e; }
    }
    if (!P.gunFree) {   // the hands to the gun: the gun is placed in the hips' frame; the arms hang from the chest, which leans and turns
        if (!P.oneHand) P.gun = mul(translate(V3(0, 0.455f * (cosf(P.lean) - 1), 0.455f * sinf(P.lean))), P.gun);   // (it goes where the shoulders go when he leans; it still points the same way)
        M4 chestInv = mul(rotY(-P.twist), rotX(-P.lean)); P.handErr = 0;
        float ru = hg == f.gun ? reloadU(f) : -1.0f; V3 lh = xfP(P.gun, gunFore(hg));
        if (ru >= 0) {   // (3.6.10.24 the left hand's way through a reload, in the hips' frame)
            auto ease = [](float a, float b, float u) { float q = clampf((u - a) / (b - a), 0, 1); return q * q * (3 - 2 * q); };
            V3 F = lh, Wp = xfP(P.gun, gunWell(hg)), O = xfP(P.gun, gunWell(hg) + V3(0, -RL_DRAW, 0)), Bt = RL_BELTP;
            if (MAG[hg].shells) lh = ru < 0.45f ? Bt + (Wp - Bt) * ease(0.0f, 0.45f, ru) : ru < 0.65f ? Wp + (xfP(P.gun, gunWell(hg) + V3(0, 0.012f, 0.03f)) - Wp) * ease(0.45f, 0.65f, ru) : Wp + (Bt - Wp) * ease(0.65f, 1.0f, ru);
            else lh = ru < RL_GRAB ? F + (Wp - F) * ease(0, RL_GRAB, ru) : ru < RL_OUT ? Wp + (O - Wp) * ease(RL_GRAB, RL_OUT, ru) : ru < RL_BELT ? O + (Bt - O) * ease(RL_OUT + 0.02f, RL_BELT, ru) : ru < RL_TAKE ? Bt
                : ru < RL_BACK ? Bt + (O - Bt) * ease(RL_TAKE, RL_BACK, ru) : ru < RL_IN ? O + (Wp - O) * ease(RL_BACK, RL_IN, ru) : Wp + (F - Wp) * ease(RL_IN, 1.0f, ru);
        }
        for (int k = P.oneHand ? 1 : 0; k < 2; k++) { V3 t = xfP(chestInv, k ? xfP(P.gun, gunGrip(hg)) : lh), sh(k ? -0.26f : 0.26f, 0.455f, 0);
            P.handErr = std::max(P.handErr, ikArm(t - sh, P.shY[k], P.shX[k], P.elbow[k])); }
    }
    return P;
}
// 3.6.10.64 where a leg hangs from, in the body's frame: the hip joint turned with the pelvis and dropped with its roll; the leg
// itself still points the way it did (legYaw), so the pelvis turns it no further
static M4 legRoot(const Pose& P, int k) { float lx = k ? -0.10f : 0.10f, c = cosf(P.pelvis), s = sinf(P.pelvis);
    return mul(translate(V3(lx * c, P.hipY + lx * sinf(P.hipRoll), -lx * s)), rotY(P.legYaw + (k ? -P.splay : P.splay))); }
// the matrix of every part of the body (FB_ order, then both arms and legs: upper arm, forearm, thigh, shin for the left, then the right), the gun's
struct BodyMats { M4 m[FB_PARTS + 6]; int mesh[FB_PARTS + 6]; int n = 0; M4 gun, number; V3 hand[2]; };
static void bodyMats(const Fighter& f, const Pose& P, BodyMats& B) {
    M4 base = mul(translate(f.pos + V3(0, P.sink, 0)), mul(rotY(f.yaw), rotZ(P.bank)));   // (3.6.10.64 bank: leaning into a turn, the whole body about the feet)
    if (f.riding) base = mul(base, mul(translate(V3(0, P.hipY, 0)), mul(mul(rotX(-f.ridePitch), rotZ(f.rideRoll)), translate(V3(0, -P.hipY, 0)))));   // (3.6.10.26 tilted with the jetski about the seat, and further into the turn)
    if (P.bodyX != 0) base = mul(base, mul(translate(V3(0, P.pivotY, 0)), mul(rotX(P.bodyX), translate(V3(0, -P.pivotY, 0)))));
    M4 hips = mul(base, translate(V3(0, P.hipY, 0))), torso = mul(hips, mul(rotX(P.lean), rotY(P.twist)));
    B.n = 0; auto put = [&](const M4& m, int mesh) { B.m[B.n] = m; B.mesh[B.n++] = mesh; };
    put(torso, FB_TORSO); put(mul(torso, mul(translate(V3(0, 0.60f, 0)), mul(rotY(P.headY), rotX(P.headX - P.lean * 0.6f)))), FB_HEAD); B.number = mul(torso, translate(V3(0, 0.335f, -0.143f)));
    M4 elR = ident();
    for (int k = 0; k < 2; k++) {
        float sx = k ? -0.26f : 0.26f;   // someone facing +z has their right hand at -x (the legs: legRoot)
        M4 sh = mul(torso, mul(translate(V3(sx, 0.455f, 0)), mul(rotY(P.shY[k]), rotX(P.shX[k])))); put(sh, FB_UPPER);
        M4 el = mul(sh, mul(translate(V3(0, -ARM_L1, 0)), rotX(P.elbow[k]))); put(el, FB_FORE); B.hand[k] = xfP(el, ARM_HAND); if (k) elR = el;
        M4 hip = mul(base, mul(legRoot(P, k), rotX(P.thigh[k]))); put(hip, FB_THIGH);   // (3.6.10.25 splay: the knees out, each to its own side)
        put(mul(hip, mul(translate(V3(0, -LEG_L1, 0)), rotX(P.knee[k]))), FB_SHIN);
    }
    B.gun = P.gunFree ? mul(elR, mul(translate(V3(0, -0.335f, 0.035f)), rotX((float)M_PI / 2))) : mul(hips, P.gun);
}
// 3.6.10.64 the pose as drawn in the world: the body still catching up a kerb (stepOff), leaning into the turn, and each foot on
// the ground under it (a slope, a step, a kerb: the lower foot's side sinks the hips, the higher foot's knee bends to it)
static int footPlants = 0; static float footPlantMax = 0;   // (tests)
static Pose drawPose(const Fighter& f) {
    Pose P = poseOf(f); if (!f.on) return P;
    P.sink += f.stepOff; P.bank = f.bank;
    if (!f.alive || f.air || f.riding || f.mini || f.rollT > 0 || f.mantleT >= 0 || f.slideK > 0.3f || f.remote) return P;
    M4 base = mul(translate(f.pos + V3(0, P.sink, 0)), rotY(f.yaw)); float dh[2]; V3 cur[2];
    for (int k = 0; k < 2; k++) {
        cur[k] = rotXv(V3(0, -LEG_L1, 0) + rotXv(LEG_SOLE, P.knee[k]), P.thigh[k]);
        V3 sole = xfP(mul(base, legRoot(P, k)), cur[k]); dh[k] = clampf(footGround(sole, f.pos.y + 0.6f) - (f.pos.y + P.sink), -0.4f, 0.45f);
    }
    float low = std::min(0.0f, std::min(dh[0], dh[1])); P.sink += low; P.plantLow = low;   // (5.1.9 the animated body plants its own feet: it takes this back)
    for (int k = 0; k < 2; k++) { float up = dh[k] - low; if (up < 0.01f) continue; float a1, a2;
        ik2(cur[k].y + up, cur[k].z, LEG_L1, LEG_SOLE, 0.0f, 2.6f, a1, a2); P.thigh[k] = a1; P.knee[k] = a2; footPlants++; footPlantMax = std::max(footPlantMax, up); }
    return P;
}
static void plantForTests(const Fighter& f) { (void)drawPose(f); }
// 2.9.9.22 --shotpose N U (screenshots): you, held in one of the poses the pose check uses, U (0..1) through it
static int shotPose = -1; static float shotPoseU = 0.5f, shotReload = -1, shotCombat = -1;   // (5.6.0 shotCombat: the heart's pace for a screenshot)   // (--shotreload U: you, held U of the way through a reload)
static void holdPose(Fighter& q, int st, float u) {
    q.stride = u * 6.3f;
    switch (st) {
    case 1: q.run = FOOT_RUN; break;
    case 2: q.run = FOOT_SPRINT; q.sprinting = true; q.aim = 0; break;
    case 3: q.crouch = true; q.crouchK = 1; q.run = u * FOOT_CROUCH; break;
    case 4: q.air = true; q.airT = 0.3f; q.vel.y = 6 - 12 * u; q.run = FOOT_RUN; break;
    case 6: q.slideT = 0.4f; q.slideK = 1; q.crouchK = 1; q.run = 8; break;
    case 8: q.rollT = ROLL_LEN * (1 - u); break;
    case 10: q.cheer = u; break;
    case 9: q.alive = false; q.deadT = u * 4; break;   // (5.6.0 down: U of the way through four seconds of falling)
    case 12: q.alive = false; q.deadT = u * 4; q.headOff = true; break;   // (5.6.0 the head blown off: kneeling, then down)
    default: break;
    }
    if (shotCombat >= 0) q.combat = shotCombat;
    if (cliGear) { q.armour = 50; q.helmet = q.pants = 100; q.boots = true; }
}
static void holdPoseFor(Fighter& q, int st, float u) { holdPose(q, st, u); }
static bool scopeSeen();   // (showdown.h: looking through the AK's scope)
static float holoK();   // (showdown.h, 5.7.2: how far the holographic sight is up at your eye)
// 5.7.2 (the user: "it needs to naturally look a part of holding the weapon up") the gun and its holographic sight held up
// to your eye: drawn from the camera, lit as the world is, the window on your line of sight. Its own near plane (the
// camera's is 0.3 m away) and its depth squeezed into the nearest 2%, so it is in front of everything but
// still sorts against itself; the glass left off, FS_POST tints the window
static int holoViewFrames = 0;   // (tests)
static void drawHoloView(Prog& p) {
    const int g = gunInHand(me); if (g == G_FISTS || g == G_LAUNCHER) return;
    V3 D = norm(kit::vmTgt - kit::vmEye), R = norm(cross(V3(0, 1, 0), D)), U = cross(D, R), S = kit::holoEyePt(g);
    V3 Tr = kit::vmEye + D * kit::VM_EYE - (R * S.x + U * S.y + D * S.z);
    M4 M = ident(); M.m[0] = R.x; M.m[1] = R.y; M.m[2] = R.z; M.m[4] = U.x; M.m[5] = U.y; M.m[6] = U.z; M.m[8] = D.x; M.m[9] = D.y; M.m[10] = D.z; M.m[12] = Tr.x; M.m[13] = Tr.y; M.m[14] = Tr.z;
    M4 P = perspective(camFovNow * (float)M_PI / 180, camAspNow, 0.02f, 1.5f);
    for (int c = 0; c < 4; c++) P.m[c * 4 + 2] = 0.04f * P.m[c * 4 + 2] - 0.96f * P.m[c * 4 + 3];   // (its depth: the nearest 2%, fine enough for its buttons, which a hundredth was not)
    p.m4("uVP", mul(P, lookAt(kit::vmEye, kit::vmTgt, V3(0, 1, 0)))); p.m4("uModel", M); gtex::bind(gtex::gun[g]); gunMesh[g].draw(); kit::drawOn(p, me, g, M, true);
    p.m4("uVP", lastVP); holoViewFrames++;
}
#include "skin.h"   // 2.9.9.22 one smooth body, bent by the parts' matrices
#include "ualbody.h"   // 3.9.0 the body moved by real animation clips (the user's Universal Animation Library)
static int skinAuditN = -2; static float skinAuditS = 0;
static void skinAuditRun() { if (skinAuditN == -2) skin::audit(skinAuditN, skinAuditS); }
static int skinAuditBad() { skinAuditRun(); return skinAuditN; }
static float skinAuditStray() { skinAuditRun(); return skinAuditS; }
static void drawFighter(Prog& p, const Fighter& f0, bool lit, int slot = -1) {   // (slot: its place for the smooth body; -1: its place in fighters. 3.6.10.36 a water race's riders have their own)
    Fighter held; const Fighter* fp = &f0; if ((shotPose >= 0 || shotReload >= 0) && &f0 == &fighters[0]) { held = f0; if (shotPose >= 0) holdPose(held, shotPose, shotPoseU);
        if (shotReload >= 0) { held.reloadLen = MAG[held.gun].reload > 0 ? MAG[held.gun].reload : 1; held.reloadT = held.reloadLen * (1 - shotReload); held.swapT = 0; held.dip = handDipWant(held); } fp = &held; }
    if (lit && &f0 == &fighters[0] && holoK() > 0.62f) { if (kit::mainPass) drawHoloView(p); return; }   // (5.7.2 the holo up at your eye: the gun in front of you, not your body)
    if (lit && &f0 == &fighters[0] && scopeSeen()) return;   // (2.9.9.27 looking through the AK's scope: you aren't in your own view; your shadow still is)
    const Fighter& f = *fp;
    if (!f.on || f.gibbed || br::hidden(f.id) || br::driving(f.id) || (br::on && len(f.pos - camPos) > 320)) return; float gone = f.alive ? 0.0f : clampf((f.deadT - 8) / 2.5f, 0, 1); if (gone >= 1 || (!lit && gone > 0.5f)) return;   // (Pub Dick's BG: nobody drawn in the plane, nor far off)
    if (lit) { p.v3("uPaint", PAINTS[f.paint]); p.f1("uChrome", f.paint == 7 ? 1.0f : 0.0f); p.f1("uBrake", 0); p.f1("uGone", gone); }   // (a mini Warden: the Wardens' oxide red or deep teal)
    if (f.mini) { mech::drawMini(f.pos, f.yaw, f.stride, f.run, f.aim, f.alive, f.deadT, f.paint ? V3(0.05f, 0.20f, 0.30f) : V3(0.42f, 0.07f, 0.04f), f.id, p, lit, T, f.id >= 0 && f.id < NSLOT ? &spoolA[f.id] : nullptr); if (lit) { p.f1("uBurnt", 0); p.f1("uBrake", 0); } return; }   // the Warden itself, shrunk (mech.h)
    Pose P = drawPose(f); BodyMats B; bodyMats(f, P, B);
    Mesh* parts[FB_PARTS] = { &fTorso, &fHead, &fUpperArm, &fForeArm, &fThigh, &fShin };
    const int sl = slot >= 0 ? slot : (int)(&f0 - &fighters[0]);
    const bool anim = ualb::draw(p, f, P, B, sl, lit);   // (3.9.0 the animated body first: the plain mannequin, no number or gear on it)
    if (!anim && !skin::draw(p, sl, B, T)) for (int i = 0; i < B.n; i++) { p.m4("uModel", B.m[i]); parts[B.mesh[i]]->draw(); }
    if (lit && !anim) { int n = fighterNumber(f); p.m4("uModel", mul(B.number, translate(V3(0.034f, 0, 0)))); fDigit[n / 10 % 10].draw(); p.m4("uModel", mul(B.number, translate(V3(-0.034f, 0, 0)))); fDigit[n % 10].draw(); }   // (the number: not in the shadow)
    if (gunInHand(f) != G_FISTS && (!f.riding || f.rideGun) && f.ladder < 0 && !f.qLadder) { if (lit) kit::temp(p, kit::ambT + 0.15f); p.m4("uModel", B.gun); gtex::bind(gtex::gun[gunInHand(f)]); gunMesh[gunInHand(f)].draw(); kit::drawOn(p, f, gunInHand(f), B.gun); if (lit) kit::temp(p, kit::bodyTemp(f)); }   // (5.8.1 the gun lukewarm metal in heat, not the body's warmth)   // (5.7.0 and its attachments)   // (2.7: mid-swap, the one going away or coming up)
    {   // 3.6.10.24 the magazine: in the gun, in the left hand on its way out or in, or falling; a shotgun's shell in the hand
        int g = gunInHand(f); float ru = g == f.gun && !P.gunFree ? reloadU(f) : -1.0f, fall = 0; int st = magState(f, ru, &fall);
        V3 well = xfP(B.gun, gunWell(g)); auto carried = [&](V3 at) { M4 m = B.gun; m.m[12] += at.x - well.x; m.m[13] += at.y - well.y; m.m[14] += at.z - well.z; p.m4("uModel", m); gunMag[g].draw(); };
        if (g == G_SHOTGUN) { if (ru > 0.08f && ru < 0.62f) carried(B.hand[0]); }
        else if (gunMagApart[g] || g == G_PISTOL) {
            if (st == 0) { if (gunMagApart[g]) { p.m4("uModel", B.gun); gunMag[g].draw(); } }
            else if (st == 1) carried(B.hand[0]);
            else if (st == 2) { V3 o = xfP(B.gun, gunWell(g) + V3(0, -RL_DRAW, 0)) + V3(0, -4.9f * fall * fall, 0); if (o.y > f.pos.y + 0.03f) carried(o); }
        }
        if (fGearOn && !anim) { p.m4("uModel", B.m[0]); fGear.draw(); }
    }
    if (lit) p.f1("uGone", 0);
}
// 2.8 tests: every pose the body can take (each gun, standing to sprinting, crouched, in the air, landing, sliding, mantling,
// rolling, cheering, down, down the sights), checked for broken numbers, and how far each hand is from where it holds the gun
static struct PoseAudit { int parts = 0, tris = 0, bad = 0, checked = 0, mags = 0, reloads = 0; float handErr = 0, legTurn = 0, reloadReach = 0, reloadBelt = 9, reloadWell = 9; } poseAudit;   // (3.6.10.24 mags: guns whose magazine is its own piece; reloadReach: the most the left hand falls short in a reload; reloadBelt, reloadWell: how near it comes to the pouches and to the magazine, the worst gun)   // (legTurn: the most a thigh or knee is turned, radians)
static void runPoseAudit() {
    PoseAudit& R = poseAudit; R = PoseAudit(); R.parts = FB_PARTS;
    for (int k = 0; k < FB_PARTS; k++) { MB m; bodyMB(k, m); R.tris += (int)m.idx.size() / 3; }
    { MB m; bodyMB(FB_DIGIT + 8, m); R.tris += 2 * (int)m.idx.size() / 3; }   // (two digits, the busiest)
    Fighter f; f.on = true; f.id = 1; f.pos = V3(3, 2, -4); f.yaw = 0.7f;
    for (int g = 0; g < NGUNS; g++) for (int st = 0; st < 12; st++) for (int i = 0; i < 16; i++) {
        Fighter q = f; q.gun = g; float u = i / 15.0f; q.stride = u * 6.3f; q.aim = (i % 3) * 0.5f; q.aimPitch = (u - 0.5f) * 1.2f; q.kick = (i % 4 == 0) ? 1.0f : 0.0f; float ads = (i % 5 == 0) ? 1.0f : 0.0f;
        switch (st) {
        case 0: q.run = 0; break;                                     // standing
        case 1: q.run = FOOT_RUN; q.moveAng = u * 3 - 1.5f; break;    // running (any way)
        case 2: q.run = FOOT_SPRINT; q.sprinting = true; q.aim = 0; break;
        case 3: q.crouch = true; q.crouchK = 1; q.run = u * FOOT_CROUCH; break;
        case 4: q.air = true; q.airT = 0.3f; q.vel.y = 6 - 12 * u; q.run = FOOT_RUN; break;
        case 5: q.landK = 1 - u; q.run = FOOT_RUN * u; break;
        case 6: q.slideT = 0.4f; q.slideK = 1; q.crouchK = 1; q.run = 8; break;
        case 7: q.mantleT = u; q.mantleA = q.pos; q.mantleB = q.pos + yawDir(q.yaw) * 0.9f + V3(0, 1.4f, 0); q.pos = q.pos + (q.mantleB - q.mantleA) * u; break;
        case 8: q.rollT = ROLL_LEN * (1 - u); break;
        case 9: q.alive = false; q.deadT = u * 2; break;
        case 10: q.cheer = u; q.hurtT = 0.25f * u; break;
        case 11: q.crouchK = u; q.slideK = u * 0.5f; q.air = i & 1; q.airT = 0.1f; q.landK = 0.5f; break;
        }
        Pose P = poseOf(q, ads); BodyMats B; bodyMats(q, P, B); R.checked++; for (int k = 0; k < 2; k++) R.legTurn = std::max(R.legTurn, std::max(fabsf(P.thigh[k]), fabsf(P.knee[k]))); bool bad = !std::isfinite(P.hipY) || !std::isfinite(P.handErr);
        for (int k = 0; k < B.n; k++) for (int e = 0; e < 16; e++) if (!std::isfinite(B.m[k].m[e])) bad = true;
        for (int e = 0; e < 16; e++) if (!std::isfinite(B.gun.m[e])) bad = true;
        if (bad) { R.bad++; continue; }
        if (!P.gunFree && g != G_FISTS) {   // a gun in both hands: each hand where it holds it
            float e0 = len(B.hand[0] - xfP(B.gun, gunFore(g))), e1 = len(B.hand[1] - xfP(B.gun, gunGrip(g))); R.handErr = std::max(R.handErr, std::max(e0, e1));
        }
    }
}
// 3.6.10.24 every shown gun's reload, standing, crouched and running, 24 moments through: sound numbers, the left hand
// never out of reach of where it is going, at the pouches when it takes the new magazine and at the well when it seats it
static void runReloadAudit() {
    PoseAudit& R = poseAudit; R.mags = 0; for (int g = 0; g < NGUNS; g++) R.mags += gunMagApart[g] ? 1 : 0;
    R.reloads = 0; R.reloadReach = 0; R.reloadBelt = 0; R.reloadWell = 0;
    Fighter f; f.on = true; f.id = 1; f.pos = V3(3, 2, -4); f.yaw = 0.7f;
    for (int g = 0; g < NGUNS; g++) if (reloadShown(g)) for (int st = 0; st < 3; st++) {
        float belt = 9, wl = 9;
        for (int i = 0; i <= 24; i++) {
            Fighter q = f; q.gun = g; q.stride = i * 0.4f; if (st == 1) { q.crouch = true; q.crouchK = 1; } if (st == 2) q.run = FOOT_RUN;
            float u = i / 24.0f * 0.999f; q.reloadLen = 1; q.reloadT = 1 - u; q.dip = handDipWant(q);
            Pose P = poseOf(q, 0); BodyMats B; bodyMats(q, P, B); R.reloads++; bool bad = !std::isfinite(P.handErr) || P.gunFree;
            for (int k = 0; k < B.n; k++) for (int e = 0; e < 16; e++) if (!std::isfinite(B.m[k].m[e])) bad = true;
            if (bad) { R.bad++; continue; }
            R.reloadReach = std::max(R.reloadReach, P.handErr);
            M4 hips = mul(mul(translate(q.pos + V3(0, P.sink, 0)), rotY(q.yaw)), translate(V3(0, P.hipY, 0)));
            belt = std::min(belt, len(B.hand[0] - xfP(hips, RL_BELTP))); wl = std::min(wl, len(B.hand[0] - xfP(B.gun, gunWell(g))));
        }
        R.reloadBelt = std::max(R.reloadBelt, belt); R.reloadWell = std::max(R.reloadWell, wl);
    }
}
namespace marine { static void drawRiders(Prog& p, bool lit); }
static void drawFighters(Prog& p, bool lit) {
    for (auto& f : fighters) { if (lit) kit::temp(p, kit::bodyTemp(f));   // (5.8.1 in the heat views: the living white hot, the dead cooling)   // (5.8.0 in your IR goggles' cone: white hot)
        drawFighter(p, f, lit); }
    if (lit) kit::temp(p, kit::ambT);
    marine::drawRiders(p, lit);
    kit::draw(p, lit);   // (3.6.10.36 a water race: the racers on their jetskis)
    for (auto& g : gibs) {   // what a grenade leaves
        float gone = clampf((g.age - 11) / 3, 0, 1); if (!lit && gone > 0.5f) continue;
        if (lit) { p.v3("uPaint", PAINTS[g.paint]); p.f1("uChrome", 0); p.f1("uBrake", 0); p.f1("uGone", gone); }
        if (g.kind == K_MEAT || g.kind == K_COG || g.kind == K_HEAD || g.kind == K_HELMET) {   // 5.6.0 a chunk of meat (wet: the paint's clear coat), a steel cog, a head
            gore::build(); const M4 M = mul(translate(g.p), mul(rotY(g.ry), rotX(g.rx)));
            if (g.kind == K_MEAT) { if (lit) p.v3("uPaint", gore::MEAT); p.m4("uModel", M); gore::meat[g.part % 3].draw(); }
            else if (g.kind == K_COG) { if (lit) { p.v3("uPaint", gore::STEEL); p.f1("uChrome", 0.7f); } p.m4("uModel", M); gore::cog.draw(); if (lit) p.f1("uChrome", 0); }
            else if (g.kind == K_HELMET) ualb::drawPickup(p, ualb::GR_HELMET, M);
            else ualb::drawHead(p, M);
            continue;
        }
        if (g.robot) { if (lit) { p.v3("uPaint", g.col); p.f1("uBurnt", 0.5f); } p.m4("uModel", mul(translate(g.p), mul(rotY(g.ry), mul(rotX(g.rx), scale(mech::MINI, mech::MINI, mech::MINI))))); mech::part[g.part].draw(); if (lit) p.f1("uBurnt", 0); continue; }
        p.m4("uModel", mul(translate(g.p), mul(rotY(g.ry), rotX(g.rx)))); Mesh* part[6] = { &fTorso, &fHead, &fUpperArm, &fForeArm, &fThigh, &fShin }; part[g.part]->draw();
    }
    if (lit) p.f1("uGone", 0);
    if (lit) { p.f1("uChrome", 0); p.f1("uBrake", 0); }
    nadeDraw(p);   // (2.9.9.29 grenades in flight)
    for (auto& s : shells) { float hl = sqrtf(s.v.x * s.v.x + s.v.z * s.v.z); p.m4("uModel", mul(translate(s.p), mul(rotY(atan2f(s.v.x, s.v.z)), mul(rotX(-atan2f(s.v.y, hl)), scale(1.2f, 1.2f, 1.2f))))); rocketMesh.draw(); }
}
// the soft dark patch where each fighter stands (same batch as the cars' contact shadows)
static void footShadows(std::vector<float>& ao) {
    static const float cu[6] = { -1, 1, 1, -1, 1, -1 }, cv[6] = { -1, -1, 1, -1, 1, 1 };
    for (auto& s : splats) {   // blood on the ground, fading as it dries
        float a = 0.9f * clampf((45 - s.age) / 12, 0, 1) * clampf(s.age * 6 + 0.3f, 0, 1);
        for (int k = 0; k < 6; k++) { V3 q = s.p + V3(cu[k] * s.r, 0, cv[k] * s.r); q.y = W.ground(q.x, q.z, s.p.y + 0.6f) + 0.035f; if (fabsf(q.y - s.p.y) > 0.6f) q.y = s.p.y + 0.035f;
            float d[11] = { q.x, q.y, q.z, cu[k], cv[k], BLOOD.x, BLOOD.y, BLOOD.z, a, 0, 1 }; ao.insert(ao.end(), d, d + 11); }
    }
    for (auto& f : fighters) { if (!f.on || f.gibbed || br::air(f.id)) continue; const V3 fp = ualb::doll::where(f.id); float r = f.alive ? 0.55f : 0.95f;
        for (int k = 0; k < 6; k++) { V3 q = fp + V3(cu[k] * r, 0, cv[k] * r); q.y = W.ground(q.x, q.z, fp.y + 0.6f) + 0.03f; if (fabsf(q.y - fp.y) > 0.6f) q.y = fp.y + 0.03f;
            float d[11] = { q.x, q.y, q.z, cu[k], cv[k], 0.0f, 0.0f, 0.0f, 0.55f, 0, 1 }; ao.insert(ao.end(), d, d + 11); } }
}

// ---- getting out of the car and back in (outside a showdown) ----
static void footSpawn(Fighter& f, int id, V3 pos, float yaw) {
    f = Fighter(); f.id = id; f.on = true; f.gun = baseGun(); f.pos = pos; f.pos.y = W.ground(pos.x, pos.z, pos.y + 1.0f); f.yaw = yaw; f.lastPos = f.pos;
}
static int rocketShareAt = -1, rocketGift = 0;   // (3.9.6 shareRockets below: the launcher's count when last matched to the car's; rocketGift: the launcher's rounds handed out for the race, added to the car's the first time you get out)
static int roamAmmo[NGUNS] = {}, roamRar[NGUNS] = {}, roamNades = 0; static float roamHp = 100;   // what you carry on foot in a race or free roam: handed out once per race (see footReset)
static void footLeaveCar() {
    footSpawn(me, 0, player.pos - yawRight(player.yaw) * 2.2f, player.yaw); me.name = "YOU"; me.paint = player.paint; me.hp = std::min(roamHp, footMaxHp); me.armour = footStartArmour; me.bot = footAuto;
    for (int g = 0; g < NGUNS; g++) { me.ammo[g] = roamAmmo[g]; me.rar[g] = roamRar[g]; } me.gun = bestGun(me); me.nades = roamNades;   // (2.9.9.29 grenades too)
    if (forceGun >= 0) { me.ammo[forceGun] = GUNS[forceGun].clip * 20; me.gun = forceGun; }
    if (rocketGift > 0) { ammo = std::min(ammo + rocketGift, std::max(rocketCap(), ammo)); rocketGift = 0; }
    if (forceGun == G_LAUNCHER) ammo = me.ammo[G_LAUNCHER]; else me.ammo[G_LAUNCHER] = ammo;   // (3.9.6 the car's rockets are the launcher's: --gun 5, tests, fill both)
    rocketShareAt = me.ammo[G_LAUNCHER]; if (forceGun < 0) me.gun = bestGun(me);
    fillMags(me);
    footYaw = player.yaw; footPitch = 0.20f; player.vel = V3(); player.vf = 0; player.yawRate = 0; player.steer = 0;
    if (faceAi) { float best = 1e9f; for (auto& a : ai) { float d = flatDist(a.pos, me.pos); if (d < best) { best = d; footYaw = me.yaw = atan2f(a.pos.x - me.pos.x, a.pos.z - me.pos.z); } } }
}
// 3.9.6 (the user: "share car rocket ammo"): your rocket launcher on foot fires the car's rockets. One count (combat.h
// ammo): what either fires comes off it, and a launcher picked up adds to it, up to what your level holds
static void shareRockets() {
    if (!me.on || me.bot || me.remote || br::on) { rocketShareAt = -1; return; }   // (Pub Dick's BG: the launcher's own rounds, from the loot)
    int& a = me.ammo[G_LAUNCHER];
    if (rocketShareAt >= 0 && a > rocketShareAt) ammo = std::min(ammo + (a - rocketShareAt), std::max(rocketCap(), ammo));   // (picked up)
    else if (rocketShareAt >= 0 && a < rocketShareAt) ammo = std::max(0, ammo - (rocketShareAt - a));   // (fired on foot)
    a = ammo; rocketShareAt = a; if (me.mag[G_LAUNCHER] > a) me.mag[G_LAUNCHER] = a;
    if (a <= 0 && me.gun == G_LAUNCHER) selectGun(me, bestGun(me));
}
static void footEnterCar() { for (int g = 0; g < NGUNS; g++) { roamAmmo[g] = me.ammo[g]; roamRar[g] = me.rar[g]; } roamNades = me.nades; roamHp = me.alive ? me.hp : footMaxHp; me.on = false; footMouseFire = footMouseAds = footAdsNow = false; camInit = false; }
static void shdToggle();
namespace marine { static bool on(); static bool carIn(); static V3 skiAt(); static bool carSpot(V3& p, float& yaw); static void takeCar(); static void takeSki(); }   // (3.6.10.38 marine.h; 3.6.10.44 your car)
namespace jet { static bool shoreBy(V3 p, V3& best); static bool toggle(); static bool isRiding(); static void step(float dt); static bool gunOut(); static void holster(); static void stepGun(FootIn in, float dt, bool canFire); }   // (3.6.10.25 jetski.h)
static void footToggle() {
    if (me.on && q2Deep(me.pos) && !br::on) { say("YOUR CAR IS UP ON THE ISLAND", SAY_INFO, 1.2f); return; }
    if (br::on) { br::vehToggle(); return; }   // (Pub Dick's BG: its cars and jetskis, br.h)
    if (state != RACE || W.space) return;   // (no getting out in space)
    if (showdownOn) { shdToggle(); return; }
    if (marine::on()) {   // 3.6.10.38 a water race (or roaming its track after): off at a shore, as on the lake; back on from the water's edge
        if (me.on) {
            if (!me.alive) return;
            // 3.6.10.44 roaming: your car too (by its spot, or where you left it); the nearer of the two if both are close
            V3 cp; float cy; float carD = marine::carIn() ? (player.dead ? 1e9f : flatDist(me.pos, player.pos)) : (exploreMode && marine::carSpot(cp, cy) ? flatDist(me.pos, cp) : 1e9f);
            float skiD = marine::carIn() ? flatDist(me.pos, marine::skiAt()) : (player.dead ? 1e9f : flatDist(me.pos, player.pos));
            if (carD < 3.4f && (skiD >= 10 || carD < skiD)) { marine::takeCar(); tone(640, 0.1f, 0.35f, 2); say("IN YOUR CAR", SAY_COOL, 1.2f); }
            else if (skiD < 10) { marine::takeSki(); tone(640, 0.1f, 0.35f, 2); say("BACK ON THE JETSKI", SAY_COOL, 1.2f); }
            else say(exploreMode ? "GET CLOSER TO THE JETSKI OR YOUR CAR" : "GET CLOSER TO THE JETSKI", SAY_INFO, 1.2f);
            return;
        }
        if (marine::carIn()) {   // (3.6.10.44 out of your car, as anywhere)
            if (!player.dead && player.grounded && fabsf(player.vf) < 4) { footLeaveCar(); tone(420, 0.1f, 0.35f, 2); say("ON FOOT", SAY_INFO, 1.2f); }
            else say("SLOW DOWN TO GET OUT", SAY_INFO, 1.2f);
            return;
        }
        if (player.dead || fabsf(player.vf) > 4 || countdown > 0) { say(countdown > 0 ? "WAIT FOR THE START" : "SLOW DOWN TO GET OFF", SAY_INFO, 1.2f); return; }
        V3 at; if (!jet::shoreBy(player.pos, at)) { say("RIDE TO THE SHORE TO GET OFF", SAY_INFO, 1.4f); return; }
        footLeaveCar(); at = at + norm(V3(at.x - player.pos.x, 0, at.z - player.pos.z)) * 0.8f; me.pos = V3(at.x, W.ground(at.x, at.z, player.pos.y + 4), at.z); me.vel = V3();
        tone(420, 0.1f, 0.35f, 2); char b[80]; snprintf(b, sizeof b, "OFF THE JETSKI  -  %s GETS BACK ON", padUI ? "{DPAD} DOWN" : keyName(binds[B_EXIT][0] ? binds[B_EXIT][0] : binds[B_EXIT][1])); say(b, SAY_INFO, 2);
        return;
    }
    if (jet::toggle()) return;   // (3.6.10.25 on or off the jetski, when it is the nearer)
    if (me.on) {
        if (!me.alive) return;
        if (flatDist(me.pos, player.pos) < 3.4f && !q2Deep(me.pos) && !player.dead) { footEnterCar();   /* (6.6 nor up through the ground into it) */ tone(640, 0.1f, 0.35f, 2); say("BACK IN THE CAR", SAY_COOL, 1.2f); }
        else say("GET CLOSER TO THE CAR", SAY_INFO, 1.2f);
    } else if (!player.dead && player.grounded && fabsf(player.vf) < 4 && countdown <= 0) {
        footLeaveCar(); tone(420, 0.1f, 0.35f, 2);
        char b[80]; snprintf(b, sizeof b, "ON FOOT  -  %s GETS BACK IN", padUI ? "{DPAD} DOWN" : keyName(binds[B_EXIT][0] ? binds[B_EXIT][0] : binds[B_EXIT][1])); say(b, SAY_INFO, 2);
    } else say(countdown > 0 ? "WAIT FOR THE START" : "SLOW DOWN TO GET OUT", SAY_INFO, 1.2f);
}
static void footUnlockCheck(int before) {   // a key was just found: say so if it brought a new gun
    for (int g = 0; g < NGUNS; g++) if (GUNS[g].keys > 0 && before < GUNS[g].keys && totalKeys() >= GUNS[g].keys) { char b[64]; snprintf(b, sizeof b, "NEW WEAPON: %s", GUNS[g].name); say(b, SAY_GOOD, 4); tone(980, 0.2f, 0.4f, 2); }
}
