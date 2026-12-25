// portal.h - 3.6.10.45 the way out of free roam: a portal on every track, beside the road near the start line, facing it;
// 3.6.10.46 closed (dim) until the track's objectives are done (objectives.h). A frame round a turning pink vortex; drive, ride or walk through it and you're on the track screen (a
// campaign district's roam event: back on the district map). Part of game.cpp, which includes it after campaign.h.
//
// The frame is a lit mesh (two pillars and a ring of boxes); the vortex is glowing sprites drawn with the particles
// (fxQuads): spiral arms of soft additive dots turning into a dark middle. No new shader, so nothing new for the 360.
#pragma once
namespace portal {
static const float R_IN = 6.5f, R_OUT = 7.3f, MID = 4.0f;   // the opening's radius; the frame's outside; its middle above the road (the ring's foot is sunk under it: the road runs through, about 10 m wide)
static const void* atDef = nullptr; static int atN = -1; static V3 P; static float yaw = 0; static bool have = false;
static bool armed = false; static float leaveT = -1; static int used = 0;   // (armed: you've been well away from it; used: tests)
static Mesh frame; static bool built = false;

static bool on() { return state == RACE && exploreMode && !lessonOn && !netRace && !showdownOn && !W.space && W.n > 0 && countdown <= 0; }
static void place() {   // beside the road near the start, facing it: you turn off to go through (on the road, every lap went through it)
    if (atDef == W.def && atN == W.n) return; atDef = W.def; atN = W.n; have = false; armed = false;
    if (W.n < 8) return; const bool wet = W.def && W.def->water;
    auto clear = [&](float x, float z, float slope) {   // no building, no road, dry and level enough (on the water track: open water)
        for (const Box& bx : W.boxes) if (fabsf(x - bx.cx) < bx.hx + bx.hz + R_OUT + 3 && fabsf(z - bx.cz) < bx.hx + bx.hz + R_OUT + 3) return false;
        if (W.RD(x, z) < ROADW + R_OUT + 2) return false;
        for (int k = 0; k < 8; k++) { float px = x + (R_OUT + 1) * cosf(k * 0.785f), pz = z + (R_OUT + 1) * sinf(k * 0.785f);
            if (wet ? W.HW(px, pz) > -1.0f : W.HW(px, pz) < 0.6f) return false; }
        if (!wet) { float lo = 1e9f, hi = -1e9f; for (int k = 0; k < 8; k++) { float g = W.ground(x + (R_OUT + 1) * cosf(k * 0.785f), z + (R_OUT + 1) * sinf(k * 0.785f), 60); lo = std::min(lo, g); hi = std::max(hi, g); } if (hi - lo > slope) return false; }
        return true; };
    // either side of the start line, nearest first (25 to 250 m along it; 20 to 60 m off it): level ground if there is
    // any, else rougher (the desert's dunes, the snow)
    for (float slope : { 2.5f, 4.5f, 8.0f }) {
        float best = 1e9f;
        for (int dir = -1; dir <= 1; dir += 2) { float d = 0; int i = 0;
            for (int k = 1; k < W.n && d < 250; k++) {
                int a = ((i + (dir < 0 ? 0 : 0)) % W.n + W.n) % W.n, nb = ((dir < 0 ? -k : k) % W.n + W.n) % W.n;
                d += flatDist(V3(W.ts[a].x, 0, W.ts[a].z), V3(W.ts[nb].x, 0, W.ts[nb].z)); i = nb;
                if (d < 25 || (k % 3)) continue; const TS& t = W.ts[i];
                for (float off = 20; off <= 60; off += 5) for (int sd = -1; sd <= 1; sd += 2) {
                    float score = d + off * 1.5f; if (score >= best) continue;
                    float x = t.x + t.tz * off * sd, z = t.z - t.tx * off * sd; if (!clear(x, z, slope)) continue;
                    best = score; float g = wet ? seaY(x, z, 0, 0) : W.ground(x, z, t.y + 30);
                    P = V3(x, g + MID, z); yaw = atan2f(t.x - x, t.z - z); have = true;   // (facing the line)
                }
            }
        }
        if (have) return;
    }
}
static void build() {   // the frame: one smooth ring (3.6.10.47: it was 64 boxes, the lip's faces on the ring's, which flickered at
    // the inner rim, and every joint jagged), its inside and a band round the opening glowing, on two pillars
    MB m; V3 metal(0.16f, 0.15f, 0.18f), lip(1.0f, 0.25f, 0.8f), base(0.22f, 0.21f, 0.24f); const int N = 72; const float D = 0.45f, BAND = 0.14f;
    auto ring = [&](float r, float a, float z) { return V3(cosf(a) * r, sinf(a) * r, z); };
    for (int k = 0; k < N; k++) {
        float a0 = k * 6.2831853f / N, a1 = (k + 1) * 6.2831853f / N; V3 r0(cosf(a0), sinf(a0), 0), r1(cosf(a1), sinf(a1), 0);
        for (float zs : { 1.0f, -1.0f }) {   // the faces, front and back: a glowing band at the opening, metal beyond
            float z = zs * D;
            for (int band = 0; band < 2; band++) { float ri = band ? R_IN + BAND : R_IN, ro = band ? R_OUT : R_IN + BAND; V3 col = band ? metal : lip; float mat = band ? 5.0f : 3.0f;
                if (zs > 0) m.quad(ring(ri, a0, z), ring(ro, a0, z), ring(ro, a1, z), ring(ri, a1, z), col, mat);
                else m.quad(ring(ri, a0, z), ring(ri, a1, z), ring(ro, a1, z), ring(ro, a0, z), col, mat); }
        }
        unsigned i = m.add(ring(R_OUT, a0, D), r0, metal, 0, 0, 5); m.add(ring(R_OUT, a0, -D), r0, metal, 0, 1, 5); m.add(ring(R_OUT, a1, -D), r1, metal, 1, 1, 5); m.add(ring(R_OUT, a1, D), r1, metal, 1, 0, 5);   // outside: smooth
        m.idx.insert(m.idx.end(), { i, i + 1, i + 2, i, i + 2, i + 3 });
        i = m.add(ring(R_IN, a0, -D), r0 * -1, lip, 0, 0, 3); m.add(ring(R_IN, a0, D), r0 * -1, lip, 0, 1, 3); m.add(ring(R_IN, a1, D), r1 * -1, lip, 1, 1, 3); m.add(ring(R_IN, a1, -D), r1 * -1, lip, 1, 0, 3);   // inside: smooth, glowing
        m.idx.insert(m.idx.end(), { i, i + 1, i + 2, i, i + 2, i + 3 });
#ifdef FCF_XENOS_CULL
        m.triTags.insert(m.triTags.end(), 4, m.cellTag);
#endif
    }
    for (float sd : { -1.0f, 1.0f }) {
        mech::rbox(m, V3(sd * (R_OUT + 0.2f), -MID * 0.5f, 0), V3(0.5f, MID * 0.5f, 0.7f), 0, 0, base, 5);   // (pillars from its sides down to the road)
        mech::rbox(m, V3(sd * (R_OUT + 0.2f), -MID + 0.15f, 0), V3(1.0f, 0.15f, 1.1f), 0, 0, base, 5);
    }
    frame.upload(m, "portal"); built = true;
}
static void draw(Prog& p, bool lit) {
    if (!on()) return; place(); if (!have || flatDist(P, camPos) > 600) return; if (!built) build();
    if (lit) { p.v3("uPaint", V3(0.6f, 0.2f, 0.55f)); p.f1("uChrome", 0.3f); p.f1("uBrake", 0); }
    p.m4("uModel", mul(translate(P), rotY(yaw))); frame.draw();
}
static bool fxOn() { return on() && have && flatDist(P, camPos) < 600; }
// the vortex: eight arms of soft dots, each a log spiral from the dark middle out to the frame, turning; brighter and
// whiter towards the rim; a dark core
static void fxRing(std::vector<float>& pv, V3 R, V3 U, V3 P, float yaw, float RI, bool open, float bright = 1) {   // (3.9.9 any portal: where, which way, how big, open, how bright)
    const float k = RI / R_IN;
    static const float cu[6] = { -1, 1, 1, -1, 1, -1 }, cv[6] = { -1, -1, 1, -1, 1, 1 };
    auto put = [&](V3 c, float s, V3 col, float al, bool add) { for (int k = 0; k < 6; k++) { V3 q = c + R * (cu[k] * s) + U * (cv[k] * s); float d[11] = { q.x, q.y, q.z, cu[k], cv[k], col.x, col.y, col.z, al, 0.37f, add ? 1.0f : 0.0f }; pv.insert(pv.end(), d, d + 11); } };
    V3 ax(cosf(yaw), 0, -sinf(yaw)), up(0, 1, 0);   // (the opening's plane: across the road and up)
    const float lum = (open ? 1.0f : 0.22f) * bright;   // (3.6.10.46 closed: dim and slow, until the objectives are done)
    const int ARMS = 6, DOTS = 40; const float spin = T * (open ? 1.6f : 0.35f);
    put(P, RI * 1.05f, V3(0.05f, 0.0f, 0.04f), 0.92f, false);   // behind the arms: the dark of the opening
    put(P, RI * 0.45f, V3(0.0f, 0.0f, 0.0f), 0.9f, false);       // and darker still in the middle
    for (int a = 0; a < ARMS; a++) for (int i = 0; i < DOTS; i++) {
        float f = (i + 0.5f) / DOTS, r = RI * (0.10f + 0.80f * f), th = a * 6.2831853f / ARMS + spin + 2.8f * logf(1 + 5 * f);   // (the arms curl as they go out)
        V3 c = P + ax * (cosf(th) * r) + up * (sinf(th) * r);
        float flick = 0.85f + 0.15f * sinf(T * 7 + a * 1.7f + i * 0.9f), hot = f > 0.75f ? (f - 0.75f) * 4 : 0;   // (white only near the rim)
        V3 col = V3(1.6f, 0.06f, 0.75f) * (0.15f + 1.0f * f) + V3(0.9f, 0.8f, 0.9f) * (hot * hot * 0.6f);
        put(c, (0.14f + 0.36f * f) * k, col * (flick * lum), 0.35f + 0.45f * f, true);
    }
    for (int k = 0; k < 24; k++) { float a = k * 6.2831853f / 24 - spin * 0.5f; put(P + ax * (cosf(a) * RI * 0.9f) + up * (sinf(a) * RI * 0.9f), 0.5f * k, V3(1.8f, 0.3f, 1.2f) * lum, 0.45f, true); }   // the rim's glow
}
static void fxQuads(std::vector<float>& pv, V3 R, V3 U, V3 cam) { (void)cam; if (fxOn()) fxRing(pv, R, U, P, yaw, R_IN, obj::allDone()); }
// through it: you (in a car, on a ski or on foot) cross its plane inside the opening, after having been 15 m away
static bool exitTo() {   // where you go: the district map in a campaign event, else the track screen
    used++; tone(300, 0.5f, 0.5f, 2, 1400); tone(900, 0.6f, 0.35f, 2, -500, 0.1f); say("THROUGH THE PORTAL", SAY_COOL, 1.5f);
    if (camp::backFromPause()) return true;
    footReset(); exploreMode = false; state = TRACKSEL; setupCars(false); return true;
}
static void step() {
    if (!on()) { armed = false; return; } place(); if (!have) return;
    V3 me3 = me.on ? me.pos : player.pos; float dist = flatDist(me3, P) + (q2Deep(me3) ? 1000.0f : 0.0f);   // (6.6 not from the base under it)
    if (dist > 15) armed = true;
    if (!armed) return;
    V3 d = me3 - P, ax(cosf(yaw), 0, -sinf(yaw)), fw(sinf(yaw), 0, cosf(yaw));
    float along = dot(d, fw), across = dot(d, ax), upv = (me3.y + (me.on ? 1.0f : 0.8f)) - P.y;
    if (fabsf(along) < 1.2f && across * across + upv * upv < R_IN * R_IN) {
        armed = false;
        if (obj::allDone()) exitTo();   // 3.6.10.46 open only once the objectives are done
        else { tone(160, 0.3f, 0.35f, 2); say("THE PORTAL IS CLOSED: FINISH THE OBJECTIVES", SAY_INFO, 2.5f); }
    }
}
}   // namespace portal
