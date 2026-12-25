// cactus.h - 3.6.10.52 the Giant Cactus: Dust Bowl's last challenge before the portal (the user: "a giant angry cactus to
// defeat as the last challenge before the portal"). An original design, made for the game.
//
// On a desert track, roaming, once your other objectives are done it bursts up out of the sand 70 m or so ahead of you:
// a saguaro 24 m tall, two arms up like a hold-up, ribbed and spined, with a scowl (heavy brows, red eyes, a jagged
// mouth) and a crown of pink flowers. It sways, turns to face you and fights:
//   - spine volleys: a fan of spines at you every few seconds (a car loses a little each, on foot it hurts);
//   - a ground slam when you're close: it throws itself down on its arms, and a shockwave bounces your car and hurts
//     you on foot. Stay back, or be quick.
// At half its health it is furious: faster volleys, a slam sooner, its flowers gone red.
// Everything hurts it: gunfire anywhere on it, rockets, a launcher's rounds and grenades (blasts hurt most), and your
// bumper (it is solid: a ram knocks you back). Down, it topples over and crumbles into the sand; the portal opens.
// Offline only; its dice are its own.
#pragma once
static void panel(float x, float y, float w, float h, float a);   // (hud.h)
namespace cactus {
enum St { GONE, RISE, STAND, FALL };
struct Spine { V3 p, v; float life; };
static int st = GONE, downed = 0, rises = 0, volleys = 0, slams = 0, spinesHit = 0, shotsTaken = 0, blastsTaken = 0, rams = 0, forTrack = -999;
static V3 at; static float yaw = 0, t = 0, hp = 0, rise = 0, hurtT = 0, volleyT = 3, slamT = 0, slamCD = 6, fallT = 0, roarT = 0;
static const float HP = 1500, HEIGHT = 24, R_TRUNK = 2.6f, DEPTH = 26;
static std::vector<Spine> spines;
static Rng r;
static bool want = false, cliNow = false;
static void now() { cliNow = true; }   // want: objectives.h asks for it (the rest done); cliNow: --cactusnow (tests)
static Mesh mTrunk, mArm, mFace, mCrown, mCrownRed, mSpine; static bool built = false;

static void reset() { st = GONE; spines.clear(); hp = HP; forTrack = W.id; r.s = 0x9e3779b9u ^ (unsigned)(W.def ? W.def->seed * 2246822519u : 7u); }
static bool active() { return W.desert() && !W.space && state == RACE && exploreMode && !nc.on && !netRace && !showdownOn && !trialMode; }
static bool up() { return st == STAND || st == RISE; }
static bool angry() { return hp < HP * 0.5f; }
static int count() { return st == STAND ? 1 : 0; }
static V3 posOf(int) { return at + V3(0, rise + 12, 0); }   // (rockets go for its middle)
static V3 target() { return me.on ? me.pos + V3(0, 1.0f, 0) : player.pos + V3(0, 0.7f, 0); }

static void dust(V3 c, int n, float spread) {
    for (int i = 0; i < n; i++) { float a = r.r(0, 6.283f), d = r.r(0, spread); spawn(c + V3(cosf(a) * d, r.r(0, 2), sinf(a) * d), V3(cosf(a) * r.r(1, 6), r.r(1, 7), sinf(a) * r.r(1, 6)), r.r(1.5f, 3), r.r(1.5f, 3), 2.0f, V3(0.72f, 0.58f, 0.40f), 0.55f, 0, -2); }
}
static void hurt(float dmg, V3 where) {
    if (!up() || dmg <= 0) return; hp -= dmg; hurtT = 0.25f;
    for (int i = 0; i < 6; i++) spawn(where, V3(r.r(-4, 4), r.r(1, 5), r.r(-4, 4)), 0.4f, 0.12f, 0.5f, V3(0.35f, 0.75f, 0.25f), 0.9f, 0, -9);   // (green pulp)
    if (hp <= 0 && st != FALL) { st = FALL; fallT = 0; downed++; spines.clear(); say("THE GIANT CACTUS IS DOWN!", SAY_GOOD, 3.0f); sfx(at, 55, 1.4f, 1.0f, 0, -50); shake = std::max(shake, 0.6f); }
    else if (hp < HP * 0.5f && hp + dmg >= HP * 0.5f) { say("THE CACTUS IS FURIOUS!", SAY_WARN, 2.2f); roarT = 1.2f; sfx(at, 70, 1.0f, 1.0f, 0, -60); }
}
// a blast (a rocket, a launcher's round, a grenade): a big bite if it reaches the trunk or an arm
static void blastAt(V3 p, float rad) {
    if (!up()) return; V3 d = p - at; d.y = 0; float y = p.y - (at.y + rise);
    if (len(d) < R_TRUNK + 4.5f + rad && y > -3 && y < HEIGHT + 3) { blastsTaken++; hurt(250, p); }   // (six do it)
}
// a shot along o + d t: the trunk, a cylinder; the arms, two more (to t at most maxT)
static bool hitLine(V3 o, V3 d, float maxT, float& tHit) {
    if (!up()) return false; bool hit = false; float base = at.y + rise;
    auto cylHit = [&](V3 c, float rad, float y0, float y1) {   // an upright cylinder at c
        float ox = o.x - c.x, oz = o.z - c.z, a = d.x * d.x + d.z * d.z, b = 2 * (ox * d.x + oz * d.z), cc = ox * ox + oz * oz - rad * rad; if (a < 1e-6f) return;
        float disc = b * b - 4 * a * cc; if (disc < 0) return; float tt = (-b - sqrtf(disc)) / (2 * a); if (tt < 0) tt = (-b + sqrtf(disc)) / (2 * a);
        if (tt < 0 || tt > maxT) return; float y = o.y + d.y * tt; if (y < y0 || y > y1) return; if (!hit || tt < tHit) { tHit = tt; hit = true; } };
    cylHit(at, R_TRUNK, base - 2, base + HEIGHT);
    V3 side(cosf(yaw), 0, -sinf(yaw));
    for (int s = -1; s <= 1; s += 2) cylHit(at + side * (s * 6.4f), 1.5f, base + 10, base + 19);
    return hit;
}
static void shot(float dmg, V3 where) { shotsTaken++; hurt(dmg, where); }

// where it comes up: ahead of you, on dry ground off the road if it can be
static bool place() {
    V3 a = me.on ? me.pos : player.pos; float look = me.on ? footYaw : player.yaw; V3 f(sinf(look), 0, cosf(look)), sd(f.z, 0, -f.x);
    for (int tries = 0; tries < 40; tries++) {
        float dist = r.r(55, 85), lat = r.r(-30, 30); V3 p = a + f * dist + sd * lat;
        if (W.HW(p.x, p.z) < 0.5f || W.dry(p.x, p.z)) continue; if (tries < 30 && W.RD(p.x, p.z) < 12) continue;
        if (W.ground(p.x, p.z, W.H(p.x, p.z) + 30) > W.H(p.x, p.z) + 1.5f) continue;   // (not in a building)
        at = V3(p.x, W.H(p.x, p.z), p.z); return true;
    }
    return false;
}

static void step(float dt) {
    if (forTrack != W.id) reset();
    for (int i = (int)spines.size() - 1; i >= 0; i--) {
        Spine& s = spines[i]; s.life -= dt; s.v.y -= 4 * dt; s.p = s.p + s.v * dt; bool done = s.life <= 0;
        if (!done) { V3 tg = target(); if (len(tg - s.p) < (me.on ? 1.0f : 2.2f)) { spinesHit++; done = true;
            if (me.on) damageFighter(me, 4, -1, norm(s.v)); else { if (carDamageOn()) damageCar(4); shake = std::max(shake, 0.25f); }
            spawn(s.p, V3(0, 2, 0), 0.3f, 0.1f, 0, V3(0.9f, 0.85f, 0.6f), 0.8f, 0, -3); } }
        if (!done && s.p.y < W.ground(s.p.x, s.p.z, s.p.y + 1)) done = true;
        if (done) spines.erase(spines.begin() + i);
    }
    if (!active()) { if (st != GONE) st = GONE; spines.clear(); return; }
    if (countdown > 0) return;
    t += dt; hurtT = std::max(0.0f, hurtT - dt); roarT = std::max(0.0f, roarT - dt);
    V3 tg = target(); V3 to = tg - at; const float up = fabsf(to.y); to.y = 0; float far = up > 200 ? 1e6f : len(to);
    switch (st) {
    case GONE:
        if ((want || cliNow) && place()) { cliNow = false; st = RISE; t = 0; hp = HP; rise = -DEPTH; rises++; yaw = atan2f(to.x, to.z); volleyT = 4; slamCD = 6;
            say("THE GIANT CACTUS RISES: BRING IT DOWN TO OPEN THE PORTAL", SAY_WARN, 3.0f); sfx(at, 50, 2.5f, 1.0f, 0, 40); shake = std::max(shake, 0.5f); }
        break;
    case RISE: rise = -DEPTH * (1 - std::min(t / 3.0f, 1.0f)); if (r.f() < dt * 40) dust(at, 4, 7); if (t >= 3.0f) { st = STAND; t = 0; rise = 0; roarT = 1.0f; } break;
    case FALL: { fallT += dt; if (r.f() < dt * 30) dust(at, 4, 8); if (fallT > 2.0f && fallT - dt <= 2.0f) { dust(at + V3(sinf(yaw), 0, cosf(yaw)) * 14, 60, 10); shake = std::max(shake, 0.9f); sfx(at, 45, 1.2f, 1.0f, 0, -40); }
        if (fallT > 2.6f) rise -= dt * 6; if (fallT > 7) st = GONE; break; }
    case STAND: {
        float wantY = atan2f(to.x, to.z), dd = wantY - yaw; while (dd > 3.14159f) dd -= 6.28318f; while (dd < -3.14159f) dd += 6.28318f; yaw += clampf(dd, -0.6f * dt, 0.6f * dt);
        // spines: a fan of them at you
        volleyT -= dt;
        if (volleyT <= 0 && far < 160 && slamT <= 0) { volleys++; int n = angry() ? 11 : 7; V3 from = at + V3(0, 14 + rise, 0);
            for (int k = 0; k < n; k++) { float tf = clampf(len(tg - from) / 55, 0.4f, 2.5f); V3 aim = tg + (me.on ? me.vel : player.vel) * tf * 0.6f + V3(r.r(-5, 5), 0, r.r(-5, 5)) * (0.6f + 0.25f * (k % 3));
                V3 v = (aim - from) * (1 / tf); v.y += 0.5f * 4 * tf; spines.push_back({ from + V3(r.r(-1, 1), r.r(-3, 3), r.r(-1, 1)), v, 4 }); }
            sfx(from, 300, 0.25f, 0.8f * nearK(from), 0, 200); volleyT = angry() ? r.r(1.6f, 2.4f) : r.r(2.8f, 4.0f); }
        // the slam: close by, down on its arms; a shockwave out across the sand
        slamCD -= dt;
        if (slamT <= 0 && slamCD <= 0 && far < (angry() ? 26.0f : 20.0f)) { slamT = 1.6f; slams++; }
        if (slamT > 0) { float was = slamT; slamT -= dt;
            if (was > 0.6f && slamT <= 0.6f) { dust(at, 60, 16); shake = std::max(shake, 0.9f); sfx(at, 40, 0.9f, 1.0f, 0, -30);
                if (far < 30) { float k = 1 - far / 30; if (me.on) damageFighter(me, 30 * k, -1, norm(to)); else { player.vel.y += 9 * k; player.vel = player.vel + norm(to) * (10 * k); if (carDamageOn()) damageCar(12 * k); } } }
            if (slamT <= 0) slamCD = angry() ? r.r(4, 6) : r.r(7, 10); }
        // your bumper: it is solid
        if (!me.on && !player.dead && far < R_TRUNK + 2.4f) { V3 n = norm(V3(player.pos.x - at.x, 0, player.pos.z - at.z)); float vn = dot(player.vel, n);
            if (vn < 0) { float sp = -vn; player.vel = player.vel - n * (vn * 1.6f); player.pos = at + n * (R_TRUNK + 2.4f) + V3(0, player.pos.y - at.y, 0); if (sp > 8) { rams++; hurt(sp * 3, at + n * R_TRUNK + V3(0, 1.5f, 0)); if (carDamageOn()) damageCar(sp * 0.4f); shake = std::max(shake, 0.6f); } } }
        if (me.on && far < R_TRUNK + 0.6f) { V3 n = norm(V3(me.pos.x - at.x, 0, me.pos.z - at.z)); me.pos = at + n * (R_TRUNK + 0.6f) + V3(0, me.pos.y - at.y, 0); damageFighter(me, 20 * dt, -1, n); }   // (its spines)
        break; }
    }
}

// --- the look: built once, drawn from parts ---
static void build() {
    built = true; const V3 g1(0.24f, 0.45f, 0.20f), g2(0.17f, 0.34f, 0.15f), spineC(0.93f, 0.90f, 0.72f);
    auto ribbed = [&](MB& m, V3 a, V3 b, float rad, bool cap) {   // a ribbed column: alternate light and dark ribs, with rows of spines
        const int SEG = 16; V3 ax = norm(b - a), ref = fabsf(ax.y) < 0.9f ? V3(0, 1, 0) : V3(1, 0, 0), u = norm(cross(ax, ref)), w = cross(ax, u); float L = len(b - a);
        for (int i = 0; i < SEG; i++) { float a0 = 6.2831853f * i / SEG, a1 = 6.2831853f * (i + 1) / SEG, r0 = rad * (i % 2 ? 0.9f : 1.0f), r1 = rad * ((i + 1) % 2 ? 0.9f : 1.0f);
            V3 p0 = u * (cosf(a0) * r0) + w * (sinf(a0) * r0), p1 = u * (cosf(a1) * r1) + w * (sinf(a1) * r1);
            m.quad(a + p0, a + p1, b + p1, b + p0, i % 2 ? g2 : g1, 0);
            if (i % 2 == 0) for (float s = 0.6f; s < L - 0.3f; s += 1.1f) { V3 c = a + ax * s + p0 * 1.02f, o = norm(p0) * 0.55f; m.tri(c, c + o + ax * 0.08f, c + ax * 0.16f, spineC, 0); m.tri(c, c + ax * 0.16f, c + o + ax * 0.08f, spineC, 0); } }
        if (cap) { V3 top = b + ax * (rad * 0.7f); for (int i = 0; i < SEG; i++) { float a0 = 6.2831853f * i / SEG, a1 = 6.2831853f * (i + 1) / SEG; m.tri(b + u * (cosf(a0) * rad) + w * (sinf(a0) * rad), b + u * (cosf(a1) * rad) + w * (sinf(a1) * rad), top, i % 2 ? g2 : g1, 0); } }
    };
    { MB m; ribbed(m, V3(0, -DEPTH, 0), V3(0, HEIGHT - 1.8f, 0), R_TRUNK, true); mTrunk.upload(m, "cactus trunk"); }
    { MB m; ribbed(m, V3(0, 0, 0), V3(0, 0, 3.6f), 1.5f, false); ribbed(m, V3(0, 0, 3.6f), V3(0, 7.5f, 3.9f), 1.5f, true); mArm.upload(m, "cactus arm"); }   // (out, then up)
    { MB m; const V3 eye(1.0f, 0.12f, 0.05f), brow(0.08f, 0.16f, 0.07f), mouth(0.10f, 0.03f, 0.02f), tooth(0.95f, 0.93f, 0.85f);   // the scowl, on the trunk's front (z = R_TRUNK)
      float zf = R_TRUNK + 0.05f;
      for (int s = -1; s <= 1; s += 2) {
          m.box(s * 1.0f, zf, 0.45f, 0.12f, 0, 17.8f, 18.4f, eye, 6, eye, 6);                                           // red eyes, glowing
          V3 b0(s * 0.35f, 18.7f, zf + 0.12f), b1(s * 1.75f, 19.5f, zf + 0.12f);                                          // brows, down at the middle: furious
          m.quad(b0 + V3(0, -0.25f, 0), b1 + V3(0, -0.25f, 0), b1 + V3(0, 0.25f, 0), b0 + V3(0, 0.25f, 0), brow, 0); }
      m.box(0, zf, 1.4f, 0.1f, 0, 15.2f, 16.3f, mouth, 0, mouth, 0);                                                      // the mouth
      for (int k = 0; k < 6; k++) { float x = -1.2f + k * 0.48f; V3 a(x, 16.3f, zf + 0.12f), b(x + 0.48f, 16.3f, zf + 0.12f), c(x + 0.24f, 15.75f, zf + 0.12f); m.tri(a, c, b, tooth, 0);   // jagged teeth, top
          V3 d(x, 15.2f, zf + 0.12f), e(x + 0.48f, 15.2f, zf + 0.12f), f2(x + 0.24f, 15.65f, zf + 0.12f); m.tri(d, e, f2, tooth, 0); }
      mFace.upload(m, "cactus face"); }
    for (int red = 0; red < 2; red++) { MB m; V3 pet = red ? V3(1.0f, 0.12f, 0.08f) : V3(1.0f, 0.45f, 0.75f), mid(1.0f, 0.85f, 0.2f);   // the crown of flowers (red: furious)
      for (int k = 0; k < 7; k++) { float a = k * 0.8976f; V3 c(cosf(a) * 1.6f, HEIGHT - 0.2f + 0.3f * (k % 2), sinf(a) * 1.6f);
          for (int p = 0; p < 5; p++) { float b = p * 1.2566f; V3 o(cosf(b) * 0.75f, 0.25f, sinf(b) * 0.75f); m.tri(c, c + o + V3(-o.z, 0, o.x) * 0.4f, c + o - V3(-o.z, 0, o.x) * 0.4f, pet, 6); m.tri(c, c + o - V3(-o.z, 0, o.x) * 0.4f, c + o + V3(-o.z, 0, o.x) * 0.4f, pet, 6); }
          m.box(c.x, c.z, 0.2f, 0.2f, 0, c.y, c.y + 0.3f, mid, 6, mid, 6); }
      (red ? mCrownRed : mCrown).upload(m, red ? "cactus crown red" : "cactus crown"); }
    { MB m; V3 c(0.95f, 0.92f, 0.75f); mech::cyl(m, V3(0, 0, -0.45f), V3(0, 0, 0.45f), 0.06f, 0.01f, 5, c, 0); mSpine.upload(m, "cactus spine"); }
}
static M4 bodyM() {
    float sway = sinf(t * 0.8f) * 0.04f + (roarT > 0 ? sinf(t * 18) * 0.03f : 0), lean = 0;
    if (slamT > 0) { float u = 1.6f - slamT; lean = u < 1.0f ? -0.10f * u : u < 1.15f ? -0.10f + 0.45f * ((u - 1.0f) / 0.15f) : 0.35f * (1 - (u - 1.15f) / 0.45f); }   // (back, then down hard)
    if (st == FALL) lean = std::min(fallT / 2.0f, 1.0f); lean = st == FALL ? 1.5707963f * lean * lean : lean;
    return mul(translate(at + V3(0, rise, 0)), mul(rotY(yaw), mul(rotX(lean), rotZ(sway))));
}
static void draw(Prog& p) {
    for (const Spine& s : spines) { float hl = sqrtf(s.v.x * s.v.x + s.v.z * s.v.z); if (!built) break; p.m4("uModel", mul(translate(s.p), mul(rotY(atan2f(s.v.x, s.v.z)), rotX(-atan2f(s.v.y, hl))))); mSpine.draw(); }
    if (st == GONE) return; if (!built) build();
    M4 B = bodyM(); p.v3("uPaint", hurtT > 0 ? V3(1.6f, 1.6f, 1.6f) : V3(1, 1, 1));
    p.m4("uModel", B); mTrunk.draw(); mFace.draw(); (angry() ? mCrownRed : mCrown).draw();
    float wave = slamT > 0 ? 0 : sinf(t * (angry() ? 3.0f : 1.6f)) * 0.25f;   // (its arms shake at you)
    for (int s = -1; s <= 1; s += 2) { M4 A = mul(B, mul(translate(V3(s * (R_TRUNK - 0.2f), 11.0f, 0)), mul(rotY(s * 1.5707963f), rotX(s > 0 ? wave : -wave)))); p.m4("uModel", A); mArm.draw(); }
    p.v3("uPaint", V3(1, 1, 1));
}
// its health along the top while it stands
static void hud(float Wd) {
    if (!up() && st != FALL) return; if (!active()) return; float w = std::min(520.0f, Wd * 0.5f), x = (Wd - w) / 2, y = 70;
    panel(x - 10, y - 8, w + 20, 46, 0.7f); ui.text(Wd / 2, y - 2, 2.0f, angry() ? V3(1, 0.35f, 0.3f) : V3(0.6f, 1, 0.5f), angry() ? "THE GIANT CACTUS  -  FURIOUS" : "THE GIANT CACTUS", 1);
    ui.rect(x, y + 22, w, 10, V3(0.1f, 0.1f, 0.1f), 0.8f); ui.rect(x, y + 22, w * clampf(hp / HP, 0, 1), 10, angry() ? V3(0.9f, 0.2f, 0.15f) : V3(0.35f, 0.8f, 0.3f), 0.95f);
}
}  // namespace cactus
