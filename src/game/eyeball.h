// eyeball.h - 2.9.9.24 Eyeball Nate (the model: models/eyeball/README.md): in free roam, every so often one heaves itself
// up out of the ground near you (3.6.10.55 on every track: it was sand only, so only the desert had one) with a puff of sand and a growl, its tentacles writhing, its great eye turning to follow
// you; a while later it sinks back down the way it came. On sand only: anywhere off the road and out of town on a
// desert track, on the beaches elsewhere. A rocket's blast pops it; a car driven into it sends it back under.
// Offline; its dice are its own (the race's are not used). Writhing is done on the CPU (not on the Xbox 360, where it
// holds still), within 90 m of the camera.
#include "../data/model_eyeball.h"
namespace eyes {

enum St { RISE, LOOK, SINK };
// 3.6.10 the Eye is the Wardens' eye. Once up, it stares at you while it can see you (within STARE_R, nothing in the
// way): a red beam builds from its pupil to you and a lock-on tone climbs. Break its line of sight and the stare fades.
// If the stare fills (STARE_T seconds), it has MARKED you: it shrieks and the mini Wardens are sent where it saw you
// (snipers onto the roofs round you, or minis jetting down beside you where there are none). Shoot it to stop it: the
// eye takes HP points, the pupil three times as much; BLINDED, it sinks screaming and leaves you something
// (on foot: two grenades and a magazine; in the car: a rocket). A rocket's blast still pops it at once.
static const float STARE_R = 130, STARE_T = 3.5f, EYE_R = 1.7f, PUPIL_R = 0.75f, HP = 140;
struct Eye { V3 p; float yaw = 0, t = 0, life = 12, bob = 0, seed = 0; int st = RISE; float growlT = 0, stare = 0, hp = HP, beepT = 0, hurtT = 0; bool marked = false, warned = false; };
static std::vector<Eye> eyes;
static Rng r;
static float nextT = 8;
static int cliShots = 0; static float cliShotT = 0;   // --eyeshots (tests)
static int made = 0, popped = 0, bumped = 0, growls = 0, marks = 0, blinded = 0, sent = 0, forTrack = -999; static float stareMax = 0;   // test metrics
static const float SIZE = 4.6f, HOVER = 2.8f, DEEP = 8.5f;   // (SIZE: its tentacles' reach, metres; HOVER: the eye's centre above the sand)
static Mesh still; static std::vector<Mesh> moving; static std::vector<float> doneAt; static std::vector<Vtx> base, scratch; static std::vector<uint32_t> idx;

static void reset() { eyes.clear(); nextT = 8; made = popped = bumped = growls = marks = blinded = sent = 0; stareMax = 0; forTrack = W.id; r.s = 0x27d4eb2fu ^ (unsigned)(W.def ? W.def->seed * 2654435761u : 9u); }
static bool cliOff = false;   // (3.6.10.55 --noeyes: tests that stage a scene the Eye would walk into)
static bool active() { return !cliOff && exploreMode && state == RACE && !W.space && !nc.on && !netRace && !showdownOn; }
// 3.6.10.55 every city has its Eye (the user: "each city needs an eye"): up through any open ground on any track, sand,
// grass, snow, a park or an empty lot in town, off the road, out of the water and not in or on a building
static bool sandy(float x, float z) { float h = W.H(x, z); if (h < 0.6f || W.RD(x, z) < 12 || W.HW(x, z) < 0.6f) return false; return W.ground(x, z, h + 40) <= h + 0.6f; }
static V3 dirtAt(float x, float z) {   // (what it breaks up through: its puff that colour)
    if (W.desert() || W.beach(x, z)) return V3(0.72f, 0.58f, 0.40f); if (W.icy()) return V3(0.90f, 0.93f, 0.97f);
    return W.city(x, z) ? V3(0.46f, 0.43f, 0.39f) : V3(0.40f, 0.33f, 0.22f); }
static void puff(V3 at, int n) { for (int i = 0; i < n; i++) { float a = r.r(0, 6.283f), d = r.r(0, SIZE); spawn(at + V3(cosf(a) * d, r.r(0, 1), sinf(a) * d), V3(cosf(a) * r.r(2, 7), r.r(2, 7), sinf(a) * r.r(2, 7)), r.r(1.2f, 2.4f), r.r(1.0f, 2.2f), 1.8f, dirtAt(at.x, at.z) * r.r(0.85f, 1.05f), 0.55f, 0, 0); } }
static void growl(V3 at, float big) {   // two square waves a few Hz apart (their beating is the rumble) over low, rough noise
    growls++; float d = r.r(0.9f, 1.4f) * big;
    sfx(at, 68 + r.r(-4, 4), d, 0.55f, 2, -18); sfx(at, 73 + r.r(-4, 4), d, 0.45f, 2, -22); sfx(at, 420, d * 0.9f, 0.6f, 1, -200); sfx(at, 140, d * 0.5f, 0.35f, 2, -60, d * 0.35f);
}
static void sinkAway(Eye& e) { if (e.st != SINK) { e.st = SINK; e.t = 0; puff(V3(e.p.x, W.H(e.p.x, e.p.z), e.p.z), 26); } }
// a rocket's blast (minis.h blastMinis): pops any it reaches
static void blastAt(V3 at, float rad) {
    for (int i = (int)eyes.size() - 1; i >= 0; i--) { Eye& e = eyes[i]; if (e.st == SINK) continue; V3 c = e.p + V3(0, e.bob, 0);
        if (len(c - at) < rad + SIZE * 0.6f) { for (int k = 0; k < 30; k++) { V3 d = norm(V3(r.r(-1, 1), r.r(-0.3f, 1), r.r(-1, 1))); spawn(c, d * r.r(3, 10), r.r(0.6f, 1.4f), r.r(0.3f, 0.7f), 0.4f, k % 3 ? V3(0.55f, 0.12f, 0.12f) : V3(0.9f, 0.5f, 0.1f), 0.85f, 0, -3); }
            sfx(c, 90, 0.5f, 0.8f, 1, -60); sfx(c, 300, 0.25f, 0.5f, 2, -250); say("EYEBALL POPPED!", SAY_GOOD, 1.4f); popped++; eyes.erase(eyes.begin() + i); } }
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
static void sinkAway(Eye& e);
// a bullet in: its stare broken a little; at no HP left, blinded
static void hurt(int k, float dmg, bool pup, bool mine) {
    if (k < 0 || k >= (int)eyes.size()) return; Eye& e = eyes[k]; if (e.st == SINK) return;
    float d = dmg * (pup ? 3.0f : 1.0f); e.hp -= d; e.hurtT = 0.15f; e.stare = std::max(0.0f, e.stare - (pup ? 0.6f : 0.15f));
    V3 c = pup ? pupil(e) : centre(e); for (int i = 0; i < (pup ? 10 : 4); i++) spawn(c, V3(r.r(-3, 3), r.r(0, 4), r.r(-3, 3)), 0.4f, 0.09f, 0.3f, V3(0.6f, 0.05f, 0.05f), 1, 1, -9);
    if (mine) { hitFlash = 0.2f; if (pup) tone(2600, 0.05f, 0.3f, 2, 600); }
    if (e.hp > 0) { if (pup) growl(e.p, 0.7f); return; }
    blinded++; growl(e.p, 1.6f); sfx(c, 1400, 0.9f, 0.5f, 2, -1100);   // (a scream falling away)
    for (int i = 0; i < 40; i++) spawn(c, V3(r.r(-5, 5), r.r(0, 7), r.r(-5, 5)), 1.0f, 0.12f, 0.5f, V3(0.7f, 0.08f, 0.06f), 1, 1, -9);
    if (me.on) { me.nades += 2; int g = me.gun; if (MAG[g].size && GUNS[g].clip) me.ammo[g] += MAG[g].size; say("THE EYE IS BLINDED!  +2 GRENADES, +1 MAGAZINE", SAY_GOOD, 2.2f); }
    else { ammo = std::min(ammo + 1, rocketCap()); say("THE EYE IS BLINDED!  +1 ROCKET", SAY_GOOD, 2.2f); }
    e.stare = 0; sinkAway(e);
}
// the stare filled: the minis are sent where it saw you
static void mark(Eye& e) {
    e.marked = true; marks++; growl(e.p, 1.8f); sfx(you(), 220, 0.8f, 0.7f, 1, 160); shake = std::max(shake, 0.35f);
    say("THE EYE HAS MARKED YOU", SAY_WARN, 2.6f);
    V3 at = me.on ? me.pos : player.pos; float look = atan2f(e.p.x - at.x, e.p.z - at.z);
    int n = jetdrop::spawnRoam(at, look); n += jetdrop::spawnRoam(at, look + 3.14159f);
    if (n < 2) {   // too few roofs near you (out on the sand): the rest jet down beside you, machine guns
        V3 from = at + V3(sinf(look) * 14, 0, cosf(look) * 14); int before = jetdrop::count();
        jetdrop::spawn(from, at, 2 - n, false, 1); n += jetdrop::count() - before;
    }
    sent += n;
}
static int count() { int n = 0; for (const Eye& e : eyes) if (e.st != SINK) n++; return n; }
static V3 posOf(int k) { int n = 0; for (const Eye& e : eyes) if (e.st != SINK && n++ == k) return e.p + V3(0, e.bob, 0); return V3(); }

static void step(float dt) {
    if (forTrack != W.id) reset();
    if (!active()) { if (!eyes.empty()) eyes.clear(); return; }
    nextT -= dt;
    if (nextT <= 0 && eyes.size() < 2) {   // up it comes: somewhere sandy 35 to 90 m off, in front of the camera so you see it
        V3 me0 = me.on ? me.pos : player.pos, cf = V3(camTgt.x - camPos.x, 0, camTgt.z - camPos.z); float yw = me.on ? me.yaw : player.yaw;
        if (len(cf) < 0.1f || len(camPos - me0) > 40) cf = V3(sinf(yw), 0, cosf(yw)); cf = norm(cf); bool ok = false;   // (no camera, as in the tests: the way you face)
        for (int k = 0; k < 16 && !ok; k++) { float a = atan2f(cf.x, cf.z) + r.r(-0.9f, 0.9f), d = r.r(35, 90); float x = me0.x + sinf(a) * d, z = me0.z + cosf(a) * d;
            if (!sandy(x, z) || (k < 12 && !canSee(V3(x, W.H(x, z) + HOVER, z), you(), false))) continue; Eye e; e.p = V3(x, W.H(x, z) + HOVER - DEEP, z); e.seed = r.r(0, 100); e.life = r.r(10, 18); V3 to = player.pos - e.p; e.yaw = atan2f(to.x, to.z);   // (3.6.10.70 where it can see you: a row of buildings along the road hid many spots)
            eyes.push_back(e); made++; puff(V3(x, W.H(x, z), z), 40); growl(e.p, 1.0f); ok = true; }
        nextT = ok ? r.r(25, 45) : 2;
    }
    for (int i = (int)eyes.size() - 1; i >= 0; i--) {
        Eye& e = eyes[i]; e.t += dt; float gy = W.H(e.p.x, e.p.z);
        V3 to = (me.on ? me.pos : player.pos) - e.p; float want = atan2f(to.x, to.z), dd = want - e.yaw;   // (it watches you, on foot or in the car)
        while (dd > 3.14159f) dd -= 6.28318f; while (dd < -3.14159f) dd += 6.28318f; e.yaw += clampf(dd, -1.5f * dt, 1.5f * dt);
        e.bob = sinf(e.t * 1.7f + e.seed) * 0.25f;
        if (e.st == RISE) { float u = std::min(e.t / 1.8f, 1.0f); u = 1 - (1 - u) * (1 - u); e.p.y = gy + HOVER - DEEP * (1 - u); if (r.f() < dt * 25) puff(V3(e.p.x, gy, e.p.z), 2); if (e.t >= 1.8f) { e.st = LOOK; e.t = 0; } }
        else if (e.st == LOOK) {
            e.p.y = gy + HOVER; e.growlT -= dt; e.hurtT = std::max(0.0f, e.hurtT - dt);
            if (cliShots > 0 && me.on && e.t > 0.5f) {   // (--eyeshots N, tests: N shots from you at its pupil, through the game's own bullets)
                cliShotT -= dt; if (cliShotT <= 0) { cliShots--; cliShotT = 0.25f; V3 o = me.pos + V3(0, 1.5f, 0), d = norm(pupil(e) - o); shootLine(me, o, d, GUNS[G_RIFLE]); } }
            if (!e.marked) {   // the stare: it builds while it can see you, and fades when it can't
                V3 eye = pupil(e), tgt = you(); bool sees = len(tgt - eye) < STARE_R && canSee(eye, tgt, false);
                e.stare = clampf(e.stare + (sees ? dt : -dt * 1.5f), 0, STARE_T); stareMax = std::max(stareMax, e.stare);
                if (e.stare > 0.05f) {
                    float u = e.stare / STARE_T; e.life = std::max(e.life, e.t + 2.0f);   // (it doesn't sink in the middle of a stare)
                    if (!g_noGL) {   // (the beam: a thin line of deep red, thicker and brighter as the stare fills; a glow at the pupil)
                        V3 d = tgt - eye; float L = len(d); int n = 8 + (int)(L * (0.4f + 1.2f * u));
                        for (int i = 0; i < n; i++) { float a = (i + r.f()) / n; spawn(eye + d * a, V3(0, 0, 0), 0.05f, 0.03f + 0.06f * u, 0, V3(2.2f + 2.0f * u, 0.04f, 0.04f), 1, 1, 0); }
                        spawn(eye, V3(0, 0, 0), 0.06f, 0.35f + 0.5f * u, 0, V3(3.5f, 0.15f, 0.1f), 1, 1, 0); }
                    if (!e.warned && e.stare > 0.4f) { e.warned = true; say("THE EYE IS WATCHING YOU", SAY_WARN, 1.6f); }
                    e.beepT -= dt; if (e.beepT <= 0) { tone(500 + 1300 * u, 0.05f, 0.18f + 0.2f * u, 2); e.beepT = 0.45f - 0.33f * u; }
                    if (e.stare >= STARE_T) mark(e);
                }
            }
            if (len(to) < 25 && e.growlT <= 0) { growl(e.p, 0.8f); e.growlT = r.r(4, 7); }   // (closer: another growl now and then)
            if (e.t > e.life || len(to) > 220) sinkAway(e);
            for (int k = 0; k < NAI + 1; k++) { const Car& c = k ? ai[k - 1] : player; if (c.dead) continue;   // a car into it: back under it goes (and the car's knocked back)
                if (len(c.pos - e.p) < SIZE * 0.8f && len(c.vel) > 4) { if (k == 0) { player.vel = player.vel * 0.6f; player.vf *= 0.6f; shake = std::max(shake, 0.4f); bumped++; } growl(e.p, 1.2f); sinkAway(e); break; } }
        } else { float u = std::min(e.t / 1.5f, 1.0f); e.p.y = gy + HOVER - DEEP * u * u; if (r.f() < dt * 20) puff(V3(e.p.x, gy, e.p.z), 2); if (e.t >= 1.5f) eyes.erase(eyes.begin() + i); }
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
static void draw(Prog& p) {
    if (eyes.empty()) return; build();
    for (size_t i = 0; i < eyes.size(); i++) {
        const Eye& e = eyes[i]; Mesh* m = &still;
#ifndef FCF_GFX_XSDK
        if (!g_noGL && len(e.p - camPos) < 90) { if (moving.size() <= i) { moving.resize(i + 1); doneAt.resize(i + 1, -1); }
            if (doneAt[i] != T) { writhe(T, e.seed); gfx::mesh(moving[i].buf, scratch.data(), (int)scratch.size(), idx.data(), (int)idx.size()); moving[i].n = (int)idx.size(); doneAt[i] = T; }   // (once a frame: shadow and lit passes share it)
            m = &moving[i]; }
#endif
        p.m4("uModel", mul(translate(e.p + V3(0, e.bob, 0)), mul(rotY(e.yaw), rotX(sinf(e.t * 0.9f + e.seed) * 0.08f)))); m->draw();
    }
}

}  // namespace eyes
