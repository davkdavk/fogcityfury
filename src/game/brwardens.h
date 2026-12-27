// brwardens.h - 6.2 sniper Wardens in the battle royale (the user: "have sniper wardens come down as well occasionally to attack
// all"). Every minute or two one, or a pair, comes down out of the sky on its jetpack onto a roof near where people are, and
// shoots at whoever it can see: you or a bot, the nearest, and a different one next time. A red laser finds them first and rests
// on them a second (break its line of sight and the shot is off, as with free roam's), then the shot. People shoot back, the
// bots too; one brought down leaves a sniper rifle and rounds where it stood. It goes after a minute and a half, or as the fog
// reaches it. Offline only: online nobody runs them, and two games would have two different ones. Included after br.h.
#pragma once
namespace brw {
static float nextT = 70; static int came = 0, shotsAt = 0, hits = 0, killsN = 0, downedN = 0, onBots = 0;   // (tests: Wardens come, shots, hits, people killed, brought down, shots at bots; killing: the kill being told is a Warden's)
static const float STAY = 90, RANGE = 120, DMG = 34; static const int cli = getenv("FCF_BRWARDENS") ? atoi(getenv("FCF_BRWARDENS")) : 0;   // (tests: 1 often)
static void reset() { nextT = cli ? 20 : 75; came = shotsAt = hits = killsN = downedN = onBots = 0; }
static bool seen(V3 eye, int i) { const Fighter& f = fighters[i]; return f.on && f.alive && !br::air(i) && !br::hidden(i) && !gnt::in(i) && f.pos.y > -100 && len(f.pos - eye) < RANGE && canSee(eye, f.pos + V3(0, 1.2f, 0), true); }
static int pick(const jetdrop::M& m) { const V3 eye = m.p + V3(0, 1.7f, 0); int best = -1; float bd = 1e9f; for (int i = 0; i < br::players; i++) { if (!seen(eye, i)) continue; const float d = len(fighters[i].pos - eye) + (i == m.tg ? 45.0f : 0.0f) + 20 * jetdrop::hf(m.id * 31 + i, m.seq); if (d < bd) { bd = d; best = i; } } return best; }
static void drop() {
    std::vector<int> who; for (int i = 0; i < br::players; i++) if (fighters[i].alive && fighters[i].on && !br::air(i) && !gnt::in(i) && fighters[i].pos.y > -100 && flatDist(fighters[i].pos, br::nextC) < std::max(br::nextR, br::zoneR * 0.7f)) who.push_back(i);
    if (who.empty()) return; const unsigned s = (unsigned)(came * 7 + br::matchT); int w = who[(int)(jetdrop::hf(s, 3) * who.size()) % (int)who.size()]; if (jetdrop::hf(s, 4) < 0.3f && std::find(who.begin(), who.end(), 0) != who.end()) w = 0;   // (now and then it is you it comes for)
    V3 roof; jetdrop::roamSpawned++; if (!jetdrop::roamRoof(fighters[w].pos, jetdrop::hf(s, 5) * 6.2832f, roof)) return;
    const int n = jetdrop::hf(s, 6) < 0.3f ? 2 : 1; const size_t before = jetdrop::ms.size(); jetdrop::spawn(roof, fighters[w].pos, n, true, 0);
    for (size_t i = before; i < jetdrop::ms.size(); i++) { jetdrop::M& m = jetdrop::ms[i]; m.br = true; m.hp = 110; m.land = m.roof; const float a = jetdrop::hf(m.id, 8) * 6.2832f; m.roof = m.land + V3(cosf(a) * 45, 95, sinf(a) * 45); m.p = m.roof; m.st = jetdrop::JET; m.t = 0; m.tg = -1; came++; }
    if (jetdrop::ms.size() > before) { br::addFeed("A SNIPER WARDEN IS COMING DOWN", false); const float d = flatDist(roof, me.pos); if (me.alive && !gnt::in(0) && d < 160) { say("SNIPER WARDEN!  KEEP OFF THE ROOFTOPS' LINE OF FIRE", SAY_WARN, 2.6f); tone(300, 0.5f, 0.4f, 1, -120); } }
}
static void leave(jetdrop::M& m) { m.st = jetdrop::AWAY; m.t = 0; m.laserOn = false; }
static void snipe(jetdrop::M& m, float dt) {   // one on its roof: find someone, the laser, the shot
    if (m.t > STAY || flatDist(m.p, br::zoneC) > br::zoneR + 25 || br::over()) { leave(m); return; }
    m.snipeCD -= dt; const V3 eye = m.p + V3(0, 1.7f, 0);
    if (!m.laserOn) { m.aim = std::max(0.0f, m.aim - dt); if (m.snipeCD > 0) return; m.seq++; m.tg = pick(m); if (m.tg < 0) { m.snipeCD = 0.6f; return; } const V3 t = fighters[m.tg].pos + V3(0, 1.1f, 0), d = norm(t - eye); m.laserOn = true; m.laserT = 0; m.toned = false; m.lz = t + V3(0, -0.9f, 0) - d * 3.0f + yawRight(atan2f(d.x, d.z)) * (m.seq % 2 ? 2.4f : -2.4f); }
    if (m.tg < 0 || !seen(eye, m.tg)) { m.laserOn = false; m.snipeCD = 0.8f; return; }
    Fighter& v = fighters[m.tg]; const V3 tgt = v.pos + V3(0, 1.2f * bodyK(v), 0), d = norm(tgt - eye); const float L = len(tgt - eye), want = atan2f(d.x, d.z); m.yaw += clampf(wrapPi(want - m.yaw), -4 * dt, 4 * dt); m.aim = std::min(1.0f, m.aim + dt * 2);
    m.laserT += dt; m.lz = m.lz + (tgt - m.lz) * (1 - expf(-4.5f * dt)); const bool onThem = len(m.lz - tgt) < 0.8f; if (onThem && !m.toned) { m.toned = true; if (mine(v)) tone(1180, 0.18f, 0.2f, 0, -60); }
    if (m.laserT < jetdrop::LASER * 1.25f) return;
    m.laserOn = false; m.snipeCD = 1.6f + jetdrop::hf(m.id, m.seq) * 1.6f; shotsAt++; onBots += m.tg != 0; const bool hit = onThem && v.rollT <= 0 && jetdrop::hf(m.id * 7 + 3, m.seq) < 0.62f - 0.3f * clampf((L - 30) / 90, 0, 1) - 0.12f * clampf(v.run / FOOT_SPRINT, 0, 1);
    const V3 e = hit ? tgt : eye + norm(m.lz + (m.lz - tgt) * 0.6f + V3(0, 0.5f, 0) - eye) * (L + 10); lz::fire(eye + d * 0.8f, e, 1); gunSound(G_SNIPER, eye);
    if (!hit) return; hits++; const float dm = DMG * BR_DMG; const bool kills = v.hp + std::min(v.armour, dm * 0.7f) <= dm; killing = true; v.hitBy = -1; if (kills && gore::rr(0, 1) < 0.5f) lz::burnShot = true; damageFighter(v, dm, -1, d); lz::burnShot = false; killing = false; if (!v.alive) killsN++;
}
static void downed(const jetdrop::M& m) {   // what it leaves: a good sniper rifle and rounds
    downedN++; const V3 p = m.p; for (int k = 0; k < 2; k++) { Drop d = { p + V3(k ? 0.9f : -0.5f, 0.05f, 0.4f), k ? (int)D_AMMO : (int)G_SNIPER }; d.p.y = W.ground(d.p.x, d.p.z, p.y + 1); d.rar = k ? R_COMMON : R_RARE; d.idx = -1; drops.push_back(d); }
    if (!br::net) { Drop d = { p + V3(0.2f, 0.05f, -0.8f), (int)D_KEY }; d.p.y = W.ground(d.p.x, d.p.z, p.y + 1); drops.push_back(d); }   // (6.6 and it always has a bunker key)
    br::addFeed("A SNIPER WARDEN IS DOWN", false);
}
// a bot with nobody else to fight, one of them near and in its sight: it shoots at it
static float scanAt[NSLOT]; static int near_[NSLOT];
static void botShoot(Fighter& f, FootIn& in) {
    if (jetdrop::ms.empty() || f.gun == G_FISTS || f.gun == G_SHOTGUN || f.gun == G_LAUNCHER || f.id < 0 || f.id >= NSLOT) return; int& k = near_[f.id];
    if (T - scanAt[f.id] > 0.5f || T < scanAt[f.id]) { scanAt[f.id] = T; k = -1; float bd = f.gun == G_SNIPER ? 120.0f : 62.0f; const V3 eye = f.pos + V3(0, 1.4f, 0); for (int i = 0; i < (int)jetdrop::ms.size(); i++) { const jetdrop::M& m = jetdrop::ms[i]; if (!m.br || m.st == jetdrop::AWAY) continue; const float d = len(m.p - eye); if (d < bd && canSee(eye, m.p + V3(0, 1.1f, 0), false)) { bd = d; k = i; } } }
    if (k >= 0 && k < (int)jetdrop::ms.size()) { f.target = 100 + k; in.fire = f.gun == G_SMG ? fmodf(T + f.id * 0.37f, 1.2f) < 0.6f : true; }
}
static void json(FILE* o) { fprintf(o, ",\"brWardens\":[%d,%d,%d,%d,%d,%d,%d]", came, shotsAt, hits, killsN, downedN, onBots, (int)jetdrop::ms.size()); }
static void step(float dt) {
    if (!br::on || br::net || br::mode != 0 || br::over()) return; if (br::matchT < nextT || br::stage == br::S_PLANE) return; (void)dt;
    int n = 0; for (const jetdrop::M& m : jetdrop::ms) n += m.br; if (br::alive() < 6 || n >= 3) { nextT = br::matchT + 20; return; }   // (not at the very end)
    drop(); nextT = br::matchT + (cli ? 25.0f : 65.0f + 60.0f * jetdrop::hf(came, 77));
}
}   // namespace brw
