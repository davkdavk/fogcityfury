// elemental.h - 2.9.9.20 the Sand Elemental: a desert track's giant (an original design, made for the game).
//
// A while into a race it rises out of the sand beside the road a way ahead of you, waist-deep, dust pouring off it:
// a hulk of packed sand with slabs of grey rock on its chest, a rock for a head, two glowing eyes and rock fists. It
// stands there as you come and goes about its business: it turns on a ruin beside it and smashes it down with both
// fists (while there's a collapse to spare), or turns on you and hurls a grey boulder at where you'll be. A boulder
// that hits takes a quarter of your car and most of your speed (a shield takes it). Rockets wear it down (four do it)
// and it crumbles back into the sand; once you're well past it sinks away, and rises again ahead later.
// Offline only; its dice are its own.
namespace sandel {

enum St { GONE, RISE, STAND, SINK, CRUMBLE };
struct Boulder { V3 p, v; float spin = 0, life = 5; };
static int st = GONE, act = 0, lot = -1;   // act: 0 idle, 1 punching, 2 throwing
static float wadeT = 0, wadeK = 0;   // (2.9.9.23 its wading stride, and how much it is wading, 0..1)
static V3 at; static float yaw = 0, want = 0, t = 0, actT = 0, nextAct = 3, wait = 15, hp = 400, rise = 0, hurtT = 0;
static std::vector<Boulder> boulders;
static Mesh sandBox, rockBox, glowBox;
static Rng r;
static int rises = 0, punches = 0, throws = 0, hits = 0, downed = 0, forTrack = -999; static float waded = 0;   // test metrics (waded: metres it has waded)
static const float HP = 400, DEPTH = 15;

static void reset() { st = GONE; act = 0; wait = 15; boulders.clear(); rises = punches = throws = hits = downed = 0; waded = 0; wadeK = 0; wadeT = 0; forTrack = W.id; r.s = 0xc2b2ae35u ^ (unsigned)(W.def ? W.def->seed * 3266489917u : 3u); }
static bool active() { return W.desert() && !W.space && state == RACE && !nc.on && !netRace && !showdownOn && !trialMode; }
static bool up() { return st == STAND || st == RISE; }
static int count() { return st == STAND ? 1 : 0; }
static V3 posOf(int) { return at + V3(0, 7 + rise, 0); }   // (rockets go for its chest)

static void dust(V3 c, int n, float spread) {
    for (int i = 0; i < n; i++) { float a = r.r(0, 6.283f), d = r.r(0, spread); spawn(c + V3(cosf(a) * d, r.r(0, 2), sinf(a) * d), V3(cosf(a) * r.r(1, 5), r.r(1, 6), sinf(a) * r.r(1, 5)), r.r(1.5f, 3), r.r(1.5f, 3), 2.0f, V3(0.72f, 0.58f, 0.40f) * r.r(0.85f, 1.05f), 0.5f, 0, 0); }
}
// where it rises: beside the road 220 to 320 m on round the lap from you, near a ruin if it can be
static bool place() {
    if (W.ts.empty()) return false; int n = (int)W.ts.size(), i0 = W.nearest(player.pos.x, player.pos.z);
    float st_ = n > 1 ? std::max(0.5f, len(V3(W.ts[1].x - W.ts[0].x, 0, W.ts[1].z - W.ts[0].z))) : 4; int best = -1; V3 bp; float bscore = -1e9f;
    for (int k = 0; k < 10; k++) {
        const TS& s = W.ts[(i0 + (int)(r.r(220, 320) / st_)) % n]; if (s.tun || s.br) continue;
        float tl = std::max(sqrtf(s.tx * s.tx + s.tz * s.tz), 1e-4f), px = s.tz / tl, pz = -s.tx / tl, side = r.f() < 0.5f ? -1.0f : 1.0f, off = r.r(24, 32);
        float x = s.x + px * off * side, z = s.z + pz * off * side; if (W.H(x, z) < 1.0f || W.RD(x, z) < 18) continue;
        int li = -1; float ld = 40; for (int i = 0; i < (int)W.lots.size(); i++) { float d = len(V3(W.lots[i].x - x, 0, W.lots[i].z - z)); if (d < ld && !fall::fallen(i)) { ld = d; li = i; } }
        float score = (li >= 0 ? 50 - ld : 0) + r.f(); if (score > bscore) { bscore = score; best = li; bp = V3(x, W.H(x, z), z); }
    }
    if (bscore < -1e8f) return false; at = bp; lot = best; return true;
}
static void hitCar(Car& c, bool mine) {
    if (c.shield > 0) { shieldPop(c); return; }
    c.vel = c.vel * 0.45f; c.vf *= 0.45f; c.latV += r.r(-5, 5); c.yawRate += r.r(-1.5f, 1.5f);
    if (mine) { hits++; if (carDamageOn()) damageCar(25); say("BOULDER!", SAY_WARN, 1.8f); shake = std::max(shake, 0.8f); rumble(1.0f, 400); } else damageBot(c, 25, false);
}
// a rocket's blast (minis.h blastMinis): a quarter of it off, if the blast reaches its body
static void blastAt(V3 p, float rad) {
    if (st != STAND && st != RISE) return; V3 c = at + V3(0, 6 + rise, 0), d = p - c;
    if (fabsf(d.x) < 5 + rad && fabsf(d.z) < 5 + rad && fabsf(d.y) < 8 + rad) {
        hp -= 100; hurtT = 0.3f; sfx(c, 110, 0.4f, 0.8f * nearK(c), 0, -40); dust(p, 10, 2);
        if (hp <= 0) { st = CRUMBLE; t = 0; act = 0; downed++; say("SAND ELEMENTAL DOWN!", SAY_GOOD, 2.0f); dust(at + V3(0, 6, 0), 60, 6); }
    }
}
// its right fist, where a boulder leaves it
static void bones(std::vector<M4>& B, bool bindPose);
static V3 fist() { std::vector<M4> B; bones(B, false); return xfP(B[5 - 1], V3(0, -6.2f, 0.3f)); }   // (2.9.9.23 its right fist, from its bones: EB_FR)

static void step(float dt) {
    if (forTrack != W.id) reset();
    for (int i = (int)boulders.size() - 1; i >= 0; i--) {
        Boulder& b = boulders[i]; b.life -= dt; b.v.y -= 14 * dt; b.p = b.p + b.v * dt; b.spin += dt * 3; bool done = b.life <= 0;
        for (int k = -1; k < NAI && !done; k++) { Car& c = k < 0 ? player : ai[k]; if (c.dead) continue; if (len(c.pos + V3(0, 0.6f, 0) - b.p) < 2.8f) { hitCar(c, k < 0); dust(b.p, 20, 2); done = true; } }
        if (!done && b.p.y < W.ground(b.p.x, b.p.z, b.p.y + 1) + 1.0f) { dust(b.p, 16, 2); sfx(b.p, 90, 0.3f, 0.7f * nearK(b.p), 0, -30); done = true; }
        if (done) boulders.erase(boulders.begin() + i);
    }
    if (!active() || countdown > 0) { if (!active()) st = GONE; return; }
    t += dt; hurtT = std::max(0.0f, hurtT - dt);
    float far = len(V3(player.pos.x - at.x, 0, player.pos.z - at.z));
    switch (st) {
    case GONE: wait -= dt; if (wait <= 0) { if (place()) { st = RISE; t = 0; hp = HP; rise = -DEPTH; act = 0; nextAct = 2.5f; rises++; V3 to = player.pos - at; yaw = want = atan2f(to.x, to.z); sfx(at, 60, 2.5f, 0.9f * nearK(at), 0, 40); } else wait = 1; } break;
    case RISE: rise = -DEPTH * (1 - std::min(t / 3.5f, 1.0f)); if (r.f() < dt * 30) dust(at, 3, 6); if (t >= 3.5f) { st = STAND; t = 0; rise = 0; } break;
    case SINK: case CRUMBLE: { float T = st == SINK ? 4.0f : 2.5f; rise = -DEPTH * std::min(t / T, 1.0f); if (r.f() < dt * 25) dust(at, 3, 6); if (t >= T) { st = GONE; wait = r.r(20, 35); } break; }
    case STAND: {
        if (far > 350 || (far > 120 && t > 45)) { st = SINK; t = 0; act = 0; break; }   // (you're well past: it goes back under)
        if (act == 0) {
            V3 to = player.pos - at; want = atan2f(to.x, to.z); nextAct -= dt;
            // 2.9.9.23 wading: through the sand towards the ruin it means to smash, keeping off the road
            bool wade = false;
            if (lot >= 0 && !fall::fallen(lot)) { V3 tl(W.lots[lot].x - at.x, 0, W.lots[lot].z - at.z); float dl = len(tl);
                if (dl > 22) { V3 nx = at + tl * (1.3f * dt / dl); if (W.RD(nx.x, nx.z) > 14 && W.H(nx.x, nx.z) > 1.0f) { waded += len(nx - at); at = V3(nx.x, W.H(nx.x, nx.z), nx.z); want = atan2f(tl.x, tl.z); wade = true; if (r.f() < dt * 8) dust(at + V3(0, 0.5f, 0), 2, 5); } } }
            wadeK = clampf(wadeK + (wade ? dt : -dt) * 0.8f, 0, 1); wadeT += dt * wadeK;
            if (nextAct <= 0) {
                bool canPunch = lot >= 0 && !fall::fallen(lot) && fall::spare() > 1 && len(V3(W.lots[lot].x - at.x, 0, W.lots[lot].z - at.z)) < 40;
                if (canPunch && (r.f() < 0.45f || far > 170)) { act = 1; actT = 0; punches++; V3 tl(W.lots[lot].x - at.x, 0, W.lots[lot].z - at.z); want = atan2f(tl.x, tl.z); }
                else if (far < 170 && far > 20 && !player.dead) { act = 2; actT = 0; }
                else nextAct = 1;
            }
        } else {
            actT += dt;
            if (act == 1 && actT >= 1.6f && actT - dt < 1.6f) { fall::collapse(V3(W.lots[lot].x, 0, W.lots[lot].z)); dust(V3(W.lots[lot].x, at.y, W.lots[lot].z), 30, 8); shake = std::max(shake, 0.8f * nearK(at)); sfx(at, 70, 0.8f, 1.0f * nearK(at), 0, -20); }
            if (act == 2 && actT >= 1.2f && actT - dt < 1.2f) {   // the boulder leaves its fist, lobbed to where you'll be along the road
                V3 from = fist(); float d = len(player.pos - from), tf = clampf(d / 32, 0.9f, 2.6f); V3 aim = player.pos + player.vel * tf;
                if (!W.ts.empty()) { int n = (int)W.ts.size(), i0 = W.nearest(player.pos.x, player.pos.z); float s0 = n > 1 ? std::max(0.5f, len(V3(W.ts[1].x - W.ts[0].x, 0, W.ts[1].z - W.ts[0].z))) : 4;
                    const TS& s2 = W.ts[(i0 + (int)(len(player.vel) * tf / s0)) % n]; aim = V3(s2.x, W.H(s2.x, s2.z) + 0.6f, s2.z); }
                V3 v = (aim - from) * (1 / tf); v.y += 0.5f * 14 * tf; v = v + V3(r.r(-1, 1), 0, r.r(-1, 1)) * 1.4f;
                boulders.push_back({ from, v, 0, 5 }); throws++; sfx(from, 80, 0.4f, 0.9f * nearK(from), 0, 60);
            }
            if (actT >= 2.6f) { act = 0; nextAct = r.r(3.0f, 5.5f); }
        }
        float dd = want - yaw; while (dd > 3.14159f) dd -= 6.28318f; while (dd < -3.14159f) dd += 6.28318f; yaw += clampf(dd, -1.2f * dt, 1.2f * dt);
        break; }
    }
}

// meshes: unit boxes (-1..1) in its colours, scaled into its parts
static void build() {
    V3 sd(0.72f, 0.57f, 0.38f), sd2(0.62f, 0.48f, 0.31f), rk(0.44f, 0.43f, 0.41f), rk2(0.34f, 0.33f, 0.32f), gl(1.0f, 0.6f, 0.15f);
    { MB m; m.box(0, 0, 1, 1, 0, -1, 1, sd, 0, sd2, 0); sandBox.upload(m); }
    { MB m; m.box(0, 0, 1, 1, 0, -1, 1, rk, 0, rk2, 0); rockBox.upload(m); }
    { MB m; m.box(0, 0, 1, 1, 0, -1, 1, gl, 0, gl, 0); glowBox.upload(m); }
}
static void part(Prog& p, const M4& base, V3 c, V3 h, Mesh& m) { p.m4("uModel", mul(base, mul(translate(c), scale(h.x, h.y, h.z)))); m.draw(); }
static void arm(Prog& p, const M4& base, float side, float swing) {   // from the shoulder, swung forward by swing (radians: 0 hanging, -2.8 overhead), hanging a little out from the body
    M4 sh = mul(base, mul(translate(V3(side * 6.6f, 11.6f, 0)), mul(rotZ(side * 0.18f), rotX(swing))));
    part(p, sh, V3(0, -3.2f, 0), V3(1.7f, 3.2f, 1.7f), sandBox);                    // upper arm
    part(p, sh, V3(0, -7.6f, 0.2f), V3(1.5f, 2.2f, 1.5f), sandBox);                 // forearm
    part(p, sh, V3(0, -10.8f, 0.3f), V3(2.4f, 2.1f, 2.4f), rockBox);                // the fist, a boulder
}
// 2.9.9.23 its posture this moment (both bodies use it): sway, hunch, nod; each arm's swing at the shoulder and bend at
// the elbow ([0] its right, [1] its left). Rising: fists first, arms up out of the sand. Wading: a lumbering roll from
// side to side, the arms swinging. Punching: both up, bent, and down together; throwing: the right back, bent, and over
static void posture(float& sway, float& hunch, float& nod, float sw[2], float bend[2]) {
    float wk = wadeT;   // (how far into its wading stride)
    sway = sinf(t * 0.9f) * 0.05f + sinf(wk * 1.6f) * 0.10f * wadeK; hunch = 0.12f + (hurtT > 0 ? 0.15f : 0) + 0.04f * sinf(t * 0.7f); nod = 0.05f * sinf(t * 0.5f);
    for (int k = 0; k < 2; k++) { float s = k ? -1.0f : 1.0f; sw[k] = -0.25f + s * sinf(t * 1.1f) * 0.15f + s * sinf(wk * 1.6f) * 0.45f * wadeK; bend[k] = -0.35f - 0.15f * sinf(t * 0.9f + k); }
    if (st == RISE) { float u = std::min(t / 3.5f, 1.0f); for (int k = 0; k < 2; k++) { sw[k] = -2.7f * (1 - u) - 0.25f * u; bend[k] = -0.2f; } hunch = 0.35f * (1 - u) + 0.12f * u; }
    if (act == 1) { float u = actT; float a = u < 1.1f ? -2.9f * (u / 1.1f) : u < 1.6f ? -2.9f + 2.4f * ((u - 1.1f) / 0.5f) : -0.5f * (1 - std::min((u - 1.6f) / 1.0f, 1.0f));
        float b = u < 1.1f ? -1.1f * (u / 1.1f) : u < 1.6f ? -1.1f + 1.0f * ((u - 1.1f) / 0.5f) : -0.1f - 0.25f * std::min((u - 1.6f) / 1.0f, 1.0f); sw[0] = sw[1] = a; bend[0] = bend[1] = b; hunch += u > 1.1f && u < 2.0f ? 0.25f : 0; }
    else if (act == 2) { float u = actT; sw[0] = u < 0.9f ? -3.0f * (u / 0.9f) : u < 1.3f ? -3.0f + 2.2f * ((u - 0.9f) / 0.4f) : -0.8f * (1 - std::min((u - 1.3f) / 1.3f, 1.0f));
        bend[0] = u < 0.9f ? -1.4f * (u / 0.9f) : u < 1.3f ? -1.4f + 1.3f * ((u - 0.9f) / 0.4f) : -0.1f - 0.25f * std::min((u - 1.3f) / 1.3f, 1.0f); }
}
// its seven bones: hips, chest, head, right upper arm, right forearm, left upper arm, left forearm. bind: standing still at
// the origin (the mesh is built there)
enum { EB_HIPS, EB_CHEST, EB_HEAD, EB_UR, EB_FR, EB_UL, EB_FL, EB_N };
static void bones(std::vector<M4>& B, bool bindPose) {
    float sway = 0, hunch = 0, nod = 0, sw[2] = { 0, 0 }, bend[2] = { 0, 0 }; if (!bindPose) posture(sway, hunch, nod, sw, bend);
    M4 base = bindPose ? ident() : mul(translate(at + V3(0, rise, 0)), mul(rotY(yaw), rotZ(sway)));
    B.resize(EB_N); B[EB_HIPS] = base;
    B[EB_CHEST] = mul(base, mul(translate(V3(0, 6.0f, 0)), mul(rotX(hunch), rotZ(-sway * 0.8f))));
    B[EB_HEAD] = mul(B[EB_CHEST], mul(translate(V3(0, 6.6f, 1.4f)), rotX(nod)));
    for (int k = 0; k < 2; k++) { float s = k ? -1.0f : 1.0f; int up = k ? EB_UL : EB_UR, fo = k ? EB_FL : EB_FR;
        B[up] = mul(B[EB_CHEST], mul(translate(V3(s * 6.6f, 5.6f, 0)), mul(rotZ(s * 0.18f), rotX(sw[k]))));
        B[fo] = mul(B[up], mul(translate(V3(0, -6.0f, 0)), rotX(bend[k]))); }
}
static skin::Body body; static bool bodyBuilt = false;
static float lump(int a, int b) { unsigned h = (unsigned)(a * 73856093) ^ (unsigned)(b * 19349663); h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15; return (h & 1023) / 1023.0f; }
static void buildBody() {
    if (bodyBuilt) return; bodyBuilt = true;
    std::vector<M4> B; bones(B, true); body.bones(B);
    const V3 sd(0.58f, 0.44f, 0.28f), sd2(0.47f, 0.35f, 0.22f), rk(0.33f, 0.32f, 0.31f), rk2(0.24f, 0.23f, 0.23f), gl(1.0f, 0.6f, 0.15f);   // (darker than the dunes, so it stands out against them)
    // a tube along a curve (points c, in the frame bindM), its rings square to the curve, radii rr (x across, y the other way)
    auto along = [&](const M4& bindM, const std::vector<V3>& c, const std::vector<V3>& rr, int C, float jit, int seed) { int n = (int)c.size(); std::vector<V3> P(n * C);
        for (int i = 0; i < n; i++) { V3 t = norm(c[std::min(i + 1, n - 1)] - c[std::max(i - 1, 0)]); V3 ref = fabsf(t.y) < 0.9f ? V3(0, 1, 0) : V3(0, 0, 1); V3 u = norm(cross(t, ref)), w = cross(t, u);
            for (int j = 0; j < C; j++) { float an = 2 * (float)M_PI * j / C, k = 1 + jit * (lump(i + seed, j) - 0.5f) * 2; P[i * C + j] = xfP(bindM, c[i] + u * (rr[i].x * k * cosf(an)) + w * (rr[i].y * k * sinf(an))); } }
        return P; };
    auto ringsOf = [&](const std::vector<LoftSec>& L, const std::vector<const M4*>& F, int C, float jit) { std::vector<V3> P(L.size() * C);
        for (size_t i = 0; i < L.size(); i++) for (int j = 0; j < C; j++) { float a = 2 * (float)M_PI * j / C, k = 1 + jit * (lump((int)i, j) - 0.5f) * 2;
            P[i * C + j] = xfP(*F[i], V3(L[i].rx * k * cosf(a), L[i].y, L[i].oz + L[i].rz * k * sinf(a))); }
        return P; };
    // the body: one lumpy tube of sand from deep under the surface to the neck (hips frame); the waist bends into the chest
    std::vector<LoftSec> T = { { -16, 4.4f, 3.2f, 0 }, { -6, 4.6f, 3.3f, 0 }, { 0, 4.5f, 3.2f, 0 }, { 3.5f, 4.4f, 3.1f, 0.1f }, { 6.0f, 4.8f, 3.3f, 0.2f }, { 8.5f, 5.4f, 3.6f, 0.3f },
        { 10.6f, 5.6f, 3.5f, 0.2f }, { 11.8f, 4.8f, 3.1f, 0.2f }, { 12.4f, 2.6f, 2.3f, 0.8f }, { 13.0f, 2.0f, 1.9f, 1.2f }, { 13.3f, 0.4f, 0.4f, 1.3f } };
    std::vector<const M4*> TF(T.size(), &B[EB_HIPS]); const int TC = 20;
    body.tube(ringsOf(T, TF, TC, 0.07f), (int)T.size(), TC, [&](int i, int j, V3& c, float& mat) { c = lump(i * 7 + 3, j) < 0.3f ? sd2 : sd; mat = 0; },
        [&](int i, int& b0, int& b1, float& w) { float y = T[i].y; if (y < 4.5f) { b0 = EB_HIPS; b1 = EB_CHEST; w = 0.5f * clampf((y - 2.0f) / 2.5f, 0, 1); } else { b0 = EB_CHEST; b1 = y > 12.2f ? EB_HEAD : EB_HIPS; w = y > 12.2f ? 0.45f : 0.5f * clampf((7.5f - y) / 3.0f, 0, 1); } });
    // the arms: a tube each from inside the shoulder to the wrist, bending at the elbow
    for (int k = 0; k < 2; k++) { int up = k ? EB_UL : EB_UR, fo = k ? EB_FL : EB_FR;
        std::vector<LoftSec> A = { { 1.6f, 1.2f, 1.2f, 0 }, { 0.6f, 2.0f, 2.0f, 0 }, { -2.0f, 1.85f, 1.9f, 0 }, { -4.6f, 1.6f, 1.7f, 0 }, { -0.4f, 1.6f, 1.6f, 0.1f }, { -2.4f, 1.45f, 1.5f, 0.1f }, { -4.4f, 1.4f, 1.45f, 0.1f }, { -5.0f, 0.9f, 0.9f, 0.1f } };
        std::vector<const M4*> AF = { &B[up], &B[up], &B[up], &B[up], &B[fo], &B[fo], &B[fo], &B[fo] }; const int AC = 12;
        body.tube(ringsOf(A, AF, AC, 0.08f), (int)A.size(), AC, [&](int i, int j, V3& c, float& mat) { c = lump(i * 5 + 11 + k, j) < 0.3f ? sd2 : sd; mat = 0; },
            [&](int i, int& b0, int& b1, float& w) { if (i < 4) { b0 = up; if (i <= 1) { b1 = EB_CHEST; w = i == 0 ? 0.5f : 0.3f; } else if (i == 3) { b1 = fo; w = 0.4f; } else w = 0; } else { b0 = fo; b1 = up; w = i == 4 ? 0.4f : 0; } });
        // the hand: a broad palm off the wrist, four thick stone fingers curled loosely, a thumb on the inside (forearm frame)
        auto rigid = [&](int bone) { return [bone](int, int& b0, int& b1, float& w) { b0 = bone; b1 = bone; w = 0; }; };
        auto stone = [&](int seed) { return [&, seed](int i, int j, V3& c, float& mat) { c = lump(i * 3 + seed, j) < 0.4f ? rk2 : rk; mat = 0; }; };
        float s = k ? -1.0f : 1.0f;
        { std::vector<V3> c = { V3(0, -4.7f, 0.2f), V3(0, -5.2f, 0.3f), V3(0, -6.2f, 0.45f), V3(0, -7.0f, 0.5f), V3(0, -7.3f, 0.5f) }, r = { V3(1.2f, 0.9f, 0), V3(1.6f, 1.0f, 0), V3(1.75f, 1.0f, 0), V3(1.6f, 0.9f, 0), V3(0.6f, 0.4f, 0) };
          body.tube(along(B[fo], c, r, 12, 0.06f, 40 + k), 5, 12, [&](int i, int j, V3& col, float& mat) { col = lump(i + 50, j) < 0.3f ? sd2 : sd; mat = 0; }, rigid(fo)); }
        for (int f = 0; f < 4; f++) { float x = (-1.15f + f * 0.77f) * s, ln = f == 0 || f == 3 ? 0.85f : 1.0f;   // (the outer two a little shorter)
            std::vector<V3> c = { V3(x, -6.6f, 0.55f), V3(x, -7.5f, 0.75f), V3(x, -8.1f * ln - 0.6f * (1 - ln), 1.45f), V3(x, -8.0f * ln - 0.5f * (1 - ln), 2.15f), V3(x, -7.6f * ln - 0.4f * (1 - ln), 2.5f), V3(x, -7.35f * ln - 0.35f * (1 - ln), 2.55f) },
                            r = { V3(0.42f, 0.4f, 0), V3(0.45f, 0.42f, 0), V3(0.42f, 0.4f, 0), V3(0.38f, 0.36f, 0), V3(0.3f, 0.3f, 0), V3(0.1f, 0.1f, 0) };
            body.tube(along(B[fo], c, r, 8, 0.1f, 60 + f + k * 7), 6, 8, stone(f + k * 5), rigid(fo)); }
        { std::vector<V3> c = { V3(-1.3f * s, -5.3f, 0.6f), V3(-1.7f * s, -6.1f, 1.3f), V3(-1.5f * s, -6.8f, 2.0f), V3(-1.2f * s, -7.1f, 2.3f), V3(-1.1f * s, -7.15f, 2.35f) }, r = { V3(0.5f, 0.45f, 0), V3(0.5f, 0.45f, 0), V3(0.42f, 0.4f, 0), V3(0.3f, 0.3f, 0), V3(0.1f, 0.1f, 0) };
          body.tube(along(B[fo], c, r, 8, 0.1f, 80 + k), 5, 8, stone(9 + k), rigid(fo)); }
    }
    { MB m;   // rock on the chest and shoulders, a ridge down the back (chest frame)
      m.box(-1.3f, 3.3f, 1.5f, 0.5f, 0.25f, 2.6f, 5.4f, rk, 0, rk2, 0); m.box(1.5f, 3.2f, 1.3f, 0.5f, -0.3f, 1.6f, 4.3f, rk2, 0, rk, 0); m.box(0.2f, 3.1f, 1.0f, 0.45f, 0.6f, -0.2f, 1.8f, rk, 0, rk2, 0); m.box(-2.6f, 2.9f, 1.2f, 0.5f, 0.2f, -2.0f, 0.2f, rk2, 0, rk, 0);   // (broken plates of rock on its chest)
      for (int s = -1; s <= 1; s += 2) { m.box(s * 6.2f, -0.6f, 1.2f, 1.0f, 0.4f, 7.2f, 8.0f, rk, 0, rk2, 0); m.box(s * 5.2f, 0.9f, 0.9f, 0.8f, 0.9f, 7.0f, 7.7f, rk2, 0, rk, 0); }   // (a few plates on the shoulders)
      m.box(0, -3.4f, 3.0f, 0.8f, 0, 3.0f, 7.0f, rk2, 0, rk, 0); m.box(1.4f, -2.4f, 1.2f, 1.2f, 0.5f, 6.0f, 8.4f, rk, 0, rk2, 0);
      body.piece(m, B[EB_CHEST], EB_CHEST, nullptr); }
    for (int k = 0; k < 2; k++) { float s = k ? -1.0f : 1.0f; int up = k ? EB_UL : EB_UR;   // the shoulders: a great rounded mass each side, leaning on the arm at its outer end (chest frame)
        std::vector<V3> c = { V3(s * 3.6f, 5.0f, 0), V3(s * 4.6f, 5.6f, 0), V3(s * 5.9f, 5.9f, 0), V3(s * 7.1f, 5.5f, 0), V3(s * 7.9f, 4.7f, 0), V3(s * 8.2f, 4.2f, 0) }, r = { V3(1.2f, 1.2f, 0), V3(2.4f, 2.5f, 0), V3(2.8f, 2.9f, 0), V3(2.6f, 2.7f, 0), V3(1.7f, 1.8f, 0), V3(0.4f, 0.4f, 0) };
        body.tube(along(B[EB_CHEST], c, r, 14, 0.08f, 100 + k), 6, 14, [&](int i, int j, V3& col, float& mat) { col = lump(i + 110 + k, j) < 0.3f ? sd2 : sd; mat = 0; },
            [&, up](int i, int& b0, int& b1, float& w) { b0 = EB_CHEST; b1 = up; w = i >= 3 ? 0.15f * (i - 2) : 0; }); }
    {   // the head: a lumpy rock skull, low and forward, a heavy brow over glowing eyes, a jutting jaw of sand (head frame, from the neck)
        auto rigidH = [](int, int& b0, int& b1, float& w) { b0 = EB_HEAD; b1 = EB_HEAD; w = 0; };
        std::vector<V3> c = { V3(0, -0.6f, 0.2f), V3(0, 0.3f, 0.6f), V3(0, 1.3f, 0.9f), V3(0, 2.3f, 0.8f), V3(0, 3.1f, 0.5f), V3(0, 3.7f, 0.3f), V3(0, 3.95f, 0.2f) },
                        r = { V3(1.3f, 1.2f, 0), V3(1.9f, 1.8f, 0), V3(2.2f, 2.0f, 0), V3(2.1f, 1.9f, 0), V3(1.7f, 1.6f, 0), V3(1.0f, 0.9f, 0), V3(0.2f, 0.2f, 0) };
        body.tube(along(B[EB_HEAD], c, r, 16, 0.12f, 140), 7, 16, [&](int i, int j, V3& col, float& mat) { col = lump(i + 150, j) < 0.35f ? rk2 : rk; mat = 0; }, rigidH);
        std::vector<V3> jc = { V3(0, 0.7f, 1.2f), V3(0, 0.1f, 2.0f), V3(0, -0.3f, 2.6f), V3(0, -0.4f, 2.8f) }, jr = { V3(1.5f, 0.8f, 0), V3(1.6f, 0.8f, 0), V3(1.2f, 0.6f, 0), V3(0.3f, 0.2f, 0) };
        body.tube(along(B[EB_HEAD], jc, jr, 12, 0.08f, 160), 4, 12, [&](int i, int j, V3& col, float& mat) { col = lump(i + 170, j) < 0.3f ? sd2 : sd; mat = 0; }, rigidH);
        std::vector<V3> bc = { V3(-2.0f, 2.05f, 2.35f), V3(-1.2f, 2.25f, 2.75f), V3(0, 2.15f, 2.95f), V3(1.2f, 2.25f, 2.75f), V3(2.0f, 2.05f, 2.35f) }, br = { V3(0.2f, 0.2f, 0), V3(0.5f, 0.4f, 0), V3(0.5f, 0.4f, 0), V3(0.5f, 0.4f, 0), V3(0.2f, 0.2f, 0) };
        body.tube(along(B[EB_HEAD], bc, br, 8, 0.1f, 180), 5, 8, [&](int, int, V3& col, float& mat) { col = rk2; mat = 0; }, rigidH);
        MB m; for (int s = -1; s <= 1; s += 2) m.box(s * 0.8f, 2.72f, 0.45f, 0.12f, 0, 1.6f, 1.95f, gl, 0, gl, 0);
        body.piece(m, B[EB_HEAD], EB_HEAD, nullptr);
    }
}
static void drawBoxes(Prog& p);
static void draw(Prog& p) {
    for (const Boulder& b : boulders) { p.m4("uModel", mul(translate(b.p), mul(rotY(b.spin), mul(rotX(b.spin * 0.6f), scale(2.0f, 2.0f, 2.0f))))); polar::rockMesh.draw(); }
    if (st == GONE) return;
    buildBody(); std::vector<M4> B; bones(B, false);
    if (!body.draw(p, B, T)) drawBoxes(p);
}

static void drawBoxes(Prog& p) {   // (the 360: its parts as boxes, as before 2.9.9.23)
    float sway = sinf(t * 0.9f) * 0.05f, hunch = 0.12f + (hurtT > 0 ? 0.15f : 0);
    M4 base = mul(translate(at + V3(0, rise, 0)), mul(rotY(yaw), rotZ(sway)));
    M4 up = mul(base, mul(translate(V3(0, 6.0f, 0)), mul(rotX(hunch), translate(V3(0, -6.0f, 0)))));   // (it leans in over its fists)
    part(p, base, V3(0, 2.5f, 0), V3(4.6f, 4.5f, 3.2f), sandBox);                   // its bulk, rising out of the sand
    part(p, up, V3(0, 9.0f, 0.2f), V3(5.2f, 3.4f, 3.4f), sandBox);                  // the chest, broad
    part(p, up, V3(0, 9.4f, 3.3f), V3(3.0f, 2.4f, 0.6f), rockBox);                  // slabs of rock on the chest
    part(p, up, V3(-2.6f, 5.6f, 2.9f), V3(1.6f, 1.4f, 0.6f), rockBox);
    for (int sd = -1; sd <= 1; sd += 2) part(p, up, V3(sd * 5.6f, 12.2f, 0), V3(2.2f, 1.6f, 2.4f), rockBox);   // rock shoulders
    part(p, up, V3(0, 11.0f, -3.4f), V3(3.0f, 2.0f, 0.8f), rockBox);                // a ridge of rock down its back
    part(p, up, V3(1.4f, 13.2f, -2.4f), V3(1.2f, 1.2f, 1.2f), rockBox);
    part(p, up, V3(0, 14.0f, 1.6f), V3(2.0f, 1.8f, 1.9f), rockBox);                 // its head, low and forward
    part(p, up, V3(0, 12.6f, 2.9f), V3(1.7f, 0.7f, 1.0f), sandBox);                 // a heavy jaw
    for (int sd = -1; sd <= 1; sd += 2) part(p, up, V3(sd * 0.85f, 14.3f, 3.55f), V3(0.5f, 0.26f, 0.1f), glowBox);   // eyes
    float a = 0, b = 0;   // the arms: hanging and swaying; both up and down on a punch; the right back over and forward on a throw
    if (act == 1) { float u = actT; a = b = u < 1.1f ? -2.9f * (u / 1.1f) : u < 1.6f ? -2.9f + 2.4f * ((u - 1.1f) / 0.5f) : -0.5f * (1 - std::min((u - 1.6f) / 1.0f, 1.0f)); }
    else if (act == 2) { float u = actT; a = u < 0.9f ? -3.0f * (u / 0.9f) : u < 1.3f ? -3.0f + 2.2f * ((u - 0.9f) / 0.4f) : -0.8f * (1 - std::min((u - 1.3f) / 1.3f, 1.0f)); b = sinf(t * 1.3f) * 0.15f; }
    else { a = -0.25f + sinf(t * 1.1f) * 0.15f; b = -0.25f - sinf(t * 1.1f) * 0.15f; }
    arm(p, up, 1, a); arm(p, up, -1, b);
}

}  // namespace sandel
