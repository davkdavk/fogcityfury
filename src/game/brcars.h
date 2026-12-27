// brcars.h - 6.2 the battle royale's cars are solid and can be destroyed (the user: "cars need collision and destruction. blowing
// up a car with someone in needs to eliminate them"). Each has HP health, whoever drives it or nobody. Rounds, blasts, walls and
// one another take it; under a third it smokes, under FIRE it burns and is losing the rest by itself, which is the time to get
// out; at none it blows up like a rocket, kills whoever is in it, hurts people near and sets off the next car. Cars push one
// another about (a parked one slides), and run people over. Online each game keeps the count for the shots it knows of: the one
// whose shot finished it says so in the damage to whoever is in it. Included after br.h; its hooks are declared there.
#pragma once
namespace brc {
static const float FIRE = 60, BURN_RATE = 11, LEN = 1.45f, RAD = 1.12f;   // (LEN: how far the two discs that stand for a car lie from its middle)
static int hurts = 0, blown = 0, aboard = 0, bumps = 0, ranOver = 0, jumped = 0; static float runCD[NSLOT];   // (tests: hits, cars blown up, people killed in them, cars into cars, people run over, bots out of a burning one)
static void reset() { hurts = blown = aboard = bumps = ranOver = jumped = 0; for (float& c : runCD) c = 0; }
static bool isCar(const br::Veh& v) { return v.kind == br::V_CAR && !v.wrecked; }
static void explodeVeh(int k, int by, bool tell = true) {   // tell: this game's doing (else it is only shown)
    br::Veh& v = br::vehs[k]; if (v.wrecked) return; v.wrecked = true; v.hp = 0; blown++; const int in = v.rider; const V3 at = v.p + V3(0, 0.8f, 0);
    { static Car c; c = player; c.pos = v.p; c.yaw = v.yaw; c.type = v.type; c.paint = v.paint; c.vel = V3(); leaveWreck(c); } placedSfx(gsfx::S_GLASS, at, 1.0f);
    if (k == br::myVeh) { v.p = player.pos; v.yaw = player.yaw; br::myVeh = -1; me.on = true; me.pos = v.p + V3(0, 0.3f, 0); me.pos.y = W.ground(me.pos.x, me.pos.z, v.p.y + 2); me.vel = V3(); me.yaw = footYaw = v.yaw; camInit = false; br::hideCar(); }
    else if (in > 0 && in < NSLOT && !fighters[in].remote) { br::brain[in].veh = -1; fighters[in].on = true; fighters[in].pos = v.p; fighters[in].lastPos = v.p; }
    v.rider = -1;
    if (in >= 0 && in < NSLOT && fighters[in].alive) { Fighter& f = fighters[in]; aboard++; if (f.remote) f.on = true; shotGun = -1; if (tell || !f.remote) damageFighter(f, 1000, by == in ? -1 : by, V3(0, 1, 0)); if (!f.alive && !f.remote) gibFighter(f, at - V3(0, 0.8f, 0)); }
    explodeShell(at, by, !tell);
    for (int i = 0; i < 10; i++) spawn(at + V3(gore::rr(-1, 1), gore::rr(0, 1), gore::rr(-1, 1)), V3(gore::rr(-1, 1), gore::rr(1, 3), gore::rr(-1, 1)), gore::rr(1.2f, 2.4f), 0.9f, 2.4f, V3(0.12f, 0.12f, 0.13f), 0.6f, 0, 0.7f);
}
static void hurt(int k, float dmg, int by) {
    if (k < 0 || k >= (int)br::vehs.size() || dmg <= 0 || br::over()) return; br::Veh& v = br::vehs[k]; if (!isCar(v)) return; const bool was = v.hp < FIRE; v.hp -= dmg; hurts++; if (by >= 0) v.hitBy = by; v.hurtT = 3;
    if (!was && v.hp < FIRE) { if (k == br::myVeh) { say("ON FIRE!  GET OUT", SAY_WARN, 2.4f); tone(880, 0.12f, 0.4f, 2); tone(880, 0.12f, 0.4f, 2, 0, 0.25f); } sfx(v.p, 300, 0.5f, 0.5f, 1, 200); }
    if (v.rider > 0 && v.rider < NSLOT && by >= 0 && by != v.rider) { Fighter& f = fighters[v.rider]; f.hitBy = by; f.hitByT = 0; }
}
static void shot(V3 at, float dmg, int by) {   // a round stopped by a car
    int best = -1; float bd = 3.4f; for (int k = 0; k < (int)br::vehs.size(); k++) { if (!isCar(br::vehs[k])) continue; const float d = len(br::vehs[k].p + V3(0, 0.7f, 0) - at); if (d < bd) { bd = d; best = k; } }
    if (best < 0) return; hurt(best, dmg, by); if (by == 0) { hitFlash = 0.15f; dmgNum(at, dmg, 2, 900 + best); }
    for (int i = 0; i < 4; i++) spawn(at, V3(gore::rr(-3, 3), gore::rr(0.5f, 4), gore::rr(-3, 3)), 0.25f, 0.05f, 0, V3(4, 2.8f, 1), 1, 1, -9);
}
static void blast(V3 p, int by) { for (int k = 0; k < (int)br::vehs.size(); k++) { if (!isCar(br::vehs[k])) continue; const float L = len(br::vehs[k].p + V3(0, 0.6f, 0) - p); if (L < 6.5f) hurt(k, L < 2.6f ? 330 : 240 * (1 - (L - 2.6f) / 3.9f), by); } }
static void knock(float d) { if (br::myVeh >= 0) hurt(br::myVeh, d, -1); }   // yours into a wall
static V3 velOf(int k) { const br::Veh& v = br::vehs[k]; if (k == br::myVeh) return player.vel; if (v.rider > 0 && v.rider < NSLOT) { if (fighters[v.rider].remote) return fighters[v.rider].vel; return yawDir(v.yaw) * br::brain[v.rider].carSpd + v.vel; } return v.vel; }
static void push(int k, V3 dv, V3 dp) {   // a knock: its speed changed, and moved apart
    br::Veh& v = br::vehs[k];
    if (k == br::myVeh) { player.vel = player.vel + dv; player.vf = dot(player.vel, yawDir(player.yaw)); V3 q = player.pos + dp, vv; float imp = 0; W.collide(q, vv, 1.2f, imp); player.pos.x = q.x; player.pos.z = q.z; return; }
    if (v.rider > 0 && v.rider < NSLOT) { if (fighters[v.rider].remote) return; const V3 f = yawDir(v.yaw); const float a = dot(dv, f); br::brain[v.rider].carSpd += a; v.vel = v.vel + (dv - f * a); } else v.vel = v.vel + dv;
    V3 q = v.p + dp, vv; float imp = 0; W.collide(q, vv, 1.3f, imp); v.p = V3(q.x, W.ground(q.x, q.z, v.p.y + 1.5f), q.z);
}
// 7.0 (the user: "the car suspension and angle appear stiff when bots are driving"): they were drawn dead level, wheels straight, whatever was under
// them. Each has a body now, as yours does (driving.h): it lies to the ground under its four wheels, squats and dives, leans into a bend, steers its
// front wheels, and takes a kerb on its springs. From how it moves alone, so others' cars online have it too, and nothing in the match hangs on it
struct Body { Car c; V3 last; float lastYaw = 0, still = 0; bool set = false; }; static Body body[64]; static float bodyPitch = 0, bodyRoll = 0, bodyLean = 0, bodySquat = 0, bodySteer = 0;   // (tests: the most of each)
static void ride(int k, float dt) {
    if (k >= 64 || dt <= 1e-5f) return; const br::Veh& v = br::vehs[k]; Body& b = body[k]; Car& c = b.c; const CarSpec& S = SPECS[v.type]; const V3 f = yawDir(v.yaw), sd(cosf(v.yaw), 0, -sinf(v.yaw)); const V3 dp = v.p - b.last; const bool fresh = !b.set || flatDist(v.p, b.last) > 4 || fabsf(dp.y) > 2.5f;
    if (!fresh && len(dp) < 0.002f && fabsf(wrapPi(v.yaw - b.lastYaw)) < 0.0005f) { if ((b.still += dt) > 2) { c.vf = 0; return; } } else b.still = 0;   // (parked and settled)
    const float y2 = v.p.y + 0.5f; float h[4]; for (int w = 0; w < 4; w++) { const float lx = (w & 1 ? 1 : -1) * S.tw, lz = w < 2 ? S.wbF : -S.wbR; h[w] = W.ground(v.p.x + sd.x * lx + f.x * lz, v.p.z + sd.z * lx + f.z * lz, y2); if (h[w] < v.p.y - 1.2f) h[w] = v.p.y - 1.2f; }
    const float tp = atan2f((h[0] + h[1] - h[2] - h[3]) * 0.5f, S.wbF + S.wbR), tr = atan2f((h[1] + h[3] - h[0] - h[2]) * 0.5f, 2 * S.tw);
    if (fresh) { b.set = true; const Car was = c; c = Car(); c.heat = was.heat; c.pitch = tp; c.roll = tr; b.last = v.p; b.lastYaw = v.yaw; }
    else {
        const float went = dot(V3(dp.x, 0, dp.z), f), vf = clampf(went / dt, -40, 60); c.vf += (vf - c.vf) * std::min(1.0f, 12 * dt); const float yr = clampf(wrapPi(v.yaw - b.lastYaw) / dt, -3, 3); c.yawRate += (yr - c.yawRate) * std::min(1.0f, 10 * dt);
        const float jolt = dp.y - went * tanf(c.pitch); if (fabsf(jolt) > 0.03f) c.heave = clampf(c.heave - jolt, -0.2f, 0.14f);   // (up a kerb: the body follows on its springs)
        const float k14 = std::min(1.0f, 14 * dt); c.pitch += (tp - c.pitch) * k14; c.roll += (tr - c.roll) * k14;
        const float la = clampf((c.vf - c.prevVf) / dt, -45, 30); c.prevVf = c.vf; c.accB += (la - c.accB) * std::min(1.0f, 22 * dt); const float sq = clampf(c.accB * 0.0056f, -0.095f, 0.055f), ln = clampf(c.yawRate * c.vf * 0.0040f, -0.16f, 0.16f);
        c.squatV += ((sq - c.squat) * 140 - c.squatV * 12) * dt; c.squat = clampf(c.squat + c.squatV * dt, -0.13f, 0.08f); c.leanV += ((ln - c.lean) * 110 - c.leanV * 10) * dt; c.lean = clampf(c.lean + c.leanV * dt, -0.2f, 0.2f);
        c.heaveV += (-c.heave * 190 - c.heaveV * 13) * dt; c.heave = clampf(c.heave + c.heaveV * dt, -0.2f, 0.14f);
        const float st = fabsf(c.vf) > 0.8f ? clampf(atanf(c.yawRate * (S.wbF + S.wbR) / c.vf) / 0.42f * 1.3f, -1, 1) : c.steer; c.steer += (st - c.steer) * std::min(1.0f, 9 * dt); c.wheelRot = fmodf(c.wheelRot + c.vf / S.wr * dt, 628.3185f); c.braking = v.rider >= 0 && c.accB < -4;
        b.last = v.p; b.lastYaw = v.yaw; }
    float sum = 0; const float kw = fresh ? 1.0f : std::min(1.0f, 18 * dt); for (int w = 0; w < 4; w++) { const float lx = (w & 1 ? 1 : -1) * S.tw, lz = w < 2 ? S.wbF : -S.wbR; c.wy[w] += (clampf(h[w] - (v.p.y + lz * tanf(c.pitch) + lx * tanf(c.roll)), -0.22f, 0.22f) - c.wy[w]) * kw; sum += c.wy[w]; }
    c.ride += (clampf(sum / 4, -0.15f, 0.15f) - c.ride) * kw;
    if (v.rider > 0) { bodyPitch = std::max(bodyPitch, fabsf(c.pitch)); bodyRoll = std::max(bodyRoll, fabsf(c.roll)); bodyLean = std::max(bodyLean, fabsf(c.lean)); bodySquat = std::max(bodySquat, fabsf(c.squat)); bodySteer = std::max(bodySteer, fabsf(c.steer)); }
}
static void rideAll(float dt) { for (int k = 0; k < (int)br::vehs.size() && k < 64; k++) { const br::Veh& v = br::vehs[k]; if (v.kind != br::V_CAR || v.wrecked || k == br::myVeh || (v.rider < 0 && flatDist(v.p, camPos) > 260)) { body[k].set = false; continue; } ride(k, dt); } }
static float cliAt = -1, cliBy = 0;   // (tests: --carhurt S:D: S seconds into the match D of damage to the car you are in)
static void step(float dt) {
    if (cliAt >= 0 && br::matchT >= cliAt && br::myVeh >= 0) { cliAt = -1; hurt(br::myVeh, cliBy, -1); }
    std::vector<br::Veh>& vs = br::vehs; const int N = (int)vs.size(); if (!br::on || br::over()) return; for (float& c : runCD) c = std::max(0.0f, c - dt);
    for (int k = 0; k < N; k++) { br::Veh& v = vs[k]; if (!isCar(v)) continue; v.hurtT = std::max(0.0f, v.hurtT - dt); const bool remote = v.rider > 0 && v.rider < NSLOT && fighters[v.rider].remote;
        if (k != br::myVeh && !remote && len(v.vel) > 0.05f) {   // shoved: it slides, slows, and stops at walls
            const float sp = len(v.vel); v.vel = v.vel * (std::max(0.0f, sp - 7.5f * dt) / sp); V3 q = v.p + v.vel * dt, vv = v.vel; float imp = 0; if (W.HW(q.x, q.z) < 0.4f || !br::overMap(q)) v.vel = V3(); else { if (W.collide(q, vv, 1.35f, imp)) { v.vel = vv * 0.4f; if (imp > 7) hurt(k, (imp - 7) * 5, v.hitBy); } v.p = V3(q.x, W.ground(q.x, q.z, v.p.y + 1.5f), q.z); } v.yaw = wrapPi(v.yaw + v.spin * dt); } v.spin *= expf(-2.5f * dt);
        if (v.hp < FIRE) { v.hp -= BURN_RATE * dt; if (v.rider > 0 && !remote && br::brain[v.rider].veh == k && v.hp < FIRE - 14) { jumped++; br::botCarOut(fighters[v.rider]); } }
        if (v.hp < 110 && !g_noGL && flatDist(v.p, camPos) < 250) { const V3 nose = v.p + yawDir(v.yaw) * 1.5f + V3(0, 0.9f, 0); if (gore::rr(0, 1) < dt * 16) spawn(nose, V3(gore::rr(-0.4f, 0.4f), gore::rr(1, 2), gore::rr(-0.4f, 0.4f)), gore::rr(0.8f, 1.5f), 0.35f, 1.4f, v.hp < FIRE ? V3(0.10f, 0.10f, 0.11f) : V3(0.45f, 0.45f, 0.47f), 0.5f, 0, 0.6f);
            if (v.hp < FIRE && gore::rr(0, 1) < dt * 45) spawn(nose + V3(gore::rr(-0.5f, 0.5f), 0, gore::rr(-0.5f, 0.5f)), V3(0, gore::rr(1, 2.6f), 0), 0.4f, 0.4f, -0.3f, V3(5, 2.0f, 0.4f), 0.9f, 1, 0.5f); }
        if (v.hp <= 0) { explodeVeh(k, v.hitBy); continue; }
        // into another car: two discs each
        for (int j = k + 1; j < N; j++) { br::Veh& o = vs[j]; if (!isCar(o) || fabsf(o.p.x - v.p.x) > 6 || fabsf(o.p.z - v.p.z) > 6 || fabsf(o.p.y - v.p.y) > 2) continue; const V3 fa = yawDir(v.yaw), fb = yawDir(o.yaw); float deep = 0, oa = 0, ob = 0; V3 n;
            for (float a : { -LEN, LEN }) for (float b : { -LEN, LEN }) { V3 d = (v.p + fa * a) - (o.p + fb * b); d.y = 0; const float L = len(d), in = 2 * RAD - L; if (in > deep) { deep = in; n = L > 0.01f ? d * (1 / L) : yawRight(v.yaw); oa = a; ob = b; } }
            if (deep <= 0) continue; const V3 va = velOf(k), vb = velOf(j); const float rel = dot(va - vb, n), J = rel < 0 ? -rel * 0.62f : 0;
            push(k, n * J, n * (deep * 0.52f)); push(j, n * -J, n * (deep * -0.52f)); v.spin = clampf(v.spin + dot(n, yawRight(v.yaw)) * oa * J * 0.10f, -2.5f, 2.5f); o.spin = clampf(o.spin - dot(n, yawRight(o.yaw)) * ob * J * 0.10f, -2.5f, 2.5f);
            if (rel < -4) { bumps++; const float dmg = (-rel - 4) * 5.5f; hurt(k, dmg, o.rider); hurt(j, dmg, v.rider); const V3 at = (v.p + o.p) * 0.5f + V3(0, 0.6f, 0); hear(ws::CRASH, at, std::min(1.0f, -rel / 14)); for (int i = 0; i < 10; i++) spawn(at, V3(gore::rr(-4, 4), gore::rr(1, 5), gore::rr(-4, 4)), 0.35f, 0.08f, 0, V3(4, 2.6f, 0.8f), 1, 1, -8); if (k == br::myVeh || j == br::myVeh) { shake = std::max(shake, std::min(0.8f, -rel / 25)); rumble(std::min(1.0f, -rel / 25), 200); } } }
        // people in its way
        const V3 vel = velOf(k), fw = yawDir(v.yaw), rt = yawRight(v.yaw); const float sp = len(V3(vel.x, 0, vel.z)); if (sp < 5 || remote) continue;
        for (int i = 0; i < br::players; i++) { Fighter& f = fighters[i]; if (!f.on || !f.alive || i == v.rider || br::air(i) || runCD[i] > 0 || br::ally(v.rider, i) || f.rollT > 0.1f) continue; const V3 d = f.pos - v.p; if (fabsf(d.y) > 1.6f || fabsf(dot(d, rt)) > 1.25f || fabsf(dot(d, fw)) > 2.7f || dot(d, vel) < 0) continue;
            runCD[i] = 0.7f; ranOver++; const V3 n = vel * (1 / sp); damageFighter(f, (sp - 3) * 6.5f, v.rider >= 0 ? v.rider : v.hitBy, n); if (!f.remote) f.vel = f.vel + n * std::min(sp, 14.0f) + V3(0, 2, 0); hear(ws::BODY_FALL, f.pos, 1.0f); hurt(k, 6, -1); if (k == br::myVeh) { shake = std::max(shake, 0.25f); rumble(0.5f, 120); } } }
}
static void hud(float Wd, float Hb) {   // the car you are in: its health
    if (br::myVeh < 0 || br::myVeh >= (int)br::vehs.size() || br::vehs[br::myVeh].kind != br::V_CAR) return; const br::Veh& v = br::vehs[br::myVeh]; const float k = clampf(v.hp / br::Veh::HP, 0, 1), w = 300, x = Wd / 2 - w / 2, y = Hb - 118; const bool fire = v.hp < FIRE; const V3 c = fire ? (fmodf(T, 0.3f) < 0.15f ? V3(1, 0.2f, 0.1f) : V3(1, 0.7f, 0.2f)) : k < 0.5f ? V3(1, 0.7f, 0.2f) : V3(0.7f, 0.8f, 0.95f);
    ui.text(x - 12, y - 4, 1.8f, V3(1, 1, 1), fire ? "ON FIRE  -  GET OUT" : "CAR", 2, 1, 0.12f); ui.rect(x - 2, y - 2, w + 4, 12, V3(0, 0, 0), 0.6f); ui.rect(x, y, w * k, 8, c);
}
static void json(FILE* o) { fprintf(o, ",\"brCars\":[%d,%d,%d,%d,%d,%d]", hurts, blown, aboard, bumps, ranOver, jumped); fprintf(o, ",\"carBody\":[%.3f,%.3f,%.3f,%.3f,%.3f]", bodyPitch, bodyRoll, bodyLean, bodySquat, bodySteer); }
}   // namespace brc
