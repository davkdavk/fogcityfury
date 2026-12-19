#pragma once
// marine.h - 3.6.10.36 a race on the water: Marine Mayhem (tracks/marine-mayhem.fcft), or any track whose file says
// "water". Part of game.cpp, which includes it after jetski.h and before update.h and scene.h.
//
// Ten racers on jetskis, a race like any other (grid, countdown, laps, places, results): the race's cars are the skis.
// Every ski is a jet::Ski riding jet::ride(), the same physics as yours on Bayside Breaker's lake: the others are not
// slid along the line as computer cars are; a rider steers, throttles, leans and sets up its landings, and its ski does
// the rest, so they jump the swell, carve, wipe out and leave wakes you ride over (each its own wake::trail). Bumps
// between racers (driving.h's car contacts, on the cars that follow the skis) are pushes on the skis.
//
// Yours (jet::mine, wake trail 0) takes the race's controls; player (the Car) follows it each step, so the laps,
// checkpoints, places, the chase camera and the speedometer go on as they do for a car. A respawn (BACK ON TRACK)
// moves the car, and the ski goes where the car went. ai[k]'s ski is skis[k] (trail k + 1).
namespace marine {
// 3.6.10.41 the 360: each step a water race takes, logged the first time it is taken (Marine Mayhem locked it up)
#ifdef FCF_GFX_XSDK
#define MM_ONCE(what) do { static bool said = false; if (!said) { said = true; xsdk_log_write("marine: %s", what); } } while (0)
#else
#define MM_ONCE(what) do {} while (0)
#endif
static bool on() { State st = viewState(); return W.def && W.def->water && !W.space && (st == RACE || st == RESULTS || st == TITLE || st == PAUSED); }   // (3.6.10.38 paused too: the skis stay skis)
// 3.6.10.38 your own car, parked on the shore nearest the start: shown on the menus (not on the seabed under the grid)
// and left there through the race while you ride. The nearest dry ground to the start line, a few metres up the bank,
// on ground level enough to park on; worked out once a track.
static const void* parkDef = nullptr; static int parkN = -1; static V3 parkP; static float parkYaw = 0; static bool parkHave = false, drawingParked = false;
static bool parked(V3& p, float& yaw) {
    if (!W.def || !W.def->water || W.space || W.n == 0) return false;
    if (parkDef != W.def || parkN != W.n) { parkDef = W.def; parkN = W.n; parkHave = W.parkSpot(parkP, parkYaw); if (parkHave) parkP.y = W.ground(parkP.x, parkP.z, 60); }   // (3.6.10.39 world.h: the build keeps trees off it)
    p = parkP; yaw = parkYaw; return parkHave;
}
// the car stood there: its wheels on the ground under them (3.6.10.39: it sat level over the slope, wheels in the air)
static bool parkCar(Car& c) {
    V3 p; float yaw; if (!parked(p, yaw)) return false; const CarSpec& S = SPECS[c.type];
    V3 f(sinf(yaw), 0, cosf(yaw)), sd(cosf(yaw), 0, -sinf(yaw)); auto G = [&](float lx, float lz) { return W.ground(p.x + sd.x * lx + f.x * lz, p.z + sd.z * lx + f.z * lz, 60); };
    float fl = G(S.tw, S.wbF), fr = G(-S.tw, S.wbF), rl = G(S.tw, -S.wbR), rr = G(-S.tw, -S.wbR);
    c.pitch = atan2f((fl + fr - rl - rr) / 2, S.wbF + S.wbR); c.roll = atan2f((fl + rl - fr - rr) / 2, 2 * S.tw);
    float mid = (fl + fr + rl + rr) / 4 - tanf(c.pitch) * (S.wbF - S.wbR) / 2;   // (the car's origin is not midway between its axles)
    c.pos = V3(p.x, mid, p.z); c.yaw = yaw; c.vel = V3(); c.heave = c.ride = c.squat = c.lean = c.squatV = c.leanV = 0; for (float& w : c.wy) w = 0;
    return true;
}
// (tests) how far its wheels' feet are from the ground under them, the worst of the four (m)
static float parkGap(const Car& c) {
    const CarSpec& S = SPECS[c.type]; M4 M = mul(translate(c.pos), mul(rotY(c.yaw), mul(rotX(-c.pitch), rotZ(c.roll)))); float worst = 0;
    for (int w = 0; w < 4; w++) { V3 q = xfP(M, V3((w & 1 ? 1 : -1) * S.tw, 0, w < 2 ? S.wbF : -S.wbR)); worst = std::max(worst, fabsf(q.y - W.ground(q.x, q.z, 60))); }
    return worst;
}
static jet::Ski skis[NAI];
static float lastLat[NAI], lastSpeed[NAI], stuckT[NAI]; static bool wasDead[NAI];
static bool held[NAI + 1];   // (on the grid: held at its box, bobbing; [NAI] is yours)
static V3 gridAt[NAI + 1]; static float gridYaw[NAI + 1];
static Fighter riders[NAI + 1];   // drawn sat on them ([NAI]: you)
static int respawns = 0;   // (tests: computer riders put back on the line, stuck or lost)

static float waterY(float x, float z) { return seaY(x, z, T, W.seaAmp(x, z)); }
// a ski put down on the water there, at rest (its wake and its kind kept)
static void put(jet::Ski& s, V3 p, float yaw) {
    int tr = s.trail, sp = s.spec; bool m = s.mine; s = jet::Ski(); s.trail = tr; s.spec = sp; s.mine = m;
    s.pos = V3(p.x, waterY(p.x, p.z) - 0.15f, p.z); s.yaw = yaw;
}
// the rider's bars and the bumps under the seat (what jet::step does for yours on the lake)
static void riderFeel(jet::Ski& s, const Input& in, float dt) {
    s.steerS += (in.steer - s.steerS) * (1 - expf(-7 * dt)); float acc = dt > 0 ? (s.vy - s.lastVy) / dt : 0; s.lastVy = s.vy;
    s.bumpS += (clampf(acc / 25.0f, -1, 1) - s.bumpS) * (1 - expf(-12 * dt)); s.bumpS *= expf(-3 * dt);
}
// the car follows its ski
static void mirror(Car& c, const jet::Ski& s, const Input& in) {
    c.pos = s.pos; c.vel = s.vel; c.yaw = s.yaw; c.vf = c.speed = s.vf; c.pitch = s.pitch; c.roll = s.roll; c.lean = 0; c.boost = s.boostT;
    c.grounded = true; c.wet = false; c.steer = in.steer; c.braking = in.brake > 0.1f && s.vf > 1; c.yawRate = s.yawRate;
}
// the grid: each ski held at its car's box until the start (bobbing on the swell), its kind from the car's
static void hold(int k, jet::Ski& s, const Car& c, bool go) {
    if (!go) {
        if (!held[k] || flatDist(c.pos, gridAt[k]) > 0.5f) { held[k] = true; gridAt[k] = c.pos; gridYaw[k] = c.yaw; put(s, c.pos, c.yaw); if (k == NAI) { wake::clear(); jet::hull::loadCfg(); resetCar(); } }   // (yours on the grid: a new race; models/jetski.cfg read again)
        s.pos.x = gridAt[k].x; s.pos.z = gridAt[k].z; s.vel = V3(0, s.vel.y, 0); s.yaw = gridYaw[k]; s.yawRate = 0;
    } else held[k] = false;
}

// ---- 3.6.10.44 roaming a water track: your car, to drive. Off the ski at a shore, walk to it, the exit key: you drive it
// (the ski left floating where it was); out of it and back to the ski the same way. inCar: the player Car is your car,
// not the ski's stand-in. Where you left the car, if you have, else its spot by the start ----
static bool inCar = false, carLeft = false; static Car leftCar;
static bool onSki() { return on() && !inCar; }
static bool carIn() { return inCar; } static V3 skiAt() { return jet::mine.pos; }
static void resetCar() { inCar = carLeft = false; }
static bool drivingCar() { return inCar; }   // (3.6.10.52 driving.h respawn: your car goes back to its spot on the beach)
static bool carSpot(V3& p, float& yaw) { if (carLeft) { p = leftCar.pos; yaw = leftCar.yaw; return true; } return parked(p, yaw); }
static void takeCar() {   // (on foot by it)
    if (!inCar) {
        inCar = true;
        if (carLeft) { player.pos = leftCar.pos; player.yaw = leftCar.yaw; player.pitch = leftCar.pitch; player.roll = leftCar.roll; }
        else parkCar(player);
        player.vel = V3(); player.vf = player.speed = 0; player.yawRate = 0; player.steer = 0; player.boost = 0; player.grounded = true; carLeft = false;
    }
    footEnterCar();
}
static void takeSki() {   // (on foot by it)
    if (inCar) {
        leftCar = player; carLeft = true; inCar = false;
        const jet::Ski& s = jet::mine; player.pos = s.pos; player.yaw = s.yaw; player.vel = s.vel; player.vf = player.speed = s.vf;
    }
    footEnterCar();
}
static float cliFootT = -1, cliFootX = 0, cliFootZ = 0;   // (tests: --footto T X Z, you on foot moved there at T)
static void cliFootTo() { if (cliFootT >= 0 && T >= cliFootT && me.on) { me.pos = V3(cliFootX, W.ground(cliFootX, cliFootZ, W.H(cliFootX, cliFootZ) + 1.0f), cliFootZ); me.vel = V3(); cliFootT = -1; } }   // (3.9.4 on the ground, not on a rooftop boardwalk over it)
static void idleSki(float dt) { jet::ride(jet::mine, Input(), dt, true); }   // (yours, left floating while you drive or walk)

// ---- yours: the race's controls ride it; the car follows ----
static void stepPlayer(const Input& in0, float dt, bool go) {
    MM_ONCE("stepPlayer: loading the licensed model"); jet::loadLicensed();   // (your jetski model, if you have it: models/, once)
    MM_ONCE("stepPlayer: the model done");
    jet::Ski& s = jet::mine; s.trail = 0; s.spec = player.type % jet::NSKIS;
    if (!held[NAI] || go) {   // what happened to the car since: put back on the line (far), or knocked by another racer (near)
        float d = flatDist(player.pos, s.pos);
        if (d > 6) put(s, player.pos, player.yaw);
        else if (d > 0.001f) { s.pos.x = player.pos.x; s.pos.z = player.pos.z; }
        s.vel.x = player.vel.x; s.vel.z = player.vel.z;
    }
    if (player.dead) { player.deadT -= dt; if (player.deadT <= 0) { respawn(player); put(s, player.pos, player.yaw); } return; }
    Input in = in0;
    {   // boost from the car's nitro tank, as a car's
        bool want = in.nitro && !player.nitroLock && player.nitro > 0 && in.gas > 0.2f && go;
        if (want) { player.nitro -= dt / NITRO_TANK; if (player.nitro <= 0) { player.nitro = 0; player.nitroLock = true; } }
        else { player.nitro = std::min(1.0f, player.nitro + dt / (NITRO_REFILL * nitroMul)); if (!in.nitro && player.nitro > NITRO_ARM) player.nitroLock = false; }
        in.nitro = want;
    }
    if (!go) { in.gas = 0; in.nitro = false; }
    jet::ride(s, in, dt, true); hold(NAI, s, player, go); riderFeel(s, in, dt);
    mirror(player, s, in);
}

// ---- a computer rider: it rides its ski as you do ----
static void stepAI(Car& c, float dt, bool go, float playerProg) {
    int k = (int)(&c - ai); if (k < 0 || k >= NAI) return; MM_ONCE("stepAI: first rider"); jet::Ski& s = skis[k]; s.trail = 1 + k;
    {   // 3.6.10.45 a computer rider steps at 60 Hz (30 when it's 70 m from you), not at every 120 Hz substep: on the 360 the
        // nine of them were 40 ms a frame, and more substeps a slower frame made it slower still
        static float acc[NAI] = {}; acc[k] += dt; float every = flatDist(s.pos, jet::mine.pos) > 70 ? 1 / 30.0f : 1 / 60.0f;
        if (acc[k] < every * 0.999f && !(flatDist(c.pos, s.pos) > 6)) return;
        dt = std::min(acc[k], 0.05f); acc[k] = 0;
    }
    jet::wakeFar[s.trail] = flatDist(s.pos, jet::mine.pos) > 70;   // 3.6.10.42 (jetski.h surfaceFor) far off: no wakes felt
    s.spec = (k * 3 + 1) % jet::NSKIS;   // (3.6.10.44 back: a comment had swallowed it, every rider on the same ski)
    const int n = W.n;
    if (flatDist(c.pos, s.pos) > 6 && !c.dead) { put(s, c.pos, c.yaw); lastLat[k] = c.lat; lastSpeed[k] = c.speed; }   // (a new race: onto the grid)
    if (c.dead) { wasDead[k] = true; return; }   // (wrecked: gone till it comes back, driving.h)
    if (wasDead[k]) { wasDead[k] = false; V3 p; float y; W.at(c.stot, c.lat, p, y); put(s, p, y); lastLat[k] = c.lat; }
    {   // knocked by another racer (driving.h moved the car across the line and gave it a sideways speed): onto the ski
        V3 lf(cosf(c.yaw), 0, -sinf(c.yaw)), fw(sinf(c.yaw), 0, cosf(c.yaw));
        float shove = c.lat - lastLat[k]; if (fabsf(shove) > 0.001f && fabsf(shove) < 4) s.pos = s.pos + lf * shove;
        if (c.latV != 0) s.vel = s.vel + lf * c.latV; s.vel = s.vel + fw * clampf(c.speed - lastSpeed[k], -6, 6);
        c.latV = 0; c.hardKnock = false; c.wob = c.wobV = 0;
    }
    // where it is: the line's nearest point, searched just behind and ahead of the last
    { int i0 = (int)floorf(c.stot), best = 0; float bd = 1e18f;
      for (int j = -20; j <= 60; j++) { const TS& t = W.ts[((i0 + j) % n + n) % n]; float dx = s.pos.x - t.x, dz = s.pos.z - t.z, d = dx * dx + dz * dz; if (d < bd) { bd = d; best = j; } }
      const TS& t = W.ts[((i0 + best) % n + n) % n]; float dx = s.pos.x - t.x, dz = s.pos.z - t.z;
      c.stot = (float)(i0 + best) + clampf(dx * t.tx + dz * t.tz, -0.5f, 0.5f); c.lat = dx * t.tz - dz * t.tx; }
    // how fast: the bends ahead, its ski's top speed, the field's pace (and a little catching up or holding back)
    int i = ((int)floorf(c.stot) % n + n) % n; float mc = 0; for (int q = 6; q < 90; q += 6) mc = std::max(mc, W.ts[(i + q) % n].curv);
    const jet::SkiSpec& SS = jet::SKIS[s.spec];
    float tgt = std::min(24 * SS.top * (0.99f - 0.012f * k), sqrtf(15.0f / std::max(mc, 1e-4f)));
    tgt *= clampf(1 + (playerProg - c.stot) * 0.0007f, 0.92f, 1.08f) * AI_PACE[std::max(0, std::min(2, optAI))] * aiLevelNow();   // (5.5.0)
    if (c.finishT >= 0) tgt = 12;
    // its line across the water: a lane now and then, round a slower racer close ahead on the side with room
    if (grng.f() < dt * 0.25f) c.latT = grng.r(-4.5f, 4.5f);
    for (int t = 0; t <= NAI; t++) {
        const Car* o = t == NAI ? &player : t == k ? nullptr : &ai[t]; if (!o || o->dead) continue;
        float os = t == NAI ? playerProg : o->stot, gap = os - c.stot; if (gap < 2 || gap > 18) continue;
        float ol = t == NAI ? clampf((o->pos.x - W.ts[((int)floorf(os) % n + n) % n].x) * W.ts[((int)floorf(os) % n + n) % n].tz - (o->pos.z - W.ts[((int)floorf(os) % n + n) % n].z) * W.ts[((int)floorf(os) % n + n) % n].tx, -12, 12) : o->lat;
        if (fabsf(ol - c.latT) < 3) c.latT = ol + (ol > 0 ? -3.6f : 3.6f);
    }
    c.latT = clampf(c.latT, -(ROADW - 1.5f), ROADW - 1.5f);
    // steer for a point ahead on its line; throttle to its speed; weight forward into a hard turn; in the air, the nose
    // to the water's slope below for a flat landing (each rider a little better or worse at it)
    Input in;
    if (go) {
        V3 p; float y; W.at(c.stot + 8 + 0.55f * fabsf(s.vf), c.latT, p, y);
        float err = wrapPi(atan2f(p.x - s.pos.x, p.z - s.pos.z) - s.yaw);
        in.steer = clampf(err * 2.4f - s.yawRate * 0.3f, -1, 1);
        in.gas = s.vf < tgt ? 1.0f : clampf(1 - (s.vf - tgt) * 0.4f, 0, 1); in.brake = s.vf > tgt + 5 ? 0.6f : 0;
        if (!s.inAir) in.lean = clampf(fabsf(err) * 1.6f - 0.25f, 0, 1);
        else { const float w = 6, skill = 0.75f + 0.05f * (k % 6); float wp = jet::waterPitch(s);
            in.lean = clampf(((s.pitch - wp) * w * w * skill + s.pitchRate * 2 * w + jet::hull::AIR_NOSE) / jet::hull::AIR_LEAN, -1, 1); }
        bool straight = mc < 0.004f && c.finishT < 0;   // (boost on the straights, from its own tank)
        bool want = straight && c.nitro > 0.35f && !c.nitroLock && s.vf > 12;
        if (want) { c.nitro -= dt / NITRO_TANK; if (c.nitro <= 0) { c.nitro = 0; c.nitroLock = true; } } else { c.nitro = std::min(1.0f, c.nitro + dt / NITRO_REFILL); if (c.nitro > NITRO_ARM) c.nitroLock = false; }
        in.nitro = want;
    }
    jet::ride(s, in, dt, true); hold(k, s, c, go); riderFeel(s, in, dt);
    // stuck on a shore, or lost well off the line: put back on it
    if (go && c.finishT < 0) {
        stuckT[k] = fabsf(s.vf) < 2 && s.wipeT <= 0 ? stuckT[k] + dt : 0;
        if (stuckT[k] > 3 || fabsf(c.lat) > 45) { V3 p; float y; W.at(c.stot + 4, 0, p, y); put(s, p, y); c.lat = c.latT = 0; stuckT[k] = 0; respawns++; }
    }
    mirror(c, s, in); c.progress = c.stot; lastLat[k] = c.lat; lastSpeed[k] = c.speed;
}

// ---- drawing: the ski for a racer's car, and its rider ----
static const jet::Ski* skiOf(const Car& c) { if (&c == &player) return inCar ? nullptr : &jet::mine; if (&c >= ai && &c < ai + NAI) return &skis[&c - ai]; return nullptr; }
static void drawSki(const Car& c, Prog& p, bool lit) {
    const jet::Ski* s = skiOf(c); if (!s || c.dead) return;
    if (!jet::meshBuilt) { MM_ONCE("drawSki: building the jetski mesh"); jet::buildMesh(); MM_ONCE("drawSki: mesh built"); }
    if (lit) { p.v3("uPaint", PAINTS[c.paint]); p.f1("uChrome", 0); p.f1("uBrake", 0); }
    p.m4("uModel", mul(mul(mul(translate(jet::shownAt(*s)), rotY(s->yaw)), rotX(-s->pitch)), rotZ(s->roll))); MM_ONCE("drawSki: first draw");
    bool lo = jet::fromLicensed && s != &jet::mine && flatDist(s->pos, camPos) > jet::LO_FROM;   // 3.6.10.42 far off: the game's own model (a 360's frame rate)
    (lo ? jet::meshLo : jet::mesh).draw(); (lo ? jet::loDrawn : jet::hiDrawn)++; MM_ONCE("drawSki: first draw done");
}
// 3.6.10.38 a rider is drawn only on a ski that is: the others' while the field is shown (not when you roam on after the
// race, when their skis are gone: they were left sat in the air), yours while you're on it
// 3.6.10.44 your ski, drawn where you left it while you're in the car
static void drawMine(Prog& p, bool lit) {
    if (!inCar || !on()) return; const jet::Ski& s = jet::mine; if (!jet::meshBuilt) jet::buildMesh();
    if (lit) { p.v3("uPaint", PAINTS[player.paint]); p.f1("uChrome", 0); p.f1("uBrake", 0); }
    p.m4("uModel", mul(mul(mul(translate(jet::shownAt(s)), rotY(s.yaw)), rotX(-s.pitch)), rotZ(s.roll))); jet::mesh.draw();
}
static bool riderShown(int k) { const Car& c = k == NAI ? player : ai[k]; return on() && !c.dead && (k < NAI ? ::showAI() : !me.on && !inCar); }
static int ridersShown() { int n = 0; for (int k = 0; k <= NAI; k++) n += riderShown(k); return n; }
static void drawRiders(Prog& p, bool lit) {
    if (!on()) return;
    for (int k = 0; k <= NAI; k++) {
        const Car& c = k == NAI ? player : ai[k]; const jet::Ski& s = k == NAI ? jet::mine : skis[k];
        if (!riderShown(k)) continue;
        Fighter& f = riders[k]; f.on = true; f.alive = true; f.bot = k < NAI; f.id = k; f.paint = c.paint; f.gun = G_FISTS; f.riding = true; f.rideGun = false;
        M4 b = mul(mul(mul(translate(jet::shownAt(s)), rotY(s.yaw)), rotX(-s.pitch)), rotZ(s.roll)); V3 seat = xfP(b, V3(0, jet::SEAT_Y, jet::SEAT_Z));
        f.pos = seat - V3(0, RIDE_HIP, 0); f.vel = V3(); f.yaw = s.yaw; f.crouch = false; f.crouchK = clampf(s.gasS, 0, 1); f.slideK = 0; f.run = 0;
        f.rideRoll = s.roll * 1.5f; f.ridePitch = s.pitch; f.rideSteer = s.steerS; f.rideBump = s.bumpS;
        MM_ONCE("drawRiders: first rider"); drawFighter(p, f, lit, NSLOT + 4 + k); MM_ONCE("drawRiders: first rider done");
    }
}
// the course on the water: buoys along both edges of the line (red on the left, yellow on the right, as on the lake's
// course), bobbing on the swell, and the floating start gate on the line
static const float BUOY_EVERY = 22, BUOY_OUT = ROADW + 2;
static void drawCourse(Prog& p, bool lit) {
    if (!on() || W.n == 0) return; if (!jet::course::meshes) { MM_ONCE("drawCourse: building the buoys"); jet::course::buildMeshes(); MM_ONCE("drawCourse: buoys built"); } (void)lit; p.v3("uPaint", V3(1, 1, 1));
    for (int i = 0; i < W.n; i += (int)BUOY_EVERY) {
        const TS& t = W.ts[i]; V3 left(t.tz, 0, -t.tx);
        for (int sd = 0; sd < 2; sd++) {
            V3 b = V3(t.x, 0, t.z) + left * (sd ? -BUOY_OUT : BUOY_OUT); if (flatDist(b, camPos) > 450) continue;
            p.m4("uModel", mul(translate(V3(b.x, waterY(b.x, b.z), b.z)), rotZ(0.06f * sinf(T * 1.3f + i)))); jet::course::mBuoy[sd].draw();
        }
    }
    for (const Ramp& r : W.ramps) if (r.sea) for (int e = -1; e <= 1; e += 2) {   // 3.6.10.52 a jump under the sea: a yellow buoy each side of its lip, so you can see where to aim
        V3 b(r.x + r.sa * r.len + r.ca * (r.hw + 0.9f) * e, 0, r.z + r.ca * r.len - r.sa * (r.hw + 0.9f) * e); if (flatDist(b, camPos) > 450) continue;
        p.m4("uModel", mul(translate(V3(b.x, waterY(b.x, b.z), b.z)), rotZ(0.06f * sinf(T * 1.7f + e)))); jet::course::mBuoy[1].draw(); }
    const TS& a = W.ts[0]; p.m4("uModel", mul(translate(V3(a.x, waterY(a.x, a.z), a.z)), rotY(atan2f(a.tx, a.tz)))); jet::course::mGate.draw();
}
// the engine notes: yours and the near ones', a jetski's
static void sound(eng::In& e) {
    if (!onSki() || state == TITLE) return; const jet::Ski& s = jet::mine;
    e.type = 4; e.rpm = clampf(0.16f + 0.50f * s.gasS + 0.28f * clampf(fabsf(s.vf) / 25, 0, 1) + (s.inAir ? 0.18f * s.gasS : 0) + 0.06f * s.boostT, 0.12f, 1.0f); e.load = clampf(s.gasS, 0, 1); e.boost = s.boostT;
}
static void soundOf(const Car& c, eng::In& o) {
    const jet::Ski* s = skiOf(c); if (!on() || !s) return;
    o.type = 4; o.rpm = clampf(0.16f + 0.50f * s->gasS + 0.28f * clampf(fabsf(s->vf) / 25, 0, 1) + (s->inAir ? 0.18f * s->gasS : 0), 0.12f, 1.0f); o.load = clampf(s->gasS, 0, 1);
}
// (tests) the computer riders' air, landings and wipeouts, all together
static void aiTotals(int& airs, int& landings, int& clean, int& wipeouts, float& maxAir, float& top) {
    airs = landings = clean = wipeouts = 0; maxAir = top = 0;
    for (const jet::Ski& s : skis) { airs += s.airs; landings += s.landings; clean += s.cleanLandings; wipeouts += s.wipeouts; maxAir = std::max(maxAir, s.maxAirT); top = std::max(top, s.topSpeed); }
}
}   // namespace marine
