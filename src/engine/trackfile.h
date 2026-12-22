// Track files (.fcft): a custom track as plain text, one setting per line. Made by the editor (editor.h), or by hand.
//
//   fcft 1
//   name    HARBOUR RUN
//   sub     A FAST LOOP ROUND THE DOCKS
//   seed    7
//   land    base 10  noise 3  radius 562  city 0.40
//   sky     top 0.07 0.22 0.62  horizon 0.40 0.56 0.80  fog 0.0008
//   sun     dir 0.45 0.62 0.38  colour 2.5 2.3 1.95
//   night   0
//   song    3
//   weather rain
//   road    -460 -240  -290 -325  -120 -120  120 120        (x z pairs, metres; several road lines add up)
//   hill    300 318 16 45                                    (x z height radius)
//   branch  0.75 0.96                                        (leaves and rejoins the loop at these fractions of a lap,
//   branch  0.46 0.61  210 -40  260 10                        through the points given, if any)
//   tunnel  0.30 0.42  depth 19  glass 0.33 0.39
//
// Lines it does not know are skipped, so later versions can add to it. Every number is clamped to what the track
// builder can take (trackSanitize), so a hand-edited file cannot crash the game.
#pragma once
#include <string>
#include <vector>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cctype>
#include <cmath>
#include <algorithm>

static const char* const FCFT_WX[4] = { "clear", "rain", "fog", "storm" };
static const char* const FCFT_SEA[5] = { "calm", "swell", "slow", "fast", "mixed" };
static const char* const FCFT_SHOAL[3] = { "sandbar", "reef", "rocks" };   // (3.6.10.66 TrackDef::shoals)   // (3.6.10.52 the sea's kinds: TrackDef::seas)
static const int FCFT_MAXPTS = 60, FCFT_MAXHILLS = 24, FCFT_MAXBR = 3, FCFT_MAXTUN = 2, FCFT_MAXISL = 6,   /* (3.6.10.36 six islands, and a mainland's middle off the map: a bay needs land round it) */ FCFT_MAXJUMP = 12, FCFT_MAXISLET = 6;

// a track name as the game's font can draw it
static std::string trackCleanName(const char* s, size_t cap) {
    std::string o; for (; *s && o.size() < cap; s++) { char c = (char)toupper((unsigned char)*s); if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ' || c == '-' || c == '\'' || c == '.' || c == '!' || c == ',') o += c; }
    while (!o.empty() && o.back() == ' ') o.pop_back(); size_t a = 0; while (a < o.size() && o[a] == ' ') a++; return o.substr(a);
}
static void trackNames(TrackDef& d) { d.name = d.nameS.c_str(); d.sub = d.subS.c_str(); }

// Clamp everything to what World::build can take. False if there is no usable road in it.
static bool trackSanitize(TrackDef& d) {
    auto fin = [](float v, float def) { return std::isfinite(v) ? v : def; };
    if (d.ctrl.size() % 2) d.ctrl.pop_back();
    if (d.ctrl.size() > (size_t)FCFT_MAXPTS * 2) d.ctrl.resize(FCFT_MAXPTS * 2);
    for (float& v : d.ctrl) v = clampf(fin(v, 0), -640, 640);
    for (size_t i = 0; d.ctrl.size() >= 4 && i < d.ctrl.size() / 2; ) {   // two points on top of each other: drop one
        size_t n = d.ctrl.size() / 2, j = (i + 1) % n; float dx = d.ctrl[j * 2] - d.ctrl[i * 2], dz = d.ctrl[j * 2 + 1] - d.ctrl[i * 2 + 1];
        if (j != i && dx * dx + dz * dz < 20 * 20) d.ctrl.erase(d.ctrl.begin() + j * 2, d.ctrl.begin() + j * 2 + 2); else i++;
    }
    if (d.ctrl.size() < 8) return false;
    if (d.hills.size() > (size_t)FCFT_MAXHILLS) d.hills.resize(FCFT_MAXHILLS);
    for (Gauss& g : d.hills) { g.x = clampf(fin(g.x, 0), -760, 760); g.z = clampf(fin(g.z, 0), -760, 760); g.a = clampf(fin(g.a, 10), -70, 90); g.s = clampf(fin(g.s, 60), 20, 260); }
    d.baseH = clampf(fin(d.baseH, 8), 4, 18); d.noiseAmp = clampf(fin(d.noiseAmp, 2.5f), 0, 5); d.landR = clampf(fin(d.landR, 580), 380, 640);
    d.cityThr = clampf(fin(d.cityThr, 0.45f), 0.2f, 0.8f); d.fogDen = clampf(fin(d.fogDen, 0.0009f), 0.0002f, 0.003f); d.night = d.night > 0.5f ? 1.0f : 0.0f;
    auto col = [&](V3& c, float hi) { c.x = clampf(fin(c.x, 0.5f), 0, hi); c.y = clampf(fin(c.y, 0.5f), 0, hi); c.z = clampf(fin(c.z, 0.5f), 0, hi); };
    col(d.sunCol, 4); col(d.skyTop, 1.5f); col(d.skyHor, 1.5f);
    d.sun = V3(fin(d.sun.x, 0.4f), fin(d.sun.y, 0.6f), fin(d.sun.z, 0.4f)); if (d.sun.y < 0.12f) d.sun.y = 0.12f; if (len(d.sun) < 1e-3f) d.sun = V3(0.4f, 0.6f, 0.4f); d.sun = norm(d.sun);
    d.seed = ((d.seed % 9973) + 9973) % 9973; d.wx = ((d.wx % 4) + 4) % 4; if (d.song < 1 || d.song > 8 || d.song == 5) d.song = -1;
    {   // the tunnels: five numbers each, in order round the lap, none across the start line or into another
        std::vector<float> in = d.tunnel, out; in.resize(in.size() / 5 * 5);
        for (size_t k = 0; k + 4 < in.size() && out.size() < (size_t)FCFT_MAXTUN * 5; ) {
            size_t lo = k; for (size_t q = k; q + 4 < in.size(); q += 5) if (fin(in[q], 9) < fin(in[lo], 9)) lo = q;   // (the earliest left)
            float a = clampf(fin(in[lo], 0.3f), 0.04f, 0.86f), b = clampf(fin(in[lo + 1], 0.5f), a + 0.08f, std::min(0.96f, a + 0.5f));
            float dep = -clampf(fabsf(fin(in[lo + 2], -19)), 12, 26), q = (b - a) * 0.2f;
            float g0 = clampf(fin(in[lo + 3], a + q), a + q * 0.5f, b - q), g1 = clampf(fin(in[lo + 4], b - q), g0 + q * 0.5f, b - q * 0.5f);
            if (out.empty() || a > out[out.size() - 4] + 0.03f) out.insert(out.end(), { a, b, dep, g0, g1 });
            in.erase(in.begin() + lo, in.begin() + lo + 5);
        }
        d.tunnel = out;
    }
    d.islands.resize(std::min(d.islands.size() / 3, (size_t)FCFT_MAXISL) * 3);
    for (size_t k = 0; k + 2 < d.islands.size(); k += 3) { d.islands[k] = clampf(fin(d.islands[k], 0), -900, 900); d.islands[k + 1] = clampf(fin(d.islands[k + 1], 0), -900, 900); d.islands[k + 2] = clampf(fin(d.islands[k + 2], 300), 120, 900); }
    d.jumps.resize(std::min(d.jumps.size() / 5, (size_t)FCFT_MAXJUMP) * 5);
    for (size_t k = 0; k + 4 < d.jumps.size(); k += 5) { float* j = &d.jumps[k]; j[0] = clampf(fin(j[0], 0.5f), 0.01f, 0.99f); j[1] = clampf(fin(j[1], 0), -45, 45); j[2] = clampf(fin(j[2], 16), 8, 32); j[3] = clampf(fin(j[3], 4), 1.5f, 9); j[4] = j[4] < 0 ? -1.0f : 1.0f; }
    d.jumpDepth.resize(d.jumps.size() / 5, 0.3f); for (float& v : d.jumpDepth) v = clampf(fin(v, 0.3f), -1, 3);   // (under 0: its lip stands out of the calm water)   // (3.6.10.52)
    if (!d.chanW.empty()) d.chanW.resize(d.ctrl.size() / 2, 0.0f);   // (3.6.10.66 a channel width a road point, 0 the usual)
    for (float& v : d.chanW) { v = fin(v, 0); if (v != 0) v = clampf(v, 8, 40); }
    d.shoals.resize(std::min(d.shoals.size() / 7, (size_t)8) * 7);   // (3.6.10.66 eight shoals at most)
    for (size_t k = 0; k + 6 < d.shoals.size(); k += 7) { float* s = &d.shoals[k]; s[0] = clampf(fin(s[0], 0), -900, 900); s[1] = clampf(fin(s[1], 0), -900, 900); s[2] = clampf(fin(s[2], 40), 0, 400);
        s[3] = wrapPi(fin(s[3], 0)); s[4] = clampf(fin(s[4], 10), 4, 80); s[5] = clampf(fin(s[5], 0.5f), 0.1f, 3); s[6] = (float)std::max(0, std::min(2, (int)fin(s[6], 0))); }
    d.seas.resize(std::min(d.seas.size() / 4, (size_t)4) * 4);
    for (size_t k = 0; k + 3 < d.seas.size(); k += 4) { float* s = &d.seas[k]; s[0] = clampf(fin(s[0], 0), -900, 900); s[1] = clampf(fin(s[1], 0), -900, 900); s[2] = clampf(fin(s[2], 60), 15, 300); s[3] = (float)std::max(0, std::min(4, (int)fin(s[3], 1))); }
    d.seaDef = d.seaDef < -1 ? -1 : d.seaDef > 4 ? 4 : d.seaDef;
    d.islets.resize(std::min(d.islets.size() / 4, (size_t)FCFT_MAXISLET) * 4);
    for (size_t k = 0; k + 3 < d.islets.size(); k += 4) { float* j = &d.islets[k]; j[0] = clampf(fin(j[0], 0), -740, 740); j[1] = clampf(fin(j[1], 0), -740, 740); j[2] = clampf(fin(j[2], 13), 8, 30); j[3] = j[3] > 0.5f ? 1.0f : 0.0f; }
    d.keyPts.resize(std::min(d.keyPts.size() / 3, (size_t)NKEYS) * 3);
    for (size_t k = 0; k + 2 < d.keyPts.size(); k += 3) { d.keyPts[k] = clampf(fin(d.keyPts[k], 0), -700, 700); d.keyPts[k + 1] = clampf(fin(d.keyPts[k + 1], 0), -700, 700); d.keyPts[k + 2] = clampf(fin(d.keyPts[k + 2], 1.3f), 0.8f, 40); }
    d.wardens = d.wardens < 0 ? 0 : d.wardens > 4 ? 4 : d.wardens; d.lapMul = d.lapMul < 1 ? 1 : d.lapMul > 3 ? 3 : d.lapMul;
    if (d.branches.size() > (size_t)FCFT_MAXBR) d.branches.resize(FCFT_MAXBR);
    {
        std::vector<float> ct;
        for (size_t k = 0; k + 1 < d.cutTun.size(); k += 2) {
            int b = (int)d.cutTun[k];
            bool dup = false;
            for (size_t q = 0; q < ct.size(); q += 2)
                if ((int)ct[q] == b) dup = true;
            if (b >= 0 && b < (int)d.branches.size() && !dup) {
                ct.push_back((float)b);
                ct.push_back(-clampf(fabsf(d.cutTun[k + 1]), 12, 26));
            }
        }
        d.cutTun = ct;
    }
    for (size_t k = 0; k < d.branches.size(); ) {
        std::vector<float>& br = d.branches[k]; bool ok = br.size() >= 2;
        if (ok) { if (br.size() % 2) br.pop_back(); if (br.size() > 2 + 16) br.resize(2 + 16);
            for (float& v : br) v = fin(v, 0);
            if (br[0] > br[1]) std::swap(br[0], br[1]);
            br[0] = clampf(br[0], 0.02f, 0.93f); br[1] = clampf(br[1], br[0], std::min(0.98f, br[0] + 0.45f)); ok = br[1] - br[0] >= 0.03f;   // (a shortcut skips under half a lap)
            for (size_t i = 2; i < br.size(); i++) br[i] = clampf(br[i], -640, 640); }
        if (ok) k++; else d.branches.erase(d.branches.begin() + k);
    }
    d.nameS = trackCleanName(d.nameS.c_str(), 26); if (d.nameS.empty()) d.nameS = "MY TRACK";
    d.subS = trackCleanName(d.subS.c_str(), 52); if (d.subS.empty()) d.subS = "CUSTOM TRACK";
    trackNames(d); return true;
}

static void trackWrite(const TrackDef& d, FILE* f) {
    fprintf(f, "fcft 1\nname    %s\nsub     %s\nseed    %d\n", d.name, d.sub, d.seed);
    fprintf(f, "land    base %g  noise %g  radius %g  city %g\n", d.baseH, d.noiseAmp, d.landR, d.cityThr);
    fprintf(f, "sky     top %g %g %g  horizon %g %g %g  fog %g\n", d.skyTop.x, d.skyTop.y, d.skyTop.z, d.skyHor.x, d.skyHor.y, d.skyHor.z, d.fogDen);
    fprintf(f, "sun     dir %g %g %g  colour %g %g %g\n", d.sun.x, d.sun.y, d.sun.z, d.sunCol.x, d.sunCol.y, d.sunCol.z);
    fprintf(f, "night   %d\n", d.night > 0.5f ? 1 : 0); if (d.song > 0) fprintf(f, "song    %d\n", d.song);
    fprintf(f, "weather %s\n", FCFT_WX[((d.wx % 4) + 4) % 4]);
    for (size_t i = 0; i + 1 < d.ctrl.size(); i += 2) { if (i % 12 == 0) fprintf(f, "%sroad   ", i ? "\n" : ""); fprintf(f, " %g %g ", d.ctrl[i], d.ctrl[i + 1]); }
    fprintf(f, "\n");
    for (const Gauss& g : d.hills) fprintf(f, "hill    %g %g %g %g\n", g.x, g.z, g.a, g.s);
    for (const std::vector<float>& br : d.branches) { fprintf(f, "branch "); for (size_t i = 0; i < br.size(); i++) fprintf(f, " %g%s", br[i], i % 2 ? " " : ""); fprintf(f, "\n"); }
    for (size_t k = 0; k + 1 < d.cutTun.size(); k += 2) fprintf(f, "tunnel  shortcut %d  depth %g\n", (int)d.cutTun[k], -d.cutTun[k + 1]);   // (older games read this as a tunnel that never goes under, and leave it out)
    for (size_t k = 0; k + 4 < d.tunnel.size(); k += 5) fprintf(f, "tunnel  %g %g  depth %g  glass %g %g\n", d.tunnel[k], d.tunnel[k + 1], -d.tunnel[k + 2], d.tunnel[k + 3], d.tunnel[k + 4]);
    for (size_t k = 0; k + 2 < d.islands.size(); k += 3) fprintf(f, "island  %g %g %g\n", d.islands[k], d.islands[k + 1], d.islands[k + 2]);
    if (d.wardens != 2) fprintf(f, "wardens %d\n", d.wardens);
    if (d.water) fprintf(f, "water\n");
    if (d.waves != 1) fprintf(f, "waves %.2f\n", d.waves);
    if (d.theme == 1) fprintf(f, "theme desert\n"); else if (d.theme == 2) fprintf(f, "theme ice\n");
    if (d.lapMul > 1) fprintf(f, "laps    x%d\n", d.lapMul);
    for (size_t k = 0; k + 4 < d.jumps.size(); k += 5) { fprintf(f, "jump    %g %g  length %g  height %g%s", d.jumps[k], d.jumps[k + 1], d.jumps[k + 2], d.jumps[k + 3], d.jumps[k + 4] < 0 ? "  reverse" : "");
        float dep = k / 5 < d.jumpDepth.size() ? d.jumpDepth[k / 5] : 0.3f; if (fabsf(dep - 0.3f) > 0.001f) fprintf(f, "  depth %g", dep); fprintf(f, "\n"); }
    if (d.seaDef >= 0) fprintf(f, "sea     default %s\n", FCFT_SEA[d.seaDef]);
    for (size_t k = 0; k + 3 < d.seas.size(); k += 4) fprintf(f, "sea     %g %g  radius %g  %s\n", d.seas[k], d.seas[k + 1], d.seas[k + 2], FCFT_SEA[std::max(0, std::min(4, (int)d.seas[k + 3]))]);
    for (size_t k = 0; k < d.chanW.size(); k++) if (d.chanW[k] > 0) fprintf(f, "channel %d  %g\n", (int)k, d.chanW[k]);   // (3.6.10.66 road point k: the channel this wide (half, m))
    for (size_t k = 0; k + 6 < d.shoals.size(); k += 7) fprintf(f, "shoal   %g %g  length %g  angle %g  width %g  depth %g  %s\n", d.shoals[k], d.shoals[k + 1], d.shoals[k + 2], roundf(d.shoals[k + 3] * 57.2958f), d.shoals[k + 4], d.shoals[k + 5], FCFT_SHOAL[std::max(0, std::min(2, (int)d.shoals[k + 6]))]);
    for (size_t k = 0; k + 3 < d.islets.size(); k += 4) fprintf(f, "islet   %g %g  radius %g%s\n", d.islets[k], d.islets[k + 1], d.islets[k + 2], d.islets[k + 3] > 0.5f ? "  lighthouse" : "");
    for (size_t k = 0; k + 2 < d.keyPts.size(); k += 3) fprintf(f, "key     %g %g  height %g\n", d.keyPts[k], d.keyPts[k + 1], d.keyPts[k + 2]);
}
static bool trackSave(const TrackDef& d, const char* path) { FILE* f = fopen(path, "w"); if (!f) return false; trackWrite(d, f); return fclose(f) == 0; }

// Read one. `base` gives the settings a file leaves out (a file with nothing but a road line makes a track).
static bool trackParse(const std::string& textAll, TrackDef& d, const TrackDef& base);
static bool trackRead(FILE* f, TrackDef& d, const TrackDef& base) { std::string t; char b[1024]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0 && t.size() < 65536) t.append(b, n); return trackParse(t, d, base); }
// a track from its text (a file's contents, or one sent by a server)
static bool trackParse(const std::string& textAll, TrackDef& d, const TrackDef& base) {
    d = base; d.ctrl.clear(); d.hills.clear(); d.branches.clear(); d.tunnel.clear(); d.cutTun.clear(); d.islands.clear(); d.jumps.clear(); d.jumpDepth.clear(); d.seas.clear(); d.seaDef = -1; d.chanW.clear(); d.shoals.clear(); d.keyPts.clear(); d.wardens = 2; d.waves = 1; d.theme = 0; d.lapMul = 1; d.deco = -1; d.song = -1; d.wx = 0; d.nameS = ""; d.subS = ""; d.file = ""; d.water = false;
    char line[1024]; bool head = false; int lines = 0; size_t pos = 0;
    auto nextLine = [&]() { if (pos >= textAll.size()) return false; size_t e = textAll.find('\n', pos); if (e == std::string::npos) e = textAll.size(); size_t n = std::min(e - pos, sizeof line - 1); memcpy(line, textAll.data() + pos, n); line[n] = 0; pos = e + 1; return true; };
    while (nextLine() && lines++ < 400) {
        if (char* h = strchr(line, '#')) *h = 0;
        char key[32] = ""; int used = 0; if (sscanf(line, "%31s%n", key, &used) != 1) continue;
        const char* rest = line + used; while (*rest == ' ' || *rest == '\t') rest++;
        std::string text = rest; while (!text.empty() && (text.back() == '\n' || text.back() == '\r' || text.back() == ' ')) text.pop_back();
        // the numbers on the line, and for each the word before it (if any): "base 10 noise 3" -> (base,10) (noise,3)
        std::vector<float> num; std::vector<std::string> tag; std::string word;
        { std::string tok; const char* p = rest; while (true) { while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r' || *p == ',') p++; if (!*p) break; tok.clear(); while (*p && !strchr(" \t\n\r,", *p)) tok += *p++;
              char* end = nullptr; float v = strtof(tok.c_str(), &end); if (end && *end == 0 && end != tok.c_str()) { num.push_back(v); tag.push_back(word); } else { word = tok; for (char& c : word) c = (char)tolower((unsigned char)c); } } }
        auto after = [&](const char* w, int k, float def) { for (size_t i = 0; i < num.size(); i++) if (tag[i] == w) { size_t j = i + k; return j < num.size() && tag[j] == w ? num[j] : def; } return def; };
        std::string K = key; for (char& c : K) c = (char)tolower((unsigned char)c);
        if (K == "fcft") head = true;
        else if (K == "name") d.nameS = text; else if (K == "sub") d.subS = text;
        else if (K == "seed" && !num.empty()) d.seed = (int)num[0];
        else if (K == "land") { d.baseH = after("base", 0, d.baseH); d.noiseAmp = after("noise", 0, d.noiseAmp); d.landR = after("radius", 0, d.landR); d.cityThr = after("city", 0, d.cityThr); }
        else if (K == "sky") { d.skyTop = V3(after("top", 0, d.skyTop.x), after("top", 1, d.skyTop.y), after("top", 2, d.skyTop.z)); d.skyHor = V3(after("horizon", 0, d.skyHor.x), after("horizon", 1, d.skyHor.y), after("horizon", 2, d.skyHor.z)); d.fogDen = after("fog", 0, d.fogDen);
        } else if (K == "sun") {
            d.sun = V3(after("dir", 0, d.sun.x), after("dir", 1, d.sun.y), after("dir", 2, d.sun.z));
            V3 c(after("colour", 0, -1), after("colour", 1, -1), after("colour", 2, -1));
            if (c.x < 0) c = V3(after("color", 0, d.sunCol.x), after("color", 1, d.sunCol.y), after("color", 2, d.sunCol.z));
            d.sunCol = c;
        } else if (K == "night" && !num.empty()) d.night = num[0];
        else if (K == "song" && !num.empty()) d.song = (int)num[0];
        else if (K == "weather") { for (int w = 0; w < 4; w++) if (word == FCFT_WX[w]) d.wx = w; if (word.empty() && !num.empty()) d.wx = (int)num[0]; }
        else if (K == "road") d.ctrl.insert(d.ctrl.end(), num.begin(), num.end());
        else if (K == "hill" && num.size() >= 4) d.hills.push_back({ num[0], num[1], num[2], num[3] });
        else if (K == "branch" && num.size() >= 2) d.branches.push_back(num);
        else if (K == "tunnel" && text.find("shortcut") != std::string::npos && !num.empty()) { d.cutTun.push_back(after("shortcut", 0, 0)); d.cutTun.push_back(-fabsf(after("depth", 0, 19))); }
        else if (K == "tunnel" && num.size() >= 2) { float a = num[0], b = num[1], q = (b - a) * 0.2f; float v[5] = { a, b, -fabsf(after("depth", 0, 19)), after("glass", 0, a + q), after("glass", 1, b - q) }; d.tunnel.insert(d.tunnel.end(), v, v + 5); }
        else if (K == "island" && num.size() >= 3) d.islands.insert(d.islands.end(), num.begin(), num.begin() + 3);
        else if (K == "wardens" && !num.empty()) d.wardens = (int)num[0];
        else if (K == "water") d.water = true;   // (3.6.10.36 a water track: racing on jetskis)
        else if (K == "theme") d.theme = word == "desert" ? 1 : word == "ice" ? 2 : 0;   // (2.9.9.17, 2.9.9.19)
        else if (K == "waves" && !num.empty()) d.waves = num[0] < 0 ? 0 : num[0] > 3 ? 3 : num[0];   // (2.9.9.16 the swell's size, 0 to 3)
        else if (K == "jump" && num.size() >= 2) { bool rev = text.find("reverse") != std::string::npos; float v[5] = { num[0], num[1], after("length", 0, 16), after("height", 0, 4), rev ? -1.0f : 1.0f }; d.jumps.insert(d.jumps.end(), v, v + 5);
            d.jumpDepth.push_back(after("depth", 0, 0.3f)); }   // (3.6.10.52 how far under the calm sea its lip sits, if it stands in the sea)
        else if (K == "sea") { int kd = 1; for (int w = 0; w < 5; w++) if (text.find(FCFT_SEA[w]) != std::string::npos) kd = w;   // (3.6.10.52 the sea's kinds)
            if (text.find("default") != std::string::npos) d.seaDef = kd; else if (num.size() >= 2) { float v[4] = { num[0], num[1], after("radius", 0, 60), (float)kd }; d.seas.insert(d.seas.end(), v, v + 4); } }
        else if (K == "channel" && num.size() >= 2) { int k = (int)num[0]; if (k >= 0 && k < 400) { if ((int)d.chanW.size() <= k) d.chanW.resize(k + 1, 0.0f); d.chanW[k] = num[1]; } }   // (3.6.10.66 road point k's channel width)
        else if (K == "shoal" && num.size() >= 2) { int kd = 0; for (int w = 0; w < 3; w++) if (text.find(FCFT_SHOAL[w]) != std::string::npos) kd = w;   // (3.6.10.66 a sandbar, reef or rocks in the sea)
            float v[7] = { num[0], num[1], after("length", 0, 40), after("angle", 0, 0) * 0.0174533f, after("width", 0, 10), after("depth", 0, 0.5f), (float)kd }; d.shoals.insert(d.shoals.end(), v, v + 7); }
        else if (K == "islet" && num.size() >= 2) { float v[4] = { num[0], num[1], after("radius", 0, 13), text.find("lighthouse") != std::string::npos ? 1.0f : 0.0f }; d.islets.insert(d.islets.end(), v, v + 4); }
        else if (K == "key" && num.size() >= 2) { float v[3] = { num[0], num[1], after("height", 0, 1.3f) }; d.keyPts.insert(d.keyPts.end(), v, v + 3); }
        else if (K == "laps" && !num.empty()) d.lapMul = (int)num[0]; else if (K == "laps" && word.size() > 1 && word[0] == 'x') d.lapMul = atoi(word.c_str() + 1);
    }
    return head && trackSanitize(d);
}
static bool trackLoad(const char* path, TrackDef& d, const TrackDef& base) { FILE* f = fopen(path, "r"); if (!f) return false; bool ok = trackRead(f, d, base); fclose(f); if (ok) d.file = path; return ok; }

// Add a track to the list (it stays there until the game closes). Returns its number, or -1 if the list is full.
static int trackAdd(const TrackDef& d) { bool sp = false; for (const TrackDef& t : TRACKS) if (t.space) sp = true; if ((int)TRACKS.size() >= MAXT - (sp ? 0 : 1)) return -1;   // (one place kept for the space track)
    TRACKS.push_back(d); trackNames(TRACKS.back()); return (int)TRACKS.size() - 1; }

#include "../data/tracks_bundled.h"
#ifndef FCF_GFX_XSDK
#include <sys/stat.h>
#include <dirent.h>
#ifdef _WIN32
#include <direct.h>
static void trackMkdir(const std::string& p) { _mkdir(p.c_str()); }
#else
static void trackMkdir(const std::string& p) { mkdir(p.c_str(), 0755); }
#endif
// 2.9.9.21 the bundled tracks into the player's folder. 3.6.10.36 each once, by name: .bundled lists those put there,
// so a track that comes with a newer game goes in the first time that game runs, and one the player deleted stays
// deleted (it is on the list). Before, a single marker (.bundled-2.9.9.21) said all of them had been, so a new one never
// reached anyone who had played before: with that marker and no list, the two it had are taken as done
static void tracksInstallBundled(const std::string& dir) {
    std::string list = dir + "/.bundled"; std::vector<std::string> done; bool had = false;
    if (FILE* l = fopen(list.c_str(), "r")) { had = true; char line[256]; while (fgets(line, sizeof line, l)) { std::string n = line; while (!n.empty() && (n.back() == '\n' || n.back() == '\r' || n.back() == ' ')) n.pop_back(); if (!n.empty()) done.push_back(n); } fclose(l); }
    if (!had) if (FILE* m = fopen((dir + "/.bundled-2.9.9.21").c_str(), "r")) { fclose(m); done.push_back("dust-bowl.fcft"); done.push_back("frostbite.fcft"); }
    bool changed = !had;
    for (const BundledTrack& b : BUNDLED) {
        if (std::find(done.begin(), done.end(), std::string(b.file)) != done.end()) continue;
        std::string p = dir + "/" + b.file; if (FILE* e = fopen(p.c_str(), "r")) fclose(e); else if (FILE* f = fopen(p.c_str(), "w")) { fputs(b.text, f); fclose(f); }
        done.push_back(b.file); changed = true;
    }
    if (changed) if (FILE* l = fopen(list.c_str(), "w")) { for (const std::string& n : done) fprintf(l, "%s\n", n.c_str()); fclose(l); }
}
// every .fcft in the folder, in name order
static void tracksLoadDir(const std::string& dir) {
    std::vector<std::string> names; if (DIR* dp = opendir(dir.c_str())) { while (dirent* e = readdir(dp)) { std::string n = e->d_name; if (n.size() > 5 && n.compare(n.size() - 5, 5, ".fcft") == 0) names.push_back(n); } closedir(dp); }
    std::sort(names.begin(), names.end());
    for (const std::string& n : names) { TrackDef d; if (trackLoad((dir + "/" + n).c_str(), d, TRACKS[0])) trackAdd(d); }
}
#else
static void trackMkdir(const std::string&) {}
// 2.9.9.21 the Xbox 360 can read and write files but can't list or make folders. Its tracks: the bundled ones straight
// from the game itself, then those it kept from online races, which sit beside the save file and are named, one a
// line, in fcf-tracks.txt (netroam.h netKeepTrack adds to it)
static std::string trackListPath(const std::string& dir) { return dir + "/fcf-tracks.txt"; }
static void tracksLoadDir(const std::string& dir) {
    for (const BundledTrack& b : BUNDLED) { TrackDef d; if (trackParse(b.text, d, TRACKS[0])) { d.file = b.file; trackAdd(d); } }
    if (FILE* l = fopen(trackListPath(dir).c_str(), "r")) {
        char line[256]; while (fgets(line, sizeof line, l)) { std::string n = line; while (!n.empty() && (n.back() == '\n' || n.back() == '\r' || n.back() == ' ')) n.pop_back();
            if (n.empty()) continue; TrackDef d; if (trackLoad((dir + "/" + n).c_str(), d, TRACKS[0])) trackAdd(d); }
        fclose(l);
    }
}
static void tracksInstallBundled(const std::string&) {}
#endif
// a file name for a new track that is not taken yet
static std::string trackNewFile(const std::string& dir, const std::string& name) {
    std::string stem; for (char c : name) stem += (c >= 'A' && c <= 'Z') ? (char)(c + 32) : (c >= '0' && c <= '9') ? c : '-'; if (stem.empty()) stem = "track";
    for (int k = 1; k < 1000; k++) { std::string p = dir + "/" + stem + (k > 1 ? "-" + std::to_string(k) : std::string()) + ".fcft"; bool taken = false; for (const TrackDef& t : TRACKS) if (t.file == p) taken = true;
        if (!taken) { if (FILE* f = fopen(p.c_str(), "r")) { fclose(f); taken = true; } } if (!taken) return p; }
    return dir + "/" + stem + ".fcft";
}


// 2.9.8.4 a built-in track edited in place. The editor (F4 on a built-in track) saves it as events/trackN.fcft, beside
// its race files, so one folder carries a track's shape and its races (to the 360 too). The game reads it over the
// built-in shape at start. Delete the file, or F8 in the editor, for the original again. The name, its hidden keys and
// its tune stay the built-in track's. Online everyone races the originals (the server and the others have those).
static TrackDef STOCK_KEEP[NTRACKS];   // offline: the originals; online: the edited ones, put by
static bool stockEdited[NTRACKS] = {}, stockKept = false, stockOnlineNow = false;
static std::string stockFile(int t) { return "events/track" + std::to_string(t) + ".fcft"; }
static void stockNames(TrackDef& d, const TrackDef& orig) { d.nameS = orig.name; d.subS = orig.sub; trackNames(d); }
static void stockKeep() { if (stockKept || (int)TRACKS.size() < NTRACKS) return; stockKept = true; for (int t = 0; t < NTRACKS; t++) STOCK_KEEP[t] = TRACKS[t]; }
// over the built-in shape: what the file has, the rest (name, keys, tune if the file has none, weather) as it was
static bool stockApply(int t, const TrackDef& in, const std::string& path) {
    const TrackDef& o = STOCK_KEEP[t]; TrackDef d = in; if (!trackSanitize(d)) return false;
    d.deco = o.deco; if (d.song <= 0) d.song = o.song; d.wx = o.wx; d.space = false; d.deleted = false; d.file = path;
    TRACKS[t] = d; stockNames(TRACKS[t], o); stockEdited[t] = true; return true;
}
static int stockLoadAll() {
    stockKeep(); int n = 0;
    for (int t = 0; t < NTRACKS; t++) {
#ifdef FCF_GFX_XSDK
        // (as the race files: the events folder beside the XEX, by the first of these that opens; see events.h)
        std::string k = "track" + std::to_string(t) + ".fcft";
        const std::string tries[] = { "game:\\events\\" + k, "\\??\\game:\\events\\" + k, "GAME:\\events\\" + k, "events\\" + k, "events/" + k };
        for (const std::string& p : tries) { TrackDef d; if (trackLoad(p.c_str(), d, STOCK_KEEP[t])) { if (stockApply(t, d, p)) { n++; xsdk_log_write("track: %s from %s", k.c_str(), p.c_str()); } break; } }
#else
        std::string p = stockFile(t); TrackDef d;
        if (trackLoad(p.c_str(), d, STOCK_KEEP[t]) && stockApply(t, d, p)) { n++; fprintf(stderr, "track %d: %s\n", t, p.c_str()); }
#endif
    }
    return n;
}
// back to the original: the file goes, the built-in shape comes back
static void stockRestore(int t) {
    if (t < 0 || t >= NTRACKS || stockOnlineNow || !stockKept) return;
    remove(stockFile(t).c_str()); TRACKS[t] = STOCK_KEEP[t]; stockEdited[t] = false;
}
// online: the originals in the list while connected, the edited ones back after. True if the list changed.
static bool stockOnline(bool on) {
    if (on == stockOnlineNow || !stockKept) return false; stockOnlineNow = on; bool any = false;
    for (int t = 0; t < NTRACKS; t++) if (stockEdited[t]) {
        std::swap(TRACKS[t], STOCK_KEEP[t]); any = true;
        for (TrackDef* d : { &TRACKS[t], &STOCK_KEEP[t] }) if (!d->nameS.empty()) trackNames(*d);   // (a swapped string moves its letters)
    }
    return any;
}
