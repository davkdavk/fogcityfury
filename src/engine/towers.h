    // towers.h - 6.2 towers you can go up (the user: "bigger buildings with stairs and lifts in them ... some buildings that you
    // can see in but not get in and others that you can get into some floors and find stuff, get to vantage points"). Part of
    // struct World (world.h includes it after walkInsBuild).
    //
    // A few of the town's plain blocks are taken down and built again with real floors: a lobby on the street, stairs in a well
    // at the back, a lift beside them, and up on the roof a hut they come out of. Behind the glass every floor is real and
    // furnished, and every one can be walked into: offices and floors being fitted out open off the stairs (a crate to find on
    // each: roofRooms), floors of flats behind a glass front with a door. An open floor above the first has bays with no glass,
    // to look and shoot out of. In the tower's own frame: s across the front, d in from the street, y up.
    // Every solid piece is under 3 m high: the battle royale takes a taller box for a building and lays crates round it.
    std::vector<float> walkUps;   // x, z of the front door, the floor there, the way in x z, half width, depth, storeys: 8 each
    std::vector<float> lifts;    // the lift's middle x z, the way out of it x z, half size, how many stops, the lowest: 7 each
    static constexpr float TW_F = 4.0f, TW_C = 3.65f, TW_CORE = 5.8f;   // (a storey; its clear height; how deep the stairs and the lift are, at the back. The user: "they need to be bigger. its cramped in there for that size human": they were 3.25, 2.95 and 4.6. The shaders know the storey too: shaders.h indoorK)
    // 6.1 a tower is a plan (Tower) and what is made from it: its solids and rooms, for every tower when the town is built; the
    // picture of its inside only while you are near it (scene.h towersStream), and further off a shell with the town's painted
    // windows, like its neighbours' (the user: "We need to get clever about culling and maybe streaming")
    struct Tower { V3 O, n, a, lc; float ca, A, D, fy, front, lo; int f, N, look, shop; uint32_t seed; float in[2]; int up[2]; };   // (look: LK_; shop: a shop on the street. in, up: a stepped one is this much narrower from this storey, twice at most, its back wall straight up)
    std::vector<Tower> twrs; std::vector<float> towerSpots, towerStock;   // (spots: a place for a crate, x y z, facing x z, which tower: 6 each. stock: its physics crates and drums, kind x y z yaw, which: 6 each)
    enum { LK_PLAIN, LK_FLATS, LK_GLASS, LK_DECO, LK_HOME };   // (6.1 each kind of building keeps its look: a plain block; flats with balconies; an office of glass; Midnight Mile's art deco, fins and neon; Hilltop's painted houses, gables on the street)
    static float towerIn(const Tower& t, int k) { return k >= t.up[1] ? t.in[1] : k >= t.up[0] ? t.in[0] : 0.0f; }
    enum { TW_DATA, TW_NEAR, TW_FAR };   // (towerMake: solids, doors, rooms; the picture of it all; the shell)
    bool onStreet(float x, float z, float pad) const { if (!cityGround(x, z) || inKeyLot(x, z)) return false; const float rd = RD(x, z), al = std::min(alleyDist(x), alleyDist(z)); return (rd > LANE1 && al < 3.9f + pad) || (rd > FRONT0 && rd <= LANE1 && al < 3.9f + pad && sideStreet(x, z)) || fabsf(rd - 0.5f * (LANE0 + LANE1)) < 2.9f + pad; }
    bool towerPlan(const BOut& bo, const std::vector<BOut>& outs, int self, Tower& T) const {
        int bi = -1; float top0 = -1e9f; for (int i = 0; i < (int)bo.boxes.size(); i++) if (bo.boxes[i].hx * bo.boxes[i].hz > 36 && bo.boxes[i].top > top0) { top0 = bo.boxes[i].top; bi = i; }
        const bool row = bo.style == ST_VICTORIAN && !bo.lots.empty(); if (row) { for (const Box& q : bo.boxes) top0 = std::max(top0, q.top); bi = 0; }   // (a row of houses: the whole plot, not one narrow house)
        if (bi < 0) return false; int gi = row ? 0 : -1; float ga = 0; for (int i = 0; i < (int)bo.boxes.size(); i++) { const Box& q = bo.boxes[i]; if (q.y0 < H(q.cx, q.cz) + 0.6f && q.hx * q.hz > ga) { ga = q.hx * q.hz; gi = i; } } if (gi < 0) return false;
        Box b = bo.boxes[gi]; if (row) { const Lot& l = bo.lots[0]; b.cx = l.x; b.cz = l.z; b.hx = l.hx; b.hz = l.hz; b.ca = l.ang; }
        if (std::min(b.hx, b.hz) < 5.0f || std::max(b.hx, b.hz) > 16.0f || top0 - H(b.cx, b.cz) < 7) return false;
        const float bc = cosf(b.ca), bs = sinf(b.ca); const V3 ax(bc, 0, -bs), az(bs, 0, bc); V3 ctr(b.cx, 0, b.cz);
        // the front: the face nearest the road with level ground before it
        int f = -1; float bd = 1e9f; for (int q = 0; q < 4; q++) { V3 n = q == 0 ? ax : q == 1 ? ax * -1 : q == 2 ? az : az * -1, a(-n.z, 0, n.x), O = ctr + n * (q < 2 ? b.hx : b.hz); const float rd = RD(O.x + n.x * 3, O.z + n.z * 3), g0 = H(O.x + n.x * 2, O.z + n.z * 2); bool ok = g0 > 0.5f;
            std::vector<const Box*> nb; boxesNear(outs, O.x, O.z, 5.0f, self, nb);
            for (float d = 0.3f; d <= 3.4f && ok; d += 0.6f) for (float s = -1.6f; s <= 1.61f && ok; s += 0.4f) { V3 p = O + n * d + a * s; if (fabsf(H(p.x, p.z) - g0) > 0.5f) ok = false; for (const Box* o : nb) if (inBox(*o, p.x, p.z, g0 + 1, 0.3f)) ok = false; }
            if (ok && rd < bd) { bd = rd; f = q; } }
        if (f < 0) return false; const V3 n = f == 0 ? ax : f == 1 ? ax * -1 : f == 2 ? az : az * -1, a(-n.z, 0, n.x); float A = f < 2 ? b.hz : b.hx, D = 2 * (f < 2 ? b.hx : b.hz); V3 O = ctr + n * (D * 0.5f);
        // 6.1 (the user: "they need to be bigger") more ground than the old block had, back and to the sides, as far as its
        // neighbours, the road and the lie of the land let it; a plot that can't be made roomy is left as it was
        { std::vector<const Box*> nb; boxesNear(outs, ctr.x, ctr.z, 32, self, nb); const float g0 = H(O.x, O.z);
          auto freeAt = [&](V3 p) { const float h = H(p.x, p.z); if (h < 0.5f || fabsf(h - g0) > 2.2f || RD(p.x, p.z) < ROADW + 2.5f || CRD(p.x, p.z) < ROADW + 2.5f || HW(p.x, p.z) < 0.5f) return false; if (excluded(p.x, p.z, 3)) return false;
              if (onStreet(p.x, p.z, 0.2f)) return false;   // (not over a backstreet, a side street or the service lane)
              for (const Box* o : nb) if (inBox(*o, p.x, p.z, o->y0 + 0.1f, 4.0f)) return false; return true; };
          float sl = -A, sr = A; bool go[3] = { true, true, true }; for (int it = 0; it < 90 && (go[0] || go[1] || go[2]); it++) { const int w = it % 3; if (!go[w]) continue; const float st = 0.5f;
              if (w == 0) { bool ok = D < 25; for (float s = sl; s <= sr + 0.01f && ok; s += 0.8f) ok = freeAt(O + a * s - n * (D + st)); if (ok) D += st; else go[0] = false; }
              else { const float e = w == 1 ? sr + st : sl - st; bool ok = sr - sl < 25.0f; for (float d = 0; d <= D + 0.01f && ok; d += 0.8f) ok = freeAt(O + a * e - n * d); if (ok) (w == 1 ? sr : sl) = e; else go[w] = false; } }
          A = (sr - sl) / 2; O = O + a * ((sl + sr) / 2); ctr = O - n * (D * 0.5f); if (A < 6.5f || D < 14.0f) return false;
          for (float u = 0; u <= 1.001f; u += 0.05f) for (float v = -1; v <= 1.001f; v += 0.05f) { const V3 p = O + a * (v * A) - n * (u * D); if (onStreet(p.x, p.z, 0)) return false; }   // (the block that stood here kept off it; so must this)
          for (float d = 0.3f; d <= 3.4f; d += 0.6f) for (float s = -1.6f; s <= 1.61f; s += 0.4f) { const V3 p = O + n * d + a * s; if (fabsf(H(p.x, p.z) - H(O.x + n.x * 2, O.z + n.z * 2)) > 0.5f) return false; for (const Box* o : nb) if (inBox(*o, p.x, p.z, g0 + 1, 0.3f)) return false; } }
        float hi = -1e9f, lo = 1e9f; for (float s = -A; s <= A; s += 0.5f) for (float d = 0; d <= D; d += 0.5f) { V3 p = O + a * s - n * d; const float h = H(p.x, p.z); hi = std::max(hi, h); lo = std::min(lo, h); }
        const float front = H(O.x + n.x, O.z + n.z), fy = hi + 0.06f; if (hi - lo > 4.5f || fy - front > 1.9f) return false; if (fy - front > 0.35f && RD(O.x + n.x * 3.2f, O.z + n.z * 3.2f) < ROADW + 0.4f) return false;   // (steps up to the door, off the road)
        T.O = O; T.n = n; T.a = a; T.lc = bo.lots.empty() ? V3(0.5f, 0.45f, 0.4f) : bo.lots[0].col; T.ca = b.ca; T.A = A; T.D = D; T.fy = fy; T.front = front; T.lo = lo; T.f = f; T.look = bo.style == ST_DECO ? LK_DECO : bo.style == ST_VICTORIAN ? LK_HOME : bo.kinds[B_FLATS] > 0 ? LK_FLATS : bo.kinds[B_GLASS] > 0 || bo.kinds[B_ROUND] > 0 ? LK_GLASS : LK_PLAIN;
        T.shop = T.look != LK_HOME && (bo.shops > 0 || (bo.style == ST_DECO && ((uint32_t)(int)(b.cx * 13 + b.cz * 7) * 2654435761u >> 20) % 3 != 0));
        T.N = std::max(2, std::min(30, (int)roundf((top0 - fy) / TW_F))); T.seed = (uint32_t)(int)(b.cx * 13 + b.cz * 7) * 2654435761u + 77u;
        // the steps: a setback's, a podium's three broad floors, the art deco's; never so narrow that the stairs and a room don't fit
        T.up[0] = T.up[1] = 999; T.in[0] = T.in[1] = 0; const float most = std::min(3.6f, std::min(A - 6.6f, D - 14.2f));
        if (most > 1.2f && T.N >= 4) { if (bo.kinds[B_PODIUM] > 0) { T.up[0] = 3; T.in[0] = most; T.up[1] = 999; T.in[1] = most; } else if (bo.kinds[B_SETBACK] > 0 || T.look == LK_DECO) { T.up[0] = std::max(2, (int)roundf(T.N * 0.55f)); T.in[0] = most * 0.5f; T.up[1] = std::max(T.up[0] + 1, (int)roundf(T.N * 0.8f)); T.in[1] = T.N >= 6 ? most : most * 0.5f; } }
        return true;
    }
    static const InteriorTpl* towerTpl() { for (const InteriorTpl& q : g_interiors) if (q.kind == "lobby") return &q; return nullptr; }
    void towerMake(const Tower& T, BOut& bo, int mode, int which) const {
        const InteriorTpl* tp = towerTpl(); if (!tp) return; const bool far = mode == TW_FAR, data = mode == TW_DATA;
        const V3 O = T.O, n = T.n, a = T.a; const int f = T.f, N = T.N; float A = T.A, D = T.D, din = 0;   // (6.1 these three go by the storey: a step in moves the front and the sides, all that is on the floor with them; the back wall and the stairs stay)
        static const V3 STONE[5] = { {0.86f,0.80f,0.66f},{0.78f,0.66f,0.50f},{0.24f,0.36f,0.38f},{0.22f,0.22f,0.26f},{0.50f,0.20f,0.24f} }, NEONC[4] = { {1.0f,0.15f,0.6f},{0.1f,0.9f,1.0f},{1.0f,0.7f,0.1f},{0.6f,0.3f,1.0f} }, PASTEL[8] = { {0.74f,0.86f,0.78f},{0.84f,0.76f,0.88f},{0.95f,0.87f,0.58f},{0.94f,0.68f,0.60f},{0.62f,0.78f,0.92f},{0.92f,0.64f,0.72f},{0.78f,0.89f,0.66f},{0.97f,0.93f,0.84f} };
        const bool deco = T.look == LK_DECO, home = T.look == LK_HOME, glassy = T.look == LK_GLASS; const uint32_t sd = T.seed >> 8; const V3 neon = NEONC[(sd >> 5) % 4], gold(0.85f, 0.66f, 0.25f), trim(0.96f, 0.95f, 0.91f);
        const V3 lc = deco ? STONE[sd % 5] : home ? PASTEL[sd % 8] : glassy ? V3(0.22f, 0.30f, 0.38f) : T.lc, wc = lc; const float fy = T.fy, front = T.front, lo = T.lo; const V3 ctr = O - n * (D * 0.5f); struct { float ca; } b = { T.ca }; const float roof = fy + N * TW_F;
        auto kit = [&](const char* n) { auto it = g_kit.find(n); return it == g_kit.end() ? 3.0f : it->second; };
        const InteriorTpl* hall = tp; for (const InteriorTpl& q : g_interiors) if (q.kind == "hall") { hall = &q; break; } const float concM = hall->floorMat, woodM = kit("wood"), darkM = kit("darkwood"), steelM = kit("steel"), blackM = kit("black"), fabM = kit("fabric_grey"), tealM = kit("fabric_teal"), leafM = kit("leaves"), lamM = kit("laminate"), goodsM = kit("goods"); const V3 W1(1, 1, 1);
        MB& M = LITE ? bo.fac : bo.shop; Rng r; r.s = T.seed; r.f();
        auto P = [&](float s, float d, float y) { V3 p = O + a * s - n * (d + din); p.y = y; return p; };
        auto quad = [&](MB& m, V3 p0, V3 p1, V3 p2, V3 p3, V3 c, float mat, float u, float v, V3 toward) { if (data) return; V3 nn = norm(::cross(p1 - p0, p3 - p0)); if (dot(nn, toward - p0) < 0) { std::swap(p1, p3); std::swap(u, v); nn = nn * -1; }
            const unsigned q = (unsigned)m.v.size(); const V3 pp[4] = { p0, p1, p2, p3 }; const float uu[4] = { 0, u, u, 0 }, vv[4] = { 0, 0, v, v }; for (int i = 0; i < 4; i++) { Vtx x; x.px = pp[i].x; x.py = pp[i].y; x.pz = pp[i].z; x.nx = nn.x; x.ny = nn.y; x.nz = nn.z; x.r = c.x; x.g = c.y; x.b = c.z; x.u = uu[i]; x.v = vv[i]; x.mat = mat; m.v.push_back(x); } for (unsigned i : { 0u, 1u, 2u, 0u, 2u, 3u }) m.idx.push_back(q + i); };
        auto block = [&](float s0, float s1, float d0, float d1, float y0, float y1, V3 c, float mat = 3) {   // six sides, drawn
            if (data) return;
            const V3 m = P((s0 + s1) / 2, (d0 + d1) / 2, (y0 + y1) / 2), S = a * 99, DD = n * -99, U(0, 99, 0); const float ws = s1 - s0, wd = d1 - d0, h = y1 - y0;
            quad(M, P(s0, d0, y0), P(s1, d0, y0), P(s1, d0, y1), P(s0, d0, y1), c, mat, ws, h, m - DD); quad(M, P(s0, d1, y0), P(s1, d1, y0), P(s1, d1, y1), P(s0, d1, y1), c, mat, ws, h, m + DD);
            quad(M, P(s0, d0, y0), P(s0, d1, y0), P(s0, d1, y1), P(s0, d0, y1), c, mat, wd, h, m - S); quad(M, P(s1, d0, y0), P(s1, d1, y0), P(s1, d1, y1), P(s1, d0, y1), c, mat, wd, h, m + S);
            quad(M, P(s0, d0, y1), P(s1, d0, y1), P(s1, d1, y1), P(s0, d1, y1), c, mat, ws, wd, m + U); quad(M, P(s0, d0, y0), P(s1, d0, y0), P(s1, d1, y0), P(s0, d1, y0), c * 0.8f, mat, ws, wd, m - U); };
        auto solid = [&](float s0, float s1, float d0, float d1, float y0, float y1) { if (!data || s1 - s0 < 0.02f || d1 - d0 < 0.02f) return; const float yTop = y1; if (y1 - y0 > 2.9f) y1 = y0 + (y1 - y0) / 2;   // (the lower half; the upper goes on below)
            const V3 c = P((s0 + s1) / 2, (d0 + d1) / 2, 0); const float ha = (s1 - s0) / 2, hd = (d1 - d0) / 2; bo.boxes.push_back({ c.x, c.z, f < 2 ? hd : ha, f < 2 ? ha : hd, b.ca, 0, y0, y1 }); if (yTop > y1 + 0.01f) bo.boxes.push_back({ c.x, c.z, f < 2 ? hd : ha, f < 2 ? ha : hd, b.ca, 0, y1, yTop }); };
        auto both = [&](float s0, float s1, float d0, float d1, float y0, float y1, V3 c, float mat = 3) { block(s0, s1, d0, d1, y0, y1, c, mat); solid(s0, s1, d0, d1, y0, y1); };
        auto pane = [&](float s0, float s1, float d0, float d1, float y0, float y1) { const V3 tint(0.75f, 0.85f, 0.9f); const V3 m = P((s0 + s1) / 2, (d0 + d1) / 2, y0); const bool across = s1 - s0 > d1 - d0; const float dm = (d0 + d1) / 2, sm = (s0 + s1) / 2;
            for (int k = -1; k <= 1; k += 2) { const V3 t = m + (across ? n : a) * (9.0f * k); if (across) quad(bo.glass, P(s0, dm, y0), P(s1, dm, y0), P(s1, dm, y1), P(s0, dm, y1), tint, 7, 1, 1, t); else quad(bo.glass, P(sm, d0, y0), P(sm, d1, y0), P(sm, d1, y1), P(sm, d0, y1), tint, 7, 1, 1, t); }
            solid(s0, s1, d0, d1, y0, y1); };
        const float t = 0.3f, dwN = 1.6f; bo.facX = ctr.x; bo.facZ = ctr.z;
        auto bar = [&](V3 p, V3 q, float h, V3 c, float mat) { const V3 e = norm(q - p), sd = norm(::cross(e, V3(0, 1, 0))) * h, u = norm(::cross(sd, e)) * h, m = (p + q) * 0.5f; quad(M, p + sd + u, q + sd + u, q - sd + u, p - sd + u, c, mat, 1, 1, m + u * 99); quad(M, p + sd - u, q + sd - u, q - sd - u, p - sd - u, c, mat, 1, 1, m - u * 99); quad(M, p + sd + u, q + sd + u, q + sd - u, p + sd - u, c, mat, 1, 1, m + sd * 99); quad(M, p - sd + u, q - sd + u, q - sd - u, p - sd - u, c, mat, 1, 1, m - sd * 99); };
        // the core, against the back wall: the stair well (two flights and a half landing), a wall, the lift
        float c0 = D - TW_CORE; const float w0 = -5.0f, w1 = -0.6f, l0 = 0.0f, l1 = 3.0f, lD = 3.0f; const V3 conc(0.95f, 0.95f, 0.93f), paint(1.0f, 0.97f, 0.92f), steel(0.85f, 0.87f, 0.9f), frame(0.6f, 0.6f, 0.62f), stone = deco ? lc * 0.85f : home ? trim * 0.92f : glassy ? V3(0.40f, 0.42f, 0.45f) : V3(0.72f, 0.70f, 0.67f) * 0.75f + lc * 0.25f;
        auto step = [&](int k) { const float q = towerIn(T, k); din = q; A = T.A - q; D = T.D - q; c0 = D - TW_CORE; };   // (the frame, for storey k)
        const int nh = T.A > 7.4f ? 3 : 2;   // (a row of painted houses: how many)
        const int hnb = std::max(3, (int)roundf(2 * T.A / 3.4f)) | 1; auto hEdge = [&](int h) { return -T.A + 2 * T.A * (int)roundf((float)hnb * h / nh) / hnb; };   // (where each starts: at a pier between two windows)
        auto hOf = [&](float s) { int h = nh - 1; while (h > 0 && s < hEdge(h)) h--; return h; };
        auto flat = [&](int k) { return k > 0 && k < N && k % 2 == 1; };   // (a floor of flats, behind its own glass front and door)
        // the core's walls run on through the floors (the user: "theres gaps in the walls from a floor layer"): drawn to the next floor, solid to the ceiling
        block(-A - 0.06f, A + 0.06f, -0.06f, D + 0.06f, lo - 1.5f, fy + 0.02f - 0.04f, stone * 0.8f, concM); solid(-A, A, 0, D, std::max(lo - 1.5f, fy - 2.9f), fy);   // its base
        if (fy - front > 0.12f) {   // steps up to the door, as many as the slope asks for; walked on as a ramp
            const int ns = std::max(1, (int)ceilf((fy - front) / 0.19f)); const float rs = (fy - front) / ns, w = dwN + 0.4f; for (int i = 0; i < ns; i++) block(-w, w, -(i + 1) * 0.3f, -i * 0.3f, front - 0.8f, fy - i * rs - 0.01f, conc, concM);
            const V3 q[4] = { P(-w, -ns * 0.3f - 0.25f, front - 0.05f), P(w, -ns * 0.3f - 0.25f, front - 0.05f), P(w, 0.05f, fy), P(-w, 0.05f, fy) }; if (data) for (int i : { 0, 1, 2, 0, 2, 3 }) bo.col.push_back(q[i]);
            if (ns > 3) for (float e : { -w, w }) bar(P(e, -ns * 0.3f, front + 0.9f), P(e, 0, fy + 0.9f), 0.025f, frame, blackM); }
        for (int k = 0; k <= N; k++) { const float y = fy + k * TW_F; const bool isRoof = k == N, steps = k > 0 && towerIn(T, k) > towerIn(T, k - 1) + 0.01f, bare = !isRoof && k >= 2 && k % 4 == 2;   // (bare: a floor being fitted out: boards and stacks of blocks)
            // the slab under this storey, round the well and the shaft
            if (k > 0) step(k - 1);   // (it covers the storey under it: where that is wider, a terrace)
            if (far && !isRoof && !steps) { }
            else if (k > 0) { const float y0 = y - (TW_F - TW_C); auto slab = [&](float s0, float s1, float d0, float d1) { solid(s0, s1, d0, d1, y0, y); const V3 up = P(0, D / 2, y + 50), dn = P(0, D / 2, y - 50);
                    quad(M, P(s0, d0, y), P(s1, d0, y), P(s1, d1, y), P(s0, d1, y), isRoof || steps ? V3(0.55f, 0.55f, 0.56f) : bare ? conc : k % 4 == 1 ? V3(0.95f, 0.85f, 0.72f) : V3(0.62f, 0.66f, 0.74f), isRoof || steps || bare ? concM : k % 4 == 1 ? woodM : fabM, s1 - s0, d1 - d0, up);
                    quad(M, P(s0, d0, y0), P(s1, d0, y0), P(s1, d1, y0), P(s0, d1, y0), V3(1, 1, 1), tp->ceilMat, (s1 - s0) / 2, (d1 - d0) / 2, dn); };
                slab(-A, A, 0, c0); slab(-A, w0, c0, D); slab(w1, l0, c0, D); slab(l0, l1, c0 + lD, D); slab(l1, A, c0, D);
                quad(M, P(w0, c0, y0), P(w1, c0, y0), P(w1, c0, y), P(w0, c0, y), conc, concM, 3, 0.3f, P(0, D, y)); }
            else quad(M, P(-A, 0, y), P(A, 0, y), P(A, D, y), P(-A, D, y), V3(1, 1, 1), tp->floorMat, 2 * A, D, P(0, D / 2, y + 9));
            // the edge of a roof or a terrace: a parapet, waist high, its cornice; and what the kind of building has there
            auto edge = [&]() { const V3 pc = stone; both(-A, A, 0, 0.3f, y, y + 1.0f, pc, concM); both(-A, -A + 0.3f, 0.3f, D, y, y + 1.0f, pc, concM); both(A - 0.3f, A, 0.3f, D, y, y + 1.0f, pc, concM);
                if (!glassy) for (float e : { 0.38f, 0.2f }) { const float q0 = e > 0.3f ? -0.32f : -0.62f, q1 = e > 0.3f ? 0.0f : -0.32f; block(-A - e, A + e, -e, 0.0f, y + q0, y + q1, stone, concM); if (isRoof) block(-A - e, A + e, D, D + e, y + q0, y + q1, stone, concM); block(-A - e, -A, 0, D, y + q0, y + q1, stone, concM); block(A, A + e, 0, D, y + q0, y + q1, stone, concM); }   // (a cornice, in two steps)
                if (deco) { const float e = 0.42f; block(-A - e, A + e, -e, 0, y + 0.02f, y + 0.2f, neon, 6); block(-A - e, -A, 0, D, y + 0.02f, y + 0.2f, neon, 6); block(A, A + e, 0, D, y + 0.02f, y + 0.2f, neon, 6); for (float q : { -A - 0.9f, A + 0.9f }) { const V3 L = P(q, D * 0.5f, y); bo.light(L.x, y, L.z, neon); } const V3 L = P(0, -0.9f, y); bo.light(L.x, y, L.z, neon); }   // (neon round every step)
                if (home && isRoof) for (int h = 0; h < nh; h++) {   // the houses' gables, standing up along the street
                    const V3 c = PASTEL[(sd + h * 3) % 8]; const float g0 = hEdge(h) + 0.1f, g1 = hEdge(h + 1) - 0.1f, gm = (g0 + g1) / 2, pk = y + 1.0f + (g1 - g0) * 0.42f; for (float q : { -0.02f, 0.32f }) quad(M, P(g0, q, y + 0.98f), P(g1, q, y + 0.98f), P(gm, q, pk), P(gm, q, pk), c, 3, 1, 1, P(gm, q < 0 ? -99.0f : 99.0f, y));
                    for (float q : { g0 - 0.12f, g1 + 0.12f }) { quad(M, P(q, -0.3f, y + 0.92f), P(gm, -0.3f, pk + 0.12f), P(gm, 0.6f, pk + 0.12f), P(q, 0.6f, y + 0.92f), V3(0.22f, 0.22f, 0.27f), 3, 1, 1, P(gm, 0, y + 99)); quad(M, P(q, -0.3f, y + 0.72f), P(gm, -0.3f, pk - 0.08f), P(gm, -0.3f, pk + 0.12f), P(q, -0.3f, y + 0.92f), trim, 3, 1, 1, P(gm, -99, y)); } solid(gm - (g1 - g0) * 0.25f, gm + (g1 - g0) * 0.25f, 0, 0.3f, y + 1.0f, (y + pk) * 0.5f + 0.6f); } };
            if (steps) edge();
            step(k);
            const float cy = isRoof ? y + 2.85f : y + TW_C;
            // the core's walls on this storey (on the roof: the hut they come out of)
            const float cw = isRoof ? cy : y + TW_F, dh = 2.4f; auto core1 = [&](float s0, float s1, float d0, float d1, float ya, V3 c, float mat) { block(s0, s1, d0, d1, ya, cw, c, mat); solid(s0, s1, d0, d1, ya, cy); };
            if (!far || isRoof) {
            core1(w0 - 0.2f, w0, c0, D - t, y, paint, tp->wallMat); core1(w1, l0, c0, D - t, y, paint, tp->wallMat); core1(l1, l1 + 0.2f, c0, D - t, y, paint, tp->wallMat); core1(l0, l1, c0 + lD, c0 + lD + 0.2f, y, paint, tp->wallMat);
            core1(l0, l0 + 0.4f, c0, c0 + 0.15f, y, steel, steelM); core1(l1 - 0.4f, l1, c0, c0 + 0.15f, y, steel, steelM); core1(l0 + 0.4f, l1 - 0.4f, c0, c0 + 0.15f, y + dh, steel, steelM); }
            if (!isRoof && !far) quad(M, P(w0, D - t - 0.004f, y), P(w1, D - t - 0.004f, y), P(w1, D - t - 0.004f, cw), P(w0, D - t - 0.004f, cw), paint, tp->wallMat, (w1 - w0) / 2, (cw - y) / 2, P(0, 0, y));   // (the well's back wall)
            if (isRoof) { block(w0 - 0.35f, l1 + 0.35f, c0 - 0.35f, D, cy, cy + 0.18f, conc, concM); solid(w0 - 0.35f, l1 + 0.35f, c0 - 0.35f, D, cy, cy + 0.18f); both(w0 - 0.2f, l1 + 0.2f, D - t, D, y, cy, paint, tp->wallMat);
                block(w0, w1, c0 - 0.03f, c0 + 0.02f, y + 2.25f, y + 2.4f, V3(1.0f, 0.62f, 0.15f), 6); bo.light(P(-2.8f, c0 - 0.6f, y + 2.2f).x, y + 2.2f, P(-2.8f, c0 - 0.6f, 0).z, V3(1.0f, 0.62f, 0.2f)); }
            // the stairs up from this storey: a flight in, a half landing, a flight back
            if (!isRoof && !far) { const float mid = (w0 + w1) / 2, rise = TW_F / 20, run = 0.36f, land = c0 + 10 * run;
                for (int i = 0; i < 10; i++) { const float ya = y + (i + 1) * rise, yb = y + (i + 11) * rise; block(w0, mid - 0.05f, c0 + i * run, c0 + (i + 1) * run, ya - 0.3f, ya, conc, concM); solid(w0, mid - 0.05f, c0 + i * run, c0 + (i + 1) * run, ya - 0.42f, ya - rise - 0.02f); block(mid + 0.05f, w1, land - (i + 1) * run, land - i * run, yb - 0.3f, yb, conc, concM); solid(mid + 0.05f, w1, land - (i + 1) * run, land - i * run, yb - 0.42f, yb - rise - 0.02f);
                    block(w0, mid - 0.05f, c0 + i * run - 0.012f, c0 + i * run + 0.03f, ya - 0.035f, ya + 0.004f, V3(0.9f, 0.7f, 0.15f), 3); block(mid + 0.05f, w1, land - i * run - 0.03f, land - i * run + 0.012f, yb - 0.035f, yb + 0.004f, V3(0.9f, 0.7f, 0.15f), 3); }   // (a yellow nosing on each)
                {   // (the user: "the camera shakes like crazy going up the stairs") walked on as a slope along the steps' noses, not eight little
                    // jumps: the steps themselves are drawn, and solid just under it
                    auto slope = [&](float s0, float s1, float da, float ya, float db, float yb) { const V3 q[4] = { P(s0, da, ya), P(s1, da, ya), P(s1, db, yb), P(s0, db, yb) }; for (int i : { 0, 1, 2, 0, 2, 3 }) bo.col.push_back(q[i]); };
                    slope(w0, mid - 0.05f, c0 - 0.5f * run, y, land, y + 10 * rise); slope(mid + 0.05f, w1, land + 0.5f * run, y + 10 * rise, c0, y + TW_F); }
                both(w0, w1, land, D - t, y + 10 * rise - 0.25f, y + 10 * rise, conc, concM);
                const V3 rl(0.75f, 0.2f, 0.15f); const float hr = 0.95f; bar(P(mid - 0.05f, c0, y + hr), P(mid - 0.05f, land, y + 10 * rise + hr), 0.025f, rl, 3); bar(P(mid + 0.05f, land, y + 10 * rise + hr), P(mid + 0.05f, c0, y + TW_F + hr), 0.025f, rl, 3); bar(P(mid - 0.05f, land, y + 10 * rise + hr), P(mid + 0.05f, land, y + 10 * rise + hr), 0.025f, rl, 3);
                for (int i = 0; i <= 10; i += 2) { bar(P(mid - 0.05f, c0 + i * run, y + i * rise), P(mid - 0.05f, c0 + i * run, y + i * rise + hr), 0.015f, steel, steelM); if (i) bar(P(mid + 0.05f, land - i * run, y + (10 + i) * rise), P(mid + 0.05f, land - i * run, y + (10 + i) * rise + hr), 0.015f, steel, steelM); }
                { block((w0 + w1) / 2 - 0.5f, (w0 + w1) / 2 + 0.5f, D - t - 0.03f, D - t, y + 10 * rise + 2.1f, y + 10 * rise + 2.22f, V3(1.0f, 0.97f, 0.9f), 6); const V3 L = P((w0 + w1) / 2, D - t - 0.5f, y + 10 * rise + 2.0f); bo.light(L.x, L.y, L.z, V3(0.8f, 0.8f, 0.75f)); }   // (a lamp on each half landing)
            }
            if (isRoof) {   // its parapet, waist high: cover all round
                const V3 pc = stone; edge(); both(-A + 0.3f, w0 - 0.2f, D - 0.3f, D, y, y + 1.0f, pc, concM); both(l1 + 0.2f, A - 0.3f, D - 0.3f, D, y, y + 1.0f, pc, concM);
                if (deco) { const float m = (w0 + l1) / 2, e = c0 + 2.6f; for (int q = 0; q < 3; q++) { const float r0 = 2.6f - q * 0.8f; block(m - r0, m + r0, e - r0 * 0.7f, e + r0 * 0.7f, cy + 0.18f + q * 1.3f, cy + 0.18f + (q + 1) * 1.3f, q == 2 ? gold : lc * 1.08f, 3); } if (N >= 8) block(m - 0.12f, m + 0.12f, e - 0.12f, e + 0.12f, cy + 4.0f, cy + 5.0f + N * 0.55f, gold, 3); }   // (the stepped crown over the stairs, and a spire)
                both(A - 3.0f, A - 1.4f, 2.0f, 3.6f, y + 0.12f, y + 1.3f, steel, steelM); block(A - 2.8f, A - 1.6f, 1.98f, 3.62f, y + 0.5f, y + 1.1f, V3(0.25f, 0.25f, 0.27f), blackM); both(-A + 1.4f, -A + 2.4f, 3.5f, 5.5f, y + 0.12f, y + 1.1f, steel, steelM); block(-A + 1.38f, -A + 2.42f, 3.8f, 5.2f, y + 0.4f, y + 0.9f, V3(0.25f, 0.25f, 0.27f), blackM);
                  // (its plant: something to get behind)
                break; }
            // outside. The town's walls are a shader's (material 2: brick, stone, boards; stains, ivy, a frame and sill round each
            // window) on a grid, 3.4 m of its u to a bay and 3.3 m of its v to a storey, the window 0.2 to 0.8 across and 0.28 to
            // 0.82 up. The real openings are cut just there, so a tower stands in the street like its neighbours. The ground
            // floor is stone, with wide glass
            auto side = [&](int w) {   // 0 front, 1 back, 2 left, 3 right
                const bool ends = w < 2; const float L0 = ends ? -A : 0, L1 = ends ? A : D; int nb = std::max(3, (int)roundf((L1 - L0) / 3.4f)); if (w == 0) nb |= 1; const float bw = (L1 - L0) / nb, yt = y + TW_F;
                auto X = [&](float u, float in, float yy) { return w == 0 ? P(u, in, yy) : w == 1 ? P(u, D - in, yy) : w == 2 ? P(-A + in, u, yy) : P(A - in, u, yy); };   // (u along the side, in from its outer face)
                const V3 far3 = X((L0 + L1) / 2, -99, y), mid = X((L0 + L1) / 2, 99, y);
                auto skin = [&](float u0, float u1, float ya, float yb) {   // the outer face, on the shader's grid
                    if (data || u1 - u0 < 0.01f || yb - ya < 0.01f) return; const V3 sc = home ? PASTEL[(sd + 3 * (w == 0 || w == 1 ? hOf((u0 + u1) / 2) : w == 2 ? 0 : nh - 1)) % 8] : wc; V3 q[4] = { X(u0, 0, ya), X(u1, 0, ya), X(u1, 0, yb), X(u0, 0, yb) }; float U[4] = { u0, u1, u1, u0 }, V[4] = { ya, ya, yb, yb }; V3 nn = norm(::cross(q[1] - q[0], q[3] - q[0])); if (dot(nn, far3 - q[0]) < 0) { std::swap(q[1], q[3]); std::swap(U[1], U[3]); std::swap(V[1], V[3]); nn = nn * -1; }
                    MB& m = bo.mb; const unsigned b0 = (unsigned)m.v.size(); for (int i = 0; i < 4; i++) { Vtx x; x.px = q[i].x; x.py = q[i].y; x.pz = q[i].z; x.nx = nn.x; x.ny = nn.y; x.nz = nn.z; x.r = sc.x; x.g = sc.y; x.b = sc.z; x.u = ((U[i] - L0) / bw * 3.4f + w * 34.0f) * (glassy ? 2.4f : 1.0f); x.v = (V[i] - fy) / TW_F * 3.3f; x.mat = home ? 2.25f : 2; m.v.push_back(x); } for (unsigned i : { 0u, 1u, 2u, 0u, 2u, 3u }) m.idx.push_back(b0 + i); };
                auto flat3 = [&](float u0, float u1, float ya, float yb, V3 c, float mat) { if (u1 - u0 > 0.01f && yb - ya > 0.01f) quad(M, X(u0, 0, ya), X(u1, 0, ya), X(u1, 0, yb), X(u0, 0, yb), c, mat, u1 - u0, yb - ya, far3); };
                auto lining = [&](float u0, float u1, float ya, float yb) { u0 = std::max(u0, L0 + (ends ? 0 : t)); u1 = std::min(u1, L1 - (ends ? 0 : t)); if (u1 - u0 > 0.01f && yb - ya > 0.01f) quad(M, X(u0, t, ya), X(u1, t, ya), X(u1, t, yb), X(u0, t, yb), bare ? conc : paint, bare ? concM : tp->wallMat, (u1 - u0) / 2, (yb - ya) / 2, mid); };
                auto wall = [&](float u0, float u1, float ya, float yb) { const V3 q0 = X(u0, 0, 0); (void)q0; if (w == 0) solid(u0, u1, 0, t, ya, yb); else if (w == 1) solid(u0, u1, D - t, D, ya, yb); else if (w == 2) solid(-A, -A + t, u0, u1, ya, yb); else solid(A - t, A, u0, u1, ya, yb); };
                if (far) {   // (the shell: the town's own painted windows above; stone and dark glass on the street)
                    if (glassy && k > 0) {   // 6.4 (the user: "textures are changing as well as you approach buildings") an office of glass from afar was the town's wall with painted windows, brick and all: now its own frames, and in them the painted room of the shader's window, its middle only
                        const V3 gc = wc * 1.5f + V3(0.10f, 0.10f, 0.10f); flat3(L0, L1, y, yt, gc, 3); for (int j = 0; j < nb; j++) for (int h = 0; h < 2; h++) { const float a0 = L0 + (j + 0.04f + h * 0.465f) * bw, a1 = a0 + 0.455f * bw; const size_t v0 = bo.mb.v.size(); skin(a0, a1, y + 0.5f, y + TW_C - 0.15f); if (bo.mb.v.size() < v0 + 4) continue;
                            float lo2 = 1e9f, hi2 = -1e9f; for (size_t v = v0; v < v0 + 4; v++) { lo2 = std::min(lo2, bo.mb.v[v].u); hi2 = std::max(hi2, bo.mb.v[v].u); } for (size_t v = v0; v < v0 + 4; v++) { Vtx& x = bo.mb.v[v]; x.u = (j + w * 10 + 0.215f + 0.29f * h + 0.28f * (x.u - lo2) / (hi2 - lo2)) * 3.4f; x.v = (k + (x.py < y + 1.0f ? 0.31f : 0.79f)) * 3.3f; x.px += x.nx * 0.03f; x.pz += x.nz * 0.03f; } }
                        return; }
                    if (k > 0 || home) { if (home && ends) for (int j = 0; j < nb; j++) skin(L0 + j * bw, L0 + (j + 1) * bw, y, yt); else skin(L0, L1, y, yt); } else { flat3(L0, L1, y, yt, stone, concM); for (int j = 0; j < nb; j++) { const float g0 = L0 + (j + 0.09f) * bw, g1 = L0 + (j + 0.91f) * bw; quad(M, X(g0, -0.03f, y + 0.45f), X(g1, -0.03f, y + 0.45f), X(g1, -0.03f, y + 3.1f), X(g0, -0.03f, y + 3.1f), V3(0.10f, 0.12f, 0.15f), 3, 1, 1, far3); } }
                    return; }
                for (int j = 0; j < nb; j++) { const float u0 = L0 + j * bw, u1 = u0 + bw; const bool door = w == 0 && k == 0 && j == nb / 2, core = w == 1 && u1 > w0 - 0.2f && u0 < l1 + 0.2f;
                    if (core) { flat3(u0, u1, y, yt, stone, concM); wall(u0, u1, y, cy); if (u1 < w0 || u0 > l1) lining(u0, u1, y, cy); else lining(u0, u1, y, cy); continue; }
                    float g0 = u0 + 0.2f * bw, g1 = u0 + 0.8f * bw, ys = y + 0.28f * TW_F, yh = y + 0.82f * TW_F; if (k == 0 && !home) { g0 = u0 + 0.09f * bw; g1 = u1 - 0.09f * bw; ys = y + 0.45f; yh = y + 3.1f; } else if (glassy) { g0 = u0 + 0.04f * bw; g1 = u1 - 0.04f * bw; ys = y + 0.5f; yh = y + TW_C - 0.15f; } if (door) { ys = y; yh = y + 2.9f; }
                    if (glassy && k > 0) { const V3 gc = wc * 1.5f + V3(0.10f, 0.10f, 0.10f); flat3(u0, g0, y, yt, gc, 3); flat3(g1, u1, y, yt, gc, 3); flat3(g0, g1, y, ys, gc * 0.8f, 3); flat3(g0, g1, yh, yt, gc * 0.8f, 3); }
                    else if (k == 0 && !home) { flat3(u0, g0, y, yt, stone, concM); flat3(g1, u1, y, yt, stone, concM); flat3(g0, g1, y, ys, stone, concM); flat3(g0, g1, yh, yt, stone, concM); } else { skin(u0, g0, y, yt); skin(g1, u1, y, yt); skin(g0, g1, y, ys); skin(g0, g1, yh, yt); }
                    lining(u0, g0, y, cy); lining(g1, u1, y, cy); lining(g0, g1, y, ys); lining(g0, g1, yh, cy); wall(u0, g0, y, cy); wall(g1, u1, y, cy); if (ys > y) wall(g0, g1, y, ys); wall(g0, g1, yh, cy);
                    { const V3 rc = k == 0 ? stone * 0.8f : V3(0.62f, 0.61f, 0.58f); const V3 c = X((g0 + g1) / 2, t / 2, (ys + yh) / 2); const float rm = k == 0 ? concM : 3;   // the opening's own sides
                      quad(M, X(g0, 0, ys), X(g0, t, ys), X(g0, t, yh), X(g0, 0, yh), rc, rm, t, yh - ys, c); quad(M, X(g1, 0, ys), X(g1, t, ys), X(g1, t, yh), X(g1, 0, yh), rc, rm, t, yh - ys, c); quad(M, X(g0, 0, yh), X(g1, 0, yh), X(g1, t, yh), X(g0, t, yh), rc * 0.8f, rm, g1 - g0, t, c); if (!door) quad(M, X(g0, 0, ys), X(g1, 0, ys), X(g1, t, ys), X(g0, t, ys), rc, rm, g1 - g0, t, c); }
                    const float gi = 0.14f; auto rail = [&](float a0, float a1, float ya, float yb) { const float i0 = gi - 0.03f, i1 = gi + 0.03f; if (w == 0) block(a0, a1, i0, i1, ya, yb, frame, blackM); else if (w == 1) block(a0, a1, D - i1, D - i0, ya, yb, frame, blackM); else if (w == 2) block(-A + i0, -A + i1, a0, a1, ya, yb, frame, blackM); else block(A - i1, A - i0, a0, a1, ya, yb, frame, blackM); };
                    if (door) { rail(g0, g0 + 0.08f, ys, yh); rail(g1 - 0.08f, g1, ys, yh); rail(g0, g1, yh - 0.1f, yh); block(g0 - 0.5f, g1 + 0.5f, -1.5f, 0.02f, yh + 0.12f, yh + 0.3f, frame, blackM); block(g0 - 0.4f, g1 + 0.4f, -1.4f, -0.1f, yh + 0.10f, yh + 0.125f, V3(1.0f, 0.95f, 0.85f), 6); const V3 L = P((g0 + g1) / 2, -0.8f, yh); bo.light(L.x, L.y, L.z, V3(1.0f, 0.9f, 0.75f)); continue; }   // (a lit canopy over the door)
                    const bool gone = k > 0 && !flat(k) && (bare || (j + k) % 3 == 1); if (gone && !bare) { rail(g0, g0 + 0.05f, ys, yh); rail(g1 - 0.05f, g1, ys, yh); }
                    if (gone) continue;
                    rail(g0, g0 + 0.05f, ys, yh); rail(g1 - 0.05f, g1, ys, yh); rail(g0, g1, ys, ys + 0.05f); rail(g0, g1, yh - 0.05f, yh); rail((g0 + g1) / 2 - 0.025f, (g0 + g1) / 2 + 0.025f, ys, yh); if (k > 0) rail(g0, g1, y + 2.35f, y + 2.4f);
                    if (w == 0) pane(g0, g1, gi - 0.02f, gi + 0.02f, ys, yh); else if (w == 1) pane(g0, g1, D - gi - 0.02f, D - gi + 0.02f, ys, yh); else if (w == 2) pane(-A + gi - 0.02f, -A + gi + 0.02f, g0, g1, ys, yh); else pane(A - gi - 0.02f, A - gi + 0.02f, g0, g1, ys, yh); }
                if ((k == (home ? 0 : 1) || steps) && w != 1 && !data && !glassy) facadeFace(bo.fac, X(L0, 0, 0), X(L1, 0, 0), ctr, 0, nb * 3.4f, 3.3f / TW_F, fy, y, fy + (k < T.up[0] ? std::min(N, T.up[0]) : k < T.up[1] ? std::min(N, T.up[1]) : N) * TW_F, V3(0.66f, 0.65f, 0.62f));   // (every sill and head standing off the wall)
                if (k == 0 && !home) { const float e = 0.12f; if (w == 0) block(-A - e, A + e, -e, 0, yt - 0.3f, yt, stone, concM); else if (w == 1) block(-A - e, A + e, D, D + e, yt - 0.3f, yt, stone, concM); else if (w == 2) block(-A - e, -A, 0, D, yt - 0.3f, yt, stone, concM); else block(A, A + e, 0, D, yt - 0.3f, yt, stone, concM); } };
            for (int w = 0; w < 4; w++) side(w);
            if (!data && deco && (k == 1 || steps)) {   // fins up the faces, pier by pier, to a little over the edge above
                const float yt = fy + (k < T.up[0] ? std::min(N, T.up[0]) : k < T.up[1] ? std::min(N, T.up[1]) : N) * TW_F + 1.25f; const V3 fc = lc * 1.18f + V3(0.04f, 0.04f, 0.04f);
                const int nb = std::max(3, (int)roundf(2 * A / 3.4f)) | 1, ns = std::max(3, (int)roundf(D / 3.4f)); for (int j = 0; j <= nb; j++) { const float u = -A + 2 * A * j / nb; block(u - 0.2f, u + 0.2f, -0.3f, 0, y, yt, fc, 3); } for (int j = 1; j < ns; j++) { const float u = D * j / ns; block(-A - 0.3f, -A, u - 0.2f, u + 0.2f, y, yt, fc, 3); block(A, A + 0.3f, u - 0.2f, u + 0.2f, y, yt, fc, 3); } }
            if (home && !data) for (int h = 0; h < nh; h++) {   // a bay window to each house, from the first floor up; trim between them
                const V3 c = PASTEL[(sd + h * 3) % 8]; const int nb = std::max(3, (int)roundf(2 * A / 3.4f)) | 1; const float bw = 2 * A / nb; const int j = (int)roundf((float)hnb * h / nh); const float u0 = -A + j * bw + 0.12f * bw, u1 = u0 + 0.76f * bw, ys = y + 0.28f * TW_F, yh = y + 0.82f * TW_F;
                if (h) { const float e = hEdge(h); block(e - 0.12f, e + 0.12f, -0.12f, 0, y, y + TW_F, trim, 3); }
                if (k > 0) { block(u0, u1, -0.62f, 0, ys - 0.55f, ys, c, 3); block(u0 - 0.06f, u1 + 0.06f, -0.7f, 0, ys - 0.1f, ys + 0.02f, trim, 3); block(u0 - 0.06f, u1 + 0.06f, -0.7f, 0, yh, yh + 0.28f, trim, 3); for (float e : { u0, (u0 + u1) / 2 - 0.05f, u1 - 0.1f }) block(e, e + 0.1f, -0.62f, -0.52f, ys, yh, trim, 3); for (float e : { u0, u1 - 0.1f }) block(e, e + 0.1f, -0.1f, 0, ys, yh, trim, 3); if (far) quad(M, P(u0, -0.56f, ys), P(u1, -0.56f, ys), P(u1, -0.56f, yh), P(u0, -0.56f, yh), V3(0.10f, 0.12f, 0.16f), 3, 1, 1, P(0, -99, y)); } }
            if (T.shop && k == 0) {   // a shop: its name in lights over the windows, an awning, more light at night
                const V3 nc = neon * 0.5f, ac = PASTEL[(sd >> 3) % 8] * 0.6f; for (int q = -1; q <= 1; q += 2) { const float e0 = q < 0 ? -A + 0.5f : dwN + 0.6f, e1 = q < 0 ? -dwN - 0.6f : A - 0.5f; if (e1 - e0 < 1) continue; block(e0, e1, -0.12f, 0, y + 3.2f, y + 3.65f, nc, 6);
                    quad(M, P(e0, -0.05f, y + 3.15f), P(e1, -0.05f, y + 3.15f), P(e1, -1.5f, y + 2.7f), P(e0, -1.5f, y + 2.7f), ac, 3, 1, 1, P(0, -1, y + 99)); quad(M, P(e0, -0.05f, y + 3.14f), P(e1, -0.05f, y + 3.14f), P(e1, -1.5f, y + 2.69f), P(e0, -1.5f, y + 2.69f), ac * 0.6f, 3, 1, 1, P(0, -1, y - 99)); quad(M, P(e0, -1.5f, y + 2.7f), P(e1, -1.5f, y + 2.7f), P(e1, -1.5f, y + 2.42f), P(e0, -1.5f, y + 2.42f), ac * 0.85f, 3, 1, 1, P(0, -99, y)); const V3 L = P((e0 + e1) / 2, -1.0f, y); bo.light(L.x, y + 3.2f, L.z, neon * 0.9f); }
                if (deco) { const float e = A * 0.55f; block(e - 0.16f, e + 0.16f, -1.7f, -0.1f, y + 4.3f, y + 10.6f, V3(0.06f, 0.06f, 0.07f), 3); block(e - 0.2f, e + 0.2f, -1.58f, -0.22f, y + 4.6f, y + 10.3f, neon * 0.9f, 6); const V3 L = P(e, -1.9f, 0); bo.light(L.x, y + 7.2f, L.z, neon * 1.6f); } }   // (and Midnight Mile's blade of neon over the pavement)
            if (T.look == LK_FLATS && k > 0) for (int w = 0; w < 2; w++) { const int nb = std::max(3, (int)roundf(2 * A / 3.4f)) | (w == 0 ? 1 : 0); const float bw = 2 * A / nb;   // a block of flats: balconies, front and back
                for (int j = 0; j < nb; j++) { if ((j + k) % 2 || (w == 0 && k == 1 && j == nb / 2)) continue; const float u0 = -A + (j + 0.1f) * bw, u1 = -A + (j + 0.9f) * bw, d0 = w == 0 ? -0.95f : D, d1 = w == 0 ? 0.0f : D + 0.95f, dr = w == 0 ? d0 : d1 - 0.06f; if (w == 1 && u1 > w0 - 0.2f && u0 < l1 + 0.2f) continue;
                    both(u0, u1, d0, d1, y - 0.12f, y + 0.02f, conc * 0.9f, concM); both(u0, u1, dr, dr + 0.06f, y + 0.02f, y + 1.0f, stone * 0.8f, concM); for (float e : { u0, u1 - 0.06f }) both(e, e + 0.06f, d0, d1, y + 0.02f, y + 1.0f, stone * 0.8f, concM); } }
            if (far) continue;
            // a floor of flats: a glass front across the landing, a door in it (the user: "no doorway in the glass")
            const float lob = c0 - 3.4f;   // (the landing before the core)
            if (flat(k)) { const float f0 = w0 - 0.2f, f1 = l1 + 0.2f, e0 = -0.75f, e1 = 0.75f, dg = lob + 0.04f; for (int q = 0; q < 2; q++) { const float a0 = q ? e1 : f0, a1 = q ? f1 : e0; pane(a0, a1, lob + 0.02f, lob + 0.06f, y + 0.12f, y + 2.45f); both(a0, a1, lob, lob + 0.08f, y, y + 0.12f, frame, blackM); }
                both(f0, f1, lob, lob + 0.08f, y + 2.45f, cy, paint, tp->wallMat); block(f0, f1, lob - 0.01f, lob + 0.09f, y + 2.42f, y + 2.49f, frame, blackM); for (float q : { f0, e0 - 0.06f, e1, f1 - 0.06f }) both(q, q + 0.06f, lob - 0.01f, lob + 0.09f, y, y + 2.45f, frame, blackM);
                for (float q : { f0, l1 + 0.12f }) both(q, q + 0.08f, lob, c0, y, cy, paint, tp->wallMat);
                const V3 h = P(e0, dg, y + 0.01f); bo.idoors.insert(bo.idoors.end(), { h.x, h.y, h.z, a.x, a.z, e1 - e0, 2.4f, 0.05f, 0.42f, 0.27f, 0.16f }); }
            // what is on it
            const V3 wood(0.95f, 0.85f, 0.72f), dark(0.85f, 0.85f, 0.85f); const float I0 = t + 0.02f;
            auto plant = [&](float x2, float z2) { both(x2 - 0.2f, x2 + 0.2f, z2 - 0.2f, z2 + 0.2f, y, y + 0.45f, dark, blackM); for (int q = 0; q < 3; q++) { const float rr = 0.34f - q * 0.08f; block(x2 - rr, x2 + rr, z2 - rr, z2 + rr, y + 0.5f + q * 0.3f, y + 0.78f + q * 0.3f, W1, leafM); } };
            auto chair = [&](float x2, float z2, int fd) { block(x2 - 0.23f, x2 + 0.23f, z2 - 0.23f, z2 + 0.23f, y + 0.42f, y + 0.5f, W1, tealM); block(x2 - 0.23f, x2 + 0.23f, z2 + fd * 0.2f - 0.03f, z2 + fd * 0.2f + 0.03f, y + 0.5f, y + 1.0f, W1, tealM); block(x2 - 0.03f, x2 + 0.03f, z2 - 0.03f, z2 + 0.03f, y + 0.06f, y + 0.42f, steel, steelM); block(x2 - 0.22f, x2 + 0.22f, z2 - 0.03f, z2 + 0.03f, y + 0.03f, y + 0.07f, dark, blackM); block(x2 - 0.03f, x2 + 0.03f, z2 - 0.22f, z2 + 0.22f, y + 0.03f, y + 0.07f, dark, blackM); };
            auto desk = [&](float x2, float z2, int fd) {   // (its sitter's side: fd)
                block(x2 - 0.8f, x2 + 0.8f, z2 - 0.38f, z2 + 0.38f, y + 0.70f, y + 0.74f, W1, lamM); block(x2 - 0.78f, x2 - 0.74f, z2 - 0.35f, z2 + 0.35f, y, y + 0.7f, steel, steelM); block(x2 + 0.36f, x2 + 0.78f, z2 - 0.33f, z2 + 0.33f, y + 0.05f, y + 0.66f, steel, steelM); block(x2 - 0.74f, x2 + 0.36f, z2 - fd * 0.33f - 0.01f, z2 - fd * 0.33f + 0.01f, y + 0.25f, y + 0.7f, wood, woodM); solid(x2 - 0.8f, x2 + 0.8f, z2 - 0.38f, z2 + 0.38f, y, y + 0.74f);
                block(x2 - 0.32f, x2 + 0.32f, z2 - fd * 0.16f - 0.02f, z2 - fd * 0.16f + 0.02f, y + 0.86f, y + 1.24f, dark, blackM); block(x2 - 0.29f, x2 + 0.29f, z2 - fd * 0.16f + fd * 0.021f - 0.002f, z2 - fd * 0.16f + fd * 0.021f + 0.002f, y + 0.89f, y + 1.21f, V3(0.25f, 0.45f, 0.62f), r.f() < 0.6f ? 6.0f : 3.0f); block(x2 - 0.04f, x2 + 0.04f, z2 - fd * 0.2f - 0.02f, z2 - fd * 0.2f + 0.02f, y + 0.74f, y + 0.9f, dark, blackM);
                block(x2 - 0.22f, x2 + 0.22f, z2 + fd * 0.12f - 0.08f, z2 + fd * 0.12f + 0.08f, y + 0.74f, y + 0.765f, dark, blackM); if (r.f() < 0.6f) block(x2 + 0.42f, x2 + 0.68f, z2 - 0.16f, z2 + 0.18f, y + 0.74f, y + 0.74f + r.r(0.02f, 0.14f), V3(0.92f, 0.92f, 0.9f), 3); chair(x2 - 0.05f + r.r(-0.15f, 0.15f), z2 + fd * r.r(0.6f, 0.85f), fd); };
            auto shelf = [&](float s0, float s1, float d0, float d1, int fd) {   // a bookcase; fd: which way it looks (along d)
                both(s0, s1, d0, d1, y, y + 2.0f, wood, darkM); const float df = fd > 0 ? d1 : d0; for (int q = 0; q < 4; q++) quad(M, P(s0 + 0.05f, df + fd * 0.01f, y + 0.15f + q * 0.46f), P(s1 - 0.05f, df + fd * 0.01f, y + 0.15f + q * 0.46f), P(s1 - 0.05f, df + fd * 0.01f, y + 0.5f + q * 0.46f), P(s0 + 0.05f, df + fd * 0.01f, y + 0.5f + q * 0.46f), W1, goodsM, (s1 - s0) * 0.9f, 0.25f, P((s0 + s1) / 2, df + fd * 9, y)); };
            auto sofa = [&](float s0, float s1, float z2, int fd) { const float zb = z2 + fd * 0.45f; both(s0, s1, std::min(z2, zb), std::max(z2, zb), y + 0.08f, y + 0.42f, W1, fabM); block(s0, s1, std::min(zb, zb + fd * 0.2f), std::max(zb, zb + fd * 0.2f), y + 0.08f, y + 0.85f, W1, fabM); for (float e : { s0, s1 - 0.16f }) block(e, e + 0.16f, std::min(z2, zb), std::max(z2, zb), y + 0.08f, y + 0.62f, W1, fabM); };
            auto table = [&](float s0, float s1, float d0, float d1, float h) { block(s0, s1, d0, d1, y + h - 0.05f, y + h, wood, darkM); for (float e : { s0 + 0.04f, s1 - 0.12f }) for (float g : { d0 + 0.04f, d1 - 0.12f }) block(e, e + 0.08f, g, g + 0.08f, y, y + h - 0.05f, dark, blackM); solid(s0, s1, d0, d1, y, y + h); };
            // an inside wall along d at s, a doorway 1.6 m wide in it
            auto inner = [&](float s, float d0, float d1, float dd, bool glassy) { auto bit = [&](float a0, float a1) { if (a1 - a0 < 0.05f) return; if (glassy) { both(s - 0.06f, s + 0.06f, a0, a1, y, y + 0.9f, paint, tp->wallMat); pane(s - 0.02f, s + 0.02f, a0, a1, y + 0.9f, y + 2.45f); both(s - 0.06f, s + 0.06f, a0, a1, y + 2.45f, cy, paint, tp->wallMat); } else both(s - 0.06f, s + 0.06f, a0, a1, y, cy, paint, tp->wallMat); };
                bit(d0, dd - 0.8f); bit(dd + 0.8f, d1); both(s - 0.06f, s + 0.06f, dd - 0.8f, dd + 0.8f, y + 2.4f, cy, paint, tp->wallMat); for (float e : { dd - 0.86f, dd + 0.8f }) block(s - 0.08f, s + 0.08f, e, e + 0.06f, y, y + 2.45f, wood, darkM); block(s - 0.08f, s + 0.08f, dd - 0.86f, dd + 0.86f, y + 2.4f, y + 2.46f, wood, darkM); };
            // three rooms abreast, a passage across before the core. (the user: "You have walls going to windows") every inside wall meets the
            // outside at a pier between two windows, never in one: the nearest bay's edge, of the front's bays and the sides'
            const int nf = std::max(3, (int)roundf(2 * A / 3.4f)) | 1, ns = std::max(3, (int)roundf(D / 3.4f)); auto pier = [](float want, float L0, float L, int n2) { const float bw = L / n2; int j = (int)roundf((want - L0) / bw); j = std::max(1, std::min(n2 - 1, j)); return L0 + j * bw; };
            const float sR = pier(A * 0.44f, -A, 2 * A, nf), sL = -sR; float dEnd = pier(lob - 0.4f, 0, D, ns); if (dEnd > c0 - 2.2f) dEnd -= D / ns;
            const bool open = A < 8.6f || D < 17.0f;   // (a narrow one: no rooms walled off, one floor to move about in)
            auto across = [&](float s0, float s1) { both(s0, s1, dEnd - 0.06f, dEnd + 0.06f, y, cy, paint, tp->wallMat); };
            if (k == 0 && T.shop) {   // a shop: rows of shelves, a counter with a till, room to walk between
                for (int q = -1; q <= 1; q += 2) for (float g = 2.2f; g < lob - 1.2f; g += 2.6f) { const float e0 = 1.7f, e1 = A - t - 1.5f; if (e1 - e0 < 1.2f) continue; const float a0 = q < 0 ? -e1 : e0, a1 = q < 0 ? -e0 : e1; both(a0, a1, g - 0.3f, g + 0.3f, y, y + 1.5f, wood, darkM); for (int fd = -1; fd <= 1; fd += 2) for (int z = 0; z < 3; z++) { const float df = g + fd * 0.31f; quad(M, P(a0 + 0.05f, df, y + 0.12f + z * 0.46f), P(a1 - 0.05f, df, y + 0.12f + z * 0.46f), P(a1 - 0.05f, df, y + 0.5f + z * 0.46f), P(a0 + 0.05f, df, y + 0.5f + z * 0.46f), W1, goodsM, (a1 - a0) * 0.9f, 0.25f, P(0, df + fd * 9, y)); } }
                const float rx = A - 2.2f; both(rx - 1.2f, rx + 1.2f, c0 - 1.6f, c0 - 1.0f, y, y + 1.0f, wood, lamM); block(rx - 0.2f, rx + 0.25f, c0 - 1.5f, c0 - 1.15f, y + 1.0f, y + 1.3f, dark, blackM); shelf(-A + t + 0.6f, w0 - 0.5f, c0 + 0.3f, c0 + 0.7f, -1); }
            else if (k == 0) {   // the lobby: a desk, somewhere to sit, plants, a mat
                const float rx = A - 2.6f; both(rx - 1.3f, rx + 1.3f, 3.6f, 4.2f, y, y + 1.05f, wood, darkM); block(rx - 1.36f, rx + 1.36f, 3.54f, 4.26f, y + 1.05f, y + 1.1f, W1, lamM); block(rx + 0.2f, rx + 0.7f, 3.95f, 3.99f, y + 1.18f, y + 1.5f, dark, blackM); chair(rx, 5.0f, 1);
                const float sx = -A + 2.7f; sofa(sx - 1.1f, sx + 1.1f, 2.0f, -1); sofa(sx - 1.1f, sx + 1.1f, 4.8f, 1); table(sx - 0.6f, sx + 0.6f, 3.05f, 3.75f, 0.42f); for (float e : { -1.0f, 1.0f }) both(e * A * 0.5f - 0.3f, e * A * 0.5f + 0.3f, c0 * 0.62f, c0 * 0.62f + 0.6f, y, cy, stone, concM); for (float e : { -A + 0.8f, A - 0.8f }) for (float g : { 0.9f, c0 - 0.8f }) plant(e, g); quad(M, P(-1.2f, 0.5f, y + 0.008f), P(1.2f, 0.5f, y + 0.008f), P(1.2f, 2.0f, y + 0.008f), P(-1.2f, 2.0f, y + 0.008f), W1, kit("rubber"), 2, 1.3f, P(0, 1, y + 9)); }
            else if (bare) {   // being fitted out: bare columns, crates, pallets, a stack of boards
                for (float e : { -A * 0.45f, A * 0.45f }) for (float g : { c0 * 0.3f, c0 * 0.68f }) both(e - 0.25f, e + 0.25f, g, g + 0.5f, y, cy, conc, concM);
                // its boxes and barrels are the physics ones (actors/physobj.h: shoved, shot and blown about), not drawn: crates, some
                // with one on top, and a drum or two
                auto stock = [&](int kind, float s, float d) { const V3 c = P(s, d, y); const float yw = atan2f(a.z, a.x) + r.r(-0.3f, 0.3f); if (data) bo.tstock.insert(bo.tstock.end(), { (float)(100 + kind), c.x, y, c.z, yw, (float)which }); };
                for (int i = 0; i < 9; i++) { const float s = r.r(-A + 1.2f, A - 2.4f), d = 1.3f + i * (lob - 2.6f) / 9; if (fabsf(s + 0.6f) < 1.4f && d > lob - 2.2f) continue;
                    if (i % 3 == 2) { stock(3, s, d); stock(3, s + 1.15f, d + r.r(-0.1f, 0.2f)); } else { stock(2, s, d); if (r.f() < 0.5f) stock(12, s, d); if (r.f() < 0.4f) stock(r.f() < 0.5f ? 2 : 3, s + 1.2f, d); } } }
            else if (open && k % 4 == 1) {   // a studio
                const float x0 = -A + t; sofa(x0 + 0.5f, x0 + 2.7f, 3.4f, 1); table(x0 + 1.0f, x0 + 2.2f, 2.1f, 2.8f, 0.4f); const float e = A - 1.9f; both(e - 0.8f, e + 0.8f, 1.0f, 3.0f, y + 0.1f, y + 0.5f, V3(0.75f, 0.85f, 0.95f), tealM); block(e - 0.85f, e + 0.85f, 0.9f, 1.0f, y, y + 1.05f, wood, darkM); for (float g : { -0.4f, 0.4f }) block(e + g - 0.3f, e + g + 0.3f, 1.05f, 1.45f, y + 0.5f, y + 0.62f, V3(0.95f, 0.95f, 0.93f), 3);
                both(A - t - 0.62f, A - t - 0.02f, 4.0f, std::min(lob - 0.6f, 6.6f), y, y + 0.9f, V3(0.9f, 0.9f, 0.88f), lamM); plant(x0 + 0.5f, 0.9f); }
            else if (open) {   // an office, open
                for (int q = -1; q <= 1; q += 2) for (float g = 2.3f; g + 0.8f < lob - 0.6f; g += 4.0f) { const float e = q * (A - t - 1.3f); desk(e, g, -1); desk(e, g + 0.8f, 1); } shelf(-0.9f, 0.9f, I0, I0 + 0.4f, 1); }
            else if (k % 4 == 1) {   // a flat: the living room, a bedroom either side
                inner(sL, I0, dEnd, dEnd - 2.4f, false); inner(sR, I0, dEnd, dEnd - 1.6f, false); across(-A + t, sL); across(sR, A - t);
                { const float a0 = sL + 0.75f, a1 = a0 + 0.5f; both(a0 - 0.2f, a1, 1.7f, 4.1f, y + 0.08f, y + 0.42f, W1, fabM); block(a0 - 0.4f, a0 - 0.2f, 1.7f, 4.1f, y + 0.08f, y + 0.85f, W1, fabM); for (float g : { 1.7f, 3.94f }) block(a0 - 0.4f, a1, g, g + 0.16f, y + 0.08f, y + 0.62f, W1, fabM); }   // the sofa, its back to one wall
                table(-0.5f, 0.3f, 2.3f, 3.5f, 0.4f); quad(M, P(-1.7f, 1.6f, y + 0.01f), P(1.7f, 1.6f, y + 0.01f), P(1.7f, 3.5f, y + 0.01f), P(-1.7f, 3.5f, y + 0.01f), V3(0.9f, 0.6f, 0.5f), fabM, 3, 2, P(0, 2, y + 9)); both(sR - 0.5f, sR - 0.1f, 1.0f, 2.8f, y, y + 0.5f, wood, darkM); block(sR - 0.16f, sR - 0.1f, 1.1f, 2.7f, y + 0.8f, y + 1.7f, dark, blackM); plant(sL + 0.6f, 0.9f);   // (the television on the other)
                if (dEnd > 8.5f) {   // a kitchen along the wall behind it, and a table to eat at
                    const float k0 = 5.2f, k1 = std::min(dEnd - 3.0f, 8.6f); both(sR - 0.7f, sR - 0.08f, k0, k1, y, y + 0.9f, V3(0.9f, 0.9f, 0.88f), lamM); block(sR - 0.72f, sR - 0.08f, k0 - 0.02f, k1 + 0.02f, y + 0.9f, y + 0.94f, wood, darkM); block(sR - 0.42f, sR - 0.08f, k0, k1, y + 1.6f, y + 2.3f, V3(0.9f, 0.9f, 0.88f), lamM); both(sR - 0.78f, sR - 0.08f, k1 + 0.04f, k1 + 0.74f, y, y + 1.85f, steel, steelM);
                    const float e = sL + 1.6f; table(e - 0.5f, e + 0.5f, 5.6f, 7.2f, 0.75f); for (float g : { 6.0f, 6.8f }) { block(e - 1.0f, e - 0.6f, g - 0.2f, g + 0.2f, y + 0.42f, y + 0.47f, wood, darkM); block(e + 0.6f, e + 1.0f, g - 0.2f, g + 0.2f, y + 0.42f, y + 0.47f, wood, darkM); for (float q : { -0.95f, -0.65f, 0.65f, 0.95f }) block(e + q - 0.02f, e + q + 0.02f, g - 0.18f, g + 0.18f, y, y + 0.42f, wood, darkM); } }
                for (int q = -1; q <= 1; q += 2) { const float e = q * (A * 0.72f); both(e - 0.8f, e + 0.8f, 1.0f, 3.0f, y + 0.1f, y + 0.5f, q > 0 ? V3(0.75f, 0.85f, 0.95f) : V3(1.0f, 0.75f, 0.7f), q > 0 ? tealM : fabM); block(e - 0.85f, e + 0.85f, 0.9f, 1.0f, y, y + 1.05f, wood, darkM); for (float g : { -0.4f, 0.4f }) block(e + g - 0.3f, e + g + 0.3f, 1.05f, 1.45f, y + 0.5f, y + 0.62f, V3(0.95f, 0.95f, 0.93f), 3); shelf(e - 0.7f, e + 0.7f, dEnd - 0.5f, dEnd - 0.08f, -1); } }
            else {   // offices: a meeting room, the desks, the manager's
                inner(sL, I0, dEnd, dEnd - 1.2f, true); inner(sR, I0, dEnd, 2.4f, true); across(-A + t, sL); across(sR, A - t);
                { const float e = (-A + t + sL) / 2, h = std::min(0.75f, (sL + A) / 2 - 1.1f); table(e - h, e + h, 1.6f, dEnd - 1.9f, 0.75f); for (float g = 2.1f; g < dEnd - 2.0f; g += 1.2f) { chair(e - h - 0.35f, g, 1); chair(e + h + 0.35f, g, 1); } block(e - 0.9f, e + 0.9f, dEnd - 0.1f, dEnd - 0.07f, y + 1.0f, y + 2.0f, V3(0.96f, 0.97f, 0.98f), 3); }
                { const float e = (A - t + sR) / 2; desk(e, dEnd - 2.0f, 1); shelf(e - 0.8f, e + 0.8f, dEnd - 0.45f, dEnd - 0.08f, -1); plant(A - 0.8f, 0.9f); }
                for (int q = -1; q <= 1; q += 2) for (float e = 2.2f; e < sR - 1.3f; e += 2.6f) for (float g = 2.3f; g + 0.8f < dEnd - 1.8f; g += 4.2f) { desk(q * e, g, -1); desk(q * e, g + 0.8f, 1); } }   // (an aisle up the middle, and room to walk between)
            // its light: panels in the ceiling, and the room for the shaders (4.0)
            const int nl = std::max(2, (int)roundf(2 * A / 4.0f)); for (int i = 0; i < nl; i++) for (int j = 0; j < 3; j++) { const float s = -A + 2 * A * (i + 0.5f) / nl, d = 2.0f + j * (c0 - 3.6f) / 2; if (!bare) quad(M, P(s - 0.6f, d - 0.15f, cy - 0.02f), P(s + 0.6f, d - 0.15f, cy - 0.02f), P(s + 0.6f, d + 0.15f, cy - 0.02f), P(s - 0.6f, d + 0.15f, cy - 0.02f), V3(1.0f, 0.96f, 0.88f), 6, 1, 1, P(s, d, y)); if (j != 1 && (i & 1) == (j >> 1)) { const V3 L = P(s, d + 1.5f, cy - 0.25f); bo.light(L.x, L.y, L.z, V3(1.0f, 0.93f, 0.8f) * (bare ? 0.5f : 1.0f)); } }
            if (k > 0 && !flat(k)) { const V3 c = P(A - 1.8f, c0 - 0.9f, y); if (data) bo.tspots.insert(bo.tspots.end(), { c.x, y, c.z, -a.x, -a.z, (float)which }); }   // (a crate to find)
        }
        if (!data) return;
        // the whole tower is one place to the shaders, lit by the day (scene.h: the zone of a walkUps is a daylit one). A zone a floor
        // used up the eight they know of, and floors went without
        for (int k0 = 0; k0 < N;) { int k1 = k0 + 1; while (k1 < N && towerIn(T, k1) <= towerIn(T, k0) + 0.01f) k1++; step(k0); const V3 c = P(0, D * 0.5f, fy), in = n * -1; const float yb = fy + k0 * TW_F; bo.zones.insert(bo.zones.end(), { c.x, yb, c.z, A - 0.1f, D * 0.5f - 0.1f, yb + 0.05f, fy + k1 * TW_F - 0.35f, a.x, a.z, in.x, in.z }); k0 = k1; }   // (one for each step)
        step(N);
        { const V3 c = P(-A + 2.4f, D - 2.4f, roof); bo.tspots.insert(bo.tspots.end(), { c.x, roof, c.z, n.x, n.z, (float)which }); }
        { const V3 c = P((l0 + l1) / 2, c0 + 0.15f + (lD - 0.15f) / 2, 0); bo.tlift = { c.x, c.z, n.x, n.z, (lD - 0.15f) / 2, (float)(N + 1), fy }; }
    }
    // 6.9.2 its roof, parapets, terraces and stone outside are of the same stuffs as its rooms: told apart for the shader (which lights a
    // room as a room, however far off) by the last digit of the material, 9.502 + layer / 100 out of doors, 9.505 within
    static void towerOutside(const Tower& T, BOut& bo) {
        for (MB* m : { &bo.mb, &bo.shop, &bo.fac, &bo.small }) for (Vtx& v : m->v) { if (v.mat < 9.5f || v.mat > 9.999f) continue; const V3 q = V3(v.px, v.py, v.pz) + V3(v.nx, v.ny, v.nz) * 0.2f, d = q - T.O; const int k = std::max(0, std::min(T.N, (int)floorf((q.y - T.fy) / TW_F))); const float in = towerIn(T, k), dep = -dot(d, T.n), lat = fabsf(dot(d, T.a));
            if (q.y > T.fy + T.N * TW_F - 0.02f || dep < in - 0.05f || dep > T.D + 0.05f || lat > T.A - in + 0.05f) v.mat = 9.502f + floorf((v.mat - 9.5f) * 100.0f) * 0.01f; } }
    // the plain blocks: every one that has the room (the user: "i expect all buildings apart from water towers etc to be traversable")
    void towersBuild(std::vector<BOut>& outs, std::vector<BOut>& furn) {
        if (g_interiors.empty() || !def || desert() || !towerTpl() || getenv("FCF_NO_TOWERS")) return;
        std::vector<std::pair<float, int>> order; const TS& s0 = ts[0]; const int most = getenv("FCF_TOWERS") ? atoi(getenv("FCF_TOWERS")) : 700;
        for (int k = 0; k < (int)outs.size(); k++) { const BOut& o = outs[k]; if (o.boxes.empty() || o.kinds[B_SHED] || (o.styled && o.style != ST_DECO && o.style != ST_VICTORIAN)) continue; const Box& b = o.boxes[0];
            if (o.shops > 0 && (o.style != ST_DECO || (int)fabsf(b.cx * 3 + b.cz * 5) % 4 == 0)) continue;   // (the town's shops keep their own; on Midnight Mile, where nearly all have one, a quarter)
            order.push_back({ hypotf(b.cx - s0.x, b.cz - s0.z), k }); }
        std::stable_sort(order.begin(), order.end()); std::vector<int> at;
        for (auto& q : order) { if ((int)twrs.size() >= most) break; BOut& bo = outs[q.second]; Tower T; if (!towerPlan(bo, outs, q.second, T)) continue;
            // the old one down; one solid the size of the new, till its own pieces are asked for (towerPieces)
            const float roof = T.fy + T.N * TW_F; const V3 ctr = T.O - T.n * (T.D * 0.5f); const float hx = T.f < 2 ? T.D / 2 : T.A, hz = T.f < 2 ? T.A : T.D / 2;
            for (BOut* o : { &bo, q.second < (int)furn.size() ? &furn[q.second] : nullptr }) if (o) { o->mb = MB(); o->small = MB(); o->shop = MB(); o->glass = MB(); o->fac = MB(); o->boxes.clear(); o->neon.clear(); o->col.clear(); o->roofJunk.clear(); o->zones.clear(); o->iprops.clear(); o->idoors.clear(); o->iswitches.clear(); }
            bo.shops = 0; bo.shopFronts = true; bo.doors = 0; bo.tower = true; bo.boxes.push_back({ ctr.x, ctr.z, hx, hz, T.ca, 0, T.lo - 1.5f, roof }); for (Lot& l : bo.lots) { l.top = roof; l.x = ctr.x; l.z = ctr.z; l.hx = hx; l.hz = hz; }
            at.push_back(q.second); twrs.push_back(T); }
        std::vector<BOut> made(twrs.size()); jobs::parallelFor((int)twrs.size(), 1, [&](int a, int b) { for (int k = a; k < b; k++) towerMake(twrs[k], made[k], TW_DATA, k); });
        for (size_t k = 0; k < twrs.size(); k++) { BOut& m = made[k]; BOut& o = outs[at[k]]; const Tower& T = twrs[k]; o.col = m.col; o.neon = m.neon; o.zones = m.zones; o.idoors = m.idoors;
            towerSpots.insert(towerSpots.end(), m.tspots.begin(), m.tspots.end()); towerStock.insert(towerStock.end(), m.tstock.begin(), m.tstock.end()); lifts.insert(lifts.end(), m.tlift.begin(), m.tlift.end());
            walkUps.insert(walkUps.end(), { T.O.x, T.O.z, T.fy, -T.n.x, -T.n.z, T.A, T.D, (float)T.N });
            hulls.push_back({ -1, (int)tboxes.size(), (int)m.boxes.size() }); for (Box q : m.boxes) { q.sa = sinf(q.ca); q.ca = cosf(q.ca); tboxes.push_back(q); } }
    }
    // ---- a tower's pieces, found fast: the town's grid holds one box for the whole of it (a hull), and that holds a grid of its
    // own, 3 m squares by storeys. Everything asked thousands of times a frame (ground, walls, shots, what a bot sees) goes by it
    struct Hull { int box, first, count; }; std::vector<Hull> hulls; std::vector<Box> tboxes; std::vector<int> hullAt;   // (which box of the town's; its pieces in tboxes. hullAt: per box of the town's, whose hull it is, or -1)
    struct HullGrid { float cx = 0, cz = 0, ca = 1, sa = 0, x0 = 0, z0 = 0, y0 = 0; int nx = 0, nz = 0, ny = 0; std::vector<int> start, item; }; std::vector<HullGrid> hgrid;
    static constexpr float HG = 3.0f;
    void hullsFind() { hullAt.assign(boxes.size(), -1); for (size_t k = 0; k < twrs.size(); k++) { const V3 c = twrs[k].O - twrs[k].n * (twrs[k].D * 0.5f); for (size_t i = 0; i < boxes.size(); i++) if (boxes[i].cx == c.x && boxes[i].cz == c.z && hullAt[i] < 0) { hulls[k].box = (int)i; hullAt[i] = (int)k; break; } } }
    void hullsGrid() {   // (after a build, and after a town is read from the cache)
        hgrid.assign(hulls.size(), HullGrid());
        for (size_t k = 0; k < hulls.size(); k++) { const Hull& h = hulls[k]; if (h.box < 0) continue; const Box& b = boxes[h.box]; HullGrid& g = hgrid[k]; g.cx = b.cx; g.cz = b.cz; g.ca = b.ca; g.sa = b.sa; g.x0 = -b.hx - 1; g.z0 = -b.hz - 1; g.y0 = twrs[k].fy - TW_F;
            g.nx = (int)ceilf((2 * b.hx + 2) / HG); g.nz = (int)ceilf((2 * b.hz + 2) / HG); g.ny = twrs[k].N + 3; std::vector<std::vector<int>> c(g.nx * g.nz * g.ny);
            for (int i = h.first; i < h.first + h.count; i++) { const Box& q = tboxes[i]; const float dx = q.cx - g.cx, dz = q.cz - g.cz, lx = dx * g.ca - dz * g.sa, lz = dx * g.sa + dz * g.ca;   // (square with the hull)
                const int i0 = hgx(g, lx - q.hx - 0.01f), i1 = hgx(g, lx + q.hx + 0.01f), j0 = hgz(g, lz - q.hz - 0.01f), j1 = hgz(g, lz + q.hz + 0.01f), k0 = hgy(g, q.y0 - 0.01f), k1 = hgy(g, q.top + 0.01f);
                for (int y = k0; y <= k1; y++) for (int z = j0; z <= j1; z++) for (int x = i0; x <= i1; x++) c[(y * g.nz + z) * g.nx + x].push_back(i); }
            g.start.push_back(0); for (auto& v : c) { g.item.insert(g.item.end(), v.begin(), v.end()); g.start.push_back((int)g.item.size()); } }
    }
    static int hgx(const HullGrid& g, float v) { return std::max(0, std::min(g.nx - 1, (int)floorf((v - g.x0) / HG))); }
    static int hgz(const HullGrid& g, float v) { return std::max(0, std::min(g.nz - 1, (int)floorf((v - g.z0) / HG))); }
    static int hgy(const HullGrid& g, float v) { return std::max(0, std::min(g.ny - 1, (int)floorf((v - g.y0) / TW_F))); }
    int hullOf(int bi) const { return bi < (int)hullAt.size() ? hullAt[bi] : -1; }
    // the pieces of tower h by x z within r, between two heights: fn(piece); a piece may come twice
    template <class Fn> void hullNear(int h, float x, float z, float r, float ya, float yb, Fn fn) const {
        const HullGrid& g = hgrid[h]; const float dx = x - g.cx, dz = z - g.cz, lx = dx * g.ca - dz * g.sa, lz = dx * g.sa + dz * g.ca; if (lx < g.x0 - r || lx > g.x0 + g.nx * HG + r || lz < g.z0 - r || lz > g.z0 + g.nz * HG + r) return;
        const int i0 = hgx(g, lx - r), i1 = hgx(g, lx + r), j0 = hgz(g, lz - r), j1 = hgz(g, lz + r), k0 = hgy(g, ya), k1 = hgy(g, yb);
        for (int k = k0; k <= k1; k++) for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) { const int c = (k * g.nz + j) * g.nx + i; for (int q = g.start[c]; q < g.start[c + 1]; q++) fn(tboxes[g.item[q]]); } }
