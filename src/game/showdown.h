// showdown.h - the showdown that ends a rampage race. The top five finishers settle it on foot, somewhere new each race:
//   DRIVE  over the line, a ring goes up somewhere on the map, usually off the road. Drive to it any way you like (a
//          marker shows where), get out, and start collecting: pick-ups are already lying inside it
//   PREP   once all five cars are in the ring, 20 seconds to arm yourself and find a place to stand; nobody can shoot yet
//   FIGHT  the ring closes (and closes hard once two are left); outside it you burn
//   OVER   the last one standing takes the win, then the results
// Pick-ups come back a while after they are taken. A gun can only be picked up by someone who has found the keys for it
// (fighter.h); with no keys at all it is fists. Race places matter: the winner starts with 50 armour, second with 25.
// The bots are fighters like you (foot.h); only their FootIn comes from botThink instead of the controls.
#pragma once
static float scopeK(); static V3 scopeEye(); static bool scopeWanted(); static float scopeEase = 0;   // (scopeEase: eased in footFrame, about 0.45 s up to the eye, a quarter second back down)   // (2.9.9.27, below: the AK's scope)

static const float SH_PREP_LEN = net::SD_PREP_LEN, SH_DRIVE_MAX = net::SD_DRIVE_MAX, SH_RESPAWN = net::SD_RESPAWN;   // the countdown; the longest the drive may take; seconds before a pick-up comes back
static const float SH_RING0 = net::SD_RING0, SH_RING_MID = net::SD_RING_MID, SH_RING_END = net::SD_RING_END, SH_SHRINK = net::SD_SHRINK;      // ring radius: at first, after SH_SHRINK seconds of fighting, once two are left
static const float SH_BURN = 6, SH_BURN_EVERY = 0.5f;                                      // health lost each half second outside the ring
static void nadeStep(float dt); static int nadeMax();   // (grenade.h, 2.9.9.29)
static_assert(G_LAUNCHER == net::SD_SLOW_KIND, "the server slows the grenade launcher's return by its number");
enum { D_MED = NGUNS, D_ARMOUR, D_AMMO, D_HELMET, D_BOOTS, D_PANTS, D_HOLO, D_IRSCOPE, D_SUPP, D_GOGGLES, D_KEY };   // (6.6 D_KEY the battle royale's bunker key: offline, yours alone)   // (5.8.0 the IR goggles last)   // (5.7.0 the attachments after them)
static bool isKit(int k) { return k == D_HOLO || k == D_IRSCOPE || k == D_SUPP || k == D_GOGGLES; }   // (5.6.1 D_ARMOUR is the flak jacket; the helmet, the boots and the kevlar pants after it)
static bool isGear(int k) { return k == D_ARMOUR || k == D_HELMET || k == D_BOOTS || k == D_PANTS; }
static const char* dropName(int k) { return k == D_MED ? "MEDKIT  +50" : k == D_ARMOUR ? "FLAK JACKET" : k == D_HELMET ? "HELMET" : k == D_BOOTS ? "BOOTS" : k == D_PANTS ? "KEVLAR PANTS" : k == D_AMMO ? "AMMO" : k == D_HOLO ? "HOLOGRAPHIC SIGHT" : k == D_IRSCOPE ? "IR SCOPE" : k == D_SUPP ? "SUPPRESSOR" : k == D_GOGGLES ? "IR GOGGLES  [H]" : k == D_KEY ? "BUNKER KEY" : ""; }
static V3 gearCol(int k) { return isKit(k) ? V3(2.8f, 0.9f, 2.4f) : k == D_HELMET ? V3(1.2f, 2.6f, 1.0f) : k == D_BOOTS ? V3(2.6f, 1.6f, 0.6f) : k == D_PANTS ? V3(1.0f, 1.8f, 2.6f) : V3(0.6f, 1.6f, 3); }   // (each piece's sparks and its mark on the map)   // (D_AMMO: 2.4, out in the town: a box of rounds for every gun you have)                                                          // pick-ups: a gun (its Gun number), a medkit, body armour
struct Tumble { V3 to; float t = -1; };   // 6.9.6 loot thrown out of a falling building: where to, how long since (crumble.h)
struct Drop { V3 p; int kind; int idx = -1; float back = 0; int rar = 0; Tumble tum = {}; };   // rar: a gun's rarity (2.7, dropRar)   // idx: its number (online, on the server); back: seconds until it is there again (0: it is there)
static std::vector<Drop> drops;
static V3 shdSite; static float shdSiteS = 0, shdT = 0, shdRing = SH_RING0, shdRingTgt = SH_RING0, shdOverT = 0, footTurn = 0;
static float sdSite = -1, shdPrepAt = -1; static int shdBack = 0;   // --sdsite U (tests): put the ring that far round the lap. Test metrics: when the countdown began, pick-ups that have come back
static int shdWinner = -1, shdRacePlace = 0, sdPlace = 1; static bool shdResult = false, sdNow = false;   // shdResult: the results screen shows the showdown; sdNow, sdPlace: --sdnow, --sdplace N (tests)
static Mesh padMesh, medMesh, vestMesh, ammoMesh; static Prog pRing;
static bool testStick = false; static float stickX = 0, stickY = 0;
static const char* ORD[NFIGHT + 1] = { "", "1ST", "2ND", "3RD", "4TH", "5TH" };
static void setCommon(Prog& p, const M4& VP, V3 cam, float hdr);
static void panel(float x, float y, float w, float h, float a);
static void fmtTime(char* b, float t);
static void netShdFrame(float dt); static void netStepRemote(Fighter& f, float dt); static bool netRush = false;   // netshd.h
// 2.7 a gun's rarity comes from a hash of where it lies and what it is: every game that knows the spot (online, from the
// server's floats) rolls the same, and nothing is taken from grng
static int dropRar(const Drop& d) { if (d.kind >= NGUNS) return R_COMMON; unsigned u[3]; memcpy(u, &d.p.x, 4); memcpy(u + 1, &d.p.z, 4); u[2] = (unsigned)d.kind;
    return rarRoll(u[0] * 2654435761u ^ (u[1] + 0x9e3779b9u + (u[0] << 6)) ^ u[2] * 40503u); }
static int dropsThere() { int n = 0; for (auto& d : drops) if (d.back <= 0) n++; return n; }

// ---- setting the scene ----
static bool shdFree(V3 p) {   // open, dry ground at street level, clear of the other pick-ups
    if (W.H(p.x, p.z) < 0.05f || solidAt(p + V3(0, 1.0f, 0), true) || fabsf(p.y - shdSite.y) > 4) return false;
    for (auto& d : drops) if (flatDist(d.p, p) < 5) return false;
    return true;
}
static V3 shdSpot(float lo, float hi) {
    for (int tries = 0; tries < 80; tries++) {
        float a = grng.r(0, 2 * (float)M_PI), r = grng.r(lo, hi); V3 p(shdSite.x + sinf(a) * r, 0, shdSite.z + cosf(a) * r); p.y = W.ground(p.x, p.z, shdSite.y + 1.5f);
        if (shdFree(p)) return p;
    }
    return shdSite;
}
static void shdDrops() {
    drops.clear();
    for (int kind : { (int)G_RIFLE, (int)G_RIFLE, (int)G_SMG, (int)G_SMG, (int)G_SHOTGUN, (int)G_SHOTGUN, (int)G_LAUNCHER, (int)G_SNIPER, (int)D_MED, (int)D_MED, (int)D_ARMOUR, (int)D_ARMOUR }) {
        Drop d = { shdSpot(kind == G_LAUNCHER ? 3.0f : 8.0f, 36), kind }; d.idx = (int)drops.size(); d.rar = dropRar(d); drops.push_back(d);
    }
}
// may this fighter take this pick-up? A gun needs its keys; a medkit or armour is only for someone who needs it
static bool ammoRoom(const Fighter& f) { if (f.on && &f == &me && f.nades < nadeMax()) return true; for (int g = 0; g < NGUNS; g++) if (GUNS[g].clip && (br::on ? f.ammo[g] > 0 : (gunUnlocked(g) || f.ammo[g] > 0)) && f.ammo[g] < GUNS[g].clip * (br::on ? 2 : 3)) return true; return false; }   // (Pub Dick's BG: rounds only for the guns you carry)
static bool canTake(const Fighter& f, const Drop& d) { return d.back <= 0 && (d.kind == D_MED ? f.hp < 100 || f.meds < (&f == &me ? MEDS : 1) : d.kind == D_ARMOUR ? f.armour < 50 : d.kind == D_HELMET ? f.helmet < 60 : d.kind == D_PANTS ? f.pants < 60 : d.kind == D_BOOTS ? !f.boots : d.kind == D_HOLO ? !(f.bag & 1) : d.kind == D_IRSCOPE ? !(f.bag & 2) : d.kind == D_SUPP ? !(f.bag & 4) : d.kind == D_GOGGLES ? !(f.bag & 8) : d.kind == D_AMMO ? ammoRoom(f) : d.kind == D_KEY ? &f == &me && !me.bot && !deep::hasKey() : gunUnlocked(d.kind)); }
// 2.4: pick-ups out in the town, for when you are on foot in a race or free roam: ammunition and medkits on the paths
// between the buildings (beside a building, off the road, on dry ground, 40 m or more apart), two boxes of rounds to
// each medkit, back 40 s after they are taken. Where they lie comes from the track: the same every time
static int townDrops = 0, townGuns = 0;   // test metrics
static void layTownDrops() {
    drops.clear(); townDrops = 0; if (W.space || W.flat || W.boxes.empty() || W.ts.empty()) return;
    int nb = (int)W.boxes.size();
    for (int k = 0; k < nb * 2 && (int)drops.size() < 30; k++) {
        const Box& b = W.boxes[(int)(((unsigned)k * 7919u + (unsigned)W.id * 131u) % (unsigned)nb)]; unsigned h = (unsigned)k * 2654435761u + (unsigned)W.id * 40503u; h ^= h >> 15; h *= 0x846ca68bU; h ^= h >> 16;
        int side = h % 4; float ox = side == 0 ? b.hx + 2.4f : side == 1 ? -b.hx - 2.4f : 0, oz = side == 2 ? b.hz + 2.4f : side == 3 ? -b.hz - 2.4f : 0;
        V3 p(b.cx + ox * b.ca + oz * b.sa, 0, b.cz - ox * b.sa + oz * b.ca); p.y = W.H(p.x, p.z);
        if (W.dry(p.x, p.z) || W.HW(p.x, p.z) < 0.5f || solidAt(p + V3(0, 1.0f, 0), false) || solidAt(p + V3(0, 0.3f, 0), false)) continue;
        int ni = W.nearest(p.x, p.z); if (flatDist(p, V3(W.ts[ni].x, 0, W.ts[ni].z)) < 13) continue;   // (off the road)
        bool clear = true; for (const Drop& o : drops) if (flatDist(o.p, p) < 40) clear = false; if (!clear) continue;
        static const int ROAM_GUNS[4] = { G_SMG, G_SHOTGUN, G_RIFLE, G_LAUNCHER };   // (6.5 the user: the sniper rifle is what the bunkers hold: basewatch.h)
        // (3.6.10.52 the user: weapons about the levels in roam, after a race too: every sixth a gun, in turn)
        size_t q = drops.size(); Drop d = { p, q % 6 == 5 ? ROAM_GUNS[(q / 6) % 4] : q % 3 == 2 ? (int)D_MED : (int)D_AMMO }; d.rar = dropRar(d); drops.push_back(d);   // (2.9.1: ammunition and medkits)
    }
    townDrops = (int)drops.size(); townGuns = 0; for (const Drop& d : drops) if (d.kind < NGUNS) townGuns++;
}
// the site. Usually somewhere off the road: open, dry, fairly level ground between 45 and 150 m from the track, with a
// straight clear run in from the road (which is how the bots get there). If nowhere like that turns up, or a place on the
// road is asked for (u: how far round the lap, 0..1), it is a stretch of road, never on a bridge.
static V3 shdExitP; static bool shdOffRoad = false;
static int shdRingDeaths = 0, shdLate = -1; static float shdDriveTook = -1; static float shdRoadT = 0, shdOffT = 0;   // (tests) bot-seconds of the drive spent on the road, and off it
   // (tests) shdLate: how many were still out of the ring when the drive timed out
   // (tests) computer fighters the ring burned to death
static std::vector<V3> shdPath; static V3 shdLastSite; static bool shdHaveLast = false, grngSeeded = false;   // shdPath: the backstreets a bot off the road takes to the ring; shdLastSite: last race's ring (the next goes elsewhere)
static bool shdClear(V3 p) { float h = W.H(p.x, p.z); return h > 0.3f && fabsf(p.x) < HALF - 60 && fabsf(p.z) < HALF - 60 && !solidAt(V3(p.x, h + 1.0f, p.z), false); }
static float alleyNear(float v) { return World::alleyLine((int)lroundf((v - World::GRID0) / World::GRID - 0.5f)); }   // the backstreet nearest v (the same grid both ways)
static bool shdSegOK(V3 a, V3 b) {   // a straight drive from a to b: clear ground all the way (sampled every 2 m)
    float L = flatDist(a, b); int n = std::max(1, (int)(L / 2));
    for (int i = 0; i <= n; i++) { float t = (float)i / n, x = a.x + (b.x - a.x) * t, z = a.z + (b.z - a.z) * t, h = W.H(x, z); if (h <= 0.3f || solidAt(V3(x, h + 1.0f, z), false)) return false; }
    return true;
}
// a way from the road at a to the ring at b that a car can drive: straight, or along the backstreets (up to two turns, each on a street's centre line)
static bool shdFindRoute(V3 a, V3 b) {
    auto ax = [](float v) { return alleyNear(v); };
    std::vector<std::vector<V3>> ways = {
        {}, { V3(a.x, 0, b.z) }, { V3(b.x, 0, a.z) },
        { V3(ax(a.x), 0, a.z), V3(ax(a.x), 0, b.z) },
        { V3(a.x, 0, ax(a.z)), V3(b.x, 0, ax(a.z)) },
        { V3(ax(a.x), 0, a.z), V3(ax(a.x), 0, ax(b.z)), V3(b.x, 0, ax(b.z)) },
        { V3(a.x, 0, ax(a.z)), V3(ax(b.x), 0, ax(a.z)), V3(ax(b.x), 0, b.z) },
    };
    for (auto& w : ways) {
        V3 prev = a; bool ok = true; std::vector<V3> path;
        for (V3 p : w) { p.y = W.ground(p.x, p.z, a.y); if (!shdSegOK(prev, p)) { ok = false; break; } path.push_back(p); prev = p; }
        if (ok && shdSegOK(prev, b)) { shdPath = path; return true; }
    }
    return false;
}
static bool shdTryOffRoad(float s, float off) {
    int n = W.n, i = (((int)s) % n + n) % n; if (W.ts[i].br) return false;
    V3 ex, c; float yaw; W.at((float)i, 0, ex, yaw); W.at((float)i, off, c, yaw); c.y = W.H(c.x, c.z); if (!shdClear(c)) return false;
    for (int k = 0; k < n; k += 4) { float dx = W.ts[k].x - c.x, dz = W.ts[k].z - c.z; if (dx * dx + dz * dz < 32 * 32) return false; }   // clear of every stretch of road
    float lo = c.y, hi = c.y; int bad = 0;
    for (int k = 0; k < 16; k++) { float a = k * 0.3927f, r = (k % 2) ? 24.0f : 11.0f; V3 q(c.x + cosf(a) * r, 0, c.z + sinf(a) * r); if (!shdClear(q)) bad++; float h = W.H(q.x, q.z); lo = std::min(lo, h); hi = std::max(hi, h); }
    if (bad > 2 || hi - lo > 7) return false;
    if (shdHaveLast && flatDist(c, shdLastSite) < 150) return false;   // not where the last race's ring was
    if (!shdFindRoute(ex, c)) return false;                            // and a way in for the bots
    shdSiteS = (float)i; shdSite = c; shdExitP = ex; shdOffRoad = true; return true;
}
#ifdef FCF_GFX_XSDK
static void shdLogSite(const char* source) {
    float ground = W.ground(shdSite.x, shdSite.z, shdSite.y + 1.5f);
    xsdk_log_write("showdown: site source=%s pos=(%.2f,%.2f,%.2f) ground=%.2f", source, shdSite.x, shdSite.y, shdSite.z, ground);
}
#endif
static void shdPickSiteAny(float u) {   // u < 0: anywhere
    shdOffRoad = false; shdPath.clear();
    if (u < 0) {
        for (int k = 0; k < 1500; k++) if (shdTryOffRoad(grng.f() * W.n, grng.r(40, 220) * (grng.f() < 0.5f ? -1.0f : 1.0f))) {
#ifdef FCF_GFX_XSDK
            shdLogSite("shdTryOffRoad");
#endif
            return;
        }
        u = grng.r(0.05f, 0.95f);
    }
    int n = W.n, i = (int)(clampf(u, 0, 0.999f) * n); for (int k = 0; k < 60 && (W.ts[i].br || W.ts[(i + 30) % n].br || W.ts[(i + n - 30) % n].br); k++) i = (i + 15) % n;
    shdSiteS = (float)i; V3 p; float yaw; W.at(shdSiteS, 0, p, yaw); shdSite = V3(p.x, W.ground(p.x, p.z, p.y + 1), p.z);
#ifdef FCF_GFX_XSDK
    shdLogSite("road fallback");
#endif
}
// ---- the way into the ring on foot ----
// A runner is stopped by walls, deep water and steps over 0.8 m, so "run at the middle" strands a bot behind a building,
// across water or under a ledge until the ring burns it out. The ring's walking map: 2 m cells round the site, each holding
// how many steps it is to the middle going round whatever blocks a runner. Built once per ring (same on every machine).
static const int FF_N = 128; static const float FF_CELL = 2.0f;   // 256 m square centred on the site
static std::vector<uint16_t> ffDist; static V3 ffSite(1e9f, 0, 1e9f);
static inline bool ffCellOf(V3 p, int& i, int& j) { i = (int)floorf((p.x - ffSite.x) / FF_CELL) + FF_N / 2; j = (int)floorf((p.z - ffSite.z) / FF_CELL) + FF_N / 2; return i >= 0 && j >= 0 && i < FF_N && j < FF_N; }
static inline V3 ffCentre(int i, int j) { return V3(ffSite.x + (i - FF_N / 2 + 0.5f) * FF_CELL, 0, ffSite.z + (j - FF_N / 2 + 0.5f) * FF_CELL); }
static void shdBuildField() {
    ffSite = shdSite; const int N = FF_N * FF_N; ffDist.assign(N, 0xFFFF);
    std::vector<float> g(N); std::vector<uint8_t> ok(N);
    for (int j = 0; j < FF_N; j++) for (int i = 0; i < FF_N; i++) {
        V3 c = ffCentre(i, j); float h = W.H(c.x, c.z), y = W.ground(c.x, c.z, std::max(h, 0.0f) + 0.6f); int k = j * FF_N + i;
        g[k] = y; ok[k] = h >= -1.0f && !solidAt(V3(c.x, y + 1.0f, c.z), false) && !solidAt(V3(c.x, y + 0.5f, c.z), false);
    }
    for (const World::Tower& t : W.twrs) { const V3 c = t.O - t.n * (t.D * 0.5f); const float R = hypotf(t.A, t.D * 0.5f) + FF_CELL; if (flatDist(c, shdSite) > R + FF_CELL * FF_N * 0.75f) continue;   // (6.1 not through a building: its walls fall between two cells. Out of one: by the mesh, nav.h)
        for (int j = 0; j < FF_N; j++) for (int i = 0; i < FF_N; i++) { const V3 d = ffCentre(i, j) - c; if (fabsf(dot(d, t.a)) < t.A + 0.2f && fabsf(dot(d, t.n)) < t.D * 0.5f + 0.2f) ok[j * FF_N + i] = 0; } }
    std::vector<int> q; q.reserve(N);
    for (int j = 0; j < FF_N; j++) for (int i = 0; i < FF_N; i++) { int k = j * FF_N + i; if (ok[k] && flatDist(ffCentre(i, j), shdSite) < 5.0f) { ffDist[k] = 0; q.push_back(k); } }
    static const int DI[8] = { 1, -1, 0, 0, 1, 1, -1, -1 }, DJ[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
    for (size_t h = 0; h < q.size(); h++) {   // outward from the middle: n joins if a runner can go from n into c
        int c = q[h], ci = c % FF_N, cj = c / FF_N;
        for (int d = 0; d < 8; d++) {
            int ni = ci + DI[d], nj = cj + DJ[d]; if (ni < 0 || nj < 0 || ni >= FF_N || nj >= FF_N) continue; int n = nj * FF_N + ni;
            if (!ok[n] || ffDist[n] != 0xFFFF || g[c] - g[n] > 0.75f * (d < 4 ? 1.0f : 1.41f)) continue;
            if (d >= 4 && (!ok[cj * FF_N + ni] || !ok[nj * FF_N + ci])) continue;   // no cutting a corner past a wall
            V3 m = (ffCentre(ci, cj) + ffCentre(ni, nj)) * 0.5f; float my = std::max(g[c], g[n]);
            if (solidAt(V3(m.x, my + 1.0f, m.z), false)) continue;   // a thin wall between two clear cells
            ffDist[n] = (uint16_t)(ffDist[c] + 1); q.push_back(n);
        }
    }
}
// which way to run to get into the ring from p (false: p has no way in, or is off the map)
static bool ffWay(V3 p, V3& dir) {
    if (flatDist(ffSite, shdSite) > 0.5f) shdBuildField();
    int i, j; if (!ffCellOf(p, i, j)) return false; uint16_t here = ffDist[j * FF_N + i]; if (here == 0xFFFF) return false;
    V3 goal = shdSite;
    if (here > 0) {   // look two cells out for the nearest-to-the-middle cell, so the way runs smooth instead of in grid steps
        uint16_t best = here; int bi = i, bj = j;
        for (int dj = -2; dj <= 2; dj++) for (int di = -2; di <= 2; di++) {
            int ni = i + di, nj = j + dj; if ((!di && !dj) || ni < 0 || nj < 0 || ni >= FF_N || nj >= FF_N) continue;
            uint16_t v = ffDist[nj * FF_N + ni]; if (v >= best) continue;
            if ((abs(di) == 2 || abs(dj) == 2)) {   // a two-cell jump must go through a cell that's also on the way
                int mi = i + (di > 0) - (di < 0), mj = j + (dj > 0) - (dj < 0); if (ffDist[mj * FF_N + mi] >= here) continue;
            }
            best = v; bi = ni; bj = nj;
        }
        goal = ffCentre(bi, bj);
    }
    V3 d(goal.x - p.x, 0, goal.z - p.z); float L = len(d); if (L < 0.05f) return false; dir = d * (1 / L); return true;
}

// 6.1 where no map or mesh reaches (the run from the road to a far ring), straight on, but round a building: not in at its
// door and up against its back wall. In one already: out by the door
static V3 roundTowers(V3 p, V3 dir) {
    if (W.twrs.empty() || len(dir) < 0.1f) return dir;
    for (int bi : W.cell(p.x, p.z)) { const int h = W.hullOf(bi); if (h < 0) continue; const World::Tower& t = W.twrs[h]; const V3 v = p - t.O; const float s = dot(v, t.a), d = -dot(v, t.n); auto P = [&](float a, float b) { const V3 w = t.O + t.a * a - t.n * b - p; return norm(V3(w.x, 0, w.z)); };
        if (fabsf(s) < t.A && d > 0 && d < t.D) { if (p.y < t.fy - 0.5f || p.y > t.fy + 2) continue; return fabsf(s) > 0.6f && d > 0.8f ? P(0, std::min(d, 1.6f)) : P(0, -2.5f); }
        const V3 q = v + dir * 3.0f; const float qs = dot(q, t.a), qd = -dot(q, t.n); if (fabsf(qs) > t.A + 0.8f || qd < -0.9f || qd > t.D + 0.8f) continue;   // (not in its way)
        const float ds = dot(dir, t.a), dd = -dot(dir, t.n); if (d <= 0.2f || d >= t.D - 0.2f) return P((ds >= 0 ? 1 : -1) * (t.A + 1.6f), d <= 0.2f ? std::min(d, -1.2f) : std::max(d, t.D + 1.2f)); return P((s > 0 ? 1 : -1) * std::max(fabsf(s), t.A + 1.2f), dd >= 0 ? t.D + 1.6f : -1.6f); }
    return dir;
}
// can a runner at p still get back into the ring? (off the walking map counts as no)
static bool ffReach(V3 p) {
    if (flatDist(ffSite, shdSite) > 0.5f) shdBuildField();
    int i, j; return ffCellOf(p, i, j) && ffDist[j * FF_N + i] != 0xFFFF;
}
// ---- the way into the ring by car ----
// The whole island in 4 m cells, each holding how far it is to the ring by car, going round water, buildings and cliffs:
// the road is cheapest, then the backstreets and open ground. A bot follows it from wherever it is, aiming at the farthest
// point down the way it can see in a straight line, so it cuts across open ground and takes the alleys that are shorter.
static const int CF_N = (int)(2 * HALF / 4); static const float CF_CELL = 4.0f;
// 2.7.2: the cost of a cell is the time to cross it: the road is quick (34 m/s), paved backstreets slower (18), dirt and grass slow (12).
// So the way is the quickest, not the shortest: along the road, through the alleys where that saves time, across country only when the road goes a long way round
static const float CF_V_ROAD = 34.0f, CF_V_PAVED = 18.0f, CF_V_DIRT = 12.0f;
static std::vector<float> cfDist, cfCost; static std::vector<uint8_t> cfOk; static V3 cfSite(1e9f, 0, 1e9f);
static inline bool cfCellOf(V3 p, int& i, int& j) { i = (int)floorf((p.x + HALF) / CF_CELL); j = (int)floorf((p.z + HALF) / CF_CELL); return i >= 0 && j >= 0 && i < CF_N && j < CF_N; }
static inline V3 cfCentre(int i, int j) { return V3(-HALF + (i + 0.5f) * CF_CELL, 0, -HALF + (j + 0.5f) * CF_CELL); }
static bool cfDry(float x, float z) {   // a car can be here: dry ground (or the road, bridges too), under nothing solid
    float h = W.H(x, z); bool road = W.RD(x, z) < ROADW; if (h <= 0.3f && !road) return false;
    float y = W.ground(x, z, (road ? std::max(h, 0.0f) + 2.0f : h + 0.6f)); return !solidAt(V3(x, y + 1.0f, z), false);
}
static void cfBuild() {
    cfSite = shdSite; const int N = CF_N * CF_N; cfDist.assign(N, 1e9f); cfOk.assign(N, 0); cfCost.assign(N, 1.0f); std::vector<float> g(N, 0); std::vector<float>& cost = cfCost;
    for (int j = 0; j < CF_N; j++) for (int i = 0; i < CF_N; i++) {
        V3 c = cfCentre(i, j); int k = j * CF_N + i; if (fabsf(c.x) > HALF - 40 || fabsf(c.z) > HALF - 40) continue;
        bool ok = cfDry(c.x, c.z) && cfDry(c.x + 1.3f, c.z + 1.3f) && cfDry(c.x - 1.3f, c.z - 1.3f) && cfDry(c.x + 1.3f, c.z - 1.3f) && cfDry(c.x - 1.3f, c.z + 1.3f);
        if (!ok) continue; cfOk[k] = 1; bool road = W.RD(c.x, c.z) < ROADW; float h = W.H(c.x, c.z);
        g[k] = W.ground(c.x, c.z, road ? std::max(h, 0.0f) + 2.0f : h + 0.6f); cost[k] = road ? 1.0f : W.cityGround(c.x, c.z) ? CF_V_ROAD / CF_V_PAVED : CF_V_ROAD / CF_V_DIRT;
    }
    typedef std::pair<float, int> Q; std::priority_queue<Q, std::vector<Q>, std::greater<Q>> q;
    int si, sj; if (cfCellOf(shdSite, si, sj)) for (int dj = -3; dj <= 3; dj++) for (int di = -3; di <= 3; di++) {
        int i = si + di, j = sj + dj; if (i < 0 || j < 0 || i >= CF_N || j >= CF_N) continue; int k = j * CF_N + i;
        if (cfOk[k] && flatDist(cfCentre(i, j), shdSite) < 11.0f) { cfDist[k] = 0; q.push(Q(0.0f, k)); }
    }
    static const int DI[8] = { 1, -1, 0, 0, 1, 1, -1, -1 }, DJ[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
    while (!q.empty()) {
        Q t = q.top(); q.pop(); int c = t.second; if (t.first > cfDist[c]) continue; int ci = c % CF_N, cj = c / CF_N;
        for (int d = 0; d < 8; d++) {
            int ni = ci + DI[d], nj = cj + DJ[d]; if (ni < 0 || nj < 0 || ni >= CF_N || nj >= CF_N) continue; int n = nj * CF_N + ni;
            if (!cfOk[n] || fabsf(g[c] - g[n]) > 2.6f) continue;   // no driving off (or up) a cliff
            if (d >= 4 && (!cfOk[cj * CF_N + ni] || !cfOk[nj * CF_N + ci])) continue;   // no cutting a corner past a wall
            float nd = t.first + (cost[c] + cost[n]) * 0.5f * CF_CELL * (d < 4 ? 1.0f : 1.4142f);
            if (nd < cfDist[n]) { cfDist[n] = nd; q.push(Q(nd, n)); }
        }
    }
}
static inline float cfAt(int i, int j) { return (i < 0 || j < 0 || i >= CF_N || j >= CF_N) ? 1e9f : cfDist[j * CF_N + i]; }
static bool cfLine(V3 a, V3 b) {   // a car's width of drivable cells all the way from a to b
    V3 d(b.x - a.x, 0, b.z - a.z); float L = len(d); if (L < 0.1f) return true; V3 u = d * (1 / L), r(u.z, 0, -u.x); int n = (int)(L / 1.5f) + 1;
    for (int s = 0; s <= n; s++) { V3 p = a + d * ((float)s / n);
        for (float o : { -1.4f, 0.0f, 1.4f }) { int i, j; if (!cfCellOf(p + r * o, i, j) || cfAt(i, j) > 1e8f) return false; } }
    return true;
}
// what the straight run from a to b costs (as the map counts it; < 0: something is in the way)
static float cfLineCost(V3 a, V3 b) {
    if (!cfLine(a, b)) return -1; V3 d(b.x - a.x, 0, b.z - a.z); float L = len(d); int n = (int)(L / 2.0f) + 1; float sum = 0;
    for (int s = 0; s < n; s++) { V3 p = a + d * ((s + 0.5f) / n); int i, j; if (cfCellOf(p, i, j)) sum += cfCost[j * CF_N + i] * (L / n); }
    return sum;
}
// how fast a car may go on the ground at p
static float cfSpeedAt(V3 p) { int i, j; if (!cfCellOf(p, i, j) || cfCost.empty()) return CF_V_DIRT; return CF_V_ROAD / cfCost[j * CF_N + i]; }
// where to steer from p: the farthest point down the way that is in plain sight (false: no way from here)
static bool cfAim(V3 p, V3& aim, float& left) {
    if (flatDist(cfSite, shdSite) > 0.5f) cfBuild();
    int i, j; if (!cfCellOf(p, i, j)) return false; float here = cfAt(i, j);
    if (here > 1e8f) {   // just off the map (a kerb, a wall's edge): from the nearest cell that is on it
        float best = 1e9f; int bi = i, bj = j;
        for (int dj = -2; dj <= 2; dj++) for (int di = -2; di <= 2; di++) { float v = cfAt(i + di, j + dj); if (v < best) { best = v; bi = i + di; bj = j + dj; } }
        if (best > 1e8f) return false; i = bi; j = bj; here = best;
    }
    left = here; aim = cfCentre(i, j); if (here <= 0) { aim = shdSite; return true; }
    std::vector<V3> way; std::vector<float> wd; int ci = i, cj = j;
    for (int s = 0; s < 45; s++) {   // down the way, up to 180 m
        float best = cfAt(ci, cj); int bi = ci, bj = cj;
        for (int d = 0; d < 8; d++) { static const int DI[8] = { 1, -1, 0, 0, 1, 1, -1, -1 }, DJ[8] = { 0, 0, 1, -1, 1, -1, 1, -1 }; float v = cfAt(ci + DI[d], cj + DJ[d]); if (v < best) { best = v; bi = ci + DI[d]; bj = cj + DJ[d]; } }
        if (bi == ci && bj == cj) break; ci = bi; cj = bj; way.push_back(cfCentre(ci, cj)); wd.push_back(best); if (best <= 0) { way.back() = shdSite; break; }
    }
    for (int k = (int)way.size() - 1; k >= 0; k--) { float lc = cfLineCost(p, way[k]); if (lc >= 0 && lc <= (here - wd[k]) * 1.08f + 3.0f) { aim = way[k]; return true; } }   // (a short cut only if it is no slower than the way: never off the road onto the dirt to save a few metres)
    if (!way.empty()) aim = way[0];
    return true;
}
// a new ring: wherever it lands, not where the last one was
static void shdPickSite(float u) { shdPickSiteAny(u); shdLastSite = shdSite; shdHaveLast = true; }
// where a bot's car leaves the road (or, for a ring on the road, pulls up), and where it parks
static void shdPlanBot(Fighter& f) {
    f.pathI = 0;
    static const float ALONG[NFIGHT] = { 2, -13, 11, -25, 23 }; const Car& c = ai[f.car]; int i = f.id;
    float stop = floorf(c.stot / W.n) * W.n + shdSiteS + (shdOffRoad ? -5.0f * i : ALONG[i]); while (stop < c.stot + 25) stop += W.n; f.stopS = stop;
    f.park = shdSite + yawDir(i * 1.5708f + 0.6f) * 10.0f;
}
// 2.9 (botThink) each bot's cover, by fighter id
static const bool BOT_COVER = false;   // 2.7: showdown bots do not use cover yet (one could step in and out of it for ever without a shot); to come back, tested on its own
static void q3Reset();
static struct BotCov { V3 c, pk; float t = 0, look = 0; int mode = 0, dry = 0; bool healing = false; } bcov[NSLOT];
static float botCoverT = 0; static int botHealRuns = 0;   // (test metrics)
static bool showdownStart(int racePlace) {   // called as you cross the line. The top five fight; finish lower and you watch them
    for (auto& b : bcov) b = BotCov(); botCoverT = 0; botHealRuns = 0; q3Reset();
    bool watch = racePlace > NFIGHT;
    W.clearBarriers();   // (5.0.2 the race is over: its fences down for the fight in the ring)
    shdRoadT = shdOffT = 0; showdownOn = true; shdCut = true; shdPhase = SH_DRIVE; shdT = 0; shdRing = shdRingTgt = SH_RING0; shdWinner = -1; shdOverT = 0; shdRacePlace = racePlace; shdResult = false; wrongT = 0;
    shdPickSite(sdSite >= 0 ? sdSite : -1.0f);
    shdBuildField(); cfBuild(); nav::build(shdSite);
    int order[NAI]; for (int k = 0; k < NAI; k++) order[k] = k;   // the four best of the others come too; the rest of the field has gone home
    std::sort(order, order + NAI, [](int a, int b) { bool fa = ai[a].finishT >= 0, fb = ai[b].finishT >= 0; return fa != fb ? fa : fa ? ai[a].finishT < ai[b].finishT : ai[a].progress > ai[b].progress; });
    for (int k = watch ? NFIGHT : NFIGHT - 1; k < NAI; k++) { ai[order[k]].dead = true; ai[order[k]].deadT = 1e9f; }
    shdSpectate = carHidden = watch; shdWatch = 0;
    int place = 1; rockets.clear(); shells.clear();
    for (int i = 0; i < NFIGHT; i++) {
        int car = watch ? order[i] : i ? order[i - 1] : -1;   // -1: the player's own car
        Fighter& f = fighters[i]; f = Fighter(); f.id = i; f.car = car; f.name = car >= 0 ? DRIVER[car] : "YOU"; f.paint = car >= 0 ? ai[car].paint : player.paint; f.bot = car >= 0 || footAuto;
        int rp; if (watch) rp = i + 1; else if (i == 0) rp = shdRacePlace; else { if (place == shdRacePlace) place++; rp = place++; }
        f.armour = std::max(0, 3 - rp) * 25.0f; f.strafe = (i % 2) ? 1.0f : -1.0f; if (i == 0) f.nades = 2;   // (2.9.9.29 you start a showdown with two grenades)
        if (car >= 0) shdPlanBot(f);
    }
    shdDrops();
    char b[64]; if (watch) snprintf(b, sizeof b, "THE TOP FIVE SETTLE IT ON FOOT"); else snprintf(b, sizeof b, "%s  -  DRIVE TO THE RING", ORD[racePlace]); say(b, SAY_INFO, 3.5f);
    tone(523, 0.3f, 0.5f, 2); tone(659, 0.3f, 0.5f, 2, 0, 0.15f); tone(784, 0.6f, 0.5f, 2, 0, 0.3f);
    return true;
}
// fighter i gets out of their car, on the side nearer the middle of the ring
static void shdOut(int i) {
    Fighter& f = fighters[i]; if (f.on) return; Car& c = f.car >= 0 ? ai[f.car] : player; c.vel = V3(); c.vf = 0; c.speed = 0; c.yawRate = 0; c.steer = 0;
    V3 a = c.pos + yawRight(c.yaw) * 2.1f, b = c.pos - yawRight(c.yaw) * 2.1f, at = flatDist(a, shdSite) < flatDist(b, shdSite) ? a : b;
    f.on = true; f.arrived = true; f.pos = at; f.pos.y = W.ground(at.x, at.z, c.pos.y + 1.0f); f.lastPos = f.pos; f.yaw = atan2f(shdSite.x - at.x, shdSite.z - at.z); f.gun = baseGun();
    if (mine(f)) { if (forceGun >= 0) { me.ammo[forceGun] = GUNS[forceGun].clip * 20; me.gun = forceGun; } tone(420, 0.1f, 0.35f, 2); }
    fillMags(f);
    if (i == (shdSpectate ? shdWatch : 0)) { footYaw = f.yaw; footPitch = 0.20f; camInit = false; }
}
// the get-out key during a showdown: only on the way in, inside the ring, with the car nearly stopped
static void shdToggle() {
    if (shdSpectate || br::on) return;
    if (shdPhase != SH_DRIVE || me.on) { say("ON FOOT TO THE END", SAY_INFO, 1.2f); return; }
    if (flatDist(player.pos, shdSite) > shdRing - 2) say("GET INSIDE THE RING FIRST", SAY_INFO, 1.2f);
    else if (fabsf(player.vf) > 4) say("SLOW DOWN TO GET OUT", SAY_INFO, 1.2f);
    else shdOut(0);
}

// ---- the bots ----
static float dropValue(const Fighter& f, const Drop& d) {
    if (!canTake(f, d)) return 0.0f;
    if (d.kind == D_MED) return f.hp < 35 ? 5.0f : f.hp < 60 ? 3.0f : f.hp < 90 ? 0.8f : 0.0f;   // (2.9: badly hurt, a medkit is worth a longer run)
    if (d.kind == D_ARMOUR) return f.armour < 25 ? 1.5f : 0.0f;
    if (d.kind == D_HELMET || d.kind == D_PANTS || d.kind == D_BOOTS || isKit(d.kind)) return 1.1f;   // (5.6.1 canTake says if it is wanted)
    return f.ammo[d.kind] > 0 ? 0.3f : d.kind > bestGun(f) ? 1.0f + 0.5f * d.kind : 0.5f;
}
// 2.9 a bot's cover, kept here by fighter id: a spot a few steps off that its target cannot see (a parked car, a wall,
// inside the ring and on the flow field), with a step to the side that can. It hides a moment, steps out strafing and
// fires, and goes back; low on health it hides longer and runs further for a medkit
static bool botCoverAt(const Fighter& f, V3 eye, BotCov& bc) {
    auto ok = [&](V3& c) { if (!ffReach(c) || flatDist(c, shdSite) > shdRingTgt - 3) return false; c.y = W.ground(c.x, c.z, f.pos.y + 1.2f); return fabsf(c.y - f.pos.y) < 1.2f && !solidAt(c + V3(0, 1.0f, 0), true) && !solidAt(c + V3(0, 0.4f, 0), true); };
    auto clear = [&](V3 a, V3 b) { float L = flatDist(a, b); for (float t = 0.6f; t < L; t += 0.6f) { V3 q = a + (b - a) * (t / L); if (solidAt(V3(q.x, a.y + 0.9f, q.z), true)) return false; } return true; };
    float a0 = grng.r(0, 6.2832f);
    for (float r : { 2.0f, 3.5f, 5.0f, 7.0f, 9.0f }) for (int k = 0; k < 12; k++) {
        float a = a0 + k * 0.5236f; V3 c(f.pos.x + cosf(a) * r, 0, f.pos.z + sinf(a) * r); if (!ok(c)) continue;
        if (canSee(c + V3(0, 0.95f, 0), eye, true) || canSee(c + V3(0, 1.45f, 0), eye, true)) continue;   // (its body out of sight: a parked car hides all but the head)
        V3 to(eye.x - c.x, 0, eye.z - c.z); to = to * (1 / std::max(len(to), 0.1f)); V3 sd(to.z, 0, -to.x);
        for (float o : { 1.3f, -1.3f, 2.2f, -2.2f }) { V3 pk = c + sd * o; if (ok(pk) && canSee(pk + V3(0, 1.5f, 0), eye, true) && canSee(pk + V3(0, 1.4f, 0), eye - V3(0, 0.4f, 0), true) &&   // (seen as its gun sees: eye to chest)
            clear(c, pk) && clear(f.pos, c)) { bc.c = c; bc.pk = pk; return true; } }
    }
    return false;
}
// ---- the showdown bots' fighting, after Quake III Arena's bots (code/game/ai_dmq3.c and ai_dmnet.c, (c) 1999-2005
// Id Software, GPL v2 or later; adapted here to this game's fighters, guns and metres: see CREDITS.md) ----
// Each bot has a character, as Quake's bots have theirs: how well it fights, how much it jumps and crouches in a
// fight, how steadily it holds the trigger, how fast it reacts. Fixed per fighter slot, so every game agrees.
struct Q3Bot { float patience = 0.3f, skill = 0.7f, jumper = 0.1f, croucher = 0.1f, throttle = 0.9f, react = 0.4f;
               V3 lastSeen; float sightT = -99, visT = -99, strafeAcc = 0, crouchUntil = -99, jumpUntil = -99, waitUntil = -99, shootUntil = -99, backUntil = -99; int seenWho = -1; bool set = false; };
static Q3Bot q3bots[NSLOT];
static void q3Reset() { for (auto& b : q3bots) b = Q3Bot(); }
static Q3Bot& q3bot(const Fighter& f) {
    Q3Bot& q = q3bots[f.id];
    if (!q.set) { q.set = true; auto r = [&](unsigned k) { return wfx::R01((uint32_t)(f.car + 7), (uint32_t)f.id, k, 0x51u); };
        q.skill = 0.55f + 0.4f * r(1); q.jumper = 0.02f + 0.10f * r(2); q.croucher = 0.02f + 0.12f * r(3); q.throttle = 0.75f + 0.2f * r(4); q.react = 0.25f + 0.45f * (1 - q.skill) + 0.1f * r(5);
        const float p = r(6); q.patience = p < 0.3f ? 0.7f + p : 0.6f * r(7); }   // 6.1 (the user: "the bots need to camp and hide when sniping, not all the time but have it as a skill") three in ten are campers at heart; the rest do it now and then, or hardly ever
    return q;
}
// BotAggression: how much it wants the fight, 0..100, from its health, armour and best gun (Quake's numbers, scaled to this game's health and guns)
static float q3Aggression(const Fighter& f) {
    if (f.hp < 35) return 0; if (f.hp < 55 && f.armour < 20) return 0;
    switch (bestGun(f)) { case G_SNIPER: return 90; case G_RIFLE: return 95; case G_SMG: return 85; case G_LAUNCHER: return 80; case G_SHOTGUN: return 60; default: return f.hp > 80 ? 55.0f : 40.0f; }   // (a pistol: up for it only while whole)
}
// BotAttackMove: circle-strafe at the range the gun likes, changing direction now and then (more unpredictably the
// better the bot), a step back at random, sometimes a jump or a crouch. A strafe that would run into something, or out
// of the ring, flips. Quake thinks ten times a second: the chances are scaled to this step.
static V3 q3AttackMove(Fighter& f, Q3Bot& q, int tg, float dist, FootIn& in, float dt) {
    static const float IDEAL[NGUNS] = { 1.0f, 14, 24, 11, 6, 20, 34 }; float k = dt * 10.0f, attackDist = IDEAL[f.gun], range = f.gun == G_FISTS ? 0.3f : 3.0f;
    V3 fw(fighters[tg].pos.x - f.pos.x, 0, fighters[tg].pos.z - f.pos.z); float L = len(fw); fw = L > 0.01f ? fw * (1 / L) : yawDir(f.yaw); V3 back = fw * -1.0f;
    if (q.crouchUntil < T - 1 && f.gun != G_FISTS) {   // walk, crouch or jump
        if (grng.f() < q.jumper * k) { if (q.jumpUntil < T) { in.jump = true; q.jumpUntil = T + 1; } }
        else if (grng.f() < q.croucher * k) q.crouchUntil = T + q.croucher * 5;
    }
    if (q.crouchUntil > T) in.crouch = true;
    if (q.skill <= 0.4f) return dist > attackDist + range ? fw : dist < attackDist - range ? back : V3();   // a poor fighter just walks to or from them
    q.strafeAcc += dt; float change = 0.4f + (1 - q.skill) * 0.2f + (q.skill > 0.7f ? grng.r(-0.2f, 0.2f) : 0.0f);
    if (q.strafeAcc > change && grng.f() < 0.065f * k) { f.strafe = -f.strafe; q.strafeAcc = 0; }
    if (grng.f() < 0.1f * k) q.backUntil = T + 0.15f;
    if (f.gun != G_FISTS && dist < attackDist * 0.6f && q.backUntil < T) q.backUntil = T + 0.7f + 0.5f * grng.f();   // 5.1.7 (the user: "the bots also run in a circle around each other when close, they need to step back away and re engage") too close: a step back out, then in again
    for (int i = 0; i < 2; i++) {
        V3 side = V3(fw.z, 0, -fw.x) * (f.strafe * (q.backUntil > T || dist < attackDist - range ? 0.35f : 1.0f)), mv = side;   // (5.1.7 backing off: mostly back, not round them)
        if (q.backUntil > T) mv = mv + back; else if (dist > attackDist + range) mv = mv + fw; else if (dist < attackDist - range) mv = mv + back;
        float ml = len(mv); if (ml > 0.01f) mv = mv * (1 / ml); V3 to = f.pos + mv * 1.6f;
        bool can = flatDist(to, shdSite) < shdRingTgt - 2.5f && (nav::ok ? nav::clearWalk(f.pos, to) : ffReach(to));
        if (can) return mv * (f.gun == G_FISTS && dist < 1.6f ? 0.2f : 1.0f);
        f.strafe = -f.strafe; q.strafeAcc = 0;   // no room that way: the other
    }
    return dist > attackDist + range ? fw : V3();
}
// BotCheckAttack: not before its reaction time has passed since it first saw them, and the trigger is held in spells
// (the fire-throttle characteristic), not for ever
static bool q3CheckAttack(const Fighter& f, Q3Bot& q) {
    if (T - q.sightT < q.react) return false; if (f.swapT > 0) return false; if (q.waitUntil > T) return false;
    if (q.shootUntil < T) { if (grng.f() > q.throttle) { q.waitUntil = T + (1 - q.throttle) * 2.0f; q.shootUntil = -99; return false; } q.shootUntil = T + 0.6f + q.throttle; }
    return true;
}
static int botStuck = 0;   // (tests) times a bot walked into something and had to go round
// 4.4 (--navwalk, tests) a bot sent across the street, up the nearest ladder to a flat roof and onto it, by the way the
// mesh gives (nav.h: roofs are floors, ladders are links; foot.h: a bot whose way goes up a ladder takes it)
static bool navWalkOn = false, navWalkDown = false; static V3 navWalkGoal; static int navWalkSlot = 1;
static FootIn navWalkThink(Fighter& f) {
    FootIn in; V3 d; if (!nav::way(f.id, f.pos, navWalkGoal, d)) return in;
    if (getenv("FCF_NAVDBG")) { static float t = 0; t += 1 / 60.0f; if (t > 1) { t = 0; const nav::Walk& w = nav::walks[f.id]; fprintf(stderr, "walker %.2f %.2f %.2f at corner %d/%d:", f.pos.x, f.pos.y, f.pos.z, w.at, w.n);
        for (int i = 0; i < w.n; i++) fprintf(stderr, " (%.2f %.2f %.2f%s)", w.c[i * 3], w.c[i * 3 + 1], w.c[i * 3 + 2], w.lad[i] >= 0 ? " L" : ""); fprintf(stderr, " want %d\n", navWantLad[f.id]); } }
    float L = len(d); f.wantMove = L > 0.1f; if (L > 1) d = d * (1 / L); in.mx = d.x; in.mz = d.z; return in;
}
// 5.4.0 a bot in the sea: after the one it is after while they are near (in the water or just out of it), else for the
// nearest shore; getting no nearer for 6 s it gives up the chase for 10 s (or tries another bit of shore). Still in after
// 75 s, it is put on the shore (the old way, kept for one that cannot find its way out)
static V3 swimGoal[NSLOT]; static float swimGoalT[NSLOT], swimBest[NSLOT], swimProgT[NSLOT], swimShoreT[NSLOT]; static int swimRescues = 0;
static FootIn botSwim(Fighter& f, float dt) {
    FootIn in; const int id = f.id; if (id < 0 || id >= NSLOT) return in;
    if (f.swimT < dt * 1.5f) { swimBest[id] = 1e9f; swimProgT[id] = 0; swimShoreT[id] = 0; swimGoalT[id] = 0; }
    const int t0 = f.target; const bool chasing = t0 >= 0 && t0 < NSLOT && t0 != id && fighters[t0].on && fighters[t0].alive && flatDist(fighters[t0].pos, f.pos) < 60;
    if (f.swimT > 75 && !chasing) { V3 q = shoreNear(f.pos); if (q.x != f.pos.x || q.z != f.pos.z) { f.pos = q; f.lastPos = q; f.vel = V3(); f.swim = f.under = false; swimRescues++; return in; } }
    swimShoreT[id] = std::max(0.0f, swimShoreT[id] - dt);
    const int t = f.target; const bool chase = swimShoreT[id] <= 0 && t >= 0 && t < NSLOT && t != id && fighters[t].on && fighters[t].alive && flatDist(fighters[t].pos, f.pos) < 60;
    if (!chase && (swimGoalT[id] -= dt) <= 0) { swimGoal[id] = shoreNear(f.pos); swimGoalT[id] = 4; }
    const V3 goal = chase ? fighters[t].pos : swimGoal[id]; const float d = flatDist(f.pos, goal);
    if (d < swimBest[id] - 1) { swimBest[id] = d; swimProgT[id] = 0; }
    else if ((swimProgT[id] += dt) > 6) { swimProgT[id] = 0; swimBest[id] = 1e9f;
        if (chase) swimShoreT[id] = 10; else { float a = grng.r(0, 6.2832f); swimGoal[id] = shoreNear(f.pos + V3(cosf(a), 0, sinf(a)) * 30.0f); swimGoalT[id] = 8; } }
    if (d > (chase ? 2.0f : 0.3f)) { in.mx = (goal.x - f.pos.x) / d; in.mz = (goal.z - f.pos.z) / d; f.wantMove = true; } else f.wantMove = false;
    in.sprint = f.stamina > 0.4f && d > 8; return in;
}
static FootIn botThink(Fighter& f, float dt) {
    if (navWalkOn && &f == &fighters[navWalkSlot]) return navWalkThink(f);
    if (f.swim && !q2Deep(f.pos) && !(br::on && br::air(f.id))) return botSwim(f, dt);   // (5.4.0)
    if (br::on) return br::think(f, dt);   // (Pub Dick's BG: its own bots, br.h)
    FootIn in; if (!showdownOn || shdPhase == SH_OVER) return in;
    bool fight = shdPhase == SH_FIGHT; V3 eye = f.pos + V3(0, 1.4f, 0);
    f.strafeT -= dt; if (f.strafeT <= 0) { f.strafe = -f.strafe; f.strafeT = grng.r(0.9f, 2.4f); }
    f.reactT = std::max(0.0f, f.reactT - dt); f.burstT += dt; f.sideT = std::max(0.0f, f.sideT - dt);
    f.stuckT += dt; if (f.stuckT > 0.5f) { if (f.wantMove && flatDist(f.pos, f.lastPos) < 0.3f) { f.strafe = -f.strafe; f.sideT = 0.8f; botStuck++; } f.lastPos = f.pos; f.stuckT = 0; }   // walked into something: go round
    // who to fight: whoever is shooting at me, else the nearest
    int tg = -1; float td = 1e9f;
    if (fight) {
        if (f.hitBy >= 0 && f.hitBy != f.id && f.hitByT < 3 && tgtAlive(f.hitBy)) tg = f.hitBy;
        else for (int i = 0; i < NFIGHT; i++) {   // ...but stay on the one already picked unless another is clearly closer, and do not pile on to somebody a bot is already fighting
            if (i == f.id || !tgtAlive(i)) continue; float sc = flatDist(f.pos, fighters[i].pos) - (i == f.lastTgt ? 4.0f : 0.0f);
            for (auto& o : fighters) if (&o != &f && o.on && o.alive && o.bot && o.id != i && o.target == i) sc += 14;
            if (sc < td) { td = sc; tg = i; }
        }
    }
    f.lastTgt = tg;
    f.target = tg; bool see = false; if (tg >= 0) { td = flatDist(f.pos, fighters[tg].pos); see = canSee(eye, tgtPos(tg), true); }
    { int want = bestGun(f); if (want == G_LAUNCHER && tg >= 0 && td < (f.gun == G_LAUNCHER ? 11.0f : 13.0f)) { want = baseGun(); for (int g = G_SHOTGUN; g > G_PISTOL; g--) if (f.ammo[g] > 0) { want = g; break; } }   // not at their own feet (with a little give, so it does not flick between them)
      if (want != f.gun && f.swapT <= 0) selectGun(f, want); }   // (2.7: a swap takes them as long as it takes you)
    if ((tg < 0 || !see) && usesMag(f) && f.mag[f.gun] * 2 < MAG[f.gun].size) startReload(f);   // nobody to shoot at and the magazine half gone: reload now, not mid-fight
    // the pick-up most worth the run
    int bd = -1; float bv = 0;
    for (size_t i = 0; i < drops.size(); i++) { float v = dropValue(f, drops[i]); if (v <= 0 || flatDist(drops[i].p, shdSite) > shdRing - 2 || !ffReach(drops[i].p)) continue; float sc = v * (fight ? 14.0f : 40.0f) - flatDist(f.pos, drops[i].p); if (sc > bv) { bv = sc; bd = (int)i; } }
    V3 mv; float ringD = flatDist(f.pos, shdSite); Q3Bot& q = q3bot(f);
    auto toward = [&](V3 p) { V3 d(p.x - f.pos.x, 0, p.z - f.pos.z); float L = len(d); return L > 0.01f ? d * (1 / L) : V3(); };
    auto goTo = [&](V3 p) { V3 d; return nav::way(f.id, f.pos, p, d) ? d : roundTowers(f.pos, toward(p)); };   // round whatever is in the way (nav.h); straight at it if the mesh has no answer
    bool closing = shdRingTgt < shdRing - 0.4f;
    if (tg >= 0 && see) { if (T - q.visT > 1.0f) q.sightT = T; q.visT = T; q.lastSeen = fighters[tg].pos; q.seenWho = tg; }   // (first sight starts the reaction time)
    if (tg != q.seenWho) q.visT = -99;
    float aggr = q3Aggression(f); bool heal = false;
    // the tree: the first of these that applies is what the bot does this step (after Quake III's ai_dmnet.c nodes)
    bt::selector(
        [&] { return bt::when(ringD > shdRing - 4 || (closing && ringD > shdRingTgt + 1), [&] {   // the ring comes first: the way round what blocks a runner
            if (!ffWay(f.pos, mv)) mv = goTo(shdSite); in.sprint = ringD > shdRing - 1; return bt::OK; }); },
        [&] { return bt::when(bd >= 0 && !fight, [&] { mv = goTo(drops[bd].p); in.sprint = true; return bt::OK; }); },   // before the fight: arm yourself
        [&] { return bt::when(bd >= 0 && tg >= 0 && aggr < 50, [&] {   // Battle_Retreat: not feeling good (hurt, or only a pistol): go for what would help, shooting on the way if they are in sight
            mv = goTo(drops[bd].p); in.sprint = !see || td > 16; heal = drops[bd].kind == D_MED && f.hp < 35; return bt::OK; }); },
        [&] { return bt::when(bd >= 0 && (tg < 0 || (see && bv > 12 && flatDist(f.pos, drops[bd].p) < 12) || (!see && T - q.visT > 2)), [&] {   // Battle_NBG: something worth having close by; or nobody about
            mv = goTo(drops[bd].p); in.sprint = tg < 0 || td > 16; return bt::OK; }); },
        [&] { return bt::when(tg >= 0 && see, [&] { mv = q3AttackMove(f, q, tg, td, in, dt); return bt::OK; }); },   // Battle_Fight
        [&] { return bt::when(tg >= 0, [&] {   // Battle_Chase: to where they were last seen; after that, to wherever they are (so every fight ends)
            V3 to = T - q.visT < 10 && flatDist(f.pos, q.lastSeen) > 1.5f ? q.lastSeen : fighters[tg].pos; mv = goTo(to); in.sprint = td > 20; return bt::OK; }); },
        [&] { return bt::when(!fight, [&] {   // armed and waiting: take a position off to one side of the line
            V3 post = shdSite + yawDir(f.id * 2.1f + 0.7f) * 17.0f; if (flatDist(f.pos, post) > 2.5f) mv = goTo(post); return bt::OK; }); });
    if (heal && !bcov[f.id].healing) botHealRuns++; bcov[f.id].healing = heal;
    if (f.sideT > 0) mv = mv + V3(mv.z, 0, -mv.x) * (f.strafe * 1.3f);
    if (len(mv) > 0.1f && ffReach(f.pos)) {   // never a step to somewhere with no way back up into the ring (a drop off a ledge, a pocket below a wall)
        V3 u = mv * (1 / len(mv)), w;
        if (!ffReach(f.pos + u * 2.5f) || !ffReach(f.pos + u * 1.2f)) { if (ffWay(f.pos, w)) mv = w; else mv = V3(); }
    }
    float L = len(mv); f.wantMove = L > 0.1f; if (L > 1) mv = mv * (1 / L); in.mx = mv.x; in.mz = mv.z;
    if (fight && tg >= 0 && see && td < GUNS[f.gun].range * 0.9f && q3CheckAttack(f, q)) in.fire = f.gun == G_SMG ? fmodf(f.burstT, 1.2f) < 0.7f : true;
    if (fight && tg >= 0 && see && td < 1.7f && f.gun != G_FISTS) in.melee = fmodf(T + f.id * 0.29f, 1.1f) < 0.08f;   // 5.2.1 right on them with a gun: a punch now and then
    if (f.hurtT > 0 && !f.flinched) { f.flinched = true; if (f.rollCD <= 0 && grng.f() < 0.4f) { in.roll = true; if (L < 0.1f) { in.mx = cosf(f.yaw) * f.strafe; in.mz = -sinf(f.yaw) * f.strafe; } } }   // hit: sometimes dive out of the way
    if (f.hurtT <= 0) f.flinched = false;
    in.jump = f.sideT > 0.74f;   // 2.8 (walked into something: hop it, or climb it if it is a low wall or a car)
    return in;
}

// ---- the match ----
static void shdFinish() {   // to the results. Anyone still standing is placed by the health they have left
    for (int pl = 1; pl <= NFIGHT; pl++) { int b = -1; for (int i = 0; i < NFIGHT; i++) if (fighters[i].alive && fighters[i].place == 0 && (b < 0 || fighters[i].hp > fighters[b].hp)) b = i; if (b < 0) break; fighters[b].place = pl; }
    shdResult = true; state = RESULTS; resultsT = 0; timeUp = false; footMouseFire = false; writeSave();
}
// the computer-driven fighters (the ones this game runs) drive to the ring
// 2.9.1 where a car sits: on the road ribbon's own height while on the road (the ground beside a raised road is lower: the
// cars sank into it at the edges), else on the ground as drawn
static float shdCarY(float x, float z, float curY) {
    float g = W.ground(x, z, curY + 1.5f);
    if (W.RD(x, z) < ROADW + 0.5f) { int ni = W.nearest(x, z); float ry = W.ts[ni].y; if (fabsf(ry - curY) < 4.0f || fabsf(ry - g) < 4.0f) g = std::max(g, ry); }
    return g;
}
static void shdDriveBots(float dt) {
    for (int i = 0; i < NFIGHT; i++) {
        Fighter& f = fighters[i]; if (f.on || f.car < 0 || f.remote) continue; Car& a = ai[f.car];
        f.drvT -= dt;
        if (f.drvT <= 0) { f.drvT = 0.15f; float left = 1e9f; V3 aim; f.leftRoad = cfAim(a.pos, aim, left); if (f.leftRoad) { f.drvAim = aim; f.stopS = left; } }   // (stopS: how far it still has to go)
        if (!f.leftRoad) { a.latT = 0; stepAI(a, dt, true, a.stot); continue; }   // not on the map yet: along the road until it is
        float ds = flatDist(a.pos, shdSite); bool fin = ds < shdRing - 4 && cfLine(a.pos, f.park);   // in the ring with a clear run to its place: park
        V3 goal = fin ? f.park : f.drvAim, d = goal - a.pos; d.y = 0; float L = len(d);
        if ((fin && L < 1.5f) || (!fin && ds < 14.0f)) { shdOut(i); continue; }
        if (!fin && L < 2.0f) f.drvT = 0;   // at the aim: look again next step
        V3 dir = L > 0.01f ? d * (1 / L) : yawDir(a.yaw); float turn = wrapPi(atan2f(dir.x, dir.z) - a.yaw), err = fabsf(turn);
        float want = fin ? std::min(17.0f, sqrtf(2 * 6.0f * L) + 1.0f) : std::min({ cfSpeedAt(a.pos), sqrtf(2 * 5.0f * ds) + 6.0f, sqrtf(2 * 7.0f * L) + 7.0f });   // easing off for the next corner (the aim is where the clear line ends) and for the ring
        want = std::min(want, std::max(6.0f, CF_V_ROAD - 48.0f * err)); if (!fin) shdRoadT += dt * (cfSpeedAt(a.pos) > CF_V_ROAD - 1 ? 1.0f : 0.0f), shdOffT += dt * (cfSpeedAt(a.pos) > CF_V_ROAD - 1 ? 0.0f : 1.0f);
        a.speed += clampf(want - a.speed, -24 * dt, 9 * dt); if (a.speed < 0) a.speed = 0;
        { float rate = std::min(2.4f, 13.0f / std::max(a.speed, 1.0f)); a.yaw = wrapPi(a.yaw + clampf(turn * 4.0f * dt, -rate * dt, rate * dt)); }   // 2.9.1 steered, not swung: the faster it goes the gentler it turns (about 1.3 g at most), easing into the heading
        V3 np = a.pos + yawDir(a.yaw) * (a.speed * dt); int ci, cj;
        if (!cfCellOf(np, ci, cj) || cfAt(ci, cj) > 1e8f) np = a.pos + dir * std::min(a.speed * dt, L);   // the heading would clip a wall: go the way itself
        np.y = shdCarY(np.x, np.z, a.pos.y); a.vel = (np - a.pos) * (1 / dt); a.pos = np;
        {   // 2.9.1 sat on the ground as a racer is: nose up a slope it is climbing (from the ground ahead, as stepAI does), tilted with the ground across it
            V3 fw = yawDir(a.yaw), sd(fw.z, 0, -fw.x); float ya = shdCarY(np.x + fw.x * 2.5f, np.z + fw.z * 2.5f, np.y), hl = shdCarY(np.x + sd.x, np.z + sd.z, np.y), hr = shdCarY(np.x - sd.x, np.z - sd.z, np.y);
            a.pitch += (atan2f(ya - np.y, 2.5f) - a.pitch) * std::min(1.0f, 10 * dt); a.roll += (atan2f(hl - hr, 2) - a.roll) * std::min(1.0f, 10 * dt);
        }
        a.vf = a.speed; a.steer = clampf(turn * 2, -1, 1); a.wheelRot += a.speed / SPECS[a.type].wr * dt;
    }
}   // (a bot has arrived once it is out at its place: shdOut)
// watching: until the fighter the camera is on gets out, our own (hidden) car rides along with theirs, so the view is the chase view of their car
static void shdRide() {
    if (!shdSpectate || netShd) return; const Fighter& w = fighters[shdWatch]; if (w.on || w.car < 0) return; const Car& a = ai[w.car];
    player.pos = a.pos; player.yaw = a.yaw; player.pitch = a.pitch; player.roll = a.roll; player.vel = a.vel; player.vf = a.speed; player.steer = a.steer; player.yawRate = 0;
}
// you, on the drive: inside the ring you may get out; at the middle the car pulls up and you are out
static void shdDriveMe() {
    if (me.on || shdSpectate) return; float d = flatDist(player.pos, shdSite); me.arrived = d < shdRing - 2;
    if (d < 12 && fabsf(player.vf) < 1.5f) shdOut(0);
}
namespace br { static void skip(); }
static void showdownSkip() {   // Enter: once you are out (or it is over), go to the results
    if (br::on) { if (state == RACE) br::skip(); return; }
    if (!showdownOn || state != RACE || netShd) return;   // (online the server keeps the clock)
    if ((shdPhase == SH_FIGHT && ((!me.alive && me.deadT > 1.5f) || shdSpectate)) || (shdPhase == SH_OVER && shdOverT > 1.5f)) shdFinish();
}
namespace br { static void step(float dt); }
static void stepShowdown(float dt) {
    if (br::on) { br::step(dt); return; }   // (Pub Dick's BG: the match, br.h)
    if (netShd) netShdFrame(dt);
    else if (!showdownOn || state != RACE) return;
#ifdef FCF_GFX_XSDK
    static float nextDebug = 0;
    if (showdownOn && state == RACE && T >= nextDebug) {
        nextDebug = T + 1.0f;
        xsdk_log_write("showdown: site=(%.2f,%.2f,%.2f) ring=%.2f offroad=%u path=%u phase=%d",
            shdSite.x, shdSite.y, shdSite.z, shdRing, (unsigned)shdOffRoad, (unsigned)shdPath.size(), (int)shdPhase);
        for (const auto& f : fighters)
            xsdk_log_write("showdown: fighter=%d on=%u alive=%u arrived=%u pos=(%.2f,%.2f,%.2f) dist=%.2f ringT=%.2f gun=%d target=%d",
                f.id, (unsigned)f.on, (unsigned)f.alive, (unsigned)f.arrived, f.pos.x, f.pos.y, f.pos.z,
                flatDist(f.pos, shdSite), f.ringT, (int)f.gun, f.target);
    }
#endif
    if (netShd) return;
    shdT += dt;
    for (auto& d : drops)
        if (d.back > 0) {
            d.back -= dt;
            if (d.back <= 0) {
                d.back = 0;
                shdBack++;
                hear(ws::PICKUP, d.p, 0.7f);
                for (int k = 0; k < 10; k++)
                    spawn(d.p + V3(0, 0.6f, 0), V3(grng.r(-2, 2), grng.r(1, 4), grng.r(-2, 2)), 0.4f, 0.10f, 0, V3(3, 3, 3), 1, 1, -4);
            }
        } // a pick-up is back
    if (shdPhase == SH_DRIVE) {
        shdDriveBots(dt);
        shdDriveMe(); shdRide();
        bool all = true; for (int i = 0; i < NFIGHT; i++) if (!fighters[i].arrived) all = false;   // (the five: the places past them are free roam's)
        if (all || shdT > SH_DRIVE_MAX) {   // everyone is in (or has had long enough): out of the cars, and the countdown starts
            shdDriveTook = shdT; shdLate = 0; for (int i = 0; i < NFIGHT; i++) if (!fighters[i].arrived) shdLate++;
            for (int i = 0; i < NFIGHT; i++) shdOut(i);
            nav::build(shdSite, true);   // (the cars are parked: they are in the way on foot now)
            shdPhase = SH_PREP; shdT = 0; shdPrepAt = T; say("ARM YOURSELF  -  20 SECONDS", SAY_INFO, 2.5f); tone(520, 0.2f, 0.5f, 2);
        }
    } else if (shdPhase == SH_PREP) {
        float left = SH_PREP_LEN - shdT; if (left <= 3 && left > 0 && (int)ceilf(left) != (int)ceilf(left + dt)) tone(440, 0.25f, 0.5f, 2);
        if (left <= 0) { shdPhase = SH_FIGHT; shdT = 0; say("FIGHT!", SAY_WARN, 1.6f); tone(880, 0.6f, 0.6f, 2); }
    } else if (shdPhase == SH_FIGHT) {
        shdRingTgt = shdAlive() <= 2 ? SH_RING_END : lerpf(SH_RING0, SH_RING_MID, clampf(shdT / SH_SHRINK, 0, 1));
        shdRing += std::max((shdRingTgt - shdRing) * (1 - expf(-0.9f * dt)), -net::SD_CLOSE_MAX * dt);   // (never faster than you can run in)
        for (auto& f : fighters) {   // outside the ring: it burns, in ticks
            if (!f.on || !f.alive || flatDist(f.pos, shdSite) <= shdRing) { f.ringT = 0; continue; }
            f.ringT += dt;
            if (f.ringT >= SH_BURN_EVERY) {
                f.ringT = 0;
                damageFighter(f, SH_BURN, -1, V3(), true);
                if (!f.alive && f.bot) shdRingDeaths++;
                for (int i = 0; i < 6; i++)
                    spawn(f.pos + V3(0, grng.r(0.2f, 1.6f), 0), V3(grng.r(-1, 1), grng.r(1, 3), grng.r(-1, 1)), 0.4f, 0.14f, 0, V3(4, 1.4f, 0.3f), 1,
                            1, 1);
            }
        }
        if (shdAlive() <= 1) {
            shdPhase = SH_OVER; shdOverT = 0; shdWinner = -1;
            for (int i = 0; i < NFIGHT; i++) if (fighters[i].alive) { shdWinner = i; fighters[i].place = 1; }
            if (shdWinner < 0) for (int i = 0; i < NFIGHT; i++) if (fighters[i].place == 1) shdWinner = i;           // the last two went down together
            if (shdWinner == 0 && !shdSpectate) { say("CHAMPION!", SAY_GOOD, 5); for (int i = 0; i < 5; i++) tone(523 * powf(1.26f, (float)i), 0.3f, 0.45f, 2, 0, i * 0.11f); }
            else { char b[64]; snprintf(b, sizeof b, "%s TAKES IT", shdWinner >= 0 ? fighters[shdWinner].name : "NOBODY"); say(b, SAY_WARN, 5); tone(200, 0.9f, 0.6f, 2, -80); }
        } else if (!me.alive && me.deadT > 14 && !shdSpectate) shdFinish();   // you are out and they are taking their time
    } else if (shdPhase == SH_OVER) {
        shdOverT += dt; if (shdWinner >= 0 && fighters[shdWinner].alive) fighters[shdWinner].cheer = std::min(1.0f, shdOverT * 3);
        if (shdOverT > 6.5f) shdFinish();
    }
}

// a fighter takes a pick-up: what it gives them, and the burst of sparks (a remote fighter's own game does the giving)
static void takeDrop(Fighter& f, const Drop& d) {
    if (d.kind == D_KEY) { deep::unlock(); rumble(0.4f, 200); return; }
    if (!f.remote) { if (d.kind == D_MED && f.hp > 50 && f.meds < (&f == &me ? MEDS : 1)) { f.meds++; medsKept++; placedSfx(gsfx::S_CHARGE, f.pos + V3(0, 1, 0), &f == &me ? 0.4f : 0.2f); if (&f == &me) say("MEDKIT KEPT  [7]", SAY_GOOD, 1.4f); } else if (d.kind == D_MED) { f.hp = std::min(100.0f, f.hp + 50); placedSfx(gsfx::S_HEAL, f.pos + V3(0, 1, 0), &f == &me ? 0.8f : 0.5f); } else if (d.kind == D_ARMOUR) f.armour = 50;   // (5.8.3 a heal heard)
        else if (d.kind == D_HELMET) f.helmet = 100; else if (d.kind == D_PANTS) f.pants = 100; else if (d.kind == D_BOOTS) f.boots = true;   // (5.6.1)
        else if (d.kind == D_HOLO) f.bag |= 1; else if (d.kind == D_IRSCOPE) f.bag |= 2; else if (d.kind == D_SUPP) f.bag |= 4; else if (d.kind == D_GOGGLES) { f.bag |= 8; if (&f == &me) say("IR GOGGLES  [H]     YOUR SCOPES SEE HEAT TOO", V3(1.0f, 0.35f, 0.25f), 2.4f); }   // (5.8.0 worn, off: H turns them on)   // (5.7.0 an optic replaces the one you had)
        else if (d.kind == D_AMMO) { if (f.nades < nadeMax()) f.nades++;   // (2.9.9.29 and a grenade)
            for (int g = 0; g < NGUNS; g++) if (GUNS[g].clip && (br::on ? f.ammo[g] > 0 : (gunUnlocked(g) || f.ammo[g] > 0))) f.ammo[g] = std::min(GUNS[g].clip * (br::on ? 2 : 3), f.ammo[g] + GUNS[g].clip); }   // (Pub Dick's BG: rounds only for the guns you carry)
        else { bool had = f.ammo[d.kind] > 0; f.ammo[d.kind] += br::on ? (GUNS[d.kind].clip * 2 + 2) / 3 : GUNS[d.kind].clip; if (!GUNS[d.kind].clip && br::on) f.ammo[d.kind] = 1;   /* (the pistol: never runs out once you have it) */ f.rar[d.kind] = std::max(f.rar[d.kind], d.rar); if (!had) fillMag(f, d.kind); if (d.kind > f.gun) selectGun(f, d.kind);
            if (&f == &me && d.rar >= R_RARE && d.kind != G_LAUNCHER) say(d.rar >= R_LEGEND ? "LEGENDARY: SUPPRESSED" : "SUPPRESSED", V3(0.95f, 0.6f, 1.0f), 2.0f); } }   // (5.8.3 a rare gun comes suppressed)   // (a gun comes loaded; the better rarity is kept)
    for (int k = 0; k < 16; k++) { V3 dd = norm(V3(grng.r(-1, 1), grng.r(0, 1), grng.r(-1, 1))); spawn(d.p + V3(0, 0.8f, 0), dd * grng.r(1, 5), grng.r(0.3f, 0.6f), 0.14f, 0, d.kind == D_MED ? V3(1, 4, 1.4f) : isGear(d.kind) || isKit(d.kind) ? gearCol(d.kind) * 1.4f : V3(4, 2.6f, 0.8f), 1, 1, -3); }
    if (mine(f) && !f.remote) { footPickups++; char nm[48]; snprintf(nm, sizeof nm, "%s%s%s", d.kind < NGUNS && d.rar ? RAR[d.rar].name : "", d.kind < NGUNS && d.rar ? " " : "", d.kind >= D_MED ? dropName(d.kind) : GUNS[d.kind].name);
        say(nm, d.kind < NGUNS ? RAR[d.rar].col : SAY_GOOD, 1.4f); gsfx::flat(ws::PICKUP, 0.55f); if (d.kind < NGUNS) placedSfx(gsfx::raiseOf(d.kind) >= 0 ? gsfx::raiseOf(d.kind) : gsfx::S_PISTOL_IN, f.pos + V3(0, 1.3f, 0), 0.5f); else if (isGear(d.kind) || isKit(d.kind)) gsfx::flat(ws::CLOTH, 0.5f, 1, 0.08f);   /* 6.9.3 (the user: "i dont like the pickup sound (gong)"): what it is, handled */ rumble(0.3f, 120); }
    else hear(ws::PICKUP, d.p, 0.7f);
}

// everything on foot for this frame: the showdown's clock, every fighter's step, pick-ups, launcher rounds, the camera's heading
namespace mini { static FootIn think(Fighter& f, float dt); static FootIn youThink(Fighter& f, float dt); static void step(float dt); }
namespace craft { static void step(float dt); }
static void footFrame(float dt) {
    hitFlash = std::max(0.0f, hitFlash - dt); hurtFlash = std::max(0.0f, hurtFlash - dt); footKick *= expf(-9 * dt);
    headFlash = std::max(0.0f, headFlash - dt); killFlash = std::max(0.0f, killFlash - dt);
    { float back = footRecoil * (1 - expf(-7 * dt)); footRecoil -= back; footPitch += back; }   // (the recoil drifts back down)
    for (size_t i = 0; i < dmgNums.size();) { dmgNums[i].age += dt; dmgNums[i].p.y += dt * (1.4f - dmgNums[i].age); if (dmgNums[i].age > 0.95f) dmgNums.erase(dmgNums.begin() + i); else i++; }
    if (sdNow && netRace && state == RACE && countdown <= 0 && !showdownOn) { sdNow = false; netRush = true; player.lap = raceLaps + 1; finishRace(false); }   // tests, online: as if we had just crossed the line
    if (sdNow && !netRace && state == RACE && countdown <= 0 && !showdownOn && !shdResult) { sdNow = false; finalPlace = sdPlace; if (!showdownStart(sdPlace)) { state = RESULTS; resultsT = 0; } }   // tests: as if you had just finished the race in that place
    shareRockets(); stepShowdown(dt); mini::step(dt); craft::step(dt); jet::step(dt); stepShells(dt); nadeStep(dt); stepBlood(dt);   // (3.9.6 shareRockets: the launcher's rockets are the car's)
    if (testStick) { tstick.on = me.on; tstick.ox = 170; tstick.oy = 560; tstick.x = 170 + stickX * 70; tstick.y = 560 - stickY * 70; }   // --stick X,Y (tests): a thumb held on the stick
    bool act = state == RACE, canFire = !showdownOn || shdPhase == SH_FIGHT, canMove = act && (!showdownOn || shdPhase != SH_OVER);
    footTurn = 0;
    if (cliOnFoot && act && countdown <= 0 && !me.on && !showdownOn) { cliOnFoot = false; footLeaveCar(); }   // (--onfoot, tests: out of the car once the race is on)
    if (navWalkPending && act && countdown <= 0) { navWalkPending = false; nav::runTest();   // 4.4 (--navwalk, tests): the walker, at the street end of the way up
        if (nav::testLadder >= 0) { Fighter& w = fighters[navWalkSlot]; bool down = navWalkDown; footSpawn(w, navWalkSlot, down ? nav::testTo : nav::testFrom, 0); if (down) w.pos.y = nav::testTo.y; w.bot = true; w.alive = true; w.hp = 100; navWalkGoal = down ? nav::testFrom : nav::testTo; navWalkOn = true; } }   // (--navwalk down: from the roof to the street)
    for (auto& f : fighters) {
        if (!f.on) continue; if (f.remote) { if (br::net) br::netStepRemote(f, dt); else if (!f.mini) netStepRemote(f, dt); continue; } const deep::Lend its(f.pos); FootIn in;   // (a remote mini Warden: netroam.h moves it)
        if (act && f.alive) { if (f.mini) in = mini::think(f, dt); else if (f.bot) in = &f == &me && !showdownOn && exploreMode ? mini::youThink(f, dt) : botThink(f, dt); else if (!(simMode && heldKeys.empty() && fingers.empty() && !tstick.on && !taim.on)) in = readFootInput(footTurn, dt); else if (&f == &me && cliAds) { in.ads = in.fire = true; footAdsNow = true; } else if (&f == &me && cliHip) in.fire = true; }   // (--ads, tests: down the sights, firing; --hipfire: firing from the hip, the lock-on aiming)
        if (&f == &me && lz::camT > 0.35f && f.alive && (in.fire || in.jump || in.mx * in.mx + in.mz * in.mz > 0.1f)) lz::letGo();   // (6.2 watching one you lit: anything you press brings you back)
        if (br::air(f.id) || br::maybeChute(f, in)) { br::stepAir(f, in, dt); continue; }   // (in the plane, falling, under the canopy: br.h. 5.2.2 or a canopy opened falling off a roof)
        if (&f == &me && jet::isRiding()) { jet::stepGun(in, dt, canFire); continue; }   // (3.6.10.25 sat on the jetski: jetski.h moves you; 3.6.10.33 and your gun there)
        stepFighter(f, in, dt, canFire, canMove);
    }
    for (int i = 0; i < NSLOT; i++) for (int j = i + 1; j < NSLOT; j++) {   // nobody stands inside anybody
        Fighter& a = fighters[i], & b = fighters[j]; if (!a.on || !b.on || !a.alive || !b.alive || br::air(i) || br::air(j)) continue;
        float dx = b.pos.x - a.pos.x, dz = b.pos.z - a.pos.z, d = sqrtf(dx * dx + dz * dz); if (d < 0.75f && d > 0.001f) { float pn = (0.75f - d) * 0.5f / d; const V3 wa = a.pos, wb = b.pos; a.pos.x -= dx * pn; a.pos.z -= dz * pn; b.pos.x += dx * pn; b.pos.z += dz * pn; for (Fighter* g : { &a, &b }) if (q2Deep(g->pos)) { V3 v; W.ctPush(g->pos, FOOT_R, v, bodyK(*g)); if (q2SolidFn && q2SolidFn(g->pos + V3(0, 0.95f, 0))) { const V3 w = g == &a ? wa : wb; g->pos.x = w.x; g->pos.z = w.z; } }   /* (6.5 not into a wall of the base's) */ }
    }
    for (auto& f : fighters) f.claim = 0;
    if (br::net) for (const auto& f : fighters) if (f.remote && f.alive && f.pos.y < -1500) for (auto& d : drops) if (d.back <= 0 && d.p.y < -1500 && flatDist(f.pos, d.p) < 1.3f && fabsf(f.pos.y - d.p.y) < 2) d.back = 1e9f;   // (5.0.2 and taken by the other one in the duel, in their game: gone here too)
    if (!showdownOn) for (auto& d : drops) if (d.back > 0) d.back = std::max(0.0f, d.back - dt);   // (the town's come back by themselves)
    // pick-ups: run over one to take it (a medkit or armour only if you need it; a gun only if you have the keys for it)
    for (auto& f : fighters) {
        f.lockT = std::max(0.0f, f.lockT - dt); if (!f.on || !f.alive || !act || f.remote) continue;
        if (!showdownOn && !mine(f)) continue;   // (the town's pick-ups are yours: a mini Warden does not shop)
        for (auto& d : drops) {
            if (d.back > 0 || flatDist(f.pos, d.p) > 1.3f || fabsf(f.pos.y - d.p.y) > 2) continue;
            if (!canTake(f, d)) {
                if (mine(f) && d.kind < NGUNS && f.lockT <= 0) { char b[64]; int need = GUNS[d.kind].keys - totalKeys(); snprintf(b, sizeof b, "%s: FIND %d MORE KEY%s", GUNS[d.kind].name, need, need == 1 ? "" : "S"); say(b, SAY_INFO, 2); tone(180, 0.15f, 0.4f, 2); f.lockT = 3; }
                continue;
            }
            if (netShd) { if (d.idx >= 0) f.claim |= (uint16_t)(1u << d.idx); continue; }   // online: ask the server for it
            if (br::net && d.p.y > -1500) { if (d.idx >= 0) br::netClaim(f.id, d.idx); continue; }   // (Pub Dick's BG online: the same. 5.0.2 not the gauntlet's two guns: no number at the server, laid alike in each game, taken here)
            takeDrop(f, d); d.back = br::on ? 1e9f : showdownOn ? SH_RESPAWN * (d.kind == G_LAUNCHER ? 3 : 1) : 40.0f;   // the grenade launcher is slow to come back
        }
    }
    if (showdownOn && shdPhase == SH_DRIVE) for (int k = 0; k < 2; k++) spawn(shdSite + V3(grng.r(-0.5f, 0.5f), grng.r(0, 45), grng.r(-0.5f, 0.5f)), V3(0, 6, 0), 1.0f, 0.5f, 0, V3(4, 1.6f, 0.4f), 0.9f, 1, 0);   // a beacon over the middle of the ring, to drive at
    static unsigned sparkSeed = 12345u; auto sr = [&]() { sparkSeed = sparkSeed * 1664525u + 1013904223u; return (sparkSeed >> 8) * (1.0f / 16777216.0f); };   // (its own dice: the town's pick-ups must not change the race's)
    for (auto& d : drops)
        if (d.back <= 0 && (showdownOn ? grng.f() : sr()) < dt * 5 && ((showdownOn && !br::on) || flatDist(d.p, avatarPos()) < (br::on ? 70 : 160)))
            spawn(d.p + (showdownOn ? V3(grng.r(-0.3f, 0.3f), 0.2f, grng.r(-0.3f, 0.3f)) : V3(sr() * 0.6f - 0.3f, 0.2f, sr() * 0.6f - 0.3f)), V3(0, 2.2f, 0), 0.9f, 0.09f, 0,
                    d.kind == D_MED      ? V3(0.6f, 3, 1)
                    : isGear(d.kind) || isKit(d.kind) ? gearCol(d.kind) : d.kind == D_AMMO ? V3(2.6f, 2.2f, 0.5f) : d.kind == D_KEY ? V3(4, 2.4f, 0.3f)
                                         : RAR[d.rar].col * 3.2f,
                    0.9f, 1, 0); // a column of sparks marks each one
    // out of the car in a race: the racers do not stop for you
    if (racersAreTargets() && me.on && me.alive && me.hurtT <= 0 && me.rollT <= 0) for (auto& a : ai) {
        if (a.dead || a.speed < 6 || flatDist(a.pos, me.pos) > 2.3f || fabsf(a.pos.y - me.pos.y) > 2) continue;
        V3 d = norm(V3(me.pos.x - a.pos.x, 0, me.pos.z - a.pos.z)); damageFighter(me, 35, -1, d); me.vel = me.vel + d * 8.0f; say(me.alive ? "RUN DOWN!" : "WASTED", SAY_WARN, 1.5f); break;
    }
    if (!showdownOn && !q2In && me.on && !me.alive && me.deadT > 2.2f && state == RACE) {   /* (4.6 in a Quake 2 level: q2mon.h brings you back at its start, or the car would be left far above) */ me.on = false; roamHp = footMaxHp; camInit = false; say("BACK IN THE CAR", SAY_COOL, 1.5f); }
    // the camera's heading: the mouse or right stick turns it; it swings to keep a locked target in view, and leans into a sideways run
    if (shdSpectate) {   // watching: the view follows the heading of whoever it is on
        if (!fighters[shdWatch].on || (!fighters[shdWatch].alive && fighters[shdWatch].deadT > 1.8f)) for (int i = 0; i < NFIGHT; i++) if (fighters[i].on && fighters[i].alive) { shdWatch = i; break; }
        const Fighter& w = fighters[shdWatch]; if (w.on && w.alive) footYaw = wrapPi(footYaw + wrapPi(w.yaw - footYaw) * (1 - expf(-2.5f * dt))); else if (w.on) footYaw = wrapPi(footYaw + 0.25f * dt);
    } else if (me.on) {
        float sens = footAdsNow ? 0.55f : 1.0f; footYaw -= footMouseX * 0.0032f * sens; footPitch = clampf(footPitch + footMouseY * 0.0026f * sens, FOOT_PITCH_UP, 0.9f);
        if (!footAdsNow && footPitch < -0.15f) footPitch += (-0.15f - footPitch) * (1 - expf(-5 * dt));   // (out of the sights the view comes back down)
        if (cliAimMini) { V3 q; if (jetdrop::firstAt(q)) cliAimAt = q + V3(0, cliAimHead ? 1.75f : 1.1f, 0); }   // (--aimmini: at a rooftop mini Warden)
        if (cliAimDol) { V3 q; if (dolphin::firstAt(q)) cliAimAt = q; }   // (--aimdolphin)
        if (cliAimCactus && cactus::count()) cliAimAt = cactus::posOf(0);   // (3.6.10.52 --aimcactus)
        if (cliAim && me.alive) { V3 d = cliAimAt - (me.pos + V3(0, footEyeY(me), 0) + yawRight(footYaw) * (0.55f + 0.4f * footAdsK)); if (scopeK() > 0) d = cliAimAt - (me.pos + V3(0, footEyeY(me), 0));   // (2.9.9.27 through the scope the line starts at your eye)
            footYaw = atan2f(d.x, d.z); footPitch = clampf(-atan2f(d.y, sqrtf(d.x * d.x + d.z * d.z)), FOOT_PITCH_UP, 0.9f); }   // (--aimat, tests: within the limits you have)
        if (me.alive && me.target >= 0 && me.aim > 0.5f) { V3 d = tgtPos(me.target) - me.pos; footYaw += wrapPi(atan2f(d.x, d.z) - footYaw) * (1 - expf(-3.2f * dt)); }
        else if (me.alive) footYaw -= footTurn * 1.15f * dt * clampf(me.run / FOOT_RUN, 0, 1);
        else if (showdownOn) footYaw += 0.25f * dt;
        footYaw = wrapPi(footYaw);
    }
    footMouseX = footMouseY = 0;
    // down the sights: what the middle of the view rests on (the camera looks along this line), for the shot and the crosshair
    footAdsK += ((footAdsNow && me.on && me.alive ? 1.0f : 0.0f) - footAdsK) * (1 - expf(-12 * dt));
    { if (scopeWanted()) scopeEase = std::min(1.0f, scopeEase + dt / 0.45f); else scopeEase = std::max(0.0f, scopeEase - dt / 0.25f); }   // (2.9.9.27 the scope comes up to your eye smoothly)
    if (me.on) { V3 D(sinf(footYaw) * cosf(footPitch), -sinf(footPitch), cosf(footYaw) * cosf(footPitch)), pv = me.pos + V3(0, footEyeY(me), 0) + yawRight(footYaw) * (0.55f + 0.4f * footAdsK);
        if (scopeK() > 0.0f) pv = pv + (scopeEye() - pv) * scopeK();   // (2.9.9.27 scoped: the line runs from your eye)
        float t = glassRay(pv, D, 250, false, nullptr), t2; int k2; footAimHot = false;
        for (int i = 1; i < NSLOT; i++) { const Fighter& o = fighters[i]; if (!o.on || !o.alive) continue; for (float hh : { 0.5f, 1.0f, 1.5f }) { V3 q = o.pos + V3(0, hh * bodyK(o), 0) - pv; float tt = dot(q, D); if (tt > 0 && tt < t && len(q - D * tt) < 0.45f) { t = tt; footAimHot = true; } } }
        if (jetdrop::hitLine(pv, D, t, t2, k2)) { t = t2; footAimHot = true; } if (dolphin::hitLine(pv, D, t, t2, k2)) t = t2;
        footAimPt = pv + D * std::max(t, 1.0f);
        if (footTouchAim && !footAdsNow) {   // 2.9.1 the finger's ray from the camera, through the screen where it is
            V3 fw = D, rt = yawRight(footYaw), up = V3(rt.y * fw.z - rt.z * fw.y, rt.z * fw.x - rt.x * fw.z, rt.x * fw.y - rt.y * fw.x), ce = pv - D * clampf(rayWorld(pv, D * -1.0f, 4.6f, false) - 0.4f, 0.7f, 4.6f);   // (the camera as footCamera places it, unsmoothed)
            float th = tanf(camFovNow * 0.5f * 3.14159265f / 180), nx = taim.x / uiW * 2 - 1, ny = 1 - taim.y / 720 * 2; V3 R = norm(fw + rt * (nx * th * camAspNow) + up * (ny * th));
            float tt = glassRay(ce, R, 300, false, nullptr); footAimHot = false;
            for (int i = 1; i < NSLOT; i++) { const Fighter& o = fighters[i]; if (!o.on || !o.alive) continue; for (float hh : { 0.5f, 1.0f, 1.5f }) { V3 q = o.pos + V3(0, hh * bodyK(o), 0) - ce; float u = dot(q, R); if (u > 0 && u < tt && len(q - R * u) < 0.5f) { tt = u; footAimHot = true; } } }
            if (jetdrop::hitLine(ce, R, tt, t2, k2)) { tt = t2; footAimHot = true; }
            footAimPt = ce + R * std::max(tt, 2.0f);
            float fx = taim.x / uiW; if (fx > 0.9f) footYaw -= std::min(1.0f, (fx - 0.9f) / 0.07f) * 1.8f * dt; else if (fx < 0.57f) footYaw += std::min(1.0f, (0.57f - fx) / 0.06f) * 1.8f * dt;
            { float fy = taim.y / 720; if (fy < 0.16f) footPitch = std::max(FOOT_PITCH_UP, footPitch - std::min(1.0f, (0.16f - fy) / 0.1f) * 1.2f * dt); else if (fy > 0.9f) footPitch = std::min(0.9f, footPitch + std::min(1.0f, (fy - 0.9f) / 0.07f) * 1.2f * dt); }   // (2.9.9.28 held near the top or bottom: the view tilts up or down)   // (held at the right edge, or the middle of the screen: the view turns that way)
        } }
}
// a new race (or a trip back to the menus): everyone back in their cars, pockets refilled
static void footReset();
static bool roamAfterOk();
static void roundReset();   // 6.2 glass.h
static void footReset() {
    roundReset();
    for (auto& f : fighters) f = Fighter(); for (int i = 0; i < NSLOT; i++) { fighters[i].id = i; if (i >= NFIGHT) fighters[i].alive = false; }   // (the places past the five are for free roam's mini Wardens: out of it here)
    netShd = shdSpectate = carHidden = false; shdWatch = 0;
    showdownOn = false; shdPhase = SH_OFF; shdCut = false; shdResult = false; shdWinner = -1; shdRacePlace = 0; drops.clear(); splats.clear(); gibs.clear(); shells.clear(); footMouseFire = footMouseAds = footAdsNow = false; footAdsK = 0;
    dmgNums.clear(); headFlash = killFlash = footRecoil = 0; headshots = 0; tstick.on = false; hitFlash = hurtFlash = footKick = 0;
    layTownDrops();   // (2.4: ammunition and medkits about the town)
    roamHp = footMaxHp; roamCarTarget = false; for (int g = 0; g < NGUNS; g++) { roamAmmo[g] = gunUnlocked(g) ? GUNS[g].clip * (g == G_SMG ? 2 : 1) : 0; roamRar[g] = 0; } rocketGift = roamAmmo[G_LAUNCHER]; roamAmmo[G_LAUNCHER] = 0; roamNades = gunUnlocked(G_PISTOL) ? 2 : 0;   // (2.9.9.29 and two grenades, once you have a gun at all)
    reloadTook = swapTook = -1; swapClock = -1; reloadsDone = botReloads = swapsDone = dryClicks = 0; magFlash = 0;
}

// ---- the camera on foot: over the right shoulder, pulled in by walls; from above for the intro; round the winner at the end ----
// 2.9.9.27 the AK's scope: with it raised (down the sights), you look through it from your eye. scopeK: how far into
// the scope (0 out, 1 in); scopeEye: where your eye is
static bool scopeWanted() { return me.on && me.alive && !shdSpectate && gunScoped(gunInHand(me)) && footAdsNow; }
static float scopeK() { if (lz::camOn() || !me.on || !me.alive || shdSpectate || !gunScoped(gunInHand(me))) return 0; float u = clampf(scopeEase, 0, 1); return u * u * (3 - 2 * u); }
static V3 scopeEye() { V3 D(sinf(footYaw) * cosf(footPitch), -sinf(footPitch), cosf(footYaw) * cosf(footPitch)); return me.pos + V3(0, footEyeY(me), 0) + D * 0.2f; }
static bool scopeSeen() { return scopeK() > 0.62f; }
static float holoK() { if (lz::camOn() || !me.on || !me.alive || shdSpectate || opticOn(me) != 1 || !kit::takesOptic(gunInHand(me))) return 0; float u = clampf((footAdsK - 0.15f) / 0.7f, 0, 1); return u * u * (3 - 2 * u); }   // (5.7.2 the holographic sight up at your eye)   // (your own body hidden once the camera is up at your head)
// where your eye sits off the scope's axis (in the scope's radii, 0 on it): it lags as you turn, bobs as you move and
// drifts as you breathe, so the tube's shadow creeps in on that side. scopeByPost: the picture's last pass drew the
// scope's glass and eyepiece (else the HUD draws a plain mask)
static bool scopeByPost = false;
static V3 scopeEyeOff() {
    static float ly = 0, lp = 0, ex = 0, ey = 0, lt = -1; float dt = lt < 0 ? 0 : clampf(T - lt, 0, 0.1f); lt = T;
    float vy = dt > 0 ? wrapPi(footYaw - ly) / dt : 0, vp = dt > 0 ? (footPitch - lp) / dt : 0; ly = footYaw; lp = footPitch;
    float mv = clampf(sqrtf(me.vel.x * me.vel.x + me.vel.z * me.vel.z) / 4, 0, 1);
    float tx = clampf(-vy * 0.05f, -0.09f, 0.09f) + 0.012f * sinf(T * 0.9f) + mv * 0.03f * sinf(T * 7.5f), ty = clampf(vp * 0.05f, -0.09f, 0.09f) + 0.01f * sinf(T * 0.6f + 1) + mv * 0.03f * fabsf(cosf(T * 7.5f));
    float a = 1 - expf(-6 * dt); ex += (tx - ex) * a; ey += (ty - ey) * a; return V3(ex, ey, 0);
}
// (2.9.9.30 how close each scope brings you: foot.h scopeFovOf)
static float footCamSideNow() {   // (tests: where the on-foot camera sits across you: + over your right shoulder, - your left)
    float sh = 0.55f * (optShoulder ? -1.0f : 1.0f); return sh; }
namespace br { static bool camera(V3& eye, V3& tgt, V3& up, float& fov, float dt); }
static void footCamera(V3& eye, V3& tgt, V3& up, float& fov, float dt);
static float footCamAboveNow() {   // (tests: how far the on-foot camera sits above the ground under it)
    V3 e, t, u; float f; footCamera(e, t, u, f, 0.5f); return e.y - W.H(e.x, e.z); }
static int camFrames = 0, camBlocked = 0;   // (5.1.8 tests)
static float camJerkSum = 0, camJerkMax = 0; static int camJerkN = 0;   // (6.1 tests: how far the eye jumps from where it was going, a frame: metres, all of them and the worst)
static int q2LiftCarried = 0;   // (5.1.9 tests: frames someone was carried by a Quake 2 lift)
static int feetN = 0, feetDeepB = 0, feetDeepA = 0; static float feetMaxA = 0;   // (5.1.9 tests)
static void footCamera(V3& eye, V3& tgt, V3& up, float& fov, float dt) {
    if (lz::camera(eye, tgt, up, fov, dt)) return;   // (6.2 the chest alight)
    if (br::camera(eye, tgt, up, fov, dt)) return;   // (in the plane: br.h)
    static V3 eyeS; static bool init = false; static float lastT = -1;
    const Fighter* s = shdSpectate ? &fighters[shdWatch] : &me; float yaw = footYaw, pitch = footPitch - footKick * 0.035f, dist = (footOldMove ? 4.6f : 3.7f) - 0.9f * s->aim + (s->sprinting ? 0.4f : 0.0f), shoulder = s->alive ? 0.6f : 0.0f;   // (3.9.0 in closer over the shoulder)
    if (br::air(0) && me.alive) { dist = 11; shoulder = 0; }   // (falling or under the canopy: further back, to see it and the ground)
    if (!shdSpectate && footAdsK > 0.01f) { dist += (2.1f - dist) * footAdsK; shoulder += 0.4f * footAdsK; }   // down the sights: in close over the shoulder
    if (showdownOn && !shdSpectate && !me.alive && me.deadT > 1.8f + lz::extra(me)) for (auto& f : fighters) if (f.on && f.alive) { s = &f; break; }            // you are out: watch the others
    if (showdownOn && shdPhase == SH_OVER && shdWinner >= 0) { s = &fighters[shdWinner]; yaw = s->yaw + (float)M_PI + 0.5f * sinf(shdOverT * 0.45f); pitch = 0.10f; dist = 4.4f; shoulder = 0; }
    { float u = clampf((-pitch - 0.5f) / 0.95f, 0, 1); u = u * u * (3 - 2 * u); dist *= 1 - 0.3f * u; shoulder += 0.75f * u; }   // (2.9.9.28 looking up: the camera comes in a little and out to the side, so it stays over the ground and you see the sky past your shoulder, not your arm)
    V3 D(sinf(yaw) * cosf(pitch), -sinf(pitch), cosf(yaw) * cosf(pitch)), pivot = s->pos + V3(0, s->alive ? footEyeY(*s) : 0.8f, 0) + yawRight(yaw) * (shoulder * (optShoulder ? -1.0f : 1.0f));   // (2.9.9.26 the Options page can put the camera over your left shoulder: you on the right of the screen)
    // 3.6.10.64 the point the camera follows trails the body a touch (more running, less aiming), rides over a kerb instead of
    // jumping it (stepOff), and bobs a little with each footfall; the view still turns straight with the mouse or stick
    { static V3 pv; static float pvT = -1; pv = camHop.at(pv); float run = clampf(s->run / FOOT_RUN, 0, 1.3f), aimK = std::max(s->aim, footAdsK);
      pivot.y += s->stepOff * 0.8f - 0.022f * std::min(run, 1.0f) * (0.5f + 0.5f * cosf(2 * s->stride)) * (1 - aimK) - (footOldMove ? 0.0f : 0.14f * s->landK);   // (3.9.0 a dip as you land)
      if (pvT < 0 || T - pvT > 0.25f || len(pivot - pv) > 3) pv = pivot; pvT = T;
      float kh = (footOldMove ? 16.0f : 30.0f) + 26 * aimK, kv = (footOldMove ? 10.0f : 16.0f) + 20 * aimK; pv.x += (pivot.x - pv.x) * (1 - expf(-kh * dt)); pv.z += (pivot.z - pv.z) * (1 - expf(-kh * dt)); pv.y += (pivot.y - pv.y) * (1 - expf(-kv * dt));   // (3.9.0 it keeps up with you)
      if (s->alive && !s->riding && !br::air(s->id) && !(showdownOn && shdPhase == SH_OVER)) pivot = pv; }   // (Pub Dick's BG: nor falling: at 50 m/s it lagged past its reset and snapped back)   // (3.6.10.65 not on the jetski: at its speeds it lagged two metres and jumped back)
    // 5.1.8 (the user: "camera going behind walls in gauntlet and main level") everything solid is looked for, not only the
    // boxes (the triangle collider too: a Quake 2 level's walls, the town's walls, trunks and props, two-sided); the
    // shoulder is pulled in when a wall is right beside you (the line out started inside it and saw nothing), and the
    // lens has a width: four more lines from round the pivot, so a wall at a slant does not slip past the one middle line
    auto camRay = [](V3 o, V3 d, float m) { return std::min(rayWorld(o, d, m, false), W.ctRay(o, d, m)); };
    { const V3 body = s->pos + V3(0, s->alive ? footEyeY(*s) : 0.8f, 0); V3 sd = pivot - body; sd.y = 0; const float sl = len(sd);
      if (sl > 0.01f) { sd = sd * (1 / sl); const float t = camRay(body, sd, sl + 0.3f); if (t < sl + 0.3f) { pivot.x = body.x + sd.x * std::max(0.0f, t - 0.3f); pivot.z = body.z + sd.z * std::max(0.0f, t - 0.3f); } } }
    // 6.1 in a tower's stairwell the camera comes in closer, gently, before the floors and flights round you make it
    { static float wellK = 0, wT = -9; float in = 0; for (size_t i = 0; i + 7 < W.walkUps.size(); i += 8) { const float* q = &W.walkUps[i]; const float dx = s->pos.x - q[0], dz = s->pos.z - q[1], d = dx * q[3] + dz * q[4], c = dx * q[4] - dz * q[3], c0 = q[6] - World::TW_CORE;
          if (s->pos.y > q[2] - 0.5f && s->pos.y < q[2] + q[7] * World::TW_F + 2.5f && d > c0 - 2.2f && d < q[6] + 0.3f && c > -5.3f && c < -0.3f) in = clampf((d - c0 + 2.2f) / 1.6f, 0, 1); }
      if (T - wT > 0.25f) wellK = in; const float gone = clampf(T - wT, 0, 0.1f); wT = T; wellK += clampf(in - wellK, -1.6f * gone, 2.6f * gone); const float k = wellK * wellK * (3 - 2 * wellK); dist += (std::min(dist, 1.5f) - dist) * k; }
    const float minD = 0.25f;   // (it was 0.7 in the town: that held it 0.7 m back even through a wall right behind you)
    { const V3 rt = yawRight(yaw), upv2(0, 1, 0); float dd = camRay(pivot, D * -1.0f, dist + 0.4f) - 0.4f;
      for (V3 off : { rt * 0.28f, rt * -0.28f, upv2 * 0.2f, upv2 * -0.2f }) { const float ol = len(off); if (camRay(pivot, off * (1 / ol), ol + 0.05f) < ol + 0.05f) continue;   // (that corner of the lens starts in a wall: not counted)
          dd = std::min(dd, camRay(pivot + off, D * -1.0f, dist + 0.4f) - 0.4f); }
      dist = clampf(dd, minD, dist);
      // 6.1 (the user: "the camera shakes like crazy going up the stairs") in at once when something comes between, but out again
      // only slowly, and only once there has been room for a moment: on stairs what is behind you changes with every step,
      // and the camera went in and out by up to three metres from one frame to the next
      static float dS = 3, dT = -9, room = 0; if (T - dT > 0.25f || dS > dist + 6) dS = dist; const float gone = clampf(T - dT, 0, 0.1f); dT = T;
      if (dist < dS) { dS += std::max(dist - dS, -std::max(9.0f, (dS - dist) * 14) * gone); if (dist < dS - 0.6f) dS = dist + 0.6f; room = 0; } else { room += gone; if (room > 0.25f) dS = std::min(dist, dS + 2.2f * gone); }
      dist = dS; }
    V3 want = pivot - D * dist; if (!q2Deep(pivot)) want.y = std::max(want.y, W.H(want.x, want.z) + 0.35f);
    eyeS = camHop.at(eyeS); camHop.on = false;   // (6.4)
    if (!init || T - lastT > 0.25f || len(want - eyeS) > 8) { eyeS = want; init = true; } lastT = T;
    eyeS = eyeS + (want - eyeS) * (1 - expf(-22 * dt));
    { V3 v = eyeS - pivot; const float L = len(v); if (L > 0.05f) { const float t = camRay(pivot, v * (1 / L), L + 0.3f) - 0.3f; if (t < L) eyeS = pivot + v * (std::max(t, std::min(minD, L)) / L); }
      const V3 body = s->pos + V3(0, s->alive ? footEyeY(*s) : 0.8f, 0), w = eyeS - body; const float M = len(w); if (M > 0.3f) { const float t2 = camRay(body, w * (1 / M), M + 0.2f) - 0.2f; if (t2 < M) eyeS = body + w * (std::max(t2, 0.25f) / M); } }   // (and seen from your head: not round the corner of a wall the shoulder is past)   // (5.1.8 the smoothed eye never left behind a wall the view swung or walked into: in, at once)
    eye = eyeS;
    { static V3 e1, e2; static float lt = -9; static int run = 0; if (T - lt > 0.1f) run = 0; if (T > lt) { if (run >= 2 && T > 0.6f) { const float j = len(eye - e1 * 2.0f + e2); camJerkSum += j; camJerkN++; camJerkMax = std::max(camJerkMax, j); } e2 = e1; e1 = eye; run++; lt = T; } }
    if (s == &me && me.alive && !me.riding) { camFrames++; const V3 body = me.pos + V3(0, footEyeY(me), 0), v = eye - body; const float L = len(v); if (L > 0.3f && camRay(body, v * (1 / L), L) < L - 0.05f) camBlocked++; }   // (5.1.8 tests: frames the eye was behind something from your head)
    tgt = pivot + D * 12.0f; up = V3(0, 1, 0); static float sprintK = 0; sprintK += ((me.sprinting ? 1.0f : 0.0f) - sprintK) * (1 - expf(-6 * dt)); fov = 60 + (footOldMove ? 5.0f : 9.0f) * sprintK + 6 * me.slideK - 6 * me.aim * (1 - footAdsK) - 24 * footAdsK + fovKick;   // (3.9.0 the sprint widens the view, eased in and out)
    if (me.on && footAdsK > 0) fov *= 1 - footAdsK * (1 - kit::adsZoom(me, gunInHand(me)));   // (5.7.0 a holographic sight a touch closer, the IR scope twice)
    { const bool ir = me.on && me.alive && opticOn(me) == 2 && gunInHand(me) != G_FISTS && gunInHand(me) != G_LAUNCHER; float u = !ir ? 0.0f : gunScoped(gunInHand(me)) ? clampf((scopeK() - 0.93f) / 0.07f, 0, 1) : clampf((footAdsK - 0.85f) / 0.15f, 0, 1);   // (5.8.1 the user: "the IR is coming in too early on the scope": only once the scope's glass, or the IR sight, is right at your eye)
      kit::thermalK = kit::cliHeat ? 1.0f : u * u * (3 - 2 * u); kit::thermalView = kit::thermalK > 0.005f; if (kit::thermalView) kit::thermalFrames++; }
    if (float k = scopeK(); k > 0.0f) {   // (2.9.9.27 the camera glides from over the shoulder up into your eye, and the zoom follows it in)
        V3 se = scopeEye(); eye = eye + (se - eye) * k; tgt = eye + D * 12.0f;
        float kz = clampf((k - 0.25f) / 0.75f, 0, 1); kz = kz * kz * (3 - 2 * kz); fov = expf(logf(std::max(fov, 1.0f)) + (logf(scopeFovOf(gunInHand(me)) + fovKick * 0.2f) - logf(std::max(fov, 1.0f))) * kz);
    }   // (2.9.9.27 through the AK's scope: from your eye, close in)   // (and zoomed)
    if (float k = holoK(); k > 0.0f) { V3 se = me.pos + V3(0, footEyeY(me), 0); eye = eye + (se - eye) * k; tgt = eye + D * 12.0f; }   // (5.7.2 the holo: up to your eye, as the scope)
}

// ---- drawing ----
static void buildShowdownMeshes() {
    buildFighter();
    { MB m; const int N = 20; V3 glow(1.0f, 0.75f, 0.3f), rim(0.10f, 0.10f, 0.12f);   // a low glowing pad under each pick-up
      for (int i = 0; i < N; i++) { float a0 = 2 * (float)M_PI * i / N, a1 = 2 * (float)M_PI * (i + 1) / N; V3 p0(cosf(a0), 0, sinf(a0)), p1(cosf(a1), 0, sinf(a1));
          m.tri(V3(0, 0.05f, 0), p1 * 0.62f + V3(0, 0.05f, 0), p0 * 0.62f + V3(0, 0.05f, 0), glow, 3); m.quad(p0 * 0.62f + V3(0, 0.05f, 0), p1 * 0.62f + V3(0, 0.05f, 0), p1 * 0.8f, p0 * 0.8f, rim, 0); }
      padMesh.upload(m); }
    { MB m; V3 white(0.9f, 0.9f, 0.9f), green(0.2f, 1.0f, 0.35f); m.abox(V3(0, 0, 0), V3(0.26f, 0.19f, 0.10f), white, 0); m.abox(V3(0, 0, 0.102f), V3(0.13f, 0.045f, 0.004f), green, 3); m.abox(V3(0, 0, 0.102f), V3(0.045f, 0.13f, 0.004f), green, 3);
      m.abox(V3(0, 0, -0.102f), V3(0.13f, 0.045f, 0.004f), green, 3); m.abox(V3(0, 0, -0.102f), V3(0.045f, 0.13f, 0.004f), green, 3); m.abox(V3(0, 0.21f, 0), V3(0.08f, 0.02f, 0.02f), V3(0.1f, 0.1f, 0.1f), 5); medMesh.upload(m); }
    { MB m; V3 kev(0.07f, 0.10f, 0.16f), plate(0.25f, 0.5f, 1.0f);
      loft(m, { { -0.24f, 0.02f, 0.02f, 0 }, { -0.22f, 0.17f, 0.12f, 0 }, { 0.0f, 0.19f, 0.13f, 0 }, { 0.16f, 0.20f, 0.13f, 0 }, { 0.22f, 0.12f, 0.10f, 0 }, { 0.24f, 0.02f, 0.02f, 0 } }, 12, [&](int, float, V3& c, float& mat) { c = kev; mat = 5; });
      m.abox(V3(0, 0.0f, 0.118f), V3(0.10f, 0.11f, 0.012f), plate, 3); vestMesh.upload(m); }
    { MB m; V3 olive(0.22f, 0.26f, 0.12f), brass(1.0f, 0.75f, 0.25f), dark(0.05f, 0.05f, 0.05f);   // a box of rounds: olive, a brass band, a handle, rounds poking out of the top
      m.abox(V3(0, 0, 0), V3(0.24f, 0.14f, 0.12f), olive, 0); m.abox(V3(0, 0.02f, 0), V3(0.245f, 0.025f, 0.125f), brass, 3); m.abox(V3(0, 0.17f, 0), V3(0.09f, 0.015f, 0.02f), dark, 5);
      for (int i = 0; i < 5; i++) m.abox(V3(-0.16f + i * 0.08f, 0.17f, 0.06f), V3(0.018f, 0.04f, 0.018f), brass, 3); ammoMesh.upload(m); }
}
namespace br { static void draw(Prog& p, bool lit); static bool near(V3 p, float r); }
static void drawDrops(Prog& p, bool lit, int only = -1);
static void dropBeams(const M4& VP, V3 cam, float hdr, int only = -1);
static void drawShowdown(Prog& p, bool lit) {
    drawFighters(p, lit); br::draw(p, lit);
    if (lit) { p.f1("uChrome", 0); p.f1("uBrake", 0); p.f1("uGone", 0); p.v3("uPaint", V3(0.5f, 0.5f, 0.5f)); }
    drawDrops(p, lit);
}
// what lies about to be picked up. only: 6.4 what is seen through a hillside's door, 1 the BSP's, 0 the island's; -1 all
static void drawDrops(Prog& p, bool lit, int only) {
    if (br::on) kit::temp(p, 0.55f);   // (6.1 found in the dark with the goggles, as the crates are)
    for (size_t i = 0; i < drops.size(); i++) {
        const Drop& d = drops[i]; if (only >= 0 && (d.p.y < -1500) != (only == 1)) continue; if (br::on && (d.back > 0 || !br::near(d.p, 150))) continue; float spin = T * 1.6f + i * 1.3f; V3 q = d.p + V3(0, 0.85f + 0.10f * sinf(T * 2.2f + i), 0);
        if (lit) { p.m4("uModel", translate(d.p)); padMesh.draw(); }
        if (d.back > 0) continue;   // taken: only its pad is left until it comes back
        if (d.kind == D_KEY) { if (lit) p.v3("uPaint", V3(1.0f, 0.70f, 0.12f)); p.m4("uModel", mul(translate(q), mul(rotY(spin), scale(0.55f, 0.55f, 0.55f)))); keyMesh.draw(); continue; }
        if (d.kind == D_MED) { p.m4("uModel", mul(translate(q), mul(rotY(spin), scale(1.5f, 1.5f, 1.5f)))); medMesh.draw(); }
        else if (d.kind == D_ARMOUR) { p.m4("uModel", mul(translate(q), mul(rotY(spin), scale(1.5f, 1.5f, 1.5f)))); vestMesh.draw(); }
        else if (d.kind == D_AMMO) { p.m4("uModel", mul(translate(q), mul(rotY(spin), scale(1.5f, 1.5f, 1.5f)))); ammoMesh.draw(); }
        else if (d.kind == D_HELMET || d.kind == D_BOOTS || d.kind == D_PANTS) { if (lit) p.v3("uPaint", V3(0.5f, 0.5f, 0.5f)); ualb::drawPickup(p, d.kind == D_HELMET ? ualb::GR_HELMET : d.kind == D_BOOTS ? ualb::GR_BOOTS : ualb::GR_PANTS, mul(translate(q), mul(rotY(spin), scale(1.6f, 1.6f, 1.6f)))); }   // (5.6.1 the piece itself)
        else if (isKit(d.kind)) { kit::build(); p.m4("uModel", mul(translate(q), mul(rotY(spin), scale(4.5f, 4.5f, 4.5f)))); (d.kind == D_HOLO ? kit::holoM : d.kind == D_IRSCOPE ? kit::irM : d.kind == D_GOGGLES ? kit::gogM : kit::suppM).draw(); }   // (5.7.0 an attachment, big enough to see)
        else { p.m4("uModel", mul(translate(q), mul(rotY(spin), mul(rotX(-0.35f), scale(2.3f, 2.3f, 2.3f))))); gunMesh[d.kind].draw(); }
    }
    if (br::on) kit::temp(p, kit::ambient());
}
// the ring: a wall of light standing on the ground all the way round
static void dropBeams(const M4& VP, V3 cam, float hdr, int only) {
    static std::vector<float> rv; rv.clear();
    {   // 2.7 a beam of light in its rarity's colour over every gun lying about: taller and brighter the better it is
        for (const Drop& d : drops) {
            if (d.back > 0 || (d.kind >= NGUNS && d.kind != D_KEY) || flatDist(d.p, cam) > 180 || (only >= 0 && (d.p.y < -1500) != (only == 1))) continue; V3 c = d.kind == D_KEY ? V3(3.6f, 1.9f, 0.2f) : RAR[d.rar].col * (1.2f + 0.5f * d.rar); float h = d.kind == D_KEY ? 9.0f : 2.2f + 1.6f * d.rar, r = 0.30f + 0.06f * d.rar, al = 0.35f + 0.13f * d.rar;
            auto bv = [&](float a, float v) { V3 q = d.p + V3(cosf(a) * r, v * h, sinf(a) * r); float e[11] = { q.x, q.y, q.z, a * 3.0f, v, c.x, c.y, c.z, al, r, 0 }; rv.insert(rv.end(), e, e + 11); };
            for (int i = 0; i < 10; i++) { float a0 = 0.6283f * i, a1 = a0 + 0.6283f; bv(a0, 0); bv(a1, 0); bv(a1, 1); bv(a0, 0); bv(a1, 1); bv(a0, 1); }
        }
        if (!rv.empty()) { setCommon(pRing, VP, cam, hdr); gfx::blend(gfx::B_PREMUL); gfx::depthWrite(false); gfx::data(partBuf, rv.data(), rv.size() * 4, true); gfx::draw(partBuf, 0, (int)(rv.size() / 11)); gfx::depthWrite(true); rv.clear(); }
    }
}
static void drawRing(const M4& VP, V3 cam, float hdr) {
    static std::vector<float> rv; rv.clear(); dropBeams(VP, cam, hdr);
    if (!showdownOn || shdResult) return; const int N = br::on ? 160 : 120; const float H = br::on ? 320 : 11; bool closing = shdPhase == SH_FIGHT && shdRingTgt < shdRing - 0.4f;
    V3 col = br::on ? (closing ? V3(0.9f, 1.05f, 1.5f) : V3(0.65f, 0.8f, 1.2f)) : closing ? V3(1.7f, 0.22f, 0.08f) : V3(1.5f, 0.55f, 0.12f); float alpha = shdPhase == SH_FIGHT ? 1.0f : 0.5f;   // (Pub Dick's BG: the fog's edge, a pale blue wall)
    auto vert = [&](float a, float v) { V3 q(shdSite.x + cosf(a) * shdRing, 0, shdSite.z + sinf(a) * shdRing); q.y = std::max(W.H(q.x, q.z), 0.0f) + 0.03f + v * H;
        float d[11] = { q.x, q.y, q.z, a * shdRing, v, col.x, col.y, col.z, alpha, shdRing, closing ? 1.0f : 0.0f }; rv.insert(rv.end(), d, d + 11); };
    for (int i = 0; i < N; i++) { float a0 = 2 * (float)M_PI * i / N, a1 = 2 * (float)M_PI * (i + 1) / N; vert(a0, 0); vert(a1, 0); vert(a1, 1); vert(a0, 0); vert(a1, 1); vert(a0, 1); }
    setCommon(pRing, VP, cam, hdr); gfx::blend(gfx::B_PREMUL); gfx::depthWrite(false);
    gfx::data(partBuf, rv.data(), rv.size() * 4, true); gfx::draw(partBuf, 0, (int)(rv.size() / 11)); gfx::depthWrite(true);
}

// ---- HUD ----
static bool project(V3 q, float& sx, float& sy, float& cw) {
    const float* m = lastVP.m; float cx = m[0] * q.x + m[4] * q.y + m[8] * q.z + m[12], cy = m[1] * q.x + m[5] * q.y + m[9] * q.z + m[13]; cw = m[3] * q.x + m[7] * q.y + m[11] * q.z + m[15];
    if (cw < 0.5f) return false; sx = (cx / cw * 0.5f + 0.5f) * ui.W; sy = (1 - (cy / cw * 0.5f + 0.5f)) * ui.H; return true;
}
static V3 hpCol(float hp) { return hp > 55 ? V3(0.3f, 1, 0.4f) : hp > 28 ? V3(1, 0.82f, 0.15f) : V3(1, 0.25f, 0.15f); }
namespace br { static void hud(float Hb); static void results(); }
static void drawFootHUD(float Hb) {
    if (br::on && br::driving(0) && state != RESULTS) { br::hud(Hb); return; }   // (Pub Dick's BG, driving: its map, count, fog clock and feed over the car's dials)
    if (!footView() || state == RESULTS) return;
    float Wd = ui.W, Hd = ui.H, sx, sy, cw; char b[96]; V3 white(1, 1, 1), yel(1, 0.82f, 0.15f), org(1, 0.5f, 0.1f), red(1, 0.25f, 0.15f), dim(0.5f, 0.52f, 0.58f);
    bool arena = showdownOn && shdCut;
    if (hurtFlash > 0) {   // hit: the edges of the screen redden, and an arc shows the side it came from
        float a = hurtFlash / 0.45f;
        for (int k = 0; k < 6; k++) {
            float w = 14, o = k * w, al = a * 0.30f * (1 - k / 6.0f);
            ui.rect(o, o, Wd - 2 * o, w, red, al);
            ui.rect(o, Hd - o - w, Wd - 2 * o, w, red, al);
            ui.rect(o, o + w, w, Hd - 2 * o - 2 * w, red, al);
            ui.rect(Wd - o - w, o + w, w, Hd - 2 * o - 2 * w, red, al);
        }
        for (int k = -3; k < 3; k++) { float a0 = hurtAng + k * 0.09f, a1 = a0 + 0.09f; ui.line(Wd / 2 - sinf(a0) * 170, Hd / 2 - cosf(a0) * 170, Wd / 2 - sinf(a1) * 170, Hd / 2 - cosf(a1) * 170, 7, red, a * 0.9f); }
    }
    // the others: a name and a health bar over each head; brackets round the one you are locked on to
    if (arena && shdPhase != SH_OVER && !br::on) for (int i = shdSpectate ? 0 : 1; i < NFIGHT; i++) {
        const Fighter& f = fighters[i]; if (!f.on || !f.alive || !project(f.pos + V3(0, 2.1f, 0), sx, sy, cw) || cw > 90) continue;
        float w = clampf(700 / cw, 34, 90), a = clampf(1.6f - cw / 60, 0.35f, 1); V3 c = PAINTS[f.paint] * 0.6f + V3(0.4f, 0.4f, 0.4f);
        ui.text(sx, sy - 22, 1.8f, c, f.name, 1, a); ui.rect(sx - w / 2 - 1, sy - 6, w + 2, 7, V3(0, 0, 0), 0.6f * a); ui.rect(sx - w / 2, sy - 5, w * clampf(f.hp / 100, 0, 1), 5, hpCol(f.hp), a);
        if (f.armour > 0) ui.rect(sx - w / 2, sy - 8, w * clampf(f.armour / 50, 0, 1), 2, V3(0.35f, 0.7f, 1), a);
    }
    if (me.alive && me.target >= 0 && tgtAlive(me.target) && project(tgtPos(me.target), sx, sy, cw)) {
        float r = clampf((me.target >= FT_AI && me.target < 100 ? 1100.0f : 560.0f) / cw, 14, 80) * (1 + 0.06f * sinf(T * 14)), t = 3, g = r * 0.45f; V3 lc = hitFlash > 0 ? white : red;
        for (int a = -1; a <= 1; a += 2) for (int b2 = -1; b2 <= 1; b2 += 2) { ui.rect(a < 0 ? sx - r : sx + r - g, b2 < 0 ? sy - r : sy + r - t, g, t, lc, 0.95f); ui.rect(a < 0 ? sx - r : sx + r - t, b2 < 0 ? sy - r : sy + r - g, t, g, lc, 0.95f); }
        if (hitFlash > 0) { float k = 7 + 30 * hitFlash; for (int a = -1; a <= 1; a += 2) for (int b2 = -1; b2 <= 1; b2 += 2) ui.line(sx + a * k * 0.4f, sy + b2 * k * 0.4f, sx + a * k, sy + b2 * k, 3, white, 0.95f); }   // hit marker
    }
    // 2.9.9.27 through the AK's scope: black all round a round view, a fine reticle across it, how far
    if (scopeK() > 0.01f) {
        float k = scopeK(), cx = Wd / 2, cy = Hd / 2, ks = clampf((k - 0.55f) / 0.45f, 0, 1), R = Hd * 0.46f * (2.6f - 1.6f * ks * ks * (3 - 2 * ks)); V3 blk(0, 0, 0), ret(0.02f, 0.02f, 0.02f);   // (R: the glass coming up to your eye, as the picture's last pass draws it)
        if (!scopeByPost) for (float y = 0; y < Hd; y += 3) { float dy = y + 1.5f - cy; if (fabsf(dy) >= R) { ui.rect(0, y, Wd, 3, blk, k); continue; } float hw = sqrtf(R * R - dy * dy); ui.rect(0, y, cx - hw, 3, blk, k); ui.rect(cx + hw, y, Wd - cx - hw, 3, blk, k); }
        if (!scopeByPost) for (int i = 0; i < 64; i++) { float a0 = i * 6.2832f / 64, a1 = (i + 1) * 6.2832f / 64; ui.line(cx + cosf(a0) * R, cy + sinf(a0) * R, cx + cosf(a1) * R, cy + sinf(a1) * R, 6, V3(0.05f, 0.05f, 0.05f), k); }   // (the tube's rim)
        if (k > 0.75f) { float ka = clampf((k - 0.75f) / 0.25f, 0, 1);
            ui.rect(cx - R, cy - 1, R - 14, 2, ret, 0.9f * ka); ui.rect(cx + 14, cy - 1, R - 14, 2, ret, 0.9f * ka); ui.rect(cx - 1, cy + 14, 2, R - 14, ret, 0.9f * ka); ui.rect(cx - 1, cy - R, 2, R - 14, ret, 0.9f * ka);   // (the crosshairs, open in the middle)
            ui.rect(cx - R, cy - 3, R * 0.45f, 6, ret, 0.95f * ka); ui.rect(cx + R * 0.55f, cy - 3, R * 0.45f, 6, ret, 0.95f * ka); ui.rect(cx - 3, cy + R * 0.55f, 6, R * 0.45f, ret, 0.95f * ka);   // (thick posts in from the edge)
            ui.disc(cx, cy, 2, footAimHot ? V3(1, 0.25f, 0.15f) : V3(0.9f, 0.15f, 0.1f), 0.95f * ka);   // (the dot: brighter on something it would hit)
            for (int m = 1; m <= 4; m++) for (int s = -1; s <= 1; s += 2) { ui.disc(cx + s * m * 22.0f, cy, 1.6f, ret, 0.9f * ka); ui.disc(cx, cy + m * 22.0f, 1.6f, ret, 0.9f * ka); }   // (the mil dots)
            snprintf(b, sizeof b, "%.0f M", len(footAimPt - me.pos)); ui.text(cx + R * 0.35f, cy + R * 0.35f, 1.6f, V3(0.75f, 0.9f, 0.75f), b, 0, ka);
        }
    }
    // down the sights: a crosshair in the middle (red over something it would hit), and how far
    kit::holoK = 0;   // (5.7.2 the holo's glass: set below while you look through it)
    if (footAdsK > 0.3f && me.alive && !shdSpectate && scopeK() < 0.4f && opticOn(me) && kit::takesOptic(gunInHand(me))) {   // 5.7.0 down an optic: a holographic sight's window, its red ring and dot; the IR scope's round view, a fine green cross
        float cx = Wd / 2, cy = Hd / 2, k = clampf((footAdsK - 0.3f) / 0.5f, 0, 1); if (project(footAimPt, sx, sy, cw)) { cx = sx; cy = sy; } const V3 rc = footAimHot ? V3(1, 0.85f, 0.2f) : V3(1, 0.18f, 0.12f);
        if (opticOn(me) == 1) {   // 5.7.2 the holo at your eye (foot.h drawHoloView): only its red dot here, in the middle of its window; FS_POST tints the glass
            kit::holoK = clampf((holoK() - 0.62f) / 0.25f, 0, 1); if (kit::holoK > 0) { ui.disc(Wd / 2, Hd / 2, Hd * 0.0075f, rc, kit::holoK); ui.disc(Wd / 2, Hd / 2, Hd * 0.015f, rc, 0.2f * kit::holoK); } }
        else { kit::heatU = cx / Wd; kit::heatV = 1 - cy / Hd;   // (5.7.2 the heat inside this ring only)
            for (int i = 0; i < 60; i++) { float a0 = 6.2832f * i / 60, a1 = 6.2832f * (i + 1) / 60; ui.line(cx + cosf(a0) * Hd * 0.34f, cy + sinf(a0) * Hd * 0.34f, cx + cosf(a1) * Hd * 0.34f, cy + sinf(a1) * Hd * 0.34f, 6, V3(0, 0, 0), 0.8f * k); }
            const V3 g(0.4f, 1.0f, 0.45f); ui.line(cx - 60, cy, cx - 8, cy, 1.5f, g, 0.9f * k); ui.line(cx + 8, cy, cx + 60, cy, 1.5f, g, 0.9f * k); ui.line(cx, cy + 8, cx, cy + 60, 1.5f, g, 0.9f * k); ui.disc(cx, cy, 1.6f, g, k);
            snprintf(b, sizeof b, "IR  %.0f M", len(footAimPt - me.pos)); ui.text(cx + 70, cy + 10, 1.6f, g, b, 0, k); }
    }
    else if (footAdsK > 0.3f && me.alive && !shdSpectate && scopeK() < 0.4f) {
        float cx = Wd / 2, cy = Hd / 2, k = footAdsK * (1 - scopeK() / 0.4f), gap = 7 + 5 * me.run / FOOT_RUN + 26 * me.bloom; V3 c = footAimHot ? V3(1, 0.3f, 0.2f) : white;   // (it opens with the bloom)
        if (project(footAimPt, sx, sy, cw)) { cx = sx; cy = sy; }
        for (int a = 0; a < 4; a++) { float dx = a == 0 ? 1 : a == 1 ? -1 : 0, dy = a == 2 ? 1 : a == 3 ? -1 : 0; ui.line(cx + dx * gap, cy + dy * gap, cx + dx * (gap + 11), cy + dy * (gap + 11), 2.5f, c, 0.9f * k); }
        ui.disc(cx, cy, 2.2f, c, k); if (hitFlash > 0) { float q = 6 + 22 * hitFlash; for (int a = -1; a <= 1; a += 2) for (int b2 = -1; b2 <= 1; b2 += 2) ui.line(cx + a * q * 0.4f, cy + b2 * q * 0.4f, cx + a * q, cy + b2 * q, 2.5f, white, 0.95f); }
        snprintf(b, sizeof b, "%.0f M", len(footAimPt - me.pos)); ui.text(cx + 22, cy + 14, 1.4f, dim, b, 0, k);
    }
    // 2.6 damage numbers rising off what you hit (white body, yellow head, blue armour), and the headshot / kill markers
    for (const DmgNum& d : dmgNums) { if (!project(d.p, sx, sy, cw)) continue; float a = clampf(1.3f - d.age * 1.4f, 0, 1), sc = (d.kind == 1 ? 3.4f : 2.6f) * (1 + 0.25f * clampf(1 - d.age * 6, 0, 1));
        V3 c = d.kind == 1 ? V3(1, 0.85f, 0.15f) : d.kind == 2 ? V3(0.45f, 0.75f, 1) : white; snprintf(b, sizeof b, "%d", (int)lroundf(d.v)); ui.text(sx + (d.who % 3 - 1) * 10, sy, sc, c, b, 1, a, 0.12f); }
    if ((headFlash > 0 || killFlash > 0) && me.alive && !shdSpectate) {
        float cx = Wd / 2, cy = Hd / 2; if (footAdsK > 0.3f && project(footAimPt, sx, sy, cw)) { cx = sx; cy = sy; } else if (me.target >= 0 && tgtAlive(me.target) && project(tgtPos(me.target), sx, sy, cw)) { cx = sx; cy = sy; }
        V3 c = killFlash > 0 ? V3(1, 0.25f, 0.15f) : V3(1, 0.85f, 0.15f); float q = killFlash > 0 ? 14 + 40 * killFlash : 8 + 30 * headFlash;
        for (int a = -1; a <= 1; a += 2) for (int b2 = -1; b2 <= 1; b2 += 2) ui.line(cx + a * q * 0.35f, cy + b2 * q * 0.35f, cx + a * q, cy + b2 * q, killFlash > 0 ? 4 : 3, c, 0.95f);
    }
    // weapon and ammunition
    if (shdSpectate) { snprintf(b, sizeof b, touchOn ? "WATCHING %s" : "WATCHING %s   -   %s: NEXT FIGHTER", fighters[shdWatch].name, keyName(binds[B_CAM][0])); ui.text(Wd / 2, Hb - 60, 2.6f, white, b, 1); }
    // 2.7 the gun: its name in its rarity's colour, the magazine (big) over what is left to load (small), a ring that fills
    // as a reload goes in, and the five slots with the keys that pick them
    if (me.alive && !shdSpectate && !br::air(0) && (!jet::isRiding() || jet::gunOut())) { float x = Wd - 300, y = Hb - 118;   // (3.6.10.25 not on the jetski: no gun in hand)
    panel(x, y, 280, 98, 0.55f); int gn = me.gun; const GunSpec& g = GUNS[gn]; const GunMag& mg = MAG[gn];
      V3 rc = RAR[me.rar[gn]].col; if (me.rar[gn]) ui.text(x + 14, y + 6, 1.2f, rc, RAR[me.rar[gn]].name); ui.text(x + 14, y + 18, 3.2f, gn == G_FISTS ? yel : rc, g.name);
      bool rel = me.reloadT > 0 && me.reloadLen > 0; float prog = rel ? clampf(1 - me.reloadT / me.reloadLen, 0, 1) : 0;
      if (mg.size) {
          int left = me.mag[gn], res = reserveOf(me, gn); bool low = left <= std::max(1, mg.size / 4); V3 mc = magFlash > 0 ? V3(0.6f, 1, 0.7f) : left == 0 ? red : low ? org : white;
          snprintf(b, sizeof b, "%d", left); ui.text(x + 222, y + 10, 5, mc, b, 2, 1, 0.12f);
          if (g.clip) snprintf(b, sizeof b, "/%d", res); else snprintf(b, sizeof b, "/--"); ui.text(x + 268, y + 28, 2.0f, res == 0 && g.clip ? red : dim, b, 2);
          for (int k = 0; k < std::min(mg.size, 30); k++) { float bx = x + 268 - (std::min(mg.size, 30) - k) * (mg.size > 12 ? 4.0f : 8.0f); ui.rect(bx, y + 46, mg.size > 12 ? 3.0f : 6.0f, 6, k < left ? (low ? org : white) : dim, k < left ? 0.9f : 0.3f); }
          if (rel) { float cx = x + 250, cy = y - 22, R = 14; for (int i = 0; i < 24; i++) { float a0 = 2 * (float)M_PI * i / 24, a1 = a0 + 2 * (float)M_PI / 24; bool on = i < prog * 24;
                  ui.line(cx + sinf(a0) * R, cy - cosf(a0) * R, cx + sinf(a1) * R, cy - cosf(a1) * R, 3, on ? white : dim, on ? 0.95f : 0.4f); }
              ui.text(cx - 22, cy - 6, 2.0f, white, "RELOADING", 2); }
          else if (left == 0 && res == 0 && g.clip) ui.text(x + 268, y - 18, 2.0f, red, "EMPTY", 2);
          else if (low && fmodf(T, 0.8f) < 0.55f && !touchOn) { snprintf(b, sizeof b, "%s: RELOAD", padUI ? "{X}" : keyName(binds[B_RELOAD][0] ? binds[B_RELOAD][0] : binds[B_RELOAD][1])); ui.text(x + 268, y - 18, 2.0f, org, b, 2); }
      } else ui.text(x + 266, y + 12, 5, white, "-", 2, 1, 0.12f);
      float gx = x + 12;
      for (int s2 = 1; s2 <= NGSLOT; s2++) {
          int k = s2 == 1 ? baseGun() : s2; bool have = haveGun(me, k), locked = k != G_FISTS && !gunUnlocked(k), cur = k == me.gun; V3 kc = have && me.rar[k] ? RAR[me.rar[k]].col : white;
          ui.rect(gx, y + 60, 42, 6, cur ? yel : locked ? red : have ? kc : dim, have ? 0.9f : 0.35f);   // (2.9.9.29 six slots now: a little narrower)
          snprintf(b, sizeof b, "%d %s", s2, GUNS[k].name); ui.text(gx + 21, y + 72, 0.85f, cur ? yel : have ? kc : dim, b, 1, have ? 0.9f : 0.4f);
          gx += 44;
      }
      { const bool h = me.meds > 0, want = h && me.hp <= 50; const V3 mc = want && fmodf(T, 0.8f) < 0.45f ? white : V3(0.3f, 1, 0.45f); snprintf(b, sizeof b, "%s MEDKITS %d", touchOn ? "" : padUI ? "{DPAD} DOWN:" : "7:", me.meds); ui.text(x + 268, y - 36, 1.6f, h ? mc : dim, b, 2, h ? 0.95f : 0.5f); }   // (6.2.2)
      { snprintf(b, sizeof b, "%s GRENADES %d", touchOn ? "" : padUI ? "{DPAD}" : "G:", me.nades); ui.text(x + 12, y - 18, 1.6f, me.nades ? white : dim, b, 0, me.nades ? 0.9f : 0.5f); }   // (2.9.9.29)
      { char k2[128] = ""; if (gunIR(me)) { snprintf(k2, sizeof k2, "SCOPE IR %s [%d]  ", opticOn(me) == 2 ? "ON" : "OFF", me.gun == baseGun() ? 1 : me.gun); } if (gunSupp(me)) strcat(k2, "SUPPRESSED  "); if (me.bag & 8) strcat(k2, me.goggles ? "GOGGLES ON [H]" : "GOGGLES [H]"); if (k2[0]) ui.text(x + 12, y - 36, 1.5f, V3(0.95f, 0.6f, 1.0f), k2, 0, 0.9f); }   // (5.7.0 your attachments)
      if (me.strikes > 0) { snprintf(b, sizeof b, "AIRSTRIKE READY  [B]%s", me.strikes > 1 ? "  x2" : ""); ui.text(x + 12, y - 56, 2.0f, fmodf(T, 0.8f) < 0.5f ? V3(1, 0.4f, 0.2f) : white, b, 0, 0.95f); }   // (5.7.0)
      else if (me.alive) { snprintf(b, sizeof b, "AIRSTRIKE  %d / 5 KILLS", me.streak % 5); ui.text(x + 12, y - 56, 1.4f, dim, b, 0, 0.6f); }
      // the same ring round the crosshair (or the target), where your eyes are
      if (rel) { float cx = Wd / 2, cy = Hd / 2; if (footAdsK > 0.3f && project(footAimPt, sx, sy, cw)) { cx = sx; cy = sy; } else if (me.target >= 0 && tgtAlive(me.target) && project(tgtPos(me.target), sx, sy, cw)) { cx = sx; cy = sy; }
          float R = 26; for (int i = 0; i < 32; i++) { float a0 = 2 * (float)M_PI * i / 32, a1 = a0 + 2 * (float)M_PI / 32; if (i >= prog * 32) break; ui.line(cx + sinf(a0) * R, cy - cosf(a0) * R, cx + sinf(a1) * R, cy - cosf(a1) * R, 3, white, 0.8f); } }
    }
    // health, armour, stamina
    if (me.alive && !shdSpectate) { float w = 380, x = Wd / 2 - w / 2, y = Hb - 52; ui.rect(x - 3, y - 3, w + 6, 30, V3(0.02f, 0.03f, 0.06f), 0.6f);
      ui.rect(x, y, w * clampf(me.hp / 100, 0, 1), 16, hpCol(me.hp), 0.95f); if (me.armour > 0) ui.rect(x, y - 7, w * clampf(me.armour / 50, 0, 1) * 0.5f, 5, V3(0.35f, 0.7f, 1), 0.95f);
      ui.rect(x, y + 19, w * me.stamina, 4, V3(0.4f, 0.9f, 1), me.stamina < 0.25f ? 0.5f + 0.5f * sinf(T * 16) : 0.8f);
      {   // 5.6.1 the armour you wear: each piece's name, lit while you have it, and how much of it is left
          static const char* GN[4] = { "HELMET", "FLAK", "PANTS", "BOOTS" }; const float left[4] = { me.helmet / 100, me.armour / 50, me.pants / 100, me.boots ? 1.0f : 0.0f };
          for (int i = 0; i < 4; i++) { const float gx = x + w + 12, gy = y - 8 + i * 9; const bool on = left[i] > 0.001f;
              ui.rect(gx, gy + 6, 44, 2, V3(0.1f, 0.12f, 0.14f), 0.8f); if (on) ui.rect(gx, gy + 6, 44 * clampf(left[i], 0, 1), 2, gearCol(i == 0 ? D_HELMET : i == 1 ? D_ARMOUR : i == 2 ? D_PANTS : D_BOOTS) * 0.45f, 0.95f);
              ui.text(gx + 48, gy, 0.42f, on ? white : V3(0.4f, 0.42f, 0.45f), GN[i], 0, on ? 0.95f : 0.6f); } }
      if (me.swim && (me.under || me.breath < 0.999f)) { const float bw = w * 0.5f, by = y + 29; ui.rect(x - 3, by - 3, bw + 6, 11, V3(0.02f, 0.03f, 0.06f), 0.6f);   // 5.4.0 breath, under water: a bubble a tenth
          for (int i = 0; i < 10; i++) { const float u = clampf(me.breath * 10 - i, 0, 1); ui.rect(x + i * bw / 10 + 1, by, (bw / 10 - 2) * u, 5, V3(0.55f, 0.85f, 1), me.breath < 0.25f ? 0.55f + 0.45f * sinf(T * 14) : 0.9f); }
          ui.text(x + bw + 10, by - 3, 1.4f, V3(0.55f, 0.85f, 1), "AIR", 0, 0.8f); }
      snprintf(b, sizeof b, "%d", (int)ceilf(me.hp)); ui.text(x - 12, y - 2, 3, white, b, 2); }
    if (!arena) { if (me.alive && !touchOn && !jet::isRiding()) { snprintf(b, sizeof b, pad ? "%s: BACK IN THE CAR    %s: FIRE    LT / {LB}: AIM    {X}: RELOAD    {RB}: NEXT GUN    {Y}: LAST%s%s" : "%s: BACK IN THE CAR    %s: FIRE    RIGHT MOUSE: AIM    %s: RELOAD    1-6, WHEEL: GUNS    %s: LAST", keyName(binds[B_EXIT][0]), keyName(binds[B_FIRE][0]), pad ? "" : keyName(binds[B_RELOAD][0]), pad ? "" : keyName(binds[B_WEAPON][0])); ui.text(Wd / 2, Hb - 84, 1.8f, dim, b, 1);
        snprintf(b, sizeof b, pad ? "{A}: JUMP    {B}: CROUCH (SLIDE WHEN SPRINTING)    RIGHT STICK: ROLL" : "%s: JUMP    %s: CROUCH (SLIDE WHEN SPRINTING)    V: ROLL", keyName(binds[B_HB][0]), keyName(binds[B_CAM][0])); ui.text(Wd / 2, Hb - 60, 1.8f, dim, b, 1); } return; }
    if (br::on) { br::hud(Hb); return; }   // (Pub Dick's BG: its own map, count, fog clock and feed)
    // radar: the ring, the fighters and the pick-ups, turned so that up is the way the camera looks
    { float cx = 125, cy = Hb - 125, sc = 92.0f / SH_RING0; V3 F = yawDir(footYaw), R = yawRight(footYaw); panel(20, Hb - 230, 210, 210, 0.45f);
      auto at = [&](V3 q, float& x, float& y) { V3 d = q - shdSite; float u = dot(d, R) * sc, v = -dot(d, F) * sc, L = sqrtf(u * u + v * v); if (L > 98) { u *= 98 / L; v *= 98 / L; } x = cx + u; y = cy + v; };
      float px = 0, py = 0, qx, qy; for (int i = 0; i <= 48; i++) { float a = 2 * (float)M_PI * i / 48; at(shdSite + V3(cosf(a), 0, sinf(a)) * shdRing, qx, qy); if (i) ui.line(px, py, qx, qy, 2.5f, shdRingTgt < shdRing - 0.4f ? red : org, 0.95f); px = qx; py = qy; }
      for (auto& d : drops) { if (d.back > 0) continue; at(d.p, qx, qy); ui.rect(qx - 2.5f, qy - 2.5f, 5, 5, d.kind == D_MED ? V3(0.3f, 1, 0.45f) : isGear(d.kind) || isKit(d.kind) ? gearCol(d.kind) * 0.4f : white, 0.9f); }
      for (int i = NFIGHT - 1; i >= 0; i--) {
          const Fighter& f = fighters[i];
          if (!f.on || !f.alive) continue;
          at(f.pos, qx, qy);
          float r = i ? 4.0f : 5.0f;
          ui.rect(qx - r - 1.5f, qy - r - 1.5f, 2 * r + 3, 2 * r + 3, V3(0, 0, 0), 0.9f);
          ui.rect(qx - r, qy - r, 2 * r, 2 * r, i ? PAINTS[f.paint] * 0.8f + V3(0.2f, 0.2f, 0.2f) : V3(1, 0.9f, 0.1f));
      }
    }
    // the three contenders
    for (int i = 0; i < NFIGHT; i++) { const Fighter& f = fighters[i]; float y = 20 + i * 42.0f; panel(20, y, 260, 36, f.alive ? 0.55f : 0.3f);
        ui.rect(28, y + 9, 10, 20, PAINTS[f.paint] * 0.8f + V3(0.2f, 0.2f, 0.2f), f.alive ? 1.0f : 0.4f); ui.text(46, y + 12, 2.2f, !f.alive ? dim : i ? white : yel, f.name);
        if (!f.alive) ui.text(266, y + 12, 2.2f, dim, "OUT", 2);
        else if (!f.on) ui.text(266, y + 12, 2.0f, f.arrived ? white : dim, f.arrived ? "IN THE RING" : "DRIVING", 2);
        else { ui.rect(140, y + 13, 126, 10, V3(0.1f, 0.12f, 0.14f), 0.9f); ui.rect(140, y + 13, 126 * clampf(f.hp / 100, 0, 1), 10, hpCol(f.hp), 0.95f); if (f.armour > 0) ui.rect(140, y + 26, 126 * clampf(f.armour / 50, 0, 1), 3, V3(0.35f, 0.7f, 1), 0.95f); } }
    // where the match stands
    if (shdPhase == SH_DRIVE) {
        int in = 0;
        for (int i = 0; i < NFIGHT; i++)
            if (fighters[i].arrived) in++;
        snprintf(b, sizeof b, "%d OF %d IN THE RING", in, NFIGHT);
        ui.text(Wd / 2, 26, 4, yel, b, 1, 1, 0.12f);
        ui.text(Wd / 2, 74, 2.2f, white, "COLLECT WHAT YOU CAN  -  THE COUNTDOWN STARTS WHEN ALL ARE IN", 1);
    } else if (shdPhase == SH_PREP) {
        float left = SH_PREP_LEN - shdT;
        if (left > 3.4f) { snprintf(b, sizeof b, "%d", (int)ceilf(left)); ui.text(Wd / 2, 22, 8, yel, b, 1, 1, 0.12f); ui.text(Wd / 2, 86, 2.2f, white, "GUNS LIVE IN", 1); }
        else if (left > 0.3f) { snprintf(b, sizeof b, "%d", (int)ceilf(left - 0.4f)); ui.text(Wd / 2, 180, 26, yel, b, 1, 1, 0.12f); }
    } else if (shdPhase == SH_FIGHT) {
        snprintf(b, sizeof b, "%d LEFT", shdAlive()); ui.text(Wd / 2, 26, 4.5f, white, b, 1, 1, 0.12f);
        bool out = me.alive && !shdSpectate && flatDist(me.pos, shdSite) > shdRing;
        if (out && fmodf(T, 0.5f) < 0.33f) ui.text(Wd / 2, 300, 5, red, "GET BACK INSIDE THE RING", 1, 1, 0.12f);
        else if (shdRingTgt < shdRing - 0.4f) ui.text(Wd / 2, 74, 2.4f, fmodf(T, 0.8f) < 0.5f ? red : org, "THE RING IS CLOSING", 1);
        if (!me.alive && me.deadT > 1.5f && !shdSpectate) { snprintf(b, sizeof b, "YOU FINISH %s", ORD[(int)clampf((float)me.place, 1, NFIGHT)]); ui.text(Wd / 2, 300, 6, red, b, 1, 1, 0.12f); if (!touchOn && !netShd && fmodf(T, 1.0f) < 0.65f) ui.text(Wd / 2, 380, 3, white, "ENTER: RESULTS", 1); }
    }
}
// driving to the ring: a marker over it, how far it is, and which way to turn if it is not in view
static void drawShdDriveHUD() {
    if (!showdownOn || shdPhase != SH_DRIVE || state != RACE || footView() || (me.on && !shdSpectate)) return;
    float Wd = ui.W, Hd = ui.H, sx, sy, cw; char b[96]; V3 white(1, 1, 1), yel(1, 0.82f, 0.15f), org(1, 0.5f, 0.1f);
    if (shdSpectate) {   // watching somebody else drive there
        float a0 = clampf(shdT * 2, 0, 1) * clampf((3.5f - shdT) * 2, 0, 1); if (a0 > 0) { ui.text(Wd / 2, 150, 9, yel, "SHOWDOWN", 1, a0, 0.12f); ui.text(Wd / 2, 236, 3, white, "THE TOP FIVE SETTLE IT ON FOOT", 1, a0); }
        int in = 0; for (int i = 0; i < NFIGHT; i++) if (fighters[i].arrived) in++; snprintf(b, sizeof b, "%d OF %d IN THE RING", in, NFIGHT); ui.text(Wd / 2, 26, 4, yel, b, 1, 1, 0.12f);
        snprintf(b, sizeof b, touchOn ? "RIDING WITH %s" : "RIDING WITH %s   -   %s: NEXT FIGHTER", fighters[shdWatch].name, keyName(binds[B_CAM][0])); ui.text(Wd / 2, Hd - 60, 2.6f, white, b, 1); return;
    }
    float dist = flatDist(player.pos, shdSite), a = clampf(shdT * 2, 0, 1) * clampf((3.5f - shdT) * 2, 0, 1);
    if (a > 0) { ui.text(Wd / 2, 150, 9, yel, "SHOWDOWN", 1, a, 0.12f); ui.text(Wd / 2, 236, 3, white, "LAST ONE STANDING TAKES THE RACE", 1, a); }
    bool inside = dist < shdRing - 2;
    if (inside) { if (!touchOn) snprintf(b, sizeof b, "IN THE RING  -  %s: GET OUT", keyName(binds[B_EXIT][0] ? binds[B_EXIT][0] : binds[B_EXIT][1])); else snprintf(b, sizeof b, "IN THE RING  -  STOP TO GET OUT"); ui.text(Wd / 2, Hd - 150, 3.2f, yel, b, 1); return; }
    snprintf(b, sizeof b, "%d M", (int)std::max(0.0f, dist - shdRing));
    bool vis = project(shdSite + V3(0, 9, 0), sx, sy, cw) && sx > 60 && sx < Wd - 60 && sy > 110 && sy < Hd - 200;
    if (vis) {   // a diamond over the ring
        float r = 13 + 3 * sinf(T * 6); ui.line(sx, sy - r, sx + r, sy, 4, org, 0.95f); ui.line(sx + r, sy, sx, sy + r, 4, org, 0.95f); ui.line(sx, sy + r, sx - r, sy, 4, org, 0.95f); ui.line(sx - r, sy, sx, sy - r, 4, org, 0.95f);
        ui.text(sx, sy + r + 8, 2.6f, white, b, 1, 1, 0.12f);
    } else {     // not in view: an arrow at the edge of the screen on the side to turn to
        V3 d = shdSite - player.pos; float ang = wrapPi(atan2f(d.x, d.z) - player.yaw); bool right = ang < 0, behind = fabsf(ang) > 2.2f;   // (yaw grows to the left)
        float x = behind ? Wd / 2 : right ? Wd - 120 : 120, y = behind ? Hd - 210 : Hd * 0.42f, k = (right ? 1.0f : -1.0f) * (22 + 5 * sinf(T * 8));
        if (behind) { ui.line(x - 22, y - 12, x, y + 12, 6, org, 0.95f); ui.line(x + 22, y - 12, x, y + 12, 6, org, 0.95f); ui.text(x, y + 22, 2.6f, white, "RING BEHIND YOU", 1, 1, 0.12f); }
        else { ui.line(x, y - 24, x + k, y, 6, org, 0.95f); ui.line(x, y + 24, x + k, y, 6, org, 0.95f); ui.text(x, y + 34, 2.6f, white, b, 1, 1, 0.12f); }
    }
    ui.text(Wd / 2, 128, 2.6f, yel, "DRIVE TO THE RING", 1, 0.9f);
}
static const char* resultsPrompt();
static void drawShowdownResults() {
    if (br::on) { br::results(); return; }
    float Wd = ui.W, Hd = ui.H; char b[96], t[32]; V3 white(1, 1, 1), yel(1, 0.82f, 0.15f), dim(0.6f, 0.62f, 0.68f);
    ui.rect(0, 0, Wd, Hd, V3(0, 0, 0), 0.45f); panel(Wd / 2 - 360, 96, 720, 530, 0.78f); int pl = (int)clampf((float)me.place, 1, NFIGHT);
    if (shdSpectate) { const char* w = "NOBODY"; for (auto& f : fighters) if (f.place == 1) w = f.name; snprintf(b, sizeof b, "%s WINS", w); ui.text(Wd / 2, 118, 8, white, b, 1, 1, 0.12f); }
    else ui.text(Wd / 2, 118, 8, pl == 1 ? yel : white, pl == 1 ? "CHAMPION" : pl == 2 ? "RUNNER-UP" : ORD[pl], 1, 1, 0.12f);
    ui.text(Wd / 2, 194, 2.6f, dim, "THE SHOWDOWN", 1);
    for (int p = 1, row = 0; p <= NFIGHT; p++) for (int i = 0; i < NFIGHT; i++) {
        const Fighter& f = fighters[i]; if (f.place != p) continue; float y = 232 + row * 40.0f; row++;
        ui.rect(Wd / 2 - 300, y + 2, 12, 24, PAINTS[f.paint] * 0.8f + V3(0.2f, 0.2f, 0.2f)); snprintf(b, sizeof b, "%s  %-8s", ORD[p], f.name); ui.text(Wd / 2 - 276, y + 4, 3.4f, mine(f) ? yel : white, b);
        snprintf(b, sizeof b, "%d DOWN", f.kills); ui.text(Wd / 2 + 300, y + 4, 3.4f, mine(f) ? yel : white, b, 2);
    }
    fmtTime(t, raceT); if (shdSpectate) snprintf(b, sizeof b, "YOUR RACE  %dTH  %s", shdRacePlace, t); else snprintf(b, sizeof b, "RACE  %s  %s", ORD[(int)clampf((float)shdRacePlace, 1, NFIGHT)], t); ui.text(Wd / 2, 448, 3.2f, white, b, 1);
    if (shdSpectate) ui.text(Wd / 2, 486, 2.6f, dim, "FINISH IN THE TOP FIVE TO FIGHT", 1);
    else { snprintf(b, sizeof b, "SHOTS %d   HITS %d   ACCURACY %d%%", me.shots, me.hits, me.shots ? std::min(100, me.hits * 100 / me.shots) : 0); ui.text(Wd / 2, 486, 2.6f, dim, b, 1); }
    snprintf(b, sizeof b, "KEYS FOUND  %d/%d", totalKeys(), NKEYS * NTRACKS_KEYS); ui.text(Wd / 2, 516, 2.6f, yel, b, 1);
    for (int g = G_PISTOL; g < NGUNS; g++) if (!gunUnlocked(g)) { int need = GUNS[g].keys - totalKeys(); snprintf(b, sizeof b, "%d MORE KEY%s AND THE %s IS YOURS TO USE", need, need == 1 ? "" : "S", GUNS[g].name); ui.text(Wd / 2, 544, 2.2f, dim, b, 1); break; }
    if (!touchOn && fmodf(T, 1.0f) < 0.65f) ui.text(Wd / 2, 584, 3.2f, white, resultsPrompt(), 1);
}
