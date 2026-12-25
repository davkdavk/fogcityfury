// cvar.h - 6.6 numbers you can tune without building the game (the user: "Maybe a config file for the maps etc. Like to be able to tune
// things. Also cvars for other aspects"). A tunable is an ordinary float or int by reference, so code reads it as it read the constant
// that stood there:
//     static float& STARE_T = cv::f("eye_stare_time", 2.2f, 0.1f, 30, "seconds in the Eye's sight before the alarm");
// Set from config/*.cfg beside the game (read at the start, and again when a file is saved while you play), --set NAME VALUE, or the
// console (the key under ESC: game/console.h). Online every one marked PLAY stands at its default, so that everybody has the same game.
#pragma once
#include <string>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <sys/stat.h>
#include <dirent.h>
namespace cv {
enum Kind { PLAY, LOOK, OPT };   // (PLAY: how the game plays; LOOK: only how it looks or sounds to you, so it holds online too. OPT: one of the game's own options, kept with the others in fogcityfury.cfg and not here: the console sets it)
struct Var { const char* name; float def, lo, hi; const char* help; Kind kind; bool whole; float want; float* f = nullptr; int* i = nullptr; float val() const { return kind == OPT ? now() : want; } void (*then)() = nullptr;   /* (then: what makes a new value take) */ float now() const { return f ? *f : (float)*i; } void put(float v) { if (f) *f = v; else *i = (int)(v < 0 ? v - 0.5f : v + 0.5f); } };
static std::vector<Var>& all() { static std::vector<Var> v; return v; }
static bool online_ = false; static std::vector<std::string> log; static int set_ = 0;
static void say(const std::string& s) { log.push_back(s); if (log.size() > 400) log.erase(log.begin(), log.begin() + 100); }
static float& f(const char* name, float def, float lo, float hi, const char* help, Kind k = PLAY) { float* p = new float(def); Var v{ name, def, lo, hi, help, k, false, def }; v.f = p; all().push_back(v); return *p; }
static int& i(const char* name, int def, int lo, int hi, const char* help, Kind k = PLAY) { int* p = new int(def); Var v{ name, (float)def, (float)lo, (float)hi, help, k, true, (float)def }; v.i = p; all().push_back(v); return *p; }
static void own(const char* name, float* p, float lo, float hi, const char* help, Kind k = PLAY) { Var v{ name, *p, lo, hi, help, k, false, *p }; v.f = p; all().push_back(v); }   // (a number that lives somewhere already: a table's)
static void own(const char* name, int* p, int lo, int hi, const char* help, Kind k = PLAY) { Var v{ name, (float)*p, (float)lo, (float)hi, help, k, true, (float)*p }; v.i = p; all().push_back(v); }
static Var* find(const std::string& n) { for (Var& v : all()) if (n == v.name) return &v; return nullptr; }
static std::string str(const Var& v, float x) { char b[32]; if (v.whole) snprintf(b, sizeof b, "%d", (int)x); else snprintf(b, sizeof b, "%g", x); return b; }
static void apply(Var& v) { if (v.kind != OPT) v.put(online_ && v.kind == PLAY ? v.def : v.want); }
static bool set(const std::string& n, float x) { Var* v = find(n); if (!v || !(x == x)) return false; v->want = std::min(std::max(x, v->lo), v->hi); if (v->whole) v->want = (float)(int)(v->want + (v->want < 0 ? -0.5f : 0.5f)); set_++; if (v->kind == OPT) v->put(v->want); else apply(*v); if (v->then) v->then(); return true; }
static void online(bool on) { if (on == online_) return; online_ = on; for (Var& v : all()) apply(v); }
static int changed() { int n = 0; for (const Var& v : all()) n += v.kind != OPT && v.want != v.def; return n; }
// ---- the files: config/*.cfg, in the order of their names; a line is NAME VALUE, // or # begins a remark. maps.cfg is not one of them (engine/mapcfg.h)
static std::vector<std::string> dirs; static std::string home;   // (where to look; where a new one goes)
static std::vector<std::pair<std::string, long long>> seen; static double nextLook = 0;
static long long stamp(const std::string& p) { struct stat s; return stat(p.c_str(), &s) == 0 ? (long long)s.st_mtime * 1000003 + (long long)s.st_size : -1; }
static std::vector<std::string> files() { std::vector<std::string> r; for (const auto& d : dirs) { DIR* dp = opendir(d.c_str()); if (!dp) continue; std::vector<std::string> here; while (dirent* e = readdir(dp)) { std::string n = e->d_name; if (n.size() > 4 && n.substr(n.size() - 4) == ".cfg" && n != "maps.cfg") here.push_back(d + "/" + n); } closedir(dp); std::sort(here.begin(), here.end()); r.insert(r.end(), here.begin(), here.end()); if (!here.empty()) break; } return r; }   // (the first folder that has any)
static bool words(const char* line, std::vector<std::string>& w) { w.clear(); const char* c = line; while (*c) { while (*c == ' ' || *c == '\t' || *c == '\r' || *c == '\n' || *c == '=') c++; if (!*c || *c == '#' || (*c == '/' && c[1] == '/')) break; std::string s; if (*c == '"') { c++; while (*c && *c != '"') s += *c++; if (*c) c++; } else while (*c && !strchr(" \t\r\n=", *c)) s += *c++; w.push_back(s); } return !w.empty(); }
static void readFile(const std::string& p) { FILE* fp = fopen(p.c_str(), "r"); if (!fp) return; char b[512]; int n = 0; std::vector<std::string> w; while (fgets(b, sizeof b, fp)) { n++; if (!words(b, w)) continue; char* e = nullptr; const float x = w.size() > 1 ? strtof(w[1].c_str(), &e) : 0; if (w.size() < 2 || !e || *e || !set(w[0], x)) { char m[400]; snprintf(m, sizeof m, "%s line %d: %s", p.c_str(), n, w.size() < 2 ? "wants a name and a number" : !find(w[0]) ? ("nothing is called " + w[0]).c_str() : ("not a number: " + w[1]).c_str()); say(m); fprintf(stderr, "config: %s\n", m); } } fclose(fp); }
static void load() { for (Var& v : all()) v.want = v.def; seen.clear(); for (const auto& p : files()) { seen.push_back({ p, stamp(p) }); readFile(p); } for (Var& v : all()) apply(v); }
static bool watch(double now) { if (dirs.empty() || now < nextLook) return false; nextLook = now + 0.7; bool same = true; const auto fs = files(); same = fs.size() == seen.size(); for (size_t k = 0; same && k < fs.size(); k++) same = seen[k].first == fs[k] && seen[k].second == stamp(fs[k]); if (same) return false; load(); say("config read again"); return true; }
static bool write(const std::string& p, bool yours) {   // every one of them, with what it is; those at their defaults as remarks
    FILE* fp = fopen(p.c_str(), "w"); if (!fp) return false; fprintf(fp, "// Fog City Fury's numbers. Take the // off a line and change its number: the game reads this file again as you save it.\n// (default, least, most). Online, everything stands at its default but what is marked *.\n// Lost? Delete this file: the game writes a new one.\n"); std::string group;
    std::vector<const Var*> s; for (const Var& v : all()) if (v.kind != OPT) s.push_back(&v); std::stable_sort(s.begin(), s.end(), [](const Var* a, const Var* b) { const std::string x(a->name, strcspn(a->name, "_")), y(b->name, strcspn(b->name, "_")); return x < y; });
    for (const Var* v : s) { const std::string g(v->name, strcspn(v->name, "_")); if (g != group) { group = g; fprintf(fp, "\n"); } const bool on = yours && v->want != v->def; char l[80]; snprintf(l, sizeof l, "%s%s %s", on ? "" : "//", v->name, str(*v, on ? v->want : v->def).c_str()); fprintf(fp, "%-34s // %s%s (%s, %s, %s)\n", l, v->kind == LOOK ? "* " : "", v->help, str(*v, v->def).c_str(), str(*v, v->lo).c_str(), str(*v, v->hi).c_str()); }
    fclose(fp); return true; }
static void start(const std::vector<std::string>& ds, bool make) {   // ds: folders to look in, the best first. make: a tuning.cfg if there is none
    dirs = ds; load(); if (!make || !seen.empty()) return;
    for (const auto& d : dirs) {
#ifdef _WIN32
        mkdir(d.c_str());
#else
        mkdir(d.c_str(), 0755);
#endif
        if (write(d + "/tuning.cfg", false)) { home = d; load(); return; } } }
}   // namespace cv
