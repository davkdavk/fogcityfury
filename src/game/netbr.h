// netbr.h - Pub Dick's BG online: the game's side of pubdicksbg-server (src/brserver.cpp; the wire format is net.h's
// Br* structs). Included by game.cpp after br.h, netshd.h and serverlist.h.
//
// The server keeps the lobby and the match: its seed, island, weather and clock, who is in each of the 25 places, who
// is down, which crates are open, the winner. Here: the match is built from the seed exactly as every other game
// builds it (br.h start, grng seeded), the fog moves by the server's clock (br::netClock), our own fighter is run as it
// is offline and reported 30 times a second, and the others are drawn from what the server relays. If the server
// makes our game the host, the bots are ours to run too (br.h think, stepAir) and we report them as well.
// Health is the victim's to keep: we report what our fighters have dealt each place in total, and take off our own
// what the server says the others have dealt them (BrSlot::taken). A crate we stand at is claimed; the server gives
// it to the first claim, and the one it is given to gets its contents (br::openCrate with a fighter).
// Places and fighters: our place is fighters[0]; the others follow round in order (local = place - ours, mod the
// count). Watching (we came after the drop), fighters[0] is place 0, run by its own game, and the camera follows
// someone standing.
#pragma once
namespace brn {
static bool on = false, connected = false, ready = false, autoReady = false, wanted = false;   // wanted: --brconnect (tests)
static int sock = -1, id = -1, mySlot = -1, NP = 0; static sockaddr_in addr;   // NP: places in this match
static char host[96] = "", error[64] = "";
static float sinceRecv = 0, sinceJoin = 9, connectT = 0, meT = 0, botT = 0, serverAge = 0, watchT = 0;
static uint32_t meSeq = 0, botSeq = 0, lastTick = 0, inSeed = 0; static float serverT = 0;
static net::BrState st; static bool got = false, fresh = false; static net::BrNames names; static bool namesGot = false;
static int localOf[net::BR_MAX], slotOf[NSLOT]; static char nm[net::BR_MAX][net::NAMELEN + 1];
static uint16_t grantsSeen = 0; static uint32_t takenSeen[net::BR_MAX]; static int claim[NSLOT];
static bool hosting = false;
static int voteI = 0, voteM = 0;   // 5.0 our lobby votes: island (0 none, 1..4), mode (0 none, 1 the battle royale, 2 domination)
struct NetF { V3 pos, vel; float yaw = 0, age = 0; uint8_t fireSeq = 0, move = 0; bool seen = false, aim = false, roll = false; };
static NetF nf[NSLOT];
// test metrics
static int matches = 0, grantsMine = 0, claimsSent = 0, remoteMoves = 0, hostedFrames = 0, maxPeople = 0, overSeen = 0; static float dmgIn = 0;

static bool inMatch() { return inSeed != 0 && br::on && br::net; }
static int slotOfLocal(int i) { return i >= 0 && i < NSLOT && inMatch() ? slotOf[i] : -1; }
static int localOfSlot(int s) { return s >= 0 && s < NP ? localOf[s] : -1; }

static void close(const char* why) {
    if (sock >= 0) { if (connected) { net::Header h = net::header(net::C_LEAVE, (uint8_t)id); for (int k = 0; k < 2; k++) net::sendTo(sock, addr, &h, sizeof h); } net::closeSock(sock); }
    sock = -1; on = connected = false; id = -1; got = namesGot = false; inSeed = 0; mySlot = -1; hosting = false;
    snprintf(error, sizeof error, "%s", why ? why : "");
}
// leave the server: back to the title (a match we were in is over for us)
static void leave(const char* why) {
    close(why); if (br::on) { br::stop(); footReset(); } shdSpectate = false; carHidden = false; for (auto& f : fighters) f.remote = false;
    state = TITLE; setupCars(false); footMouseFire = false;
}
static bool connect(const char* h) {
    close(""); snprintf(host, sizeof host, "%s", h);
    std::string full = h; if (full.find(':') == std::string::npos) full += ":" + std::to_string(net::BR_PORT);   // (no port: the battle royale's)
    if (!net::resolve(full.c_str(), addr)) { snprintf(error, sizeof error, "CANNOT RESOLVE ADDRESS"); return false; }
    sock = net::openUdp(0); if (sock < 0) { snprintf(error, sizeof error, "CANNOT OPEN SOCKET"); return false; }
    on = true; connected = false; connectT = 0; sinceJoin = 9; sinceRecv = 0; meSeq = botSeq = 0; lastTick = 0; ready = autoReady; error[0] = 0; return true;
}

// ---- what our games say about a fighter ----
static net::BrFoot footOf(const Fighter& f) {
    net::BrFoot s; memset(&s, 0, sizeof s);
    s.x = f.pos.x; s.y = f.pos.y; s.z = f.pos.z; s.vx = f.vel.x; s.vy = f.vel.y; s.vz = f.vel.z; s.yaw = f.yaw;
    s.hp = lz::burnt(f) ? (uint8_t)(200 + f.burnC) : (uint8_t)clampf(ceilf(f.hp), 0, 255); s.armour = (uint8_t)clampf(ceilf(f.armour), 0, 255); s.gun = (uint8_t)f.gun; s.fireSeq = (uint8_t)(f.shots & 255);
    s.flags = (f.on ? net::FF_ON : 0) | (f.alive ? net::FF_ALIVE : 0) | (f.aim > 0.5f ? net::FF_AIM : 0) | (f.rollT > 0 ? net::FF_ROLL : 0) | (f.sprinting ? net::FF_SPRINT : 0) | (f.gibbed ? net::FF_GIB : 0) | (f.reloadT > 0 ? net::FF_RELOAD : 0);
    int ts = slotOfLocal(f.target); s.target = ts >= 0 ? (uint8_t)ts : net::NOBODY; s.move = footMoveBits(f); s.air = (uint8_t)br::air_[f.id].ph;
    for (int g = G_PISTOL; g < NGUNS && g < 8; g++) if (f.ammo[g] > 0) s.guns |= (uint8_t)(1 << g);
    { int k = br::carRiderOf(f.id); s.veh = k >= 0 ? (uint8_t)(k + 1) : 0; if (br::driving(f.id)) s.flags |= net::FF_ON; }   // (0.62 in a car: its place is the car's; still in the match)
    return s;
}
static void dealtOf(const Fighter& f, uint16_t* d) {
    for (int s = 0; s < net::BR_MAX; s++) { int i = localOfSlot(s); d[s] = i >= 0 && fighters[i].remote ? (uint16_t)((uint32_t)(f.dealtTo[i] * 10.0f) & 0xFFFF) : 0; }
}
static uint8_t killedByOf(const Fighter& f) { if (f.alive) return net::NOBODY; int s = f.hitBy >= 0 && f.hitBy != f.id && f.hitByT < 10 ? slotOfLocal(f.hitBy) : -1; return s >= 0 ? (uint8_t)s : net::NOBODY; }

// ---- the match: in it from the server's seed ----
static void setOwners() {   // who runs which fighter: us ours, the host the bots, everyone else their own
    hosting = st.host == id;
    for (int s = 0; s < NP; s++) {
        int i = localOf[s]; Fighter& f = fighters[i]; bool bot = st.p[s].pid == net::BR_BOT, mineS = s == mySlot;
        bool wasRemote = f.remote; f.remote = !(mineS || (bot && hosting)); f.bot = mineS ? footAuto : bot;
        if (wasRemote && !f.remote && bot) {   // a bot just became ours (the host left): it carries on from where it was reported, with the gun it had
            const net::BrSlot& o = st.p[s]; f.pos = V3(o.s.x, o.s.y, o.s.z); f.vel = V3(o.s.vx, o.s.vy, o.s.vz); f.yaw = o.s.yaw; f.hp = o.s.hp; f.armour = o.s.armour; f.alive = (o.s.flags & net::FF_ALIVE) != 0;
            int g = o.s.gun % NGUNS; if (g != G_FISTS && f.ammo[g] <= 0) { f.ammo[g] = std::max(1, GUNS[g].clip * 2); fillMag(f, g); } selectGun(f, g); br::air_[i].ph = o.s.air <= br::P_GROUND ? o.s.air : br::P_GROUND; br::brain[i] = br::Brain();
        }
        if (!wasRemote && f.remote) nf[i].seen = false;
    }
}
static void enterMatch() {
    inSeed = st.seed; matches++; NP = std::max(1, std::min((int)st.players, (int)NSLOT)); mySlot = -1;
    for (int s = 0; s < NP; s++) if (st.p[s].pid == id) mySlot = s;
    for (int s = 0; s < net::BR_MAX; s++) localOf[s] = -1; for (int i = 0; i < NSLOT; i++) slotOf[i] = -1;
    for (int s = 0; s < NP; s++) { int i = mySlot >= 0 ? (s - mySlot + NP) % NP : s; localOf[s] = i; slotOf[i] = s; }
    br::players = NP;
    for (int k = 0; k < 3 && connected; k++) { net::BrMe m; memset(&m, 0, sizeof m); m.h = net::header(net::C_BRME, (uint8_t)id); m.seq = ++meSeq; m.ready = 2; m.claim = 0xFFFF; m.killedBy = net::NOBODY; net::sendTo(sock, addr, &m, sizeof m); }   // (building the island: wait for us)
    if (st.mode == 1) br::startDom(st.track, st.weather, st.seed); else br::start(st.track, st.weather, st.seed);   // (5.0 domination too)
    for (int s = 0; s < NP; s++) {
        int i = localOf[s]; Fighter& f = fighters[i]; f.name = nm[s];
        if (s == mySlot) snprintf(nm[s], sizeof nm[s], "YOU"); else if (namesGot && names.seed == st.seed) { memcpy(nm[s], names.name[s], net::NAMELEN); nm[s][net::NAMELEN] = 0; } else snprintf(nm[s], sizeof nm[s], "..."); if (namesGot && names.seed == st.seed) f.paint = names.paint[s] % NPAINT; else if (s == mySlot) f.paint = player.paint;
        f.remote = true; nf[i] = NetF(); takenSeen[s] = st.p[s].taken;
    }
    for (auto& c : claim) c = -1;
    setOwners(); grantsSeen = st.ngrants; serverT = st.matchT; serverAge = 0;
    shdSpectate = mySlot < 0; shdWatch = 0; watchT = 0;
    if (mySlot < 0) say("WATCHING  -  YOU DROP IN NEXT MATCH", SAY_INFO, 4); else say("THE DOOR OPENS OVER LAND", SAY_INFO, 3);
}
static void nextWatch() {   // the camera on the next one standing
    if (!inMatch()) return;
    for (int k = 1; k <= NP; k++) { int i = (shdWatch + k) % NP; if (fighters[i].on && fighters[i].alive && !br::hidden(i)) { shdWatch = i; footYaw = fighters[i].yaw; camInit = false; return; } }
}

// one frame of what the server says, during a match
static void apply(float dt) {
    if (!inMatch()) return;
    if (br::mode == 1) { if (!hosting) { br::score[0] = st.domScore[0]; br::score[1] = st.domScore[1]; } if (st.domWinner != net::NOBODY && br::stage != br::S_OVER) { br::stage = br::S_OVER; br::overT = 0; br::domWinner = st.domWinner; } }   // (5.0 domination: the server's score and call)
    serverAge += dt; if (st.host == id) hostedFrames++;
    if ((st.host == id) != hosting) setOwners();
    // crates: one given to a fighter of ours: its contents; any opened: open here too
    int newG = (uint16_t)(st.ngrants - grantsSeen); if (newG > net::BR_GRANTS) newG = net::BR_GRANTS;
    for (int k = newG; k > 0; k--) {
        const net::BrGrant& g = st.g[(uint16_t)(st.ngrants - k) % net::BR_GRANTS]; int i = localOfSlot(g.slot);
        if (g.crate >= net::BR_LOOT) {   // a pick-up lying on the ground (the medkits and armour, or what someone dropped)
            for (Drop& d : drops) if (d.idx == g.crate && d.back <= 0) { if (i >= 0 && !fighters[i].remote) { takeDrop(fighters[i], d); if (i == 0) grantsMine++; } d.back = 1e9f; }
        } else if (g.crate < br::crates.size()) {
            br::Crate& c = br::crates[g.crate];
            if (i >= 0 && !fighters[i].remote) { br::openCrate(c, &fighters[i]); if (i == 0) { grantsMine++; say(c.supply ? "SUPPLY DROP!" : c.tier == 2 ? "ROOF STASH!" : c.tier ? "A GOOD CRATE" : "CRATE", c.supply || c.tier == 2 ? V3(1, 0.5f, 0.2f) : SAY_GOOD, 1.0f); rumble(0.3f, 90); } }
            else if (c.openT < 0) br::openCrate(c);
        }
    }
    grantsSeen = st.ngrants;
    for (size_t k = 0; k < br::crates.size() && k < (size_t)net::BR_LOOT; k++) if ((st.opened[k >> 3] >> (k & 7) & 1) && br::crates[k].openT < 0) br::openCrate(br::crates[k]);
    for (Drop& d : drops) if (d.idx >= 0 && d.idx < net::BR_CRATEBYTES * 8 && d.back <= 0 && (st.opened[d.idx >> 3] >> (d.idx & 7) & 1)) d.back = 1e9f;   // (taken by someone)
    // each place
    for (int s = 0; s < NP; s++) {
        int i = localOf[s]; Fighter& f = fighters[i]; const net::BrSlot& o = st.p[s]; NetF& n = nf[i];
        f.kills = o.kills; if (o.place) f.place = o.place;
        if (!f.remote) {   // ours: what the others say they have dealt it
            uint32_t more = o.taken - takenSeen[s]; takenSeen[s] = o.taken;
            if (fresh && more > 0 && more < 200000 && f.on && f.alive && !br::over()) {
                int by = localOfSlot(o.hitBy); V3 d = by >= 0 ? f.pos - fighters[by].pos : V3(0, 0, 1); d.y = 0; d = len(d) > 0.01f ? norm(d) : V3(0, 0, 1);
                dmgIn += more / 10.0f; if (more >= 5000 && br::driving(i)) { brc::explodeVeh(br::carRiderOf(i), by); continue; }   /* (6.2 their car blown up under them) */ lz::burnShot = more >= 3000 && more < 5000; damageFighter(f, more / 10.0f, by, d); lz::burnShot = false; if (more >= 5000 && !f.alive) gibFighter(f, f.pos - d * 1.5f);
            }
            continue;
        }
        takenSeen[s] = o.taken; if (o.pid == net::BR_EMPTY && !f.alive) continue;
        int ph = o.s.air <= br::P_GROUND ? o.s.air : br::P_GROUND; br::Air& a = br::air_[i]; if (ph == br::P_CHUTE && a.ph != br::P_CHUTE) a.chuteK = 0; a.ph = ph;
        if (a.ph == br::P_CHUTE) a.chuteK = std::min(1.0f, a.chuteK + dt * 2.5f);
        if (f.alive) { for (int g = G_PISTOL; g < NGUNS && g < 8; g++) f.ammo[g] = (o.s.guns >> g & 1) ? std::max(1, f.ammo[g]) : 0; f.armour = o.s.armour; }   // (what they carry: what they drop)
        if (f.alive && !(o.s.flags & net::FF_ALIVE)) {   // down (their game says so, or they left)
            if (o.s.flags & net::FF_GIB) if (const int vk = br::driving(i) ? br::carRiderOf(i) : -1; vk >= 0) brc::explodeVeh(vk, -1, false);   // (6.2 in their car: it went up)
            f.pos = V3(o.s.x, o.s.y, o.s.z); f.alive = false; f.deadT = 0; f.hp = 0; f.target = -1; sfx(f.pos, 110, 0.5f, 0.6f, 0, -40); if (o.s.hp >= 200) lz::ignite(f, o.hitBy < NP && o.hitBy != s ? localOfSlot(o.hitBy) : -1); else if (o.s.flags & net::FF_GIB) gibFighter(f, f.pos + yawDir(f.yaw) * 1.5f);
            br::killed(i, o.hitBy < NP && o.hitBy != s ? localOfSlot(o.hitBy) : -1);
        }
        if (fresh) { n.pos = V3(o.s.x, o.s.y, o.s.z); n.vel = V3(o.s.vx, o.s.vy, o.s.vz); n.yaw = o.s.yaw; n.age = 0; }
        if (!n.seen) { f.pos = n.pos; f.yaw = n.yaw; f.lastPos = f.pos; }
        f.air = a.ph != br::P_GROUND;
        if (f.alive) { f.hp = o.s.hp; f.armour = o.s.armour; }
        n.move = o.s.move;
        { int g = o.s.gun % NGUNS; if (g != f.gun) { f.prevGun = f.gun; f.swapT = SWAP_LEN; } f.gun = g; }
        { bool rl = o.s.flags & net::FF_RELOAD; if (rl && f.reloadT <= 0) f.reloadT = f.reloadLen = reloadTime(f, f.gun); else if (!rl) f.reloadT = 0; }
        f.target = o.s.target < NP ? localOfSlot(o.s.target) : -1; f.sprinting = o.s.flags & net::FF_SPRINT; n.aim = o.s.flags & net::FF_AIM;
        { bool roll = o.s.flags & net::FF_ROLL; if (roll && !n.roll) f.rollT = ROLL_LEN; n.roll = roll; }
        if (n.seen && f.alive && o.s.fireSeq != n.fireSeq && a.ph == br::P_GROUND) netRemoteFire(f);
        n.fireSeq = o.s.fireSeq; n.seen = true;
        {   // 0.62 the vehicle they are in: theirs to move; out of it, it stays where they left it
            int vk = (int)o.s.veh - 1; if (vk >= (int)br::vehs.size() || !f.alive) vk = -1;
            for (size_t k = 0; k < br::vehs.size(); k++) if (br::vehs[k].rider == i && (int)k != vk) br::vehs[k].rider = -1;
            if (vk >= 0 && vk != br::myVeh) { br::Veh& v = br::vehs[vk]; v.rider = i; }
            f.riding = vk >= 0 && br::vehs[vk].kind == br::V_SKI;
        }
    }
    for (br::Veh& v : br::vehs) if (v.rider > 0 && v.rider < NSLOT && fighters[v.rider].remote) { const Fighter& r = fighters[v.rider]; v.p = r.pos; v.yaw = r.yaw; if (v.kind == br::V_SKI) v.p = v.p + yawDir(r.yaw) * 0.3f; }   // (smoothly, as they are drawn)
    // the end: the server calls it
    if (st.stage == net::BR_OVER && br::stage != br::S_OVER) {
        overSeen++; br::stage = br::S_OVER; br::overT = 0; br::winner = st.winner < NP ? localOfSlot(st.winner) : -1;
        if (br::winner >= 0) fighters[br::winner].place = 1;
        if (br::winner == 0 && mySlot >= 0) { say("WINNER WINNER, PUB DINNER!", SAY_GOOD, 6); for (int i = 0; i < 6; i++) tone(523 * powf(1.26f, (float)(i % 4)), 0.3f, 0.45f, 2, 0, i * 0.12f); }
        else if (br::winner >= 0) { char b[64]; snprintf(b, sizeof b, "%s SHOUTS THE BAR", fighters[br::winner].name); say(b, SAY_WARN, 5); }
    }
    // watching: after we go down (or from the start, if we came late), the camera goes with someone still standing
    if (mySlot < 0 || (!me.alive && me.deadT > 2.5f + lz::extra(me))) {
        if (!shdSpectate) { shdSpectate = true; shdWatch = 0; }
        const Fighter& w = fighters[shdWatch]; watchT += dt;
        if (!w.on || br::hidden(shdWatch) || (!w.alive && w.deadT > 2.5f + lz::extra(w)) || (shdWatch == 0 && mySlot >= 0)) { int by = me.hitBy; if (by > 0 && by < NP && fighters[by].alive && !br::hidden(by)) shdWatch = by; else nextWatch(); }
    }
    fresh = false;
}
// a fighter another game runs: ease towards where it says they are, and keep the animation going (netshd.h's, for 25)
}   // namespace brn
namespace br {
static void netStepRemote(Fighter& f, float dt) {
    brn::NetF& n = brn::nf[f.id]; n.age += dt;
    f.cd = std::max(0.0f, f.cd - dt); f.hurtT = std::max(0.0f, f.hurtT - dt); f.kick = std::max(0.0f, f.kick - dt * 7); f.rollT = std::max(0.0f, f.rollT - dt);
    stepHandling(f, dt); if (f.reloadT > 0) f.reloadT = std::max(0.01f, f.reloadT - dt);
    if (!f.alive) { f.deadT += dt; f.run = 0; f.aim = 0; return; }
    if (!n.seen) return;
    V3 tgt = n.pos + n.vel * std::min(n.age, 0.3f); float k = 1 - expf(-14 * dt);
    V3 was = f.pos; if (len(tgt - f.pos) > 12) f.pos = tgt; else f.pos = f.pos + (tgt - f.pos) * k;
    if (len(f.pos - was) > 0.001f) brn::remoteMoves++;
    f.vel = n.vel; f.yaw = wrapPi(f.yaw + wrapPi(n.yaw - f.yaw) * k);
    float sp = air(f.id) ? 0.0f : sqrtf(n.vel.x * n.vel.x + n.vel.z * n.vel.z); f.run += (sp - f.run) * (1 - expf(-12 * dt)); f.stride += air(f.id) ? dt : strideAdv(sp, dt);
    f.moveAng = sp > 0.5f ? wrapPi(atan2f(n.vel.x, n.vel.z) - f.yaw) : f.moveAng * expf(-8 * dt);
    f.aim += ((n.aim ? 1.0f : 0.0f) - f.aim) * (1 - expf(-14 * dt));
    footRemoteMove(f, n.move, dt);
}
static float netClock(float dt) {   // how far the match clock moves this frame: to the server's (a little ahead of the last word, by its age)
    (void)dt; if (!brn::inMatch()) return 0; float want = brn::serverT + std::min(brn::serverAge, 0.5f); return std::max(0.0f, want - matchT);
}
static void netHud();
static void netClaim(int i, int crate) { if (i >= 0 && i < NSLOT) brn::claim[i] = crate; }
static int netSlotOf(int i) { return brn::slotOfLocal(i); }
static void netJSON(FILE* o) {
    fprintf(o, ",\"screen\":%d", (int)state);   // (5.1.6 the screen: 7 the lobby, 0 the title)
    fprintf(o, ",\"online\":1,\"connected\":%d,\"netId\":%d,\"mySlot\":%d,\"hosting\":%d,\"srvStage\":%d,\"srvAlive\":%d,\"srvPlayers\":%d,\"srvPeople\":%d,\"seed\":%u,\"matches\":%d,"
               "\"grantsMine\":%d,\"claimsSent\":%d,\"remoteMoves\":%d,\"hostedFrames\":%d,\"maxPeople\":%d,\"overSeen\":%d,\"dmgIn\":%.1f,\"srvWinner\":%d,\"winnerLocal\":%d,\"netError\":\"%s\"",
            (int)brn::connected, brn::id, brn::mySlot, (int)brn::hosting, brn::got ? (int)brn::st.stage : -1, brn::got ? (int)brn::st.alive : -1, brn::got ? (int)brn::st.players : -1,
            brn::got ? (int)brn::st.people : -1, brn::inSeed, brn::matches, brn::grantsMine, brn::claimsSent, brn::remoteMoves, brn::hostedFrames, brn::maxPeople, brn::overSeen, brn::dmgIn,
            brn::got && brn::st.winner != net::NOBODY ? (int)brn::st.winner : -1, winner, brn::error);
}
}   // namespace br
namespace brn {

// receive, react, send: every frame, whatever the screen
static void pump(float dt) {
    if (!on) return;
    uint8_t buf[2048]; sockaddr_in from;
    for (int guard = 0; guard < 200; guard++) {
        int n = net::recvFrom(sock, buf, sizeof buf, from); if (n <= 0) break;
        if (!net::valid(buf, n, sizeof(net::Header)) || !net::sameAddr(from, addr)) continue;
        net::Header h; memcpy(&h, buf, sizeof h); sinceRecv = 0;
        if (h.type == net::S_WELCOME && n >= (int)sizeof(net::Welcome)) { net::Welcome w; memcpy(&w, buf, sizeof w); id = w.yourId; if (!connected) { connected = true; if (state == NETJOIN || state == TITLE) state = NETLOBBY; } }
        else if (h.type == net::S_REJECT && n >= (int)sizeof(net::Reject)) { net::Reject r; memcpy(&r, buf, sizeof r); close(r.reason == net::R_FULL ? "SERVER IS FULL" : "SERVER VERSION MISMATCH"); return; }
        else if (h.type == net::S_BR && n >= (int)sizeof(net::BrState) && connected) {
            net::BrState m; memcpy(&m, buf, sizeof m); if (got && m.tick <= lastTick && lastTick - m.tick < 100000) continue;
            if (m.players > net::BR_MAX || !net::saneF(m.matchT, 1e6f)) continue;
            st = m; got = true; fresh = true; lastTick = m.tick; serverT = m.matchT; serverAge = 0; maxPeople = std::max(maxPeople, (int)m.people);
        } else if (h.type == net::S_BRNAMES && n >= (int)sizeof(net::BrNames) && connected) {
            memcpy(&names, buf, sizeof names); namesGot = true;
            if (names.seed == inSeed && inSeed) for (int s = 0; s < NP; s++) { memcpy(nm[s], names.name[s], net::NAMELEN); nm[s][net::NAMELEN] = 0; if (!nm[s][0]) snprintf(nm[s], sizeof nm[s], "?"); if (s != mySlot) fighters[localOf[s]].paint = names.paint[s] % NPAINT; }
            if (inSeed && mySlot >= 0) snprintf(nm[mySlot], sizeof nm[mySlot], "YOU");
        }
    }
    sinceRecv += dt;
    if (!connected) {
        sinceJoin += dt; connectT += dt;
        if (connectT > 6) { close("NO RESPONSE FROM SERVER"); return; }
        if (sinceJoin > 0.4f) { sinceJoin = 0; net::Join j; memset(&j, 0, sizeof j); j.h = net::header(net::C_JOIN, 0xFF); memcpy(j.name, nc.name, std::min(strlen(nc.name), (size_t)net::NAMELEN)); j.car = 0; j.paint = (uint8_t)player.paint; net::sendTo(sock, addr, &j, sizeof j); }
        return;
    }
    if (sinceRecv > 8) { bool was = inMatch(); close("CONNECTION LOST"); if (was || state == NETLOBBY) leave("CONNECTION LOST"); return; }
    // the match: in it when the server starts one; out of it when the server is back in its lobby
    if (got && st.stage != net::BR_LOBBY && st.seed && st.seed != inSeed) enterMatch();
    if (got && st.stage == net::BR_LOBBY && inSeed) { inSeed = 0; if (state == PAUSED) state = RACE; if (state == RACE) br::finish(); }
    if (fresh || inMatch()) apply(dt);
    // tell the server: our player (in the lobby, only whether we are ready), 30 times a second
    meT += dt;
    if (meT >= 1 / 30.f) {
        meT = 0; net::BrMe m; memset(&m, 0, sizeof m); m.h = net::header(net::C_BRME, (uint8_t)id); m.seq = ++meSeq; m.ready = ready ? 1 : 0; m.voteI = (uint8_t)voteI; m.voteM = (uint8_t)voteM; m.claim = 0xFFFF; m.killedBy = net::NOBODY;
        if (inMatch() && hosting) { m.domScore[0] = (uint16_t)br::score[0]; m.domScore[1] = (uint16_t)br::score[1]; }   // (5.0 domination: the host's game keeps the score)
        if (inMatch() && mySlot >= 0) { m.s = footOf(me); dealtOf(me, m.dealt); m.killedBy = killedByOf(me); if (claim[0] >= 0) { m.claim = (uint16_t)claim[0]; claimsSent++; } claim[0] = -1; }
        net::sendTo(sock, addr, &m, sizeof m);
    }
    // the host: the bots, 20 times a second, a few to a packet
    botT += dt;
    if (inMatch() && hosting && botT >= 1 / 20.f) {
        botT = 0; net::BrBots b; memset(&b, 0, sizeof b); b.h = net::header(net::C_BRBOTS, (uint8_t)id);
        auto flush = [&]() { if (!b.n) return; b.seq = ++botSeq; net::sendTo(sock, addr, &b, (int)(offsetof(net::BrBots, b) + b.n * sizeof(net::BrBotOne))); b.n = 0; };
        for (int s = 0; s < NP; s++) {
            if (st.p[s].pid != net::BR_BOT) continue; int i = localOf[s]; Fighter& f = fighters[i]; if (f.remote) continue;
            net::BrBotOne& o = b.b[b.n++]; o.slot = (uint8_t)s; o.s = footOf(f); dealtOf(f, o.dealt); o.killedBy = killedByOf(f); o.claim = claim[i] >= 0 ? (uint16_t)claim[i] : 0xFFFF; if (claim[i] >= 0) claimsSent++; claim[i] = -1;
            if (b.n == net::BR_BOTPACK) flush();
        }
        flush();
    }
}

// ---- the lobby ----
static void lobbyKey(SDL_Keycode k) {
    if (k == SDLK_RETURN) { ready = !ready; tone(ready ? 660 : 440, 0.08f, 0.35f, 2); }
    if (k == SDLK_LEFT || k == SDLK_RIGHT) { voteI = (voteI + (k == SDLK_RIGHT ? 1 : 4)) % 5; tone(700, 0.05f, 0.25f, 2); }
    if (k == SDLK_UP || k == SDLK_DOWN) { voteM = (voteM + (k == SDLK_DOWN ? 1 : 2)) % 3; tone(700, 0.05f, 0.25f, 2); }
    if (k == SDLK_ESCAPE) { tone(330, 0.06f, 0.3f, 2); leave(""); }
}
// 5.0 the lobby: who is here (two columns, all 25), who is ready, the votes for the island and the mode (LEFT/RIGHT,
// UP/DOWN), what is on now, and the clock to the drop
static void lobbyScreen() {
    float Wd = ui.W; char b[128]; V3 white(1, 1, 1), yel(1, 0.82f, 0.15f), dim(0.6f, 0.62f, 0.68f), good(0.4f, 1, 0.6f), cyan(0.6f, 0.9f, 1);
    static const int POOL[4] = { 0, 1, 5, 4 }; static const char* MN[3] = { "NO VOTE", "BATTLE ROYALE", "DOMINATION" };
    ui.text(Wd / 2, 34, 5.5f, yel, "BATTLE ROYALE  -  THE LOBBY", 1, 1, 0.12f);
    panel(Wd / 2 - 560, 108, 700, 500, 0.75f); panel(Wd / 2 + 160, 108, 400, 500, 0.75f);
    if (!connected) { ui.text(Wd / 2 - 210, 320, 3.4f, white, "JOINING...", 1); return; }
    const bool lobby = namesGot && names.seed == 0; int ppl = got ? st.people : 0, rdy = 0, vi[5] = {}, vm[3] = {};
    if (lobby) for (int i = 0; i < net::BR_MAX; i++) if (names.name[i][0]) { rdy += names.ready[i] != 0; vi[names.voteI[i] % 5]++; vm[names.voteM[i] % 3]++; }
    snprintf(b, sizeof b, "%d HERE   %d READY   BOTS FILL THE REST OF THE 25", ppl, rdy); ui.text(Wd / 2 - 210, 122, 2.2f, dim, b, 1);
    int row = 0;
    if (lobby) for (int i = 0; i < net::BR_MAX && row < 26; i++) {
        if (!names.name[i][0]) continue; char n[net::NAMELEN + 1]; memcpy(n, names.name[i], net::NAMELEN); n[net::NAMELEN] = 0;
        const float x = Wd / 2 - 540 + (row % 2) * 340, y = 160 + (row / 2) * 30.0f; ui.rect(x, y, 10, 22, PAINTS[names.paint[i] % NPAINT] * 0.8f + V3(0.2f, 0.2f, 0.2f));
        ui.text(x + 20, y + 2, 2.5f, i == id ? yel : white, n); ui.text(x + 320, y + 2, 2.0f, names.ready[i] ? good : dim, names.ready[i] ? "READY" : "...", 2); row++;
    }
    // the votes
    const float vx = Wd / 2 + 180; const bool canI = !lobby || names.canVoteI, canM = !lobby || names.canVoteM;
    ui.text(vx, 122, 2.4f, cyan, "THE ISLAND   < >");
    for (int k = 0; k <= 4; k++) { const bool mine = voteI == k; snprintf(b, sizeof b, "%s", k == 0 ? "ANY" : TRACKS[POOL[k - 1]].name); float y = 154 + k * 28.0f;
        if (mine) ui.rect(vx - 8, y - 3, 376, 26, V3(0.10f, 0.32f, 0.55f), 0.9f); ui.text(vx, y, 2.2f, !canI ? dim : mine ? white : V3(0.75f, 0.77f, 0.82f), b);
        if (k) { snprintf(b, sizeof b, "%d", vi[k]); ui.text(vx + 360, y, 2.2f, vi[k] ? yel : dim, b, 2); } }
    if (!canI) ui.text(vx, 298, 1.6f, dim, "THIS SERVER KEEPS ITS ISLAND");
    ui.text(vx, 330, 2.4f, cyan, "THE MODE   UP / DOWN");
    for (int k = 0; k < 3; k++) { const bool mine = voteM == k; float y = 362 + k * 28.0f; if (mine) ui.rect(vx - 8, y - 3, 376, 26, V3(0.10f, 0.32f, 0.55f), 0.9f);
        ui.text(vx, y, 2.2f, !canM ? dim : mine ? white : V3(0.75f, 0.77f, 0.82f), MN[k]); if (k) { snprintf(b, sizeof b, "%d", vm[k]); ui.text(vx + 360, y, 2.2f, vm[k] ? yel : dim, b, 2); } }
    if (!canM) ui.text(vx, 450, 1.6f, dim, "THIS SERVER KEEPS ITS MODE");
    ui.text(vx, 486, 1.8f, dim, "DOWNED ONCE IN THE BATTLE ROYALE:"); ui.text(vx, 508, 1.8f, dim, "THE GAUNTLET, A 1 V 1 FOR A WAY BACK");
    if (got && st.stage != net::BR_LOBBY) { snprintf(b, sizeof b, "%s ON %s  -  YOU WATCH, THEN DROP IN NEXT", st.mode == 1 ? "DOMINATION" : "A MATCH", st.track < NTRACKS ? TRACKS[st.track].name : "AN ISLAND"); ui.text(Wd / 2 - 210, 566, 2.4f, white, b, 1); }
    else if (got && st.lobbyT >= 0) { snprintf(b, sizeof b, "THE DROP IN %d", (int)ceilf(st.lobbyT)); ui.text(Wd / 2 - 210, 556, 4.5f, yel, b, 1, 1, 0.12f); }
    else ui.text(Wd / 2 - 210, 562, 2.6f, white, ppl && rdy < ppl ? "WAITING FOR EVERYONE TO BE READY" : "WAITING FOR PLAYERS", 1);
    if (!touchOn) ui.text(Wd / 2, 632, 2.4f, white, P(ready ? "ENTER: NOT READY     ARROWS: VOTE     ESC: LEAVE" : "ENTER: READY     ARROWS: VOTE     ESC: LEAVE", ready ? "{A} NOT READY     {DPAD} VOTE     {B} LEAVE" : "{A} READY     {DPAD} VOTE     {B} LEAVE"), 1);
}
// over the match's HUD: whom we are watching
static void hud();
}   // namespace brn
namespace br { static void netHud() { brn::hud(); } }
namespace brn {
static void hud() {
    if (!inMatch() || !shdSpectate) return; float Wd = ui.W, Hd = ui.H; char b[96];
    snprintf(b, sizeof b, touchOn ? "WATCHING %s" : "WATCHING %s   -   %s: NEXT", fighters[shdWatch].name, keyName(binds[B_CAM][0])); ui.text(Wd / 2, Hd - 60, 2.6f, V3(1, 1, 1), b, 1);
    if (mySlot < 0) ui.text(Wd / 2, Hd - 100, 2.4f, V3(0.6f, 0.75f, 1), "YOU CAME AFTER THE DROP  -  YOU ARE IN THE NEXT ONE", 1);
}
}   // namespace brn
namespace br { static bool brn_hosting() { return brn::hosting; } }   // (5.0 br.h's domination asks)
