// fcf_texturize: give a built Quake 2 map's surfaces Fog City Fury's own textures, offline.
// 5.8.5 (the user: "Can i have an offline builder so that i can texturize built bsps").
// A .bsp keeps only each texture's name; the game draws a name it knows with its own material (src/engine/q2tex.h). This
// lists a map's names and what each will look like, renames them to the materials you choose, writes the new map,
// and draws a preview sheet, or the textures as .tga files for your editor (TrenchBroom and others read them).
//
//   fcf_texturize map.bsp                    ask, texture by texture, then write map_tex.bsp and map_tex_sheet.bmp
//   fcf_texturize map.bsp --list             what's in it, and what the game will draw for each
//   fcf_texturize map.bsp --set e1u1/floor3_2=wood05 --set "mine*=mine08" -o out.bsp
//   fcf_texturize map.bsp --plan plan.txt -o out.bsp   (plan.txt: one OLD=NEW a line; # for comments)
//   fcf_texturize map.bsp --sheet sheet.bmp  every texture of the map (after any --set), in the order --list gives
//   fcf_texturize map.bsp --export folder    each texture as folder/textures/<name>.tga
//   fcf_texturize --materials [--sheet all.bmp]   the materials there are
// NEW is a material (wood05, or fcf/wood05) or any name. OLD may end in * for every name starting so.
// Build: g++ -O2 -std=c++17 -Isrc -o fcf_texturize tools/texturize/fcf_texturize.cpp (make fcf_texturize)
#include "engine/q2tex.h"
#include <cstdio>
#include <cstring>
#include <vector>
#include <string>
#include <map>
#include <filesystem>
#include <iostream>
#ifdef _WIN32
#include <io.h>
#define ISATTY _isatty(_fileno(stdin))
#else
#include <unistd.h>
#define ISATTY isatty(0)
#endif

static const int TW = 128;
static bool readAll(const std::string& p, std::vector<uint8_t>& b) { FILE* f = fopen(p.c_str(), "rb"); if (!f) return false; fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); b.resize(n > 0 ? n : 0); bool ok = n > 0 && fread(b.data(), 1, n, f) == (size_t)n; fclose(f); return ok; }
static bool writeAll(const std::string& p, const std::vector<uint8_t>& b) { FILE* f = fopen(p.c_str(), "wb"); if (!f) return false; bool ok = fwrite(b.data(), 1, b.size(), f) == b.size(); fclose(f); return ok; }
static uint32_t le32(const uint8_t* p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static std::string lower(std::string s) { for (auto& c : s) c = (char)tolower((unsigned char)c); return s; }

struct Bsp { std::vector<uint8_t> b; uint32_t tiOff = 0, tiN = 0; };
static bool openBsp(const std::string& path, Bsp& m) {
    if (!readAll(path, m.b)) { fprintf(stderr, "can't read %s\n", path.c_str()); return false; }
    if (m.b.size() < 160 || memcmp(m.b.data(), "IBSP", 4) != 0 || le32(m.b.data() + 4) != 38) { fprintf(stderr, "%s is not a Quake 2 map (IBSP version 38)\n", path.c_str()); return false; }
    m.tiOff = le32(m.b.data() + 8 + 5 * 8); uint32_t len = le32(m.b.data() + 12 + 5 * 8); m.tiN = len / 76;
    if ((size_t)m.tiOff + len > m.b.size()) { fprintf(stderr, "%s: a broken map\n", path.c_str()); return false; }
    return true;
}
static std::string tiName(const Bsp& m, uint32_t i) { char nm[33]; memcpy(nm, m.b.data() + m.tiOff + i * 76 + 40, 32); nm[32] = 0; return nm; }
static void setTiName(Bsp& m, uint32_t i, const std::string& n) { uint8_t* p = m.b.data() + m.tiOff + i * 76 + 40; memset(p, 0, 32); memcpy(p, n.data(), std::min<size_t>(31, n.size())); }
// the names in the order they first appear, with how many surfaces use each
static std::vector<std::pair<std::string, int>> names(const Bsp& m) {
    std::vector<std::pair<std::string, int>> v; std::map<std::string, int> at;
    for (uint32_t i = 0; i < m.tiN; i++) { std::string n = tiName(m, i); auto it = at.find(n); if (it == at.end()) { at[n] = (int)v.size(); v.push_back({ n, 1 }); } else v[it->second].second++; }
    return v;
}
static bool hidden(const std::string& n) { std::string l = lower(n); for (const char* w : { "clip", "origin", "trigger", "hint", "skip" }) if (l.find(w) != std::string::npos) return true; return false; }
// what the game draws for a name
static std::string drawnAs(const std::string& n) {
    if (hidden(n)) return "(not drawn)";
    std::string l = lower(n); for (int i = 0; i < q2tex::NCATALOGUE; i++) if (l == q2tex::CATALOGUE[i].name) return q2tex::CATALOGUE[i].what;
    std::vector<uint8_t> t((size_t)TW * TW * 4); int ww; if (q2tex::make(n, t.data(), TW, ww)) return "ours, from its name";
    return "a plain stand-in (pick a material)";
}
static std::string material(std::string m) {   // "wood05" -> "fcf/wood05" when that's one of ours
    if (m.find('/') == std::string::npos) for (int i = 0; i < q2tex::NCATALOGUE; i++) if (lower("fcf/" + m) == q2tex::CATALOGUE[i].name) return q2tex::CATALOGUE[i].name;
    return m;
}
static bool matches(const std::string& pat, const std::string& n) { std::string p = lower(pat), l = lower(n); if (!p.empty() && p.back() == '*') return l.compare(0, p.size() - 1, p, 0, p.size() - 1) == 0; return p == l; }

// a picture: textures in a grid, each twice over (to show it tiles), as a .bmp
static bool sheet(const std::string& path, const std::vector<std::string>& ns) {
    const int T = 2, cols = 6, n = (int)ns.size(); if (!n) return false; const int rows = (n + cols - 1) / cols, cell = TW * T, gap = 8;
    const int W = cols * cell + (cols + 1) * gap, H = rows * (cell + gap) + gap, stride = (W * 3 + 3) & ~3;
    std::vector<uint8_t> img((size_t)stride * H, 28), t((size_t)TW * TW * 4);
    for (int i = 0; i < n; i++) { int ww; bool ok = q2tex::make(ns[i], t.data(), TW, ww); int ox = gap + (i % cols) * (cell + gap), oy = gap + (i / cols) * (cell + gap);
        for (int y = 0; y < cell; y++) for (int x = 0; x < cell; x++) { const uint8_t* p = &t[((size_t)(y % TW) * TW + (x % TW)) * 4]; uint8_t* d = &img[(size_t)(H - 1 - (oy + y)) * stride + (ox + x) * 3];
            if (ok) { d[0] = p[2]; d[1] = p[1]; d[2] = p[0]; } else d[0] = d[1] = d[2] = ((x / 16 + y / 16) & 1) ? 96 : 72; } }
    std::vector<uint8_t> f(54, 0); auto put = [&](int at, uint32_t v) { f[at] = v & 255; f[at + 1] = (v >> 8) & 255; f[at + 2] = (v >> 16) & 255; f[at + 3] = v >> 24; };
    f[0] = 'B'; f[1] = 'M'; put(2, 54 + (uint32_t)img.size()); put(10, 54); put(14, 40); put(18, W); put(22, H); f[26] = 1; f[28] = 24; put(34, (uint32_t)img.size());
    f.insert(f.end(), img.begin(), img.end()); return writeAll(path, f);
}
static int exportTga(const std::string& dir, const std::vector<std::string>& ns) {
    int n = 0; std::vector<uint8_t> t((size_t)TW * TW * 4);
    for (const auto& nm : ns) { int ww; if (!q2tex::make(nm, t.data(), TW, ww)) continue;
        std::filesystem::path p = std::filesystem::path(dir) / "textures" / (lower(nm) + ".tga"); std::error_code ec; std::filesystem::create_directories(p.parent_path(), ec);
        std::vector<uint8_t> f(18, 0); f[2] = 2; f[12] = TW & 255; f[13] = TW >> 8; f[14] = TW & 255; f[15] = TW >> 8; f[16] = 32; f[17] = 0x28;   // (uncompressed, 32-bit, top-left first)
        for (int i = 0; i < TW * TW; i++) { f.push_back(t[i * 4 + 2]); f.push_back(t[i * 4 + 1]); f.push_back(t[i * 4]); f.push_back(255); }
        if (writeAll(p.string(), f)) n++; else fprintf(stderr, "can't write %s\n", p.string().c_str()); }
    return n;
}
static void listMaterials() { printf("materials (give a texture one of these names, with or without fcf/):\n"); for (int i = 0; i < q2tex::NCATALOGUE; i++) printf("  %-16s %s\n", q2tex::CATALOGUE[i].name + 4, q2tex::CATALOGUE[i].what); }
static void listMap(const std::vector<std::pair<std::string, int>>& v) { printf("%-4s %-32s %-6s %s\n", "#", "texture", "uses", "the game draws"); for (size_t i = 0; i < v.size(); i++) printf("%-4zu %-32s %-6d %s\n", i + 1, v[i].first.c_str(), v[i].second, drawnAs(v[i].first).c_str()); }
static void usage() { printf("fcf_texturize: give a built Quake 2 map (.bsp) Fog City Fury's textures\n\n"
    "  fcf_texturize map.bsp                    ask texture by texture, then write map_tex.bsp and a preview\n"
    "  fcf_texturize map.bsp --list             the map's textures and what the game draws for each\n"
    "  fcf_texturize map.bsp --set OLD=NEW ... -o out.bsp     (OLD may end in *; NEW a material or any name)\n"
    "  fcf_texturize map.bsp --plan plan.txt -o out.bsp        (one OLD=NEW a line, # comments)\n"
    "  fcf_texturize map.bsp --sheet preview.bmp   a picture of every texture, in --list order\n"
    "  fcf_texturize map.bsp --export folder       the textures as folder/textures/<name>.tga for your editor\n"
    "  fcf_texturize --materials [--sheet all.bmp]\n\n"); listMaterials(); }

int main(int argc, char** argv) {
    std::string in, out, sheetPath, exportDir, plan; bool list = false, mats = false; std::vector<std::pair<std::string, std::string>> sets;
    for (int i = 1; i < argc; i++) { std::string a = argv[i];
        if (a == "-h" || a == "--help") { usage(); return 0; }
        else if (a == "--list") list = true; else if (a == "--materials") mats = true;
        else if ((a == "-o" || a == "--out") && i + 1 < argc) out = argv[++i]; else if (a == "--sheet" && i + 1 < argc) sheetPath = argv[++i];
        else if (a == "--export" && i + 1 < argc) exportDir = argv[++i]; else if (a == "--plan" && i + 1 < argc) plan = argv[++i];
        else if (a == "--set" && i + 1 < argc) { std::string s = argv[++i]; size_t e = s.find('='); if (e == std::string::npos) { fprintf(stderr, "--set wants OLD=NEW, not %s\n", s.c_str()); return 2; } sets.push_back({ s.substr(0, e), s.substr(e + 1) }); }
        else if (!a.empty() && a[0] == '-') { fprintf(stderr, "unknown option %s (--help)\n", a.c_str()); return 2; }
        else in = a; }
    if (mats || in.empty()) { if (in.empty() && !mats) { usage(); return 0; } listMaterials(); if (!sheetPath.empty()) { std::vector<std::string> ns; for (int i = 0; i < q2tex::NCATALOGUE; i++) ns.push_back(q2tex::CATALOGUE[i].name); if (sheet(sheetPath, ns)) printf("wrote %s\n", sheetPath.c_str()); } return 0; }
    if (!plan.empty()) { std::vector<uint8_t> b; if (!readAll(plan, b)) { fprintf(stderr, "can't read %s\n", plan.c_str()); return 2; }
        std::string t(b.begin(), b.end()), line; size_t at = 0; while (at <= t.size()) { size_t e = t.find('\n', at); line = t.substr(at, e == std::string::npos ? std::string::npos : e - at); at = e == std::string::npos ? t.size() + 1 : e + 1;
            size_t h = line.find('#'); if (h != std::string::npos) line = line.substr(0, h); auto trim = [](std::string s) { size_t a = s.find_first_not_of(" \t\r"), z = s.find_last_not_of(" \t\r"); return a == std::string::npos ? std::string() : s.substr(a, z - a + 1); };
            size_t q = line.find('='); if (q == std::string::npos) continue; sets.push_back({ trim(line.substr(0, q)), trim(line.substr(q + 1)) }); } }
    Bsp m; if (!openBsp(in, m)) return 1;
    bool ask = !list && sets.empty() && out.empty() && sheetPath.empty() && exportDir.empty();
    auto v = names(m);
    if (ask) {   // the builder: each texture in turn
        printf("%s: %zu textures on %u surfaces\n\n", in.c_str(), v.size(), m.tiN); listMap(v); printf("\n"); listMaterials();
        printf("\nFor each texture type a material (or any name), Enter to keep it, q to stop asking.\n");
        for (auto& [n, c] : v) { if (hidden(n)) continue; printf("%-32s (%s) > ", n.c_str(), drawnAs(n).c_str()); fflush(stdout);
            std::string a; if (!std::getline(std::cin, a)) break; while (!a.empty() && (a.back() == '\r' || a.back() == ' ')) a.pop_back(); if (a == "q") break; if (!a.empty()) sets.push_back({ n, a }); }
        std::filesystem::path p(in); out = (p.parent_path() / (p.stem().string() + "_tex.bsp")).string(); sheetPath = (p.parent_path() / (p.stem().string() + "_tex_sheet.bmp")).string(); }
    int changed = 0;
    for (const auto& [from, to] : sets) { std::string nn = material(to); if (nn.size() > 31) { fprintf(stderr, "%s is too long for a map (31 at most)\n", nn.c_str()); return 2; } int hit = 0;
        for (uint32_t i = 0; i < m.tiN; i++) if (matches(from, tiName(m, i))) { setTiName(m, i, nn); hit++; }
        if (!hit) fprintf(stderr, "no texture called %s in this map\n", from.c_str()); else { printf("%-32s -> %s (%d surfaces)\n", from.c_str(), nn.c_str(), hit); changed += hit; } }
    v = names(m);
    if (list) listMap(v);
    if (!out.empty()) { if (writeAll(out, m.b)) printf("wrote %s (%d surfaces given new textures)\n", out.c_str(), changed); else { fprintf(stderr, "can't write %s\n", out.c_str()); return 1; } }
    std::vector<std::string> shown; for (auto& [n, c] : v) if (!hidden(n)) shown.push_back(n);
    if (!sheetPath.empty()) { if (sheet(sheetPath, shown)) { printf("wrote %s: ", sheetPath.c_str()); for (size_t i = 0; i < shown.size(); i++) printf("%s%s", i ? ", " : "", shown[i].c_str()); printf("\n"); } }
    if (!exportDir.empty()) printf("wrote %d textures to %s/textures\n", exportTga(exportDir, shown), exportDir.c_str());
    if (ask && ISATTY) { printf("\nPut %s in the game's gauntlet folder to play it. Enter to close.\n", out.c_str()); std::string a; std::getline(std::cin, a); }
    return 0;
}
