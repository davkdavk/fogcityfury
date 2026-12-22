#pragma once
// modelload.h - 3.6.10.27 models you hold a licence for, read from a "models" folder on your own machine.
// Part of game.cpp, which includes it before jetski.h.
//
// Some models may be shipped only inside a compiled game (3DLowPoly's licence, for one), so they can never be in this
// public repository or in a download. Instead the game reads them where you keep them: put the zip you downloaded
// (or the files out of it) in a folder called "models" beside the game, or in your game folder's "models"
// (~/.fogcityfury/models on Linux, %APPDATA%\fogcityfury\models on Windows). Whichever build you run, GitHub's
// included, it is found and used; without it the game's own model is drawn.
//
// What is read: a zip (and any zip inside it: textures.zip), its .obj and its base-colour .png. So: a small inflate
// (DEFLATE, RFC 1951), the zip's central directory, PNG (8-bit RGB or RGBA, not interlaced) and OBJ (v, vt, vn, f).
// What is kept: the triangles, their normals and a colour per corner taken from the texture (drawn with the game's
// own materials). Everything is checked; anything odd and the model is not used.
#include <map>
#include <tuple>
#include <array>

namespace modelload {
// ---- inflate ----
struct Bits { const uint8_t* p; size_t n, i = 0; uint32_t buf = 0; int cnt = 0; bool bad = false;
    int bit() { if (!cnt) { if (i >= n) { bad = true; return 0; } buf = p[i++]; cnt = 8; } int b = buf & 1; buf >>= 1; cnt--; return b; }
    uint32_t get(int k) { uint32_t v = 0; for (int j = 0; j < k; j++) v |= (uint32_t)bit() << j; return v; } };
struct Huff { uint16_t count[16] = {}, sym[320] = {}; };
static bool build(Huff& h, const uint8_t* len, int n) {
    memset(h.count, 0, sizeof h.count); for (int i = 0; i < n; i++) h.count[len[i]]++; h.count[0] = 0;
    uint16_t off[16] = {}; for (int i = 1; i < 16; i++) off[i] = off[i - 1] + h.count[i - 1];
    for (int i = 0; i < n; i++) if (len[i]) { if (off[len[i]] >= 320) return false; h.sym[off[len[i]]++] = (uint16_t)i; }
    return true;
}
static int decode(Bits& b, const Huff& h) {
    int code = 0, first = 0, index = 0;
    for (int l = 1; l < 16; l++) { code |= b.bit(); int c = h.count[l]; if (code - c < first) return h.sym[index + (code - first)]; index += c; first += c; first <<= 1; code <<= 1; if (b.bad) return -1; }
    return -1;
}
static bool inflate(const uint8_t* in, size_t n, std::vector<uint8_t>& out, size_t limit) {
    static const uint16_t LB[] = { 3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258 };
    static const uint8_t LE[] = { 0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0 };
    static const uint16_t DB[] = { 1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577 };
    static const uint8_t DE[] = { 0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13 };
    Bits b{ in, n }; int last = 0;
    while (!last) {
        last = b.bit(); int type = (int)b.get(2); if (b.bad) return false;
        if (type == 0) {
            b.cnt = 0; if (b.i + 4 > n) return false; uint16_t len = (uint16_t)(in[b.i] | in[b.i + 1] << 8); b.i += 4;
            if (b.i + len > n || out.size() + len > limit) return false; out.insert(out.end(), in + b.i, in + b.i + len); b.i += len; continue;
        }
        Huff lit, dist;
        if (type == 1) { uint8_t l[288], d[30]; for (int i = 0; i < 288; i++) l[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8; for (int i = 0; i < 30; i++) d[i] = 5; build(lit, l, 288); build(dist, d, 30); }
        else if (type == 2) {
            int hl = (int)b.get(5) + 257, hd = (int)b.get(5) + 1, hc = (int)b.get(4) + 4; static const uint8_t ORD[19] = { 16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15 };
            uint8_t cl[19] = {}; for (int i = 0; i < hc; i++) cl[ORD[i]] = (uint8_t)b.get(3); Huff ch; if (!build(ch, cl, 19)) return false;
            uint8_t L[320] = {}; int k = 0;
            while (k < hl + hd) { int s = decode(b, ch); if (s < 0) return false;
                if (s < 16) L[k++] = (uint8_t)s;
                else { int rep = 0; uint8_t v = 0; if (s == 16) { if (!k) return false; v = L[k - 1]; rep = 3 + (int)b.get(2); } else if (s == 17) rep = 3 + (int)b.get(3); else rep = 11 + (int)b.get(7);
                    if (k + rep > hl + hd) return false; while (rep--) L[k++] = v; } }
            if (!build(lit, L, hl) || !build(dist, L + hl, hd)) return false;
        } else return false;
        for (;;) {
            int s = decode(b, lit); if (s < 0) return false;
            if (s < 256) { if (out.size() >= limit) return false; out.push_back((uint8_t)s); continue; }
            if (s == 256) break;
            s -= 257; if (s >= 29) return false; size_t len = LB[s] + b.get(LE[s]);
            int ds = decode(b, dist); if (ds < 0 || ds >= 30) return false; size_t d = DB[ds] + b.get(DE[ds]);
            if (d > out.size() || out.size() + len > limit) return false;
            size_t from = out.size() - d; for (size_t q = 0; q < len; q++) out.push_back(out[from + q]);
        }
    }
    return !b.bad;
}
// ---- zip: every file in it (by name, without folders), and those of any zip inside it ----
static uint32_t u32(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static uint16_t u16(const uint8_t* p) { return (uint16_t)(p[0] | p[1] << 8); }
static void unzip(const std::vector<uint8_t>& z, std::map<std::string, std::vector<uint8_t>>& files, int depth = 0) {
    if (z.size() < 22 || depth > 1) return; size_t e = z.size() - 22, stop = z.size() > 65557 ? z.size() - 65557 : 0;
    while (e > stop && u32(&z[e]) != 0x06054b50) e--; if (u32(&z[e]) != 0x06054b50) return;
    int count = u16(&z[e + 10]); size_t c = u32(&z[e + 16]);
    for (int k = 0; k < count && c + 46 <= z.size() && u32(&z[c]) == 0x02014b50; k++) {
        int method = u16(&z[c + 10]); size_t csize = u32(&z[c + 20]), usize = u32(&z[c + 24]), nl = u16(&z[c + 28]), xl = u16(&z[c + 30]), cl = u16(&z[c + 32]), lh = u32(&z[c + 42]);
        if (c + 46 + nl > z.size()) return; std::string name((const char*)&z[c + 46], nl); c += 46 + nl + xl + cl;
        if (name.empty() || name.back() == '/' || lh + 30 > z.size() || u32(&z[lh]) != 0x04034b50 || usize > (64u << 20)) continue;
        size_t at = lh + 30 + u16(&z[lh + 26]) + u16(&z[lh + 28]); if (at + csize > z.size()) continue;
        std::vector<uint8_t> d;
        if (method == 0) d.assign(z.begin() + at, z.begin() + at + csize); else if (method == 8) { d.reserve(usize); if (!inflate(&z[at], csize, d, usize)) continue; } else continue;
        size_t sl = name.find_last_of('/'); std::string base = sl == std::string::npos ? name : name.substr(sl + 1);
        if (base.size() > 4 && base.compare(base.size() - 4, 4, ".zip") == 0) unzip(d, files, depth + 1); else files[base] = std::move(d);
    }
}
// ---- PNG ----
static bool png(const std::vector<uint8_t>& f, int& w, int& h, int& bpp, std::vector<uint8_t>& px) {
    static const uint8_t SIG[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; if (f.size() < 33 || memcmp(f.data(), SIG, 8)) return false;
    auto be = [&](size_t i) { return (uint32_t)f[i] << 24 | f[i + 1] << 16 | f[i + 2] << 8 | f[i + 3]; };
    std::vector<uint8_t> idat; size_t p = 8; int ct = -1;
    while (p + 12 <= f.size()) { uint32_t n = be(p); if (p + 12 + n > f.size()) return false; const uint8_t* t = &f[p + 4];
        if (!memcmp(t, "IHDR", 4)) { w = (int)be(p + 8); h = (int)be(p + 12); int bd = f[p + 16]; ct = f[p + 17]; if (bd != 8 || (ct != 2 && ct != 6) || f[p + 20] || w <= 0 || h <= 0 || w > 8192 || h > 8192) return false; }
        else if (!memcmp(t, "IDAT", 4)) idat.insert(idat.end(), f.begin() + p + 8, f.begin() + p + 8 + n);
        else if (!memcmp(t, "IEND", 4)) break;
        p += 12 + n; }
    if (ct < 0 || idat.size() < 6) return false; bpp = ct == 2 ? 3 : 4; size_t stride = (size_t)w * bpp;
    std::vector<uint8_t> raw; if (!inflate(&idat[2], idat.size() - 2, raw, (stride + 1) * h)) return false; if (raw.size() < (stride + 1) * h) return false;
    px.assign(stride * h, 0); std::vector<uint8_t> prev(stride, 0);
    for (int y = 0; y < h; y++) { uint8_t ft = raw[y * (stride + 1)]; uint8_t* line = &px[y * stride]; memcpy(line, &raw[y * (stride + 1) + 1], stride);
        for (size_t i = 0; i < stride; i++) { int a = i >= (size_t)bpp ? line[i - bpp] : 0, b = prev[i], c = i >= (size_t)bpp ? prev[i - bpp] : 0;
            if (ft == 1) line[i] += a; else if (ft == 2) line[i] += b; else if (ft == 3) line[i] += (a + b) >> 1;
            else if (ft == 4) { int pa = abs(b - c), pb = abs(a - c), pc = abs(a + b - 2 * c); line[i] += pa <= pb && pa <= pc ? a : pb <= pc ? b : c; } }
        memcpy(prev.data(), line, stride); }
    return true;
}
// ---- OBJ into a mesh: turned so its forward axis is +z (fwd: "+x", "-x", "+z", "-z"), stood on y = 0, `length` metres long ----
static bool obj(const std::vector<uint8_t>& text, const uint8_t* tex, int tw, int th, int bpp, const char* fwd, float length, MB& m) {
    std::vector<V3> P, N; std::vector<float> U, Vv; std::vector<std::array<int, 3>> corners; std::vector<int> faceStart;
    std::string s((const char*)text.data(), text.size()); size_t i = 0;
    while (i < s.size()) {
        size_t e = s.find('\n', i); if (e == std::string::npos) e = s.size(); const char* l = s.c_str() + i; i = e + 1;
        if (l[0] == 'v' && l[1] == ' ') { float x, y, z; if (sscanf(l + 2, "%f %f %f", &x, &y, &z) == 3) P.push_back(V3(x, y, z)); }
        else if (l[0] == 'v' && l[1] == 't') { float u, v; if (sscanf(l + 3, "%f %f", &u, &v) == 2) { U.push_back(u); Vv.push_back(v); } }
        else if (l[0] == 'v' && l[1] == 'n') { float x, y, z; if (sscanf(l + 3, "%f %f %f", &x, &y, &z) == 3) N.push_back(V3(x, y, z)); }
        else if (l[0] == 'f' && l[1] == ' ') {
            std::vector<std::array<int, 3>> f; const char* q = l + 2; const char* end = s.c_str() + e;
            while (q < end) { while (q < end && (*q == ' ' || *q == '\r')) q++; if (q >= end) break; int a = 0, b = 0, c = 0; char* r;
                a = (int)strtol(q, &r, 10); q = r; if (*q == '/') { q++; if (*q != '/') { b = (int)strtol(q, &r, 10); q = r; } if (*q == '/') { q++; c = (int)strtol(q, &r, 10); q = r; } }
                while (q < end && *q != ' ') q++; f.push_back({ a - 1, b - 1, c - 1 }); }
            for (size_t k = 1; k + 1 < f.size(); k++) { corners.push_back(f[0]); corners.push_back(f[k]); corners.push_back(f[k + 1]); }
        }
    }
    if (P.empty() || corners.empty()) return false;
    auto turn = [&](V3 p) { return !strcmp(fwd, "+x") ? V3(p.z, p.y, p.x) : !strcmp(fwd, "-x") ? V3(-p.z, p.y, -p.x) : !strcmp(fwd, "-z") ? V3(-p.x, p.y, -p.z) : p; };
    V3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f); for (V3& p : P) { p = turn(p); lo = V3(std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)); hi = V3(std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)); }
    for (V3& n : N) n = turn(n);
    float sc = length / std::max(1e-4f, hi.z - lo.z); V3 c0((lo.x + hi.x) * 0.5f, lo.y, (lo.z + hi.z) * 0.5f);
    std::map<std::tuple<int, int, int>, unsigned> seen; m = MB();
    for (const auto& c : corners) {
        if (c[0] < 0 || c[0] >= (int)P.size() || c[1] >= (int)U.size() || c[2] >= (int)N.size()) return false;
        auto k = std::make_tuple(c[0], c[1], c[2]); auto it = seen.find(k);
        if (it != seen.end()) { m.idx.push_back(it->second); continue; }
        if (m.v.size() >= 65535) return false;
        Vtx v; memset(&v, 0, sizeof v); V3 p = (P[c[0]] - c0) * sc; v.px = p.x; v.py = p.y; v.pz = p.z;
        V3 n = c[2] >= 0 ? N[c[2]] : V3(0, 1, 0); v.nx = n.x; v.ny = n.y; v.nz = n.z;
        float r = 0.8f, g = 0.8f, bl = 0.8f;
        if (c[1] >= 0 && tex) { float u = U[c[1]] - floorf(U[c[1]]), w = Vv[c[1]] - floorf(Vv[c[1]]); int x = std::min(tw - 1, (int)(u * tw)), y = std::min(th - 1, (int)((1 - w) * th));
            const uint8_t* t = tex + ((size_t)y * tw + x) * bpp; r = t[0] / 255.0f; g = t[1] / 255.0f; bl = t[2] / 255.0f; }
        v.r = r; v.g = g; v.b = bl; v.mat = 5; seen[k] = (unsigned)m.v.size(); m.idx.push_back((unsigned)m.v.size()); m.v.push_back(v);
    }
    return true;
}
// the folders looked in, in order: "models" beside the game, "models" where it was started from, the game folder's
static std::vector<std::string> dirs() {
    std::vector<std::string> d;
#if defined(FCF_GFX_XSDK)
    // (3.6.10.29 the console has no working folder: "game:" is the XEX's own folder, reached as game: or through
    // the object manager depending on the C library, as events.h finds; each of these ends in its separator)
    const char* r[] = { "game:\\models\\", "\\??\\game:\\models\\", "GAME:\\models\\", "models/", "game:\\", "\\??\\game:\\" };
    for (const char* x : r) d.push_back(x);
#else
    if (char* b = SDL_GetBasePath()) { d.push_back(std::string(b) + "models"); SDL_free(b); }
    d.push_back("models");
    { std::string t = tracksDir(); size_t k = t.find_last_of("/\\"); if (k != std::string::npos) d.push_back(t.substr(0, k + 1) + "models"); }
#endif
    return d;
}
// a file in one of dirs()'s folders (the 360's already end in their separator)
static std::string in(const std::string& dir, const char* name) {
#if defined(FCF_GFX_XSDK)
    return dir + name;
#else
    return dir + "/" + name;
#endif
}
static bool readAll(const std::string& p, std::vector<uint8_t>& out) {
    FILE* f = fopen(p.c_str(), "rb"); if (!f) return false; fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    if (n <= 0 || n > (256L << 20)) { fclose(f); return false; } out.resize((size_t)n); bool ok = fread(out.data(), 1, out.size(), f) == out.size(); fclose(f); return ok;
}
// a folder's files (and those of the zips in it) whose names hold `want` (any case)
static void gather(const std::string& dir, const char* want, std::map<std::string, std::vector<uint8_t>>& files) {
    auto has = [](std::string a, std::string b) { for (auto& ch : a) ch = (char)tolower(ch); for (auto& ch : b) ch = (char)tolower(ch); return a.find(b) != std::string::npos; };
#if defined(FCF_GFX_XSDK)
    (void)has; const char* names[] = { "jetski.zip", "Jet_Ski.zip", "Jet Ski.zip", "Jet_Ski.obj", "FINAL_jetski_1001_BaseColor.png" };   // (the 360 can't list a folder: these names)
    for (const char* n : names) { std::vector<uint8_t> b; bool got = readAll(dir + n, b); static int logs = 0; if (logs < 12) { logs++; char l[300]; snprintf(l, sizeof l, "models: try %s%s -> %s", dir.c_str(), n, got ? "OPEN" : "no"); plat::logLine(l); }
        if (got) { std::string s(n); if (s.size() > 4 && s.substr(s.size() - 4) == ".zip") unzip(b, files); else files[s] = std::move(b); } }
#else
    DIR* d = opendir(dir.c_str()); if (!d) return;
    while (dirent* e = readdir(d)) { std::string n = e->d_name; if (n.empty() || n[0] == '.') continue; std::vector<uint8_t> b;
        bool zip = n.size() > 4 && (n.substr(n.size() - 4) == ".zip" || n.substr(n.size() - 4) == ".ZIP");
        if (!(zip || has(n, want) || has(n, ".png") || has(n, ".obj"))) continue;
        if (!readAll(dir + "/" + n, b)) continue;
        if (zip) { std::map<std::string, std::vector<uint8_t>> z; unzip(b, z); bool ours = has(n, want); for (auto& kv : z) if (has(kv.first, want)) ours = true; if (ours) for (auto& kv : z) files[kv.first] = std::move(kv.second); }
        else files[n] = std::move(b); }
    closedir(d);
#endif
}
// a licensed model by its name ("jetski"): the first folder holding an .obj for it and a base-colour texture. found: where
static bool load(const char* want, const char* fwd, float length, MB& m, std::string& found) {
    auto has = [](std::string a, std::string b) { for (auto& ch : a) ch = (char)tolower(ch); for (auto& ch : b) ch = (char)tolower(ch); return a.find(b) != std::string::npos; };
    for (const std::string& dir : dirs()) {
        std::map<std::string, std::vector<uint8_t>> files; gather(dir, want, files);
        const std::vector<uint8_t>* o = nullptr; const std::vector<uint8_t>* t = nullptr; int tier = -1;
        for (auto& kv : files) {
            if (has(kv.first, ".obj") && (!o || has(kv.first, want))) o = &kv.second;
            if (has(kv.first, ".png") && has(kv.first, "basecolor")) { int q = has(kv.first, "1001") ? 2 : 1; if (q > tier) { tier = q; t = &kv.second; } } }
        if (!o) continue;
        int tw = 0, th = 0, bpp = 0; std::vector<uint8_t> px; bool tx = t && png(*t, tw, th, bpp, px);
        if (obj(*o, tx ? px.data() : nullptr, tw, th, bpp, fwd, length, m)) { found = dir; return true; }
    }
    return false;
}
}   // namespace modelload
