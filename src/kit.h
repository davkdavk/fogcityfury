// kit.h - 5.7.0 weapon attachments and the airstrike (the user: "Can we do weapon attachments as well, like holographic scopes,
// IR scopes? I want to be able to call in an airstrike after 5 kills as well", and a suppressor).
//
// Attachments are found as loot (showdown.h D_HOLO, D_IRSCOPE, D_SUPP) and fit whatever gun is in your hands: a holographic
// sight (a red ring and dot in its window, a touch of zoom, a steadier aim), an infrared scope (twice the zoom, and the
// world in heat: bodies white hot, engines warm, the rest cold; through the rifles' own scopes too) and a suppressor (a
// quiet shot, not marked on anyone's map). The rifle and the sniper keep their own scopes; an optic goes on the others.
//
// The airstrike: every fifth kill in a life earns one. You call it (B) where you aim; a red smoke marks the spot, a jet
// comes in low four seconds later and lays seven bombs in a line across it. A bot with one calls it on its target.
// Part of game.cpp; included from foot.h after explodeShell.
#pragma once
namespace kit {
// ---- attachments ----
static Mesh holoM, irM, suppM; static bool built = false;
static void build() {
    if (built || g_noGL) return; built = true;
    const V3 dark(0.06f, 0.06f, 0.07f), steel(0.16f, 0.16f, 0.17f), glass(0.6f, 0.9f, 1.0f), red(1.0f, 0.15f, 0.1f);
    { MB m; m.abox(V3(0, 0.008f, 0), V3(0.014f, 0.008f, 0.026f), dark, 5);   // the holographic sight: a base, a hood, its window
      for (int sd = -1; sd <= 1; sd += 2) m.abox(V3(sd * 0.0125f, 0.030f, 0.012f), V3(0.0025f, 0.016f, 0.012f), dark, 5);
      m.abox(V3(0, 0.047f, 0.012f), V3(0.015f, 0.0025f, 0.012f), dark, 5); m.abox(V3(0, 0.030f, 0.020f), V3(0.010f, 0.014f, 0.0008f), glass, 2);
      m.abox(V3(0, 0.030f, 0.0205f), V3(0.0012f, 0.0012f, 0.0005f), red, 3); holoM.upload(m); }
    { MB m; gore::tubeAlong(m, { V3(0, 0.03f, -0.07f), V3(0, 0.03f, -0.045f), V3(0, 0.03f, 0.05f), V3(0, 0.03f, 0.075f) }, 0.022f, 0.026f, dark, 5);   // the IR scope: a fat tube, its mounts, its lens
      m.abox(V3(0, 0.008f, -0.02f), V3(0.006f, 0.01f, 0.008f), steel, 5); m.abox(V3(0, 0.008f, 0.03f), V3(0.006f, 0.01f, 0.008f), steel, 5);
      m.abox(V3(0, 0.03f, 0.0765f), V3(0.017f, 0.017f, 0.001f), V3(0.25f, 0.05f, 0.3f), 2); m.abox(V3(0.02f, 0.03f, 0.0f), V3(0.006f, 0.008f, 0.012f), steel, 5); irM.upload(m); }
    { MB m; gore::tubeAlong(m, { V3(0, 0, 0), V3(0, 0, 0.01f), V3(0, 0, 0.13f), V3(0, 0, 0.14f) }, 0.016f, 0.016f, dark, 5); suppM.upload(m); }   // the suppressor: a dark can
}
static bool scoped(int g) { return g == G_RIFLE || g == G_SNIPER; }
static bool takesOptic(int g) { return g == G_PISTOL || g == G_SMG || g == G_SHOTGUN; }
// on the gun in the hand (its matrix: grip at the origin, along +z, up +y)
static void drawOn(Prog& p, const Fighter& f, int g, const M4& gunM) {
    if (g == G_FISTS || g == G_LAUNCHER) return; build();
    if (f.optic && takesOptic(g)) { p.m4("uModel", mul(gunM, translate(V3(0, gunTopY[g] - 0.004f, gunMidZ[g] + (g == G_PISTOL ? -0.02f : 0.0f))))); (f.optic == 1 ? holoM : irM).draw(); }
    if (f.suppressor) { const float y = gunSightY[g] > -1 ? gunSightY[g] - 0.018f : 0.035f; p.m4("uModel", mul(gunM, translate(V3(0, y, gunEndZ[g] - 0.005f)))); suppM.draw(); }
}
// the view: how much more zoom it adds aiming down the sights; whether you see in heat
static float adsZoom(const Fighter& f, int g) { return scoped(g) ? 1.0f : f.optic == 1 ? 0.86f : f.optic == 2 ? 0.5f : 1.0f; }
static bool thermalView = false, cliHeat = false; static int thermalFrames = 0, swaps = 0;   // (swaps, 5.7.1 tests: U and J pressed)
   // (set each frame by showdown.h's camera: aiming with the IR scope; tests)
// ---- the airstrike ----
struct Strike { V3 at, dir; float t; int by; int dropped; };
static std::vector<Strike> strikes; static int called = 0, bombs = 0;
static const float MARK_T = 4.0f;   // (the smoke, then the jet)
static bool ready(const Fighter& f) { return f.strikes > 0; }
static void call(Fighter& f, V3 at) {
    if (f.strikes <= 0) return; f.strikes--; called++;
    V3 d = at - f.pos; d.y = 0; V3 dir = len(d) > 1 ? norm(V3(-d.z, 0, d.x)) : V3(1, 0, 0);   // (the run crosses the line from you to it)
    at.y = W.ground(at.x, at.z, at.y + 3); strikes.push_back({ at, dir, 0, f.id, 0 });
    if (&f == &me) say("AIRSTRIKE INBOUND", SAY_GOOD, 1.5f); else if (flatDist(at, me.pos) < 60) say("AIRSTRIKE! GET CLEAR", SAY_WARN, 1.5f);
    sfx(at, 900, 0.2f, 0.3f, 1, -200);
}
static void step(float dt) {
    if (cliHeat) thermalView = true;   // (--heat, tests: the heat view whatever the camera)
    for (size_t i = 0; i < strikes.size();) {
        Strike& s = strikes[i]; s.t += dt;
        if (s.t < MARK_T && gore::rr(0, 1) < dt * 22) spawn(s.at + V3(gore::rr(-0.3f, 0.3f), 0.2f, gore::rr(-0.3f, 0.3f)), V3(gore::rr(-0.4f, 0.4f), gore::rr(1.5f, 3.0f), gore::rr(-0.4f, 0.4f)), 2.2f, 0.5f, 1.4f, V3(0.9f, 0.12f, 0.08f), 0.7f, 0, 0.6f);   // the red smoke
        if (s.t > MARK_T - 1.2f && s.t - dt <= MARK_T - 1.2f) sfx(s.at, 140, 1.8f, 0.9f, 1, 120);   // (the jet's roar coming)
        while (s.dropped < 7 && s.t > MARK_T + 0.13f * s.dropped) { V3 b = s.at + s.dir * ((s.dropped - 3) * 8.0f); b.y = W.ground(b.x, b.z, b.y + 6) + 0.2f; explodeShell(b, s.by, false); s.dropped++; bombs++; }
        if (s.t > MARK_T + 3) { strikes[i] = strikes.back(); strikes.pop_back(); } else i++;
    }
}
// the jet: along the run, low, fast, from a kilometre off to a kilometre past
static Mesh* jetMesh = nullptr;
static void draw(Prog& p, bool lit) {
    if (!jetMesh) return;
    for (const Strike& s : strikes) { float u = (s.t - (MARK_T - 1.5f)) / 3.0f; if (u < 0 || u > 1) continue; V3 at = s.at + s.dir * ((u - 0.5f) * 700) + V3(0, 60, 0);
        if (lit) { p.v3("uPaint", V3(0.32f, 0.34f, 0.36f)); p.f1("uChrome", 0.3f); } p.m4("uModel", mul(translate(at), mul(rotY(atan2f(s.dir.x, s.dir.z)), scale(0.7f, 0.5f, 0.9f)))); jetMesh->draw(); if (lit) p.f1("uChrome", 0); }
}
}   // namespace kit
