// fcf_texpaint: open a built Quake 2 map in 3D, click its surfaces, click a texture, save.
// 5.8.6 (the user, of fcf_texturize: "thats not really how i want to work"; asked how: point and click on the map, on Debian).
// It draws with the game's own materials (src/engine/q2tex.h) and the map's own baked light, as src/engine/q2level.h does, so what is
// seen here is what the gauntlet shows. Painting gives a face a new texinfo with the same mapping and another name: its
// light and its shape stay as they were. The map opened is never written: map.bsp saves as map_tex.bsp.
//
//   fcf_texpaint [map.bsp]          (or drop a map on the window)
//   fcf_texpaint map.bsp --do "..." tests: steps split by ';' (see runScript)
// Build: make fcf_texpaint
#include <SDL.h>
#include <SDL_opengl.h>
#include <SDL_opengl_glext.h>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <vector>
#include <string>
#include <map>
#include <set>
#include <algorithm>
#include <filesystem>
#include "engine/q2tex.h"
#include "data/font_sdf.h"
namespace fs = std::filesystem;

// ---- OpenGL 3.3, its functions fetched through SDL
#define GLF(X) X(GLCREATESHADER, CreateShader) X(GLSHADERSOURCE, ShaderSource) X(GLCOMPILESHADER, CompileShader) X(GLGETSHADERIV, GetShaderiv) X(GLGETSHADERINFOLOG, GetShaderInfoLog) \
    X(GLCREATEPROGRAM, CreateProgram) X(GLATTACHSHADER, AttachShader) X(GLLINKPROGRAM, LinkProgram) X(GLUSEPROGRAM, UseProgram) X(GLGETUNIFORMLOCATION, GetUniformLocation) \
    X(GLUNIFORM1I, Uniform1i) X(GLUNIFORM1F, Uniform1f) X(GLUNIFORM2F, Uniform2f) X(GLUNIFORM4F, Uniform4f) X(GLUNIFORMMATRIX4FV, UniformMatrix4fv) \
    X(GLGENBUFFERS, GenBuffers) X(GLBINDBUFFER, BindBuffer) X(GLBUFFERDATA, BufferData) X(GLGENVERTEXARRAYS, GenVertexArrays) X(GLBINDVERTEXARRAY, BindVertexArray) \
    X(GLENABLEVERTEXATTRIBARRAY, EnableVertexAttribArray) X(GLVERTEXATTRIBPOINTER, VertexAttribPointer) X(GLGENERATEMIPMAP, GenerateMipmap)
#define X(T, N) static PFN##T##PROC p##N;
GLF(X)
#undef X
static bool loadGL() {
    bool ok = true;
#define X(T, N) p##N = (PFN##T##PROC)SDL_GL_GetProcAddress("gl" #N); ok = ok && p##N;
    GLF(X)
#undef X
    return ok;
}

struct V { float x = 0, y = 0, z = 0; };
static V operator+(V a, V b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
static V operator-(V a, V b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
static V operator*(V a, float k) { return { a.x * k, a.y * k, a.z * k }; }
static float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static V cross(V a, V b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
static float len(V a) { return sqrtf(dot(a, a)); }
static V norm(V a) { float l = len(a); return l > 1e-9f ? a * (1 / l) : V{ 0, 0, 1 }; }
static std::string lower(std::string s) { for (auto& c : s) c = (char)tolower((unsigned char)c); return s; }

// ---- the map
struct TexInfo { float v[8]; int32_t flags, value; char name[32]; int32_t next; };   // (76 bytes, as in the file)
static_assert(sizeof(TexInfo) == 76, "texinfo");
struct Face { std::vector<V> p; V n; float d = 0; int ti = 0, orig = 0, file = 0, model = 0; bool lit = false; float au = 0, av = 0; V lo, hi; int ax = 0, ay = 0, ew = 0, eh = 0, round = -1, src = -1; bool mod = false; std::vector<uint8_t> light; };   // (round: the rounded corner it belongs to, with its own light; src: the face of the map it is a piece of, or a floor filled in beside a curve; mod: a face of the map trimmed)
struct Piece { float t0, t1; int fa, fb; };
struct Corner { V na, nb, a, d; float da = 0, db = 0, t0 = 0, t1 = 0; int fa = 0, fb = 0; std::vector<Piece> ps; bool out = false; };   // where two walls meet, facing each other: the line a + d*t, t0..t1; a face of each
struct Round { int c; float size; std::string tex; int strips = 0; bool other = false; };   // (tex: painted, else as its wall; strips: 0 by its size; other: it carries the second wall on, not the first)
struct Map {
    std::string path; std::vector<uint8_t> raw; std::vector<TexInfo> ti; int nOrig = 0; std::vector<Face> f; std::vector<uint8_t> lm; V start; float yaw = 0; bool ok = false;
    std::vector<Face> orig; int nBase = 0, sx = 0, sy = 0, shelf = 0; std::vector<Corner> corners; std::vector<Round> rounds; bool anyLight = false, cw = true;
};
static Map M; static const int LW = 1024;
static uint32_t rd32(const uint8_t* p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static void wr32(uint8_t* p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }
static std::string nameOf(const TexInfo& t) { char n[33]; memcpy(n, t.name, 32); n[32] = 0; return n; }
static bool readAll(const std::string& p, std::vector<uint8_t>& b) { FILE* f = fopen(p.c_str(), "rb"); if (!f) return false; fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); b.resize(n > 0 ? (size_t)n : 0); bool ok = n > 0 && fread(b.data(), 1, (size_t)n, f) == (size_t)n; fclose(f); return ok; }

static void findCorners();
static std::string openMap(const std::string& path) {   // "" if it opened, else why not (and the map before it stays)
    Map m; m.path = path; if (!readAll(path, m.raw)) return "Can't read that file";
    const uint8_t* B = m.raw.data(); const size_t N = m.raw.size();
    if (N < 160 || memcmp(B, "IBSP", 4) != 0 || rd32(B + 4) != 38) return "That isn't a Quake 2 map (.bsp, version 38)";
    uint32_t off[19], ln[19]; for (int i = 0; i < 19; i++) { off[i] = rd32(B + 8 + i * 8); ln[i] = rd32(B + 12 + i * 8); if ((size_t)off[i] + ln[i] > N) return "The map file is cut short"; }
    auto F = [&](size_t at) { float v; memcpy(&v, B + at, 4); return v; }; auto U16 = [&](size_t at) { return (uint32_t)B[at] | (uint32_t)B[at + 1] << 8; };
    m.nOrig = (int)(ln[5] / 76); m.ti.resize(m.nOrig); if (m.nOrig) memcpy(m.ti.data(), B + off[5], (size_t)m.nOrig * 76);
    // its entities: where players start, and which models are triggers (never seen)
    std::set<int> trig; { std::string s((const char*)B + off[0], ln[0]); std::map<std::string, std::string> e; std::string key; bool haveKey = false, got = false; size_t i = 0;
        while (i < s.size()) { char c = s[i];
            if (c == '{') { e.clear(); haveKey = false; i++; }
            else if (c == '}') { std::string cn = e["classname"], md = e["model"]; if (cn.rfind("trigger_", 0) == 0 && md.size() > 1 && md[0] == '*') trig.insert(atoi(md.c_str() + 1));
                if (!got && cn.rfind("info_player", 0) == 0) { V o; if (sscanf(e["origin"].c_str(), "%f %f %f", &o.x, &o.y, &o.z) == 3) { m.start = o + V{ 0, 0, 30 }; m.yaw = (float)atof(e["angle"].c_str()) * 0.0174533f; got = true; } } i++; }
            else if (c == '"') { size_t q = s.find('"', i + 1); if (q == std::string::npos) break; std::string w = s.substr(i + 1, q - i - 1); if (haveKey) { e[key] = w; haveKey = false; } else { key = w; haveKey = true; } i = q + 1; }
            else i++; }
        if (!got) m.start = { 1e9f, 0, 0 }; }
    m.lm.assign((size_t)LW * LW * 4, 255); int sx = 2, sy = 0, shelf = 0; const uint32_t nF = ln[6] / 20, nSE = ln[12] / 4, nE = ln[11] / 4, nV = ln[2] / 12, nP = ln[1] / 20;
    for (uint32_t mi = 0; mi < std::max(1u, ln[13] / 48); mi++) { uint32_t f0 = 0, fn = nF; if (ln[13] >= 48) { f0 = rd32(B + off[13] + mi * 48 + 40); fn = rd32(B + off[13] + mi * 48 + 44); }
        if (trig.count((int)mi)) continue;
        for (uint32_t fi = f0; fi < nF && fi - f0 < fn; fi++) { size_t o = off[6] + (size_t)fi * 20; uint32_t pn = U16(o), side = U16(o + 2), fe = rd32(B + o + 4), ne = U16(o + 8), ti = U16(o + 10); int32_t lofs = (int32_t)rd32(B + o + 16);
            if (ti >= (uint32_t)m.nOrig || pn >= nP || ne < 3) continue; const TexInfo& T = m.ti[ti]; if (T.flags & (0x80 | 0x200)) continue;   // (nodraw, skip)
            Face f; f.file = (int)fi; f.ti = f.orig = (int)ti; f.model = (int)mi; size_t po = off[1] + (size_t)pn * 20; f.n = { F(po), F(po + 4), F(po + 8) }; f.d = F(po + 12); if (side) { f.n = f.n * -1; f.d = -f.d; }
            for (uint32_t k = 0; k < ne && fe + k < nSE; k++) { int32_t se = (int32_t)rd32(B + off[12] + (size_t)(fe + k) * 4); uint32_t e = (uint32_t)(se < 0 ? -se : se); if (e >= nE) continue; uint32_t vi = U16(off[11] + (size_t)e * 4 + (se < 0 ? 2 : 0)); if (vi < nV) f.p.push_back({ F(off[2] + vi * 12), F(off[2] + vi * 12 + 4), F(off[2] + vi * 12 + 8) }); }
            if (f.p.size() < 3) continue; f.lo = f.hi = f.p[0]; for (V q : f.p) { f.lo = { std::min(f.lo.x, q.x), std::min(f.lo.y, q.y), std::min(f.lo.z, q.z) }; f.hi = { std::max(f.hi.x, q.x), std::max(f.hi.y, q.y), std::max(f.hi.z, q.z) }; }
            // its baked light, laid out as the game does it (q2level.h)
            float mn[2] = { 1e9f, 1e9f }, mx[2] = { -1e9f, -1e9f }; for (V q : f.p) for (int a = 0; a < 2; a++) { float s = q.x * T.v[a * 4] + q.y * T.v[a * 4 + 1] + q.z * T.v[a * 4 + 2] + T.v[a * 4 + 3]; mn[a] = std::min(mn[a], s); mx[a] = std::max(mx[a], s); }
            int b0[2], ex[2]; for (int a = 0; a < 2; a++) { b0[a] = (int)floorf(mn[a] / 16); ex[a] = (int)ceilf(mx[a] / 16) - b0[a] + 1; }
            f.lit = lofs >= 0 && B[o + 12] != 255 && !(T.flags & (4 | 8)) && ex[0] > 0 && ex[1] > 0 && ex[0] <= 64 && ex[1] <= 64 && (size_t)lofs + (size_t)ex[0] * ex[1] * 3 <= ln[7];
            if (f.lit) { if (sx + ex[0] + 1 > LW) { sx = 0; sy += shelf + 1; shelf = 0; } if (sy + ex[1] + 1 > LW) f.lit = false; }
            if (f.lit) { for (int y = 0; y < ex[1]; y++) for (int x = 0; x < ex[0]; x++) { const uint8_t* s = B + off[7] + lofs + ((size_t)y * ex[0] + x) * 3; uint8_t* d = &m.lm[((size_t)(sy + y) * LW + sx + x) * 4]; d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; }
                f.au = sx - b0[0] + 0.5f; f.av = sy - b0[1] + 0.5f; f.ax = sx; f.ay = sy; f.ew = ex[0]; f.eh = ex[1]; m.anyLight = true; sx += ex[0] + 1; shelf = std::max(shelf, ex[1]); }
            m.f.push_back(std::move(f)); } }
    if (m.f.empty()) return "There's nothing to paint in that map";
    if (m.start.x > 1e8f) { V lo = m.f[0].lo, hi = m.f[0].hi; for (auto& f : m.f) { lo = { std::min(lo.x, f.lo.x), std::min(lo.y, f.lo.y), std::min(lo.z, f.lo.z) }; hi = { std::max(hi.x, f.hi.x), std::max(hi.y, f.hi.y), std::max(hi.z, f.hi.z) }; } m.start = (lo + hi) * 0.5f; }
    m.orig = m.f; m.nBase = (int)m.f.size(); m.sx = sx; m.sy = sy; m.shelf = shelf; { const Face& f = m.f[0]; m.cw = dot(cross(f.p[1] - f.p[0], f.p[2] - f.p[0]), f.n) < 0; }
    m.ok = true; M = std::move(m); findCorners(); return "";
}
static std::string savePath() { fs::path p(M.path); std::string st = p.stem().string(); if (st.size() < 4 || st.substr(st.size() - 4) != "_tex") st += "_tex"; return (p.parent_path() / (st + ".bsp")).string(); }
// the whole file again: every lump as it was but texinfo (the new ones after the old, only those in use) and each face's
// index; and for rounded corners their planes, corners, edges, light and faces, these last put after the world's own (the
// game draws and collides with a model's faces; Quake 2 itself finds faces by its tree, so it wouldn't show them)
static void relight(Face& f, int from, const TexInfo& t);
static bool saveMap(const std::string& out) {
    for (int i = 0; i < (int)M.f.size(); i++) { Face& f = M.f[i]; if (f.round >= 0) continue; const int from = f.src >= 0 ? f.src : i; if (memcmp(M.ti[f.ti].v, M.ti[f.orig].v, 32)) { f.mod = true; TexInfo t = M.ti[f.ti]; bool nudge = false; for (int a = 0; a < 2 && f.p.size(); a++) { float mn = 1e9f; for (V q : f.p) mn = std::min(mn, q.x * t.v[a * 4] + q.y * t.v[a * 4 + 1] + q.z * t.v[a * 4 + 2] + t.v[a * 4 + 3]); float fr = mn / 16 - floorf(mn / 16); if (fr > 0 && fr < 0.004f) { t.v[a * 4 + 3] += 0.08f; nudge = true; } else if (fr > 0.996f) { t.v[a * 4 + 3] -= 0.08f; nudge = true; } } if (nudge) { t.next = -1; M.ti.push_back(t); f.ti = (int)M.ti.size() - 1; } } if (f.mod) relight(f, from, M.ti[f.ti]); }   // (off a light sample's boundary, where rounding could go either way)
    std::vector<int> at(M.ti.size(), -1); std::vector<TexInfo> ti(M.ti.begin(), M.ti.begin() + M.nOrig); for (int i = 0; i < M.nOrig; i++) at[i] = i;
    for (const Face& f : M.f) if (at[f.ti] < 0) { at[f.ti] = (int)ti.size(); ti.push_back(M.ti[f.ti]); }
    if (ti.size() > 32767) return false;
    std::vector<uint8_t> L[19]; for (int i = 0; i < 19; i++) { uint32_t of = rd32(&M.raw[8 + i * 8]), l = rd32(&M.raw[12 + i * 8]); L[i].assign(M.raw.begin() + of, M.raw.begin() + of + l); }
    auto p16 = [](std::vector<uint8_t>& v, uint32_t x) { v.push_back((uint8_t)x); v.push_back((uint8_t)(x >> 8)); }; auto p32 = [&](std::vector<uint8_t>& v, uint32_t x) { p16(v, x); p16(v, x >> 16); }; auto pf = [&](std::vector<uint8_t>& v, float x) { uint32_t u; memcpy(&u, &x, 4); p32(v, u); };
    auto g16 = [](const std::vector<uint8_t>& v, size_t a) { return (uint32_t)v[a] | (uint32_t)v[a + 1] << 8; }; auto s16 = [](std::vector<uint8_t>& v, size_t a, uint32_t x) { v[a] = (uint8_t)x; v[a + 1] = (uint8_t)(x >> 8); };
    L[5].assign((const uint8_t*)ti.data(), (const uint8_t*)ti.data() + ti.size() * 76);
    for (int i = 0; i < M.nBase; i++) s16(L[6], (size_t)M.f[i].file * 20 + 10, (uint32_t)at[M.f[i].ti]);
    { for (int i = 0; i < M.nBase; i++) { const Face& f = M.f[i]; if (!f.mod) continue; const size_t a = (size_t)f.file * 20; const uint32_t fe = (uint32_t)(L[12].size() / 4), v0 = (uint32_t)(L[2].size() / 12), e0 = (uint32_t)(L[11].size() / 4), n = (uint32_t)f.p.size();   // (a wall trimmed back: its new shape and light)
            for (V q : f.p) { pf(L[2], q.x); pf(L[2], q.y); pf(L[2], q.z); } for (uint32_t k = 0; k < n; k++) { p16(L[11], v0 + k); p16(L[11], v0 + (k + 1) % n); p32(L[12], e0 + k); } wr32(&L[6][a + 4], fe); s16(L[6], a + 8, n);
            if (f.lit) { wr32(&L[6][a + 16], (uint32_t)L[7].size()); L[7].insert(L[7].end(), f.light.begin(), f.light.end()); while (L[7].size() & 3) L[7].push_back(0); L[6][a + 13] = L[6][a + 14] = L[6][a + 15] = 255; } else wr32(&L[6][a + 16], 0xffffffffu); } }
    if ((int)M.f.size() > M.nBase && L[13].size() >= 48) {
        std::vector<uint8_t> nf; for (int i = M.nBase; i < (int)M.f.size(); i++) { const Face& f = M.f[i]; if (f.p.size() < 3) continue; const uint32_t pn = (uint32_t)(L[1].size() / 20), fe = (uint32_t)(L[12].size() / 4), v0 = (uint32_t)(L[2].size() / 12), e0 = (uint32_t)(L[11].size() / 4), n = (uint32_t)f.p.size();
            for (float x : { f.n.x, f.n.y, f.n.z, f.d }) pf(L[1], x); p32(L[1], fabsf(f.n.x) > 0.999f ? 0 : fabsf(f.n.y) > 0.999f ? 1 : fabsf(f.n.z) > 0.999f ? 2 : 3);
            for (V q : f.p) { pf(L[2], q.x); pf(L[2], q.y); pf(L[2], q.z); } for (uint32_t k = 0; k < n; k++) { p16(L[11], v0 + k); p16(L[11], v0 + (k + 1) % n); p32(L[12], e0 + k); }
            uint32_t lo = 0xffffffffu; if (f.lit) { lo = (uint32_t)L[7].size(); L[7].insert(L[7].end(), f.light.begin(), f.light.end()); while (L[7].size() & 3) L[7].push_back(0); }
            p16(nf, pn); p16(nf, 0); p32(nf, fe); p16(nf, n); p16(nf, (uint32_t)at[f.ti]); nf.push_back(0); nf.push_back(255); nf.push_back(255); nf.push_back(255); p32(nf, lo); }
        const uint32_t ins = rd32(&L[13][40]) + rd32(&L[13][44]), g = (uint32_t)(nf.size() / 20); L[6].insert(L[6].begin() + (size_t)ins * 20, nf.begin(), nf.end());
        if (L[1].size() / 20 > 65535 || L[2].size() / 12 > 65535 || L[11].size() / 4 > 65535 || L[6].size() / 20 > 65535) return false;   // (what the file's 16-bit numbers can count)
        wr32(&L[13][44], rd32(&L[13][44]) + g); for (size_t a = 48; a + 48 <= L[13].size(); a += 48) if (rd32(&L[13][a + 40]) >= ins) wr32(&L[13][a + 40], rd32(&L[13][a + 40]) + g);
        for (size_t a = 0; a + 2 <= L[9].size(); a += 2) if (g16(L[9], a) >= ins) s16(L[9], a, g16(L[9], a) + g);
        for (size_t a = 0; a + 28 <= L[4].size(); a += 28) if (g16(L[4], a + 24) >= ins) s16(L[4], a + 24, g16(L[4], a + 24) + g); }
    std::vector<uint8_t> o(M.raw.begin(), M.raw.begin() + 160); for (int i = 0; i < 19; i++) { while (o.size() & 3) o.push_back(0); wr32(&o[8 + i * 8], (uint32_t)o.size()); wr32(&o[12 + i * 8], (uint32_t)L[i].size()); o.insert(o.end(), L[i].begin(), L[i].end()); }
    const std::string tmp = out + ".part"; FILE* f = fopen(tmp.c_str(), "wb"); if (!f) return false; bool ok = fwrite(o.data(), 1, o.size(), f) == o.size(); ok = fclose(f) == 0 && ok;
    std::error_code ec; if (ok) fs::rename(tmp, out, ec); if (!ok || ec) { fs::remove(tmp, ec); return false; } return true;
}
// a face's texinfo with a texture's name and a mapping (tm: where each of its two directions runs, in texels); sky and
// lamps shine, others don't; the original's own when it comes to the same
static int texinfoFor(int orig, const std::string& name, const float* tm) {
    TexInfo t = M.ti[orig]; const std::string was = nameOf(t); memcpy(t.v, tm, sizeof t.v);
    if (was != name) { memset(t.name, 0, 32); memcpy(t.name, name.data(), std::min<size_t>(31, name.size())); q2tex::Kind k = q2tex::matFor(lower(name)).k; t.flags &= ~(4 | 1); if (k == q2tex::K_SKY) t.flags |= 4; if (k == q2tex::K_LIGHT) t.flags |= 1; } else if (!memcmp(t.v, M.ti[orig].v, sizeof t.v)) return orig;
    t.next = -1; for (int i = M.nOrig; i < (int)M.ti.size(); i++) if (!memcmp(&M.ti[i], &t, sizeof t)) return i;
    M.ti.push_back(t); return (int)M.ti.size() - 1;
}

// ---- rounded corners (5.8.7 the user: "could fcf_texpaint also round brushes as well, like corners in rooms"): a curve of
// flat strips across an inside corner, touching both walls; the walls stay as they are behind it
static bool plain(const Face& f) { return f.model == 0 && !(M.ti[f.orig].flags & (4 | 8 | 0x10 | 0x20)); }   // (of the world, solid: not sky, water or glass)
static bool inside(const Face& f, V p, float slack) { int pos = 0, neg = 0; for (size_t i = 0; i < f.p.size(); i++) { V a = f.p[i], b = f.p[(i + 1) % f.p.size()]; float l = len(b - a); if (l < 1e-4f) continue; float c = dot(cross(b - a, p - a), f.n) / l; if (c > slack) pos++; else if (c < -slack) neg++; } return !(pos && neg); }
struct Bend { V ia, ib, o; float setback = 0, radius = 0, sweep = 0; };   // (ia, ib: along each wall, away from the corner; o: the curve's centre from the corner)
static Bend bendOf(const Corner& c, float size) { Bend b; b.ia = norm(c.nb - c.na * dot(c.nb, c.na)); b.ib = norm(c.na - c.nb * dot(c.na, c.nb)); if (c.out) { b.ia = b.ia * -1; b.ib = b.ib * -1; } float in = acosf(std::max(-1.0f, std::min(1.0f, dot(b.ia, b.ib)))); b.sweep = 3.14159265f - in; b.setback = size; b.radius = size * tanf(in / 2); b.o = b.ia * size + c.na * (c.out ? -b.radius : b.radius); return b; }
static bool solidAt(V p) {   // is there wall here? the map's own tree says
    const uint8_t* B = M.raw.data(); auto L = [&](int i, int k) { return rd32(B + 8 + i * 8 + k * 4); }; if (L(13, 1) < 48) return false; int32_t n = (int32_t)rd32(B + L(13, 0) + 36); for (int g = 0; n >= 0 && g < 4096; g++) { if ((uint32_t)n >= L(4, 1) / 28) return false; const uint8_t* q = B + L(4, 0) + n * 28; uint32_t pn = rd32(q); if (pn >= L(1, 1) / 20) return false; float f[4]; memcpy(f, B + L(1, 0) + pn * 20, 16); n = (int32_t)rd32(q + (p.x * f[0] + p.y * f[1] + p.z * f[2] >= f[3] ? 4 : 8)); }
    const uint32_t lf = (uint32_t)(-1 - n); return n < 0 && lf < L(8, 1) / 28 && (rd32(B + L(8, 0) + lf * 28) & 1);
}
static void findCorners() {
    M.corners.clear(); std::vector<Corner> c; for (int i = 0; i < M.nBase; i++) { const Face& A = M.f[i]; if (!plain(A)) continue; for (int j = i + 1; j < M.nBase; j++) { const Face& B = M.f[j]; const float e = 0.1f;
        if (A.lo.x > B.hi.x + e || B.lo.x > A.hi.x + e || A.lo.y > B.hi.y + e || B.lo.y > A.hi.y + e || A.lo.z > B.hi.z + e || B.lo.z > A.hi.z + e || fabsf(dot(A.n, B.n)) > 0.95f || !plain(B)) continue;
        V ca, cb; for (V p : A.p) ca = ca + p * (1.0f / A.p.size()); for (V p : B.p) cb = cb + p * (1.0f / B.p.size()); const float da = dot(cb, A.n) - A.d, db = dot(ca, B.n) - B.d; const bool isIn = da > 0.5f && db > 0.5f, isOut = da < -0.5f && db < -0.5f; if (!isIn && !isOut) continue;   // (each in front of the other: an inside corner; each behind: an outside one)
        V d = norm(cross(A.n, B.n)); if (d.z < -0.01f || (fabsf(d.z) <= 0.01f && d.x + d.y < 0)) d = d * -1; float lo[2] = { 1e9f, 1e9f }, hi[2] = { -1e9f, -1e9f };   // (each one's edge along the line)
        for (int s = 0; s < 2; s++) { const Face& P = s ? B : A; const Face& Q = s ? A : B; for (size_t k = 0; k < P.p.size(); k++) { V a = P.p[k], b = P.p[(k + 1) % P.p.size()]; if (fabsf(dot(a, Q.n) - Q.d) > 0.1f || fabsf(dot(b, Q.n) - Q.d) > 0.1f) continue; lo[s] = std::min(lo[s], std::min(dot(a, d), dot(b, d))); hi[s] = std::max(hi[s], std::max(dot(a, d), dot(b, d))); } }
        float t0 = std::max(lo[0], lo[1]), t1 = std::min(hi[0], hi[1]); if (t1 - t0 < 1) continue;
        const float ab = dot(A.n, B.n), k = 1 / (1 - ab * ab); Corner q; q.out = isOut; q.na = A.n; q.nb = B.n; q.da = A.d; q.db = B.d; q.d = d; q.a = A.n * ((A.d - B.d * ab) * k) + B.n * ((B.d - A.d * ab) * k); q.t0 = t0; q.t1 = t1; q.fa = i; q.fb = j; q.ps = { { t0, t1, i, j } };
        { const Bend b = bendOf(q, 8); const V m = q.a + q.d * ((t0 + t1) / 2), o = b.ia + b.ib; if (solidAt(m + (isOut ? o * -1.0f : o) * 1.5f)) continue; if (isOut && (solidAt(m + b.ia * 2 - b.ib * 1.5f) || solidAt(m + b.ib * 2 - b.ia * 1.5f))) continue; }   // (two rooms back to back meet along a line too, with wall where a corner has air)
        c.push_back(q); } }
    // the pieces of one corner joined up (the map's tree cuts walls into many)
    std::vector<char> used(c.size(), 0); for (size_t i = 0; i < c.size(); i++) { if (used[i]) continue; Corner q = c[i]; for (bool more = true; more;) { more = false; for (size_t j = i + 1; j < c.size(); j++) { if (used[j]) continue; const Corner& o = c[j];
            if (o.out != q.out) continue; bool same = dot(o.na, q.na) > 0.999f && dot(o.nb, q.nb) > 0.999f && fabsf(o.da - q.da) < 0.2f && fabsf(o.db - q.db) < 0.2f, turned = dot(o.nb, q.na) > 0.999f && dot(o.na, q.nb) > 0.999f && fabsf(o.db - q.da) < 0.2f && fabsf(o.da - q.db) < 0.2f;
            if ((!same && !turned) || o.t0 > q.t1 + 0.5f || o.t1 < q.t0 - 0.5f) continue; q.t0 = std::min(q.t0, o.t0); q.t1 = std::max(q.t1, o.t1); q.ps.push_back({ o.t0, o.t1, turned ? o.fb : o.fa, turned ? o.fa : o.fb }); used[j] = 1; more = true; } }
        std::sort(q.ps.begin(), q.ps.end(), [](const Piece& x, const Piece& y) { return x.t0 < y.t0; }); q.ps[0].t0 = q.t0; for (size_t k = 1; k < q.ps.size();) { if (q.ps[k].t1 <= q.ps[k - 1].t1 + 0.05f) q.ps.erase(q.ps.begin() + k); else { q.ps[k].t0 = q.ps[k - 1].t1; k++; } }   // (end to end, up the corner)
        if (q.t1 - q.t0 >= 8) M.corners.push_back(q); }
}
static int faceAt(V n, float d, V p, float slack) { for (int i = 0; i < (int)M.orig.size(); i++) { const Face& f = M.orig[i]; if (f.model != 0 || dot(f.n, n) < 0.999f || fabsf(f.d - d) > 0.3f || p.x < f.lo.x - 1 || p.x > f.hi.x + 1 || p.y < f.lo.y - 1 || p.y > f.hi.y + 1 || p.z < f.lo.z - 1 || p.z > f.hi.z + 1) continue; if (inside(f, p, slack)) return i; } return -1; }
static float fits(int ci, float size) {   // the most of size that both walls have room for along the corner's whole length, beside the curves already on them
    const Corner& c = M.corners[ci]; for (const Round& r : M.rounds) { if (r.c == ci) continue; const Corner& o = M.corners[r.c]; if (fabsf(dot(o.d, c.d)) < 0.99f || o.t1 < c.t0 || o.t0 > c.t1) continue; auto on = [](V n, float d, V m, float e) { return dot(n, m) > 0.999f && fabsf(d - e) < 0.3f; }; if (on(o.na, o.da, c.na, c.da) || on(o.na, o.da, c.nb, c.db) || on(o.nb, o.db, c.na, c.da) || on(o.nb, o.db, c.nb, c.db)) { V g = o.a - c.a; g = g - c.d * dot(g, c.d); size = std::min(size, len(g) - r.size); } }
    for (float s = size; s >= 4; s = s > 12 ? s - 4 : s - 1) { Bend b = bendOf(c, s); bool ok = true; const int n = std::max(2, (int)((c.t1 - c.t0) / 24)); for (int k = 0; k <= n && ok; k++) { float t = c.t0 + 1 + (c.t1 - c.t0 - 2) * k / n; V p = c.a + c.d * t; ok = faceAt(c.na, c.da, p + b.ia * (s - 0.5f), 0.6f) >= 0 && faceAt(c.nb, c.db, p + b.ib * (s - 0.5f), 0.6f) >= 0; } if (ok) return s; }
    return 0;
}
static V lightOn(int i, V p) {   // a face's baked light at a place on it, between its samples
    const Face& f = M.orig[i]; if (!f.lit) return { 128, 128, 128 }; const TexInfo& t = M.ti[f.orig];
    float x = f.au - 0.5f + (p.x * t.v[0] + p.y * t.v[1] + p.z * t.v[2] + t.v[3]) / 16 - f.ax, y = f.av - 0.5f + (p.x * t.v[4] + p.y * t.v[5] + p.z * t.v[6] + t.v[7]) / 16 - f.ay; x = std::max(0.0f, std::min(x, f.ew - 1.0f)); y = std::max(0.0f, std::min(y, f.eh - 1.0f));
    int x0 = (int)x, y0 = (int)y, x1 = std::min(x0 + 1, f.ew - 1), y1 = std::min(y0 + 1, f.eh - 1); float fx = x - x0, fy = y - y0; auto g = [&](int a, int b) { const uint8_t* q = &M.lm[((size_t)(f.ay + b) * LW + f.ax + a) * 4]; return V{ (float)q[0], (float)q[1], (float)q[2] }; };
    return (g(x0, y0) * (1 - fx) + g(x1, y0) * fx) * (1 - fy) + (g(x0, y1) * (1 - fx) + g(x1, y1) * fx) * fy;
}
static V lightAt(const Corner& c, bool wallB, V p) { int i = faceAt(wallB ? c.nb : c.na, wallB ? c.db : c.da, p, 0.6f); return lightOn(i < 0 ? (wallB ? c.fb : c.fa) : i, p); }
static int addTi(const TexInfo& t) { for (int i = M.nOrig; i < (int)M.ti.size(); i++) if (!memcmp(&M.ti[i], &t, sizeof t)) return i; M.ti.push_back(t); return (int)M.ti.size() - 1; }
static void bounds(Face& f) { f.lo = f.hi = f.p[0]; for (V q : f.p) { f.lo = { std::min(f.lo.x, q.x), std::min(f.lo.y, q.y), std::min(f.lo.z, q.z) }; f.hi = { std::max(f.hi.x, q.x), std::max(f.hi.y, q.y), std::max(f.hi.z, q.z) }; } }
// a rounded corner's faces: strips round the curve, its texture unrolled from the first wall, its light blended from both
static int stripsFor(const Corner& c, const Round& r) { return r.strips ? r.strips : std::max(3, (int)ceilf(bendOf(c, r.size).sweep / (r.size > 40 ? 0.15f : 0.2f))); }
static V onCurve(const Corner& c, const Bend& b, float w) { const float a = b.sweep * w; return b.o + c.na * ((c.out ? 1.0f : -1.0f) * b.radius * cosf(a)) - b.ia * (b.radius * sinf(a)); }   // (0 on the first wall, 1 on the second)
static std::vector<Face> curve(const Corner& c0, const Round& rd, int id, bool light) {
    Corner c = c0; if (rd.other) { std::swap(c.na, c.nb); std::swap(c.da, c.db); std::swap(c.fa, c.fb); for (Piece& q : c.ps) std::swap(q.fa, q.fb); } const float size = rd.size; const std::string& tex = rd.tex;
    std::vector<Face> out; const Bend b = bendOf(c, size); const int n = stripsFor(c, rd); const float arc = b.radius * b.sweep;
    auto at = [&](float w) { return onCurve(c, b, w); };
    const bool lit = light && M.anyLight; std::vector<Piece> ps; for (const Piece& q : c.ps) { if (!ps.empty() && M.f[ps.back().fa].ti == M.f[q.fa].ti && M.f[ps.back().fb].ti == M.f[q.fb].ti) ps.back().t1 = q.t1; else ps.push_back(q); }   // (a wall of rock above and steel below: the curve changes where it does)
    for (const Piece& pc : ps) { const TexInfo base = M.ti[M.f[pc.fa].ti]; const std::string name = tex.empty() ? nameOf(base) : tex; const int rows = std::max(1, (int)ceilf((pc.t1 - pc.t0) / 480));
    // the second wall's texture lines up where the curve reaches it, if a small stretch does it (the same texture, running the same way)
    float slip[2] = { 0, 0 }; { const TexInfo& tb = M.ti[M.f[pc.fb].ti]; if (nameOf(tb) == name && nameOf(base) == name) { std::vector<uint8_t> px((size_t)128 * 128 * 4); int ww = 64; if (!q2tex::make(name, px.data(), 128, ww)) ww = 64; V ea = c.a + b.ia * (b.setback - arc) + c.d * c.t0, eb = c.a + b.ib * b.setback + c.d * c.t0; bool ok = true;
        for (int a = 0; a < 2; a++) { V S{ base.v[a * 4], base.v[a * 4 + 1], base.v[a * 4 + 2] }, Q{ tb.v[a * 4], tb.v[a * 4 + 1], tb.v[a * 4 + 2] }; if (fabsf(-dot(S, b.ia) - dot(Q, b.ib)) > 0.05f || fabsf(dot(S, c.d) - dot(Q, c.d)) > 0.01f) { ok = false; break; } float df = dot(Q, eb) + tb.v[a * 4 + 3] - dot(S, ea) - base.v[a * 4 + 3]; df -= ww * roundf(df / ww); if (fabsf(df) > 0.4f * arc) { ok = false; break; } slip[a] = df; }
        if (!ok) slip[0] = slip[1] = 0; } }
    for (int i = 0; i < n; i++) for (int r = 0; r < rows; r++) { const float w0 = (float)i / n, w1 = (float)(i + 1) / n, t0 = pc.t0 + (pc.t1 - pc.t0) * r / rows, t1 = pc.t0 + (pc.t1 - pc.t0) * (r + 1) / rows; V p0 = c.a + at(w0), p1 = c.a + at(w1); Face f; f.round = id; f.model = 0; f.file = -1; V ch = p1 - p0; const float cl = len(ch); ch = ch * (1 / cl);
        f.n = norm(cross(ch, c.d)); if (dot(f.n, c.na + c.nb) < 0) f.n = f.n * -1; f.d = dot(p0, f.n); f.p = { p0 + c.d * t0, p1 + c.d * t0, p1 + c.d * t1, p0 + c.d * t1 }; if ((dot(cross(f.p[1] - f.p[0], f.p[2] - f.p[0]), f.n) < 0) != M.cw) std::reverse(f.p.begin(), f.p.end()); bounds(f);
        TexInfo t = base; memset(t.name, 0, 32); memcpy(t.name, name.data(), std::min<size_t>(31, name.size())); t.next = -1; q2tex::Kind k = q2tex::matFor(lower(name)).k; t.flags &= ~(4 | 1); if (k == q2tex::K_SKY) t.flags |= 4; if (k == q2tex::K_LIGHT) t.flags |= 1;
        // unrolled: the point's place had the curve been the first wall going on past where it leaves it
        for (int a = 0; a < 2; a++) { V S{ base.v[a * 4], base.v[a * 4 + 1], base.v[a * 4 + 2] }; const float along = (-dot(S, b.ia) * (arc / n) + slip[a] / n) / cl, up = dot(S, c.d); V q = ch * along + c.d * up; V flat = c.a + b.ia * (b.setback - arc * w0); float want = dot(S, flat) + base.v[a * 4 + 3] + slip[a] * w0, off = want - dot(q, p0);
            float mn = 1e9f; for (V v : f.p) mn = std::min(mn, dot(v, q) + off); float fr = mn / 16 - floorf(mn / 16); if (fr < 0.004f) off += 0.08f; else if (fr > 0.996f) off -= 0.08f;   // (off a light sample's boundary, where rounding could go either way)
            t.v[a * 4] = q.x; t.v[a * 4 + 1] = q.y; t.v[a * 4 + 2] = q.z; t.v[a * 4 + 3] = off; }
        f.ti = f.orig = addTi(t);
        if (lit && !(t.flags & 4)) { float mn[2] = { 1e9f, 1e9f }, mx[2] = { -1e9f, -1e9f }; for (V q : f.p) for (int a = 0; a < 2; a++) { float s = q.x * t.v[a * 4] + q.y * t.v[a * 4 + 1] + q.z * t.v[a * 4 + 2] + t.v[a * 4 + 3]; mn[a] = std::min(mn[a], s); mx[a] = std::max(mx[a], s); }
            int b0[2], ex[2]; for (int a = 0; a < 2; a++) { b0[a] = (int)floorf(mn[a] / 16); ex[a] = (int)ceilf(mx[a] / 16) - b0[a] + 1; } V S{ t.v[0], t.v[1], t.v[2] }, T{ t.v[4], t.v[5], t.v[6] }; const float A = dot(S, ch), B = dot(S, c.d), C = dot(T, ch), D = dot(T, c.d), det = A * D - B * C;
            if (ex[0] > 0 && ex[1] > 0 && ex[0] <= 64 && ex[1] <= 64 && fabsf(det) > 1e-6f) { f.lit = true; f.ew = ex[0]; f.eh = ex[1]; f.light.resize((size_t)ex[0] * ex[1] * 3); const float s0 = dot(p0, S) + t.v[3], q0 = dot(p0, T) + t.v[7];
                for (int y = 0; y < ex[1]; y++) for (int x = 0; x < ex[0]; x++) { float ds = (b0[0] + x) * 16.0f - s0, dt = (b0[1] + y) * 16.0f - q0, u = (ds * D - dt * B) / det, v = (A * dt - C * ds) / det; u = std::max(0.0f, std::min(u, cl)); v = std::max(t0 + 0.5f, std::min(v, t1 - 0.5f)); const float w = w0 + (w1 - w0) * u / cl; V e = c.a + c.d * v;
                    V la = lightAt(c, false, e + b.ia * (b.setback * (1 - w) + 0.5f)), lb = lightAt(c, true, e + b.ib * (b.setback * w + 0.5f)), l = la * (1 - w) + lb * w; uint8_t* o = &f.light[((size_t)y * ex[0] + x) * 3]; o[0] = (uint8_t)std::min(255.0f, l.x + 0.5f); o[1] = (uint8_t)std::min(255.0f, l.y + 0.5f); o[2] = (uint8_t)std::min(255.0f, l.z + 0.5f); }
                f.au = 0.5f - b0[0]; f.av = 0.5f - b0[1]; } }
        out.push_back(std::move(f)); } }
    // an end with no floor or ceiling across it (the corner stops part way): closed off
    if (!c.out) for (int e = 0; e < 2; e++) { const TexInfo base = M.ti[M.f[e ? ps.back().fa : ps[0].fa].ti]; const std::string name = tex.empty() ? nameOf(base) : tex; const float t = e ? c.t1 : c.t0; const V nn = c.d * (e ? 1.0f : -1.0f); const V mid = c.a + c.d * t + (b.ia + b.ib) * (size * 0.12f); if (faceAt(nn * -1, dot(mid, nn * -1), mid, 1) >= 0) continue;
        Face f; f.round = id; f.file = -1; f.n = nn; f.d = dot(mid, nn); f.p.push_back(c.a + c.d * t); for (int i = 0; i <= n; i++) f.p.push_back(c.a + c.d * t + at((float)i / n)); if ((dot(cross(f.p[1] - f.p[0], f.p[2] - f.p[0]), f.n) < 0) != M.cw) std::reverse(f.p.begin(), f.p.end()); bounds(f);
        TexInfo x = base; memset(x.name, 0, 32); memcpy(x.name, name.data(), std::min<size_t>(31, name.size())); x.next = -1; V S = b.ia * 1.0f, T = norm(cross(nn, b.ia)); x.v[0] = S.x; x.v[1] = S.y; x.v[2] = S.z; x.v[3] = 0.3f - dot(S, c.a); x.v[4] = T.x; x.v[5] = T.y; x.v[6] = T.z; x.v[7] = 0.3f - dot(T, c.a); x.flags &= ~5; f.ti = f.orig = addTi(x);
        if (lit) { float mn[2] = { 1e9f, 1e9f }, mx[2] = { -1e9f, -1e9f }; for (V q : f.p) for (int a = 0; a < 2; a++) { float s = q.x * x.v[a * 4] + q.y * x.v[a * 4 + 1] + q.z * x.v[a * 4 + 2] + x.v[a * 4 + 3]; mn[a] = std::min(mn[a], s); mx[a] = std::max(mx[a], s); } int b0[2], ex[2]; for (int a = 0; a < 2; a++) { b0[a] = (int)floorf(mn[a] / 16); ex[a] = (int)ceilf(mx[a] / 16) - b0[a] + 1; }
            if (ex[0] <= 64 && ex[1] <= 64) { V l = lightAt(c, false, c.a + c.d * (e ? t - 1 : t + 1) + b.ia * size); f.lit = true; f.ew = ex[0]; f.eh = ex[1]; f.au = 0.5f - b0[0]; f.av = 0.5f - b0[1]; for (int i = 0; i < ex[0] * ex[1]; i++) { f.light.push_back((uint8_t)l.x); f.light.push_back((uint8_t)l.y); f.light.push_back((uint8_t)l.z); } } }
        out.push_back(std::move(f)); }
    return out;
}
// a flat convex shape cut by a line (keeping where dot(p, n) >= d), and one taken out of another (what's left, in convex pieces)
static std::vector<V> clip(const std::vector<V>& p, V n, float d) { std::vector<V> o; for (size_t i = 0; i < p.size(); i++) { V a = p[i], b = p[(i + 1) % p.size()]; float x = dot(a, n) - d, y = dot(b, n) - d; if (x >= -0.01f) o.push_back(a); if ((x > 0.01f && y < -0.01f) || (x < -0.01f && y > 0.01f)) o.push_back(a + (b - a) * (x / (x - y))); } std::vector<V> q; for (V v : o) if (q.empty() || len(v - q.back()) > 0.02f) q.push_back(v); while (q.size() > 1 && len(q[0] - q.back()) <= 0.02f) q.pop_back(); if (q.size() < 3) q.clear(); return q; }
static float area(const std::vector<V>& p) { V s; for (size_t i = 1; i + 1 < p.size(); i++) s = s + cross(p[i] - p[0], p[i + 1] - p[0]); return len(s) / 2; }
static std::vector<std::vector<V>> takeOut(std::vector<V> p, const std::vector<V>& hole, V n) {
    std::vector<std::vector<V>> out; std::vector<V> in = p; V c; for (V q : hole) c = c + q * (1.0f / hole.size()); std::vector<std::vector<V>> got;
    for (size_t i = 0; i < hole.size(); i++) { V a = hole[i], e = norm(cross(hole[(i + 1) % hole.size()] - a, n)); if (dot(c - a, e) > 0) e = e * -1; std::vector<V> o = clip(in, e, dot(a, e)); if (o.size() && area(o) > 0.2f) got.push_back(o); in = clip(in, e * -1, -dot(a, e)); if (in.empty() || area(in) < 0.2f) return { p }; }   // (nothing of it inside the hole: left whole)
    return got;
}
static void relight(Face& f, int from, const TexInfo& t) {   // a cut or realigned face's own light: the samples its shape and mapping t need, from the original's by their place
    f.light.clear(); if (!M.orig[from].lit || (t.flags & (4 | 8)) || f.p.size() < 3) { f.lit = false; return; } float mn[2] = { 1e9f, 1e9f }, mx[2] = { -1e9f, -1e9f }; for (V q : f.p) for (int a = 0; a < 2; a++) { float s = q.x * t.v[a * 4] + q.y * t.v[a * 4 + 1] + q.z * t.v[a * 4 + 2] + t.v[a * 4 + 3]; mn[a] = std::min(mn[a], s); mx[a] = std::max(mx[a], s); }
    int b0[2], ex[2]; for (int a = 0; a < 2; a++) { b0[a] = (int)floorf(mn[a] / 16); ex[a] = (int)ceilf(mx[a] / 16) - b0[a] + 1; } V S{ t.v[0], t.v[1], t.v[2] }, T{ t.v[4], t.v[5], t.v[6] }; const float det = dot(cross(S, T), f.n); if (ex[0] > 64 || ex[1] > 64 || fabsf(det) < 1e-6f) { f.lit = false; return; }
    const V ts = cross(T, f.n) * (1 / det), tt = cross(f.n, S) * (1 / det), nn = cross(S, T) * (1 / det); f.lit = true; f.ew = ex[0]; f.eh = ex[1]; f.light.resize((size_t)ex[0] * ex[1] * 3);
    for (int y = 0; y < ex[1]; y++) for (int x = 0; x < ex[0]; x++) { V l = lightOn(from, ts * ((b0[0] + x) * 16.0f - t.v[3]) + tt * ((b0[1] + y) * 16.0f - t.v[7]) + nn * f.d); uint8_t* o = &f.light[((size_t)y * ex[0] + x) * 3]; o[0] = (uint8_t)(l.x + 0.5f); o[1] = (uint8_t)(l.y + 0.5f); o[2] = (uint8_t)(l.z + 0.5f); }
}
static void rebuildRounds() {   // the map's own faces whole again, then every curve: outside ones first cut the walls back
    std::vector<int> ti((size_t)M.nBase); for (int i = 0; i < M.nBase; i++) ti[i] = M.f[i].ti; M.f = M.orig; for (int i = 0; i < M.nBase; i++) M.f[i].ti = ti[i]; int sx = M.sx, sy = M.sy, shelf = M.shelf;
    auto cut = [&](int k, const std::vector<std::vector<V>>& ps) { const int from = M.f[k].src >= 0 ? M.f[k].src : k; Face tmpl = M.f[k]; for (size_t q = 0; q < std::max<size_t>(1, ps.size()); q++) { Face f = tmpl; f.p = q < ps.size() ? ps[q] : std::vector<V>(); f.mod = true; if (f.p.size()) bounds(f); if (q == 0) M.f[k] = f; else { f.src = from; f.file = -1; M.f.push_back(f); } } };
    std::vector<Face> fills;
    for (const Round& r : M.rounds) { const Corner& c = M.corners[r.c]; if (!c.out) continue; const Bend b = bendOf(c, r.size); const int n = stripsFor(c, r); std::vector<V> arc; for (int i = 0; i <= n; i++) arc.push_back(c.a + onCurve(c, b, (float)i / n));
        for (int w = 0; w < 2; w++) { const V nn = w ? c.nb : c.na, ia = w ? b.ib : b.ia; const float d = w ? c.db : c.da; const float e = 0.3f; std::vector<V> hole = { c.a + c.d * c.t0 - ia * e, c.a + c.d * c.t0 + ia * r.size, c.a + c.d * c.t1 + ia * r.size, c.a + c.d * c.t1 - ia * e };
            for (int k = 0, m = (int)M.f.size(); k < m; k++) { const Face& f = M.f[k]; if (f.model != 0 || f.p.size() < 3 || dot(f.n, nn) < 0.999f || fabsf(f.d - d) > 0.3f || (M.ti[f.orig].flags & (0x10 | 0x20 | 8))) continue; auto ps = takeOut(f.p, hole, f.n); if (ps.size() == 1 && fabsf(area(ps[0]) - area(f.p)) < 0.1f) continue; cut(k, ps); } }
        for (int e = 0; e < 2; e++) { const float t = e ? c.t1 : c.t0; const V up = c.d * (e ? 1.0f : -1.0f), o = c.a + c.d * t; const float ud = dot(o, up);   // (each end: its own top or bottom loses the same corner; the floor or ceiling it stood against fills in)
            for (int i = 0; i < n; i++) { std::vector<V> tri = { o, arc[i] + c.d * t, arc[i + 1] + c.d * t }; for (int k = 0, m = (int)M.f.size(); k < m; k++) { const Face& f = M.f[k]; if (f.model != 0 || f.p.size() < 3 || dot(f.n, up) < 0.999f || fabsf(f.d - ud) > 0.3f) continue; auto ps = takeOut(f.p, tri, f.n); if (ps.size() == 1 && fabsf(area(ps[0]) - area(f.p)) < 0.1f) continue; cut(k, ps); } }
            const V fl = up * 1.0f; int g = -1; for (float q : { 1.0f, 4.0f }) for (V dir : { (b.ia + b.ib) * -1.0f, b.ia * -1.0f, b.ib * -1.0f }) if (g < 0) g = faceAt(fl * -1, -ud, o + norm(dir) * q, 0.3f); if (g < 0) continue; const V fn = up * -1;
            for (int i = 0; i < n; i++) { Face f = M.orig[g]; f.ti = M.f[g].ti; f.src = g; f.file = -1; f.mod = true; f.n = fn; f.d = dot(o, fn); f.p = { o, arc[i] + c.d * t, arc[i + 1] + c.d * t }; if ((dot(cross(f.p[1] - f.p[0], f.p[2] - f.p[0]), f.n) < 0) != M.cw) std::reverse(f.p.begin(), f.p.end()); bounds(f); relight(f, g, M.ti[f.orig]); fills.push_back(std::move(f)); } } }
    for (Face& f : fills) { if (f.lit) { const TexInfo& t = M.ti[f.orig]; float mn[2] = { 1e9f, 1e9f }; for (V q : f.p) for (int a = 0; a < 2; a++) mn[a] = std::min(mn[a], q.x * t.v[a * 4] + q.y * t.v[a * 4 + 1] + q.z * t.v[a * 4 + 2] + t.v[a * 4 + 3]); f.au = 0.5f - floorf(mn[0] / 16); f.av = 0.5f - floorf(mn[1] / 16); } M.f.push_back(std::move(f)); }
    const size_t firstNew = M.f.size() - fills.size(); for (int i = 0; i < (int)M.rounds.size(); i++) for (Face& f : curve(M.corners[M.rounds[i].c], M.rounds[i], i, true)) M.f.push_back(std::move(f));
    for (size_t i = firstNew; i < M.f.size(); i++) { Face& f = M.f[i];
        if (f.lit) { if (sx + f.ew + 1 > LW) { sx = 0; sy += shelf + 1; shelf = 0; } if (sy + f.eh + 1 > LW) { f.lit = false; f.light.clear(); } }
        if (f.lit) { for (int y = 0; y < f.eh; y++) for (int x = 0; x < f.ew; x++) memcpy(&M.lm[((size_t)(sy + y) * LW + sx + x) * 4], &f.light[((size_t)y * f.ew + x) * 3], 3); f.ax = sx; f.ay = sy; f.au += sx; f.av += sy; sx += f.ew + 1; shelf = std::max(shelf, f.eh); } }
}

// ---- what can be picked: the game's materials in groups, by names short enough to go under a swatch
struct Sw { const char* name; const char* label; }; struct Grp { const char* title; std::vector<Sw> s; };
static const std::vector<Grp> GROUPS = {
    { "Wood", { { "fcf/wood02", "Light" }, { "fcf/wood05", "Medium" }, { "fcf/wood06", "Red" }, { "fcf/wood08", "Weathered" }, { "fcf/wood10_dk", "Dark" }, { "fcf/wood", "Plain" } } },
    { "Rock", { { "fcf/mine02", "Sandy" }, { "fcf/mine05_1", "Grey" }, { "fcf/mine05_2", "Ochre" }, { "fcf/mine07_3", "Dark" }, { "fcf/mine07_4", "Pale" }, { "fcf/mine08", "Slate" }, { "fcf/mine13", "Red" }, { "fcf/rock", "Brown" } } },
    { "Stone and concrete", { { "fcf/stone", "Stone" }, { "fcf/brick", "Brick" }, { "fcf/flat", "Concrete" }, { "fcf/panel", "Panelling" } } },
    { "Steel", { { "fcf/wswall", "Plates" }, { "fcf/wall1", "Warm plates" }, { "fcf/metal", "Rusty" }, { "fcf/support", "Girder" }, { "fcf/wsupprt", "Banded" }, { "fcf/floor", "Tread" }, { "fcf/grate", "Grating" }, { "fcf/plat", "Lift deck" } } },
    { "Fittings", { { "fcf/ceil", "Ceiling" }, { "fcf/vent", "Vent" }, { "fcf/grnx", "Machine" }, { "fcf/station", "Terminal" }, { "fcf/button0", "Red button" }, { "fcf/button1", "Green button" }, { "fcf/light", "Lamp" }, { "fcf/redlt", "Red lamp" } } },
    { "Windows, water and sky", { { "fcf/window1", "Four panes" }, { "fcf/wndow", "Many panes" }, { "fcf/windowc", "One pane" }, { "fcf/water", "Water" }, { "fcf/sky", "Sky" } } },
};
static std::vector<std::string> mapTex;   // the map's own textures, most used first
static std::string prettyName(const std::string& n) { for (auto& g : GROUPS) for (auto& s : g.s) if (n == s.name) return std::string(s.label) + " (" + lower(g.title) + ")"; return n; }

// ---- drawing
static SDL_Window* win; static int WW = 1360, HH = 820; static float UI = 1;   // (sizes in drawable pixels)
static GLuint progW, progU, vaoW, vboW, eboW, vaoU, vboU, vaoL, vboL, lmTex, fontTex, whiteTex;
struct Tex { GLuint id = 0; float world = 64; }; static std::map<std::string, Tex> texs;
struct UV { float x, y, u, v, r, g, b, a, k; };   // (a 2D corner; k 0: colour, 1: a picture, 2: letters)
struct Cmd { GLuint tex; int first, n; }; static std::vector<UV> ui; static std::vector<Cmd> cmds;
static GLuint shader(GLenum t, const char* s) { GLuint h = pCreateShader(t); pShaderSource(h, 1, &s, nullptr); pCompileShader(h); GLint ok = 0; pGetShaderiv(h, GL_COMPILE_STATUS, &ok); if (!ok) { char l[1000]; pGetShaderInfoLog(h, 1000, nullptr, l); fprintf(stderr, "shader: %s\n", l); } return h; }
static GLuint program(const char* v, const char* f) { GLuint p = pCreateProgram(); pAttachShader(p, shader(GL_VERTEX_SHADER, v)); pAttachShader(p, shader(GL_FRAGMENT_SHADER, f)); pLinkProgram(p); return p; }
static Tex& texOf(const std::string& n) {
    auto it = texs.find(n); if (it != texs.end()) return it->second; Tex t; const int TW = 128; std::vector<uint8_t> px((size_t)TW * TW * 4); int ww = 64;
    if (!q2tex::make(n, px.data(), TW, ww)) { ww = 64; q2tex::standIn(n, px.data(), TW); }
    t.world = (float)ww; glGenTextures(1, &t.id); glBindTexture(GL_TEXTURE_2D, t.id); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, TW, TW, 0, GL_RGBA, GL_UNSIGNED_BYTE, px.data()); pGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); return texs[n] = t;
}
static void initGL() {
    progW = program("#version 330 core\nlayout(location=0) in vec3 aP; layout(location=1) in vec2 aS; layout(location=2) in vec2 aL; layout(location=3) in float aB; uniform mat4 uM; uniform float uW; out vec2 vS, vL; out float vB; void main(){ vS=aS/uW; vL=aL; vB=aB; gl_Position=uM*vec4(aP,1.0); }",
        "#version 330 core\nin vec2 vS, vL; in float vB; uniform sampler2D uT, uL; uniform float uFlat, uShine; uniform vec4 uC; out vec4 o; void main(){ if(uC.a>0.0){ o=uC; return; } vec3 l=texture(uL,vL).rgb*2.0; if(vB<0.99) l=vec3(vB); if(uShine>0.0) l=vec3(uShine); l=mix(l, max(l, vec3(0.85)), uFlat); o=vec4(texture(uT,vS).rgb*l, -uC.a); }");
    progU = program("#version 330 core\nlayout(location=0) in vec2 aP; layout(location=1) in vec2 aS; layout(location=2) in vec4 aC; layout(location=3) in float aK; uniform vec2 uR; out vec2 vS; out vec4 vC; out float vK; void main(){ vS=aS; vC=aC; vK=aK; gl_Position=vec4(aP.x/uR.x*2.0-1.0, 1.0-aP.y/uR.y*2.0, 0.0, 1.0); }",
        "#version 330 core\nin vec2 vS; in vec4 vC; in float vK; uniform sampler2D uT; out vec4 o; void main(){ vec4 t=texture(uT,vS); if(vK<0.5) o=vC; else if(vK<1.5) o=vec4(t.rgb,1.0)*vC; else { float w=max(fwidth(t.r),0.002)*0.75; o=vec4(vC.rgb, vC.a*smoothstep(0.5-w,0.5+w,t.r)); } }");
    for (GLuint* p : { &vaoW, &vaoU, &vaoL }) pGenVertexArrays(1, p); for (GLuint* p : { &vboW, &eboW, &vboU, &vboL }) pGenBuffers(1, p);
    auto attr = [](GLuint i, int n, int st, int at) { pEnableVertexAttribArray(i); pVertexAttribPointer(i, n, GL_FLOAT, GL_FALSE, st * 4, (void*)(size_t)(at * 4)); };
    pBindVertexArray(vaoW); pBindBuffer(GL_ARRAY_BUFFER, vboW); pBindBuffer(GL_ELEMENT_ARRAY_BUFFER, eboW); attr(0, 3, 8, 0); attr(1, 2, 8, 3); attr(2, 2, 8, 5); attr(3, 1, 8, 7);
    pBindVertexArray(vaoL); pBindBuffer(GL_ARRAY_BUFFER, vboL); attr(0, 3, 3, 0);
    pBindVertexArray(vaoU); pBindBuffer(GL_ARRAY_BUFFER, vboU); attr(0, 2, 9, 0); attr(1, 2, 9, 2); attr(2, 4, 9, 4); attr(3, 1, 9, 8);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1); glGenTextures(1, &fontTex); glBindTexture(GL_TEXTURE_2D, fontTex); glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, FNT_W, FNT_H, 0, GL_RED, GL_UNSIGNED_BYTE, FNT_SDF); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    uint8_t w[4] = { 255, 255, 255, 255 }; glGenTextures(1, &whiteTex); glBindTexture(GL_TEXTURE_2D, whiteTex); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, w); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glGenTextures(1, &lmTex);
}

// ---- state
struct Edit { std::vector<std::pair<int, int>> was, now; std::vector<Round> rWas, rNow; };   // (face, texinfo; the rounded corners)
static bool roundTool = false; static float roundSize = 32; static int hoverCorner = -1, cur = -1;
static std::vector<Edit> undoS, redoS; static std::vector<char> sel; static int nSel = 0; static int selMode = 1; static bool flatLight = false, dirty = false, meshOld = true, running = true;
static bool hadEdits = false; static std::string brush, hoverSw, toast; static uint32_t toastAt = 0; static int hoverFace = -1; static V cam; static float yaw = 0, pitch = 0, scroll = 0, scrollMax = 0; static int modal = 0; static std::string pendingOpen;
static std::vector<std::string> found; static float speed = 420;
static std::vector<int> firstV;
static void say(const std::string& s) { toast = s; toastAt = SDL_GetTicks(); }
static const std::string faceTex(int f) { return nameOf(M.ti[M.f[f].ti]); }
static void countTex() { std::map<std::string, int> c; for (int i = 0; i < M.nBase; i++) c[nameOf(M.ti[M.f[i].orig])]++; std::vector<std::pair<int, std::string>> v; for (auto& [n, k] : c) v.push_back({ -k, n }); std::sort(v.begin(), v.end()); mapTex.clear(); for (auto& [k, n] : v) mapTex.push_back(n); }
static bool commit(const std::vector<int>& T, const std::vector<Round>& rn);
static void clearSel() { sel.assign(M.f.size(), 0); nSel = 0; }
static void upload() {   // the map's corners once: place, texture s and t in map units, light, brightness
    std::vector<float> v; firstV.clear(); for (auto& f : M.f) { firstV.push_back((int)(v.size() / 8)); const TexInfo &t = M.ti[f.orig], &w = M.ti[f.ti]; float b = f.lit ? 1.0f : std::min(0.98f, 0.72f + 0.2f * f.n.z + 0.04f * fabsf(f.n.x));
        for (V p : f.p) { float s = p.x * t.v[0] + p.y * t.v[1] + p.z * t.v[2] + t.v[3], q = p.x * t.v[4] + p.y * t.v[5] + p.z * t.v[6] + t.v[7]; float r[8] = { p.x, p.y, p.z, p.x * w.v[0] + p.y * w.v[1] + p.z * w.v[2] + w.v[3], p.x * w.v[4] + p.y * w.v[5] + p.z * w.v[6] + w.v[7], f.lit ? (f.au + s / 16) / LW : 0.5f / LW, f.lit ? (f.av + q / 16) / LW : 0.5f / LW, b }; v.insert(v.end(), r, r + 8); } }
    pBindBuffer(GL_ARRAY_BUFFER, vboW); pBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(v.size() * 4), v.data(), GL_STATIC_DRAW);
    glBindTexture(GL_TEXTURE_2D, lmTex); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, LW, LW, 0, GL_RGBA, GL_UNSIGNED_BYTE, M.lm.data()); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
}
// the edits as a small text file beside the painted map (map_tex.paint), by place rather than by number, so they go back on
// the original as edits to go on with, and on the same map built again, wherever its surfaces are where they were
static std::string paintPath() { fs::path p(savePath()); return p.replace_extension(".paint").string(); }
static bool savePaint() {
    FILE* f = fopen(paintPath().c_str(), "w"); if (!f) return false; fprintf(f, "fcfpaint 1\nmap %s\n", fs::path(M.path).filename().string().c_str());
    for (int i = 0; i < M.nBase; i++) if (M.f[i].ti != M.orig[i].ti) { const TexInfo& t = M.ti[M.f[i].ti]; const Face& o = M.orig[i]; fprintf(f, "face %s %d %.4f %.4f %.4f %.3f", nameOf(t).c_str(), (int)o.p.size(), o.n.x, o.n.y, o.n.z, o.d); for (float v : t.v) fprintf(f, " %.6g", v); for (V q : o.p) fprintf(f, " %.2f %.2f %.2f", q.x, q.y, q.z); fprintf(f, "\n"); }
    for (const Round& r : M.rounds) { const Corner& c = M.corners[r.c]; V m = c.a + c.d * ((c.t0 + c.t1) / 2); fprintf(f, "round %.2f %.2f %.2f %.4f %.4f %.4f %.4f %.4f %.4f %g %d %d %s\n", m.x, m.y, m.z, c.na.x, c.na.y, c.na.z, c.nb.x, c.nb.y, c.nb.z, r.size, r.strips, (int)r.other, r.tex.empty() ? "-" : r.tex.c_str()); }
    return fclose(f) == 0;
}
static int loadPaint(const std::string& path, int& all) {   // how much of it went on, as one edit (undone, it's the plain map)
    std::vector<uint8_t> b; if (!readAll(path, b)) return -1; std::string s(b.begin(), b.end()); if (s.compare(0, 8, "fcfpaint") != 0) return -1; std::vector<int> T((size_t)M.nBase); for (int i = 0; i < M.nBase; i++) T[i] = M.f[i].ti; std::vector<Round> rn; int on = 0; all = 0; size_t at = 0;
    while (at < s.size()) { size_t e = s.find('\n', at); if (e == std::string::npos) e = s.size(); std::string l = s.substr(at, e - at); at = e + 1; const char* q = l.c_str(); char nm[64]; int n = 0, u = 0; V nn; float d = 0, v[8];
        if (sscanf(q, "face %63s %d %f %f %f %f %f %f %f %f %f %f %f %f%n", nm, &n, &nn.x, &nn.y, &nn.z, &d, v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6, v + 7, &u) == 14 && n >= 3 && n < 200) { all++; q += u; Face old; old.n = nn; old.d = d; for (int k = 0; k < n; k++) { V p; if (sscanf(q, " %f %f %f%n", &p.x, &p.y, &p.z, &u) != 3) break; q += u; old.p.push_back(p); } if ((int)old.p.size() != n) continue; bool hit = false;
            for (int i = 0; i < M.nBase; i++) { const Face& f = M.orig[i]; if (dot(f.n, nn) < 0.999f || fabsf(f.d - d) > 0.3f) continue; V c; for (V p : f.p) c = c + p * (1.0f / f.p.size()); if (!inside(old, c, 0.1f)) continue; T[i] = texinfoFor(f.orig, nm, v); hit = true; } on += hit; }
        else { V m, a, c; float sz; int st = 0, ot = 0; if (sscanf(q, "round %f %f %f %f %f %f %f %f %f %f %d %d %63s", &m.x, &m.y, &m.z, &a.x, &a.y, &a.z, &c.x, &c.y, &c.z, &sz, &st, &ot, nm) != 13) continue; all++;
            for (int i = 0; i < (int)M.corners.size(); i++) { const Corner& k = M.corners[i]; const bool same = dot(k.na, a) > 0.999f && dot(k.nb, c) > 0.999f, turned = dot(k.na, c) > 0.999f && dot(k.nb, a) > 0.999f; if (!same && !turned) continue; float t = dot(m, k.d); if (t < k.t0 || t > k.t1 || len(k.a + k.d * t - m) > 0.5f) continue; rn.push_back({ i, sz, strcmp(nm, "-") ? nm : "", st, turned ? !ot : ot != 0 }); on++; break; } } }
    commit(T, rn); return on;
}
static bool openOne(const std::string& p) { std::string e = openMap(p); if (!e.empty()) { say(e); return false; } cam = M.start; yaw = M.yaw; pitch = 0; undoS.clear(); redoS.clear(); dirty = false; hoverCorner = cur = -1; roundTool = false; clearSel(); countTex(); upload(); meshOld = true; hoverFace = -1; scroll = 0; brush.clear(); say("Click a wall, floor or ceiling to select it"); SDL_SetWindowTitle(win, ("fcf_texpaint: " + fs::path(p).filename().string()).c_str()); return true; }
static bool doOpen(const std::string& p) {   // a painted map with its edits kept, or the original of one: the original, with the edits on it
    fs::path f(p); std::error_code ec; const std::string st = f.stem().string(); const bool tex = st.size() > 4 && st.substr(st.size() - 4) == "_tex"; fs::path note = f.parent_path() / ((tex ? st : st + "_tex") + ".paint"), from = f;
    std::vector<uint8_t> b; if (readAll(note.string(), b)) { std::string s(b.begin(), b.end()); size_t a = s.find("\nmap "), z = a == std::string::npos ? a : s.find('\n', a + 1); if (z != std::string::npos) from = f.parent_path() / s.substr(a + 5, z - a - 5); if (!tex) from = f; if (!fs::exists(from, ec)) { from = f; note.clear(); } } else note.clear();
    if (!openOne(from.string())) return false; if (note.empty()) return true; int all = 0, on = loadPaint(note.string(), all); if (on < 0) return true; dirty = false; say(on == all ? "Your edits are back on it. Undo for the plain map" : std::to_string(on) + " of " + std::to_string(all) + " edits still fit this map"); if (on != all) dirty = true; return true;
}
static void wantOpen(const std::string& p) { if (dirty) { pendingOpen = p; modal = 1; } else if (p.empty()) { M.ok = false; hadEdits = false; toast.clear(); } else doOpen(p); }
static void doSave() { if (!M.ok) return; std::string o = savePath(); if (saveMap(o)) { savePaint(); dirty = false; say("Saved " + fs::path(o).filename().string() + " next to the original"); } else say("Couldn't write " + o); }
static void findMaps() {   // where maps are likely to be: here, the game's folders, Downloads, Desktop, home
    found.clear(); std::vector<fs::path> d; std::error_code ec; fs::path cwd = fs::current_path(ec); d = { cwd, cwd / "gauntlet", cwd / "maps" }; if (char* b = SDL_GetBasePath()) { fs::path e(b); SDL_free(b); d.push_back(e); d.push_back(e / "gauntlet"); }
    if (const char* h = getenv("HOME")) for (const char* s : { "Downloads", "Desktop", "Documents", "" }) d.push_back(fs::path(h) / s);
    std::set<std::string> seen; std::vector<std::pair<fs::file_time_type, std::string>> v;
    for (auto& p : d) for (auto it = fs::directory_iterator(p, ec); !ec && it != fs::directory_iterator(); it.increment(ec)) { if (lower(it->path().extension().string()) != ".bsp") continue; std::error_code e2; std::string c = fs::canonical(it->path(), e2).string(); if (e2 || !seen.insert(c).second) continue; v.push_back({ fs::last_write_time(it->path(), e2), c }); }
    std::sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.first > b.first; }); for (auto& x : v) found.push_back(x.second);
}

// ---- picking
static bool rayFace(const Face& f, V o, V d, float& t) { if (f.p.size() < 3) return false;   // (from the front only: from outside, the walls facing away don't hide the rooms)
    float dn = dot(d, f.n); if (dn > -1e-6f) return false; float k = (f.d - dot(o, f.n)) / dn; if (k < 0.5f || k >= t) return false; V p = o + d * k; int pos = 0, neg = 0;
    for (size_t i = 0; i < f.p.size(); i++) { V a = f.p[i], b = f.p[(i + 1) % f.p.size()]; float c = dot(cross(b - a, p - a), f.n); if (c > 0.01f) pos++; else if (c < -0.01f) neg++; }
    if (pos && neg) return false; t = k; return true;
}
static void camAxes(V& f, V& r, V& u) { f = { cosf(yaw) * cosf(pitch), sinf(yaw) * cosf(pitch), sinf(pitch) }; r = { sinf(yaw), -cosf(yaw), 0 }; u = cross(r, f); }
static float panelW() { return 352 * UI; }
static float viewW() { return WW - panelW(); }
static const float FOV = 1.35f;   // (across, on the 3D side)
static V pickP; static int pick(float mx, float my) { if (!M.ok || mx < 0 || mx >= viewW() || my < 0 || my >= HH) return -1; V f, r, u; camAxes(f, r, u); float tx = tanf(FOV / 2), ty = tx * HH / viewW(); V d = norm(f + r * ((mx / viewW() * 2 - 1) * tx) + u * ((1 - my / HH * 2) * ty)); float t = 1e9f; int b = -1; for (int i = 0; i < (int)M.f.size(); i++) if (rayFace(M.f[i], cam, d, t)) b = i; pickP = cam + d * t; return b; }
static std::vector<int> spread(int f0) {   // a click's faces: the piece; the wall it's part of (same plane, same texture, touching); or all with its texture
    std::vector<int> out; if (f0 < 0) return out; if (M.f[f0].round >= 0 && selMode < 2) { for (int i = M.nBase; i < (int)M.f.size(); i++) if (M.f[i].round == M.f[f0].round) out.push_back(i); return out; } if (selMode == 0) return { f0 }; const std::string n = faceTex(f0); if (selMode == 2) { for (int i = 0; i < (int)M.f.size(); i++) if (faceTex(i) == n) out.push_back(i); return out; }
    const Face& a = M.f[f0]; std::vector<int> c; for (int i = 0; i < (int)M.f.size(); i++) if (i != f0 && M.f[i].model == a.model && dot(M.f[i].n, a.n) > 0.999f && fabsf(M.f[i].d - a.d) < 0.5f && faceTex(i) == n) c.push_back(i);
    out.push_back(f0); for (size_t k = 0; k < out.size(); k++) { const Face& x = M.f[out[k]]; for (size_t i = 0; i < c.size();) { const Face& y = M.f[c[i]]; const float e = 1;
        // touching along an edge, not only at a corner: they overlap in at least one direction by more than the slack
        float ox = std::min(x.hi.x, y.hi.x) - std::max(x.lo.x, y.lo.x), oy = std::min(x.hi.y, y.hi.y) - std::max(x.lo.y, y.lo.y), oz = std::min(x.hi.z, y.hi.z) - std::max(x.lo.z, y.lo.z);
        if (ox > -e && oy > -e && oz > -e && std::max(ox, std::max(oy, oz)) > 2) { out.push_back(c[i]); c[i] = c.back(); c.pop_back(); } else i++; } }
    return out;
}
static void selectAt(int f, bool add) {
    std::vector<int> v = spread(f); if (!add) { bool same = f >= 0 && sel[f] && (int)v.size() == nSel; clearSel(); if (same) return; } if (f < 0) return; const bool on = !sel[f];
    for (int i : v) if (!!sel[i] != on) { sel[i] = on; nSel += on ? 1 : -1; }
}
static bool sameRounds(const std::vector<Round>& a, const std::vector<Round>& b) { if (a.size() != b.size()) return false; for (size_t i = 0; i < a.size(); i++) if (a[i].c != b[i].c || a[i].size != b[i].size || a[i].tex != b[i].tex || a[i].strips != b[i].strips || a[i].other != b[i].other) return false; return true; }
static int roundOn(int c) { for (int i = 0; i < (int)M.rounds.size(); i++) if (M.rounds[i].c == c) return i; return -1; }
static void selectCur() { clearSel(); int r = cur < 0 ? -1 : roundOn(cur); if (r < 0) { cur = -1; return; } for (int i = M.nBase; i < (int)M.f.size(); i++) if (M.f[i].round == r) { sel[i] = 1; nSel++; } }   // (the corner being shaped: cur)
static void refresh(const std::vector<Round>& now) {   // the curves drawn again (they follow their wall's texture); what's selected stays so
    if (now.empty() && M.rounds.empty()) { upload(); meshOld = true; return; } const bool same = now.size() == M.rounds.size(); M.rounds = now; rebuildRounds(); std::vector<char> old = sel; sel.assign(M.f.size(), 0); nSel = 0; for (size_t i = 0; i < sel.size() && i < old.size(); i++) if (old[i] && ((int)i < M.nBase || same)) { sel[i] = 1; nSel++; } hoverFace = -1; upload(); meshOld = true; if (roundTool) selectCur();
}
// 5.8.7 the user: "the textures need to aligh properly from one surface to the next": a surface's texture carried on over
// the edge it shares with the next, as if the two were one sheet folded there; round a curve, by the way round it
static bool lineAuto = true;
static void fold(const float* A, V na, V a, V d, V ia, V ib, float extra, float* B) {   // (from a wall reaching away along ia to one along ib, over the line a + d*t)
    (void)na; for (int k = 0; k < 2; k++) { V S{ A[k * 4], A[k * 4 + 1], A[k * 4 + 2] }; const float g = -dot(S, ia); V q = d * dot(S, d) + ib * g; B[k * 4] = q.x; B[k * 4 + 1] = q.y; B[k * 4 + 2] = q.z; B[k * 4 + 3] = dot(S, a) + A[k * 4 + 3] + g * extra - dot(q, a); }
}
static bool upright(const float* v, V n) { if (fabsf(n.z) > 0.7f) return true; V a{ v[0], v[1], v[2] }, b{ v[4], v[5], v[6] }; return fabsf(a.z) < 0.02f * len(a) || fabsf(b.z) < 0.02f * len(b); }   // (on a wall: not laid at an angle, as round an arch)
static int lineUp(std::vector<int>& T, const std::vector<char>& in) {   // T: each face's texinfo; those in: brought into line, from a neighbour that isn't, else from the biggest of them
    const int n = M.nBase; std::map<std::string, int> ids; std::vector<int> id(n); for (int i = 0; i < n; i++) id[i] = ids.emplace(nameOf(M.ti[T[i]]), (int)ids.size()).first->second; auto usable = [&](int i) { return M.orig[i].model == 0 && !(M.ti[M.orig[i].orig].flags & (4 | 8 | 0x10 | 0x20)) && upright(M.ti[T[i]].v, M.orig[i].n); };
    std::vector<std::vector<std::pair<int, int>>> cor(n); for (int c = 0; c < (int)M.corners.size(); c++) if (fabsf(M.corners[c].d.z) > 0.98f) for (const Piece& p : M.corners[c].ps) { cor[p.fa].push_back({ c, p.fb }); cor[p.fb].push_back({ c, p.fa }); }
    std::vector<char> done(n, 0); std::vector<float> ar(n); std::vector<int> order; for (int i = 0; i < n; i++) if (in[i] && usable(i)) { ar[i] = area(M.orig[i].p); order.push_back(i); } std::sort(order.begin(), order.end(), [&](int a, int b) { return ar[a] > ar[b]; }); int moved = 0;
    auto gap = [](const Face& x, const Face& y) { float ox = std::max(x.lo.x, y.lo.x) - std::min(x.hi.x, y.hi.x), oy = std::max(x.lo.y, y.lo.y) - std::min(x.hi.y, y.hi.y), oz = std::max(x.lo.z, y.lo.z) - std::min(x.hi.z, y.hi.z); return std::max(ox, std::max(oy, oz)); };
    auto flat = [&](int a, int b) { const Face &x = M.orig[a], &y = M.orig[b]; return id[a] == id[b] && dot(x.n, y.n) > 0.999f && fabsf(x.d - y.d) < 0.5f && gap(x, y) < (fabsf(x.n.z) < 0.7f ? 160.0f : 1.0f); };   // (a wall goes on past a doorway)
    auto give = [&](int to, const float* tm) { bool diff = false; const float* was = M.ti[T[to]].v; for (V p : M.orig[to].p) for (int k = 0; k < 2; k++) diff = diff || fabsf(p.x * (was[k * 4] - tm[k * 4]) + p.y * (was[k * 4 + 1] - tm[k * 4 + 1]) + p.z * (was[k * 4 + 2] - tm[k * 4 + 2]) + was[k * 4 + 3] - tm[k * 4 + 3]) > 0.05f; if (diff) { float cp[8]; memcpy(cp, tm, 32); T[to] = texinfoFor(M.orig[to].orig, nameOf(M.ti[T[to]]), cp); moved++; } done[to] = 1; };
    auto over = [&](int c, int from, float* tm) { const Corner& q = M.corners[c]; int ri = -1; for (int k = 0; k < (int)M.rounds.size(); k++) if (M.rounds[k].c == c) ri = k; const Bend b = bendOf(q, ri >= 0 ? M.rounds[ri].size : 8); const float extra = ri >= 0 ? b.radius * b.sweep - 2 * b.setback : 0; const bool A = dot(M.orig[from].n, q.na) > 0.999f; fold(M.ti[T[from]].v, M.orig[from].n, q.a, q.d, A ? b.ia : b.ib, A ? b.ib : b.ia, extra, tm); };
    for (int seed : order) { if (done[seed]) continue; float tm[8]; std::vector<int> q[2];   // (first along a wall, then round its corners)
        bool got = false; for (int i = 0; i < n && !got; i++) if (!in[i] && usable(i) && flat(i, seed)) { memcpy(tm, M.ti[T[i]].v, 32); got = true; } for (auto& [c, o] : cor[seed]) if (!got && !in[o] && id[o] == id[seed]) { over(c, o, tm); got = true; } if (got) give(seed, tm); else done[seed] = 1; q[0].push_back(seed);
        size_t h0 = 0, h1 = 0; while (h0 < q[0].size() || h1 < q[1].size()) { const bool along = h0 < q[0].size(); if (along) { int f = q[0][h0++]; for (int i : order) if (!done[i] && flat(f, i)) { memcpy(tm, M.ti[T[f]].v, 32); give(i, tm); q[0].push_back(i); } q[1].push_back(f); } else { int f = q[1][h1++]; for (auto& [c, o] : cor[f]) if (in[o] && !done[o] && usable(o) && id[o] == id[f]) { over(c, f, tm); give(o, tm); q[0].push_back(o); } } } }
    return moved;
}
static bool commit(const std::vector<int>& T, const std::vector<Round>& rn) { Edit e; e.rWas = M.rounds; e.rNow = rn; for (int i = 0; i < M.nBase; i++) if (T[i] != M.f[i].ti) { e.was.push_back({ i, M.f[i].ti }); e.now.push_back({ i, T[i] }); } if (e.was.empty() && sameRounds(e.rWas, e.rNow)) return false; for (auto& [i, t] : e.now) M.f[i].ti = t; undoS.push_back(std::move(e)); redoS.clear(); dirty = true; refresh(rn); return true; }
static std::vector<int> tiNow() { std::vector<int> T((size_t)M.nBase); for (int i = 0; i < M.nBase; i++) T[i] = M.f[i].ti; return T; }
static std::vector<char> baseOf(const std::vector<int>& v) { std::vector<char> in((size_t)M.nBase, 0); for (int i : v) { if (M.f[i].round >= 0) continue; in[M.f[i].src >= 0 ? M.f[i].src : i] = 1; } return in; }
static void lineSel(bool all) { std::vector<int> T = tiNow(), v; if (all) for (int i = 0; i < M.nBase; i++) v.push_back(i); else for (int i = 0; i < (int)sel.size(); i++) if (sel[i]) v.push_back(i); int k = lineUp(T, baseOf(v)); if (commit(T, M.rounds)) say("Lined up " + std::to_string(k) + (k == 1 ? " piece" : " pieces")); else say("Already in line"); }
static void adjust(int what, float x, float y) {   // the selection's texture by hand: 0 moved x, y texels; 1 turned a quarter; 2 scaled by x (about its middle)
    std::vector<int> T = tiNow(), v; for (int i = 0; i < (int)sel.size(); i++) if (sel[i]) v.push_back(i); std::vector<char> in = baseOf(v); V c; int k = 0; for (int i = 0; i < M.nBase; i++) if (in[i]) { c = c + (M.orig[i].lo + M.orig[i].hi) * 0.5f; k++; } if (!k) return; c = c * (1.0f / k);
    for (int i = 0; i < M.nBase; i++) if (in[i]) { float t[8], o[8]; memcpy(t, M.ti[T[i]].v, 32); memcpy(o, t, 32); auto at = [&](const float* q, int a) { return c.x * q[a * 4] + c.y * q[a * 4 + 1] + c.z * q[a * 4 + 2] + q[a * 4 + 3]; }; const float s = at(o, 0), q = at(o, 1);
        if (what == 0) { t[3] += x; t[7] += y; } else { for (int a = 0; a < 3; a++) { t[a] = what == 1 ? -o[4 + a] : o[a] / x; t[4 + a] = what == 1 ? o[a] : o[4 + a] / x; } t[3] = 0; t[7] = 0; t[3] = s - at(t, 0); t[7] = q - at(t, 1); }
        for (int a = 0; a < 2; a++) { float mn = 1e9f, mx = -1e9f; for (V p : M.orig[i].p) { float z = p.x * t[a * 4] + p.y * t[a * 4 + 1] + p.z * t[a * 4 + 2]; mn = std::min(mn, z); mx = std::max(mx, z); } if (mx - mn > 1000) { say("That's as small as this surface's light allows"); return; } }
        T[i] = texinfoFor(M.orig[i].orig, nameOf(M.ti[T[i]]), t); }
    commit(T, M.rounds);
}
static void setFaces(const std::vector<int>& v, const std::string& name, bool original) {
    std::vector<int> T = tiNow(); std::vector<Round> rn = M.rounds; std::vector<char> in = baseOf(v); for (int i : v) if (M.f[i].round >= 0) rn[M.f[i].round].tex = original ? "" : name;
    for (int i = 0; i < M.nBase; i++) if (in[i]) T[i] = original ? M.f[i].orig : texinfoFor(M.f[i].orig, name, M.ti[T[i]].v); if (lineAuto && !original) lineUp(T, in); commit(T, rn);
}
static void setRounds(const std::vector<Round>& n) { Edit e; e.rWas = M.rounds; e.rNow = n; if (sameRounds(e.rWas, e.rNow)) return; undoS.push_back(std::move(e)); redoS.clear(); dirty = true; refresh(n); }
static void pickCorner(int c) {   // a click: a square corner is rounded at this size; either way it's the one being shaped
    if (c < 0) { cur = -1; clearSel(); return; } int i = roundOn(c); cur = c; if (i >= 0) { roundSize = M.rounds[i].size; selectCur(); return; }
    float s = fits(c, roundSize); if (s <= 0) { cur = -1; clearSel(); say("There isn't room to round that corner"); return; } std::vector<Round> n = M.rounds; n.push_back({ c, s, "", 0, false }); setRounds(n); if (s < roundSize - 0.1f) say("Rounded, but smaller: that's all the wall there is");
}
static void shape(int what, float by) {   // the corner being shaped: 0 its size, 1 its strips, 2 which wall it carries on, 3 square again
    int i = cur < 0 ? -1 : roundOn(cur); if (i < 0) { if (what == 0) roundSize = std::max(4.0f, std::min(256.0f, roundSize + by)); return; } std::vector<Round> n = M.rounds; Round& r = n[i];
    if (what == 0) { float s = std::max(4.0f, std::min(256.0f, r.size + by)); s = by > 0 ? fits(cur, s) : s; if (by > 0 && s <= r.size) { say("That's all the wall there is"); return; } r.size = roundSize = s; }
    else if (what == 1) { r.strips = std::max(1, std::min(32, stripsFor(M.corners[cur], r) + (int)by)); } else if (what == 2) { r.other = !r.other; r.tex.clear(); } else { n.erase(n.begin() + i); cur = -1; } setRounds(n);
}
static void roundAll(bool outToo) {   // every upright corner with room for this size, but not the short ones of steps and ledges
    std::vector<Round> n = M.rounds; int k = 0; for (int c = 0; c < (int)M.corners.size(); c++) { const Corner& q = M.corners[c]; if ((q.out && !outToo) || q.d.z < 0.9f || q.t1 - q.t0 < 64 || roundOn(c) >= 0 || fits(c, roundSize) < roundSize - 0.1f) continue; n.push_back({ c, roundSize, "", 0, false }); std::vector<Round> keep = M.rounds; k++; (void)keep; }
    // two on one narrow wall can both fit alone but not together: the later is dropped
    std::vector<Round> was = M.rounds, ok = was; for (size_t i = was.size(); i < n.size(); i++) { M.rounds = ok; if (fits(n[i].c, roundSize) >= roundSize - 0.1f) ok.push_back(n[i]); else k--; } M.rounds = was; setRounds(ok); say(k ? "Rounded " + std::to_string(k) + (k == 1 ? " corner" : " corners") : "No more corners have room for this size");
}
static int cornerAt(int f, V p) {   // the corner nearest a place on a wall
    if (f < 0) return -1; if (M.f[f].round >= 0) return M.rounds[M.f[f].round].c; int best = -1; float bd = 128; for (int i = 0; i < (int)M.corners.size(); i++) { const Corner& c = M.corners[i]; const V n = M.f[f].n; const float d = M.f[f].d; if (!((dot(n, c.na) > 0.999f && fabsf(d - c.da) < 0.3f) || (dot(n, c.nb) > 0.999f && fabsf(d - c.db) < 0.3f))) continue; float t = std::max(c.t0, std::min(c.t1, dot(p, c.d))), q = len(p - (c.a + c.d * t)); if (q < bd) { bd = q; best = i; } } return best;
}
static std::vector<int> selected() { std::vector<int> v; for (int i = 0; i < (int)sel.size(); i++) if (sel[i]) v.push_back(i); return v; }
static void useSwatch(const std::string& n) { brush = n; if (nSel) { setFaces(selected(), n, false); if (roundTool) { say(prettyName(n) + " on the curve"); return; } say(prettyName(n) + " on " + std::to_string(nSel) + (nSel == 1 ? " piece" : " pieces")); } else say("Right-click surfaces to paint them with " + prettyName(n)); }
static void step(std::vector<Edit>& from, std::vector<Edit>& to, bool back) { if (from.empty()) { say(back ? "Nothing to undo" : "Nothing to redo"); return; } Edit e = std::move(from.back()); from.pop_back(); for (auto& [i, t] : back ? e.was : e.now) M.f[i].ti = t; std::vector<Round> rn = back ? e.rWas : e.rNow; to.push_back(std::move(e)); dirty = true; refresh(rn); }

// ---- the 2D side
struct Col { float r, g, b, a; };
static const Col INK{ 0.93f, 0.92f, 0.89f, 1 }, DIM{ 0.62f, 0.62f, 0.60f, 1 }, GOLD{ 1.0f, 0.80f, 0.20f, 1 }, PANEL{ 0.125f, 0.13f, 0.135f, 1 }, RAISE{ 0.21f, 0.215f, 0.22f, 1 }, LIFT{ 0.29f, 0.295f, 0.30f, 1 }, DARK{ 0.07f, 0.07f, 0.075f, 1 };
static float mX = -1, mY = -1; static float clipLo = 0, clipHi = 1e9f;
static void quad(GLuint t, float x, float y, float w, float h, float u0, float v0, float u1, float v1, Col c, float k) {
    if (y + h <= clipLo || y >= clipHi || w <= 0 || h <= 0) return; if (y < clipLo) { float q = (clipLo - y) / h; v0 += (v1 - v0) * q; h -= clipLo - y; y = clipLo; } if (y + h > clipHi) { float q = (clipHi - y) / h; v1 = v0 + (v1 - v0) * q; h = clipHi - y; }
    if (cmds.empty() || (cmds.back().tex != t && k > 0)) cmds.push_back({ t, (int)ui.size(), 0 }); UV a{ x, y, u0, v0, c.r, c.g, c.b, c.a, k }, b = a, d = a, e = a; b.x += w; b.u = u1; d.x += w; d.y += h; d.u = u1; d.v = v1; e.y += h; e.v = v1; for (const UV& q : { a, b, d, a, d, e }) ui.push_back(q); cmds.back().n += 6;
}
static void rect(float x, float y, float w, float h, Col c) { quad(cmds.empty() ? whiteTex : cmds.back().tex, x, y, w, h, 0, 0, 0, 0, c, 0); }
static float textW(const std::string& s, float px) { float w = 0, k = px / 7; for (unsigned char c : s) w += FNT_G[(c < 32 || c > 126 ? '?' : c) - 32].adv * k; return w; }   // (px: how high a capital is)
static void text(float x, float y, const std::string& s, float px, Col c, float maxW = 1e9f) {
    std::string t = s; if (textW(t, px) > maxW) { while (t.size() > 1 && textW(t + "..", px) > maxW) t.pop_back(); t += ".."; } float k = px / 7; x = roundf(x);
    for (unsigned char ch : t) { const FntGlyph& g = FNT_G[(ch < 32 || ch > 126 ? '?' : ch) - 32]; if (ch != ' ') quad(fontTex, x + g.x0 * k, y + g.y0 * k, (g.x1 - g.x0) * k, (g.y1 - g.y0) * k, g.u0, g.v0, g.u1, g.v1, c, 2); x += g.adv * k; }
}
struct Hot { float x, y, w, h; int id; std::string s; }; static std::vector<Hot> hots;   // (what a click lands on; the last drawn is on top)
enum { H_NONE, H_SW, H_MODE, H_OPEN, H_SAVE, H_UNDO, H_REDO, H_LIGHT, H_ORIG, H_FILE, H_MSAVE, H_MDROP, H_MCANCEL, H_PANEL, H_BACK, H_ROUND, H_SIZE, H_ALLR, H_SHAPE, H_LINE, H_ADJ };
static bool in(float x, float y, float w, float h) { return mX >= x && mX < x + w && mY >= std::max(y, clipLo) && mY < std::min(y + h, clipHi); }
static bool button(float x, float y, float w, float h, const std::string& s, int id, bool on = false, bool able = true, const std::string& arg = "") {
    bool hv = able && in(x, y, w, h); rect(x, y, w, h, on ? GOLD : hv ? LIFT : RAISE); float px = 10 * UI; text(x + (w - textW(s, px)) / 2, y + (h - px) / 2, s, px, on ? DARK : able ? INK : Col{ 0.42f, 0.42f, 0.42f, 1 }); if (able) hots.push_back({ x, y, w, h, id, arg }); return hv;
}
static std::string plural(int n, const char* w) { return std::to_string(n) + " " + w + (n == 1 ? "" : "s"); }
static float swatchGrid(float x0, float y, const std::vector<Sw>& v) {
    const float g = 8 * UI, w = (panelW() - 32 * UI - 3 * g) / 4, lab = 18 * UI; for (size_t i = 0; i < v.size(); i++) { float x = x0 + (i % 4) * (w + g), yy = y + (i / 4) * (w + lab + g); bool hv = in(x, yy, w, w + lab), cur = brush == v[i].name;
        if (cur || hv) rect(x - 3 * UI, yy - 3 * UI, w + 6 * UI, w + 6 * UI, cur ? GOLD : INK); quad(texOf(v[i].name).id, x, yy, w, w, 0, 0, 1, 1, { 1, 1, 1, 1 }, 1); text(x, yy + w + 6 * UI, v[i].label, 8.0f * UI, cur ? GOLD : hv ? INK : DIM, w + g * 0.6f);
        hots.push_back({ x, yy, w, w + lab, H_SW, v[i].name }); if (hv) hoverSw = v[i].name; }
    return y + ((v.size() + 3) / 4) * (w + lab + g);
}
static void drawUI() {
    ui.clear(); cmds.clear(); hots.clear(); hoverSw.clear(); clipLo = 0; clipHi = 1e9f; const float px0 = viewW(), pw = panelW(), m = 16 * UI;
    if (!M.ok) {   // no map yet: those found, newest first
        rect(0, 0, (float)WW, (float)HH, PANEL); float x = std::max(m, WW / 2 - 300 * UI), y = 64 * UI, w = std::min(600 * UI, WW - 2 * m); text(x, y, "Open a map to paint", 20 * UI, INK); if (!M.f.empty()) button(x + w - 130 * UI, y - 6 * UI, 130 * UI, 32 * UI, "Back to the map", H_BACK); y += 40 * UI; text(x, y, "Drop a built .bsp on this window, or pick one of these:", 11 * UI, DIM); y += 34 * UI;
        if (found.empty()) text(x, y, "No .bsp files here, in the gauntlet folder or in Downloads.", 11 * UI, INK);
        for (size_t i = 0; i < found.size() && y < HH - 60 * UI; i++) { fs::path p(found[i]); bool hv = in(x, y, w, 38 * UI); rect(x, y, w, 38 * UI, hv ? LIFT : RAISE); std::string n = p.filename().string(); text(x + 12 * UI, y + 13 * UI, n, 12 * UI, hv ? GOLD : INK, w * 0.45f); std::string d = p.parent_path().string(); text(x + w * 0.5f, y + 14 * UI, d, 9 * UI, DIM, w * 0.48f); hots.push_back({ x, y, w, 38 * UI, H_FILE, found[i] }); y += 42 * UI; }
    } else {
        rect(px0, 0, pw, (float)HH, PANEL); hots.push_back({ px0, 0, pw, (float)HH, H_PANEL, "" }); const float foot = 164 * UI;
        clipHi = HH - foot; float y = m - scroll, y0 = y; std::vector<Sw> own; std::vector<std::string> labels; for (auto& n : mapTex) labels.push_back(fs::path(n).filename().string()); for (size_t i = 0; i < mapTex.size(); i++) own.push_back({ mapTex[i].c_str(), labels[i].c_str() });
        for (auto& g : GROUPS) { text(px0 + m, y, g.title, 11 * UI, INK); y = swatchGrid(px0 + m, y + 22 * UI, g.s) + 12 * UI; }
        text(px0 + m, y, "Already in this map", 11 * UI, INK); y = swatchGrid(px0 + m, y + 22 * UI, own); scrollMax = std::max(0.0f, y - y0 + m - (HH - foot));
        if (scrollMax > 0) { float vh = HH - foot, th = std::max(30 * UI, vh * vh / (vh + scrollMax)); rect(WW - 5 * UI, (vh - th) * scroll / scrollMax, 4 * UI, th, LIFT); }
        clipHi = 1e9f; y = HH - foot; rect(px0, y, pw, foot, DARK); y += 14 * UI; const float w = pw - 2 * m;
        std::string l1, l2; if (!hoverSw.empty()) { l1 = prettyName(hoverSw); l2 = nSel ? "Click to put it on the selection" : "Click to pick it, then right-click surfaces"; }
        else if (roundTool && cur >= 0 && roundOn(cur) >= 0) { l1 = M.corners[cur].out ? "Outside corner, rounded" : "Inside corner, rounded"; l2 = nSel ? prettyName(faceTex(selected()[0])) : ""; } else if (nSel) { std::set<std::string> t; for (int i : selected()) t.insert(faceTex(i)); l1 = plural(nSel, "piece") + " selected"; l2 = t.size() == 1 ? prettyName(*t.begin()) : plural((int)t.size(), "different texture"); }
        else if (roundTool) { l1 = hoverCorner >= 0 ? (roundOn(hoverCorner) >= 0 ? "Rounded corner" : M.corners[hoverCorner].out ? "Outside corner" : "Inside corner") : "No corner here"; l2 = plural((int)M.rounds.size(), "corner") + " rounded in this map"; } else if (hoverFace >= 0) { l1 = prettyName(faceTex(hoverFace)); l2 = "Click to select"; } else { l1 = "Nothing selected"; l2 = "Click a surface in the map"; }
        text(px0 + m, y, l1, 12 * UI, INK, w); text(px0 + m, y + 20 * UI, l2, 9.5f * UI, DIM, w); y += 42 * UI; const float g = 6 * UI, bh = 30 * UI, b3 = (w - 2 * g) / 3;
        button(px0 + m, y, b3, bh, "Undo", H_UNDO, false, !undoS.empty()); button(px0 + m + b3 + g, y, b3, bh, "Redo", H_REDO, false, !redoS.empty()); button(px0 + m + 2 * (b3 + g), y, b3, bh, "Original", H_ORIG, false, nSel > 0); y += bh + g;
        button(px0 + m, y, b3, bh, "Open", H_OPEN); button(px0 + m + b3 + g, y, w - b3 - g, bh, dirty ? "Save" : "Saved", H_SAVE, dirty, dirty);
        // over the map: how much a click takes; the light; the keys
        float x = m; const char* md[3] = { "One piece", "Whole wall", "All the same" }; for (int i = 0; i < 3; i++) { float bw = textW(md[i], 10 * UI) + 24 * UI; button(x, m, bw, 30 * UI, md[i], H_MODE, selMode == i, true, std::to_string(i)); x += bw + 2 * UI; }
        const char* lt = "Brighten"; button(x + 12 * UI, m, textW(lt, 10 * UI) + 24 * UI, 30 * UI, lt, H_LIGHT, flatLight); x += 12 * UI + textW(lt, 10 * UI) + 36 * UI; { const char* rc = "Round corners"; float bw = textW(rc, 10 * UI) + 24 * UI; button(x, m, bw, 30 * UI, rc, H_ROUND, roundTool); }
        if (!roundTool) { float sx = m, sy = m + 38 * UI; auto bt = [&](const char* s2, int hid, const char* arg, bool on = false) { float bw = std::max(30 * UI, textW(s2, 10 * UI) + 22 * UI); button(sx, sy, bw, 30 * UI, s2, hid, on, true, arg); sx += bw + 2 * UI; };
            bt("Line up as I paint", H_LINE, "auto", lineAuto); bt("Line up the whole map", H_LINE, "all"); if (nSel) { sx = m; sy += 38 * UI; bt("Line up", H_LINE, "sel"); sx += 8 * UI; bt("Left", H_ADJ, "0 8 0"); bt("Right", H_ADJ, "0 -8 0"); bt("Up", H_ADJ, "0 0 8"); bt("Down", H_ADJ, "0 0 -8"); sx += 8 * UI; bt("Turn", H_ADJ, "1 0 0"); bt("Smaller", H_ADJ, "2 0.8 0"); bt("Bigger", H_ADJ, "2 1.25 0"); } }
        if (roundTool) { const int ri = cur < 0 ? -1 : roundOn(cur); const Round* rd = ri < 0 ? nullptr : &M.rounds[ri]; float sx = m, sy = m + 38 * UI; const float bh2 = 30 * UI; char t[60]; auto box = [&](const std::string& s2, float w) { rect(sx, sy, w, bh2, DARK); text(sx + (w - textW(s2, 10 * UI)) / 2, sy + 10 * UI, s2, 10 * UI, INK); sx += w + 2 * UI; }; auto bt = [&](const char* s2, const char* arg) { float bw = std::max(30 * UI, textW(s2, 10 * UI) + 22 * UI); button(sx, sy, bw, bh2, s2, H_SHAPE, false, true, arg); sx += bw + 2 * UI; };
            snprintf(t, sizeof t, "Size %.2f m", (rd ? rd->size : roundSize) / 32); bt("-", "0 -4"); box(t, 96 * UI); bt("+", "0 4"); sx += 10 * UI;
            if (rd) { snprintf(t, sizeof t, "Strips %d", stripsFor(M.corners[cur], *rd)); bt("-", "1 -1"); box(t, 80 * UI); bt("+", "1 1"); sx += 10 * UI; bt("Use the other wall's texture", "2 0"); bt("Square again", "3 0"); }
            else { const char* al = "Round all inside corners"; button(sx, sy, textW(al, 10 * UI) + 24 * UI, bh2, al, H_ALLR, false, true, "0"); sx += textW(al, 10 * UI) + 26 * UI; const char* a2 = "Outside ones too"; button(sx, sy, textW(a2, 10 * UI) + 24 * UI, bh2, a2, H_ALLR, false, true, "1"); } }
        const char* h = roundTool ? (cur >= 0 ? "Wheel or [ and ] for size    Click a texture to put it on the curve    Delete squares it    Click another corner to go on" : "Click a corner to round it, or a curve to shape it    Drag to look    WASD to fly") : "Drag to look    WASD to fly, E and Q up and down, Shift faster    Shift-click adds    Right-click paints"; float hw = textW(h, 9 * UI); if (hw + 2 * m < px0) { rect(m - 8 * UI, HH - m - 18 * UI, hw + 16 * UI, 24 * UI, { 0, 0, 0, 0.55f }); text(m, HH - m - 11 * UI, h, 9 * UI, INK); }
    }
    if (!toast.empty() && SDL_GetTicks() - toastAt < 4000) { float w = textW(toast, 11 * UI) + 28 * UI, cx = (M.ok ? viewW() : (float)WW) / 2; rect(cx - w / 2, HH - 92 * UI, w, 34 * UI, { 0, 0, 0, 0.8f }); text(cx - w / 2 + 14 * UI, HH - 80 * UI, toast, 11 * UI, GOLD); }
    if (modal) { hots.clear(); rect(0, 0, (float)WW, (float)HH, { 0, 0, 0, 0.6f }); float w = 440 * UI, h = 150 * UI, x = (WW - w) / 2, y = (HH - h) / 2; rect(x, y, w, h, PANEL); text(x + 24 * UI, y + 26 * UI, "Save your changes first?", 15 * UI, INK); text(x + 24 * UI, y + 56 * UI, "They go in " + fs::path(savePath()).filename().string() + ". Your original isn't touched.", 9.5f * UI, DIM, w - 48 * UI);
        button(x + 24 * UI, y + 96 * UI, 120 * UI, 32 * UI, "Save", H_MSAVE, true); button(x + 152 * UI, y + 96 * UI, 136 * UI, 32 * UI, "Don't save", H_MDROP); button(x + 296 * UI, y + 96 * UI, 120 * UI, 32 * UI, "Cancel", H_MCANCEL); }
}

// ---- the 3D side
static void ribbon(std::vector<float>& o, const std::vector<int>& v, float w) {   // the outline of a set of faces: a strip inside each edge that no other of them continues
    for (int i : v) { const Face& f = M.f[i]; const size_t n = f.p.size(); if (n < 3) continue; V c; for (V p : f.p) c = c + p; c = c * (1.0f / n);
        for (size_t k = 0; k < n; k++) { V a = f.p[k], b = f.p[(k + 1) % n]; float L = len(b - a); if (L < 0.5f) continue; if (f.round >= 0) { bool sh = false; for (int j : v) if (j != i && M.f[j].round == f.round) { bool ha = false, hb = false; for (V q : M.f[j].p) { ha = ha || len(q - a) < 0.05f; hb = hb || len(q - b) < 0.05f; } sh = sh || (ha && hb); } if (sh) continue; }   // (between two strips of one curve)
            V d = (b - a) * (1 / L), in = norm(cross(f.n, d)); if (dot(in, c - a) < 0) in = in * -1; const int st = std::max(1, (int)(L / 16));
            for (int s = 0; s < st; s++) { V p = a + d * (L * s / st), q = a + d * (L * (s + 1) / st), t = (p + q) * 0.5f - in * 1.0f; bool on = false;
                for (int j : v) { if (j == i) continue; const Face& g = M.f[j]; if (dot(g.n, f.n) < 0.999f || t.x < g.lo.x - 1 || t.x > g.hi.x + 1 || t.y < g.lo.y - 1 || t.y > g.hi.y + 1 || t.z < g.lo.z - 1 || t.z > g.hi.z + 1 || fabsf(dot(t, g.n) - g.d) > 1) continue; float tt = 100; if (rayFace(g, t + g.n * 50, g.n * -1, tt)) { on = true; break; } }
                if (on) continue; V up = f.n * 0.4f; for (V r : { p, q, q + in * w, p, q + in * w, p + in * w }) { r = r + up; o.push_back(r.x); o.push_back(r.y); o.push_back(r.z); } } } }
}
static void draw3D() {
    if (!M.ok) return; const int vw = (int)viewW(); glViewport(0, 0, vw, HH); glEnable(GL_DEPTH_TEST); glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    V f, r, u; camAxes(f, r, u); const float zn = 2, zf = 20000, tx = tanf(FOV / 2), ty = tx * HH / vw, A = (zf + zn) / (zn - zf), B = 2 * zf * zn / (zn - zf);
    float m[16] = { r.x / tx, u.x / ty, -f.x * A, f.x, r.y / tx, u.y / ty, -f.y * A, f.y, r.z / tx, u.z / ty, -f.z * A, f.z, -dot(r, cam) / tx, -dot(u, cam) / ty, dot(f, cam) * A + B, -dot(f, cam) };
    // the faces that look at the eye, by texture (a swatch under the mouse shows on the selection before it's clicked)
    struct Batch { std::vector<unsigned> ix; }; static std::map<std::pair<int, std::string>, Batch> bt; bt.clear();
    for (int i = 0; i < (int)M.f.size(); i++) { const Face& x = M.f[i]; if (dot(cam, x.n) < x.d - 0.01f) continue; const bool pv = sel[i] && !hoverSw.empty(); const TexInfo& t = M.ti[x.ti]; std::string n = pv ? hoverSw : nameOf(t); const int fl = M.ti[x.orig].flags; q2tex::Kind k = pv ? q2tex::matFor(lower(n)).k : q2tex::K_NONE;
        int shine = pv ? (k == q2tex::K_SKY ? 2 : k == q2tex::K_LIGHT ? 1 : 0) : (t.flags & 4) ? 2 : (t.flags & 1) ? 1 : 0; int see = (fl & 0x20) ? 2 : (fl & 0x10) ? 1 : (fl & 8) ? 3 : 0;
        auto& b = bt[{ see * 4 + shine, n }].ix; const unsigned v0 = (unsigned)firstV[i]; for (unsigned q = 1; q + 1 < x.p.size(); q++) { b.push_back(v0); b.push_back(v0 + q); b.push_back(v0 + q + 1); } }
    pUseProgram(progW); pUniformMatrix4fv(pGetUniformLocation(progW, "uM"), 1, GL_FALSE, m); pUniform1i(pGetUniformLocation(progW, "uT"), 0); pUniform1i(pGetUniformLocation(progW, "uL"), 1); pUniform1f(pGetUniformLocation(progW, "uFlat"), flatLight ? 1.0f : 0.0f);
    static PFNGLACTIVETEXTUREPROC act = (PFNGLACTIVETEXTUREPROC)SDL_GL_GetProcAddress("glActiveTexture"); act(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, lmTex); act(GL_TEXTURE0); pBindVertexArray(vaoW); pBindBuffer(GL_ELEMENT_ARRAY_BUFFER, eboW);
    std::vector<unsigned> all; for (auto& [k, b] : bt) all.insert(all.end(), b.ix.begin(), b.ix.end()); pBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)(all.size() * 4), all.data(), GL_STREAM_DRAW);
    size_t at = 0; for (auto& [k, b] : bt) { const int see = k.first / 4, shine = k.first % 4; const float al = see == 2 ? 0.66f : see == 1 ? 0.33f : see == 3 ? 0.5f : 1.0f; if (see) { glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE); }
        Tex& t = texOf(k.second); glBindTexture(GL_TEXTURE_2D, t.id); pUniform1f(pGetUniformLocation(progW, "uW"), t.world); pUniform1f(pGetUniformLocation(progW, "uShine"), see ? 1.0f : shine == 2 ? 1.2f : shine == 1 ? 0.96f : 0.0f); pUniform4f(pGetUniformLocation(progW, "uC"), 0, 0, 0, -al); glDrawElements(GL_TRIANGLES, (GLsizei)b.ix.size(), GL_UNSIGNED_INT, (void*)(at * 4)); at += b.ix.size(); }
    // outlines: the selection's gold, the wall under the mouse white
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE); glDepthFunc(GL_LEQUAL);
    static std::vector<float> so, ho; static std::vector<char> lastSel; static int lastHover = -2, lastMode = -1; static size_t lastEdits = 0; size_t ed = undoS.size() * 7 + redoS.size(); if (lastSel != sel) { so.clear(); ribbon(so, selected(), 2.5f); lastSel = sel; }
    if (lastHover != hoverFace || lastMode != selMode || lastEdits != ed || meshOld) { ho.clear(); if (hoverFace >= 0 && !roundTool) ribbon(ho, spread(hoverFace), 1.2f); lastHover = hoverFace; lastMode = selMode; lastEdits = ed; meshOld = false; }
    pBindVertexArray(vaoL); pBindBuffer(GL_ARRAY_BUFFER, vboL); for (int k = 0; k < 2; k++) { auto& o = k ? so : ho; if (o.empty()) continue; pBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(o.size() * 4), o.data(), GL_STREAM_DRAW); if (k) pUniform4f(pGetUniformLocation(progW, "uC"), GOLD.r, GOLD.g, GOLD.b, 1); else pUniform4f(pGetUniformLocation(progW, "uC"), 1, 1, 1, 0.6f); glDrawArrays(GL_TRIANGLES, 0, (GLsizei)(o.size() / 3)); }
    if (roundTool && hoverCorner >= 0) { const Corner& c = M.corners[hoverCorner]; float sz = roundOn(hoverCorner) >= 0 ? 0 : fits(hoverCorner, roundSize); std::vector<float> o; if (sz > 0) for (const Face& q : curve(c, { hoverCorner, sz, "", 0, false }, -1, false)) for (size_t k = 1; k + 1 < q.p.size(); k++) for (V v : { q.p[0], q.p[k], q.p[k + 1] }) { v = v + q.n * 0.5f; o.push_back(v.x); o.push_back(v.y); o.push_back(v.z); }   // (the curve a click would make)
        if (!o.empty()) { pBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(o.size() * 4), o.data(), GL_STREAM_DRAW); if (c.out) glDisable(GL_DEPTH_TEST); pUniform4f(pGetUniformLocation(progW, "uC"), GOLD.r, GOLD.g, GOLD.b, 0.5f); glDrawArrays(GL_TRIANGLES, 0, (GLsizei)(o.size() / 3)); } }
    glDepthMask(GL_TRUE); glDisable(GL_DEPTH_TEST);
}
static void frame() {
    SDL_GL_GetDrawableSize(win, &WW, &HH); scroll = std::max(0.0f, std::min(scroll, scrollMax)); drawUI(); glViewport(0, 0, WW, HH); glClearColor(0.05f, 0.055f, 0.06f, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); draw3D();
    glViewport(0, 0, WW, HH); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); pUseProgram(progU); pUniform2f(pGetUniformLocation(progU, "uR"), (float)WW, (float)HH); pUniform1i(pGetUniformLocation(progU, "uT"), 0); pBindVertexArray(vaoU); pBindBuffer(GL_ARRAY_BUFFER, vboU); pBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(ui.size() * sizeof(UV)), ui.data(), GL_STREAM_DRAW);
    for (auto& c : cmds) { glBindTexture(GL_TEXTURE_2D, c.tex); glDrawArrays(GL_TRIANGLES, c.first, c.n); }
}

// ---- input
static const Hot* hotAt() { for (size_t i = hots.size(); i-- > 0;) { const Hot& h = hots[i]; if (mX >= h.x && mX < h.x + h.w && mY >= h.y && mY < h.y + h.h) { if (h.id == H_SW && mY >= HH - 164 * UI) continue; return &h; } } return nullptr; }
static void afterModal() { modal = 0; std::string p = pendingOpen; pendingOpen.clear(); if (p == "\x01quit") running = false; else if (p.empty()) { findMaps(); M.ok = false; toast.clear(); } else doOpen(p); }
static void press(const Hot h) {
    switch (h.id) {
    case H_SW: useSwatch(h.s); break; case H_MODE: selMode = atoi(h.s.c_str()); break; case H_LIGHT: flatLight = !flatLight; break; case H_FILE: doOpen(h.s); break;
    case H_OPEN: findMaps(); wantOpen(""); break; case H_SAVE: doSave(); break; case H_UNDO: step(undoS, redoS, true); break; case H_REDO: step(redoS, undoS, false); break;
    case H_ORIG: if (nSel) setFaces(selected(), "", true); break; case H_MSAVE: doSave(); hadEdits = false; if (!dirty) afterModal(); else modal = 0; break; case H_MDROP: hadEdits = true; dirty = false; afterModal(); break; case H_ROUND: roundTool = !roundTool; hoverCorner = cur = -1; clearSel(); if (roundTool) { say("Point at a corner where two walls meet"); } break; case H_SHAPE: { int a = 0; float b = 0; sscanf(h.s.c_str(), "%d %f", &a, &b); shape(a, b); break; } case H_LINE: if (h.s == "auto") lineAuto = !lineAuto; else lineSel(h.s == "all"); break; case H_ADJ: { int a = 0; float x = 0, y = 0; sscanf(h.s.c_str(), "%d %f %f", &a, &x, &y); adjust(a, x, y); break; } case H_ALLR: cur = -1; roundAll(h.s == "1"); break; case H_BACK: M.ok = true; dirty = hadEdits; break; case H_MCANCEL: modal = 0; pendingOpen.clear(); break; default: break; }
}
static bool downL = false, downR = false, dragged = false, onUI = false; static float downX, downY;
static void event(const SDL_Event& e) {
    float sx = 1, sy = 1; { int w = 1, h = 1; SDL_GetWindowSize(win, &w, &h); sx = (float)WW / std::max(1, w); sy = (float)HH / std::max(1, h); }
    if (e.type == SDL_QUIT) { if (dirty && M.ok) { modal = 1; pendingOpen = "\x01quit"; } else running = false; }
    else if (e.type == SDL_DROPFILE) { std::string p = e.drop.file; SDL_free(e.drop.file); wantOpen(p); }
    else if (e.type == SDL_MOUSEMOTION) { mX = e.motion.x * sx; mY = e.motion.y * sy; if ((downL || downR) && !onUI) { if (!dragged && fabsf(mX - downX) + fabsf(mY - downY) > 5 * UI) dragged = true; if (dragged) { yaw -= e.motion.xrel * sx * 0.0035f / UI; pitch = std::max(-1.55f, std::min(1.55f, pitch - e.motion.yrel * sy * 0.0035f / UI)); } } }
    else if (e.type == SDL_MOUSEBUTTONDOWN && (e.button.button == SDL_BUTTON_LEFT || e.button.button == SDL_BUTTON_RIGHT)) { mX = downX = e.button.x * sx; mY = downY = e.button.y * sy; dragged = false; const Hot* h = hotAt(); onUI = h || modal || !M.ok; (e.button.button == SDL_BUTTON_LEFT ? downL : downR) = true; SDL_CaptureMouse(SDL_TRUE); if (h && e.button.button == SDL_BUTTON_LEFT) press(*h); }
    else if (e.type == SDL_MOUSEBUTTONUP && (e.button.button == SDL_BUTTON_LEFT || e.button.button == SDL_BUTTON_RIGHT)) { const bool L = e.button.button == SDL_BUTTON_LEFT, was = L ? downL : downR; (L ? downL : downR) = false; SDL_CaptureMouse(SDL_FALSE); mX = e.button.x * sx; mY = e.button.y * sy;
        if (was && !dragged && !onUI && M.ok && !modal) { int f = pick(mX, mY); if (roundTool) { if (L) pickCorner(cornerAt(f, pickP)); } else if (L) selectAt(f, SDL_GetModState() & (KMOD_SHIFT | KMOD_CTRL)); else if (f >= 0) { if (brush.empty()) say("Pick a texture first, then right-click to paint with it"); else { std::vector<int> v = sel[f] ? selected() : spread(f); setFaces(v, brush, false); } } } }
    else if (e.type == SDL_MOUSEWHEEL && M.ok && !modal) { if (mX >= viewW()) scroll -= e.wheel.y * 60 * UI; else if (roundTool && cur >= 0) shape(0, e.wheel.y > 0 ? 4.0f : -4.0f); else { V f, r, u; camAxes(f, r, u); cam = cam + f * (e.wheel.y * 48.0f); } }
    else if (e.type == SDL_KEYDOWN) { const SDL_Keycode k = e.key.keysym.sym; const bool ctrl = e.key.keysym.mod & KMOD_CTRL, sh = e.key.keysym.mod & KMOD_SHIFT;
        if (modal) { if (k == SDLK_ESCAPE) { modal = 0; pendingOpen.clear(); } else if (k == SDLK_RETURN) press({ 0, 0, 0, 0, H_MSAVE, "" }); return; }
        if (!M.ok && k == SDLK_ESCAPE && !M.f.empty()) { press({ 0, 0, 0, 0, H_BACK, "" }); return; }
        if (ctrl && k == SDLK_o) { findMaps(); wantOpen(""); } if (!M.ok) return;
        if (ctrl && k == SDLK_s) { if (dirty) doSave(); else say("Nothing to save"); } else if (ctrl && ((k == SDLK_z && sh) || k == SDLK_y)) step(redoS, undoS, false); else if (ctrl && k == SDLK_z) step(undoS, redoS, true);
        else if (k == SDLK_ESCAPE) { if (roundTool && cur >= 0) { cur = -1; clearSel(); } else if (roundTool) roundTool = false; else clearSel(); } else if (roundTool && !ctrl && (k == SDLK_LEFTBRACKET || k == SDLK_RIGHTBRACKET)) shape(0, k == SDLK_LEFTBRACKET ? -4.0f : 4.0f); else if (roundTool && cur >= 0 && (k == SDLK_BACKSPACE || k == SDLK_DELETE)) shape(3, 0); else if (!ctrl && k == SDLK_r) press({ 0, 0, 0, 0, H_ROUND, "" }); else if (!ctrl && k >= SDLK_1 && k <= SDLK_3) selMode = k - SDLK_1; else if (!ctrl && k == SDLK_l) flatLight = !flatLight; else if ((k == SDLK_BACKSPACE || k == SDLK_DELETE) && nSel) setFaces(selected(), "", true); }
}
static bool fly(float dt) {   // true while moving
    if (!M.ok || modal) return false; const Uint8* k = SDL_GetKeyboardState(nullptr); if (SDL_GetModState() & (KMOD_CTRL | KMOD_ALT)) return false; V f, r, u, d; camAxes(f, r, u);
    if (k[SDL_SCANCODE_W] || k[SDL_SCANCODE_UP]) d = d + f; if (k[SDL_SCANCODE_S] || k[SDL_SCANCODE_DOWN]) d = d - f; if (k[SDL_SCANCODE_D] || k[SDL_SCANCODE_RIGHT]) d = d + r; if (k[SDL_SCANCODE_A] || k[SDL_SCANCODE_LEFT]) d = d - r; if (k[SDL_SCANCODE_E] || k[SDL_SCANCODE_SPACE]) d.z += 1; if (k[SDL_SCANCODE_Q] || k[SDL_SCANCODE_C]) d.z -= 1;
    if (len(d) < 0.01f) return false; cam = cam + norm(d) * (speed * dt * (k[SDL_SCANCODE_LSHIFT] || k[SDL_SCANCODE_RSHIFT] ? 3.0f : 1.0f)); return true;
}
static bool shot(const std::string& path) { std::vector<uint8_t> p((size_t)WW * HH * 4); glReadPixels(0, 0, WW, HH, GL_BGRA, GL_UNSIGNED_BYTE, p.data()); SDL_Surface* s = SDL_CreateRGBSurface(0, WW, HH, 32, 0xff0000, 0xff00, 0xff, 0); for (int y = 0; y < HH; y++) memcpy((uint8_t*)s->pixels + y * s->pitch, &p[(size_t)(HH - 1 - y) * WW * 4], (size_t)WW * 4); bool ok = SDL_SaveBMP(s, path.c_str()) == 0; SDL_FreeSurface(s); return ok; }
// tests: the same events a hand would make. at x y | click x y | rclick x y | drag x y dx dy | sw NAME | key NAME | wheel n | cam x y z yaw pitch | shot FILE | info
static int runScript(const std::string& s) {
    std::string pressArg; size_t a = 0; auto mv = [&](float x, float y) { mX = x; mY = y; hoverFace = pick(x, y); hoverCorner = roundTool ? cornerAt(hoverFace, pickP) : -1; }; auto btn = [&](Uint32 t, int b, int x, int y) { SDL_Event e{}; e.type = t; e.button.button = (Uint8)b; e.button.x = x; e.button.y = y; event(e); };
    while (a <= s.size()) { size_t z = s.find(';', a); std::string c = s.substr(a, z == std::string::npos ? std::string::npos : z - a); a = z == std::string::npos ? s.size() + 1 : z + 1; char w[40] = "", t[400] = ""; float n[5] = {}; sscanf(c.c_str(), " %39s %399s", w, t); if (std::string(w) == "press") { const char* q = strstr(c.c_str(), t); std::string full = q ? q : ""; size_t sp = full.find(' '); pressArg = sp == std::string::npos ? "" : full.substr(sp + 1); } sscanf(c.c_str(), " %*s %f %f %f %f %f", n, n + 1, n + 2, n + 3, n + 4); std::string W = w; frame();
        if (W == "at") mv(n[0], n[1]); else if (W == "click" || W == "rclick") { int b = W == "click" ? SDL_BUTTON_LEFT : SDL_BUTTON_RIGHT; mv(n[0], n[1]); frame(); btn(SDL_MOUSEBUTTONDOWN, b, (int)n[0], (int)n[1]); btn(SDL_MOUSEBUTTONUP, b, (int)n[0], (int)n[1]); }
        else if (W == "drag") { btn(SDL_MOUSEBUTTONDOWN, SDL_BUTTON_LEFT, (int)n[0], (int)n[1]); SDL_Event e{}; e.type = SDL_MOUSEMOTION; e.motion.x = (int)(n[0] + n[2]); e.motion.y = (int)(n[1] + n[3]); e.motion.xrel = (int)n[2]; e.motion.yrel = (int)n[3]; event(e); btn(SDL_MOUSEBUTTONUP, SDL_BUTTON_LEFT, (int)(n[0] + n[2]), (int)(n[1] + n[3])); }
        else if (W == "sw" || W == "over") { bool ok = false; for (int pass = 0; pass < 60 && !ok; pass++) { frame(); for (auto& h : hots) if (h.id == H_SW && h.s == t && h.y >= 0 && h.y + h.h < HH - 164 * UI) { mv(h.x + h.w / 2, h.y + h.h / 3); frame(); if (W == "sw") { btn(SDL_MOUSEBUTTONDOWN, SDL_BUTTON_LEFT, (int)mX, (int)mY); btn(SDL_MOUSEBUTTONUP, SDL_BUTTON_LEFT, (int)mX, (int)mY); } ok = true; break; } if (!ok) scroll = pass ? scroll + 40 * UI : 0; } if (!ok) { fprintf(stderr, "no swatch %s\n", t); return 1; } }
        else if (W == "press") { bool ok = false; for (auto& h : hots) if (h.id == atoi(t) && (pressArg.empty() || h.s == pressArg)) { Hot q = h; press(q); ok = true; break; } if (!ok) { fprintf(stderr, "no button %s\n", t); return 1; } }
        else if (W == "key") { SDL_Event e{}; e.type = SDL_KEYDOWN; std::string k = t; if (k.rfind("ctrl+", 0) == 0) { e.key.keysym.mod = KMOD_LCTRL; k = k.substr(5); } e.key.keysym.sym = SDL_GetKeyFromName(k.c_str()); event(e); }
        else if (W == "cam") { cam = { n[0], n[1], n[2] }; yaw = n[3]; pitch = n[4]; } else if (W == "wheel") { SDL_Event e{}; e.type = SDL_MOUSEWHEEL; e.wheel.y = (int)n[0]; event(e); }
        else if (W == "shot") { frame(); if (!shot(t)) return 1; }
        else if (W == "rounds") for (auto& q : M.rounds) { const Corner& c = M.corners[q.c]; if (c.out) printf("out-"); Bend b = bendOf(c, q.size); V m = c.a + c.d * ((c.t0 + c.t1) / 2), o = norm(b.ia + b.ib) * (c.out ? -1.0f : 1.0f); float cl = 8; while (cl < 400 && !solidAt(m + o * (cl + 8))) cl += 8; printf("round %.0f %.0f %.0f out %.2f %.2f %.2f size %.0f tall %.0f clear %.0f %s\n", m.x, m.y, m.z, o.x, o.y, o.z, q.size, c.t1 - c.t0, cl, faceTex(c.fa).c_str()); }
        else if (W == "info") printf("faces %zu selected %d hover %s dirty %d undo %zu open %d modal %d cam %.0f %.0f %.0f corners %zu rounds %zu\n", M.f.size(), nSel, hoverFace >= 0 ? faceTex(hoverFace).c_str() : "-", (int)dirty, undoS.size(), (int)M.ok, modal, cam.x, cam.y, cam.z, M.corners.size(), M.rounds.size()); }
    return 0;
}

int main(int argc, char** argv) {
    std::string in, script; for (int i = 1; i < argc; i++) { std::string a = argv[i]; if (a == "--do" && i + 1 < argc) script = argv[++i]; else if (a == "--size" && i + 2 < argc) { WW = atoi(argv[++i]); HH = atoi(argv[++i]); } else if (a == "-h" || a == "--help") { printf("fcf_texpaint [map.bsp]: click a built Quake 2 map's surfaces and give them Fog City Fury's textures\n"); return 0; } else in = a; }
    if (SDL_Init(SDL_INIT_VIDEO) != 0) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3); SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE); SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24); SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 1); SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 4);
    const Uint32 fl = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI; win = SDL_CreateWindow("fcf_texpaint", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WW, HH, fl); SDL_GLContext gc = win ? SDL_GL_CreateContext(win) : nullptr;
    if (!gc) { if (win) SDL_DestroyWindow(win); SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 0); SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 0); win = SDL_CreateWindow("fcf_texpaint", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WW, HH, fl); gc = win ? SDL_GL_CreateContext(win) : nullptr; }   // (no smoothing to be had: without it)
    if (!gc || !loadGL()) { SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "fcf_texpaint", "This needs OpenGL 3.3.", win); fprintf(stderr, "needs OpenGL 3.3: %s\n", SDL_GetError()); return 1; }
    SDL_SetWindowMinimumSize(win, 900, 560); SDL_GL_SetSwapInterval(1); { float dpi = 96; if (script.empty() && SDL_GetDisplayDPI(SDL_GetWindowDisplayIndex(win), nullptr, &dpi, nullptr) == 0) UI = dpi > 170 ? 2.0f : dpi > 130 ? 1.5f : 1.0f; }
    initGL(); SDL_GL_GetDrawableSize(win, &WW, &HH); findMaps(); if (!in.empty() && !doOpen(in)) { fprintf(stderr, "%s: %s\n", in.c_str(), toast.c_str()); if (!script.empty()) return 1; }
    if (!script.empty()) return runScript(script);
    uint32_t last = SDL_GetTicks(); int busy = 3; while (running) { SDL_Event e; if (busy <= 0 && SDL_WaitEventTimeout(&e, 250)) { event(e); busy = 3; } while (SDL_PollEvent(&e)) { event(e); busy = 3; }   // (at rest it waits, rather than drawing the same picture 60 times a second)
        uint32_t now = SDL_GetTicks(); float dt = std::min(0.05f, (now - last) / 1000.0f); last = now; if (fly(dt)) busy = 3; busy--; hoverFace = modal || downL || downR || hotAt() ? -1 : pick(mX, mY); hoverCorner = roundTool ? cornerAt(hoverFace, pickP) : -1; frame(); SDL_GL_SwapWindow(win); }
    SDL_GL_DeleteContext(gc); SDL_DestroyWindow(win); SDL_Quit(); return 0;
}
