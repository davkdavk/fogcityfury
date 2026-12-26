// nav.h: the way round things on foot, by Recast & Detour (third_party/recastnavigation, zlib; see nav_lib.h).
// One navigation mesh round the showdown's ring, built when the ring is chosen from the same test the old walking map
// used (dry-ish ground, nothing solid at knee or chest height, steps up to 0.8 m). Anyone on foot can then ask for the
// way from where they are to any spot: the next corner to make for, round buildings, walls, parked cars' lots and
// water. Paths are kept per walker and looked up again a few times a second.
#pragma once
namespace q2 { static bool ladderBox(int i, V3* lo, V3* hi); static bool liftBox(int i, V3* lo, V3* hi, V3* move); static bool badFloor(V3 fl); static float atY(); }   // (5.0.5 q2level.h; 6.2 q2pool.h: a floor under deep water, slime or lava)
namespace nav {
static const float CS = 0.6f, CH = 0.2f, HALF_SIZE = 132.0f, AGENT_R = 0.45f, AGENT_H = 1.9f, CLIMB = 0.8f;
static dtNavMesh* mesh = nullptr; static dtNavMeshQuery* query = nullptr; static V3 site(1e9f, 0, 1e9f); static bool ok = false;
static int builds = 0, polys = 0, queries = 0, fails = 0; static float buildMs = 0;   // test metrics
struct Walk { V3 goal; float t = -99; int n = 0, at = 0; float c[16 * 3]; int lad[16]; bool good = false; };   // (3.9.15 lad: the ladder a corner starts up or down, -1 none)
static const int NWALK = 64; static Walk walks[NWALK];   /* (5.4.2 64: fifty bots; 32 left bots 32-50 walking straight at things) */   // (3.9.15 navWantLad, foot.h: the ladder a walker's way goes up (+(i+1)) or down (-(i+1)), 0 none)

static void clear() { if (query) dtFreeNavMeshQuery(query); if (mesh) dtFreeNavMesh(mesh); query = nullptr; mesh = nullptr; ok = false; site = V3(1e9f, 0, 1e9f); for (auto& w : walks) w = Walk(); }
// 3.9.15 (the user: "AI navigation ... path around buildings and climb like you do") the mesh is rasterized by Recast
// from the world's own shapes, as Recast is meant to be used: the ground (and the roads and bridges on it), every
// building's box (its roof a floor, its sides walls), the triangle collider (rocks, trunks, the houses' pitched roofs,
// steps, bays, lamp posts, sea walls, wreckage), the ramps, round solids and, once parked, the cars. So roofs are floors
// at their own height, and each ladder is a link (Detour's off-mesh connection) from its foot to the roof it reaches,
// walked both ways. Deep water is left out. Built in 4 x 4 tiles on the workers, as before.
struct Geo { std::vector<float> v; std::vector<int> t; void tri(V3 a, V3 b, V3 c) { int n = (int)v.size() / 3; for (V3 p : { a, b, c }) { v.push_back(p.x); v.push_back(p.y); v.push_back(p.z); } t.push_back(n); t.push_back(n + 1); t.push_back(n + 2); }
    void quad(V3 a, V3 b, V3 c, V3 d) { tri(a, b, c); tri(a, c, d); }
    void box(V3 c0, V3 ax, V3 az, float hx, float hz, float y0, float y1) { V3 p[4] = { c0 + ax * -hx + az * -hz, c0 + ax * hx + az * -hz, c0 + ax * hx + az * hz, c0 + ax * -hx + az * hz };
        for (int k = 0; k < 4; k++) { V3 a = p[k], b = p[(k + 1) & 3]; quad(V3(a.x, y0, a.z), V3(b.x, y0, b.z), V3(b.x, y1, b.z), V3(a.x, y1, a.z)); }
        quad(V3(p[0].x, y1, p[0].z), V3(p[3].x, y1, p[3].z), V3(p[2].x, y1, p[2].z), V3(p[1].x, y1, p[1].z)); } };
static int ladderLinks = 0, dropLinks = 0;   // (tests) ladders made links in the last build; 5.8.3 ways down off ledges
static const float Q2_UNDER = -1500;   // (5.0.1 a Quake 2 level lies under this: q2level.h puts it 2 km down)
static bool build(V3 c, bool cars = false, bool q2 = false) {   // cars: parked cars are in the way too (once everyone has parked). q2: the Quake 2 level's own mesh (buildQ2)
    float HS = HALF_SIZE;
    if (q2) {   // 5.0.1 the level's solid faces only, the mesh as big as the level. (Its faces are wound the other way round from Recast's: a floor's
        // normal, as cross(b - a, c - a) makes it, points down once Quake's axes are ours. So each goes in as a, c, b: floors up, ceilings down)
        float a0 = 1e9f, a1 = -1e9f, b0 = 1e9f, b1 = -1e9f; const float mid = q2::atY(); for (const World::CTri& q : W.ctris) if (q.y1 < Q2_UNDER && fabsf(q.y1 - mid) < 300) { a0 = std::min({ a0, q.a.x, q.b.x, q.c.x }); a1 = std::max({ a1, q.a.x, q.b.x, q.c.x }); b0 = std::min({ b0, q.a.z, q.b.z, q.c.z }); b1 = std::max({ b1, q.a.z, q.b.z, q.c.z }); }
        if (a0 > a1) { clear(); return false; } c = V3((a0 + a1) / 2, Q2_UNDER, (b0 + b1) / 2); HS = std::max(a1 - a0, b1 - b0) / 2 + 3; }
    clear(); site = c; builds++; double t0 = plat::nowSec(); ladderLinks = 0;
    const float cS = q2 ? 0.25f : CS, cH = q2 ? 0.1f : CH;   // (5.0.1 the level's finer: its doorways and corridors are two metres wide)
    const float R = HS + 4, x0 = c.x - R, x1 = c.x + R, z0 = c.z - R, z1 = c.z + R;
    Geo g; float lo = 1e9f, hi = -1e9f; std::vector<float> lv; std::vector<int> lid;
    if (q2) W.ctNear(x0, z0, x1, z1, [&](const World::CTri& q) { if (q.y1 >= Q2_UNDER || fabsf(q.y1 - q2::atY()) >= 300) return; g.tri(q.a, q.c, q.b); lo = std::min(lo, q.y0); hi = std::max(hi, q.y1); });
    else {
    // the ground, every 1.2 m: as it is walked on (roads, kerbs, bridges), none where the water is deep
    { const float GS = 1.2f; const int GN2 = (int)((x1 - x0) / GS) + 1; std::vector<float> gy((size_t)GN2 * GN2); std::vector<uint8_t> dry((size_t)GN2 * GN2);
      jobs::parallelFor(GN2, 8, [&](int ja, int jb) { for (int j = ja; j < jb; j++) for (int i = 0; i < GN2; i++) { float x = x0 + i * GS, z = z0 + j * GS, h = W.H(x, z);
          size_t k = (size_t)j * GN2 + i; gy[k] = W.ground(x, z, std::max(h, 0.0f) + 0.6f); dry[k] = h >= -1.0f && fabsf(x) < HALF - 8 && fabsf(z) < HALF - 8; } });
      for (int j = 0; j + 1 < GN2; j++) for (int i = 0; i + 1 < GN2; i++) { size_t a = (size_t)j * GN2 + i, b = a + 1, d = a + GN2, e = d + 1; if (!dry[a] || !dry[b] || !dry[d] || !dry[e]) continue;
          float x = x0 + i * GS, z = z0 + j * GS; g.quad(V3(x, gy[a], z), V3(x, gy[d], z + GS), V3(x + GS, gy[e], z + GS), V3(x + GS, gy[b], z));
          lo = std::min(lo, gy[a]); hi = std::max(hi, gy[a]); } }
    // buildings: their boxes (a roof is a floor; the sides are walls)
    for (size_t t = 0; t < W.hulls.size(); t++) { const World::Hull& h = W.hulls[t]; if (h.box < 0) continue; const Box& B = W.boxes[h.box]; const float R = std::max(B.hx, B.hz) * 1.5f; if (B.cx + R < x0 || B.cx - R > x1 || B.cz + R < z0 || B.cz - R > z1) continue;   // (6.1 a tower: its floors, walls and furniture, so its stairs are a way up)
        for (int i = h.first; i < h.first + h.count; i++) { const Box& b = W.tboxes[i]; g.box(V3(b.cx, 0, b.cz), V3(b.ca, 0, -b.sa), V3(b.sa, 0, b.ca), b.hx, b.hz, b.y0, b.top); hi = std::max(hi, b.top); } }
    for (size_t bi = 0; bi < W.boxes.size(); bi++) { const Box& b = W.boxes[bi]; if (W.hullOf((int)bi) >= 0) continue; float r = std::max(b.hx, b.hz) * 1.5f; if (b.cx + r < x0 || b.cx - r > x1 || b.cz + r < z0 || b.cz - r > z1) continue;
        g.box(V3(b.cx, 0, b.cz), V3(b.ca, 0, -b.sa), V3(b.sa, 0, b.ca), b.hx, b.hz, b.y0, b.top); hi = std::max(hi, b.top); }
    // the triangle collider: rocks, trunks, roofs, steps and the rest
    W.ctNear(x0, z0, x1, z1, [&](const World::CTri& q) { g.tri(q.a, q.b, q.c); hi = std::max(hi, q.y1); });
    for (const Ramp& r : W.ramps) { if (r.sea || r.x < x0 - 30 || r.x > x1 + 30 || r.z < z0 - 30 || r.z > z1 + 30) continue;
        auto P = [&](float u, float v, float y) { return V3(r.x + r.sa * u + r.ca * v, y, r.z + r.ca * u - r.sa * v); }; float b0 = r.base, b1 = r.base + r.rise, bl = r.base - 2;
        g.quad(P(0, -r.hw, b0), P(0, r.hw, b0), P(r.len, r.hw, b1), P(r.len, -r.hw, b1)); g.quad(P(r.len, -r.hw, b1), P(r.len, r.hw, b1), P(r.len, r.hw, bl), P(r.len, -r.hw, bl));
        g.quad(P(0, -r.hw, b0), P(r.len, -r.hw, b1), P(r.len, -r.hw, bl), P(0, -r.hw, bl)); g.quad(P(0, r.hw, b0), P(r.len, r.hw, b1), P(r.len, r.hw, bl), P(0, r.hw, bl)); }
    for (const World::Disc& d : W.discs) g.box(V3(d.x, 0, d.z), V3(1, 0, 0), V3(0, 0, 1), d.r * 0.85f, d.r * 0.85f, d.y0, d.top);
    if (cars) eachCar([&](const Car& k) { float cy = cosf(k.yaw), sy = sinf(k.yaw); g.box(k.pos, V3(cy, 0, -sy), V3(sy, 0, cy), 1.0f, 2.4f, k.pos.y - 0.3f, k.pos.y + 1.4f); });
    // the ladders: links from the foot to the roof, both ways
    for (int li = 0; li < (int)W.ladders.size(); li++) { const Ladder& L = W.ladders[li]; if (L.y0 < -0.5f) continue; if (L.x < x0 + 2 || L.x > x1 - 2 || L.z < z0 + 2 || L.z > z1 - 2) continue;
        float a[6] = { L.x + L.nx * 0.5f, L.y0, L.z + L.nz * 0.5f, L.x - L.nx * 1.4f, L.y1, L.z - L.nz * 1.4f }; for (float f : a) lv.push_back(f); lid.push_back(li); }
    }   // (the island's)
    if (q2) { int nb = 0; V3 lo2, hi2; std::vector<V3> done;   // 5.0.5 the level's ladders: a way up each, from the floor at its open side to the ledge at its top (both ways: foot.h takes a walker over the top and down)
        while (q2::ladderBox(nb++, &lo2, &hi2)) { const int li = nb - 1; if (hi2.y - lo2.y < 2.0f) continue; V3 m = (lo2 + hi2) * 0.5f; bool dup = false; for (const V3& d : done) if (flatDist(d, m) < 1.5f && fabsf(d.y - m.y) < 2) dup = true; if (dup) continue;
            float bestF = 1e9f, fy = 0, ty = 0; V3 fp, tp; bool got = false;   // (which way it faces: the side with the floor at its foot, the ledge opposite)
            for (int s = 0; s < 4; s++) { const bool ax = s < 2; const float sg = (s & 1) ? 1.0f : -1.0f, half = ax ? (hi2.x - lo2.x) / 2 : (hi2.z - lo2.z) / 2; V3 f0 = m, t0 = m;
                if (ax) { f0.x += sg * (half + 0.8f); t0.x -= sg * (half + 0.9f); } else { f0.z += sg * (half + 0.8f); t0.z -= sg * (half + 0.9f); }
                float a = W.ctFloor(f0.x, f0.z, lo2.y + 1.0f), b = W.ctFloor(t0.x, t0.z, hi2.y + 1.2f); float e = fabsf(a - lo2.y) + fabsf(b - hi2.y);
                if (a > lo2.y - 1.55f && a < lo2.y + 1.0f && fabsf(b - hi2.y) < 1.5f && e < bestF) { bestF = e; fy = a; ty = b; fp = f0; tp = t0; got = true; } }
            if (!got) continue; done.push_back(m);
            float a[6] = { fp.x, fy, fp.z, tp.x, ty, tp.z }; for (float f : a) lv.push_back(f); lid.push_back(Q2_LAD + li); }
        for (int i = 0; ; i++) { V3 lo3, hi3, mv3; if (!q2::liftBox(i, &lo3, &hi3, &mv3)) break; if (-mv3.y < 1.5f) continue;   // and its lifts: on at the bottom, off at the top (up only)
            const V3 m((lo3.x + hi3.x) / 2, 0, (lo3.z + hi3.z) / 2); const float hx = (hi3.x - lo3.x) / 2, hz = (hi3.z - lo3.z) / 2, yU = hi3.y, yD = hi3.y + mv3.y; float best = 1e9f; float a[6]; bool got = false;
            const V3 dirs[4] = { V3(1, 0, 0), V3(-1, 0, 0), V3(0, 0, 1), V3(0, 0, -1) };
            for (const V3& u : dirs) for (const V3& v : dirs) { const float ru = (u.x != 0 ? hx : hz), rv = (v.x != 0 ? hx : hz); V3 f0 = m + u * (ru + 0.6f), t0 = m + v * (rv + 0.8f);
                float fa = W.ctFloor(f0.x, f0.z, yD + 0.5f), tb = W.ctFloor(t0.x, t0.z, yU + 0.5f); if (fabsf(fa - yD) > 0.6f || fabsf(tb - yU) > 0.6f) continue;
                float e = fabsf(fa - yD) + fabsf(tb - yU); if (e < best) { best = e; const float b[6] = { f0.x, fa, f0.z, t0.x, tb, t0.z }; for (int q = 0; q < 6; q++) a[q] = b[q]; got = true; } }
            if (got) { for (float f : a) lv.push_back(f); lid.push_back(Q2_LIFT + i); } } }
    if (lo > hi) { clear(); site = c; return false; }
    float bmin[3] = { c.x - HS, lo - 3.0f, c.z - HS }, bmax[3] = { c.x + HS, hi + 4.0f, c.z + HS };
    const int N = (int)(2 * HS / cS), wh = (int)ceilf(AGENT_H / cH), wc = (int)floorf(CLIMB / cH), wr = (int)ceilf(AGENT_R / cS);
    const int TL = 4, T = N / TL, B = wr + 3, TW = T + 2 * B;
    const int nt = (int)g.t.size() / 3;
    struct TileOut { unsigned char* data = nullptr; int size = 0, polys = 0, drops = 0; bool fail = false; };
    std::vector<TileOut> tiles(TL * TL);
    jobs::parallelFor(TL * TL, 1, [&](int ta, int tb) { for (int ti = ta; ti < tb; ti++) {
        const int tx = ti % TL, tz = ti / TL; TileOut& out = tiles[ti];
        float tmin[3] = { bmin[0] + (tx * T - B) * cS, bmin[1], bmin[2] + (tz * T - B) * cS }, tmax[3] = { bmin[0] + (tx * T + T + B) * cS, bmax[1], bmin[2] + (tz * T + T + B) * cS };
        rcContext ctx(false); rcHeightfield* hf = rcAllocHeightfield(); rcCompactHeightfield* chf = rcAllocCompactHeightfield(); rcContourSet* cs = rcAllocContourSet(); rcPolyMesh* pm = rcAllocPolyMesh();
        out.fail = true;
        do {
            if (!hf || !chf || !cs || !pm || !rcCreateHeightfield(&ctx, *hf, TW, TW, tmin, tmax, cS, cH)) break;
            std::vector<int> mine; for (int k = 0; k < nt; k++) { const float* a = &g.v[g.t[k * 3] * 3]; const float* b = &g.v[g.t[k * 3 + 1] * 3]; const float* d = &g.v[g.t[k * 3 + 2] * 3];
                if (std::max({ a[0], b[0], d[0] }) < tmin[0] || std::min({ a[0], b[0], d[0] }) > tmax[0] || std::max({ a[2], b[2], d[2] }) < tmin[2] || std::min({ a[2], b[2], d[2] }) > tmax[2]) continue;
                mine.push_back(g.t[k * 3]); mine.push_back(g.t[k * 3 + 1]); mine.push_back(g.t[k * 3 + 2]); }
            if (mine.empty()) { out.fail = false; break; }
            std::vector<unsigned char> areas(mine.size() / 3, 0);
            rcMarkWalkableTriangles(&ctx, 46.0f, g.v.data(), (int)g.v.size() / 3, mine.data(), (int)areas.size(), areas.data());
            if (!rcRasterizeTriangles(&ctx, g.v.data(), (int)g.v.size() / 3, mine.data(), areas.data(), (int)areas.size(), *hf, wc)) break;
            rcFilterLowHangingWalkableObstacles(&ctx, wc, *hf); rcFilterLedgeSpans(&ctx, wh, wc, *hf); rcFilterWalkableLowHeightSpans(&ctx, wh, *hf);
            if (!rcBuildCompactHeightfield(&ctx, wh, wc, *hf, *chf) || !rcErodeWalkableArea(&ctx, wr, *chf)) break;
            if (q2) for (int z = 0; z < chf->height; z++) for (int x = 0; x < chf->width; x++) { const rcCompactCell& cc = chf->cells[x + z * chf->width]; for (unsigned s = cc.index; s < cc.index + cc.count; s++)   // 6.2 no way for a walker over the bottom of a pool, nor through slime or lava
                if (chf->areas[s] != RC_NULL_AREA && q2::badFloor(V3(chf->bmin[0] + (x + 0.5f) * cS, chf->bmin[1] + chf->spans[s].y * cH, chf->bmin[2] + (z + 0.5f) * cS))) chf->areas[s] = RC_NULL_AREA; }
            if (!rcBuildDistanceField(&ctx, *chf)) break;
            if (!rcBuildRegions(&ctx, *chf, B, 12, 40) || !rcBuildContours(&ctx, *chf, 1.3f, (int)(14.0f / cS), *cs) || !rcBuildPolyMesh(&ctx, *cs, 6, *pm)) break;
            out.fail = false; if (pm->npolys == 0) break;   // (nothing to stand on in this tile: fine)
            for (int i = 0; i < pm->npolys; i++) pm->flags[i] = 1;
            // this tile's ladders: those whose foot is in it
            std::vector<float> ov; std::vector<float> orad; std::vector<unsigned char> odir, oarea; std::vector<unsigned short> ofl; std::vector<unsigned int> oid;
            for (size_t k = 0; k < lid.size(); k++) { const float* a = &lv[k * 6]; float ex0 = bmin[0] + tx * T * cS, ex1 = ex0 + T * cS, ez0 = bmin[2] + tz * T * cS, ez1 = ez0 + T * cS;
                if (a[0] < ex0 || a[0] >= ex1 || a[2] < ez0 || a[2] >= ez1) continue;
                for (int q = 0; q < 6; q++) ov.push_back(a[q]); orad.push_back(lid[k] >= Q2_LIFT ? 0.6f : 1.0f); odir.push_back(lid[k] >= Q2_LIFT ? 0 : DT_OFFMESH_CON_BIDIR); oarea.push_back(0); ofl.push_back(2); oid.push_back((unsigned)lid[k]); }
            if (q2) {   // 5.8.3 (the user: "allow bots to jump from ledges in gauntlet"; on a map of their own the bots "dont know where to go"):
                // a way down off each ledge. Along every edge of this tile's floor with no floor beside it, every 2 m: if a
                // floor lies 1.3 to 9 m below just past it, and nothing stands in the way at the waist, a link one way from the
                // edge to there. Walkers simply walk off (the id from Q2_DROP up isn't climbed)
                std::vector<V3> took; const int nvp = pm->nvp;
                for (int i = 0; i < pm->npolys; i++) { const unsigned short* P = &pm->polys[i * 2 * nvp]; int nv = 0; V3 cen; while (nv < nvp && P[nv] != RC_MESH_NULL_IDX) { const unsigned short* v = &pm->verts[P[nv] * 3]; cen = cen + V3(pm->bmin[0] + v[0] * cS, pm->bmin[1] + v[1] * cH, pm->bmin[2] + v[2] * cS); nv++; } if (nv < 3) continue; cen = cen * (1.0f / nv);
                    for (int j = 0; j < nv; j++) { if (P[nvp + j] != RC_MESH_NULL_IDX) continue;   // (a neighbour, or the tile's edge: not a ledge)
                        const unsigned short* va = &pm->verts[P[j] * 3]; const unsigned short* vb = &pm->verts[P[(j + 1) % nv] * 3];
                        const V3 A(pm->bmin[0] + va[0] * cS, pm->bmin[1] + va[1] * cH, pm->bmin[2] + va[2] * cS), Bv(pm->bmin[0] + vb[0] * cS, pm->bmin[1] + vb[1] * cH, pm->bmin[2] + vb[2] * cS);
                        V3 e = Bv - A; e.y = 0; const float L = len(e); if (L < 0.6f) continue; V3 n = norm(V3(e.z, 0, -e.x)); const V3 mid = (A + Bv) * 0.5f; if (dot(n, mid - cen) < 0) n = n * -1.0f;
                        for (float s = std::min(1.0f, L * 0.5f); s < L; s += 2.0f) { const V3 m = A + (Bv - A) * (s / L); bool near = false; for (const V3& t : took) if (flatDist(t, m) < 2.5f && fabsf(t.y - m.y) < 1.0f) near = true; if (near) continue;
                            if (W.ctRay(V3(m.x, m.y + 0.9f, m.z), n, 1.7f) < 1.65f) continue;   // (a wall: no way off here)
                            const V3 o = m + n * 1.3f; const float fl = W.ctFloor(o.x, o.z, m.y - 1.2f); const float drop = m.y - fl; if (drop < 1.3f || drop > 9.0f || q2::badFloor(V3(o.x, fl, o.z))) continue;
                            const float a[6] = { m.x - n.x * 0.25f, m.y, m.z - n.z * 0.25f, o.x, fl, o.z }; for (float f : a) ov.push_back(f); orad.push_back(0.9f); odir.push_back(0); oarea.push_back(0); ofl.push_back(2); oid.push_back((unsigned)(Q2_DROP + out.drops)); out.drops++; took.push_back(m); } } } }
            dtNavMeshCreateParams p; memset(&p, 0, sizeof p);
            p.verts = pm->verts; p.vertCount = pm->nverts; p.polys = pm->polys; p.polyAreas = pm->areas; p.polyFlags = pm->flags; p.polyCount = pm->npolys; p.nvp = pm->nvp;
            p.walkableHeight = AGENT_H; p.walkableRadius = AGENT_R; p.walkableClimb = CLIMB; rcVcopy(p.bmin, pm->bmin); rcVcopy(p.bmax, pm->bmax); p.cs = cS; p.ch = cH; p.buildBvTree = true;
            p.tileX = tx; p.tileY = tz; p.tileLayer = 0;
            if (!oid.empty()) { p.offMeshConVerts = ov.data(); p.offMeshConRad = orad.data(); p.offMeshConDir = odir.data(); p.offMeshConAreas = oarea.data(); p.offMeshConFlags = ofl.data(); p.offMeshConUserID = oid.data(); p.offMeshConCount = (int)oid.size(); }
            if (!dtCreateNavMeshData(&p, &out.data, &out.size)) { out.fail = true; break; }
            out.polys = pm->npolys;
        } while (false);
        rcFreeHeightField(hf); rcFreeCompactHeightfield(chf); rcFreeContourSet(cs); rcFreePolyMesh(pm);
    } });
    ladderLinks = (int)lid.size(); dropLinks = 0; for (const TileOut& t : tiles) dropLinks += t.drops;
    bool good = false;
    do {
        int total = 0; bool failed = false; for (const TileOut& t : tiles) { failed |= t.fail; total += t.polys; }
        if (failed || total == 0) break;
        dtNavMeshParams np; rcVcopy(np.orig, bmin); np.tileWidth = T * cS; np.tileHeight = T * cS; np.maxTiles = TL * TL; np.maxPolys = 16384;
        mesh = dtAllocNavMesh(); if (!mesh || dtStatusFailed(mesh->init(&np))) break;
        bool added = true;
        for (TileOut& t : tiles) if (t.data) { if (dtStatusFailed(mesh->addTile(t.data, t.size, DT_TILE_FREE_DATA, 0, nullptr))) { added = false; break; } t.data = nullptr; }   // (the mesh owns it now)
        if (!added) break;
        query = dtAllocNavMeshQuery(); if (!query || dtStatusFailed(query->init(mesh, 2048))) break;
        polys = total; good = true;
    } while (false);
    for (TileOut& t : tiles) if (t.data) dtFree(t.data);
    if (!good) { clear(); site = c; } ok = good; buildMs = (float)((plat::nowSec() - t0) * 1000.0); return good;
}
static void ensure(V3 c) { if (flatDist(site, c) > 0.5f) build(c); }
static const float EXT[3] = { 1.6f, 4.0f, 1.6f };
static bool polyAt(V3 p, dtPolyRef& ref, float* near) {
    if (!ok) return false; dtQueryFilter f; float q[3] = { p.x, p.y, p.z }; ref = 0;
    return dtStatusSucceed(query->findNearestPoly(q, EXT, &f, &ref, near)) && ref != 0;
}
// is p on the mesh (somewhere a walker can get about from)?
static bool on(V3 p) { dtPolyRef r; float n[3]; return polyAt(p, r, n) && hypotf(n[0] - p.x, n[2] - p.z) < 1.0f; }
// the corners of the way from a to b (false: no way). Up to 16; the last is b, or as near to it as the mesh goes
static bool corners(V3 a, V3 b, Walk& w) {
    w.n = 0; w.at = 0; w.good = false; queries++; dtPolyRef ra, rb; float na[3], nb[3]; if (!polyAt(a, ra, na) || !polyAt(b, rb, nb)) { fails++; return false; }
    dtQueryFilter f; dtPolyRef path[256]; int np = 0; if (dtStatusFailed(query->findPath(ra, rb, na, nb, &f, path, &np, 256)) || np == 0) { fails++; return false; }
    float end[3] = { nb[0], nb[1], nb[2] }; if (path[np - 1] != rb) query->closestPointOnPoly(path[np - 1], nb, end, nullptr);   // (a way only part of the way: to where it ends)
    unsigned char fl[16]; dtPolyRef pr[16]; int nc = 0;
    if (dtStatusFailed(query->findStraightPath(na, end, path, np, w.c, fl, pr, &nc, 16)) || nc == 0) { fails++; return false; }
    for (int i = 0; i < nc; i++) { w.lad[i] = -1; if (fl[i] & DT_STRAIGHTPATH_OFFMESH_CONNECTION) { const dtOffMeshConnection* oc = mesh->getOffMeshConnectionByRef(pr[i]); if (oc && oc->userId < (unsigned)Q2_DROP) w.lad[i] = (int)oc->userId; } }   // (5.8.3 a drop off a ledge: just walked)
    w.n = nc; w.good = true; return true;
}
// which way to go now from p to get to goal (id: the walker, 0..31, whose path is kept). left: metres still to go
static bool way(int id, V3 p, V3 goal, V3& dir, float* left = nullptr) {
    if (!ok || id < 0 || id >= NWALK) return false; Walk& w = walks[id];
    if (!w.good || T - w.t > 0.35f || flatDist(w.goal, goal) > 1.2f) { w.goal = goal; w.t = T; if (!corners(p, goal, w)) return false; }
    while (w.at < w.n - 1 && hypotf(w.c[w.at * 3] - p.x, w.c[w.at * 3 + 2] - p.z) < 0.7f && fabsf(w.c[w.at * 3 + 1] - p.y) < 1.6f) w.at++;
    navWantLad[id] = 0; if (w.at < w.n && w.at > 0 && w.lad[w.at - 1] >= 0 && fabsf(w.c[w.at * 3 + 1] - p.y) > 1.2f) { navWantLad[id] = (w.lad[w.at - 1] + 1) * (w.c[w.at * 3 + 1] > p.y ? 1 : -1); navLadFrom[id] = V3(w.c[w.at * 3 - 3], w.c[w.at * 3 - 2], w.c[w.at * 3 - 1]); navLadEnd[id] = V3(w.c[w.at * 3], w.c[w.at * 3 + 1], w.c[w.at * 3 + 2]); }   // (3.9.15 the corner passed was a ladder's foot or top: up it, or down)
    V3 c(w.c[w.at * 3], 0, w.c[w.at * 3 + 2]), d(c.x - p.x, 0, c.z - p.z); float L = len(d);
    if (left) { float s = L; for (int i = w.at; i < w.n - 1; i++) s += hypotf(w.c[i * 3 + 3] - w.c[i * 3], w.c[i * 3 + 5] - w.c[i * 3 + 2]); *left = s; }
    if (L < 0.05f) { dir = V3(); return true; } dir = d * (1 / L); return true;
}
// 3.9.15 (--navat X Z, tests) the mesh built round there; the nearest ladder's way: from 6 m out from its foot to 3 m
// in on its roof. testRes: polys, ladder links, the way's corners, the ladder on it (index or -1), where it ends (y), the roof's height, build ms
static float testAt[2] = { NAN, 0 }; static float testRes[7] = {}; static V3 testFrom, testTo; static int testLadder = -1;   // (4.4 the way tested: from, to, the ladder)
static void runTest() {
    if (!std::isfinite(testAt[0])) return; V3 c(testAt[0], 0, testAt[1]); testAt[0] = NAN; build(c, false);
    for (float& r : testRes) r = 0; testRes[0] = (float)polys; testRes[1] = (float)ladderLinks; testRes[6] = buildMs; testRes[3] = -1;
    int best = -1; float bd = 1e9f; for (int i = 0; i < (int)W.ladders.size(); i++) { const Ladder& L = W.ladders[i]; float rx = L.x - L.nx * 3, rz = L.z - L.nz * 3;
        if (W.ctFloor(rx, rz, L.y1 + 6) > L.y1 + 0.3f) continue;   // (a pitched roof over its top: not one to stand on)
        float d = flatDist(V3(L.x, 0, L.z), c); if (d < bd) { bd = d; best = i; } }
    if (best < 0 || bd > HALF_SIZE - 10) return; const Ladder& L = W.ladders[best];
    V3 a(L.x + L.nx * 6, 0, L.z + L.nz * 6); a.y = W.ground(a.x, a.z, L.y0 + 1); V3 b(L.x - L.nx * 3, L.y1, L.z - L.nz * 3);
    testFrom = a; testTo = b; testLadder = best;
    Walk w; if (!corners(a, b, w)) return; testRes[2] = (float)w.n; for (int i = 0; i < w.n; i++) if (w.lad[i] >= 0) testRes[3] = (float)w.lad[i];
    testRes[4] = w.c[(w.n - 1) * 3 + 1]; testRes[5] = L.y1;
}
// a straight walk from a to b with nothing in the way?
static bool clearWalk(V3 a, V3 b) {
    dtPolyRef ra; float na[3]; if (!polyAt(a, ra, na)) return false; dtQueryFilter f; float t = 0, hn[3], e[3] = { b.x, b.y, b.z }; dtPolyRef path[64]; int np = 0;
    return dtStatusSucceed(query->raycast(ra, na, e, &f, &t, hn, path, &np, 64)) && t >= 1.0f;
}
// 5.0.1 (the user: "How is AI aware of buildings and routes ... Also in the q2 map") a second mesh, the Quake 2 level's,
// built from its own faces when it is read, kept beside the island's (the battle royale's bots need that one while the
// gauntlet's duel goes on under them). Its calls swap it in for theirs and back.
struct State { dtNavMesh* mesh = nullptr; dtNavMeshQuery* query = nullptr; V3 site = V3(1e9f, 0, 1e9f); bool ok = false; int polys = 0; Walk walks[NWALK]; };
static State qs; static int q2Drops = 0; static int q2Links = 0; static int q2Polys = 0, q2Builds = 0; static float q2Ms = 0;
static void swapQ() { std::swap(mesh, qs.mesh); std::swap(query, qs.query); std::swap(site, qs.site); std::swap(ok, qs.ok); std::swap(polys, qs.polys); for (int i = 0; i < NWALK; i++) std::swap(walks[i], qs.walks[i]); }
static unsigned q2Gen = ~0u;
static bool buildQ2(unsigned gen) { if (gen == q2Gen && qs.ok) return true; q2Gen = gen; swapQ(); const float ms = buildMs; const int ll = ladderLinks; bool r = build(V3(), false, true); q2Drops = dropLinks; q2Polys = r ? polys : 0; q2Links = r ? ladderLinks : 0; ladderLinks = ll; q2Ms = buildMs; buildMs = ms; q2Builds++; swapQ(); return r; }
static bool okQ2() { return qs.ok; }
static bool wayQ2(int id, V3 p, V3 goal, V3& dir, float* left = nullptr) { if (!qs.ok) return false; swapQ(); bool r = way(id, p, goal, dir, left); swapQ(); return r; }
// can someone at a walk from a to b (b on the mesh, and the way all the way there)?
static bool reaches(V3 a, V3 b) {
    dtPolyRef ra, rb; float na[3], nb[3]; if (!polyAt(a, ra, na) || !polyAt(b, rb, nb) || hypotf(nb[0] - b.x, nb[2] - b.z) > 1.2f || fabsf(nb[1] - b.y) > 1.5f) return false;
    dtQueryFilter f; dtPolyRef path[256]; int np = 0; dtStatus st = query->findPath(ra, rb, na, nb, &f, path, &np, 256);
    return dtStatusSucceed(st) && np > 0 && path[np - 1] == rb;
}
static bool nearQ2(V3 p, V3& q) { if (!qs.ok) return false; swapQ(); dtPolyRef r; float n[3]; const bool got = ok && polyAt(p, r, n); swapQ(); if (got) q = V3(n[0], n[1], n[2]); return got; }   // (5.8.3 the nearest spot on the Quake 2 level's mesh)
static bool reachQ2(V3 a, V3 b) { if (!qs.ok) return true; swapQ(); bool r = reaches(a, b); swapQ(); return r; }
static void clearQ2() { swapQ(); clear(); swapQ(); q2Polys = 0; q2Gen = ~0u; }
}
