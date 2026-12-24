// Fog City Fury: textures for the gauntlet's Quake 2 maps, drawn here from the name a map gives each surface
// 5.8.5 (the user: "Can you create some textures for the bsps"). Our own, made in code: nothing of id's, no files.
// Each tiles seamlessly (its noise repeats on the square). A name we know gets its own material (Grind's mine rock,
// girders, grates and lights; amap3's woods, stone, metal and windows); others by words in the name; the rest, none
// (q2level's standIn). Light is the map's own lightmap, so these sit in the middle: not too dark, not too bright.
#pragma once
#include <cstdint>
#include <cmath>
#include <string>
#include <algorithm>
#include <initializer_list>
#include <cstdlib>

namespace q2tex {

static inline float fr(uint32_t h) { h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; h ^= h >> 16; return (h & 0xffffff) / 16777216.0f; }
static inline float hash2(int x, int y, uint32_t s) { return fr((uint32_t)x * 73856093u ^ (uint32_t)y * 19349663u ^ s * 83492791u); }
static inline float smooth(float t) { return t * t * (3 - 2 * t); }
static inline float mixf(float a, float b, float t) { return a + (b - a) * t; }
static inline float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static inline int wrap(int i, int p) { return ((i % p) + p) % p; }

// value noise that repeats every p cells (u, v in cells)
[[maybe_unused]] static float vnoise(float u, float v, int p, uint32_t s) {
    int x0 = (int)floorf(u), y0 = (int)floorf(v); float fx = smooth(u - x0), fy = smooth(v - y0);
    float a = hash2(wrap(x0, p), wrap(y0, p), s), b = hash2(wrap(x0 + 1, p), wrap(y0, p), s), c = hash2(wrap(x0, p), wrap(y0 + 1, p), s), d = hash2(wrap(x0 + 1, p), wrap(y0 + 1, p), s);
    return mixf(mixf(a, b, fx), mixf(c, d, fx), fy);
}
// fractal noise on the unit square (u, v in 0..1), repeating; f the first octave's cells across (fx, fy apart to stretch it)
// stretched fbm that repeats in both directions (its own lattice periods)
static float fbm2(float u, float v, int fx, int fy, int oct, uint32_t s) {
    float sum = 0, amp = 0.5f, tot = 0;
    for (int o = 0; o < oct; o++) { int px = fx << o, py = fy << o;
        float uu = u * px, vv = v * py; int x0 = (int)floorf(uu), y0 = (int)floorf(vv); float ax = smooth(uu - x0), ay = smooth(vv - y0); uint32_t so = s + o * 101;
        float a = hash2(wrap(x0, px), wrap(y0, py), so), b = hash2(wrap(x0 + 1, px), wrap(y0, py), so), c = hash2(wrap(x0, px), wrap(y0 + 1, py), so), d = hash2(wrap(x0 + 1, px), wrap(y0 + 1, py), so);
        sum += amp * mixf(mixf(a, b, ax), mixf(c, d, ax), ay); tot += amp; amp *= 0.5f; }
    return sum / tot;
}
// cells (n x n, repeating): distance to the nearest and second nearest point, and the nearest's id
static void cells(float u, float v, int n, uint32_t s, float& f1, float& f2, uint32_t& id) {
    float x = u * n, y = v * n; int cx = (int)floorf(x), cy = (int)floorf(y); f1 = f2 = 9; id = 0;
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { int gx = cx + i, gy = cy + j, wx = wrap(gx, n), wy = wrap(gy, n);
        float px = gx + hash2(wx, wy, s), py = gy + hash2(wx, wy, s + 7); float d = sqrtf((px - x) * (px - x) + (py - y) * (py - y));
        if (d < f1) { f2 = f1; f1 = d; id = (uint32_t)(wx * 131 + wy); } else if (d < f2) f2 = d; }
}

static inline float fbm(float u, float v, int fx, int fy, int oct, uint32_t s) { return fbm2(u, v, fx, fy, oct, s); }

struct C3 { float r, g, b; };
static inline C3 operator*(C3 a, float k) { return { a.r * k, a.g * k, a.b * k }; }
static inline C3 operator+(C3 a, C3 b) { return { a.r + b.r, a.g + b.g, a.b + b.b }; }
static inline C3 mixc(C3 a, C3 b, float t) { return { mixf(a.r, b.r, t), mixf(a.g, b.g, t), mixf(a.b, b.b, t) }; }
static inline C3 hex(uint32_t h) { return { ((h >> 16) & 255) / 255.0f, ((h >> 8) & 255) / 255.0f, (h & 255) / 255.0f }; }

// a bevel along a seam: +1 on the lit side (top, left), -1 in shadow, 0 away; w its width in texels
static inline float bevel(int d, int w) { return d < 0 || d >= 2 * w ? 0.0f : d < w ? 1.0f : -1.0f; }

// rust and grime over metal: patches from noise, runs of dirt down
static C3 weather(C3 c, float u, float v, uint32_t s, float rust, float grime) {
    float r = fbm(u, v, 4, 4, 5, s + 900), streak = fbm2(u, v, 16, 2, 3, s + 950);
    float rk = clamp01((r - (1 - rust)) * 5); C3 rc = mixc(hex(0x6b3a1e), hex(0x9a5a2a), fbm(u, v, 16, 16, 2, s + 970));
    c = mixc(c, rc, rk * 0.85f);
    return c * (1 - grime * (0.6f * streak + 0.4f * r) * 0.5f);
}

enum Kind { K_NONE, K_CLAD, K_ROCK, K_GIRDER, K_GRATE, K_TREAD, K_CONCRETE, K_CEIL, K_TECH, K_STATION, K_LIGHT, K_VENT, K_PLATFORM, K_BUTTON, K_PLATE, K_WOOD, K_STONE, K_WINDOW, K_WATER, K_SKY };
struct Mat { Kind k; C3 a, b; float p; };   // two colours and one number, each kind's own use

// the names Grind and amap3 use, then words for other maps
static bool hill = false;   // 6.4 the place under the hills (complex.h): an iron one. The same map in the gauntlet keeps its woods
static Mat matFor(const std::string& n) {
    auto has = [&](const char* w) { return n.find(w) != std::string::npos; };
    if (hill) {
        if (has("wood02")) return { K_PLATE, hex(0x5b4a3c), hex(0x86705a), 1.0f }; if (has("wood05")) return { K_PLATE, hex(0x3f3a35), hex(0x6a5a4a), 1.0f }; if (has("wood06")) return { K_TREAD, hex(0x3b3a39), hex(0x6a6058), 0 };
        if (has("wood08")) return { K_CEIL, hex(0x3a3d3f), hex(0x595e60), 0 }; if (has("_dk")) return { K_GRATE, hex(0x4a3a2c), hex(0x0c0a09), 0 }; if (has("wood")) return { K_PLATE, hex(0x4a4f50), hex(0x70685c), 1.0f }; if (has("stone") || has("brick") || has("brk")) return { K_GIRDER, hex(0x35322f), hex(0x5a5148), 0 }; if (has("panel")) return { K_TECH, hex(0x3c443f), hex(0x6b5a40), 0 }; }
    // Grind (mine and base): the rock walls, one each, so neighbouring faces differ
    if (has("mine02")) return { K_ROCK, hex(0x5a4a3c), hex(0x8f7a62), 0.0f };
    if (has("mine05_1")) return { K_ROCK, hex(0x4e4740), hex(0x847a6c), 1.0f };
    if (has("mine05_2")) return { K_ROCK, hex(0x55473a), hex(0x8a7558), 2.0f };
    if (has("mine07_3")) return { K_ROCK, hex(0x4a4238), hex(0x7c6e5c), 3.0f };
    if (has("mine07_4")) return { K_ROCK, hex(0x584c40), hex(0x958470), 4.0f };
    if (has("mine08")) return { K_ROCK, hex(0x45403a), hex(0x77706a), 5.0f };
    if (has("mine13")) return { K_ROCK, hex(0x5c4636), hex(0x93705a), 6.0f };
    if (has("support") || has("supprt")) return { K_GIRDER, hex(0x4b5156), hex(0x6f7880), has("wsupprt") ? 1.0f : 0.0f };
    if (has("grate")) return { K_GRATE, hex(0x55595c), hex(0x0c0d0e), 0 };
    if (has("floor")) return { K_TREAD, hex(0x5e6266), hex(0x8a9096), 0 };
    if (has("flat")) return { K_CONCRETE, hex(0x6e6a64), hex(0x8a857c), 0 };
    if (has("ceil")) return { K_CEIL, hex(0x6a6e70), hex(0x8c9296), 0 };
    if (has("panel")) return { K_CLAD, hex(0x8a8478), hex(0xa29c90), 0 };   // (5.8.5 the user: "The computer terminal texture is in amap3 is out of place": a wall's panelling, not a machine)
    if (has("grnx")) return { K_TECH, hex(0x4c5a52), hex(0x6f8378), 0 };
    if (has("station")) return { K_STATION, hex(0x3f4a50), hex(0x5c6c74), 0 };
    if (has("laserbut") || has("button")) return { K_BUTTON, hex(0x4a4e52), n.back() == '0' || n.back() == '2' ? hex(0xd02818) : hex(0x28c040), 0 };
    if (has("redlt")) return { K_LIGHT, hex(0x3a3a3c), hex(0xff5030), 0 };
    if (has("reflt") || has("light") || has("lite") || has("lamp")) return { K_LIGHT, hex(0x3a3a3c), hex(0xfff0c8), 1.0f };
    if (has("arvnt") || has("vent") || has("vnt")) return { K_VENT, hex(0x585e62), hex(0x15171a), 0 };
    if (has("wplat") || has("plat")) return { K_PLATFORM, hex(0x5c6064), hex(0xe0b020), 0 };
    if (has("wswall") || has("wall") || has("metal") || has("met") || has("steel")) return { K_PLATE, has("wswall") ? hex(0x5a6066) : has("wall1") ? hex(0x6a6258) : hex(0x5c646c), hex(0x7c868e), has("metal") ? 1.0f : 0.0f };
    // amap3 (MAPGEN): the woods, light to dark
    if (has("wood02")) return { K_WOOD, hex(0x9a7448), hex(0xc49c68), 0 };
    if (has("wood05")) return { K_WOOD, hex(0x7a5232), hex(0xa47448), 1 };
    if (has("wood06")) return { K_WOOD, hex(0x7c4030), hex(0xa25c44), 2 };
    if (has("wood08")) return { K_WOOD, hex(0x6c665c), hex(0x948c7e), 3 };
    if (has("wood10_dk") || has("_dk")) return { K_WOOD, hex(0x3e2a1c), hex(0x5c4230), 4 };
    if (has("wood")) return { K_WOOD, hex(0x7a5634), hex(0xa27a4e), 5 };
    if (has("stone") || has("brick") || has("brk")) return { K_STONE, hex(0x6c665e), hex(0x958d80), has("brick") || has("brk") ? 1.0f : 0.0f };
    if (has("rock") || has("cliff") || has("dirt")) return { K_ROCK, hex(0x55493c), hex(0x8a7a66), 7.0f };
    if (has("wndow") || has("window")) return { K_WINDOW, hex(0x2e3236), hex(0x6c8aa0), has("windowc") ? 2.0f : has("wndow") ? 1.0f : 0.0f };
    if (has("wter") || has("water") || has("bluwtr")) return { K_WATER, hex(0x14384e), hex(0x3a7890), 0 };
    if (has("sky")) return { K_SKY, hex(0x5a7090), hex(0xc8d0d8), 0 };
    return { K_NONE, {}, {}, 0 };
}

static C3 pixel(const Mat& m, int x, int y, int TW, uint32_t s) {
    const float u = (x + 0.5f) / TW, v = (y + 0.5f) / TW;
    switch (m.k) {
    case K_CLAD: {   // wall panelling: tall panels, each in a raised frame, painted; scuffed low down
        const int PW = 32, PH = 64; int gx = wrap(x, PW), gy = wrap(y, PH); C3 c = mixc(m.a, m.b, 0.4f + 0.3f * fbm(u, v, 4, 4, 4, s)) * (0.96f + 0.06f * hash2(x / PW, y / PH, s));
        if (gx < 1 || gy < 1) c = c * 0.62f; else if (gx < 2 || gy < 2) c = c * 1.12f;   // (the joint, then the frame's lit edge)
        else if (gx >= 5 && gx < PW - 4 && gy >= 6 && gy < PH - 5) { int ix = gx - 5, iy = gy - 6, iw = PW - 9, ih = PH - 11; c = c * (ix == 0 || iy == 0 ? 0.8f : ix == iw - 1 || iy == ih - 1 ? 1.12f : 0.97f); }   // (the sunk field, shadowed at its top and left)
        else if (gx == PW - 1 || gy == PH - 1) c = c * 0.85f;
        c = c * (1 - 0.07f * clamp01((fbm(u, v, 8, 8, 4, s + 30) - 0.5f) * 3));
        return c * (0.97f + 0.05f * hash2(x, y, s + 2)); }
    case K_ROCK: {   // rock face: big masses, strata, fine grain, a few wavering cracks; lit from above by its own slope
        auto warp = [&](float uu, float vv, float& wu, float& wv) { wu = uu + 0.06f * (fbm(uu, vv, 4, 4, 3, s + 11) - 0.5f); wv = vv + 0.06f * (fbm(uu, vv, 4, 4, 3, s + 13) - 0.5f); };
        auto ht = [&](float uu, float vv) { float wu, wv; warp(uu, vv, wu, wv); float f1, f2; uint32_t id; cells(wu, wv, 3, s + 31, f1, f2, id);
            float ridge = clamp01((f2 - f1) * 3.0f); return 0.5f * fbm(wu, wv, 3, 3, 6, s) + 0.22f * fbm2(wu, wv, 2, 6, 4, s + 50) + 0.28f * ridge; };
        const float e = 1.0f / TW; float h = ht(u, v), dx = ht(u + e, v) - ht(u - e, v), dy = ht(u, v + e) - ht(u, v - e);
        float wu, wv; warp(u, v, wu, wv); float f1, f2; uint32_t id; cells(wu, wv, 3, s + 31, f1, f2, id);
        float crackOn = clamp01((fbm(u, v, 4, 4, 3, s + 21) - 0.45f) * 4), crack = 1 - (1 - clamp01((f2 - f1) * 22)) * crackOn;
        C3 c = mixc(m.a, m.b, clamp01(h * 1.35f - 0.2f)); c = c * (0.92f + 0.14f * hash2((int)id, 3, s));
        float strata = 0.5f + 0.5f * sinf((wv * 9.0f + fbm(u, v, 2, 2, 3, s + 70) * 3.0f) * 6.28318f); c = c * (0.93f + 0.1f * strata);
        float lit = 1.0f - (dx * 0.5f + dy * 1.0f) * 7.0f; c = c * std::max(0.55f, std::min(1.35f, lit));
        c = c * (0.55f + 0.45f * crack) * (0.9f + 0.18f * hash2(x, y, s + 3));
        return c; }
    case K_GIRDER: {   // a steel beam up the middle, its flanges bevelled and riveted; steel plate either side
        const int fw = TW / 8; const int l = TW / 4, r = TW - TW / 4; C3 c = m.a * (0.85f + 0.3f * fbm(u, v, 8, 8, 4, s));
        int dl = x - l, dr = r - 1 - x; bool beam = x >= l && x < r, flange = beam && (dl < fw || dr < fw);
        if (beam) c = m.b * (0.9f + 0.2f * fbm(u, v, 8, 8, 3, s + 5));
        if (flange) c = c * 1.1f;
        float bv = 0; if (beam) { bv += bevel(dl, 2) * 0.25f; bv -= (dr < 2 ? 0.3f : 0.0f); if (dl == fw || dl == fw + 1) bv -= 0.25f; if (dr == fw || dr == fw + 1) bv += 0.2f; } else if (x == l - 1 || x == l - 2) bv -= 0.35f;
        c = c * (1 + bv);
        if (flange) { int cx = dl < fw ? l + fw / 2 : r - fw / 2, ry = wrap(y, 16) - 8; float d = sqrtf((float)((x - cx) * (x - cx) + ry * ry)); if (d < 3) c = c * (1.25f - 0.15f * (x - cx + ry) / 3.0f); else if (d < 4) c = c * 0.7f; }
        if (m.p > 0 && !beam) { int ry = wrap(y, 32); if (ry < 2) c = c * 0.6f; else if (ry < 4) c = c * 1.15f; }
        return weather(c, u, v, s, 0.32f, 0.45f); }
    case K_GRATE: {   // bars both ways, dark below, the bars bevelled
        const int P = 16, w = 4; int gx = wrap(x, P), gy = wrap(y, P); bool bx = gx < w, by = gy < w;
        if (!bx && !by) { C3 deep = m.b * (0.6f + 0.8f * fbm(u, v, 4, 4, 3, s)); return deep; }
        C3 c = m.a * (0.9f + 0.2f * fbm(u, v, 16, 16, 3, s)); float b = bx && !by ? (gx == 0 ? 0.25f : gx == w - 1 ? -0.3f : 0) : by && !bx ? (gy == 0 ? 0.25f : gy == w - 1 ? -0.3f : 0) : 0.1f;
        return weather(c * (1 + b), u, v, s, 0.25f, 0.4f); }
    case K_TREAD: {   // diamond tread plate in 64-texel plates
        C3 c = m.a * (0.9f + 0.2f * fbm(u, v, 8, 8, 4, s)); const int P = 16; int gx = wrap(x, P), gy = wrap(y, P); int row = (y / P) & 1;
        float ax = (float)(gx - P / 2), ay = (float)(gy - P / 2); float d = row ? fabsf(ax + ay) : fabsf(ax - ay);
        if (d < 1.6f && fabsf(ax) < 5 && fabsf(ay) < 5) c = c * (ax + ay < 0 ? 1.35f : 0.8f);
        int px = wrap(x, 64), py = wrap(y, 64); if (px < 2 || py < 2) c = c * 0.55f; else if (px < 4 || py < 4) c = c * 1.12f;
        return weather(c, u, v, s, 0.18f, 0.6f); }
    case K_CONCRETE: {   // poured concrete: speckle, stains, faint shutter lines
        float n = fbm(u, v, 4, 4, 6, s), sp = hash2(x, y, s + 9); C3 c = mixc(m.a, m.b, n);
        c = c * (0.92f + 0.12f * sp) * (sp > 0.97f ? 0.75f : 1.0f); int ly = wrap(y, 32); if (ly == 0) c = c * 0.82f; else if (ly == 1) c = c * 1.06f;
        c = c * (1 - 0.25f * clamp01((fbm(u, v, 2, 2, 4, s + 40) - 0.55f) * 4));
        return c; }
    case K_CEIL: {   // ceiling panels, 32 across, bevelled; every fourth a vent
        int gx = wrap(x, 32), gy = wrap(y, 32), tx = x / 32, ty = y / 32; C3 c = mixc(m.a, m.b, 0.4f + 0.3f * fbm(u, v, 8, 8, 3, s)) * (0.94f + 0.1f * hash2(tx, ty, s));
        float b = (gx < 1 || gy < 1) ? 0.3f : (gx > 30 || gy > 30) ? -0.35f : 0; c = c * (1 + b);
        if (((tx + ty * 2) & 3) == 1 && gx > 6 && gx < 26 && gy > 6 && gy < 26) { if (wrap(gy, 4) < 2) c = c * 0.35f; }
        return weather(c, u, v, s, 0.05f, 0.35f); }
    case K_TECH: case K_STATION: {   // panels of a machine: seams, screws, a strip of lights and a readout
        C3 c = mixc(m.a, m.b, 0.35f + 0.4f * fbm(u, v, 8, 8, 3, s)); int gy = wrap(y, 64), gx = wrap(x, 64);
        float b = (gy < 2 || gx < 2) ? -0.45f : (gy < 3 || gx < 3) ? 0.25f : 0; c = c * (1 + b);
        if ((gx == 6 || gx == 58) && (gy == 6 || gy == 58)) c = c * 1.5f;
        if (m.k == K_STATION || m.p > 0) { if (gy > 14 && gy < 34 && gx > 10 && gx < 54) { C3 scr = hex(m.k == K_STATION ? 0x1c4a3a : 0x1a3048); float line = wrap(y, 3) == 0 ? 0.7f : 1.0f; float glow = 0.6f + 0.8f * fbm2(u, v, 4, 16, 2, s + 77); c = scr * (line * glow); if (gx == 11 || gy == 15) c = c * 0.5f; } }
        if (gy > 44 && gy < 50) { int k = (gx - 8) / 8; if (gx >= 8 && gx < 56 && wrap(gx - 8, 8) < 4) { C3 led = hash2(k, x / 64 + 7 * (y / 64), s) < 0.5f ? hex(0xff3020) : hash2(k, 3, s) < 0.6f ? hex(0x30ff60) : hex(0xffc020); c = led * 1.6f; } }
        return weather(c, u, v, s, 0.06f, 0.35f); }
    case K_LIGHT: {   // a fitting: a dark frame round a bright lens
        int gx = wrap(x, 64), gy = wrap(y, 64); float dx = fabsf(gx - 31.5f) / 32, dy = fabsf(gy - 31.5f) / 32; float d = std::max(dx, dy);
        if (d < 0.7f) { float k = 1.15f - 0.35f * d; return m.b * k * (0.95f + 0.05f * hash2(x, y, s)); }
        C3 c = m.a * (0.9f + 0.2f * fbm(u, v, 8, 8, 3, s)); if (d < 0.78f) c = c * 0.5f; else if (d > 0.94f) c = c * 1.2f; return c; }
    case K_VENT: {   // slats across, a shadow under each
        C3 c = m.a * (0.9f + 0.15f * fbm(u, v, 8, 8, 3, s)); int gx = wrap(x, 64), gy = wrap(y, 8);
        if (gx < 4 || gx > 59) return weather(c * (gx < 2 ? 1.2f : gx > 61 ? 0.6f : 1.0f), u, v, s, 0.2f, 0.4f);
        C3 r = gy < 3 ? c * (1.15f - 0.05f * gy) : gy < 5 ? m.b : c * 0.7f; return weather(r, u, v, s, 0.2f, 0.5f); }
    case K_PLATFORM: {   // a lift's deck: tread plate with hazard stripes round its edge
        Mat t = { K_TREAD, m.a, m.a, 0 }; C3 c = pixel(t, x, y, TW, s); int e = std::min(std::min(x, y), std::min(TW - 1 - x, TW - 1 - y));
        if (e < 12) { bool yel = wrap(x + y, 16) < 8; c = (yel ? m.b : hex(0x1a1a1a)) * (0.85f + 0.2f * fbm(u, v, 16, 16, 3, s)); if (e < 2) c = c * 0.6f; c = weather(c, u, v, s, 0.1f, 0.5f); }
        return c; }
    case K_BUTTON: {   // a plate with a round button
        C3 c = m.a * (0.9f + 0.2f * fbm(u, v, 8, 8, 3, s)); int gx = wrap(x, 64), gy = wrap(y, 64); float d = sqrtf((gx - 31.5f) * (gx - 31.5f) + (gy - 31.5f) * (gy - 31.5f));
        if (d < 18) { float k = 1.2f - 0.6f * ((gx - 31.5f) + (gy - 31.5f)) / 36.0f; return m.b * k; }
        if (d < 22) return c * (((gx - 31.5f) + (gy - 31.5f)) > 0 ? 1.3f : 0.55f);
        if (gx < 2 || gy < 2) c = c * 1.25f; else if (gx > 61 || gy > 61) c = c * 0.6f; return c; }
    case K_PLATE: {   // riveted steel sheets, 64 square, bevelled, a row of rivets in from each edge
        C3 c = mixc(m.a, m.b, 0.3f + 0.4f * fbm(u, v, 4, 4, 4, s)); int gx = wrap(x, 64), gy = wrap(y, 64), sx = x / 64, sy = y / 64; c = c * (0.93f + 0.12f * hash2(sx, sy, s));
        float b = (gx < 2 || gy < 2) ? 0.28f : (gx > 61 || gy > 61) ? -0.4f : 0; c = c * (1 + b);
        for (int k = 0; k < 4; k++) { int lx = k == 0 ? 6 : k == 1 ? 57 : gx, ly = k == 2 ? 6 : k == 3 ? 57 : gy; if (k < 2) ly = 6 + 13 * (int)floorf((gy - 6) / 13.0f + 0.5f); else lx = 6 + 13 * (int)floorf((gx - 6) / 13.0f + 0.5f);
            if (lx < 6 || lx > 57 || ly < 6 || ly > 57) continue;
            float rx = (float)(gx - lx), ry = (float)(gy - ly), d2 = rx * rx + ry * ry;
            if (d2 <= 4.5f) { c = c * (1.2f - 0.18f * (rx + ry)); break; } if (d2 <= 7.5f && rx + ry > 0) { c = c * 0.72f; break; } }
        return weather(c, u, v, s, m.p > 0 ? 0.3f : 0.15f, 0.45f); }
    case K_WOOD: {   // planks across, 16 high, each its own shade and offset; grain along, knots, the seams dark, a nail at each end
        const int H = 16; int row = y / H, gy = wrap(y, H); float off = hash2(row, 1, s) * 4.0f; uint32_t rs = s + row * 17;
        float grain = fbm2(u + off, v, 2, 32, 4, rs); float rings = 0.5f + 0.5f * sinf((v * TW / H * 3.0f + grain * 6.0f + fbm2(u + off, v, 4, 8, 3, rs + 3) * 8.0f) * 6.28318f);
        C3 c = mixc(m.a, m.b, clamp01(0.1f + 0.6f * grain + 0.35f * rings)); c = c * (0.86f + 0.28f * hash2(row, 2, s)) * (0.9f + 0.12f * fbm2(u + off, v, 1, 64, 2, rs + 9));
        float kx = hash2(row, 5, s), kd = sqrtf(((u - kx) * TW) * ((u - kx) * TW) * 0.25f + (gy - 8.0f) * (gy - 8.0f)); if (hash2(row, 6, s) < 0.4f && kd < 4) c = c * (0.55f + 0.1f * kd);
        int jx = wrap(x + (int)(hash2(row, 8, s) * TW), TW / 2 * (1 + (int)(hash2(row, 9, s) * 2)));
        if (gy == 0) c = c * 0.4f; else if (gy == 1) c = c * 0.8f; else if (gy == H - 1) c = c * 0.75f;
        if (jx == 0) c = c * 0.45f; else if ((jx == 3 || jx == TW - 4) && (gy == 4 || gy == 11)) c = hex(0x3a3634);
        if (m.p == 3) c = c * (0.85f + 0.2f * fbm(u, v, 8, 8, 3, s + 60));
        return c * (0.94f + 0.08f * hash2(x, y, s)); }
    case K_STONE: {   // blocks in courses (bricks smaller), mortar between, each block its own rock
        const int H = m.p > 0 ? 16 : 32, W = m.p > 0 ? 32 : 64; int row = y / H, gy = wrap(y, H), ox = (row & 1) * W / 2, gx = wrap(x + ox, W), bx = (x + ox) / W;
        float n = fbm(u, v, 8, 8, 5, s); C3 c = mixc(m.a, m.b, n) * (0.85f + 0.3f * hash2(bx, row, s));
        int e = std::min(std::min(gx, gy), std::min(W - 1 - gx, H - 1 - gy)); if (e < 2) return hex(0x4a4640) * (0.8f + 0.3f * hash2(x, y, s + 4));
        if (e < 3) c = c * (gx < 3 || gy < 3 ? 1.15f : 0.75f);
        c = c * (0.9f + 0.15f * hash2(x, y, s + 5)); return c; }
    case K_WINDOW: {   // a frame, glazing bars, and glass with a sky in it
        int gx = wrap(x, 64), gy = wrap(y, 64); bool frame = gx < 5 || gy < 5 || gx > 58 || gy > 58, bar = (m.p != 2) && (abs(gx - 31) < 2 || abs(gy - 31) < 2);
        if (m.p == 1 && !frame) bar = bar || wrap(gx, 16) < 2;
        if (frame || bar) { C3 c = m.a * (0.9f + 0.2f * fbm(u, v, 8, 8, 2, s)); return c * ((gx < 2 || gy < 2) ? 1.3f : 1.0f); }
        float sky = 1 - gy / 64.0f; C3 c = mixc(m.b, hex(0xb8ccd8), sky * 0.6f) * (0.9f + 0.15f * fbm(u, v, 4, 4, 3, s)); if (wrap(gx + gy, 32) < 3) c = c * 1.25f; return c; }
    case K_WATER: { float wu = u + 0.05f * (fbm(u, v, 4, 4, 3, s + 1) - 0.5f), wv = v + 0.05f * (fbm(u, v, 4, 4, 3, s + 2) - 0.5f); float n = fbm(u, v, 4, 4, 5, s); float f1, f2; uint32_t id; cells(wu, wv, 5, s + 5, f1, f2, id); float caus = clamp01(1 - (f2 - f1) * 6); return mixc(m.a, m.b, n) + hex(0x2a5a6a) * (caus * caus * caus * 0.45f); }
    case K_SKY: { float n = fbm(u, v, 3, 3, 6, s); return mixc(m.a, m.b, clamp01((n - 0.35f) * 2)); }
    default: return { 0.5f, 0.5f, 0.5f };
    }
}

// 5.8.5 the materials by name, for tools/texturize (the user: "Can i have an offline builder so that i can texturize
// built bsps"): give a map's texture one of these names and the game draws it so. Each name finds its own entry in matFor
struct Named { const char* name; const char* what; };
static const Named CATALOGUE[] = {
    { "fcf/mine02", "rock, sandy" }, { "fcf/mine05_1", "rock, grey" }, { "fcf/mine05_2", "rock, ochre" }, { "fcf/mine07_3", "rock, dark" },
    { "fcf/mine07_4", "rock, pale" }, { "fcf/mine08", "rock, slate" }, { "fcf/mine13", "rock, red" }, { "fcf/rock", "rock, brown" },
    { "fcf/stone", "stone blocks" }, { "fcf/brick", "bricks" }, { "fcf/flat", "concrete" }, { "fcf/floor", "steel tread plate" },
    { "fcf/grate", "steel grating" }, { "fcf/plat", "lift deck, hazard stripes" }, { "fcf/ceil", "ceiling panels" },
    { "fcf/support", "steel girder" }, { "fcf/wsupprt", "steel girder, banded" }, { "fcf/wswall", "steel wall plates" },
    { "fcf/wall1", "steel wall plates, warm" }, { "fcf/metal", "riveted plate, rusty" }, { "fcf/grnx", "machine panels" },
    { "fcf/panel", "wall panelling, painted" }, { "fcf/station", "control station" }, { "fcf/vent", "vent slats" },
    { "fcf/button0", "button, red" }, { "fcf/button1", "button, green" }, { "fcf/light", "light, white" }, { "fcf/redlt", "light, red" },
    { "fcf/wood02", "wood, light" }, { "fcf/wood05", "wood, medium" }, { "fcf/wood06", "wood, red" }, { "fcf/wood08", "wood, weathered grey" },
    { "fcf/wood10_dk", "wood, dark" }, { "fcf/wood", "wood, plain" }, { "fcf/window1", "window, four panes" },
    { "fcf/wndow", "window, many panes" }, { "fcf/windowc", "window, one pane" }, { "fcf/water", "water" }, { "fcf/sky", "sky" },
};
static const int NCATALOGUE = (int)(sizeof(CATALOGUE) / sizeof(CATALOGUE[0]));

// fill dst (TW x TW RGBA) for this name; false if it's not one we draw. worldW: how many map units it spans
static bool make(const std::string& name, uint8_t* dst, int TW, int& worldW) {
    std::string n = name; for (auto& c : n) c = (char)tolower((unsigned char)c);
    if (n.find("clip") != std::string::npos || n.find("origin") != std::string::npos || n.find("trigger") != std::string::npos || n.find("hint") != std::string::npos || n.find("skip") != std::string::npos) return false;
    Mat m = matFor(n); if (m.k == K_NONE) return false;
    uint32_t s = 2166136261u; for (char c : n) s = (s ^ (uint8_t)c) * 16777619u;
    worldW = (m.k == K_ROCK || m.k == K_CONCRETE || m.k == K_STONE || m.k == K_SKY || m.k == K_WATER) ? 128 : 64;   // (organic ones spread wider: less repeat)
    for (int y = 0; y < TW; y++) for (int x = 0; x < TW; x++) {
        C3 c = pixel(m, x, y, TW, s); uint8_t* p = dst + ((size_t)y * TW + x) * 4;
        p[0] = (uint8_t)(clamp01(c.r) * 255 + 0.5f); p[1] = (uint8_t)(clamp01(c.g) * 255 + 0.5f); p[2] = (uint8_t)(clamp01(c.b) * 255 + 0.5f); p[3] = 255; }
    return true;
}

static inline C3 c3(float r, float g, float b) { return { r, g, b }; }
static inline float clampv(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
// 5.0 a texture's stand-in when there is no Quake 2 to read it from (the gauntlet's maps without one): from the words in
// its name, a floor's tiles, a wall's bricks, metal plates, a crate, rock, sky, lava, water or a light; its colour nudged
// by the name so neighbouring walls differ. Our own, drawn here: nothing of id's
[[maybe_unused]] static void standIn(const std::string& name, uint8_t* dst, int TW) {
    std::string n = name; for (auto& c : n) c = (char)tolower((unsigned char)c); uint32_t h = 2166136261u; for (char c : n) h = (h ^ (uint8_t)c) * 16777619u;
    auto has = [&](std::initializer_list<const char*> ks) { for (const char* k : ks) if (n.find(k) != std::string::npos) return true; return false; };
    int kind = has({ "sky" }) ? 1 : has({ "lava" }) ? 2 : has({ "wter", "water", "slime", "bluwtr" }) ? 3 : has({ "light", "lite", "lt", "lamp" }) ? 4 : has({ "flor", "floor", "flr", "grnd", "grate", "stair", "step" }) ? 5
             : has({ "brk", "brick", "wall", "wslt", "wndw" }) ? 6 : has({ "box", "crate" }) ? 7 : has({ "met", "steel", "pipe", "door", "plate", "tech", "comp" }) ? 8 : has({ "rock", "stone", "cliff", "dirt" }) ? 9 : 0;
    const float hue = (h % 1000) / 1000.0f; C3 base = kind == 1 ? c3(0.25f, 0.35f, 0.55f) : kind == 2 ? c3(0.95f, 0.4f, 0.08f) : kind == 3 ? c3(0.15f, 0.32f, 0.42f) : kind == 4 ? c3(1.0f, 0.95f, 0.8f)
             : kind == 5 ? c3(0.42f, 0.40f, 0.36f) : kind == 6 ? c3(0.48f, 0.36f, 0.28f) : kind == 7 ? c3(0.45f, 0.36f, 0.2f) : kind == 8 ? c3(0.38f, 0.40f, 0.42f) : kind == 9 ? c3(0.4f, 0.37f, 0.32f) : c3(0.46f, 0.45f, 0.43f);
    base = base * (0.85f + 0.3f * hue) + c3(hue - 0.5f, 0.5f - hue, 0) * 0.05f;
    for (int y = 0; y < TW; y++) for (int x = 0; x < TW; x++) {
        uint32_t r = (uint32_t)(x * 73856093u) ^ (uint32_t)(y * 19349663u) ^ h; r = r * 1103515245u + 12345u; float nz = ((r >> 16) & 255) / 255.0f;
        float k = 0.85f + 0.2f * nz, line = 1;
        if (kind == 5) line = (x % 32 < 2 || y % 32 < 2) ? 0.55f : 1;                                                     // tiles
        else if (kind == 6) { int row = y / 16, off = (row & 1) * 16; line = (y % 16 < 2 || (x + off) % 32 < 2) ? 0.6f : 1; }   // bricks
        else if (kind == 8) { line = (x % 64 < 2 || y % 64 < 2) ? 0.55f : ((x % 64 == 6 || x % 64 == 57) && (y % 64 == 6 || y % 64 == 57)) ? 1.5f : 1; }   // plates, rivets
        else if (kind == 7) line = (x < 4 || y < 4 || x > TW - 5 || y > TW - 5 || abs(x - y) < 3 || abs(x + y - TW) < 3) ? 0.6f : 1;   // a crate's frame
        else if (kind == 9) k = 0.7f + 0.5f * nz;
        else if (kind == 2 || kind == 3) k = 0.8f + 0.3f * sinf(x * 0.2f + y * 0.13f) * 0.5f + 0.2f * nz;
        C3 c = base * (k * line); uint8_t* p = dst + ((size_t)y * TW + x) * 4;
        p[0] = (uint8_t)clampv(c.r * 255, 0, 255); p[1] = (uint8_t)clampv(c.g * 255, 0, 255); p[2] = (uint8_t)clampv(c.b * 255, 0, 255); p[3] = 255; }
}

}   // namespace q2tex
