#pragma once
// physobj.h - 3.9.13 physics objects (the user: "physics objects": bins, crates, cones and barrels knocked over and pushed,
// by you and the car). Part of game.cpp, after foot.h (eachCar, the fighters) and before scene.h (which draws them).
//
// Each is a rigid box (a cone, a wheelie bin, a crate, an oil drum) with its own mass and turn: gravity, its corners on the
// ground and the triangle collider's floors, a push out of buildings' walls, friction, a little bounce, and sleep when it
// has settled (asleep it costs nothing). Cars send them flying and lose a little speed; on foot you shove them by walking
// into them; blasts throw them; shots knock them. Placed when a world is built, from its own random numbers (the build's
// and the races' don't change): bins by the town's buildings, crates and drums in twos and threes, cones round roadworks at
// the road's edge. Simulated within 160 m of the camera. Offline and online alike, each game its own (cosmetic: they hurt
// no one and decide nothing).
// 6.1 (the user: "instead of the boxes youve drawn, add the boxes and barrels that have physics on them"): the towers' open
// floors are stocked with them, some stacked. One stands on another (standOn) and comes down when that goes; a wall as low as
// a window sill stops them, and a ceiling does.
namespace phys {
struct Q { float w = 1, x = 0, y = 0, z = 0; };
static Q qmul(const Q& a, const Q& b) { return { a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z, a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w }; }
static void qnorm(Q& q) { float l = sqrtf(q.w * q.w + q.x * q.x + q.y * q.y + q.z * q.z); if (l < 1e-9f) { q = Q(); return; } q.w /= l; q.x /= l; q.y /= l; q.z /= l; }
static void axes(const Q& q, V3& X, V3& Y, V3& Z) {
    X = V3(1 - 2 * (q.y * q.y + q.z * q.z), 2 * (q.x * q.y + q.w * q.z), 2 * (q.x * q.z - q.w * q.y));
    Y = V3(2 * (q.x * q.y - q.w * q.z), 1 - 2 * (q.x * q.x + q.z * q.z), 2 * (q.y * q.z + q.w * q.x));
    Z = V3(2 * (q.x * q.z + q.w * q.y), 2 * (q.y * q.z - q.w * q.x), 1 - 2 * (q.x * q.x + q.y * q.y));
}
enum { CONE, BIN, CRATE, DRUM, NKIND };
struct Kind { const char* name; V3 h; float mass, bounce, grip; };
static const Kind KINDS[NKIND] = { { "cone", V3(0.2f, 0.36f, 0.2f), 3, 0.25f, 0.6f }, { "bin", V3(0.3f, 0.52f, 0.36f), 14, 0.15f, 0.55f },
                                   { "crate", V3(0.4f, 0.4f, 0.4f), 18, 0.12f, 0.7f }, { "drum", V3(0.3f, 0.45f, 0.3f), 30, 0.2f, 0.45f } };
struct Body { int kind = 0; V3 p, v, w, home; Q q; float yaw0 = 0, still = 0, hitCool = 0; bool sleep = true; int tint = 0; bool in = false; int tower = -1; uint32_t uid = 0; int fell = -1; bool held = false; float base = 0; };   // (6.9.6 fell: the lot whose building came down with it. held: falling with it, crumble.h says where. base: the height it came to rest at in the heap)
// (in: 6.2 a tower's stock, drawn from nearer; whose)
static std::vector<Body> bodies; static uint32_t uids = 0; static bool anyFell = false;
static int worldGen = -1, carHits = 0, kicks = 0, blasts = 0, shots = 0, awakeN = 0; static Rng rr;
static Mesh mesh[NKIND]; static bool meshesBuilt = false;
static float testAt[4] = { NAN, 0, 0, 0 };   // (--physat X Z KIND: one put there first, for the tests)

// ---- the meshes: about their middle
static void cylInto(MB& m, float r0, float r1, float y0, float y1, int seg, V3 col, float mat, bool caps) {
    for (int i = 0; i < seg; i++) { float a0 = 6.2832f * i / seg, a1 = 6.2832f * (i + 1) / seg; V3 b0(cosf(a0) * r0, y0, sinf(a0) * r0), b1(cosf(a1) * r0, y0, sinf(a1) * r0), t0(cosf(a0) * r1, y1, sinf(a0) * r1), t1(cosf(a1) * r1, y1, sinf(a1) * r1);
        m.quad(b0, t0, t1, b1, col, mat); if (caps) { m.tri(V3(0, y1, 0), t1, t0, col * 0.9f, mat); m.tri(V3(0, y0, 0), b0, b1, col * 0.6f, mat); } }
}
static void boxInto(MB& m, V3 c, V3 h, V3 col, float mat) {
    V3 p[8]; for (int i = 0; i < 8; i++) p[i] = c + V3(i & 1 ? h.x : -h.x, i & 2 ? h.y : -h.y, i & 4 ? h.z : -h.z);
    m.quad(p[2], p[3], p[7], p[6], col, mat); m.quad(p[0], p[4], p[5], p[1], col * 0.6f, mat); m.quad(p[0], p[1], p[3], p[2], col * 0.85f, mat);
    m.quad(p[4], p[6], p[7], p[5], col * 0.85f, mat); m.quad(p[0], p[2], p[6], p[4], col * 0.75f, mat); m.quad(p[1], p[5], p[7], p[3], col * 0.75f, mat);
}
static void buildMeshes() {
    const float M = 5;
    { MB m; V3 org(0.95f, 0.36f, 0.05f), wht(0.92f, 0.92f, 0.9f), blk(0.05f, 0.05f, 0.05f);   // a traffic cone: a black square foot, orange with a white band
      boxInto(m, V3(0, -0.34f, 0), V3(0.2f, 0.02f, 0.2f), blk, M); cylInto(m, 0.16f, 0.11f, -0.32f, -0.05f, 16, org, M, false); cylInto(m, 0.11f, 0.075f, -0.05f, 0.08f, 16, wht, M, false); cylInto(m, 0.075f, 0.025f, 0.08f, 0.36f, 16, org, M, true);
      mesh[CONE].upload(m, "phys cone"); }
    { MB m; V3 g(0.12f, 0.3f, 0.16f), dk(0.06f, 0.06f, 0.07f);   // a wheelie bin: the body narrowing to its foot, a lid, wheels
      boxInto(m, V3(0, 0.02f, 0), V3(0.29f, 0.46f, 0.34f), g, M); boxInto(m, V3(0, 0.5f, 0.01f), V3(0.31f, 0.03f, 0.37f), g * 0.8f, M); boxInto(m, V3(0, 0.38f, -0.38f), V3(0.24f, 0.03f, 0.03f), dk, M);
      for (float s : { -1.0f, 1.0f }) boxInto(m, V3(s * 0.27f, -0.44f, -0.3f), V3(0.04f, 0.08f, 0.08f), dk, M);
      mesh[BIN].upload(m, "phys bin"); }
    { MB m; V3 wd(0.55f, 0.4f, 0.22f), dk(0.38f, 0.26f, 0.13f);   // a wooden crate: slats, a darker frame round its edges
      boxInto(m, V3(), V3(0.39f, 0.39f, 0.39f), wd, M);
      for (int a = 0; a < 3; a++) for (float s : { -1.0f, 1.0f }) for (float t : { -1.0f, 1.0f }) { V3 c, h;
          if (a == 0) { c = V3(0, s * 0.37f, t * 0.37f); h = V3(0.4f, 0.035f, 0.035f); } else if (a == 1) { c = V3(s * 0.37f, 0, t * 0.37f); h = V3(0.035f, 0.4f, 0.035f); } else { c = V3(s * 0.37f, t * 0.37f, 0); h = V3(0.035f, 0.035f, 0.4f); }
          boxInto(m, c, h, dk, M); }
      mesh[CRATE].upload(m, "phys crate"); }
    { MB m; V3 bl(0.12f, 0.24f, 0.55f), rim(0.3f, 0.32f, 0.36f);   // an oil drum: two ribs, rims
      cylInto(m, 0.29f, 0.29f, -0.45f, 0.45f, 18, bl, M, true); for (float y : { -0.15f, 0.15f }) cylInto(m, 0.305f, 0.305f, y - 0.025f, y + 0.025f, 18, bl * 0.75f, M, false);
      for (float y : { -0.44f, 0.44f }) cylInto(m, 0.3f, 0.3f, y - 0.012f, y + 0.012f, 18, rim, M, false);
      mesh[DRUM].upload(m, "phys drum"); }
    meshesBuilt = true;
}

// ---- where they go
static float groundAt(float x, float z, float y) { return std::max(W.ground(x, z, y), W.ctFloor(x, z, y)); }
static bool roomAt(float x, float z, float r) {
    float h = W.H(x, z); if (W.HW(x, z) < 0.4f || W.RD(x, z) < ROADW + 1.6f) return false;
    if (groundAt(x, z, h + 3) > h + 0.3f) return false;   // (in a building, on a step, under a roof)
    for (float a = 0; a < 6.28f; a += 1.5708f) if (groundAt(x + cosf(a) * r, z + sinf(a) * r, h + 3) > h + 0.3f) return false;
    if (W.shopDoors && flatDist(V3(x, 0, z), V3(W.shopDoor[0], 0, W.shopDoor[2])) < 3) return false;
    for (const auto& l : W.ladders) if (flatDist(V3(x, 0, z), V3(l.x, 0, l.z)) < 2) return false;
    for (const Body& b : bodies) if (flatDist(b.p, V3(x, 0, z)) < 1.3f) return false;
    return true;
}
static void put(int kind, float x, float z, float yaw, int tint = 0, float yHint = NAN) { const bool in = kind >= 100; const int up = kind % 100 / 10; kind %= 10; kind = std::min(kind, NKIND - 1);
    Body b; b.kind = kind; float h = groundAt(x, z, std::isfinite(yHint) ? yHint + 1 : W.H(x, z) + 1); b.p = V3(x, h + KINDS[kind].h.y + 0.01f + up * 0.8f, z); b.in = in; b.home = b.p; b.yaw0 = yaw; b.tint = tint;
    b.q = { cosf(yaw * 0.5f), 0, sinf(yaw * 0.5f), 0 }; b.uid = ++uids; bodies.push_back(b);
}
static void place() {
    bodies.clear(); rr.s = 99173u + (unsigned)W.id * 7919u; carHits = kicks = blasts = shots = 0;
    if (std::isfinite(testAt[0])) { put(std::min((int)testAt[2], NKIND - 1), testAt[0], testAt[1], testAt[3]); if (testAt[2] >= 9) { bodies.clear(); for (int k = 0; k < 8; k++) put(k % 4, testAt[0] + (k % 4) * 1.3f, testAt[1] + (k / 4) * 1.4f, k * 0.4f, k % 3); } }   // (KIND 9: two of each in a row, for a look)
    for (size_t i = 0; i + 4 < W.iprops.size(); i += 5) put((int)W.iprops[i], W.iprops[i + 1], W.iprops[i + 3], W.iprops[i + 4], (int)(i / 5) % 3, W.iprops[i + 2]);   // (4.1 the interiors' stock, on their floors; 6.2 a kind + 100 is a tower's, + 10 stands on a crate)
    if (W.space || W.flat || (W.def && W.def->water)) return;
    int inT = 0; for (const Body& b : bodies) inT += b.in; const int CAP = 260 + inT;   // (6.1 the towers' are over and above the town's)
    for (const auto& l : W.lots) { if ((int)bodies.size() >= CAP) break; if (rr.f() > 0.32f) continue;   // by a third of the town's buildings: a bin or two, or crates and drums
        float ca = cosf(l.ang), sa = sinf(l.ang); int side = (int)(rr.f() * 3.99f); float along = rr.r(-0.7f, 0.7f);
        float lx = side < 2 ? (side ? 1 : -1) * (l.hx + 0.85f) : along * l.hx, lz = side < 2 ? along * l.hz : (side == 2 ? 1 : -1) * (l.hz + 0.85f);
        float x = l.x + lx * ca + lz * sa, z = l.z - lx * sa + lz * ca;
        float u = rr.f(); int kind = u < 0.55f ? BIN : u < 0.8f ? CRATE : DRUM; int n = kind == BIN ? 1 + (rr.f() < 0.4f) : 2 + (rr.f() < 0.5f);
        V3 run(side < 2 ? sa : ca, 0, side < 2 ? ca : -sa);   // (along the wall)
        for (int k = 0; k < n; k++) { float px = x + run.x * k * 0.95f, pz = z + run.z * k * 0.95f; if (!roomAt(px, pz, 0.45f)) continue;
            put(kind == CRATE && k == 2 ? DRUM : kind, px, pz, l.ang + rr.r(-0.25f, 0.25f), (int)(rr.f() * 3)); }
    }
    if (!W.ts.empty()) for (int g = 0; g < 10 && (int)bodies.size() < CAP + 60; g++) {   // roadworks: a line of cones along the road's edge
        int i = (int)(rr.f() * (W.ts.size() - 1)); const TS& s = W.ts[i]; if (s.br || s.tun || !W.city(s.x, s.z)) continue;
        float side = rr.f() < 0.5f ? -1 : 1; V3 t(s.tx, 0, s.tz), nrm(-s.tz * side, 0, s.tx * side);
        for (int k = 0; k < 6; k++) { V3 q = V3(s.x, 0, s.z) + nrm * (ROADW - 0.7f) + t * (k * 2.6f); if (W.HW(q.x, q.z) < 0.4f || groundAt(q.x, q.z, W.H(q.x, q.z) + 3) > W.H(q.x, q.z) + 0.3f) continue;
            put(CONE, q.x, q.z, rr.r(0, 6.28f)); }
    }
}

// ---- the simulation
static V3 iInvWorld(const Body& b, V3 v) {   // (the inverse of its inertia, in the world: a box's)
    const Kind& K = KINDS[b.kind]; V3 h = K.h * 2; float m = K.mass; V3 inv(12 / (m * (h.y * h.y + h.z * h.z)), 12 / (m * (h.x * h.x + h.z * h.z)), 12 / (m * (h.x * h.x + h.y * h.y)));
    V3 X, Y, Z; axes(b.q, X, Y, Z); float lx = dot(v, X) * inv.x, ly = dot(v, Y) * inv.y, lz = dot(v, Z) * inv.z; return X * lx + Y * ly + Z * lz;
}
static void impulse(Body& b, V3 at, V3 J) { const Kind& K = KINDS[b.kind]; b.v = b.v + J * (1 / K.mass); b.w = b.w + iInvWorld(b, cross(at - b.p, J)); b.sleep = false; b.still = 0; }
static void wake(Body& b) { b.sleep = false; b.still = 0; }
static float reachY(const Body& b) { V3 X, Y, Z; axes(b.q, X, Y, Z); const V3 h = KINDS[b.kind].h; return fabsf(X.y) * h.x + fabsf(Y.y) * h.y + fabsf(Z.y) * h.z; }   // 6.1 from its middle to its lowest point
static bool upright(const Body& b) { return 1 - 2 * (b.q.x * b.q.x + b.q.z * b.q.z) > 0.94f; }
static bool restsOn(const Body& a, const Body& b) { return upright(b) && a.p.y - reachY(a) > b.p.y + KINDS[b.kind].h.y - 0.2f; }   // (a is over b, not beside it)
static std::vector<int> nearBy;   // (what the body being stepped could stand on)
static float standOn(float x, float z, float y) {   // the top of an upright one under this point, or far below
    float g = -1e9f; for (int i : nearBy) { const Body& o = bodies[i]; const V3 h = KINDS[o.kind].h; const float top = o.p.y + h.y; if (y < top - 0.15f || top < g || !upright(o)) continue;
        V3 X, Y, Z; axes(o.q, X, Y, Z); const float dx = x - o.p.x, dz = z - o.p.z; if (fabsf(dx * X.x + dz * X.z) <= h.x && fabsf(dx * Z.x + dz * Z.z) <= h.z) g = top; }
    return g;
}
static float ceilAt(float x, float z, float y) {   // the underside of the lowest box over this point
    float c = 1e9f; if (!W.flat) for (int bi : W.cell(x, z)) {
        if (const int h = W.hullOf(bi); h >= 0) { W.hullNear(h, x, z, 0, y, y + World::TW_F, [&](const Box& q) { if (q.y0 < y || q.y0 > c) return; const float dx = x - q.cx, dz = z - q.cz; if (fabsf(dx * q.ca - dz * q.sa) <= q.hx && fabsf(dx * q.sa + dz * q.ca) <= q.hz) c = q.y0; }); continue; }
        const Box& q = W.boxes[bi]; if (q.y0 < y || q.y0 > c) continue; const float dx = x - q.cx, dz = z - q.cz; if (fabsf(dx * q.ca - dz * q.sa) <= q.hx && fabsf(dx * q.sa + dz * q.ca) <= q.hz) c = q.y0; }
    return c;
}
static void stepBody(Body& b, float dt) {
    const Kind& K = KINDS[b.kind]; float invM = 1 / K.mass;
    b.v.y -= 9.81f * dt; b.v = b.v * (1 - 0.05f * dt); b.w = b.w * (1 - 0.6f * dt);
    float wl = len(b.w); if (wl > 25) b.w = b.w * (25 / wl);
    if (b.v.y > 0) { const float rh = reachY(b), c = ceilAt(b.p.x, b.p.z, b.p.y); if (b.p.y + rh + b.v.y * dt > c) { b.v.y *= -0.2f; b.p.y = std::min(b.p.y, c - rh); } }   // (6.1 a ceiling: a blast upstairs threw them through it)
    b.p = b.p + b.v * dt;
    { Q dq{ 0, b.w.x * dt * 0.5f, b.w.y * dt * 0.5f, b.w.z * dt * 0.5f }; Q d = qmul(dq, b.q); b.q.w += d.w; b.q.x += d.x; b.q.y += d.y; b.q.z += d.z; qnorm(b.q); }
    // the ground: each corner below it is pushed up, with an impulse against its speed into it (and friction across)
    const bool heap = b.fell >= 0 && fall::over(b.fell, b.p);   // (6.9.6 in a fallen building's heap: it lies where it came to rest, not on the flat top that is stood on)
    V3 X, Y, Z; axes(b.q, X, Y, Z); V3 c[8]; float gy[8]; bool any = false; float deep = 0;
    for (int i = 0; i < 8; i++) { c[i] = b.p + X * (i & 1 ? K.h.x : -K.h.x) + Y * (i & 2 ? K.h.y : -K.h.y) + Z * (i & 4 ? K.h.z : -K.h.z); gy[i] = std::max(groundAt(c[i].x, c[i].z, std::min(c[i].y + 0.45f, b.p.y - 0.85f)), standOn(c[i].x, c[i].z, c[i].y)); if (c[i].y < gy[i]) { any = true; deep = std::max(deep, gy[i] - c[i].y); } }
    if (heap) { any = false; deep = 0; for (int i = 0; i < 8; i++) { gy[i] = b.base; if (c[i].y < gy[i]) { any = true; deep = std::max(deep, gy[i] - c[i].y); } } }
    if (any) {
        for (int it = 0; it < 3; it++) for (int i = 0; i < 8; i++) { if (c[i].y >= gy[i]) continue; V3 r = c[i] - b.p, vr = b.v + cross(b.w, r); float vn = vr.y;
            V3 n(0, 1, 0); float kn = invM + dot(n, cross(iInvWorld(b, cross(r, n)), r));
            if (vn < 0) { float j = -(1 + (it == 0 ? K.bounce : 0)) * vn / kn; b.v = b.v + n * (j * invM); b.w = b.w + iInvWorld(b, cross(r, n * j));
                vr = b.v + cross(b.w, r); V3 vt(vr.x, 0, vr.z); float tl = len(vt);
                if (tl > 1e-4f) { V3 t = vt * (-1 / tl); float kt = invM + dot(t, cross(iInvWorld(b, cross(r, t)), r)); float jt = std::min(tl / kt, K.grip * j); b.v = b.v + t * (jt * invM); b.w = b.w + iInvWorld(b, cross(r, t * jt)); } } }
        b.p.y += deep * 0.8f; float slow = std::max(0.0f, 1 - 1.6f * dt); b.v.x *= slow; b.v.z *= slow; b.w = b.w * std::max(0.0f, 1 - 1.2f * dt);   // (rolling and scraping along)
        if (b.v.y < 0 && deep > 0.02f) b.v.y *= 0.5f;
    }
    // walls: buildings' sides and the solid props
    if (!heap) { float imp = 0; V3 pc = b.p; pc.y = b.p.y - reachY(b) - 0.68f; float rad = std::min(K.h.x, K.h.z) + 0.02f; if (W.collide(pc, b.v, rad, imp)) { b.p.x = pc.x; b.p.z = pc.z; b.w = b.w * 0.8f; } }
    if (!heap) { V3 feet = b.p - V3(0, K.h.y, 0); V3 v2 = b.v; if (W.ctPush(feet, std::min(K.h.x, K.h.z), v2, 0.6f)) { b.p.x = feet.x; b.p.z = feet.z; b.v.x = v2.x; b.v.z = v2.z; } }
    if (b.p.y < -60) { b.p = b.home; b.v = b.w = V3(); b.q = { cosf(b.yaw0 * 0.5f), 0, sinf(b.yaw0 * 0.5f), 0 }; b.sleep = true; }   // (off the world: back where it stood)
    // settled: asleep
    if (any && len(b.v) < 0.18f && len(b.w) < 0.35f) { b.still += dt; if (b.still > 0.6f) { b.sleep = true; b.v = b.w = V3(); } } else b.still = 0;
}
static void touch(float dt) {
    // cars: thrown ahead of the car and up, spun; the car loses a little of its speed
    eachCar([&](Car& car) { V3 cv = car.vel; float sp = len(V3(cv.x, 0, cv.z)); float cy = cosf(car.yaw), sy = sinf(car.yaw);
        for (Body& b : bodies) { const Kind& K = KINDS[b.kind]; float dy = b.p.y - car.pos.y; if (dy < -0.6f || dy > 1.9f) continue;
            float dx = b.p.x - car.pos.x, dz = b.p.z - car.pos.z; if (dx * dx + dz * dz > 16) continue; float lx = dx * cy - dz * sy, lz = dx * sy + dz * cy, r = std::max(K.h.x, K.h.z);
            if (fabsf(lx) > 1.0f + r || fabsf(lz) > 2.35f + r) continue;
            V3 out = fabsf(lx) - 1.0f > fabsf(lz) - 2.35f ? V3(cy, 0, -sy) * (lx > 0 ? 1.0f : -1.0f) : V3(sy, 0, cy) * (lz > 0 ? 1.0f : -1.0f);
            float rel = dot(cv - b.v, out);
            if (rel < 1.0f) { float pen = (fabsf(lx) - 1.0f > fabsf(lz) - 2.35f) ? 1.0f + r - fabsf(lx) : 2.35f + r - fabsf(lz); if (pen > 0.03f) { b.p = b.p + out * pen; if (b.sleep) { b.sleep = false; b.still = 0.5f; } } continue; }   // (a car at rest or leaving: only out of its way)
            wake(b); b.v = V3(cv.x, 0, cv.z) * (0.72f + 1.2f / K.mass) + out * (1.5f + 0.15f * sp) + V3(0, 1.5f + 0.09f * sp * (b.kind == CONE ? 1.5f : 1.0f), 0);
            b.w = b.w + V3(rr.r(-1, 1), rr.r(-1, 1), rr.r(-1, 1)) * (2 + sp * 0.35f);
            float pen = (fabsf(lx) - 1.0f > fabsf(lz) - 2.35f) ? 1.0f + r - fabsf(lx) : 2.35f + r - fabsf(lz); b.p = b.p + out * std::max(0.0f, pen);
            if (b.hitCool <= 0) { carHits++; float k = clampf(KINDS[b.kind].mass / 1400.0f, 0, 0.03f); car.vel = car.vel * (1 - k); if (&car == &player && sp > 4) { sfx(b.p, b.kind == DRUM ? 140 : b.kind == CONE ? 600 : 260, 0.12f, std::min(0.5f, sp * 0.02f), 0, -200); rumble(0.15f, 60); } }
            b.hitCool = 0.25f; } });
    // on foot: shoved by whoever walks into them, harder at a run
    for (int i = 0; i < NSLOT; i++) { Fighter& f = fighters[i]; if (!f.on || !f.alive) continue;
        for (Body& b : bodies) { const Kind& K = KINDS[b.kind]; float r = std::max(K.h.x, K.h.z) + 0.35f; V3 d = b.p - f.pos; if (d.y < -0.5f || d.y > 1.8f) continue; d.y = 0; float L = len(d); if (L > r || L < 1e-4f) continue;
            V3 n = d * (1 / L); float fs = dot(V3(f.vel.x, 0, f.vel.z), n); b.p = b.p + n * (r - L) * 0.6f;
            if (fs > 0.4f) { wake(b); float k = std::min(1.0f, 10.0f / K.mass); b.v = b.v + n * (fs * 1.1f * k) * dt * 12; b.v.y = std::max(b.v.y, b.kind == CONE ? 0.6f : 0.15f);
                b.w = b.w + cross(V3(0, 1, 0), n) * (fs * 2.5f * k) * dt * 6; if (b.hitCool <= 0) { kicks++; b.hitCool = 0.4f; } } } }
    // one another: pushed apart, and what moves passes some of it on
    for (size_t i = 0; i < bodies.size(); i++) { Body& a = bodies[i]; if (a.sleep) continue;
        for (size_t j = 0; j < bodies.size(); j++) { if (j == i) continue; Body& b = bodies[j]; float ra = len(KINDS[a.kind].h) * 0.75f, rb = len(KINDS[b.kind].h) * 0.75f; V3 d = b.p - a.p; float L = len(d);
            if (L > ra + rb || L < 1e-4f || restsOn(a, b) || restsOn(b, a)) continue; V3 n = d * (1 / L); float ma = KINDS[a.kind].mass, mb = KINDS[b.kind].mass, pen = ra + rb - L;
            a.p = a.p - n * (pen * mb / (ma + mb)); b.p = b.p + n * (pen * ma / (ma + mb)); float vn = dot(a.v - b.v, n);
            if (vn > 0) { float j2 = (1.3f * vn) / (1 / ma + 1 / mb); a.v = a.v - n * (j2 / ma); b.v = b.v + n * (j2 / mb); wake(b); } } }
}
// 6.1 the towers' crates and drums: only in those near you (a town has thousands); away for good when you have gone far, new when you come back
static std::vector<uint8_t> stocked;
static void stockTowers() {
    static float t = -9; if (stocked.size() != W.twrs.size()) stocked.assign(W.twrs.size(), 0); else if (fabsf(T - t) < 0.5f) return; t = T; if (stocked.empty()) return;
    const V3 p = avatarPos(); bool drop = false; std::vector<uint8_t> add(stocked.size(), 0);
    for (size_t k = 0; k < stocked.size(); k++) { const float d = flatDist(W.twrs[k].O, p); if (!stocked[k] && d < 90) { if (fall::n && fall::gone(W.twrs[k].O + V3(0, W.twrs[k].fy + 1 - W.twrs[k].O.y, 0))) continue; stocked[k] = 1; add[k] = 1; } else if (stocked[k] && d > 150) { stocked[k] = 0; drop = true; } }
    if (drop) { size_t w = 0; for (size_t i = 0; i < bodies.size(); i++) if (bodies[i].tower < 0 || stocked[bodies[i].tower]) bodies[w++] = bodies[i]; bodies.resize(w); }
    for (size_t i = 0; i + 5 < W.towerStock.size(); i += 6) { const float* q = &W.towerStock[i]; if (!add[(int)q[5]]) continue; put((int)q[0], q[1], q[3], q[4], (int)(i / 6) % 3, q[2]); bodies.back().tower = (int)q[5]; }
}
static void step(float dt) {
    if (W.gen != worldGen || (anyFell && !fall::n)) { worldGen = W.gen; place(); stocked.clear(); anyFell = false; }   // (6.9.6 the buildings stand again: so does what was in them)
    stockTowers();
    if (bodies.empty() || dt <= 0) return;
    for (Body& b : bodies) b.hitCool = std::max(0.0f, b.hitCool - dt);
    touch(dt);
    awakeN = 0; int n = std::max(1, (int)ceilf(dt / (1 / 120.0f))); float h = dt / n;
    for (Body& b : bodies) { if (b.sleep || b.held || (flatDist(b.p, camPos) > 160 && flatDist(b.p, avatarPos()) > 160)) continue; awakeN++;
        nearBy.clear(); const bool going = len(b.v) > 0.15f; for (int i = 0; i < (int)bodies.size(); i++) { Body& o = bodies[i]; if (&o == &b || fabsf(o.p.y - b.p.y) > 1.6f || flatDist(o.p, b.p) > 1.3f) continue; nearBy.push_back(i); if (going && o.sleep && flatDist(o.p, b.p) < 0.9f && restsOn(o, b)) wake(o); }   // (6.1 what stood on it comes with it, or down)
        for (int k = 0; k < n && !b.sleep; k++) stepBody(b, h); }
}
// a blast at p: what is within r is thrown out from it and up, the nearer the harder
static void blastAt(V3 p, float r) {
    for (Body& b : bodies) { V3 d = b.p - p; float L = len(d); if (L > r) continue; float k = 1 - L / r; V3 n = L > 0.05f ? d * (1 / L) : V3(0, 1, 0);
        float J = KINDS[b.kind].mass * (6 + 14 * k); impulse(b, b.p + V3(rr.r(-0.2f, 0.2f), -0.2f, rr.r(-0.2f, 0.2f)), (n + V3(0, 0.8f, 0)) * J); blasts++; }
}
// a shot along o + d t, up to maxT: the first it meets is knocked (true, *t where); something nearer than maxT stopped it first
static bool hitLine(V3 o, V3 d, float maxT, float& t, float dmg) {
    int hit = -1; float best = maxT;
    for (int i = 0; i < (int)bodies.size(); i++) { const Body& b = bodies[i]; V3 q = b.p - o; float tt = dot(q, d); if (tt < 0 || tt > best) continue; float r = std::max(KINDS[b.kind].h.x, KINDS[b.kind].h.z) + 0.05f;
        if (len(q - d * tt) < r && fabsf((o + d * tt).y - b.p.y) < KINDS[b.kind].h.y) { best = tt; hit = i; } }
    if (hit < 0) return false;
    Body& b = bodies[hit]; t = best; impulse(b, o + d * best, d * (3 + dmg * 0.25f)); shots++; return true;
}
static void draw(Prog& p, bool lit) {
    if (bodies.empty()) return; if (!meshesBuilt) buildMeshes();
    static const V3 TINT[3] = { V3(1, 1, 1), V3(0.75f, 0.85f, 1.3f), V3(1.25f, 0.9f, 0.7f) };
    for (const Body& b : bodies) {
        if (flatDist(b.p, camPos) > (lit ? drawFar(b.in && b.fell < 0 ? 90.0f : 260.0f) : (b.in ? 30.0f : 120.0f))) continue;
        V3 X, Y, Z; axes(b.q, X, Y, Z); M4 m = ident(); m.m[0] = X.x; m.m[1] = X.y; m.m[2] = X.z; m.m[4] = Y.x; m.m[5] = Y.y; m.m[6] = Y.z; m.m[8] = Z.x; m.m[9] = Z.y; m.m[10] = Z.z; m.m[12] = b.p.x; m.m[13] = b.p.y; m.m[14] = b.p.z;
        if (lit) p.v3("uPaint", b.kind == BIN || b.kind == DRUM ? TINT[b.tint] : V3(1, 1, 1)); p.m4("uModel", m); mesh[b.kind].draw();
    }
}
// 6.9.6 (the user: "boxes and barrels need to fall with the buildikng as well") a building going down: everything in it, on it or against its walls
template <class Fn> static void ofLot(int lot, Fn fn) { for (Body& b : bodies) if (b.fell < 0 && fall::over(lot, b.p, 1.6f)) fn(b); }
static void loosen(int lot) {   // (no pieces to fall among: they drop on what is left; too far off to be seen, they are down)
    const World::Lot& l = W.lots[lot]; ofLot(lot, [&](Body& b) { b.fell = lot; b.tower = -1; b.base = fall::over(lot, b.p) ? l.gy + fall::rubbleH(l) * 0.7f : W.H(b.p.x, b.p.z); b.w = V3(rr.r(-2, 2), rr.r(-1, 1), rr.r(-2, 2)); wake(b); anyFell = true; if (flatDist(b.p, camPos) > 150 && flatDist(b.p, avatarPos()) > 150) { b.p.y = b.base + KINDS[b.kind].h.y; b.w = V3(); b.sleep = true; } }); }
static Body* byUid(uint32_t u) { for (Body& b : bodies) if (b.uid == u) return &b; return nullptr; }
static int moved() { int n = 0; for (const Body& b : bodies) if (flatDist(b.p, b.home) > 0.5f) n++; return n; }
static int upstairs() { int n = 0; for (const Body& b : bodies) n += b.in; return n; }
static int toppled() { int n = 0; for (const Body& b : bodies) { V3 X, Y, Z; axes(b.q, X, Y, Z); if (Y.y < 0.7f) n++; } return n; }
}   // namespace phys
static void physStep(float dt) { phys::step(dt); }
static void physDraw(Prog& p, bool lit) { phys::draw(p, lit); }
static void physBlast(V3 p, float r) { phys::blastAt(p, r); }
static bool physHitLine(V3 o, V3 d, float maxT, float& t, float dmg) { return phys::hitLine(o, d, maxT, t, dmg); }
