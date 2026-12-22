// car.h - a car as the game drives it, a driver's input, and the hidden keys' shape
// 6.0 out of game.cpp, word for word. Part of the one translation unit: it uses what is included above it (docs/MODULES.md).
#pragma once
static void buildKey(MB& m) {
    V3 w(1, 1, 1); const int N = 12;
    for (int i = 0; i < N; i++) { float a = i * 2 * M_PI / N; m.box(cosf(a) * 0.30f, 0, 0.10f, 0.05f, 0, 0, 0, w, 1, w, 1); }
    m.v.clear(); m.idx.clear();
    for (int i = 0; i < N; i++) {   // bow ring in the XY plane
        float a0 = i * 2 * M_PI / N, a1 = (i + 1) * 2 * M_PI / N;
        for (int k = 0; k < 4; k++) {
            float r0 = (k == 0 || k == 3) ? 0.36f : 0.22f, r1 = (k == 0 || k == 1) ? 0.36f : 0.22f, z0 = (k == 0 || k == 1) ? -0.06f : 0.06f, z1 = (k == 1 || k == 2) ? 0.06f : -0.06f;
            if (k == 0) { r0 = 0.36f; r1 = 0.36f; z0 = -0.06f; z1 = 0.06f; } if (k == 1) { r0 = 0.36f; r1 = 0.22f; z0 = 0.06f; z1 = 0.06f; }
            if (k == 2) { r0 = 0.22f; r1 = 0.22f; z0 = 0.06f; z1 = -0.06f; } if (k == 3) { r0 = 0.22f; r1 = 0.36f; z0 = -0.06f; z1 = -0.06f; }
            m.quad(V3(cosf(a0) * r0, 0.55f + sinf(a0) * r0, z0), V3(cosf(a1) * r0, 0.55f + sinf(a1) * r0, z0), V3(cosf(a1) * r1, 0.55f + sinf(a1) * r1, z1), V3(cosf(a0) * r1, 0.55f + sinf(a0) * r1, z1), w, 1);
        }
    }
    m.abox(V3(0, -0.15f, 0), V3(0.065f, 0.45f, 0.05f), w, 1);
    m.abox(V3(0.15f, -0.50f, 0), V3(0.10f, 0.06f, 0.045f), w, 1); m.abox(V3(0.12f, -0.30f, 0), V3(0.07f, 0.05f, 0.045f), w, 1);
}

struct Car {
    int type = 0, paint = 0; V3 pos, vel; float yaw = 0, pitch = 0, roll = 0, lean = 0, pitchV = 0, steer = 0, wheelRot = 0, vf = 0, slip = 0, yawRate = 0;
    float heave = 0, heaveV = 0, squat = 0, accS = 0, prevVf = 0, droop = 0, slipF = 0, slipR = 0, landT = 0, brakeS = 0, nitro = 1, boost = 0;
    float squatV = 0, leanV = 0, hbK = 0, accB = 0;   // (accB: the push or brake the body feels, quicker than accS)   // 3.6.10.66 the body on springs (it rocks back as the brakes come off); the handbrake's hold on the rear, eased on and off
    bool nitroLock = false; float wy[4] = {}, ride = 0;   // each wheel's suspension travel to reach the ground under it, and the body's share of it (drawing only)
    bool grounded = true, dead = false, sunk = false, braking = false, wheelspin = false, offroad = false, wet = false, afloat = false; float deadT = 0, airT = 0, floatT = 0;   // (3.6.10.23 afloat: the sea carries it; floatT: for how long)
    // AI / race bookkeeping
    float stot = 0, lat = 0, latT = 0, speed = 0, aiTop = 60, progress = 0, finishT = -1; int lap = 0, nextCp = 0;
    bool brOn = false; int brK = 0; float bu = 0, brBase = 0;   // a bot on an alternate route: which one, metres along it, and the lap's start in stot
    float shield = 0;                              // seconds of shield left (any car)
    float aiLatV = 0, aiHead = 0, aiPassT = 0; int aiPassing = -1, aiPassSide = 0;   // 2.9.1 a computer driver: how fast it moves across the road, its nose's angle off the road from that, whom it is going round, which side, and how long it keeps that lane
    float latV = 0, wob = 0, wobV = 0;             // a bot knocked sideways: drift across the road (m/s), and a yaw wobble that springs back
    int botAmmo = 0, botRLap = -99, botSLap = -99, botShields = 0; float botFireCD = 0;   // (2.9.9.15 botShields: one a lap, raised against a rocket)   // a bot's rockets: how many, the lap it last took a crate, time till it may fire
    float hp = 100;   // shot damage on foot: a car with no hp left is wrecked
    mutable float heat = 0, heatT = -1;   // 5.8.1 the engine's warmth, 0 cold to 1 hot, and when it was last reckoned (drawing only: the heat views)
    bool hardKnock = false;   // 2.9.4 a computer driver drifting from a hard knock (it may leave the road), not a nudge
    float hurtShow = 0, offT = 0;   // 2.9.2 a computer driver: seconds its health bar stays up after a knock; how long it has been off the road
};
struct Input { float steer = 0, gas = 0, brake = 0, lean = 0;   /* (3.6.10.32 lean: the jetski rider's weight, -1 back .. 1 forward: left stick up and down, I and K) */ bool hb = false, nitro = false, fire = false, pedal = false; };   // pedal: the throttle came from an analog trigger (part way holds a lower speed)
