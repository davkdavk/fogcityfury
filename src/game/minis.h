// ---- free roam: mini Wardens ----
// Now and then one drops out of the sky somewhere near you: a Warden built to your size. It hunts you, on foot or in
// the car (shooting at the car), and goes down to your guns, your fists or your bumper. Each leaves a few flowers on
// the ground; picked up, they add up to levels, and each level unlocks one of your attributes (PERKS). Offline only.
// They are fighters (fighter.h) in slots 1..4, with mini set: they walk, aim, shoot and die like the showdown's bots.
#pragma once
static bool netRoamNearest(V3 from, int& id, V3& pos, bool& onFoot); static V3 netRoamAnchor();   // (netroam.h) online roam: other players
static bool objNeedWardens();   // (3.6.10.48 objectives.h)
namespace mini {
static int& MAXN = cv::i("mini_most", 3, 0, 24, "the most mini Wardens near you on an island");                                     // at most this many about at once
static const float JET_CD = 12;                                // a jetpack burst, then this long to recharge
static float& FIRST = cv::f("mini_first", 25, 0, 3600, "seconds to the first landing in free roam"); static float& GAP_MIN = cv::f("mini_gap_least", 45, 1, 3600, "seconds between landings, at least"); static float& GAP_MAX = cv::f("mini_gap_most", 80, 1, 3600, "seconds between landings, at most");     // seconds to the first landing, then between landings: a group of three each time
static int& GROUP = cv::i("mini_group", 3, 1, 12, "how many land together");
struct Perk { int need; const char* name; const char* what; };
static const int NPERK = 8;
static const Perk PERKS[NPERK] = {
    { 10,  "TOUGH SKIN",     "125 HEALTH ON FOOT" },
    { 25,  "IRON LUNGS",     "SPRINT FOR LONGER" },
    { 45,  "STEADY AIM",     "TIGHTER SHOTS ON FOOT" },
    { 70,  "ARMOUR PLATING", "STEP OUT WITH 50 ARMOUR" },
    { 100, "HARD HITTER",    "YOUR SHOTS DO 30% MORE" },
    { 140, "REINFORCED CAR", "GUNFIRE DOES 30% LESS TO YOUR CAR" },
    { 190, "NITRO TANK",     "NITRO REFILLS 50% FASTER" },
    { 250, "GREEN THUMB",    "MINI WARDENS DROP TWICE THE FLOWERS" } };
struct Bloom { V3 p; int n; float age, yaw; int col; };
static std::vector<Bloom> blooms;
static int& flowers = roamFlowers; static int spawned = 0, killed = 0, picked = 0, rams = 0; static float spawnT = FIRST; static bool rammed[NSLOT] = {}; static int penalties = 0;   // rammed: this one was run down (no flowers; the Wardens fire on you)
static int jets = 0, group = 0; static bool outcar = false, hold = false, now = false, counted[NSLOT] = {};   // now: --minisnow (tests)
static float roofT = 35; static bool roofNow = false; static int roofSnipers = 0;   // 2.9.9.28 the next roof sniper; roofNow: --roofnow (tests)

static int level() { int l = 0; for (const Perk& p : PERKS) if (roamFlowersEver >= p.need) l++; return l; }   // (3.6.10.25 by the flowers ever picked: spending them on ramps never costs a level)
static bool has(int k) { return !netRace && level() > k; }
static uint16_t uid[NSLOT] = {}, uidNext = 1; static int remoteTgt[NSLOT] = { -1, -1, -1, -1, -1, -1, -1 };   // online roam: each one's id on the wire; the other player it is after (-1: you)
static bool active() { return state == RACE && exploreMode && !showdownOn && countdown <= 0 && (netRace ? nc.phase == net::ROAM : !nc.on); }   // offline free roam, or a roam server
static bool authority() { return !netRace || nc.hosts; }   // this game runs them (offline; online, the host)
static int alive() { int n = 0; for (int i = 1; i < NSLOT; i++) if (fighters[i].on && fighters[i].mini && fighters[i].alive && !q2Deep(fighters[i].pos)) n++; return n; }   // (6.5 the island's: the base's are its own, basewatch.h)
static FootIn baseThink(Fighter& f, float dt);

// the attributes the levels give: set every frame (and none of them online, where everyone is equal)
static void applyPerks() {
    footMaxHp = has(0) ? 125.0f : 100.0f; footLungs = has(1) ? 7.5f : 4.5f; footAimMul = has(2) ? 0.55f : 1.0f; footStartArmour = has(3) ? 50.0f : 0.0f;
    footDmgMul = has(4) ? 1.3f : 1.0f; carArmourMul = has(5) ? 0.7f : 1.0f; nitroMul = has(6) ? 0.67f : 1.0f;
}

static void reset() { blooms.clear(); spawnT = FIRST; for (bool& c : counted) c = false; for (int i = 1; i < NSLOT; i++) if (fighters[i].mini) fighters[i] = Fighter(), fighters[i].id = i; }

// somewhere near you to come down: a road 90-220 m away along the lap, a little off it, on dry open ground
static bool findSpot(V3& out, const V3* near = nullptr) {
    V3 a = netRace ? netRoamAnchor() : avatarPos(); int i0 = W.nearest(a.x, a.z, a.y);
    if (near) for (int tries = 0; tries < 20; tries++) {   // the next of a group: a few metres from the first
        float an = grng.r(0, 6.28f), r = grng.r(3, 8); V3 p(near->x + cosf(an) * r, 0, near->z + sinf(an) * r);
        if (W.HW(p.x, p.z) < 0.4f || W.dry(p.x, p.z)) continue; p.y = W.ground(p.x, p.z, W.H(p.x, p.z) + 1.0f); if (solidAt(p + V3(0, 1, 0), false)) continue; out = p; return true;
    }
    for (int tries = 0; tries < 30; tries++) {
        int d = (int)grng.r(90, 220) * (grng.r(0, 1) < 0.5f ? -1 : 1); if (now) d = 40;   // (tests: straight ahead, on the road)
        int i = ((i0 + d) % W.n + W.n) % W.n; if (W.inTun(i, 30)) continue;
        const TS& s = W.ts[i]; float lat = now ? 0.0f : grng.r(10, 26) * (grng.r(0, 1) < 0.5f ? -1 : 1);
        V3 p(s.x + s.tz * lat, 0, s.z - s.tx * lat); if (std::max(fabsf(p.x), fabsf(p.z)) > 700) continue;
        if (W.HW(p.x, p.z) < 0.4f || W.dry(p.x, p.z)) continue;
        p.y = W.ground(p.x, p.z, W.H(p.x, p.z) + 1.0f); if (solidAt(p + V3(0, 1, 0), false)) continue;
        out = p; return true;
    }
    return false;
}
static int place(V3 p);
static bool spawnOne(V3& where, bool next) {
    V3 p; if (!findSpot(p, next ? &where : nullptr)) return false; where = p; return place(p) > 0; }
static int place(V3 p) {   // one stood at p, facing you; its slot, or -1
    int k = -1; for (int i = 1; i < NSLOT; i++) if (!fighters[i].on) { k = i; break; } if (k < 0) return -1;
    Fighter& f = fighters[k]; V3 a = avatarPos();
    footSpawn(f, k, p, atan2f(a.x - p.x, a.z - p.z)); f.bot = true; f.mini = true; f.name = "MINI WARDEN"; f.paint = k % 2; f.hp = 70; f.gun = G_CHAIN; f.strafe = k % 2 ? 1.0f : -1.0f;
    counted[k] = false; rammed[k] = false; uid[k] = uidNext++; if (!uidNext) uidNext = 1; remoteTgt[k] = -1; spawned++;
    for (int j = 0; j < 24; j++) spawn(p + V3(0, 0.4f, 0), V3(grng.r(-6, 6), grng.r(1, 7), grng.r(-6, 6)), 0.7f, 0.25f, 0.6f, V3(0.75f, 0.70f, 0.62f), 0.7f, 0, -6);   // the dust of its landing
    sfx(p, 90, 0.5f, 0.9f, 0, -30); return k;
}
// a landing: usually one, sometimes two or three together (never more than MAXN about at once)
static void land(int want) {
    want = std::min(want, MAXN - alive()); V3 at; int n = 0;
    for (int j = 0; j < want; j++) if (spawnOne(at, j > 0)) n++;
    if (n > 0 && objNeedWardens()) say(n > 1 ? "MINI WARDENS LANDED NEARBY: FOLLOW THE RED LIGHTS" : "A MINI WARDEN LANDED NEARBY: FOLLOW THE RED LIGHT", SAY_WARN, 2.4f);   // (3.6.10.52 they landed unseen among the hills: the user found none on Hilltop)
}

// you ran one down. The flowers towards your next level are gone, and the nearest Warden fires a rocket at your car
// (from the sky if there are no Wardens)
static int rocketsFired = 0;
static void penalty() {
    if (trialMode) return;   // (time trial: no rockets)
    penalties++; int l = level(), floorN = l ? PERKS[l - 1].need : 0, lost = roamFlowersEver - floorN; roamFlowersEver = floorN; flowers = std::max(0, flowers - lost); saveCfg();
    char s[80]; snprintf(s, sizeof s, lost > 0 ? "RAN IT DOWN  -%d FLOWERS" : "RAN IT DOWN", lost); say(s, SAY_WARN, 2.5f);   // (the Wardens fire on you: INCOMING! says so)
    V3 at = player.pos + V3(0, 140, 0), dir(0, -1, 0); float best = 1e9f;
    for (int u = 0; u < mech::count(); u++) { V3 a, d; mech::muzzle(mech::unit[u], mechT, a, d); float L = len(a - player.pos); if (L < best) { best = L; at = a; dir = norm(player.pos + V3(0, 1, 0) - a); } }
    // from the nearest Warden wherever it stands, seen or not: it lobs the rocket over the town (lobCruise) and down on you
    Rocket r{ at, V3(dir.x * 12, 40, dir.z * 12), 25.0f, TGT_ME }; r.owner = -2; r.lob = 1; r.cruise = lobCruise(at, player.pos); rockets.push_back(r); rocketsFired++; tm.rocketsAtMe++;
    sfx(at, 160, 0.6f, 1.0f, 0, -60); incoming();   // (INCOMING!: the HUD points at it all the way in)
}
// one mini Warden's mind: close in to shooting range, circle you while it shoots in bursts
static FootIn think(Fighter& f, float dt) {
    FootIn in; if (!active() || hold) return in; if (q2Deep(f.pos)) return baseThink(f, dt); if (me.on && q2In) return in;   // (6.4.1 you are under the hills: it stands and waits)   // (hold: --minishold, tests: it stands still)
    V3 tp = avatarPos(), eye = f.pos + V3(0, 1.4f, 0); float d = flatDist(f.pos, tp); bool onFoot = me.on;
    { int rid; V3 rp; bool rf; remoteTgt[f.id] = -1;   // online roam: whoever is nearest, you or another player
      if (netRoamNearest(f.pos, rid, rp, rf) && flatDist(f.pos, rp) < d) { remoteTgt[f.id] = rid; tp = rp; d = flatDist(f.pos, rp); onFoot = rf; } }
    bool remote = remoteTgt[f.id] >= 0;
    f.strafeT -= dt; if (f.strafeT <= 0) { f.strafe = -f.strafe; f.strafeT = grng.r(1.0f, 2.6f); }
    f.stuckT += dt; if (f.stuckT > 0.5f) { if (f.wantMove && flatDist(f.pos, f.lastPos) < 0.3f) { f.strafe = -f.strafe; f.sideT = 0.8f; } f.lastPos = f.pos; f.stuckT = 0; }
    f.sideT = std::max(0.0f, f.sideT - dt);
    if (d > 300) return in;   // too far off to notice you
    {   // the jetpack: a short burst that carries it most of the way to you, then 12 s to recharge
        bool grounded = f.pos.y < W.ground(f.pos.x, f.pos.z, f.pos.y + 0.6f) + 0.1f; V3 to(tp.x - f.pos.x, 0, tp.z - f.pos.z); to = to * (1 / std::max(d, 0.01f));
        if (f.jetCD <= 0 && f.jetT <= 0 && grounded && d > 16 && d < 70 && canSee(eye, tp + V3(0, 1, 0), false)) {
            float sp = clampf((d - (onFoot ? 3.0f : 14.0f)) / 1.3f, 8, 24);
            f.vel = to * sp + V3(0, 7.0f, 0); f.pos.y += 0.12f; f.jetT = 0.6f; f.jetCD = JET_CD; f.yaw = atan2f(to.x, to.z); jets++;
            sfx(f.pos, 220, 0.45f, 0.7f, 2, 400);
        }
    }
    if (onFoot) {   // you on foot: it fights hand to hand, like you have to. It rushes in, punches, and sidesteps now and then
        if (!remote && f.id % 3 != 0 && bestGun(me) != G_FISTS && d > 3.0f && tgtAlive(0)) {   // 6.7 (the user: "The need to use their chainguns") you have a gun, so it uses its own: two in three hold off at 10 to 22 m and shoot; the third still comes for you with its fists
            f.gun = G_CHAIN; const bool see = d < 60 && canSee(eye, tp + V3(0, 1.2f, 0), true); f.target = see ? 0 : -1; const V3 fw = V3(tp.x - f.pos.x, 0, tp.z - f.pos.z) * (1 / std::max(d, 0.01f)), sd(fw.z, 0, -fw.x);
            V3 mv = !see || d > 22 ? fw : d < 10 ? fw * -0.7f + sd * (f.strafe * 0.5f) : sd * (f.strafe * 0.6f); if (f.sideT > 0) mv = sd * f.strafe; f.burstT += dt; in.fire = see && f.aimT > 0.5f && fmodf(f.burstT + f.id * 0.9f, 3.4f) < 1.3f; in.mx = mv.x; in.mz = mv.z; in.sprint = !see && d > 14; f.wantMove = true; return in; }
        f.gun = G_FISTS; f.target = !remote && d < 4 && tgtAlive(0) ? 0 : -1; if (remote && d < 2.4f) f.yaw = atan2f(tp.x - f.pos.x, tp.z - f.pos.z);   // (another player: it swings at them; their game takes the hit)
        V3 to(tp.x - f.pos.x, 0, tp.z - f.pos.z); to = to * (1 / std::max(d, 0.01f)); V3 side(to.z, 0, -to.x);
        V3 mv = d > 1.4f ? to : V3(); if (f.sideT > 0 || (d < 3 && fmodf(f.burstT, 3.0f) > 2.4f)) mv = mv + side * f.strafe;
        f.burstT += dt; in.mx = mv.x; in.mz = mv.z; in.sprint = d > 8; in.fire = d < 2.1f; f.wantMove = true; return in;
    }
    f.gun = G_CHAIN; int tg = FT_CAR; f.target = !remote && d < 75 && tgtAlive(tg) && canSee(eye, tgtPos(tg), false) ? tg : -1;   // you in the car: it shoots at the car
    bool shootRemote = remote && d < 75 && canSee(eye, tp + V3(0, 0.8f, 0), false); if (shootRemote) f.yaw = atan2f(tp.x - f.pos.x, tp.z - f.pos.z);   // (another player's car: their game decides if it hit)
    V3 to(tp.x - f.pos.x, 0, tp.z - f.pos.z); to = to * (1 / std::max(d, 0.01f)); V3 side(to.z, 0, -to.x);
    V3 mv = d > 24 ? to : d < 9 ? to * -0.7f + side * (f.strafe * 0.6f) : side * f.strafe; if (f.sideT > 0) mv = side * f.strafe;
    in.mx = mv.x; in.mz = mv.z; in.sprint = d > 45 && f.target < 0; f.wantMove = true;
    f.burstT += dt; in.fire = (f.target >= 0 || shootRemote) && fmodf(f.burstT, 2.4f) < 1.2f;
    return in;
}

// tests (--footai in free roam): you walk at the nearest mini Warden and shoot it
static FootIn youThink(Fighter& f, float dt) {
    FootIn in; (void)dt; int best = -1; float bd = 1e9f;
    for (int i = 1; i < NSLOT; i++) if (fighters[i].on && fighters[i].mini && fighters[i].alive) { float d = flatDist(f.pos, fighters[i].pos); if (d < bd) { bd = d; best = i; } }
    if (best < 0) {   // none about: go and pick up the nearest flowers
        const Bloom* nb = nullptr; float nd = 1e9f; for (const Bloom& b : blooms) { float d = flatDist(f.pos, b.p); if (d < nd) { nd = d; nb = &b; } }
        if (nb) { V3 to(nb->p.x - f.pos.x, 0, nb->p.z - f.pos.z); to = to * (1 / std::max(nd, 0.01f)); in.mx = to.x; in.mz = to.z; }
        return in;
    }
    if (forceGun > 0) {
        f.gun = forceGun;
        f.target = bd < 40 ? best : -1;
        in.fire = f.target >= 0;
        if (bd > 10) {
            V3 to(fighters[best].pos.x - f.pos.x, 0, fighters[best].pos.z - f.pos.z);
            to = to * (1 / bd);
            in.mx = to.x;
            in.mz = to.z;
        }
        return in;
    }                                                 // (--gun N: shoot it with that)
    f.gun = G_FISTS; f.target = bd < 4 ? best : -1;   // (no --gun: walk right up and punch)
    V3 to(fighters[best].pos.x - f.pos.x, 0, fighters[best].pos.z - f.pos.z); to = to * (1 / std::max(bd, 0.01f));
    if (bd > 1.3f) { in.mx = to.x; in.mz = to.z; in.sprint = bd > 6; } in.fire = bd < 2.2f; return in;
}
// flowers: walk or drive over them to pick them up
static void pickUp(float dt) {
    V3 a = avatarPos(); float reach = me.on ? 2.2f : 4.2f;
    for (size_t k = 0; k < blooms.size(); ) {
        Bloom& b = blooms[k]; b.age += dt;
        if (flatDist(a, b.p) < reach && fabsf(a.y - b.p.y) < 3) {
            int before = level(); flowers += b.n; roamFlowersEver += b.n; picked++; char s[64]; snprintf(s, sizeof s, "+%d FLOWERS", b.n); say(s, SAY_GOOD, 1.4f); tone(1320, 0.08f, 0.3f, 2); tone(1760, 0.1f, 0.3f, 2, 0, 0.06f);
            int after = level(); if (after > before) { const Perk& p = PERKS[after - 1]; snprintf(s, sizeof s, "LEVEL %d: %s - %s", after, p.name, p.what); say(s, SAY_GOOD, 4.0f); tone(880, 0.15f, 0.4f, 2); tone(1320, 0.25f, 0.4f, 2, 0, 0.12f); }
            saveCfg(); blooms.erase(blooms.begin() + k); continue;
        }
        if (b.age > 90) { blooms.erase(blooms.begin() + k); continue; }
        k++;
    }
}
static void step(float dt) {
    applyPerks();
    if (state == RACE && exploreMode && !player.dead && player.hp < 50 && grng.f() < dt * (4 + (50 - player.hp) * 0.4f)) {   // a hurt car smokes from under the bonnet, thicker as it gets worse
        V3 hood = player.pos + yawDir(player.yaw) * 1.4f + V3(0, 0.9f, 0); float k = (50 - player.hp) / 50;
        spawn(hood, V3(grng.r(-0.6f, 0.6f), grng.r(1.5f, 3.0f), grng.r(-0.6f, 0.6f)) + player.vel * 0.3f, grng.r(0.9f, 1.6f), 0.35f + 0.4f * k, 1.6f + k, V3(0.30f, 0.30f, 0.32f) * (1 - 0.6f * k), 0.5f, 0, 0.4f);
    }
    if (!active()) { roofT = 35; if (state != RACE || !exploreMode) for (int i = 1; i < NSLOT; i++) if (fighters[i].mini && !showdownOn) { fighters[i] = Fighter(); fighters[i].id = i; } return; }
    const bool under = me.on && q2In; if (under) spawnT = std::max(spawnT, 8.0f);   // (6.4.1 nobody lands, and no sniper takes a roof, while you are under the hills)
    if (!netRace && !nc.on && director::roamMinis && !under) {   // 2.9.9.28 (not where the track's event file turned roaming minis off) now and then (a minute or so apart, the first after half a minute) a sniper or two on a roof near you; three at most
        roofT -= dt; if (roofNow) { roofNow = false; roofT = 0; }
        if (roofT <= 0) { roofT = 55 + jetdrop::hf(jetdrop::roamSpawned, 5) * 40;
            if (jetdrop::roamCount() < 3) { V3 at = me.on ? me.pos : player.pos; float look = me.on ? footYaw : player.yaw; int n = jetdrop::spawnRoam(at, look);
                if (n > 0) { roofSnipers += n; say(n > 1 ? "SNIPERS ON A ROOF" : "SNIPER ON A ROOF", SAY_WARN, 2.2f); } } }
    }
    roamCarTarget = true; if (outcar && !me.on) { footLeaveCar(); outcar = false; }   // (--outcar, tests: on foot from the start)
    if (!authority()) {   // online, not the host: the host runs them; here only our bumper (reported to the host) and their jet flames
        for (int i = 1; i < NSLOT; i++) { Fighter& f = fighters[i]; if (!f.on || !f.mini || !f.remote) continue;
            if (f.jetT > 0) for (int j = 0; j < 3; j++) spawn(f.pos + V3(grng.r(-0.2f, 0.2f), 1.0f, grng.r(-0.2f, 0.2f)) - yawDir(f.yaw) * 0.25f, V3(grng.r(-1, 1), grng.r(-9, -5), grng.r(-1, 1)), 0.25f, 0.12f, 0.2f, V3(5, 2.6f, 0.7f), 1, 1, 0);
            static float sentT[NSLOT] = {}; sentT[i] -= dt;
            if (f.alive && !me.on && !player.dead && sentT[i] <= 0) { float sp = len(player.vel); V3 d = f.pos - player.pos, fw = yawDir(player.yaw); float u = d.x * fw.x + d.z * fw.z, lat = fabsf(d.x * fw.z - d.z * fw.x);
                if (sp > 7 && fabsf(d.y) < 2.2f && fabsf(u) < 3.0f && lat < 1.9f) { netRoamHit(i, 1, 999); sentT[i] = 1.0f; rams++; shake = std::max(shake, 0.3f); } }
        }
        pickUp(dt); return;
    }
    spawnT -= dt; if (now) { if (alive() == 0) land(group > 0 ? group : 1); now = false; spawnT = GAP_MAX; }
    // a group of three now and then, even with others still about, up to six at once (two groups); online, the protocol
    // carries four, so one group at a time there
    if (spawnT <= 0 && !director::roamMinis) spawnT = GAP_MIN;   // (2.9.7 the track's event file turned them off)
    if (spawned > 0 && alive() == 0 && objNeedWardens() && spawnT > 20) spawnT = 20;   // 3.6.10.48 none left and your objectives want more: the next lot within 20 s
    if (spawnT <= 0) { int cap = netRace ? 4 : 24;   /* (5.4.2 24, as it was: the slots grew to 51 for the battle royale) */ if (alive() + GROUP <= cap) land(GROUP); spawnT = grng.r(GAP_MIN, GAP_MAX); }
    for (int i = 1; i < NSLOT; i++) {
        Fighter& f = fighters[i]; if (!f.on || !f.mini) continue;
        f.jetCD = std::max(0.0f, f.jetCD - dt);
        if (f.jetT > 0) for (int j = 0; j < 3; j++) spawn(f.pos + V3(grng.r(-0.2f, 0.2f), 1.0f, grng.r(-0.2f, 0.2f)) - yawDir(f.yaw) * 0.25f, V3(grng.r(-1, 1), grng.r(-9, -5), grng.r(-1, 1)), 0.25f, 0.12f, 0.2f, V3(5, 2.6f, 0.7f), 1, 1, 0);   // its jetpack's flame
        if (f.alive && !me.on && !player.dead) {   // your bumper
            float sp = len(player.vel); V3 d = f.pos - player.pos, fw = yawDir(player.yaw); float u = d.x * fw.x + d.z * fw.z, lat = fabsf(d.x * fw.z - d.z * fw.x);   // (in the car's frame: along it, across it)
            if (sp > 7 && fabsf(d.y) < 2.2f && fabsf(u) < 3.0f && lat < 1.9f) { ramHit = true; damageFighter(f, 999, -1, player.vel * (1 / sp)); ramHit = false; rammed[i] = true; gibFighter(f, player.pos - player.vel * 0.2f); rams++; shake = std::max(shake, 0.3f); }
        }
        if (!f.alive && !counted[i] && rammed[i]) {   // run down: no flowers; you lose this level's; a Warden fires a rocket at you
            counted[i] = true; killed++; penalty();
        }
        if (!f.alive && !counted[i]) {   // beaten: a few flowers where it fell
            counted[i] = true; killed++; int n = 2 + (int)grng.r(0, 2.99f); if (has(7)) n *= 2;
            V3 q = f.pos; q.y = fGround(f, q, q.y + 0.6f); blooms.push_back({ q, n, 0, grng.r(0, 6.28f), (int)grng.r(0, 5.99f) });
            for (int j = 0; j < 30; j++) spawn(f.pos + V3(0, 1, 0), V3(grng.r(-5, 5), grng.r(1, 6), grng.r(-5, 5)), 0.5f, 0.08f, 0, V3(4, 2.6f, 0.8f), 1, 1, -9);   // sparks
        }
        if (f.alive && !q2Deep(f.pos) && objNeedWardens() && grng.f() < dt * 30) spawn(f.pos + V3(grng.r(-0.3f, 0.3f), 3 + grng.r(0, 40), grng.r(-0.3f, 0.3f)), V3(0, 6, 0), 0.8f, 0.45f, 0, V3(4, 0.5f, 0.3f), 0.9f, 1, 0);   // (3.6.10.52 a red light over each while your objectives want them, seen from across the town)
        if (!f.alive && f.deadT > 9) { f = Fighter(); f.id = i; }
        if (f.alive && !q2Deep(f.pos) && flatDist(f.pos, me.on && q2In ? q2Under : avatarPos()) > 420) { f = Fighter(); f.id = i; }   // left far behind: it gives up
    }
    pickUp(dt);
}

// the minimap: a red dot for each one about (in place of any announcement)
static void mapDots(float cx, float cy, float sc) {
    for (int i = 1; i < NSLOT; i++) {
        const Fighter& f = fighters[i];
        if (f.on && f.mini && f.alive && !q2Deep(f.pos)) {
            ui.rect(cx + f.pos.x * sc - 3.5f, cy + f.pos.z * sc - 3.5f, 7, 7, V3(0, 0, 0));
            ui.rect(cx + f.pos.x * sc - 2.5f, cy + f.pos.z * sc - 2.5f, 5, 5, V3(1, 0.25f, 0.15f));
        }
    }
}
static void drawBlooms(Prog& p, bool lit, float t) {
    if (!lit) return;
    for (const Bloom& b : blooms) {
        if (len(b.p - camPos) > 300) continue; float g = smooth(0, 0.6f, b.age);
        for (int j = 0; j < b.n; j++) {
            float a = b.yaw + j * 2.399f, r = j ? 0.35f + 0.18f * j : 0.0f, s = 0.22f * g * (0.85f + 0.15f * sinf(t * 3 + j));
            p.v3("uPaint", wfx::FLOWER_COL[(b.col + j) % 6]);
            p.m4("uModel", mul(translate(b.p + V3(cosf(a) * r, 0.02f + 0.08f * sinf(t * 2.5f + j), sinf(a) * r)), mul(rotY(a + t * 0.6f), scale(s, s, s)))); wfx::flowerMesh.draw();
        }
    }
}

// HUD: what you have and how far to the next level (free roam only)
static void hud(float x, float y) {
    int l = level(); char b[64]; panel(x, y, 300, l < NPERK ? 104 : 74, 0.7f);
    { float h = clampf(player.hp / 100, 0, 1), yy = y + (l < NPERK ? 80 : 50); V3 c = h > 0.5f ? V3(0.45f, 1, 0.5f) : h > 0.25f ? V3(1, 0.8f, 0.2f) : V3(1, 0.3f, 0.2f);   // your car's health (it smokes under half, and blows up at none)
      ui.text(x + 14, yy - 2, 1.9f, V3(0.75f, 0.8f, 0.9f), "CAR"); ui.rect(x + 64, yy, 222, 10, V3(0.15f, 0.2f, 0.3f), 0.9f); ui.rect(x + 64, yy, 222 * h, 10, c, 1); }
    snprintf(b, sizeof b, "FLOWERS %d   LEVEL %d", flowers, l); ui.text(x + 14, y + 10, 2.3f, V3(0.5f, 1, 0.55f), b);
    if (l < NPERK) { int lo = l ? PERKS[l - 1].need : 0, hi = PERKS[l].need; float u = clampf((roamFlowersEver - lo) / (float)(hi - lo), 0, 1);
        ui.rect(x + 14, y + 38, 272, 10, V3(0.15f, 0.2f, 0.3f), 0.9f); ui.rect(x + 14, y + 38, 272 * u, 10, V3(0.45f, 1, 0.5f), 1);
        snprintf(b, sizeof b, "NEXT: %s", PERKS[l].name); ui.text(x + 286, y + 52, 1.8f, V3(0.75f, 0.8f, 0.9f), b, 2); }
}
}   // namespace mini
// 6.7 (the user: "have narrower laser sights") each one's sight: a hair of red light along its barrels while it has somebody, or somewhere, to
// shoot at, to whatever it falls on. Drawn with the particles (scene.h)
namespace mini {
static bool sighting(const Fighter& f) { return f.on && f.mini && f.alive && f.gun == G_CHAIN && f.id > 0 && f.id < NSLOT && (f.target >= 0 || suppT[f.id] > T || spool[f.id] > 0.3f); }
static bool fxOn() { for (const Fighter& f : fighters) if (sighting(f)) return true; return false; }
static void fxQuads(std::vector<float>& pv, V3 R, V3 U, V3 cam) {
    static const float cu[6] = { -1, 1, 1, -1, 1, -1 }, cv_[6] = { -1, -1, 1, -1, 1, 1 }; auto put = [&](V3 c, V3 a, V3 b, bool streak, V3 col, float al) { for (int k = 0; k < 6; k++) { const V3 q = c + a * cu[k] + b * cv_[k]; const float d[11] = { q.x, q.y, q.z, cu[k], streak ? 0.0f : cv_[k], col.x, col.y, col.z, al, 0.37f, 1 }; pv.insert(pv.end(), d, d + 11); } };
    for (const Fighter& f : fighters) { if (!sighting(f) || len(f.pos - cam) > 90) continue; const V3 a = mech::miniMuzzle(f.pos, f.yaw, f.stride, f.run, f.aim, f.id, T);
        V3 to = f.target >= 0 ? tgtPos(f.target) + V3(0.10f * sinf(T * 1.7f + f.id), 0.08f * sinf(T * 2.3f + f.id * 2), 0.10f * cosf(T * 1.9f + f.id)) : suppT[f.id] > T ? suppAt[f.id] : a + yawDir(f.yaw) * 30; V3 d = to - a; float L = len(d); if (L < 0.3f) continue; d = d * (1 / L);
        const float reach = f.target >= 0 ? L : 60.0f; L = q2Deep(a) ? W.ctRay(a, d, reach) : std::min(rayWorld(a, d, reach, true), W.ctRay(a, d, reach)); const V3 b = a + d * L; const float hot = 0.55f + 0.45f * spool[f.id]; const V3 col = V3(2.6f, 0.08f, 0.05f) * hot;
        const int N = std::clamp((int)(L / 3) + 1, 1, 12); for (int s = 0; s < N; s++) { const V3 p0 = a + d * (L * s / N), p1 = a + d * (L * (s + 1) / N), mid = (p0 + p1) * 0.5f, F = norm(mid - cam); put(mid, norm(cross(d, F)) * std::max(0.003f, len(mid - cam) * 0.00055f), (p1 - p0) * 0.5f, true, col, 0.6f); }
        const float ds = std::max(0.022f, len(b - cam) * 0.0020f); put(b - d * 0.02f, R * ds, U * ds, false, col * 1.7f, 0.9f); } }
}
static void miniReset() { mini::reset(); }
// 2.6.3: a rocket of ours near mini Wardens (free roam's, and those that jetted off a roof): it goes off, and the burst
// hurts every one near it (a direct hit takes one down)
static bool miniNear(V3 p, float r) {
    for (int i = 1; i < NSLOT; i++) { const Fighter& f = fighters[i]; if (f.on && f.mini && f.alive && len(f.pos + V3(0, 1.1f, 0) - p) < r + 0.5f) return true; }
    for (int k = 0; k < jetdrop::count(); k++) if (len(jetdrop::posOf(k) + V3(0, 1.1f, 0) - p) < r + 0.5f) return true;
    for (int k = 0; k < polar::count(); k++) if (len(polar::posOf(k) + V3(0, 1.3f, 0) - p) < r + 1.0f) return true;   // (2.9.9.19 a polar bear)
    for (int k = 0; k < sandel::count(); k++) if (len(sandel::posOf(k) - p) < r + 5.0f) return true;   // (2.9.9.20 the Sand Elemental: a big target)
    for (int k = 0; k < eyes::count(); k++) if (len(eyes::posOf(k) - p) < r + 2.0f) return true;   // (2.9.9.24 an eyeball)
    for (int k = 0; k < cactus::count(); k++) { V3 q = cactus::posOf(k) - p; q.y *= 0.35f; if (len(q) < r + 4.0f) return true; }   // (3.6.10.52 the Giant Cactus, tall)
    return false;
}
static void blastMinis(V3 p, float r, float dmg, int by) {   // (by: 0 ours, -1 a bot's: 2.9.9.15)
    for (int i = 1; i < NSLOT; i++) { Fighter& f = fighters[i]; if (!f.on || !f.mini || !f.alive || (f.remote && by != 0)) continue; V3 d = f.pos + V3(0, 1.0f, 0) - p; float L = len(d); if (L > r) continue;
        V3 dir = L > 0.05f ? d * (1 / L) : V3(0, 1, 0); bool was = f.alive; damageFighter(f, dmg * (1 - 0.6f * L / r), by, dir); if (was && !f.alive && by != 0) tm.aiMiniKills++; if (!f.alive && !f.remote && L < r * 0.5f) gibFighter(f, p); }
    jetdrop::blastAt(p, r, dmg * 0.7f, by == 0); polar::blastAt(p, r); sandel::blastAt(p, r); eyes::blastAt(p, r); if (by == 0) cactus::blastAt(p, r);
}
// 2.9.9.12 the nearest mini Warden within range of p (a rocket locked on to minis), and the nearest in the half ahead of
// `from` facing f (what a rocket of ours locks on to first)
static bool miniNearest(V3 p, float range, V3& at) {
    float best = range; bool any = false; auto look = [&](V3 q) { float L = len(q - p); if (L < best) { best = L; at = q; any = true; } };
    for (int i = 1; i < NSLOT; i++) { const Fighter& f = fighters[i]; if (f.on && f.mini && f.alive) look(f.pos + V3(0, 1.1f, 0)); }
    for (int k = 0; k < jetdrop::count(); k++) look(jetdrop::posOf(k) + V3(0, 1.1f, 0));
    for (int k = 0; k < polar::count(); k++) look(polar::posOf(k) + V3(0, 1.3f, 0));   // (2.9.9.19 and polar bears)
    for (int k = 0; k < sandel::count(); k++) look(sandel::posOf(k));   // (2.9.9.20 and the Sand Elemental)
    for (int k = 0; k < eyes::count(); k++) look(eyes::posOf(k));   // (2.9.9.24 and Eyeball Nate)
    for (int k = 0; k < cactus::count(); k++) look(cactus::posOf(k));   // (3.6.10.52 and the Giant Cactus)
    return any;
}
static bool miniInFront(V3 from, V3 f, float range, V3& at) {
    float best = range; bool any = false; auto look = [&](V3 q) { V3 d = q - from; float L = len(d); if (L < best && L > 0.5f && dot(d, f) > 0) { best = L; at = q; any = true; } };
    for (int i = 1; i < NSLOT; i++) { const Fighter& g = fighters[i]; if (g.on && g.mini && g.alive) look(g.pos + V3(0, 1.1f, 0)); }
    for (int k = 0; k < jetdrop::count(); k++) look(jetdrop::posOf(k) + V3(0, 1.1f, 0));
    for (int k = 0; k < polar::count(); k++) look(polar::posOf(k) + V3(0, 1.3f, 0));   // (2.9.9.19 and polar bears)
    for (int k = 0; k < sandel::count(); k++) look(sandel::posOf(k));   // (2.9.9.20 and the Sand Elemental)
    for (int k = 0; k < eyes::count(); k++) look(eyes::posOf(k));   // (2.9.9.24 and Eyeball Nate)
    for (int k = 0; k < cactus::count(); k++) look(cactus::posOf(k));   // (3.6.10.52 and the Giant Cactus)
    return any;
}
static bool miniAhead(V3 p, V3 dir, V3& at) {   // the nearest mini Warden within 120 m and 35 degrees of where a rocket of ours is heading
    float best = 120; bool any = false; auto look = [&](V3 q) { V3 d = q - p; float L = len(d); if (L < best && L > 0.5f && dot(d, dir) > 0.82f * L) { best = L; at = q; any = true; } };
    for (int i = 1; i < NSLOT; i++) { const Fighter& f = fighters[i]; if (f.on && f.mini && f.alive) look(f.pos + V3(0, 1.1f, 0)); }
    for (int k = 0; k < jetdrop::count(); k++) look(jetdrop::posOf(k) + V3(0, 1.1f, 0));
    for (int k = 0; k < polar::count(); k++) look(polar::posOf(k) + V3(0, 1.3f, 0));   // (2.9.9.19 and polar bears)
    for (int k = 0; k < sandel::count(); k++) look(sandel::posOf(k));   // (2.9.9.20 and the Sand Elemental)
    for (int k = 0; k < eyes::count(); k++) look(eyes::posOf(k));   // (2.9.9.24 and Eyeball Nate)
    for (int k = 0; k < cactus::count(); k++) look(cactus::posOf(k));   // (3.6.10.52 and the Giant Cactus)
    return any;
}
