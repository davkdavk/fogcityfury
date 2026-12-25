// ufo.h - the golden UFO and the space race
// 6.0 out of game.cpp, word for word. Part of the one translation unit: it uses what is included above it (docs/MODULES.md).
#pragma once
// ---- the golden UFO and the space race ----
// In free roam (offline, or on a roam server) a golden UFO hovers over a clearing on every track, its beam reaching up
// into the sky. Park under it for two seconds: ten seconds later you (offline) or everyone (online: the server counts
// down) race the secret space track. After the race: offline back to the title screen, online back to roaming.
namespace secret {
static Mesh ufo, beam; static bool built = false;
static const float HOLD = 2.0f, WAIT = 10.0f;
static float launchT = -1, holdT = 0, sendT = 0;   // offline: seconds to the launch (-1: none); parked under it this long; online: still telling the server
static int savedTrack = -1, savedMode = 1, launches = 0; static bool on = false;   // offline: in the space race, and where to go back to
static bool shown() { return W.hasUfo && exploreMode && !W.space && (state == RACE || state == PAUSED); }
static V3 ufoPos() { return W.ufoAt + V3(0, 5.5f + 0.35f * sinf(T * 1.3f), 0); }
static bool online() { return netRace && nc.on; }
static float countdownLeft() { return online() ? (nc.phase == net::ROAM && nc.phaseT > 0 ? nc.phaseT : -1.0f) : launchT; }
static void build() {
    built = true; using namespace mech; const V3 GOLD(1, 1, 1), DARK(0.35f, 0.25f, 0.08f), GLOW(1.1f, 0.85f, 0.35f);
    { MB m;   // the Wardens' saucer, all in gold (paint: the program's uPaint, with chrome)
        cyl(m, V3(0, 0, 0), V3(0, 0.9f, 0), 2.2f, 4.6f, 28, GOLD, 1); cyl(m, V3(0, 0.9f, 0), V3(0, 1.25f, 0), 4.6f, 4.5f, 28, GOLD, 1);
        cyl(m, V3(0, 1.25f, 0), V3(0, 1.9f, 0), 4.5f, 2.4f, 28, GOLD, 1); cyl(m, V3(0, 1.9f, 0), V3(0, 2.15f, 0), 2.4f, 2.2f, 24, DARK, 0);
        cyl(m, V3(0, 2.15f, 0), V3(0, 3.0f, 0), 2.0f, 0.7f, 20, GLOW, 3);
        for (int i = 0; i < 12; i++) { float a = i * 0.5236f; abox(m, V3(cosf(a) * 4.62f, 1.07f, sinf(a) * 4.62f), V3(0.22f, 0.12f, 0.22f), i % 2 ? V3(1.2f, 0.95f, 0.4f) : V3(1.0f, 1.0f, 1.0f), 3); }
        cyl(m, V3(0, -0.06f, 0), V3(0, 0.02f, 0), 1.8f, 1.8f, 20, GLOW, 4);
        ufo.upload(m, "gold-ufo");
    }
    { MB m;   // the beam: three crossed sheets (so it never shows edge on), bright up the middle, fading out to the sides and up high
        const int NY = 10; const float TOP = 900;
        for (int k = 0; k < 3; k++) { float a = k * 1.0472f; V3 sd(cosf(a), 0, sinf(a));
            for (int j = 0; j < NY; j++) { float y0 = TOP * powf((float)j / NY, 1.6f), y1 = TOP * powf((float)(j + 1) / NY, 1.6f), w0 = 1.6f + y0 * 0.006f, w1 = 1.6f + y1 * 0.006f;
                V3 c0 = V3(1.0f, 0.78f, 0.30f) * (0.55f * expf(-y0 / 420)), c1 = V3(1.0f, 0.78f, 0.30f) * (0.55f * expf(-y1 / 420)), z(0, 0, 0), dn(0, -1, 0);
                unsigned q = m.add(sd * -w0 + V3(0, y0, 0), dn, z, 0, 0, 6); m.add(V3(0, y0, 0), dn, c0, 0, 0, 6); m.add(sd * w0 + V3(0, y0, 0), dn, z, 0, 0, 6);
                m.add(sd * -w1 + V3(0, y1, 0), dn, z, 0, 0, 6); m.add(V3(0, y1, 0), dn, c1, 0, 0, 6); m.add(sd * w1 + V3(0, y1, 0), dn, z, 0, 0, 6);
                m.idx.insert(m.idx.end(), { q, q + 1, q + 4, q, q + 4, q + 3, q + 1, q + 2, q + 5, q + 1, q + 5, q + 4 });
#ifdef FCF_XENOS_CULL
                for (int t = 0; t < 4; t++) m.triTags.push_back(-1);
#endif
            } }
        beam.upload(m, "ufo-beam");
    }
}
static void drawUfo(Prog& p, bool lit) {
    if (!shown() || len(W.ufoAt - camPos) > 1600) return; if (!built) build();
    if (lit) { p.v3("uPaint", V3(1.0f, 0.72f, 0.20f)); p.f1("uChrome", 0.55f); p.f1("uBrake", 0.6f + 0.4f * sinf(T * 5)); p.f1("uBurnt", 0); p.f1("uGone", 0); }
    p.m4("uModel", mul(translate(ufoPos()), mul(rotY(T * 0.4f), scale(1.6f, 1.6f, 1.6f)))); ufo.draw();
    if (lit) { p.f1("uChrome", 0); p.f1("uBrake", 0); }
}
static void drawBeam(Prog& p) {   // (p: the world program, already set up; drawn added onto what is behind it)
    if (!shown()) return; if (!built) build();
    gfx::blend(gfx::B_ADD); gfx::depthWrite(false); p.m4("uModel", translate(ufoPos() + V3(0, 3.0f, 0))); beam.draw(); p.m4("uModel", ident()); gfx::depthWrite(true); gfx::blend(gfx::B_OFF);
}
static void launch() {   // offline: off to space
    savedTrack = W.id; savedMode = selMode; on = true; launches++; launchT = -1; selMode = 0; champOn = false;
    loadTrack(spaceTrack()); startRace(); say("SPACE RACE  -  DON'T FALL OFF", SAY_INFO, 3.5f);
}
static void comeBack() {   // offline: the space race is over (or quit): back where we were
    if (!on) return; on = false; selMode = savedMode; exploreMode = false; if (savedTrack >= 0) { selTrack = savedTrack; loadTrack(savedTrack); }
}
static void step(float dt) {
    if (W.space) weather = W_CLEAR;
    bool roam = state == RACE && exploreMode && !W.space && W.hasUfo && countdown <= 0;
    if (!roam) { holdT = 0; if (state != RACE && state != PAUSED) launchT = -1; return; }
    if (cliUfoGo) { cliUfoGo = false; placeOnGrid(player, 0, 0); player.pos = V3(W.ufoAt.x, W.ground(W.ufoAt.x, W.ufoAt.z, W.ufoAt.y + 2), W.ufoAt.z); }   // (--ufogo, tests: start under it)
    V3 c = avatarPos(); float dx = c.x - W.ufoAt.x, dz = c.z - W.ufoAt.z; bool counting = countdownLeft() > 0;
    bool under = !q2Deep(c) && dx * dx + dz * dz < 9 * 9 &&   /* (6.6 not from the base below it) */ !player.dead && (me.on || len(player.vel) < 4);
    if (under && !counting) holdT += dt; else holdT = std::max(0.0f, holdT - dt * 2);
    if (holdT >= HOLD) { holdT = 0; tone(330, 0.5f, 0.5f, 2, 330); tone(495, 0.7f, 0.4f, 2, 495, 0.15f); if (online()) sendT = 2; else launchT = WAIT; }
    if (sendT > 0) { static float gap = 0; sendT -= dt; gap -= dt; if (counting) sendT = 0; else if (gap <= 0) { gap = 0.25f; netSpaceRequest(); } }
    if (!online() && launchT >= 0) { launchT -= dt; if (launchT <= 0) launch(); }
}
static void hud(float Wd, float Hd) {
    if (!shown() || state != RACE) return; char b[64];
    float left = countdownLeft();
    if (left > 0) { snprintf(b, sizeof b, "SPACE RACE IN %d", (int)ceilf(left)); ui.text(Wd / 2, 150, 6, V3(1, 0.8f, 0.3f), b, 1, 1, 0.12f);
        ui.text(Wd / 2, 215, 2.5f, V3(0.85f, 0.9f, 1), online() ? "EVERYONE IS GOING TO SPACE" : "GET READY", 1); return; }
    float d = len(avatarPos() - W.ufoAt);
    if (holdT > 0.05f) { snprintf(b, sizeof b, "HOLD STILL...  %d%%", (int)(holdT / HOLD * 100)); ui.text(Wd / 2, Hd - 200, 3.5f, V3(1, 0.8f, 0.3f), b, 1); }
    else if (d < 160) ui.text(Wd / 2, Hd - 200, 2.6f, V3(1, 0.85f, 0.4f), "THE GOLDEN UFO - PARK UNDER IT TO GO TO SPACE", 1);
}
}   // namespace secret
