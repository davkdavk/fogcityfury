// eyeball.h - the Eye (the model: Eyeball Nate, models/eyeball/README.md). Since 6.5 it is the base's watcher (the user: "Free
// roam needs the eyeball taken out ... The bunkers needs an eyeball that sees you and spawns warden minis"): one hangs in the room
// with the sniper rifle (basewatch.h chooses where), sweeping slowly round. It sees what is before it (FOV) with nothing in the
// way: then it stares, a red beam and a climbing tone, and a full stare sounds the alarm, which brings mini Wardens. Out of its
// sight the stare fades. Shoot it (the pupil three times as much) or blow it up; another opens its eye REOPEN seconds later.
// It had come up out of the ground in free roam from 2.9.9.24 to 6.4.1. Writhing is done on the CPU, near the camera.
#include "../data/model_eyeball.h"
namespace eyes {

enum St { RISE, LOOK, SINK };
static float& STARE_R = cv::f("eye_range", 60, 1, 300, "how far the Eye sees, metres"); static float& STARE_T = cv::f("eye_stare_time", 2.2f, 0.1f, 60, "seconds in its sight before the alarm"); static float& HP = cv::f("eye_health", 140, 1, 5000, "what it takes to blind it"); static float& REOPEN = cv::f("eye_reopen", 75, 1, 3600, "seconds till another opens"); static const float SIZE = 2.1f, EYE_R = 0.80f, PUPIL_R = 0.38f, FOV = 0.35f;   // (SIZE: its tentacles' reach, metres; FOV: the cosine of half its view)
struct Eye { V3 p; float yaw = 0, t = 0, life = 12, bob = 0, seed = 0; int st = RISE; float growlT = 0, stare = 0, hp = HP, beepT = 0, hurtT = 0; bool warned = false; float floor = 0, calm = 0, sweep = 1; };   // (calm: seconds before it can sound the alarm again)
static std::vector<Eye> eyes;
static Rng r;
static float nextT = 0; static bool posted = false; static V3 postAt; static float postFloor = 0;
static int cliShots = 0; static float cliShotT = 0;   // --eyeshots (tests)
static int made = 0, popped = 0, bumped = 0, growls = 0, marks = 0, blinded = 0, sent = 0, forTrack = -999; static float stareMax = 0;   // test metrics
static Mesh still; static std::vector<Mesh> moving; static std::vector<float> doneAt; static std::vector<Vtx> base, scratch; static std::vector<uint32_t> idx;

static void reset() { eyes.clear(); nextT = 0; posted = false; made = popped = bumped = growls = marks = blinded = sent = 0; stareMax = 0; r.s = 0x27d4eb2fu ^ (unsigned)(W.def ? W.def->seed * 2654435761u : 9u); }
static void post(V3 at, float floor) { reset(); posted = true; postAt = at; postFloor = floor; }
static bool cliOff = false;   // (--noeyes)
static bool active() { return !cliOff && posted && exploreMode && state == RACE && !W.space && !nc.on && !netRace && !showdownOn; }
static bool watching() { return active() && me.on && me.alive && q2In; }
static void growl(V3 at, float big) {   // two square waves a few Hz apart (their beating is the rumble) over low, rough noise
    growls++; float d = r.r(0.9f, 1.4f) * big;
    sfx(at, 68 + r.r(-4, 4), d, 0.55f, 2, -18); sfx(at, 73 + r.r(-4, 4), d, 0.45f, 2, -22); sfx(at, 420, d * 0.9f, 0.6f, 1, -200); sfx(at, 140, d * 0.5f, 0.35f, 2, -60, d * 0.35f);
}
static void sinkAway(Eye& e) { if (e.st != SINK) { e.st = SINK; e.t = 0; e.stare = 0; nextT = REOPEN; } }
// a rocket's blast (minis.h blastMinis): pops any it reaches
static void blastAt(V3 at, float rad) {
    for (int i = (int)eyes.size() - 1; i >= 0; i--) { Eye& e = eyes[i]; if (e.st == SINK) continue; V3 c = e.p + V3(0, e.bob, 0);
        if (len(c - at) < rad + SIZE * 0.6f) { for (int k = 0; k < 30; k++) { V3 d = norm(V3(r.r(-1, 1), r.r(-0.3f, 1), r.r(-1, 1))); spawn(c, d * r.r(3, 10), r.r(0.6f, 1.4f), r.r(0.3f, 0.7f), 0.4f, k % 3 ? V3(0.55f, 0.12f, 0.12f) : V3(0.9f, 0.5f, 0.1f), 0.85f, 0, -3); }
            sfx(c, 90, 0.5f, 0.8f, 1, -60); sfx(c, 300, 0.25f, 0.5f, 2, -250); say("THE EYE IS POPPED!", SAY_GOOD, 1.4f); popped++; nextT = REOPEN; eyes.erase(eyes.begin() + i); } }
}
static V3 centre(const Eye& e) { return e.p + V3(0, e.bob, 0); }
static V3 pupil(const Eye& e) { return centre(e) + V3(sinf(e.yaw), 0, cosf(e.yaw)) * (EYE_R * 0.85f); }   // (the eye looks along its yaw)
static V3 you() { return me.on ? me.pos + V3(0, 1.5f, 0) : player.pos + V3(0, 1.0f, 0); }
// a bullet along o + d*t (t < maxT): the first eye it meets; pupil: whether it hit the pupil
static bool hitLine(V3 o, V3 d, float maxT, float& t, int& k, bool& pup) {
    bool hit = false;
    for (int i = 0; i < (int)eyes.size(); i++) { const Eye& e = eyes[i]; if (e.st == SINK) continue; V3 q = centre(e) - o; float tt = dot(q, d);
        if (tt < 0 || tt > maxT) continue; if (len(q - d * tt) < EYE_R) { float t0 = tt - sqrtf(std::max(0.0f, EYE_R * EYE_R - dot(q - d * tt, q - d * tt))); if (!hit || t0 < t) { t = std::max(0.0f, t0); k = i; hit = true; } } }
    if (hit) { V3 pq = pupil(eyes[k]) - o; float pt = dot(pq, d); pup = pt > 0 && len(pq - d * pt) < PUPIL_R; }
    return hit;
}
// a bullet in: its stare broken a little; at no HP left, blinded
static void hurt(int k, float dmg, bool pup, bool mine) {
    if (k < 0 || k >= (int)eyes.size()) return; Eye& e = eyes[k]; if (e.st == SINK) return;
    float d = dmg * (pup ? 3.0f : 1.0f); e.hp -= d; e.hurtT = 0.15f; e.stare = std::max(0.0f, e.stare - (pup ? 0.6f : 0.15f));
    V3 c = pup ? pupil(e) : centre(e); for (int i = 0; i < (pup ? 10 : 4); i++) spawn(c, V3(r.r(-3, 3), r.r(0, 4), r.r(-3, 3)), 0.4f, 0.09f, 0.3f, V3(0.6f, 0.05f, 0.05f), 1, 1, -9);
    if (mine) { hitFlash = 0.2f; if (pup) tone(2600, 0.05f, 0.3f, 2, 600); }
    if (mine) e.yaw += wrapPi(atan2f(you().x - e.p.x, you().z - e.p.z) - e.yaw) * 0.35f;
    if (e.hp > 0) { if (pup) growl(e.p, 0.7f); return; }
    blinded++; growl(e.p, 1.6f); sfx(c, 1400, 0.9f, 0.5f, 2, -1100);   // (a scream falling away)
    for (int i = 0; i < 40; i++) spawn(c, V3(r.r(-5, 5), r.r(0, 7), r.r(-5, 5)), 1.0f, 0.12f, 0.5f, V3(0.7f, 0.08f, 0.06f), 1, 1, -9);
    if (me.on) { me.nades += 2; int g = me.gun; if (MAG[g].size && GUNS[g].clip) me.ammo[g] += MAG[g].size; say("THE EYE IS BLINDED!  +2 GRENADES, +1 MAGAZINE", SAY_GOOD, 2.2f); }
    else { ammo = std::min(ammo + 1, rocketCap()); say("THE EYE IS BLINDED!  +1 ROCKET", SAY_GOOD, 2.2f); }
    e.stare = 0; sinkAway(e);
}
// the stare filled: the alarm (basewatch.h: every guard after you, and more of them in)
static int alarm(V3 from);
static void mark(Eye& e) { marks++; e.stare = 0; e.warned = false; e.calm = 22; growl(e.p, 1.8f); shake = std::max(shake, 0.25f); for (int k = 0; k < 6; k++) { tone(740, 0.22f, 0.40f, 2, 0, k * 0.5f); tone(520, 0.22f, 0.40f, 2, 0, k * 0.5f + 0.25f); }
    say("INTRUDER ALARM!", SAY_WARN, 2.4f); sent += alarm(e.p); }
static int count() { int n = 0; for (const Eye& e : eyes) if (e.st != SINK) n++; return n; }
static V3 posOf(int k) { int n = 0; for (const Eye& e : eyes) if (e.st != SINK && n++ == k) return e.p + V3(0, e.bob, 0); return V3(); }

static void step(float dt) {
    if (!active()) { if (!eyes.empty()) eyes.clear(); return; }
    if (eyes.empty() && (nextT -= dt) <= 0) { Eye e; e.p = V3(postAt.x, postFloor + 0.4f, postAt.z); e.floor = postFloor; e.seed = r.r(0, 100); e.yaw = r.r(-3.1f, 3.1f); eyes.push_back(e); made++; }
    for (int i = (int)eyes.size() - 1; i >= 0; i--) {
        Eye& e = eyes[i]; e.t += dt; e.bob = sinf(e.t * 1.3f + e.seed) * 0.12f; e.hurtT = std::max(0.0f, e.hurtT - dt); e.calm = std::max(0.0f, e.calm - dt);
        if (e.st == RISE) { const float u = smooth(0, 1.8f, e.t); e.p.y = postFloor + 0.4f + (postAt.y - postFloor - 0.4f) * u; if (e.t >= 1.8f) { e.st = LOOK; e.t = 0; } continue; }
        if (e.st == SINK) { e.p.y = std::max(e.floor + 0.35f, e.p.y - 4.5f * std::min(e.t, 1.0f) * dt * 2); if (e.t >= 2.6f) eyes.erase(eyes.begin() + i); continue; }
        if (!watching()) { e.stare = std::max(0.0f, e.stare - dt); e.yaw = wrapPi(e.yaw + 0.45f * e.sweep * dt); continue; }
        if (cliShots > 0 && e.t > 0.5f && canSee(you(), pupil(e), false)) {   // (--eyeshots N, tests: N shots from you at its pupil, through the game's own bullets)
            cliShotT -= dt; if (cliShotT <= 0) { cliShots--; cliShotT = 0.25f; V3 o = me.pos + V3(0, 1.5f, 0), d = norm(pupil(e) - o); shootLine(me, o, d, GUNS[G_RIFLE]); if (eyes.empty()) return; if (e.st == SINK) continue; } }
        const V3 eye = pupil(e), tgt = you(), to = tgt - centre(e); const float L = std::max(len(to), 0.01f), ahead = (to.x * sinf(e.yaw) + to.z * cosf(e.yaw)) / L;
        const bool sees = L < STARE_R && ahead > (e.stare > 0 ? 0.0f : FOV) && canSee(eye, tgt, false);
        if (sees || e.stare > 0.3f) e.yaw = wrapPi(e.yaw + clampf(wrapPi(atan2f(to.x, to.z) - e.yaw), -2.2f * dt, 2.2f * dt));   // it turns to keep you in it; else it sweeps the room, back and forth
        else { e.yaw = wrapPi(e.yaw + 0.55f * e.sweep * dt); if (r.f() < dt * 0.12f) e.sweep = -e.sweep; }
        if (e.calm > 0) { e.stare = 0; continue; }
        e.stare = clampf(e.stare + (sees ? dt : -dt * 1.2f), 0, STARE_T); stareMax = std::max(stareMax, e.stare); if (e.stare <= 0) { e.warned = false; continue; }
        const float u = e.stare / STARE_T;
        if (!g_noGL && sees) {   // the beam: a thin line of deep red, thicker and brighter as the stare fills; a glow at the pupil
            const V3 d = tgt - eye; const float D = len(d); const int n = 8 + (int)(D * (1.0f + 2.0f * u)); for (int q = 0; q < n; q++) spawn(eye + d * ((q + r.f()) / n), V3(0, 0, 0), 0.05f, 0.02f + 0.03f * u, 0, V3(2.2f + 2.0f * u, 0.04f, 0.04f), 1, 1, 0);
            spawn(eye, V3(0, 0, 0), 0.06f, 0.16f + 0.25f * u, 0, V3(3.5f, 0.15f, 0.1f), 1, 1, 0); }
        if (!e.warned && e.stare > 0.3f) { e.warned = true; growl(e.p, 0.7f); say("THE EYE SEES YOU", SAY_WARN, 1.4f); }
        e.beepT -= dt; if (e.beepT <= 0) { tone(500 + 1300 * u, 0.05f, 0.18f + 0.2f * u, 2); e.beepT = 0.40f - 0.30f * u; }
        if (e.stare >= STARE_T) mark(e);
    }
}

// the mesh: the model at its size (still: as made; moving: tentacles writhing, made each frame)
static void build() {
    if (!base.empty()) return; float k = SIZE / eyeball_model::RADIUS;
    base.resize(eyeball_model::NV);
    for (int i = 0; i < eyeball_model::NV; i++) { Vtx& v = base[i]; const short* P = &eyeball_model::P[i * 3]; const signed char* N = &eyeball_model::N[i * 3]; const unsigned char* C = &eyeball_model::C[i * 3];
        v.px = P[0] * eyeball_model::SCALE * k; v.py = P[1] * eyeball_model::SCALE * k; v.pz = P[2] * eyeball_model::SCALE * k; V3 n = norm(V3(N[0], N[1], N[2])); v.nx = n.x; v.ny = n.y; v.nz = n.z;
        v.r = C[0] / 255.0f; v.g = C[1] / 255.0f; v.b = C[2] / 255.0f; v.u = v.v = 0; v.mat = 0; }
    idx.assign(eyeball_model::IDX, eyeball_model::IDX + eyeball_model::NI);
    if (!g_noGL) gfx::mesh(still.buf, base.data(), (int)base.size(), idx.data(), (int)idx.size()); still.n = (int)idx.size();
}
static void writhe(float tm, float seed) {   // each tentacle swings and curls, more the farther out along it
    scratch = base;
    for (int i = 0; i < eyeball_model::NV; i++) { int tg = eyeball_model::TAG[i]; if (tg < 0) continue; Vtx& v = scratch[i]; V3 p(v.px, v.py, v.pz); float d = len(p), a = clampf((d - SIZE * 0.32f) / (SIZE * 0.6f), 0, 1); a = a * a;
        float ph = tm * 2.2f + tg * 1.9f + seed + d * 1.1f; V3 rad = d > 1e-3f ? p * (1 / d) : V3(0, 1, 0), side = norm(cross(rad, V3(0, 1, 0)) + V3(1e-3f, 0, 0)), up = cross(side, rad);
        p = p + side * (sinf(ph) * 0.55f * a * SIZE / 3.4f) + up * (cosf(ph * 0.8f + 1.3f) * 0.40f * a * SIZE / 3.4f); v.px = p.x; v.py = p.y; v.pz = p.z; }
}
static float drawK(const Eye& e) { return e.st == RISE ? smooth(0, 1.2f, e.t) : e.st == SINK ? 1 - smooth(1.4f, 2.6f, e.t) : 1.0f; }   // (it swells up out of nothing; blinded, it drops and shrivels)
static void draw(Prog& p) {
    if (eyes.empty()) return; build();
    for (size_t i = 0; i < eyes.size(); i++) {
        const Eye& e = eyes[i]; Mesh* m = &still;
#ifndef FCF_GFX_XSDK
        if (!g_noGL && len(e.p - camPos) < 90) { if (moving.size() <= i) { moving.resize(i + 1); doneAt.resize(i + 1, -1); }
            if (doneAt[i] != T) { writhe(T, e.seed); gfx::meshStream(moving[i].buf, scratch.data(), (int)scratch.size(), idx.data(), (int)idx.size(), moving[i].n == (int)idx.size()); moving[i].n = (int)idx.size(); doneAt[i] = T; }   // (once a frame: shadow and lit passes share it)
            m = &moving[i]; }
#endif
        p.m4("uModel", mul(translate(e.p + V3(0, e.bob, 0)), mul(rotY(e.yaw), mul(rotX(sinf(e.t * 0.9f + e.seed) * 0.08f), scale(drawK(e), drawK(e), drawK(e)))))); m->draw();
    }
}

}  // namespace eyes
