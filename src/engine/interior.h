#pragma once
// interior.h - 4.0 (the user: "high quality building interiors") the interiors built into the game (interior_data.h,
// from assets/interiors/*.glb; docs/INTERIORS.md), read at start-up into world.h's g_interiors, for the town's builder
// to fit into its buildings, and their textures into g_interiorLayers (facades.h puts them in its texture array, after
// the walls'; the world shader's textured material, 9.505 + layer / 100, samples them, so an interior is lit, shadowed,
// ray traced and fogged like everything else). Part of game.cpp, after gltf.h.
#include "../data/interior_data.h"
namespace interior {
static int loaded = 0, failed = 0, layers = 0, tris = 0;   // (tests)
static std::vector<uint8_t> unb64(const char* s) {
    static int8_t T[256]; static bool made = false; if (!made) { memset(T, -1, sizeof T); const char* a = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; for (int i = 0; i < 64; i++) T[(uint8_t)a[i]] = (int8_t)i; made = true; }
    std::vector<uint8_t> o; uint32_t acc = 0; int bits = 0;
    for (; *s; s++) { int v = T[(uint8_t)*s]; if (v < 0) continue; acc = acc << 6 | (uint32_t)v; bits += 6; if (bits >= 8) { bits -= 8; o.push_back((uint8_t)(acc >> bits)); } }
    return o;
}
// an image into a 256 x 256 layer (box-filtered down, or repeated up), its alpha kept (the shader's shine)
static int addLayer(const gltf::Image& im) {
    // (4.1 a picture already made into a layer, by another interior: that one again. Eight interiors share most of theirs)
    static std::unordered_map<uint64_t, int> seen; uint64_t h = 1469598103934665603ull ^ ((uint64_t)im.w << 32 | (uint32_t)im.h);
    for (uint8_t c : im.rgba) { h ^= c; h *= 1099511628211ull; }
    auto it = seen.find(h); if (it != seen.end()) return it->second;
    const int S = 256; std::vector<uint8_t> L((size_t)S * S * 4, 255);
    if (im.w > 0 && im.h > 0) for (int y = 0; y < S; y++) for (int x = 0; x < S; x++) {
        int x0 = x * im.w / S, x1 = std::max(x0 + 1, (x + 1) * im.w / S), y0 = y * im.h / S, y1 = std::max(y0 + 1, (y + 1) * im.h / S); uint32_t a[4] = {}; int n = 0;
        for (int yy = y0; yy < y1 && yy < im.h; yy++) for (int xx = x0; xx < x1 && xx < im.w; xx++) { const uint8_t* p = &im.rgba[((size_t)yy * im.w + xx) * 4]; for (int c = 0; c < 4; c++) a[c] += p[c]; n++; }
        for (int c = 0; c < 4; c++) L[((size_t)y * S + x) * 4 + c] = (uint8_t)(a[c] / std::max(1, n)); }
    g_interiorLayers.push_back(std::move(L)); seen[h] = (int)g_interiorLayers.size() - 1; return (int)g_interiorLayers.size() - 1;
}
static float matOf(int layer) { return 9.505f + layer * 0.01f; }
static void init() {
    static bool done = false; if (done) return; done = true;
    std::map<std::vector<uint8_t>, gltf::Image> seen; gltf::seenPng = &seen;   // (5.8.8 a picture several interiors share is decoded once)
    for (int bI = 0; bI < interior_data::NBLOBS; bI++) {
        gltf::File f; if (!gltf::read(unb64(interior_data::BLOBS[bI].b64), f)) { failed++; fprintf(stderr, "interior %s: %s\n", interior_data::BLOBS[bI].name, f.why.c_str()); continue; }
        InteriorTpl tp; tp.name = interior_data::BLOBS[bI].name; tp.kind = tp.name.substr(0, tp.name.find('_'));
        for (const auto& mk : f.markers) if (mk.name == "fit") { tp.fitW = mk.scale.x; tp.fitH = mk.scale.y; tp.fitD = mk.scale.z; }
        if (tp.fitW <= 0) { tp.fitW = f.hi.x - f.lo.x; tp.fitH = f.hi.y - f.lo.y; tp.fitD = f.hi.z; }
        // each material: a layer if it has a picture; the shell's three by name
        std::vector<float> mat(f.mats.size(), 3.0f); std::vector<int> role(f.mats.size(), 0);   // (role 1 the shell, 2 a lamp's glow: neither placed as it is)
        for (size_t k = 0; k < f.mats.size(); k++) { const gltf::Material& m = f.mats[k];
            if (m.image >= 0 && m.image < (int)f.images.size()) mat[k] = matOf(addLayer(f.images[m.image]));
            if (m.emis.x + m.emis.y + m.emis.z > 0.5f) { mat[k] = 6.0f; role[k] = 2; }
            if (mat[k] > 9 && m.name != "floor" && m.name != "wall" && m.name != "ceiling") g_kit[m.name] = mat[k];
            if (m.name == "floor") { tp.floorMat = mat[k]; role[k] = 1; } else if (m.name == "wall") { tp.wallMat = mat[k]; role[k] = 1; } else if (m.name == "ceiling") { tp.ceilMat = mat[k]; role[k] = 1; } }
        for (const auto& t : f.tris) { if (role[t.mat]) continue; ITri q; for (int c = 0; c < 3; c++) { q.p[c] = t.p[c]; q.n[c] = t.n[c]; } memcpy(q.uv, t.uv, sizeof q.uv); q.mat = mat[t.mat]; q.col = f.mats[t.mat].col; tp.tris.push_back(q); }
        for (const auto& mk : f.markers) if (mk.name.rfind("light", 0) == 0) { tp.lights.push_back(mk.pos); V3 c(1, 0.9f, 0.75f); size_t at = mk.extras.find("colour="); if (at != std::string::npos) sscanf(mk.extras.c_str() + at + 7, "%f %f %f", &c.x, &c.y, &c.z); tp.lightCol.push_back(c); }
        for (const auto& mk : f.markers) { if (mk.name != "door" && mk.name != "switch" && mk.name != "crate" && mk.name != "drum" && mk.name != "bin" && mk.name != "cone") continue;
            IMark m; m.name = mk.name; m.pos = mk.pos; m.scale = mk.scale; m.yaw = 2 * atan2f(mk.q[1], mk.q[3]);   // (its turn about +Y)
            size_t at = mk.extras.find("colour="); if (at != std::string::npos) sscanf(mk.extras.c_str() + at + 7, "%f %f %f", &m.col.x, &m.col.y, &m.col.z);
            tp.marks.push_back(m); }
        tris += (int)tp.tris.size(); g_interiors.push_back(std::move(tp)); loaded++;
    }
    gltf::seenPng = nullptr; layers = (int)g_interiorLayers.size();
}

}   // namespace interior   (its doors and switches at play: game/interior_play.h)
