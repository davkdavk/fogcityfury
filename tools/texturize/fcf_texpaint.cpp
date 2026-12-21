// fcf_texpaint: open a built Quake 2 map in 3D, click its surfaces, click a texture, save.
// 5.8.6 (the user, of fcf_texturize: "thats not really how i want to work"; asked how: point and click on the map, on Debian).
// It draws with the game's own materials (src/q2tex.h) and the map's own baked light, as src/q2level.h does, so what is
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
#include "q2tex.h"
#include "font_sdf.h"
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
struct Face { std::vector<V> p; V n; float d = 0; int ti = 0, orig = 0, file = 0, model = 0; bool lit = false; float au = 0, av = 0; V lo, hi; };
struct Map {
    std::string path; std::vector<uint8_t> raw; std::vector<TexInfo> ti; int nOrig = 0; std::vector<Face> f; std::vector<uint8_t> lm; V start; float yaw = 0; bool ok = false;
};
static Map M; static const int LW = 1024;
static uint32_t rd32(const uint8_t* p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static void wr32(uint8_t* p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }
static std::string nameOf(const TexInfo& t) { char n[33]; memcpy(n, t.name, 32); n[32] = 0; return n; }
static bool readAll(const std::string& p, std::vector<uint8_t>& b) { FILE* f = fopen(p.c_str(), "rb"); if (!f) return false; fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); b.resize(n > 0 ? (size_t)n : 0); bool ok = n > 0 && fread(b.data(), 1, (size_t)n, f) == (size_t)n; fclose(f); return ok; }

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
                f.au = sx - b0[0] + 0.5f; f.av = sy - b0[1] + 0.5f; sx += ex[0] + 1; shelf = std::max(shelf, ex[1]); }
            m.f.push_back(std::move(f)); } }
    if (m.f.empty()) return "There's nothing to paint in that map";
    if (m.start.x > 1e8f) { V lo = m.f[0].lo, hi = m.f[0].hi; for (auto& f : m.f) { lo = { std::min(lo.x, f.lo.x), std::min(lo.y, f.lo.y), std::min(lo.z, f.lo.z) }; hi = { std::max(hi.x, f.hi.x), std::max(hi.y, f.hi.y), std::max(hi.z, f.hi.z) }; } m.start = (lo + hi) * 0.5f; }
    m.ok = true; M = std::move(m); return "";
}
static std::string savePath() { fs::path p(M.path); std::string st = p.stem().string(); if (st.size() < 4 || st.substr(st.size() - 4) != "_tex") st += "_tex"; return (p.parent_path() / (st + ".bsp")).string(); }
// the whole file again: every lump as it was but texinfo (the new ones after the old, only those in use) and each face's index
static bool saveMap(const std::string& out) {
    std::vector<int> at(M.ti.size(), -1); std::vector<TexInfo> ti(M.ti.begin(), M.ti.begin() + M.nOrig); for (int i = 0; i < M.nOrig; i++) at[i] = i;
    for (auto& f : M.f) if (at[f.ti] < 0) { at[f.ti] = (int)ti.size(); ti.push_back(M.ti[f.ti]); }
    if (ti.size() > 32767) return false;
    std::vector<uint8_t> o(M.raw.begin(), M.raw.begin() + 160);
    for (int i = 0; i < 19; i++) { uint32_t of = rd32(&M.raw[8 + i * 8]), l = rd32(&M.raw[12 + i * 8]); while (o.size() & 3) o.push_back(0); size_t a = o.size();
        if (i == 5) { l = (uint32_t)(ti.size() * 76); o.insert(o.end(), (const uint8_t*)ti.data(), (const uint8_t*)ti.data() + l); } else o.insert(o.end(), M.raw.begin() + of, M.raw.begin() + of + l);
        wr32(&o[8 + i * 8], (uint32_t)a); wr32(&o[12 + i * 8], l);
        if (i == 6) for (auto& f : M.f) { int k = at[f.ti]; o[a + (size_t)f.file * 20 + 10] = (uint8_t)k; o[a + (size_t)f.file * 20 + 11] = (uint8_t)(k >> 8); } }
    const std::string tmp = out + ".part"; FILE* f = fopen(tmp.c_str(), "wb"); if (!f) return false; bool ok = fwrite(o.data(), 1, o.size(), f) == o.size(); ok = fclose(f) == 0 && ok;
    std::error_code ec; if (ok) fs::rename(tmp, out, ec); if (!ok || ec) { fs::remove(tmp, ec); return false; } return true;
}
// a face's texinfo with another texture's name: its own mapping; sky and lamps shine, others don't
static int texinfoFor(int orig, const std::string& name) {
    const std::string was = nameOf(M.ti[orig]); if (was == name) return orig;
    TexInfo t = M.ti[orig]; memset(t.name, 0, 32); memcpy(t.name, name.data(), std::min<size_t>(31, name.size())); t.next = -1;
    q2tex::Kind k = q2tex::matFor(lower(name)).k; t.flags &= ~(4 | 1); if (k == q2tex::K_SKY) t.flags |= 4; if (k == q2tex::K_LIGHT) t.flags |= 1;
    for (int i = M.nOrig; i < (int)M.ti.size(); i++) if (!memcmp(&M.ti[i], &t, sizeof t)) return i;
    M.ti.push_back(t); return (int)M.ti.size() - 1;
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
struct Edit { std::vector<std::pair<int, int>> was, now; };   // (face, texinfo)
static std::vector<Edit> undoS, redoS; static std::vector<char> sel; static int nSel = 0; static int selMode = 1; static bool flatLight = false, dirty = false, meshOld = true, running = true;
static bool hadEdits = false; static std::string brush, hoverSw, toast; static uint32_t toastAt = 0; static int hoverFace = -1; static V cam; static float yaw = 0, pitch = 0, scroll = 0, scrollMax = 0; static int modal = 0; static std::string pendingOpen;
static std::vector<std::string> found; static float speed = 420;
static std::vector<int> firstV;
static void say(const std::string& s) { toast = s; toastAt = SDL_GetTicks(); }
static const std::string faceTex(int f) { return nameOf(M.ti[M.f[f].ti]); }
static void countTex() { std::map<std::string, int> c; for (auto& f : M.f) c[nameOf(M.ti[f.orig])]++; std::vector<std::pair<int, std::string>> v; for (auto& [n, k] : c) v.push_back({ -k, n }); std::sort(v.begin(), v.end()); mapTex.clear(); for (auto& [k, n] : v) mapTex.push_back(n); }
static void clearSel() { sel.assign(M.f.size(), 0); nSel = 0; }
static void upload() {   // the map's corners once: place, texture s and t in map units, light, brightness
    std::vector<float> v; firstV.clear(); for (auto& f : M.f) { firstV.push_back((int)(v.size() / 8)); const TexInfo& t = M.ti[f.orig]; float b = f.lit ? 1.0f : std::min(0.98f, 0.72f + 0.2f * f.n.z + 0.04f * fabsf(f.n.x));
        for (V p : f.p) { float s = p.x * t.v[0] + p.y * t.v[1] + p.z * t.v[2] + t.v[3], q = p.x * t.v[4] + p.y * t.v[5] + p.z * t.v[6] + t.v[7]; float r[8] = { p.x, p.y, p.z, s, q, f.lit ? (f.au + s / 16) / LW : 0.5f / LW, f.lit ? (f.av + q / 16) / LW : 0.5f / LW, b }; v.insert(v.end(), r, r + 8); } }
    pBindBuffer(GL_ARRAY_BUFFER, vboW); pBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(v.size() * 4), v.data(), GL_STATIC_DRAW);
    glBindTexture(GL_TEXTURE_2D, lmTex); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, LW, LW, 0, GL_RGBA, GL_UNSIGNED_BYTE, M.lm.data()); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
}
static bool doOpen(const std::string& p) { std::string e = openMap(p); if (!e.empty()) { say(e); return false; } cam = M.start; yaw = M.yaw; pitch = 0; undoS.clear(); redoS.clear(); dirty = false; clearSel(); countTex(); upload(); meshOld = true; hoverFace = -1; scroll = 0; brush.clear(); say("Click a wall, floor or ceiling to select it"); SDL_SetWindowTitle(win, ("fcf_texpaint: " + fs::path(p).filename().string()).c_str()); return true; }
static void wantOpen(const std::string& p) { if (dirty) { pendingOpen = p; modal = 1; } else if (p.empty()) { M.ok = false; hadEdits = false; toast.clear(); } else doOpen(p); }
static void doSave() { if (!M.ok) return; std::string o = savePath(); if (saveMap(o)) { dirty = false; say("Saved " + fs::path(o).filename().string() + " next to the original"); } else say("Couldn't write " + o); }
static void findMaps() {   // where maps are likely to be: here, the game's folders, Downloads, Desktop, home
    found.clear(); std::vector<fs::path> d; std::error_code ec; fs::path cwd = fs::current_path(ec); d = { cwd, cwd / "gauntlet", cwd / "maps" }; if (char* b = SDL_GetBasePath()) { fs::path e(b); SDL_free(b); d.push_back(e); d.push_back(e / "gauntlet"); }
    if (const char* h = getenv("HOME")) for (const char* s : { "Downloads", "Desktop", "Documents", "" }) d.push_back(fs::path(h) / s);
    std::set<std::string> seen; std::vector<std::pair<fs::file_time_type, std::string>> v;
    for (auto& p : d) for (auto it = fs::directory_iterator(p, ec); !ec && it != fs::directory_iterator(); it.increment(ec)) { if (lower(it->path().extension().string()) != ".bsp") continue; std::error_code e2; std::string c = fs::canonical(it->path(), e2).string(); if (e2 || !seen.insert(c).second) continue; v.push_back({ fs::last_write_time(it->path(), e2), c }); }
    std::sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.first > b.first; }); for (auto& x : v) found.push_back(x.second);
}

// ---- picking
static bool rayFace(const Face& f, V o, V d, float& t) {   // (from the front only: from outside, the walls facing away don't hide the rooms)
    float dn = dot(d, f.n); if (dn > -1e-6f) return false; float k = (f.d - dot(o, f.n)) / dn; if (k < 0.5f || k >= t) return false; V p = o + d * k; int pos = 0, neg = 0;
    for (size_t i = 0; i < f.p.size(); i++) { V a = f.p[i], b = f.p[(i + 1) % f.p.size()]; float c = dot(cross(b - a, p - a), f.n); if (c > 0.01f) pos++; else if (c < -0.01f) neg++; }
    if (pos && neg) return false; t = k; return true;
}
static void camAxes(V& f, V& r, V& u) { f = { cosf(yaw) * cosf(pitch), sinf(yaw) * cosf(pitch), sinf(pitch) }; r = { sinf(yaw), -cosf(yaw), 0 }; u = cross(r, f); }
static float panelW() { return 352 * UI; }
static float viewW() { return WW - panelW(); }
static const float FOV = 1.35f;   // (across, on the 3D side)
static int pick(float mx, float my) { if (!M.ok || mx < 0 || mx >= viewW() || my < 0 || my >= HH) return -1; V f, r, u; camAxes(f, r, u); float tx = tanf(FOV / 2), ty = tx * HH / viewW(); V d = norm(f + r * ((mx / viewW() * 2 - 1) * tx) + u * ((1 - my / HH * 2) * ty)); float t = 1e9f; int b = -1; for (int i = 0; i < (int)M.f.size(); i++) if (rayFace(M.f[i], cam, d, t)) b = i; return b; }
static std::vector<int> spread(int f0) {   // a click's faces: the piece; the wall it's part of (same plane, same texture, touching); or all with its texture
    std::vector<int> out; if (f0 < 0) return out; if (selMode == 0) return { f0 }; const std::string n = faceTex(f0); if (selMode == 2) { for (int i = 0; i < (int)M.f.size(); i++) if (faceTex(i) == n) out.push_back(i); return out; }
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
static void setFaces(const std::vector<int>& v, const std::string& name, bool original) {
    Edit e; for (int i : v) { int t = original ? M.f[i].orig : texinfoFor(M.f[i].orig, name); if (t == M.f[i].ti) continue; e.was.push_back({ i, M.f[i].ti }); e.now.push_back({ i, t }); }
    if (e.was.empty()) return; for (auto& [i, t] : e.now) M.f[i].ti = t; undoS.push_back(std::move(e)); redoS.clear(); dirty = true; meshOld = true;
}
static std::vector<int> selected() { std::vector<int> v; for (int i = 0; i < (int)sel.size(); i++) if (sel[i]) v.push_back(i); return v; }
static void useSwatch(const std::string& n) { brush = n; if (nSel) { setFaces(selected(), n, false); say(prettyName(n) + " on " + std::to_string(nSel) + (nSel == 1 ? " piece" : " pieces")); } else say("Right-click surfaces to paint them with " + prettyName(n)); }
static void step(std::vector<Edit>& from, std::vector<Edit>& to, bool back) { if (from.empty()) { say(back ? "Nothing to undo" : "Nothing to redo"); return; } Edit e = std::move(from.back()); from.pop_back(); for (auto& [i, t] : back ? e.was : e.now) M.f[i].ti = t; to.push_back(std::move(e)); dirty = true; meshOld = true; }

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
enum { H_NONE, H_SW, H_MODE, H_OPEN, H_SAVE, H_UNDO, H_REDO, H_LIGHT, H_ORIG, H_FILE, H_MSAVE, H_MDROP, H_MCANCEL, H_PANEL, H_BACK };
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
        else if (nSel) { std::set<std::string> t; for (int i : selected()) t.insert(faceTex(i)); l1 = plural(nSel, "piece") + " selected"; l2 = t.size() == 1 ? prettyName(*t.begin()) : plural((int)t.size(), "different texture"); }
        else if (hoverFace >= 0) { l1 = prettyName(faceTex(hoverFace)); l2 = "Click to select"; } else { l1 = "Nothing selected"; l2 = "Click a surface in the map"; }
        text(px0 + m, y, l1, 12 * UI, INK, w); text(px0 + m, y + 20 * UI, l2, 9.5f * UI, DIM, w); y += 42 * UI; const float g = 6 * UI, bh = 30 * UI, b3 = (w - 2 * g) / 3;
        button(px0 + m, y, b3, bh, "Undo", H_UNDO, false, !undoS.empty()); button(px0 + m + b3 + g, y, b3, bh, "Redo", H_REDO, false, !redoS.empty()); button(px0 + m + 2 * (b3 + g), y, b3, bh, "Original", H_ORIG, false, nSel > 0); y += bh + g;
        button(px0 + m, y, b3, bh, "Open", H_OPEN); button(px0 + m + b3 + g, y, w - b3 - g, bh, dirty ? "Save" : "Saved", H_SAVE, dirty, dirty);
        // over the map: how much a click takes; the light; the keys
        float x = m; const char* md[3] = { "One piece", "Whole wall", "All the same" }; for (int i = 0; i < 3; i++) { float bw = textW(md[i], 10 * UI) + 24 * UI; button(x, m, bw, 30 * UI, md[i], H_MODE, selMode == i, true, std::to_string(i)); x += bw + 2 * UI; }
        const char* lt = "Brighten"; button(x + 12 * UI, m, textW(lt, 10 * UI) + 24 * UI, 30 * UI, lt, H_LIGHT, flatLight);
        const char* h = "Drag to look    WASD to fly, E and Q up and down, Shift faster    Shift-click adds    Right-click paints"; float hw = textW(h, 9 * UI); if (hw + 2 * m < px0) { rect(m - 8 * UI, HH - m - 18 * UI, hw + 16 * UI, 24 * UI, { 0, 0, 0, 0.55f }); text(m, HH - m - 11 * UI, h, 9 * UI, INK); }
    }
    if (!toast.empty() && SDL_GetTicks() - toastAt < 4000) { float w = textW(toast, 11 * UI) + 28 * UI, cx = (M.ok ? viewW() : (float)WW) / 2; rect(cx - w / 2, HH - 92 * UI, w, 34 * UI, { 0, 0, 0, 0.8f }); text(cx - w / 2 + 14 * UI, HH - 80 * UI, toast, 11 * UI, GOLD); }
    if (modal) { hots.clear(); rect(0, 0, (float)WW, (float)HH, { 0, 0, 0, 0.6f }); float w = 440 * UI, h = 150 * UI, x = (WW - w) / 2, y = (HH - h) / 2; rect(x, y, w, h, PANEL); text(x + 24 * UI, y + 26 * UI, "Save your changes first?", 15 * UI, INK); text(x + 24 * UI, y + 56 * UI, "They go in " + fs::path(savePath()).filename().string() + ". Your original isn't touched.", 9.5f * UI, DIM, w - 48 * UI);
        button(x + 24 * UI, y + 96 * UI, 120 * UI, 32 * UI, "Save", H_MSAVE, true); button(x + 152 * UI, y + 96 * UI, 136 * UI, 32 * UI, "Don't save", H_MDROP); button(x + 296 * UI, y + 96 * UI, 120 * UI, 32 * UI, "Cancel", H_MCANCEL); }
}

// ---- the 3D side
static void ribbon(std::vector<float>& o, const std::vector<int>& v, float w) {   // the outline of a set of faces: a strip inside each edge that no other of them continues
    for (int i : v) { const Face& f = M.f[i]; const size_t n = f.p.size(); V c; for (V p : f.p) c = c + p; c = c * (1.0f / n);
        for (size_t k = 0; k < n; k++) { V a = f.p[k], b = f.p[(k + 1) % n]; float L = len(b - a); if (L < 0.5f) continue; V d = (b - a) * (1 / L), in = norm(cross(f.n, d)); if (dot(in, c - a) < 0) in = in * -1; const int st = std::max(1, (int)(L / 16));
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
    if (lastHover != hoverFace || lastMode != selMode || lastEdits != ed || meshOld) { ho.clear(); if (hoverFace >= 0) ribbon(ho, spread(hoverFace), 1.2f); lastHover = hoverFace; lastMode = selMode; lastEdits = ed; meshOld = false; }
    pBindVertexArray(vaoL); pBindBuffer(GL_ARRAY_BUFFER, vboL); for (int k = 0; k < 2; k++) { auto& o = k ? so : ho; if (o.empty()) continue; pBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(o.size() * 4), o.data(), GL_STREAM_DRAW); if (k) pUniform4f(pGetUniformLocation(progW, "uC"), GOLD.r, GOLD.g, GOLD.b, 1); else pUniform4f(pGetUniformLocation(progW, "uC"), 1, 1, 1, 0.6f); glDrawArrays(GL_TRIANGLES, 0, (GLsizei)(o.size() / 3)); }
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
    case H_ORIG: if (nSel) setFaces(selected(), "", true); break; case H_MSAVE: doSave(); hadEdits = false; if (!dirty) afterModal(); else modal = 0; break; case H_MDROP: hadEdits = true; dirty = false; afterModal(); break; case H_BACK: M.ok = true; dirty = hadEdits; break; case H_MCANCEL: modal = 0; pendingOpen.clear(); break; default: break; }
}
static bool downL = false, downR = false, dragged = false, onUI = false; static float downX, downY;
static void event(const SDL_Event& e) {
    float sx = 1, sy = 1; { int w = 1, h = 1; SDL_GetWindowSize(win, &w, &h); sx = (float)WW / std::max(1, w); sy = (float)HH / std::max(1, h); }
    if (e.type == SDL_QUIT) { if (dirty && M.ok) { modal = 1; pendingOpen = "\x01quit"; } else running = false; }
    else if (e.type == SDL_DROPFILE) { std::string p = e.drop.file; SDL_free(e.drop.file); wantOpen(p); }
    else if (e.type == SDL_MOUSEMOTION) { mX = e.motion.x * sx; mY = e.motion.y * sy; if ((downL || downR) && !onUI) { if (!dragged && fabsf(mX - downX) + fabsf(mY - downY) > 5 * UI) dragged = true; if (dragged) { yaw -= e.motion.xrel * sx * 0.0035f / UI; pitch = std::max(-1.55f, std::min(1.55f, pitch - e.motion.yrel * sy * 0.0035f / UI)); } } }
    else if (e.type == SDL_MOUSEBUTTONDOWN && (e.button.button == SDL_BUTTON_LEFT || e.button.button == SDL_BUTTON_RIGHT)) { mX = downX = e.button.x * sx; mY = downY = e.button.y * sy; dragged = false; const Hot* h = hotAt(); onUI = h || modal || !M.ok; (e.button.button == SDL_BUTTON_LEFT ? downL : downR) = true; SDL_CaptureMouse(SDL_TRUE); if (h && e.button.button == SDL_BUTTON_LEFT) press(*h); }
    else if (e.type == SDL_MOUSEBUTTONUP && (e.button.button == SDL_BUTTON_LEFT || e.button.button == SDL_BUTTON_RIGHT)) { const bool L = e.button.button == SDL_BUTTON_LEFT, was = L ? downL : downR; (L ? downL : downR) = false; SDL_CaptureMouse(SDL_FALSE); mX = e.button.x * sx; mY = e.button.y * sy;
        if (was && !dragged && !onUI && M.ok && !modal) { int f = pick(mX, mY); if (L) selectAt(f, SDL_GetModState() & (KMOD_SHIFT | KMOD_CTRL)); else if (f >= 0) { if (brush.empty()) say("Pick a texture first, then right-click to paint with it"); else { std::vector<int> v = sel[f] ? selected() : spread(f); setFaces(v, brush, false); } } } }
    else if (e.type == SDL_MOUSEWHEEL && M.ok && !modal) { if (mX >= viewW()) scroll -= e.wheel.y * 60 * UI; else { V f, r, u; camAxes(f, r, u); cam = cam + f * (e.wheel.y * 48.0f); } }
    else if (e.type == SDL_KEYDOWN) { const SDL_Keycode k = e.key.keysym.sym; const bool ctrl = e.key.keysym.mod & KMOD_CTRL, sh = e.key.keysym.mod & KMOD_SHIFT;
        if (modal) { if (k == SDLK_ESCAPE) { modal = 0; pendingOpen.clear(); } else if (k == SDLK_RETURN) press({ 0, 0, 0, 0, H_MSAVE, "" }); return; }
        if (!M.ok && k == SDLK_ESCAPE && !M.f.empty()) { press({ 0, 0, 0, 0, H_BACK, "" }); return; }
        if (ctrl && k == SDLK_o) { findMaps(); wantOpen(""); } if (!M.ok) return;
        if (ctrl && k == SDLK_s) { if (dirty) doSave(); else say("Nothing to save"); } else if (ctrl && ((k == SDLK_z && sh) || k == SDLK_y)) step(redoS, undoS, false); else if (ctrl && k == SDLK_z) step(undoS, redoS, true);
        else if (k == SDLK_ESCAPE) clearSel(); else if (!ctrl && k >= SDLK_1 && k <= SDLK_3) selMode = k - SDLK_1; else if (!ctrl && k == SDLK_l) flatLight = !flatLight; else if ((k == SDLK_BACKSPACE || k == SDLK_DELETE) && nSel) setFaces(selected(), "", true); }
}
static bool fly(float dt) {   // true while moving
    if (!M.ok || modal) return false; const Uint8* k = SDL_GetKeyboardState(nullptr); if (SDL_GetModState() & (KMOD_CTRL | KMOD_ALT)) return false; V f, r, u, d; camAxes(f, r, u);
    if (k[SDL_SCANCODE_W] || k[SDL_SCANCODE_UP]) d = d + f; if (k[SDL_SCANCODE_S] || k[SDL_SCANCODE_DOWN]) d = d - f; if (k[SDL_SCANCODE_D] || k[SDL_SCANCODE_RIGHT]) d = d + r; if (k[SDL_SCANCODE_A] || k[SDL_SCANCODE_LEFT]) d = d - r; if (k[SDL_SCANCODE_E] || k[SDL_SCANCODE_SPACE]) d.z += 1; if (k[SDL_SCANCODE_Q] || k[SDL_SCANCODE_C]) d.z -= 1;
    if (len(d) < 0.01f) return false; cam = cam + norm(d) * (speed * dt * (k[SDL_SCANCODE_LSHIFT] || k[SDL_SCANCODE_RSHIFT] ? 3.0f : 1.0f)); return true;
}
static bool shot(const std::string& path) { std::vector<uint8_t> p((size_t)WW * HH * 4); glReadPixels(0, 0, WW, HH, GL_BGRA, GL_UNSIGNED_BYTE, p.data()); SDL_Surface* s = SDL_CreateRGBSurface(0, WW, HH, 32, 0xff0000, 0xff00, 0xff, 0); for (int y = 0; y < HH; y++) memcpy((uint8_t*)s->pixels + y * s->pitch, &p[(size_t)(HH - 1 - y) * WW * 4], (size_t)WW * 4); bool ok = SDL_SaveBMP(s, path.c_str()) == 0; SDL_FreeSurface(s); return ok; }
// tests: the same events a hand would make. at x y | click x y | rclick x y | drag x y dx dy | sw NAME | key NAME | wheel n | cam x y z yaw pitch | shot FILE | info
static int runScript(const std::string& s) {
    size_t a = 0; auto mv = [&](float x, float y) { mX = x; mY = y; hoverFace = pick(x, y); }; auto btn = [&](Uint32 t, int b, int x, int y) { SDL_Event e{}; e.type = t; e.button.button = (Uint8)b; e.button.x = x; e.button.y = y; event(e); };
    while (a <= s.size()) { size_t z = s.find(';', a); std::string c = s.substr(a, z == std::string::npos ? std::string::npos : z - a); a = z == std::string::npos ? s.size() + 1 : z + 1; char w[40] = "", t[400] = ""; float n[5] = {}; sscanf(c.c_str(), " %39s %399s", w, t); sscanf(c.c_str(), " %*s %f %f %f %f %f", n, n + 1, n + 2, n + 3, n + 4); std::string W = w; frame();
        if (W == "at") mv(n[0], n[1]); else if (W == "click" || W == "rclick") { int b = W == "click" ? SDL_BUTTON_LEFT : SDL_BUTTON_RIGHT; mv(n[0], n[1]); frame(); btn(SDL_MOUSEBUTTONDOWN, b, (int)n[0], (int)n[1]); btn(SDL_MOUSEBUTTONUP, b, (int)n[0], (int)n[1]); }
        else if (W == "drag") { btn(SDL_MOUSEBUTTONDOWN, SDL_BUTTON_LEFT, (int)n[0], (int)n[1]); SDL_Event e{}; e.type = SDL_MOUSEMOTION; e.motion.x = (int)(n[0] + n[2]); e.motion.y = (int)(n[1] + n[3]); e.motion.xrel = (int)n[2]; e.motion.yrel = (int)n[3]; event(e); btn(SDL_MOUSEBUTTONUP, SDL_BUTTON_LEFT, (int)(n[0] + n[2]), (int)(n[1] + n[3])); }
        else if (W == "sw" || W == "over") { bool ok = false; for (int pass = 0; pass < 60 && !ok; pass++) { frame(); for (auto& h : hots) if (h.id == H_SW && h.s == t && h.y >= 0 && h.y + h.h < HH - 164 * UI) { mv(h.x + h.w / 2, h.y + h.h / 3); frame(); if (W == "sw") { btn(SDL_MOUSEBUTTONDOWN, SDL_BUTTON_LEFT, (int)mX, (int)mY); btn(SDL_MOUSEBUTTONUP, SDL_BUTTON_LEFT, (int)mX, (int)mY); } ok = true; break; } if (!ok) scroll = pass ? scroll + 40 * UI : 0; } if (!ok) { fprintf(stderr, "no swatch %s\n", t); return 1; } }
        else if (W == "press") { bool ok = false; for (auto& h : hots) if (h.id == atoi(t)) { Hot q = h; press(q); ok = true; break; } if (!ok) { fprintf(stderr, "no button %s\n", t); return 1; } }
        else if (W == "key") { SDL_Event e{}; e.type = SDL_KEYDOWN; std::string k = t; if (k.rfind("ctrl+", 0) == 0) { e.key.keysym.mod = KMOD_LCTRL; k = k.substr(5); } e.key.keysym.sym = SDL_GetKeyFromName(k.c_str()); event(e); }
        else if (W == "cam") { cam = { n[0], n[1], n[2] }; yaw = n[3]; pitch = n[4]; } else if (W == "wheel") { SDL_Event e{}; e.type = SDL_MOUSEWHEEL; e.wheel.y = (int)n[0]; event(e); }
        else if (W == "shot") { frame(); if (!shot(t)) return 1; }
        else if (W == "info") printf("faces %zu selected %d hover %s dirty %d undo %zu open %d modal %d cam %.0f %.0f %.0f\n", M.f.size(), nSel, hoverFace >= 0 ? faceTex(hoverFace).c_str() : "-", (int)dirty, undoS.size(), (int)M.ok, modal, cam.x, cam.y, cam.z); }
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
        uint32_t now = SDL_GetTicks(); float dt = std::min(0.05f, (now - last) / 1000.0f); last = now; if (fly(dt)) busy = 3; busy--; hoverFace = modal || downL || downR || hotAt() ? -1 : pick(mX, mY); frame(); SDL_GL_SwapWindow(win); }
    SDL_GL_DeleteContext(gc); SDL_DestroyWindow(win); SDL_Quit(); return 0;
}
