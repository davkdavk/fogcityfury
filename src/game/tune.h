// tune.h - 6.6 the tables' numbers as tunables (base/cvar.h): the guns, the battle royale's rings. Most others are registered where they
// are used. After everything that owns them.
#pragma once
namespace tune {
static const char* keep(const std::string& s) { return strdup(s.c_str()); }
static bool tables() {
    static const char* G[NGUNS] = { "fists", "pistol", "ak", "smg", "shotgun", "rocket", "sniper" };
    for (int g = 0; g < NGUNS; g++) { GunSpec& s = GUNS[g]; const std::string n = std::string("gun_") + G[g] + "_"; cv::own(keep(n + "damage"), &s.dmg, 0, 500, g == G_SHOTGUN ? "health a pellet takes (8 of them)" : "health a hit takes, before armour"); cv::own(keep(n + "delay"), &s.cd, 0.02f, 10, "seconds between shots"); if (g != G_FISTS) { cv::own(keep(n + "range"), &s.range, 1, 600, "metres it reaches"); cv::own(keep(n + "spread"), &s.spread, 0, 0.5f, "how far a shot strays, radians"); } }
    for (int p = 0; p < br::NPHASE; p++) { br::Phase& f = br::PHASES[p]; const std::string n = "br_ring" + std::to_string(p + 1) + "_"; cv::own(keep(n + "wait"), &f.wait, 0, 900, "seconds before the fog moves in to this ring"); cv::own(keep(n + "close"), &f.shrink, 1, 900, "seconds it takes to get there"); cv::own(keep(n + "size"), &f.r, 0, 1100, "the ring's radius, metres"); cv::own(keep(n + "damage"), &f.dmg, 0, 100, "health lost each half second outside it"); }
    return true; }
static const bool done = tables();
}   // namespace tune
