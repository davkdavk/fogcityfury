// base.h - math, GL helpers, mesh builder, pixel font / UI batch
#pragma once
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>   // must come before windows.h
#include <ws2tcpip.h>
#include <windows.h>
#undef near
#undef far
#undef IN
#undef OUT
#endif
#include <cstdio>
#ifdef __ANDROID__
#define FCF_MOBILE 1
#endif
#include "../platform/platform.h"
#include "../platform/jobs.h"   // 3.1 the job system
#include "../platform/simd.h"   // 3.2 wide maths
#include "../platform/prof.h"   // 3.7 named timers round the parts of a frame (--prof; the 360's perf log)
static bool cliBuildMs = false;   // (--buildms: the report gives how long the world took to build)
#if !defined(FCF_GFX_XSDK) && !defined(FCF_GFX_VK)
#include "../platform/glload.h"
#endif
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <vector>
#include <string>
#include <algorithm>
#include <memory>
#include <unordered_map>
#include <queue>
#include <functional>
#include "../engine/nav_lib.h"   // Recast & Detour: before the game's own names

static inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static inline float wrapPi(float a) {
    if (!(fabsf(a) < 1000.0f)) return std::isfinite(a) ? remainderf(a, 6.28318531f) : 0.0f;   // a bad number must not spin the loops below forever
    while (a > M_PI) a -= 2 * M_PI; while (a < -M_PI) a += 2 * M_PI; return a;
}

struct Rng { uint32_t s = 12345; float f() { s = s * 1664525u + 1013904223u; return (s >> 8) / 16777216.f; } float r(float a, float b) { return a + (b - a) * f(); } };
static Rng grng;

struct V3 { float x = 0, y = 0, z = 0; V3() {} V3(float a, float b, float c) : x(a), y(b), z(c) {} };
static inline V3 operator+(V3 a, V3 b) { return V3(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline V3 operator-(V3 a, V3 b) { return V3(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline V3 operator*(V3 a, float s) { return V3(a.x * s, a.y * s, a.z * s); }
static inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline V3 cross(V3 a, V3 b) { return V3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline float len(V3 a) { return sqrtf(dot(a, a)); }
static float flatDist(V3 a, V3 b) { float dx = a.x - b.x, dz = a.z - b.z; return sqrtf(dx * dx + dz * dz); }
static inline V3 norm(V3 a) { float l = len(a); return l > 1e-8f ? a * (1 / l) : V3(0, 1, 0); }

struct M4 { float m[16]; };
static M4 ident() { M4 r; memset(r.m, 0, sizeof r.m); r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1; return r; }
static M4 mul(const M4& a, const M4& b) {
    M4 r;
    for (int c = 0; c < 4; c++) for (int w = 0; w < 4; w++) {
        float s = 0; for (int k = 0; k < 4; k++) s += a.m[k * 4 + w] * b.m[c * 4 + k];
        r.m[c * 4 + w] = s;
    }
    return r;
}
static M4 translate(V3 t) { M4 r = ident(); r.m[12] = t.x; r.m[13] = t.y; r.m[14] = t.z; return r; }
static M4 scale(float x, float y, float z) { M4 r = ident(); r.m[0] = x; r.m[5] = y; r.m[10] = z; return r; }
static M4 rotY(float a) { M4 r = ident(); float c = cosf(a), s = sinf(a); r.m[0] = c; r.m[8] = s; r.m[2] = -s; r.m[10] = c; return r; }
static M4 rotX(float a) { M4 r = ident(); float c = cosf(a), s = sinf(a); r.m[5] = c; r.m[9] = -s; r.m[6] = s; r.m[10] = c; return r; }
static M4 rotZ(float a) { M4 r = ident(); float c = cosf(a), s = sinf(a); r.m[0] = c; r.m[4] = -s; r.m[1] = s; r.m[5] = c; return r; }
static M4 inverse(const M4& M) {   // 3.6.10.56 (motion blur: the screen back to the world); the cofactor method
    const float* m = M.m; M4 r; float* v = r.m;
    v[0] = m[5]*m[10]*m[15] - m[5]*m[11]*m[14] - m[9]*m[6]*m[15] + m[9]*m[7]*m[14] + m[13]*m[6]*m[11] - m[13]*m[7]*m[10];
    v[4] = -m[4]*m[10]*m[15] + m[4]*m[11]*m[14] + m[8]*m[6]*m[15] - m[8]*m[7]*m[14] - m[12]*m[6]*m[11] + m[12]*m[7]*m[10];
    v[8] = m[4]*m[9]*m[15] - m[4]*m[11]*m[13] - m[8]*m[5]*m[15] + m[8]*m[7]*m[13] + m[12]*m[5]*m[11] - m[12]*m[7]*m[9];
    v[12] = -m[4]*m[9]*m[14] + m[4]*m[10]*m[13] + m[8]*m[5]*m[14] - m[8]*m[6]*m[13] - m[12]*m[5]*m[10] + m[12]*m[6]*m[9];
    v[1] = -m[1]*m[10]*m[15] + m[1]*m[11]*m[14] + m[9]*m[2]*m[15] - m[9]*m[3]*m[14] - m[13]*m[2]*m[11] + m[13]*m[3]*m[10];
    v[5] = m[0]*m[10]*m[15] - m[0]*m[11]*m[14] - m[8]*m[2]*m[15] + m[8]*m[3]*m[14] + m[12]*m[2]*m[11] - m[12]*m[3]*m[10];
    v[9] = -m[0]*m[9]*m[15] + m[0]*m[11]*m[13] + m[8]*m[1]*m[15] - m[8]*m[3]*m[13] - m[12]*m[1]*m[11] + m[12]*m[3]*m[9];
    v[13] = m[0]*m[9]*m[14] - m[0]*m[10]*m[13] - m[8]*m[1]*m[14] + m[8]*m[2]*m[13] + m[12]*m[1]*m[10] - m[12]*m[2]*m[9];
    v[2] = m[1]*m[6]*m[15] - m[1]*m[7]*m[14] - m[5]*m[2]*m[15] + m[5]*m[3]*m[14] + m[13]*m[2]*m[7] - m[13]*m[3]*m[6];
    v[6] = -m[0]*m[6]*m[15] + m[0]*m[7]*m[14] + m[4]*m[2]*m[15] - m[4]*m[3]*m[14] - m[12]*m[2]*m[7] + m[12]*m[3]*m[6];
    v[10] = m[0]*m[5]*m[15] - m[0]*m[7]*m[13] - m[4]*m[1]*m[15] + m[4]*m[3]*m[13] + m[12]*m[1]*m[7] - m[12]*m[3]*m[5];
    v[14] = -m[0]*m[5]*m[14] + m[0]*m[6]*m[13] + m[4]*m[1]*m[14] - m[4]*m[2]*m[13] - m[12]*m[1]*m[6] + m[12]*m[2]*m[5];
    v[3] = -m[1]*m[6]*m[11] + m[1]*m[7]*m[10] + m[5]*m[2]*m[11] - m[5]*m[3]*m[10] - m[9]*m[2]*m[7] + m[9]*m[3]*m[6];
    v[7] = m[0]*m[6]*m[11] - m[0]*m[7]*m[10] - m[4]*m[2]*m[11] + m[4]*m[3]*m[10] + m[8]*m[2]*m[7] - m[8]*m[3]*m[6];
    v[11] = -m[0]*m[5]*m[11] + m[0]*m[7]*m[9] + m[4]*m[1]*m[11] - m[4]*m[3]*m[9] - m[8]*m[1]*m[7] + m[8]*m[3]*m[5];
    v[15] = m[0]*m[5]*m[10] - m[0]*m[6]*m[9] - m[4]*m[1]*m[10] + m[4]*m[2]*m[9] + m[8]*m[1]*m[6] - m[8]*m[2]*m[5];
    float det = m[0]*v[0] + m[1]*v[4] + m[2]*v[8] + m[3]*v[12]; if (fabsf(det) < 1e-20f) return ident(); det = 1.0f / det; for (int i = 0; i < 16; i++) v[i] *= det; return r;
}
static M4 perspective(float fovy, float asp, float n, float f) {
    M4 r; memset(r.m, 0, sizeof r.m); float t = 1 / tanf(fovy / 2);
    r.m[0] = t / asp; r.m[5] = t; r.m[10] = (f + n) / (n - f); r.m[11] = -1; r.m[14] = 2 * f * n / (n - f); return r;
}
static M4 ortho(float l, float r_, float b, float t, float n, float f) {
    M4 r = ident(); r.m[0] = 2 / (r_ - l); r.m[5] = 2 / (t - b); r.m[10] = -2 / (f - n);
    r.m[12] = -(r_ + l) / (r_ - l); r.m[13] = -(t + b) / (t - b); r.m[14] = -(f + n) / (f - n); return r;
}
static M4 lookAt(V3 e, V3 at, V3 up) {
    V3 f = norm(at - e), s = norm(cross(f, up)), u = cross(s, f); M4 r = ident();
    r.m[0] = s.x; r.m[4] = s.y; r.m[8] = s.z; r.m[1] = u.x; r.m[5] = u.y; r.m[9] = u.z;
    r.m[2] = -f.x; r.m[6] = -f.y; r.m[10] = -f.z;
    r.m[12] = -dot(s, e); r.m[13] = -dot(u, e); r.m[14] = dot(f, e); return r;
}

// ---- CPU noise ----
static float hash2(int x, int y) { unsigned n = (unsigned)x * 374761393u + (unsigned)y * 668265263u; n = (n ^ (n >> 13)) * 1274126177u; n ^= n >> 16; return (n & 0xffffff) / 16777215.f; }
static float vnoise(float x, float y) {
    int xi = (int)floorf(x), yi = (int)floorf(y); float fx = x - xi, fy = y - yi;
    fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    return lerpf(lerpf(hash2(xi, yi), hash2(xi + 1, yi), fx), lerpf(hash2(xi, yi + 1), hash2(xi + 1, yi + 1), fx), fy);
}
static float fbmPlain(float x, float y, int oct) { float a = .5f, s = 0; for (int i = 0; i < oct; i++) { s += a * vnoise(x, y); x *= 2.03f; y *= 2.03f; a *= .5f; } return s; }
// 3.2 the octaves side by side (simd.h): up to four in one vnoise4, each lane the point the plain loop would reach,
// summed in the plain loop's order, so the same bits
static float fbm(float x, float y, int oct) {
    if (!simdOn || oct < 2 || oct > 4) return fbmPlain(x, y, oct);
    float xs[4], ys[4]; for (int i = 0; i < 4; i++) { xs[i] = x; ys[i] = y; x *= 2.03f; y *= 2.03f; }
    F4 v = vnoise4(F4{ xs[0], xs[1], xs[2], xs[3] }, F4{ ys[0], ys[1], ys[2], ys[3] });
    float a = .5f, s = 0; for (int i = 0; i < oct; i++) { s += a * v[i]; a *= .5f; } return s;
}

// A problem the game cannot continue from. On a phone there is no console, so say it in a dialog (and in the system log).
static void fatal(const char* what, const char* detail) {
    char msg[900]; snprintf(msg, sizeof msg, "%s\n\n%.700s", what, detail); plat::logLine(msg);
#if defined(__ANDROID__) || defined(_WIN32)
    plat::errorBox("Fog City Fury", msg);
#endif
#ifdef FCF_GFX_XSDK
    const int64_t delay = -10000000;
    for (;;) KeDelayExecutionThread(0, 0, &delay);
#else
    exit(1);
#endif
}
// 3.6.10.73 ray-tracing hooks (rt.h). Null unless ray tracing started: every mesh upload hands its triangles over, and
// while g_rtRec is set (the shadow-map pass) every Mesh::draw becomes a ray-tracing instance at the uModel last set
struct Vtx;
static void (*g_rtUpload)(const void* mesh, const Vtx* v, int nv, const uint32_t* idx, int ni) = nullptr;
static void (*g_rtDraw)(const void* mesh) = nullptr;
// 3.7.3 (the user: building shadows where no building stands, a band of light across the road) a mesh's triangles were kept
// under the Mesh's own address. A world built in the background is swapped into W by value, so the address then held the
// new track's buffer while the ray tracer still had the last track's triangles under it: it traced the wrong town. Now
// each upload gets a key of its own, which moves with the mesh; the key it had before is let go (g_rtFree)
static void (*g_rtFree)(const void* key) = nullptr; static unsigned g_rtNextKey = 0;
static bool g_rtRec = false; static M4 g_rtModel;
static bool g_rtDynamic = false;   // (3.9.5 set while a mesh that moves every frame is handed over: the ray tracer keeps its denoised history)
#include "../platform/gfx.h"   // the graphics hardware (and Prog, makeProg)

// ---- mesh ----
static bool g_noGL = false;   // headless simulation: skip every GL call
struct Vtx { float px, py, pz, nx, ny, nz, r, g, b, u, v, mat; };   // gfx::L_MESH
static_assert(sizeof(Vtx) == 48, "Vtx is the 48-byte L_MESH vertex");
struct MB {
    std::vector<Vtx> v; std::vector<unsigned> idx;
#ifdef FCF_XENOS_CULL
    int cellTag = -1; std::vector<int> triTags;
#endif
    void append(const MB& o) {   // (3.1 a mesh built apart, on a worker, joined on in order)
        unsigned base = (unsigned)v.size(); v.insert(v.end(), o.v.begin(), o.v.end());
        idx.reserve(idx.size() + o.idx.size()); for (unsigned i : o.idx) idx.push_back(base + i);
#ifdef FCF_XENOS_CULL
        triTags.insert(triTags.end(), o.triTags.begin(), o.triTags.end());
#endif
    }
    unsigned add(V3 p, V3 n, V3 c, float u, float vv, float mat) { v.push_back({ p.x, p.y, p.z, n.x, n.y, n.z, c.x, c.y, c.z, u, vv, mat }); return (unsigned)v.size() - 1; }
    void tri(V3 a, V3 b, V3 c, V3 col, float mat) {
        V3 n = norm(cross(b - a, c - a)); unsigned i = add(a, n, col, 0, 0, mat); add(b, n, col, 0, 0, mat); add(c, n, col, 0, 0, mat);
        idx.push_back(i); idx.push_back(i + 1); idx.push_back(i + 2);
#ifdef FCF_XENOS_CULL
        triTags.push_back(cellTag);
#endif
    }
    void quad(V3 a, V3 b, V3 c, V3 d, V3 col, float mat, float u0 = 0, float v0 = 0, float u1 = 1, float v1 = 1) {
        V3 n = norm(cross(b - a, d - a));
        unsigned i = add(a, n, col, u0, v0, mat); add(b, n, col, u1, v0, mat); add(c, n, col, u1, v1, mat); add(d, n, col, u0, v1, mat);
        idx.insert(idx.end(), { i, i + 1, i + 2, i, i + 2, i + 3 });
#ifdef FCF_XENOS_CULL
        triTags.push_back(cellTag); triTags.push_back(cellTag);
#endif
    }
    // oriented box. local x axis = (ca,0,-sa), local z = (sa,0,ca)
    void box(float cx, float cz, float hx, float hz, float ang, float y0, float y1, V3 wallCol, float wallMat, V3 roofCol, float roofMat, float vRef = 0, float uOff = 0, float uScale = 1, unsigned skip = 0) {   // uScale: windows packed closer (2: twice as many across); skip: 3.7.3 walls left out (bit i: face i), a shopfront built in their place
        float ca = cosf(ang), sa = sinf(ang);
        float lx[4] = { -hx, hx, hx, -hx }, lz[4] = { -hz, -hz, hz, hz }; V3 p[4];
        for (int i = 0; i < 4; i++) p[i] = V3(cx + ca * lx[i] + sa * lz[i], 0, cz - sa * lx[i] + ca * lz[i]);
        float u = uOff;
        // windowed walls (mat 2): the shader puts a window every 3.4 m across and a floor every 3.3 m up. Each face is
        // given a whole number of both, stretched a little to fit, so windows sit square on the wall: none cut by a
        // corner or by the roof line. (The offset between buildings moves in whole windows, to vary which are lit.)
        bool fit = wallMat > 1.5f && wallMat < 2.5f; float vs = 1;
        if (fit) { float hgt = y1 - vRef; if (hgt > 1) vs = std::max(1.0f, roundf(hgt / 3.3f)) * 3.3f / hgt; u = floorf(uOff / 3.4f) * 3.4f; }
        for (int i = 0; i < 4; i++) {
            V3 a = p[i], b = p[(i + 1) % 4]; float L = len(b - a), du = fit ? std::max(1.0f, roundf(L * uScale / 3.4f)) * 3.4f : L;
            if (!(skip >> i & 1)) quad(V3(b.x, y0, b.z), V3(a.x, y0, a.z), V3(a.x, y1, a.z), V3(b.x, y1, b.z), wallCol, wallMat, u + du, (y0 - vRef) * vs, u, (y1 - vRef) * vs);
            u += du;
        }
        quad(V3(p[0].x, y1, p[0].z), V3(p[3].x, y1, p[3].z), V3(p[2].x, y1, p[2].z), V3(p[1].x, y1, p[1].z), roofCol, roofMat, 0, 0, 2 * hx, 2 * hz);
        quad(V3(p[0].x, y0, p[0].z), V3(p[1].x, y0, p[1].z), V3(p[2].x, y0, p[2].z), V3(p[3].x, y0, p[3].z), wallCol, roofMat);
    }
    void abox(V3 c, V3 h, V3 col, float mat) { box(c.x, c.z, h.x, h.z, 0, c.y - h.y, c.y + h.y, col, mat, col, mat); }
    void smoothNormals(size_t v0, size_t i0) {
        for (size_t i = v0; i < v.size(); i++) v[i].nx = v[i].ny = v[i].nz = 0;
        for (size_t i = i0; i + 2 < idx.size(); i += 3) {
            Vtx& a = v[idx[i]], & b = v[idx[i + 1]], & c = v[idx[i + 2]];
            V3 n = cross(V3(b.px - a.px, b.py - a.py, b.pz - a.pz), V3(c.px - a.px, c.py - a.py, c.pz - a.pz));
            for (Vtx* q : { &a, &b, &c }) { q->nx += n.x; q->ny += n.y; q->nz += n.z; }
        }
        for (size_t i = v0; i < v.size(); i++) { V3 n = norm(V3(v[i].nx, v[i].ny, v[i].nz)); v[i].nx = n.x; v[i].ny = n.y; v[i].nz = n.z; }
    }
};
struct Mesh {
    gfx::Buf buf = 0; int n = 0; unsigned rtKey = 0;   // (3.7.3 rtKey: its triangles' key in the ray tracer)
    const void* rtNew() { if (rtKey && g_rtFree) g_rtFree((const void*)(uintptr_t)rtKey); rtKey = ++g_rtNextKey; return (const void*)(uintptr_t)rtKey; }
    void upload(const MB& b, const char* label = nullptr) {
        n = (int)b.idx.size(); if (g_noGL) return;
        gfx::mesh(buf, b.v.data(), (int)b.v.size(), b.idx.data(), n);
        if (g_rtUpload) g_rtUpload(rtNew(), b.v.data(), (int)b.v.size(), b.idx.data(), n);
#ifdef FCF_GFX_XSDK
        if (label) gfx::meshChunkCheck(buf, label, n);
#else
        (void)label;
#endif
    }
    void draw() { if (!n) return; if (g_rtRec && g_rtDraw && rtKey) g_rtDraw((const void*)(uintptr_t)rtKey); gfx::drawMesh(buf, n); }
};

// ---- 5x7 pixel font, ASCII 32..90 ----
static const unsigned char FONT[59][7] = {
    {0,0,0,0,0,0,0},{4,4,4,4,4,0,4},{10,10,0,0,0,0,0},{10,31,10,10,31,10,0},{4,15,20,14,5,30,4},{24,25,2,4,8,19,3},{0,0,0,0,0,0,0},{4,4,8,0,0,0,0},
    {2,4,8,8,8,4,2},{8,4,2,2,2,4,8},{0,21,14,31,14,21,0},{0,4,4,31,4,4,0},{0,0,0,0,12,4,8},{0,0,0,31,0,0,0},{0,0,0,0,0,12,12},{1,1,2,4,8,16,16},
    {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{31,2,4,2,1,17,14},{2,6,10,18,31,2,2},{31,16,30,1,1,17,14},{6,8,16,30,17,17,14},{31,1,2,4,8,8,8},
    {14,17,17,14,17,17,14},{14,17,17,15,1,2,12},{0,4,4,0,4,4,0},{0,4,4,0,4,4,8},{2,4,8,16,8,4,2},{0,0,31,0,31,0,0},{8,4,2,1,2,4,8},{14,17,1,2,4,0,4},
    {14,17,23,21,23,16,14},{14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,17,16,23,17,17,15},
    {17,17,17,31,17,17,17},{14,4,4,4,4,4,14},{7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},{17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
    {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,27,17},
    {17,17,10,4,10,17,17},{17,17,10,4,4,4,4},{31,1,2,4,8,16,31} };

#include "../data/font_sdf.h"   // 3.6.10.61 the UI's typeface (Rajdhani Bold, SIL OFL), baked by tools/bake_font.py
struct UI {
    std::vector<float> v; gfx::Buf buf = 0; gfx::Tex tex = 0; float W = 1280, H = 720;
    void init() {
        // 3.6.10.61 the UI's text is Rajdhani Bold (font_sdf.h, tools/bake_font.py), a signed-distance-field atlas: every
        // platform draws it sharp at any size, with an outline and a soft shadow (FS_UI_FULL; the 360's own UI shader)
        gfx::Sampler s; s.linear = true; s.repeat = false; gfx::tex2D(tex, gfx::R8, FNT_W, FNT_H, FNT_SDF, s);
        gfx::buffer(buf, gfx::L_UI);
    }
    void vert(float x, float y, float u, float w, V3 c, float a) { float d[8] = { x, y, u, w, c.x, c.y, c.z, a }; v.insert(v.end(), d, d + 8); }
    void quad(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, V3 c, float a) {
        vert(x0, y0, -1, 0, c, a); vert(x1, y1, -1, 0, c, a); vert(x2, y2, -1, 0, c, a); vert(x0, y0, -1, 0, c, a); vert(x2, y2, -1, 0, c, a); vert(x3, y3, -1, 0, c, a);
    }
    void rect(float x, float y, float w, float h, V3 c, float a = 1) { quad(x, y, x + w, y, x + w, y + h, x, y + h, c, a); }
    void line(float x0, float y0, float x1, float y1, float th, V3 c, float a = 1) {
        float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy); if (l < 1e-4f) return; float nx = -dy / l * th * .5f, ny = dx / l * th * .5f;
        quad(x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, c, a);
    }
    void tri(float x0, float y0, float x1, float y1, float x2, float y2, V3 c, float a) { vert(x0, y0, -1, 0, c, a); vert(x1, y1, -1, 0, c, a); vert(x2, y2, -1, 0, c, a); }
    void disc(float cx, float cy, float r, V3 c, float a) { const int N = 20; for (int i = 0; i < N; i++) { float a0 = i * 6.2831853f / N, a1 = (i + 1) * 6.2831853f / N; tri(cx, cy, cx + r * cosf(a0), cy + r * sinf(a0), cx + r * cosf(a1), cy + r * sinf(a1), c, a); } }
    static const FntGlyph& fg(int ch) { if (ch < 32 || ch > 126) ch = '?'; return FNT_G[ch - 32]; }
    static constexpr float TRACK = 0.35f;   // (3.6.10.61 a little air between letters, in font units: capitals read better spaced)
    static float advance(int ch) { return fg(ch).adv + TRACK; }
    // one glyph, its capital's top at y (as the pixel font's was), in the font's units times sc (a capital 7 sc high).
    // shadow: the soft drop shadow's quad (its u shifted by 2: the shader draws it blurred and wider)
    void glyph(int ch, float x, float y, float sc, V3 c, float a, float skew = 0, bool shadow = false) {
        if (ch <= 32 || ch > 126) { if (ch != 32 && ch > 0) ch = '?'; else return; }
        const FntGlyph& g = fg(ch); float u0 = g.u0, v0 = g.v0, u1 = g.u1, v1 = g.v1;
        if (shadow) { u0 += 2; u1 += 2; }
#ifdef FCF_XENOS_LEAN
        // The 360's text shader needs the size, in eighths of a screen pixel per atlas pixel: carried in v's whole part
        // (v is halved so its fraction stays clear of the next whole number), read back as floor(v + 0.25).
        { float k = std::max(1.0f, std::round(sc * FNT_SCALE * 8)); v0 = v0 * 0.5f + k; v1 = v1 * 0.5f + k; }
#endif
        float X0 = x + g.x0 * sc, Y0 = y + g.y0 * sc, X1 = x + g.x1 * sc, Y1 = y + g.y1 * sc, sk = skew * (Y1 - Y0);
        vert(X0 + sk, Y0, u0, v0, c, a); vert(X1 + sk, Y0, u1, v0, c, a); vert(X1, Y1, u1, v1, c, a);
        vert(X0 + sk, Y0, u0, v0, c, a); vert(X1, Y1, u1, v1, c, a); vert(X0, Y1, u0, v1, c, a);
    }
    // Controller buttons inside text: "{A}", "{B}", "{X}", "{Y}" are round coloured buttons; "{DPAD}" a cross; any other
    // name ("{LB}", "{START}") a dark rounded tag with the name on it. Each is 9 font pixels tall, centred on the line.
    static bool padTok(const char* p, const char*& name, int& len) { if (*p != '{') return false; const char* e = strchr(p, '}'); if (!e || e - p > 7) return false; name = p + 1; len = (int)(e - p - 1); return true; }
    static bool padRound(const char* n, int len) { return len == 1 && strchr("ABXY", *n); }
    static float padW(const char* n, int len, float sc) { return padRound(n, len) || (len == 4 && !strncmp(n, "DPAD", 4)) ? 9 * sc : (len * 6 - 1) * sc * .8f + 6 * sc; }
    void padButton(const char* n, int len, float x, float y, float sc, float a, bool shade) {
        float w = padW(n, len, sc), cy = y + 3.5f * sc, r = 4.5f * sc; V3 k(0, 0, 0);
        if (padRound(n, len)) {
            V3 c = *n == 'A' ? V3(0.36f, 0.72f, 0.14f) : *n == 'B' ? V3(0.86f, 0.18f, 0.14f) : *n == 'X' ? V3(0.12f, 0.42f, 0.88f) : V3(0.96f, 0.72f, 0.06f);
            if (shade) { disc(x + r, cy, r, k, a * .7f); return; }
            disc(x + r, cy, r, c, a); disc(x + r, cy - .4f * sc, r * .78f, V3(c.x * 1.15f + .08f, c.y * 1.15f + .08f, c.z * 1.15f + .08f), a * .35f);
            float g = sc * .85f; glyph(*n, x + r - fg(*n).adv * 0.5f * g, cy - 3.5f * g, g, V3(1, 1, 1), a);
        } else if (len == 4 && !strncmp(n, "DPAD", 4)) {
            V3 c = shade ? k : V3(0.30f, 0.32f, 0.36f); float al = shade ? a * .7f : a;
            rect(x + 3 * sc, y - sc, 3 * sc, 9 * sc, c, al); rect(x, cy - 1.5f * sc, 9 * sc, 3 * sc, c, al);
            if (!shade) disc(x + 4.5f * sc, cy, .9f * sc, V3(0.12f, 0.13f, 0.15f), a);
        } else {
            V3 c = shade ? k : V3(0.20f, 0.22f, 0.26f); float al = shade ? a * .7f : a;
            rect(x + r, y - sc, w - 2 * r, 9 * sc, c, al); disc(x + r, cy, r, c, al); disc(x + w - r, cy, r, c, al);
            if (!shade) { float g = sc * .8f, cx = x + 3 * sc; for (int i = 0; i < len; i++) { glyph(n[i], cx, cy - 3.5f * g, g, V3(0.92f, 0.94f, 1), a); cx += advance(n[i]) * g; } }
        }
    }
    float textW(const char* s, float sc) {
        float w = 0; const char* n; int len;
        for (const char* p = s; *p; p++) { if (padTok(p, n, len)) { w += padW(n, len, sc) + sc; p += len + 1; } else w += advance((unsigned char)*p) * sc; }
        return w - TRACK * sc;
    }
    // align: 0 left, 1 center, 2 right. skew slants the glyphs (arcade italic)
    void text(float x, float y, float sc, V3 c, const char* s, int align = 0, float a = 1, float skew = 0, bool shadow = true) {
        float w = textW(s, sc); if (align == 1) x -= w / 2; if (align == 2) x -= w;
        for (int pass = shadow ? 0 : 1; pass < 2; pass++) {
            float ox = pass == 0 ? sc * .6f : 0, oy = pass == 0 ? sc * .8f : 0; V3 col = pass == 0 ? V3(0, 0, 0) : c; float al = pass == 0 ? a * .75f : a; float cx = x;
            for (const char* p = s; *p; p++) {
                const char* n; int len;
                if (padTok(p, n, len)) { padButton(n, len, cx + ox, y + oy, sc, a, pass == 0); cx += padW(n, len, sc) + sc; p += len + 1; continue; }
                glyph((unsigned char)*p, cx + ox, y + oy, sc, col, al, skew, pass == 0);
                cx += advance((unsigned char)*p) * sc;
            }
        }
    }
    void flush(Prog& p) {
        if (v.empty()) return;
        p.use(); p.f2("uScr", W, H); p.i1("uFont", 3); gfx::bind(3, tex);
        gfx::data(buf, v.data(), v.size() * 4, true); gfx::draw(buf, 0, (int)(v.size() / 8)); v.clear();
    }
};

static void writeBMP(const char* path, int w, int h) {
    std::vector<unsigned char> px(w * h * 3);
    { std::vector<unsigned char> rgba((size_t)w * h * 4); gfx::readRGBA(w, h, rgba.data());   // RGBA is the one format every GL and GLES can read back
      for (size_t i = 0; i < (size_t)w * h; i++) { px[i * 3] = rgba[i * 4 + 2]; px[i * 3 + 1] = rgba[i * 4 + 1]; px[i * 3 + 2] = rgba[i * 4]; } }
    FILE* f = fopen(path, "wb"); if (!f) return; int row = (w * 3 + 3) & ~3, size = 54 + row * h;
    unsigned char hd[54] = { 'B', 'M' }; memcpy(hd + 2, &size, 4); int o = 54; memcpy(hd + 10, &o, 4); int s = 40; memcpy(hd + 14, &s, 4);
    memcpy(hd + 18, &w, 4); memcpy(hd + 22, &h, 4); hd[26] = 1; hd[28] = 24; fwrite(hd, 1, 54, f);
    unsigned char pad[3] = { 0, 0, 0 };
    for (int y = 0; y < h; y++) { fwrite(&px[y * w * 3], 1, w * 3, f); fwrite(pad, 1, row - w * 3, f); }
    fclose(f);
}
