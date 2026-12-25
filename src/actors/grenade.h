// grenade.h - 2.9.9.29 hand grenades (the CC0 pack's frag grenade), and moving to the other shoulder.
//
// On foot, G (a pad's D-pad up) throws one where you're looking, arced up a little, from your right hand. It bounces
// off the ground and off walls, losing most of its speed each time, and goes off 2.4 s after it leaves your hand: the
// launcher's blast (foot.h explodeShell), so close in it kills outright and further out it hurts, minis and Wardens
// too. You carry up to three. Free roam hands you two (once you've a gun at all), kept between trips out of the car;
// a box of rounds adds one; a showdown starts you with two. H (D-pad right) moves you to the other side of the
// screen, as the controls page's ON FOOT, YOU STAND does.
namespace nade {

struct N { V3 p, v; float fuse = 2.4f, spin = 0; int by = 0; };
static std::vector<N> live; static Mesh mesh;
static const int MAX = 3; static float& FUSE = cv::f("grenade_fuse", 2.4f, 0.1f, 20, "seconds from the throw to the bang"); static const float G_ACC = 14.0f;
static int roam = 2, thrown = 0, booms = 0, bounces = 0;   // roam: what you carry in free roam between trips; the rest: tests
static float cd = 0;

static void build() { MB m; gtex::nade.on = false; if (detailHigh()) { gunTexMB(gun_models_tex::grenade, m); gtex::load(gtex::nade, gun_models_tex::grenade); } else gunModelMB(gun_models::grenade, m); mesh.upload(m); }   // (3.4 HIGH: its real textures)
static void reset() { live.clear(); cd = 0; }
static bool solidAt(V3 p) { int bi = director::boxAt(p.x, p.z); if (bi >= 0 && W.hullOf(bi) >= 0) return ::solidAt(p, false); return bi >= 0 && p.y < W.boxes[bi].top; }   // (6.2 a tower: its own walls, or one thrown in one hung in the air)   // (inside a building)
static void throwFrom(Fighter& f, V3 dir) {
    V3 o = f.pos + V3(0, 1.45f, 0) + yawRight(f.yaw) * 0.22f + dir * 0.35f;
    N n; n.p = o; n.v = dir * 15.0f + V3(0, 3.5f, 0) + V3(f.vel.x, 0, f.vel.z) * 0.6f; n.by = f.id; n.spin = 0; live.push_back(n);
    f.nades--; thrown++; sfx(o, 320, 0.12f, 0.35f, 2, 400); placedSfx(gsfx::S_PIN, o, 0.7f);   // (a whoosh; the pin and the spoon)
}
// 6.7 one lobbed to land on a spot: t seconds in the air. Is the way clear (walls, a ceiling it would hit)?
static bool lob(V3 o, V3 at, V3& v) { const V3 d = at - o; const float flat = sqrtf(d.x * d.x + d.z * d.z); for (float t : { clampf(flat / 12, 0.45f, 1.5f), clampf(flat / 8, 0.7f, 1.9f) }) { v = d * (1 / t) + V3(0, 0.5f * G_ACC * t, 0); V3 a = o; bool ok = true;
        for (int k = 1; k <= 8 && ok; k++) { const float s = t * k / 8; const V3 b = o + v * s + V3(0, -0.5f * G_ACC * s * s, 0), u = b - a; const float L = len(u); if (L > 0.01f && (k < 8 ? rayWorld(a, u * (1 / L), L, false) < L || W.ctRay(a, u * (1 / L), L) < L : false)) ok = false; a = b; } if (ok) return true; } return false; }
static void lobFrom(Fighter& f, V3 v) { N n; n.p = f.pos + V3(0, 1.5f, 0) + yawDir(f.yaw) * 0.3f; n.v = v; n.by = f.id; live.push_back(n); thrown++; sfx(n.p, 320, 0.12f, 0.35f, 2, 400); placedSfx(gsfx::S_PIN, n.p, 1.0f); }
static void hudWarn() {   // somebody else's, near you: which way, and how near
    if (!me.on || !me.alive) return; const N* b = nullptr; float bd = 9; for (const N& n : live) if (n.by != 0) { const float d = len(n.p - me.pos); if (d < bd) { bd = d; b = &n; } } if (!b) return;
    const float a = wrapPi(atan2f(b->p.x - me.pos.x, b->p.z - me.pos.z) - footYaw), r = 96, cx = ui.W / 2, cy = ui.H / 2; const bool lit = fmodf(T * 6, 1) < 0.65f; const V3 c = lit ? V3(1, 0.25f, 0.1f) : V3(1, 0.7f, 0.2f);
    ui.rect(cx - sinf(a) * r - 9, cy - cosf(a) * r - 9, 18, 18, V3(0, 0, 0)); ui.rect(cx - sinf(a) * r - 7, cy - cosf(a) * r - 7, 14, 14, c); ui.text(cx, cy + r + 26, 2.2f, c, "GRENADE", 1); }
static void step(float dt) {
    cd = std::max(0.0f, cd - dt);
    for (size_t i = 0; i < live.size();) {
        N& n = live[i]; n.fuse -= dt; n.v.y -= G_ACC * dt; V3 np = n.p + n.v * dt; float sp = len(n.v); n.spin += dt * std::min(sp, 12.0f) * 1.3f;
        if (q2Deep(n.p)) {   // 6.2 in a Quake 2 level: off its own walls and floors (the island's ground, 2 km up, had taken them away)
            const float L = len(np - n.p); if (L > 1e-5f) { const V3 u = (np - n.p) * (1 / L); if (W.ctRay(n.p, u, L + 0.06f) < L + 0.06f) { V3 hit(0, 0, 0);
                for (int a = 0; a < 3; a++) { const float va = a == 0 ? n.v.x : a == 1 ? n.v.y : n.v.z; if (fabsf(va) < 1e-4f) continue; const V3 ax(a == 0 ? (va > 0 ? 1.0f : -1.0f) : 0.0f, a == 1 ? (va > 0 ? 1.0f : -1.0f) : 0.0f, a == 2 ? (va > 0 ? 1.0f : -1.0f) : 0.0f); if (W.ctRay(n.p, ax, fabsf(va) * dt + 0.12f) < fabsf(va) * dt + 0.12f) { (a == 0 ? hit.x : a == 1 ? hit.y : hit.z) = 1; } }
                if (hit.x + hit.y + hit.z == 0) hit = V3(1, 1, 1); const bool fast = fabsf(n.v.y) > 1.5f || hit.y == 0; if (hit.x > 0) n.v.x *= -0.4f; if (hit.z > 0) n.v.z *= -0.4f; if (hit.y > 0) { n.v.y *= -0.32f; n.v.x *= 0.55f; n.v.z *= 0.55f; if (fabsf(n.v.y) < 0.6f) n.v.y = 0; }
                np = n.p; if (fast) { bounces++; sfx(np, 700, 0.05f, 0.25f, 2, -250); } } }
            n.p = np; if (n.fuse <= 0) { explodeShell(n.p + V3(0, 0.1f, 0), n.by, false); booms++; live.erase(live.begin() + i); continue; } i++; continue; }
        if (solidAt(np)) {   // a wall: back out, the side it came in through bounces it
            V3 tx(np.x, n.p.y, n.p.z), tz(n.p.x, n.p.y, np.z);
            if (solidAt(tx)) n.v.x = -n.v.x * 0.4f; if (solidAt(tz)) n.v.z = -n.v.z * 0.4f; if (!solidAt(tx) && !solidAt(tz)) { n.v.x = -n.v.x * 0.4f; n.v.z = -n.v.z * 0.4f; }
            np = n.p; bounces++; sfx(np, 900, 0.05f, 0.25f * nearK(np), 2, -300);
        }
        float gy = W.ground(np.x, np.z, n.p.y + 0.5f) + 0.05f;
        if (np.y < gy) { np.y = gy; if (n.v.y < -1.5f) { bounces++; sfx(np, 700, 0.05f, 0.25f * nearK(np), 2, -250); } n.v.y = -n.v.y * 0.32f; n.v.x *= 0.55f; n.v.z *= 0.55f; if (fabsf(n.v.y) < 0.6f) n.v.y = 0; }
        n.p = np;
        if (n.fuse <= 0) { explodeShell(n.p + V3(0, 0.1f, 0), n.by, false); booms++; live.erase(live.begin() + i); continue; }
        i++;
    }
}
static void draw(Prog& p) {
    gtex::bind(gtex::nade);
    for (const N& n : live) { p.m4("uModel", mul(translate(n.p), mul(rotY(n.spin), mul(rotX(n.spin * 0.7f), translate(V3(0, 0.025f, 0.005f)))))); mesh.draw(); }
}
}  // namespace nade
static void throwGrenade();
static std::vector<float> cliNades;   // (--nade t, tests: a grenade thrown t seconds into the race)
static void nadeStep(float dt) {
    if (state != RACE) { nade::reset(); return; }
    for (size_t i = 0; i < cliNades.size(); i++) if (raceT >= cliNades[i]) { if (me.on && me.nades <= 0) me.nades = 1; throwGrenade(); cliNades.erase(cliNades.begin() + i); break; }
    nade::step(dt);
}
static void nadeDraw(Prog& p) { nade::draw(p); }
static int nadeMax() { return nade::MAX; }
static void buildCarMeshes();   // (game.cpp: the cars and the wheel, HIGH or LEAN)
static void detailChanged() { buildFighter(); nade::build(); buildCarMeshes(); }   // (3.4 the video page's DETAIL row)

// G / the D-pad's up, on foot: a grenade where you're looking
static void throwGrenade() {
    if (me.remote) return;   // (Pub Dick's BG online, watching: fighters[0] is somebody else's)
    if (!me.on || !me.alive || shdSpectate || nade::cd > 0) return;
    if (me.nades <= 0) { say("NO GRENADES", SAY_WARN, 1.0f); return; }
    V3 D(sinf(footYaw) * cosf(footPitch), -sinf(footPitch), cosf(footYaw) * cosf(footPitch));
    nade::throwFrom(me, norm(D + V3(0, 0.12f, 0))); nade::cd = 0.7f;
}
// H / the D-pad's right, on foot: stand on the other side of the screen (saved, as the controls page's setting)
