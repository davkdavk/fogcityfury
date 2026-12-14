// city.h - 5.0 THE CITY REMEMBERS. One loop through systems that never met:
//
//   you do something (a jump, a building brought down)  ->  the city records it, for good (a LINE, a SCAR)
//   -> your HEAT and your NAME rise  ->  the director answers with what the game already has: the Wardens come to the
//   noise; a rival who heard of your line drives it in front of you and dares you to better it; lose and the line is
//   theirs until you take it back  ->  a scar is a ramp next time you come  ->  a ramp is a new line.
//
// LINES. Every jump of yours in free roam is measured (take-off, landing, distance, time in the air, whether you came
// down on a roof, the weather). One that lands where no line yet ends is a discovery: it gets a name, a beacon, a
// place on the map, and the drive that made it is kept (the last seconds of your path). Run it again to better it.
// The weather is part of it: rain is worth more, a storm more still.
// SCARS. A building you hit with two rockets comes down (collapse.h). The city keeps it down: next time, its rubble
// has settled into a ramp across the lot. The newest three scars stand on each track (the shaders hide four lots, and
// one is kept for what you bring down today).
// THE DIRECTOR. Heat: what you have just done; it cools. Over the line, the Wardens drop in (jetdrop.h). Name: what you
// have done in all; with enough of it, and you near one of your lines, a rival calls you out on it: their car runs your
// own drive of it, sets a score from your best, and you have a while to beat it.
// RIVALS. Five, each with a car, a paint and a memory: every time you beat one they come back sharper.
//
// Kept beside the save (<save>.city-<track>): plain text. Offline free roam only: races and online games are as they
// were (the ramps a scar adds are taken out again), so every game still agrees. The 360 builds it too.
#pragma once
namespace city {

struct Line { V3 from, to; float dist = 0, air = 0, best = 0; int runs = 0, owner = -1, car = 0, wx = 0, roof = 0; std::string name; std::vector<float> path; };   // owner: -1 yours, else the rival who holds it; path: x y z yaw at 15 a second
struct Scar { float x = 0, z = 0; };
struct Rival { const char* name; int car, paint; float skill; };
static const Rival RIVALS[5] = { { "VEX", 1, 5, 0.86f }, { "MARROW", 2, 3, 0.90f }, { "THE DUCHESS", 0, 4, 0.94f }, { "KILOWATT", 3, 2, 0.98f }, { "SAINT NOBODY", 1, 7, 1.02f } };
static std::vector<Line> lines; static std::vector<Scar> scars; static float name_ = 0; static int beaten[5] = {}, lostTo[5] = {};
static float heat = 0; static std::string key; static bool active = false; static int heated = 0;   // (heated: the Wardens have come to your noise here once: the guide moves on)
static float huntAfter = 0, huntCool = 0; static int huntWho = 0; static bool hunting = false;
// (tests and the report)
static int found = 0, improved = 0, felled = 0, scarsUp = 0, rampsAdded = 0, wardenCalls = 0, callOuts = 0, wins = 0, losses = 0, loads = 0, saves = 0; static float lastScore = 0;

static std::string path() { std::string p = savePath(); return p.substr(0, p.size() - 3) + "city-" + key; }
static void save() {
    if (noSave || key.empty()) return; FILE* f = fopen(path().c_str(), "w"); if (!f) return; saves++;
    fprintf(f, "city 1\nname %.1f\nheated %d\n", name_, heated); for (int i = 0; i < 5; i++) fprintf(f, "rival %d %d %d\n", i, beaten[i], lostTo[i]);
    for (const Scar& s : scars) fprintf(f, "scar %.2f %.2f\n", s.x, s.z);
    for (const Line& l : lines) { fprintf(f, "line %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.1f %d %d %d %d %d %s\npath %d", l.from.x, l.from.y, l.from.z, l.to.x, l.to.y, l.to.z, l.dist, l.air, l.best, l.runs, l.owner, l.car, l.wx, l.roof, l.name.c_str(), (int)l.path.size());
        for (float v : l.path) fprintf(f, " %.2f", v); fprintf(f, "\n"); }
    fclose(f);
}
static void load() {
    lines.clear(); scars.clear(); name_ = 0; heated = 0; for (int i = 0; i < 5; i++) beaten[i] = lostTo[i] = 0;
    if (key.empty()) return; FILE* f = fopen(path().c_str(), "r"); if (!f) return; loads++;
    char w[32]; while (fscanf(f, "%31s", w) == 1) {
        if (!strcmp(w, "city")) { int v; if (fscanf(f, "%d", &v) != 1) break; }
        else if (!strcmp(w, "name")) { if (fscanf(f, "%f", &name_) != 1) break; }
        else if (!strcmp(w, "heated")) { if (fscanf(f, "%d", &heated) != 1) break; }
        else if (!strcmp(w, "rival")) { int i, a, b; if (fscanf(f, "%d %d %d", &i, &a, &b) != 3) break; if (i >= 0 && i < 5) { beaten[i] = a; lostTo[i] = b; } }
        else if (!strcmp(w, "scar")) { Scar s; if (fscanf(f, "%f %f", &s.x, &s.z) != 2) break; scars.push_back(s); }
        else if (!strcmp(w, "line")) { Line l; char nm[96] = "";
            if (fscanf(f, "%f %f %f %f %f %f %f %f %f %d %d %d %d %d %95[^\n]", &l.from.x, &l.from.y, &l.from.z, &l.to.x, &l.to.y, &l.to.z, &l.dist, &l.air, &l.best, &l.runs, &l.owner, &l.car, &l.wx, &l.roof, nm) != 15) break;
            l.name = nm; if (l.owner >= 5) l.owner = -1; lines.push_back(l); }
        else if (!strcmp(w, "path")) { int n = 0; if (fscanf(f, "%d", &n) != 1 || n < 0 || n > 4000) break; std::vector<float> p((size_t)n); bool ok = true; for (int i = 0; i < n && ok; i++) ok = fscanf(f, "%f", &p[i]) == 1; if (!ok) break; if (!lines.empty()) lines.back().path = p; }
        else break;
    }
    fclose(f);
}

// ---- names: two words from where and how it was made
static std::string nameFor(const Line& l) {
    static const char* A[] = { "LONG", "BLIND", "HOLY", "BROKEN", "QUIET", "LAST", "CROOKED", "IRON", "PAPER", "MIDNIGHT", "LUCKY", "DROWNED", "GOLDEN", "HOLLOW", "BURNING", "COLD" };
    static const char* N[] = { "MILE", "STAIR", "CROSSING", "PROMISE", "MISTAKE", "ARC", "SERMON", "SHORTCUT", "RUMOUR", "LETTER", "BRIDGE", "DEBT", "WINDOW", "ESCAPE", "ANSWER", "HALO" };
    unsigned h = (unsigned)(int)(l.from.x * 7.3f + l.from.z * 13.1f + l.to.x * 3.7f + l.to.z * 5.9f) * 2654435761u;
    const char* a = l.wx == W_STORM ? "STORM" : l.roof ? (h & 1 ? "ROOFTOP" : "HIGH") : A[(h >> 8) % 16];
    return std::string("THE ") + a + " " + N[(h >> 16) % 16];
}
static float wxMul(int wx) { return wx == W_STORM ? 1.5f : wx == W_RAIN ? 1.25f : wx == W_FOG ? 1.1f : 1.0f; }
static float scoreOf(float dist, float air, bool roof, int wx) { return (dist + air * 12 + (roof ? 40 : 0)) * wxMul(wx); }
static int lineAt(V3 from, V3 to) { for (int i = 0; i < (int)lines.size(); i++) if (flatDist(lines[i].from, from) < 16 && flatDist(lines[i].to, to) < 20) return i; return -1; }

// ---- scars: the newest three stand; each a ramp across its lot
static size_t rampBase = 0; static unsigned rampGen = ~0u;
static float scarRise(const World::Lot& l) { return clampf(2.2f + (l.top - l.gy) * 0.05f, 2.2f, 4.5f); }
static void scarMesh(const World::Lot& l, int li, Mesh& out) {   // up from the road's side (the lot's -z) to its back: you leave over the back of the row
    if (g_noGL) return; MB m; const float w = l.hx * 0.8f, rise = scarRise(l), z0 = -l.hz - 3.0f, z1 = l.hz; const V3 con(0.44f, 0.42f, 0.39f), dark = con * 0.7f;
    auto P = [&](float lx, float lz, float y) { V3 q = fall::fromLot(l, lx, lz); q.y = l.gy + y; return q; };
    V3 a0 = P(-w, z0, -0.3f), a1 = P(w, z0, -0.3f), b0 = P(-w, z1, rise), b1 = P(w, z1, rise), c0 = P(-w, z1, -0.5f), c1 = P(w, z1, -0.5f);
    m.quad(a0, a1, b1, b0, con, 3); m.quad(b0, b1, c1, c0, dark, 3); m.tri(a0, b0, c0, dark, 3); m.tri(a1, c1, b1, dark, 3);
    unsigned s = (unsigned)li * 2654435761u; auto rnd = [&]() { s = s * 1664525u + 1013904223u; return (s >> 8) / 16777216.0f; };
    for (int k = 0; k < 8; k++) { float v = rnd() * 2 - 1, side = (k & 1) ? 1.0f : -1.0f; V3 at = fall::fromLot(l, side * (w + 0.5f + rnd() * std::max(0.3f, l.hx - w)), v * l.hz * 0.9f);
        m.box(at.x, at.z, 0.7f + rnd() * 1.2f, 0.7f + rnd() * 1.2f, rnd() * 3.14f, l.gy - 0.5f, l.gy + 0.5f + rnd() * 1.3f, (k % 3 ? con : l.col) * (0.6f + 0.3f * rnd()), 3, dark, 3); }
    out.upload(m);
}
static void stripRamps() { if (rampGen == W.gen && W.ramps.size() > rampBase) W.ramps.resize(rampBase); }
static void raiseScars() {
    if (rampGen != W.gen) { rampGen = W.gen; rampBase = W.ramps.size(); } else W.ramps.resize(rampBase);
    scarsUp = rampsAdded = 0;
    for (int k = std::max(0, (int)scars.size() - 3); k < (int)scars.size() && fall::n < fall::MAXFALL - 1; k++) {
        int li = fall::lotAt(V3(scars[k].x, 0, scars[k].z)); if (li < 0 || fall::fallen(li)) continue; const World::Lot& l = W.lots[li]; if (hypotf(l.x - scars[k].x, l.z - scars[k].z) > 6) continue;
        fall::Fall& c = fall::f[fall::n]; c.lot = li; c.t0 = raceT - 100; c.lastDust = 1e9f; scarMesh(l, li, fall::rubble[fall::n]); fall::n++; scarsUp++;
        for (int i = 0; i < (int)W.boxes.size(); i++) { Box& b = W.boxes[i]; float bx, bz; fall::inLot(l, b.cx, b.cz, bx, bz); if (fabsf(bx) > l.hx + 0.5f || fabsf(bz) > l.hz + 0.5f || b.top <= l.gy - 1) continue; fall::keepTop.push_back({ i, b.top }); b.top = l.gy - 1.0f; }   // (nothing stands there now: the ramp is the ground)
        float cs = cosf(l.ang), sn = sinf(l.ang); V3 st = fall::fromLot(l, 0, -l.hz - 3.0f);
        Ramp r; r.x = st.x; r.z = st.z; r.sa = sn; r.ca = cs; r.len = 2 * l.hz + 3.0f; r.hw = l.hx * 0.8f; r.base = l.gy - 0.3f; r.rise = scarRise(l) + 0.3f; W.ramps.push_back(r); rampsAdded++;
    }
}

// ---- your drive, kept: the last seconds, fifteen samples a second
struct Samp { V3 p; float yaw, t; };
static Samp ring[160]; static int ringN = 0, ringAt = 0; static float sampT = 0, clockT = 0;
static void sample(float dt) { clockT += dt; if ((sampT -= dt) > 0) return; sampT = 1.0f / 15; ring[ringAt] = { player.pos, player.yaw, clockT }; ringAt = (ringAt + 1) % 160; ringN = std::min(ringN + 1, 160); }
static std::vector<float> pathSince(float t0) { std::vector<float> o; for (int k = ringN; k > 0; k--) { const Samp& s = ring[(ringAt - k + 160) % 160]; if (s.t < t0) continue; o.insert(o.end(), { s.p.x, s.p.y, s.p.z, s.yaw }); } return o; }

// ---- the rival: their car, running a line's kept drive
enum Ch { C_NONE, C_CALL, C_RUN, C_ANSWER };
static int ch = C_NONE, chLine = -1, chRival = 0; static float chT = 0, chTarget = 0, chCool = 20, chBest = 0; static Car rival; static bool rivalShown = false; static bool forceCall = false;
static bool rivalAt(const Line& l, float t) {   // their car t seconds along the line's path; false: past its end
    int n = (int)l.path.size() / 4; if (n < 2) return false; float u = t * 15; int i = (int)u; if (i >= n - 1) return false; float f = u - i; const float* a = &l.path[(size_t)i * 4]; const float* b = a + 4;
    V3 pa(a[0], a[1], a[2]), pb(b[0], b[1], b[2]); rival.pos = pa + (pb - pa) * f; rival.yaw = a[3] + wrapPi(b[3] - a[3]) * f; rival.vel = (pb - pa) * 15.0f; rival.vf = len(rival.vel);
    float hs = hypotf(rival.vel.x, rival.vel.z); rival.pitch = hs > 1 ? clampf(atan2f(rival.vel.y, hs), -0.6f, 0.6f) * 0.7f : 0; rival.wheelRot += rival.vf * (1.0f / 60) / 0.33f; rival.grounded = fabsf(rival.vel.y) < 2; return true;
}
static void drawRival(Prog& p, bool lit);
static float targetFor(const Line& l, int r) { return l.best * std::min(1.08f, RIVALS[r].skill + 0.03f * beaten[r]); }
static void callOut(int li) {
    const Line& l = lines[li]; unsigned h = (unsigned)(li * 7 + (int)name_); chRival = l.owner >= 0 ? l.owner : (int)(h % 5); chLine = li; ch = C_CALL; chT = 0; chBest = 0; callOuts++;
    rival = Car(); rival.type = RIVALS[chRival].car % NCARS; rival.paint = RIVALS[chRival].paint % NPAINT; rivalShown = rivalAt(l, 0);
    char b[112]; snprintf(b, sizeof b, l.owner >= 0 ? "%s IS BACK ON %s" : "%s CALLS YOU OUT ON %s", RIVALS[chRival].name, l.name.c_str()); say(b, SAY_WARN, 3.5f); tone(196, 0.3f, 0.45f, 1); tone(147, 0.5f, 0.45f, 1, 0, 0.25f);
}
static void endChallenge(bool won) {
    Line& l = lines[chLine]; char b[112];
    if (won) { wins++; beaten[chRival]++; l.owner = -1; name_ += 100; heat += 0.5f; snprintf(b, sizeof b, "%s WON'T FORGET THAT.  %s IS YOURS", RIVALS[chRival].name, l.name.c_str()); say(b, SAY_GOOD, 3.5f); tone(660, 0.1f, 0.4f, 2); tone(990, 0.25f, 0.4f, 2, 0, 0.1f); }
    else { losses++; lostTo[chRival]++; l.owner = chRival; l.best = std::max(l.best, chTarget); snprintf(b, sizeof b, "%s HOLDS %s NOW", RIVALS[chRival].name, l.name.c_str()); say(b, SAY_WARN, 3.5f); tone(220, 0.4f, 0.4f, 1, -60); }
    ch = C_NONE; chCool = 75; save(); if (won && !hunting) { huntCool = 0; huntAfter = 6; huntWho = chRival; }   // (beaten on a line, they come for you)
}

// ---- the hunt: a rival's car after yours, off the track, anywhere a car can go. Beat a rival on a line and they come for
// you; so does whoever holds most against you when your heat runs high. They ram. Lose them: get far away, get out of
// their sight for a while, or take a line they can't follow (a jump of a second and more in the air). Or a rocket.
static Car hunter; static int huntRival = 0, hunts = 0, escapes = 0, rams = 0, wrecked = 0, runDown = 0; static float huntT = 0, unseenT = 0, ramCool = 0, stuckT = 0, backT = 0, hunterVy = 0; static bool forceHunt = false;
static void huntEnd(const char* fmt, V3 col, float nm) { char b[112]; snprintf(b, sizeof b, fmt, RIVALS[huntRival].name); say(b, col, 3.0f); hunting = false; huntCool = 90; name_ = std::max(0.0f, name_ + nm); save(); }
static void huntStart(int r) {
    V3 fw(sinf(player.yaw), 0, cosf(player.yaw)); V3 at = player.pos; bool ok = false;
    for (int k = 0; k < 8 && !ok; k++) { float a = player.yaw + 3.14159f + (k % 2 ? 1 : -1) * 0.4f * ((k + 1) / 2); V3 q = player.pos + V3(sinf(a), 0, cosf(a)) * 60.0f; q.y = W.ground(q.x, q.z, player.pos.y + 3);
        if (W.HW(q.x, q.z) > -0.5f && fabsf(q.y - player.pos.y) < 8 && !solidAt(q + V3(0, 0.8f, 0), false)) { at = q; ok = true; } }
    if (!ok) return; hunting = true; huntRival = r; hunts++; huntT = unseenT = stuckT = backT = hunterVy = 0; ramCool = 1;
    hunter = Car(); hunter.type = RIVALS[r].car % NCARS; hunter.paint = RIVALS[r].paint % NPAINT; hunter.pos = at; hunter.yaw = atan2f(player.pos.x - at.x, player.pos.z - at.z); hunter.vf = 14; (void)fw;
    char b[112]; snprintf(b, sizeof b, "%s IS COMING FOR YOU", RIVALS[r].name); say(b, SAY_WARN, 3.0f); tone(98, 0.5f, 0.5f, 1); tone(92, 0.7f, 0.5f, 1, 0, 0.3f);
}
static void huntStep(float dt, bool driving) {
    Car& h = hunter; huntT += dt; ramCool = std::max(0.0f, ramCool - dt);
    V3 tgt = driving ? player.pos : me.on ? me.pos : player.pos; V3 to = tgt - h.pos; to.y = 0; float dist = len(to), want = atan2f(to.x, to.z), err = wrapPi(want - h.yaw);
    const float top = std::min(64.0f, 50.0f + 3.0f * beaten[huntRival]); float goal = clampf(fabsf(player.vf) + (dist > 14 ? 9.0f : 2.0f), 12.0f, top) * (fabsf(err) > 0.9f ? 0.45f : 1.0f);
    if (backT > 0) { backT -= dt; goal = -6; err = -err; }
    h.vf += clampf(goal - h.vf, -22 * dt, 13 * dt); h.yaw = wrapPi(h.yaw + clampf(err, -1.0f, 1.0f) * (1.9f * clampf(fabsf(h.vf) / 10, 0.25f, 1.0f)) * dt * (h.vf < 0 ? -1.0f : 1.0f)); h.steer = clampf(err, -0.5f, 0.5f);
    V3 fw(sinf(h.yaw), 0, cosf(h.yaw)), v = fw * h.vf, np = h.pos + v * dt; float imp = 0; bool hit = W.collide(np, v, 1.25f, imp);
    float g = W.ground(np.x, np.z, h.pos.y + 1.0f);
    if (g > h.pos.y + 1.1f || W.HW(np.x, np.z) < -0.8f) { np.x = h.pos.x; np.z = h.pos.z; g = W.ground(np.x, np.z, h.pos.y + 1.0f); hit = true; h.vf *= 0.3f; }   // (a wall, or the sea: not that way)
    if (hit) { h.vf *= 0.9f; float va = atan2f(v.x, v.z); if (len(v) > 1) h.yaw = wrapPi(h.yaw + clampf(wrapPi(va - h.yaw), -2.5f * dt, 2.5f * dt)); }
    if (fabsf(h.vf) < 2.5f && backT <= 0) { if ((stuckT += dt) > 1.6f) { stuckT = 0; backT = 1.3f; } } else stuckT = 0;
    if (h.pos.y > g + 0.05f) { hunterVy -= 22 * dt; np.y = std::max(g, h.pos.y + hunterVy * dt); h.grounded = np.y <= g + 0.05f; } else { np.y = g; hunterVy = 0; h.grounded = true; }
    h.pitch += (clampf((np.y - h.pos.y) / std::max(0.2f, fabsf(h.vf) * dt), -0.5f, 0.5f) * 0.8f - h.pitch) * std::min(1.0f, 8 * dt);
    h.vel = (np - h.pos) * (1 / std::max(dt, 1e-4f)); h.pos = np; h.wheelRot += h.vf * dt / 0.33f;
    if (h.grounded && fabsf(h.vf) > 10 && parts.size() < 4000 && fmodf(huntT, 0.08f) < dt) spawn(h.pos - fw * 1.6f + V3(0, 0.2f, 0), V3(0, 0.8f, 0), 0.7f, 0.5f, 1.6f, V3(0.6f, 0.58f, 0.55f), 0.3f);
    // ramming
    if (driving && dist < 3.4f && fabsf(h.pos.y - player.pos.y) < 1.6f && ramCool <= 0) { ramCool = 1.3f; rams++; hurtCar(player, 9 + fabsf(h.vf - player.vf) * 0.4f, player.pos + V3(0, 0.7f, 0)); player.vel = player.vel + fw * 4.5f; shake = std::max(shake, 0.45f); tone(90, 0.2f, 0.7f, 1, 150); h.vf *= 0.6f; }
    // a rocket of yours near them: wrecked
    for (auto& r : rockets) if (r.owner == -1 && len(r.p - (h.pos + V3(0, 0.7f, 0))) < 3.6f) { r.life = 0; blast(h.pos + V3(0, 0.8f, 0), h.vel * 0.3f, nearK(h.pos)); wrecked++; beaten[huntRival]++; huntEnd("%s IS WRECKED.  THEY'LL BE BACK, AND FASTER", SAY_GOOD, 120); return; }
    // lost them?
    bool sees = dist < 40 || canSee(h.pos + V3(0, 1.2f, 0), tgt + V3(0, 1.2f, 0), false); unseenT = sees ? 0 : unseenT + dt;
    if (player.dead) { if (ramCool > 0) { runDown++; lostTo[huntRival]++; huntEnd("RUN DOWN BY %s", SAY_WARN, -30); } else huntEnd("%s WATCHES YOU GO", SAY_INFO, 0); }   // (theirs only if they had just hit you)
    else if (dist > 170 || unseenT > 12) { escapes++; huntEnd("YOU LOST %s", SAY_GOOD, 80); }
    else if (huntT > 100) huntEnd("%s BACKS OFF.  FOR NOW", SAY_INFO, 40);
}

// ---- a jump of yours, landed
static void landed(V3 from, V3 to, float air, float t0, bool wet) {
    float dist = flatDist(from, to); if (air < 0.9f || dist < 10) return; if (wet) { say("SPLASHDOWN.  NO LINE IN THE SEA", SAY_INFO, 2.0f); return; }
    bool roof = W.ground(to.x, to.z, to.y + 0.5f) - W.H(to.x, to.z) > 2.5f; float sc = scoreOf(dist, air, roof, weather); lastScore = sc; char b[128];
    int li = lineAt(from, to);
    if (li < 0) { Line l; l.from = from; l.to = to; l.dist = dist; l.air = air; l.best = sc; l.runs = 1; l.car = player.type; l.wx = weather; l.roof = roof; l.name = nameFor(l); l.path = pathSince(t0 - 4.0f);
        lines.push_back(l); li = (int)lines.size() - 1; found++; name_ += 40 + sc * 0.25f; heat += 0.4f + sc / 300;
        snprintf(b, sizeof b, "LINE FOUND:  %s   %.0f M   %.0f", l.name.c_str(), dist, sc); say(b, SAY_COOL, 3.5f); tone(523, 0.1f, 0.4f, 2); tone(784, 0.1f, 0.4f, 2, 0, 0.09f); tone(1047, 0.3f, 0.4f, 2, 0, 0.18f); }
    else { Line& l = lines[li]; l.runs++; heat += sc / 400;
        if (ch == C_ANSWER && li == chLine) chBest = std::max(chBest, sc);
        if (sc > l.best + 0.5f && l.owner < 0) { l.best = sc; l.dist = dist; l.air = air; l.wx = weather; l.car = player.type; l.path = pathSince(t0 - 4.0f); improved++; name_ += 15;
            snprintf(b, sizeof b, "%s  BETTERED:  %.0f%s", l.name.c_str(), sc, weather == W_STORM ? "  (STORM X1.5)" : weather == W_RAIN ? "  (RAIN X1.25)" : ""); say(b, SAY_GOOD, 2.5f); }
        else { snprintf(b, sizeof b, "%s   %.0f  /  %.0f", l.name.c_str(), sc, ch == C_ANSWER && li == chLine ? chTarget : l.best); say(b, SAY_INFO, 2.0f); } }
    if (hunting && air >= 1.2f && flatDist(hunter.pos, to) > 18) { escapes++; heat += 0.2f; char e[112]; snprintf(e, sizeof e, "%%s COULDN'T FOLLOW YOU OVER %s", lines[li].name.c_str()); huntEnd(e, SAY_GOOD, 100); }   // (a line is a way out)
    if (ch == C_ANSWER && li == chLine && chBest > chTarget) endChallenge(true); else save();
}
// ---- a rocket of yours on a wall: twice on one building and it comes down, for good
static std::vector<std::pair<int, int>> hits;
static void rocketAt(V3 p) {
    if (!active) return; int li = fall::lotAt(p); if (li < 0 || fall::fallen(li)) return; const World::Lot& l = W.lots[li]; float lx, lz; fall::inLot(l, p.x, p.z, lx, lz); if (fabsf(lx) > l.hx + 2.5f || fabsf(lz) > l.hz + 2.5f) return;
    int n = 0; for (auto& h : hits) if (h.first == li) n = ++h.second; if (!n) { hits.push_back({ li, 1 }); n = 1; }
    if (n == 1) { say("THE BUILDING GROANS", SAY_INFO, 1.8f); tone(70, 0.6f, 0.5f, 0, -20); return; }
    if (!fall::collapse(V3(l.x, 0, l.z))) { if (n == 2) say("IT HOLDS.  THE CITY CAN ONLY LOSE SO MUCH IN A DAY", SAY_INFO, 2.5f); return; }
    felled++; scars.push_back({ l.x, l.z }); name_ += 60; heat += 0.7f; say("IT COMES DOWN.  THE CITY WILL REMEMBER", SAY_WARN, 3.0f); save();
}

// ---- the session: a free roam, offline, begins or ends
static bool skyTurned = false; static float skyCool = 0, coolFor = 0; static int skyWas = 0, skyTurns = 0;
static float lastRaceT = 1e9f; static unsigned gen = ~0u; static bool wasOn = false;
static bool wanted() { return state == RACE && exploreMode && !netRace && !nc.on && !showdownOn; }
static void enter() {
    active = wanted(); hits.clear(); ch = C_NONE; rivalShown = false; chCool = 6; heat = 0; ringN = 0; hunting = false; huntAfter = 0; huntCool = 40; skyTurned = false; skyCool = 30;
    if (!active) { stripRamps(); return; }
    std::string k = director::keyFor(W.id); if (k != key) { key = k; load(); }
    raiseScars();
}
// ---- style: a near miss (past another car, close and fast) and a drift held at speed feed the heat and the name
static int nearMisses = 0, drifts = 0; static float nearCool[NAI] = {}, driftT = 0;
static void style(float dt) {
    for (int i = 0; i < NAI; i++) { nearCool[i] = std::max(0.0f, nearCool[i] - dt); const Car& a = ai[i]; if (a.dead || nearCool[i] > 0) continue;
        float d = flatDist(a.pos, player.pos), rv = len(player.vel - a.vel); if (d > 2.9f || d < 1.6f || rv < 14 || fabsf(a.pos.y - player.pos.y) > 1.5f) continue;
        nearCool[i] = 4; nearMisses++; heat += 0.12f; name_ += 3; say("NEAR MISS  +HEAT", SAY_COOL, 1.2f); }
    if (player.grounded && player.slip > 2.2f && fabsf(player.vf) > 15) { driftT += dt; if (driftT >= 1.5f) { driftT = -1.5f; drifts++; heat += 0.1f; name_ += 2; say("DRIFT  +HEAT", SAY_COOL, 1.0f); } }
    else if (driftT > 0) driftT = 0; else driftT = std::min(0.0f, driftT + dt);
}
static void guideStepFx(float dt);
// ---- every step
static bool inAir = false; static V3 offAt; static float airS = 0, offT = 0, wardenCool = 30; static int wardensSeen = 0; static float beaconT = 0;
static void step(float dt) {
    bool on = wanted();
    if (on != wasOn || (on && (raceT < lastRaceT - 0.5f || gen != W.gen))) { wasOn = on; gen = W.gen; enter(); inAir = false; wardensSeen = jetdrop::downed + mini::killed; }
    lastRaceT = raceT; if (!active) return;
    heat = std::max(0.0f, heat - dt * 0.012f); chCool = std::max(0.0f, chCool - dt); wardenCool = std::max(0.0f, wardenCool - dt);
    { int w = jetdrop::downed + mini::killed; if (w > wardensSeen) { heat += 0.2f * (w - wardensSeen); name_ += 10.0f * (w - wardensSeen); } wardensSeen = w; }
    bool driving = !me.on && !player.dead && !jet::isRiding();
    if (driving) {
        sample(dt);
        if (!inAir && !player.grounded) { inAir = true; offAt = player.pos; offT = clockT; airS = 0; }
        else if (inAir) { airS += dt; if (player.grounded || player.afloat || player.sunk) { inAir = false; landed(offAt, player.pos, airS, offT, player.afloat || player.sunk || player.pos.y < 0.2f && W.H(player.pos.x, player.pos.z) < 0); } }
    } else inAir = false;
    if (driving) style(dt);
    guideStepFx(dt);
    // the director. Heat over the line: the Wardens come to the noise
    if (heat >= 1.0f && wardenCool <= 0 && driving && director::roamMinis) { V3 at = player.pos; if (jetdrop::spawnRoam(at, player.yaw) > 0) { wardenCalls++; if (!heated) { heated = 1; save(); } heat -= 0.6f; wardenCool = 70; say("THE WARDENS HEARD THAT", SAY_WARN, 2.5f); } else wardenCool = 8; }   // (not where the track's events say "roamminis off")
    // a rival: with a name made, and you by one of your lines (or one they took)
    if (ch == C_NONE && driving && (chCool <= 0 || forceCall) && (name_ >= 150 || forceCall)) {
        int best = -1; float bd = 90; for (int i = 0; i < (int)lines.size(); i++) { const Line& l = lines[i]; if (l.path.size() < 8 * 4) continue; float d = flatDist(V3(l.path[0], 0, l.path[2]), player.pos); if (d < bd && d > 12) { bd = d; best = i; } }
        if (best >= 0) { callOut(best); forceCall = false; }
    }
    // the hunt: after a line won from them; or, your heat high, whoever holds most against you
    huntCool = std::max(0.0f, huntCool - dt);
    if (huntAfter > 0 && (huntAfter -= dt) <= 0 && driving && !hunting) huntStart(huntWho);
    if (!hunting && driving && ch == C_NONE && ((heat >= 1.5f && huntCool <= 0 && name_ >= 250) || forceHunt)) { int r = 0; for (int i = 1; i < 5; i++) if (beaten[i] - lostTo[i] > beaten[r] - lostTo[r]) r = i; huntStart(r); forceHunt = false; if (hunting) heat -= 0.5f; else huntCool = 10; }
    if (hunting) huntStep(dt, driving);
    // the sky: heat held high turns the weather on you (and a storm is worth half as much again); cooled, it clears
    skyCool = std::max(0.0f, skyCool - dt);
    if (!W.space && !skyTurned && heat >= 1.2f && skyCool <= 0 && weather != W_STORM) { skyWas = weather; skyTurned = true; skyTurns++; coolFor = 0; turnWeather(weather == W_CLEAR || weather == W_FOG ? W_RAIN : W_STORM, 10); say("THE SKY TURNS ON YOU", SAY_INFO, 2.5f); }
    else if (skyTurned) { if (heat >= 1.4f && weather == W_RAIN && wxMixK >= 1) turnWeather(W_STORM, 10); coolFor = heat < 0.3f ? coolFor + dt : 0; if (coolFor > 25) { skyTurned = false; skyCool = 60; turnWeather(skyWas, 15); } }
    if (ch == C_CALL) { chT += dt; rivalShown = rivalAt(lines[chLine], 0); if (chT > 3.0f) { ch = C_RUN; chT = 0; } }
    else if (ch == C_RUN) { chT += dt; rivalShown = rivalAt(lines[chLine], chT);
        if (rival.grounded && rival.vf > 8 && parts.size() < 4000 && fmodf(chT, 0.1f) < dt) spawn(rival.pos + V3(0, 0.2f, 0), V3(0, 0.6f, 0), 0.6f, 0.5f, 1.5f, V3(0.6f, 0.58f, 0.55f), 0.3f);
        if (!rivalShown) { chTarget = targetFor(lines[chLine], chRival); ch = C_ANSWER; chT = 45; char b[112]; snprintf(b, sizeof b, "%s SET %.0f.  YOUR TURN", RIVALS[chRival].name, chTarget); say(b, SAY_WARN, 3.0f); } }
    else if (ch == C_ANSWER) { chT -= dt; if (chT <= 0) endChallenge(false); }
    // beacons: a thin column over each line's take-off near you (gold yours, red one a rival holds)
    if (!g_noGL && (beaconT -= dt) <= 0) { beaconT = 0.12f; V3 c = me.on ? me.pos : player.pos;
        for (const Line& l : lines) { if (flatDist(l.from, c) > 160 || parts.size() > 4200) continue; V3 col = l.owner >= 0 ? V3(5, 0.8f, 0.5f) : V3(5, 3.6f, 0.9f);
            spawn(l.from + V3(grng.r(-0.3f, 0.3f), 0.5f, grng.r(-0.3f, 0.3f)), V3(0, 5.5f, 0), 1.6f, 0.22f, 0, col, 0.9f, 1, 0); } }
}
static void drawRival(Prog& p, bool lit) { if (!active) return; if (rivalShown) drawCar(rival, p, lit); if (hunting) drawCar(hunter, p, lit); }
// ---- the map and the HUD
static void mapDots(float cx, float cy, float sc) { if (!active) return; for (const Line& l : lines) ui.rect(cx + l.from.x * sc - 2, cy + l.from.z * sc - 2, 5, 5, l.owner >= 0 ? V3(1, 0.3f, 0.2f) : V3(1, 0.85f, 0.25f)); if (rivalShown) ui.rect(cx + rival.pos.x * sc - 3, cy + rival.pos.z * sc - 3, 7, 7, V3(1, 0.2f, 0.2f)); if (hunting) ui.rect(cx + hunter.pos.x * sc - 4, cy + hunter.pos.z * sc - 4, 9, 9, V3(1, 0.1f, 0.1f)); }
static void guideHud(float Wd, float Hd);
static void hud(float Wd, float Hd) {
    if (!active) return; char b[112]; guideHud(Wd, Hd);
    float x = Wd / 2 - 150, y = 20; ui.rect(x - 70, y - 4, 370, 24, V3(0.02f, 0.03f, 0.06f), 0.62f); ui.text(x - 60, y, 2.0f, heat >= 1 ? V3(1, 0.35f, 0.2f) : V3(1, 0.8f, 0.3f), "HEAT");
    ui.rect(x, y + 2, 290, 12, V3(0.12f, 0.13f, 0.16f), 0.9f); float k = clampf(heat, 0, 1.5f) / 1.5f; ui.rect(x, y + 2, 290 * k, 12, heat >= 1 ? V3(1, 0.3f, 0.15f) : V3(1, 0.75f, 0.2f), 0.95f); ui.rect(x + 290 / 1.5f, y - 1, 3, 18, V3(1, 0.25f, 0.2f), 0.95f);   // (the red line at 1: the Wardens come)
    snprintf(b, sizeof b, "NAME %.0f      LINES %d      SCARS %d", name_, (int)lines.size(), (int)scars.size()); ui.text(Wd / 2, y + 24, 1.8f, V3(0.8f, 0.82f, 0.86f), b, 1);
    if (ch == C_CALL || ch == C_RUN) { snprintf(b, sizeof b, "%s  ON  %s", RIVALS[chRival].name, lines[chLine].name.c_str()); ui.text(Wd / 2, 100, 2.6f, V3(1, 0.35f, 0.25f), b, 1); }
    if (hunting) { snprintf(b, sizeof b, "%s IS ON YOU   %.0f M", RIVALS[huntRival].name, flatDist(hunter.pos, player.pos)); ui.text(Wd / 2, 126, 2.6f, V3(1, 0.25f, 0.2f), b, 1); }
    if (ch == C_ANSWER) { snprintf(b, sizeof b, "BEAT %s:  %.0f  ON  %s     %.0f S", RIVALS[chRival].name, chTarget, lines[chLine].name.c_str(), chT); ui.text(Wd / 2, 100, 2.6f, V3(1, 0.85f, 0.3f), b, 1); }
}
// ---- the guide: what to do next, how, and where (a marker on it). In order, each step kept once done on this track:
//   1 land a jump (the nearest ramp)   2 rockets (the nearest crate), then two into one building (the nearest)
//   3 heat to the red line, till the Wardens come   4 a name of 150   5 back to one of your lines: a rival calls you out
//   then: take back the lines the rivals hold, or better your own
struct Goal { int step = 0; const char* what = ""; char how[112] = ""; V3 at; bool has = false; const char* tag = ""; };
static int guideStep = 0; static V3 guideAt; static bool guideHas = false;   // (the report)
static const char* keyOf(int b, const char* pad, const char* touch) { return touchOn ? touch : padUI ? pad : keyName(binds[b][0] ? binds[b][0] : binds[b][1]); }
static Goal goal() {
    Goal g; V3 p = player.pos; float bd = 1e9f;
    auto nearest = [&](V3 q, const char* tag) { float d = flatDist(q, p); if (d < bd) { bd = d; g.at = q; g.has = true; g.tag = tag; } };
    if (lines.empty()) {
        g.step = 1; g.what = "LAND A JUMP";
        for (const Ramp& r : W.ramps) if (!r.sea && r.thick > 1e8f && r.rise > 1.0f) nearest(V3(r.x, W.ground(r.x, r.z, 60), r.z), "RAMP");
        snprintf(g.how, sizeof g.how, g.has ? "HIT THE MARKED RAMP FLAT OUT. A SECOND IN THE AIR MAKES A LINE IN YOUR NAME" : "FLY OFF A HILL FLAT OUT. A SECOND IN THE AIR MAKES A LINE IN YOUR NAME");
        return g;
    }
    if (scars.empty()) {
        g.step = 2; g.what = "BRING A BUILDING DOWN";
        int hitLot = -1; for (auto& h : hits) if (h.second == 1) hitLot = h.first;
        if (hitLot >= 0 && hitLot < (int)W.lots.size() && !fall::fallen(hitLot) && ammo > 0) { const World::Lot& l = W.lots[hitLot]; nearest(V3(l.x, l.gy + 4, l.z), "HIT IT AGAIN"); snprintf(g.how, sizeof g.how, "ONE MORE ROCKET INTO THE SAME BUILDING  (%s)", keyOf(B_FIRE, "{LB}", "ROCKET")); return g; }
        if (ammo <= 0) {
            for (const Crate& c : crates) if (c.cd <= 0) nearest(c.p, "ROCKETS");
            snprintf(g.how, sizeof g.how, "DRIVE THROUGH THE MARKED ROCKET CRATE: TWO ROCKETS EACH");
            if (!g.has) snprintf(g.how, sizeof g.how, "NO ROCKET CRATES ON THIS TRACK: PLACE SOME IN FCFEDIT");
            return g;
        }
        for (int i = 0; i < (int)W.lots.size(); i++) if (!fall::fallen(i) && W.lots[i].top - W.lots[i].gy > 8) nearest(V3(W.lots[i].x, W.lots[i].gy + 4, W.lots[i].z), "BUILDING");
        snprintf(g.how, sizeof g.how, "FACE THE MARKED BUILDING, FIRE TWO ROCKETS INTO IT  (%s)   %d ON BOARD", keyOf(B_FIRE, "{LB}", "ROCKET"), ammo);
        return g;
    }
    if (!heated) { g.step = 3; g.what = "GET THE WARDENS' ATTENTION";
        snprintf(g.how, sizeof g.how, "HEAT PAST THE RED LINE: JUMP, DRIFT, SHAVE PAST CARS, SHOOT WARDENS", (int)(heat * 100)); return g; }
    if (name_ < 150) { g.step = 4; g.what = "MAKE A NAME";
        snprintf(g.how, sizeof g.how, "NAME %.0f OF 150: NEW LINES, BETTER JUMPS, WARDENS, BUILDINGS", name_); return g; }
    int vs = 0; for (int i = 0; i < 5; i++) vs += beaten[i] + lostTo[i];
    if (!vs) { g.step = 5; g.what = "GO BACK TO ONE OF YOUR LINES";
        for (const Line& l : lines) if (l.path.size() >= 8 * 4) nearest(V3(l.path[0], l.path[1], l.path[2]), "YOUR LINE");
        snprintf(g.how, sizeof g.how, "DRIVE UP TO ITS RUN-UP: A RIVAL WILL CALL YOU OUT ON IT"); if (!g.has) { g.what = "LAND A LONGER JUMP"; snprintf(g.how, sizeof g.how, "YOUR LINES ARE TOO SHORT TO RACE: LAND A JUMP WITH A LONGER RUN-UP"); } return g; }
    g.step = 6;
    for (const Line& l : lines) if (l.owner >= 0) nearest(l.from, RIVALS[l.owner].name);
    if (g.has) { g.what = "TAKE YOUR LINES BACK"; snprintf(g.how, sizeof g.how, "RED BEACONS ARE LINES THE RIVALS HOLD: BEAT THEIR SCORE ON ONE"); }
    else { g.what = "THE CITY KNOWS YOU"; snprintf(g.how, sizeof g.how, "BETTER YOUR LINES IN RAIN OR STORM, FIND NEW ONES, KEEP THE RIVALS OFF"); }
    return g;
}
static float guideBeaconT = 0;
static void guideStepFx(float dt) {   // (step: a cyan column over where the guide points)
    if (ch != C_NONE || hunting) return; Goal g = goal(); guideStep = g.step; guideAt = g.at; guideHas = g.has; if (g_noGL || !g.has || (guideBeaconT -= dt) > 0 || parts.size() > 4200) return; guideBeaconT = 0.08f;
    spawn(g.at + V3(grng.r(-0.4f, 0.4f), 0.5f, grng.r(-0.4f, 0.4f)), V3(0, 7.0f, 0), 2.2f, 0.32f, 0, V3(0.6f, 3.5f, 5), 0.9f, 1, 0);
}
static void guideHud(float Wd, float Hd) {
    if (ch != C_NONE || hunting) return; Goal g = goal(); char b[160];
    const float w = std::min(900.0f, Wd - 600), x = Wd / 2 - w / 2, y = 64;
    ui.rect(x, y, w, 52, V3(0.02f, 0.03f, 0.06f), 0.62f);
    if (g.step <= 5) snprintf(b, sizeof b, "THE CITY  %d OF 5:  %s", g.step, g.what); else snprintf(b, sizeof b, "THE CITY:  %s", g.what);
    ui.text(Wd / 2, y + 6, 2.3f, V3(0.5f, 0.9f, 1), b, 1); ui.text(Wd / 2, y + 30, 1.6f, V3(0.85f, 0.87f, 0.92f), g.how, 1);
    if (!g.has) return; float sx, sy, cw; V3 top = g.at + V3(0, 6, 0); float dist = flatDist(g.at, player.pos);
    if (career::scr(top, Wd, Hd, sx, sy, cw) && sx > 40 && sx < Wd - 40 && sy > 130 && sy < Hd - 60) { snprintf(b, sizeof b, "%s  %dM", g.tag, (int)dist); float pulse = 0.65f + 0.35f * sinf(T * 6); ui.rect(sx - 6, sy - 6, 12, 12, V3(0.5f, 0.9f, 1), pulse); ui.text(sx, sy + 10, 1.9f, V3(0.5f, 0.9f, 1), b, 1, pulse); }
    else { V3 d = g.at - player.pos; float ang = atan2f(d.x, d.z) - atan2f(camTgt.x - camPos.x, camTgt.z - camPos.z);
        float ex = Wd / 2 + sinf(ang) * Wd * 0.40f, ey = Hd / 2 - cosf(ang) * Hd * 0.34f; snprintf(b, sizeof b, "%s  %dM", g.tag, (int)dist);
        ui.rect(ex - 8, ey - 8, 16, 16, V3(0.5f, 0.9f, 1), 0.9f); ui.text(ex, ey + 12, 1.9f, V3(0.5f, 0.9f, 1), b, 1); }
}
// ---- tests (--citytest N, added together): 1 a jump made from here, 2 two rockets on the nearest building, 4 a rival called now, 8 a hunt begun, 16 heat set high
static int testDo = 0; static bool testDone = false;
static void test() {
    if (!testDo || testDone || !active || raceT < 1.0f) return; testDone = true;
    if (testDo & 1) { V3 f = player.pos, d(sinf(player.yaw), 0, cosf(player.yaw)); for (int i = 0; i < 90; i++) { ring[i] = { f - d * (float)(90 - i) * 0.8f + V3(0, i > 60 ? 3.0f * sinf((i - 60) * 0.105f) : 0, 0), player.yaw, clockT - (90 - i) / 15.0f }; } ringN = 90; ringAt = 90; landed(f - d * 24.0f, f + d * 16.0f, 1.6f, clockT - 2.0f, false); }
    if (testDo & 2) { int li = -1; float bd = 1e9f; for (int i = 0; i < (int)W.lots.size(); i++) { float d = hypotf(W.lots[i].x - player.pos.x, W.lots[i].z - player.pos.z); if (d < bd && !fall::fallen(i)) { bd = d; li = i; } } if (li >= 0) { V3 p(W.lots[li].x, 0, W.lots[li].z); rocketAt(p); rocketAt(p); } }
    if (testDo & 4) forceCall = true;
    if (testDo & 8) forceHunt = true;
    if (testDo & 16) { heat = 1.3f; skyCool = 0; wardenCool = 200; }
}
// ---- the campaign (campaign.h): what the city remembers of a track, from its file; and a new game forgetting it
static void tally(int track, int* out) {   // out: lines yours, lines in all, scars, rivals beaten, name
    for (int i = 0; i < 5; i++) out[i] = 0; std::string k = director::keyFor(track); if (k.empty()) return;
    std::string p = savePath(); p = p.substr(0, p.size() - 3) + "city-" + k; FILE* f = fopen(p.c_str(), "r"); if (!f) return;
    char w[32]; float v; while (fscanf(f, "%31s", w) == 1) {
        if (!strcmp(w, "name")) { if (fscanf(f, "%f", &v) == 1) out[4] = (int)v; }
        else if (!strcmp(w, "rival")) { int i, a, b; if (fscanf(f, "%d %d %d", &i, &a, &b) == 3) out[3] += a; }
        else if (!strcmp(w, "scar")) out[2]++;
        else if (!strcmp(w, "line")) { float x; int o = -1; for (int j = 0; j < 9; j++) if (fscanf(f, "%f", &x) != 1) break; int r, ow; if (fscanf(f, "%d %d", &r, &ow) == 2) o = ow; out[1]++; if (o < 0) out[0]++; }
        int c; while ((c = fgetc(f)) != EOF && c != '\n') {}   // (the rest of the line)
    }
    fclose(f);
}
static void wipe(int track) {
    std::string k = director::keyFor(track); if (k.empty() || noSave) return;
    std::string p = savePath(); p = p.substr(0, p.size() - 3) + "city-" + k; remove(p.c_str());
    if (k == key) { key.clear(); lines.clear(); scars.clear(); name_ = 0; for (int i = 0; i < 5; i++) beaten[i] = lostTo[i] = 0; }
}
}  // namespace city
