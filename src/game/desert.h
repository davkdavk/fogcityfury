// desert.h - 2.9.9.17 the desert theme's moving parts. Dust devils: on a desert track (TrackDef::theme 1) three little
// whirlwinds wander the open sand round you, out of town and off the road, spinning dust up in a funnel that widens
// as it climbs. For looks only: they touch nothing, and their dice are their own (the race's are not used).
namespace dust {

struct Devil { V3 c, v; float t = 0, life = 0, h = 0, wait = 0; };
static Devil d[3];
static Rng r;
static int made = 0, forTrack = -999;   // made: test metric (how many have come up)

static void reset() { for (Devil& x : d) { x.life = 0; x.wait = 0; } r.s = 0x9e3779b9u ^ (unsigned)(W.def ? W.def->seed * 2654435761u : 1u); made = 0; forTrack = W.id; }
static bool openSand(float x, float z) { return W.H(x, z) > 1.5f && W.RD(x, z) > 14 && !W.city(x, z); }
static bool spot(V3& p) {
    for (int k = 0; k < 12; k++) {
        float a = r.r(0, 6.283f), L = r.r(60, 220), x = player.pos.x + cosf(a) * L, z = player.pos.z + sinf(a) * L;
        if (openSand(x, z)) { p = V3(x, W.H(x, z), z); return true; }
    }
    return false;
}
static V3 first() { for (const Devil& x : d) if (x.life > 0) return x.c; return V3(); }
static int now() { int n = 0; for (const Devil& x : d) if (x.life > 0) n++; return n; }
static void step(float dt) {
    if (forTrack != W.id) reset();
    if (!W.desert() || W.space || (state != RACE && state != TITLE && state != TRACKSEL)) return;
    for (Devil& x : d) {
        if (x.life <= 0) {   // a while between one dying down and the next getting up
            x.wait -= dt; if (x.wait > 0) continue; V3 p; if (!spot(p)) { x.wait = 1; continue; }
            x.c = p; x.v = V3(r.r(-3.5f, 3.5f), 0, r.r(-3.5f, 3.5f)); x.t = 0; x.life = r.r(14, 30); x.h = r.r(16, 32); x.wait = r.r(3, 10); made++; continue;
        }
        x.life -= dt; x.t += dt; V3 nx = x.c + x.v * dt;
        if (!openSand(nx.x, nx.z)) { x.v = x.v * -1; nx = x.c; }   // (it turns back at the road or the edge of town)
        x.c = V3(nx.x, W.H(nx.x, nx.z), nx.z);
        if (len(x.c - player.pos) > 320) { x.life = 0; continue; }
        float fade = clampf(std::min(x.t, x.life) / 2.5f, 0, 1), want = 80 * dt * fade, nk = clampf(1 - len(x.c - player.pos) / 300, 0.3f, 1);
        int n = (int)(want * nk) + (r.f() < want * nk - (int)(want * nk) ? 1 : 0);
        for (int i = 0; i < n; i++) {
            float u = r.f(), y = u * x.h, rad = 0.5f + u * u * 4.5f, a = r.r(0, 6.283f);
            V3 p = x.c + V3(cosf(a) * rad, y, sinf(a) * rad), tang(-sinf(a), 0, cosf(a));
            V3 col = V3(0.72f, 0.58f, 0.40f) * r.r(0.8f, 1.05f);
            spawn(p, tang * (5 + 7 * u) + V3(0, 2.0f + 2.0f * u, 0) + x.v, r.r(1.2f, 2.2f), 0.8f + 1.8f * u, 1.0f, col, 0.42f * fade, 0, 0);
        }
        if (r.f() < 6 * dt * fade) { float a = r.r(0, 6.283f); spawn(x.c + V3(cosf(a) * 2.5f, 0.3f, sinf(a) * 2.5f), V3(-sinf(a), 0.3f, cosf(a)) * 6 + x.v, 2.5f, 2.5f, 1.5f, V3(0.66f, 0.53f, 0.37f), 0.28f * fade, 0, 0); }   // (a skirt of dust round its foot)
    }
}

}  // namespace dust
