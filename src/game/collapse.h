// collapse.h - buildings that come down: hit by a rocket aimed at them, or on an event's cue (events.h). Included by
// game.cpp after events.h.
//
// The world's meshes are never rebuilt (a city is seconds of work on the 360). Instead the world's vertex shaders flatten
// whatever stands on a fallen building's lot onto its ground (uHide0-3: up to four a race), and in its place a block
// the building's size and colour sinks into the ground over a few seconds, in a cloud of dust, throwing out debris;
// rubble is left on the lot, and the building's collision boxes shrink to the rubble. All from the event's time and
// the lot, so the same in every game.
#pragma once
static bool crumbleStart(int k, const MB& rubble); static bool crumbleDrawn(int k); static bool crumbleOn(int k); static void crumbleDraw(int k, Prog& p, const M4* VP); static void clearCells(V3 p, float r); static void fellStuff(int lot, bool pieces);   // (6.9 crumble.h: in pieces, on a PC)
namespace fall {

#if defined(FCF_GLES)
static const int MAXFALL = 4;   // (the shaders take four)
#else
static const int MAXFALL = 255;   // 6.9.7 (the user: "It's a bit silly not being able to down buildings all of a sudden"): as many as there are rockets for
#endif
static const int CUES = 4;   // (what a track's events and its Wardens bring down by themselves is still four a race)
static const float SINK = 3.4f, DUST = 4.5f;   // seconds to sink; seconds the dust keeps coming
struct Fall { int lot = -1; float t0 = 0; float lastDust = 0; };
// 7.0.3 (the user: "all buildings need to collapse as their own building type") what each is made of (world.h MK_) says how it goes: what is seen inside a
// broken edge and how thick; pieces to the usual number, and how long to how high (over 1: boards; under: tall sheets); how far it leans; how
// high up it breaks away; the share that comes off early, and when; how hard it is thrown out; what the air does to it; the loose bits (0 lumps,
// 1 bricks, 2 slivers of glass, 3 splinters, 4 sheets, 5 clods), how big, from how high up (0: its foot, 1: all the way); its dust, and how much; its two noises
struct Made { const char* name; V3 core; float edge, pieces, across, lean0, lean1, crush0, crush1, early, e0, e1, push, air; int bit; float size, from; V3 dust; float dusty; int s0, s1; };
static const Made MADE[World::MK_N] = {
    { "concrete", V3(0.42f, 0.40f, 0.37f), 0.13f, 1.00f, 1.0f, 0.06f, 0.17f, 0.4f, 3.6f, 0.16f, 0.15f, 2.2f, 1.0f, 0.05f, 0, 1.0f, 0.0f, V3(0.56f, 0.52f, 0.47f), 1.0f, ws::ROCK, ws::THUMP },
    { "brick",    V3(0.46f, 0.21f, 0.14f), 0.11f, 1.35f, 1.3f, 0.03f, 0.10f, 0.5f, 6.5f, 0.38f, 0.10f, 1.9f, 1.5f, 0.05f, 1, 0.55f, 0.6f, V3(0.58f, 0.49f, 0.42f), 1.0f, ws::ROCK, ws::HIT_HARD },
    { "glass",    V3(0.30f, 0.33f, 0.36f), 0.05f, 1.10f, 0.45f, 0.02f, 0.08f, 0.3f, 2.4f, 0.55f, 0.05f, 1.6f, 1.7f, 0.15f, 2, 1.0f, 1.0f, V3(0.62f, 0.66f, 0.70f), 0.5f, ws::HIT_GLASS, ws::CRASH },
    { "stone",    V3(0.60f, 0.54f, 0.44f), 0.24f, 0.55f, 1.0f, 0.20f, 0.36f, 0.5f, 2.6f, 0.10f, 0.30f, 1.6f, 0.7f, 0.02f, 0, 1.5f, 0.3f, V3(0.64f, 0.59f, 0.50f), 0.9f, ws::THUMP, ws::ROCK },
    { "timber",   V3(0.60f, 0.43f, 0.25f), 0.04f, 1.20f, 3.2f, 0.30f, 0.55f, 0.3f, 2.2f, 0.26f, 0.20f, 1.5f, 1.2f, 0.25f, 3, 1.0f, 0.8f, V3(0.55f, 0.47f, 0.36f), 0.35f, ws::HIT_WOOD, ws::CRASH },
    { "iron",     V3(0.36f, 0.27f, 0.21f), 0.02f, 0.50f, 0.35f, 0.05f, 0.22f, 0.2f, 1.6f, 0.45f, 0.10f, 1.3f, 1.1f, 0.40f, 4, 1.0f, 0.9f, V3(0.45f, 0.40f, 0.36f), 0.3f, ws::HIT_METAL, ws::CRASH },
    { "earth",    V3(0.58f, 0.43f, 0.29f), 0.28f, 1.40f, 0.9f, 0.00f, 0.05f, 0.8f, 7.0f, 0.22f, 0.05f, 1.2f, 0.4f, 0.03f, 5, 1.2f, 0.4f, V3(0.70f, 0.55f, 0.38f), 1.5f, ws::HIT_DIRT, ws::THUMP } };
static const Made& madeOf(const World::Lot& l) { return MADE[std::max(0, std::min((int)World::MK_N - 1, l.made))]; }
static V3 coreOf(const World::Lot& l) { return l.made == World::MK_BRICK ? l.col * 0.65f + MADE[World::MK_BRICK].core * 0.35f : l.made == World::MK_STONE ? l.col * 0.55f + MADE[World::MK_STONE].core * 0.45f : l.made == World::MK_EARTH ? l.col * 0.5f + MADE[World::MK_EARTH].core * 0.5f : madeOf(l).core; }
static Fall f[MAXFALL]; static int n = 0;
static Mesh block[MAXFALL], rubble[MAXFALL];
static std::vector<std::pair<int, int>> keepHull; static int hits[2048]; static int rocketsIn = 0;   // (6.9 which boxes had rooms; rockets each building has taken)
static std::vector<std::pair<int, float>> keepTop;   // collision boxes cut down, and their old tops (put back at a race start)
static float now = 0;   // 6.9.6 its own clock (tumbleStep): the race's stands still in a battle royale, where no rubble was ever drawn, and hardly any dust
static int fallenTotal = 0;                          // test metric

// a point in a lot's own frame (3.6.10.71 lots turn with their buildings): x along its front, z away from the road
static void inLot(const World::Lot& l, float x, float z, float& lx, float& lz) { float c = cosf(l.ang), s = sinf(l.ang), dx = x - l.x, dz = z - l.z; lx = c * dx - s * dz; lz = s * dx + c * dz; }
static V3 fromLot(const World::Lot& l, float lx, float lz) { float c = cosf(l.ang), s = sinf(l.ang); return V3(l.x + c * lx + s * lz, 0, l.z - s * lx + c * lz); }
// the building under a point (its lot, 2.5 m of pavement round it), or the nearest within 14 m
static int lotAt(V3 at) {
    int best = -1; float bd = 14;
    for (int i = 0; i < (int)W.lots.size(); i++) {
        const World::Lot& l = W.lots[i]; float ax, az; inLot(l, at.x, at.z, ax, az); float ox = std::max(fabsf(ax) - l.hx, 0.0f), oz = std::max(fabsf(az) - l.hz, 0.0f), d = sqrtf(ox * ox + oz * oz);
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}
static bool fallen(int lot) { for (int k = 0; k < n; k++) if (f[k].lot == lot) return true; return false; }
// 6.9.6 what was in or on a building that is down: is this point (its height too) in that lot, or in any
static bool over(int lot, V3 p, float pad = 0.6f) { if (lot < 0 || lot >= (int)W.lots.size()) return false; const World::Lot& l = W.lots[lot]; const float R = l.hx + l.hz + pad; if (fabsf(p.x - l.x) > R || fabsf(p.z - l.z) > R) return false; float x, z; inLot(l, p.x, p.z, x, z); return fabsf(x) < l.hx + pad && fabsf(z) < l.hz + pad && p.y > l.gy - 3 && p.y < l.top + 4; }
static bool gone(V3 p) { for (int k = 0; k < n; k++) if (over(f[k].lot, p)) return true; return false; }
// 6.9.6 (the user: "Players need to be warned that collapse is imminent") hit for the last time, it stands a few seconds yet, and says so (crumble.h doomStep)
struct Doomed { int lot; float t; int by; float puff = 0; int said = -1; }; static std::vector<Doomed> doomed; static int warned = 0;
static float& WARN = cv::f("collapse_warning", 4.0f, 0, 20, "seconds a building groans and shakes before it comes down to rockets");
static bool going(int lot) { for (const Doomed& d : doomed) if (d.lot == lot) return true; return false; }
static int cued = 0; static int spare() { return MAXFALL - n - (int)doomed.size(); } static int spareCues() { return std::min(spare(), CUES - cued); }   // (2.9.9.15 collapses still to come this race)

static void reset() {
    for (auto& kt : keepTop) if (kt.first < (int)W.boxes.size()) W.boxes[kt.first].top = kt.second;
    for (auto& kh : keepHull) if (kh.first < (int)W.hullAt.size()) W.hullAt[kh.first] = kh.second; keepHull.clear(); memset(hits, 0, sizeof hits); rocketsIn = 0;
    keepTop.clear(); n = 0; fallenTotal = 0; doomed.clear(); warned = cued = 0;
}
static float rubbleH(const World::Lot& l) { return std::min(5.0f, 1.5f + (l.top - l.gy) * 0.08f); }

static bool collapse(V3 at, bool rockets) {
    int li = lotAt(at); if (li < 0 || fallen(li) || n >= MAXFALL || (!rockets && cued >= CUES)) return false; if (!rockets) cued++;
    const World::Lot& l = W.lots[li]; Fall& c = f[n]; c.lot = li; c.t0 = now; c.lastDust = -1; fallenTotal++;
    if (getenv("FCF_TRACE")) fprintf(stderr, "collapse: lot %d (%.0f %.0f, %.0f m) at raceT %.2f\n", li, l.x, l.z, l.top - l.gy, raceT);
    float h = l.top - l.gy, rh = rubbleH(l);
    MB r; if (!g_noGL || getenv("FCF_DEBRIS")) {
        MB m; m.box(l.x, l.z, l.hx, l.hz, l.ang, l.gy - 2, l.top, l.col, 2, l.col * 0.8f, 3); block[n].upload(m);   // (wall material: its windows)
        unsigned s = (unsigned)li * 2654435761u; auto rnd = [&]() { s = s * 1664525u + 1013904223u; return (s >> 8) / 16777216.0f; };
        const V3 con = coreOf(l);
        for (int k = 0; k < 16; k++) {   // a heap: slabs and blocks, highest in the middle
            float u = rnd() * 2 - 1, v = rnd() * 2 - 1; V3 at = fromLot(l, u * l.hx * 0.85f, v * l.hz * 0.85f); float cx = at.x, cz = at.z, mid = 1 - 0.6f * std::max(fabsf(u), fabsf(v));
            float sx = 1.2f + rnd() * 3.2f, sz = 1.2f + rnd() * 3.2f, top = l.gy + rh * mid * (0.5f + 0.6f * rnd());
            {   // 6.9.4 a mound of broken stuff: five to eight sides, sloping, its top uneven (they had been boxes)
                const int sides = 5 + (int)(rnd() * 3.99f); const float turn = rnd() * 6.28f, y0 = l.gy - 0.5f; const V3 col = (k % 3 ? con : l.col) * (0.6f + 0.35f * rnd()); V3 lo[8], hi[8], mid(cx + (rnd() - 0.5f) * sx * 0.4f, top + 0.12f * (top - l.gy), cz + (rnd() - 0.5f) * sz * 0.4f);
                for (int q = 0; q < sides; q++) { const float a = turn - 6.2832f * (q + 0.35f * (rnd() - 0.5f)) / sides, w = 0.8f + 0.45f * rnd(), in = 0.35f + 0.4f * rnd(); lo[q] = V3(cx + cosf(a) * sx * w * 1.35f, y0, cz + sinf(a) * sz * w * 1.35f); hi[q] = V3(cx + cosf(a) * sx * w * in * 1.2f, l.gy + (top - l.gy) * (0.65f + 0.35f * rnd()), cz + sinf(a) * sz * w * in * 1.2f); }
                for (int q = 0; q < sides; q++) { const int e = (q + 1) % sides; const V3 sh = col * (0.75f + 0.25f * rnd()); r.tri(lo[q], hi[q], hi[e], sh, 3); r.tri(lo[q], hi[e], lo[e], sh * 0.92f, 3); r.tri(hi[q], mid, hi[e], col, 3); } }
        }
        rubble[n].upload(r);
    }
    const int me0 = n; n++;
    for (int i = 0; i < (int)W.boxes.size(); i++) {   // what stood on the lot is now as high as the rubble
        Box& b = W.boxes[i]; float bx, bz; inLot(l, b.cx, b.cz, bx, bz); if (fabsf(bx) > l.hx + 0.5f || fabsf(bz) > l.hz + 0.5f || b.top <= l.gy + rh) continue;
        keepTop.push_back({ i, b.top }); b.top = l.gy + rh; if (i < (int)W.hullAt.size() && W.hullAt[i] >= 0) { keepHull.push_back({ i, W.hullAt[i] }); W.hullAt[i] = -1; }   // (6.9 and its rooms with it: they were still there to walk in)
    }
    clearCells(V3(l.x, l.gy, l.z), 0); const bool bits = crumbleStart(me0, r); fellStuff(li, bits);   // (6.9.6 and what was in it)
    blast(V3(l.x, l.gy + h * 0.3f, l.z), V3(), nearK(V3(l.x, l.gy, l.z)) * 1.2f); shake = std::max(shake, 0.6f * nearK(V3(l.x, l.gy, l.z)));
    tone(55, 2.8f, 0.9f * nearK(V3(l.x, l.gy, l.z)), 0, -25);   // a long low rumble
    for (int k = 0; k < 14 && !bits; k++) {   // slabs thrown out from the base
        float a = k * 2.39996f; V3 o(cosf(a), 0, sinf(a));
        debris.push_back({ V3(l.x + o.x * l.hx, l.gy + 2 + (k % 4) * 3, l.z + o.z * l.hz), o * (4 + (k % 5)) + V3(0, 3 + (k % 3), 0), V3(0, a, 0), V3((k % 3) - 1.0f, 2, (k % 2) * 2 - 1.0f),
                           V3(0.9f + (k % 3) * 0.5f, 0.25f + (k % 2) * 0.2f, 0.7f + (k % 4) * 0.4f), 2, false });
    }
    return true;
}

// 6.9 (the user: "several rockets need to bring down buildings") yours too: each rocket into a building counts, the last brings it down
static int& TO_FELL = cv::i("rockets_to_fell", 4, 0, 50, "rockets a building takes before it comes down (0: it never does)");
static bool struck(V3 p, int by) {   // true: that was the last it could take
    if (TO_FELL <= 0 || W.space || q2Deep(p)) return false; int best = -1; float bd = 1.8f; for (int i = 0; i < (int)W.lots.size() && i < 2048; i++) { const World::Lot& l = W.lots[i]; if (fabsf(p.x - l.x) > 60 || fabsf(p.z - l.z) > 60 || p.y > l.top + 2) continue; float ax, az; inLot(l, p.x, p.z, ax, az); const float ox = std::max(fabsf(ax) - l.hx, 0.0f), oz = std::max(fabsf(az) - l.hz, 0.0f), d = sqrtf(ox * ox + oz * oz); if (d < bd) { bd = d; best = i; } }
    if (best < 0 || fallen(best) || going(best) || W.lots[best].top - W.lots[best].gy < 5) return false; rocketsIn++; if (spare() <= 0) return false;   /* (6.9.6 as many are down as can be: it had still said one more would do it) */ if (++hits[best] < TO_FELL) { if (hits[best] == TO_FELL - 1) say("ONE MORE WILL BRING IT DOWN", SAY_GOOD, 1.8f); return false; }
    doomed.push_back({ best, WARN, by }); warned++; return true;
}
// the sinking: how far down the block has gone, and how far it leans, t seconds in
static float sunk(float t) { float u = clampf(t / SINK, 0, 1); return u * u * (1.4f - 0.4f * u); }
static void step(float dt) {
    (void)dt;
    for (int k = 0; k < n; k++) {
        Fall& c = f[k]; const World::Lot& l = W.lots[c.lot]; float t = now - c.t0; if (t > DUST || g_noGL) continue;
        const float every = 0.10f, big = 1.55f; const Made& M = madeOf(l); const int m = std::max(1, (int)((4 * optMist * 0.01f + 1) * M.dusty + 0.5f));   // (6.9.4 a third as many, bigger: there had been 900 on screen at once)
        if (t - c.lastDust < every) continue; c.lastDust = t;
        float h = (l.top - l.gy) * (1 - sunk(t));   // dust boils up round the base and out of the top as it goes down
        for (int i = 0; i < m && parts.size() < 5200; i++) {
            float a = (t * 37 + i) * 2.39996f; V3 o(cosf(a), 0, sinf(a)); const bool high = i % 4 == 0; float e = high ? h : 0.8f + (i % 3) * 0.7f;
            // (6.9.4 most of it rolls out along the ground from the foot, as it does; the rest hangs about the top as that comes down)
            spawn(V3(l.x + o.x * (l.hx + 1), l.gy + e, l.z + o.z * (l.hz + 1)), high ? o * (1.5f + (i % 3)) + V3(0, 1.2f, 0) : o * (6.0f + (i % 5) * 1.3f) + V3(0, 0.5f, 0), 4.0f + (i % 4) * 0.7f, (1.9f + (i % 3) * 0.7f) * big, 2.6f,
                  M.dust * (0.88f + 0.05f * (i % 4)), (high ? 0.40f : 0.62f) * std::min(1.0f, 0.55f + 0.45f * M.dusty), 0, 0.18f);
        }
    }
}

// the shaders' uniforms: every program that draws the world sets them (scene.h setCommon, and both depth passes)
static bool isDown(int k) { return !(crumbleOn(k) && !crumbleDrawn(k)); }   // (not while it is being cracked: the building itself still stands)
#if defined(FCF_GLES)
static void setHide(Prog& p) {
    if (!p.has("uHideN")) return;
    p.f1("uHideN", (float)n); float gy[4] = { 0, 0, 0, 0 }, an[4] = { 0, 0, 0, 0 };
    static const char* NM[4] = { "uHide0", "uHide1", "uHide2", "uHide3" };
    for (int k = 0; k < MAXFALL; k++) {
        if (k < n && !(crumbleOn(k) && !crumbleDrawn(k))) { const World::Lot& l = W.lots[f[k].lot]; p.v4(NM[k], l.x, l.z, l.hx + 1.0f, l.hz + 2.5f); gy[k] = l.gy; an[k] = l.ang; }   // (3.6.10.71 1 m to the sides, where the next one stands 2 m off; 2.5 m front and back for steps and porches)
        else p.v4(NM[k], 0, 0, 0, 0);
    }
    p.v4("uHideY", gy[0], gy[1], gy[2], gy[3]);
    if (p.has("uHideA")) p.v4("uHideA", an[0], an[1], an[2], an[3]);
}
#else
static gfx::Tex hideMap = 0, hideTab = 0; static std::vector<int> hidden; static int hideMade = 0;
static void setHide(Prog& p) {
    if (!p.has("uHideN")) return; static std::vector<int> want; want.clear(); for (int k = 0; k < n; k++) if (isDown(k)) want.push_back(f[k].lot); p.f1("uHideN", want.empty() ? 0.0f : 1.0f); if (want.empty()) return;
    static int gen = -1; if (want != hidden || gen != W.gen || !hideMap) { hidden = want; gen = W.gen; hideMade++; static std::vector<uint8_t> m; m.assign(512 * 512 * 4, 0); std::vector<float> t(256 * 8, 0.0f);
        for (int k = 0; k < (int)want.size(); k++) { const World::Lot& l = W.lots[want[k]]; const float hx = l.hx + 1.0f, hz = l.hz + 2.5f, c = cosf(l.ang), q = sinf(l.ang), ex = fabsf(c) * hx + fabsf(q) * hz, ez = fabsf(q) * hx + fabsf(c) * hz;   // (3.6.10.71 1 m to the sides, where the next one stands 2 m off; 2.5 m front and back for steps and porches)
            float *a = &t[(size_t)k * 4], *b = &t[(size_t)(256 + k) * 4]; a[0] = l.x; a[1] = l.z; a[2] = hx; a[3] = hz; b[0] = l.gy; b[1] = c; b[2] = q;
            for (int z = std::max(0, (int)floorf((l.z - ez) / 4) + 256); z <= std::min(511, (int)floorf((l.z + ez) / 4) + 256); z++) for (int x = std::max(0, (int)floorf((l.x - ex) / 4) + 256); x <= std::min(511, (int)floorf((l.x + ex) / 4) + 256); x++) { uint8_t* g = &m[((size_t)z * 512 + x) * 4]; for (int i = 0; i < 4; i++) if (!g[i]) { g[i] = (uint8_t)(k + 1); break; } } }
        gfx::Sampler sm; sm.linear = false; gfx::tex2D(hideMap, gfx::RGBA8, 512, 512, m.data(), sm); gfx::tex2D(hideTab, gfx::RGBA32F, 256, 2, t.data(), sm); }
    gfx::bind(18, hideMap); gfx::bind(19, hideTab);
}
#endif
// 3.7.1 the same for the ray tracer (rt.h setHide): 6 x 4 floats (the four boxes, their grounds, their turns); how many
static bool isTower(int k) {   // (6.9.8 a building with rooms is let out of the ray tracer when it is down, scene.h tws::down: no ray need look past it)
    static int at[MAXFALL], lot[MAXFALL], gen = -1; if (gen != W.gen) { gen = W.gen; for (int& i : lot) i = -1; } if (lot[k] == f[k].lot) return at[k]; lot[k] = f[k].lot; at[k] = 0; const World::Lot& l = W.lots[f[k].lot];
    for (const World::Tower& t : W.twrs) { const V3 c = t.O - t.n * (t.D * 0.5f); if (fabsf(c.x - l.x) < 0.5f && fabsf(c.z - l.z) < 0.5f) { at[k] = 1; break; } } return at[k]; }
static int hideFloats(float* o) {   // (6.9.7 the four nearest you: towers are not drawn for it once down, so few need it)
    for (int i = 0; i < 24; i++) o[i] = 0; std::vector<std::pair<float, int>> q; for (int k = 0; k < n; k++) if (isDown(k) && !isTower(k)) { const World::Lot& l = W.lots[f[k].lot]; q.push_back({ hypotf(l.x - camPos.x, l.z - camPos.z), f[k].lot }); } std::sort(q.begin(), q.end()); const int m = std::min((int)q.size(), 4);
    for (int k = 0; k < m; k++) { const World::Lot& l = W.lots[q[k].second]; o[k * 4] = l.x; o[k * 4 + 1] = l.z; o[k * 4 + 2] = l.hx + 1.0f; o[k * 4 + 3] = l.hz + 2.5f; o[16 + k] = l.gy; o[20 + k] = l.ang; }
    return m;
}
// the sinking blocks and the rubble, drawn with the world's programs (blocks are wall material, rubble plain)
static void draw(Prog& walls, Prog& plain, const M4* VP = nullptr) {
    if (!n) return;
    walls.use(); walls.f1("uHideN", 0);   // (they stand on the hidden lots themselves)
    for (int k = 0; k < n; k++) {
        const World::Lot& l = W.lots[f[k].lot]; float t = now - f[k].t0; if (crumbleDrawn(k)) { crumbleDraw(k, walls, VP); continue; } if (crumbleOn(k)) continue;   // (being cracked: the building itself still stands. 6.9.6 (the user: "bring down the building without switching to the curtains etc"): a plain one had been put in its place)
        if (t > SINK + 0.2f) continue;
        float down = (l.top - l.gy + 2.5f) * sunk(t), lean = 0.06f * sinf(f[k].lot * 1.7f) * sunk(t);
        walls.m4("uModel", mul(translate(V3(l.x, l.gy - down, l.z)), mul(rotZ(lean), translate(V3(-l.x, -l.gy, -l.z))))); block[k].draw();
    }
    walls.m4("uModel", ident()); setHide(walls); plain.use(); plain.f1("uHideN", 0);
    for (int k = 0; k < n; k++) { float t = now - f[k].t0; if (t > (crumbleOn(k) ? 1.4f : 0.6f)) { plain.m4("uModel", ident()); rubble[k].draw(); } }
    plain.m4("uModel", ident()); setHide(plain);
}
}  // namespace fall
