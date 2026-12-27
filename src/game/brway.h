// brway.h - 7.0.1 the battle royale bots' way through things (the user: "they still get confused and jiggle around on the spot not knowing
// what to do. they need to be more intelligent", "they need to know how to smash windows ang get into places"). Part of the one
// translation unit (docs/MODULES.md), in the middle of br.h.
//
// Off the walking mesh a bot felt two metres ahead and turned aside, with a rule for doors and one for stairs: in a room or a yard that went
// left, right, left. Now it looks for a way (A*) over half-metre squares of what is really there: floors, walls, furniture, trees, doors
// (they open), steps, and windows: a low sill is climbed, glass is broken, at the price of eight metres' walk, so a door close by still
// wins. The way is pulled straight into corners and followed one at a time. No way there: it knows, and wants something else.
// One search at a time, a slice a step; what a square is like is remembered (`cells`), so the next bot through finds it out for nothing.
#pragma once
static int& WAYS = cv::i("bot_ways", 1, 0, 1, "battle royale bots look for a way through buildings and windows (0: they feel their way, as before 7.0.1)");
static const float WC = 0.5f, WR = 0.29f;   // (a square; how wide a body is to it: a doorway is 0.9)
enum { WK_WALK, WK_GLASS, WK_VAULT };
struct WayCell { float y; uint8_t is, tight; };   // (is: 0 no, 1 clear, 2 with glass across it. tight: a wall so near that it brushes by)
struct WayMem { uint64_t key; WayCell c; }; static std::vector<WayMem> cells; static const size_t WAYMEM = World::LITE ? 1u << 16 : 1u << 18; static int cellsGen = -1, cellsFall = -1;
static int waysMade = 0, waysNone = 0, waysCut = 0, waySquares = 0, wayPanes = 0, wayVaults = 0; static float wayMs = 0;   // (tests: found, none, cut short, squares looked at; panes gone for, sills climbed; the longest slice)
static bool thinPane(const Box& b) { const float t = std::min(b.hx, b.hz); return t > 0.0185f && t < 0.0215f && b.top - b.y0 > 0.9f; }
static int bodyAt(float x, float z, float r, float ya, float yb) {   // what a body r wide between two heights meets: 0 nothing, 1 something solid, 2 only glass
    int got = 0; auto on_ = [&](const Box& b) { if (got == 1 || b.top < ya || b.y0 > yb) return; const float dx = x - b.cx, dz = z - b.cz, lx = fabsf(dx * b.ca - dz * b.sa) - b.hx, lz = fabsf(dx * b.sa + dz * b.ca) - b.hz; if (lx >= r || lz >= r || (lx > 0 && lz > 0 && lx * lx + lz * lz >= r * r)) return; got = thinPane(b) ? 2 : 1; };
    if (!W.flat) for (int bi : W.cell(x, z)) { if (const int h = W.hullOf(bi); h >= 0) W.hullNear(h, x, z, r, ya, yb, on_); else on_(W.boxes[bi]); if (got == 1) return 1; }
    for (const World::Disc& d : W.discs) if (yb >= d.y0 && ya <= d.top && (x - d.x) * (x - d.x) + (z - d.z) * (z - d.z) < (d.r + r) * (d.r + r)) return 1;
    return got; }
static bool triBar(V3 o, V3 d, float maxT) {   // a tree, a rock, a fence, furniture across this line (not the doors: they open)
    const V3 e = o + d * maxT; bool hit = false; W.ctNear(std::min(o.x, e.x), std::min(o.z, e.z), std::max(o.x, e.x), std::max(o.z, e.z), [&](const World::CTri& q) { if (hit) return; const V3 e1 = q.b - q.a, e2 = q.c - q.a, h = cross(d, e2); const float a = dot(e1, h); if (fabsf(a) < 1e-8f) return; const float f = 1 / a; const V3 s = o - q.a; const float u = f * dot(s, h); if (u < 0 || u > 1) return; const V3 qq = cross(s, e1); const float v = f * dot(d, qq); if (v < 0 || u + v > 1) return; const float t = f * dot(e2, qq); if (t > 0 && t < maxT) hit = true; }); return hit; }
static bool triBody(float x, float y, float z, float r) {   // what would push a body standing here back (world.h ctPush, the same three heights): a tree, a rock, a desk
    bool hit = false; W.ctNear(x - r, z - r, x + r, z + r, [&](const World::CTri& q) { if (hit || q.y1 < y + 0.6f || q.y0 > y + 1.45f + r) return; for (float h : { 0.55f, 1.0f, 1.45f }) { const V3 c(x, y + h, z), k = World::ctClosest(q, c); if (k.y < y + 0.6f) continue; const V3 d = c - k; if (dot(d, d) < r * r) { hit = true; return; } } }); return hit; }
static float wayFloor(float x, float z, float y) { return std::max(W.ground(x, z, y), W.ctFloor(x, z, y)); }
static WayCell cellAt(int i, int j, float fromY) {   // the square i j for someone coming from a floor at fromY
    const uint64_t key = ((uint64_t)(uint32_t)(i + 32768) << 40) | ((uint64_t)(uint32_t)(j + 32768) << 16) | (uint64_t)(uint16_t)(int)floorf(fromY * 2 + 2000); WayMem& mem = cells[(size_t)((key * 0x9E3779B97F4A7C15ull) >> 40) & (WAYMEM - 1)]; if (mem.key == key) return mem.c;
    waySquares++; const float x = (i + 0.5f) * WC, z = (j + 0.5f) * WC; WayCell c; c.y = wayFloor(x, z, fromY); c.is = 1; c.tight = 0; const float dy = c.y - fromY;
    if (dy > 0.8f || (dy > 0.58f && W.ground(x, z, fromY) < c.y - 0.05f) || dy < -3.6f || fabsf(x) > HALF - 6 || fabsf(z) > HALF - 6 || W.HW(x, z) < -0.7f) c.is = 0;
    else { const int b = bodyAt(x, z, WR, c.y + 0.82f, c.y + 1.62f); if (b == 1) c.is = 0; else { if (triBody(x, c.y, z, 0.30f)) c.is = 0; else if (b == 2) c.is = 2; else if (bodyAt(x, z, 0.48f, c.y + 0.82f, c.y + 1.62f) == 1) c.tight = 1; } }
    mem.key = key; mem.c = c; return c; }
// one search
struct WayNode { int i, j; float y, g; int from; uint8_t kind; bool shut; };
struct WayPt { V3 p; uint8_t kind; };
struct Way { std::vector<WayPt> pts; int at = 0; V3 goal, end; bool ready = false, asked = false, far_ = false, none = false; float askT = -99, madeT = -99, best = 1e9f, bestT = 0, noneT = -99; V3 want; V3 bad[4]; float badT[4] = { -99, -99, -99, -99 }; int badN = 0, fails = 0;   // (bad: where it has got stuck lately)
    float glassT = -99, jumpT = -99, inT = -99, useT = -99; V3 glass; };   // (inT: last in a building; useT: last following it)
static Way ways[NSLOT];
static struct { int who = -1; V3 to, from; bool far_ = false; std::vector<WayNode> n; std::vector<std::pair<float, int>> open; std::vector<int> slot; int seen = 0, best = 0; float bestH = 1e9f, h0 = 0; } sr;
static float wayH(const V3& to, float x, float y, float z) { const float dx = fabsf(to.x - x), dz = fabsf(to.z - z), a = std::max(dx, dz), b = std::min(dx, dz); return (a + 0.414f * b) + fabsf(to.y - y) * 1.4f; }
static int waySlot(int i, int j, float y) {   // which node is this square on this floor (-1 a new one): its place in the table
    const int l = (int)floorf(y / 1.6f + 64); uint32_t h = ((uint32_t)i * 73856093u) ^ ((uint32_t)j * 19349663u) ^ ((uint32_t)l * 83492791u); const uint32_t M = (uint32_t)sr.slot.size() - 1; for (h &= M; sr.slot[h] >= 0; h = (h + 1) & M) { const WayNode& q = sr.n[sr.slot[h]]; if (q.i == i && q.j == j && fabsf(q.y - y) < 1.2f) return (int)h; } return (int)h; }
static void wayPut(int i, int j, float y, float g, int from, int kind) {
    const int s = waySlot(i, j, y); int k = sr.slot[s]; if (k >= 0) { WayNode& q = sr.n[k]; if (q.shut || g >= q.g - 0.01f) return; q.g = g; q.from = from; q.kind = (uint8_t)kind; q.y = y; } else { if (sr.n.size() > 14000) return; k = (int)sr.n.size(); sr.slot[s] = k; sr.n.push_back({ i, j, y, g, from, (uint8_t)kind, false }); }
    const float x = (i + 0.5f) * WC, z = (j + 0.5f) * WC, h = wayH(sr.to, x, y, z); if (h < sr.bestH) { sr.bestH = h; sr.best = k; } sr.open.push_back({ -(g + 1.25f * h), k }); std::push_heap(sr.open.begin(), sr.open.end()); }
static float wayBadAt(const Way& w, float x, float z) { float c = 0; for (int k = 0; k < 4; k++) if (T - w.badT[k] < 12) { const float dx = x - w.bad[k].x, dz = z - w.bad[k].z; if (dx * dx + dz * dz < 0.8f * 0.8f) c += 9; } return c; }
static void wayExpand(int k) {
    static const int DI[8] = { 1, -1, 0, 0, 1, 1, -1, -1 }, DJ[8] = { 0, 0, 1, -1, 1, -1, 1, -1 }; const WayNode q = sr.n[k]; const Way& w = ways[sr.who]; uint8_t is[8];
    for (int d = 0; d < 8; d++) { const int i = q.i + DI[d], j = q.j + DJ[d]; const WayCell c = cellAt(i, j, q.y); is[d] = c.is; if (!c.is) continue;
        if (d >= 4) { const int a = DI[d] > 0 ? 0 : 1, b = DJ[d] > 0 ? 2 : 3; if (is[a] != 1 || is[b] != 1 || c.is != 1) continue; }   // (no cutting a corner)
        const float L = d < 4 ? WC : WC * 1.414f, dy = c.y - q.y; wayPut(q.i + DI[d], q.j + DJ[d], c.y, q.g + L * (c.tight ? 1.7f : 1.0f) + std::max(0.0f, fabsf(dy) - 0.3f) * 1.5f + (c.is == 2 ? (sr.n[k].kind == WK_GLASS ? 0.5f : 6.0f) : 0) + wayBadAt(w, (i + 0.5f) * WC, (j + 0.5f) * WC), k, c.is == 2 ? WK_GLASS : WK_WALK); }
    for (int d = 0; d < 4; d++) if (!is[d]) {   // something in the way: a sill or a low wall to climb, with room over it (and glass or not)
        const float x = (q.i + 0.5f) * WC, z = (q.j + 0.5f) * WC; bool ok = true, low = false; int glass = 0; for (float t = 0.25f; t <= 1.26f && ok; t += 0.25f) { const float px = x + DI[d] * t, pz = z + DJ[d] * t; const int b = bodyAt(px, pz, 0.12f, q.y + 1.5f, q.y + 2.25f); if (b == 1) ok = false; else if (b == 2) glass = 1; if (bodyAt(px, pz, 0.12f, q.y + 0.75f, q.y + 1.30f) == 1) low = true; }
        if (!ok || !low || triBar(V3(x, q.y + 1.6f, z), V3((float)DI[d], 0, (float)DJ[d]), 1.5f)) continue;
        for (int m = 2; m <= 4; m++) { const int i = q.i + DI[d] * m, j = q.j + DJ[d] * m; const WayCell c = cellAt(i, j, q.y); if (c.is != 1) continue; wayPut(i, j, c.y, q.g + m * WC + 4.5f + glass * 3.5f + wayBadAt(w, x, z), k, WK_VAULT); break; } }
}
static bool wayLine(V3 a, V3 b) {   // straight from one to the other, all of it clear floor
    const float L = flatDist(a, b); float y = a.y; const int n = std::max(1, (int)ceilf(L / 0.3f)); for (int k = 1; k <= n; k++) { const float t = (float)k / n, x = a.x + (b.x - a.x) * t, z = a.z + (b.z - a.z) * t; const WayCell c = cellAt((int)floorf(x / WC), (int)floorf(z / WC), y); if (c.is != 1 || (c.tight && L > 0.8f) || fabsf(c.y - y) > 0.8f) return false; y = c.y; } return fabsf(y - b.y) < 0.9f; }
static void wayDone(int k, bool there) {
    Way& w = ways[sr.who]; w.asked = false; sr.who = -1; std::vector<WayPt> raw; for (int q = k; q >= 0; q = sr.n[q].from) raw.push_back({ V3((sr.n[q].i + 0.5f) * WC, sr.n[q].y, (sr.n[q].j + 0.5f) * WC), sr.n[q].kind }); std::reverse(raw.begin(), raw.end());
    if (there && !w.far_ && !raw.empty() && flatDist(raw.back().p, sr.to) < 1.2f && raw.back().kind == WK_WALK && wayLine(raw.back().p, sr.to)) raw.back().p = V3(sr.to.x, raw.back().p.y, sr.to.z);
    w.pts.clear(); for (size_t i = 0; i < raw.size();) { w.pts.push_back(raw[i]); size_t j = i + 1; if (j >= raw.size()) break; if (raw[j].kind == WK_WALK) { size_t best = j; for (size_t m = j; m < raw.size() && m < i + 40 && raw[m].kind == WK_WALK; m++) if (m == j || wayLine(raw[i].p, raw[m].p)) best = m; else if (m > best + 6) break; j = best; } i = j; }
    w.at = w.pts.size() > 1 ? 1 : 0; w.ready = true; w.madeT = T; w.best = 1e9f; w.bestT = T; w.none = !there; if (there) waysMade++; else { waysNone++; w.noneT = T; } w.end = w.pts.empty() ? w.want : w.pts.back().p; }
static void wayStep() {   // a slice of whichever search is on, then the next asked for longest ago
    if (!WAYS) return; if (cellsGen != W.gen || cellsFall != fall::fallenTotal) { cells.assign(WAYMEM, WayMem{ 0, WayCell{ 0, 0, 0 } }); cellsGen = W.gen; cellsFall = fall::fallenTotal; sr.who = -1; for (Way& w : ways) w.asked = false; }
    const double t0 = plat::nowSec(); int budget = 420; const int sq0 = waySquares; while (budget > 0 && waySquares - sq0 < 130) {   // (by what it looks at, not by the clock: every machine finds the same way)
        if (sr.who < 0) { int who = -1; float old = 1e9f; for (int i = 1; i < players; i++) if (ways[i].asked && ways[i].askT < old) { old = ways[i].askT; who = i; } if (who < 0) break; Fighter& f = fighters[who]; Way& w = ways[who]; if (!f.alive || !f.on) { w.asked = false; continue; }
            sr.who = who; sr.to = w.want; sr.from = f.pos; sr.far_ = w.far_; sr.n.clear(); sr.open.clear(); sr.slot.assign(32768, -1); sr.seen = 0; sr.bestH = 1e9f; sr.best = 0; budget -= 20;
            const int i = (int)floorf(f.pos.x / WC), j = (int)floorf(f.pos.z / WC); wayPut(i, j, f.pos.y, 0, -1, WK_WALK); sr.h0 = sr.bestH; for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) if (a || b) { const WayCell c = cellAt(i + a, j + b, f.pos.y); if (c.is == 1) wayPut(i + a, j + b, c.y, 0.3f, 0, WK_WALK); } }
        if (sr.open.empty() || sr.seen > 5200 || sr.n.size() > 13900) { if (!sr.open.empty()) waysCut++; wayDone(sr.best, sr.far_ && sr.bestH < sr.h0 - 6); continue; }
        std::pop_heap(sr.open.begin(), sr.open.end()); const int k = sr.open.back().second; sr.open.pop_back(); WayNode& q = sr.n[k]; if (q.shut) continue; q.shut = true; sr.seen++; budget--;
        const float x = (q.i + 0.5f) * WC, z = (q.j + 0.5f) * WC, h = wayH(sr.to, x, q.y, z); const float dx = x - sr.to.x, dz = z - sr.to.z; if (sr.far_ ? h < sr.h0 - 24 : (dx * dx + dz * dz < 0.9f * 0.9f && fabsf(q.y - sr.to.y) < 1.3f)) { wayDone(k, true); continue; }
        wayExpand(k); }
    wayMs = std::max(wayMs, (float)((plat::nowSec() - t0) * 1000)); }
static void wayAsk(Fighter& f, V3 to) { Way& w = ways[f.id]; if (w.asked) return; w.asked = true; w.askT = T; w.want = to; w.far_ = flatDist(f.pos, to) > 36; }
// the way for f to p, a direction. False: no way known (d not set), the old rules then
static bool wayTo(Fighter& f, V3 p, V3& d) {
    if (!WAYS || !on || q2Deep(f.pos) || f.swim || f.id <= 0) return false; Way& w = ways[f.id];
    const float moved = flatDist(w.goal, p) + fabsf(w.goal.y - p.y), slack = flatDist(f.pos, p) > 36 ? 14.0f : flatDist(f.pos, p) > 14 ? 3.5f : 1.2f;
    w.useT = T; if (moved > 9 || fabsf(w.goal.y - p.y) > 2.2f) w.ready = false;   // (somewhere else altogether: not on along the old one)
    if (moved > slack || !w.ready) { if (moved > slack) { w.goal = p; w.fails = 0; w.none = false; if (w.asked && sr.who != f.id) w.asked = false; } wayAsk(f, p); }
    else if (T - w.madeT > (w.none ? 4.0f : 14.0f)) wayAsk(f, p);
    if (!w.ready || w.pts.empty()) { d = stepClear(f.pos, toward(f, p), 1.2f) ? toward(f, p) : V3(); return true; }   // (a moment, while it looks)
    while (w.at < (int)w.pts.size()) { const WayPt& q = w.pts[w.at]; const float r = flatDist(f.pos, q.p); if (r < (q.kind == WK_WALK ? 0.42f : 0.6f) && fabsf(f.pos.y - q.p.y) < 1.4f) { w.at++; w.best = 1e9f; w.bestT = T; } else break; }
    if (w.at >= (int)w.pts.size()) { if (w.none) return false; if (flatDist(f.pos, p) > 1.0f) { if (T - w.madeT > 0.3f) wayAsk(f, p); d = stepClear(f.pos, toward(f, p), 0.8f) ? toward(f, p) : V3(); } else d = toward(f, p); return true; }
    if (w.far_ && w.at >= (int)w.pts.size() - 1 && T - w.madeT > 0.8f && flatDist(f.pos, w.end) < 9) wayAsk(f, p);   // (the next stretch, before this one ends)
    const WayPt& q = w.pts[w.at]; const float r = flatDist(f.pos, q.p) + 0.5f * fabsf(f.pos.y - q.p.y); if (r < w.best - 0.15f) { w.best = r; w.bestT = T; }
    if (T - w.bestT > 1.1f) { w.bad[w.badN & 3] = f.pos + toward(f, q.p) * 0.5f; w.badT[w.badN++ & 3] = T; w.fails++; w.bestT = T; w.best = 1e9f; if (w.fails >= 5) { w.none = true; w.noneT = T; w.fails = 0; } wayAsk(f, p); }   // (no nearer: something it did not know of. Another way, not through there)
    d = toward(f, q.p); V3 c; if (q.kind != WK_WALK && panes::ahead(f.pos + V3(0, 1.35f, 0), d, 2.4f, c)) { w.glass = c; w.glassT = T; if (flatDist(f.pos, c) < 0.75f) d = V3(); }   // (glass across it: thinkCore sees to it)
    else if (q.kind == WK_VAULT) { if (f.mantleT < 0 && !f.air) { if (bodyAt(f.pos.x + d.x * 0.7f, f.pos.z + d.z * 0.7f, 0.1f, f.pos.y + 0.6f, f.pos.y + 1.3f) == 1) { if (T - w.jumpT > 0.4f) wayVaults++; w.jumpT = T; } } }
    return true; }
static bool wayNone(const Fighter& f, V3 p) { const Way& w = ways[f.id]; return WAYS && w.none && T - w.noneT < 6 && flatDist(w.goal, p) < 2.5f; }   // it has looked, and there is none
// the hands' part of it: glass broken, a sill climbed
static void wayHands(Fighter& f, FootIn& in, bool see) {
    if (!WAYS || f.id <= 0) return; Way& w = ways[f.id]; if (T - w.jumpT < 0.05f) in.jump = true; if (T - w.glassT > 0.05f || see) return;
    const V3 g = w.glass - f.pos; const float yw = atan2f(g.x, g.z); f.yaw = wrapPi(f.yaw + clampf(wrapPi(yw - f.yaw), -0.25f, 0.25f)); if (fabsf(wrapPi(yw - f.yaw)) > 0.3f) return; static float at[NSLOT]; if (T < at[f.id]) at[f.id] = 0; const float L = flatDist(f.pos, w.glass);
    if (L < 1.5f) { if (T - at[f.id] > 0.55f) { at[f.id] = T; in.melee = true; wayPanes++; } }   // (a fist or the butt of the gun: quieter than a shot)
}
static void wayReset() { for (Way& w : ways) w = Way(); sr.who = -1; waysMade = waysNone = waysCut = waySquares = wayPanes = wayVaults = 0; wayMs = 0; }
