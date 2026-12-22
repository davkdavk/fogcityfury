// particles.h - particles: smoke, sparks, spray, rain
// 6.0 out of game.cpp, word for word. Part of the one translation unit: it uses what is included above it (docs/MODULES.md).
#pragma once
// ------------------------------------------------------------------ particles
#ifdef FCF_GFX_XSDK
static const float RAIN_MINW = 0.0017f, RAIN_LEN = 1.25f, RAIN_V = 0.12f;   // rain streaks on the 360: wider, longer, shown their whole length
#else
static const float RAIN_MINW = 0.0014f, RAIN_LEN = 1.0f, RAIN_V = 1.0f;
#endif
struct Particle { V3 p, v; float life, maxLife, size, grow; V3 col; float a, add, seed, buoy, stretch; };   // stretch > 0: drawn as a streak along its velocity, not a billboard
static std::vector<Particle> parts; static Rng partRng;   // (a particle's own dice: smoke and sparks must never change the race's)
static void spawn(V3 p, V3 v, float life, float size, float grow, V3 col, float a, float add = 0, float buoy = 0.6f, float stretch = 0) {
    if (parts.size() > 5200) return; parts.push_back({ p, v, life, life, size, grow, col, a, add, partRng.f(), buoy, stretch });
}
