// mapcfg.h - 6.6 config/maps.cfg: which map is under which island, and which are in the gauntlet (the user: "Maybe a config file for the
// maps"). A map is a name: one built in (grind, amap3, spirit2dm1), or NAME.bsp in a folder called maps, base or gauntlet beside the
// game. No file: the game's own choice, as ever.
//     bunkers hilltop amap3        gauntlet grind spirit2dm1 mymap
#pragma once
namespace mapcfg {
static const char* ISLES[7] = { "hilltop", "bayside", "summit", "midnight", "harbour", "lagoon", "twin" };
static std::string under[7]; static int how[7] = {};   // (how: 0 the game's choice, 1 a lift down to it, 2 straight in through the door)
static std::vector<std::string> duels; static std::string from; static long long stampWas = -2; static std::vector<std::string> bad;
static std::string low(std::string s) { for (char& c : s) c = (char)tolower((unsigned char)c); if (s.size() > 4 && s.substr(s.size() - 4) == ".bsp") s = s.substr(0, s.size() - 4); return s; }
static std::string file() { for (const auto& d : cv::dirs) if (cv::stamp(d + "/maps.cfg") >= 0) return d + "/maps.cfg"; return ""; }
static void read() {   // (again when it has changed: asked for as an island or a match is set up)
    const std::string p = file(); const long long s = p.empty() ? -1 : cv::stamp(p); if (p == from && s == stampWas) return; from = p; stampWas = s; for (auto& u : under) u.clear(); for (int& h : how) h = 0; duels.clear(); bad.clear(); if (p.empty()) return;
    FILE* fp = fopen(p.c_str(), "r"); if (!fp) return; char b[512]; std::vector<std::string> w; int n = 0; while (fgets(b, sizeof b, fp)) { n++; if (!cv::words(b, w)) continue; const std::string k = low(w[0]); bool ok = false;
        if (k == "bunkers" && (w.size() == 3 || (w.size() == 4 && (low(w[3]) == "lift" || low(w[3]) == "door")))) for (int i = 0; i < 7; i++) if (low(w[1]) == ISLES[i] || low(w[1]) == "all") { under[i] = low(w[2]); how[i] = w.size() < 4 ? 0 : low(w[3]) == "lift" ? 1 : 2; ok = true; }
        if (k == "gauntlet" && w.size() > 1) { for (size_t q = 1; q < w.size(); q++) duels.push_back(low(w[q])); ok = true; }
        if (!ok) { char m[300]; snprintf(m, sizeof m, "%s line %d: not understood: %.120s", p.c_str(), n, w[0].c_str()); bad.push_back(m); cv::say(m); fprintf(stderr, "config: %s\n", m); } } fclose(fp); }
static void make() {   // a first one, all remarks, beside tuning.cfg
    if (cv::home.empty() || !file().empty()) return; FILE* fp = fopen((cv::home + "/maps.cfg").c_str(), "w"); if (!fp) return;
    fprintf(fp, "// Which map is under each island, and which are in the gauntlet. Take the // off a line to use it.\n// A map is one built in (grind, amap3, spirit2dm1), or one of yours: NAME.bsp in a folder called maps beside the game.\n// Read when an island or a match starts.\n\n// bunkers ISLAND MAP         (add lift for a lift down to it, or door to walk straight in. Neither: a lift, but for amap3)\n"); for (int i = 0; i < 7; i++) fprintf(fp, "//bunkers %s %s\n", ISLES[i], i == 2 || i == 3 || i == 5 ? "spirit2dm1" : "amap3"); fprintf(fp, "\n// gauntlet MAP MAP ...   (offline: only these, one at random a match)\n//gauntlet grind amap3 spirit2dm1\n"); fclose(fp); }
static std::vector<std::string> lines() { read(); std::vector<std::string> r; r.push_back(from.empty() ? "no maps.cfg: the game's own choice" : from); for (int i = 0; i < 7; i++) if (!under[i].empty()) r.push_back(std::string("bunkers ") + ISLES[i] + " " + under[i] + (how[i] == 1 ? " lift" : how[i] == 2 ? " door" : "")); if (!duels.empty()) { std::string s = "gauntlet"; for (const auto& d : duels) s += " " + d; r.push_back(s); } return r; }
}   // namespace mapcfg
