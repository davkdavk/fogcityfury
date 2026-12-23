// q2pool.h - 6.2 (the user: "the water physics in gauntlet needs doing") a Quake 2 level's pools: water, slime and lava whose
// surfaces move. Each pool (level surfaces of one liquid at one height that touch) has a grid of heights of its own, and
// the wave equation runs on it here, on the processor, sixty times a second: the same sum as the sea's (base/watersim.h,
// from the author's own Quake3-Watermod, GPL-2), but a room's pool is a few thousand squares, so it needs no compute
// shader and runs on a phone and in the tests, which have no graphics at all. A dry square beside a wet one gives the wet
// one its own height back, which is what a wall does to a wave: it turns round. Slime and lava are thick: slower, soon still.
// A pool nobody has touched sleeps and costs nothing. Looks only: people swim at the map's own level.
// What disturbs it, and what it does to people: game/q2water.h.
#pragma once
#ifndef FCF_GFX_XSDK
namespace q2 {
namespace pool {
static const bool LITE = World::LITE;   // (phones and the web: squares twice as wide, half the steps, no look at the picture behind)
static const float CELL = LITE ? 0.5f : 0.25f, DT = LITE ? 1 / 30.0f : 1 / 60.0f; static const int MAXN = LITE ? 64 : 128;
static const float CLOSE_BY = 45, SPEED = 2.2f, HMAX = 0.30f, STILL = 0.0006f;   // (m: further than this from the camera a pool is left alone; a ripple's speed, m/s; the most a surface moves; under this it is still)
struct Exit { V3 in, out; };   // a way out for a swimmer: in the water at its edge, and the floor beside it
struct Pool {
    uint32_t ct = C_WATER; float y = 0, x0 = 0, z0 = 0, x1 = 0, z1 = 0, c = CELL, layer = 0; int nx = 0, nz = 0, cells = 0;
    std::vector<uint8_t> wet; std::vector<int> cell; std::vector<float> h, v, foam, depth, up; std::vector<int> nb;   // (cell: the wet squares; nb: the four beside each, itself where there is a wall)
    bool awake = false, dirty = true, shot = false; float acc = 0; V3 light; std::vector<Exit> exits; std::vector<int> faces;
    Mesh mesh; gfx::Tex tex = 0, cube = 0; V3 eye, boxLo, boxHi;
    int at(float x, float z) const { const int i = (int)floorf((x - x0) / c), j = (int)floorf((z - z0) / c); return i < 0 || j < 0 || i >= nx || j >= nz || !wet[(size_t)j * nx + i] ? -1 : j * nx + i; }
};
static std::vector<Pool> pools; static unsigned gen = ~0u;
static int steps = 0, pushes = 0, sleeps = 0, capped = 0; static float peak = 0;   // (tests; peak: the highest any surface has stood)
// a push on the water at x, z: a dent r across and a deep (a above 0: a bump), its rim the other way, so that no water is
// made or lost by it
static bool push(Pool& P, float x, float z, float r, float a) {
    r = std::max(r, P.c * 1.6f); const int i0 = std::max(0, (int)((x - 2.4f * r - P.x0) / P.c)), i1 = std::min(P.nx - 1, (int)((x + 2.4f * r - P.x0) / P.c)), j0 = std::max(0, (int)((z - 2.4f * r - P.z0) / P.c)), j1 = std::min(P.nz - 1, (int)((z + 2.4f * r - P.z0) / P.c));
    bool any = false; if (!std::isfinite(a)) return false;
    for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) { const int k = j * P.nx + i; if (!P.wet[k]) continue; const float dx = P.x0 + (i + 0.5f) * P.c - x, dz = P.z0 + (j + 0.5f) * P.c - z, q = (dx * dx + dz * dz) / (r * r);
        if (q > 5.8f) continue; P.h[k] = clampf(P.h[k] + a * (1 - q) * expf(-q), -HMAX, HMAX); any = true; }
    if (any) { P.awake = true; P.dirty = true; pushes++; } return any;
}
static void froth(Pool& P, float x, float z, float r, float a) {   // (white water: it fades where it lies)
    for (int k : P.cell) { const float dx = P.x0 + (k % P.nx + 0.5f) * P.c - x, dz = P.z0 + (k / P.nx + 0.5f) * P.c - z, q = (dx * dx + dz * dz) / (r * r); if (q < 4) { P.foam[k] = std::min(1.0f, P.foam[k] + a * expf(-q)); P.awake = true; } } }
static void still(Pool& P) { std::fill(P.h.begin(), P.h.end(), 0.0f); std::fill(P.v.begin(), P.v.end(), 0.0f); std::fill(P.foam.begin(), P.foam.end(), 0.0f); P.awake = false; P.dirty = true; P.acc = 0; }
// one step: each square pulled towards the four beside it
static void tick(Pool& P) {
    const bool thick = P.ct != C_WATER; const float sp = thick ? (P.ct == C_LAVA ? 0.5f : 0.9f) : SPEED, k = sp * sp * DT * DT / (P.c * P.c), damp = expf(-(thick ? 1.6f : 0.42f) * DT), fd = expf(-0.9f * DT); double sum = 0; const int n = (int)P.cell.size();
    for (int q = 0; q < n; q++) { const int i = P.cell[q]; const int* b = &P.nb[(size_t)q * 4]; P.v[i] = (P.v[i] + k * (P.h[b[0]] + P.h[b[1]] + P.h[b[2]] + P.h[b[3]] - 4 * P.h[i])) * damp; }
    for (int i : P.cell) { P.h[i] += P.v[i]; sum += P.h[i]; }
    const float mean = (float)(sum / std::max(1, n)); float top = 0, fo = 0; bool bad = !std::isfinite(mean);   // (the level kept: what went down here came up there)
    for (int i : P.cell) { P.h[i] = clampf(P.h[i] - mean, -HMAX, HMAX); P.foam[i] *= fd; top = std::max(top, std::max(fabsf(P.h[i]), fabsf(P.v[i]) * 8)); fo = std::max(fo, P.foam[i]); }
    steps++; P.dirty = true; peak = std::max(peak, top); if (bad) { capped++; still(P); } else if (top < STILL && fo < 0.02f) { still(P); sleeps++; }
}
static float heightAt(const Pool& P, float x, float z) { const int k = P.at(x, z); return k < 0 ? 0.0f : P.h[k]; }
static Pool* over(V3 p) { Pool* b = nullptr; float bd = 1e9f; for (Pool& P : pools) if (P.at(p.x, p.z) >= 0 && fabsf(P.y - p.y) < bd) { b = &P; bd = fabsf(P.y - p.y); } return b; }   // the pool whose surface is over or under p, the nearest
static float away(const Pool& P, V3 p) { const float dx = std::max({ P.x0 - p.x, 0.0f, p.x - P.x1 }), dy = P.y - p.y, dz = std::max({ P.z0 - p.z, 0.0f, p.z - P.z1 }); return sqrtf(dx * dx + dy * dy + dz * dz); }
static bool inPoly(const std::vector<V3>& p, float x, float z) { bool a = false, b = false; for (size_t i = 0; i < p.size(); i++) { const V3& u = p[i]; const V3& w = p[(i + 1) % p.size()]; const float s = (w.x - u.x) * (z - u.z) - (w.z - u.z) * (x - u.x); a |= s > 1e-5f; b |= s < -1e-5f; } return !(a && b); }
static void build() {
    for (Pool& P : pools) P.mesh.n = 0;
    pools.clear(); gen = mapGen; const int n = (int)liqFaces.size(); std::vector<int> g(n); for (int i = 0; i < n; i++) g[i] = i;
    struct B { float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f, y = 0; }; std::vector<B> bb(n);
    for (int i = 0; i < n; i++) { for (const V3& p : liqFaces[i].p) { bb[i].x0 = std::min(bb[i].x0, p.x); bb[i].x1 = std::max(bb[i].x1, p.x); bb[i].z0 = std::min(bb[i].z0, p.z); bb[i].z1 = std::max(bb[i].z1, p.z); } bb[i].y = liqFaces[i].p[0].y; }
    for (bool more = true; more; ) { more = false; for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) if (g[i] < g[j] && liqFaces[i].ct == liqFaces[j].ct && fabsf(bb[i].y - bb[j].y) < 0.03f && bb[i].x0 < bb[j].x1 + 0.02f && bb[j].x0 < bb[i].x1 + 0.02f && bb[i].z0 < bb[j].z1 + 0.02f && bb[j].z0 < bb[i].z1 + 0.02f) { g[j] = g[i]; more = true; } }
    for (int r = 0; r < n; r++) {
        Pool P; B b; for (int i = 0; i < n; i++) if (g[i] == r) { P.faces.push_back(i); b.x0 = std::min(b.x0, bb[i].x0); b.x1 = std::max(b.x1, bb[i].x1); b.z0 = std::min(b.z0, bb[i].z0); b.z1 = std::max(b.z1, bb[i].z1); }
        if (P.faces.empty()) continue;
        P.ct = liqFaces[r].ct; P.y = bb[r].y; P.layer = liqFaces[r].layer; P.x0 = b.x0; P.z0 = b.z0; P.x1 = b.x1; P.z1 = b.z1; P.c = std::max(CELL, std::max(b.x1 - b.x0, b.z1 - b.z0) / MAXN);
        P.nx = std::max(1, (int)ceilf((b.x1 - b.x0) / P.c - 0.01f)); P.nz = std::max(1, (int)ceilf((b.z1 - b.z0) / P.c - 0.01f)); const size_t N = (size_t)P.nx * P.nz;
        P.wet.assign(N, 0); P.h.assign(N, 0); P.v.assign(N, 0); P.foam.assign(N, 0); P.depth.assign(N, 0);
        for (int j = 0; j < P.nz; j++) for (int i = 0; i < P.nx; i++) { const float x = std::min(P.x0 + (i + 0.5f) * P.c, P.x1 - 0.01f), z = std::min(P.z0 + (j + 0.5f) * P.c, P.z1 - 0.01f); const size_t k = (size_t)j * P.nx + i;
            for (int f : P.faces) if (inPoly(liqFaces[f].p, x, z)) { P.wet[k] = 1; break; } if (!P.wet[k]) continue;
            P.cell.push_back((int)k); P.depth[k] = clampf(P.y - W.ctFloor(x, z, P.y - 1.0f), 0.05f, 20.0f); }
        for (int k : P.cell) { const int i = k % P.nx, j = k / P.nx; P.nb.push_back(i > 0 && P.wet[k - 1] ? k - 1 : k); P.nb.push_back(i + 1 < P.nx && P.wet[k + 1] ? k + 1 : k); P.nb.push_back(j > 0 && P.wet[k - P.nx] ? k - P.nx : k); P.nb.push_back(j + 1 < P.nz && P.wet[k + P.nx] ? k + P.nx : k); }
        P.cells = (int)P.cell.size(); if (!P.cells) continue;
        // the ways out: along its edge, where the floor beside it can be climbed onto (foot.h hauls a swimmer out up to 1.6 m)
        for (int k : P.cell) for (int s = 0; s < 4; s++) { const int i = k % P.nx, j = k / P.nx, a = i + (s == 0) - (s == 1), e = j + (s == 2) - (s == 3); if (a >= 0 && e >= 0 && a < P.nx && e < P.nz && P.wet[(size_t)e * P.nx + a]) continue;
            const V3 d((float)((s == 0) - (s == 1)), 0, (float)((s == 2) - (s == 3))), in(P.x0 + (i + 0.5f) * P.c, P.y, P.z0 + (j + 0.5f) * P.c), o = in + d * (P.c * 0.5f + 0.6f); const float fl = W.ctFloor(o.x, o.z, P.y + 0.65f);
            if (fl < P.y - 0.9f || fl > P.y + 1.5f || contentsAt(V3(o.x, fl + 0.15f, o.z))) continue; bool dup = false; for (const Exit& x : P.exits) dup = dup || flatDist(x.in, in) < 0.9f; if (dup) continue;
            const float top = std::max(fl, P.y); if (W.ctRay(V3(in.x, top + 0.5f, in.z), d, P.c * 0.5f + 0.9f) < P.c * 0.5f + 0.89f || W.ctRay(V3(o.x, fl + 0.3f, o.z), V3(0, 1, 0), 1.6f) < 1.59f) continue;   // (a wall there, or no room to stand)
            P.exits.push_back({ in, V3(o.x, fl, o.z) }); }
        // its light: the level's own baked light on the floors round it (3.9.10's atlas)
        { V3 s; float w = 0; for (const LTri& t : lfloor) { const V3 m = (t.a + t.b + t.c) * (1 / 3.0f); if (m.x < P.x0 - 3 || m.x > P.x1 + 3 || m.z < P.z0 - 3 || m.z > P.z1 + 3 || m.y < P.y - 1.5f || m.y > P.y + 3) continue; const int LW = 1024;
              const float ar = len(cross(t.b - t.a, t.c - t.a)); const int x = std::clamp((int)((t.u[0] + t.u[1] + t.u[2]) / 3 * LW), 0, LW - 1), z = std::clamp((int)((t.v[0] + t.v[1] + t.v[2]) / 3 * LW), 0, LW - 1); const uint8_t* c = &lmCPU[((size_t)z * LW + x) * 4]; s = s + V3(c[0], c[1], c[2]) * (ar * 2.0f / 255); w += ar; }
          P.light = w > 0 ? s * (1 / w) : V3(0.6f, 0.6f, 0.6f); P.light = P.light * (1 / std::max(1.0f, std::max({ P.light.x, P.light.y, P.light.z }) / 1.4f)); P.light = V3(std::max(P.light.x, 0.12f), std::max(P.light.y, 0.12f), std::max(P.light.z, 0.12f)); }
        // where its room is seen from, for what it mirrors, and that room's walls
        { P.eye = V3(P.x0 + (P.cell[P.cells / 2] % P.nx + 0.5f) * P.c, P.y + 0.5f, P.z0 + (P.cell[P.cells / 2] / P.nx + 0.5f) * P.c); const float ce = W.ctRay(P.eye, V3(0, 1, 0), 40); P.eye.y += std::min(1.2f, ce * 0.4f);
          const V3 e = P.eye; P.boxLo = V3(e.x - W.ctRay(e, V3(-1, 0, 0), 40), P.y - 0.5f, e.z - W.ctRay(e, V3(0, 0, -1), 40)); P.boxHi = V3(e.x + W.ctRay(e, V3(1, 0, 0), 40), e.y + W.ctRay(e, V3(0, 1, 0), 40), e.z + W.ctRay(e, V3(0, 0, 1), 40)); }
        pools.push_back(std::move(P)); }
}
static void ensure() { if (loaded && gen != mapGen) build(); }
// the pools near `cam` stepped (none disturbed: nothing done)
static void step(float dt, V3 cam) {
    ensure(); if (!loaded) return;
    for (Pool& P : pools) { if (!P.awake) continue; if (away(P, cam) > CLOSE_BY) { still(P); continue; }
        P.acc = std::min(P.acc + dt, 4 * DT); while (P.acc >= DT - 1e-5f && P.awake) { P.acc -= DT; tick(P); } }
}
// ---- drawn: after everything solid (scene.h), so whoever is in it is seen through it
static const char* VSW = R"(#version 330 core
layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec3 aC; layout(location=3) in vec2 aUV; layout(location=4) in float aM;
uniform mat4 uVP; uniform vec4 uGrid; uniform sampler2D uRip; out vec3 vP; out vec2 vUV, vG; out float vL;
void main(){ vG = (aP.xz - uGrid.xy)*uGrid.zw; vec3 p = aP; p.y += textureLod(uRip, vG, 0.0).r; vP = p; vUV = aUV; vL = aC.z + (aN.y + aM)*0.0; gl_Position = uVP*vec4(p, 1.0); }
)";
// uKind 0 water, 1 slime, 2 lava. uUnder: seen from below. uRefr: there is a copy of the picture behind it and its depth (HIGH)
static const char* FSW = R"(#version 330 core
precision highp float; precision highp sampler2DArray;
uniform sampler2DArray uTex; uniform sampler2D uRip, uRefrTex, uRefrDep; uniform samplerCube uRoom; uniform vec3 uCam, uLight, uEye, uBoxLo, uBoxHi; uniform mat4 uVP, uIVP;
uniform vec4 uPx; uniform vec2 uScr; uniform float uTime, uKind, uUnder, uRefr; in vec3 vP; in vec2 vUV, vG; in float vL; out vec4 o;
vec3 room(vec3 r){ vec3 a = (uBoxHi - vP)/r, b = (uBoxLo - vP)/r, m = max(a, b); float t = max(min(m.x, min(m.y, m.z)), 0.0); return texture(uRoom, vP + r*t - uEye).rgb; }
vec2 scr(vec3 p){ vec4 c = uVP*vec4(p, 1.0); return c.xy/max(c.w, 0.01)*0.5 + 0.5; }
vec3 wpos(vec2 uv){ vec4 w = uIVP*vec4(uv*2.0 - 1.0, texture(uRefrDep, uv).r*2.0 - 1.0, 1.0); return w.xyz/w.w; }
void main(){
  vec4 g = texture(uRip, vG); float hl = texture(uRip, vG - vec2(uPx.x, 0.0)).r, hr = texture(uRip, vG + vec2(uPx.x, 0.0)).r, hd = texture(uRip, vG - vec2(0.0, uPx.y)).r, hu = texture(uRip, vG + vec2(0.0, uPx.y)).r;
  vec2 sl = vec2(hr - hl, hu - hd)/(2.0*uPx.z); float t = uTime; vec3 c; float a = 1.0, D = length(uCam - vP);
  if(uKind > 0.5){
    float sp = uKind > 1.5 ? 0.16 : 0.3; vec2 uv = vUV + vec2(sin(vUV.y*5.0 + t*sp*2.0), sin(vUV.x*5.0 + t*sp*2.3))*0.07 + t*sp*vec2(0.05, 0.035) + sl*0.25;
    c = texture(uTex, vec3(uv, vL)).rgb; float k = dot(c, vec3(0.45, 0.45, 0.1));
    float s2 = dot(texture(uTex, vec3(uv*0.43 - t*sp*vec2(0.03, 0.045), vL)).rgb, vec3(0.45, 0.45, 0.1));
    if(uKind > 1.5) c = c*(0.7 + 2.4*k + 1.2*s2) + vec3(0.5, 0.11, 0.0)*max(g.g, 0.0) + vec3(0.9, 0.3, 0.03)*clamp(length(sl)*1.4, 0.0, 0.8);
    else { c = c*(0.6 + 0.9*s2 + 0.35*uLight) + vec3(0.10, 0.17, 0.03)*g.g; a = uUnder > 0.5 ? 0.9 : 0.88; }
  } else {
    vec2 q = vP.xz; sl += 0.016*vec2(cos(q.x*3.1 + q.y*1.3 + t*1.1), cos(q.y*2.7 - q.x*1.7 + t*0.9)) + 0.010*vec2(cos(q.x*7.3 - q.y*4.1 - t*1.7), cos(q.y*6.1 + q.x*5.3 + t*1.5));
    sl *= 1.7; vec3 n = normalize(vec3(-sl.x, 1.0, -sl.y)), V = (uCam - vP)/max(D, 0.001), absb = vec3(0.42, 0.15, 0.12);
    vec3 tint = textureLod(uTex, vec3(vUV, vL), 6.0).rgb, body = tint*uLight*0.75; vec2 s0 = gl_FragCoord.xy*uScr;
    if(uUnder < 0.5){
      float cs = clamp(dot(n, V), 0.0, 1.0), F = 0.02 + 0.98*pow(1.0 - cs, 5.0); vec3 R = reflect(-V, n); R.y = abs(R.y) + 0.02; vec3 mir = room(normalize(R));
      float deep = clamp(g.b, 0.05, 20.0); vec3 r0 = refract(-V, vec3(0.0, 1.0, 0.0), 0.75), r1 = refract(-V, n, 0.75);
      if(uRefr > 0.5){
        vec3 w0 = wpos(s0); float L = w0.y < vP.y ? distance(w0, vP) : 0.3; float b = min(min(L, deep/max(-r0.y, 0.2)), 4.0);
        vec2 s1 = clamp(s0 + scr(vP + r1*b) - scr(vP + r0*b), vec2(0.002), vec2(0.998)); vec3 w1 = wpos(s1); if(w1.y > vP.y - 0.02) { s1 = s0; w1 = w0; }
        L = w1.y < vP.y ? distance(w1, vP) : 0.05; vec3 T = exp(-absb*L); c = texture(uRefrTex, s1).rgb*T*mix(vec3(1.0), tint/max(max(tint.r, max(tint.g, tint.b)), 0.01), 1.0 - T.r) + body*(1.0 - T);
        float li = clamp(1.0 - (hl + hr + hd + hu - 4.0*g.r)*16.0 + dot(sl, vec2(0.75, 0.5)), 0.5, 1.9); c *= li; c = mix(c, mir, F);
      } else { float L = deep/max(-r0.y, 0.25); a = 1.0 - exp(-0.20*L); a = clamp(a, 0.35, 0.93); float ao = 1.0 - (1.0 - a)*(1.0 - F); c = (body*a*(1.0 - F) + mir*F)/ao; a = ao; }
      float hi = pow(clamp(dot(n, normalize(V + vec3(0.35, 0.9, 0.22))), 0.0, 1.0), 90.0); c += uLight*0.55*hi*clamp(length(sl)*3.0, 0.15, 1.0);
      c = mix(c, uLight*vec3(0.75, 0.82, 0.86), clamp(g.g*0.75, 0.0, 0.8)); a = max(a, g.g*0.7);
    } else {
      vec3 up = refract(-V, -n, 1.333); float ok = dot(up, up) > 0.01 ? 1.0 : 0.0, cs = ok > 0.5 ? clamp(up.y, 0.0, 1.0) : 0.0, F = ok > 0.5 ? 0.02 + 0.98*pow(1.0 - cs, 5.0) : 1.0;
      vec3 below = body*(0.55 + 2.2*clamp(dot(sl, sl)*6.0 + sl.x*0.5 + sl.y*0.35, -0.15, 0.6)), T = exp(-absb*D);
      vec3 sky = ok > 0.5 ? (uRefr > 0.5 ? texture(uRefrTex, clamp(s0 + n.xz*0.22, vec2(0.002), vec2(0.998))).rgb : room(up)) : vec3(0.0);
      c = mix(sky, below, F); c = mix(c, uLight*vec3(0.7, 0.8, 0.85), clamp(g.g*0.6, 0.0, 0.7)); c = c*T + body*(1.0 - T);
    }
  }
  c = mix(c, vec3(0.02), clamp((D - 60.0)/140.0, 0.0, 1.0)); o = vec4(max(c, vec3(0.0)), a); }
)";
// the camera in the liquid: everything behind fades into it, by the way through the liquid to it
static const char* VSU = R"(#version 330 core
out vec2 vN;
void main(){ vec2 p = vec2((gl_VertexID<<1)&2, gl_VertexID&2)*2.0 - 1.0; vN = p; gl_Position = vec4(p, 0.0, 1.0); }
)";
static const char* FSU = R"(#version 330 core
precision highp float; precision highp sampler2DArray;
uniform sampler2DArray uTex; uniform sampler2D uRefrTex, uRefrDep; uniform mat4 uIVP; uniform vec3 uCam, uLight; uniform vec4 uTop; uniform vec2 uScr; uniform float uTime, uKind, uRefr, uLayer; in vec2 vN; out vec4 o;
void main(){ vec3 tint = textureLod(uTex, vec3(0.5, 0.5, uLayer), 6.0).rgb, body = uKind > 1.5 ? tint*2.2 + vec3(0.6, 0.12, 0.0) : tint*uLight*0.75, absb = uKind > 1.5 ? vec3(3.0, 5.0, 6.0) : uKind > 0.5 ? vec3(1.6, 0.9, 1.9) : vec3(0.42, 0.15, 0.12);
  vec2 s0 = gl_FragCoord.xy*uScr; if(uRefr < 0.5){ o = vec4(body, uKind > 0.5 ? 0.93 : 0.55); return; }
  vec2 s1 = clamp(s0 + vec2(sin(vN.y*7.0 + uTime*1.6), cos(vN.x*6.0 + uTime*1.3))*0.0022, vec2(0.001), vec2(0.999)); vec4 w = uIVP*vec4(s1*2.0 - 1.0, texture(uRefrDep, s1).r*2.0 - 1.0, 1.0); vec3 d = w.xyz/w.w - uCam; float L = length(d);
  if(d.y > 0.001) L = min(L, max(uTop.x - uCam.y, 0.0)/d.y*L); vec3 T = exp(-absb*min(L, 60.0)); o = vec4(texture(uRefrTex, s1).rgb*T + body*(1.0 - T), 1.0); }
)";
static Prog progW, progU; static bool made = false; static gfx::Target roomFBO = 0; static gfx::Tex roomDep = 0; static int drawnN = 0, underN = 0, roomsN = 0, uploads = 0;   // (tests: pools drawn, frames seen from under one, rooms taken for the mirrors, grids sent)
struct View { gfx::Target scene = 0; int w = 1, h = 1; gfx::Tex refr = 0, dep = 0; };   // (the picture being drawn into; the copy of what is behind, if there is one)
static float kindOf(uint32_t ct) { return ct == C_LAVA ? 2.0f : ct == C_SLIME ? 1.0f : 0.0f; }
// its surface as a mesh: the map's faces cut along squares, so that the ripples bend it, and so that its edges are the map's own
static void buildMesh(Pool& P) {
    MB m; const float C = P.c * 2; std::vector<V3> a, b;
    auto cut = [&](int ax, float at, float sg) { b.clear(); for (size_t i = 0; i < a.size(); i++) { const V3 p = a[i], q = a[(i + 1) % a.size()]; const float dp = ((ax ? p.z : p.x) - at) * sg, dq = ((ax ? q.z : q.x) - at) * sg; if (dp >= 0) b.push_back(p); if ((dp > 0 && dq < 0) || (dp < 0 && dq > 0)) b.push_back(p + (q - p) * (dp / (dp - dq))); } a.swap(b); };
    for (int fi : P.faces) { const LiqFace& f = liqFaces[fi]; const V3 o = f.p[0]; size_t k1 = 1, k2 = 2; float best = 0;
        for (size_t i = 1; i < f.p.size(); i++) for (size_t j = i + 1; j < f.p.size(); j++) { const float d = fabsf((f.p[i].x - o.x) * (f.p[j].z - o.z) - (f.p[j].x - o.x) * (f.p[i].z - o.z)); if (d > best) { best = d; k1 = i; k2 = j; } } if (best < 1e-6f) continue;
        const V3 e1 = f.p[k1] - o, e2 = f.p[k2] - o; const float det = e1.x * e2.z - e2.x * e1.z; float lo[2] = { 1e9f, 1e9f }, hi[2] = { -1e9f, -1e9f }; for (const V3& p : f.p) { lo[0] = std::min(lo[0], p.x); hi[0] = std::max(hi[0], p.x); lo[1] = std::min(lo[1], p.z); hi[1] = std::max(hi[1], p.z); }
        for (int j = (int)floorf((lo[1] - P.z0) / C + 1e-3f); P.z0 + j * C < hi[1] - 1e-3f; j++) for (int i = (int)floorf((lo[0] - P.x0) / C + 1e-3f); P.x0 + i * C < hi[0] - 1e-3f; i++) {
            a = f.p; cut(0, P.x0 + i * C, 1); if (a.size() > 2) cut(0, P.x0 + (i + 1) * C, -1); if (a.size() > 2) cut(1, P.z0 + j * C, 1); if (a.size() > 2) cut(1, P.z0 + (j + 1) * C, -1); if (a.size() < 3) continue;
            const unsigned i0 = (unsigned)m.v.size(); for (const V3& p : a) { const V3 d = p - o; const float u = (d.x * e2.z - e2.x * d.z) / det, v = (e1.x * d.z - d.x * e1.z) / det; const float* s = f.st.data();
                m.add(p, V3(0, 1, 0), V3(0, 0, f.layer), s[0] + (s[k1 * 2] - s[0]) * u + (s[k2 * 2] - s[0]) * v, s[1] + (s[k1 * 2 + 1] - s[1]) * u + (s[k2 * 2 + 1] - s[1]) * v, 0); }
            for (size_t k = 1; k + 1 < a.size(); k++) { m.idx.push_back(i0); m.idx.push_back(i0 + (unsigned)k); m.idx.push_back(i0 + (unsigned)k + 1); } } }
    P.mesh.upload(m, "quake 2 pool");
}
static void sendGrid(Pool& P) {   // height, white water, depth; a dry square as the wet one beside it, so that the edge does not dip
    static std::vector<float> px; px.assign((size_t)P.nx * P.nz * 4, 0); for (int k : P.cell) { px[k * 4] = P.h[k]; px[k * 4 + 1] = P.foam[k]; px[k * 4 + 2] = P.depth[k]; px[k * 4 + 3] = 1; }
    for (int j = 0; j < P.nz; j++) for (int i = 0; i < P.nx; i++) { const int k = j * P.nx + i; if (P.wet[k]) continue; for (int s = 0; s < 8; s++) { static const int D[8][2] = { {1,0},{-1,0},{0,1},{0,-1},{1,1},{-1,1},{1,-1},{-1,-1} }; const int a = i + D[s][0], e = j + D[s][1]; if (a < 0 || e < 0 || a >= P.nx || e >= P.nz || !P.wet[(size_t)e * P.nx + a]) continue; for (int c = 0; c < 3; c++) px[k * 4 + c] = px[((size_t)e * P.nx + a) * 4 + c]; break; } }
    gfx::tex2D(P.tex, gfx::RGBA16F, P.nx, P.nz, px.data(), gfx::Sampler()); P.dirty = false; uploads++;
}
static void takeRoom(Pool& P, const View& v) {   // the room as its surface mirrors it: taken once, from over the water (the level and its lamps; not people)
    const int N = LITE ? 64 : 128; static const V3 dirs[6] = { {1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1} }, ups[6] = { {0,-1,0},{0,-1,0},{0,0,1},{0,0,-1},{0,-1,0},{0,-1,0} };   // (as hud.h's)
    gfx::texCube(P.cube, gfx::RGBA8, N, gfx::Sampler()); if (!roomDep) gfx::renderbuffer(roomDep, gfx::DEPTH24, N, N, 0); const M4 pr = perspective((float)M_PI / 2, 1, 0.1f, 400);
    for (int f = 0; f < 6; f++) { gfx::target(roomFBO, P.cube, f, roomDep); gfx::use(roomFBO, N, N); gfx::clear(true, true); q2::draw(mul(pr, lookAt(P.eye, P.eye + dirs[f], ups[f])), P.eye); }
    gfx::use(v.scene, v.w, v.h); roomsN++;
}
static bool inView(const M4& VP, const Pool& P) {   // (its box against the view's sides)
    int out[5] = {}; for (int i = 0; i < 8; i++) { const V3 p((i & 1) ? P.x1 : P.x0, P.y + ((i & 2) ? HMAX : -HMAX), (i & 4) ? P.z1 : P.z0); const float* m = VP.m; const float x = m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12], y = m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13], w = m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15]; out[0] += x > w; out[1] += x < -w; out[2] += y > w; out[3] += y < -w; out[4] += w < 0; }
    for (int k : out) if (k == 8) return false; return true;
}
static bool anySeen(const M4& VP, V3 cam) { if (!loaded || g_noGL || cam.y > AT.y + 500) return false; ensure(); if (contentsAt(cam)) return true; for (const Pool& P : pools) if (inView(VP, P)) return true; return false; }
static void draw(const M4& VP, V3 cam, float now, const View& v) {
    if (!loaded || g_noGL || cam.y > AT.y + 500) return; ensure();
    if (!made) { made = true; progW = makeProg("q2pool", VSW, "", FSW); progU = makeProg("q2under", VSU, "", FSU); }
    const uint32_t in = contentsAt(cam); if (pools.empty()) return; const M4 inv = inverse(VP); const bool see = v.refr && v.dep;
    if (in) { const Pool* Q = nullptr; float bd = 1e9f; for (const Pool& P : pools) { const float d = away(P, cam); if (P.ct == in && d < bd) { bd = d; Q = &P; } }   // seen from in it: the nearest pool of its kind lends its colour
        if (Q) { underN++; progU.use(); gfx::depthTest(false); gfx::depthWrite(false); gfx::blend(see ? gfx::B_OFF : gfx::B_ALPHA); gfx::bind(10, texArr); progU.i1("uTex", 10); gfx::bind(11, see ? v.refr : lmTex); progU.i1("uRefrTex", 11); gfx::bind(12, see ? v.dep : lmTex); progU.i1("uRefrDep", 12);
            progU.m4("uIVP", inv); progU.v3("uCam", cam); progU.v3("uLight", Q->light); progU.v4("uTop", surfaceOf(cam, Q->y), 0, 0, 0); progU.f2("uScr", 1.0f / v.w, 1.0f / v.h); progU.f1("uTime", now); progU.f1("uKind", kindOf(in)); progU.f1("uRefr", see ? 1.0f : 0.0f); progU.f1("uLayer", Q->layer); gfx::drawFull(); gfx::depthTest(true); } }
    for (Pool& P : pools) { if (!inView(VP, P)) continue; const bool under = cam.y < P.y + heightAt(P, cam.x, cam.z);
        if (!P.mesh.n) buildMesh(P); if (!P.shot) { P.shot = true; if (P.ct == C_WATER) takeRoom(P, v); } if (P.dirty || !P.tex) sendGrid(P);
        progW.use(); gfx::bind(10, texArr); progW.i1("uTex", 10); gfx::bind(15, P.tex); progW.i1("uRip", 15); gfx::bind(8, P.cube); progW.i1("uRoom", 8); gfx::bind(11, see ? v.refr : lmTex); progW.i1("uRefrTex", 11); gfx::bind(12, see ? v.dep : lmTex); progW.i1("uRefrDep", 12);
        progW.m4("uVP", VP); progW.m4("uIVP", inv); progW.v3("uCam", cam); progW.v3("uLight", P.light); progW.v3("uEye", P.eye); progW.v3("uBoxLo", P.boxLo); progW.v3("uBoxHi", P.boxHi); progW.v4("uGrid", P.x0, P.z0, 1 / (P.nx * P.c), 1 / (P.nz * P.c)); progW.v4("uPx", 1.0f / P.nx, 1.0f / P.nz, P.c, 0);
        progW.f2("uScr", 1.0f / v.w, 1.0f / v.h); progW.f1("uTime", now); progW.f1("uKind", kindOf(P.ct)); progW.f1("uUnder", under ? 1.0f : 0.0f); progW.f1("uRefr", see ? 1.0f : 0.0f);
        const bool solid = P.ct == C_LAVA || (P.ct == C_WATER && (see || under)); gfx::blend(solid ? gfx::B_OFF : gfx::B_ALPHA); gfx::depthWrite(solid); P.mesh.draw(); drawnN++; }
    gfx::depthWrite(true); gfx::blend(gfx::B_OFF);
}
}   // namespace pool

// ---- the liquids for people (foot.h, nav.h)
// the surface over a swimmer. The water in a flooded passage stops at its roof, which is no surface: there it is the pool's own that the passage leads to
static float surfaceOf(V3 p, float top) {
    if (W.ctRay(V3(p.x, top - 0.1f, p.z), V3(0, 1, 0), 0.35f) >= 0.349f) return top;
    static std::vector<float> lv; static unsigned g = ~0u;   // (each water brush's group's level: brushes that touch are one water)
    auto box = [](const Brush& b, float* lo, float* hi) { for (int a = 0; a < 3; a++) { lo[a] = -1e9f; hi[a] = 1e9f; } for (size_t k = 0; k + 3 < b.pl.size(); k += 4) for (int a = 0; a < 3; a++) { if (b.pl[k + a] > 0.99f) hi[a] = std::min(hi[a], b.pl[k + 3]); else if (b.pl[k + a] < -0.99f) lo[a] = std::max(lo[a], -b.pl[k + 3]); } };
    if (g != mapGen) { g = mapGen; const size_t n = waters.size(); lv.assign(n, -1e9f); std::vector<float> lo(n * 3), hi(n * 3); for (size_t i = 0; i < n; i++) { box(waters[i], &lo[i * 3], &hi[i * 3]); lv[i] = hi[i * 3 + 2]; }
        for (bool more = true; more; ) { more = false; for (size_t i = 0; i < n; i++) for (size_t j = 0; j < n; j++) { if (lv[i] <= lv[j]) continue; bool t = true; for (int a = 0; a < 3; a++) t = t && lo[i * 3 + a] < hi[j * 3 + a] + 1 && lo[j * 3 + a] < hi[i * 3 + a] + 1; if (t) { lv[j] = lv[i]; more = true; } } } }
    const V3 r = (V3(p.x, top - 0.1f, p.z) - AT) * (1 / S); const float q[3] = { r.x, -r.z, r.y };
    for (size_t i = 0; i < waters.size() && i < lv.size(); i++) { const Brush& b = waters[i]; bool in = true; for (size_t k = 0; k + 3 < b.pl.size() && in; k += 4) in = b.pl[k] * q[0] + b.pl[k + 1] * q[1] + b.pl[k + 2] * q[2] <= b.pl[k + 3]; if (in && lv[i] < 1e8f) return std::max(top, AT.y + lv[i] * S); }
    return top;
}
static float swimRoof(V3 p) { const float t = W.ctRay(p + V3(0, 0.9f, 0), V3(0, 1, 0), 1.6f); return t < 1.59f ? p.y + 0.9f + t - 1.86f : 1e9f; }   // how high a swimmer's feet can be: his head under the roof, and clear of it (nearer, ctPush takes the joins between the roof's faces for walls)
static bool badFloor(V3 fl) { const uint32_t c = contentsAt(fl + V3(0, 0.15f, 0)); return c && (c != C_WATER || contentsAt(fl + V3(0, 1.2f, 0))); }   // a floor nobody should walk onto: under slime or lava, or water over your head
// ---- rounds (foot.h shootLine): one goes 3 m through water (a hand's breadth into lava) and is spent
static int shotsIn = 0, shotsSpent = 0, blastsIn = 0;   // (tests)
static float shotStop(V3 o, V3 d, float maxT) {
    if (!loaded || waters.empty()) return maxT; struct I { float a, b, k; }; static std::vector<I> v; v.clear();
    const V3 r = (o - AT) * (1 / S); const float q[3] = { r.x, -r.z, r.y }, e[3] = { d.x / S, -d.z / S, d.y / S };
    for (const Brush& b : waters) { float t0 = 0, t1 = maxT; for (size_t k = 0; k + 3 < b.pl.size() && t0 < t1; k += 4) { const float dn = b.pl[k] * e[0] + b.pl[k + 1] * e[1] + b.pl[k + 2] * e[2], ds = b.pl[k + 3] - (b.pl[k] * q[0] + b.pl[k + 1] * q[1] + b.pl[k + 2] * q[2]);
            if (fabsf(dn) < 1e-6f) { if (ds < 0) t1 = -1; } else if (dn > 0) t1 = std::min(t1, ds / dn); else t0 = std::max(t0, ds / dn); }
        if (t0 < t1) v.push_back({ t0, t1, b.ct == C_WATER ? 1.0f : b.ct == C_SLIME ? 2.0f : 12.0f }); }
    std::sort(v.begin(), v.end(), [](const I& a, const I& b) { return a.a < b.a; }); float left = 3.0f, at = 0;
    for (const I& i : v) { const float a = std::max(i.a, at), l = i.b - a; if (l <= 0) continue; if (l * i.k >= left) { shotsSpent++; return a + left / i.k; } left -= l * i.k; at = i.b; }
    return maxT;
}
static void plume(uint32_t ct, V3 p, float k) {   // what is thrown up: drops, and for a big one a column. k: a bullet 0.15, a man in 0.6, a rocket 1.6
    static Rng r; const V3 col = ct == C_LAVA ? V3(3.2f, 1.0f, 0.15f) : ct == C_SLIME ? V3(0.35f, 0.62f, 0.12f) : V3(0.80f, 0.88f, 0.95f); const int n = (int)(6 + 44 * std::min(k, 2.0f)) / (pool::LITE ? 2 : 1); const float add = ct == C_LAVA ? 1.0f : 0.0f, up = sqrtf(std::min(k, 2.0f));
    for (int i = 0; i < n; i++) { const float a = r.r(0, 6.2832f), o = r.r(0.25f, 1.0f), c = cosf(a), s = sinf(a), v = 1.0f + 1.9f * k; spawn(p + V3(c, 0, s) * (0.35f * std::min(k, 1.5f)) + V3(0, 0.03f, 0), V3(c * o * v, (1.6f + 3.6f * up) * r.r(0.45f, 1.0f), s * o * v), 0.35f + 0.4f * up, 0.10f + 0.05f * up, 0, col, 0.85f, add, -9, i % 3 ? 1.6f : 0.0f); }   // (drops, drawn out along their way; one in three a bead)
    if (k > 0.3f) for (int i = 0; i < (int)(5 * k + 1); i++) spawn(p + V3(r.r(-0.25f, 0.25f), 0.05f, r.r(-0.25f, 0.25f)) * k, V3(r.r(-0.4f, 0.4f), r.r(1.2f, 3.6f) * up, r.r(-0.4f, 0.4f)), 0.55f, 0.13f * up, 0.45f * up, col, 0.22f, add, -6);   // (and a little spray, too fine to see as drops)
}
static bool shotRing(V3 o, V3 end, V3* at = nullptr) {   // a round from o that ended at `end`: a ring where it went through a surface, either way
    pool::ensure(); bool hit = false;
    for (pool::Pool& P : pool::pools) { if ((o.y > P.y) == (end.y > P.y)) continue; const float t = (P.y - o.y) / (end.y - o.y); const V3 w = o + (end - o) * t; if (P.at(w.x, w.z) < 0) continue;
        if (!pool::push(P, w.x, w.z, 0.28f, -0.075f)) continue; pool::froth(P, w.x, w.z, 0.2f, 0.35f); plume(P.ct, w, 0.15f); shotsIn++; hit = true; if (at) *at = w; }
    return hit;
}
static void waterBlast(V3 p, float k) {   // something goes off in, on or over a pool
    pool::ensure(); for (pool::Pool& P : pool::pools) { const float dy = p.y - P.y; const V3 q(clampf(p.x, P.x0 + 0.1f, P.x1 - 0.1f), P.y, clampf(p.z, P.z0 + 0.1f, P.z1 - 0.1f)); const float d = sqrtf((q.x - p.x) * (q.x - p.x) + (q.z - p.z) * (q.z - p.z) + dy * dy); if (d > 5) continue;
        const float f = k * (1 - d / 5); if (!pool::push(P, q.x, q.z, 0.9f + 0.6f * f, -0.30f * f)) continue; blastsIn++; pool::froth(P, q.x, q.z, 1.2f, f); if (f > 0.25f && P.at(q.x, q.z) >= 0) plume(P.ct, q, 1.7f * f); }
}
}   // namespace q2
#endif
