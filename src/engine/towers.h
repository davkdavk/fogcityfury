    // towers.h - 6.2 towers you can go up (the user: "bigger buildings with stairs and lifts in them ... some buildings that you
    // can see in but not get in and others that you can get into some floors and find stuff, get to vantage points"). Part of
    // struct World (world.h includes it after walkInsBuild).
    //
    // A few of the town's plain blocks are taken down and built again with real floors: a lobby on the street, stairs in a well
    // at the back, a lift beside them, and up on the roof a hut they come out of. Behind the glass every floor is real and
    // furnished. Every other one is open (its landing leads in; a crate to find: roofRooms), the ones between are shut: seen
    // into from outside and from the landing's glass door, not entered. An open floor above the first has bays with no glass,
    // to look and shoot out of. In the tower's own frame: s across the front, d in from the street, y up.
    // Every solid piece is under 3 m high: the battle royale takes a taller box for a building and lays crates round it.
    std::vector<float> walkUps;   // x, z of the front door, the floor there, the way in x z, half width, depth, storeys: 8 each
    std::vector<float> lifts;    // the lift's middle x z, the way out of it x z, half size, how many stops, then up to 12 heights: 18 each
    static constexpr float TW_F = 3.25f, TW_C = 2.95f;   // (a storey; its clear height)
    bool towerBuild(BOut& bo, BOut* fur, const std::vector<BOut>& outs, int self, const InteriorTpl* tp) {
        int bi = -1; float top0 = -1e9f; for (int i = 0; i < (int)bo.boxes.size(); i++) if (bo.boxes[i].hx * bo.boxes[i].hz > 36 && bo.boxes[i].top > top0) { top0 = bo.boxes[i].top; bi = i; }
        if (bi < 0) return false; int gi = -1; float ga = 0; for (int i = 0; i < (int)bo.boxes.size(); i++) { const Box& q = bo.boxes[i]; if (q.y0 < H(q.cx, q.cz) + 0.6f && q.hx * q.hz > ga) { ga = q.hx * q.hz; gi = i; } } if (gi < 0) return false;
        const Box b = bo.boxes[gi]; if (std::min(b.hx, b.hz) < 6.4f || std::max(b.hx, b.hz) > 14.0f) return false;
        const float bc = cosf(b.ca), bs = sinf(b.ca); const V3 ax(bc, 0, -bs), az(bs, 0, bc), ctr(b.cx, 0, b.cz);
        // the front: the face nearest the road with level ground before it
        int f = -1; float bd = 1e9f; for (int q = 0; q < 4; q++) { V3 n = q == 0 ? ax : q == 1 ? ax * -1 : q == 2 ? az : az * -1, a(-n.z, 0, n.x), O = ctr + n * (q < 2 ? b.hx : b.hz); const float rd = RD(O.x + n.x * 3, O.z + n.z * 3), g0 = H(O.x + n.x * 2, O.z + n.z * 2); bool ok = g0 > 0.5f;
            std::vector<const Box*> nb; boxesNear(outs, O.x, O.z, 5.0f, self, nb);
            for (float d = 0.3f; d <= 3.4f && ok; d += 0.6f) for (float s = -1.6f; s <= 1.61f && ok; s += 0.4f) { V3 p = O + n * d + a * s; if (fabsf(H(p.x, p.z) - g0) > 0.5f) ok = false; for (const Box* o : nb) if (inBox(*o, p.x, p.z, g0 + 1, 0.3f)) ok = false; }
            if (ok && rd < bd) { bd = rd; f = q; } }
        if (f < 0) return false; const V3 n = f == 0 ? ax : f == 1 ? ax * -1 : f == 2 ? az : az * -1, a(-n.z, 0, n.x); const float A = f < 2 ? b.hz : b.hx, D = 2 * (f < 2 ? b.hx : b.hz); const V3 O = ctr + n * (D * 0.5f);
        float hi = -1e9f, lo = 1e9f; for (float s = -A; s <= A; s += 0.5f) for (float d = 0; d <= D; d += 0.5f) { V3 p = O + a * s - n * d; const float h = H(p.x, p.z); hi = std::max(hi, h); lo = std::min(lo, h); }
        const float front = H(O.x + n.x, O.z + n.z), fy = hi + 0.06f; if (hi - lo > 1.8f || fy - front > 0.7f) return false;
        const int N = std::max(std::min(11, (int)((top0 - fy) / TW_F + 0.5f)), 7 + (int)(fabsf(b.cx * 3 + b.cz)) % 4);   // (seven storeys at least: something to climb)
        const float roof = fy + N * TW_F;
        // take the old one down
        const V3 lc = bo.lots.empty() ? V3(0.5f, 0.45f, 0.4f) : bo.lots[0].col, wc = lc * 0.45f + V3(1, 0.98f, 0.94f) * (0.55f * (lc.x + lc.y + lc.z) / 3); for (BOut* o : { &bo, fur }) if (o) { o->mb = MB(); o->small = MB(); o->shop = MB(); o->glass = MB(); o->fac = MB(); o->boxes.clear(); o->neon.clear(); o->col.clear(); o->roofJunk.clear(); o->zones.clear(); }
        bo.shops = 0; bo.shopFronts = true; bo.doors = 0; for (Lot& l : bo.lots) l.top = roof;
        MB& M = LITE ? bo.fac : bo.shop; Rng r; r.s = (uint32_t)(int)(b.cx * 13 + b.cz * 7) * 2654435761u + 77u; r.f();
        auto P = [&](float s, float d, float y) { V3 p = O + a * s - n * d; p.y = y; return p; };
        auto quad = [&](MB& m, V3 p0, V3 p1, V3 p2, V3 p3, V3 c, float mat, float u, float v, V3 toward) { V3 nn = norm(::cross(p1 - p0, p3 - p0)); if (dot(nn, toward - p0) < 0) { std::swap(p1, p3); std::swap(u, v); nn = nn * -1; }
            const unsigned q = (unsigned)m.v.size(); const V3 pp[4] = { p0, p1, p2, p3 }; const float uu[4] = { 0, u, u, 0 }, vv[4] = { 0, 0, v, v }; for (int i = 0; i < 4; i++) { Vtx x; x.px = pp[i].x; x.py = pp[i].y; x.pz = pp[i].z; x.nx = nn.x; x.ny = nn.y; x.nz = nn.z; x.r = c.x; x.g = c.y; x.b = c.z; x.u = uu[i]; x.v = vv[i]; x.mat = mat; m.v.push_back(x); } for (unsigned i : { 0u, 1u, 2u, 0u, 2u, 3u }) m.idx.push_back(q + i); };
        auto block = [&](float s0, float s1, float d0, float d1, float y0, float y1, V3 c, float mat = 3) {   // six sides, drawn
            const V3 m = P((s0 + s1) / 2, (d0 + d1) / 2, (y0 + y1) / 2), S = a * 99, DD = n * -99, U(0, 99, 0); const float ws = s1 - s0, wd = d1 - d0, h = y1 - y0;
            quad(M, P(s0, d0, y0), P(s1, d0, y0), P(s1, d0, y1), P(s0, d0, y1), c, mat, ws, h, m - DD); quad(M, P(s0, d1, y0), P(s1, d1, y0), P(s1, d1, y1), P(s0, d1, y1), c, mat, ws, h, m + DD);
            quad(M, P(s0, d0, y0), P(s0, d1, y0), P(s0, d1, y1), P(s0, d0, y1), c, mat, wd, h, m - S); quad(M, P(s1, d0, y0), P(s1, d1, y0), P(s1, d1, y1), P(s1, d0, y1), c, mat, wd, h, m + S);
            quad(M, P(s0, d0, y1), P(s1, d0, y1), P(s1, d1, y1), P(s0, d1, y1), c, mat, ws, wd, m + U); quad(M, P(s0, d0, y0), P(s1, d0, y0), P(s1, d1, y0), P(s0, d1, y0), c * 0.8f, mat, ws, wd, m - U); };
        auto solid = [&](float s0, float s1, float d0, float d1, float y0, float y1) { if (s1 - s0 < 0.02f || d1 - d0 < 0.02f) return; const V3 c = P((s0 + s1) / 2, (d0 + d1) / 2, 0); const float ha = (s1 - s0) / 2, hd = (d1 - d0) / 2; bo.boxes.push_back({ c.x, c.z, f < 2 ? hd : ha, f < 2 ? ha : hd, b.ca, 0, y0, y1 }); };
        auto both = [&](float s0, float s1, float d0, float d1, float y0, float y1, V3 c, float mat = 3) { block(s0, s1, d0, d1, y0, y1, c, mat); solid(s0, s1, d0, d1, y0, y1); };
        auto pane = [&](float s0, float s1, float d0, float d1, float y0, float y1) { const V3 tint(0.75f, 0.85f, 0.9f); const V3 m = P((s0 + s1) / 2, (d0 + d1) / 2, y0); const bool across = s1 - s0 > d1 - d0; const float dm = (d0 + d1) / 2, sm = (s0 + s1) / 2;
            for (int k = -1; k <= 1; k += 2) { const V3 t = m + (across ? n : a) * (9.0f * k); if (across) quad(bo.glass, P(s0, dm, y0), P(s1, dm, y0), P(s1, dm, y1), P(s0, dm, y1), tint, 7, 1, 1, t); else quad(bo.glass, P(sm, d0, y0), P(sm, d1, y0), P(sm, d1, y1), P(sm, d0, y1), tint, 7, 1, 1, t); }
            solid(s0, s1, d0, d1, y0, y1); };
        const float t = 0.3f, dwN = 1.3f, sill = 0.9f, head = 2.55f;
        // the core, against the back wall: the stair well (two flights and a half landing), a wall, the lift
        const float wellD = 4.3f, c0 = D - t - wellD, w0 = -3.3f, w1 = -0.5f, l0 = 0.1f, l1 = 2.3f, lD = 2.2f; const V3 conc(0.55f, 0.55f, 0.54f), paint(0.86f, 0.85f, 0.81f), steel(0.42f, 0.44f, 0.47f), frame(0.16f, 0.17f, 0.19f), spandrel = wc * 0.85f;
        if (A < 5.5f || c0 < 5.5f) return false;   // (checked by the footprint above: never)
        auto open = [&](int k) { return k == 0 || k == N || k % 2 == 0; };   // (k N: the roof)
        block(-A, A, 0, D, lo - 1.5f, fy - 0.02f, wc * 0.7f); solid(-A, A, 0, D, std::max(lo - 1.5f, fy - 2.9f), fy);   // its base
        if (fy - front > 0.3f) { both(-dwN - 0.5f, dwN + 0.5f, -0.45f, 0, front - 0.5f, front + (fy - front) * 0.5f, conc); }   // (a step up to the door)
        for (int k = 0; k <= N; k++) { const float y = fy + k * TW_F; const bool isRoof = k == N, bare = !isRoof && k >= 2 && k % 4 == 2;   // (bare: a floor being fitted out: boards and stacks of blocks)
            // the slab under this storey, round the well and the shaft
            if (k > 0) { const float y0 = y - (TW_F - TW_C); auto slab = [&](float s0, float s1, float d0, float d1) { solid(s0, s1, d0, d1, y0, y); const V3 up = P(0, D / 2, y + 50), dn = P(0, D / 2, y - 50);
                    quad(M, P(s0, d0, y), P(s1, d0, y), P(s1, d1, y), P(s0, d1, y), isRoof ? V3(0.40f, 0.40f, 0.41f) : bare ? conc : V3(1, 1, 1), isRoof || bare ? 3 : tp->floorMat, s1 - s0, d1 - d0, up);
                    quad(M, P(s0, d0, y0), P(s1, d0, y0), P(s1, d1, y0), P(s0, d1, y0), V3(1, 1, 1), tp->ceilMat, (s1 - s0) / 2, (d1 - d0) / 2, dn); };
                slab(-A, A, 0, c0); slab(-A, w0, c0, D); slab(w1, l0, c0, D); slab(l0, l1, c0 + lD, D); slab(l1, A, c0, D);
                quad(M, P(w0, c0, y0), P(w1, c0, y0), P(w1, c0, y), P(w0, c0, y), conc, 3, 3, 0.3f, P(0, D, y)); }
            else quad(M, P(-A, 0, y), P(A, 0, y), P(A, D, y), P(-A, D, y), V3(1, 1, 1), tp->floorMat, 2 * A, D, P(0, D / 2, y + 9));
            const float cy = isRoof ? y + 2.6f : y + TW_C;
            // the core's walls on this storey (on the roof: the hut they come out of)
            both(w0 - 0.2f, w0, c0, D - t, y, cy, paint); both(w1, l0, c0, D - t, y, cy, paint); both(l1, l1 + 0.2f, c0, D - t, y, cy, paint); both(l0, l1, c0 + lD, c0 + lD + 0.2f, y, cy, paint);
            const bool stop = open(k); const float dh = 2.2f;
            if (stop) { both(l0, l0 + 0.4f, c0, c0 + 0.15f, y, cy, steel); both(l1 - 0.4f, l1, c0, c0 + 0.15f, y, cy, steel); both(l0 + 0.4f, l1 - 0.4f, c0, c0 + 0.15f, y + dh, cy, steel); } else both(l0, l1, c0, c0 + 0.15f, y, cy, paint);
            if (isRoof) { block(w0 - 0.35f, l1 + 0.35f, c0 - 0.35f, D, cy, cy + 0.18f, conc); solid(w0 - 0.35f, l1 + 0.35f, c0 - 0.35f, D, cy, cy + 0.18f); both(w0 - 0.2f, l1 + 0.2f, D - t, D, y, cy, paint);
                block(w0, w1, c0 - 0.03f, c0 + 0.02f, y + 2.25f, y + 2.4f, V3(1.0f, 0.62f, 0.15f), 6); bo.light(P(-1.9f, c0 - 0.6f, y + 2.2f).x, y + 2.2f, P(-1.9f, c0 - 0.6f, 0).z, V3(1.0f, 0.62f, 0.2f)); }
            // the stairs up from this storey: a flight in, a half landing, a flight back
            if (!isRoof) { const float mid = (w0 + w1) / 2, rise = TW_F / 16, run = 0.36f, land = c0 + 8 * run;
                for (int i = 0; i < 8; i++) { const float ya = y + (i + 1) * rise, yb = y + (i + 9) * rise; both(w0, mid - 0.05f, c0 + i * run, c0 + (i + 1) * run, ya - 0.3f, ya, conc); if (i < 7 || k + 1 <= N) both(mid + 0.05f, w1, land - (i + 1) * run, land - i * run, yb - 0.3f, yb, conc); }
                both(w0, w1, land, D - t, y + 8 * rise - 0.25f, y + 8 * rise, conc); block(mid - 0.03f, mid + 0.03f, c0, land, y + 8 * rise + 0.55f, y + 8 * rise + 0.62f, steel); block(mid - 0.03f, mid + 0.03f, land - 0.06f, land, y + 8 * rise, y + 8 * rise + 0.62f, steel); }
            if (isRoof) {   // its parapet, waist high: cover all round
                const V3 pc = wc * 0.8f; both(-A, A, 0, 0.3f, y, y + 1.0f, pc); both(-A, -A + 0.3f, 0.3f, D, y, y + 1.0f, pc); both(A - 0.3f, A, 0.3f, D, y, y + 1.0f, pc); both(-A + 0.3f, w0 - 0.2f, D - 0.3f, D, y, y + 1.0f, pc); both(l1 + 0.2f, A - 0.3f, D - 0.3f, D, y, y + 1.0f, pc);
                both(A - 3.0f, A - 1.4f, 2.0f, 3.6f, y, y + 1.3f, steel); both(-A + 1.4f, -A + 2.4f, 3.5f, 5.5f, y, y + 1.1f, steel);   // (its plant: something to get behind)
                break; }
            // outside: bays of glass between piers, a band under and over; at the back beside the core a plain wall
            auto side = [&](int w) {   // 0 front, 1 back, 2 left, 3 right
                const bool ends = w < 2; const float L0 = ends ? -A : t, L1 = ends ? A : D - t; const int nb = std::max(3, (int)roundf((L1 - L0) / 3.0f)) | (w == 0 ? 1 : 0); const float bw = (L1 - L0) / nb;
                auto put = [&](float u0, float u1, float y0, float y1, V3 c, bool gl) { float s0 = u0, s1 = u1, d0 = w == 0 ? 0 : D - t, d1 = d0 + t; if (!ends) { s0 = w == 2 ? -A : A - t; s1 = s0 + t; d0 = u0; d1 = u1; }
                    if (gl) { if (ends) { d0 += t * 0.4f; d1 -= t * 0.4f; } else { s0 += t * 0.4f; s1 -= t * 0.4f; } pane(s0, s1, d0, d1, y0, y1); } else { both(s0, s1, d0, d1, y0, y1, c);
                        const float e = 0.012f, wdth = ends ? s1 - s0 : d1 - d0; const V3 to = P(0, D / 2, y0); const float si = w == 2 ? s1 + e : s0 - e, di = w == 0 ? d1 + e : d0 - e;   // (lined inside, like a room)
                        if (ends) quad(M, P(s0, di, y0), P(s1, di, y0), P(s1, di, y1), P(s0, di, y1), V3(1.0f, 0.97f, 0.92f), tp->wallMat, wdth / 2, (y1 - y0) / 2, to); else quad(M, P(si, d0, y0), P(si, d1, y0), P(si, d1, y1), P(si, d0, y1), V3(1.0f, 0.97f, 0.92f), tp->wallMat, wdth / 2, (y1 - y0) / 2, to); } };
                for (int j = 0; j < nb; j++) { const float u0 = L0 + j * bw, u1 = u0 + bw, g0 = u0 + 0.2f, g1 = u1 - 0.2f; const bool door = w == 0 && k == 0 && j == nb / 2, core = w == 1 && u1 > w0 - 0.2f && u0 < l1 + 0.2f;
                    if (core) { put(u0, u1, y, cy, wc, false); continue; }
                    put(u0, g0, y, cy, wc, false); put(g1, u1, y, cy, wc, false);
                    if (door) { put(g0, std::max(g0, -dwN + (g0 + g1) / 2), y, cy, frame, false); put(std::min(g1, dwN + (g0 + g1) / 2), g1, y, cy, frame, false); put(std::max(g0, (g0 + g1) / 2 - dwN), std::min(g1, (g0 + g1) / 2 + dwN), y + 2.4f, cy, frame, false); continue; }
                    const float sl = k == 0 ? 0.35f : sill; put(g0, g1, y, y + sl, spandrel, false); put(g0, g1, y + head, cy, spandrel, false);
                    const bool gone = stop && k > 0 && (bare ? true : (j + k) % 3 == 1); if (!gone) put(g0, g1, y + sl, y + head, frame, true); }
                // the band at the slab's edge
                const float s0 = ends ? -A : (w == 2 ? -A - 0.04f : A - t), s1 = ends ? A : (w == 2 ? -A + t : A + 0.04f), d0 = ends ? (w == 0 ? -0.04f : D - t) : 0, d1 = ends ? (w == 0 ? t : D + 0.04f) : D; block(s0, s1, d0, d1, cy, y + TW_F, wc * 0.75f); };
            for (int w = 0; w < 4; w++) side(w);
            // shut: a glass door across the landing, the well its only way
            const float lob = c0 - 2.6f;   // (the landing before the core)
            if (!stop) { pane(w0 - 0.2f, l1 + 0.2f, lob, lob + 0.08f, y, y + 2.3f); both(w0 - 0.2f, l1 + 0.2f, lob, lob + 0.08f, y + 2.3f, cy, paint); for (float s : { w0 - 0.2f, l1 + 0.12f }) both(s, s + 0.08f, lob, c0, y, cy, paint); block(-0.62f, -0.55f, lob - 0.03f, lob + 0.11f, y, y + 2.3f, frame); block(0.45f, 0.52f, lob - 0.03f, lob + 0.11f, y, y + 2.3f, frame); }
            // what is on it
            const V3 wood(0.50f, 0.36f, 0.22f), white(0.88f, 0.88f, 0.86f), dark(0.10f, 0.11f, 0.13f), green(0.16f, 0.38f, 0.17f), fab(0.2f + 0.3f * r.f(), 0.25f + 0.2f * r.f(), 0.3f + 0.3f * r.f());
            if (k == 0) { both(-A + 1.2f, -A + 2.0f, 2.2f, 5.0f, y, y + 1.1f, wood); both(A - 2.2f, A - 1.2f, 2.0f, 4.6f, y, y + 0.45f, fab); block(A - 1.4f, A - 1.2f, 2.0f, 4.6f, y + 0.45f, y + 0.9f, fab); both(A - 1.7f, A - 1.2f, 5.2f, 5.7f, y, y + 0.5f, white); block(A - 1.8f, A - 1.1f, 5.1f, 5.8f, y + 0.5f, y + 1.5f, green); }
            else if (bare) for (int i = 0; i < 5; i++) { const float s = r.r(-A + 1.2f, A - 2.6f), d = 1.6f + i * (lob - 3.4f) / 5; both(s, s + 1.2f, d, d + 0.9f, y, y + 0.6f + 0.6f * (i % 2), i % 2 ? V3(0.62f, 0.55f, 0.45f) : V3(0.55f, 0.30f, 0.22f)); }
            else { const int rows = std::max(1, (int)((lob - 2.2f) / 2.6f)), cols = std::max(2, (int)((2 * A - 2.4f) / 3.2f));   // desks, back to back, a screen and a chair at each
                for (int i = 0; i < rows; i++) for (int j = 0; j < cols; j++) { if (r.f() < 0.12f) continue; const float s = -A + 1.4f + j * (2 * A - 2.8f) / cols, d = 1.8f + i * 2.6f; if (fabsf(s + 0.8f) < 0.9f && i == rows - 1) continue;
                    block(s, s + 1.6f, d, d + 0.75f, y + 0.70f, y + 0.75f, wood); block(s + 0.02f, s + 0.08f, d + 0.05f, d + 0.7f, y, y + 0.7f, steel); block(s + 1.52f, s + 1.58f, d + 0.05f, d + 0.7f, y, y + 0.7f, steel); solid(s, s + 1.6f, d, d + 0.75f, y, y + 0.75f);
                    block(s + 0.5f, s + 1.1f, d + 0.18f, d + 0.22f, y + 0.85f, y + 1.2f, dark); block(s + 0.77f, s + 0.83f, d + 0.18f, d + 0.24f, y + 0.75f, y + 0.86f, dark); block(s + 0.55f, s + 1.05f, d + 0.95f, d + 1.4f, y + 0.42f, y + 0.48f, fab); block(s + 0.55f, s + 1.05f, d + 1.36f, d + 1.42f, y + 0.48f, y + 0.98f, fab); block(s + 0.77f, s + 0.83f, d + 1.15f, d + 1.21f, y, y + 0.42f, steel); }
                both(-A + t + 0.05f, -A + t + 0.45f, c0 - 1.0f, c0 + 1.6f, y, y + 1.9f, white); block(-A + t + 0.1f, -A + t + 0.47f, c0 - 0.9f, c0 + 1.5f, y + 0.4f, y + 1.7f, V3(0.4f, 0.24f, 0.2f)); }
            // its light: panels in the ceiling, and the room for the shaders (4.0)
            const int nl = std::max(2, (int)roundf(2 * A / 4.0f)); for (int i = 0; i < nl; i++) for (int j = 0; j < 2; j++) { const float s = -A + 2 * A * (i + 0.5f) / nl, d = 1.8f + j * (c0 - 3.2f); if (!bare) quad(M, P(s - 0.6f, d - 0.15f, cy - 0.02f), P(s + 0.6f, d - 0.15f, cy - 0.02f), P(s + 0.6f, d + 0.15f, cy - 0.02f), P(s - 0.6f, d + 0.15f, cy - 0.02f), V3(1.0f, 0.96f, 0.88f), 6, 1, 1, P(s, d, y)); if (j == 0 && (i & 1) == 0) { const V3 L = P(s, d + 1.5f, cy - 0.25f); bo.light(L.x, L.y, L.z, V3(1.0f, 0.93f, 0.8f) * (bare ? 0.5f : 1.0f)); } }
            { const V3 c = P(0, D * 0.5f, y); const V3 in = n * -1; bo.zones.insert(bo.zones.end(), { c.x, c.y, c.z, A - 0.1f, D * 0.5f - 0.1f, y + 0.05f, cy - 0.05f, a.x, a.z, in.x, in.z }); }
            if (stop && k > 0) { const V3 c = P(A - 1.8f, c0 - 0.9f, y); roofRooms.insert(roofRooms.end(), { c.x, y, c.z, -a.x, -a.z }); }   // (a crate to find)
        }
        { const V3 c = P(-A + 2.4f, D - 2.4f, roof); roofRooms.insert(roofRooms.end(), { c.x, roof, c.z, n.x, n.z }); }
        { const V3 c = P((l0 + l1) / 2, c0 + 0.15f + (lD - 0.15f) / 2, 0); std::vector<float> L = { c.x, c.z, n.x, n.z, (lD - 0.15f) / 2, 0 }; for (int k = 0; k <= N && L.size() < 18; k++) if (open(k)) { L.push_back(fy + k * TW_F); L[5] += 1; } L.resize(18, 0); lifts.insert(lifts.end(), L.begin(), L.end()); }
        walkUps.insert(walkUps.end(), { O.x, O.z, fy, -n.x, -n.z, A, D, (float)N }); return true;
    }
    void towersBuild(std::vector<BOut>& outs, std::vector<BOut>& furn) {   // the plain blocks nearest the road, well apart, a few to a town
        if (g_interiors.empty() || !def || def->deco != 0 || getenv("FCF_NO_TOWERS")) return; const InteriorTpl* tp = nullptr; for (const InteriorTpl& q : g_interiors) if (q.kind == "lobby") { tp = &q; break; } if (!tp) return;
        std::vector<std::pair<float, int>> order; const TS& s0 = ts[0];
        for (int k = 0; k < (int)outs.size(); k++) { const BOut& o = outs[k]; if (o.boxes.empty() || o.kinds[B_SHED] || o.kinds[B_ROUND] || o.kinds[B_PODIUM]) continue; const Box& b = o.boxes[0]; order.push_back({ hypotf(b.cx - s0.x, b.cz - s0.z), k }); }
        std::stable_sort(order.begin(), order.end()); int made = 0;
        for (auto& q : order) { if (made >= 4) break; const Box b = outs[q.second].boxes[0]; bool far = true; for (size_t i = 0; i + 7 < walkUps.size(); i += 8) if (hypotf(walkUps[i] - b.cx, walkUps[i + 1] - b.cz) < 130) far = false; if (far && towerBuild(outs[q.second], q.second < (int)furn.size() ? &furn[q.second] : nullptr, outs, q.second, tp)) made++; }
    }
