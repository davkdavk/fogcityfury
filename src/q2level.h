#include <dirent.h>
// q2level.h - 3.9.9 (the user: "it would be fun to walk up to a shop and have a mini portal that takes you into a quake 2
// single player level"). A Quake 2 map, read at run time from the player's own Quake 2 (its baseq2 folder: the .pak files,
// or loose files), never shipped with the game: id's maps and textures are theirs. Drawn its own way (its textures
// through the game's palette, its own baked light), solid through the triangle collider (world.h ctris), far under the
// town so nothing of either is seen from the other. A small portal in the first shop takes you there; one behind you
// at the level's start brings you back. The 2023 remaster's maps (QBSP) are not read yet: the original's (IBSP 38) are.
#pragma once
#ifndef FCF_GFX_XSDK
#include "grind_bsp.h"   // 5.7.2 Grind, by headshot: the gauntlet map built in (GPL-3.0 with the game)
#include "amap3_bsp.h"   // 5.8.4 amap3, the user's own map (made with MAPGEN), built in beside Grind
#include "q2tex.h"   // 5.8.5 the maps' textures, drawn from their names
namespace q2 {
static const char* BUILTIN_GRIND = "(built in) grind.bsp";   // (the gauntlet's name for it: q2level reads it from the game itself)
static const char* BUILTIN_AMAP3 = "(built in) amap3.bsp";   // (5.8.4 the second one built in)
static const float S = 1.0f / 32;            // Quake units to metres (a player, 56 units, is 1.75 m)
static const V3 AT(0, -2000, 0);              // where the level is placed: far under the town
static bool mapGiven = false; static std::string dir, mapName = "base1";   // baseq2's folder (--q2 DIR, or FCF_Q2), the map (--q2map NAME)
static bool tried = false, loaded = false, inside = false; static std::string why = "NOT LOOKED FOR YET";
static int faces = 0, tris = 0, texs = 0, entered = 0, left = 0;   // (tests)
static V3 start; static float startYaw = 0;  // the level's player start, in the world
static unsigned loadGen = ~0u;                // (the town it was put under: built again, the level's solids go with it, so it is read again)
// 3.9.10 its moving parts: doors, buttons, lifts (plats) and triggers, each its own mesh and its own solids (World::ctDyn)
struct Mover { int kind = 0; V3 move; float speed = 2, wait = 3, pos = 0, timer = 0, msgCool = 0; int state = 0, dyn = -1, sounds = 0;
               std::string targetname, target, message; V3 lo, hi; Mesh mesh; bool drawn = false; };   // (kind 0 a door, 1 a button, 2 a lift, 3 a trigger; state 0 shut, 1 opening, 2 open, 3 shutting)
static std::vector<Mover> movers; static int opened = 0, pressed = 0;   // (tests)
// its water: the map's own water, slime and lava, each a convex volume (its planes, in Quake's units)
struct Brush { std::vector<float> pl; };   // (nx ny nz d, per plane: inside where every n.p <= d)
static std::vector<Brush> waters;
static std::vector<Brush> ladders; static std::vector<std::pair<V3, V3>> ladBox;   // 5.0.5 its ladders (contents 0x20000000), and each one's box in our metres
// 3.9.10 its light at your feet: the floors' triangles with their light's place in the atlas, and the atlas kept, to light you by
struct LTri { V3 a, b, c; float u[3], v[3]; };
static std::vector<LTri> lfloor; static std::vector<uint8_t> lmCPU; static V3 lightNow(1, 1, 1);
static Mesh mesh, glassMesh; static gfx::Tex texArr = 0, lmTex = 0; static Prog prog; static bool progMade = false;   // (glassMesh: 3.9.10 its water and see-through faces, drawn over the rest)

// ---- the files: a .pak (an index of names, offsets and sizes) or loose under baseq2
struct Pak { std::string path; struct E { std::string n; uint32_t off, len; }; std::vector<E> es; };
static std::vector<Pak> paks;
static uint32_t le32(const uint8_t* p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static bool readAll(const std::string& path, std::vector<uint8_t>& out) {
    FILE* f = fopen(path.c_str(), "rb"); if (!f) return false; fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    out.resize(n > 0 ? (size_t)n : 0); bool ok = n > 0 && fread(out.data(), 1, (size_t)n, f) == (size_t)n; fclose(f); return ok;
}
static void openPaks() {
    paks.clear();
    for (int k = 0; k < 10; k++) {
        char nm[32]; snprintf(nm, sizeof nm, "pak%d.pak", k); Pak pk; pk.path = dir + "/" + nm;
        FILE* f = fopen(pk.path.c_str(), "rb"); if (!f) continue; uint8_t h[12];
        if (fread(h, 1, 12, f) == 12 && memcmp(h, "PACK", 4) == 0) {
            uint32_t off = le32(h + 4), len = le32(h + 8); std::vector<uint8_t> d(len);
            if (fseek(f, (long)off, SEEK_SET) == 0 && fread(d.data(), 1, len, f) == len)
                for (uint32_t i = 0; i + 64 <= len; i += 64) { char n[57]; memcpy(n, d.data() + i, 56); n[56] = 0; pk.es.push_back({ n, le32(d.data() + i + 56), le32(d.data() + i + 60) }); }
        }
        fclose(f); if (!pk.es.empty()) paks.push_back(pk);
    }
}
static bool readFile(const std::string& name, std::vector<uint8_t>& out) {
    if (readAll(dir + "/" + name, out)) return true;   // (a loose file wins, as in Quake 2)
    for (int k = (int)paks.size() - 1; k >= 0; k--) for (const auto& e : paks[k].es) {
        if (e.n.size() != name.size() || !std::equal(e.n.begin(), e.n.end(), name.begin(), [](char a, char c) { return tolower((unsigned char)a) == tolower((unsigned char)c); })) continue;
        FILE* f = fopen(paks[k].path.c_str(), "rb"); if (!f) return false; out.resize(e.len);
        bool ok = fseek(f, (long)e.off, SEEK_SET) == 0 && fread(out.data(), 1, e.len, f) == e.len; fclose(f); return ok; }
    return false;
}
// where baseq2 is: --q2 / FCF_Q2, else the usual places of a Steam or a hand-made install
// 3.9.12 (the user: "I just wanted to put that bsp in the root dir"): a .bsp in the game's folder, or where it's run from, is
// the level, with or without a Quake 2 for its textures (grey without); --q2map may also be a .bsp file's path
static std::vector<std::string> gameDirs() { std::vector<std::string> d = { "." }; if (char* b = SDL_GetBasePath()) { d.push_back(b); SDL_free(b); } return d; }
static std::string droppedBsp() {
    static int done = 0; static std::string found; if (done) return found; done = 1;
    for (const auto& g : gameDirs()) { DIR* dd = opendir(g.c_str()); if (!dd) continue;
        while (dirent* e = readdir(dd)) { std::string n = e->d_name; if (n.size() > 4) { std::string x = n.substr(n.size() - 4); for (auto& c : x) c = (char)tolower((unsigned char)c);
            if (x == ".bsp") { found = g + (g.back() == '/' || g.back() == '\\' ? "" : "/") + n; break; } } }
        closedir(dd); if (!found.empty()) break; }
    if (!found.empty()) fprintf(stderr, "quake 2: the level %s\n", found.c_str());
    return found;
}
static bool mapIsFile() { std::string x = mapName.size() > 4 ? mapName.substr(mapName.size() - 4) : ""; for (auto& c : x) c = (char)tolower((unsigned char)c); return x == ".bsp"; }
static bool hasPak(const std::string& d) { for (const char* n : { "/pak0.pak", "/PAK0.PAK", "/Pak0.pak" }) { FILE* f = fopen((d + n).c_str(), "rb"); if (f) { fclose(f); return true; } } return false; }
static bool findDir() {
    static bool fixed = false;
    if (!dir.empty() && !fixed) {   // 3.9.12 (the user's --q2 wasn't found): its quotes and a trailing slash taken off; the Quake 2 folder or baseq2 itself
        fixed = true; while (!dir.empty() && (dir.back() == '/' || dir.back() == '\\' || dir.back() == '"' || dir.back() == '\'')) dir.pop_back();
        while (!dir.empty() && (dir[0] == '"' || dir[0] == '\'')) dir.erase(0, 1);
        if (!hasPak(dir) && hasPak(dir + "/baseq2")) dir += "/baseq2";
        fprintf(stderr, "quake 2: %s %s\n", dir.c_str(), hasPak(dir) ? "(pak0.pak found)" : "(no pak0.pak there: a loose maps folder?)"); }
    if (!dir.empty()) return true;
    if (const char* e = getenv("FCF_Q2")) { dir = e; return true; }
    if (!getenv("FCF_Q2_FIND")) { why = "QUAKE 2 IS OFF"; return false; }   // 4.6.2 (the user: "turn off q2 for now"): not looked for, nor a .bsp beside the game; only --q2 DIR, FCF_Q2=DIR, or FCF_Q2_FIND=1 to look as before
    bool own = mapIsFile() || !droppedBsp().empty();   // (a level of its own: found or not, a Quake 2 is only for its textures)
    const char* home = getenv("HOME"); std::string h = home ? home : "";
    const std::string tries[] = { h + "/.steam/steam/steamapps/common/Quake 2/baseq2", h + "/.local/share/Steam/steamapps/common/Quake 2/baseq2",
                                  h + "/.quake2/baseq2", h + "/quake2/baseq2", "C:/Program Files (x86)/Steam/steamapps/common/Quake 2/baseq2", "baseq2" };
    for (const auto& t : tries) { FILE* f = fopen((t + "/pak0.pak").c_str(), "rb"); if (f) { fclose(f); dir = t; return true; } }
    // 3.9.12 (the user's is in a second Steam library, on another drive): every library Steam lists in its libraryfolders.vdf
    const std::string vdfs[] = { h + "/.steam/steam/steamapps/libraryfolders.vdf", h + "/.local/share/Steam/steamapps/libraryfolders.vdf",
                                 h + "/.steam/root/steamapps/libraryfolders.vdf", h + "/.var/app/com.valvesoftware.Steam/.local/share/Steam/steamapps/libraryfolders.vdf",
                                 "C:/Program Files (x86)/Steam/steamapps/libraryfolders.vdf", "C:/Program Files/Steam/steamapps/libraryfolders.vdf" };
    for (const auto& v : vdfs) {
        FILE* f = fopen(v.c_str(), "rb"); if (!f) continue; std::string t; char buf[4096]; size_t n; while ((n = fread(buf, 1, sizeof buf, f)) > 0) t.append(buf, n); fclose(f);
        for (size_t i = 0; (i = t.find("\"path\"", i)) != std::string::npos; ) { i += 6; size_t a2 = t.find('"', i); if (a2 == std::string::npos) break; size_t b2 = t.find('"', a2 + 1); if (b2 == std::string::npos) break;
            std::string lib; for (size_t k = a2 + 1; k < b2; k++) { if (t[k] == '\\' && k + 1 < b2 && t[k + 1] == '\\') k++; lib += t[k]; }   // (Windows' paths come with their backslashes doubled)
            std::string q = lib + "/steamapps/common/Quake 2/baseq2"; FILE* g = fopen((q + "/pak0.pak").c_str(), "rb"); if (g) { fclose(g); dir = q; return true; } i = b2 + 1; } }
    return own;
}

// ---- the map (IBSP 38): its lumps
struct Lump { uint32_t off, len; };
static V3 toWorld(const float* q) { return AT + V3(q[0] * S, q[2] * S, -q[1] * S); }   // (Quake: z up, y left of x)
struct Tex { std::string name; int w = 64, h = 64, layer = 0; };
using Ent = std::unordered_map<std::string, std::string>;
static std::vector<Ent> parseEnts(const std::string& t) {
    std::vector<Ent> out; size_t i = 0;
    while ((i = t.find('{', i)) != std::string::npos) { size_t z = t.find('}', i); if (z == std::string::npos) break; Ent e; size_t k = i;
        while (true) { size_t a = t.find('"', k); if (a == std::string::npos || a > z) break; size_t b2 = t.find('"', a + 1); size_t c = t.find('"', b2 + 1); size_t d = t.find('"', c + 1); if (d == std::string::npos || d > z) break;
            e[t.substr(a + 1, b2 - a - 1)] = t.substr(c + 1, d - c - 1); k = d + 1; }
        out.push_back(e); i = z + 1; }
    return out;
}
static float num(const Ent& e, const char* k, float def) { auto it = e.find(k); return it == e.end() ? def : (float)atof(it->second.c_str()); }
static std::string str(const Ent& e, const char* k) { auto it = e.find(k); return it == e.end() ? std::string() : it->second; }
static bool waterAt(V3 w);
static std::vector<Ent> mapEnts; static uint8_t mapPal[768]; static unsigned mapGen = 0;   // (4.6 the last map's entities and palette; mapGen counts loads)
// 5.0 a texture's stand-in when there is no Quake 2 to read it from (the gauntlet's maps without one): from the words in
// its name, a floor's tiles, a wall's bricks, metal plates, a crate, rock, sky, lava, water or a light; its colour nudged
// by the name so neighbouring walls differ. Our own, drawn here: nothing of id's
static void standIn(const std::string& name, uint8_t* dst, int TW) {
    std::string n = name; for (auto& c : n) c = (char)tolower((unsigned char)c); uint32_t h = 2166136261u; for (char c : n) h = (h ^ (uint8_t)c) * 16777619u;
    auto has = [&](std::initializer_list<const char*> ks) { for (const char* k : ks) if (n.find(k) != std::string::npos) return true; return false; };
    int kind = has({ "sky" }) ? 1 : has({ "lava" }) ? 2 : has({ "wter", "water", "slime", "bluwtr" }) ? 3 : has({ "light", "lite", "lt", "lamp" }) ? 4 : has({ "flor", "floor", "flr", "grnd", "grate", "stair", "step" }) ? 5
             : has({ "brk", "brick", "wall", "wslt", "wndw" }) ? 6 : has({ "box", "crate" }) ? 7 : has({ "met", "steel", "pipe", "door", "plate", "tech", "comp" }) ? 8 : has({ "rock", "stone", "cliff", "dirt" }) ? 9 : 0;
    const float hue = (h % 1000) / 1000.0f; V3 base = kind == 1 ? V3(0.25f, 0.35f, 0.55f) : kind == 2 ? V3(0.95f, 0.4f, 0.08f) : kind == 3 ? V3(0.15f, 0.32f, 0.42f) : kind == 4 ? V3(1.0f, 0.95f, 0.8f)
             : kind == 5 ? V3(0.42f, 0.40f, 0.36f) : kind == 6 ? V3(0.48f, 0.36f, 0.28f) : kind == 7 ? V3(0.45f, 0.36f, 0.2f) : kind == 8 ? V3(0.38f, 0.40f, 0.42f) : kind == 9 ? V3(0.4f, 0.37f, 0.32f) : V3(0.46f, 0.45f, 0.43f);
    base = base * (0.85f + 0.3f * hue) + V3(hue - 0.5f, 0.5f - hue, 0) * 0.05f;
    for (int y = 0; y < TW; y++) for (int x = 0; x < TW; x++) {
        uint32_t r = (uint32_t)(x * 73856093u) ^ (uint32_t)(y * 19349663u) ^ h; r = r * 1103515245u + 12345u; float nz = ((r >> 16) & 255) / 255.0f;
        float k = 0.85f + 0.2f * nz, line = 1;
        if (kind == 5) line = (x % 32 < 2 || y % 32 < 2) ? 0.55f : 1;                                                     // tiles
        else if (kind == 6) { int row = y / 16, off = (row & 1) * 16; line = (y % 16 < 2 || (x + off) % 32 < 2) ? 0.6f : 1; }   // bricks
        else if (kind == 8) { line = (x % 64 < 2 || y % 64 < 2) ? 0.55f : ((x % 64 == 6 || x % 64 == 57) && (y % 64 == 6 || y % 64 == 57)) ? 1.5f : 1; }   // plates, rivets
        else if (kind == 7) line = (x < 4 || y < 4 || x > TW - 5 || y > TW - 5 || abs(x - y) < 3 || abs(x + y - TW) < 3) ? 0.6f : 1;   // a crate's frame
        else if (kind == 9) k = 0.7f + 0.5f * nz;
        else if (kind == 2 || kind == 3) k = 0.8f + 0.3f * sinf(x * 0.2f + y * 0.13f) * 0.5f + 0.2f * nz;
        V3 c = base * (k * line); uint8_t* p = dst + ((size_t)y * TW + x) * 4;
        p[0] = (uint8_t)clampf(c.x * 255, 0, 255); p[1] = (uint8_t)clampf(c.y * 255, 0, 255); p[2] = (uint8_t)clampf(c.z * 255, 0, 255); p[3] = 255; }
}
static bool load() {
    tried = true; movers.clear(); waters.clear(); ladders.clear(); ladBox.clear(); lfloor.clear(); loadGen = W.gen;
    if (!findDir()) { why = "NO QUAKE 2 FOUND (SET --q2 TO ITS BASEQ2 FOLDER)"; return false; }
    openPaks(); std::vector<uint8_t> b;
    std::string mn = mapName; for (const char* x : { ".bsp", ".BSP" }) if (mn.size() > 4 && mn.substr(mn.size() - 4) == x) mn = mn.substr(0, mn.size() - 4);
    bool got = mapName == BUILTIN_GRIND ? (b.assign(GRIND_BSP, GRIND_BSP + GRIND_BSP_LEN), true) : mapName == BUILTIN_AMAP3 ? (b.assign(AMAP3_BSP, AMAP3_BSP + AMAP3_BSP_LEN), true) : mapIsFile() ? readAll(mapName, b) : false;
    if (!got && !mapGiven && !droppedBsp().empty()) got = readAll(droppedBsp(), b);
    if (!got) got = readFile("maps/" + mn + ".bsp", b) || readFile(mn + ".bsp", b);
    for (const auto& g : gameDirs()) if (!got) got = readAll(g + "/" + mn + ".bsp", b) || readAll(g + "/maps/" + mn + ".bsp", b);
    if (!got) { why = "NO " + mn + ".BSP FOUND: PUT IT BESIDE THE GAME"; fprintf(stderr, "quake 2: no %s.bsp in %s/maps, %s or the game's folder\n", mn.c_str(), dir.c_str(), dir.c_str()); return false; }
    if (b.size() < 160 || memcmp(b.data(), "IBSP", 4) != 0 || le32(b.data() + 4) != 38) { why = memcmp(b.data(), "QBSP", 4) == 0 ? "THE REMASTER'S MAPS ARE NOT READ YET" : "NOT A QUAKE 2 MAP"; return false; }
    Lump L[19]; for (int i = 0; i < 19; i++) { L[i].off = le32(b.data() + 8 + i * 8); L[i].len = le32(b.data() + 12 + i * 8); if ((size_t)L[i].off + L[i].len > b.size()) { why = "A BROKEN MAP"; return false; } }
    const uint8_t* B = b.data();
    auto F = [&](size_t at) { float v; memcpy(&v, B + at, 4); return v; };
    auto U16 = [&](size_t at) { return (uint32_t)B[at] | (uint32_t)B[at + 1] << 8; };
    // the palette (pics/colormap.pcx: its last 768 bytes); without it, grey
    uint8_t pal[768]; for (int i = 0; i < 256; i++) pal[i * 3] = pal[i * 3 + 1] = pal[i * 3 + 2] = (uint8_t)i;
    { std::vector<uint8_t> pc; if (readFile("pics/colormap.pcx", pc) && pc.size() > 769) memcpy(pal, pc.data() + pc.size() - 768, 768); }
    // texinfo (76 bytes): s and t (x y z offset each), flags, value, the texture's name
    const int nTi = (int)(L[5].len / 76); std::vector<float> tiv((size_t)nTi * 8); std::vector<uint32_t> tif(nTi); std::vector<int> tiTex(nTi);
    std::vector<Tex> tx; std::unordered_map<std::string, int> texAt;
    for (int i = 0; i < nTi; i++) { size_t o = L[5].off + (size_t)i * 76; for (int k = 0; k < 8; k++) tiv[(size_t)i * 8 + k] = F(o + k * 4); tif[i] = le32(B + o + 32);
        char nm[33]; memcpy(nm, B + o + 40, 32); nm[32] = 0; std::string n = nm; for (auto& c : n) c = (char)tolower((unsigned char)c);
        auto it = texAt.find(n); if (it == texAt.end()) { Tex t; t.name = n; t.layer = (int)tx.size(); texAt[n] = t.layer; tiTex[i] = t.layer; tx.push_back(t); } else tiTex[i] = it->second; }
    // the textures: .wal (8-bit, the palette's colours), each into a 128 x 128 layer of one array
    const int TW = 128; std::vector<uint8_t> rgba((size_t)TW * TW * 4 * std::max<size_t>(1, tx.size()));
    for (auto& t : tx) {
        std::vector<uint8_t> w; uint8_t* dst = rgba.data() + (size_t)t.layer * TW * TW * 4;
        if (readFile("textures/" + t.name + ".wal", w) && w.size() > 100) {
            t.w = (int)le32(w.data() + 32); t.h = (int)le32(w.data() + 36); uint32_t off = le32(w.data() + 40);
            if (t.w > 0 && t.h > 0 && (size_t)off + (size_t)t.w * t.h <= w.size())
                for (int y = 0; y < TW; y++) for (int x = 0; x < TW; x++) { uint8_t c = w[off + (size_t)(y * t.h / TW) * t.w + (x * t.w / TW)]; uint8_t* p = dst + ((size_t)y * TW + x) * 4; p[0] = pal[c * 3]; p[1] = pal[c * 3 + 1]; p[2] = pal[c * 3 + 2]; p[3] = 255; }
            continue; }
        int ww = 64; if (q2tex::make(t.name, dst, TW, ww)) { t.w = t.h = ww; continue; }   // (5.8.5 the user: "Can you create some textures for the bsps" a material of our own for the names we know)
        standIn(t.name, dst, TW);   // (5.0 missing, no Quake 2 here: a stand-in made from its name, not a grey check)
    }
    texs = (int)tx.size();
    // the faces of the world (model 0): each a fan of its edges' corners; its light from the light lump, packed into an atlas
    const uint32_t nV = L[2].len / 12, nE = L[11].len / 4, nSE = L[12].len / 4, nF = L[6].len / 20;
    // its models: 0 the world; the rest doors, lifts and the like (drawn where they stand, not solid: nothing opens them yet)
    std::vector<std::pair<uint32_t, uint32_t>> models; for (uint32_t k = 0; k + 1 <= L[13].len / 48; k++) models.push_back({ le32(B + L[13].off + k * 48 + 40), le32(B + L[13].off + k * 48 + 44) });
    if (models.empty()) models.push_back({ 0, nF });
    std::vector<Ent> ents = parseEnts(std::string((const char*)B + L[0].off, L[0].len));
    mapEnts = ents; memcpy(mapPal, pal, 768); mapGen++;   // (4.6 kept for q2mon.h: its monsters, items and barrels, and the palette)
    std::vector<int> modelEnt(models.size(), -1); for (int e = 0; e < (int)ents.size(); e++) { std::string mdl = str(ents[e], "model"); if (mdl.size() > 1 && mdl[0] == '*') { int k = atoi(mdl.c_str() + 1); if (k > 0 && k < (int)models.size()) modelEnt[k] = e; } }
    std::vector<MB> mm(models.size()); std::vector<int> moverOf(models.size(), -1);
    for (int k = 1; k < (int)models.size(); k++) { if (modelEnt[k] < 0) continue; const Ent& e = ents[modelEnt[k]]; std::string c = str(e, "classname");
        int kind = c == "func_door" ? 0 : c == "func_button" ? 1 : c == "func_plat" ? 2 : c.rfind("trigger_", 0) == 0 ? 3 : -1; if (kind < 0) continue;
        Mover mv; mv.kind = kind; mv.targetname = str(e, "targetname"); mv.target = str(e, "target"); mv.message = str(e, "message"); mv.sounds = (int)num(e, "sounds", 0);
        mv.speed = num(e, "speed", kind == 1 ? 40 : kind == 2 ? 200 : 100) * S; mv.wait = num(e, "wait", kind == 1 ? 1 : 3);
        const uint8_t* M = B + L[13].off + (size_t)k * 48; float mn[3] = { F(L[13].off + k * 48), F(L[13].off + k * 48 + 4), F(L[13].off + k * 48 + 8) }, mx[3] = { F(L[13].off + k * 48 + 12), F(L[13].off + k * 48 + 16), F(L[13].off + k * 48 + 20) }; (void)M;
        V3 a = toWorld(mn), b2 = toWorld(mx); mv.lo = V3(std::min(a.x, b2.x), std::min(a.y, b2.y), std::min(a.z, b2.z)); mv.hi = V3(std::max(a.x, b2.x), std::max(a.y, b2.y), std::max(a.z, b2.z));
        float ang = num(e, "angle", 0), lip = num(e, "lip", kind == 1 ? 4 : 8); float qd[3] = { 0, 0, 0 };   // (Quake 2's way: -1 up, -2 down, else across at that angle; the size along it, less lip)
        if (ang == -1) qd[2] = 1; else if (ang == -2) qd[2] = -1; else { qd[0] = cosf(ang * 3.14159265f / 180); qd[1] = sinf(ang * 3.14159265f / 180); }
        float size = fabsf(qd[0]) * (mx[0] - mn[0]) + fabsf(qd[1]) * (mx[1] - mn[1]) + fabsf(qd[2]) * (mx[2] - mn[2]);
        if (kind == 2) { float h = num(e, "height", (mx[2] - mn[2]) - lip); qd[0] = qd[1] = 0; qd[2] = -1; size = h + lip; mv.pos = 1; mv.state = 2; }   // (a lift starts down: up when stood on)
        V3 dw(qd[0], qd[2], -qd[1]); mv.move = dw * ((size - lip) * S);
        if (kind == 3) mv.move = V3();
        moverOf[k] = (int)movers.size(); movers.push_back(std::move(mv)); }
    // the water's volumes: the map's brushes whose contents are water, slime or lava
    { const uint32_t nB = L[14].len / 12, nBS = L[15].len / 4, nP = L[1].len / 20;
      for (uint32_t i = 0; i < nB; i++) { uint32_t fs = le32(B + L[14].off + i * 12), ns = le32(B + L[14].off + i * 12 + 4), ct = le32(B + L[14].off + i * 12 + 8);
          const bool lad = (ct & 0x20000000u) != 0; if ((!(ct & (8 | 16 | 32)) && !lad) || ns > 64) continue; Brush br;
          for (uint32_t k = 0; k < ns && fs + k < nBS; k++) { uint32_t pi = U16(L[15].off + (fs + k) * 4); if (pi >= nP) continue; size_t po = L[1].off + (size_t)pi * 20; br.pl.insert(br.pl.end(), { F(po), F(po + 4), F(po + 8), F(po + 12) }); }
          if (br.pl.empty()) continue;
          if (!lad) { waters.push_back(br); continue; }
          // 5.0.5 a ladder: its box from its axis-aligned planes (a ladder brush is a box), in our metres
          float lo[3] = { -1e9f, -1e9f, -1e9f }, hi[3] = { 1e9f, 1e9f, 1e9f };
          for (size_t k = 0; k + 3 < br.pl.size(); k += 4) for (int ax = 0; ax < 3; ax++) { if (br.pl[k + ax] > 0.99f) hi[ax] = std::min(hi[ax], br.pl[k + 3]); else if (br.pl[k + ax] < -0.99f) lo[ax] = std::max(lo[ax], -br.pl[k + 3]); }
          if (lo[0] < -1e8f || hi[0] > 1e8f || lo[1] < -1e8f || hi[1] > 1e8f || lo[2] < -1e8f || hi[2] > 1e8f) continue;
          auto toW = [&](float qx, float qy, float qz) { return AT + V3(qx, qz, -qy) * S; };
          V3 a2 = toW(lo[0], lo[1], lo[2]), b2 = toW(hi[0], hi[1], hi[2]);
          ladders.push_back(br); ladBox.push_back({ V3(std::min(a2.x, b2.x), std::min(a2.y, b2.y), std::min(a2.z, b2.z)), V3(std::max(a2.x, b2.x), std::max(a2.y, b2.y), std::max(a2.z, b2.z)) }); } }
    for (bool more = true; more; ) { more = false;   // 5.0.5 a ladder built of several brushes (rungs, rails, a stack of short ones, rungs with gaps between): one box
        for (size_t i = 0; i < ladBox.size() && !more; i++) for (size_t j = i + 1; j < ladBox.size(); j++) { auto& A = ladBox[i]; const auto& Bx = ladBox[j]; const float t = 0.3f;
            if (A.first.x > Bx.second.x + t || Bx.first.x > A.second.x + t || A.first.y > Bx.second.y + 0.8f || Bx.first.y > A.second.y + 0.8f || A.first.z > Bx.second.z + t || Bx.first.z > A.second.z + t) continue;
            A.first = V3(std::min(A.first.x, Bx.first.x), std::min(A.first.y, Bx.first.y), std::min(A.first.z, Bx.first.z)); A.second = V3(std::max(A.second.x, Bx.second.x), std::max(A.second.y, Bx.second.y), std::max(A.second.z, Bx.second.z));
            ladBox.erase(ladBox.begin() + j); more = true; break; } }
    const int LW = 1024; std::vector<uint8_t> lm((size_t)LW * LW * 4, 255); int sx = 2, sy = 0, shelf = 0;   // (texel 0,0: white, for faces without light)
    MB m, wm; faces = 0;
    for (size_t mi = 0; mi < models.size(); mi++) for (uint32_t fi = models[mi].first; fi < models[mi].first + models[mi].second && fi < nF; fi++) {
        size_t o = L[6].off + (size_t)fi * 20; uint32_t firstE = le32(B + o + 4), numE = U16(o + 8), ti = U16(o + 10); int32_t lofs; memcpy(&lofs, B + o + 16, 4); uint8_t style0 = B[o + 12];
        if (ti >= (uint32_t)nTi || numE < 3) continue; uint32_t fl = tif[ti];
        if (fl & (0x80 | 0x200)) continue;   // (nodraw, skip)
        std::vector<V3> q; std::vector<float> st;
        for (uint32_t k = 0; k < numE && firstE + k < nSE; k++) {
            int32_t se; memcpy(&se, B + L[12].off + (size_t)(firstE + k) * 4, 4); uint32_t e = (uint32_t)(se < 0 ? -se : se); if (e >= nE) continue;
            uint32_t vi = U16(L[11].off + (size_t)e * 4 + (se < 0 ? 2 : 0)); if (vi >= nV) continue;
            float p[3] = { F(L[2].off + vi * 12), F(L[2].off + vi * 12 + 4), F(L[2].off + vi * 12 + 8) }; q.push_back(toWorld(p));
            const float* v = &tiv[(size_t)ti * 8]; st.push_back(p[0] * v[0] + p[1] * v[1] + p[2] * v[2] + v[3]); st.push_back(p[0] * v[4] + p[1] * v[5] + p[2] * v[6] + v[7]); }
        if (q.size() < 3) continue;
        // its light: Quake 2 lights a face every 16 texels of its texture's s and t, from mins rounded down
        float mn[2] = { 1e9f, 1e9f }, mx[2] = { -1e9f, -1e9f }; for (size_t k = 0; k < q.size(); k++) for (int a = 0; a < 2; a++) { mn[a] = std::min(mn[a], st[k * 2 + a]); mx[a] = std::max(mx[a], st[k * 2 + a]); }
        int bmin[2], ext[2]; for (int a = 0; a < 2; a++) { bmin[a] = (int)floorf(mn[a] / 16); ext[a] = (int)ceilf(mx[a] / 16) - bmin[a] + 1; }
        int ax = 0, ay = 0; bool lit = lofs >= 0 && style0 != 255 && !(fl & (0x4 | 0x8)) && ext[0] > 0 && ext[1] > 0 && ext[0] <= 64 && ext[1] <= 64 && (size_t)lofs + (size_t)ext[0] * ext[1] * 3 <= L[7].len;   // (3.9.15 inside the light lump itself: a map never lit has none, and every face then points at the file's start, its entities read as light: the user's rainbow)
        if (lit) { if (sx + ext[0] + 1 > LW) { sx = 0; sy += shelf + 1; shelf = 0; } if (sy + ext[1] + 1 > LW) lit = false; else { ax = sx; ay = sy; sx += ext[0] + 1; shelf = std::max(shelf, ext[1]); } }
        if (lit) for (int y = 0; y < ext[1]; y++) for (int x = 0; x < ext[0]; x++) { const uint8_t* s = B + L[7].off + lofs + ((size_t)y * ext[0] + x) * 3; uint8_t* d = lm.data() + ((size_t)(ay + y) * LW + ax + x) * 4; d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; d[3] = 255; }
        const Tex& t = tx[tiTex[ti]]; V3 nrm = norm(cross(q[1] - q[0], q[2] - q[0])); float bright = (fl & 0x4) ? 2.0f : (fl & 0x1) ? 1.6f : 1.0f;
        if (!lit && bright == 1.0f) bright = 0.72f + 0.2f * nrm.y + 0.04f * fabsf(nrm.x);   // 3.9.15 no light baked for it (a map never lit): evenly lit, as Quake 2 shows one, shaded a little by its facing so the shapes read   // (sky, and light-giving faces: lit, not by the atlas)
        MB& dstM = moverOf[mi] >= 0 ? mm[mi] : (fl & (0x8 | 0x10 | 0x20)) ? wm : m;
        if (moverOf[mi] >= 0 && movers[moverOf[mi]].kind == 3) continue;   // (a trigger is never seen)
        unsigned i0 = (unsigned)dstM.v.size();
        for (size_t k = 0; k < q.size(); k++) {
            float lu = lit ? (ax + st[k * 2] / 16 - bmin[0] + 0.5f) / LW : 0.5f / LW, lv = lit ? (ay + st[k * 2 + 1] / 16 - bmin[1] + 0.5f) / LW : 0.5f / LW;
            dstM.add(q[k], nrm, V3(lu, lv, (float)t.layer), st[k * 2] / t.w, st[k * 2 + 1] / t.h, (fl & 0x20) ? -0.66f : (fl & 0x10) ? -0.33f : (fl & 0x8) ? -0.5f : bright); }   // (see-through: how much, as a negative)
        for (size_t k = 1; k + 1 < q.size(); k++) { dstM.idx.push_back(i0); dstM.idx.push_back(i0 + (unsigned)k); dstM.idx.push_back(i0 + (unsigned)k + 1); }
        if (mi == 0 && lit && nrm.y > 0.7f) for (size_t k = 1; k + 1 < q.size(); k++) { LTri lt; lt.a = q[0]; lt.b = q[k]; lt.c = q[k + 1]; size_t ix[3] = { 0, k, k + 1 };   // (a floor: what lights who stands on it)
            for (int c = 0; c < 3; c++) { lt.u[c] = (ax + st[ix[c] * 2] / 16 - bmin[0] + 0.5f) / LW; lt.v[c] = (ay + st[ix[c] * 2 + 1] / 16 - bmin[1] + 0.5f) / LW; } lfloor.push_back(lt); }
        const bool solidM = mi == 0 || (modelEnt[mi] >= 0 && str(ents[modelEnt[mi]], "classname") == "func_wall");
        if (!(fl & (0x8 | 0x10 | 0x20))) {   // (solid: not water, nor see-through)
            if (moverOf[mi] >= 0) { Mover& mv = movers[moverOf[mi]]; if (mv.dyn < 0) { mv.dyn = (int)W.ctDyn.size(); W.ctDyn.push_back({ {}, V3(), mv.lo - V3(0.1f, 0.1f, 0.1f), mv.hi + V3(0.1f, 0.1f, 0.1f) }); }
                for (size_t k = 1; k + 1 < q.size(); k++) { V3 n = cross(q[k] - q[0], q[k + 1] - q[0]); float l = len(n); if (l > 1e-6f) W.ctDyn[mv.dyn].tris.push_back({ q[0], q[k], q[k + 1], n * (1 / l) }); } }
            else if (solidM) for (size_t k = 1; k + 1 < q.size(); k++) W.addColTri(q[0], q[k], q[k + 1]); }
        faces++;
    }
    tris = (int)(m.idx.size() + wm.idx.size()) / 3; for (auto& x : mm) tris += (int)x.idx.size() / 3;
    if (!tris) { why = "THE MAP HAS NO FACES"; return false; }
    // its start: the first info_player_start (its origin and angle) in the entities' text
    { std::string ent((const char*)B + L[0].off, L[0].len); size_t p = ent.find("info_player_start"); start = AT; startYaw = 0;
      if (p != std::string::npos) { size_t a = ent.rfind('{', p), z = ent.find('}', p); std::string e = ent.substr(a, z - a); float o[3] = {}; float ang = 0;
          size_t q = e.find("\"origin\""); if (q != std::string::npos) sscanf(e.c_str() + e.find('"', q + 8) + 1, "%f %f %f", &o[0], &o[1], &o[2]);
          q = e.find("\"angle\""); if (q != std::string::npos) sscanf(e.c_str() + e.find('"', q + 7) + 1, "%f", &ang);
          start = toWorld(o) + V3(0, -24 * S, 0); float a2 = ang * 3.14159265f / 180; V3 d(cosf(a2), 0, -sinf(a2)); startYaw = atan2f(d.x, d.z); } }   // (the origin is the player's middle, 24 units over his feet)
    if (!g_noGL) {
        mesh.upload(m, "quake 2 level"); if (!wm.idx.empty()) glassMesh.upload(wm, "quake 2 water");
        for (int k = 1; k < (int)models.size(); k++) if (moverOf[k] >= 0 && !mm[k].idx.empty()) { movers[moverOf[k]].mesh.upload(mm[k], "quake 2 mover"); movers[moverOf[k]].drawn = true; }
        gfx::Sampler sa; sa.linear = true; sa.mips = true; sa.repeat = true; gfx::tex2DArray(texArr, TW, TW, std::max(1, (int)tx.size()), rgba.data(), sa);
        gfx::Sampler sl; sl.linear = true; gfx::tex2D(lmTex, gfx::RGBA8, LW, LW, lm.data(), sl);
    }
    lmCPU = lm; loaded = true; q2Have = true; q2WaterFn = waterAt; why = "LOADED " + mapName; return true;
}

// ---- drawn: its texture, times its light (Quake 2 lights at twice: its 128 is full)
static const char* VS = R"(#version 330 core
layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec3 aC; layout(location=3) in vec2 aUV; layout(location=4) in float aM;
uniform mat4 uVP; uniform vec3 uOff; out vec2 vUV, vLM; out float vL, vB; out vec3 vP;
void main(){ vUV = aUV; vLM = aC.xy; vL = aC.z; vB = aM; vP = aP + uOff; gl_Position = uVP*vec4(aP + uOff, 1.0); }
)";
static const char* FS = R"(#version 330 core
precision highp float; precision highp sampler2DArray;
uniform sampler2DArray uTex; uniform sampler2D uLm; uniform vec3 uCam; in vec2 vUV, vLM; in float vL, vB; in vec3 vP; out vec4 o;
void main(){ vec3 t = texture(uTex, vec3(vUV, vL)).rgb, l = texture(uLm, vLM).rgb*2.0; if(vB > 1.05) l = vec3(vB*0.6); if(vB > 0.0 && vB < 0.99) l = vec3(vB); if(vB < 0.0) l = vec3(1.0);
  float d = length(vP - uCam); vec3 c = t*l; c = mix(c, vec3(0.02), clamp((d - 60.0)/140.0, 0.0, 1.0)); o = vec4(c, vB < 0.0 ? -vB : 1.0); }
)";
static void draw(const M4& VP, V3 cam) {
    if (!loaded || g_noGL || cam.y > AT.y + 500) return;
    if (!progMade) { prog = makeProg("q2", VS, "", FS); progMade = true; }
    prog.use(); prog.m4("uVP", VP); prog.v3("uCam", cam); gfx::bind(10, texArr); prog.i1("uTex", 10); gfx::bind(14, lmTex); prog.i1("uLm", 14);
    prog.v3("uOff", V3()); mesh.draw();
    for (auto& mv : movers) if (mv.drawn) { prog.v3("uOff", mv.move * mv.pos); mv.mesh.draw(); }
    if (glassMesh.n) { prog.v3("uOff", V3()); gfx::blend(gfx::B_ALPHA); gfx::depthWrite(false); glassMesh.draw(); gfx::depthWrite(true); gfx::blend(gfx::B_OFF); }   // (3.9.10 water and glass: see-through, over the rest)
}
// ---- the portals: one in the first shop (inside its door), one behind you at the level's start
static V3 shopPortal() { const float* d = W.shopDoor; return V3(d[0] + d[3] * 2.2f, d[1] + 1.25f, d[2] + d[4] * 2.2f); }
static float shopYaw() { return atan2f(W.shopDoor[3], W.shopDoor[4]); }
static V3 backPortal() { return start + V3(-sinf(startYaw), 0, -cosf(startYaw)) * 2.0f + V3(0, 1.25f, 0); }
static bool shopHas() { return W.shopDoors > 0 && (W.shopDoor[3] != 0 || W.shopDoor[4] != 0); }
// the light where you stand: the floor under you, its light there (as the faces show it: twice), eased
static void stepLight(float dt) {
    V3 p = me.pos; float best = -1e9f; V3 col(1, 1, 1); bool got = false; const int LW = 1024;
    for (const LTri& t : lfloor) {
        float d = (t.b.x - t.a.x) * (t.c.z - t.a.z) - (t.c.x - t.a.x) * (t.b.z - t.a.z); if (fabsf(d) < 1e-9f) continue;
        float u = ((p.x - t.a.x) * (t.c.z - t.a.z) - (t.c.x - t.a.x) * (p.z - t.a.z)) / d, v = ((t.b.x - t.a.x) * (p.z - t.a.z) - (p.x - t.a.x) * (t.b.z - t.a.z)) / d;
        if (u < 0 || v < 0 || u + v > 1) continue; float y = t.a.y + (t.b.y - t.a.y) * u + (t.c.y - t.a.y) * v; if (y > p.y + 0.5f || y < best) continue;
        float lu = t.u[0] + (t.u[1] - t.u[0]) * u + (t.u[2] - t.u[0]) * v, lv = t.v[0] + (t.v[1] - t.v[0]) * u + (t.v[2] - t.v[0]) * v;
        int x = std::clamp((int)(lu * LW), 0, LW - 1), z = std::clamp((int)(lv * LW), 0, LW - 1); const uint8_t* c = &lmCPU[((size_t)z * LW + x) * 4];
        col = V3(c[0], c[1], c[2]) * (2.0f / 255); best = y; got = true; }
    if (got) lightNow = lightNow + (col - lightNow) * (1 - expf(-6 * dt));
}
static bool waterAt(V3 w) {   // (3.9.10 inside one of its water volumes)
    if (!loaded) return false; V3 r = (w - AT) * (1 / S); float q[3] = { r.x, -r.z, r.y };
    for (const Brush& br : waters) { bool in = true; for (size_t k = 0; k + 3 < br.pl.size() && in; k += 4) if (br.pl[k] * q[0] + br.pl[k + 1] * q[1] + br.pl[k + 2] * q[2] > br.pl[k + 3]) in = false; if (in) return true; }
    return false;
}
// 5.0.5 (the user: "can we fix lifts and ladders in the q2 gauntlet") a ladder within reach of someone standing at p (their
// body, 0.5 m round it): its index, else -1; top: how high it goes
static float liftPos(int i) { int n = 0; for (const Mover& m : movers) if (m.kind == 2 && n++ == i) return m.pos; return 0; }   // (5.0.5 0 at the top, 1 at the bottom)
static bool liftBox(int i, V3* lo, V3* hi, V3* move) { if (!loaded) return false; int n = 0; for (const Mover& m : movers) if (m.kind == 2 && n++ == i) { *lo = m.lo; *hi = m.hi; *move = m.move; return true; } return false; }   // (5.0.5 the i-th lift, up as it stands at the top; move: to the bottom)
static bool ladderBox(int i, V3* lo, V3* hi) { if (!loaded || i < 0 || i >= (int)ladBox.size()) return false; *lo = ladBox[i].first; *hi = ladBox[i].second; return true; }   // (5.0.5 nav.h's links)
static int ladderAt(V3 p, float* top, V3* mid) {
    if (!loaded) return -1;
    for (int i = 0; i < (int)ladBox.size(); i++) { const V3& lo = ladBox[i].first, & hi = ladBox[i].second;
        if (p.x > lo.x - 0.55f && p.x < hi.x + 0.55f && p.z > lo.z - 0.55f && p.z < hi.z + 0.55f && p.y + 1.6f > lo.y && p.y < hi.y + 0.3f) { if (top) *top = hi.y; if (mid) *mid = (lo + hi) * 0.5f; return i; } }
    return -1;
}
static float cool = 0; static bool rearmed = true;
// ---- 3.9.10 its moving parts, as Quake 2 runs them
static void openMover(Mover& m) {
    if (m.kind == 2) return; if (m.state == 0 || m.state == 3) { m.state = 1; if (m.kind == 0) opened++; tone(m.kind == 1 ? 520 : 140, m.kind == 1 ? 0.08f : 0.35f, 0.35f, m.kind == 1 ? 2 : 1, m.kind == 1 ? 0 : -40); }
}
static void fire(const std::string& t) { if (t.empty()) return; for (auto& m : movers) if (m.targetname == t && m.kind != 3) openMover(m); }
// 5.0.5 who can open a door, press a button or ride a lift: you in free roam; in the gauntlet, everyone standing in the level
// (the bots too, and the other one online)
static std::vector<V3> who;
static bool playerIn(V3 lo, V3 hi, float pad) { for (const V3& f : who) if (f.x > lo.x - pad && f.x < hi.x + pad && f.z > lo.z - pad && f.z < hi.z + pad && f.y + 1.8f > lo.y - pad && f.y < hi.y + pad) return true; return false; }
static bool standingOn(V3 lo, V3 hi) { for (const V3& f : who) if (f.x > lo.x && f.x < hi.x && f.z > lo.z && f.z < hi.z && fabsf(f.y - hi.y) < 0.35f) return true; return false; }
static void stepMovers(float dt) {
    for (auto& m : movers) {
        V3 off = m.move * m.pos, lo = m.lo + off, hi = m.hi + off; m.msgCool = std::max(0.0f, m.msgCool - dt);
        bool onTop = standingOn(lo, hi);
        if (m.kind == 0) {   // a door: opens as you come to it (one with a name only when it is told to; touched, it says why not)
            if (m.targetname.empty() && playerIn(lo, hi, 1.5f)) openMover(m);
            else if (!m.targetname.empty() && m.state == 0 && !m.message.empty() && m.msgCool <= 0 && playerIn(lo, hi, 0.45f)) { say(m.message.c_str(), SAY_INFO, 2.0f); m.msgCool = 3; }
        } else if (m.kind == 1) { if (m.state == 0 && playerIn(lo, hi, 0.45f)) { openMover(m); pressed++; fire(m.target); } }   // a button: pressed by walking into it
        else if (m.kind == 2) {   // a lift: down to start; stood on, it rises; left at the top a while, it goes down
            if (m.state == 2 && onTop) { m.state = 3; tone(110, 0.4f, 0.3f, 1, 30); }
            if (m.state == 0) { if (onTop) m.timer = 3; else if ((m.timer -= dt) <= 0) m.state = 1; }
        } else {   // a trigger: walked into, what it points at goes
            if (playerIn(lo, hi, 0) && m.timer <= 0) { fire(m.target); if (!m.message.empty()) say(m.message.c_str(), SAY_INFO, 2.0f); m.timer = 1.5f; } else m.timer = std::max(0.0f, m.timer - dt);
            continue; }
        float L = std::max(len(m.move), 1e-3f), dp = m.speed * dt / L; const float pos0 = m.pos;
        if (m.state == 1) { m.pos += dp; if (m.pos >= 1) { m.pos = 1; m.state = 2; m.timer = m.wait; } }
        else if (m.state == 3) { m.pos -= dp; if (m.pos <= 0) { m.pos = 0; m.state = 0; m.timer = 3; } }
        else if (m.state == 2 && m.kind != 2 && m.wait >= 0) { if ((m.timer -= dt) <= 0 && !(m.kind == 0 && m.targetname.empty() && playerIn(lo, hi, 1.5f))) m.state = 3; }
        if (m.dyn >= 0 && m.dyn < (int)W.ctDyn.size()) W.ctDyn[m.dyn].off = m.move * m.pos;
        // 5.1.9 (the user: "fix feet sinking through the floor on gauntlet on stairs and lifts") whoever stands on a lift goes
        // with it the same step: it had moved first and they were put back on top of it only on their own next step, a
        // frame under its floor going up (and drawn still lower, the body easing up as after a stair)
        if (m.kind == 2 && m.pos != pos0) { const float dy = m.move.y * (m.pos - pos0);
            for (int i = 0; i < NSLOT; i++) { Fighter& f = fighters[i]; if (!f.on || !f.alive || f.air) continue;
                if (f.pos.x > lo.x && f.pos.x < hi.x && f.pos.z > lo.z && f.pos.z < hi.z && fabsf(f.pos.y - hi.y) < 0.35f) { f.pos.y += dy; f.lastPos.y += dy; q2LiftCarried++; } } }
    }
}
static void step(float dt) {
    who.clear();
    if (br::on) {   // (5.0 the gauntlet runs the level: no portals, gauntlet.h moves people in and out. 5.0.5 but its doors and lifts work, for whoever is in it)
        if (!loaded) return; for (const Fighter& f : fighters) if (f.on && f.alive && f.pos.y < AT.y + 400) who.push_back(f.pos);
        if (!who.empty()) stepMovers(dt); return; }
    if (me.on) who.push_back(me.pos);
    cool = std::max(0.0f, cool - dt);
    if (loaded && W.gen != loadGen) { loaded = false; bool was = inside; load(); if (!loaded) inside = false; (void)was; }   // (the town built again: its solids with it)
    if (loaded && inside) { stepMovers(dt); stepLight(dt); }
    if (!me.on || !me.alive || me.riding || cool > 0) { inside = inside && me.on; return; }
    if (!inside) {
        if (!rearmed) { if (flatDist(me.pos, shopPortal()) > 2.4f) rearmed = true; else return; }   // (4.1 back out of the level: not straight in again, still walking; first walk away from it)
        if (!shopHas() || flatDist(me.pos, shopPortal()) > 0.9f || fabsf(me.pos.y + 1.25f - shopPortal().y) > 1.5f) return;
        if (!tried) load(); if (!loaded) { say(why.c_str(), SAY_INFO, 2.5f); cool = 3; return; }
        me.pos = start; me.yaw = footYaw = startYaw; me.vel = V3(); inside = true; entered++; cool = 1.0f;
        tone(300, 0.5f, 0.5f, 2, 1400); tone(900, 0.6f, 0.35f, 2, -500, 0.1f); say("INTO QUAKE 2", SAY_COOL, 1.5f);
    } else if (flatDist(me.pos, backPortal()) < 0.9f && fabsf(me.pos.y + 1.25f - backPortal().y) < 1.5f) {
        V3 p = shopPortal(); me.pos = V3(p.x - W.shopDoor[3] * 1.4f, W.shopDoor[1], p.z - W.shopDoor[4] * 1.4f); me.yaw = footYaw = shopYaw() + 3.14159265f; me.vel = V3(); inside = false; left++; cool = 1.0f; rearmed = false;
        tone(300, 0.5f, 0.5f, 2, 1400); say("BACK TO FOG CITY", SAY_COOL, 1.5f);
    }
}
static bool in(V3 p) { return loaded && p.y < AT.y + 400; }   // (somewhere in the level: the town's ground, water and buildings aren't there)
static bool goNow = false; static float goAt[3] = { NAN, 0, 0 };   // (--q2go, tests: straight in once you're on foot; --q2at X Z YAW: there, metres from its start, standing on its floor)
// the portals seen: only once a Quake 2 is found (no portal that goes nowhere); the shop's from 60 m, the level's in it
static int avail = -1;
static bool shopShown() { if (br::on) return false; if (avail < 0) avail = findDir() ? 1 : 0; return avail == 1 && shopHas() && me.on && !inside && flatDist(shopPortal(), camPos) < 60; }
static bool backShown() { if (br::on) return false; return inside && loaded; }
// 3.9.10 (the user: "i dont want to hunt for it"): a column of light over the portal shop's door, seen from anywhere on the track
static V3 beaconAt() { const float* d = W.shopDoor; return V3(d[0] - d[3] * 1.2f, d[1], d[2] - d[4] * 1.2f); }
static float beaconT = 0; static int beaconN = 0; static unsigned beaconSeed = 777u;
static float beaconR() { beaconSeed = beaconSeed * 1664525u + 1013904223u; return (beaconSeed >> 8) * (1.0f / 16777216.0f); }   // (its own dice: the race's must not change)
static void beacon(float dt) {
    if (avail < 0) avail = findDir() ? 1 : 0;
    if (br::on || avail != 1 || !shopHas() || inside || flatDist(beaconAt(), camPos) > 900) return;   // (5.0 the battle royale: no portal to it, no beacon)
    for (beaconT += dt; beaconT > 1 / 90.0f; beaconT -= 1 / 90.0f) { beaconN++;
        spawn(beaconAt() + V3(beaconR() - 0.5f, 3 + beaconR() * 160, beaconR() - 0.5f), V3(0, 5, 0), 1.2f, 3.0f, 0, V3(3.0f, 0.7f, 3.2f), 0.9f, 1, 0); }
}
static const float PR = 0.9f;   // (their opening's radius: the free roam portal's, a seventh)
static void drawPortals(Prog& p, bool lit) {
    for (int k = 0; k < 2; k++) { if (!(k ? backShown() : shopShown())) continue; if (!portal::built) portal::build();
        V3 at = k ? backPortal() : shopPortal(); float yw = k ? startYaw : shopYaw();
        if (lit) { p.v3("uPaint", V3(0.6f, 0.2f, 0.55f)); p.f1("uChrome", 0.3f); p.f1("uBrake", 0); }
        p.m4("uModel", mul(translate(at), mul(rotY(yw), scale(PR / portal::R_IN, PR / portal::R_IN, PR / portal::R_IN)))); portal::frame.draw(); }
}
static void fx(std::vector<float>& pv, V3 R, V3 U) {
    if (shopShown()) portal::fxRing(pv, R, U, shopPortal(), shopYaw(), PR, true, 0.045f);   // (small: dimmer, or it blooms over the shopfront)
    if (backShown() && len(backPortal() - camPos) > 2.5f) portal::fxRing(pv, R, U, backPortal(), startYaw, PR, true, 0.045f);   // (not when the camera is right at it: it looked through it, all pink)
}
}   // namespace q2
static void q2step(float dt) { if (q2::goNow && me.on && !q2::inside) { q2::goNow = false; if (!q2::tried) q2::load(); if (q2::loaded) { me.pos = q2::start; me.yaw = footYaw = q2::startYaw;
        if (std::isfinite(q2::goAt[0])) { V3 p = q2::start + V3(q2::goAt[0], 0, q2::goAt[1]); p.y = W.ctFloor(p.x, p.z, q2::start.y + 1.0f); me.pos = p; me.yaw = footYaw = q2::goAt[2]; }
        me.vel = V3(); q2::inside = true; q2::entered++; q2::cool = 1; } } q2::step(dt); q2::beacon(dt); q2mon::step(dt); q2In = q2::inside; }
static void q2draw(const M4& VP, V3 cam) { q2::draw(VP, cam); q2mon::draw(VP, cam); }
static bool q2light(V3& c) { if (!q2::inside || !q2::loaded) return false; c = q2::lightNow; return true; }   // (3.9.10 in the level: its light, for you)
static void q2drawPortals(Prog& p, bool lit) { q2::drawPortals(p, lit); }
static bool q2fxOn() { return q2::shopShown() || q2::backShown(); }
static void q2fx(std::vector<float>& pv, V3 R, V3 U) { q2::fx(pv, R, U); }
#else
static void q2step(float) {}
static void q2draw(const M4&, V3) {}
static bool q2light(V3&) { return false; }
static void q2drawPortals(Prog&, bool) {}
static bool q2fxOn() { return false; }
static void q2fx(std::vector<float>&, V3, V3) {}
#endif
