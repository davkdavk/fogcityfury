#pragma once
// crafted.h - 3.6.10.25 ramps and jumps you build in free roam with your flowers.
// Part of game.cpp, which includes it after minis.h (the flowers) and before scene.h (which draws them).
//
// In free roam, in the car, BUILD RAMP (V; on a gamepad the right stick's click) puts a ramp on the ground ahead of
// you, pointing the way you are going, for 12 flowers. Held for half a second it is a big jump instead, for 30. It goes
// where there is room: on land, on ground that doesn't rise or fall too much along it, clear of buildings, walls,
// other ramps and the water. Otherwise nothing is spent and you are told why. Up to eight stand at once (a ninth
// takes the oldest away); they are gone when the track changes or free roam ends.
// The levels count every flower ever picked up (roamFlowersEver), so spending flowers never costs a level.
// Offline free roam only for now: online, the others' games would not have them.
namespace craft {
struct Kind { const char* name; int cost; float L, hw, rise; };
static const Kind KINDS[2] = { { "RAMP", 12, 9.0f, 2.6f, 1.6f }, { "BIG JUMP", 30, 14.0f, 3.2f, 3.6f } };
static const int MAXP = 8;
static const float HOLD = 0.45f;   // held this long: a big jump
struct Piece { float x, z, yaw, base; int kind; };
static std::vector<Piece> pieces;
static Mesh mesh[2]; static bool meshesBuilt = false;
static int worldGen = 0; static float holdT = -1; static bool placedThisHold = false;
static int made = 0, refused = 0; static float hintT = 0;   // (made, refused: the tests)

static bool active() { return state == RACE && exploreMode && !netRace && !nc.on && !showdownOn && countdown <= 0 && !trialMode && !W.space; }

// a ramp's shape about its foot: lateral x, forward z, up y (World::ramp's shape: the deck, the steel sides down into
// the ground), with yellow edges so it reads as something you built
static void buildMeshes() {
    for (int k = 0; k < 2; k++) {
        const Kind& K = KINDS[k]; MB m; float L = K.L, hw = K.hw, r = K.rise, lo = -2.5f;
        auto P = [&](float u, float v, float y) { return V3(v, y, u); };
        V3 deck(0.20f, 0.21f, 0.23f), steel(0.33f, 0.34f, 0.37f), yel(0.95f, 0.72f, 0.08f);
        m.quad(P(0, -hw, 0), P(0, hw, 0), P(L, hw, r), P(L, -hw, r), deck, 5);
        m.quad(P(L, -hw, r), P(L, hw, r), P(L, hw, lo), P(L, -hw, lo), steel, 5);
        m.quad(P(0, -hw, 0), P(L, -hw, r), P(L, -hw, lo), P(0, -hw, lo), steel, 5);
        m.quad(P(0, hw, 0), P(L, hw, r), P(L, hw, lo), P(0, hw, lo), steel, 5);
        // yellow edges along both sides and across the lip, a few cm proud of the deck
        for (float s : { -1.0f, 1.0f }) { float v0 = s * (hw - 0.22f), v1 = s * hw;
            m.quad(P(0, v0, 0.03f), P(0, v1, 0.03f), P(L, v1, r + 0.03f), P(L, v0, r + 0.03f), yel, 5); }
        { float u0 = L - 0.35f, y0 = r * u0 / L; m.quad(P(u0, -hw, y0 + 0.03f), P(u0, hw, y0 + 0.03f), P(L, hw, r + 0.03f), P(L, -hw, r + 0.03f), yel, 5); }
        mesh[k].upload(m, k ? "craft jump" : "craft ramp");
    }
    meshesBuilt = true;
}

static void removeFromWorld(const Piece& p) {
    for (size_t i = 0; i < W.ramps.size(); i++) { const Ramp& r = W.ramps[i]; if (r.x == p.x && r.z == p.z && r.base == p.base) { W.ramps.erase(W.ramps.begin() + i); return; } }
}
static void clearAll() { for (const Piece& p : pieces) removeFromWorld(p); pieces.clear(); }

static void refuse(const char* why) { refused++; say(why, SAY_WARN, 2.0f); tone(220, 0.12f, 0.3f, 2); }
static void place(int k) {
    const Kind& K = KINDS[k];
    if (roamFlowers < K.cost) { char s[80]; snprintf(s, sizeof s, "A %s IS %d FLOWERS: YOU HAVE %d", K.name, K.cost, roamFlowers); refuse(s); return; }
    float yaw = player.yaw, sp = len(V3(player.vel.x, 0, player.vel.z)), ca = cosf(yaw), sa = sinf(yaw);
    float d = clampf(14 + sp * 0.9f, 14, 45); float x = player.pos.x + sa * d, z = player.pos.z + ca * d;
    auto at = [&](float u, float v) { return V3(x + sa * u + ca * v, 0, z + ca * u - sa * v); };
    float hmin = 1e9f, hmax = -1e9f;
    for (float u : { 0.0f, K.L * 0.5f, K.L }) for (float v : { -K.hw, 0.0f, K.hw }) {
        V3 q = at(u, v); float h = W.H(q.x, q.z);
        if (W.HW(q.x, q.z) < 0.3f) { refuse("NO RAMP ON THE WATER"); return; }
        if (W.ground(q.x, q.z, h + 4) > h + 0.4f) { refuse("NO ROOM FOR A RAMP THERE"); return; }   // (a building, a wall, a ramp)
        hmin = std::min(hmin, h); hmax = std::max(hmax, h);
    }
    if (hmax - hmin > 1.8f) { refuse("TOO STEEP THERE FOR A RAMP"); return; }
    for (const Piece& p : pieces) if (flatDist(V3(p.x, 0, p.z), V3(x, 0, z)) < 7) { refuse("THERE IS A RAMP THERE ALREADY"); return; }
    if ((int)pieces.size() >= MAXP) { removeFromWorld(pieces.front()); pieces.erase(pieces.begin()); }
    Piece p{ x, z, yaw, W.H(x, z) - 0.15f, k };
    W.ramps.push_back({ p.x, p.z, ca, sa, K.L, K.hw, p.base, K.rise });
    pieces.push_back(p); made++;
    roamFlowers -= K.cost; saveCfg();
    char s[64]; snprintf(s, sizeof s, "%s BUILT  -%d FLOWERS", K.name, K.cost); say(s, SAY_GOOD, 1.6f); tone(660, 0.08f, 0.3f, 2); tone(990, 0.12f, 0.3f, 2, 0, 0.07f);
}

static bool held() {
    const Uint8* k = SDL_GetKeyboardState(nullptr);
    auto key = [&](int sc) { if (!sc) return false; for (int h : heldKeys) if (h == sc) return true; return k && k[sc] != 0; };
    return key(binds[B_CRAFT][0]) || key(binds[B_CRAFT][1]) || touchHolds(B_CRAFT) || (pad && plat::padButton(pad, plat::BT_RSTICK));
}
static void step(float dt) {
    if (W.gen != worldGen) { pieces.clear(); worldGen = W.gen; }   // (a new world: its ramps are its own)
    if (!active() || me.on) { if (!exploreMode && !pieces.empty()) clearAll(); holdT = -1; return; }
    hintT += dt;
    if (held()) {
        if (holdT < 0) { holdT = 0; placedThisHold = false; }
        holdT += dt; if (!placedThisHold && holdT >= HOLD) { place(1); placedThisHold = true; }
    } else { if (holdT >= 0 && !placedThisHold) place(0); holdT = -1; }
}
static void draw(Prog& p, bool lit) {
    if (pieces.empty()) return; if (!meshesBuilt) buildMeshes();
    for (const Piece& q : pieces) {
        if (lit && flatDist(V3(q.x, 0, q.z), camPos) > 600) continue;
        p.v3("uPaint", V3(1, 1, 1)); p.m4("uModel", mul(translate(V3(q.x, q.base, q.z)), rotY(q.yaw))); mesh[q.kind].draw();
    }
}
// a line under the flowers panel: what a ramp costs (free roam, in the car)
static void hud(float x, float y) {
    if (!active() || me.on) return;
    char b[96]; snprintf(b, sizeof b, "%s RAMP %d   HOLD: JUMP %d", padUI ? "{RS}" : keyName(binds[B_CRAFT][0]), KINDS[0].cost, KINDS[1].cost);
    ui.text(x + 14, y, 1.9f, roamFlowers >= KINDS[0].cost ? V3(0.95f, 0.8f, 0.3f) : V3(0.6f, 0.62f, 0.68f), b);
}
}   // namespace craft
