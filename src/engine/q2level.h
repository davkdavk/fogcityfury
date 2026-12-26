#include <dirent.h>
// q2level.h - 3.9.9 (the user: "it would be fun to walk up to a shop and have a mini portal that takes you into a quake 2
// single player level"). A Quake 2 map, read at run time from the player's own Quake 2 (its baseq2 folder: the .pak files,
// or loose files), never shipped with the game: id's maps and textures are theirs. Drawn its own way (its textures
// through the game's palette, its own baked light), solid through the triangle collider (world.h ctris), far under the
// town so nothing of either is seen from the other. A small portal in the first shop takes you there; one behind you
// at the level's start brings you back. The 2023 remaster's maps (QBSP) are not read yet: the original's (IBSP 38) are.
#pragma once
#ifndef FCF_GFX_XSDK
#include "../data/grind_bsp.h"   // 5.7.2 Grind, by headshot: the gauntlet map built in (GPL-3.0 with the game)
#include "../data/spirit2dm1_bsp.h"   // 6.5 spirit2dm1, "awaiting resurrection", by Tim "spirit" Schaefer (GPL-2.0 or later; its source and licence are in gauntlet/)
#include "../data/amap3_bsp.h"   // 5.8.4 amap3, the user's own map (made with MAPGEN), built in beside Grind
#include "q2tex.h"   // 5.8.5 the maps' textures, drawn from their names
namespace q2 {
static const char* BUILTIN_GRIND = "(built in) grind.bsp";   // (the gauntlet's name for it: q2level reads it from the game itself)
static const char* BUILTIN_SPIRIT = "(built in) spirit2dm1.bsp";   // (6.5 the third)
static const char* BUILTIN_AMAP3 = "(built in) amap3.bsp";   // (5.8.4 the second one built in)
static const float S = 1.0f / 32;            // Quake units to metres (a player, 56 units, is 1.75 m)
static V3 AT(0, -2000, 0);              // where the level is placed: far under the town. (6.6 an island's bases lie one under another, 600 m apart: complex.h. This is the one in use)
static float atY() { return AT.y; } static bool moreMaps = false;   // (moreMaps: read beside the last one, whose solids stay)
static std::vector<std::string> texNames; static std::vector<V3> lampAt; static void (*hillDraw)(const M4&, V3) = nullptr;   // 6.4 the place under the hills is drawn with deepart.h's materials: the level's texture names in order, where its light fittings are, the drawing
struct HillDoor { float yaw;   /* found: whichever of the four ways its best wall faces */ V3 at; bool ok; float sill = 0; }; static std::vector<HillDoor> hillDoors; static int doorSpots = 0, curves = 0;   // 6.4 where a passage from a hillside comes through a wall of the level (complex.h asks for so many; load() finds the walls and cuts them): the middle of its sill
static const size_t MOSTDOORS = 4;   // (6.6 the most doorways a level has: deepart.h's uHole. A third had no cut in its wall in 6.5, drawn shut and walked through)
static const float HD_X = 1.2f, HD_Y = 2.5f;   // (half the opening, its height)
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
struct Brush { std::vector<float> pl; uint32_t ct = 0; };   // (6.2 ct: its contents, C_LAVA, C_SLIME or C_WATER)   // (nx ny nz d, per plane: inside where every n.p <= d)
static std::vector<Brush> waters; static const uint32_t C_LAVA = 8, C_SLIME = 16, C_WATER = 32;
struct LiqFace { std::vector<V3> p; std::vector<float> st; float layer = 0; uint32_t ct = 0; };   // 6.2 a liquid's level surface: its corners, its texture's s and t at each, its layer: q2pool.h draws these
static std::vector<LiqFace> liqFaces; static uint32_t contentsAt(V3 w);
static std::vector<Brush> ladders; static std::vector<std::pair<V3, V3>> ladBox;   // 5.0.5 its ladders (contents 0x20000000), and each one's box in our metres
// 3.9.10 its light at your feet: the floors' triangles with their light's place in the atlas, and the atlas kept, to light you by
struct LTri { V3 a, b, c; float u[3], v[3]; bool turned = false; };   // (6.2 turned: a floor as Quake 2's own compiler winds one, its corners the other way round. stepLight passes these over, as it always has; q2pool.h does not)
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
// 6.7 (the user: "can we ray trace the bsp lighting as well ?") a mesh of the level's to the GPU, and to the ray tracer with colours a bounce can use: its
// own vertices keep where they are in the lightmap there. By the texture's name: a lamp glows a little (its light is a light of its own: scene.h rtFeed)
static void rtUp(Mesh& M, const MB& m, const char* label) {
    auto up = g_rtUpload; g_rtUpload = nullptr; M.upload(m, label); g_rtUpload = up; if (!up || g_noGL || m.idx.empty()) return; std::vector<Vtx> v = m.v; std::vector<V3> c; std::vector<char> lamp;
    for (const std::string& n : texNames) { auto has = [&](const char* w) { return n.find(w) != std::string::npos; }; const bool l = has("light") || has("lamp") || has("ceil"); lamp.push_back(l); c.push_back(l ? V3(0.22f, 0.12f, 0.055f) : has("conc") || has("rock") || has("brick") || has("stone") ? V3(0.34f, 0.32f, 0.29f) : has("rust") || has("wood") ? V3(0.30f, 0.17f, 0.10f) : has("dark") || has("_dk") ? V3(0.12f, 0.11f, 0.10f) : has("floor") || has("tread") ? V3(0.20f, 0.17f, 0.14f) : V3(0.26f, 0.20f, 0.15f)); }
    for (Vtx& q : v) { const int id = (int)(q.b + 0.5f); const bool in = id >= 0 && id < (int)c.size(); const V3 k = in ? c[id] : V3(0.26f, 0.20f, 0.15f); q.r = k.x; q.g = k.y; q.b = k.z; q.mat = in && lamp[id] ? 6.0f : 0.0f; }
    up(M.rtNew(), v.data(), (int)v.size(), m.idx.data(), (int)m.idx.size()); }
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
static std::vector<uint8_t> rawMap;   // (the map itself, to ask what is where: rawLeaf)
static uint32_t rawLeaf(V3 w) {   // (0, room, wherever the file has no tree to say)
    const size_t N = rawMap.size(); if (N < 160) return 0; const uint8_t* B = rawMap.data(); auto F = [&](size_t at) { float v; memcpy(&v, B + at, 4); return v; }; auto off = [&](int k) { return (size_t)le32(B + 8 + k * 8); }; auto cnt = [&](int k, size_t sz) { return (int32_t)(le32(B + 12 + k * 8) / sz); };
    const int32_t nn = cnt(4, 28), nl = cnt(8, 28), np = cnt(1, 20); if (nn < 1 || nl < 1 || cnt(13, 48) < 1) return 0; const V3 r = (w - AT) * (1 / S); const float q[3] = { r.x, -r.z, r.y }; int32_t n = (int32_t)le32(B + off(13) + 36);
    for (int g = 0; n >= 0 && g < 4096; g++) { if (n >= nn) return 0; const size_t o = off(4) + (size_t)n * 28; const int32_t pi = (int32_t)le32(B + o); if (pi < 0 || pi >= np) return 0; const size_t po = off(1) + (size_t)pi * 20; const float d = F(po) * q[0] + F(po + 4) * q[1] + F(po + 8) * q[2] - F(po + 12); n = (int32_t)le32(B + o + (d >= 0 ? 4 : 8)); }
    const int32_t l = -1 - n; return n >= 0 || l >= nl ? 0 : le32(B + off(8) + (size_t)l * 28); }
// 6.4.1 is this inside the map's solid parts, its glass, or outside it (all solid)? What nobody may walk or climb into, whatever the walls we made of its faces say. The passages from the hills are cut through it
// (solid and windows. 6.6 not the map-maker's clip brushes, 0x10000: unseen ramps over stairs and fences at ledges, which the floor and the walls here know nothing of. The user, on
// spirit2dm1: "going up the stairs ... takes you back to the door thinking I'm out of bounds", "walking off high ledges doesn't work", "invisible blockers")
static bool solidMap(V3 w) { if (!loaded || rawMap.empty() || !(rawLeaf(w) & (1 | 2))) return false;
    for (const HillDoor& h : hillDoors) if (h.ok) { const V3 f(sinf(h.yaw), 0, cosf(h.yaw)), d = w - h.at; const float z = dot(d, f); if (z > -0.5f && z < 8 && fabsf(d.x * f.z - d.z * f.x) < 2.0f && d.y > -0.5f && d.y < 3.2f) return false; } return true; }
static bool load() {
    // 6.4 read again under the same town: the last one's solids first go (they had stayed, one level's walls and shut doors in the next)
    { static unsigned gen0 = ~0u; static size_t n0 = 0; if (moreMaps) {} else if (gen0 == W.gen && W.ctris.size() >= n0) { W.ctris.resize(n0); W.ctBuilt = (size_t)-1; for (Mover& m : movers) if (m.dyn >= 0 && m.dyn < (int)W.ctDyn.size()) W.ctDyn[m.dyn].tris.clear(); } else { gen0 = W.gen; n0 = W.ctris.size(); } }
    tried = true; movers.clear(); waters.clear(); liqFaces.clear(); ladders.clear(); ladBox.clear(); lfloor.clear(); loadGen = W.gen;
    if (!findDir()) { why = "NO QUAKE 2 FOUND (SET --q2 TO ITS BASEQ2 FOLDER)"; return false; }
    openPaks(); std::vector<uint8_t> b;
    std::string mn = mapName; for (const char* x : { ".bsp", ".BSP" }) if (mn.size() > 4 && mn.substr(mn.size() - 4) == x) mn = mn.substr(0, mn.size() - 4);
    bool got = mapName == BUILTIN_GRIND ? (b.assign(GRIND_BSP, GRIND_BSP + GRIND_BSP_LEN), true) : mapName == BUILTIN_SPIRIT ? (b.assign(SPIRIT2DM1_BSP, SPIRIT2DM1_BSP + SPIRIT2DM1_BSP_LEN), true) : mapName == BUILTIN_AMAP3 ? (b.assign(AMAP3_BSP, AMAP3_BSP + AMAP3_BSP_LEN), true) : mapIsFile() ? readAll(mapName, b) : false;
    if (!got && !mapGiven && !droppedBsp().empty()) got = readAll(droppedBsp(), b);
    if (!got) got = readFile("maps/" + mn + ".bsp", b) || readFile(mn + ".bsp", b);
    for (const auto& g : gameDirs()) if (!got) got = readAll(g + "/" + mn + ".bsp", b) || readAll(g + "/maps/" + mn + ".bsp", b);
    if (!got) { why = "NO " + mn + ".BSP FOUND: PUT IT BESIDE THE GAME"; fprintf(stderr, "quake 2: no %s.bsp in %s/maps, %s or the game's folder\n", mn.c_str(), dir.c_str(), dir.c_str()); return false; }
    if (b.size() < 160 || memcmp(b.data(), "IBSP", 4) != 0 || le32(b.data() + 4) != 38) { why = memcmp(b.data(), "QBSP", 4) == 0 ? "THE REMASTER'S MAPS ARE NOT READ YET" : "NOT A QUAKE 2 MAP"; return false; }
    Lump L[19]; for (int i = 0; i < 19; i++) { L[i].off = le32(b.data() + 8 + i * 8); L[i].len = le32(b.data() + 12 + i * 8); if ((size_t)L[i].off + L[i].len > b.size()) { why = "A BROKEN MAP"; return false; } }
    const uint8_t* B = b.data(); rawMap = b;
    auto F = [&](size_t at) { float v; memcpy(&v, B + at, 4); return v; };
    auto U16 = [&](size_t at) { return (uint32_t)B[at] | (uint32_t)B[at + 1] << 8; };
    // what the map itself has at a point (its tree): 1 solid, 2 window, 8 | 16 | 32 lava, slime, water, 0x10000 a wall for players only; 0 room
    auto leafAt = [&](V3 w) { return rawLeaf(w); };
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
        q2tex::standIn(t.name, dst, TW);   // (5.0 missing, no Quake 2 here: a stand-in made from its name, not a grey check)
    }
    texs = (int)tx.size(); texNames.clear(); lampAt.clear(); for (const Tex& t : tx) texNames.push_back(t.name);
    struct Wall { unsigned i0, k; V3 mid, n; }; std::vector<Wall> walls; std::vector<std::array<V3, 3>> flats; std::vector<std::vector<V3>> hard;   // 6.4 the hill's: each wall face learns how high it stands over its floor and how tall the room is, so the walls can be built up from the floor (kick plate, panels, beam)
    // the faces of the world (model 0): each a fan of its edges' corners; its light from the light lump, packed into an atlas
    const uint32_t nV = L[2].len / 12, nE = L[11].len / 4, nSE = L[12].len / 4, nF = L[6].len / 20;
    // its models: 0 the world; the rest doors, lifts and the like (drawn where they stand, not solid: nothing opens them yet)
    std::vector<std::pair<uint32_t, uint32_t>> models; for (uint32_t k = 0; k + 1 <= L[13].len / 48; k++) models.push_back({ le32(B + L[13].off + k * 48 + 40), le32(B + L[13].off + k * 48 + 44) });
    if (models.empty()) models.push_back({ 0, nF });
    std::vector<Ent> ents = parseEnts(std::string((const char*)B + L[0].off, L[0].len));
    mapEnts = ents; memcpy(mapPal, pal, 768); { static unsigned n = 0; mapGen = ++n; }   // (4.6 kept for q2mon.h: its monsters, items and barrels, and the palette)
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
          const bool lad = (ct & 0x20000000u) != 0; if ((!(ct & (8 | 16 | 32)) && !lad) || ns > 64) continue; Brush br; br.ct = ct & C_LAVA ? C_LAVA : ct & C_SLIME ? C_SLIME : C_WATER;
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
        if ((fl & (0x80 | 0x200)) && !(q2tex::hill && (fl & 0x4))) continue;   // (nodraw, skip)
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
        if (mi == 0 && (fl & (0x8 | 0x10 | 0x20)) && fabsf(nrm.y) > 0.95f) {   // 6.2 the level top of a pool of water, slime or lava: q2pool.h's (seen from both sides in the map: kept once)
            V3 mid; for (const V3& p : q) mid = mid + p * (1.0f / q.size()); const uint32_t ct = contentsAt(mid - V3(0, 0.1f, 0));
            if (ct && !contentsAt(mid + V3(0, 0.1f, 0))) { bool had = false; for (const LiqFace& l : liqFaces) { V3 m2; for (const V3& p : l.p) m2 = m2 + p * (1.0f / l.p.size()); had = had || (l.p.size() == q.size() && len(m2 - mid) < 0.02f); }
                if (!had) { LiqFace l; l.p = q; l.ct = ct; l.layer = (float)t.layer; for (size_t k = 0; k < q.size(); k++) { l.st.push_back(st[k * 2] / t.w); l.st.push_back(st[k * 2 + 1] / t.h); } liqFaces.push_back(l); }
                faces++; continue; } }
        unsigned i0 = (unsigned)dstM.v.size();
        for (size_t k = 0; k < q.size(); k++) {
            float lu = lit ? (ax + st[k * 2] / 16 - bmin[0] + 0.5f) / LW : 0.5f / LW, lv = lit ? (ay + st[k * 2 + 1] / 16 - bmin[1] + 0.5f) / LW : 0.5f / LW;
            dstM.add(q[k], nrm, V3(lu, lv, (float)t.layer), st[k * 2] / t.w, st[k * 2 + 1] / t.h, (fl & 0x20) ? -0.66f : (fl & 0x10) ? -0.33f : (fl & 0x8) ? -0.5f : bright); }   // (see-through: how much, as a negative)
        for (size_t k = 1; k + 1 < q.size(); k++) { dstM.idx.push_back(i0); dstM.idx.push_back(i0 + (unsigned)k); dstM.idx.push_back(i0 + (unsigned)k + 1); }
        if (mi == 0 && lit && fabsf(nrm.y) > 0.7f) for (size_t k = 1; k + 1 < q.size(); k++) { LTri lt; lt.turned = nrm.y < 0; lt.a = q[0]; lt.b = q[k]; lt.c = q[k + 1]; size_t ix[3] = { 0, k, k + 1 };   // (a floor: what lights who stands on it)
            for (int c = 0; c < 3; c++) { lt.u[c] = (ax + st[ix[c] * 2] / 16 - bmin[0] + 0.5f) / LW; lt.v[c] = (ay + st[ix[c] * 2 + 1] / 16 - bmin[1] + 0.5f) / LW; } lfloor.push_back(lt); }
        if (q2tex::hill) { const uint32_t pi = U16(o); if ((size_t)pi * 20 + 12 <= L[1].len) { const size_t po = L[1].off + (size_t)pi * 20; const float sg = U16(o + 2) ? -1.0f : 1.0f; const V3 n(F(po) * sg, F(po + 8) * sg, -F(po + 4) * sg); V3 mid; for (const V3& p : q) mid = mid + p * (1.0f / q.size());
            for (size_t k = 0; k < q.size(); k++) { Vtx& v = dstM.v[i0 + k]; v.nx = n.x; v.ny = n.y; v.nz = n.z; if (&dstM != &wm) { v.u = 3.2f; v.v = moverOf[mi] >= 0 ? 1.5f : 1.0f; } }
            float y0 = 1e9f, y1 = -1e9f, wide = 1e9f; for (const V3& p : q) { y0 = std::min(y0, p.y); y1 = std::max(y1, p.y); } for (size_t k = 0; k < q.size(); k++) { const V3 e = norm(q[(k + 1) % q.size()] - q[k]), s = cross(n, e); float a = 1e9f, b = -1e9f; for (const V3& p : q) { a = std::min(a, dot(p, s)); b = std::max(b, dot(p, s)); } wide = std::min(wide, b - a); }
            if (&dstM == &m && fabsf(n.y) < 0.7f && y1 - y0 < 0.75f) for (size_t k = 0; k < q.size(); k++) { Vtx& v = m.v[i0 + k]; v.u = -(y1 - y0); v.v = v.py - y0; }   // (a step's front, a kerb: not a wall)
            else if (&dstM == &m && n.y > 0.7f && wide < 1.3f) for (size_t k = 0; k < q.size(); k++) m.v[i0 + k].u = -1;   // (a tread, a ledge: too narrow for the floor's drains)
            else if (&dstM == &m && fabsf(n.y) < 0.7f) walls.push_back({ i0, (unsigned)q.size(), mid, n }); if (&dstM == &m && fabsf(n.y) >= 0.7f) for (size_t k = 1; k + 1 < q.size(); k++) flats.push_back({ q[0], q[k], q[k + 1] });
            if (fl & 0x1) { bool had = false; for (const V3& l : lampAt) had = had || len(l - mid) < 1.2f; if (!had) lampAt.push_back(mid + n * 0.25f); } } }
        const bool solidM = mi == 0 || (modelEnt[mi] >= 0 && str(ents[modelEnt[mi]], "classname") == "func_wall");
        bool glass = false; if ((fl & (0x10 | 0x20)) && !(fl & 0x8)) { V3 c; for (const V3& p : q) c = c + p * (1.0f / q.size()); glass = moverOf[mi] < 0 && ((leafAt(c + nrm * 0.02f) | leafAt(c - nrm * 0.02f)) & (1 | 2 | 0x10000)) != 0; }   // 6.4.1 a window is a wall you see through (you had walked through the glass, and out of the map)
        if (!(fl & (0x8 | 0x10 | 0x20)) || glass) {   // (solid: not water, nor any other see-through thing)
            if (moverOf[mi] >= 0) { Mover& mv = movers[moverOf[mi]]; if (mv.dyn < 0) { mv.dyn = (int)W.ctDyn.size(); W.ctDyn.push_back({ {}, V3(), mv.lo - V3(0.1f, 0.1f, 0.1f), mv.hi + V3(0.1f, 0.1f, 0.1f) }); }
                for (size_t k = 1; k + 1 < q.size(); k++) { V3 n = cross(q[k] - q[0], q[k + 1] - q[0]); float l = len(n); if (l > 1e-6f) W.ctDyn[mv.dyn].tris.push_back({ q[0], q[k], q[k + 1], n * (1 / l) }); } }
            else if (solidM && q2tex::hill) hard.push_back(q);   // (the doorways cut first)
            else if (solidM) for (size_t k = 1; k + 1 < q.size(); k++) W.addColTri(q[0], q[k], q[k + 1]); }
        faces++;
    }
    tris = (int)(m.idx.size() + wm.idx.size()) / 3; for (const LiqFace& l : liqFaces) tris += (int)l.p.size() - 2; for (auto& x : mm) tris += (int)x.idx.size() / 3;
    if (!tris) { why = "THE MAP HAS NO FACES"; return false; }
    // its start: the first info_player_start (its origin and angle) in the entities' text
    { std::string ent((const char*)B + L[0].off, L[0].len); size_t p = ent.find("info_player_start"); start = AT; startYaw = 0;
      if (p != std::string::npos) { size_t a = ent.rfind('{', p), z = ent.find('}', p); std::string e = ent.substr(a, z - a); float o[3] = {}; float ang = 0;
          size_t q = e.find("\"origin\""); if (q != std::string::npos) sscanf(e.c_str() + e.find('"', q + 8) + 1, "%f %f %f", &o[0], &o[1], &o[2]);
          q = e.find("\"angle\""); if (q != std::string::npos) sscanf(e.c_str() + e.find('"', q + 7) + 1, "%f", &ang);
          start = toWorld(o) + V3(0, -24 * S, 0); float a2 = ang * 3.14159265f / 180; V3 d(cosf(a2), 0, -sinf(a2)); startYaw = atan2f(d.x, d.z); } }   // (the origin is the player's middle, 24 units over his feet)
    std::vector<float> wallLo; for (const Wall& w : walls) { const V3 p = w.mid + w.n * 0.25f; float lo = p.y - 1.6f, hi = p.y + 1.6f; bool a = false, b = false;
        for (const auto& t : flats) { const float d = (t[1].z - t[2].z) * (t[0].x - t[2].x) + (t[2].x - t[1].x) * (t[0].z - t[2].z); if (fabsf(d) < 1e-6f) continue; const float u = ((t[1].z - t[2].z) * (p.x - t[2].x) + (t[2].x - t[1].x) * (p.z - t[2].z)) / d, v = ((t[2].z - t[0].z) * (p.x - t[2].x) + (t[0].x - t[2].x) * (p.z - t[2].z)) / d; if (u < 0 || v < 0 || u + v > 1) continue;
            const float y = u * t[0].y + v * t[1].y + (1 - u - v) * t[2].y; if (y <= p.y && (!a || y > lo)) { lo = y; a = true; } if (y > p.y && (!b || y < hi)) { hi = y; b = true; } }
        for (unsigned k = 0; k < w.k; k++) { Vtx& v = m.v[w.i0 + k]; v.u = hi - lo; v.v = v.py - lo; } wallLo.push_back(a ? lo : 1e9f); }
    if (q2tex::hill && !g_noGL) {   // 6.4.1 a curve (fcf_texpaint's Round corners, or a map's own of narrow strips): its strips joined end to end, so the panels run round it as one sheet and the light rounds it off. How far round, in the vertex's brightness as -1000 less that (deepart.h)
        struct Strip { V3 a, b, n; int next = -1, prev = -1; float s = 0; bool in = false; }; std::vector<Strip> st; std::vector<int> of(walls.size(), -1); std::map<std::array<int, 4>, int> seen; std::map<std::array<int, 2>, std::vector<int>> from, to;
        auto Q = [](float v) { return (int)floorf(v * 50 + 0.5f); }; for (size_t i = 0; i < walls.size(); i++) { const Wall& w = walls[i]; if (fabsf(w.n.y) > 0.05f) continue; const V3 r = norm(V3(w.n.z, 0, -w.n.x)); V3 a, b; float lo = 1e9f, hi = -1e9f; for (unsigned k = 0; k < w.k; k++) { const Vtx& v = m.v[w.i0 + k]; const V3 p(v.px, 0, v.pz); const float d = dot(p, r); if (d < lo) { lo = d; a = p; } if (d > hi) { hi = d; b = p; } }
            const std::array<int, 4> key = { Q(a.x), Q(a.z), Q(b.x), Q(b.z) }; auto it = seen.find(key); if (it == seen.end()) { it = seen.emplace(key, (int)st.size()).first; Strip s; s.a = a; s.b = b; s.n = norm(V3(w.n.x, 0, w.n.z)); from[{ key[0], key[1] }].push_back((int)st.size()); to[{ key[2], key[3] }].push_back((int)st.size()); st.push_back(s); } of[i] = it->second; }
        auto bends = [&](int x, int y) { const float c = dot(st[x].n, st[y].n); return c > 0.80f && c < 0.9995f; }; auto thin = [&](int x) { return len(st[x].b - st[x].a) < 0.7f; };
        for (int i = 0; i < (int)st.size(); i++) { auto it = from.find({ Q(st[i].b.x), Q(st[i].b.z) }); if (it == from.end()) continue; for (int j : it->second) if (j != i && bends(i, j) && (thin(i) || thin(j))) { st[i].next = j; if (st[j].prev < 0) st[j].prev = i; } }
        curves = 0; for (int i = 0; i < (int)st.size(); i++) { if (!thin(i) || st[i].in || (st[i].prev >= 0 && thin(st[i].prev) && !st[st[i].prev].in && st[st[i].prev].next == i)) continue; int n = 0; for (int j = i; j >= 0 && thin(j) && n < 400; j = st[j].next) n++; if (n < 3) continue; curves++;   // (from its first strip on)
            const int p = st[i].prev; const V3 nn = p >= 0 ? st[p].n : st[i].n; float s = dot(st[i].a, V3(nn.z, 0, -nn.x)); for (int j = i; j >= 0 && thin(j) && !st[j].in; j = st[j].next) { st[j].in = true; st[j].s = s; s += len(st[j].b - st[j].a); } }
        auto edge = [&](int i, int o) { return o < 0 ? st[i].n : st[o].in ? norm(st[i].n + st[o].n) : st[o].n; };   // (the light: half way between two strips, and the flat wall's own where it meets one)
        for (size_t i = 0; i < walls.size(); i++) { if (of[i] < 0 || !st[of[i]].in) continue; const Strip& s = st[of[i]]; const V3 r = norm(V3(s.n.z, 0, -s.n.x)), na = edge(of[i], s.prev), nb = edge(of[i], s.next); const float L0 = std::max(0.001f, len(s.b - s.a)); for (unsigned k = 0; k < walls[i].k; k++) { Vtx& v = m.v[walls[i].i0 + k]; const float t = clampf(dot(V3(v.px, 0, v.pz) - s.a, r) / L0, 0, 1); const V3 n = norm(na * (1 - t) + nb * t); v.nx = n.x; v.ny = 0; v.nz = n.z; v.mat = -1000 - (s.s + t * L0); } } }
    if (q2tex::hill && !g_noGL) {   // 6.4.1 (the user: "as long as other things like vents are accounted for") how far each flat wall runs, from corner to corner, doorway or curve: a vent or a lamp only where all of it fits. Both ends in the vertex's brightness, to a quarter of a metre, as -2000 less the two (deepart.h)
        struct Run { float a, b; }; std::map<std::array<int, 4>, std::vector<Run>> runs; std::vector<std::array<int, 4>> key(walls.size()); std::vector<Run> own(walls.size()); std::vector<char> flat(walls.size(), 0);
        for (size_t i = 0; i < walls.size(); i++) { const Wall& w = walls[i]; if (fabsf(w.n.y) > 0.05f || wallLo[i] > 1e8f || m.v[w.i0].mat != 1.0f) continue; const V3 n = norm(V3(w.n.x, 0, w.n.z)), r(n.z, 0, -n.x); float a = 1e9f, b = -1e9f, y0 = 1e9f, y1 = -1e9f; for (unsigned k = 0; k < w.k; k++) { const Vtx& v = m.v[w.i0 + k]; const float d = v.px * r.x + v.pz * r.z; a = std::min(a, d); b = std::max(b, d); y0 = std::min(y0, v.py); y1 = std::max(y1, v.py); }
            flat[i] = 1; own[i] = { a, b }; key[i] = { (int)floorf(n.x * 50 + 0.5f), (int)floorf(n.z * 50 + 0.5f), (int)floorf(dot(w.mid, n) * 20 + 0.5f), (int)floorf(wallLo[i] * 4 + 0.5f) }; if (y0 < wallLo[i] + 1.9f && y1 > wallLo[i] + 1.9f) runs[key[i]].push_back(own[i]); }   // (what stands at a vent's height)
        for (auto& it : runs) { auto& v = it.second; std::sort(v.begin(), v.end(), [](const Run& x, const Run& y) { return x.a < y.a; }); std::vector<Run> o; for (const Run& x : v) { if (!o.empty() && x.a < o.back().b + 0.03f) o.back().b = std::max(o.back().b, x.b); else o.push_back(x); } v = o; }
        for (size_t i = 0; i < walls.size(); i++) { if (!flat[i]) continue; Run R = own[i]; auto it = runs.find(key[i]); if (it != runs.end()) for (const Run& x : it->second) if (x.a < own[i].b - 0.02f && x.b > own[i].a + 0.02f) { R = x; break; }
            const int q0 = std::clamp((int)ceilf((R.a + 128) * 4 - 0.1f), 0, 1023), q1 = std::clamp((int)floorf((R.b + 128) * 4 + 0.1f), 0, 1023); for (unsigned k = 0; k < walls[i].k; k++) m.v[walls[i].i0 + k].mat = -2000.0f - (float)(q0 + q1 * 1024); } }
    if (q2tex::hill) {   // the doorways: a flat stretch of wall with floor and room before it and nothing at all behind it, that a passage can come through
        auto full = [&](V3 w) { return (leafAt(w) & 1) != 0; };
        std::vector<V3> had; doorSpots = 0;
        for (HillDoor& h : hillDoors) { h.ok = false; float bs = -1; for (int way = 0; way < 4; way++) { const float yw = way * 1.5707963f; const V3 f((float)((way == 1) - (way == 3)), 0, (float)((way == 0) - (way == 2))), u(f.z, 0, -f.x); for (size_t i = 0; i < walls.size(); i++) { const Wall& w = walls[i]; if (dot(w.n, f) > -0.99f || wallLo[i] > 1e8f) continue;
                for (float s = -4.8f; s < 4.81f; s += 0.4f) { V3 p = w.mid + u * s; p.y = wallLo[i]; bool ok = true, kerb = false;   // (kerb: a low ledge along the foot of the wall, stepped over: only if there is nowhere without)
                    for (float d : { 0.1f, 0.8f, 1.6f, 2.4f }) for (float x : { -1.5f, -0.75f, 0.0f, 0.75f, 1.5f }) for (float y : { 0.12f, 0.45f, 1.2f, 2.45f }) if (ok && full(p - f * d + u * x + V3(0, y, 0))) { if (y < 0.2f && d < 0.2f) kerb = true; else ok = false; }
                    for (float d = 0.3f; ok && d < 7; d += 1.1f) if (contentsAt(p - f * d + V3(0, 0.3f, 0))) ok = false;   // (not into a pool)
                    for (float d : { 0.3f, 1.5f }) for (float x : { -1.1f, 1.1f }) if (ok && !full(p - f * d + u * x - V3(0, 0.12f, 0))) ok = false;
                    for (float z = 0.12f; ok && z < 7.0f; z += 0.62f) for (float x = -1.9f; ok && x < 1.95f; x += 0.63f) for (float y : { -0.25f, 0.9f, 2.0f, 3.0f }) if (!full(p + f * z + u * x + V3(0, y, 0))) { ok = false; break; }
                    { const V3 c = p - f * 2.5f; for (const Mover& m : movers) if (m.kind != 3 && c.x > m.lo.x - 3.6f && c.x < m.hi.x + 3.6f && c.z > m.lo.z - 3.6f && c.z < m.hi.z + 3.6f && p.y > m.lo.y - 6 && p.y < m.hi.y + 6) ok = false; }   // (nor in front of a lift or a door of its own)
                    if (!ok) continue; doorSpots++; float view = 0; while (view < 24 && !full(p - f * (view + 0.5f) + V3(0, 1.5f, 0))) view += 0.5f; float sc = view; if (!had.empty()) { float nr = 1e9f; for (const V3& q : had) nr = std::min(nr, len(q - p)); if (nr < 6) continue; sc = nr + 0.5f * view; } for (float d : { 3.2f, 4.2f, 5.2f }) for (float x : { -0.7f, 0.0f, 0.7f }) if (full(p - f * d + u * x + V3(0, 1.2f, 0))) sc *= 0.7f;   // (a pillar in the way)
                    if (kerb) sc *= 0.3f; if (sc > bs) { bs = sc; h.at = p; h.yaw = yw; h.ok = true; h.sill = 0; if (kerb) while (h.sill < 0.44f && full(p - f * 0.05f + V3(0, h.sill + 0.02f, 0))) h.sill += 0.02f; } } } }
            if (h.ok) had.push_back(h.at); }
        for (const std::vector<V3>& whole : hard) { std::vector<std::vector<V3>> bits = { whole }; for (const HillDoor& h : hillDoors) { std::vector<std::vector<V3>> left; for (std::vector<V3> q : bits) {   // (6.6 a wall with two doorways in it: each cut out of what the last one left. The second had stayed whole)
             const auto keep = [&](const std::vector<V3>& a) { if (a.size() > 2) left.push_back(a); }; if (!h.ok || q.size() < 3) { keep(q); continue; } const V3 f(sinf(h.yaw), 0, cosf(h.yaw)), u(f.z, 0, -f.x); bool on = true; for (const V3& p : q) on = on && fabsf(dot(p - h.at, f)) < 0.03f; if (!on) { keep(q); continue; }
                auto cut = [&](const std::vector<V3>& a, V3 n, float k) { std::vector<V3> o; for (size_t i = 0; i < a.size(); i++) { const V3 p = a[i], r = a[(i + 1) % a.size()]; const float d0 = dot(p - h.at, n) - k, d1 = dot(r - h.at, n) - k; if (d0 >= 0) o.push_back(p); if ((d0 > 0 && d1 < 0) || (d0 < 0 && d1 > 0)) o.push_back(p + (r - p) * (d0 / (d0 - d1))); } return o; };
                keep(cut(q, u, HD_X)); keep(cut(q, u * -1.0f, HD_X)); q = cut(cut(q, u, -HD_X), u * -1.0f, -HD_X); if (q.size() > 2) keep(cut(q, V3(0, 1, 0), HD_Y)); } bits = left; }   // (left of it, right of it, over it)
            for (const auto& q : bits) for (size_t k = 1; k + 1 < q.size(); k++) W.addColTri(q[0], q[k], q[k + 1]); }
    }
    if (!g_noGL) {
        rtUp(mesh, m, "quake 2 level"); if (!wm.idx.empty()) glassMesh.upload(wm, "quake 2 water");
        for (int k = 1; k < (int)models.size(); k++) if (moverOf[k] >= 0 && !mm[k].idx.empty()) { rtUp(movers[moverOf[k]].mesh, mm[k], "quake 2 mover"); movers[moverOf[k]].drawn = true; }
        gfx::Sampler sa; sa.linear = true; sa.mips = true; sa.repeat = true; gfx::tex2DArray(texArr, TW, TW, std::max(1, (int)tx.size()), rgba.data(), sa);
        gfx::Sampler sl; sl.linear = true; gfx::tex2D(lmTex, gfx::RGBA8, LW, LW, lm.data(), sl);
    }
    if (getenv("FCF_BSPAUDIT")) {   // 6.4.1 tests (the user: "You can jump to the window and then out of the map ... Some of it isn't drawn properly and you can clip through it"): rays from every room, down the map's own tree, against our walls and against our faces
        std::vector<std::array<V3, 3>> dr; for (const MB* x : { &m, &wm }) for (size_t k = 0; k + 2 < x->idx.size(); k += 3) { std::array<V3, 3> t; for (int c = 0; c < 3; c++) { const Vtx& v = x->v[x->idx[k + c]]; t[c] = V3(v.px, v.py, v.pz); } dr.push_back(t); }
        unsigned sd = 12345; auto rnd = [&]() { sd = sd * 1664525u + 1013904223u; return (sd >> 8) * (1.0f / 16777216.0f); }; int rays = 0, noWall = 0, noFace = 0; const uint32_t HARD = 1 | 2 | 0x10000;
        for (size_t lf = 0; lf < L[8].len / 28; lf++) { const size_t lo = L[8].off + lf * 28; if (le32(B + lo) & HARD) continue; float a[3], c[3]; for (int k = 0; k < 3; k++) { a[k] = (float)(int16_t)U16(lo + 8 + k * 2); c[k] = (float)(int16_t)U16(lo + 14 + k * 2); } if (c[0] <= a[0]) continue;
            for (int k = 0; k < 12; k++) { float q[3]; for (int e = 0; e < 3; e++) q[e] = a[e] + (c[e] - a[e]) * (0.02f + 0.96f * rnd()); const V3 o = toWorld(q); if (leafAt(o) & HARD) continue; bool door = false; for (const HillDoor& h : hillDoors) door = door || (h.ok && len(h.at - o) < 3); if (door) continue; const float z = rnd() * 2 - 1, an = rnd() * 6.2832f, h = sqrtf(std::max(0.0f, 1 - z * z)); const V3 d(cosf(an) * h, z, sinf(an) * h);
                float t = 0; while (t < 60 && !(leafAt(o + d * t) & HARD)) t += 0.03f; if (t >= 60) continue; rays++; const float w = W.ctRay(o, d, 64); float f = 64; for (const auto& r : dr) { const V3 e1 = r[1] - r[0], e2 = r[2] - r[0], p = cross(d, e2); const float det = dot(e1, p); if (fabsf(det) < 1e-9f) continue; const V3 s = o - r[0]; const float u = dot(s, p) / det; if (u < -1e-4f || u > 1.0001f) continue; const V3 qv = cross(s, e1); const float v = dot(d, qv) / det; if (v < -1e-4f || u + v > 1.0001f) continue; const float tt = dot(e2, qv) / det; if (tt > 1e-3f && tt < f) f = tt; }
                const bool bw = w > t + 0.12f, bf = f > t + 0.12f; noWall += bw; noFace += bf; if ((bw || bf) && noWall + noFace < 400) { const V3 e = o + d * t; const V3 r = (e - AT) * (1 / S); fprintf(stderr, "HOLE %s%s at %.1f %.1f %.1f (map %.0f %.0f %.0f) leaf %x: map %.2f wall %.2f face %.2f from %.1f %.1f %.1f\n", bw ? "wall " : "", bf ? "face" : "", e.x, e.y, e.z, r.x, -r.z, r.y, leafAt(o + d * (t + 0.02f)), t, w, f, o.x, o.y, o.z); } } }
        fprintf(stderr, "BSPAUDIT %s rays %d no wall %d no face %d\n", mapName.c_str(), rays, noWall, noFace); }
    lmCPU = lm; loaded = true; q2Have = true; q2WaterFn = waterAt; q2SolidFn = solidMap; why = "LOADED " + mapName; return true;
}

// ---- drawn: its texture, times its light (Quake 2 lights at twice: its 128 is full)
static const char* VS = R"(#version 330 core
layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec3 aC; layout(location=3) in vec2 aUV; layout(location=4) in float aM;
uniform mat4 uVP; uniform vec3 uOff; out vec2 vUV, vLM; out float vL, vB; out vec3 vP;
void main(){ vUV = aUV; vLM = aC.xy; vL = aC.z; vB = aM; vP = aP + uOff; gl_Position = uVP*vec4(aP + uOff, 1.0); }
)";
static const char* FS = R"(#version 330 core
precision highp float; precision highp sampler2DArray;
uniform sampler2DArray uTex; uniform sampler2D uLm; uniform vec3 uCam, uMood; in vec2 vUV, vLM; in float vL, vB; in vec3 vP; out vec4 o;
void main(){ vec3 t = texture(uTex, vec3(vUV, vL)).rgb, l = texture(uLm, vLM).rgb*2.0; if(vB > 1.05) l = vec3(vB*0.6); if(vB > 0.0 && vB < 0.99) l = vec3(vB); if(vB < 0.0) l = vec3(1.0);
  float d = length(vP - uCam); vec3 c = t*l*uMood; c = mix(c, vec3(0.02), clamp((d - 60.0)/140.0, 0.0, 1.0)); o = vec4(c, vB < 0.0 ? -vB : 1.0); }
)";
static void draw(const M4& VP, V3 cam) {
    if (!loaded || g_noGL || cam.y > AT.y + 500) return;
    if (!progMade) { prog = makeProg("q2", VS, "", FS); progMade = true; }
    if (q2tex::hill && hillDraw) { hillDraw(VP, cam); return; }   // (6.4)
    prog.use(); prog.m4("uVP", VP); prog.v3("uCam", cam); prog.v3("uMood", q2tex::hill ? V3(1.02f, 0.70f, 0.50f) : V3(1, 1, 1)); gfx::bind(10, texArr); prog.i1("uTex", 10); gfx::bind(14, lmTex); prog.i1("uLm", 14);
    prog.v3("uOff", V3()); mesh.draw();
    for (auto& mv : movers) if (mv.drawn) { prog.v3("uOff", mv.move * mv.pos); mv.mesh.draw(); }
}
// 6.7 its walls and what moves in it, for the ray tracer: what rays can hit, and what the camera sees (a program with VS_MESH's uModel)
static void rtCast(Prog& p) { if (!loaded || g_noGL) return; p.m4("uModel", ident()); mesh.draw(); for (auto& mv : movers) if (mv.drawn) { p.m4("uModel", translate(mv.move * mv.pos)); mv.mesh.draw(); } p.m4("uModel", ident()); }
// 3.9.10 what is see-through, over the rest. 6.2 after the people and what lies about (q2water.h draws it, from scene.h): drawn before them, whoever stood behind a window was painted over it
static void drawGlass(const M4& VP, V3 cam) {
    if (!loaded || g_noGL || cam.y > AT.y + 500 || !progMade || !glassMesh.n) return;
    prog.use(); prog.m4("uVP", VP); prog.v3("uCam", cam); prog.v3("uMood", q2tex::hill ? V3(1.02f, 0.70f, 0.50f) : V3(1, 1, 1)); gfx::bind(10, texArr); prog.i1("uTex", 10); gfx::bind(14, lmTex); prog.i1("uLm", 14);
    prog.v3("uOff", V3()); gfx::blend(gfx::B_ALPHA); gfx::depthWrite(false); glassMesh.draw(); gfx::depthWrite(true); gfx::blend(gfx::B_OFF);
}
static uint32_t contentsAt(V3 w) {   // 6.2 which liquid is at a point (C_LAVA, C_SLIME, C_WATER), 0 none
    V3 r = (w - AT) * (1 / S); float q[3] = { r.x, -r.z, r.y };
    for (const Brush& br : waters) { bool in = true; for (size_t k = 0; k + 3 < br.pl.size() && in; k += 4) if (br.pl[k] * q[0] + br.pl[k + 1] * q[1] + br.pl[k + 2] * q[2] > br.pl[k + 3]) in = false; if (in) return br.ct; }
    return 0;
}
static bool waterAt(V3 w) { return loaded && contentsAt(w) != 0; }   // (3.9.10 inside one of its water volumes)
// 5.0.5 (the user: "can we fix lifts and ladders in the q2 gauntlet") a ladder within reach of someone standing at p (their
// body, 0.5 m round it): its index, else -1; top: how high it goes
// 6.9.2 a lift's own outline, not the square round it (spirit2dm1's is a triangle: bots had aimed for the middle of its square, right on its edge, and stood there half inside it)
static bool liftOver(const Mover& m, float x, float z, float r = 0) {
    if (m.dyn < 0 || m.dyn >= (int)W.ctDyn.size() || W.ctDyn[m.dyn].tris.empty()) return x > m.lo.x - r && x < m.hi.x + r && z > m.lo.z - r && z < m.hi.z + r;
    if (x < m.lo.x - r || x > m.hi.x + r || z < m.lo.z - r || z > m.hi.z + r) return false;
    for (int k = 0; k < (r > 0 ? 9 : 1); k++) { const float px = x + (k ? r * cosf(k * 0.7854f) : 0), pz = z + (k ? r * sinf(k * 0.7854f) : 0);
        for (const auto& q : W.ctDyn[m.dyn].tris) { if (fabsf(q.n.y) < 0.7f) continue; const float d = (q.b.x - q.a.x) * (q.c.z - q.a.z) - (q.c.x - q.a.x) * (q.b.z - q.a.z); if (fabsf(d) < 1e-9f) continue;
            const float u = ((px - q.a.x) * (q.c.z - q.a.z) - (q.c.x - q.a.x) * (pz - q.a.z)) / d, v = ((q.b.x - q.a.x) * (pz - q.a.z) - (px - q.a.x) * (q.b.z - q.a.z)) / d; if (u >= 0 && v >= 0 && u + v <= 1) return true; } }
    return false; }
static V3 liftMid(int i) { int n = 0; for (const Mover& m : movers) if (m.kind == 2 && n++ == i) { V3 c; float a = 0; if (m.dyn >= 0 && m.dyn < (int)W.ctDyn.size()) for (const auto& q : W.ctDyn[m.dyn].tris) if (fabsf(q.n.y) > 0.7f) { const float w = len(cross(q.b - q.a, q.c - q.a)); c = c + (q.a + q.b + q.c) * (w / 3); a += w; } return a > 1e-4f ? c * (1 / a) : (m.lo + m.hi) * 0.5f; } return V3(); }
static float liftPos(int i) { int n = 0; for (const Mover& m : movers) if (m.kind == 2 && n++ == i) return m.pos; return 0; }   // (5.0.5 0 at the top, 1 at the bottom)
static bool liftBox(int i, V3* lo, V3* hi, V3* move) { if (!loaded) return false; int n = 0; for (const Mover& m : movers) if (m.kind == 2 && n++ == i) { *lo = m.lo; *hi = m.hi; *move = m.move; return true; } return false; }   // (5.0.5 the i-th lift, up as it stands at the top; move: to the bottom)
static bool ladderBox(int i, V3* lo, V3* hi) { if (!loaded || i < 0 || i >= (int)ladBox.size()) return false; *lo = ladBox[i].first; *hi = ladBox[i].second; return true; }   // (5.0.5 nav.h's links)
static int ladderAt(V3 p, float* top, V3* mid) {
    if (!loaded) return -1;
    for (int i = 0; i < (int)ladBox.size(); i++) { const V3& lo = ladBox[i].first, & hi = ladBox[i].second;
        if (p.x > lo.x - 0.55f && p.x < hi.x + 0.55f && p.z > lo.z - 0.55f && p.z < hi.z + 0.55f && p.y + 1.6f > lo.y && p.y < hi.y + 0.3f) { if (top) *top = hi.y; if (mid) *mid = (lo + hi) * 0.5f; return i; } }
    return -1;
}
}   // namespace q2   (you in it, its doors, lifts and portals: game/q2walk.h)
#endif
