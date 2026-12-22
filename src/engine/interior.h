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

// ---- 4.1 the interiors at play: their doors swing open as anyone on foot comes to them (away from them) and shut behind,
// solid while shut (a moving set in the triangle collider); a light switch, walked up to, turns its room's lamps off or
// on (scene.h leaves them out of the room's light); their stock is placed by physobj.h. Built again for each world
struct Door { V3 hinge, along; float w = 0.9f, h = 2.1f, t = 0.05f, ang = 0, target = 0, held = 0; V3 col; int dyn = -1; };
struct Switch { V3 p, face; bool armed = true; int zone = -1; };
static std::vector<Door> doors; static std::vector<Switch> switches; static int worldGen = -1, opened = 0, toggles = 0; static Mesh slab, plate; static bool meshes = false;
static World::CTri ctri(V3 a, V3 b, V3 c) { V3 n = norm(cross(b - a, c - a)); World::CTri q; q.a = a; q.b = b; q.c = c; q.n = n; q.y0 = std::min(a.y, std::min(b.y, c.y)); q.y1 = std::max(a.y, std::max(b.y, c.y)); return q; }
static int zoneOf(V3 p) { const std::vector<float>& Z = W.zones; for (size_t i = 0; i + 10 < Z.size(); i += 11) { float dx = p.x - Z[i], dz = p.z - Z[i + 2], lx = dx * Z[i + 7] + dz * Z[i + 8], lz = dx * Z[i + 9] + dz * Z[i + 10];
    if (fabsf(lx) < Z[i + 3] + 0.2f && fabsf(lz) < Z[i + 4] + 0.2f && p.y > Z[i + 5] - 0.5f && p.y < Z[i + 6] + 0.5f) return (int)(i / 11); } return -1; }
static void rebuild() {
    doors.clear(); switches.clear(); opened = toggles = 0; g_zoneOff.assign(W.zones.size() / 11, 0); g_zoneEpoch++;
    const std::vector<float>& D = W.idoors;
    for (size_t i = 0; i + 10 < D.size(); i += 11) { Door d; d.hinge = V3(D[i], D[i + 1], D[i + 2]); d.along = norm(V3(D[i + 3], 0, D[i + 4])); d.w = D[i + 5]; d.h = D[i + 6]; d.t = std::max(0.03f, D[i + 7]); d.col = V3(D[i + 8], D[i + 9], D[i + 10]);
        V3 n(-d.along.z, 0, d.along.x), a = d.hinge + n * (d.t * 0.5f), b = d.hinge - n * (d.t * 0.5f), e = d.along * d.w, u(0, d.h, 0);
        World::CDyn cd; for (V3 o : { a, b }) { cd.tris.push_back(ctri(o, o + e, o + e + u)); cd.tris.push_back(ctri(o, o + e + u, o + u)); }
        cd.off = V3(); cd.lo = V3(std::min(std::min(a.x, b.x), std::min(a.x + e.x, b.x + e.x)), d.hinge.y, std::min(std::min(a.z, b.z), std::min(a.z + e.z, b.z + e.z))) - V3(0.05f, 0, 0.05f);
        cd.hi = V3(std::max(std::max(a.x, b.x), std::max(a.x + e.x, b.x + e.x)), d.hinge.y + d.h, std::max(std::max(a.z, b.z), std::max(a.z + e.z, b.z + e.z))) + V3(0.05f, 0, 0.05f);
        d.dyn = (int)W.ctDyn.size(); W.ctDyn.push_back(cd); doors.push_back(d); }
    const std::vector<float>& S = W.iswitches;
    for (size_t i = 0; i + 4 < S.size(); i += 5) { Switch w; w.p = V3(S[i], S[i + 1], S[i + 2]); w.face = norm(V3(S[i + 3], 0, S[i + 4])); w.zone = zoneOf(w.p); switches.push_back(w); }
}
static void step(float dt) {
    if (W.gen != worldGen) { worldGen = W.gen; rebuild(); }
    for (Door& d : doors) {
        V3 n(-d.along.z, 0, d.along.x), mid = d.hinge + d.along * (d.w * 0.5f); float near = 1e9f, side = 0;
        for (int i = 0; i < NSLOT; i++) { const Fighter& f = fighters[i]; if (!f.on || !f.alive || fabsf(f.pos.y - d.hinge.y) > 1.5f) continue; float dd = flatDist(f.pos, mid); if (dd < near) { near = dd; side = dot(f.pos - mid, n); } }
        if (near < 1.5f) { if (d.target == 0) { d.target = side > 0 ? -1.75f : 1.75f; opened++; if (flatDist(me.pos, mid) < 3) sfx(mid, 180, 0.2f, 0.18f, 0, -60); } d.held = 1.2f; }   // (away from whoever comes)
        else if ((d.held -= dt) <= 0) d.target = 0;
        float sp = 3.2f * dt; d.ang += clampf(d.target - d.ang, -sp, sp);
        if (d.dyn >= 0 && d.dyn < (int)W.ctDyn.size()) W.ctDyn[d.dyn].off = fabsf(d.ang) < 0.3f ? V3() : V3(0, -900, 0);   // (solid while shut)
    }
    for (Switch& w : switches) { if (!me.on || !me.alive) continue; float dd = len(me.pos + V3(0, 1.0f, 0) - w.p);
        if (w.armed && dd < 0.75f) { w.armed = false; toggles++; if (w.zone >= 0 && w.zone < (int)g_zoneOff.size()) { g_zoneOff[w.zone] ^= 1; g_zoneEpoch++; } sfx(w.p, 1800, 0.04f, 0.2f, 2, -400); }
        else if (dd > 1.3f) w.armed = true; }
}
static void draw(Prog& p, bool lit) {
    if (doors.empty() && switches.empty()) return;
    if (!meshes) { MB m; auto box = [&](MB& b, V3 lo, V3 hi, V3 c) { V3 q[8]; for (int i = 0; i < 8; i++) q[i] = V3(i & 1 ? hi.x : lo.x, i & 2 ? hi.y : lo.y, i & 4 ? hi.z : lo.z);
            b.quad(q[2], q[3], q[7], q[6], c, 5); b.quad(q[0], q[4], q[5], q[1], c * 0.6f, 5); b.quad(q[0], q[1], q[3], q[2], c * 0.85f, 5); b.quad(q[4], q[6], q[7], q[5], c * 0.85f, 5); b.quad(q[0], q[2], q[6], q[4], c * 0.75f, 5); b.quad(q[1], q[5], q[7], q[3], c * 0.75f, 5); };
        box(m, V3(0, 0, -0.5f), V3(1, 1, 0.5f), V3(1, 1, 1));   // (the door: 1 x 1 x 1 from its hinge, scaled to it)
        for (float zz : { -0.5f, 0.5f }) box(m, V3(0.86f, 0.47f, zz * 1.6f - 0.25f), V3(0.92f, 0.5f, zz * 1.6f + 0.25f), V3(0.25f, 0.25f, 0.27f));   // (its handles, one each side)
        slab.upload(m, "interior door"); MB s; box(s, V3(-0.04f, -0.06f, 0), V3(0.04f, 0.06f, 0.015f), V3(0.92f, 0.92f, 0.9f)); box(s, V3(-0.012f, -0.022f, 0.012f), V3(0.012f, 0.022f, 0.025f), V3(0.6f, 0.6f, 0.6f)); plate.upload(s, "light switch"); meshes = true; }
    for (const Door& d : doors) { if (flatDist(d.hinge, camPos) > (lit ? 60.0f : 30.0f)) continue;
        float c = cosf(d.ang), sn = sinf(d.ang); V3 al(d.along.x * c - d.along.z * sn, 0, d.along.x * sn + d.along.z * c), n(-al.z, 0, al.x);
        M4 m = ident(); V3 X = al * d.w, Y(0, d.h, 0), Z = n * d.t; m.m[0] = X.x; m.m[1] = X.y; m.m[2] = X.z; m.m[4] = Y.x; m.m[5] = Y.y; m.m[6] = Y.z; m.m[8] = Z.x; m.m[9] = Z.y; m.m[10] = Z.z; m.m[12] = d.hinge.x; m.m[13] = d.hinge.y; m.m[14] = d.hinge.z;
        if (lit) p.v3("uPaint", d.col); p.m4("uModel", m); slab.draw(); }
    for (const Switch& w : switches) { if (flatDist(w.p, camPos) > 30) continue; V3 Z = w.face, X(Z.z, 0, -Z.x);
        M4 m = ident(); m.m[0] = X.x; m.m[2] = X.z; m.m[8] = Z.x; m.m[10] = Z.z; m.m[12] = w.p.x; m.m[13] = w.p.y; m.m[14] = w.p.z; if (lit) p.v3("uPaint", V3(1, 1, 1)); p.m4("uModel", m); plate.draw(); }
}
}   // namespace interior
static void interiorStep(float dt) { interior::step(dt); }
static void interiorDraw(Prog& p, bool lit) { interior::draw(p, lit); }
