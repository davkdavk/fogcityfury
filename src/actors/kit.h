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
static float scopeK();   // (showdown.h)
namespace kit {
static const float HOLO_HW = 0.0106f, HOLO_HH = 0.0083f;   // (5.8.2 the holo's window, half its width and height: the model and FS_POST's amber glass, hud.h)
// ---- attachments ----
static Mesh holoM, holoVM, irM, suppM, gogM; static bool built = false;   // (gogM: 5.8.0 the IR goggles lying as a pick-up)
static void build() {
    if (built || g_noGL) return; built = true;
    const V3 dark(0.035f, 0.035f, 0.04f), steel(0.1f, 0.1f, 0.11f), glass(0.6f, 0.9f, 1.0f), red(1.0f, 0.15f, 0.1f);
    {   // 5.7.2 the holographic sight (the user's picture): a chunky base with two buttons and a knob on its back, a hooded
        // window (its frame thick, front and back), a protective arch over it, and amber glass (no dot: the hologram is
        // only seen through it, showdown.h)
        MB m; const V3 btn(0.085f, 0.085f, 0.095f), arc(0.05f, 0.05f, 0.055f), amber(1.0f, 0.82f, 0.35f);
        m.abox(V3(0, 0.009f, 0.002f), V3(0.0135f, 0.009f, 0.024f), dark, 5);   // the base
        for (int sd = -1; sd <= 1; sd += 2) m.abox(V3(sd * 0.0125f, 0.0025f, -0.006f), V3(0.0025f, 0.0025f, 0.006f), steel, 5);   // the rail clamp
        const float wy = 0.0285f, hw = HOLO_HW, hh = HOLO_HH, t = 0.0005f;   // (5.8.2 the user: "the holo sight lens needs to be slightly bigger and the lens frame about 30% width so its more of a thick pinstripe")   // (5.7.3 the user: "make the frame and the lens housing thinner": half as thick)
          // the window: its middle's height, half width and height; the frame's thickness
        {   // the hood: one rounded frame round the window, from its back to its front (as in the user's picture)
            auto rr = [&](float ex, float r, std::vector<V3>& o) { o.clear(); const int N = 6;   // a rounded rectangle, ex out from the window's edge, anticlockwise
                for (int c = 0; c < 4; c++) { float ox = (c == 0 || c == 3) ? hw - 0.0028f : -hw + 0.0028f, oy = c < 2 ? hh - 0.0028f : -hh + 0.0028f;
                    for (int k = 0; k <= N; k++) { float an = (c * 90.0f + 90.0f * k / N) * 0.0174533f; o.push_back(V3(ox + cosf(an) * r, wy + oy + sinf(an) * r, 0)); } } };
            std::vector<V3> in, out; rr(0, 0.0028f, in); rr(t, 0.0028f + t, out); const float z0 = 0.0145f, z1 = 0.0205f;   // (5.8.2 a shallow ring round the glass: a deep hood showed its inside walls as a thick dark band)
            const size_t n = in.size();
            for (size_t i = 0; i < n; i++) { size_t j = (i + 1) % n; auto Z = [](V3 v, float z) { return V3(v.x, v.y, z); };
                m.quad(Z(out[i], z1), Z(out[j], z1), Z(in[j], z1), Z(in[i], z1), dark, 5); m.quad(Z(in[i], z0), Z(in[j], z0), Z(out[j], z0), Z(out[i], z0), dark, 5);
                m.quad(Z(out[i], z0), Z(out[j], z0), Z(out[j], z1), Z(out[i], z1), dark, 5); m.quad(Z(in[j], z0), Z(in[i], z0), Z(in[i], z1), Z(in[j], z1), dark, 5); }
        }
        {   // the arch over it all: a flat band up each side and over the top, its top corners rounded (the tube builder can't run straight up)
            std::vector<V3> c; const float ax = 0.0168f, y0 = 0.010f, yt = 0.0475f, r = 0.0085f, bw = 0.0024f, z0 = 0.0035f, z1 = 0.0115f;
            c.push_back(V3(-ax, y0, 0)); for (int k = 0; k <= 6; k++) { float an = (180.0f - 90.0f * k / 6) * 0.0174533f; c.push_back(V3(-ax + r + cosf(an) * r, yt - r + sinf(an) * r, 0)); }
            for (int k = 0; k <= 6; k++) { float an = (90.0f - 90.0f * k / 6) * 0.0174533f; c.push_back(V3(ax - r + cosf(an) * r, yt - r + sinf(an) * r, 0)); } c.push_back(V3(ax, y0, 0));
            std::vector<V3> in, out; for (size_t i = 0; i < c.size(); i++) { V3 tg = norm(c[std::min(i + 1, c.size() - 1)] - c[i > 0 ? i - 1 : 0]), nn(tg.y, -tg.x, 0); out.push_back(c[i] + nn * (bw * 0.5f)); in.push_back(c[i] - nn * (bw * 0.5f)); }
            auto Z = [](V3 v, float z) { return V3(v.x, v.y, z); };
            for (size_t i = 0; i + 1 < c.size(); i++) { size_t j = i + 1;   // (the path runs clockwise seen from behind: out is its outside)
                m.quad(Z(in[i], z1), Z(in[j], z1), Z(out[j], z1), Z(out[i], z1), arc, 5); m.quad(Z(out[i], z0), Z(out[j], z0), Z(in[j], z0), Z(in[i], z0), arc, 5);
                m.quad(Z(out[j], z0), Z(out[i], z0), Z(out[i], z1), Z(out[j], z1), arc, 5); m.quad(Z(in[i], z0), Z(in[j], z0), Z(in[j], z1), Z(in[i], z1), arc, 5);
                m.quad(Z(out[i], z1), Z(out[j], z1), Z(in[j], z1), Z(in[i], z1), arc, 5); m.quad(Z(in[i], z0), Z(in[j], z0), Z(out[j], z0), Z(out[i], z0), arc, 5);   // (both ways round: two-sided)
                m.quad(Z(out[i], z0), Z(out[j], z0), Z(out[j], z1), Z(out[i], z1), arc, 5); m.quad(Z(in[j], z0), Z(in[i], z0), Z(in[i], z1), Z(in[j], z1), arc, 5); }
        }
        for (int sd = -1; sd <= 1; sd += 2) m.abox(V3(sd * 0.0068f, 0.0075f, -0.0228f), V3(0.0038f, 0.0028f, 0.0012f), btn, 5);   // the buttons on its back
        { const int N = 12; const float kr = 0.0032f, ky = 0.0128f, kz0 = -0.0236f, kz1 = -0.0215f; V3 cen(0, ky, kz0);   // the knob: a short solid cylinder
          for (int k = 0; k < N; k++) { float a = 6.2832f * k / N, b = 6.2832f * (k + 1) / N; V3 p0(cosf(a) * kr, ky + sinf(a) * kr, 0), p1(cosf(b) * kr, ky + sinf(b) * kr, 0);
              m.quad(V3(p0.x, p0.y, kz1), V3(p1.x, p1.y, kz1), V3(p1.x, p1.y, kz0), V3(p0.x, p0.y, kz0), btn, 5); m.quad(cen, V3(p1.x, p1.y, kz0), V3(p0.x, p0.y, kz0), cen, btn, 5); } }
        holoVM.upload(m);   // (5.7.2 seen from your eye: without its glass, which FS_POST tints instead)
        m.abox(V3(0, wy, 0.0185f), V3(hw, hh, 0.0006f), amber, 2);   // the glass
        holoM.upload(m); }
    { MB m; gore::tubeAlong(m, { V3(0, 0.03f, -0.07f), V3(0, 0.03f, -0.045f), V3(0, 0.03f, 0.05f), V3(0, 0.03f, 0.075f) }, 0.022f, 0.026f, dark, 5);   // the IR scope: a fat tube, its mounts, its lens
      m.abox(V3(0, 0.008f, -0.02f), V3(0.006f, 0.01f, 0.008f), steel, 5); m.abox(V3(0, 0.008f, 0.03f), V3(0.006f, 0.01f, 0.008f), steel, 5);
      m.abox(V3(0, 0.03f, 0.0765f), V3(0.017f, 0.017f, 0.001f), V3(0.25f, 0.05f, 0.3f), 2); m.abox(V3(0.02f, 0.03f, 0.0f), V3(0.006f, 0.008f, 0.012f), steel, 5); irM.upload(m); }
    { MB m; gore::tubeAlong(m, { V3(0, 0, 0), V3(0, 0, 0.01f), V3(0, 0, 0.13f), V3(0, 0, 0.14f) }, 0.016f, 0.016f, dark, 5); suppM.upload(m); }   // the suppressor: a dark can
    {   // 5.8.0 the IR goggles as a pick-up: two round lenses in a frame, the strap a loop behind
        MB m; const V3 fr(0.05f, 0.05f, 0.055f), lens(0.55f, 0.05f, 0.04f);
        for (int sd = -1; sd <= 1; sd += 2) { gore::tubeAlong(m, { V3(sd * 0.034f, 0, 0), V3(sd * 0.034f, 0, 0.004f), V3(sd * 0.034f, 0, 0.024f), V3(sd * 0.034f, 0, 0.028f) }, 0.024f, 0.024f, fr, 5);
            m.abox(V3(sd * 0.034f, 0, 0.0285f), V3(0.017f, 0.017f, 0.001f), lens, 4); }
        m.abox(V3(0, 0, 0.014f), V3(0.012f, 0.008f, 0.01f), fr, 5);   // (the bridge)
        std::vector<V3> st; for (int k = 0; k <= 16; k++) { float a = 3.14159f * k / 16; st.push_back(V3(-cosf(a) * 0.06f, 0, -sinf(a) * 0.07f + 0.004f)); }
        gore::tubeAlong(m, st, 0.004f, 0.004f, fr, 5); gogM.upload(m); }
}
static bool scoped(int g) { return g == G_RIFLE || g == G_SNIPER; }
static bool takesOptic(int g) { return g == G_PISTOL || g == G_SMG || g == G_SHOTGUN; }
// on the gun in the hand (its matrix: grip at the origin, along +z, up +y)
static void drawOn(Prog& p, const Fighter& f, int g, const M4& gunM, bool eyeView = false) {
    if (g == G_FISTS || g == G_LAUNCHER) return; build();
    if (opticOn(f) && takesOptic(g)) { p.m4("uModel", mul(gunM, translate(V3(0, gunTopY[g] - 0.004f, gunMidZ[g] + (g == G_PISTOL ? -0.02f : 0.0f))))); (opticOn(f) == 1 ? (eyeView ? holoVM : holoM) : irM).draw(); }
    if (suppressed(f)) { const float y = gunSightY[g] > -1 ? gunSightY[g] - 0.018f : 0.035f; p.m4("uModel", mul(gunM, translate(V3(0, y, gunEndZ[g] - 0.005f)))); suppM.draw(); }
}
// the view: how much more zoom it adds aiming down the sights; whether you see in heat
static float adsZoom(const Fighter& f, int g) { return scoped(g) ? 1.0f : opticOn(f) == 1 ? 0.86f : opticOn(f) == 2 ? 0.5f : 1.0f; }
static float thermalK = 0;   // (5.8.1 how far the IR scope's heat is in: only once it's at your eye, showdown.h)
static bool thermalView = false, cliHeat = false; static int thermalFrames = 0, swaps = 0;   // (swaps, 5.7.1 tests: U and J pressed)
static float scrW = 1280, scrH = 720, heatU = 0.5f, heatV = 0.5f;   // (5.7.2 the scene's size this frame, hud.h; where the IR sight's circle is, 0 to 1 from the bottom left, showdown.h)
static float cliHeatR = 9;   // (--heatring R, tests: --heat's circle, a share of the height)
static V3 vmEye, vmTgt; static bool mainPass = false;   // (5.7.2 the camera this frame, hud.h: for the sight held up to your eye)
static float holoK = 0, holoU = 0.5f, holoV = 0.5f, holoW = 0.15f, holoH = 0.105f;   // (5.7.2 the holo's window this frame: how far up, its middle 0 to 1, its half width and height as shares of the height; showdown.h)
static float heatR() { if (cliHeat) return cliHeatR; float s = scopeK(); if (s > 0.5f) { float k = clampf((s - 0.55f) / 0.45f, 0, 1); k = k * k * (3 - 2 * k); return 0.46f * (2.6f - 1.6f * k); } return 0.34f; }   // (the heat only inside: the rifle's scope's glass, FS_POST's, or the IR sight's ring)
static V3 heatCentre() { return scopeK() > 0.5f ? V3(0.5f, 0.5f, 0) : V3(heatU, heatV, 0); }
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
static const float VM_EYE = 0.13f;   // (5.7.2 the holo held up to your eye: its back frame this far in front of it)
static V3 holoEyePt(int g) { return V3(0, gunTopY[g] - 0.004f + 0.0285f, gunMidZ[g] + (g == G_PISTOL ? -0.02f : 0.0f) - 0.003f); }   // (where on the gun your eye looks through: the back of the window, in the gun's frame)
// 5.8.0 (the user: "a pair of glasses you pick up and you can enable a cone out to the world of infrared sight, just like
// the headlights in midnight ... All in third person view. The glasses glow when used"). IR goggles (bag 8, L): a cone
// from your eyes the way you look, 32 degrees each side and 45 m long; inside it the world in heat (FS_POST, from the depth)
// and the fighters white hot; the goggles' lenses glow red while on (ualbody.h). Bots wear theirs on at night
static const float IR_RANGE = 32, IR_COS = 0.848f;   // (5.8.3 32 m: at 45 the end was so far off that perspective flattened any curve)
static float irK = 0; static V3 irApex, irDir(0, 0, 1); static int irFrames = 0, cliGoggles = 0;   // (irFrames, tests; cliGoggles: --goggles, on from the start)
// 6.2.1 (the user: "the IR goggles need to cast from where the face is pointing"): it went the camera's way, over your shoulder. The
// head as it is drawn says where from and which way (ualbody.h, faceAt), eased so that a step's nod does not shake it
static float faceT = -9;
static void face(V3 d, float dt) { if (len(d) < 0.01f) return; d = norm(d); d.y = clampf(d.y, -0.7f, 0.6f); if (dot(d, irDir) < -0.9f) irDir = norm(irDir + yawRight(atan2f(d.x, d.z)) * 0.3f); irDir = norm(irDir + (norm(d) - irDir) * (1 - expf(-16 * dt))); }
static void faceAt(V3 at, V3 d) { const float dt = clampf(T - faceT, 0, 0.1f); if (T == faceT) return; irApex = at; face(d, faceT < 0 ? 1.0f : dt); faceT = T; }
// 6.2.2 (the user: "the glasses need to have a little pivot in directions when you move the mouse around so you can point where you
// are looking in the dark just enough so its directional"): with them on your head turns after the mouse, as far as a neck does,
// and the beam with it. Looking right behind you it comes back to the front
static float lookYaw = 0, lookPitch = 0;
static void stepLook(bool on, float dt) {
    const float d = wrapPi(footYaw - me.yaw), back = 1 - smooth(2.1f, 2.8f, fabsf(d)), k = 1 - expf(-11 * dt);
    lookYaw += ((on ? clampf(d, -0.65f, 0.65f) * back : 0.0f) - lookYaw) * k; lookPitch += ((on ? clampf(-footPitch + 0.08f, -0.42f, 0.35f) : 0.0f) - lookPitch) * k;
}
static bool gogglesOn(const Fighter& f) { return f.on && f.alive && (f.bag & 8) && f.goggles && !f.headOff; }
// 5.8.1 (the user: "Should the effect be light dependant?"): the heat views read temperatures, not light. While one is on
// (heatOut), every solid thing drawn into the scene writes its own (FS_COMMON finish, into the alpha) and FS_POST shades
// from those: the world its own even warmth (cooler at night), the living white hot, the dead cooling over a minute and a
// half, a car as warm as it has been driven, wreckage hot as it burns and cooling after; sky and sea cold, flame hot
static bool heatOut = false; static float ambT = 0.3f, diedAt[64];
static float bodyTemp(const Fighter& f) { if (f.alive) return 0.95f; float a = T - diedAt[f.id & 63]; return ambT + (0.9f - ambT) * expf(-a / 35.0f); }
static float carTemp(float heat) { return ambT + (0.92f - ambT) * heat * 0.85f; }
static float wreckTemp(float age) { return ambT + (0.97f - ambT) * expf(-age / 45.0f); }
static float ambient() { return ambT; }
static void temp(Prog& p, float t) { if (heatOut && p.has("uTemp")) p.f1("uTemp", t); }
static void stepIR(float dt) {
    if (cliGoggles && me.on && me.alive && !(me.bag & 8)) { me.bag |= 8; me.goggles = true; }
    const bool night = W.def && W.def->night; for (auto& f : fighters) if (&f != &me && (f.bag & 8)) f.goggles = night;   // (bots: on at night)
    stepLook(gogglesOn(me), dt); irK += ((gogglesOn(me) ? 1.0f : 0.0f) - irK) * std::min(1.0f, dt * 5); if (irK > 0.3f) irFrames++;
    for (auto& f : fighters) { static bool was[64]; if (was[f.id & 63] && !f.alive) diedAt[f.id & 63] = T; was[f.id & 63] = f.alive; }   // (5.8.1 when each fell: their body cools)
    ambT = W.def && W.def->night ? 0.2f : 0.3f; heatOut = irK > 0.01f || thermalView;
    if (T - faceT > 0.12f || T < faceT) {   // 6.2.1 no head drawn (down a scope, or no picture): by the way the body faces, and how far up or down you aim
        const V3 f = yawDir(me.yaw + lookYaw); irApex = me.pos + V3(0, headY(me), 0) + f * 0.12f; face(f * cosf(lookPitch) + V3(0, sinf(lookPitch), 0), dt); }   // (5.8.3 nearly level, as headlights: the camera looks down over your shoulder, and a beam that steep ended in its own straight top edge)
}
static void step(float dt) {
    stepIR(dt);
    if (cliHeat) { thermalView = true; thermalK = 1; }   // (--heat, tests: the heat view whatever the camera)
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
// 6.2.2 (the user: "pressing the weapon number again turns IR on and off for that weapon if it has a scope"; "H is ... Goggles on and
// off"). Each gun keeps its own setting. A pad: D-pad left the scope, right the goggles; by touch the gun picked again in its menu
static void tapGun() {
    if (!me.on || !me.alive || me.gun == G_FISTS || me.gun == G_LAUNCHER) return;
    if (!gunIR(me)) { if ((me.bag & 8) || hasScope(me, me.gun)) say((me.bag & 8) ? "NO SCOPE ON THIS GUN" : "SCOPE HEAT VISION NEEDS IR GOGGLES", SAY_INFO, 1.2f); return; }
    me.irOff ^= (uint8_t)(1 << me.gun); kit::swaps++; const bool on = opticOn(me) == 2; tone(on ? 1250 : 700, 0.06f, 0.25f, 2, on ? 300 : -200); char b[48]; snprintf(b, sizeof b, "%s SCOPE: IR %s", GUNS[me.gun].name, on ? "ON" : "OFF"); say(b, V3(1.0f, 0.35f, 0.25f), 1.2f);
}
static void tapGoggles() {
    if (!me.on || !me.alive) return; if (!(me.bag & 8)) { if (br::on) say("NO IR GOGGLES", SAY_INFO, 0.9f); return; }
    me.goggles = !me.goggles; kit::swaps++; if (me.goggles) placedSfx(gsfx::S_CHARGE, me.pos + V3(0, 1.6f, 0), 0.6f); say(me.goggles ? "IR GOGGLES ON" : "IR GOGGLES OFF", V3(1.0f, 0.35f, 0.25f), 1.2f);
}
// 6.2.2 (the user: "need to be able to collect medkits"): up to MEDS of them go in your bag when you are not badly hurt, and 7 (D-pad
// down, HEAL by touch) uses one. Badly hurt, one you pick up is used at once, as before. A bot keeps one, for a quiet moment
static int medsKept = 0, medsUsed = 0;
static bool useMed(Fighter& f) {
    if (!f.on || !f.alive || f.meds <= 0 || f.hp >= 100) return false; f.meds--; f.hp = std::min(100.0f, f.hp + 50); medsUsed++; placedSfx(gsfx::S_HEAL, f.pos + V3(0, 1, 0), &f == &me ? 0.8f : 0.5f);
    for (int k = 0; k < 10; k++) spawn(f.pos + V3(gore::rr(-0.4f, 0.4f), gore::rr(0.3f, 1.6f), gore::rr(-0.4f, 0.4f)), V3(0, gore::rr(0.5f, 1.4f), 0), 0.6f, 0.07f, 0, V3(1, 4, 1.4f), 0.9f, 1, 0); return true;
}
static void tapMed() { if (!me.on || !me.alive) return; if (me.meds <= 0) { say("NO MEDKITS", SAY_INFO, 0.9f); return; } if (me.hp >= 100) { say("HEALTH FULL", SAY_INFO, 0.9f); return; } if (useMed(me)) { char b[40]; snprintf(b, sizeof b, "+50  (%d LEFT)", me.meds); say(b, SAY_GOOD, 1.0f); } }
static void stepMeds() { static bool done = false; if (const char* e = done ? nullptr : getenv("FCF_MEDTEST")) if (me.on && me.alive && T > 0.6f) { done = true; me.hp = (float)atof(e); me.meds = 2; }   // (tests: that much health and two medkits)
    for (Fighter& f : fighters) if (&f != &me && f.on && f.alive && !f.remote && f.meds > 0 && f.hp < 50 && f.hitByT > 2.5f) useMed(f); }
