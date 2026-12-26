// ragdoll.h - 6.9 the dead fall as they were hit (the user: "Go for it", ragdolls). Included by ualbody.h, inside its namespace.
//
// While someone lives, the pose they were last drawn in is kept. When they die, twelve limbs of Jolt's (engine/rigid.h) are made
// from that very pose, joined as a body is (knees and elbows one way only), sent the way they were going and the way the last hit
// went, and from then on the skeleton follows the limbs. Their gun falls by itself. For show: where the game has them (f.pos,
// their crate) is as ever. Without Jolt, in water, far off, or beheaded and still kneeling: the clips, as before.
#pragma once
static void dollGround(V3 p); static V3 dollEye(); static void dollSync();   // (debris.h: the ground under it; where it is seen from)
static V3 hitPush[NSLOT]; static bool hitHead[NSLOT];    // (foot.h damageFighter: the last hit, m/s)
static void dollHit(int i, V3 push, bool head) { hitPush[i] = push; hitHead[i] = head; }
namespace doll {
static int& ON = cv::i("fx_ragdolls", 1, 0, 1, "the dead fall limb by limb (0: the old falls)", cv::LOOK); static float& PUSH = cv::f("ragdoll_push", 1.0f, 0, 6, "how hard a hit throws the body", cv::LOOK);
enum { PEL, CHEST, HEAD, UAL, LAL, UAR, LAR, THL, SHL, THR, SHR, NB };
struct Doll { bool on = false; int id[NB], gun = -1; M4 rest[NJ], gunRest; float at = 0; };
static Doll dolls[NSLOT]; static M4 lastG[NSLOT][NJ], lastGun[NSLOT]; static float lastAt[NSLOT]; static int made = 0, live = 0; static Rng rr;
static const int OF[NJ] = { PEL, PEL, PEL, CHEST, CHEST, HEAD, HEAD, CHEST, UAL, LAL, LAL, CHEST, UAR, LAR, LAR, THL, SHL, SHL, SHL, THR, SHR, SHR, SHR };
static M4 poseM(const rigid::Pose& q) { return qm({ q.q[0], q.q[1], q.q[2], q.q[3] }, V3(q.p[0], q.p[1], q.p[2])); }
static void drop(int i) { Doll& d = dolls[i]; if (!d.on) return; for (int k : d.id) rigid::away(k); if (d.gun >= 0) rigid::away(d.gun); d.on = false; }
static bool make(const Fighter& f, const M4 G[NJ], const M4& gun, bool armed) {
    const int i = f.id; Doll& d = dolls[i]; if (!rigid::start(4000)) return false; dollSync(); auto P = [&](int j) { return V3(G[j].m[12], G[j].m[13], G[j].m[14]); };
    const V3 up = norm(P(5) - P(1)), left = norm(P(8) - P(12)), fwd = norm(cross(left, up)); const V3 headUp = norm(P(6) - P(5) + up * 0.05f);
    struct Seg { V3 a, b; float r; }; const Seg s[NB] = { { P(1) - up * 0.04f, P(3), 0.115f }, { P(3) + up * 0.03f, P(5) - up * 0.04f, 0.135f }, { P(5) + headUp * 0.05f, P(6) + headUp * 0.17f, 0.085f },
        { P(8), P(9), 0.046f }, { P(9), P(10) + norm(P(10) - P(9)) * 0.10f, 0.040f }, { P(12), P(13), 0.046f }, { P(13), P(14) + norm(P(14) - P(13)) * 0.10f, 0.040f },
        { P(15), P(16), 0.070f }, { P(16), P(17) + norm(P(17) - P(16)) * 0.05f, 0.052f }, { P(19), P(20), 0.070f }, { P(20), P(21) + norm(P(21) - P(20)) * 0.05f, 0.052f } };
    const V3 push = hitPush[i] * PUSH, run(f.vel.x, clampf(f.vel.y, -12, 8), f.vel.z); V3 dir[NB]; for (int b = 0; b < NB; b++) dollGround((s[b].a + s[b].b) * 0.5f);
    for (int b = 0; b < NB; b++) { const V3 c = (s[b].a + s[b].b) * 0.5f, dv = s[b].b - s[b].a; const float L = len(dv); dir[b] = L > 1e-4f ? dv * (1 / L) : up; const V3 ax = cross(V3(0, 1, 0), dir[b]); const float sn = len(ax); const Q q = sn < 1e-5f ? (dir[b].y > 0 ? Q() : Q{ 1, 0, 0, 0 }) : qaxis(ax, atan2f(sn, dir[b].y));
        const float k = b == HEAD ? (hitHead[i] ? 2.2f : 0.9f) : b == CHEST ? (hitHead[i] ? 0.6f : 1.5f) : b == PEL ? 0.8f : 0.55f; const V3 v = run + push * k + V3(rr.r(-0.3f, 0.3f), rr.r(-0.1f, 0.4f), rr.r(-0.3f, 0.3f)), w(rr.r(-1.5f, 1.5f), rr.r(-1.5f, 1.5f), rr.r(-1.5f, 1.5f)); const float qv[4] = { q.x, q.y, q.z, q.w };
        d.id[b] = rigid::limb(&c.x, qv, s[b].r, std::max(L * 0.5f - s[b].r, 0.01f), &v.x, &w.x, i, b); if (d.id[b] < 0) { for (int k2 = 0; k2 < b; k2++) rigid::away(d.id[k2]); return false; } const M4 inv = skin::invRigid(qm(q, c)); for (int j = 0; j < NJ; j++) if (OF[j] == b) d.rest[j] = mul(inv, G[j]); }
    auto ball = [&](int a, int b, V3 at, V3 mid, float swing, float twist) { const V3 m = norm(mid); rigid::ball(d.id[a], d.id[b], &at.x, &m.x, &dir[b].x, swing, twist); };
    ball(PEL, CHEST, P(3), dir[PEL], 0.45f, 0.35f); ball(CHEST, HEAD, P(5), dir[CHEST], 0.75f, 0.7f); ball(CHEST, UAL, P(8), left * 0.75f - up * 0.5f + fwd * 0.45f, 1.45f, 0.9f); ball(CHEST, UAR, P(12), left * -0.75f - up * 0.5f + fwd * 0.45f, 1.45f, 0.9f);
    ball(PEL, THL, P(15), up * -0.85f + fwd * 0.5f + left * 0.15f, 0.95f, 0.35f); ball(PEL, THR, P(19), up * -0.85f + fwd * 0.5f - left * 0.15f, 0.95f, 0.35f);
    auto bend = [&](int a, int b, V3 at, V3 way) {   // (one way only: way, the side the lower part folds to)
        const V3 want = norm(cross(dir[a], way)), now = cross(dir[a], dir[b]); const V3 ax = len(now) > 0.2f && dot(now, want) > 0 ? norm(now) : want; rigid::hinge(d.id[a], d.id[b], &at.x, &ax.x, &dir[a].x, &dir[b].x, -0.03f, 2.45f); };
    bend(THL, SHL, P(16), fwd * -1); bend(THR, SHR, P(20), fwd * -1); bend(UAL, LAL, P(9), fwd + up * 0.4f); bend(UAR, LAR, P(13), fwd + up * 0.4f);
    d.gun = -1; if (armed) { const V3 c(gun.m[12], gun.m[13], gun.m[14]), v = run + push * 0.7f + V3(rr.r(-0.8f, 0.8f), rr.r(0.6f, 1.6f), rr.r(-0.8f, 0.8f)), w(rr.r(-4, 4), rr.r(-4, 4), rr.r(-4, 4)); const float h[3] = { 0.028f, 0.06f, f.gun == G_PISTOL ? 0.09f : 0.30f }; const Q q = mq(gun); const float qv[4] = { q.x, q.y, q.z, q.w }; const V3 mid = c + skin::xfD(gun, V3(0, 0, f.gun == G_PISTOL ? 0.03f : 0.12f));
        d.gun = rigid::gunBox(&mid.x, qv, h, &v.x, &w.x); d.gunRest = mul(skin::invRigid(qm(q, mid)), gun); }
    d.on = true; d.at = T; made++; return true;
}
static bool wet(const Fighter& f) { if (f.swim) return true; if (q2Deep(f.pos)) return q2WaterFn && q2WaterFn(f.pos + V3(0, 0.4f, 0)); return W.HW(f.pos.x, f.pos.z) < -0.4f && f.pos.y < 0.4f; }
// the pose the clips have it in, G, becomes the limbs' (and the gun's place, with it)
static void apply(const Fighter& f, M4 G[NJ], M4& gun, bool armed, bool real) {
    if (!real || f.id < 0 || f.id >= NSLOT || &f != &fighters[f.id]) return; const int i = f.id; Doll& d = dolls[i];
    if (f.alive) { if (d.on) drop(i); memcpy(lastG[i], G, sizeof lastG[i]); lastGun[i] = gun; lastAt[i] = T; return; }
    if (!d.on) { const bool kneel = f.headOff; if (!ON || lz::burnt(f) || f.riding || f.mini || (kneel ? f.deadT < 1.25f || f.deadT > 1.8f : f.deadT > 0.4f) || len(f.pos - dollEye()) > 70 || wet(f)) return; const bool kept = !kneel && lastAt[i] <= T && T - lastAt[i] < 0.5f && len(V3(lastG[i][1].m[12], lastG[i][1].m[13], lastG[i][1].m[14]) - f.pos) < 3; if (!make(f, kept ? lastG[i] : G, kept ? lastGun[i] : gun, armed)) return; }
    M4 B[NB]; for (int b = 0; b < NB; b++) { rigid::Pose q; if (!rigid::pose(d.id[b], q)) return; B[b] = poseM(q); } for (int j = 0; j < NJ; j++) G[j] = mul(B[OF[j]], d.rest[j]); rigid::Pose q; if (d.gun >= 0 && rigid::pose(d.gun, q)) gun = mul(poseM(q), d.gunRest);
}
static bool any() { return live > 0; }
static void clear() { for (int i = 0; i < NSLOT; i++) { drop(i); lastAt[i] = 1e9f; } live = 0; }
static void step() {   // (before the physics: the ground under each, those done with let go)
    live = 0; for (int i = 0; i < NSLOT; i++) { Doll& d = dolls[i]; if (!d.on) continue; const Fighter& f = fighters[i]; if (!f.on || f.alive || f.deadT > 10.7f || T < d.at || f.gibbed) { drop(i); continue; } live++; for (int k : d.id) { rigid::Pose q; if (rigid::pose(k, q)) dollGround(V3(q.p[0], q.p[1], q.p[2])); } }
}
static void headless() {   // (tests with no picture: made from standing, as nobody is drawn)
    for (int i = 0; i < NSLOT; i++) { const Fighter& f = fighters[i]; if (!f.on || f.mini) continue; if (!f.alive && !dolls[i].on && f.deadT > 0.4f) continue; build(); name(); PoseL L; sample(C_IDLE, 0, L); M4 G[NJ]; globals(L, G); const M4 base = mul(translate(f.pos), rotY(f.yaw)); for (int j = 0; j < NJ; j++) G[j] = mul(base, G[j]); M4 gun = mul(base, translate(V3(0.2f, 1.2f, 0.4f))); apply(f, G, gun, true, true); }
}
static V3 where(int i) { rigid::Pose q; if (i >= 0 && i < NSLOT && dolls[i].on && rigid::pose(dolls[i].id[PEL], q)) return V3(q.p[0], q.p[1], q.p[2]); return fighters[i].pos; }   // its hips
static float low(int i) { float y = 1e9f; if (dolls[i].on) for (int k : dolls[i].id) { rigid::Pose q; if (rigid::pose(k, q)) y = std::min(y, q.p[1]); } return y; }   // (tests)
static float tall(int i) { float y = -1e9f; if (dolls[i].on) for (int k : dolls[i].id) { rigid::Pose q; if (rigid::pose(k, q)) y = std::max(y, q.p[1]); } return y; }
}   // namespace doll
