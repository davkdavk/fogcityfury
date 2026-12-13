// q2mon.h - 4.6 (the user: "load all the q2 objects and enemies in a single player mode"). A Quake 2 map's monsters,
// items and exploding barrels, read at run time from the player's own Quake 2 (their .md2 models and .pcx skins, from its
// .pak files or loose under baseq2: nothing of id's is shipped). Our own code throughout: the monsters stand or wander
// till they see or hear you, then come for you (straight when they can see you, by the nav mesh when they can't), and
// fight each its own way: a blaster bolt, a shotgun, a machine gun, a rail, rockets, or their hands. Hit, they flinch;
// killed, they fall. The items are picked up by walking over them, Quake 2's weapons given as ours.
// Models are Quake 2's own format (.md2: a mesh in frames, each frame every vertex as three bytes scaled into a box);
// their frames' names (stand01, run03, attak112, pain201, death105...) say which animation each belongs to.
#pragma once
#ifndef FCF_GFX_XSDK
namespace q2mon {
// ---- what each is: a monster's model, skin, health, speed and way of fighting; an item's model and what it gives
enum Atk { A_NONE, A_BOLT, A_SHOT, A_MG, A_RAIL, A_ROCKET, A_MELEE };
struct MDef { const char* cls; const char* model; int skin; float hp, speed; int atk; float dmg, range, cd; bool fly; float feet, r, tall; };
static const MDef MONS[] = {
    { "monster_soldier_light", "soldier", 0, 20, 3.0f, A_BOLT, 5, 30, 1.4f, false, 24, 0.5f, 1.8f },
    { "monster_soldier", "soldier", 2, 30, 3.0f, A_SHOT, 3, 18, 1.6f, false, 24, 0.5f, 1.8f },
    { "monster_soldier_ss", "soldier", 4, 40, 3.0f, A_MG, 3, 30, 1.2f, false, 24, 0.5f, 1.8f },
    { "monster_infantry", "infantry", 0, 100, 3.2f, A_MG, 4, 32, 1.5f, false, 24, 0.55f, 1.9f },
    { "monster_gunner", "gunner", 0, 175, 3.2f, A_MG, 4, 32, 1.3f, false, 24, 0.55f, 1.9f },
    { "monster_berserk", "berserk", 0, 240, 4.2f, A_MELEE, 18, 2.2f, 1.0f, false, 24, 0.6f, 2.0f },
    { "monster_gladiator", "gladiatr", 0, 400, 3.0f, A_RAIL, 40, 60, 3.0f, false, 24, 0.75f, 2.4f },
    { "monster_medic", "medic", 0, 300, 3.0f, A_BOLT, 8, 30, 1.2f, false, 24, 0.65f, 2.0f },
    { "monster_mutant", "mutant", 0, 300, 5.0f, A_MELEE, 14, 2.4f, 0.8f, false, 24, 0.75f, 1.8f },
    { "monster_parasite", "parasite", 0, 175, 3.4f, A_MELEE, 6, 3.2f, 0.4f, false, 24, 0.6f, 1.6f },
    { "monster_brain", "brain", 0, 300, 2.6f, A_MELEE, 12, 2.4f, 1.0f, false, 24, 0.6f, 2.0f },
    { "monster_chick", "bitch", 0, 175, 3.4f, A_ROCKET, 30, 40, 2.2f, false, 24, 0.6f, 2.0f },
    { "monster_tank", "tank", 0, 750, 2.4f, A_ROCKET, 35, 45, 2.0f, false, 16, 1.0f, 3.0f },
    { "monster_tank_commander", "tank", 2, 1000, 2.4f, A_ROCKET, 40, 45, 1.6f, false, 16, 1.0f, 3.0f },
    { "monster_supertank", "boss1", 0, 1500, 2.0f, A_ROCKET, 45, 55, 1.2f, false, 0, 2.0f, 3.6f },
    { "monster_flyer", "flyer", 0, 50, 5.0f, A_BOLT, 5, 30, 1.0f, true, 16, 0.5f, 1.0f },
    { "monster_hover", "hover", 0, 240, 4.0f, A_BOLT, 8, 35, 1.0f, true, 24, 0.75f, 1.6f },
    { "monster_floater", "float", 0, 200, 3.2f, A_BOLT, 6, 30, 1.2f, true, 24, 0.75f, 1.8f },
    { "monster_boss2", "boss2", 0, 2000, 3.0f, A_MG, 6, 50, 0.6f, true, 0, 1.8f, 2.4f },
    { "monster_jorg", "boss3/jorg", 0, 3000, 2.0f, A_MG, 6, 50, 0.6f, false, 0, 2.0f, 4.0f },
    { "monster_makron", "boss3/rider", 0, 3000, 2.4f, A_BOLT, 15, 50, 0.6f, false, 0, 1.0f, 3.0f },
    { "monster_flipper", "flipper", 0, 50, 4.0f, A_MELEE, 5, 2.0f, 0.8f, true, 16, 0.6f, 0.8f },
    { "misc_insane", "insane", 0, 100, 1.2f, A_NONE, 0, 0, 1, false, 24, 0.5f, 1.8f },
};
enum Give { GV_HEALTH, GV_ARMOUR, GV_GUN, GV_AMMO, GV_KEY, GV_QUAD, GV_OTHER };
struct IDef { const char* cls; const char* model; int give; int gun; float amount; const char* name; };
static const IDef ITEMS[] = {
    { "item_health_small", "items/healing/stimpack", GV_HEALTH, 0, 2, "STIMPACK" }, { "item_health", "items/healing/medium", GV_HEALTH, 0, 10, "MEDIUM HEALTH" },
    { "item_health_large", "items/healing/large", GV_HEALTH, 0, 25, "LARGE HEALTH" }, { "item_health_mega", "items/mega_h", GV_HEALTH, 1, 100, "MEGAHEALTH" },
    { "item_armor_shard", "items/armor/shard", GV_ARMOUR, 0, 2, "ARMOUR SHARD" }, { "item_armor_jacket", "items/armor/jacket", GV_ARMOUR, 0, 25, "JACKET ARMOUR" },
    { "item_armor_combat", "items/armor/combat", GV_ARMOUR, 0, 50, "COMBAT ARMOUR" }, { "item_armor_body", "items/armor/body", GV_ARMOUR, 0, 100, "BODY ARMOUR" },
    { "weapon_shotgun", "weapons/g_shotg", GV_GUN, G_SHOTGUN, 10, "SHOTGUN" }, { "weapon_supershotgun", "weapons/g_shotg2", GV_GUN, G_SHOTGUN, 20, "SUPER SHOTGUN (SHOTGUN)" },
    { "weapon_machinegun", "weapons/g_machn", GV_GUN, G_SMG, 50, "MACHINEGUN (SMG)" }, { "weapon_chaingun", "weapons/g_chain", GV_GUN, G_RIFLE, 60, "CHAINGUN (RIFLE)" },
    { "weapon_grenadelauncher", "weapons/g_launch", GV_GUN, G_LAUNCHER, 5, "GRENADE LAUNCHER (ROCKETS)" }, { "weapon_rocketlauncher", "weapons/g_rocket", GV_GUN, G_LAUNCHER, 5, "ROCKET LAUNCHER" },
    { "weapon_hyperblaster", "weapons/g_hyperb", GV_GUN, G_RIFLE, 90, "HYPERBLASTER (RIFLE)" }, { "weapon_railgun", "weapons/g_rail", GV_GUN, G_SNIPER, 10, "RAILGUN (SNIPER)" },
    { "weapon_bfg", "weapons/g_bfg", GV_GUN, G_LAUNCHER, 8, "BFG10K (ROCKETS)" },
    { "ammo_shells", "items/ammo/shells/medium", GV_AMMO, G_SHOTGUN, 10, "SHELLS" }, { "ammo_bullets", "items/ammo/bullets/medium", GV_AMMO, G_SMG, 50, "BULLETS" },
    { "ammo_cells", "items/ammo/cells/medium", GV_AMMO, G_RIFLE, 50, "CELLS" }, { "ammo_rockets", "items/ammo/rockets/medium", GV_AMMO, G_LAUNCHER, 5, "ROCKETS" },
    { "ammo_grenades", "items/ammo/grenades/medium", GV_AMMO, G_LAUNCHER, 3, "GRENADES" }, { "ammo_slugs", "items/ammo/slugs/medium", GV_AMMO, G_SNIPER, 10, "SLUGS" },
    { "item_quad", "items/quaddama", GV_QUAD, 0, 30, "QUAD DAMAGE" }, { "item_invulnerability", "items/invulner", GV_OTHER, 0, 0, "INVULNERABILITY" },
    { "item_adrenaline", "items/adrenal", GV_HEALTH, 1, 100, "ADRENALINE" }, { "item_bandolier", "items/band", GV_AMMO, G_SMG, 50, "BANDOLIER" },
    { "item_pack", "items/pack", GV_AMMO, G_RIFLE, 60, "AMMO PACK" }, { "item_silencer", "items/silencer", GV_OTHER, 0, 0, "SILENCER" },
    { "item_breather", "items/breather", GV_OTHER, 0, 0, "REBREATHER" }, { "item_enviro", "items/enviro", GV_OTHER, 0, 0, "ENVIRONMENT SUIT" },
    { "key_data_cd", "items/keys/data_cd", GV_KEY, 0, 0, "DATA CD" }, { "key_power_cube", "items/keys/power", GV_KEY, 0, 0, "POWER CUBE" },
    { "key_pyramid", "items/keys/pyramid", GV_KEY, 0, 0, "PYRAMID KEY" }, { "key_data_spinner", "items/keys/spinner", GV_KEY, 0, 0, "DATA SPINNER" },
    { "key_pass", "items/keys/pass", GV_KEY, 0, 0, "SECURITY PASS" }, { "key_blue_key", "items/keys/key", GV_KEY, 0, 0, "BLUE KEY" },
    { "key_red_key", "items/keys/red_key", GV_KEY, 0, 0, "RED KEY" }, { "key_commander_head", "monsters/commandr/head", GV_KEY, 0, 0, "COMMANDER'S HEAD" },
    { "key_airstrike_target", "items/keys/target", GV_KEY, 0, 0, "AIRSTRIKE MARKER" },
};

// ---- an .md2: its triangles (corners into the frame's vertices, and their skin coordinates), its frames, its skins
struct Md2 { int nv = 0, nt = 0, nf = 0, sw = 1, sh = 1; std::vector<int> tri; std::vector<float> uv; std::vector<float> fr; std::vector<std::string> fname, skins; bool ok = false; };
static bool parseMd2(const std::vector<uint8_t>& b, Md2& m) {
    using q2::le32; if (b.size() < 68 || memcmp(b.data(), "IDP2", 4) != 0 || le32(b.data() + 4) != 8) return false;
    auto I = [&](int k) { return (int)le32(b.data() + 4 * k); };
    m.sw = std::max(1, I(2)); m.sh = std::max(1, I(3)); int fsz = I(4), ns = I(5); m.nv = I(6); int nst = I(7); m.nt = I(8); m.nf = I(10);
    int oSk = I(11), oSt = I(12), oTr = I(13), oFr = I(14);
    if (m.nv <= 0 || m.nt <= 0 || m.nf <= 0 || m.nv > 4096 || m.nt > 8192 || m.nf > 1024) return false;
    if ((size_t)oSk + (size_t)ns * 64 > b.size() || (size_t)oSt + (size_t)nst * 4 > b.size() || (size_t)oTr + (size_t)m.nt * 12 > b.size() || (size_t)oFr + (size_t)m.nf * fsz > b.size() || fsz < 40 + m.nv * 4) return false;
    for (int s = 0; s < ns; s++) { char nm[65]; memcpy(nm, b.data() + oSk + s * 64, 64); nm[64] = 0; std::string n = nm; for (auto& c : n) c = (char)tolower((unsigned char)c); m.skins.push_back(n); }
    auto S16 = [&](size_t at) { return (int)(int16_t)(b[at] | b[at + 1] << 8); };
    m.tri.resize((size_t)m.nt * 3); m.uv.resize((size_t)m.nt * 6);
    for (int t = 0; t < m.nt; t++) { size_t o = oTr + (size_t)t * 12;
        for (int c = 0; c < 3; c++) { int vi = S16(o + c * 2), si = S16(o + 6 + c * 2); if (vi < 0 || vi >= m.nv || si < 0 || si >= nst) return false;
            m.tri[t * 3 + c] = vi; m.uv[(t * 3 + c) * 2] = (S16(oSt + (size_t)si * 4) + 0.5f) / m.sw; m.uv[(t * 3 + c) * 2 + 1] = (S16(oSt + (size_t)si * 4 + 2) + 0.5f) / m.sh; } }
    m.fr.resize((size_t)m.nf * m.nv * 3); m.fname.resize(m.nf);
    for (int f = 0; f < m.nf; f++) { size_t o = oFr + (size_t)f * fsz; float sc[3], tr[3]; memcpy(sc, b.data() + o, 12); memcpy(tr, b.data() + o + 12, 12);
        char nm[17]; memcpy(nm, b.data() + o + 24, 16); nm[16] = 0; m.fname[f] = nm; for (auto& c : m.fname[f]) c = (char)tolower((unsigned char)c);
        for (int v = 0; v < m.nv; v++) for (int k = 0; k < 3; k++) m.fr[((size_t)f * m.nv + v) * 3 + k] = b[o + 40 + v * 4 + k] * sc[k] + tr[k]; }
    m.ok = true; return true;
}
// ---- a .pcx (8 bits, run-length packed, its palette at the end) to RGBA
static bool parsePcx(const std::vector<uint8_t>& b, int& w, int& h, std::vector<uint8_t>& rgba) {
    if (b.size() < 128 + 769 || b[0] != 0x0a || b[3] != 8) return false;
    w = (b[8] | b[9] << 8) - (b[4] | b[5] << 8) + 1; h = (b[10] | b[11] << 8) - (b[6] | b[7] << 8) + 1; int bpl = b[66] | b[67] << 8;
    if (w <= 0 || h <= 0 || w > 2048 || h > 2048 || bpl < w || b[65] != 1) return false;
    const uint8_t* pal = b[b.size() - 769] == 0x0c ? b.data() + b.size() - 768 : q2::mapPal;
    std::vector<uint8_t> idx((size_t)bpl * h); size_t at = 128, o = 0;
    while (o < idx.size() && at < b.size() - 769) { uint8_t c = b[at++]; int n = 1; if ((c & 0xc0) == 0xc0) { n = c & 0x3f; c = at < b.size() ? b[at++] : 0; } while (n-- > 0 && o < idx.size()) idx[o++] = c; }
    rgba.resize((size_t)w * h * 4);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { uint8_t c = idx[(size_t)y * bpl + x]; uint8_t* p = &rgba[((size_t)y * w + x) * 4]; p[0] = pal[c * 3]; p[1] = pal[c * 3 + 1]; p[2] = pal[c * 3 + 2]; p[3] = 255; }
    return true;
}
// ---- the models read, each once; its animations found from its frames' names
struct Anim { std::vector<int> f; };
struct Model { Md2 m; std::vector<gfx::Tex> skin; Anim stand, walk, run, attack, pain, death; float lowZ = 0; bool ok = false; };
static std::vector<Model> models; static std::unordered_map<std::string, int> modelAt;
static int modelsRead = 0, skinsRead = 0;   // (tests)
static std::string group(const std::string& n) {   // a frame's animation: its name without its count (the last two digits: attak112 -> attak1)
    size_t e = n.size(); while (e > 0 && isdigit((unsigned char)n[e - 1])) e--; size_t digits = n.size() - e; return digits > 2 ? n.substr(0, n.size() - 2) : n.substr(0, e);
}
static Anim anim(const Md2& m, std::initializer_list<const char*> keys) {
    Anim a; for (const char* k : keys) { std::string first; for (int f = 0; f < m.nf; f++) { std::string g = group(m.fname[f]); if (g.find(k) != 0) continue; if (first.empty()) first = g; if (g == first) a.f.push_back(f); } if (!a.f.empty()) return a; }
    return a;
}
static int modelOf(const std::string& path) {   // "soldier" -> models/monsters/soldier/tris.md2; "items/..." -> models/items/.../tris.md2
    auto it = modelAt.find(path); if (it != modelAt.end()) return it->second;
    int id = (int)models.size(); models.emplace_back(); modelAt[path] = id; Model& M = models.back();
    std::vector<uint8_t> b; bool mon = path.find('/') == std::string::npos || path.compare(0, 6, "boss3/") == 0;
    std::string base = mon ? "models/monsters/" + path : "models/" + path;
    if (!q2::readFile(base + "/tris.md2", b) || !parseMd2(b, M.m)) return id;
    M.ok = true; modelsRead++;
    float lo = 1e9f; for (int v = 0; v < M.m.nv; v++) lo = std::min(lo, M.m.fr[(size_t)v * 3 + 2]); M.lowZ = lo;
    M.stand = anim(M.m, { "stand", "idle", "rest" }); M.walk = anim(M.m, { "walk" }); M.run = anim(M.m, { "run" });
    M.attack = anim(M.m, { "attak", "attack", "atk", "fire", "shoot", "punch", "swing", "melee" }); M.pain = anim(M.m, { "pain" }); M.death = anim(M.m, { "death", "die", "dead" });
    if (M.stand.f.empty()) M.stand.f.push_back(0); if (M.run.f.empty()) M.run = M.walk.f.empty() ? M.stand : M.walk; if (M.walk.f.empty()) M.walk = M.run;
    if (M.attack.f.empty()) M.attack = M.stand; if (M.pain.f.empty()) M.pain = M.stand;
    // its skins: those it names, else skin.pcx beside it
    std::vector<std::string> names = M.m.skins; if (names.empty()) names.push_back(base + "/skin.pcx");
    for (const std::string& sn : names) { std::vector<uint8_t> pb; int w = 0, h = 0; std::vector<uint8_t> px; gfx::Tex t = 0;
        if ((q2::readFile(sn, pb) || q2::readFile(base + "/" + sn.substr(sn.find_last_of('/') + 1), pb)) && parsePcx(pb, w, h, px) && !g_noGL) { gfx::Sampler sm; sm.linear = true; gfx::tex2D(t, gfx::RGBA8, w, h, px.data(), sm); skinsRead++; }
        M.skin.push_back(t); }
    return id;
}

// ---- what is in the level: monsters, items and barrels
enum Kind { K_MON, K_ITEM, K_BARREL };
enum St { S_IDLE, S_CHASE, S_ATTACK, S_PAIN, S_DEAD };
struct Thing { int kind = K_MON, def = -1, model = -1, skin = 0, st = S_IDLE, walkId = 0; V3 pos, home; float yaw = 0, hp = 0, maxHp = 0, t = 0, animT = 0, cd = 0, flash = 0, lost = 0, fired = 0, vy = 0;
               bool taken = false, deadDone = false; V3 lastSeen; std::string deathtarget; const Anim* a = nullptr; };
static std::vector<Thing> th; static unsigned builtFor = ~0u;
static int kills = 0, monsters = 0, items = 0, taken = 0, shotsAt = 0, hitsOn = 0, barrels = 0, keys = 0; static float quadT = 0;   // (tests and the HUD)
struct Bolt { V3 p, v; float dmg, life; bool rocket; };
static std::vector<Bolt> bolts;
static bool sp = false; static int spPending = 0;   // single player: the title's QUAKE 2 (you start in the level, and come back to its start when you die)
static int count() { return (int)th.size(); }
static bool alive(int k) { return k >= 0 && k < (int)th.size() && th[k].kind != K_ITEM && th[k].st != S_DEAD; }
static bool isFoe(int k) { return alive(k) && th[k].kind == K_MON && MONS[th[k].def].atk != A_NONE; }
static V3 posOf(int k) { return k >= 0 && k < (int)th.size() ? th[k].pos : V3(); }
static float midOf(int k) { if (k < 0 || k >= (int)th.size()) return 1; return th[k].kind == K_BARREL ? 0.5f : MONS[th[k].def].tall * 0.55f; }
static float radOf(const Thing& t) { return t.kind == K_BARREL ? 0.5f : MONS[t.def].r; }
static float tallOf(const Thing& t) { return t.kind == K_BARREL ? 1.0f : MONS[t.def].tall; }

static V3 qOrigin(const q2::Ent& e) { float o[3] = { 0, 0, 0 }; sscanf(q2::str(e, "origin").c_str(), "%f %f %f", &o[0], &o[1], &o[2]); return q2::toWorld(o); }
static float qYaw(const q2::Ent& e) { return q2::num(e, "angle", 0) * (float)M_PI / 180 + (float)M_PI / 2; }   // (Quake's angle 0 faces +x; ours: forward is (sin yaw, 0, cos yaw))
static void build() {
    th.clear(); bolts.clear(); kills = monsters = items = taken = barrels = keys = 0; quadT = 0; builtFor = q2::mapGen;
    if (!q2::loaded) return;
    for (const q2::Ent& e : q2::mapEnts) {
        std::string c = q2::str(e, "classname"); int sf = (int)q2::num(e, "spawnflags", 0);
        if (sf & 0x200) continue;   // (Quake 2's skill flags: 0x100 not on easy, 0x200 not on medium, 0x400 not on hard. We play medium)
        Thing t; t.yaw = qYaw(e); V3 o = qOrigin(e);
        for (int d = 0; d < (int)(sizeof MONS / sizeof MONS[0]); d++) if (c == MONS[d].cls) { t.kind = K_MON; t.def = d; }
        for (int d = 0; d < (int)(sizeof ITEMS / sizeof ITEMS[0]) && t.def < 0; d++) if (c == ITEMS[d].cls) { t.kind = K_ITEM; t.def = d; }
        if (c == "misc_explobox") { t.kind = K_BARREL; t.def = 0; }
        if (t.def < 0) continue;
        if (t.kind == K_MON) { const MDef& M = MONS[t.def]; t.model = modelOf(M.model); t.skin = M.skin; t.hp = t.maxHp = M.hp; t.pos = o - V3(0, M.feet * q2::S, 0); t.deathtarget = q2::str(e, "deathtarget"); monsters++;
            if (!M.fly) { float g = W.ctFloor(t.pos.x, t.pos.z, t.pos.y + 0.5f); if (g > -1e8f && t.pos.y - g < 3) t.pos.y = g; } }
        else if (t.kind == K_ITEM) { t.model = modelOf(ITEMS[t.def].model); t.pos = o; float g = W.ctFloor(o.x, o.z, o.y + 0.3f); if (g > -1e8f && o.y - g < 2) t.pos.y = g; items++; }
        else { t.model = modelOf("objects/barrels"); t.hp = t.maxHp = 10; t.pos = o; float g = W.ctFloor(o.x, o.z, o.y + 0.3f); if (g > -1e8f && o.y - g < 2) t.pos.y = g; barrels++; }
        t.home = t.pos; t.walkId = 16 + (int)(th.size() % 16); t.t = (float)(th.size() % 7) * 0.13f; th.push_back(t);
    }
    if (!th.empty() && !getenv("FCF_Q2_NONAV")) nav::build(q2::start);   // (the way round its rooms, for those who can't see you)
}
// a monster's light: the floor's baked light under it, as yours is found (q2level.h stepLight)
static V3 lightAt(V3 p) {
    const int LW = 1024; float best = -1e9f; V3 col(0.8f, 0.8f, 0.8f);
    for (const q2::LTri& t : q2::lfloor) {
        float d = (t.b.x - t.a.x) * (t.c.z - t.a.z) - (t.c.x - t.a.x) * (t.b.z - t.a.z); if (fabsf(d) < 1e-9f) continue;
        float u = ((p.x - t.a.x) * (t.c.z - t.a.z) - (t.c.x - t.a.x) * (p.z - t.a.z)) / d, v = ((t.b.x - t.a.x) * (p.z - t.a.z) - (p.x - t.a.x) * (t.b.z - t.a.z)) / d;
        if (u < 0 || v < 0 || u + v > 1) continue; float y = t.a.y + (t.b.y - t.a.y) * u + (t.c.y - t.a.y) * v; if (y > p.y + 0.5f || y < best) continue;
        float lu = t.u[0] + (t.u[1] - t.u[0]) * u + (t.u[2] - t.u[0]) * v, lv = t.v[0] + (t.v[1] - t.v[0]) * u + (t.v[2] - t.v[0]) * v;
        if (q2::lmCPU.size() < (size_t)LW * LW * 4) break;
        int x = std::clamp((int)(lu * LW), 0, LW - 1), z = std::clamp((int)(lv * LW), 0, LW - 1); const uint8_t* c = &q2::lmCPU[((size_t)z * LW + x) * 4];
        col = V3(c[0], c[1], c[2]) * (2.0f / 255); best = y; }
    return V3(std::max(col.x, 0.25f), std::max(col.y, 0.25f), std::max(col.z, 0.25f));
}

// ---- hit and hurt
static bool hitLine(V3 o, V3 d, float maxT, float& tOut, int& kOut) {
    bool got = false; float bt = maxT;
    for (int k = 0; k < (int)th.size(); k++) { const Thing& t = th[k]; if (t.kind == K_ITEM || t.st == S_DEAD) continue;
        float r = radOf(t), h = tallOf(t);
        for (float f : { 0.25f, 0.55f, 0.85f }) { V3 q = t.pos + V3(0, h * f, 0) - o; float tt = dot(q, d); if (tt < 0 || tt > bt) continue; if (len(q - d * tt) < r) { bt = tt; kOut = k; got = true; } } }
    tOut = bt; return got;
}
static void playerHurt(float dmg, V3 dir) { if (!me.on || !me.alive) return; hitsOn++; damageFighter(me, dmg, -1, dir); }
static void boom(V3 p, float r, float dmg, int except);
static void hurt(int k, float dmg, V3 dir, bool mine) {
    if (k < 0 || k >= (int)th.size()) return; Thing& t = th[k]; if (t.kind == K_ITEM || t.st == S_DEAD) return;
    if (mine && quadT > 0) dmg *= 4;
    t.hp -= dmg; t.flash = 0.12f; for (int i = 0; i < 6; i++) spawn(t.pos + V3(0, tallOf(t) * 0.6f, 0), V3(grng.r(-3, 3), grng.r(0, 4), grng.r(-3, 3)) - dir * 2, 0.35f, 0.07f, 0, V3(0.55f, 0.04f, 0.03f), 1, 0, -12);
    if (t.kind == K_BARREL) { if (t.hp <= 0) { t.st = S_DEAD; boom(t.pos + V3(0, 0.6f, 0), 4.5f, 70, k); } return; }
    if (t.st == S_IDLE) { t.st = S_CHASE; t.lastSeen = me.pos; }
    if (t.hp <= 0) { t.st = S_DEAD; t.animT = 0; t.a = &models[t.model].death; kills++; sfx(t.pos, 160, 0.4f, 0.5f, 1, -90); if (!t.deathtarget.empty()) q2::fire(t.deathtarget);
        if (mine) { killFlash = 0.5f; tone(660, 0.09f, 0.4f, 2); tone(990, 0.18f, 0.4f, 2, 0, 0.08f); } return; }
    if (t.st != S_ATTACK && grng.r(0, 1) < 0.5f + dmg / 60) { t.st = S_PAIN; t.animT = 0; t.a = &models[t.model].pain; sfx(t.pos, 300, 0.15f, 0.35f, 1, -200); }
}
static void boom(V3 p, float r, float dmg, int except) {   // an explosion: a barrel or a monster's rocket
    blast(p, V3(), clampf(1.1f - len(p - earPos()) / 60, 0.1f, 0.8f));
    for (int k = 0; k < (int)th.size(); k++) { if (k == except) continue; Thing& t = th[k]; if (t.kind == K_ITEM || t.st == S_DEAD) continue; float L = len(t.pos + V3(0, 0.6f, 0) - p); if (L < r) hurt(k, dmg * (1 - L / r), norm(t.pos - p), false); }
    if (me.on && me.alive) { float L = len(me.pos + V3(0, 0.9f, 0) - p); if (L < r) playerHurt(dmg * (1 - L / r), L > 0.05f ? norm(me.pos - p) : V3(0, 1, 0)); }
}
static void blastAt(V3 p, float r, float dmg) { for (int k = 0; k < (int)th.size(); k++) { Thing& t = th[k]; if (t.kind == K_ITEM || t.st == S_DEAD) continue; float L = len(t.pos + V3(0, 0.8f, 0) - p); if (L < r) hurt(k, dmg * (1 - L / r), L > 0.05f ? norm(t.pos - p) : V3(0, 1, 0), true); } }

// ---- a monster's turn: see you, come for you, fight
static bool seesYou(const Thing& t) {
    if (!me.on || !me.alive) return false; V3 eye = t.pos + V3(0, tallOf(t) * 0.85f, 0), you = me.pos + V3(0, 1.4f, 0); V3 d = you - eye; float L = len(d); if (L > 60) return false;
    if (t.st == S_IDLE && L > 8) { float ang = fabsf(wrapPi(atan2f(d.x, d.z) - t.yaw)); if (ang > 1.2f) return false; }   // (asleep: only what is in front of it, unless you are close)
    return canSee(eye, you, false);
}
static void fireAt(Thing& t) {
    const MDef& M = MONS[t.def]; V3 o = t.pos + V3(0, tallOf(t) * 0.7f, 0) + yawDir(t.yaw) * (M.r + 0.2f), you = me.pos + V3(0, 1.1f, 0); V3 d = norm(you - o); float L = len(you - o);
    shotsAt++;
    if (M.atk == A_MELEE) { if (L < M.range + 0.5f) { playerHurt(M.dmg, d); sfx(o, 200, 0.1f, 0.45f, 1, -80); } return; }
    if (M.atk == A_BOLT || M.atk == A_ROCKET) { d = norm(d + V3(grng.r(-0.04f, 0.04f), grng.r(-0.02f, 0.02f), grng.r(-0.04f, 0.04f))); bolts.push_back({ o, d * (M.atk == A_ROCKET ? 22.0f : 26.0f), M.dmg, 4.0f, M.atk == A_ROCKET }); sfx(o, M.atk == A_ROCKET ? 420 : 1500, 0.2f, 0.35f, 1, M.atk == A_ROCKET ? 3000 : -900); return; }
    int n = M.atk == A_SHOT ? 8 : M.atk == A_MG ? 3 : 1; float spread = M.atk == A_SHOT ? 0.09f : M.atk == A_MG ? 0.05f : 0.004f;
    for (int i = 0; i < n; i++) { V3 dd = norm(d + V3(grng.r(-spread, spread), grng.r(-spread, spread) * 0.6f, grng.r(-spread, spread)));
        float wall = W.ctRay(o, dd, 120); V3 q = me.pos + V3(0, 0.9f, 0) - o; float tt = dot(q, dd); bool hit = me.on && me.alive && tt > 0 && tt < wall && len(q - dd * tt) < 0.45f;
        spawn(o + dd * 0.5f, dd * 120, clampf(std::min(wall, 60.0f) / 120, 0.03f, 0.3f), M.atk == A_RAIL ? 0.12f : 0.5f, 0, M.atk == A_RAIL ? V3(0.6f, 1.2f, 4) : V3(3.2f, 2.5f, 1.2f), 0.9f, 1, 0, 3.2f);
        if (hit) playerHurt(M.dmg, dd); }
    sfx(o, M.atk == A_RAIL ? 3800 : 2500, 0.12f, 0.45f, 1, -1800);
}
static void stepMon(Thing& t, int k, float dt) {
    const MDef& M = MONS[t.def]; const Model& Md = models[t.model]; t.cd -= dt; t.flash = std::max(0.0f, t.flash - dt);
    if (t.st == S_DEAD) { if (t.a && !t.a->f.empty() && t.animT * 10 >= t.a->f.size() - 1) t.deadDone = true; t.animT += dt; if (!M.fly) { float g = W.ctFloor(t.pos.x, t.pos.z, t.pos.y + 0.5f); if (g > -1e8f && g < t.pos.y) t.pos.y = std::max(g, t.pos.y - 6 * dt); } return; }
    bool see = M.atk != A_NONE && seesYou(t); V3 you = me.pos;
    if (see) { t.lastSeen = you; t.lost = 0; if (t.st == S_IDLE) { t.st = S_CHASE; sfx(t.pos, 500, 0.2f, 0.35f, 1, 200); } } else t.lost += dt;
    if (t.st == S_IDLE && M.atk != A_NONE && me.on && me.alive && me.sinceShot < 0.4f && len(t.pos - you) < 25) { t.st = S_CHASE; t.lastSeen = you; }   // (heard you fire)
    if (t.st == S_CHASE && t.lost > 20) t.st = S_IDLE;
    t.animT += dt;
    if (t.st == S_PAIN) { if (t.animT * 10 >= std::max<size_t>(t.a ? t.a->f.size() : 1, 3)) { t.st = S_CHASE; t.animT = 0; } return; }
    if (t.st == S_ATTACK) { float len10 = std::max<size_t>(Md.attack.f.size(), 4) / 10.0f;
        V3 d = you - t.pos; t.yaw = wrapPi(t.yaw + clampf(wrapPi(atan2f(d.x, d.z) - t.yaw), -6 * dt, 6 * dt));
        if (t.fired == 0 && t.animT > len10 * 0.45f) { t.fired = 1; if (see || M.atk == A_MELEE) fireAt(t); }
        if (M.atk == A_MG && t.fired == 1 && t.animT > len10 * 0.7f) { t.fired = 2; if (see) fireAt(t); }
        if (t.animT >= len10) { t.st = S_CHASE; t.animT = 0; t.cd = M.cd * grng.r(0.7f, 1.3f); } return; }
    // where to: you, if it can see you; where it saw you last, by the way round; or stand
    V3 dir; bool move = false; float dist = flatDist(t.pos, you);
    if (t.st == S_CHASE) {
        if (see && t.cd <= 0 && dist < M.range && (M.atk != A_MELEE || fabsf(you.y - t.pos.y) < 1.5f)) { t.st = S_ATTACK; t.animT = 0; t.fired = 0; t.a = &Md.attack; return; }
        V3 goal = see ? you : t.lastSeen;
        bool close = see && M.atk != A_MELEE && dist < M.range * 0.55f;
        if (!close && flatDist(t.pos, goal) > 1.0f) {
            V3 d = goal - t.pos; d.y = 0; float L = len(d); dir = d * (1 / std::max(L, 1e-3f)); move = true;
            if (!see && nav::ok) { V3 nd; if (nav::way(t.walkId, t.pos, goal, nd)) dir = nd; }
        }
        V3 f = see ? you - t.pos : dir; if (len(V3(f.x, 0, f.z)) > 0.01f) t.yaw = wrapPi(t.yaw + clampf(wrapPi(atan2f(f.x, f.z) - t.yaw), -5 * dt, 5 * dt));
    }
    t.a = move ? (dist > 6 ? &Md.run : &Md.walk) : &Md.stand;
    if (move) {
        V3 hv = dir * M.speed; V3 np = t.pos + hv * dt;
        if (M.fly) { float want = std::max(W.ctFloor(np.x, np.z, t.pos.y + 1.0f), you.y - 99.0f) + 2.2f; if (see) want = you.y + 1.6f; np.y += clampf(want - t.pos.y, -2 * dt, 2 * dt); }
        W.ctPush(np, M.r, hv, M.tall / 1.8f);
        if (!M.fly) { float g = W.ctFloor(np.x, np.z, t.pos.y + 0.7f); if (g < -1e8f || g > t.pos.y + 0.7f) np = V3(t.pos.x, t.pos.y, t.pos.z); else if (g > np.y) np.y = g; }
        for (int j = 0; j < (int)th.size(); j++) { if (j == k) continue; const Thing& o = th[j]; if (o.kind == K_ITEM || o.st == S_DEAD) continue; V3 d = np - o.pos; d.y = 0; float L = len(d), mn = M.r + radOf(o); if (L < mn && L > 1e-3f) np = np + d * ((mn - L) / L * 0.5f); }   // (they keep out of each other)
        { V3 d = np - you; d.y = 0; float L = len(d), mn = M.r + 0.4f; if (me.on && L < mn && L > 1e-3f) np = np + d * ((mn - L) / L); }
        t.pos.x = np.x; t.pos.z = np.z; if (M.fly) t.pos.y = np.y; else t.pos.y = np.y;
    }
    if (!M.fly) { float g = W.ctFloor(t.pos.x, t.pos.z, t.pos.y + 0.5f); if (g > -1e8f && g < t.pos.y - 0.02f) { t.vy -= 20 * dt; t.pos.y = std::max(g, t.pos.y + t.vy * dt); } else t.vy = 0; }
}
static void stepItem(Thing& t, float dt) {
    if (t.taken || !me.on || !me.alive) return; (void)dt;
    if (flatDist(me.pos, t.pos) > 1.0f || fabsf(me.pos.y - t.pos.y) > 1.6f) return;
    const IDef& I = ITEMS[t.def]; char b[96];
    if (I.give == GV_HEALTH) { float cap = I.gun ? footMaxHp * 2 : footMaxHp; if (me.hp >= cap) return; me.hp = std::min(cap, me.hp + I.amount); }
    else if (I.give == GV_ARMOUR) { if (me.armour >= 200) return; me.armour = std::min(200.0f, me.armour + I.amount); }
    else if (I.give == GV_GUN || I.give == GV_AMMO) { int g = I.gun; bool had = me.ammo[g] > 0; me.ammo[g] += (int)I.amount; if (MAG[g].size && me.mag[g] <= 0) me.mag[g] = std::min(me.ammo[g], MAG[g].size); if (I.give == GV_GUN && !had) selectGun(me, g); }
    else if (I.give == GV_KEY) keys++;
    else if (I.give == GV_QUAD) quadT = I.amount;
    t.taken = true; taken++; snprintf(b, sizeof b, "%s", I.name); say(b, SAY_GOOD, 1.4f); tone(880, 0.07f, 0.35f, 2); tone(1320, 0.1f, 0.3f, 2, 0, 0.06f);
}
static void stepBolts(float dt) {
    for (size_t i = 0; i < bolts.size();) { Bolt& b = bolts[i]; V3 np = b.p + b.v * dt; b.life -= dt; float L = len(np - b.p); V3 d = b.v * (1 / std::max(len(b.v), 1e-3f));
        bool hitWall = W.ctRay(b.p, d, L) < L; V3 q = me.pos + V3(0, 0.9f, 0) - b.p; float tt = dot(q, d); bool hitYou = me.on && me.alive && tt > 0 && tt < L + 0.1f && len(q - d * tt) < 0.5f;
        spawn(np, V3(), 0.06f, b.rocket ? 0.3f : 0.22f, 0, b.rocket ? V3(6, 3.2f, 0.8f) : V3(6, 4.5f, 0.6f), 1, 1, 0);
        if (hitYou || hitWall || b.life <= 0) { if (b.rocket) boom(hitYou ? me.pos + V3(0, 0.9f, 0) : np, 3.5f, b.dmg, -1); else if (hitYou) playerHurt(b.dmg, d);
            if (!b.rocket) for (int k = 0; k < 4; k++) spawn(np, V3(grng.r(-2, 2), grng.r(0, 3), grng.r(-2, 2)), 0.2f, 0.06f, 0, V3(6, 4.5f, 0.6f), 1, 1, -8);
            bolts[i] = bolts.back(); bolts.pop_back(); continue; }
        b.p = np; i++; }
}
static float respawnT = 0;
static void step(float dt) {
    if (!q2::loaded) { if (!th.empty()) { th.clear(); bolts.clear(); } return; }
    if (builtFor != q2::mapGen) build();
    quadT = std::max(0.0f, quadT - dt);
    if (!q2::inside) return;
    for (int k = 0; k < (int)th.size(); k++) { Thing& t = th[k]; if (t.kind == K_MON) stepMon(t, k, dt); else if (t.kind == K_ITEM) stepItem(t, dt); else t.flash = std::max(0.0f, t.flash - dt); }
    stepBolts(dt);
    // single player: dead, back at the level's start after a moment, with what you started with
    if (sp && me.on && !me.alive) { if ((respawnT += dt) > 2.5f) { respawnT = 0; footSpawn(me, 0, q2::start, q2::startYaw); me.name = "YOU"; footYaw = q2::startYaw; say("BACK AT THE START", SAY_INFO, 1.5f); } } else respawnT = 0;
}

// ---- drawing: each model's frame now (between two frames, as Quake 2 does at 10 a second), lit by the floor under it
static const char* VS = R"(#version 330 core
layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec3 aC; layout(location=3) in vec2 aUV;
uniform mat4 uVP; out vec2 vUV; out vec3 vC, vN, vP;
void main(){ vUV = aUV; vC = aC; vN = aN; vP = aP; gl_Position = uVP*vec4(aP, 1.0); }
)";
static const char* FS = R"(#version 330 core
precision highp float; uniform sampler2D uSkin; uniform vec3 uCam; uniform float uHasSkin; in vec2 vUV; in vec3 vC, vN, vP; out vec4 o;
void main(){ vec3 t = uHasSkin > 0.5 ? texture(uSkin, vUV).rgb : vec3(0.6); float k = 0.6 + 0.4*max(dot(normalize(vN), normalize(vec3(0.3, 1.0, 0.2))), 0.0);
  vec3 c = t*vC*k; float d = length(vP - uCam); c = mix(c, vec3(0.02), clamp((d - 60.0)/140.0, 0.0, 1.0)); o = vec4(c, 1.0); }
)";
static Prog prog; static bool progMade = false; static gfx::Buf buf = 0; static int drawnTris = 0;   // (tests)
static void addModel(MB& mb, const Thing& t, V3 light, float spin) {
    const Model& Md = models[t.model]; const Md2& m = Md.m; if (!Md.ok) return;
    const Anim* a = t.a ? t.a : &Md.stand; int n = std::max<int>(1, (int)a->f.size());
    float ft = t.animT * 10; int i0, i1; float fr;
    if (t.st == S_DEAD) { float e = std::min(ft, (float)(n - 1)); i0 = (int)e; i1 = std::min(i0 + 1, n - 1); fr = e - i0; }
    else { float e = fmodf(ft, (float)n); i0 = (int)e % n; i1 = (i0 + 1) % n; fr = e - floorf(e); }
    int f0 = a->f.empty() ? 0 : a->f[i0], f1 = a->f.empty() ? 0 : a->f[i1];
    float yaw = t.yaw + spin; V3 F(sinf(yaw), 0, cosf(yaw)), Lf(cosf(yaw), 0, -sinf(yaw)), U(0, 1, 0);
    V3 base = t.pos + V3(0, -Md.lowZ * q2::S + (t.kind == K_ITEM ? 0.2f + 0.08f * sinf(spin * 2) : 0.0f), 0);   // (its lowest point on the floor; an item floats a little, bobbing)
    V3 col = light; if (t.flash > 0) col = col * 0.5f + V3(1.2f, 0.2f, 0.15f);
    const float* A = &m.fr[(size_t)f0 * m.nv * 3]; const float* B = &m.fr[(size_t)f1 * m.nv * 3];
    auto P = [&](int v) { float x = A[v * 3] + (B[v * 3] - A[v * 3]) * fr, y = A[v * 3 + 1] + (B[v * 3 + 1] - A[v * 3 + 1]) * fr, z = A[v * 3 + 2] + (B[v * 3 + 2] - A[v * 3 + 2]) * fr; return base + (F * x + Lf * y + U * z) * q2::S; };
    for (int k = 0; k < m.nt; k++) {
        V3 p[3]; for (int c = 0; c < 3; c++) p[c] = P(m.tri[k * 3 + c]); V3 nn = ::cross(p[1] - p[0], p[2] - p[0]); float nl = len(nn); nn = nl > 1e-9f ? nn * (1 / nl) : V3(0, 1, 0);
        unsigned b0 = (unsigned)mb.v.size();
        for (int c = 0; c < 3; c++) { Vtx v; v.px = p[c].x; v.py = p[c].y; v.pz = p[c].z; v.nx = nn.x; v.ny = nn.y; v.nz = nn.z; v.r = col.x; v.g = col.y; v.b = col.z; v.u = m.uv[(k * 3 + c) * 2]; v.v = m.uv[(k * 3 + c) * 2 + 1]; v.mat = 0; mb.v.push_back(v); }
        mb.idx.push_back(b0); mb.idx.push_back(b0 + 2); mb.idx.push_back(b0 + 1);   // (Quake's triangles wind the other way)
    }
}
static void draw(const M4& VP, V3 cam) {
    if (!q2::loaded || g_noGL || th.empty() || cam.y > q2::AT.y + 500) return;
    if (!progMade) { prog = makeProg("q2mon", VS, "", FS); progMade = true; }
    prog.use(); prog.m4("uVP", VP); prog.v3("uCam", cam); drawnTris = 0;
    float spin = (float)(SDL_GetTicks() % 100000) * 0.0018f;
    // one batch per model and skin
    std::map<std::pair<int, int>, MB> batches;
    for (const Thing& t : th) { if (t.model < 0 || !models[t.model].ok || (t.kind == K_ITEM && t.taken) || (t.kind == K_BARREL && t.st == S_DEAD) || len(t.pos - cam) > 140) continue;
        addModel(batches[{ t.model, t.skin }], t, lightAt(t.pos + V3(0, 0.3f, 0)), t.kind == K_ITEM ? spin : 0); }
    for (auto& kv : batches) { const Model& Md = models[kv.first.first]; int s = kv.first.second; gfx::Tex tx = s < (int)Md.skin.size() ? Md.skin[s] : (Md.skin.empty() ? 0 : Md.skin[0]);
        if (tx) gfx::bind(10, tx); prog.i1("uSkin", 10); prog.f1("uHasSkin", tx ? 1.0f : 0.0f);
        gfx::mesh(buf, kv.second.v.data(), (int)kv.second.v.size(), kv.second.idx.data(), (int)kv.second.idx.size()); gfx::drawMesh(buf, (int)kv.second.idx.size()); drawnTris += (int)kv.second.idx.size() / 3; }
}
}  // namespace q2mon
// 4.6 the title's Q: Quake 2 single player. A free roam of the first track begins (the level lies under its town), you
// step out of the car, and are put in the level at its start; when you die there you come back to its start
static bool q2TitleShown() { if (q2::avail < 0) q2::avail = q2::findDir() ? 1 : 0; return q2::avail == 1; }
static void q2Single() {
    if (!q2::tried) q2::load(); if (!q2::loaded) { say(q2::why.c_str(), SAY_INFO, 3.0f); return; }
    selMode = 1; selTrack = 0; pendingTrack = -1; if (W.id != 0 || W.preview) buildOrLoad(0); setupCars(false); startRace();
    q2mon::sp = true; q2mon::spPending = 1; q2::goNow = true;
}
static void q2SingleStep() { if (q2mon::spPending && state == RACE && !me.on) { q2mon::spPending = 0; footLeaveCar(); } }
#else
namespace q2mon { static int count() { return 0; } static bool alive(int) { return false; } static bool isFoe(int) { return false; } static V3 posOf(int) { return V3(); } static float midOf(int) { return 1; }
static bool hitLine(V3, V3, float, float&, int&) { return false; } static void hurt(int, float, V3, bool) {} static void blastAt(V3, float, float) {} static void step(float) {} static void draw(const M4&, V3) {} }
static bool q2TitleShown() { return false; } static void q2Single() {} static void q2SingleStep() {}
#endif
