// laser.h - 6.2 the sniper rifle's shot is a laser, and a hit in the chest can set the chest alight. Part of game.cpp:
// included from foot.h after gibFighter, before damageFighter; one translation unit.
//
// The user: "with the sniper it would be cool for the rounds to be a coloured laser and with a chest shot, theres a chance of
// it illuminating the chest area then causing the body to explode like a rocket. if hit personally, there needs to be time to
// see yourself play through this animation for effect and then the explosion. maybe a chance of bullet time".
//
// fire() a beam in the shooter's own colour, fading in under half a second. ignite() a body whose chest was hit: it drops to its
// knees, arches back and rises a little while its chest burns brighter (BURN seconds, ualbody.h burnPose), then boom() blows it
// apart with a rocket's blast, which hurts whoever is near. Yours is shown from in front of you (camera()); now and then time
// slows for it, and for one you made (clock(): never online, where the clock is everybody's). Its own dice (gore's), never
// grng's. Online the shooter's game says so in the damage it reports (HURT), the victim's in the health of the fallen (net 200+).
#pragma once
static void explodeShell(V3 p, int by, bool fake);
namespace lz {
static const float BURN = 1.8f, BEAM = 0.42f, HURT = 350;   // (HURT: damage no gun does, so the other game knows what it was: under 500, which is a rocket's)
static const V3 COL[8] = { V3(0.15f, 1.0f, 1.0f), V3(1.0f, 0.10f, 0.12f), V3(0.20f, 1.0f, 0.18f), V3(1.0f, 0.15f, 0.90f), V3(1.0f, 0.50f, 0.06f), V3(0.45f, 0.25f, 1.0f), V3(1.0f, 0.90f, 0.12f), V3(0.15f, 0.40f, 1.0f) };
static V3 colOf(int id) { return COL[(id < 0 ? 1 : id) % 8]; }   // (yours is cyan)
struct Beam { V3 a, b, c; float t; }; static std::vector<Beam> beams;
static int fired = 0, lit = 0, booms = 0, slows = 0, cuts = 0; static bool burnShot = false;   // (tests: beams, chests lit, bodies blown, slow ones, times the camera went; burnShot: the hit being dealt sets the chest alight)
static const int cliBurn = getenv("FCF_BURN") ? atoi(getenv("FCF_BURN")) : 0;   // (tests: 1 every chest hit lights, 2 and always in slow motion)
static V3 chest[NSLOT]; static float chestAt[NSLOT];   // (where the drawn body's chest is: ualbody.h)
static bool online() { return netRace || nc.on || br::net; }
static bool burning(const Fighter& f) { return !f.alive && f.burnT >= 0 && f.burnT < BURN; }
static bool burnt(const Fighter& f) { return !f.alive && f.burnT >= 0; }
static float extra(const Fighter& f) { return burnt(f) ? BURN : 0.0f; }   // (how much longer a body is looked at)
static V3 heart(const Fighter& f) { if (f.id >= 0 && f.id < NSLOT && chestAt[f.id] == T && T > 0) return chest[f.id]; const float k = clampf(f.burnT / 0.4f, 0, 1); return f.pos + V3(0, 1.3f - 0.42f * k, 0); }
static void fire(V3 o, V3 e, int id) {
    fired++; { const float L0 = len(e - o); if (id != 0) warp::beam(o, e); else if (L0 > 6) warp::beam(o + (e - o) * (5 / L0), e); } if (beams.size() > 40) beams.erase(beams.begin()); const V3 c = colOf(id); beams.push_back({ o, e, c, 0 }); const V3 d = e - o; const float L = len(d);
    for (int i = 0; i < 12 && L > 1; i++) spawn(o + d * gore::rr(0, 1), V3(gore::rr(-0.4f, 0.4f), gore::rr(0, 0.6f), gore::rr(-0.4f, 0.4f)), gore::rr(0.3f, 0.7f), 0.035f, 0, c * 4.0f, 0.9f, 1, 0.2f);   // (motes left hanging along it)
    spawn(o, V3(), 0.09f, 0.45f, 0, c * 5.0f, 1, 1, 0); spawn(e, V3(), 0.16f, 0.35f, 0.8f, c * 5.0f, 1, 1, 0);
    for (int i = 0; i < 8; i++) spawn(e, V3(gore::rr(-4, 4), gore::rr(0, 5), gore::rr(-4, 4)), gore::rr(0.2f, 0.45f), 0.05f, 0, c * 4.0f, 1, 1, -9);
    hear(ws::ENERGY, o, 0.45f, 1.7f);
}
// ---- time, and the camera ----
static float slowLeft = 0, scaleNow = 1, camT = -1, camAng = 0, camDist = 3; static int camWho = -1; static bool camBoom = false, slowOn = false; static V3 camAt;   // (slowLeft: real seconds of slow motion after the blast; camT: since the camera went, game time)
static float clock(float dt) {   // the main loop's: how fast time runs. Eased in and out
    if (online()) { slowOn = false; slowLeft = 0; }
    if (slowOn && (camWho < 0 || !burning(fighters[camWho]))) { slowOn = false; slowLeft = 0.55f; }
    slowLeft = std::max(0.0f, slowLeft - dt); const float want = slowOn ? 0.32f : slowLeft > 0 ? 0.22f : 1.0f;
    scaleNow += (want - scaleNow) * (1 - expf(-(want < scaleNow ? 14.0f : 5.0f) * dt)); if (scaleNow > 0.985f && want >= 1) scaleNow = 1; return scaleNow;
}
static bool camOn() { return camT >= 0; }
static float cliAt = -1; static bool cliMe = false;   // (tests: --killchest S: S seconds in, you light the chest of the nearest one standing; --chestme S: they light yours)
static void letGo() { camT = -1; camWho = -1; slowOn = false; slowLeft = 0; }
static void ignite(Fighter& t, int by) {
    if (&t == &me && godOn()) return;
    t.burnT = 0; t.burnBy = by; t.burnC = (uint8_t)((by < 0 ? 1 : by) % 8); lit++; t.combat = 1; const bool you = mine(t), yours = by == 0 && !shdSpectate;
    sfx(t.pos, 140, BURN, 0.55f, 0, 420); sfx(t.pos, 900, BURN, 0.22f, 2, 1500); spawn(heart(t), V3(), 0.25f, 0.6f, 1.5f, COL[t.burnC] * 5.0f, 1, 1, 0);
    if (!you && !yours) return; const bool slow = !online() && (cliBurn > 1 || gore::rr(0, 1) < (you ? 0.5f : 0.35f));
    if (you || slow) { camWho = t.id; camT = 0; camBoom = false; camAng = you ? 0.55f : -0.5f; camDist = 3.3f; cuts++; if (slow) { slowOn = true; slows++; } }   // (your own is always seen; one you made only when time slows for it)
}
static void boom(Fighter& t) {
    const V3 c = heart(t), k = COL[t.burnC]; booms++; const V3 from = c + V3(gore::rr(-0.3f, 0.3f), -0.4f, gore::rr(-0.3f, 0.3f)); gibFighter(t, from); explodeShell(c, t.burnBy, t.remote);
    for (int i = 0; i < 60; i++) { const V3 d = norm(V3(gore::rr(-1, 1), gore::rr(-0.3f, 1), gore::rr(-1, 1))); spawn(c, d * gore::rr(4, 17), gore::rr(0.4f, 1.0f), 0.07f, 0, k * 4.5f, 1, 1, -5); }
    if (mine(t)) say("YOU ARE DOWN", SAY_WARN, 2.0f);   // (not over the sight of it)
    spawn(c, V3(), 0.30f, 0.8f, 9.0f, k * 5.0f, 1, 1, 0); if (t.id == camWho) { camBoom = true; camAt = c; camT = 0; }
}
static void step(float dt) {
    for (size_t i = 0; i < beams.size();) { if ((beams[i].t += dt) > BEAM) { beams[i] = beams.back(); beams.pop_back(); } else i++; }
    for (Fighter& f : fighters) { if (f.alive || !f.on) { if (f.alive) f.burnT = -1; continue; } if (f.burnT < 0 || f.burnT >= BURN) continue; f.burnT += dt; const float u = f.burnT / BURN; const V3 c = heart(f), k = COL[f.burnC];
        if (gore::rr(0, 1) < dt * (20 + 90 * u)) { const V3 d = norm(V3(gore::rr(-1, 1), gore::rr(-0.2f, 1), gore::rr(-1, 1))); spawn(c + d * 0.15f, d * gore::rr(0.8f, 3.5f), gore::rr(0.3f, 0.6f), 0.035f + 0.03f * u, 0, k * 4.5f, 1, 1, 0.8f); }
        if (f.burnT >= BURN && !f.gibbed) boom(f); }
    if (camT >= 0) { camT += dt; if (camWho < 0 || (camBoom ? camT > 1.5f : !burnt(fighters[camWho])) || (camWho != 0 && camBoom && camT > 0.5f)) letGo(); }
}
// in front of whoever it is, low, drawing slowly round and in; after the blast it hangs back and watches the pieces
static bool camera(V3& eye, V3& tgt, V3& up, float& fov, float dt) {
    if (camT < 0 || camWho < 0 || g_noGL) return false; const Fighter& f = fighters[camWho]; const float u = clampf(f.burnT / BURN, 0, 1); static V3 eyeS; static float lastT = -9;
    const V3 c = camBoom ? camAt : heart(f); if (!camBoom) camDist = 3.5f - 1.1f * u; else camDist += (6.0f - camDist) * (1 - expf(-3 * dt)); camAng += (camBoom ? 0.12f : 0.4f) * dt;
    const V3 d = norm(yawDir(f.yaw + camAng) + V3(0, camBoom ? 0.22f : -0.02f + 0.12f * u, 0)); const float t = std::min(rayWorld(c, d, camDist + 0.3f, false), W.ctRay(c, d, camDist + 0.3f)) - 0.3f; V3 want = c + d * std::max(0.7f, std::min(camDist, t)); if (!q2Deep(c)) want.y = std::max(want.y, W.H(want.x, want.z) + 0.3f);
    if (T - lastT > 0.25f || len(want - eyeS) > 6) eyeS = want; lastT = T; eyeS = eyeS + (want - eyeS) * (1 - expf(-9 * dt)); eye = eyeS; tgt = c + V3(0, 0.05f, 0); up = V3(0, 1, 0); fov = 52 - 8 * u + fovKick; return true;
}
// ---- drawn with the particles (scene.h) ----
static bool fxOn() { if (!beams.empty()) return true; for (const Fighter& f : fighters) if (f.on && burning(f)) return true; return false; }
static void fxQuads(std::vector<float>& pv, V3 R, V3 U, V3 cam) {
    static const float cu[6] = { -1, 1, 1, -1, 1, -1 }, cv[6] = { -1, -1, 1, -1, 1, 1 };
    auto put = [&](V3 c, V3 a, V3 b, bool streak, V3 col, float al) { for (int k = 0; k < 6; k++) { V3 q = c + a * cu[k] + b * cv[k]; float d[11] = { q.x, q.y, q.z, cu[k], streak ? 0.0f : cv[k], col.x, col.y, col.z, al, 0.37f, 1 }; pv.insert(pv.end(), d, d + 11); } };
    for (const Beam& b : beams) { const V3 dir = b.b - b.a; const float L = len(dir); if (L < 0.3f) continue; const V3 n = dir * (1 / L); const float k = 1 - b.t / BEAM, k2 = k * k; const int N = 6 + (int)std::min(18.0f, L / 6);
        for (int s = 0; s < N; s++) { const V3 p0 = b.a + n * (L * s / N), p1 = b.a + n * (L * (s + 1) / N), mid = (p0 + p1) * 0.5f, x = cross(n, norm(mid - cam)); if (len(x) < 0.02f) continue; const V3 sd = norm(x); const float w = std::max(0.02f, len(mid - cam) * 0.0016f);   // (in pieces, each about a pixel wide or more however far off)
            put(mid, sd * (w * (3.0f + 4 * (1 - k))), (p1 - p0) * 0.5f, true, b.c * (1.6f * k2), 0.7f); put(mid, sd * w, (p1 - p0) * 0.5f, true, (b.c * 3.0f + V3(2, 2, 2)) * k2, 0.95f); } }
    for (const Fighter& f : fighters) { if (!f.on || !burning(f) || br::hidden(f.id) || len(f.pos - cam) > 260) continue; const float u = f.burnT / BURN, g = 0.25f + 0.75f * u * u, fl = 0.88f + 0.12f * sinf(T * (18 + 30 * u) + f.id); const V3 c = heart(f), k = COL[f.burnC];
        put(c, R * (0.30f + 0.25f * u), U * (0.30f + 0.25f * u), false, (k * 3.0f + V3(1.6f, 1.6f, 1.6f) * u) * (g * fl), 0.95f); put(c, R * (0.7f + 1.5f * u), U * (0.7f + 1.5f * u), false, k * (0.55f * g * fl), 0.45f);
        const float gy = W.ground(f.pos.x, f.pos.z, f.pos.y + 0.5f) + 0.05f, gr = 1.0f + 1.7f * u; put(V3(c.x, gy, c.z), V3(gr, 0, 0), V3(0, 0, gr), false, k * (0.38f * g * fl), 0.4f);   // (its light on the ground)
        for (int s = 0; s < 11; s++) { const float a = s * 2.399f + T * (s & 1 ? 0.7f : -0.5f), h = sinf(s * 1.7f + T * 0.6f) * 0.8f; const V3 d = norm(V3(cosf(a), h, sinf(a))); const float len2 = (0.25f + 2.3f * u * u) * (0.6f + 0.4f * sinf(s * 5.1f + T * 7)); const V3 mid = c + d * (0.1f + len2 * 0.5f), x = cross(d, norm(mid - cam)); if (len(x) < 0.05f) continue;   // (rays breaking out of the glass)
            put(mid, norm(x) * (0.02f + 0.05f * u), d * (len2 * 0.5f), false, k * (3.0f * g), 0.8f); } }
}
}   // namespace lz
