#pragma once
// gltf.h - 4.0 (the user: high quality building interiors) glTF 2.0 binary files (.glb), the industry's format: Blender
// exports it, any polycount, proper materials. Read here with no library: the JSON chunk by a small parser, the binary
// chunk's buffer views and accessors, the meshes' triangles (POSITION, NORMAL, TEXCOORD_0, indices), the materials
// (base colour factor and texture, roughness, emissive), the images (PNG, by modelload.h's decoder), and the node tree
// with each node's transform. A node with no mesh is a marker (an empty in Blender): its name says what it is (door,
// switch, light, crate, zone...), its extras (Blender's custom properties) carry the rest, as text. Part of game.cpp,
// after modelload.h.
#include <map>
namespace gltf {
// ---- JSON: just enough
struct J { enum T { NUL, NUM, STR, ARR, OBJ, BOOL } t = NUL; double n = 0; std::string s; std::vector<J> a; std::vector<std::pair<std::string, J>> o;
    const J& operator[](const char* k) const { static J none; if (t != OBJ) return none; for (auto& kv : o) if (kv.first == k) return kv.second; return none; }
    const J& operator[](size_t i) const { static J none; return t == ARR && i < a.size() ? a[i] : none; }
    const J& operator[](int i) const { return (*this)[(size_t)(i < 0 ? 1u << 30 : i)]; }
    size_t size() const { return t == ARR ? a.size() : 0; } bool has() const { return t != NUL; }
    double num(double d = 0) const { return t == NUM ? n : t == BOOL ? n : d; } int i(int d = -1) const { return t == NUM ? (int)n : d; } };
struct P { const char* p; const char* e; bool bad = false;
    void ws() { while (p < e && (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t')) p++; }
    std::string str() { std::string s; if (p >= e || *p != '"') { bad = true; return s; } p++;
        while (p < e && *p != '"') { if (*p == '\\' && p + 1 < e) { p++; char c = *p; if (c == 'n') s += '\n'; else if (c == 't') s += '\t'; else if (c == 'u' && p + 4 < e) { s += '?'; p += 4; } else s += c; p++; } else s += *p++; }
        if (p < e) p++; else bad = true; return s; }
    J val(int depth = 0) { J v; ws(); if (p >= e || depth > 64) { bad = true; return v; }
        if (*p == '{') { v.t = J::OBJ; p++; ws(); if (p < e && *p == '}') { p++; return v; }
            while (!bad) { ws(); std::string k = str(); ws(); if (p >= e || *p != ':') { bad = true; break; } p++; v.o.push_back({ k, val(depth + 1) }); ws(); if (p < e && *p == ',') { p++; continue; } if (p < e && *p == '}') { p++; break; } bad = true; } }
        else if (*p == '[') { v.t = J::ARR; p++; ws(); if (p < e && *p == ']') { p++; return v; }
            while (!bad) { v.a.push_back(val(depth + 1)); ws(); if (p < e && *p == ',') { p++; continue; } if (p < e && *p == ']') { p++; break; } bad = true; } }
        else if (*p == '"') { v.t = J::STR; v.s = str(); }
        else if (!strncmp(p, "true", 4)) { v.t = J::BOOL; v.n = 1; p += 4; } else if (!strncmp(p, "false", 5)) { v.t = J::BOOL; v.n = 0; p += 5; } else if (!strncmp(p, "null", 4)) { p += 4; }
        else { char* q = nullptr; std::string tmp(p, std::min<size_t>(64, (size_t)(e - p))); v.n = strtod(tmp.c_str(), &q); if (q == tmp.c_str()) { bad = true; return v; } v.t = J::NUM; p += (q - tmp.c_str()); }
        return v; } };

// ---- what a file gives
struct Material { std::string name; V3 col{ 1, 1, 1 }; float alpha = 1, rough = 0.8f, metal = 0; V3 emis; int image = -1; bool blend = false; };
struct Image { int w = 0, h = 0; std::vector<uint8_t> rgba; std::string name; };
struct Tri { V3 p[3], n[3]; float uv[6]; int mat; };
struct Marker { std::string name, extras; V3 pos, scale{ 1, 1, 1 }; float q[4] = { 0, 0, 0, 1 }; };   // (q: x y z w)
struct File { std::vector<Tri> tris; std::vector<Material> mats; std::vector<Image> images; std::vector<Marker> markers; V3 lo{ 1e9f, 1e9f, 1e9f }, hi{ -1e9f, -1e9f, -1e9f }; std::string why; };

struct Mat4 { float m[16]; };   // (column-major, as glTF)
static Mat4 mmul(const Mat4& a, const Mat4& b) { Mat4 r; for (int c = 0; c < 4; c++) for (int rr = 0; rr < 4; rr++) { float s = 0; for (int k = 0; k < 4; k++) s += a.m[k * 4 + rr] * b.m[c * 4 + k]; r.m[c * 4 + rr] = s; } return r; }
static Mat4 trs(const J& nd) {
    Mat4 r = { { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 } };
    if (nd["matrix"].size() == 16) { for (int k = 0; k < 16; k++) r.m[k] = (float)nd["matrix"][k].num(); return r; }
    float t[3] = { 0, 0, 0 }, q[4] = { 0, 0, 0, 1 }, s[3] = { 1, 1, 1 };
    if (nd["translation"].size() == 3) for (int k = 0; k < 3; k++) t[k] = (float)nd["translation"][k].num();
    if (nd["rotation"].size() == 4) for (int k = 0; k < 4; k++) q[k] = (float)nd["rotation"][k].num();
    if (nd["scale"].size() == 3) for (int k = 0; k < 3; k++) s[k] = (float)nd["scale"][k].num();
    float x = q[0], y = q[1], z = q[2], w = q[3];
    float R[9] = { 1 - 2 * (y * y + z * z), 2 * (x * y + z * w), 2 * (x * z - y * w), 2 * (x * y - z * w), 1 - 2 * (x * x + z * z), 2 * (y * z + x * w), 2 * (x * z + y * w), 2 * (y * z - x * w), 1 - 2 * (x * x + y * y) };
    for (int c = 0; c < 3; c++) for (int rr = 0; rr < 3; rr++) r.m[c * 4 + rr] = R[c * 3 + rr] * s[c];
    r.m[12] = t[0]; r.m[13] = t[1]; r.m[14] = t[2]; return r;
}
static V3 xf(const Mat4& m, V3 p) { return V3(m.m[0] * p.x + m.m[4] * p.y + m.m[8] * p.z + m.m[12], m.m[1] * p.x + m.m[5] * p.y + m.m[9] * p.z + m.m[13], m.m[2] * p.x + m.m[6] * p.y + m.m[10] * p.z + m.m[14]); }
static V3 xn(const Mat4& m, V3 n) { V3 r(m.m[0] * n.x + m.m[4] * n.y + m.m[8] * n.z, m.m[1] * n.x + m.m[5] * n.y + m.m[9] * n.z, m.m[2] * n.x + m.m[6] * n.y + m.m[10] * n.z); float l = len(r); return l > 1e-8f ? r * (1 / l) : V3(0, 1, 0); }

static uint32_t rd32(const uint8_t* p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
// 5.8.8 pictures already decoded, by their PNG's own bytes: set while many files that share pictures are read (interior.h:
// 122 pictures, 33 of them different), null otherwise
static std::map<std::vector<uint8_t>, Image>* seenPng = nullptr;
// read a .glb from its bytes (false, f.why: what was wrong)
static bool read(const std::vector<uint8_t>& b, File& f) {
    if (b.size() < 20 || memcmp(b.data(), "glTF", 4) || rd32(b.data() + 4) != 2) { f.why = "not a glTF 2 binary (.glb)"; return false; }
    size_t at = 12; const uint8_t* jsn = nullptr; size_t jl = 0; const uint8_t* bin = nullptr; size_t bl = 0;
    while (at + 8 <= b.size()) { uint32_t cl = rd32(b.data() + at), ct = rd32(b.data() + at + 4); if (at + 8 + cl > b.size()) break;
        if (ct == 0x4E4F534A) { jsn = b.data() + at + 8; jl = cl; } else if (ct == 0x004E4942) { bin = b.data() + at + 8; bl = cl; } at += 8 + ((cl + 3) & ~3u); }
    if (!jsn) { f.why = "no JSON chunk"; return false; }
    P ps{ (const char*)jsn, (const char*)jsn + jl }; J g = ps.val(); if (ps.bad || g.t != J::OBJ) { f.why = "its JSON did not parse"; return false; }
    // an accessor's values as floats (count x comps); false if it isn't readable
    auto acc = [&](int ai, std::vector<float>& out, int& comps) -> bool {
        const J& a = g["accessors"][(size_t)ai]; if (!a.has()) return false; int bv = a["bufferView"].i(); if (bv < 0 || !bin) return false; const J& v = g["bufferViews"][(size_t)bv];
        size_t off = (size_t)v["byteOffset"].num(0) + (size_t)a["byteOffset"].num(0), cnt = (size_t)a["count"].num(0); int ct = a["componentType"].i(); std::string ty = a["type"].s;
        comps = ty == "SCALAR" ? 1 : ty == "VEC2" ? 2 : ty == "VEC3" ? 3 : ty == "VEC4" ? 4 : 0; if (!comps) return false;
        int cs = ct == 5126 || ct == 5125 ? 4 : ct == 5123 || ct == 5122 ? 2 : ct == 5121 || ct == 5120 ? 1 : 0; if (!cs) return false;
        size_t stride = (size_t)v["byteStride"].num(0); if (!stride) stride = (size_t)cs * comps; if (off + (cnt ? (cnt - 1) * stride + (size_t)cs * comps : 0) > bl) return false;
        bool normd = a["normalized"].num(0) != 0; out.resize(cnt * comps);
        for (size_t k = 0; k < cnt; k++) for (int c = 0; c < comps; c++) { const uint8_t* q = bin + off + k * stride + (size_t)c * cs; float x;
            switch (ct) { case 5126: memcpy(&x, q, 4); break; case 5125: x = (float)rd32(q); break; case 5123: x = (float)(q[0] | q[1] << 8); if (normd) x /= 65535.0f; break;
                case 5122: x = (float)(int16_t)(q[0] | q[1] << 8); if (normd) x = std::max(x / 32767.0f, -1.0f); break; case 5121: x = q[0]; if (normd) x /= 255.0f; break; default: x = (float)(int8_t)q[0]; if (normd) x = std::max(x / 127.0f, -1.0f); }
            out[k * comps + c] = x; }
        return true; };
    // images (PNG inside the binary chunk)
    for (size_t i = 0; i < g["images"].size(); i++) { const J& im = g["images"][i]; Image I; I.name = im["name"].s; int bv = im["bufferView"].i();
        if (bv >= 0 && bin) { const J& v = g["bufferViews"][(size_t)bv]; size_t off = (size_t)v["byteOffset"].num(0), ln = (size_t)v["byteLength"].num(0);
            if (off + ln <= bl) { std::vector<uint8_t> png(bin + off, bin + off + ln), px; int w, h, bpp;
                if (seenPng) { auto it = seenPng->find(png); if (it != seenPng->end()) { std::string nm = I.name; I = it->second; I.name = nm; f.images.push_back(std::move(I)); continue; } }
                if (modelload::png(png, w, h, bpp, px)) { I.w = w; I.h = h; I.rgba.resize((size_t)w * h * 4);
                for (size_t k = 0; k < (size_t)w * h; k++) { I.rgba[k * 4] = px[k * bpp]; I.rgba[k * 4 + 1] = px[k * bpp + (bpp > 1 ? 1 : 0)]; I.rgba[k * 4 + 2] = px[k * bpp + (bpp > 2 ? 2 : 0)]; I.rgba[k * 4 + 3] = bpp == 4 ? px[k * 4 + 3] : 255; } }
                if (seenPng) (*seenPng)[std::move(png)] = I; } }
        f.images.push_back(std::move(I)); }
    for (size_t i = 0; i < g["materials"].size(); i++) { const J& m = g["materials"][i]; Material M; M.name = m["name"].s; const J& pb = m["pbrMetallicRoughness"];
        if (pb["baseColorFactor"].size() == 4) { M.col = V3((float)pb["baseColorFactor"][0].num(), (float)pb["baseColorFactor"][1].num(), (float)pb["baseColorFactor"][2].num()); M.alpha = (float)pb["baseColorFactor"][3].num(1); }
        M.rough = (float)pb["roughnessFactor"].num(1); M.metal = (float)pb["metallicFactor"].num(1);
        int ti = pb["baseColorTexture"]["index"].i(); if (ti >= 0) M.image = g["textures"][(size_t)ti]["source"].i();
        if (m["emissiveFactor"].size() == 3) M.emis = V3((float)m["emissiveFactor"][0].num(), (float)m["emissiveFactor"][1].num(), (float)m["emissiveFactor"][2].num());
        M.blend = m["alphaMode"].s == "BLEND"; f.mats.push_back(M); }
    if (f.mats.empty()) f.mats.push_back(Material());
    // the node tree: each node's world transform; its mesh's triangles, or a marker
    std::vector<int> roots; const J& sc = g["scenes"][(size_t)std::max(0, g["scene"].i(0))];
    if (sc["nodes"].size()) for (size_t k = 0; k < sc["nodes"].size(); k++) roots.push_back(sc["nodes"][k].i()); else for (size_t k = 0; k < g["nodes"].size(); k++) roots.push_back((int)k);
    std::function<void(int, const Mat4&, int)> walk = [&](int ni, const Mat4& parent, int depth) {
        const J& nd = g["nodes"][(size_t)ni]; if (!nd.has() || depth > 32) return; Mat4 M = mmul(parent, trs(nd));
        int mi = nd["mesh"].i();
        if (mi >= 0) { const J& mesh = g["meshes"][(size_t)mi];
            for (size_t pi = 0; pi < mesh["primitives"].size(); pi++) { const J& pr = mesh["primitives"][pi]; if (pr["mode"].i(4) != 4) continue;
                std::vector<float> P0, N0, UV, I0; int cp = 0, cn = 0, cu = 0, ci = 0;
                if (!acc(pr["attributes"]["POSITION"].i(), P0, cp) || cp != 3) continue;
                bool hn = acc(pr["attributes"]["NORMAL"].i(), N0, cn) && cn == 3, hu = acc(pr["attributes"]["TEXCOORD_0"].i(), UV, cu) && cu == 2;
                size_t nv = P0.size() / 3; std::vector<uint32_t> idx;
                if (pr["indices"].has() && acc(pr["indices"].i(), I0, ci)) for (float x : I0) idx.push_back((uint32_t)x); else for (uint32_t k = 0; k < nv; k++) idx.push_back(k);
                int mat = std::max(0, std::min((int)f.mats.size() - 1, pr["material"].i(0)));
                for (size_t k = 0; k + 2 < idx.size(); k += 3) { Tri t; t.mat = mat; bool ok = true;
                    for (int c = 0; c < 3; c++) { uint32_t v = idx[k + c]; if (v >= nv) { ok = false; break; }
                        t.p[c] = xf(M, V3(P0[v * 3], P0[v * 3 + 1], P0[v * 3 + 2])); t.uv[c * 2] = hu ? UV[v * 2] : 0; t.uv[c * 2 + 1] = hu ? UV[v * 2 + 1] : 0;
                        t.n[c] = hn ? xn(M, V3(N0[v * 3], N0[v * 3 + 1], N0[v * 3 + 2])) : V3(); }
                    if (!ok) continue;
                    if (!hn) { V3 fn = cross(t.p[1] - t.p[0], t.p[2] - t.p[0]); float l = len(fn); fn = l > 1e-9f ? fn * (1 / l) : V3(0, 1, 0); for (auto& n : t.n) n = fn; }
                    for (auto& p : t.p) { f.lo = V3(std::min(f.lo.x, p.x), std::min(f.lo.y, p.y), std::min(f.lo.z, p.z)); f.hi = V3(std::max(f.hi.x, p.x), std::max(f.hi.y, p.y), std::max(f.hi.z, p.z)); }
                    f.tris.push_back(t); } } }
        else { Marker mk; mk.name = nd["name"].s; mk.pos = xf(M, V3()); mk.scale = V3(len(V3(M.m[0], M.m[1], M.m[2])), len(V3(M.m[4], M.m[5], M.m[6])), len(V3(M.m[8], M.m[9], M.m[10])));
            if (nd["rotation"].size() == 4) for (int k = 0; k < 4; k++) mk.q[k] = (float)nd["rotation"][k].num();
            for (auto& kv : nd["extras"].o) { mk.extras += kv.first + "=" + (kv.second.t == J::STR ? kv.second.s : std::to_string(kv.second.n)) + ";"; }
            if (!mk.name.empty()) f.markers.push_back(mk); }
        for (size_t k = 0; k < nd["children"].size(); k++) walk(nd["children"][k].i(), M, depth + 1);
    };
    Mat4 I = { { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 } };
    for (int r : roots) walk(r, I, 0);
    if (f.tris.empty()) { f.why = "no triangles"; return false; }
    return true;
}
static bool load(const std::string& path, File& f) { std::vector<uint8_t> b; FILE* fp = fopen(path.c_str(), "rb"); if (!fp) { f.why = "not found"; return false; }
    char buf[65536]; size_t n; while ((n = fread(buf, 1, sizeof buf, fp)) > 0) b.insert(b.end(), buf, buf + n); fclose(fp); return read(b, f); }
}   // namespace gltf
