// scene.h - drawing the 3D scene: cars, wreckage, fish, the world cells, grass, drawScene().
// Part of game.cpp, which includes it at this point: one translation unit, so this uses whatever is declared
// above its #include there, and what follows the #include can use what is declared here.
#pragma once
// ------------------------------------------------------------------ rendering
static bool envPass = false;
static bool showAI();
static bool yourLights() { return !player.dead && !carHidden; }   // 6.2.3 (the user: "there is random headlights from an invisible car on track"): a car that is not there shines none. Watching a showdown, yours is hidden, and its beams stayed on in the ring
namespace city { static void drawRival(Prog& p, bool lit); }
// 3.6.10.22 wet roads mirror the world: last frame's picture and depth (the copy the sea's refraction uses), and the
// view it was taken with. ssrHave: there is one from the frame before; ssrPass: this pass is the main picture
static M4 ssrVP, ssrVPnext; static bool ssrHave = false, ssrCopied = false, ssrPass = false;
static bool g_noCarTess = false, carTessPass = false; static int carTessDrawn = 0;   // --nocartess: the cars as their meshes are (to compare); this pass tessellates them; how many were (tests)
static bool g_noSSR = false;     // --nossr: the sea and wet roads mirror only the sky (to compare)
static bool g_noWallTex = false; // --nowalltex: 3.8.3 the walls' patterns worked out by the shader, not their textures (to compare)
static bool g_noWalls = false;   // --nowalls: HIGH with the plain walls (to compare)
static bool underSea = false, underSeaSeen = false;   // 3.6.10.20 this pass is seen from under the sea (drawSceneBody); the last main picture was
#ifdef FCF_RT
// 3.7 what the ray tracer lights with this frame: the street lamps, the neon, your headlights and the other cars',
// as the shaders had them (nightLights, headlights; the same colours and strengths), the nearest that matter most; and
// the sun's and sky's light, for the bounce
static float& RT_LAMP = cv::f("rt_bunker_lamps", 3.2f, 0, 10, "ray tracing: how bright the bunkers' lamps are", cv::LOOK);
static void rtFeed(V3 cam) {
    const TrackDef& d = *W.def; const WxDef& w = wx(); float night = d.night;
    float lum = (d.skyHor.x + d.skyHor.y + d.skyHor.z) / 3; V3 grey(lum * 0.85f, lum * 0.88f, lum * 0.95f);
    V3 skyT = d.skyTop * (1 - w.grey) + grey * (w.grey * 0.85f), skyH = d.skyHor * (1 - w.grey) + grey * w.grey;
    rt::setSky(d.sunCol * w.sun * (1 - 0.35f * w.grey), skyT * 0.6f + skyH * 0.35f + V3(0.05f, 0.045f, 0.04f));
    struct L { float v[12]; float score; }; std::vector<L> ls;
    auto add = [&](V3 p, float range, V3 c, float kind, V3 aim, float cone, float strength) {
        float d2 = dot(p - cam, p - cam); if (d2 > 160.0f * 160.0f) return;
        L l = { { p.x, p.y, p.z, range, c.x, c.y, c.z, kind, aim.x, aim.y, aim.z, cone }, strength / (d2 + 400.0f) }; ls.push_back(l); };
    if (night > 0.5f) {
        const float A = World::GRID0 + 3.6f + World::GRID * 0.5f;   // (scene.h uLampA; shaders.h lampAt)
        for (int j = 0; j < 49; j++) for (int i = 0; i < 49; i++) { size_t k = (size_t)j * 49 + i; if (k >= W.lampY.size() || std::isnan(W.lampY[k])) continue;
            add(V3(A + 27.0f * i - 0.45f, W.lampY[k] + 5.05f, A + 27.0f * j - 0.45f), 40, V3(0.85f, 0.92f, 1.0f), 0, V3(0, -1, 0), 0, 3); }
        for (size_t i = 0; i + 5 < W.neon.size(); i += 6) add(V3(W.neon[i], W.neon[i + 1], W.neon[i + 2]), 25, V3(W.neon[i + 3], W.neon[i + 4], W.neon[i + 5]), 2, V3(0, 0, 0), 0, 1);
        int idx[NAI]; int n = 0; for (int k = 0; k < NAI; k++) if (!ai[k].dead && !ai[k].sunk) idx[n++] = k;
        for (int s = 0; s < n && showAI(); s++) { const Car& c = ai[idx[s]]; V3 f(sinf(c.yaw), 0, cosf(c.yaw));
            add(c.pos + V3(0, 0.75f, 0) + f * 2.4f, 80, V3(1.0f, 0.93f, 0.78f), 1, norm(f + V3(0, -0.07f, 0)), 0.80f, 4); }   // (2.4 m ahead: out of the car's own body)
        if (yourLights()) { V3 hf(sinf(player.yaw), 0, cosf(player.yaw));
            add(player.pos + V3(0, 0.75f, 0) + hf * 2.4f, 80, V3(1.0f, 0.93f, 0.78f) * night, 1, norm(hf + V3(0, -0.07f + sinf(player.pitch), 0)), 0.78f, 20); }
    }
    for (const Fighter& f : fighters) if (f.on && lz::burning(f)) { const float u = f.burnT / lz::BURN; add(lz::heart(f), 6 + 16 * u, lz::COL[f.burnC] * (0.6f + 2.4f * u), 0, V3(0, -1, 0), 0, 30); }   // (6.2 a chest alight, on what is round it)
    // 6.7 (the user: "can we ray trace the bsp lighting as well ?") in a level under the ground: its own lamps, the nearest 64 (the last few fading, so none pops), and no sun or sky
    const bool under = q2Deep(cam) && q2::loaded; rt::setDeep(under); if (under) { std::vector<L> keep; for (const L& l : ls) if (l.v[1] < -1500) keep.push_back(l); ls.swap(keep); rt::setSky(V3(), V3(0.010f, 0.008f, 0.007f));
        std::vector<std::pair<float, V3>> q; for (const V3& p : q2::lampAt) { const float d = len(p - cam); if (d < 60) q.push_back({ d, p }); } std::sort(q.begin(), q.end(), [](const std::pair<float, V3>& a, const std::pair<float, V3>& b) { return a.first < b.first; }); const size_t room = 64 - std::min<size_t>(ls.size(), 24); const float edge = q.size() > room ? q[room].first : 64.0f;
        for (size_t i = 0; i < q.size() && i < room; i++) add(q[i].second, 15, V3(1.0f, 0.60f, 0.34f) * (RT_LAMP * clampf((edge - q[i].first) / 4, 0, 1)), 2, V3(), 0, 1); }
    std::sort(ls.begin(), ls.end(), [](const L& a, const L& b) { return a.score > b.score; });
    std::vector<float> flat; for (size_t i = 0; i < ls.size() && i < 64; i++) flat.insert(flat.end(), ls[i].v, ls[i].v + 12);
    rt::setLights(flat.data(), (int)(flat.size() / 12)); rtLightsN = (int)(flat.size() / 12);
    rt::setNight(night > 0.5f || under);
    rt::setSea(!under && !W.space && W.water.n > 0, tideNow(T));   // (3.7.1 the refraction's sea level)
}
#endif
// 4.0 indoors: the rooms nearest the camera and the lamps inside them, for shaders.h's indoorK and indoorLight
static int g_zoneN = 0, g_ilN = 0; static float g_zone[8][12], g_il[8][7], g_camIn = 0; static int g_zoneGen = -1; static V3 g_zoneCam(1e9f, 0, 0); static size_t g_zoneNeon = 0;   // (g_il: x y z range r g b)
// 4.4 light probes in the rooms (the user: bounce light, Medium and High). Each room near the camera has four probes, two
// across by two deep at head height; each holds what it sees in six directions (an ambient cube): the room's lamps'
// light bounced once off its floor, walls and ceiling (rgb), and how much of the sky shows through its front (a). Worked
// out here by casting rays round the room's box whenever the rooms or their lamps change, then lit in the shaders
// (shaders.h probeAt) between the four by where the point is and which way it faces. The ray tracer's own bounce, on
// High, takes over from them.
static float g_probe[8 * 4 * 6 * 4]; static int g_probeN = 0; static bool g_noProbes = false;   // (--noprobes: to compare)
static void bakeProbes() {
    g_probeN = g_zoneN; static const V3 DIR[6] = { V3(1, 0, 0), V3(-1, 0, 0), V3(0, 1, 0), V3(0, -1, 0), V3(0, 0, 1), V3(0, 0, -1) };
    uint32_t rs = 0x9e3779b9u; auto rnd = [&]() { rs = rs * 1664525u + 1013904223u; return (rs >> 8) / 16777216.0f; };
    for (int z = 0; z < g_zoneN; z++) { const float* Z = g_zone[z]; const V3 c(Z[0], 0, Z[2]), al(Z[7], 0, Z[8]), in(Z[9], 0, Z[10]); const float hw = Z[3], hd = Z[4], fy = Z[5], cy = Z[6];
        std::vector<const float*> lamps; for (size_t i = 0; i + 5 < W.neon.size(); i += 6) { V3 lp(W.neon[i], W.neon[i + 1], W.neon[i + 2]); if (inZone(Z, lp, 0.05f)) lamps.push_back(&W.neon[i]); }
        const bool off = false; (void)off;
        auto lit = [&](V3 p, V3 n) { V3 e(0, 0, 0); for (const float* L : lamps) { V3 d = V3(L[0], L[1], L[2]) - p; float dl = len(d); float a = clampf(1 - dl / 8.0f, 0, 1); a *= a;
            e = e + V3(L[3], L[4], L[5]) * (3.4f * a * (0.35f + 0.65f * std::max(0.0f, dot(n, d * (1 / std::max(dl, 1e-3f)))))); } return e; };
        for (int q = 0; q < 4; q++) { float ls = (q & 1 ? 0.5f : -0.5f) * hw, lt = (q & 2 ? 0.5f : -0.5f) * hd; V3 P0 = c + al * ls + in * lt; P0.y = std::min(fy + 1.3f, (fy + cy) * 0.5f + 0.3f);
            for (int k = 0; k < 6; k++) { V3 dk = DIR[k], t1 = fabsf(dk.y) < 0.9f ? norm(::cross(dk, V3(0, 1, 0))) : V3(1, 0, 0), t2 = ::cross(dk, t1); V3 sum(0, 0, 0); float sky = 0; const int NR = 40;
                for (int r = 0; r < NR; r++) { float u1 = rnd(), u2 = rnd(), rr = sqrtf(u1), ph = 6.2832f * u2; V3 d = norm(t1 * (rr * cosf(ph)) + t2 * (rr * sinf(ph)) + dk * sqrtf(std::max(0.0f, 1 - u1)));   // (cosine-weighted)
                    float ds = dot(d, al), dt = dot(d, in), ps = dot(P0 - c, al), pt = dot(P0 - c, in); float tb = 1e9f; int face = -1;
                    auto hit = [&](float o, float v, float lim, int f) { if (fabsf(v) < 1e-5f) return; float t = ((v > 0 ? lim : -lim) - o) / v; if (t > 0 && t < tb) { tb = t; face = f + (v > 0 ? 0 : 1); } };
                    hit(ps, ds, hw, 0); hit(pt, dt, hd, 2); { float t = d.y > 0 ? (cy - P0.y) / d.y : d.y < 0 ? (fy - P0.y) / d.y : 1e9f; if (t > 0 && t < tb) { tb = t; face = d.y > 0 ? 4 : 5; } }
                    V3 h = P0 + d * tb; if (face == 3 && h.y < fy + 2.4f && rnd() < 0.55f) { sky += 1; continue; }   // (out through the front: its glass or its door, to the sky)
                    V3 n = face == 0 ? al * -1 : face == 1 ? al : face == 2 ? in * -1 : face == 3 ? in : face == 4 ? V3(0, -1, 0) : V3(0, 1, 0);
                    float alb = face == 5 ? 0.35f : face == 4 ? 0.7f : 0.55f; { V3 e = lit(h + n * 0.05f, n) * alb; sum = sum + V3(e.x, e.y * 0.95f, e.z * 0.88f); } }
                float* o = &g_probe[((z * 4 + q) * 6 + k) * 4]; o[0] = sum.x / NR; o[1] = sum.y / NR; o[2] = sum.z / NR; o[3] = sky / NR; } } }
}

static bool heatCone() {   // (6.1 is the IR goggles' cone drawn here? Not on phones)
#ifdef FCF_GLES
    return false;
#else
    return gl4on && camDepFBO;
#endif
}
static uint8_t g_zoneNearDark[8];   // (6.1 which of the rooms the shaders know of are dark)
static bool dayZone(const float* z) { for (const World::Tower& t : W.twrs) { const V3 d = V3(z[0], 0, z[2]) - (t.O - t.n * (t.D * 0.5f)); if (fabsf(d.x) + fabsf(d.z) < 6.5f && fabsf(dot(d, t.a)) < 0.6f && fabsf(dot(d, t.n)) < t.D * 0.5f - 2) return true; } return false; }   // (6.1 a tower's: lit through its windows. One for each of its steps)
static float g_zoneFade[8] = { 1, 1, 1, 1, 1, 1, 1, 1 };
static void pickIndoors(V3 cam) {
    static int lastEpoch = -1; if (g_zoneGen == W.gen && g_zoneNeon == W.neon.size() && len(cam - g_zoneCam) < 0.05f && lastEpoch == g_zoneEpoch) return; lastEpoch = g_zoneEpoch; g_zoneGen = W.gen; g_zoneNeon = W.neon.size(); g_zoneCam = cam; g_zoneN = g_ilN = 0; g_camIn = 0;   // (once a camera place)
#ifndef FCF_GFX_XSDK
    const std::vector<float>& Z = W.zones; std::vector<std::pair<float, int>> near;
    for (size_t i = 0; i + 10 < Z.size(); i += 11) { float d = hypotf(Z[i] - cam.x, Z[i + 2] - cam.z) - std::max(Z[i + 3], Z[i + 4]); if (d < 60) near.push_back({ d + std::max(0.0f, std::max(Z[i + 5] - cam.y - 6, cam.y - Z[i + 6] - 6)), (int)i }); }   // (and by height: a tower's step far overhead is not one of the eight)
    std::sort(near.begin(), near.end()); const float nearCut = near.size() > 8 ? std::min(60.0f, near[8].first) : 60.0f; for (size_t k = 0; k < 8; k++) g_zoneFade[k] = k < near.size() ? smooth(0.0f, 5.0f, nearCut - near[k].first) : 1.0f;   // (6.5 and the rooms)
    static int zIdx[8]; memset(g_zoneNearDark, 0, sizeof g_zoneNearDark); for (size_t k = 0; k < near.size() && g_zoneN < 8; k++) { zIdx[g_zoneN] = near[k].second / 11; g_zoneNearDark[g_zoneN] = zIdx[g_zoneN] < (int)g_zoneDark.size() && g_zoneDark[zIdx[g_zoneN]]; memcpy(g_zone[g_zoneN], &Z[near[k].second], 11 * sizeof(float)); if (inZone(g_zone[g_zoneN], cam, 0.1f)) g_camIn = dayZone(g_zone[g_zoneN]) ? 0.3f : 1.0f; g_zoneN++; }
    std::vector<std::pair<float, int>> lam;
    for (size_t i = 0; i + 5 < W.neon.size(); i += 6) { V3 lp(W.neon[i], W.neon[i + 1], W.neon[i + 2]); float d = len(lp - cam); if (d > 40) continue;
        int in = -1; for (int z = 0; z < g_zoneN && in < 0; z++) if (inZone(g_zone[z], lp, 0.05f)) in = zIdx[z]; if (in >= 0 && !(in < (int)g_zoneOff.size() && g_zoneOff[in]) && !(in < (int)g_zoneDark.size() && g_zoneDark[in])) lam.push_back({ d + 20.0f * smooth(2.0f, 5.0f, fabsf(lp.y - cam.y)), (int)i }); }   // (4.1 not a room whose switch is off)
    std::sort(lam.begin(), lam.end());
    bakeProbes();   // (4.4)
    if (getenv("FCF_DEBUG_INDOOR") && atoi(getenv("FCF_DEBUG_INDOOR")) == 3) for (auto& q : lam) fprintf(stderr, "lamp %.2f %.2f %.2f col %.2f %.2f %.2f\n", W.neon[q.second], W.neon[q.second + 1], W.neon[q.second + 2], W.neon[q.second + 3], W.neon[q.second + 4], W.neon[q.second + 5]);
    if (getenv("FCF_DEBUG_INDOOR")) fprintf(stderr, "indoors: %d rooms near, camera in %d, %zu lamps in them, %zu lights in all (eye %.1f %.1f %.1f)\n", g_zoneN, (int)g_camIn, lam.size(), W.neon.size() / 6, cam.x, cam.y, cam.z);
    // 6.5 (the user: "some lights ... change as well") the eight nearest, and each came and went at full strength: now the last few fade, to nothing by the time another takes their place
    const float lamCut = lam.size() > 8 ? std::min(40.0f, lam[8].first) : 40.0f;
    for (size_t k = 0; k < lam.size() && g_ilN < 8; k++) { const float lk = smooth(0.0f, 5.0f, lamCut - lam[k].first); const float* n = &W.neon[lam[k].second]; float* o = g_il[g_ilN++]; o[0] = n[0]; o[1] = n[1]; o[2] = n[2]; o[3] = 8.0f; o[4] = n[3] * 3.4f * lk; o[5] = n[4] * 3.4f * lk; o[6] = n[5] * 3.4f * lk; }
#endif
}
static float g_darkT[16 * 4]; static int g_darkN = 0;
static void pickDark(V3 cam) {   // 6.9.2 the dark rooms (battle royale) within 250 m, the nearest 16: known from afar too, or they were lit until you came up to them
    static int ep = -1, gen = -1; static V3 at(1e9f, 0, 0); if (ep == g_zoneEpoch && gen == W.gen && len(cam - at) < 4) return; ep = g_zoneEpoch; gen = W.gen; at = cam; g_darkN = 0; if (kit::irK > 0.3f && !heatCone()) return; const std::vector<float>& Z = W.zones; std::vector<std::pair<float, int>> q;
    for (size_t i = 0; i + 10 < Z.size() && i / 11 < g_zoneDark.size(); i += 11) if (g_zoneDark[i / 11]) { const float d = hypotf(Z[i] - cam.x, Z[i + 2] - cam.z); if (d < 250) q.push_back({ d, (int)i }); } std::sort(q.begin(), q.end());
    for (auto& e : q) { if (g_darkN >= 16) break; const float* z = &Z[e.second]; float* o = &g_darkT[g_darkN * 4]; o[0] = z[0]; o[1] = z[2]; o[2] = std::max(z[3], z[4]) + 0.4f; o[3] = (z[5] + z[6]) * 0.5f; bool had = false; for (int k = 0; k < g_darkN; k++) had = had || (fabsf(g_darkT[k * 4] - o[0]) < 1 && fabsf(g_darkT[k * 4 + 1] - o[1]) < 1); if (!had) g_darkN++; }
}
static void setIndoors(Prog& p) {
#ifndef FCF_GFX_XSDK
    if (p.has("uDarkN")) { pickDark(g_zoneCam); p.i1("uDarkN", g_darkN); if (g_darkN) p.v4n("uDarkT", 16, g_darkT); }
    if (g_probeN > 0 && !g_noProbes) p.v4n("uProbe", g_probeN * 24, g_probe); p.f1("uProbesOn", g_probeN > 0 && !g_noProbes ? 1.0f : 0.0f);   // (4.4 the rooms' light probes)
    char nm[24]; p.i1("uZones", g_zoneN); p.i1("uILights", g_ilN); p.f1("uCamIn", getenv("FCF_DEBUG_INDOOR") && atoi(getenv("FCF_DEBUG_INDOOR")) >= 2 && atoi(getenv("FCF_DEBUG_INDOOR")) != 3 ? (float)atoi(getenv("FCF_DEBUG_INDOOR")) : g_camIn);
    for (int i = 0; i < g_zoneN; i++) { const float* z = g_zone[i];
        snprintf(nm, sizeof nm, "uZoneA[%d]", i); p.v4(nm, z[0], z[1], z[2], z[3]); snprintf(nm, sizeof nm, "uZoneB[%d]", i); p.v4(nm, z[4], z[5], z[6], (g_zoneNearDark[i] && !(kit::irK > 0.3f && !heatCone()) ? 2.0f : dayZone(z) ? 1.0f : 0.0f) + 0.4f * (1 - g_zoneFade[i]));   // (0 lamp-lit, 1 lit by the day, 2 dark)
        snprintf(nm, sizeof nm, "uZoneC[%d]", i); p.v4(nm, z[7], z[8], z[9], z[10]); }
    for (int i = 0; i < g_ilN; i++) { const float* l = g_il[i]; snprintf(nm, sizeof nm, "uILP[%d]", i); p.v4(nm, l[0], l[1], l[2], l[3]); snprintf(nm, sizeof nm, "uILC[%d]", i); p.v4(nm, l[4], l[5], l[6], 0); }
#else
    (void)p;
#endif
}
// 4.5.1 (the user: "the glare under the wheels sometimes makes the car look like its off the ground") the cars near the
// camera, for the wet road's reflection: none of the sky under a car (it reflects the car's dark underside)
static float g_carFoot[8 * 4]; static int g_carFootN = 0; static uint64_t g_carFootFrame = ~0ull;
static void pickCarFeet(V3 cam) {
    std::vector<std::pair<float, const Car*>> cs; eachCar([&](const Car& c) { float d = len(c.pos - cam); if (d < 80) cs.push_back({ d, &c }); });
    std::sort(cs.begin(), cs.end(), [](const std::pair<float, const Car*>& a, const std::pair<float, const Car*>& b) { return a.first < b.first; });
    g_carFootN = 0; for (auto& q : cs) { if (g_carFootN >= 8) break; float* o = &g_carFoot[g_carFootN++ * 4]; o[0] = q.second->pos.x; o[1] = q.second->pos.y; o[2] = q.second->pos.z; o[3] = q.second->yaw; }
}
// where the fog lies thickest: at the feet of whoever you see through, or your car. In the plane and falling out of it, on the island
// below. 6.5 (the user: "deploying a chute in fog clears the fog ... the sky looks different as soon as you deploy a chute off the roof")
// a canopy opened off a roof dropped it from the roof to the street in one frame, and the sky, the lights and the walls all cleared at
// once: now it comes down with you, and wherever else it has to move it takes a second or two over it
static float fogFloor() {
    if (deep::outPass) return deep::feetOut;   // (6.6 looking out of the base: where you will be standing out there)
    static float at = 0, lastT = -9; static int who = -2; static uint32_t frame = ~0u; if (frame == (uint32_t)frameNo && T == lastT) return at; frame = (uint32_t)frameNo; const float dt = T - lastT; lastT = T;
    const bool foot = footView(); const int id = foot ? (shdSpectate ? shdWatch : 0) : -1; const Fighter& w = fighters[std::max(id, 0)]; const float feet = foot ? w.pos.y : player.pos.y; float want = feet;
    if (foot && br::air(w.id)) want = std::min(who == id && !br::hidden(id) && at > W.H(w.pos.x, w.pos.z) ? at : std::max(W.H(w.pos.x, w.pos.z), 0.0f), feet);
    if (who != id || dt < 0 || dt > 1 || fabsf(want - at) > 200) at = want; else if (want < at && foot && br::air(w.id)) at = want; else at += (want - at) * (1 - expf(-2.2f * dt)); who = id; return at; }
static bool meadowOn();   // (meadow.h)
static void setCommon(Prog& p, const M4& VP, V3 cam, float hdr) {
    const TrackDef& d = *W.def; const WxDef& w = wx(); p.use(); p.m4("uVP", VP); p.m4("uModel", ident()); if (p.has("uLush")) p.f1("uLush", meadowOn() && !W.desert() && !W.icy() && !W.space ? 1.0f : 0.0f); if (p.has("uHeatOut")) { p.f1("uHeatOut", kit::heatOut ? 1.0f : 0.0f); p.f1("uTemp", kit::ambT); }   // (5.8.1 the heat views: the world's own warmth)
#ifndef FCF_GFX_XSDK
    if (g_carFootFrame != (uint64_t)frameNo) { g_carFootFrame = (uint64_t)frameNo; pickCarFeet(g_zoneEyeSet ? g_zoneEye : cam); }
    p.i1("uCarFeet", g_carFootN); if (g_carFootN) p.v4n("uCarFoot", g_carFootN, g_carFoot);   // (4.5.2 after use(): set before it, they went to the program still bound and left a GL error the ray tracer took for its own, and turned itself off)
#endif
#ifdef FCF_GFX_XSDK
    if (facade::tex) gfx::bind(5, facade::tex); p.i1("uFacade", 5); p.f1("uFacadeOn", facade::tex ? 1.0f : 0.0f);   // (3.6.10.66 the 360: unit 5, the bloom's, free while the world is drawn; its units stop at 9)
#else
    if (facade::tex) gfx::bind(10, facade::tex); p.i1("uFacade", 10); p.f1("uFacadeOn", facade::tex ? 1.0f : 0.0f); p.f1("uWallTex", facade::tex && !g_noWallTex ? 1.0f : 0.0f); p.f1("uIntBase", (float)facade::INT0); pickIndoors(g_zoneEyeSet ? g_zoneEye : cam); setIndoors(p);
    walltex::use(p);   // (5.5.1 the walls' photographs)
#ifndef FCF_GFX_XSDK
    p.f1("uRtBounce", (rt::features() & 2) ? 1.0f : 0.0f);
#endif   // (3.8.3 the walls' textures; --nowalltex the shader's patterns, to compare)
#endif   // (3.6.10.57 the façades; unit 10: none of the world's other samplers, and the post pass's scope picture there is another program)
    float lum = (d.skyHor.x + d.skyHor.y + d.skyHor.z) / 3;
    float bolt = boltFlash * (fmodf(T * 19, 1) < 0.65f ? 1.0f : 0.3f);   // lightning flickers
    V3 grey(lum * 0.85f, lum * 0.88f, lum * 0.95f), sunC = d.sunCol * w.sun + V3(1.0f, 1.0f, 1.1f) * bolt * 3.5f;
    V3 skyT = d.skyTop * (1 - w.grey) + grey * (w.grey * 0.85f), skyH = d.skyHor * (1 - w.grey) + grey * w.grey;
    p.v3("uSunDir", d.sun); p.v3("uSunCol", sunC * (1 - 0.35f * w.grey)); p.v3("uSkyTop", skyT + V3(0.25f, 0.25f, 0.32f) * bolt); p.v3("uSkyHor", skyH + V3(0.25f, 0.25f, 0.32f) * bolt);
    { V3 lc; const bool lv = !deep::outPass && (deep::inPass ? (lc = V3(0.95f, 0.80f, 0.62f), true) : q2light(lc)); if (lv) { p.v3("uSunDir", norm(V3(0.3f, 1, 0.2f))); p.v3("uSunCol", lc * 0.55f); p.v3("uSkyTop", lc * 0.45f); p.v3("uSkyHor", lc * 0.45f); }
#ifndef FCF_GFX_XSDK
      V3 rc; if (const float k = &p == &pCar && !deep::outPass && !deep::inPass ? deep::light(rc) : 0.0f; k > 0) { const V3 s0 = lv ? lc * 0.55f : sunC * (1 - 0.35f * w.grey), a0 = lv ? lc * 0.45f : skyT, h0 = lv ? lc * 0.45f : skyH; p.v3("uSunDir", norm((lv ? norm(V3(0.3f, 1, 0.2f)) : d.sun) * (1 - k) + norm(V3(0.3f, 1, 0.2f)) * k)); p.v3("uSunCol", s0 * (1 - k) + rc * (0.22f * k)); p.v3("uSkyTop", a0 * (1 - k) + rc * (0.34f * k)); p.v3("uSkyHor", h0 * (1 - k) + rc * (0.34f * k)); }   // (6.4 the lift under the hill)
#endif
    }   // (3.9.10 in a Quake 2 level: lit by its light where you stand, not the town's sun and sky)
    p.f1("uWet", w.wet); p.f1("uRain", w.rain); p.f1("uOvercast", w.grey); p.f1("uFogNoise", weather == W_FOG ? 1.0f : w.rain > 0 ? 0.4f : 0.0f); p.f1("uBoltI", bolt); p.v3("uBoltDir", boltDir);
    p.i1("uDetail", 6); if (p.has("uCarTex")) p.i1("uCarTex", 9);
    if (p.has("uBase")) { p.i1("uBase", 11); p.i1("uNrm", 12); p.i1("uMR", 13); }   // (3.4 a HIGH-detail model's textures)
    // fallen buildings: the world's vertex shaders flatten what stood on their lots. Only the town: the car program
    // draws things that move over them (cars, the golden UFO, dolphins, Wardens), and those keep their shape (2.4)
    if (&p == &pCar || &p == &pGlass || &p == &pPart) { if (p.has("uHideN")) p.f1("uHideN", 0); } else fall::setHide(p);
    if (p.has("uKeySt")) {
        if (W.keyStreet.size() == 4) p.v4("uKeySt", W.keyStreet[0], W.keyStreet[1], W.keyStreet[2], W.keyStreet[3]);
        else p.v4("uKeySt", 0, 0, 0, 0);
        if (p.has("uKeyLot")) {
            if (W.keyLot.size() == 4) p.v4("uKeyLot", W.keyLot[0], W.keyLot[1], W.keyLot[2], W.keyLot[3]);
            else p.v4("uKeyLot", 1, 1, 0, 0);
        }
    }
    p.i1("uEnv", 1);
    p.f1("uUseEnv", envPass ? 0.0f : 1.0f);
    p.v3("uEnvPos", player.pos + V3(0, 1.0f, 0)); // the cubemap cannot be read while it is being drawn
    p.v3("uCamPos", cam); p.f1("uTime", T); p.f1("uFogDen", debugTop ? 0.0f : underSea ? 0.014f : d.fogDen * w.fog);
    if (underSea) p.v3("uSkyHor", V3(0.03f, 0.20f, 0.25f));   // (3.6.10.20 under the sea: everything fades into the water's colour within some tens of metres)
    p.f1("uHDR", hdr); p.f1("uBright", vidBright * 0.01f); p.m4("uLightVP", lightVP); p.i1("uShadow", 0);
#ifdef FCF_FAR_SHADOW
    p.i1("uShadowFar", 3); p.m4("uLightVPFar", lightVPFar); p.i1("uFarOn", farOn ? 1 : 0);   // (3.7.1)
#endif
   
#ifdef FCF_RT
    p.f1("uRtLoose", 0); p.i1("uRtVis", RT_UNIT_VIS); p.i1("uRtPos", RT_UNIT_POS); p.i1("uRtLit", RT_UNIT_LIT); p.i1("uRtLights", rtFrameOn && !envPass && rt::features() ? 1 : 0); p.i1("uRtShadows", rtFrameOn && !envPass ? 1 : 0); p.i1("uRtView", envPass ? 0 : rtView); p.f2("uRtScr", rtScrW, rtScrH);   // (3.6.10.73 the cube map keeps the shadow map)
#endif
#ifdef FCF_PERF_NOISE
    p.i1("uNoise", 7);
#endif
    p.f1("uSpace", W.space ? 1.0f : 0.0f);
    if (p.has("uHiMat")) p.f1("uHiMat", detailHigh() && !g_noWalls ? 1.0f : 0.0f);   // (3.6.10.21 walls of brick, stone, concrete and steel)
#if !defined(FCF_GLES) && !defined(FCF_GFX_XSDK) && !defined(__EMSCRIPTEN__)
    if (p.has("uSsrOn")) {   // (the two pictures always have their own units: a sampler left on unit 0 would clash with the shadow map's)
        bool on = ssrPass && !envPass && ssrHave && detailHigh() && refrFBO && !g_noSSR && w.wet > 0.01f && hdr > 0.5f;
        p.f1("uSsrOn", on ? 1.0f : 0.0f); p.i1("uSsrTex", 11); p.i1("uSsrDep", 12);
        if (on) { gfx::bind(11, refrTex); gfx::bind(12, refrDep); p.m4("uSsrVP", ssrVP); }
    }
#endif
    if (p.has("uVol")) {   // 3.5 HIGH: fog in the streets and light in it (needs this frame's shadow map; not in the cube's pass)
        p.f1("uVol", detailHigh() && xsdkPasses >= 2 && !envPass && !debugTop ? 1.0f : 0.0f);
        p.f1("uVolPass", volPass && !envPass ? 1.0f : 0.0f);   // (3.6.10.66 the volumetric pass lights the air instead)
    }
    if (p.has("uFogBase")) p.f1("uFogBase", fogFloor());   // (3.6.10.66 every platform: the fog thins upwards from here)
    if (p.has("uAO")) {   // 3.6 HIGH: where buildings stand, blurred (ambient occlusion); made once a track. 3.9.5 every tier but
        // the 360: its b, the ground map, metres inside the apron 2.5 m round each building's real footprint (FS_WORLD lays
        // the town's ground from it), signed so it can be read between texels and keep a straight edge
        static gfx::Tex aoTex = 0; static unsigned aoGen = ~0u; const bool hi = detailHigh(); const unsigned want = W.gen * 2u + (hi ? 1u : 0u);
        if (aoGen != want && !g_noGL) {
            const int N = 768; std::vector<float> occ(N * N, 0.0f), foot(N * N, 0.0f), tmp(N * N), apr(N * N, -9.0f);
            const float APRON = 2.5f;
            for (const Box& b : W.boxes) {
                if (b.top - b.y0 < 2.5f || b.hx < 1.0f || b.hz < 1.0f) continue;   // (buildings and walls, not posts or kerbs)
                if (b.y0 > W.H(b.cx, b.cz) + 3.0f) continue;   // (3.9.5 nor a rooftop boardwalk)
                if (W.nearShaft(b.cx, b.cz)) continue;   // (6.4 nor a bunker: the hill's own grass runs up to it)
                {   float r = sqrtf(b.hx * b.hx + b.hz * b.hz) + APRON + 9.0f;
                    int i0 = std::max(0, (int)((b.cx - r + HALF) / 2)), i1 = std::min(N - 1, (int)((b.cx + r + HALF) / 2)), j0 = std::max(0, (int)((b.cz - r + HALF) / 2)), j1 = std::min(N - 1, (int)((b.cz + r + HALF) / 2));
                    for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) {
                        float x = i * 2 + 1 - HALF - b.cx, z = j * 2 + 1 - HALF - b.cz, lx = fabsf(x * b.ca - z * b.sa) - b.hx, lz = fabsf(x * b.sa + z * b.ca) - b.hz;
                        float d = sqrtf(std::max(lx, 0.0f) * std::max(lx, 0.0f) + std::max(lz, 0.0f) * std::max(lz, 0.0f)) + std::min(std::max(lx, lz), 0.0f);
                        float& a = apr[j * N + i]; a = std::max(a, std::min(9.0f, APRON - d)); } }
                if (!hi) continue;
                float r = sqrtf(b.hx * b.hx + b.hz * b.hz);
                int i0 = std::max(0, (int)((b.cx - r + HALF) / 2)), i1 = std::min(N - 1, (int)((b.cx + r + HALF) / 2)), j0 = std::max(0, (int)((b.cz - r + HALF) / 2)), j1 = std::min(N - 1, (int)((b.cz + r + HALF) / 2));
                for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) {
                    float x = i * 2 + 1 - HALF - b.cx, z = j * 2 + 1 - HALF - b.cz, lx = x * b.ca - z * b.sa, lz = x * b.sa + z * b.ca;
                    if (fabsf(lx) <= b.hx && fabsf(lz) <= b.hz) { occ[j * N + i] = 1; foot[j * N + i] = b.y0 + 0.6f; }
                }
            }
            auto blur = [&](std::vector<float>& v) {   // two box blurs, 5 texels (10 m) across, along x then z
                for (int pass = 0; pass < 2; pass++) {
                    for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) { float s = 0; for (int k = -2; k <= 2; k++) s += v[j * N + std::min(N - 1, std::max(0, i + k))]; tmp[j * N + i] = s / 5; }
                    for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) { float s = 0; for (int k = -2; k <= 2; k++) s += tmp[std::min(N - 1, std::max(0, j + k)) * N + i]; v[j * N + i] = s / 5; }
                }
            };
            if (hi) { blur(occ); blur(foot); }
            std::vector<float> t(N * N * 4, 0.0f); for (int k = 0; k < N * N; k++) { t[k * 4] = occ[k]; t[k * 4 + 1] = foot[k]; t[k * 4 + 2] = apr[k]; }
            gfx::Sampler sm; gfx::tex2D(aoTex, gfx::RGBA16F, N, N, t.data(), sm); aoGen = want;
        }
        if (!g_noGL) gfx::bind(15, aoTex);
        p.i1("uAO", 15); if (p.has("uGroundOn")) p.f1("uGroundOn", aoTex && aoGen == want ? 1.0f : 0.0f);
    }
    if (p.has("uLamps")) {   // 3.6 HIGH at night: the street lamps (a little table of where they are) and the nearest cars' headlights
        static gfx::Tex lampTex = 0; static unsigned lampGen = ~0u;
        if (lampGen != W.gen && !g_noGL) {
            std::vector<float> t(49 * 49 * 4, 0.0f);
            for (int k = 0; k < 49 * 49 && k < (int)W.lampY.size(); k++) if (!std::isnan(W.lampY[k])) { t[k * 4] = 1; t[k * 4 + 1] = W.lampY[k]; }
            gfx::Sampler sm; sm.linear = false; gfx::tex2D(lampTex, gfx::RGBA16F, 49, 49, t.data(), sm); lampGen = W.gen;
        }
        if (!g_noGL) gfx::bind(14, lampTex);
        p.i1("uLamps", 14); p.f1("uLampA", World::GRID0 + 3.6f + World::GRID * 0.5f);
        int idx[NAI]; int n = 0; for (int k = 0; k < NAI; k++) if (!ai[k].dead && !ai[k].sunk) idx[n++] = k;
        std::sort(idx, idx + n, [&](int a, int b) { return len(ai[a].pos - cam) < len(ai[b].pos - cam); });
        for (int s = 0; s < 4; s++) {
            char nm[16], nd[16]; snprintf(nm, sizeof nm, "uCarL[%d]", s); snprintf(nd, sizeof nd, "uCarLD[%d]", s);
            if (s < n && showAI()) { const Car& c = ai[idx[s]]; V3 f(sinf(c.yaw), 0, cosf(c.yaw)); V3 o = c.pos + V3(0, 0.75f, 0) + f * 1.6f;
                p.v4(nm, o.x, o.y, o.z, 1); p.v3(nd, norm(f + V3(0, -0.07f, 0))); }
            else p.v4(nm, 0, 0, 0, 0);
        }
    }
    p.f1("uNight", d.night); V3 hf(sinf(player.yaw), 0, cosf(player.yaw)); p.v3("uHeadPos", player.pos + V3(0, 0.75f, 0) + hf * 1.6f); p.v3("uHeadDir", norm(hf + V3(0, -0.07f + sinf(player.pitch), 0))); p.f1("uHeadOn", yourLights() ? 1.0f : 0.0f);
}
// the nitro jets: glowing cones from both exhaust tips, flickering in length, added onto what is behind them.
// Drawn with the car shader's glow (mat 3), which every platform draws, the 360 included (where the flame particles
// alone did not read). The particles still fly off behind them
static void drawJets(const Car& c, Prog& p) {
    if (c.boost < 0.25f || c.dead || marine::on()) return; const CarSpec& S = SPECS[c.type];   // (3.8.6 a race on the water: the cars are skis, and a ski has no exhausts to burn (the user: "nitro flames are all wrong over water"))
    gfx::blend(gfx::B_ADD); gfx::depthWrite(false); p.f1("uBrake", 0);
    for (int w = -1; w <= 1; w += 2) {
        float fl = 0.75f + 0.35f * sinf(T * 61.0f + w * 1.7f) * sinf(T * 23.0f + w) + 0.15f * sinf(T * 97.0f);   // flicker
        float ln = (0.9f + 1.3f * c.boost) * fl, wd = 0.75f + 0.45f * c.boost;
        M4 M = mul(mul(translate(c.pos), rotY(c.yaw)), mul(translate(V3(w * 0.42f, 0.50f, -(S.wbR + 0.9f))), scale(wd, wd, ln)));
        p.m4("uModel", M); jetMesh.draw();
    }
    gfx::depthWrite(true); gfx::blend(gfx::B_OFF);
}
static void drawCar(const Car& c, Prog& p, bool lit) {
    if (marine::on() && !marine::drawingParked && !(marine::inCar && &c == &player)) { marine::drawSki(c, p, lit); return; }   // (3.6.10.36 a water race: the racers are jetskis)
    if (c.dead) return; const CarSpec& S = SPECS[c.type];
    M4 M = mul(translate(c.pos + V3(0, 0.03f + c.heave + c.ride, 0)), mul(rotY(c.yaw), mul(rotX(-c.pitch - c.squat), rotZ(c.roll + c.lean))));
    p.m4("uModel", M);
    { const bool racer = &c == &player || (&c >= ai && &c < ai + NAI); float v = fabsf(c.vf); if (c.heatT < 0 && v > 3) c.heat = 0.75f; if (racer) c.heat = std::max(c.heat, 0.35f);   // (one already going when first seen: hot; a racer's engine is running)
      float dt = c.heatT < 0 ? 0 : clampf(T - c.heatT, 0, 1); c.heatT = T; c.heat += (v > 1.5f ? dt * (0.012f + 0.0009f * v) * (1 - c.heat) : 0) - dt * 0.004f * c.heat; if (lit) kit::temp(p, kit::carTemp(c.heat)); }   // (5.8.1 warmer the more it's driven, cooling slowly parked)
    if (lit) { p.v3("uPaint", PAINTS[c.paint]); p.f1("uChrome", c.paint == 7 ? 1.0f : 0.0f); p.f1("uBrake", c.braking ? 1.0f : 0.0f); }
    const CarModel* cm = carModel(c.type);
    if (lit) gfx::bind(9, carTex[c.type] ? carTex[c.type] : whiteTex);
#if !defined(FCF_GLES) && !defined(FCF_GFX_XSDK) && !defined(__EMSCRIPTEN__)
    if (lit && carTessPass && len(c.pos - camPos) < 40.0f) {   // (3.6.10.24 near the camera, in the main picture: its body through the tessellator)
        pCarT.use(); pCarT.m4("uModel", M); pCarT.v3("uPaint", PAINTS[c.paint]); pCarT.f1("uChrome", c.paint == 7 ? 1.0f : 0.0f); pCarT.f1("uBrake", c.braking ? 1.0f : 0.0f);
        drawMeshPatches(carMesh[c.type].buf, carMesh[c.type].n); carTessDrawn++; p.use();
    } else
#endif
    carMesh[c.type].draw();
    if (lit && carTex[c.type]) gfx::bind(9, whiteTex);   // (the wheels have no baked shading)
    for (int w = 0; w < 4; w++) {
        const bool hb = cm && cm->hub; const float R = hb ? cm->wheelR * cm->scale : S.wr;   // (5.5.0 hb: where the model has its wheels)
        float x = (w & 1 ? 1 : -1) * (hb ? cm->hub[0] * cm->scale : S.tw), z = w < 2 ? (hb ? cm->hub[2] * cm->scale : S.wbF) : -(hb ? cm->hub[2] * cm->scale : S.wbR), k = cm ? R / cm->wheelR : 0;
        M4 sc = cm ? scale(k, k, k) : scale(c.type == 2 ? 0.19f : 0.16f, S.wr, S.wr);
        p.m4("uModel", mul(M, mul(translate(V3(x, R - c.heave - c.droop + c.wy[w] - c.ride, z)), mul(rotY(w < 2 ? c.steer * 0.42f : 0), mul(rotX(c.wheelRot), sc)))));
        (cm ? carWheel[c.type][x < 0 ? 1 : 0] : wheelMesh).draw();
    }
}
static bool showAI() { State st = viewState(); return nc.on ? false : (st == RACE || st == RESULTS || st == PAUSED) ? !exploreMode && !trialMode : st == TITLE; }   // (manic: no field)
// ---- the fish outside the tunnel's glass ----
// Three shoals and a shark, swimming up and down the glass stretch at their own paces, a little way out from it. Each
// shoal is one mesh (its fish set out in a loose cluster), so a shoal is one draw; they are drawn only near the glass.
static Mesh shoalMesh[3], sharkMesh;
static V3 glassMid() {   // the middle of the nearest tunnel's glass (and that tunnel becomes the one in use: the fish swim along it)
    float best = 1e18f; int bk = -1; for (int k = 0; k < (int)W.tuns.size(); k++) { if (W.tuns[k].ga < 0) continue; const TS& t = W.tunPath(W.tuns[k])[(W.tuns[k].ga + W.tuns[k].gb) / 2]; float d = len(camPos - V3(t.x, t.y, t.z)); if (d < best) { best = d; bk = k; } }
    if (bk < 0) return V3(1e9f, 0, 1e9f); W.useTun(bk); const TS& t = W.curTun()[(W.glassA + W.glassB) / 2]; return V3(t.x, t.y, t.z); }
static void buildFish() {
    using namespace mech; const V3 WHITE(1, 1, 1), EYE(0.02f, 0.02f, 0.02f);
    auto fish = [&](MB& m, V3 at, float s, V3 belly) {   // nose along +z; the back in the paint colour, a pale belly
        tbox(m, at + V3(0, 0, -0.55f * s), at + V3(0, 0, 0.55f * s), X, 0.18f * s, 0.34f * s, 0.06f * s, 0.12f * s, WHITE, 1);
        tbox(m, at + V3(0, -0.08f * s, -0.45f * s), at + V3(0, -0.08f * s, 0.4f * s), X, 0.15f * s, 0.16f * s, 0.05f * s, 0.06f * s, belly, 0);
        m.tri(at + V3(0, 0, -0.5f * s), at + V3(0, 0.32f * s, -0.95f * s), at + V3(0, -0.32f * s, -0.95f * s), WHITE, 1);   // the tail
        abox(m, at + V3(0.1f * s, 0.06f * s, 0.38f * s), V3(0.03f * s, 0.03f * s, 0.03f * s), EYE, 0); abox(m, at + V3(-0.1f * s, 0.06f * s, 0.38f * s), V3(0.03f * s, 0.03f * s, 0.03f * s), EYE, 0);
    };
    for (int k = 0; k < 3; k++) { MB m; int nf = k == 2 ? 7 : 16; float s = k == 2 ? 1.6f : 0.9f;
        for (int i = 0; i < nf; i++) { float a = i * 2.3999f, r = 0.8f + 2.6f * sqrtf((i + 0.5f) / nf); fish(m, V3(cosf(a) * r, sinf(a * 1.7f) * 1.4f, sinf(a) * r * 1.6f), s * (0.85f + 0.3f * ((i * 37) % 10) / 10.0f), V3(0.85f, 0.85f, 0.80f)); }
        shoalMesh[k].upload(m, "fish"); }
    { MB m; const V3 GREY(0.40f, 0.44f, 0.48f), PALE(0.80f, 0.80f, 0.78f);   // a shark, 6 m: body, fins, tail
        tbox(m, V3(0, 0, -2.6f), V3(0, 0, 2.4f), X, 0.55f, 0.7f, 0.25f, 0.35f, GREY, 0); tbox(m, V3(0, -0.25f, -2.0f), V3(0, -0.25f, 2.0f), X, 0.45f, 0.35f, 0.2f, 0.15f, PALE, 0);
        m.tri(V3(0, 0.6f, 0.2f), V3(0, 1.9f, -0.6f), V3(0, 0.6f, -1.1f), GREY, 0);                          // dorsal fin
        m.tri(V3(0, 0, -2.5f), V3(0, 1.5f, -3.6f), V3(0, 0, -3.0f), GREY, 0); m.tri(V3(0, 0, -2.5f), V3(0, 0, -3.0f), V3(0, -0.9f, -3.4f), GREY, 0);   // tail
        m.tri(V3(0.5f, -0.2f, 0.9f), V3(1.8f, -0.6f, 0.1f), V3(0.5f, -0.2f, 0.0f), GREY, 0); m.tri(V3(-0.5f, -0.2f, 0.9f), V3(-0.5f, -0.2f, 0.0f), V3(-1.8f, -0.6f, 0.1f), GREY, 0);
        sharkMesh.upload(m, "fish"); }
}
// 3.6.10.13 fish in the open sea's shallows (HIGH with the sea's refraction: drawn before the sea, seen through it). The
// sea is cut into squares of 40 m; a square near the camera whose middle is 1.5 to 9 m deep has a shoal circling in it,
// the same one every time (its place, size, colour and pace come from the square's number)
static int seaFishDrawn = 0;
static void drawSeaFish(Prog& p, V3 cam) {
    static const V3 COL[4] = { V3(0.20f, 0.45f, 0.75f), V3(0.95f, 0.50f, 0.10f), V3(0.75f, 0.78f, 0.82f), V3(0.85f, 0.75f, 0.15f) };
    const float C = 40; int cx = (int)floorf(cam.x / C), cz = (int)floorf(cam.z / C); seaFishDrawn = 0;
    p.f1("uChrome", 0); p.f1("uBurnt", 0); p.f1("uGone", 0); p.f1("uBrake", 0);
    for (int i = -3; i <= 3; i++) for (int j = -3; j <= 3; j++) {
        int gx = cx + i, gz = cz + j; uint32_t hsh = (uint32_t)(gx * 73856093) ^ (uint32_t)(gz * 19349663); hsh ^= hsh >> 13; hsh *= 0x5bd1e995u; hsh ^= hsh >> 15;
        if (hsh % 3 == 0) continue;   // (not every square)
        float fx = (gx + 0.3f + 0.4f * ((hsh >> 4) % 100) / 100.0f) * C, fz = (gz + 0.3f + 0.4f * ((hsh >> 12) % 100) / 100.0f) * C;
        if (fabsf(fx) > 760 || fabsf(fz) > 760) continue;
        float d = -W.HW(fx, fz); if (d < 1.5f || d > 9) continue;
        float rad = 3.5f + ((hsh >> 20) % 100) / 100.0f * 4.0f, sp = (0.25f + 0.2f * ((hsh >> 8) % 10) / 10.0f) * ((hsh & 1) ? 1.0f : -1.0f), a = T * sp + (hsh % 628) / 100.0f;
        V3 q(fx + cosf(a) * rad, -std::min(d * 0.55f, 3.0f) + 0.15f * sinf(T * 0.8f + hsh % 7), fz + sinf(a) * rad);
        if (-W.HW(q.x, q.z) < 1.0f) continue;   // (its circle runs up the beach here)
        float yaw = atan2f(-sinf(a) * sp, cosf(a) * sp);
        int k = (hsh >> 16) % 3; p.v3("uPaint", COL[(hsh >> 24) % 4]);
        p.m4("uModel", mul(translate(q), mul(rotY(yaw), scale(0.55f, 0.55f, 0.55f)))); shoalMesh[k].draw(); seaFishDrawn++;
    }
}
static void drawFish(Prog& p) {
    if (len(camPos - glassMid()) > 260 || W.glassA < 0) return;
    static const V3 COL[3] = { V3(0.20f, 0.45f, 0.75f), V3(0.95f, 0.50f, 0.10f), V3(0.75f, 0.78f, 0.82f) };
    // only along the deep part (the road 12 m or more under the sea): near the shores the water is too shallow for them
    const std::vector<TS>& tp = W.curTun(); int fa = W.glassA, fb = W.glassB; while (fa < fb && tp[fa].y > -12) fa++; while (fb > fa && tp[fb].y > -12) fb--; if (fb - fa < 30) return;
    float L = (float)(fb - fa), t = T;
    auto swim = [&](float speed, float phase, float side, float out, float up, V3& p0, float& yaw) {   // up and down the deep stretch, turning at each end
        float a = t * speed / L * 3.14159f + phase, u = 0.5f + 0.5f * sinf(a), du = cosf(a);
        float s = fa + u * L, lat = side * (out + 3 * sinf(t * 0.3f + phase)); V3 q; float ry; W.tunAt(s, lat, q, ry);
        float bed = W.H(q.x, q.z) + 2.5f, top = -4.5f; q.y = std::max(std::min(tp[std::min((int)s, (int)tp.size() - 1)].y + up, top), std::min(bed, top));   // over the bed, and always well under the surface
        p0 = q; yaw = ry + (du < 0 ? 3.14159f : 0) + 0.15f * sinf(t * 2.0f + phase);
    };
    p.f1("uChrome", 0); p.f1("uBurnt", 0); p.f1("uGone", 0); p.f1("uBrake", 0);
    for (int k = 0; k < 6; k++) { V3 q; float yaw; swim(4.0f + k * 0.9f, k * 1.05f, k % 2 ? -1.0f : 1.0f, 16.0f + (k % 3) * 3.0f, 2.5f + (k % 3) * 2.2f, q, yaw);   // six shoals, spread along it
        p.v3("uPaint", COL[k % 3]); p.m4("uModel", mul(translate(q), rotY(yaw))); shoalMesh[k % 3].draw(); }
    for (int k = 0; k < 2; k++) { V3 q; float yaw; swim(3.0f + k, 2.5f + k * 3.1f, k ? -1.0f : 1.0f, 24.0f, 5.5f, q, yaw);   // and two sharks, further out
        p.v3("uPaint", V3(0.4f, 0.44f, 0.48f)); p.m4("uModel", mul(translate(q), mul(rotY(yaw), rotZ(0.08f * sinf(t * 1.1f + k))))); sharkMesh.draw(); }
}
// a point (the chase camera) held inside the undersea tube: in from the walls and under the arch
static void keepInTube(V3& c) {
    const TS* tt = W.tubeAt(c); if (!tt) return; const TS& t = *tt;   // (on the loop, or on a shortcut in a tunnel)
    float lat = (c.x - t.x) * t.tz - (c.z - t.z) * t.tx, lim = TUBE_W - 1.0f, l2 = clampf(lat, -lim, lim), r = l2 / TUBE_W;
    float arch = TUBE_SILL + (TUBE_TOP - TUBE_SILL) * sqrtf(std::max(0.0f, 1 - r * r)) - 0.8f;
    c.x += t.tz * (l2 - lat); c.z -= t.tx * (l2 - lat); c.y = clampf(c.y, t.y + 0.5f, t.y + std::max(arch, 1.2f));
}
// is our own car drawn in the main pass? Always, driven or parked, in every camera: only not from the bonnet while we
// sit in it, and not when it is off the road for a spectator (carHidden). 2.6.3: on foot in the bonnet camera it vanished
static bool playerCarDrawn() { return !carHidden && !(camMode == 2 && state == RACE && !footView()); }
// 3.8.0 the façades' squares within R of p (world.h facadeFace); for the ray tracer, all of them as one instance
static int facDrawn = 0;
static void drawFacade(V3 p, float R) {
    if (!W.facade.n) return;
    if (g_rtRec && g_rtDraw && W.facade.rtKey) g_rtDraw((const void*)(uintptr_t)W.facade.rtKey);
    float r2 = (R + 68) * (R + 68); facDrawn = 0;
    for (const World::FacCell& c : W.facCells) { float dx = (c.kx + 0.5f) * 96 - p.x, dz = (c.kz + 0.5f) * 96 - p.z; if (dx * dx + dz * dz > r2) continue; gfx::drawMeshRange(W.facade.buf, c.first, c.count); facDrawn += c.count / 3; }
}
// ---- 6.2 the towers, streamed (the user: "We need to get clever about culling and maybe streaming"). Every tower has a shell
// (its walls, the town's painted windows, its roof), a few hundred triangles, always there; the few nearest have their real
// insides instead, made on the spot from their plans (engine/towers.h towerMake), at most one a frame, and thrown away once
// you are well past. So a town can have two hundred, and costs what a handful do
namespace tws {
static const int SLOTS = World::LITE ? 4 : 36; static float IN = 0, OUT = 0; static void reach() { const float k = World::LITE ? 1.0f : clampf(drawK(), 0.5f, 2.0f); IN = (World::LITE ? 45.0f : 170.0f) * k; OUT = (World::LITE ? 65.0f : 215.0f) * k; }   // (6.5 the user: "building internals are popping too": 95 and 125 m, twenty of them, till then)
struct Near { int id = -1, ep = 0; std::shared_ptr<const MB> src; MB glassMb; Mesh solid, glass; float k = 1; bool leaving = false; }; static const float FADE = 1.6f;   // 6.2 (the user: "there is noticable pop in when decsceding to the buildings") k: how far its shell has faded off it, 0 to 1 over FADE seconds; leaving: the shell coming back over it, and then it goes
static Near near_[36]; static float stepT = -9; static Mesh shells; static std::vector<gfx::Range> range; static std::vector<int> order; static std::vector<Mesh> shell;   // (shells: every shell in one mesh, by place, range k its part of it: many drawn in a call. shell: each on its own, for the ray tracer only)
 static std::vector<int8_t> slot; static int gen = -1, made = 0, drawnNear = 0, drawnShell = 0, trisNear = 0, trisShell = 0, runs = 0; static float msWorst = 0; static bool fresh = true;
static float dist(const World::Tower& t, V3 p) { const V3 c = t.O - t.n * (t.D * 0.5f); return std::max(0.0f, flatDist(c, p) - std::max(t.A, t.D * 0.5f)); }
static void put(MB& to, const MB& m) { const unsigned b = (unsigned)to.v.size(); to.v.insert(to.v.end(), m.v.begin(), m.v.end()); for (unsigned i : m.idx) to.idx.push_back(b + i); }
static bool simToo = false;   // (tests: with no picture too, FCF_GLASSTEST)
static void step(V3 cam) {   // once a frame, before anything is drawn
    reach(); if (g_noGL && !simToo) return;
    if (gen != W.gen) { gen = W.gen; fresh = true; for (Near& n : near_) { n.id = -1; n.leaving = false; } slot.assign(W.twrs.size(), -1); trisShell = 0; const size_t N = W.twrs.size(); range.assign(N, gfx::Range{ 0, 0 }); order.resize(N); for (size_t k = 0; k < N; k++) order[k] = (int)k;
        std::stable_sort(order.begin(), order.end(), [](int a, int b) { const V3 p = W.twrs[a].O, q = W.twrs[b].O; const int ax = (int)floorf(p.x / 96), bx = (int)floorf(q.x / 96), az = (int)floorf(p.z / 96), bz = (int)floorf(q.z / 96); return ax != bx ? ax < bx : az < bz; });
        std::vector<MB> parts(N); jobs::parallelFor((int)N, 4, [&](int a, int b) { for (int k = a; k < b; k++) { World::BOut o; W.towerMake(W.twrs[k], o, World::TW_FAR, k); World::towerOutside(W.twrs[k], o); put(parts[k], o.mb); put(parts[k], o.shop); put(parts[k], o.fac); } });
        MB all; for (int k : order) { range[k] = { (int)all.idx.size(), (int)parts[k].idx.size() }; put(all, parts[k]); } if (N) shells.upload(all); trisShell = (int)all.idx.size() / 3;
        if (g_rtUpload) { if (shell.size() < N) shell.resize(N); for (size_t k = 0; k < N; k++) shell[k].upload(parts[k]); }
    }
    if (W.twrs.empty()) return; panes::ready(); panes::holes();
    for (Near& n : near_) if (n.id >= 0 && n.ep != panes::epoch[n.id]) { n.ep = panes::epoch[n.id]; MB g = n.glassMb; panes::dress(n.id, g); n.glass.upload(g); }   // (6.2 a pane broken, or whole again)
    std::vector<std::pair<float, int>> want; static const bool shellsOnly = getenv("FCF_TOWERSHELLS") != nullptr;   /* (tests: none made whole) */ for (size_t k = 0; k < W.twrs.size() && !shellsOnly; k++) { const float d = dist(W.twrs[k], cam); if (d < IN) want.push_back({ d, (int)k }); } std::sort(want.begin(), want.end()); if ((int)want.size() > SLOTS) want.resize(SLOTS);
    const float dt = fresh ? 1.0f : clampf(T - stepT, 0, 0.1f); stepT = T;
    for (int i = 0; i < SLOTS; i++) { Near& n = near_[i]; if (n.id < 0) continue; const float d = dist(W.twrs[n.id], cam); if (d > OUT) n.leaving = true; n.k = clampf(n.k + (n.leaving ? -dt : dt) / FADE, 0, 1); if (n.leaving && (n.k <= 0 || d > OUT * 2)) { slot[n.id] = -1; n.id = -1; n.leaving = false; } }
    if (getenv("FCF_TOWERLOG")) { static int every = 0; if (every++ % 5 == 4) { fprintf(stderr, "towers: %d drawn whole (%d triangles), %d shells of %zu in %d calls (%d triangles in all), %d made, the slowest %.1f ms\n", drawnNear, trisNear, drawnShell, W.twrs.size(), runs, trisShell, made, msWorst); } }
    int budget = fresh ? SLOTS : 1; fresh = false;   // (all at once behind a loading screen; one a frame from then on)
    const bool first = fresh || budget > 1;
    for (auto& w : want) { if (slot[w.second] >= 0) { near_[slot[w.second]].leaving = false; continue; } if (budget <= 0) continue; int at = -1, far = -1, going = 0; float fd = w.first + 10; for (int i = 0; i < SLOTS; i++) { if (near_[i].id < 0) { at = i; break; } if (near_[i].leaving) { going++; continue; } const float d = dist(W.twrs[near_[i].id], cam); if (d > fd) { fd = d; far = i; } }
        if (at < 0) { if (far >= 0 && going < 4) near_[far].leaving = true; continue; }   // (a free one; else the furthest, if it is further than this, starts to go)
        Near& n = near_[at]; if (n.id >= 0) slot[n.id] = -1; const double t0 = plat::nowSec(); World::BOut o; W.towerMake(W.twrs[w.second], o, World::TW_NEAR, w.second); World::towerOutside(W.twrs[w.second], o); MB m; m.v.reserve(o.mb.v.size() + o.shop.v.size() + o.fac.v.size()); put(m, o.mb); put(m, o.shop); put(m, o.fac); n.solid.upload(m); n.src = std::make_shared<const MB>(std::move(m)); n.glassMb = o.glass; n.ep = panes::epoch[w.second]; panes::dress(w.second, o.glass); n.glass.upload(o.glass); n.id = w.second; n.k = first ? 1.0f : 0.0f; n.leaving = false; slot[w.second] = (int8_t)at; made++; budget--; msWorst = std::max(msWorst, (float)((plat::nowSec() - t0) * 1000)); }
}
// 6.9.6 a tower that is down is not drawn at all (it had been, flattened: its triangles for nothing, and what overhung the pavement left in the air)
static bool down(int k) { const World::Tower& t = W.twrs[k]; const V3 c = t.O - t.n * (t.D * 0.5f); for (int i = 0; i < fall::n; i++) { const World::Lot& l = W.lots[fall::f[i].lot]; if (fabsf(c.x - l.x) < 0.5f && fabsf(c.z - l.z) < 0.5f) return !(crumbleOn(i) && !crumbleDrawn(i)); } return false; }
// what: 1 the solid parts, 2 the glass. From p, no further than R; look: a frustum's planes would be better, a cone behind you does (cos of its half angle, 0: all round)
static void draw(int what, V3 p, float R, const M4* VP = nullptr) {
    if (g_noGL || W.twrs.empty() || gen != W.gen) return; if (what == 1) { drawnNear = drawnShell = trisNear = 0; } static std::vector<gfx::Range> run; run.clear();
    for (int k : order) { const World::Tower& t = W.twrs[k]; const float d = dist(t, p); if (d > R || (fall::n && down(k))) continue; const int s = slot[k]; if (what == 2 && s < 0) continue;
        if (VP && d > 2) {   // out of the picture: every corner of its box to one side
            const float r = std::max(t.A, t.D * 0.5f) * 1.45f; const V3 c = t.O - t.n * (t.D * 0.5f); int l = 0, rr = 0, bk = 0, up = 0; for (int q = 0; q < 8; q++) { const V3 v(c.x + (q & 1 ? r : -r), q & 2 ? t.fy + t.N * World::TW_F + 4 : t.lo - 2, c.z + (q & 4 ? r : -r)); const float* m = VP->m; const float x = m[0] * v.x + m[4] * v.y + m[8] * v.z + m[12], y = m[1] * v.x + m[5] * v.y + m[9] * v.z + m[13], w = m[3] * v.x + m[7] * v.y + m[11] * v.z + m[15]; l += x < -w; rr += x > w; bk += w < 0; up += y < -w; } if (l == 8 || rr == 8 || bk == 8 || up == 8) continue; }
        if (what == 2) near_[s].glass.draw(); else if (s >= 0) { near_[s].solid.draw(); drawnNear++; trisNear += near_[s].solid.n / 3; } else { drawnShell++; if (g_rtRec && g_rtDraw && k < (int)shell.size() && shell[k].rtKey) g_rtDraw((const void*)(uintptr_t)shell[k].rtKey);
            if (!run.empty() && run.back().first + run.back().count == range[k].first) run.back().count += range[k].count; else run.push_back(range[k]); } }
    if (!run.empty()) { gfx::drawMeshRanges(shells.buf, run.data(), (int)run.size()); runs = (int)run.size(); }
    if (what == 1 && panes::holesM.n && panes::holeAt.size() == slot.size()) for (int k : order) if (slot[k] < 0 && dist(W.twrs[k], p) <= R && !(fall::n && down(k))) panes::drawHole(k);   // (6.2 the broken windows of those far off)
}
static void glass(V3 p, const M4* VP) { if (getenv("FCF_NOGLASS")) return; gfx::blend(gfx::B_ALPHA); gfx::depthWrite(false); draw(2, p, 400, VP);
    if (pWorld.has("uFade")) for (Near& n : near_) if (n.id >= 0 && n.k < 1 && n.id < (int)range.size() && !(fall::n && down(n.id))) { pWorld.f1("uFade", n.k * n.k * (3 - 2 * n.k)); gfx::depthWrite(true); gfx::drawMeshRanges(shells.buf, &range[n.id], 1); pWorld.f1("uFade", 0); }   // (6.2 the shell over the real one, fading)
    gfx::depthWrite(true); gfx::blend(gfx::B_OFF); }
}   // namespace tws
// 6.9.6 a tower's own mesh and glass, as drawn, for crumble.h to break up (far off, its shell). None: a building without rooms
static void crumble::towerParts(int lot, std::shared_ptr<const MB>& solid, std::shared_ptr<const MB>& glass) {
    const World::Lot& l = W.lots[lot]; for (int k = 0; k < (int)W.twrs.size(); k++) { const World::Tower& t = W.twrs[k]; const V3 c = t.O - t.n * (t.D * 0.5f); if (fabsf(c.x - l.x) > 0.5f || fabsf(c.z - l.z) > 0.5f) continue; const int s = k < (int)tws::slot.size() ? tws::slot[k] : -1;
        if (getenv("FCF_TIMES")) fprintf(stderr, "TIME parts tower %d slot %d src %d gen %d/%d\n", k, s, s >= 0 && tws::near_[s].src, tws::gen, W.gen); if (s >= 0 && tws::near_[s].src) { solid = tws::near_[s].src; auto g = std::make_shared<MB>(tws::near_[s].glassMb); panes::dress(k, *g); glass = g; return; }
        World::BOut o; W.towerMake(t, o, g_noGL ? World::TW_NEAR : World::TW_FAR, k); World::towerOutside(t, o); auto m = std::make_shared<MB>(); tws::put(*m, o.mb); tws::put(*m, o.shop); tws::put(*m, o.fac); solid = m; if (!o.glass.idx.empty()) glass = std::make_shared<MB>(o.glass); return; } }
// 6.2 tests (FCF_GLASSTEST=N, no picture): tower N streamed in, dropped (you 900 m off, for it) from 4 to 5 s, and in again
static int glassTest[7] = {};
static void stepGlassTest() {
    static const char* e = getenv("FCF_GLASSTEST"); if (!e || !g_noGL || state != RACE) return; const int k = atoi(e); if (k < 0 || k >= (int)W.twrs.size()) return; static float t = 0; t += 1 / 60.0f; tws::simToo = true; const World::Tower& w = W.twrs[k]; tws::step(w.O + V3(t > 4 && t < 5 ? 900.0f : 0.0f, 0, 0));
    const int s = tws::slot[k]; if (s < 0) { if (t > 4 && t < 5) { glassTest[3] = 1; glassTest[6] = k < (int)panes::holeAt.size() ? panes::holeAt[k].count / 6 : 0; } return; }
    int full = (int)tws::near_[s].glassMb.v.size() / 4, gone = 0; glassTest[0] = 0; for (const panes::Pane& q : panes::all) if (q.tower == k) { glassTest[0]++; gone += q.broken; } glassTest[1] = full; MB g = tws::near_[s].glassMb; const int out = panes::dress(k, g);
    const int drawn = tws::near_[s].glass.n / 6; if (drawn != (int)g.idx.size() / 6) return; glassTest[t < 4 ? 2 : 4] = (full - out) / 2; glassTest[5] = drawn - (full - out); (void)gone;   // (what is drawn is what dress made)
}
static void drawCars(Prog& p, bool lit, bool withPlayer) {
    marine::drawMine(p, lit);   // (3.6.10.44 in your car: your ski where you left it)
    { V3 pp; float py; if (marine::on() && !marine::inCar && state != TITLE && marine::carSpot(pp, py) && flatDist(pp, camPos) < 500) {   // 3.6.10.38 a water race: your car, parked on the shore by the start (3.6.10.44 or where you left it)
        static Car pc; pc = player; placeOnGrid(pc, 0, 0); pc.type = player.type; pc.paint = player.paint; if (marine::carLeft) pc = marine::leftCar; else marine::parkCar(pc);
        marine::drawingParked = true; drawCar(pc, p, lit); marine::drawingParked = false; } } if (withPlayer && !carHidden) { bool gh = ghosting() && lit; if (gh) p.f1("uGone", ghostT < 1.5f && fmodf(T, 0.3f) < 0.15f ? 0.2f : 0.55f); drawCar(player, p, lit); if (gh) p.f1("uGone", 0); if (lit) drawJets(player, p); }   // (2.9.8.3 a ghost: see-through, flickering as it wears off)
    if (showAI()) for (auto& a : ai) drawCar(a, p, lit);
    if (br::on) for (size_t k = 0; k < br::vehs.size(); k++) {   // (Pub Dick's BG: the cars parked about, and the ones the others drive; ours is the player's car)
        const br::Veh& v = br::vehs[k]; if (v.kind != br::V_CAR || (int)k == br::myVeh || flatDist(v.p, camPos) > 600) continue;
        static Car pc; pc = player; pc.type = v.type; pc.paint = v.paint; pc.pos = v.p; pc.yaw = v.yaw; pc.vel = V3(); pc.vf = 0; pc.pitch = pc.roll = pc.lean = 0; pc.steer = 0; pc.boost = 0; pc.braking = v.rider < 0; pc.wheelRot = v.rider >= 0 ? T * 30.0f : 0; pc.heave = pc.droop = pc.squat = pc.ride = 0;   /* (5.4.2 the user: they "are also reacting to the main player's braking and acceleration again": squat, the nose dipping and rising, came with the copy of yours) */ for (float& w : pc.wy) w = 0; pc.dead = v.wrecked; pc.hp = v.wrecked ? 0.0f : 100.0f * clampf(v.hp / br::Veh::HP, 0.05f, 1);
        drawCar(pc, p, lit); }
    if (trialMode && lit && !ghostBest.empty() && player.lap > 0 && (state == RACE || state == PAUSED)) {   // manic: your best lap's ghost, see-through, in step with this lap
        float u = (raceT - lapStart) * 20; int k = (int)u; if (k + 1 < (int)ghostBest.size()) { float f = u - k; const GhostS &a = ghostBest[k], &b = ghostBest[k + 1];
            Car g = player; g.pos = V3(a.x + (b.x - a.x) * f, a.y + (b.y - a.y) * f, a.z + (b.z - a.z) * f); g.yaw = a.yaw + wrapPi(b.yaw - a.yaw) * f; g.pitch = a.pitch + (b.pitch - a.pitch) * f; g.roll = a.roll + (b.roll - a.roll) * f;
            g.paint = 6; g.dead = false; g.shield = 0; g.brOn = false; p.f1("uGone", 0.55f); drawCar(g, p, lit); p.f1("uGone", 0); } }
    if (netRace)
        for (auto& r : nc.r)
            if (r.present && r.racing) {
                drawCar(r.car, p, lit);
                if (lit) drawJets(r.car, p);
            }
    drawShowdown(p, lit);
    mini::drawBlooms(p, lit, T); craft::draw(p, lit); jet::draw(p, lit);
    if (br::on) for (size_t k = 0; k < br::vehs.size(); k++) {   // (Pub Dick's BG: the jetskis at the shore, and the ones the others ride)
        const br::Veh& v = br::vehs[k]; if (v.kind != br::V_SKI || (int)k == br::myVeh || flatDist(v.p, camPos) > 500) continue; if (!jet::meshBuilt) jet::buildMesh();
        float y = v.rider < 0 ? seaY(v.p.x, v.p.z, T, W.seaAmp(v.p.x, v.p.z)) - 0.2f : v.p.y; p.v3("uPaint", V3(1, 1, 1)); p.m4("uModel", mul(translate(V3(v.p.x, y, v.p.z)), rotY(v.yaw))); jet::mesh.draw(); } marine::drawCourse(p, lit); portal::draw(p, lit); q2drawPortals(p, lit); physDraw(p, lit); interiorDraw(p, lit); panes::draw(p, lit); q2drawPortals(p, lit);   /* (6.2 the crates and the interiors' doors were drawn twice over) */
    netRoamDraw(p, lit);
    for (int u = 0; u < mech::count(); u++)
        if (!lit || deep::outPass || len(mech::unit[u].at - camPos) < 900) mech::draw(mech::unit[u], u, p, lit, mechT);
    if (mech::on) wfx::draw(p, lit, mechT);
    secret::drawUfo(p, lit);
    dolphin::draw(p, lit);
    jetdrop::draw(p, lit);
} // (past 900 m the fog has it)

#ifdef FCF_GFX_XSDK
static bool traceDrawGroups = false;
static void traceDraw(const char* group) { prof::mark(group); if (traceDrawGroups) xsdk_log_write("draw: %s queued", group); }
#else
static void traceDraw(const char* group) { prof::mark(group); }
#endif

// burnt shells, loose parts, rockets in flight and the pick-up crates
static void drawWreckage(Prog& p, bool lit) {
    brass::draw(p, lit);   // (6.7)
    if (!lit) crumble::shadow(p);   // (6.9)
    if (lit) p.f1("uBurnt", 1);
    for (auto& w : wrecks) {
        const CarSpec& S = SPECS[w.type]; M4 M = mul(translate(w.pos + V3(0, -0.07f, 0)), mul(rotY(w.yaw), mul(rotX(w.pitch), rotZ(w.roll))));
        float gone = goneOf(w.age); if (!lit && gone > 0.5f) continue;          // no shadow once it is mostly gone
        if (lit) { p.f1("uBurnt", w.age < 7 ? 2.0f : 1.0f); p.f1("uGone", gone); kit::temp(p, kit::wreckTemp(w.age)); }   // (5.8.1 hot as it burns, cooling after)   // embers glow for a while; then it fades out
        p.m4("uModel", M); if (lit) gfx::bind(9, carTex[w.type] ? carTex[w.type] : whiteTex); carMesh[w.type].draw(); if (lit) gfx::bind(9, whiteTex);
        for (int k = 0; k < 4; k++) if (w.wheels >> k & 1) { p.m4("uModel", mul(M, mul(translate(V3((k & 1 ? 1 : -1) * S.tw, S.wr * 0.8f, k < 2 ? S.wbF : -S.wbR)), scale(w.type == 2 ? 0.19f : 0.16f, S.wr, S.wr)))); wheelMesh.draw(); }
    }
    if (lit) p.f1("uBurnt", 1);
    for (auto& d : debris) { float gone = goneOf(d.age); if (!lit && gone > 0.5f) continue; if (lit) { p.f1("uGone", gone); p.f1("uBurnt", d.kind == 2 ? 0.0f : 1.0f); }   // (kind 2: a fallen building's concrete)
        p.m4("uModel", mul(translate(d.p), mul(rotY(d.rot.y), mul(rotX(d.rot.x), mul(rotZ(d.rot.z), scale(d.sc.x, d.sc.y, d.sc.z)))))); (d.kind == 0 ? wheelMesh : boxMesh).draw(); }
    if (lit) { p.f1("uBurnt", 0); p.f1("uGone", 0); p.f1("uBrake", 0); p.f1("uChrome", 0); }
    polar::draw(p); sandel::draw(p); eyes::draw(p); cactus::draw(p);   // (2.9.9.19 polar bears and their ice cubes; 2.9.9.20 sand minis, the Sand Elemental)
    for (auto& r : rockets) { float hl = sqrtf(r.v.x * r.v.x + r.v.z * r.v.z); p.m4("uModel", mul(translate(r.p), mul(rotY(atan2f(r.v.x, r.v.z)), mul(rotX(-atan2f(r.v.y, hl)), scale(1.7f, 1.7f, 1.7f))))); rocketMesh.draw(); }
    bool racingPU = state != TITLE && !showdownOn && !exploreMode;   // (2.9.8.3 pick-ups are for races: none while roaming)
    bool cratesPU = state != TITLE && !showdownOn && !(exploreMode && (netRace || nc.on));   // (3.6.10.52 the rocket crates roaming too, offline)
    if (cratesPU) for (size_t k = 0; k < crates.size(); k++) {
        if (crates[k].cd > 0 || std::max(player.lap, 1) < crates[k].fromLap) continue;   // (2.9.9.15 taken: gone for 3 s)   // (2.9.8.4 or not out yet)   // (2.9.8.3 taken this lap: gone until your next)
        V3 q = crates[k].p + V3(0, 0.18f * sinf(T * 2.4f + k), 0);
        p.m4("uModel", mul(translate(q), mul(rotY(T * 1.3f + k), scale(0.62f, 0.62f, 0.62f)))); crateMesh.draw();
        for (int e = -1; e <= 1; e += 2) { p.m4("uModel", mul(translate(q + V3(0, 1.05f, 0)), mul(rotY(T * 1.3f + k), mul(translate(V3(e * 0.32f, 0, 0)), mul(rotX(-0.5f), scale(1.5f, 1.5f, 1.5f)))))); rocketMesh.draw(); }
    }
    if (racingPU) for (int k = 0; k < nGhostPU; k++) if (ghostPU[k].lapTaken != player.lap && std::max(player.lap, 1) >= ghostPU[k].fromLap) {   // 2.9.8.3 a ghost: a see-through shield that turns the other way
        if (lit) p.f1("uGone", 0.5f + 0.15f * sinf(T * 5 + k)); p.m4("uModel", mul(translate(ghostPU[k].p + V3(0, 0.3f * sinf(T * 2 + k), 0)), mul(rotY(-T * 3.0f + k), scale(0.9f, 0.9f, 0.9f)))); shieldMesh.draw(); if (lit) p.f1("uGone", 0); }
    if (racingPU) for (int k = 0; k < nShieldPU; k++) if (puHere(shieldPU[k]) && std::max(player.lap, 1) >= shieldPU[k].fromLap) { p.m4("uModel", mul(translate(shieldPU[k].p + V3(0, 0.22f * sinf(T * 3 + k), 0)), mul(rotY(T * 2.2f + k), scale(0.8f, 0.8f, 0.8f)))); shieldMesh.draw(); }
}
#ifdef FCF_XENOS_CULL
struct VisibleCell { int id, lod; float dist2; };
static std::vector<VisibleCell> visibleWorldCells;
static float cellDistance2(const CellBounds& b, V3 p) {
    if (!b.valid) return 1e30f;
    float x = std::max(std::max(b.x0 - p.x, 0.0f), p.x - b.x1), y = std::max(std::max(b.y0 - p.y, 0.0f), p.y - b.y1), z = std::max(std::max(b.z0 - p.z, 0.0f), p.z - b.z1);
    return x * x + y * y + z * z;
}
static void selectWorldCells(const M4& VP, V3 cam) {
    float p[6][4];
    for (int i = 0; i < 4; i++) {
        int k = i * 4;
        p[0][i] = VP.m[k + 3] + VP.m[k]; p[1][i] = VP.m[k + 3] - VP.m[k];
        p[2][i] = VP.m[k + 3] + VP.m[k + 1]; p[3][i] = VP.m[k + 3] - VP.m[k + 1];
        p[4][i] = VP.m[k + 3] + VP.m[k + 2]; p[5][i] = VP.m[k + 3] - VP.m[k + 2];
    }
    for (auto& q : p) { float l = sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2]); if (l > 1e-8f) for (float& v : q) v /= l; }
    visibleWorldCells.clear();
    for (int i = 0; i < NCELL; i++) {
        const WorldCell& c = W.worldCells[i]; const CellBounds& b = c.bounds; if (!b.valid) continue;
        bool inside = true;
        for (auto& q : p) {
            float x = q[0] >= 0 ? b.x1 : b.x0, y = q[1] >= 0 ? b.y1 : b.y0, z = q[2] >= 0 ? b.z1 : b.z0;
            if (q[0] * x + q[1] * y + q[2] * z + q[3] < 0) { inside = false; break; }
        }
        if (!inside) continue;
        float d2 = cellDistance2(b, cam); int lod = 0;
#ifdef FCF_XENOS_LOD
        if (d2 > FCF_XENOS_LOD_ULTRA * FCF_XENOS_LOD_ULTRA) lod = 3;
        else if (d2 > FCF_XENOS_LOD_FAR * FCF_XENOS_LOD_FAR) lod = 2;
        else if (d2 > FCF_XENOS_LOD_NEAR * FCF_XENOS_LOD_NEAR) lod = 1;
        if (c.road && d2 <= FCF_XENOS_ROAD_LOD0 * FCF_XENOS_ROAD_LOD0) lod = 0;
#endif
        visibleWorldCells.push_back({ i, lod, d2 });
    }
    std::sort(visibleWorldCells.begin(), visibleWorldCells.end(), [](const VisibleCell& a, const VisibleCell& b) { return a.dist2 < b.dist2; });
}
// cls: -1 the whole props of each cell, else one material class of them (WorldCell::propsBy)
static void drawWorldCells(bool terrain, bool props, V3 cam, int* terrainSubmitted = nullptr, int* propsSubmitted = nullptr, int cls = -1) {
    for (const VisibleCell& v : visibleWorldCells) {
        const WorldCell& c = W.worldCells[v.id];
        if (terrain) { const MeshRange& r = c.terrain[v.lod]; if (r.count) { gfx::drawMeshRange(W.terrain.buf, r.first, r.count); if (terrainSubmitted) *terrainSubmitted += r.count; } }
        if (props) {
            const MeshRange& r = cls < 0 ? c.props : c.propsBy[cls]; if (r.count) { gfx::drawMeshRange(W.props.buf, r.first, r.count); if (propsSubmitted) *propsSubmitted += r.count; }
            const MeshRange& sm = cls < 0 ? c.small : c.smallBy[cls];
            if (sm.count && cellDistance2(c.smallBounds, cam) <= drawFar(300) * drawFar(300)) { gfx::drawMeshRange(W.smallProps.buf, sm.first, sm.count); if (propsSubmitted) *propsSubmitted += sm.count; }
        }
    }
}
#ifdef FCF_CHUNKS
// phones: the same visible cells, but runs of neighbouring cells (neighbours in the index buffer too) go as one draw.
// Budget tablets' drivers pay heavily per draw; this keeps the count near the old whole-world draw's
static void drawWorldMerged(bool terrain, bool props, V3 cam) {
    static std::vector<VisibleCell> v; v = visibleWorldCells;
    std::sort(v.begin(), v.end(), [](const VisibleCell& a, const VisibleCell& b) { return a.lod != b.lod ? a.lod < b.lod : a.id < b.id; });
    auto run = [](gfx::Buf buf, int& first, int& count, const MeshRange& r) {   // extend the open run, or draw it and start another
        if (!r.count) return; if (count && first + count == r.first) { count += r.count; return; }
        if (count) gfx::drawMeshRange(buf, first, count); first = r.first; count = r.count;
    };
    if (terrain) { int f = 0, n = 0; for (auto& c : v) run(W.terrain.buf, f, n, W.worldCells[c.id].terrain[c.lod]); if (n) gfx::drawMeshRange(W.terrain.buf, f, n); }
    if (props) {
        std::sort(v.begin(), v.end(), [](const VisibleCell& a, const VisibleCell& b) { return a.id < b.id; });
        int f = 0, n = 0; for (auto& c : v) run(W.props.buf, f, n, W.worldCells[c.id].props); if (n) gfx::drawMeshRange(W.props.buf, f, n);
        f = n = 0; for (auto& c : v) { const WorldCell& w = W.worldCells[c.id]; if (cellDistance2(w.smallBounds, cam) <= drawFar(300) * drawFar(300)) run(W.smallProps.buf, f, n, w.small); }
        if (n) gfx::drawMeshRange(W.smallProps.buf, f, n);
    }
}
#endif
#ifdef FCF_VK_CULL
// 5.1.4 the Vulkan renderer: the visible cells' ranges in buffer order (neighbours join into one draw), handed to the
// backend to record on the job workers. The small props at every distance (the PC draws them so; no 300 m cap), and
// every cell at full detail (no LOD): the picture is the PC's, only the cells outside the view are skipped.
static void drawWorldBulk(bool terrain, bool props, V3 cam, int* terrainSubmitted = nullptr, int* propsSubmitted = nullptr) {
    static std::vector<VisibleCell> v; v = visibleWorldCells;
    std::sort(v.begin(), v.end(), [](const VisibleCell& a, const VisibleCell& b) { return a.id < b.id; });
    static std::vector<gfx::Range> tr, pr, sm; tr.clear(); pr.clear(); sm.clear();
    for (const VisibleCell& vis : v) {
        const WorldCell& c = W.worldCells[vis.id];
        if (terrain) { const MeshRange& r = c.terrain[vis.lod]; if (r.count) { tr.push_back({ r.first, r.count }); if (terrainSubmitted) *terrainSubmitted += r.count; } }
        if (props) {
            const MeshRange& r = c.props; if (r.count) { pr.push_back({ r.first, r.count }); if (propsSubmitted) *propsSubmitted += r.count; }
            const MeshRange& s = c.small; if (s.count) { sm.push_back({ s.first, s.count }); if (propsSubmitted) *propsSubmitted += s.count; }
        }
    }
    if (terrain && !tr.empty()) gfx::drawMeshRanges(W.terrain.buf, tr.data(), (int)tr.size());
    if (props) { if (!pr.empty()) gfx::drawMeshRanges(W.props.buf, pr.data(), (int)pr.size()); if (!sm.empty()) gfx::drawMeshRanges(W.smallProps.buf, sm.data(), (int)sm.size()); }
}
#endif
#endif
static bool meadowOn() { return meadow::on() && !grassOff && optGrass > 0; }
static void meadowBlow(V3 p, float reach) { meadow::blow(p, reach); }
// ---- grass (PC and Android): tufts on the grassland round the camera, built a 16 m square at a time as you move and
// kept while near (the Xbox 360's cell renderer has its own, built with the track: see World::build) ----
#if !defined(FCF_XENOS_CULL) || defined(FCF_VK_CULL)
namespace grass {
// Rings of squares around the camera. Near: thick tufts of curved blades. Further out: thinner, bigger, flat-bladed
// tufts, to about 190 m (60 m on phones). Blades also take the ground's own colour towards the far edge. The grass program shrinks blades into the ground with distance (uGrassFade), so the near ring
// melts into the far one and the far one into the bare hillside, and a square is always built before it can be seen:
// each ring fades out a little short of its inner edge.
struct Tile { int x = 1 << 30, z = 0, gen = -1; Mesh m; };
struct Ring { float tile; int R; float step, size; int blades, mode; float in0, in1, out0, out1; std::vector<Tile> tiles; };
#ifdef FCF_MOBILE
static Ring rings[] = { { 16, 2, 1.25f, 1.0f, 3, 1, -2, -1, 18, 30 }, { 32, 2, 2.2f, 1.7f, 3, 2, 18, 30, 44, 62 } };
#else
static Ring rings[] = { { 16, 3, 0.6f, 1.0f, 5, 1, -2, -1, 26, 46 }, { 32, 3, 1.1f, 1.45f, 4, 2, 26, 46, 66, 94 }, { 48, 4, 2.0f, 2.1f, 4, 2, 66, 94, 125, 188 } };
#endif
static int built = 0, tufts = 0;
static void draw(V3 cam) {
    if (grassOff || W.flat || W.space || optGrass <= 0) return;
    static int seen = -1; if (seen != optGrass) { seen = optGrass; for (Ring& r : rings) for (Tile& t : r.tiles) t.gen = -1; }   // (the GRASS setting changed: grow it again)
    { const Ring& last = rings[sizeof rings / sizeof rings[0] - 1]; pGrass.f2("uGrassEnd", last.out1 * 0.45f, last.out1 * 0.92f); }
    for (Ring& r : rings) {
        const int N = 2 * r.R + 1; if (r.tiles.empty()) r.tiles.resize(N * N);
        int cx = (int)floorf(cam.x / r.tile), cz = (int)floorf(cam.z / r.tile), budget = 4;
        bool fresh = r.tiles[0].gen != W.gen && r.tiles[N * N - 1].gen != W.gen;   // a new world: build the lot now (the screen is still coming up)
        pGrass.v4("uGrassFade", r.in0, r.in1, r.out0, r.out1);
        for (int dz = -r.R; dz <= r.R; dz++) for (int dx = -r.R; dx <= r.R; dx++) {
            int tx = cx + dx, tz = cz + dz; Tile& t = r.tiles[(((tz % N) + N) % N) * N + (((tx % N) + N) % N)];   // (each square has its place in the ring, so moving on only rebuilds the new edge)
            if (t.x != tx || t.z != tz || t.gen != W.gen) {
                if (budget <= 0 && !fresh) { t.m.n = 0; t.x = 1 << 30; continue; }   // (four a frame: the rest next frame; they are past the fade)
                budget--; MB b; tufts += W.grassSquare(b, tx * r.tile, tz * r.tile, r.tile, r.step / sqrtf(std::max(0.25f, optGrass * 0.01f)), r.size, r.mode, 1e9f, r.blades); t.x = tx; t.z = tz; t.gen = W.gen; built++;
                if (b.idx.empty()) t.m.n = 0; else t.m.upload(b);
            }
            if (deep::outPass && deep::cropped && !deep::through(V3((tx + 0.5f) * r.tile, W.H((tx + 0.5f) * r.tile, (tz + 0.5f) * r.tile), (tz + 0.5f) * r.tile), r.tile * 0.75f + 6)) continue;   // (6.5 only what the doorway shows)
            t.m.draw();
        }
    }
}
}
#endif
// ---- 6.4 the PC's trees (engine/trees.h grows them; World::treeList says where). The near ones whole, further off with fewer,
// bigger leaves, far off as clumps, all those in one mesh, each tree its own part of it. Between two levels both are drawn,
// the finer dissolving away (uTreeK), so none is seen to change
namespace trees {
static int drawn[3] = {}, tris = 0;   // (tests)
#ifdef FCF_TREES
static Mesh kinds[treegen::KINDS][treegen::VARS][treegen::LODS]; static int triN[treegen::LODS] = {}; static Mesh far_; static std::vector<gfx::Range> part; static std::vector<uint8_t> level; static int gen = -1, snowy = -1;
static V3 tintOf(const World::TreeSpot& t) { return V3(0.5f + 0.5f * t.tint, 0.75f + 0.25f * t.tint, 1.0f) * (0.80f + 0.2f * t.tint); }
static M4 place(const World::TreeSpot& t) { return mul(translate(V3(t.x, t.y, t.z)), mul(rotY(t.yaw), scale(t.s * t.wide, t.s, t.s * t.wide))); }
static void ready() {
    if (gen == W.gen) return; gen = W.gen; const int snow = W.icy() ? 1 : 0; using namespace treegen; static MB lump[KINDS][VARS];
    if (snowy != snow) { snowy = snow; std::vector<MB> all(KINDS * VARS * LODS); jobs::parallelFor((int)all.size(), 1, [&](int a, int b) { for (int i = a; i < b; i++) grow(i / (VARS * LODS), i / LODS % VARS, i % LODS, snow != 0, all[i]); });
        for (int& n : triN) n = 0; for (int i = 0; i < (int)all.size(); i++) { triN[i % LODS] = std::max(triN[i % LODS], (int)all[i].idx.size() / 3); kinds[i / (VARS * LODS)][i / LODS % VARS][i % LODS].upload(all[i]); if (i % LODS == 2) lump[i / (VARS * LODS)][i / LODS % VARS] = all[i]; } }
    const size_t N = W.treeList.size(); part.assign(N, gfx::Range{ 0, 0 }); level.assign(N, 2); std::vector<size_t> v0(N + 1, 0), i0(N + 1, 0); for (size_t k = 0; k < N; k++) { const World::TreeSpot& t = W.treeList[k]; v0[k + 1] = v0[k] + lump[t.kind][t.var].v.size(); i0[k + 1] = i0[k] + lump[t.kind][t.var].idx.size(); part[k] = { (int)i0[k], (int)(i0[k + 1] - i0[k]) }; }
    MB m; m.v.resize(v0[N]); m.idx.resize(i0[N]); jobs::parallelFor((int)N, 64, [&](int a, int b) { for (int k = a; k < b; k++) { const World::TreeSpot& t = W.treeList[k]; const MB& l = lump[t.kind][t.var]; const float c = cosf(t.yaw), s = sinf(t.yaw), w = t.s * t.wide; const V3 tn = tintOf(t);
        for (size_t i = 0; i < l.v.size(); i++) { Vtx q = l.v[i]; const float x = q.px * w, z = q.pz * w, nx = q.nx, nz = q.nz; q.px = t.x + c * x + s * z; q.pz = t.z - s * x + c * z; q.py = t.y + q.py * t.s; q.nx = c * nx + s * nz; q.nz = -s * nx + c * nz; if (q.mat < 3.01f) { q.r *= tn.x; q.g *= tn.y; q.b *= tn.z; } m.v[v0[k] + i] = q; }
        for (size_t i = 0; i < l.idx.size(); i++) m.idx[i0[k] + i] = l.idx[i] + (unsigned)v0[k]; } });
    far_.n = 0; if (N) { auto* up = g_rtUpload; g_rtUpload = nullptr; far_.upload(m); g_rtUpload = up; }   // (the rays get each tree on its own, below)
}
static bool seen(const M4& VP, V3 c, float r) { const float* m = VP.m; const float x = m[0] * c.x + m[4] * c.y + m[8] * c.z + m[12], y = m[1] * c.x + m[5] * c.y + m[9] * c.z + m[13], w = m[3] * c.x + m[7] * c.y + m[11] * c.z + m[15]; const float kx = sqrtf(m[0] * m[0] + m[4] * m[4] + m[8] * m[8]) + 1, ky = sqrtf(m[1] * m[1] + m[5] * m[5] + m[9] * m[9]) + 1; return w > -r && fabsf(x) < w + r * kx && fabsf(y) < w + r * ky; }
enum { MAIN, SHADOW, FAR_ONLY };   // (the picture; what casts a shadow near you, and the rays' trees; clumps alone: the cube map, the far shadows)
static void draw(Prog& p, V3 cam, const M4* VP, int pass) {
    if (g_noGL || W.space || getenv("FCF_NOTREES")) return; ready(); if (W.treeList.empty()) return; const bool main = pass == MAIN, lit = p.has("uTreeK"), fine = detailHigh();
    static const char* tq = getenv("FCF_TREEQ"); static float qa = 55, qb = 190, qw = 0.45f;   /* (6.5 the user: "tree LOD changing is annoying": 34, 120 and 0.22 till then) */ if (tq) { sscanf(tq, "%f %f %f", &qa, &qb, &qw); } const float A = drawFar(fine ? qa : 16.0f), B = drawFar(fine ? qb : 62.0f), FERN = drawFar(170), band = qw, R = pass == SHADOW ? (g_rtRec ? 260.0f : 150.0f) : 1e9f; static std::vector<gfx::Range> run; run.clear(); if (main) { drawn[0] = drawn[1] = drawn[2] = tris = 0; }
    if (lit) { p.f1("uTreeK", 1); p.f1("uWind", 0.75f + 0.9f * wx().wet); p.v3("uTint", V3(1, 1, 1)); }
    for (size_t k = 0; k < W.treeList.size(); k++) { const World::TreeSpot& t = W.treeList[k]; const float dx = t.x - cam.x, dz = t.z - cam.z, d2 = dx * dx + dz * dz; if (d2 > R * R) continue; if (VP && !seen(*VP, V3(t.x, t.y + treegen::DIM[t.kind].mid * t.s, t.z), treegen::DIM[t.kind].r * t.s)) continue; const bool fern = t.kind == treegen::T_FERN; if (fern && (d2 > (main ? FERN * FERN : 45.0f * 45) || pass == FAR_ONLY)) continue; const float d = sqrtf(d2) / ((0.6f + 0.4f * t.s) * t.close);
        float k0 = main ? clampf((A * (1 + band) - d) / (A * band), 0, 1) : 0, k1 = pass == FAR_ONLY ? 0 : clampf((B * (1 + band) - d) / (B * band), 0, 1); if (!main) k1 = k1 > 0.5f ? 1.0f : 0.0f; const float up = fern && main ? clampf((FERN - sqrtf(d2)) / (FERN * 0.35f), 0, 1) : 1; if (up < 1) { k0 = 0; k1 = 1; }   /* (6.9.5 a fern comes up out of the ground as you near it; it used to be there or not at 130 m) */
        const auto one = [&](int l, float f) { if (lit) { p.f1("uTreeK", f); p.v3("uTint", tintOf(t)); } p.m4("uModel", up < 1 ? mul(place(t), scale(up, up, up)) : place(t)); kinds[t.kind][t.var][l].draw(); if (main) { drawn[l]++; tris += kinds[t.kind][t.var][l].n / 3; } };
        if (k0 > 0) one(0, k0); if (k1 > 0 && k0 < 1) one(1, k1);
        if (k1 < 1) { if (g_rtRec) { one(2, 1); continue; } if (main) { drawn[2]++; tris += part[k].count / 3; } if (!run.empty() && run.back().first + run.back().count == part[k].first) run.back().count += part[k].count; else run.push_back(part[k]); } }
    if (lit) { p.f1("uTreeK", 1); p.v3("uTint", V3(1, 1, 1)); } p.m4("uModel", ident()); if (!run.empty()) gfx::drawMeshRanges(far_.buf, run.data(), (int)run.size());
}
static void scene(V3 cam, const M4& VP, float hdr, bool mainPass) { if (mainPass && getenv("FCF_TREETRIS")) fprintf(stderr, "TREES %d %d %d: %d k triangles\n", drawn[0], drawn[1], drawn[2], tris / 1000); setCommon(pTree, VP, cam, hdr); draw(pTree, cam, deep::outPass && deep::cropped ? &deep::cullVP : &VP, mainPass ? MAIN : FAR_ONLY); }
#else
enum { MAIN, SHADOW, FAR_ONLY }; static void draw(Prog&, V3, const M4*, int) {} static void scene(V3, const M4&, float, bool) {}
#endif
}   // namespace trees
#if !defined(FCF_XENOS_CULL) || defined(FCF_VK_CULL)
static int grassTufts() { return grass::tufts; }
#else
static int grassTufts() { return 0; }
#endif
static void drawSceneBody(const M4& V, const M4& P, V3 cam, bool mainPass);
static void drawScene(const M4& V, const M4& P, V3 cam, bool mainPass) {   // (3.6.10.3 the profiler's marks name its parts; scene.h traceDraw)
    if (mainPass || !g_zoneEyeSet) { g_zoneEye = cam; g_zoneEyeSet = true; }   // (4.5 the rooms are picked round the view's own camera, whichever pass draws: a mirror's or a shadow's camera emptied them and the lobby you stood in went blue)
    prof::mark("scene: cells, sky"); drawSceneBody(V, P, cam, mainPass); prof::mark(nullptr);
}
static void drawSceneBody(const M4& V, const M4& P, V3 cam, bool mainPass) {
    // 3.6.10.20 the view from under the sea (HIGH with the simulated sea; the last part of the author's Quake 3 water mod):
    // the camera below the surface in the main picture
    underSea = mainPass && !q2Deep(cam) && wsim::can() && !W.space && W.HW(cam.x, cam.z) < -0.3f && cam.y < seaY(cam.x, cam.z, T, W.seaAmp(cam.x, cam.z));
    if (mainPass) underSeaSeen = underSea;
    ssrPass = mainPass; if (mainPass) { ssrHave = ssrCopied; ssrVP = ssrVPnext; ssrCopied = false; }
    M4 VP = mul(P, V); float hdr = 1;
#ifdef FCF_XENOS_CULL
    selectWorldCells(deep::outPass && deep::cropped ? deep::cullVP : VP, cam);
#endif
    // the sky first, over the whole screen, depth test off. (A depth-disabled sky draw with writes enabled invalidates
    // Xenos Hi-Z before the terrain prepass, so writes are off too.)
    if (DRAW_MASK & DM_SKY) {
        traceDraw("sky");
        gfx::depthWrite(false); gfx::depthTest(false);
#ifdef FCF_XENOS_LEAN
        Prog& sky = W.space ? pSkySpace : pSky;   // (3.3 the 360: the space sky is its own program, so the plain sky doesn't carry its stars)
#else
        Prog& sky = pSky;
#endif
        setCommon(sky, VP, cam, hdr);
        sky.v3("uCamR", V3(V.m[0], V.m[4], V.m[8])); sky.v3("uCamU", V3(V.m[1], V.m[5], V.m[9])); sky.v3("uCamF", V3(-V.m[2], -V.m[6], -V.m[10])); sky.f2("uTan", 1 / P.m[0], 1 / P.m[5]);
        gfx::drawFull(); gfx::depthTest(true); gfx::depthWrite(true);
    }
#ifndef FCF_GFX_XSDK
    deepart::levHdr = hdr;
#endif
    // 6.5 (the user: "when rendering inside and outside, the framerate dips") down in the base, or any Quake 2 level: the town 2 km over your head, its grass, trees and sea were all still sent
    const bool pit = mainPass && q2Deep(cam);
    if (mainPass) q2draw(VP, cam);   // 3.9.9 a Quake 2 level, if you are in it (q2level.h): drawn its own way
    if (!pit && (DRAW_MASK & (DM_TERRAIN|DM_PROPS))) {
        traceDraw("terrain+props");
#if defined(FCF_GFX_XSDK) || defined(FCF_CHUNKS) || defined(FCF_VK_CULL)
#ifdef FCF_GFX_XSDK   // (no depth prepass on phones: their tiled GPUs sort hidden pixels out themselves)
        traceDraw("terrain+props depth prepass");
        gfx::blend(gfx::B_OFF); gfx::depthTest(true); gfx::depthWrite(true); gfx::colorWrite(false);
        pDepth.use(); pDepth.m4("uVP", VP); pDepth.m4("uModel", ident()); fall::setHide(pDepth);
#ifdef FCF_XENOS_CULL
        drawWorldCells((DRAW_MASK & DM_TERRAIN) != 0, (DRAW_MASK & DM_PROPS) != 0, cam);
#else
        if(DRAW_MASK & DM_TERRAIN) W.terrain.draw();
        if(DRAW_MASK & DM_PROPS) W.props.draw();
#endif
        gfx::colorWrite(true); gfx::depthTest(true); gfx::depthWrite(false);
#else
        gfx::blend(gfx::B_OFF); gfx::depthTest(true); gfx::depthWrite(true);
#endif
        traceDraw("terrain+props world color");
#ifdef FCF_XENOS_CULL
        int terrainIndices = 0, propIndices = 0;
#ifdef FCF_XENOS_LEAN
        // back faces are dropped on the terrain and on building walls (both wound one way throughout; the road and the other props are not)
        const bool nightP = W.def->night > 0.5f;   // (3.3 by day, the programs without the headlights: half the cost a pixel)
        if (DRAW_MASK & DM_TERRAIN) { setCommon(nightP ? pGroundN : pGround, VP, cam, hdr); gfx::cull(true); drawWorldCells(true, false, cam, &terrainIndices, nullptr); gfx::cull(false); }
        if (DRAW_MASK & DM_PROPS) {   // a program per material class: each pixel pays only for its own material (pWorld paid for all three)
            setCommon(wx().wet > 0.01f ? (nightP ? pRoadWetN : pRoadWet) : (nightP ? pRoadN : pRoad), VP, cam, hdr); drawWorldCells(false, true, cam, nullptr, &propIndices, 0);
            setCommon(nightP ? pWallN : pWall, VP, cam, hdr); gfx::cull(true); drawWorldCells(false, true, cam, nullptr, &propIndices, 1); gfx::cull(false);
            setCommon(nightP ? pMiscN : pMisc, VP, cam, hdr); drawWorldCells(false, true, cam, nullptr, &propIndices, 2);
        }
#else
        setCommon(pWorld, VP, cam, hdr);
#ifdef FCF_VK_CULL
        { PROF("w: cells"); drawWorldBulk((DRAW_MASK & DM_TERRAIN) != 0, (DRAW_MASK & DM_PROPS) != 0, cam, &terrainIndices, &propIndices); }
#elif defined(FCF_CHUNKS)
        drawWorldMerged((DRAW_MASK & DM_TERRAIN) != 0, (DRAW_MASK & DM_PROPS) != 0, cam); (void)terrainIndices; (void)propIndices;
#else
        drawWorldCells((DRAW_MASK & DM_TERRAIN) != 0, (DRAW_MASK & DM_PROPS) != 0, cam, &terrainIndices, &propIndices);
#endif
        if ((DRAW_MASK & DM_PROPS) && World::SHOPS) {   // 3.8.5 phones and the web: the shops' rooms and the real windows' (the façade's squares near you), their glass over them
            { PROF("w: shops"); W.shopIn.draw(); } { PROF("w: facades"); drawFacade(cam, envPass ? 90.0f : World::LITE ? 150.0f : 280.0f); } { PROF("w: towers"); tws::draw(1, cam, envPass ? 200.0f : 2000.0f, deep::outPass && deep::cropped ? &deep::cullVP : &VP); tws::glass(cam, &VP); }
            if (W.shopGlass.n && !getenv("FCF_NOGLASS")) { gfx::blend(gfx::B_ALPHA); gfx::depthWrite(false); W.shopGlass.draw(); gfx::depthWrite(true); gfx::blend(gfx::B_OFF); } }
#ifdef FCF_VK_CULL
        // the PC's grass and the race's barriers, which the cell renderer's #ifndef branch below would otherwise skip
        if ((mainPass || deep::outPass) && (DRAW_MASK & DM_PROPS) && !grassOff) { PROF("w: grass"); if (meadow::on()) meadow::draw(VP, cam, hdr); else { setCommon(pGrass, VP, cam, hdr); pGrass.f1("uRtLoose", 2.5f); pGrass.i1("uHeight", 2); grass::draw(cam); } }
#endif
#endif
#ifdef FCF_GFX_XSDK   // the cull log (once a second): the 360 only
        static float nextCullLog = 0;
        if (mainPass && T >= nextCullLog) {
            nextCullLog = T + 1.0f;
            int lod[4] = {}, lodIndices[4] = {}, smallCells = 0;
            for (const VisibleCell& v : visibleWorldCells) { const WorldCell& c = W.worldCells[v.id]; lod[v.lod]++; lodIndices[v.lod] += c.terrain[v.lod].count; if (c.small.count && cellDistance2(c.smallBounds, cam) <= drawFar(300) * drawFar(300)) smallCells++; }
            xsdk_log_write("cull: cells=%u/%d lod=%d,%d,%d,%d lodIdx=%d,%d,%d,%d terrainIdx=%d propsIdx=%d smallCells=%d", (unsigned)visibleWorldCells.size(), NCELL, lod[0], lod[1], lod[2], lod[3], lodIndices[0], lodIndices[1], lodIndices[2], lodIndices[3], terrainIndices, propIndices, smallCells);
        }
#endif
#else
#ifdef FCF_XENOS_LEAN
        // the terrain mesh is all one material and has its own program; "world" here is road + walls + the rest, picked by
        // vMat, for the whole props mesh (pRoad, pWall, pMisc are for drawing it in per-material ranges)
        setCommon(pGround, VP, cam, hdr);
        if(DRAW_MASK & DM_TERRAIN) { gfx::cull(true); W.terrain.draw(); gfx::cull(false); }
        setCommon(pWorld, VP, cam, hdr);
        if(DRAW_MASK & DM_PROPS) W.props.draw();
#else
        setCommon(pWorld, VP, cam, hdr);
        if(DRAW_MASK & DM_TERRAIN) W.terrain.draw();
        if(DRAW_MASK & DM_PROPS) W.props.draw();
#endif
#endif
#ifdef FCF_XENOS_LEAN
        if (W.hasPlanet && (DRAW_MASK & DM_PROPS)) { traceDraw("planet"); gfx::depthWrite(true); setCommon(pPlanet, VP, cam, hdr); W.planetM.draw(); }   // (the space track's planet: its own program)
#endif
        gfx::depthWrite(true);
#else
        setCommon(pWorld, VP, cam, hdr);
        if(DRAW_MASK & DM_TERRAIN) W.terrain.draw();
        if(DRAW_MASK & DM_PROPS) { W.props.draw(); W.shopIn.draw(); drawFacade(cam, envPass ? 90.0f : World::LITE ? 150.0f : 280.0f); tws::draw(1, cam, envPass ? 200.0f : 2000.0f, &VP); }   // (3.8.5 phones: nearer)   // (3.7.3 the shops behind the windows; 3.8.0 the façades near you)
#ifndef FCF_XENOS_CULL
        if ((mainPass || deep::outPass) && (DRAW_MASK & DM_PROPS) && !grassOff) { PROF("w: grass"); if (meadow::on()) meadow::draw(VP, cam, hdr); else { setCommon(pGrass, VP, cam, hdr); pGrass.f1("uRtLoose", 2.5f); pGrass.i1("uHeight", 2); grass::draw(cam); } }
        if (DRAW_MASK & DM_PROPS) { setCommon(pWorld, VP, cam, hdr); tws::glass(cam, &VP); }
        if ((DRAW_MASK & DM_PROPS) && W.shopGlass.n && !getenv("FCF_NOGLASS")) { setCommon(pWorld, VP, cam, hdr); gfx::blend(gfx::B_ALPHA); gfx::depthWrite(false); W.shopGlass.draw(); gfx::depthWrite(true); gfx::blend(gfx::B_OFF); }   // (3.7.3 their glass, over them)   // (3.7.1 the grass: the traced light of the ground it grows from)
#endif
#endif
    }
    if (!pit && (DRAW_MASK & DM_PROPS)) { PROF("w: trees"); trees::scene(cam, VP, hdr, mainPass || deep::outPass); }   // (6.4)
    if ((mainPass || deep::outPass) && (DRAW_MASK & DM_PROPS)) { deep::draw(VP, cam, hdr); setCommon(pWorld, VP, cam, hdr); }   // (6.4)
    if (!pit && (DRAW_MASK & DM_PROPS) && fall::n) {   // fallen buildings (collapse.h): the block sinking into its dust, then the rubble
        traceDraw("fallen buildings"); gfx::depthWrite(true);
#ifdef FCF_XENOS_LEAN
        { Prog& fw = W.def->night > 0.5f ? pWallN : pWall; Prog& fm = W.def->night > 0.5f ? pMiscN : pMisc; setCommon(fw, VP, cam, hdr); setCommon(fm, VP, cam, hdr); fall::draw(fw, fm); }
#else
        setCommon(pWorld, VP, cam, hdr); fall::draw(pWorld, pWorld, &VP); crumble::glass(pWorld, &VP);
#endif
    }
    if ((DRAW_MASK & DM_EFFECTS) && mainPass && !pit && !marks.empty()) {   // skid marks
        traceDraw("marks");
        gfx::blend(gfx::B_ALPHA); gfx::depthWrite(false); gfx::offset(-2, -2);
        setCommon(pMark, VP, cam, hdr);
        if (marksDirty) { gfx::data(markBuf, marks.data(), marks.size() * 4, false); marksDirty = false; }
        gfx::draw(markBuf, 0, (int)(marks.size() / 11)); gfx::offset(0, 0); gfx::depthWrite(true); gfx::blend(gfx::B_OFF);
    }
    if ((DRAW_MASK & DM_EFFECTS) && (mainPass || deep::outPass)) {   // a soft dark patch under every car, laid on the ground it stands on: without it the sun's shadow can sit a little apart and the car seems to hover
        traceDraw("shadow patches");
        static std::vector<float> ao; ao.clear();
        auto patch = [&](const Car& c) {
            if (c.dead) return; const CarSpec& S = SPECS[c.type]; V3 f(sinf(c.yaw), 0, cosf(c.yaw)), sd(cosf(c.yaw), 0, -sinf(c.yaw));
            float g0 = W.ground(c.pos.x, c.pos.z, c.pos.y + 0.6f), up = c.pos.y - g0; if (up > 6 || (g0 < -0.05f && !W.dry(c.pos.x, c.pos.z))) return;
            float a = 0.62f * clampf(1 - up / 4, 0, 1), hl = (S.wbF + S.wbR) * 0.5f + 1.25f, hw = S.tw + 0.75f, mid = (S.wbF - S.wbR) * 0.5f; static const float cu[6] = { -1, 1, 1, -1, 1, -1 }, cv[6] = { -1, -1, 1, -1, 1, 1 };
            for (int k = 0; k < 6; k++) { V3 q = c.pos + f * (mid + cv[k] * hl) + sd * (cu[k] * hw); q.y = W.ground(q.x, q.z, c.pos.y + 0.6f) + 0.035f; if (fabsf(q.y - g0) > 1.2f) q.y = g0 + 0.035f;
                float d[11] = { q.x, q.y, q.z, cu[k], cv[k], 0.0f, 0.0f, 0.0f, a, 0, 1 }; ao.insert(ao.end(), d, d + 11); }
        };
        if (playerCarDrawn()) patch(player); if (showAI()) for (auto& a : ai) patch(a); if (netRace) for (auto& r : nc.r) if (r.present && r.racing) patch(r.car);
        footShadows(ao);
        if (!ao.empty()) {
            gfx::blend(gfx::B_ALPHA); gfx::depthWrite(false); gfx::offset(-2, -2);
            setCommon(pMark, VP, cam, hdr); gfx::data(partBuf, ao.data(), ao.size() * 4, true);
            gfx::draw(partBuf, 0, (int)(ao.size() / 11)); gfx::offset(0, 0); gfx::depthWrite(true); gfx::blend(gfx::B_OFF);
        }
    }
    // 6.6 (the user: "when your in the corridor coming out, the car appears and the fog. Can we draw the weather and car position from further back") through a doorway of the base's too (deep::outPass)
    const bool seenOut = mainPass || deep::outPass;
    if (seenOut && (DRAW_MASK & DM_CARS)) {
        traceDraw((DRAW_MASK & DM_SINGLE_CAR) ? "car" : "cars");
#if !defined(FCF_GLES) && !defined(FCF_GFX_XSDK) && !defined(__EMSCRIPTEN__)
        carTessPass = gl4on && pCarT.id && detailHigh() && !g_noCarTess && !envPass;
        if (carTessPass) { setCommon(pCarT, VP, cam, hdr); pCarT.i1("uEnv", 1); pCarT.f1("uTessK", 1.0f); pCarT.f1("uBurnt", 0); pCarT.f1("uGone", 0); }
#endif
        setCommon(pCar, VP, cam, hdr); pCar.i1("uEnv", 1);
        if (DRAW_MASK & DM_SINGLE_CAR) drawCar(player, pCar, true);
        else drawCars(pCar, true, playerCarDrawn());
        carTessPass = false;
    }
    if (seenOut && (DRAW_MASK & DM_CARS)) { setCommon(pCar, VP, cam, hdr); pCar.i1("uEnv", 1); ualb::drawGlass(pCar); }   // 5.6.0 the fighters' glass chests, over what is in and behind them
    if (seenOut && (DRAW_MASK & DM_WRECKAGE)) {
        traceDraw("wreckage+pickups");
        setCommon(pCar, VP, cam, hdr); pCar.i1("uEnv", 1); drawWreckage(pCar, true);
        pCar.v3("uPaint", PAINTS[7]); pCar.f1("uChrome", 1); pCar.f1("uBrake", 0);
        for (size_t k = 0; k < W.keys.size(); k++) if (!(keysGot[W.id] >> k & 1)) { pCar.m4("uModel", mul(translate(W.keys[k] + V3(0, 0.25f * sinf(T * 2 + k), 0)), mul(rotY(T * 2.2f + k), scale(1.9f, 1.9f, 1.9f)))); keyMesh.draw(); }
    }
#ifndef FCF_GFX_XSDK
    if (mainPass && q2Deep(cam)) {   // 6.2 a Quake 2 level's pools and its glass (q2pool.h), over whoever is in them; on HIGH they look through a copy of the picture so far, as the sea does
        q2::pool::View v; v.scene = sceneFBO; v.w = lastRW; v.h = lastRH; q2::pool::ensure();
#if !defined(FCF_GLES) && !defined(__EMSCRIPTEN__)
        if (refrFBO && hdr > 0.5f && detailHigh() && !wsim::cliNoRefr && q2::pool::anySeen(VP, cam)) { copyTarget(sceneFBO, refrFBO, lastRW, lastRH); gfx::use(sceneFBO, lastRW, lastRH); v.refr = refrTex; v.dep = refrDep; }
#endif
        q2::pool::draw(VP, cam, T, v); q2::drawGlass(VP, cam); }
#endif
    if(!pit && (DRAW_MASK & DM_WATER)) { traceDraw("water");
        // 3.6.10.3 HIGH on OpenGL 4.x: the ripples simulated and the sea tessellated (watersim.h); not in the reflection cube's passes
        bool sim = wsim::can() && !envPass && !W.space;
#if !defined(FCF_GLES) && !defined(FCF_GFX_XSDK) && !defined(__EMSCRIPTEN__)
        if (sim) {   // wakes: a car or a person moving through the water pushes it
            auto wake = [](V3 p, V3 v, float r, bool swim = false) { float sp = sqrtf(v.x * v.x + v.z * v.z); if (sp > 1.5f && W.HW(p.x, p.z) < -0.05f && p.y < 1.2f) wsim::splash(p.x, p.z, swim ? r * 0.75f : r, std::min(0.05f, sp * (swim ? 0.0012f : 0.004f))); };   // (5.4.1 the user: swimming "needs to leave a little less dimple in the water": a swimmer floats, it does not wade, so a third of the push)
            if (me.on) { if (!jet::isRiding()) wake(me.pos, me.vel, 0.9f, me.swim); } else wake(player.pos, player.vel, 1.8f);   // (3.6.10.34 the jetski's wake is wake::)
            if (showAI()) for (int i = 0; i < NAI; i++) if (!ai[i].dead) wake(ai[i].pos, ai[i].vel, 1.8f);   // (3.6.10.44 only while they're there: hidden after the race, they kept pushing the water down where they stopped)
            for (int i = 1; i < NSLOT; i++) if (fighters[i].on && fighters[i].alive) wake(fighters[i].pos, fighters[i].vel, 0.9f, fighters[i].swim);   // (3.6.10.20 the mini Wardens and anyone else on foot)
            wsim::step(cam, T, W.htex, W.space ? 0.0f : tideNow(T));
        }
#endif
        // 3.6.10.13 refraction: what has been drawn so far (the sea bed, the fish, anything in the water) and its depth are
        // copied, and the sea's shader looks through the surface at them, bent by its slope and dimmed by the water between
        bool refr = false;
#if !defined(FCF_GLES) && !defined(FCF_GFX_XSDK) && !defined(__EMSCRIPTEN__)
        refr = sim && mainPass && refrFBO && hdr > 0.5f && !wsim::cliNoRefr;
        if (refr) {
            setCommon(pCar, VP, cam, hdr); pCar.i1("uEnv", 1); drawSeaFish(pCar, cam);
            copyTarget(sceneFBO, refrFBO, lastRW, lastRH); gfx::use(sceneFBO, lastRW, lastRH);
        }
        else if (mainPass && !envPass && refrFBO && hdr > 0.5f && detailHigh() && !g_noSSR && wx().wet > 0.01f) { copyTarget(sceneFBO, refrFBO, lastRW, lastRH); gfx::use(sceneFBO, lastRW, lastRH); }   // (3.6.10.22 no sea to look through here, but the wet road wants the picture next frame)
        if (mainPass && refrFBO && (refr || (detailHigh() && wx().wet > 0.01f))) { ssrCopied = true; ssrVPnext = VP; }
#endif
        Prog& pw = sim ? pWaterT : pWater; pw.use(); gfx::blend(gfx::B_ALPHA);
#if !defined(FCF_GLES) && !defined(FCF_GFX_XSDK) && !defined(__EMSCRIPTEN__)
        if (sim) { pw.f1("uUnder", underSea ? 1.0f : 0.0f); pw.f1("uRefr", refr ? 1.0f : 0.0f); pw.f1("uSSR", g_noSSR ? 0.0f : 1.0f); if (refr) { gfx::bind(11, refrTex); gfx::bind(12, refrDep); pw.i1("uRefrTex", 11); pw.i1("uRefrDep", 12); pw.v4("uRefrPx", 1.0f / lastRW, 1.0f / lastRH, 0.3f, 6000.0f); pw.m4("uIVP", inverse(VP)); }
            // 3.7.1 the traced refraction (rt.h), on unit 13 (the people's materials' and the fog's: neither is drawn with the sea; each binds its own)
            bool rr = rtFrameOn && mainPass && !envPass && !underSea && (rt::features() & 4) && rt::bindRefr(13); rtRefrOn = rr; pw.i1("uRtRefrOn", rr ? 1 : 0);
            if (rr) { pw.i1("uRtRefr", 13); pw.f2("uRtRScr", rtScrW, rtScrH); } }
#endif
        setCommon(pw, VP, cam, hdr); pw.i1("uHeight", 2); pw.f1("uSea", seaNow()); pw.f1("uSwell", W.space ? 0.0f : swellNow()); pw.f1("uTide", W.space ? 0.0f : tideNow(T));
        {   // 3.6.10.34 a boat's wake: its points newest first (the 360's lean shader takes every other one, 8) and the stern
#if !defined(FCF_GLES) && !defined(FCF_GFX_XSDK) && !defined(__EMSCRIPTEN__)   // (a PC: worked out on every pixel; elsewhere strips, below)
            for (int i = 0; i < wake::N; i++) { float x = 0, z = 0, r = 0, a = 0; char nm[8]; snprintf(nm, sizeof nm, "uWk%d", i);
                if (!wake::ring(i, T, x, z, r, a)) x = z = r = a = 0; pw.v4(nm, x, z, r, a); }
            pw.v4("uWkHead", wake::trails[0].sternX, wake::trails[0].sternZ, wake::trails[0].sternA, 0);
#endif
        }
        { const LakeWaves& L = lakeW; pw.v4("uLakeA", L.cx, L.cz, L.rx, L.rz); pw.v4("uLakeB", L.a0, L.kx0, L.kz0, L.w0); pw.v4("uLakeC", L.a1, L.kx1, L.kz1, L.w1);
          pw.v4("uLakeD", L.a2, L.kx2, L.kz2, L.w2); pw.v4("uLakeE", L.a3, L.kx3, L.kz3, L.w3); pw.v4("uLakeF", L.d2, L.d3, L.defK, 0);   // (3.6.10.52 the rolls; the sea's zones)
          { static const char* NN[4] = { "uShN0", "uShN1", "uShN2", "uShN3" }; static const char* WW[4] = { "uShW0", "uShW1", "uShW2", "uShW3" };   // (3.6.10.68 the shoals' lee)
            for (int i = 0; i < 4; i++) { pw.v4(NN[i], shoalSel[i][0], shoalSel[i][1], shoalSel[i][2], shoalSel[i][3]); pw.v4(WW[i], shoalSel[i][4], shoalSel[i][5], 0, 0); } }
          pw.v4("uSea0", L.sea[0], L.sea[1], L.sea[2], L.sea[3]); pw.v4("uSea1", L.sea[4], L.sea[5], L.sea[6], L.sea[7]); pw.v4("uSea2", L.sea[8], L.sea[9], L.sea[10], L.sea[11]); pw.v4("uSea3", L.sea[12], L.sea[13], L.sea[14], L.sea[15]); }   // (3.6.10.26 the jetski course's waves)
#ifndef FCF_GFX_XSDK
        pw.f1("uRipScale", std::max(0.1f, optRings * 0.01f)); pw.f1("uRipAmp", optRings * 0.01f * RINGS_GAIN);
        for (int i = 0; i < 8; i++) {
            const ripple::R& r = ripple::rs[i];
            float age = T - r.t0;
            bool on = age >= 0 && age < ripple::LIFE && optRings > 0;
            char nm[8];
            snprintf(nm, sizeof nm, "uRip%d", i);
            pw.v4(nm, r.x, r.z, on ? age : 0.0f, on ? r.amp : 0.0f);
        }
#endif
#if !defined(FCF_GLES) && !defined(FCF_GFX_XSDK) && !defined(__EMSCRIPTEN__)
        if (sim) { wsim::bindTo(pw, 9); drawMeshPatches(W.water.buf, W.water.n); } else
#endif
        W.water.draw();
        // 3.6.10.34 a boat's wake on the 360, a phone or the web: strips of foam laid on the water (as skid marks are), only
        // where the wake is: the churned trail from the stern along its points, and the V's two arms where each ring's
        // edge piles up (70 degrees off the way it went: the rings' speed is a third of the boat's). A PC works yours out
        // on every pixel (FS_WATER wk()) and moves the surface; 3.6.10.36 every other boat's (a water race's riders) is
        // strips there too. A few triangles a boat, anywhere
#if defined(FCF_GLES) || defined(FCF_GFX_XSDK) || defined(__EMSCRIPTEN__)
        const int firstStrip = 0;
#else
        const int firstStrip = 1;
#endif
        if (!envPass && wake::made > 0) {
            static std::vector<float> st; st.clear(); const V3 foam(0.92f, 0.95f, 1.0f);
            auto y = [](float x, float z) { return seaY(x, z, T, W.seaAmp(x, z)) + 0.07f; };
            auto quad1 = [&](V3 a, V3 b, V3 na, V3 nb, float wa, float wb, float aa, float ab, float ya, float yb) {   // (one flat piece: 3.6.10.43 the water's height once a point)
                V3 p[4] = { a - na * wa, a + na * wa, b - nb * wb, b + nb * wb }; float u[4] = { -1, 1, -1, 1 }, al[4] = { aa, aa, ab, ab }, hy[4] = { ya, ya, yb, yb }; static const int ix[6] = { 0, 1, 3, 0, 3, 2 };
                for (int k : ix) { float d[11] = { p[k].x, hy[k], p[k].z, u[k], 0, foam.x, foam.y, foam.z, al[k], 0, 0 }; st.insert(st.end(), d, d + 11); } };
            // (a piece of strip from a to b, half-widths wa wb across na nb, alpha aa ab; the water's height at a and b. 3.6.10.65 the user: square bands
            // over the water on Android. A piece ran straight from one wake point to the next, metres apart at speed, so it cut through the swell: under
            // the crests, over the troughs, slabs of foam with straight edges. Now cut every 2 m, each cut at the sea's height there)
            auto quad = [&](V3 a, V3 b, V3 na, V3 nb, float wa, float wb, float aa, float ab, float ya, float yb) {
                int m = std::min(12, std::max(1, (int)ceilf(flatDist(a, b) / 1.5f))); V3 pa = a, pn = na; float pw = wa, pal = aa, py = ya;
                for (int j = 1; j <= m; j++) { float t = (float)j / m; V3 q = a + (b - a) * t, qn = na + (nb - na) * t; float ql = len(qn); qn = ql > 0.01f ? qn * (1 / ql) : nb;
                    float qw = wa + (wb - wa) * t, qa = aa + (ab - aa) * t, qy = j == m ? yb : y(q.x, q.z);
                    if (j < m) { uint32_t hh = (uint32_t)(int)floorf(q.x * 0.7f) * 73856093u ^ (uint32_t)(int)floorf(q.z * 0.7f) * 19349663u; hh ^= hh >> 13; hh *= 0x5bd1e995u; hh ^= hh >> 15; qa *= 0.35f + 0.65f * (float)(hh & 1023) / 1023.0f; }   // (foam comes in patches: fixed to the water, so it doesn't shimmer)
                    quad1(pa, q, pn, qn, pw, qw, pal, qa, py, qy);
                    pa = q; pn = qn; pw = qw; pal = qa; py = qy; } };
            for (int tr = firstStrip; tr < wake::TRAILS; tr++) {
                if (tr >= 1 && tr <= NAI && !showAI()) continue;   // (3.6.10.44 the others' wakes go with them after the race)
            const wake::Trail& TR = wake::trails[tr]; if (!TR.made) continue;
            if (flatDist(V3(TR.sternX, 0, TR.sternZ), cam) > 350 && TR.sternA > 0) continue;   // (far off: not worth its triangles)
            struct K { V3 p, dir; float r, a; bool on; float y; }; K ks[wake::N + 1]; int n = 0;   // (3.6.10.65 a: also faded by how far back along the wake it is)
            ks[n++] = { V3(TR.sternX, 0, TR.sternZ), V3(), wake::R0, TR.sternA, TR.sternA > 0, y(TR.sternX, TR.sternZ) };
            for (int k = 0; k < wake::N; k++) { float x, z, r, a; if (!wake::ring(tr, k, T, x, z, r, a)) break; ks[n++] = { V3(x, 0, z), V3(), r, a, true, y(x, z) }; }
            for (int i = 1; i < n; i++) { V3 d = ks[i - 1].p - ks[i].p; float l = len(d); ks[i].dir = l > 0.01f ? d * (1 / l) : (i > 1 ? ks[i - 1].dir : V3(0, 0, 1)); }
            if (n > 1) ks[0].dir = ks[1].dir;
            { float back = 0; for (int i = 1; i < n; i++) { back += flatDist(ks[i].p, ks[i - 1].p); ks[i].a *= clampf(1 - back / 14.0f, 0, 1); } }   // (3.6.10.65 square bands, the user: at a race's speed the points lie far apart and the strips ran 40 m back, straight; now none past 14 m)
            for (int i = 0; i + 1 < n; i++) {
                const K& A = ks[i]; const K& B = ks[i + 1]; if (!A.on && i > 0) continue;
                V3 na(A.dir.z, 0, -A.dir.x), nb(B.dir.z, 0, -B.dir.x);
                auto trailA = [](const K& k) { return clampf(1.4f * k.a * clampf(1 - k.r * 0.11f, 0, 1), 0, 0.30f); };   // (3.6.10.65 fainter, and gone by 9 m out, not 18: at a race's speed it lay 35 m behind a rider, a pale slab 4 m wide)
                quad(A.p, B.p, na, nb, std::min(1.1f, 0.35f + 0.06f * A.r), std::min(1.1f, 0.35f + 0.06f * B.r), i == 0 ? trailA(B) : trailA(A), trailA(B), A.y, B.y);   // the churned trail (3.6.10.65 at most 2.2 m across, not 4.4: square bands, the user)
                for (int s = -1; s <= 1; s += 2) {   // the V's arms: each ring's edge 70 degrees off its way, joined to the next one's
                    auto arm = [&](const K& k) { V3 nn(k.dir.z, 0, -k.dir.x); return k.p + (k.dir * 0.33f + nn * (0.943f * s)) * k.r; };
                    auto armA = [](const K& k) { return clampf(1.1f * k.a * clampf(1 - k.r * 0.10f, 0, 1) * clampf((k.r - 1.0f) / 2.0f, 0, 1), 0, 0.24f); };   // (fading in off the hull)
                    if (i == 0) continue; V3 pa = arm(A), pb = arm(B), dd = pb - pa; float l = len(dd); if (l < 0.01f) continue; V3 ac = dd * (1 / l), across(ac.z, 0, -ac.x);
                    float aa = armA(A), ab = armA(B); if (aa < 0.004f && ab < 0.004f) continue;   // (3.6.10.43 faded to nothing: no triangles, no heights)
                    quad(pa, pb, across, across, std::min(0.55f, 0.18f + 0.03f * A.r), std::min(0.55f, 0.18f + 0.03f * B.r), aa, ab, y(pa.x, pa.z), y(pb.x, pb.z));   // (3.6.10.65 a line of foam, not a band)
                }
            }
            }
#ifdef FCF_GFX_XSDK
            { static bool said = false; if (!said && !st.empty()) { said = true; xsdk_log_write("marine: wake strips, %u vertices", (unsigned)(st.size() / 11)); } }
#endif
            if (!st.empty()) { gfx::blend(gfx::B_ALPHA); gfx::depthWrite(false); gfx::offset(-2, -2); setCommon(pMark, VP, cam, hdr);
                gfx::data(partBuf, st.data(), st.size() * 4, true); gfx::draw(partBuf, 0, (int)(st.size() / 11)); gfx::offset(0, 0); gfx::depthWrite(true); gfx::blend(gfx::B_OFF); }
        }
    }
#if !defined(FCF_XENOS_CULL) || defined(FCF_VK_CULL)
    if (!pit && (DRAW_MASK & DM_PROPS) && W.barM.n) { setCommon(pWorld, VP, cam, hdr); gfx::blend(gfx::B_ADD); gfx::depthWrite(false); gfx::drawMesh(W.barM.buf, W.barM.n); gfx::depthWrite(true); gfx::blend(gfx::B_OFF); }   // (5.1.7 the race's barriers after the sea: drawn before it (they write no depth), the water's refraction copy took them under the surface and the sea covered them)
#endif
    if (W.space && W.hasSlime && (DRAW_MASK & DM_PROPS)) {   // the see-through road, over the planet and the stars
        traceDraw("slime"); gfx::depthWrite(false);
#ifdef FCF_XENOS_LEAN
        gfx::blend(gfx::B_PREMUL); setCommon(pSlime, VP, cam, hdr);
#else
        gfx::blend(gfx::B_ALPHA); setCommon(pWorld, VP, cam, hdr);
#endif
        W.slime.draw(); gfx::depthWrite(true); gfx::blend(gfx::B_OFF); }
    if (mainPass && secret::shown() && (DRAW_MASK & DM_EFFECTS)) { traceDraw("ufo beam"); setCommon(pWorld, VP, cam, hdr); if (pWorld.has("uHideN")) pWorld.f1("uHideN", 0); secret::drawBeam(pWorld); }   // (the beam is not the town: no flattening)
    if ((DRAW_MASK & DM_WATER) && mainPass && !W.glassV.empty() && len(cam - glassMid()) < 900) {   // the tunnel's glass, over the sea and the fish outside it
        traceDraw("glass"); setCommon(pGlass, VP, cam, hdr); gfx::blend(gfx::B_PREMUL); gfx::depthWrite(false);
        gfx::data(partBuf, W.glassV.data(), W.glassV.size() * 4, true); gfx::draw(partBuf, 0, (int)(W.glassV.size() / 11)); gfx::depthWrite(true); gfx::blend(gfx::B_OFF);
        // the fish outside: drawn after the glass (or it would hide them), so they get their own sea: the fog is the
        // water's colour and thick, so the near ones are clear and the far ones fade into the blue
        setCommon(pCar, VP, cam, hdr); pCar.v3("uSkyHor", V3(0.03f, 0.20f, 0.27f)); pCar.f1("uFogDen", 0.03f); drawFish(pCar); setCommon(pCar, VP, cam, hdr);
        gfx::blend(gfx::B_ALPHA);
    }
    if ((DRAW_MASK & DM_EFFECTS) && seenOut && (!parts.empty() || jetdrop::fxOn() || mini::fxOn() || lz::fxOn() || portal::fxOn() || q2fxOn())) {
        traceDraw("particles");
        V3 R(V.m[0], V.m[4], V.m[8]), U(V.m[1], V.m[5], V.m[9]), F(-V.m[2], -V.m[6], -V.m[10]); static std::vector<float> pv; pv.clear();
        for (auto& p : parts) {
            float t = 1 - p.life / p.maxLife, a = p.a * (1 - t) * std::min(1.0f, t * 12); static const float cu[6] = { -1, 1, 1, -1, 1, -1 }, cv[6] = { -1, -1, 1, -1, 1, 1 };
            V3 pr = R * p.size, pu = U * (p.size * (p.add > 0.5f ? 1.0f : 1.0f)); float off = p.add > 0.5f ? 0 : 0.75f;
            if (p.stretch > 0) {   // a rain streak: at least about a pixel wide however far off (thinner ones flickered out between pixels, worst at the 360's
                                   // resolution with no MSAA), dimmed to match so the rain is as heavy as before
                V3 d = norm(p.v - rainRel); float hw = p.size * 0.12f, mw = len(p.p - cam) * RAIN_MINW; if (mw > hw) { a *= hw / mw; hw = mw; }
#ifdef FCF_GFX_XSDK
                a *= 2.4f;   // and brighter there: the 360's tone curve flattens faint additive streaks
#endif
                pr = norm(cross(d, F)) * hw; pu = d * (p.size * p.stretch * RAIN_LEN); off = 0; }
            // (on the 360 a streak's corners carry v near 0, so the particle shader's round fade runs across the streak only and the
            // whole length shows; with v at +-1 only its middle survived, which is why the 360's rain was so faint)
            float vs = p.stretch > 0 ? RAIN_V : 1.0f;
            for (int k = 0; k < 6; k++) { V3 q = p.p + pr * cu[k] + pu * (cv[k] + off); float d[11] = { q.x, q.y, q.z, cu[k], cv[k] * vs, p.col.x, p.col.y, p.col.z, a, p.seed, p.add }; pv.insert(pv.end(), d, d + 11); }
        }
        jetdrop::fxQuads(pv, R, U, cam); mini::fxQuads(pv, R, U, cam); lz::fxQuads(pv, R, U, cam); portal::fxQuads(pv, R, U, cam); q2fx(pv, R, U);   // (3.6.10.45 free roam's portal: its vortex)   // (2.9: the snipers' lasers, the charge at a mini Warden's muzzle)
        setCommon(pPart, VP, cam, hdr); gfx::blend(gfx::B_PREMUL); gfx::depthWrite(false);
        gfx::data(partBuf, pv.data(), pv.size() * 4, true);
        gfx::draw(partBuf, 0, (int)(pv.size() / 11)); gfx::depthWrite(true);
    }
    if ((DRAW_MASK & DM_EFFECTS) && mainPass) { traceDraw("ring"); drawRing(VP, cam, hdr); }
    gfx::blend(gfx::B_OFF);
}

