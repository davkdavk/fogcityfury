// q2level.h - 3.9.9 (the user: "it would be fun to walk up to a shop and have a mini portal that takes you into a quake 2
// single player level"). A Quake 2 map, read at run time from the player's own Quake 2 (its baseq2 folder: the .pak files,
// or loose files), never shipped with the game: id's maps and textures are theirs. Drawn its own way (its textures
// through the game's palette, its own baked light), solid through the triangle collider (world.h ctris), far under the
// town so nothing of either is seen from the other. A small portal in the first shop takes you there; one behind you
// at the level's start brings you back. The 2023 remaster's maps (QBSP) are not read yet: the original's (IBSP 38) are.
#pragma once
#ifndef FCF_GFX_XSDK
namespace q2 {
static const float S = 1.0f / 32;            // Quake units to metres (a player, 56 units, is 1.75 m)
static const V3 AT(0, -2000, 0);              // where the level is placed: far under the town
static std::string dir, mapName = "base1";   // baseq2's folder (--q2 DIR, or FCF_Q2), the map (--q2map NAME)
static bool tried = false, loaded = false, inside = false; static std::string why = "NOT LOOKED FOR YET";
static int faces = 0, tris = 0, texs = 0, entered = 0, left = 0;   // (tests)
static V3 start; static float startYaw = 0;  // the level's player start, in the world
static Mesh mesh; static gfx::Tex texArr = 0, lmTex = 0; static Prog prog; static bool progMade = false;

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
static bool findDir() {
    if (!dir.empty()) return true;
    if (const char* e = getenv("FCF_Q2")) { dir = e; return true; }
    const char* home = getenv("HOME"); std::string h = home ? home : "";
    const std::string tries[] = { h + "/.steam/steam/steamapps/common/Quake 2/baseq2", h + "/.local/share/Steam/steamapps/common/Quake 2/baseq2",
                                  h + "/.quake2/baseq2", h + "/quake2/baseq2", "C:/Program Files (x86)/Steam/steamapps/common/Quake 2/baseq2", "baseq2" };
    for (const auto& t : tries) { FILE* f = fopen((t + "/pak0.pak").c_str(), "rb"); if (f) { fclose(f); dir = t; return true; } }
    return false;
}

// ---- the map (IBSP 38): its lumps
struct Lump { uint32_t off, len; };
static V3 toWorld(const float* q) { return AT + V3(q[0] * S, q[2] * S, -q[1] * S); }   // (Quake: z up, y left of x)
struct Tex { std::string name; int w = 64, h = 64, layer = 0; };
static bool load() {
    tried = true;
    if (!findDir()) { why = "NO QUAKE 2 FOUND (SET --q2 TO ITS BASEQ2 FOLDER)"; return false; }
    openPaks(); std::vector<uint8_t> b;
    if (!readFile("maps/" + mapName + ".bsp", b)) { why = "NO MAPS/" + mapName + ".BSP IN " + dir; return false; }
    if (b.size() < 160 || memcmp(b.data(), "IBSP", 4) != 0 || le32(b.data() + 4) != 38) { why = memcmp(b.data(), "QBSP", 4) == 0 ? "THE REMASTER'S MAPS ARE NOT READ YET" : "NOT A QUAKE 2 MAP"; return false; }
    Lump L[19]; for (int i = 0; i < 19; i++) { L[i].off = le32(b.data() + 8 + i * 8); L[i].len = le32(b.data() + 12 + i * 8); if ((size_t)L[i].off + L[i].len > b.size()) { why = "A BROKEN MAP"; return false; } }
    const uint8_t* B = b.data();
    auto F = [&](size_t at) { float v; memcpy(&v, B + at, 4); return v; };
    auto U16 = [&](size_t at) { return (uint32_t)B[at] | (uint32_t)B[at + 1] << 8; };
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
        for (int y = 0; y < TW; y++) for (int x = 0; x < TW; x++) { uint8_t* p = dst + ((size_t)y * TW + x) * 4; uint8_t v = ((x / 16 + y / 16) & 1) ? 140 : 90; p[0] = p[1] = p[2] = v; p[3] = 255; }   // (missing: a grey check)
    }
    texs = (int)tx.size();
    // the faces of the world (model 0): each a fan of its edges' corners; its light from the light lump, packed into an atlas
    const uint32_t nV = L[2].len / 12, nE = L[11].len / 4, nSE = L[12].len / 4, nF = L[6].len / 20;
    // its models: 0 the world; the rest doors, lifts and the like (drawn where they stand, not solid: nothing opens them yet)
    std::vector<std::pair<uint32_t, uint32_t>> models; for (uint32_t k = 0; k + 1 <= L[13].len / 48; k++) models.push_back({ le32(B + L[13].off + k * 48 + 40), le32(B + L[13].off + k * 48 + 44) });
    if (models.empty()) models.push_back({ 0, nF });
    const int LW = 1024; std::vector<uint8_t> lm((size_t)LW * LW * 4, 255); int sx = 2, sy = 0, shelf = 0;   // (texel 0,0: white, for faces without light)
    MB m; faces = 0;
    for (size_t mi = 0; mi < models.size(); mi++) for (uint32_t fi = models[mi].first; fi < models[mi].first + models[mi].second && fi < nF; fi++) {
        size_t o = L[6].off + (size_t)fi * 20; uint32_t firstE = le32(B + o + 4), numE = U16(o + 8), ti = U16(o + 10); int32_t lofs; memcpy(&lofs, B + o + 16, 4); uint8_t style0 = B[o + 12];
        if (ti >= (uint32_t)nTi || numE < 3) continue; uint32_t fl = tif[ti];
        if (fl & (0x80 | 0x200)) continue;   // (nodraw, skip)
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
        int ax = 0, ay = 0; bool lit = lofs >= 0 && style0 != 255 && !(fl & (0x4 | 0x8)) && ext[0] > 0 && ext[1] > 0 && ext[0] <= 64 && ext[1] <= 64 && (size_t)L[7].off + lofs + (size_t)ext[0] * ext[1] * 3 <= b.size();
        if (lit) { if (sx + ext[0] + 1 > LW) { sx = 0; sy += shelf + 1; shelf = 0; } if (sy + ext[1] + 1 > LW) lit = false; else { ax = sx; ay = sy; sx += ext[0] + 1; shelf = std::max(shelf, ext[1]); } }
        if (lit) for (int y = 0; y < ext[1]; y++) for (int x = 0; x < ext[0]; x++) { const uint8_t* s = B + L[7].off + lofs + ((size_t)y * ext[0] + x) * 3; uint8_t* d = lm.data() + ((size_t)(ay + y) * LW + ax + x) * 4; d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; d[3] = 255; }
        const Tex& t = tx[tiTex[ti]]; V3 nrm = norm(cross(q[1] - q[0], q[2] - q[0])); float bright = (fl & 0x4) ? 2.0f : (fl & 0x1) ? 1.6f : 1.0f;   // (sky, and light-giving faces: lit, not by the atlas)
        unsigned i0 = (unsigned)m.v.size();
        for (size_t k = 0; k < q.size(); k++) {
            float lu = lit ? (ax + st[k * 2] / 16 - bmin[0] + 0.5f) / LW : 0.5f / LW, lv = lit ? (ay + st[k * 2 + 1] / 16 - bmin[1] + 0.5f) / LW : 0.5f / LW;
            m.add(q[k], nrm, V3(lu, lv, (float)t.layer), st[k * 2] / t.w, st[k * 2 + 1] / t.h, bright); }
        for (size_t k = 1; k + 1 < q.size(); k++) { m.idx.push_back(i0); m.idx.push_back(i0 + (unsigned)k); m.idx.push_back(i0 + (unsigned)k + 1); }
        if (mi == 0 && !(fl & (0x8 | 0x10 | 0x20))) for (size_t k = 1; k + 1 < q.size(); k++) W.addColTri(q[0], q[k], q[k + 1]);   // (solid: not water, nor see-through)
        faces++;
    }
    tris = (int)m.idx.size() / 3;
    if (!tris) { why = "THE MAP HAS NO FACES"; return false; }
    // its start: the first info_player_start (its origin and angle) in the entities' text
    { std::string ent((const char*)B + L[0].off, L[0].len); size_t p = ent.find("info_player_start"); start = AT; startYaw = 0;
      if (p != std::string::npos) { size_t a = ent.rfind('{', p), z = ent.find('}', p); std::string e = ent.substr(a, z - a); float o[3] = {}; float ang = 0;
          size_t q = e.find("\"origin\""); if (q != std::string::npos) sscanf(e.c_str() + e.find('"', q + 8) + 1, "%f %f %f", &o[0], &o[1], &o[2]);
          q = e.find("\"angle\""); if (q != std::string::npos) sscanf(e.c_str() + e.find('"', q + 7) + 1, "%f", &ang);
          start = toWorld(o) + V3(0, -24 * S, 0); float a2 = ang * 3.14159265f / 180; V3 d(cosf(a2), 0, -sinf(a2)); startYaw = atan2f(d.x, d.z); } }   // (the origin is the player's middle, 24 units over his feet)
    if (!g_noGL) {
        mesh.upload(m, "quake 2 level");
        gfx::Sampler sa; sa.linear = true; sa.mips = true; sa.repeat = true; gfx::tex2DArray(texArr, TW, TW, std::max(1, (int)tx.size()), rgba.data(), sa);
        gfx::Sampler sl; sl.linear = true; gfx::tex2D(lmTex, gfx::RGBA8, LW, LW, lm.data(), sl);
    }
    loaded = true; q2Have = true; why = "LOADED " + mapName; return true;
}

// ---- drawn: its texture, times its light (Quake 2 lights at twice: its 128 is full)
static const char* VS = R"(#version 330 core
layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec3 aC; layout(location=3) in vec2 aUV; layout(location=4) in float aM;
uniform mat4 uVP; out vec2 vUV, vLM; out float vL, vB; out vec3 vP;
void main(){ vUV = aUV; vLM = aC.xy; vL = aC.z; vB = aM; vP = aP; gl_Position = uVP*vec4(aP, 1.0); }
)";
static const char* FS = R"(#version 330 core
precision highp float; precision highp sampler2DArray;
uniform sampler2DArray uTex; uniform sampler2D uLm; uniform vec3 uCam; in vec2 vUV, vLM; in float vL, vB; in vec3 vP; out vec4 o;
void main(){ vec3 t = texture(uTex, vec3(vUV, vL)).rgb, l = texture(uLm, vLM).rgb*2.0; if(vB > 1.05) l = vec3(vB*0.6);
  float d = length(vP - uCam); vec3 c = t*l; c = mix(c, vec3(0.02), clamp((d - 60.0)/140.0, 0.0, 1.0)); o = vec4(c, 1.0); }
)";
static void draw(const M4& VP, V3 cam) {
    if (!loaded || g_noGL || cam.y > AT.y + 500) return;
    if (!progMade) { prog = makeProg("q2", VS, "", FS); progMade = true; }
    prog.use(); prog.m4("uVP", VP); prog.v3("uCam", cam); gfx::bind(10, texArr); prog.i1("uTex", 10); gfx::bind(14, lmTex); prog.i1("uLm", 14);
    mesh.draw();
}
// ---- the portals: one in the first shop (inside its door), one behind you at the level's start
static V3 shopPortal() { const float* d = W.shopDoor; return V3(d[0] + d[3] * 2.2f, d[1] + 1.25f, d[2] + d[4] * 2.2f); }
static float shopYaw() { return atan2f(W.shopDoor[3], W.shopDoor[4]); }
static V3 backPortal() { return start + V3(-sinf(startYaw), 0, -cosf(startYaw)) * 2.0f + V3(0, 1.25f, 0); }
static bool shopHas() { return W.shopDoors > 0 && (W.shopDoor[3] != 0 || W.shopDoor[4] != 0); }
static float cool = 0;
static void step(float dt) {
    cool = std::max(0.0f, cool - dt);
    if (!me.on || !me.alive || me.riding || cool > 0) { inside = inside && me.on; return; }
    if (!inside) {
        if (!shopHas() || flatDist(me.pos, shopPortal()) > 0.9f || fabsf(me.pos.y + 1.25f - shopPortal().y) > 1.5f) return;
        if (!tried) load(); if (!loaded) { say(why.c_str(), SAY_INFO, 2.5f); cool = 3; return; }
        me.pos = start; me.yaw = footYaw = startYaw; me.vel = V3(); inside = true; entered++; cool = 1.0f;
        tone(300, 0.5f, 0.5f, 2, 1400); tone(900, 0.6f, 0.35f, 2, -500, 0.1f); say("INTO QUAKE 2", SAY_COOL, 1.5f);
    } else if (flatDist(me.pos, backPortal()) < 0.9f && fabsf(me.pos.y + 1.25f - backPortal().y) < 1.5f) {
        V3 p = shopPortal(); me.pos = V3(p.x - W.shopDoor[3] * 1.4f, W.shopDoor[1], p.z - W.shopDoor[4] * 1.4f); me.yaw = footYaw = shopYaw() + 3.14159265f; me.vel = V3(); inside = false; left++; cool = 1.0f;
        tone(300, 0.5f, 0.5f, 2, 1400); say("BACK TO FOG CITY", SAY_COOL, 1.5f);
    }
}
static bool in(V3 p) { return loaded && p.y < AT.y + 400; }   // (somewhere in the level: the town's ground, water and buildings aren't there)
static bool goNow = false;   // (--q2go, tests: straight in once you're on foot)
// the portals seen: only once a Quake 2 is found (no portal that goes nowhere); the shop's from 60 m, the level's in it
static int avail = -1;
static bool shopShown() { if (avail < 0) avail = findDir() ? 1 : 0; return avail == 1 && shopHas() && me.on && !inside && flatDist(shopPortal(), camPos) < 60; }
static bool backShown() { return inside && loaded; }
static const float PR = 0.9f;   // (their opening's radius: the free roam portal's, a seventh)
static void drawPortals(Prog& p, bool lit) {
    for (int k = 0; k < 2; k++) { if (!(k ? backShown() : shopShown())) continue; if (!portal::built) portal::build();
        V3 at = k ? backPortal() : shopPortal(); float yw = k ? startYaw : shopYaw();
        if (lit) { p.v3("uPaint", V3(0.6f, 0.2f, 0.55f)); p.f1("uChrome", 0.3f); p.f1("uBrake", 0); }
        p.m4("uModel", mul(translate(at), mul(rotY(yw), scale(PR / portal::R_IN, PR / portal::R_IN, PR / portal::R_IN)))); portal::frame.draw(); }
}
static void fx(std::vector<float>& pv, V3 R, V3 U) {
    if (shopShown()) portal::fxRing(pv, R, U, shopPortal(), shopYaw(), PR, true, 0.045f);   // (small: dimmer, or it blooms over the shopfront)
    if (backShown() && len(backPortal() - camPos) > 2.5f) portal::fxRing(pv, R, U, backPortal(), startYaw, PR, true, 0.045f);   // (not when the camera is right at it: it looked through it, all pink)
}
}   // namespace q2
static void q2step(float dt) { if (q2::goNow && me.on && !q2::inside) { q2::goNow = false; if (!q2::tried) q2::load(); if (q2::loaded) { me.pos = q2::start; me.yaw = footYaw = q2::startYaw; me.vel = V3(); q2::inside = true; q2::entered++; q2::cool = 1; } } q2::step(dt); }
static void q2draw(const M4& VP, V3 cam) { q2::draw(VP, cam); }
static void q2drawPortals(Prog& p, bool lit) { q2::drawPortals(p, lit); }
static bool q2fxOn() { return q2::shopShown() || q2::backShown(); }
static void q2fx(std::vector<float>& pv, V3 R, V3 U) { q2::fx(pv, R, U); }
#else
static void q2step(float) {}
static void q2draw(const M4&, V3) {}
static void q2drawPortals(Prog&, bool) {}
static bool q2fxOn() { return false; }
static void q2fx(std::vector<float>&, V3, V3) {}
#endif
