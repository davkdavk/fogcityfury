// ualbody.h - 3.9.0 people on foot as one skinned body moved by real animation (the user: "i just feel like our
// movement is from 1998"; his Universal Animation Library, Quaternius, CC0). The mannequin and its clips are baked into
// anim_ual.h by tools/bake_anims.py. Each frame a fighter's state picks clips and how much of each (standing, walking,
// jogging and sprinting blended by speed and kept in step with its stride; crouched; in the air; landing; rolling;
// riding; down), the legs turned to the way it runs and the chest back to where it aims, then its arms reach for the
// gun where the pose system (foot.h bodyMats) holds it. Skinned on the CPU, a mesh a fighter. --oldbody: the old body.
#pragma once
#include "../data/anim_ual.h"
namespace ualb {
using namespace ual;
static bool off = false;   // (--oldbody)
struct Q { float x = 0, y = 0, z = 0, w = 1; };
static Q qmul(Q a, Q b) { return { a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z }; }
static Q qnorm(Q q) { float l = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w); if (l < 1e-8f) return Q(); return { q.x / l, q.y / l, q.z / l, q.w / l }; }
static Q qaxis(V3 a, float ang) { a = norm(a); float s = sinf(ang * 0.5f); return { a.x * s, a.y * s, a.z * s, cosf(ang * 0.5f) }; }
static Q qlerp(Q a, Q b, float t) { if (a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0) b = { -b.x, -b.y, -b.z, -b.w }; return qnorm({ a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t }); }
static M4 qm(Q q, V3 t) {   // (rotation then the place, column-major as M4)
    M4 r = ident(); float x = q.x, y = q.y, z = q.z, w = q.w;
    r.m[0] = 1 - 2 * (y * y + z * z); r.m[1] = 2 * (x * y + z * w); r.m[2] = 2 * (x * z - y * w);
    r.m[4] = 2 * (x * y - z * w); r.m[5] = 1 - 2 * (x * x + z * z); r.m[6] = 2 * (y * z + x * w);
    r.m[8] = 2 * (x * z + y * w); r.m[9] = 2 * (y * z - x * w); r.m[10] = 1 - 2 * (x * x + y * y);
    r.m[12] = t.x; r.m[13] = t.y; r.m[14] = t.z; return r; }
static Q mq(const M4& m) {   // (a rotation matrix's quaternion)
    float tr = m.m[0] + m.m[5] + m.m[10]; Q q;
    if (tr > 0) { float s = sqrtf(tr + 1) * 2; q = { (m.m[6] - m.m[9]) / s, (m.m[8] - m.m[2]) / s, (m.m[1] - m.m[4]) / s, 0.25f * s }; }
    else if (m.m[0] > m.m[5] && m.m[0] > m.m[10]) { float s = sqrtf(1 + m.m[0] - m.m[5] - m.m[10]) * 2; q = { 0.25f * s, (m.m[4] + m.m[1]) / s, (m.m[8] + m.m[2]) / s, (m.m[6] - m.m[9]) / s }; }
    else if (m.m[5] > m.m[10]) { float s = sqrtf(1 + m.m[5] - m.m[0] - m.m[10]) * 2; q = { (m.m[4] + m.m[1]) / s, 0.25f * s, (m.m[9] + m.m[6]) / s, (m.m[8] - m.m[2]) / s }; }
    else { float s = sqrtf(1 + m.m[10] - m.m[0] - m.m[5]) * 2; q = { (m.m[8] + m.m[2]) / s, (m.m[9] + m.m[6]) / s, 0.25f * s, (m.m[1] - m.m[4]) / s }; }
    return qnorm(q); }
// a pose: each bone's own turn, and where the root and the pelvis are
struct PoseL { Q r[NJ]; V3 root, pel; };
static int clipIdx(const char* n) { for (int c = 0; c < NCLIP; c++) if (!strcmp(CLIPS[c].name, n)) return c; return 0; }
static float clipLen(int c) { return (CLIPS[c].frames - 1) / FPS; }
static void sample(int c, float t, PoseL& o) {   // t in seconds: a loop wraps, the rest hold their ends
    const Clip& C = CLIPS[c]; float L = clipLen(c), u;
    if (C.loop) { t = fmodf(t, L); if (t < 0) t += L; } else t = clampf(t, 0, L);
    u = t * FPS; int f0 = std::min((int)u, C.frames - 1), f1 = C.loop ? (f0 + 1) % C.frames : std::min(f0 + 1, C.frames - 1); float a = u - f0;
    for (int j = 0; j < NJ; j++) { const short* p = C.rot + ((size_t)f0 * NJ + j) * 4; const short* q = C.rot + ((size_t)f1 * NJ + j) * 4;
        Q A{ p[0] / 32767.f, p[1] / 32767.f, p[2] / 32767.f, p[3] / 32767.f }, B{ q[0] / 32767.f, q[1] / 32767.f, q[2] / 32767.f, q[3] / 32767.f }; o.r[j] = qlerp(A, B, a); }
    auto v3 = [&](const float* d, int f) { return V3(d[f * 3], d[f * 3 + 1], d[f * 3 + 2]); };
    o.root = v3(C.rootT, f0) * (1 - a) + v3(C.rootT, f1) * a; o.pel = v3(C.pelT, f0) * (1 - a) + v3(C.pelT, f1) * a;
}
static void blendUpper(PoseL& a, const PoseL& b, float w) {   // (5.2.1 the chest, the head and the arms only: the legs keep running)
    if (w <= 0) return; w = std::min(w, 1.0f); for (int j = 2; j <= 14; j++) a.r[j] = qlerp(a.r[j], b.r[j], w); }
static void blend(PoseL& a, const PoseL& b, float w) {   // a becomes a (1 - w) + b w
    if (w <= 0) return; if (w >= 1) { a = b; return; }
    for (int j = 0; j < NJ; j++) a.r[j] = qlerp(a.r[j], b.r[j], w);
    a.root = a.root * (1 - w) + b.root * w; a.pel = a.pel * (1 - w) + b.pel * w;
}
static void addClip(PoseL& acc, float& wsum, int c, float t, float w) { if (w <= 0.001f) return; PoseL p; sample(c, t, p); if (wsum <= 0) acc = p; else blend(acc, p, w / (wsum + w)); wsum += w; }
// each bone's matrix in the body's own space (the mannequin's metres, facing +z, feet at 0)
static void globals(const PoseL& P, M4 G[NJ]) {
    for (int j = 0; j < NJ; j++) { V3 t = j == 0 ? P.root : j == 1 ? P.pel : V3(REST_T[j][0], REST_T[j][1], REST_T[j][2]);
        M4 L = qm(P.r[j], t); G[j] = PARENT[j] < 0 ? L : mul(G[PARENT[j]], L); }
}
// the clips by name
// tests
static struct Stats { int goggles = 0; int drawn = 0, posed = 0, bad = 0; float handErr = 0; int lastClip = -1; int gpu = 0, backs = 0, lastDir = -1, carried = 0, rtBodies = 0, punches = 0; int glassBodies = 0, hearts = 0, kneels = 0, burns = 0, headless = 0; float bpm = 0; } stats;   // (5.6.0 glassBodies: drawn through their glass chests; hearts: hearts drawn; kneels: frames a headless body knelt or fell; bpm: your heart's pace)   // (carried: 3.9.4 drawn with the gun in the right hand alone; rtBodies: posed for the ray tracer)   // (lastDir: 3.9.3 of the eight-way clips, the one most in the last pose)
// 3.9.7 (the user, marking a screenshot: "his feet need to go at the lowest green dot. bum on the line above and hands where
// the top dot is on the handle grips"): where on the jetski the rider sits, puts his feet and holds on, in the ski's own
// frame (x to its left, y up, z forward), measured from its model's vertices (jetski.h sets them for the model drawn);
// skiRef: the point the rider's hips are carried at (jetski.h SEAT_Y, SEAT_Z)
static V3 skiRef(0, 0.90f, -0.45f), skiBum(0, 0.76f, -0.16f), skiGrip(0.33f, 0.92f, 0.48f), skiFoot(0.34f, 0.30f, 0.20f);
static int JOG8[8], CROUCH8[8], C_DEATH2, C_CLIDLE, C_CLUP, C_CLDOWN;   // (3.9.3 the Pro pack's eight ways round: forward, then turning left, by 45 degrees)
static int C_JAB = -1, C_CROSS = -1;   // (5.2.1 the punches)
static int C_IDLE, C_WALK, C_JOG, C_SPRINT, C_CIDLE, C_CWALK, C_JSTART, C_JLOOP, C_JLAND, C_ROLL, C_PIDLE, C_HIT, C_DEATH, C_SIT, C_DANCE, C_SWIM, C_SWIMIDLE = -1; static bool named = false;
static void name() { if (named) return; named = true;
    C_IDLE = clipIdx("Idle_Loop"); C_WALK = clipIdx("Walk_Loop"); C_JOG = clipIdx("Jog_Fwd_Loop"); C_SPRINT = clipIdx("Sprint_Loop"); C_CIDLE = clipIdx("Crouch_Idle_Loop"); C_CWALK = clipIdx("Crouch_Fwd_Loop");
    C_JSTART = clipIdx("Jump_Start"); C_JLOOP = clipIdx("Jump_Loop"); C_JLAND = clipIdx("Jump_Land"); C_ROLL = clipIdx("Roll"); C_PIDLE = clipIdx("Pistol_Idle_Loop"); C_HIT = clipIdx("Hit_Chest");
    C_DEATH = clipIdx("Death01"); C_SIT = clipIdx("Driving_Loop"); C_DANCE = clipIdx("Dance_Loop"); C_SWIM = clipIdx("Swim_Fwd_Loop"); C_SWIMIDLE = clipIdx("Swim_Idle_Loop"); C_DEATH2 = clipIdx("Death02"); C_CLIDLE = clipIdx("Climb_Idle_Loop"); C_CLUP = clipIdx("Climb_Up_Loop"); C_CLDOWN = clipIdx("Climb_Down_Loop"); C_JAB = clipIdx("Punch_Jab"); C_CROSS = clipIdx("Punch_Cross");
    const char* J[8] = { "Jog_Fwd_Loop", "Jog_Fwd_L_Loop", "Jog_Left_Loop", "Jog_Bwd_L_Loop", "Jog_Bwd_Loop", "Jog_Bwd_R_Loop", "Jog_Right_Loop", "Jog_Fwd_R_Loop" };
    const char* K[8] = { "Crouch_Fwd_Loop", "Crouch_Fwd_L_Loop", "Crouch_Left_Loop", "Crouch_Bwd_L_Loop", "Crouch_Bwd_Loop", "Crouch_Bwd_R_Loop", "Crouch_Right_Loop", "Crouch_Fwd_R_Loop" };
    for (int i = 0; i < 8; i++) { JOG8[i] = clipIdx(J[i]); CROUCH8[i] = clipIdx(K[i]); } }
// 3.9.3 the way it moves, a (from its facing: + to its left), between the two nearest of eight clips, in step with the stride
static void addDir(PoseL& acc, float& wsum, const int D[8], float a, float phase, float w) {
    if (w <= 0.001f) return; float u = a / ((float)M_PI / 4); { float uu = fmodf(u, 8.0f); if (uu < 0) uu += 8; if (w > 0.3f) stats.lastDir = D[(int)(uu + 0.5f) % 8]; } u = fmodf(u, 8.0f); if (u < 0) u += 8; int i0 = (int)u % 8, i1 = (i0 + 1) % 8; float k = u - floorf(u);
    addClip(acc, wsum, D[i0], phase * clipLen(D[i0]), w * (1 - k)); addClip(acc, wsum, D[i1], phase * clipLen(D[i1]), w * k); }
// a fighter's pose: its clips, blended. legYaw: the legs turned from the chest toward the way it moves
static void poseFighter(const Fighter& f, const Pose& P, PoseL& o) {
    name(); float w = 0; float sp = f.run;
    const bool back = fabsf(f.moveAng) > 1.7f;   // (3.9.2 backing away. 3.9.3 its own clips: the jog and the crouched walk backwards, no longer played in reverse)
    const float phase = f.stride / (2 * (float)M_PI);   // (a stride's whole cycle: two footfalls, as foot.h counts them)
    const float ma = f.moveAng; const float fwdK = clampf(1 - fabsf(ma) / 0.6f, 0, 1);   // (how nearly forward: the walk and the sprint have one way only)
    int top = C_IDLE;
    if (!f.alive && (f.headOff || lz::burnt(f))) { sample(C_IDLE, 0, o); top = C_IDLE; }   // (5.6.0 headless: from standing, it kneels and falls, kneelFall)
    else if (!f.alive) { int dc = (f.id & 1) ? C_DEATH2 : C_DEATH; sample(dc, f.deadT, o); top = dc; }   // (3.9.3 two ways to fall)
    else if (f.riding) { sample(C_SIT, T, o); top = C_SIT; }
    else if (f.swim && C_SWIM >= 0) { int c = sp > 0.6f || C_SWIMIDLE < 0 ? C_SWIM : C_SWIMIDLE; sample(c, c == C_SWIM ? f.strokePh * clipLen(C_SWIM) : T + f.id * 0.7f, o); top = c; }   /* (5.4.0 the strokes in step with how far it swims) */   // (3.9.10 in deep water)
    else if (f.ladder >= 0 || f.qLadder) {   // 3.9.4 (5.1.7 and a Quake 2 level's) on a ladder: up, down or holding on, the hands and feet in step with how far it has climbed (a loop a 1.2 m)
        top = f.climbV > 0.05f ? C_CLUP : f.climbV < -0.05f ? C_CLDOWN : C_CLIDLE; float ph = f.climbPh / 1.2f; sample(top, top == C_CLIDLE ? T : (top == C_CLDOWN ? -ph : ph) * clipLen(top), o); }
    else if (f.rollT > 0) { sample(C_ROLL, (1 - f.rollT / ROLL_LEN) * clipLen(C_ROLL), o); top = C_ROLL; }
    else if (f.air) {
        addClip(o, w, C_JLOOP, f.airT, 1); if (f.airT < 0.25f) { PoseL s; sample(C_JSTART, clipLen(C_JSTART) * 0.55f + f.airT, s); blend(o, s, 1 - f.airT / 0.25f); } top = C_JLOOP;
    } else if (f.crouchK > 0.5f || f.slideT > 0) {
        float k = clampf(sp / FOOT_CROUCH, 0, 1); addClip(o, w, C_CIDLE, T, 1 - k); addDir(o, w, CROUCH8, ma, phase, k); top = k > 0.5f ? C_CWALK : C_CIDLE;
    } else {   // on its feet: standing, walking, jogging, sprinting, by speed
        const float S[4] = { 0.0f, 1.6f, 4.2f, FOOT_SPRINT }; const int Cs[4] = { f.gun != G_FISTS ? C_PIDLE : C_IDLE, C_WALK, C_JOG, C_SPRINT };
        float best = 0;
        for (int i = 0; i < 4; i++) { float wi; if (i == 0) wi = clampf(1 - sp / S[1], 0, 1); else if (i == 3) wi = clampf((sp - S[2]) / (S[3] - S[2]), 0, 1);
            else { float lo = S[i - 1], hi = S[i + 1]; wi = sp < S[i] ? clampf((sp - lo) / (S[i] - lo), 0, 1) : clampf((hi - sp) / (hi - S[i]), 0, 1); }
            if (wi > best) { best = wi; top = Cs[i]; }
            if (i == 0) addClip(o, w, Cs[0], T, wi);
            else if (i == 2) addDir(o, w, JOG8, ma, phase, wi);   // (the jog, any way round)
            else { addClip(o, w, Cs[i], phase * clipLen(Cs[i]), wi * fwdK); addDir(o, w, JOG8, ma, phase, wi * (1 - fwdK)); } }   // (walking or sprinting not forward: the jog's way instead)
        if (w <= 0) sample(Cs[0], T, o);
        if (f.landK > 0.05f) { PoseL l; sample(C_JLAND, (1 - f.landK) * clipLen(C_JLAND), l); blend(o, l, f.landK * 0.8f); }
        if (f.hurtT > 0) { PoseL h; sample(C_HIT, (0.25f - f.hurtT) * 2.0f, h); blend(o, h, clampf(f.hurtT * 4, 0, 0.7f)); }
        if (f.cheer > 0) { PoseL d; sample(C_DANCE, T, d); blend(o, d, clampf(f.cheer, 0, 1)); }
    }
    // 5.2.1 (the user: "the player model has no punch mechanic") a punch thrown: the upper body a jab or a cross by turns,
    // played fast (the blow lands as it is thrown), the legs going on as they were
    if (f.alive && !f.riding && f.rollT <= 0 && f.ladder < 0 && !f.qLadder && !f.swim && f.punchN > 0 && C_JAB >= 0 && C_CROSS >= 0 && gunInHand(f) == G_FISTS) {
        const int c = (f.punchN & 1) ? C_JAB : C_CROSS; const float spd = 2.2f, L = clipLen(c) / spd, t = f.sinceShot;
        if (t < L) { PoseL p; sample(c, t * spd, p); blendUpper(o, p, std::min(1.0f, t / 0.05f) * std::min(1.0f, (L - t) / 0.12f)); stats.punches += t < 0.02f ? 1 : 0; }
    }
    stats.lastClip = top; if (back && f.alive && !f.air && sp > 0.5f) stats.backs++;
    // the legs the way it runs, the chest back to where it looks (about the up of the body: the root's own z in the mannequin's frame is up)
    if (f.alive && !f.riding && f.rollT <= 0 && f.air && fabsf(P.legYaw) > 0.01f) {   // (3.9.3 in the air only: on the ground the eight-way clips carry the legs the way it goes)
        Q yl = qaxis(V3(0, 1, 0), P.legYaw); o.r[0] = qmul(yl, o.r[0]);
        M4 G[NJ]; globals(o, G); Q gs = mq(G[2]); Q back = qaxis(V3(0, 1, 0), -P.legYaw); Q want = qmul(back, gs); Q par = mq(G[1]);
        Q inv{ -par.x, -par.y, -par.z, par.w }; o.r[2] = qmul(inv, want);
    }
}
// two bones from s reach for t: the elbow stays on the side it was (pole); turns G[a], G[b], G[c] (and the hand with them)
static void reach(M4 G[NJ], int a, int b, int c, V3 t, V3 hint = V3()) {   // (hint: 3.9.4 the way the elbow should point; none: where the clip has it)
    V3 s(G[a].m[12], G[a].m[13], G[a].m[14]), e(G[b].m[12], G[b].m[13], G[b].m[14]), h(G[c].m[12], G[c].m[13], G[c].m[14]);
    float l1 = len(e - s), l2 = len(h - e), d = clampf(len(t - s), 0.05f, (l1 + l2) * 0.999f); V3 dir = norm(t - s);
    V3 pole = (len(hint) > 0.01f ? hint : e - s); pole = pole - dir * dot(pole, dir); if (len(pole) < 1e-3f) pole = V3(0, -1, 0); pole = norm(pole);
    float ca = clampf((l1 * l1 + d * d - l2 * l2) / (2 * l1 * d), -1, 1), sa = sqrtf(1 - ca * ca); V3 e2 = s + dir * (ca * l1) + pole * (sa * l1);
    auto turnAbout = [&](int j, V3 pivot, V3 from, V3 to) { V3 ax = cross(from, to); float sn = len(ax), cs = dot(from, to); if (sn < 1e-6f) return; Q q = qaxis(ax, atan2f(sn, cs));
        M4 R = qm(q, V3()); M4 Mv = mul(translate(pivot), mul(R, translate(pivot * -1))); G[j] = mul(Mv, G[j]); };
    V3 f1 = norm(e - s), t1 = norm(e2 - s); turnAbout(a, s, f1, t1); turnAbout(b, s, f1, t1); turnAbout(c, s, f1, t1);
    V3 hn(G[c].m[12], G[c].m[13], G[c].m[14]); V3 f2 = norm(hn - e2), t2 = norm(t - e2); turnAbout(b, e2, f2, t2); turnAbout(c, e2, f2, t2);
}
// the mesh: bound once, then a copy bent a fighter a frame
struct SVt { V3 p, n; uint8_t b0, b1; float w1, mat; };
static std::vector<SVt> bindV; static std::vector<uint32_t> idx; static M4 invB[NJ]; static bool built = false;
static void build() {
    if (built) return; built = true; bindV.resize(NV); idx.assign(IDX, IDX + NI);
    for (int j = 0; j < NJ; j++) memcpy(invB[j].m, INV_BIND[j], sizeof invB[j].m);
    for (int v = 0; v < NV; v++) { SVt& s = bindV[v]; s.p = V3(VPOS[v][0], VPOS[v][1], VPOS[v][2]); s.n = norm(V3(VNRM[v][0], VNRM[v][1], VNRM[v][2]));
        int b0 = VJNT[v][0], b1 = VJNT[v][1]; float w0 = VWGT[v][0], w1 = VWGT[v][1]; s.b0 = (uint8_t)b0; s.b1 = (uint8_t)(w1 > 0 ? b1 : b0); s.w1 = w0 + w1 > 0 ? w1 / (w0 + w1) : 0; s.mat = VMAT[v] ? 5.0f : 1.0f; }
}
// 3.9.2 the two halves for the graphics card: the legs and hips, and the chest, head and arms (each clavicle bent with
// the chest, the neck with the head). A vertex's bones not in its half go to the half's nearest (the waist: the pelvis
// below, the spine's first bone above); each triangle to the half most of its corners are in, its corners copied there
static const int HALF[2][10] = { { 0, 1, 15, 16, 17, 18, 19, 20, 21, 22 }, { 2, 3, 4, 6, 8, 9, 10, 12, 13, 14 } };
static Mesh gm[2]; static bool gpuBuilt = false; static int halfTris[2] = { 0, 0 };
// 5.6.0 (the user: "i want the chest to be transparent and beating heart"): the torso's skin (the spine's three bones, the
// paint) is glass; inside it a heart, the vessels from it, a steel spine and two cogs, each fixed to its bone
static Mesh gGlass; static int glassTris = 0; static bool glassOff = false;   // (--noglass: the solid body)
static int domBone(const SVt& v) { return v.w1 < 0.5f ? v.b0 : v.b1; }
static float gWaist = 0, gCollar = 9, gHalfW = 0;   // (the glass's bounds in the bind pose, from the bones: the spine's first joint, the neck's, the shoulders less a little)
static bool glassV(const SVt& v) {   // (5.6.0 by its place: the torso from the waist to the collar, inside the shoulders; the collarbones' skin over the chest too)
    if (glassOff) return false;   // (its dark joint rings too: left solid, one hung across the chest)
    if (gHalfW <= 0) { M4 a = inverse(invB[2]), n = inverse(invB[5]), u = inverse(invB[8]), w = inverse(invB[12]); gWaist = a.m[13] - 0.02f; gCollar = n.m[13] - 0.015f; gHalfW = std::min(fabsf(u.m[12]), fabsf(w.m[12])) - 0.02f; }
    int d = domBone(v); bool body = d == 2 || d == 3 || d == 4 || d == 7 || d == 11; bool half1 = v.b0 == 2 || v.b0 == 3 || v.b0 == 4 || v.b0 == 7 || v.b0 == 11;
    return body && half1 && v.p.y > gWaist && v.p.y < gCollar && fabsf(v.p.x) < gHalfW; }
static int inHalf(int h, int j) { if (h == 1) { if (j == 5) j = 6; if (j == 7 || j == 11) j = 4; } for (int i = 0; i < 10; i++) if (HALF[h][i] == j) return i; return -1; }
static int nearIn(int h, int j) { int i = inHalf(h, j); if (i >= 0) return i; return h == 0 ? 1 : 0; }   // (the pelvis; the spine's first)
static void buildGpu() {
    if (gpuBuilt) return; gpuBuilt = true; build();
    std::vector<skin::SV> hv[2]; std::vector<uint32_t> hi[2]; std::vector<skin::SV> gv; std::vector<uint32_t> gi;   // (5.6.0 gv, gi: the chest's glass, of the second half's bones)
    for (size_t t = 0; t + 2 < idx.size(); t += 3) {
        int votes = 0; for (int c = 0; c < 3; c++) votes += inHalf(0, bindV[idx[t + c]].b0) >= 0 ? 1 : 0; int h = votes >= 2 ? 0 : 1;
        if (h == 1 && glassV(bindV[idx[t]]) && glassV(bindV[idx[t + 1]]) && glassV(bindV[idx[t + 2]])) {   // 5.6.0 the torso: glass, drawn after everything else, see-through
            for (int c = 0; c < 3; c++) { const SVt& v = bindV[idx[t + c]]; skin::SV o; o.p = v.p; o.n = v.n; o.b0 = nearIn(1, v.b0); o.b1 = nearIn(1, v.b1); o.w1 = o.b1 == o.b0 ? 0 : v.w1; o.r = o.g = o.b = 1; o.u = o.v = 0; o.mat = 2; gi.push_back((uint32_t)gv.size()); gv.push_back(o); }
            continue; }
        for (int c = 0; c < 3; c++) { const SVt& v = bindV[idx[t + c]]; skin::SV o; o.p = v.p; o.n = v.n; o.b0 = nearIn(h, v.b0); o.b1 = nearIn(h, v.b1); o.w1 = o.b1 == o.b0 ? 0 : v.w1;
            float g = v.mat > 3 ? 0.16f : 1.0f; o.r = o.g = o.b = g; o.u = o.v = 0; o.mat = v.mat; hi[h].push_back((uint32_t)hv[h].size()); hv[h].push_back(o); }
    }
    for (int h = 0; h < 2; h++) { skin::upload(gm[h], hv[h], hi[h]); halfTris[h] = (int)hi[h].size() / 3; }
    if (!gi.empty()) { skin::upload(gGlass, gv, gi); glassTris = (int)gi.size() / 3; }
}
// 5.1.9 (the user: "fix feet sinking through the floor on gauntlet on stairs and lifts") each foot on what is under it.
// The clips' feet are for flat ground: the hips were sunk to the lower step but the higher foot stayed in the clip's
// place, in the step. Now a foot that is below the floor under its heel or its ball is reached up onto it (the leg
// bent at the knee, the ball carried with the foot)
static float ballH() { static float h = -1; if (h < 0) { build(); M4 b = inverse(invB[18]); h = clampf(b.m[13], 0.0f, 0.08f); } return h; }   // (5.1.10 the ball of the foot's own height in the bind pose: it was taken as 3.5 cm, and on a flat road the clips' balls, nearer the ground than that, had a knee bent for them a stride in five)
static float ankleH() { static float h = -1; if (h < 0) { build(); M4 b = inverse(invB[17]); h = clampf(b.m[13], 0.04f, 0.15f); } return h; }
static int feetLifted = 0, feetDrops = 0; static float feetLiftMax = 0;   // (tests; feetDrops: 5.1.10 frames the body was dropped to a lower foot's floor)
static bool plants(const Fighter& f) { return f.on && f.alive && !f.air && !f.riding && !f.swim && f.ladder < 0 && !f.qLadder && f.rollT <= 0 && f.mantleT < 0 && !f.mini; }
static void plantFeet(const Fighter& f, M4 G[NJ]) {
    const float ah = ankleH();
    // first the body down to the lower foot's floor (a foot over the step below: the hips sink till it is on it), from
    // this body's own feet (the old body's legs had been measured, and they are not where the clips put these: the hips
    // went down to 0.4 m too far and both feet were in the stair)
    // 5.1.10 (the user: "youve made the running weird") by the floors under the feet against the floor under the body, not
    // by where the feet are: running, one foot is always up in its stride, and 5.1.9 took that for a step down and dropped
    // the body every stride
    float low = 0; for (int sd = 0; sd < 2; sd++) { const int ft = sd ? 21 : 17, bl = ft + 1; const V3 a(G[ft].m[12], G[ft].m[13], G[ft].m[14]), b(G[bl].m[12], G[bl].m[13], G[bl].m[14]);
        low = std::min(low, std::max(footGround(a, f.pos.y + 0.6f), footGround(b, f.pos.y + 0.6f)) - f.pos.y); }
    const float drop = clampf(low, -0.4f, 0.0f); if (drop < -0.03f) feetDrops++; if (drop < 0) { for (int j = 0; j < NJ; j++) G[j].m[13] += drop; }
    for (int sd = 0; sd < 2; sd++) { const int th = sd ? 19 : 15, ft = th + 2, bl = th + 3;
        const V3 a(G[ft].m[12], G[ft].m[13], G[ft].m[14]), b(G[bl].m[12], G[bl].m[13], G[bl].m[14]);
        const float need = std::max(footGround(a, f.pos.y + 0.6f) + ah - a.y, footGround(b, f.pos.y + 0.6f) + ballH() - b.y);
        if (need <= 0.03f) continue; const float up = std::min(need, 0.6f);   // (5.1.10 a clip's foot a little low on flat ground is as it always was: no knee bent for it)
        const M4 was = G[ft]; reach(G, th, th + 1, ft, a + V3(0, up, 0)); G[bl] = mul(mul(G[ft], skin::invRigid(was)), G[bl]);
        { const V3 b2(G[bl].m[12], G[bl].m[13], G[bl].m[14]), a2(G[ft].m[12], G[ft].m[13], G[ft].m[14]); const float more = std::min(footGround(b2, f.pos.y + 0.6f) + ballH() - b2.y, 0.3f);   // (the ball still in the step: the turn of the leg tipped it down; once more)
          if (more > 0.005f) { const M4 w2 = G[ft]; reach(G, th, th + 1, ft, a2 + V3(0, more, 0)); G[bl] = mul(mul(G[ft], skin::invRigid(w2)), G[bl]); } }
        feetLifted++; feetLiftMax = std::max(feetLiftMax, up); }
}
// (tests: the deepest a foot of f's drawn body is under the floor, before and after the plant; no graphics needed)
static void feetDepth(const Fighter& f, const Pose& P, float& before, float& after) {
    before = after = 0; if (!plants(f)) return; build(); PoseL L; poseFighter(f, P, L); M4 G[NJ]; globals(L, G);
    M4 base = mul(translate(f.pos + V3(0, P.sink - P.plantLow, 0)), mul(rotY(f.yaw), rotZ(P.bank))); for (int j = 0; j < NJ; j++) G[j] = mul(base, G[j]);
    const float ah = ankleH();
    auto deep = [&]() { float d = 0; for (int sd = 0; sd < 2; sd++) { const int ft = sd ? 21 : 17, bl = ft + 1; V3 a(G[ft].m[12], G[ft].m[13], G[ft].m[14]), b(G[bl].m[12], G[bl].m[13], G[bl].m[14]);
        d = std::max(d, std::max(footGround(a, f.pos.y + 0.6f) + ah - a.y, footGround(b, f.pos.y + 0.6f) + ballH() - b.y)); } return d; };
    before = deep(); plantFeet(f, G); after = deep();
}
// ---- 5.6.0 the chest's insides, the head on its own, kneeling and falling ----
// Measured from the mannequin's own skin (its bind pose: metres, facing +z, y up): each spine bone's part of the torso,
// how high, how far forward and back. The spine runs up its back third, the heart sits high and left of the middle,
// two thirds of the way forward; the vessels come off it (the aorta's arch back to the spine and down it, up to the
// neck, out to the shoulders). Each piece is built in the bind pose and drawn by its bone's skinning matrix
static Mesh innerSkin, headMesh;   // (5.6.1 innerSkin: the spine, the aorta and the vessels as one skinned mesh, bent with the torso)
static bool innerBuilt = false; static V3 heartAt(0, 1.3f, 0.05f), cogAt[2]; static V3 headC;
struct Part { float y0 = 9, y1 = -9, zf = -9, zb = 9, cx = 0; int n = 0; };
static void buildInner() {
    if (innerBuilt || g_noGL) return; innerBuilt = true; build(); gore::build();
    Part P[3]; for (const SVt& v : bindV) { int d = domBone(v); if (d < 2 || d > 4 || v.mat > 3) continue; Part& q = P[d - 2]; q.y0 = std::min(q.y0, v.p.y); q.y1 = std::max(q.y1, v.p.y); q.zf = std::max(q.zf, v.p.z); q.zb = std::min(q.zb, v.p.z); q.cx += v.p.x; q.n++; }
    for (Part& q : P) if (q.n) q.cx /= q.n;
    const Part& C = P[2]; auto spz = [](const Part& q) { return q.zb + 0.24f * (q.zf - q.zb); };
    heartAt = V3(C.cx + 0.035f, C.y0 + 0.50f * (C.y1 - C.y0), C.zb + 0.60f * (C.zf - C.zb));
    const V3 RED(0.62f, 0.035f, 0.05f), GREY(0.36f, 0.37f, 0.40f);
    // 5.6.1 (the user: "the spine when running looks like 2 pieces. can you make it flex gracefully as one column"): one
    // column from the waist to the collar along a smooth curve through the three spine bones' parts of the back, its
    // vertebrae close together on a core through them all, the aorta in front of it; every vertex weighted between the
    // spine bones by its height (as the skin round it is), so the column bends where the back bends instead of breaking
    {
        const float J2 = inverse(invB[2]).m[13], J3 = inverse(invB[3]).m[13], J4 = inverse(invB[4]).m[13];
        const float y0 = (P[0].n ? P[0].y0 : J2) + 0.01f, y1 = (P[2].n ? P[2].y1 : J4 + 0.3f) - 0.02f;
        auto mid = [&](const Part& q) { return V3(q.cx, (q.y0 + q.y1) * 0.5f, spz(q)); };
        std::vector<V3> key; key.push_back(V3(P[0].n ? P[0].cx : C.cx, y0, P[0].n ? spz(P[0]) : spz(C))); for (int j = 0; j < 3; j++) if (P[j].n) key.push_back(mid(P[j])); key.push_back(V3(C.cx, y1, spz(C)));
        auto at = [&](float y) {   // the curve at height y: smooth between the keys (Catmull-Rom on height)
            size_t k = 0; while (k + 2 < key.size() && y > key[k + 1].y) k++; const V3 &a = key[k > 0 ? k - 1 : 0], &b = key[k], &c = key[k + 1], &d = key[std::min(k + 2, key.size() - 1)];
            float t = clampf((y - b.y) / std::max(1e-4f, c.y - b.y), 0, 1), t2 = t * t, t3 = t2 * t;
            V3 v = (b * 2.0f + (c - a) * t + (a * 2.0f - b * 5.0f + c * 4.0f - d) * t2 + (b * 3.0f - a - c * 3.0f + d) * t3) * 0.5f; v.y = y; return v; };
        MB m; std::vector<V3> core, aorta;
        for (float y = y0; y <= y1 + 1e-4f; y += 0.02f) { V3 c = at(y); core.push_back(c); aorta.push_back(c + V3(0.012f, 0, 0.035f)); }
        gore::tubeAlong(m, core, 0.010f, 0.009f, GREY * 0.8f, 5);   // the core
        for (float y = y0 + 0.012f; y < y1; y += 0.034f) { V3 c = at(y); m.abox(c, V3(0.021f, 0.011f, 0.017f), GREY, 5); m.abox(c - V3(0, 0, 0.021f), V3(0.007f, 0.010f, 0.011f), GREY * 0.7f, 5); }   // the vertebrae, a gap of a centimetre between each
        gore::tubeAlong(m, aorta, 0.009f, 0.010f, RED, 4);
        const V3 h = heartAt, sp = at(h.y + 0.04f), top = h + V3(-0.01f, 0.055f, -0.005f), arch = at(h.y + 0.09f) + V3(0.012f, 0, 0.06f);
        gore::tubeAlong(m, { top, top + V3(0, 0.04f, -0.01f), arch, sp + V3(0.012f, 0, 0.035f) }, 0.013f, 0.010f, RED, 4);   // the arch off the heart, back to the aorta
        for (int sd = -1; sd <= 1; sd += 2) {
            gore::tubeAlong(m, { arch + V3(sd * 0.01f, 0.01f, 0), V3(C.cx + sd * 0.025f, C.y1 + 0.01f, arch.z - 0.01f) }, 0.006f, 0.005f, RED, 4);   // up to the neck
            gore::tubeAlong(m, { arch, V3(C.cx + sd * 0.06f, h.y + 0.10f, arch.z - 0.01f), V3(C.cx + sd * 0.13f, C.y1 - 0.03f, arch.z - 0.03f) }, 0.006f, 0.005f, RED, 4);   // out to the shoulders
            gore::tubeAlong(m, { h + V3(sd * 0.03f, 0, 0), h + V3(sd * 0.08f, -0.03f, -0.01f), h + V3(sd * 0.11f, -0.09f, -0.02f) }, 0.004f, 0.003f, RED, 4); }   // and down the sides
        { V3 c = at(h.y - 0.035f); cogAt[0] = V3(c.x - 0.045f, h.y - 0.035f, c.z + 0.045f); cogAt[1] = cogAt[0] + V3(-0.052f, 0.02f, 0); }
        std::vector<skin::SV> sv(m.v.size());
        for (size_t k = 0; k < m.v.size(); k++) { const Vtx& v = m.v[k]; skin::SV& o = sv[k]; o.p = V3(v.px, v.py, v.pz); o.n = V3(v.nx, v.ny, v.nz); o.r = v.r; o.g = v.g; o.b = v.b; o.u = o.v = 0; o.mat = v.mat;
            int b0 = 4, b1 = 4; float w = 0, y = o.p.y;
            if (y < J3) { b0 = 2; b1 = 3; w = clampf((y - J2) / std::max(1e-3f, J3 - J2), 0, 1); } else if (y < J4) { b0 = 3; b1 = 4; w = clampf((y - J3) / std::max(1e-3f, J4 - J3), 0, 1); }
            w = w * w * (3 - 2 * w); o.b0 = nearIn(1, b0); o.b1 = nearIn(1, b1); o.w1 = o.b0 == o.b1 ? 0 : w; }
        skin::upload(innerSkin, sv, m.idx);
    }
    {   // the head alone, centred: its skin's triangles in the head bone's own frame (for a head blown off, a gib)
        MB m; std::vector<int> map(bindV.size(), -1); V3 c; int n = 0;
        for (size_t t = 0; t + 2 < idx.size(); t += 3) { bool all = true; for (int k = 0; k < 3; k++) all = all && domBone(bindV[idx[t + k]]) == 6; if (!all) continue;
            for (int k = 0; k < 3; k++) { int v = (int)idx[t + k]; if (map[v] < 0) { const SVt& sv = bindV[v]; V3 lp = xfP(invB[6], sv.p), ln = skin::xfD(invB[6], sv.n); float g = sv.mat > 3 ? 0.16f : 1.0f; map[v] = (int)m.add(lp, norm(ln), V3(g, g, g), 0, 0, sv.mat); c = c + lp; n++; } m.idx.push_back((unsigned)map[v]); } }
        headC = n ? c * (1.0f / n) : V3(); for (Vtx& v : m.v) { v.px -= headC.x; v.py -= headC.y; v.pz -= headC.z; } headMesh.upload(m);
    }
}
// ---- 5.6.1 the armour, worn: each piece is the body's own skin where it goes, pushed out a centimetre or two and bent by
// the same bones as the skin under it, so it hugs the body and moves with it. The helmet the top of the head; the pants
// the hips and legs; the boots the feet and ankles; the flak jacket the back, the sides, the shoulders and two straps down
// the front (the glass chest and the heart still show between them). And each as a pick-up, the same shell on its own
enum { GR_HELMET, GR_PANTS, GR_BOOTS, GR_FLAK, NGEAR };
static Mesh gearSkin[NGEAR][2], pickup[NGEAR]; static bool gearBuilt = false;
static const V3 KEV(0.17f, 0.19f, 0.13f), HELM(0.21f, 0.23f, 0.15f), BOOT(0.06f, 0.055f, 0.05f);   // (military kevlar: olive drab, the helmet a shade lighter, black boots)
static void boneBox(int j, V3& lo, V3& hi) { lo = V3(9, 9, 9); hi = V3(-9, -9, -9); for (const SVt& v : bindV) if (domBone(v) == j) { lo = V3(std::min(lo.x, v.p.x), std::min(lo.y, v.p.y), std::min(lo.z, v.p.z)); hi = V3(std::max(hi.x, v.p.x), std::max(hi.y, v.p.y), std::max(hi.z, v.p.z)); } }
static void buildGear() {
    if (gearBuilt || g_noGL) return; gearBuilt = true; build();
    V3 hl, hh; boneBox(6, hl, hh); const float headMid = (hl.y + hh.y) * 0.5f, headH = hh.y - hl.y;
    V3 al, ah; boneBox(17, al, ah); const float ankle = ah.y + 0.07f;
    V3 ul, uh; boneBox(8, ul, uh); V3 ur, urh; boneBox(12, ur, urh); const float armZ[2] = { (ul.z + uh.z) * 0.5f, (ur.z + urh.z) * 0.5f };
    if (gHalfW <= 0) glassV(bindV[0]);   // (the torso's bounds: gWaist, gCollar)
    auto inGear = [&](int g, const SVt& v) -> bool {
        const int d = domBone(v); const V3& q = v.p;
        switch (g) {
        case GR_HELMET: return d == 6 && q.y > headMid - 0.12f * headH;
        case GR_PANTS: return d == 1 || d == 15 || d == 19 || ((d == 16 || d == 20) && q.y > ankle);
        case GR_BOOTS: return d == 17 || d == 18 || d == 21 || d == 22 || ((d == 16 || d == 20) && q.y <= ankle + 0.01f);
        default: {   // the flak jacket (5.6.2 the user: "Needs to cover chest and backs of arms properly"): the whole torso, front
            // and back, the collarbones, the shoulders, and the back of each upper arm down to the elbow
            const bool torso = (d == 2 || d == 3 || d == 4 || d == 7 || d == 11) && q.y > gWaist - 0.005f;   // (all the glass and a little more: under the jacket the glass is not drawn)
            const bool armBack = (d == 8 && q.z < armZ[0] + 0.012f) || (d == 12 && q.z < armZ[1] + 0.012f);
            const bool cap = (d == 8 && q.y > uh.y - 0.07f) || (d == 12 && q.y > urh.y - 0.07f);
            return torso || armBack || cap; }
        } };
    const float OFF[NGEAR] = { 0.016f, 0.010f, 0.011f, 0.014f }; const V3 COL[NGEAR] = { HELM, KEV, BOOT, KEV };
    for (int g = 0; g < NGEAR; g++) {
        std::vector<skin::SV> hv[2]; std::vector<uint32_t> hi[2]; MB pk; V3 c; int n = 0;
        for (size_t t = 0; t + 2 < idx.size(); t += 3) {
            if (!inGear(g, bindV[idx[t]]) || !inGear(g, bindV[idx[t + 1]]) || !inGear(g, bindV[idx[t + 2]])) continue;
            int votes = 0; for (int k = 0; k < 3; k++) votes += inHalf(0, bindV[idx[t + k]].b0) >= 0 ? 1 : 0; const int h = votes >= 2 ? 0 : 1;
            for (int k = 0; k < 3; k++) { const SVt& v = bindV[idx[t + k]]; skin::SV o; o.p = v.p + v.n * OFF[g]; o.n = v.n; o.b0 = nearIn(h, v.b0); o.b1 = nearIn(h, v.b1); o.w1 = o.b1 == o.b0 ? 0 : v.w1;
                o.r = COL[g].x; o.g = COL[g].y; o.b = COL[g].z; o.u = 10 + v.p.x + v.p.z; o.v = v.p.y; o.mat = 5; hi[h].push_back((uint32_t)hv[h].size()); hv[h].push_back(o);   // (5.6.1 the user: "i think a kevlar look": u over 9 is woven, FS_CAR; u, v the place on the body at rest, so the weave stays put on it)
                pk.idx.push_back((unsigned)pk.add(o.p, o.n, COL[g], o.u, o.v, 5)); c = c + o.p; n++; }
        }
        for (int h = 0; h < 2; h++) if (!hi[h].empty()) skin::upload(gearSkin[g][h], hv[h], hi[h]);
        if (n) { c = c * (1.0f / n); for (Vtx& v : pk.v) { v.px -= c.x; v.py -= c.y; v.pz -= c.z; } }
        pickup[g].upload(pk);
    }
}
static int gearDrawn = 0;   // (tests: pieces of armour drawn on bodies)
// 5.6.4 (the user: "can we make the armour transparent silver"): worn, it is see-through silver, drawn with the glass after
// everything solid (drawGlass), and solid in the shadow. drawGear draws the pieces, gearOn says which a body wears
static int gearOn(const Fighter& f) { return (f.helmet > 0 && !f.headOff ? 1 : 0) | (f.pants > 0 ? 2 : 0) | (f.boots ? 4 : 0) | (f.armour > 0 ? 8 : 0); }
static void drawGear(Prog& p, int on, const M4 S10[2][10]) {
    buildGear();
    for (int g = 0; g < NGEAR; g++) if (on & (1 << g)) for (int h = 0; h < 2; h++) if (gearSkin[g][h].n) { skin::gpuDraw(p, gearSkin[g][h], S10[h], skin::GPU_NB); gearDrawn++; }
}
// 5.8.0 the IR goggles worn (kit.h): two round lenses on a frame across the eyes and a strap round the head, made in the
// skin's own pose from the head's bounds and drawn with the head bone; the lenses glow red while they're on
static Mesh gogFrame, gogLensOn, gogLensOff; static bool gogBuilt = false; static V3 gogAt;   // (6.2.2 between the lenses, on the bound body: where the beam starts. It went by the heart's head piece, not made yet: 0, so from the feet)
static void buildGoggles() {
    if (gogBuilt) return; gogBuilt = true; V3 hl, hh; boneBox(6, hl, hh);
    const float w = hh.x - hl.x, cx = (hl.x + hh.x) * 0.5f, cz = (hl.z + hh.z) * 0.5f, ey = hl.y + 0.6f * (hh.y - hl.y), fz = hh.z - 0.012f, r = 0.15f * w;
    const V3 fr(0.04f, 0.04f, 0.045f), red(1.0f, 0.04f, 0.02f), dim(0.18f, 0.03f, 0.03f);
    MB f, on, off;
    auto disc = [&](MB& m, V3 c, float rad, V3 col, int mat) { const int N = 14; for (int k = 0; k < N; k++) { float a = 6.2832f * k / N, b = 6.2832f * (k + 1) / N;
        m.quad(c, c + V3(cosf(a) * rad, sinf(a) * rad, 0), c + V3(cosf(b) * rad, sinf(b) * rad, 0), c, col, mat); } };
    for (int sd = -1; sd <= 1; sd += 2) { const float lx = cx + sd * 0.25f * w; const int N = 14;
        for (int k = 0; k < N; k++) { float a = 6.2832f * k / N, b = 6.2832f * (k + 1) / N;   // (each lens's rim: a short tube out from the face)
            V3 p0(lx + cosf(a) * (r + 0.004f), ey + sinf(a) * (r + 0.004f), 0), p1(lx + cosf(b) * (r + 0.004f), ey + sinf(b) * (r + 0.004f), 0);
            f.quad(V3(p0.x, p0.y, fz - 0.01f), V3(p1.x, p1.y, fz - 0.01f), V3(p1.x, p1.y, fz + 0.016f), V3(p0.x, p0.y, fz + 0.016f), fr, 5); }
        disc(f, V3(lx, ey, fz + 0.016f), r + 0.004f, fr, 5); disc(on, V3(lx, ey, fz + 0.0175f), r, red, 4); disc(off, V3(lx, ey, fz + 0.0175f), r, dim, 5); }
    gogAt = V3(cx, ey, fz + 0.02f); f.abox(V3(cx, ey + 0.002f, fz + 0.004f), V3(0.012f, 0.007f, 0.01f), fr, 5);   // (the bridge)
    {   const float rx = 0.5f * w + 0.007f, rz = 0.5f * (hh.z - hl.z) + 0.004f; const int N = 20;   // (the strap round the head)
        for (int k = 0; k < N; k++) { float a = 6.2832f * k / N, b = 6.2832f * (k + 1) / N; V3 p0(cx + cosf(a) * rx, 0, cz + sinf(a) * rz), p1(cx + cosf(b) * rx, 0, cz + sinf(b) * rz);
            f.quad(V3(p1.x, ey - 0.011f, p1.z), V3(p0.x, ey - 0.011f, p0.z), V3(p0.x, ey + 0.011f, p0.z), V3(p1.x, ey + 0.011f, p1.z), fr, 5); } }
    gogFrame.upload(f); gogLensOn.upload(on); gogLensOff.upload(off);
}
static void drawPickup(Prog& p, int g, const M4& M) { buildGear(); p.m4("uModel", M); pickup[g].draw(); }   // (showdown.h: an armour pick-up; a helmet shot off)
static void drawHead(Prog& p, const M4& M) { buildInner(); p.m4("uModel", M); headMesh.draw(); }   // (foot.h: a blown-off head where it flies and lands)
// the heart's beat: a lub and a dub, at its pace (56 a minute calm, 170 in the thick of it), slowing to a stop as the body falls
static float heartPh[64 + NSLOT], heartT[64 + NSLOT];
static float beat(float ph) { float f = ph - floorf(ph); return std::max(expf(-powf((f - 0.03f) / 0.035f, 2)), 0.6f * expf(-powf((f - 0.21f) / 0.04f, 2))); }
// a headless body: it drops to its knees (the shins on the ground behind, the thighs upright, slumped a little and
// swaying), then pitches forward over them onto its front
static void kneelFall(const Fighter& f, M4 G[NJ], float t, float arch = 0) {   // (6.2 arch: laser.h, the chest alight: on its knees it bends back instead, its arms thrown out, and rises)
    const V3 up(0, 1, 0), fwd(sinf(f.yaw), 0, cosf(f.yaw)), ax = norm(cross(up, fwd));
    auto P = [&](int j) { return V3(G[j].m[12], G[j].m[13], G[j].m[14]); };
    auto turn = [&](int j, V3 pv, float a) { M4 R = qm(qaxis(ax, a), V3()); G[j] = mul(mul(translate(pv), mul(R, translate(pv * -1))), G[j]); };
    const float l1 = len(P(16) - P(15)), l2 = len(P(17) - P(16)), ah = ankleH(); const float k0 = clampf(t / 0.4f, 0, 1), k = k0 * k0 * (3 - 2 * k0);
    const float hipY = (P(15).y + P(19).y) * 0.5f, dy = (f.pos.y + l1 * 0.97f + 0.06f - hipY) * k; for (int j = 0; j < NJ; j++) G[j].m[13] += dy;
    for (int sd = 0; sd < 2; sd++) { const int th = sd ? 19 : 15, ft = th + 2, bl = th + 3; const V3 hip = P(th), foot = P(ft), tgt = V3(hip.x, f.pos.y + ah, hip.z) - fwd * (l2 * 0.92f);
        const M4 was = G[ft]; reach(G, th, th + 1, ft, foot + (tgt - foot) * k, fwd); G[bl] = mul(mul(G[ft], skin::invRigid(was)), G[bl]); }
    const float sl = arch > 0 ? -k * (0.18f + 0.38f * arch + 0.02f * sinf(t * 21)) : k * (0.25f + 0.06f * sinf(t * 4.5f)); const V3 pel = P(1); for (int j = 2; j < 15; j++) turn(j, pel, sl);
    if (arch > 0) { const V3 nk = P(5); for (int j = 5; j <= 6; j++) turn(j, nk, -0.55f * k * arch); for (int s0 : { 7, 11 }) { const V3 sh = P(s0 + 1); for (int j = s0 + 1; j < s0 + 4; j++) turn(j, sh, 0.9f * k * (0.4f + 0.6f * arch)); }
        const float up2 = 0.42f * arch * arch; for (int j = 0; j < NJ; j++) G[j].m[13] += up2; stats.burns++; return; }
    const float u = clampf((t - 1.35f) / 0.55f, 0, 1), a = 1.48f * u * u;
    if (a > 0) { const V3 kn = (P(16) + P(20)) * 0.5f; for (int j = 0; j < NJ; j++) if (j < 16 || j == 19) turn(j, kn, a); for (int j = 0; j < NJ; j++) G[j].m[13] += 0.10f * u; }
    stats.kneels++;
}
#include "ragdoll.h"   // 6.9 the dead, limb by limb
static const int SLOTS = NSLOT + 4 + NAI + 1; static Mesh meshes[SLOTS], rtMesh[SLOTS]; static float doneAt[SLOTS]; static std::vector<Vtx> scratch;
static M4 glassS[SLOTS][10]; static float glassAt[SLOTS], glassGone[SLOTS]; static M4 gearS[SLOTS][2][10]; static int gearHas[SLOTS]; static float gearAt[SLOTS];   // (5.6.4 gearS, gearHas, gearAt: the armour's bones and pieces as drawn this frame, for the glass pass)   // (5.6.0 each body's chest bones as it was drawn this frame, for the glass after)
static_assert(SLOTS <= 64 + NSLOT, "a heart for every body");   // (5.5.4 the user: "why are some of the bots the old model": 32 had been for 25 in a match; since 5.4.2's 51 the rest, and the jetski riders after them (marine.h: NSLOT + 4 + k), fell back to the old body. Every fighter and rider now)
// draw a fighter's body; B: the old pose's matrices (the gun and the hands' places on it). false: draw it the old way
static bool draw(Prog& p, const Fighter& f, const Pose& P, BodyMats& B, int slot, bool lit) {
    if (off || g_noGL || slot < 0 || slot >= SLOTS) return false;
    build(); PoseL L; poseFighter(f, P, L); M4 G[NJ]; globals(L, G);
    M4 base = mul(translate(f.pos + V3(0, P.sink - (plants(f) ? P.plantLow : 0.0f) + (f.swim ? SWIM_REST + 0.28f - G[6].m[13] : 0.0f), 0)), mul(rotY(f.yaw), rotZ(P.bank)));   // (5.4.0 swimming: placed by its head, just out of the water floating, the stroke and the treading alike; 3.9.10 it was a fixed 0.75 m up, which left the stroke half a metre under)   // (5.1.9 planted: its own feet set the sink, below. 5.1.10 the body eases up a step again (stepOff), the knees taking it: 5.1.9's snap up each stair was part of the weird running)   // (3.9.10 swimming: the swim clip lies along the root, so up to the chest's depth)
    if (f.riding) base = mul(base, mul(translate(V3(0, P.hipY, 0)), mul(mul(rotX(-f.ridePitch), rotZ(f.rideRoll)), translate(V3(0, -P.hipY, 0)))));
    if (f.swim && fabsf(f.swimPitch) > 0.01f) base = mul(base, mul(translate(V3(0, P.hipY, 0)), mul(rotX(f.swimPitch), translate(V3(0, -P.hipY, 0)))));   // (5.4.0 diving: tilted down the dive, up the climb)
    for (int j = 0; j < NJ; j++) G[j] = mul(base, G[j]);
    if (plants(f)) plantFeet(f, G);   // (5.1.9 each foot on the step or the lift under it)
    if (f.riding) {   // 3.9.7 (the user: the rider's "hands dont go on the handlebars", the gun out in front of them): the seated clip's
        // pelvis sits well above its root, which put the rider half a metre over the seat, the bars and the gun's grip out of
        // reach. The whole body moved so its pelvis is where the old pose's hips are, on the seat
        auto skiW = [&](V3 q) { return xfP(base, V3(0, P.hipY, 0) + (q - skiRef)); };   // (a point on the ski, in the world: the rider's frame turns about the hips with it)
        V3 want = skiW(skiBum + V3(0, 0.08f, 0)), at(G[1].m[12], G[1].m[13], G[1].m[14]), d = want - at;   // (the bum on the seat: the pelvis bone sits a hand above it)
        B.hand[0] = skiW(skiGrip); B.hand[1] = skiW(V3(-skiGrip.x, skiGrip.y, skiGrip.z));   // (the grips: the left hand's on the ski's left)
        for (int j = 0; j < NJ; j++) { G[j].m[12] += d.x; G[j].m[13] += d.y; G[j].m[14] += d.z; }
        // and leaned forward from the hips as far as the hands need to reach the bars (or the gun's grip): sitting up it
        // couldn't, the arms held out straight short of them
        const V3 rt(-cosf(f.yaw), 0, sinf(f.yaw)); V3 hip(G[2].m[12], G[2].m[13], G[2].m[14]); float lean = 0;
        auto reachOk = [&](float a) { M4 R = mul(translate(hip), mul(qm(qaxis(rt, -a), V3()), translate(hip * -1)));
            float l1 = len(V3(G[13].m[12] - G[12].m[12], G[13].m[13] - G[12].m[13], G[13].m[14] - G[12].m[14])), l2 = len(V3(G[14].m[12] - G[13].m[12], G[14].m[13] - G[13].m[13], G[14].m[14] - G[13].m[14]));
            V3 sR = xfP(R, V3(G[12].m[12], G[12].m[13], G[12].m[14])), sL = xfP(R, V3(G[8].m[12], G[8].m[13], G[8].m[14]));
            return len(B.hand[1] - sR) < (l1 + l2) * 0.93f && len(B.hand[0] - sL) < (l1 + l2) * 0.93f; };
        while (lean < 0.75f && !reachOk(lean)) lean += 0.05f;
        if (lean > 0) { M4 R = mul(translate(hip), mul(qm(qaxis(rt, -lean), V3()), translate(hip * -1))); for (int j = 2; j <= 14; j++) G[j] = mul(R, G[j]);
            V3 nk(G[5].m[12], G[5].m[13], G[5].m[14]); M4 Rh = mul(translate(nk), mul(qm(qaxis(rt, lean * 0.8f), V3()), translate(nk * -1))); G[5] = mul(Rh, G[5]); G[6] = mul(Rh, G[6]); } }   // (the head kept up, looking ahead)
    // the arms: on the gun where the pose system holds it (both hands, or the right alone), else as the clip has them
    const int UL = 8, LL = 9, HL = 10, UR = 12, LR = 13, HR = 14;
    const int gi = gunInHand(f);
    if (gi != G_FISTS && f.alive && f.rollT <= 0 && !f.riding && f.ladder < 0 && !f.qLadder) {
        // 3.9.4 (the user: "looks really bad holding the weapon. when running he needs to hold the weapon in the right hand
        // and when stopping grip it properly in 2 hands"). The gun placed from the mannequin's own shoulders and aim, not the
        // old body's: up at the shoulder (a pistol out at arm's length) along the aim, or at the low ready when not aiming,
        // both hands on it; running, in the right hand alone down by the side, the left arm swinging. Where each hand sits
        // on each gun: measured from the gun models themselves (below)
        V3 hR, hL;   // (the wrists' places in the gun's frame, set below from where the palms go)
        const V3 up(0, 1, 0), fwd = V3(sinf(f.yaw), 0, cosf(f.yaw)), right(-cosf(f.yaw), 0, sinf(f.yaw)); const bool pistol = gi == G_PISTOL;
        auto frame = [&](V3 z, V3 at) { z = norm(z); V3 y = norm(cross(right, z)), x = cross(y, z); M4 m = ident(); m.m[0] = x.x; m.m[1] = x.y; m.m[2] = x.z; m.m[4] = y.x; m.m[5] = y.y; m.m[6] = y.z; m.m[8] = z.x; m.m[9] = z.y; m.m[10] = z.z; m.m[12] = at.x; m.m[13] = at.y; m.m[14] = at.z; return m; };
        const float aimK = clampf(f.aim, 0, 1), pitch = f.aimPitch * aimK - 0.55f * (1 - aimK);
        V3 zt = fwd * cosf(pitch) + up * sinf(pitch), sh(G[UR].m[12], G[UR].m[13], G[UR].m[14]), ch(G[4].m[12], G[4].m[13], G[4].m[14]);
        M4 two = pistol ? frame(zt, ch + zt * (0.30f + 0.14f * aimK) + up * (0.04f * aimK - 0.10f * (1 - aimK)) - right * 0.02f)
                        : gi == G_LAUNCHER ? frame(zt, sh + up * (0.03f * aimK - 0.12f * (1 - aimK)) + right * (0.03f * aimK) - zt * (0.02f - 0.2f * (1 - aimK)))   // (its tube on the right shoulder, beside the head)
                        : frame(zt, sh + zt * (0.17f + 0.08f * (1 - aimK)) - up * (0.07f + 0.10f * (1 - aimK)) - right * (0.05f + 0.06f * (1 - aimK)));   // (the stock in at the shoulder)
        // how much it is carried: running and not aiming, eased (each body its own)
        static float carry[SLOTS], carryT[SLOTS]; float dtc = clampf(T - carryT[slot], 0, 0.1f); carryT[slot] = T;
        float want = clampf((f.run - 1.4f) / 1.2f, 0, 1) * (1 - aimK); if (P.oneHand) want = 1; carry[slot] += (want - carry[slot]) * (1 - expf(-10 * dtc)); const float k = carry[slot];
        // 3.9.5 carried at a run, low: the right arm hangs nearly straight by the hip, swinging fore and aft as the clip swings
        // it (the clip pumps it up at the chest, as if empty-handed: the gun went with it across the chest at odd angles)
        if (k > 0.01f) { V3 w0(G[HR].m[12], G[HR].m[13], G[HR].m[14]); float sw = clampf(dot(w0 - sh, fwd), -0.3f, 0.35f) * 0.55f;
            V3 tgt = sh - up * 0.47f + fwd * sw + right * 0.07f; reach(G, UR, LR, HR, w0 + (tgt - w0) * k, norm(fwd * -1.0f + right * 0.3f)); }
        V3 wr(G[HR].m[12], G[HR].m[13], G[HR].m[14]);
        // 3.9.5 (the user: "not on a weird angle, but pointing where the natural direction that the arm and hand would be").
        // Carried, the gun hangs from the hand: its barrel along the forearm, tipped forward by the wrist (as far as a wrist
        // goes that way), so it swings with the arm; its top faces forward, the grip in the palm where it would be aimed
        M4 one; { V3 el(G[LR].m[12], G[LR].m[13], G[LR].m[14]), fa = norm(wr - el), d0 = fwd - fa * dot(fwd, fa); d0 = len(d0) > 0.1f ? norm(d0) : fwd;
            const float tip = pistol ? 0.55f : gi == G_LAUNCHER ? 0.95f : 0.70f;   // (from the forearm's line: a long gun's muzzle forward and down, the stock up behind the arm)
            V3 cz = norm(fa * cosf(tip) + d0 * sinf(tip)), cy = norm(d0 * cosf(tip) - fa * sinf(tip)), cx = cross(cy, cz);
            M4 r = ident(); r.m[0] = cx.x; r.m[1] = cx.y; r.m[2] = cx.z; r.m[4] = cy.x; r.m[5] = cy.y; r.m[6] = cy.z; r.m[8] = cz.x; r.m[9] = cz.y; r.m[10] = cz.z;
            V3 lg = norm(cz - cy * 0.25f), pr = cx; V3 hy2 = lg, hx2 = norm(pr - hy2 * dot(pr, hy2)) * -1.0f, hz2 = cross(hx2, hy2);   // (the hand as it holds the grip: as handRot below)
            M4 hr = ident(); hr.m[0] = hx2.x; hr.m[1] = hx2.y; hr.m[2] = hx2.z; hr.m[4] = hy2.x; hr.m[5] = hy2.y; hr.m[6] = hy2.z; hr.m[8] = hz2.x; hr.m[9] = hz2.y; hr.m[10] = hz2.z;
            V3 palm = wr + skin::xfD(hr, V3(-0.03f, 0.08f, 0)), gl = pistol ? V3(-0.012f, -0.02f, -0.01f) : V3(-0.012f, -0.035f, -0.015f);
            V3 at = palm - skin::xfD(r, gl); r.m[12] = at.x; r.m[13] = at.y; r.m[14] = at.z; one = r; }
        M4 gun; { Q qa = mq(two), qb = mq(one), qq = qlerp(qa, qb, k); V3 pa(two.m[12], two.m[13], two.m[14]), pb(one.m[12], one.m[13], one.m[14]); gun = qm(qq, pa + (pb - pa) * k); }
        // a reload: eased over to the old pose's hold, which carries it (the hand to the magazine and back), and back after
        static float rel[SLOTS]; rel[slot] += ((f.reloadT > 0 && !P.gunFree ? 1.0f : 0.0f) - rel[slot]) * (1 - expf(-14 * dtc)); const float rk = rel[slot];
        if (rk > 0.01f) { Q qa = mq(gun), qb = mq(B.gun), qq = qlerp(qa, qb, rk); V3 pa(gun.m[12], gun.m[13], gun.m[14]), pb(B.gun.m[12], B.gun.m[13], B.gun.m[14]); gun = qm(qq, pa + (pb - pa) * rk); }
        // 3.9.4 each hand turned onto the gun: its long way (wrist to knuckles, the bone's y) and its palm (the bone's -x, where
        // the baked fingers close) set from the gun's own axes, the wrist placed so the palm, not the wrist, is on the grip
        const V3 gx(gun.m[0], gun.m[1], gun.m[2]), gyv(gun.m[4], gun.m[5], gun.m[6]), gz(gun.m[8], gun.m[9], gun.m[10]);
        // (the knuckles along the barrel, the fingers round the grip: their curl is about the hand's z, so z runs down the grip)
        // (where the palms go on each model, measured from its vertices: the pistol grip, and under the handguard, which on
        // these models runs well above the grip's top and ahead of the magazine)
        static const V3 PALM_L[NGUNS] = { V3(), V3(), V3(0, 0.03f, 0.38f), V3(0, 0.0f, 0.30f), V3(0, -0.03f, 0.36f), V3(0, 0.03f, 0.28f), V3(0, 0.08f, 0.32f) };
        V3 longR = norm(gz - gyv * 0.25f), palmR = gx, longL, palmL; V3 gripR = xfP(gun, pistol ? V3(-0.012f, -0.02f, -0.01f) : V3(-0.012f, -0.035f, -0.015f)), gripL;   // (the Makarov's grip is short: the hand up under its slide)
        if (pistol) { longL = norm(gz - gyv * 0.35f); palmL = norm(gx * -1.0f + gyv * 0.3f); gripL = xfP(gun, V3(0.014f, -0.03f, -0.005f)); }
        else { longL = norm(gz * 0.55f - gx * 0.8f); palmL = gyv; gripL = xfP(gun, PALM_L[gi]); }
        // (the palm is the right hand's -x and the left hand's +x: the baked hands are mirrors, measured from their own vertices)
        auto handRot = [&](V3 lw, V3 pw, float pl) { V3 y = norm(lw); V3 pp = norm(pw - y * dot(pw, y)); V3 x = pp * pl, z = cross(x, y); M4 m = ident();
            m.m[0] = x.x; m.m[1] = x.y; m.m[2] = x.z; m.m[4] = y.x; m.m[5] = y.y; m.m[6] = y.z; m.m[8] = z.x; m.m[9] = z.y; m.m[10] = z.z; return m; };
        const M4 rotR = handRot(longR, palmR, -1), rotL = handRot(longL, palmL, 1);
        auto wristFor = [&](V3 grip, const M4& r, float pl) { return grip - skin::xfD(r, V3(0.03f * pl, 0.08f, 0)); };   // (the palm's middle: 8 cm along the hand, 3 cm in toward the palm)
        hR = xfP(skin::invRigid(gun), wristFor(gripR, rotR, -1)); hL = xfP(skin::invRigid(gun), wristFor(gripL, rotL, 1));
        if (k < 0.98f) { V3 tR = xfP(gun, hR), tL = xfP(gun, hL);
            if (rk > 0.01f) { tR = tR + (B.hand[1] - tR) * rk; tL = tL + (B.hand[0] - tL) * rk; }
            const V3 elR = norm(V3(0, -1, 0) + right * 0.55f - fwd * 0.25f), elL = norm(V3(0, -1, 0) - right * 0.55f - fwd * 0.25f);   // (3.9.4 the elbows down, out from the body and a little back: they bent the wrong way, the user)
            reach(G, UR, LR, HR, tR + (wr - tR) * k, elR);
            if (k < 0.5f) { V3 hl0(G[HL].m[12], G[HL].m[13], G[HL].m[14]); reach(G, UL, LL, HL, tL + (hl0 - tL) * (k * 2), elL); }
            stats.handErr = std::max(stats.handErr, len(V3(G[HR].m[12], G[HR].m[13], G[HR].m[14]) - (tR + (wr - tR) * k)));
            auto setRot = [&](int hb, const M4& r, float w) { if (w <= 0.01f) return; Q a = mq(G[hb]), b = mq(r), q = qlerp(a, b, w); V3 pz(G[hb].m[12], G[hb].m[13], G[hb].m[14]); G[hb] = qm(q, pz); };
            if (k < 0.5f) setRot(HL, rotL, (1 - k * 2) * (1 - rk)); }
        { Q a = mq(G[HR]), b = mq(rotR), q = qlerp(a, b, 1 - rk); V3 pz(G[HR].m[12], G[HR].m[13], G[HR].m[14]); if (1 - rk > 0.01f) G[HR] = qm(q, pz); }   // (3.9.5 the right hand on the grip carried as well as aimed)
        B.gun = gun; stats.carried += k > 0.5f ? 1 : 0;
    } else if (f.riding) {   // 3.9.7 (the user: "he needs to be down on the seat properly holding the grips"). In the ski's own axes
        M4 rb = base; rb.m[12] = rb.m[13] = rb.m[14] = 0;
        const V3 fwS = norm(skin::xfD(rb, V3(0, 0, 1))), upS = norm(skin::xfD(rb, V3(0, 1, 0))), rtS = norm(skin::xfD(rb, V3(-1, 0, 0)));
        // the legs astride the seat, down into the footwells either side of it, the knees forward and a little out (the
        // clip's are a car seat's, the knees up)
        {
          for (int sd = -1; sd <= 1; sd += 2) { const int th = sd < 0 ? 15 : 19; V3 ft = xfP(base, V3(0, P.hipY, 0) + (V3(-sd * skiFoot.x, skiFoot.y + 0.08f, skiFoot.z) - skiRef));   // (the ankle a little over the footwell's floor; sd 1 the right: the ski's -x)
              reach(G, th, th + 1, th + 2, ft, norm(fwS + upS * 0.6f + rtS * (0.3f * sd))); } }
        // the hands closed over the grips: palm down, knuckles forward, the fingers round the bar (the baked curl's axis, the
        // hand's z, along it); a gun out in the right hand: round its grip, as on foot
        auto handFrame = [](V3 lw, V3 pw, float pl) { V3 y = norm(lw); V3 pp = norm(pw - y * dot(pw, y)); V3 x = pp * pl, z = cross(x, y); M4 m = ident();
            m.m[0] = x.x; m.m[1] = x.y; m.m[2] = x.z; m.m[4] = y.x; m.m[5] = y.y; m.m[6] = y.z; m.m[8] = z.x; m.m[9] = z.y; m.m[10] = z.z; return m; };
        auto grab = [&](int ua, int la, int ha, V3 grip, const M4& r, float pl, V3 el) { V3 wr = grip - skin::xfD(r, V3(0.03f * pl, 0.08f, 0)); reach(G, ua, la, ha, wr, el);
            V3 pz(G[ha].m[12], G[ha].m[13], G[ha].m[14]); G[ha] = qm(mq(r), pz); };
        const V3 eR = norm(upS * -1.0f + rtS * 0.7f - fwS * 0.2f), eL = norm(upS * -1.0f - rtS * 0.7f - fwS * 0.2f);
        const bool gunR = f.rideGun && gunInHand(f) != G_FISTS;
        if (gunR) { const V3 gx(B.gun.m[0], B.gun.m[1], B.gun.m[2]), gyv(B.gun.m[4], B.gun.m[5], B.gun.m[6]), gz(B.gun.m[8], B.gun.m[9], B.gun.m[10]);
            grab(UR, LR, HR, xfP(B.gun, V3(-0.012f, -0.035f, -0.015f)), handFrame(gz - gyv * 0.25f, gx, -1), -1, eR); }
        else grab(UR, LR, HR, B.hand[1], handFrame(fwS - upS * 0.3f, upS * -1.0f, -1), -1, eR);
        grab(UL, LL, HL, B.hand[0], handFrame(fwS - upS * 0.3f, upS * -1.0f, 1), 1, eL); }
    // 3.9.4 the head up and looking where it aims (some clips hang it): turned from where the clip has it toward the aim, a part
    if (f.alive && f.rollT <= 0 && !f.riding && f.ladder < 0 && !f.qLadder) {
        static V3 headFwd; static bool hfDone = false;
        if (!hfDone) { hfDone = true; PoseL r0; sample(C_IDLE, 0, r0); M4 g0[NJ]; globals(r0, g0); M4 hr = g0[6]; hr.m[12] = hr.m[13] = hr.m[14] = 0; headFwd = norm(skin::xfD(skin::invRigid(hr), V3(0, 0, 1))); }
        V3 hf = norm(skin::xfD(G[6], headFwd)); float pt = f.aimPitch * clampf(f.aim, 0, 1); const bool look = &f == &me && kit::gogglesOn(f); const float yw = f.yaw + (look ? kit::lookYaw : 0.0f); if (look) pt = pt * footAdsK + kit::lookPitch * (1 - footAdsK); V3 want = norm(V3(sinf(yw) * cosf(pt), sinf(pt), cosf(yw) * cosf(pt)));   // (6.2.2 the goggles on: after the mouse)
        V3 ax = cross(hf, want); float sn = len(ax), cs = dot(hf, want);
        if (sn > 1e-4f) { float a = look ? std::min(atan2f(sn, cs), 1.35f) : std::min(atan2f(sn, cs), 0.9f) * 0.85f; V3 pv(G[6].m[12], G[6].m[13], G[6].m[14]); M4 R = qm(qaxis(ax, a), V3()); G[6] = mul(mul(translate(pv), mul(R, translate(pv * -1))), G[6]); }
    }
    V3 neckTop(G[6].m[12], G[6].m[13], G[6].m[14]);
    if (lz::burnt(f)) { kneelFall(f, G, f.burnT, clampf(0.15f + f.burnT / lz::BURN, 0.01f, 1)); if (f.id >= 0 && f.id < NSLOT) { lz::chest[f.id] = xfP(G[4], V3(0, 0.12f, 0.02f)); lz::chestAt[f.id] = T; } }
    else if (!f.alive && f.headOff) { kneelFall(f, G, f.deadT); neckTop = V3(G[6].m[12], G[6].m[13], G[6].m[14]); }
    doll::apply(f, G, B.gun, gunInHand(f) != G_FISTS && !P.gunFree, true); if (!f.alive) neckTop = V3(G[6].m[12], G[6].m[13], G[6].m[14]);   // (6.9)
    if (f.headOff) { G[6] = mul(G[6], scale(0.001f, 0.001f, 0.001f)); stats.headless++; }   // (5.6.0 the head's skin drawn to a point: gone)
    stats.posed++;
    // 3.9.4 (the user: "the shadow only shows the gun shadow"). The ray tracer keeps only meshes sent to it whole: the body bent
    // on the graphics card never reached it. While its instances are being recorded (the shadow-map pass), a body near the
    // camera is bent here and sent, so it casts its traced shadow
#ifndef FCF_GFX_XSDK
    if (g_rtRec && g_rtUpload && len(f.pos - camPos) < 90) {
        // 6.9.8 past 35 m its shadow is bent every other frame: a hand's width there is less than a pixel of it
        static int bentAt[SLOTS]; Mesh& was = rtMesh[slot]; if (was.n && was.rtKey && &f != &me && bentAt[slot] == frameNo - 1 && len(f.pos - camPos) > 35 && f.alive) { p.m4("uModel", ident()); was.draw(); stats.rtBodies++; stats.drawn++; return true; } bentAt[slot] = frameNo;
        M4 S[NJ]; for (int j = 0; j < NJ; j++) S[j] = mul(G[j], invB[j]); static MB rb; rb.v.resize(bindV.size()); rb.idx = idx;
        for (size_t q = 0; q < bindV.size(); q++) { const SVt& s = bindV[q]; Vtx& o = rb.v[q]; V3 pq = xfP(S[s.b0], s.p); if (s.w1 > 0) pq = pq * (1 - s.w1) + xfP(S[s.b1], s.p) * s.w1;
            o.px = pq.x; o.py = pq.y; o.pz = pq.z; o.nx = 0; o.ny = 1; o.nz = 0; o.r = o.g = o.b = 1; o.u = o.v = 0; o.mat = s.mat; }
        // (3.9.5 sent again under the same key, and as a moving mesh: a new key every frame freed the last with a stall, and each
        // upload threw the denoiser's history away, so the high preset never settled: "really noisy", the user)
        Mesh& rm = rtMesh[slot]; rm.n = (int)rb.idx.size(); gfx::meshStream(rm.buf, rb.v.data(), (int)rb.v.size(), rb.idx.data(), rm.n, rm.rtKey != 0);   // (6.9.8 into the memory it has: a new piece of the card's for every body every frame)
        if (g_rtUpload) { const void* key = rm.rtKey ? (const void*)(uintptr_t)rm.rtKey : rm.rtNew(); g_rtDynamic = true; g_rtUpload(key, rb.v.data(), (int)rb.v.size(), rb.idx.data(), rm.n); g_rtDynamic = false; }
        p.m4("uModel", ident()); rm.draw(); stats.rtBodies++; stats.drawn++; return true;
    }
#endif
    if (skin::gpu) {   // 3.9.2 on the graphics card, every platform the 360 too: two halves of ten bones (what the shaders take), the mesh sent once
        buildGpu(); M4 S[NJ]; for (int j = 0; j < NJ; j++) S[j] = mul(G[j], invB[j]);
        for (int h = 0; h < 2; h++) { M4 S10[skin::GPU_NB]; for (int i = 0; i < skin::GPU_NB; i++) S10[i] = S[HALF[h][i]]; skin::gpuDraw(p, gm[h], S10, skin::GPU_NB);
            if (h == 1 && glassTris) { if (!lit) skin::gpuDraw(p, gGlass, S10, skin::GPU_NB);   // (5.6.2 under a flak jacket the chest is covered: no glass, no heart, drawn)   // (5.6.0 the glass: solid in the shadow; in the picture, drawn after the rest: drawGlass)
                else { memcpy(glassS[slot], S10, sizeof(M4) * skin::GPU_NB); glassAt[slot] = T; glassGone[slot] = f.alive ? 0.0f : clampf((f.deadT - 8) / 2.5f, 0, 1); } } }
        if (len(f.pos - camPos) < 120 && gearOn(f)) {   // 5.6.1 the armour it wears (5.6.4 see-through silver: in the picture after the solid scene, drawGlass)
            M4 G10[2][10]; for (int h = 0; h < 2; h++) for (int i = 0; i < skin::GPU_NB; i++) G10[h][i] = S[HALF[h][i]];
            if (!lit) drawGear(p, gearOn(f), G10); else { memcpy(gearS[slot], G10, sizeof G10); gearHas[slot] = gearOn(f); gearAt[slot] = T; } }
        if ((f.bag & 8) && !f.headOff && len(f.pos - camPos) < 120) {   // 5.8.0 the IR goggles worn, their lenses glowing while on
            buildGoggles(); const bool on = f.goggles && f.alive; p.m4("uModel", S[6]); gogFrame.draw(); if (lit && &f == &me) { const V3 fw = norm(skin::xfD(S[6], V3(0, 0, 1))); kit::faceAt(xfP(S[6], gogAt), fw); }   /* (6.2.1 the cone is the face's) */
            if (lit && on) p.f1("uBrake", 0.85f); (on ? gogLensOn : gogLensOff).draw(); if (lit && on) p.f1("uBrake", 0); stats.goggles++; }
        if (glassTris && len(f.pos - camPos) < 70) {   // 5.6.0 inside the glass: the spine, the vessels, the heart beating at the fight's pace, two cogs turning with it
            buildInner();
            float bpm = 56 + 114 * clampf(f.combat, 0, 1); if (!f.alive) bpm *= clampf(1 - f.deadT / 3.5f, 0, 1);
            if (lit) { float dtc = clampf(T - heartT[slot], 0, 0.1f); heartT[slot] = T; heartPh[slot] += dtc * bpm / 60; }
            const float b = bpm > 1 ? beat(heartPh[slot]) : 0, ck = clampf(f.combat, 0, 1);
            if (lz::burnt(f)) { if (lit) p.f1("uBrake", 1.0f + 3.0f * f.burnT / lz::BURN); } else if (lit) p.f1("uBrake", bpm > 1 ? 0.10f + 0.25f * ck + b * (0.35f + 0.6f * ck) : 0.0f);
            { M4 S10[skin::GPU_NB]; for (int i = 0; i < skin::GPU_NB; i++) S10[i] = S[HALF[1][i]]; skin::gpuDraw(p, innerSkin, S10, skin::GPU_NB); }   // (5.6.1 one column, bent with the back)
            const float hk = 1.3f * (1 + 0.17f * b); p.m4("uModel", mul(S[4], mul(translate(heartAt), mul(rotY(-0.35f), scale(hk, hk, hk))))); gore::heart.draw(); stats.hearts++; if (slot == 0) stats.bpm = bpm;
            if (lit) { p.f1("uBrake", 0); p.v3("uPaint", gore::BRASS); p.f1("uChrome", 0.6f); }
            for (int c = 0; c < 2; c++) { p.m4("uModel", mul(S[4], mul(translate(cogAt[c]), rotZ((c ? -1.0f : 1.0f) * heartPh[slot] * 0.7f + c * 0.35f)))); gore::cog.draw(); }
            if (f.headOff) { if (lit) { p.v3("uPaint", gore::MEAT); p.f1("uChrome", 0); } p.m4("uModel", mul(translate(neckTop), scale(0.9f, 0.6f, 0.9f))); gore::meat[1].draw(); }   // (the neck's stump)
            if (lit) { p.v3("uPaint", PAINTS[f.paint]); p.f1("uChrome", f.paint == 7 ? 1.0f : 0.0f); }
        }
        stats.drawn++; stats.gpu++; return true;
    }
#ifdef FCF_GFX_XSDK
    return false;   // (the 360 bends bodies only on its graphics card)
#endif
    if (doneAt[slot] != T || !lit) {
        M4 S[NJ]; for (int j = 0; j < NJ; j++) S[j] = mul(G[j], invB[j]);
        scratch.resize(bindV.size());
        for (size_t k = 0; k < bindV.size(); k++) { const SVt& s = bindV[k]; Vtx& o = scratch[k]; V3 q = xfP(S[s.b0], s.p), n = skin::xfD(S[s.b0], s.n);
            if (s.w1 > 0) { q = q * (1 - s.w1) + xfP(S[s.b1], s.p) * s.w1; n = n * (1 - s.w1) + skin::xfD(S[s.b1], s.n) * s.w1; }
            n = norm(n); if (!std::isfinite(q.x + q.y + q.z)) { stats.bad++; q = f.pos; }
            o.px = q.x; o.py = q.y; o.pz = q.z; o.nx = n.x; o.ny = n.y; o.nz = n.z; float g = s.mat > 3 ? 0.16f : 1.0f; o.r = o.g = o.b = g; o.u = o.v = 0; o.mat = s.mat; }
        gfx::mesh(meshes[slot].buf, scratch.data(), (int)scratch.size(), idx.data(), (int)idx.size()); meshes[slot].n = (int)idx.size(); doneAt[slot] = T;
    }
    p.m4("uModel", ident()); meshes[slot].draw(); stats.drawn++;
    return true;
}
// 5.6.0 the chests' glass: after everything solid is drawn (scene.h), each body drawn this frame, blended, writing no
// depth (what is in it and behind it shows through)
static void drawGlass(Prog& p) {
    stats.glassBodies = 0; int n = 0; 
    for (int sl = 0; sl < SLOTS && glassTris; sl++) { if (glassAt[sl] != T || glassGone[sl] >= 1) continue;
        if (!n) { gfx::blend(gfx::B_ALPHA); gfx::depthWrite(false); p.f1("uGlassA", 0.14f); p.f1("uBrake", 0); p.f1("uChrome", 0); p.f1("uBurnt", 0); }
        p.f1("uGone", glassGone[sl]); skin::gpuDraw(p, gGlass, glassS[sl], skin::GPU_NB); n++; }
    for (int sl = 0; sl < SLOTS; sl++) { if (gearAt[sl] != T || !gearHas[sl] || glassGone[sl] >= 1) continue;   // (5.6.4 the armour, over the chest: see-through silver)
        if (!n) { gfx::blend(gfx::B_ALPHA); gfx::depthWrite(false); p.f1("uBrake", 0); p.f1("uChrome", 0); p.f1("uBurnt", 0); }
        p.f1("uGlassA", 0.36f); p.f1("uGone", glassAt[sl] == T ? glassGone[sl] : 0.0f); drawGear(p, gearHas[sl], gearS[sl]); n++; }
    if (n) { p.f1("uGlassA", 0); p.f1("uGone", 0); gfx::depthWrite(true); gfx::blend(gfx::B_OFF); }
    stats.glassBodies = n;
}
}  // namespace ualb
