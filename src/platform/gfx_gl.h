// gfx_gl.h - gfx.h on OpenGL 3.3 core and OpenGL ES 3.0. See gfx.h for what each call promises.
#pragma once
#include "progkey.h"   // 5.1 the programs' keys (FCF_DUMP_PROGS, the Vulkan backend)
#ifndef GL_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_TEXTURE_MAX_ANISOTROPY_EXT 0x84FE
#define GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT 0x84FF
#endif

namespace gfx {
namespace gl {
struct TexObj { GLenum kind = 0; GLuint name = 0; };   // kind: GL_TEXTURE_2D, GL_TEXTURE_CUBE_MAP or GL_RENDERBUFFER
struct BufObj { GLuint vao = 0, vbo = 0, ebo = 0; };
static std::vector<TexObj> tex(1);
static std::vector<BufObj> buf(1);
static std::vector<GLuint> fbo(1, 0);                   // fbo[0]: the screen
static GLuint emptyVAO = 0;
#ifdef __EMSCRIPTEN__
// 3.0 the browser: WebGL refuses a draw that reads a texture the framebuffer is writing into (desktop GL lets it
// through, undefined). So the web build remembers each framebuffer's attachments and the texture on each unit, and
// never leaves one of them bound for reading while that framebuffer is drawn into
static std::vector<std::pair<GLuint, GLuint>> fboAtt(1);   // per framebuffer: its colour and depth texture names
static GLuint unitTex[16] = {}; static int curFbo = 0;
// 2.9.9.10 and what each unit is meant to hold (wantTex / wantKind): a texture taken off a unit while its framebuffer was
// drawn into goes back on as soon as another one is. (Before, it stayed off: the shadow map and the reflection cube are
// bound once a frame, before the shadow and cube passes, so the main pass had neither: no shadows round the car, no
// reflections on it, in the browser only)
static GLuint wantTex[16] = {}; static GLenum wantKind[16] = {};
static bool writing(GLuint name) { return name && curFbo > 0 && curFbo < (int)fboAtt.size() && (fboAtt[curFbo].first == name || fboAtt[curFbo].second == name); }
static void dropWritten() {
    for (int u = 0; u < 16; u++) {
        GLuint w = wantTex[u] && !writing(wantTex[u]) ? wantTex[u] : 0; if (w == unitTex[u]) continue;
        glActiveTexture(GL_TEXTURE0 + u); if (w) glBindTexture(wantKind[u], w); else { glBindTexture(GL_TEXTURE_2D, 0); glBindTexture(GL_TEXTURE_CUBE_MAP, 0); } unitTex[u] = w;
    }
}
#endif
static const GLenum SCRATCH = GL_TEXTURE7;              // textures are made here, so the units the game uses keep what is bound to them
struct FmtGL { GLint internal; GLenum format, type; };
static FmtGL fmtGL(Fmt f) {
    switch (f) {
    case R8: return { GL_R8, GL_RED, GL_UNSIGNED_BYTE };
    case R16F: return { GL_R16F, GL_RED, GL_FLOAT };
    case RGB8: return { GL_RGB8, GL_RGB, GL_UNSIGNED_BYTE };
    case RGBA8: return { GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE };
    case RGBA16F: return { GL_RGBA16F, GL_RGBA, GL_FLOAT };
    case RGBA32F: return { GL_RGBA32F, GL_RGBA, GL_FLOAT };
    default: return { GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT };
    }
}
static Tex newTex(GLenum kind) { TexObj o; o.kind = kind; if (kind == GL_RENDERBUFFER) glGenRenderbuffers(1, &o.name); else glGenTextures(1, &o.name); tex.push_back(o); return (Tex)(tex.size() - 1); }
static void sampler(GLenum kind, Sampler s) {
    glTexParameteri(kind, GL_TEXTURE_MIN_FILTER, s.mips ? GL_LINEAR_MIPMAP_LINEAR : s.linear ? GL_LINEAR : GL_NEAREST);
    glTexParameteri(kind, GL_TEXTURE_MAG_FILTER, s.linear ? GL_LINEAR : GL_NEAREST);
    GLint wrap = s.repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE;
    glTexParameteri(kind, GL_TEXTURE_WRAP_S, wrap); glTexParameteri(kind, GL_TEXTURE_WRAP_T, wrap); if (kind == GL_TEXTURE_CUBE_MAP) glTexParameteri(kind, GL_TEXTURE_WRAP_R, wrap);
    if (s.compare) { glTexParameteri(kind, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE); glTexParameteri(kind, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL); }
}
static void attribs(Layout l) {
    static const int MESH[] = { 3, 3, 3, 2, 1, 0 }, PART[] = { 3, 2, 4, 2, 0 }, UI[] = { 2, 2, 4, 0 };
    const int* sz = l == L_MESH ? MESH : l == L_PART ? PART : UI; int stride = l == L_MESH ? 48 : l == L_PART ? 44 : 32; size_t off = 0;
    for (int i = 0; sz[i]; i++) { glEnableVertexAttribArray(i); glVertexAttribPointer(i, sz[i], GL_FLOAT, GL_FALSE, stride, (void*)off); off += sz[i] * 4; }
}
}   // namespace gl

static void init() {
    glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); glDisable(GL_CULL_FACE); glPixelStorei(GL_UNPACK_ALIGNMENT, 1); glPixelStorei(GL_PACK_ALIGNMENT, 1);
#ifndef FCF_GLES
    glEnable(GL_MULTISAMPLE); glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);   // always on in GLES 3
#endif
    glGenVertexArrays(1, &gl::emptyVAO);
}
static int maxSamples() { GLint ms = 0; glGetIntegerv(0x8D57 /* GL_MAX_SAMPLES */, &ms); return ms; }
static int maxAniso() {
    float fa = 1; if (SDL_GL_ExtensionSupported("GL_EXT_texture_filter_anisotropic") || SDL_GL_ExtensionSupported("GL_ARB_texture_filter_anisotropic")) glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &fa);
    return (int)fa;
}

// ---- textures ----
static void tex2D(Tex& t, Fmt f, int w, int h, const void* px, Sampler s) {
    if (!t) t = gl::newTex(GL_TEXTURE_2D);
    gl::FmtGL g = gl::fmtGL(f); glActiveTexture(gl::SCRATCH); glBindTexture(GL_TEXTURE_2D, gl::tex[t].name);
    glTexImage2D(GL_TEXTURE_2D, 0, g.internal, w, h, 0, g.format, g.type, px);
    if (s.mips && px) glGenerateMipmap(GL_TEXTURE_2D);
    gl::sampler(GL_TEXTURE_2D, s); glBindTexture(GL_TEXTURE_2D, 0);
}
static void tex2DArray(Tex& t, int w, int h, int layers, const void* rgba8, Sampler s) {   // 3.6.10.57 the façades (facades.h): RGBA8, layer after layer
    if (!t) t = gl::newTex(GL_TEXTURE_2D_ARRAY);
    glActiveTexture(gl::SCRATCH); glBindTexture(GL_TEXTURE_2D_ARRAY, gl::tex[t].name);
    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, w, h, layers, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba8);
    if (s.mips) glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    gl::sampler(GL_TEXTURE_2D_ARRAY, s); glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
}
static void texCube(Tex& t, Fmt f, int size, Sampler s) {
    if (!t) t = gl::newTex(GL_TEXTURE_CUBE_MAP);
    gl::FmtGL g = gl::fmtGL(f); glActiveTexture(gl::SCRATCH); glBindTexture(GL_TEXTURE_CUBE_MAP, gl::tex[t].name);
    for (int i = 0; i < 6; i++) glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, g.internal, size, size, 0, g.format, g.type, nullptr);
    gl::sampler(GL_TEXTURE_CUBE_MAP, s); glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
}
static void renderbuffer(Tex& t, Fmt f, int w, int h, int samples) {
    if (!t) t = gl::newTex(GL_RENDERBUFFER);
    glBindRenderbuffer(GL_RENDERBUFFER, gl::tex[t].name); glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, gl::fmtGL(f).internal, w, h);
}
static void aniso(Tex t, int n) { if (!t) return; glActiveTexture(gl::SCRATCH); glBindTexture(gl::tex[t].kind, gl::tex[t].name); glTexParameterf(gl::tex[t].kind, GL_TEXTURE_MAX_ANISOTROPY_EXT, (float)n); glBindTexture(gl::tex[t].kind, 0); }
static void mips(Tex t) { glActiveTexture(gl::SCRATCH); glBindTexture(gl::tex[t].kind, gl::tex[t].name); glGenerateMipmap(gl::tex[t].kind); glBindTexture(gl::tex[t].kind, 0); }
static void bind(int unit, Tex t) {
#ifdef __EMSCRIPTEN__
    if (unit >= 0 && unit < 16) { gl::wantTex[unit] = t ? gl::tex[t].name : 0; gl::wantKind[unit] = t ? gl::tex[t].kind : GL_TEXTURE_2D; }   // (2.9.9.10 kept, to put back)
    if (t && gl::writing(gl::tex[t].name)) t = 0;   // (being drawn into: nothing to read this pass)
    if (unit >= 0 && unit < 16) gl::unitTex[unit] = t ? gl::tex[t].name : 0;
#endif
    glActiveTexture(GL_TEXTURE0 + unit); glBindTexture(t ? gl::tex[t].kind : GL_TEXTURE_2D, t ? gl::tex[t].name : 0);
}

// ---- targets ----
static void target(Target& t, Tex color, int face, Tex depth) {
    if (!t) { GLuint f; glGenFramebuffers(1, &f); gl::fbo.push_back(f); t = (Target)(gl::fbo.size() - 1); }
    glBindFramebuffer(GL_FRAMEBUFFER, gl::fbo[t]);
    auto attach = [](GLenum at, Tex x, int face) {
        if (!x) return; const gl::TexObj& o = gl::tex[x];
        if (o.kind == GL_RENDERBUFFER) glFramebufferRenderbuffer(GL_FRAMEBUFFER, at, GL_RENDERBUFFER, o.name);
        else glFramebufferTexture2D(GL_FRAMEBUFFER, at, o.kind == GL_TEXTURE_CUBE_MAP ? GL_TEXTURE_CUBE_MAP_POSITIVE_X + face : GL_TEXTURE_2D, o.name, 0);
    };
    attach(GL_COLOR_ATTACHMENT0, color, face < 0 ? 0 : face); attach(GL_DEPTH_ATTACHMENT, depth, 0);
    if (!color) { GLenum none = GL_NONE; glDrawBuffers(1, &none); glReadBuffer(GL_NONE); }
#ifdef __EMSCRIPTEN__
    if ((int)gl::fboAtt.size() <= (int)t) gl::fboAtt.resize(t + 1);
    gl::fboAtt[t] = { color ? gl::tex[color].name : 0, depth ? gl::tex[depth].name : 0 }; gl::curFbo = (int)t; gl::dropWritten();
#endif
}
static void use(Target t, int w, int h) {
    glBindFramebuffer(GL_FRAMEBUFFER, gl::fbo[t]); glViewport(0, 0, w, h);
#ifdef __EMSCRIPTEN__
    gl::curFbo = (int)t; gl::dropWritten();
#endif
}
static void clear(bool color, bool depth) { glClear((color ? GL_COLOR_BUFFER_BIT : 0) | (depth ? GL_DEPTH_BUFFER_BIT : 0)); }
static void resolve(Target from, Target to, int w, int h) {
    glBindFramebuffer(GL_READ_FRAMEBUFFER, gl::fbo[from]); glBindFramebuffer(GL_DRAW_FRAMEBUFFER, gl::fbo[to]);
    glBlitFramebuffer(0, 0, w, h, 0, 0, w, h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
}

// ---- geometry ----
static void buffer(Buf& b, Layout l) {
    gl::BufObj o; glGenVertexArrays(1, &o.vao); glGenBuffers(1, &o.vbo); glBindVertexArray(o.vao); glBindBuffer(GL_ARRAY_BUFFER, o.vbo); gl::attribs(l);
    gl::buf.push_back(o); b = (Buf)(gl::buf.size() - 1);
}
static void data(Buf b, const void* p, size_t bytes, bool stream) { glBindVertexArray(gl::buf[b].vao); glBindBuffer(GL_ARRAY_BUFFER, gl::buf[b].vbo); glBufferData(GL_ARRAY_BUFFER, bytes, p, stream ? GL_STREAM_DRAW : GL_DYNAMIC_DRAW); }
static void draw(Buf b, int first, int n) { if (n <= 0) return; glBindVertexArray(gl::buf[b].vao); glDrawArrays(GL_TRIANGLES, first, n); }
static void mesh(Buf& b, const void* v, int nv, const uint32_t* idx, int ni) {
    if (!b) { gl::BufObj o; glGenVertexArrays(1, &o.vao); glGenBuffers(1, &o.vbo); glGenBuffers(1, &o.ebo); gl::buf.push_back(o); b = (Buf)(gl::buf.size() - 1); }
    const gl::BufObj& o = gl::buf[b]; glBindVertexArray(o.vao); glBindBuffer(GL_ARRAY_BUFFER, o.vbo);
    glBufferData(GL_ARRAY_BUFFER, (size_t)nv * 48, v, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, o.ebo); glBufferData(GL_ELEMENT_ARRAY_BUFFER, (size_t)ni * 4, idx, GL_STATIC_DRAW);
    gl::attribs(L_MESH); glBindVertexArray(0);
}
static void meshStream(Buf& b, const void* v, int nv, const uint32_t* idx, int ni, bool same) { if (nv <= 0 || ni <= 0) return; if (!b || !same) mesh(b, v, nv, idx, ni); else { glBindBuffer(GL_ARRAY_BUFFER, gl::buf[b].vbo); glBufferData(GL_ARRAY_BUFFER, (size_t)nv * 48, v, GL_STREAM_DRAW); } }   // (6.9.4 as in gfx_vk.h)
// 3.6.5 a mesh in two steps, as on the 360 (its chunk cutting is CPU work the background build does off the game
// thread). Here preparing is just keeping a copy; committing is the upload
struct MeshPrep { std::vector<uint8_t> v; std::vector<uint32_t> i; int nv = 0, ni = 0; };
static void meshPrepare(MeshPrep& out, const void* v, int nv, const uint32_t* idx, int ni) { out.nv = nv; out.ni = ni; out.v.assign((const uint8_t*)v, (const uint8_t*)v + (size_t)nv * 48); out.i.assign(idx, idx + ni); }
static void meshCommit(Buf& b, MeshPrep& p) { mesh(b, p.v.data(), p.nv, p.i.data(), p.ni); p = MeshPrep(); }
static bool tex2DSome(Tex& t, Fmt f, int w, int h, const void* px, Sampler s, int& row, int) { tex2D(t, f, w, h, px, s); row = h; return true; }   // (3.6.10.6 the 360 does it a few rows a call)
static bool meshCommitSome(Buf& b, MeshPrep& p, int) { meshCommit(b, p); return true; }   // (3.6.6 one mesh a call is small enough here)
static void drawMeshRange(Buf b, int first, int ni) { if (ni <= 0) return; glBindVertexArray(gl::buf[b].vao); glDrawElements(GL_TRIANGLES, ni, GL_UNSIGNED_INT, (void*)((size_t)first * sizeof(uint32_t))); }
static void drawMesh(Buf b, int ni) { drawMeshRange(b, 0, ni); }
static void drawFull() { glBindVertexArray(gl::emptyVAO); glDrawArrays(GL_TRIANGLES, 0, 3); }

// ---- state ----
static void depthTest(bool on) { if (on) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST); }
static void depthWrite(bool on) { glDepthMask(on ? GL_TRUE : GL_FALSE); }
static bool keepA = false;   // (5.8.1 blending leaves the target's alpha as it was: the scene's, which holds the temperatures, FS_COMMON finish)
static void keepAlpha(bool on) { keepA = on; }
static void blend(Blend m) {
    if (m == B_OFF) { glDisable(GL_BLEND); return; }
    const GLenum sf = m == B_ALPHA ? GL_SRC_ALPHA : GL_ONE, df = m == B_ADD ? GL_ONE : m == B_FOG ? GL_SRC_ALPHA : GL_ONE_MINUS_SRC_ALPHA;
    glEnable(GL_BLEND); if (keepA) glBlendFuncSeparate(sf, df, GL_ZERO, GL_ONE); else glBlendFunc(sf, df);
}
static void offset(float factor, float units) { if (factor == 0 && units == 0) { glDisable(GL_POLYGON_OFFSET_FILL); return; } glEnable(GL_POLYGON_OFFSET_FILL); glPolygonOffset(factor, units); }
static void cull(bool on) { if (on) { glEnable(GL_CULL_FACE); glCullFace(GL_BACK); glFrontFace(GL_CCW); } else glDisable(GL_CULL_FACE); }
static void readRGBA(int w, int h, unsigned char* out) { glPixelStorei(GL_PACK_ALIGNMENT, 1); glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, out); }
static void finish() { glFinish(); }
}   // namespace gfx

// ---- shaders ----
struct Prog {
    GLuint id = 0; std::unordered_map<std::string, GLint> loc;
    GLint L(const char* n) { auto it = loc.find(n); if (it != loc.end()) return it->second; GLint l = glGetUniformLocation(id, n); loc[n] = l; return l; }
    void use() { glUseProgram(id); }
    bool has(const char* n) { return L(n) >= 0; }
    void f1(const char* n, float v) { glUniform1f(L(n), v); }
    void f2(const char* n, float a, float b) { glUniform2f(L(n), a, b); }
    void i1(const char* n, int v) { glUniform1i(L(n), v); }
    void v3(const char* n, V3 v) { glUniform3f(L(n), v.x, v.y, v.z); }
    void v4(const char* n, float a, float b, float c, float d) { glUniform4f(L(n), a, b, c, d); }
    void v4n(const char* n, int count, const float* v) { glUniform4fv(L(n), count, v); }   // (4.4 an array of vec4s at once: the light probes)
    void m4(const char* n, const M4& m) { glUniformMatrix4fv(L(n), 1, GL_FALSE, m.m); if (g_rtRec && n[1] == 'M' && !strcmp(n, "uModel")) g_rtModel = m; }   // (3.6.10.73 rt.h: the instance's place)
};
// Shaders are written as GLSL 3.30. On OpenGL ES the version line is swapped for the ES 3.00 one plus default precisions;
// the bodies are kept to the subset both accept (no implicit int-to-float conversions, for one).
static GLuint compile(GLenum type, const char* a, const char* b) {
    GLuint s = glCreateShader(type); const char* head = "";
#ifdef FCF_GLES
    static const char V330[] = "#version 330 core";
    head = "#version 300 es\nprecision highp float;\nprecision highp int;\nprecision highp sampler2D;\nprecision highp samplerCube;\nprecision highp sampler2DShadow;\nprecision highp sampler2DArray;\n";
    if (!strncmp(a, V330, sizeof V330 - 1)) a += sizeof V330 - 1; else if (!strncmp(b, V330, sizeof V330 - 1)) b += sizeof V330 - 1;
#endif
#ifndef FCF_GLES
    // 3.6.10.2 on OpenGL 4.x the shaders are compiled as GLSL 4.60 / 4.50: the 3.30 bodies are valid there unchanged, and
    // what HIGH adds later (tessellation, compute) can be used. #define FCF_GL4 lets a shader tell
    static const char V330[] = "#version 330 core";
    if (plat::glVersion >= 45) {
        head = plat::glVersion >= 46 ? "#version 460 core\n#define FCF_GL4 1\n" : "#version 450 core\n#define FCF_GL4 1\n";
        if (!strncmp(a, V330, sizeof V330 - 1)) a += sizeof V330 - 1; else if (!strncmp(b, V330, sizeof V330 - 1)) b += sizeof V330 - 1;
    }
#endif
    // 4.0 every GL shader is told it is one (#define FCF_GLAPI): what the 360's compiler is not given (the interiors' zones and lamps)
    std::string h2 = head; { static const char V3H[] = "#version 330 core"; if (!*head && !strncmp(a, V3H, sizeof V3H - 1)) { h2 = "#version 330 core\n"; a += sizeof V3H - 1; } else if (!*head && !strncmp(b, V3H, sizeof V3H - 1)) { h2 = "#version 330 core\n"; b += sizeof V3H - 1; } }
    h2 += "#define FCF_GLAPI 1\n";
    const char* src[3] = { h2.c_str(), a, b };
    glShaderSource(s, 3, src, nullptr); glCompileShader(s);
    if (const char* dir = getenv("FCF_DUMP_SHADERS")) {   // write every shader exactly as it is handed to the driver (to check them with another compiler)
        static int n = 0; char path[512]; snprintf(path, sizeof path, "%s/%02d.%s", dir, n++, type == GL_VERTEX_SHADER ? "vert" : "frag");
        if (FILE* f = fopen(path, "w")) { fputs(head, f); fputs(a, f); fputs(b, f); fclose(f); }
    }
    GLint ok; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) { char log[4096]; glGetShaderInfoLog(s, 4096, nullptr, log); fprintf(stderr, "SHADER ERROR:\n%s\n", log); fatal("This graphics driver rejected one of the game's shaders:", log); }
    return s;
}
// 5.1 FCF_DUMP_PROGS=DIR: each makeProg / makeProgTess / makeCompute writes DIR/<key>.json with the exact sources it was
// given (tools/vk/gen_shaders.py makes src/vk_shaders.h from them). Without the variable it does nothing
static void dumpProg(const char* name, const char* kind, const char* const* parts, int n) {
    const char* dir = getenv("FCF_DUMP_PROGS"); if (!dir || !*dir) return;
    uint64_t key = progKey(parts, n); char hex[17]; snprintf(hex, sizeof hex, "%016llx", (unsigned long long)key);
    std::string path = std::string(dir) + "/" + hex + ".json"; FILE* f = fopen(path.c_str(), "wb"); if (!f) return;
    auto str = [f](const char* s) {   // a JSON string
        fputc('"', f);
        for (const unsigned char* p = (const unsigned char*)s; *p; p++) {
            if (*p == '"' || *p == '\\') { fputc('\\', f); fputc(*p, f); } else if (*p == '\n') fputs("\\n", f); else if (*p == '\t') fputs("\\t", f);
            else if (*p < 0x20) fprintf(f, "\\u%04x", *p); else fputc(*p, f);
        }
        fputc('"', f);
    };
    fprintf(f, "{\"key\": \"%s\", \"name\": ", hex); str(name); fprintf(f, ", \"kind\": \"%s\", \"sources\": [", kind);
    for (int i = 0; i < n; i++) { if (i) fputs(", ", f); str(parts[i]); }
    fputs("]}\n", f); fclose(f);
}
#ifndef FCF_GLES
// 3.6.10.3 OpenGL 4.x (gl4 true): a program with tessellation stages, a compute program, a mesh drawn as patches
static bool gl4on = false;
static GLuint linkOf(std::initializer_list<GLuint> sh) {
    GLuint id = glCreateProgram(); for (GLuint s : sh) glAttachShader(id, s); glLinkProgram(id);
    GLint ok; glGetProgramiv(id, GL_LINK_STATUS, &ok);
    if (!ok) { char log[4096]; glGetProgramInfoLog(id, 4096, nullptr, log); fprintf(stderr, "LINK ERROR:\n%s\n", log); fatal("This graphics driver could not link one of the game's shaders:", log); }
    return id;
}
static Prog makeProgTess(const char* vs, const char* tcs, const char* tes, const char* fsCommon, const char* fs) {
    { const char* parts[5] = { vs, tcs, tes, fsCommon, fs }; dumpProg("tess", "tess", parts, 5); }
    Prog p; p.id = linkOf({ compile(GL_VERTEX_SHADER, vs, ""), compile(GL_TESS_CONTROL_SHADER, tcs, ""), compile(GL_TESS_EVALUATION_SHADER, tes, ""), compile(GL_FRAGMENT_SHADER, fsCommon, fs) });
    return p;
}
static Prog makeCompute(const char* src) { dumpProg("compute", "compute", &src, 1); Prog p; p.id = linkOf({ compile(GL_COMPUTE_SHADER, src, "") }); return p; }
// 3.6.10.13 the picture and its depth so far, copied to textures (a multisampled target resolved as it goes)
static void copyDepth(gfx::Target from, gfx::Target to, int w, int h) {   // 3.6.10.56 the scene's depth, for motion blur and depth of field
    glBindFramebuffer(GL_READ_FRAMEBUFFER, gfx::gl::fbo[from]); glBindFramebuffer(GL_DRAW_FRAMEBUFFER, gfx::gl::fbo[to]);
    glBlitFramebuffer(0, 0, w, h, 0, 0, w, h, GL_DEPTH_BUFFER_BIT, GL_NEAREST);
}
static void copyTarget(gfx::Target from, gfx::Target to, int w, int h) {
    glBindFramebuffer(GL_READ_FRAMEBUFFER, gfx::gl::fbo[from]); glBindFramebuffer(GL_DRAW_FRAMEBUFFER, gfx::gl::fbo[to]);
    glBlitFramebuffer(0, 0, w, h, 0, 0, w, h, GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT, GL_NEAREST);
}
static void drawMeshPatches(gfx::Buf b, int ni) { if (ni <= 0) return; glBindVertexArray(gfx::gl::buf[b].vao); glPatchParameteri(GL_PATCH_VERTICES, 3); glDrawElements(GL_PATCHES, ni, GL_UNSIGNED_INT, nullptr); }
#endif
static Prog makeProg(const char* name, const char* vs, const char* fsCommon, const char* fs) {
    { const char* parts[3] = { vs, fsCommon, fs }; dumpProg(name, "prog", parts, 3); }
    Prog p; p.id = glCreateProgram();
    GLuint v = compile(GL_VERTEX_SHADER, vs, ""), f = compile(GL_FRAGMENT_SHADER, fsCommon, fs);
    glAttachShader(p.id, v); glAttachShader(p.id, f); glLinkProgram(p.id);
    GLint ok; glGetProgramiv(p.id, GL_LINK_STATUS, &ok);
    if (!ok) { char log[4096]; glGetProgramInfoLog(p.id, 4096, nullptr, log); fprintf(stderr, "LINK ERROR:\n%s\n", log); fatal("This graphics driver could not link one of the game's shaders:", log); }
    // 3.6.10.57 samplers whose unit no draw sets for every program: theirs from the start. Left at 0, a sampler2DArray
    // shares the shadow map's unit with a sampler of another type, and the driver refuses every draw (the world vanished)
    { GLint loc = glGetUniformLocation(p.id, "uFacade"); if (loc >= 0) { glUseProgram(p.id); glUniform1i(loc, 10); glUseProgram(0); } }
    { GLint loc = glGetUniformLocation(p.id, "uWallPhoto"); if (loc >= 0) { glUseProgram(p.id); glUniform1i(loc, 16); glUseProgram(0); } }   // (5.5.1 the walls' photographs: unit 16)
    for (int k = 0; k < 2; k++) { GLint loc = glGetUniformLocation(p.id, k ? "uHideTab" : "uHideMap"); if (loc >= 0) { glUseProgram(p.id); glUniform1i(loc, 18 + k); glUseProgram(0); } }   // (6.9.7)
    { GLint loc = glGetUniformLocation(p.id, "uPose"); if (loc >= 0) { glUseProgram(p.id); glUniform1i(loc, 17); glUseProgram(0); } }   // (6.9.6 a falling building's pieces: unit 17)
    { GLint loc = glGetUniformLocation(p.id, "uSim"); if (loc >= 0) { glUseProgram(p.id); glUniform1i(loc, 15); glUseProgram(0); } }   // (3.6.10.65 the water's ripple sampler: off unit 0, the shadow map's (another sampler type) where nothing sets it: a phone)
    return p;
}
