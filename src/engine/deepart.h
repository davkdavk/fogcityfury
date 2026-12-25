// deepart.h - 6.4 how the places under the hills look from outside and in the lift: one set of materials (a level's own are made by the
// same hand, q2tex.h), a shader that has the game's sun, shadow and fog and the lift's lamps, and the shapes. complex.h uses them.
#pragma once
#ifndef FCF_GFX_XSDK
static void setCommon(Prog& p, const M4& VP, V3 cam, float hdr);
namespace deepart {
enum Layer { CONC, RUST, PANEL, TREAD, HAZARD, GRILLE, DARK, LAMP, NLAYER };
static const int S = 512; static gfx::Tex tex = 0; static Prog prog; static bool made = false;
static float cl(float v) { return clampf(v, 0, 1); }
static float edge(float x, float w) { return cl((0.5f - fabsf(x - floorf(x) - 0.5f)) / w); }   // (0 on a whole number, 1 further than w from one)
// a material at u v (0..1 across 2 m, wrapping): its colour, and its height for the light to catch
static float surface(int k, float u, float v, V3& c) {
    using q2tex::fbm; using q2tex::fbm2; const float n1 = fbm(u, v, 4, 4, 5, 11 + k), n2 = fbm(u, v, 16, 16, 4, 57 + k), run = fbm2(u, v, 24, 2, 4, 91 + k), sp = fbm(u, v, 64, 64, 2, 133 + k);
    if (k == CONC) { const float bj = edge(v * 3, 0.018f), pj = edge(u * 2, 0.012f); const float hx = u * 4 - floorf(u * 4) - 0.5f, hy = v * 3 - floorf(v * 3) - 0.5f, hole = cl((hypotf(hx * 0.5f, hy * 0.667f) - 0.018f) / 0.012f); const float pit = cl((sp - 0.60f) * 7);
        c = V3(0.46f, 0.45f, 0.42f) * (0.72f + 0.45f * n1) * (0.86f + 0.2f * n2); c = c * (1 - 0.42f * cl((run - 0.52f) * 3.2f)); c = c + (V3(0.33f, 0.20f, 0.11f) - c) * (0.55f * cl((fbm2(u, v, 12, 1, 4, 300) - 0.60f) * 5)); c = c * (0.55f + 0.45f * std::min({ bj, pj, hole })) * (1 - 0.25f * pit); return 0.5f * std::min(bj, pj) + 0.5f * hole + 0.35f * n2 - 0.3f * pit; }
    if (k == RUST || k == PANEL || k == DARK) { const float fu = u * 2, fv = v * 2, sx = fu - floorf(fu), sy = fv - floorf(fv), seam = std::min(edge(fu, 0.012f), edge(fv, 0.012f)); float bolt = 0; for (int i = 0; i < 4; i++) { const float d = hypotf(sx - (i & 1 ? 0.93f : 0.07f), sy - (i & 2 ? 0.93f : 0.07f)); bolt = std::max(bolt, cl((0.026f - d) / 0.008f)); } const float inset = std::min({ (sx - 0.15f) / 0.02f, (0.85f - sx) / 0.02f, (sy - 0.15f) / 0.02f, (0.85f - sy) / 0.02f }), in = cl(inset);
        const float wear = k == RUST ? 0.40f : k == PANEL ? 0.58f : 0.62f, rust = cl((n1 * 0.6f + n2 * 0.25f + run * 0.25f - wear + 0.15f * (1 - seam) + 0.12f * (1 - sy) * run) * 5.5f); const V3 paint = k == PANEL ? V3(0.25f, 0.29f, 0.29f) : k == DARK ? V3(0.085f, 0.09f, 0.10f) : V3(0.31f, 0.27f, 0.23f);
        c = paint * (0.75f + 0.4f * n2) * (0.9f + 0.25f * in * (k == PANEL ? 0.6f : 0.2f)); const V3 rc = V3(0.30f, 0.12f, 0.045f) * (0.55f + 0.9f * n2) + V3(0.14f, 0.075f, 0.02f) * cl((sp - 0.45f) * 4); c = c + (rc - c) * (rust * 0.92f); c = c * (0.40f + 0.60f * seam) * (1 + 0.35f * bolt); return 0.9f * seam + 0.8f * bolt - 0.22f * in * (k == PANEL ? 1.0f : 0.35f) + rust * (0.25f * sp - 0.10f); }
    if (k == TREAD) { const float a = u * 16, b = v * 16; const int ia = (int)floorf(a), ib = (int)floorf(b); const float x = a - ia - 0.5f, y = b - ib - 0.5f; const float s = (ia + ib) & 1 ? 1.0f : -1.0f, p = (x + s * y) * 0.7071f, q = (x - s * y) * 0.7071f; const float bar = cl((0.40f - fabsf(p)) / 0.08f) * cl((0.10f - fabsf(q)) / 0.05f), seam = std::min(edge(u, 0.006f), edge(v, 0.006f)); const float dirt = cl((n1 - 0.42f) * 2.6f); c = V3(0.20f, 0.20f, 0.21f) * (0.8f + 0.3f * n2) * (1 + 0.55f * bar); c = c + (V3(0.17f, 0.095f, 0.05f) - c) * (0.7f * dirt * (1 - 0.7f * bar)); c = c * (0.4f + 0.6f * seam); return bar + 0.6f * seam; }
    if (k == HAZARD) { const float d = (u + v) * 4, st = d - floorf(d); const float band = cl((fabsf(st - 0.5f) - 0.25f) / 0.02f); c = (V3(0.62f, 0.40f, 0.035f) * band + V3(0.055f, 0.052f, 0.05f) * (1 - band)) * (0.75f + 0.4f * n2); const float chip = cl((n2 * 0.7f + n1 * 0.45f - 0.62f) * 9); c = c + (V3(0.20f, 0.10f, 0.055f) - c) * chip; return 0.4f - 0.35f * chip + 0.15f * n2; }
    if (k == GRILLE) { const float f = v * 12, y = f - floorf(f), sl = cl((y - 0.30f) / 0.10f) * cl((1 - y) / 0.06f); c = V3(0.19f, 0.17f, 0.15f) * (0.6f + 0.5f * n2) * (0.10f + 0.9f * sl * (0.55f + 0.45f * y)); const float r = cl((n1 - 0.45f) * 3); c = c + (V3(0.24f, 0.10f, 0.04f) * sl - c) * (0.6f * r); return sl * (0.4f + 0.9f * y); }
    const float f = u * 8, x = f - floorf(f); c = V3(1, 1, 1) * (0.70f + 0.30f * cl(edge(f, 0.12f))); (void)x; return 0.3f * edge(f, 0.12f);
}
static void textures() {
    std::vector<uint8_t> px((size_t)S * S * 4 * NLAYER * 2); jobs::parallelFor(NLAYER, 1, [&](int a, int b) { for (int k = a; k < b; k++) { std::vector<float> h((size_t)S * S); uint8_t* o = &px[(size_t)S * S * 4 * (k * 2)]; uint8_t* nm = o + (size_t)S * S * 4;
        for (int y = 0; y < S; y++) for (int x = 0; x < S; x++) { V3 c; h[y * S + x] = surface(k, (x + 0.5f) / S, (y + 0.5f) / S, c); uint8_t* q = o + (y * S + x) * 4; q[0] = (uint8_t)(255 * sqrtf(cl(c.x))); q[1] = (uint8_t)(255 * sqrtf(cl(c.y))); q[2] = (uint8_t)(255 * sqrtf(cl(c.z))); q[3] = 255; }   // (square roots kept: the darks need them)
        for (int y = 0; y < S; y++) for (int x = 0; x < S; x++) { const float dx = h[y * S + (x + 1) % S] - h[y * S + (x + S - 1) % S], dy = h[(y + 1) % S * S + x] - h[(y + S - 1) % S * S + x]; const V3 n = norm(V3(-dx * 1.6f, -dy * 1.6f, 1)); uint8_t* q = nm + (y * S + x) * 4; q[0] = (uint8_t)(127.5f + 127.5f * n.x); q[1] = (uint8_t)(127.5f + 127.5f * n.y); q[2] = (uint8_t)(127.5f + 127.5f * n.z); q[3] = (uint8_t)(255 * cl(0.5f + 0.5f * h[y * S + x])); } } });
    gfx::Sampler s; s.linear = true; s.mips = true; s.repeat = true; gfx::tex2DArray(tex, S, S, NLAYER * 2, px.data(), s); gfx::aniso(tex, std::min(8, gfx::maxAniso()));
}
static const char* VS = R"(#version 330 core
layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec3 aC; layout(location=3) in vec2 aUV; layout(location=4) in float aM;
uniform mat4 uVP, uModel; out vec3 vP, vN, vC; out vec2 vUV; out float vMat;
void main(){ vec4 w = uModel*vec4(aP, 1.0); vP = w.xyz; vN = mat3(uModel)*aN; vC = aC; vUV = aUV; vMat = aM; gl_Position = uVP*w; }
)";
static const char* FS = R"(
precision highp sampler2DArray; uniform sampler2DArray uArt; uniform vec4 uLampAt[4]; uniform vec3 uLampCol; uniform float uIn;   // uLampAt: xyz, how bright; uIn: how shut in it is (no sun, no sky)
in vec3 vP, vN, vC; in vec2 vUV; in float vMat;
void main(){
  float k = floor(vMat + 0.5); vec3 a = texture(uArt, vec3(vUV*0.5, k*2.0)).rgb; a *= a; vec4 nt = texture(uArt, vec3(vUV*0.5, k*2.0 + 1.0)); vec3 g = normalize(vN);
  if(k > 6.4){ finish(applyFog(vC*(0.75 + 0.25*a.r)*2.6, vP), 1.0); return; }
  vec3 dp1 = dFdx(vP), dp2 = dFdy(vP); vec2 d1 = dFdx(vUV), d2 = dFdy(vUV); vec3 ta = cross(dp2, g), tb = cross(g, dp1), Tn = ta*d1.x + tb*d2.x, Bn = ta*d1.y + tb*d2.y; float ts = inversesqrt(max(max(dot(Tn, Tn), dot(Bn, Bn)), 1e-12));
  vec2 nx = nt.xy*2.0 - 1.0; vec3 n = normalize(Tn*ts*nx.x + Bn*ts*nx.y + g*max(nt.z*2.0 - 1.0, 0.2)); vec3 V = normalize(uCamPos - vP); a *= vC;
  float rough = k < 0.5 ? 0.92 : 0.62 - 0.22*nt.a, gl = mix(60.0, 6.0, rough), sp = (1.0 - rough)*0.9, open = 1.0 - uIn; float wetK = uWet*open*smoothstep(0.2, 0.9, 0.5 + 0.5*g.y); a *= 1.0 - 0.35*uWet*open;
  float ndl = max(dot(n, uSunDir), 0.0), sh = open > 0.01 ? shadow(vP, g) : 0.0; vec3 H = normalize(V + uSunDir);
  vec3 col = a*(ambient(n)*mix(0.35, 1.0, open)*(0.55 + 0.45*nt.a) + uSunCol*ndl*sh) + uSunCol*sh*pow(max(dot(n, H), 0.0), gl)*sp*0.5*step(0.001, ndl) + skyColor(reflect(-V, n))*(0.10*wetK);
  for(int i = 0; i < 4; i++){ if(uLampAt[i].w <= 0.0) continue; vec3 L = uLampAt[i].xyz - vP; float d2 = dot(L, L); L *= inversesqrt(max(d2, 1e-4)); float f = uLampAt[i].w/(0.35 + d2); vec3 h2 = normalize(V + L); col += uLampCol*f*(a*(0.15 + 0.85*max(dot(n, L), 0.0)) + sp*0.6*pow(max(dot(n, h2), 0.0), gl)*step(0.0, dot(g, L))); }
  finish(applyFog(col, vP), 1.0); }
)";
// ---- the level itself: its walls are built up from the floor (a kick plate, heavy panels, a rail, the map's own material, a beam under
// the ceiling), ribbed every 4 m, with the map's baked light on them and its fittings' glint
static const char* LVS = R"(#version 330 core
layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec3 aC; layout(location=3) in vec2 aUV; layout(location=4) in float aM;
uniform mat4 uVP; uniform vec3 uOff; out vec3 vP, vQ, vN; out vec2 vLM, vH; out float vL, vB;
void main(){ vQ = aP; vP = aP + uOff; vN = aN; vLM = aC.xy; vL = aC.z; vB = aM; vH = aUV; gl_Position = uVP*vec4(vP, 1.0); }
)";
// 6.7 the lamps' light at a point as the ray tracer has it (Medium and High), with its shadows and what comes off the walls; ok 0: not traced, the baked light
#ifdef FCF_RT
#define DEEP_RT_GLSL "vec3 traced(vec3 p, out float ok, out float ao){ vec2 va; ok = 0.0; ao = 1.0; if(uRtShadows != 0 && uRtLights != 0 && shadowRt(p, va)){ ok = 1.0; ao = va.y; return gLit; } return vec3(0.0); }\n"
#else
#define DEEP_RT_GLSL "vec3 traced(vec3 p, out float ok, out float ao){ ok = 0.0; ao = 1.0; return vec3(0.0); }\n"
#endif
static const char* LFS = DEEP_RT_GLSL R"(
precision highp sampler2DArray; uniform sampler2DArray uArt; uniform sampler2D uLm; uniform vec4 uKind[8]; uniform vec4 uLampAt[8]; uniform vec4 uHole[8];   // uHole: the doorways cut in its walls, two each (the middle of the sill; which way the passage goes, x and z, half its width, its height). uKind: each of the map's textures' material (8 the vault where the map has sky, 9 a light)
in vec3 vP, vQ, vN; in vec2 vLM, vH; in float vL, vB;
float h1(float x){ return fract(sin(x*127.1 + 3.7)*43758.5); }
void main(){
  int id = int(vL + 0.5); float k = uKind[id/4][id%4]; vec3 g = normalize(vN), V = normalize(uCamPos - vP); if(dot(g, V) < 0.0) g = -g;
  for(int i = 0; i < 4; i++){ vec4 hb2 = uHole[i*2 + 1]; if(hb2.z <= 0.0) continue; vec3 hd = vQ - uHole[i*2].xyz; if(abs(dot(hd.xz, hb2.xy)) < 0.03 && abs(dot(hd.xz, vec2(hb2.y, -hb2.x))) < hb2.z && hd.y < hb2.w && hd.y > -0.01) discard; }
  vec3 l = texture(uLm, vLM).rgb*2.0; bool wall = abs(g.y) < 0.7; vec3 r = wall ? normalize(vec3(g.z, 0.0, -g.x)) : vec3(1.0, 0.0, 0.0), up = wall ? vec3(0.0, 1.0, 0.0) : vec3(0.0, 0.0, 1.0);
  vec2 uv = wall ? vec2(dot(vQ, r), -vQ.y) : vQ.xz; float emis = 0.0, bump = 0.0, tone = 1.0; vec3 lampC = vec3(1.0, 0.50, 0.20);
  float bay = floor(uv.x/4.0), bx = uv.x - bay*4.0, hb = h1(bay + floor(dot(vQ, g)*0.5 + 0.0731)*17.0);
  bool whole = true, bayOk = true; if(vB < -1900.0){ float q = floor(-vB - 2000.0 + 0.5), q1 = floor(q/1024.0); vec2 e = vec2(q - q1*1024.0, q1)*0.25 - 128.0, b = vec2(bay*4.0, bay*4.0 + 4.0); whole = e.x < b.x + 0.9 && e.y > b.y - 0.9; bayOk = e.x < b.x + 0.3 && e.y > b.y - 0.3; }   // (a flat wall: from where to where it runs)
  else if(vB < -100.0){ uv.x = -1000.0 - vB; bx = 2.0; hb = 0.3; }   // (a curve: as far round it as this; one plain sheet, no ribs, no vents)
  if(k > 9.5) k = wall ? 2.0 : g.y > 0.0 ? 3.0 : 6.0;
  if(k > 8.5){ emis = 1.0; k = 7.0; }
  else if(k > 7.5){ k = 6.0; vec2 c = vec2(fract(uv.x/4.0), fract(uv.y/6.0)); if(!wall){ float e = max(abs(c.x - 0.5)*4.0 - 0.16, abs(c.y - 0.5)*6.0 - 2.1); if(e < 0.0) emis = 1.0; else if(e < 0.14) k = 1.0; else tone = 0.6 + 1.6*exp(-e*1.6); if(abs(c.y - 0.5) > 0.47){ k = 1.0; tone = 0.8; } } l = vec3(0.35, 0.28, 0.22); }
  else if(wall && vH.x < 0.0){ float top = -vH.x - vH.y; k = 6.0; tone = 1.5; if(top < 0.055){ k = 1.0; tone = 2.6; } else if(top < 0.075) tone = 0.4; }   // a step: a dark riser under a worn steel nosing
  else if(wall && vH.x > 2.2){ float y = vH.y, top = vH.x - y; float rib = min(bx, 4.0 - bx);
    if(rib < 0.20 && y > 0.0){ k = 1.0; bump = smoothstep(0.20, 0.17, rib); tone = rib > 0.165 ? 0.35 : 1.15; uv.x = rib + 0.3; }
    else if(y < 0.32){ k = 6.0; tone = y > 0.29 ? 1.9 : 1.0; }
    else if(top < 0.42){ k = 1.0; tone = top > 0.39 ? 0.35 : 0.95; }
    else if(y < 1.35){ k = 2.0; if(hb > 0.72 && bayOk) k = 5.0; tone = y < 0.36 ? 0.4 : 1.0; uv.y = -(y - 0.32)*0.97; if(y > 1.27){ k = 4.0; uv *= 2.2; } }
    else { if(y < 1.42) tone = 0.45; else if(whole && hb < 0.22 && k != 5.0 && y < 2.45 && bx > 1.0 && bx < 3.0){ k = 5.0; } else if(rib < 0.28) tone = 0.7; if(whole && hb > 0.45 && hb < 0.62 && y > 1.75 && y < 1.95 && bx > 1.4 && bx < 2.6){ emis = 0.8; lampC = vec3(1.0, 0.16, 0.05); } } }
  else if(!wall && g.y < 0.0){ float a = abs(fract(uv.x/2.0) - 0.5)*2.0; if(a > 0.86){ k = 1.0; tone = 1.1; } else if(a > 0.82) tone = 0.35; }
  else if(!wall && vH.x > 0.0){ vec2 f = abs(fract(uv/4.0) - 0.5)*4.0; float e = 2.0 - max(f.x, f.y); if(e < 0.16){ k = 5.0; tone = 0.8; } else if(e < 0.20) tone = 1.6; }
  if(emis > 0.0){ finish(lampC*emis*2.4*(0.85 + 0.15*fract(uv.x*2.0)), 1.0); return; }
  vec3 a = texture(uArt, vec3(uv*0.5, k*2.0)).rgb; a *= a*tone; vec4 nt = texture(uArt, vec3(uv*0.5, k*2.0 + 1.0)); vec2 nx = nt.xy*2.0 - 1.0;
  vec3 n = normalize(r*nx.x - (wall ? up : -up)*nx.y + g*max(nt.z*2.0 - 1.0, 0.2)), Ld = normalize(g*0.8 + vec3(0.0, 0.75, 0.0) + r*0.25); if(g.y < -0.7) Ld = -vec3(0.2, 1.0, 0.1);
  if(vB > 1.05) l = vec3(vB*0.6); else if(vB > 0.0 && vB < 0.99) l = vec3(vB);
  float sh = clamp(dot(n, normalize(Ld))/max(dot(g, normalize(Ld)), 0.3), 0.0, 1.8), ao = wall && vH.x > 0.0 ? 0.45 + 0.55*smoothstep(0.0, 0.7, vH.y)*smoothstep(0.0, 0.6, vH.x - vH.y + 0.15) : 1.0; float gloss = 0.35 + 0.65*nt.a;
  float rt, rao; vec3 tl = traced(vP, rt, rao); vec3 bk = l*l*vec3(1.25, 0.98, 0.76)*2.0, dir = mix(bk, tl + bk*0.32*rao, rt);   // (6.7 traced: the light that gets here from each lamp, and off the walls, for the baked light)
  vec3 col = a*dir*sh*mix(ao, 0.6 + 0.4*ao, rt)*(0.5 + 0.5*nt.a) + a*l*vec3(0.30, 0.27, 0.28)*mix(1.0, 0.45*rao, rt);
  float lum = mix(dot(l, vec3(0.333)), min(sqrt(dot(tl, vec3(0.333))), 1.0), rt); vec3 R = reflect(-V, n); col += vec3(1.0, 0.72, 0.45)*lum*lum*0.10*gloss*pow(clamp(R.y, 0.0, 1.0), 6.0)*(k > 0.5 ? 1.0 : 0.2);   // (what hangs overhead, in the floor and the bolts)
  for(int i = 0; i < 8; i++){ if(uLampAt[i].w <= 0.0) continue; vec3 L = uLampAt[i].xyz - vP; float d2 = dot(L, L); L *= inversesqrt(max(d2, 1e-4)); float f = uLampAt[i].w*lum/(0.6 + d2)*smoothstep(64.0, 16.0, d2); vec3 h2 = normalize(V + L); col += vec3(1.0, 0.50, 0.22)*f*(a*max(dot(n, L), 0.0)*2.0*(1.0 - rt) + 0.5*gloss*pow(max(dot(n, h2), 0.0), 40.0)*step(0.0, dot(g, L))); }
  float d = length(vP - uCamPos); col = mix(col, vec3(0.034, 0.019, 0.012), 1.0 - exp(-d*0.018)); finish(col, 1.0); }
)";
static Prog lev; static float levHdr = 0;
static void levelDraw(const M4& VP, V3 cam) {
    using namespace q2; if (!made) { made = true; textures(); prog = makeProg("deep", VS, FS_COMMON, FS); } if (!lev.id) lev = makeProg("deeplev", LVS, FS_COMMON, LFS); if (!lev.id) return;
    static unsigned at = ~0u; static float kd[32]; if (at != mapGen) { at = mapGen; for (int i = 0; i < 32; i++) { kd[i] = 10; if (i >= (int)texNames.size()) continue; const std::string& n = texNames[i]; auto has = [&](const char* w) { return n.find(w) != std::string::npos; };
        kd[i] = has("sky") ? 8 : has("ceil") || has("light") ? 9 : has("wood06") || has("wood02") || has("floor") ? TREAD : has("stone") || has("flat") ? CONC : has("_dk") ? DARK : has("metal") || has("wood05") ? RUST : has("wood08") ? CONC : has("panel") || has("wood") || has("door") ? PANEL : has("conc") || has("rock") || has("brick") ? CONC : has("rust") ? RUST : has("tread") || has("grate") ? TREAD : has("grille") || has("vent") ? GRILLE : has("hazard") || has("stripe") ? HAZARD : has("dark") ? DARK : has("lamp") ? 9 : 10; } }   // (by their names; 10: none of these, so by what it is: a floor, a wall, a ceiling)
    setCommon(lev, VP, cam, levHdr); gfx::bind(10, tex); lev.i1("uArt", 10); gfx::bind(14, lmTex); lev.i1("uLm", 14); lev.v4n("uKind", 8, kd);
    std::vector<std::pair<float, int>> near8; for (int i = 0; i < (int)lampAt.size(); i++) near8.push_back({ len(lampAt[i] - cam), i }); std::sort(near8.begin(), near8.end()); float l[32] = {}; const float far8 = near8.size() > 8 ? near8[8].first : 1e9f;
    for (int i = 0; i < 8 && i < (int)near8.size(); i++) { const V3 p = lampAt[near8[i].second]; l[i * 4] = p.x; l[i * 4 + 1] = p.y; l[i * 4 + 2] = p.z; l[i * 4 + 3] = clampf((far8 - near8[i].first) / 2, 0, 1); } lev.v4n("uLampAt", 8, l);   // (the eighth fades out before the ninth takes its place)
    { float ho[32] = {}; static_assert(MOSTDOORS * 8 == 32, "the shader's uHole"); for (size_t i = 0; i < hillDoors.size() && i < MOSTDOORS; i++) if (hillDoors[i].ok) { const HillDoor& h = hillDoors[i]; float* o = ho + i * 8; o[0] = h.at.x; o[1] = h.at.y; o[2] = h.at.z; o[4] = sinf(h.yaw); o[5] = cosf(h.yaw); o[6] = HD_X; o[7] = HD_Y; } lev.v4n("uHole", 8, ho); }
    lev.v3("uOff", V3()); mesh.draw(); for (auto& mv : movers) if (mv.drawn) { lev.v3("uOff", mv.move * mv.pos); mv.mesh.draw(); }
}
// ---- what is seen through a doorway: the other place, drawn first into a picture of its own from where you would be standing there
static const char* DVS = R"(#version 330 core
layout(location=0) in vec3 aP; uniform mat4 uVP; void main(){ gl_Position = uVP*vec4(aP, 1.0); }
)";
static const char* DFS = R"(#version 330 core
precision highp float; uniform sampler2D uView; uniform vec2 uPx; out vec4 o; void main(){ o = vec4(texture(uView, gl_FragCoord.xy*uPx).rgb, 1.0); }
)";
static Prog doorP;
// a projection whose near plane is the plane through p facing n (away from the eye): what stands between the eye and the doorway is not drawn
static M4 cutAt(M4 P, const M4& V, V3 p, V3 n) {
    const float* v = V.m; const float a = v[0] * n.x + v[4] * n.y + v[8] * n.z, b = v[1] * n.x + v[5] * n.y + v[9] * n.z, c = v[2] * n.x + v[6] * n.y + v[10] * n.z; const V3 q(v[0] * p.x + v[4] * p.y + v[8] * p.z + v[12], v[1] * p.x + v[5] * p.y + v[9] * p.z + v[13], v[2] * p.x + v[6] * p.y + v[10] * p.z + v[14]); const float d = -(a * q.x + b * q.y + c * q.z); if (d > -0.35f) return P;
    float* m = P.m; const float qx = ((a > 0) - (a < 0) + m[8]) / m[0], qy = ((b > 0) - (b < 0) + m[9]) / m[5], qw = (1 + m[10]) / m[14], k = 2 / (a * qx + b * qy - c + d * qw); m[2] = a * k; m[6] = b * k; m[10] = c * k + 1; m[14] = d * k; return P; }
static void ready() { if (made) return; made = true; textures(); prog = makeProg("deep", VS, FS_COMMON, FS); }
static void allProgs() { makeProg("deep", VS, FS_COMMON, FS); makeProg("deeplev", LVS, FS_COMMON, LFS); makeProg("deepdoor", DVS, "", DFS); }   // (for tools/vk/gen_shaders.py)
// ---- shapes: everything takes its texture in metres
static void face(MB& m, V3 a, V3 b, V3 c, V3 d, V3 col, int layer) { const V3 n = norm(cross(b - a, d - a)); V3 r = fabsf(n.y) > 0.8f ? V3(1, 0, 0) : norm(cross(V3(0, 1, 0), n)); const V3 up = cross(n, r); const unsigned k = (unsigned)m.v.size(); for (const V3& p : { a, b, c, d }) { Vtx v; v.px = p.x; v.py = p.y; v.pz = p.z; v.nx = n.x; v.ny = n.y; v.nz = n.z; v.r = col.x; v.g = col.y; v.b = col.z; v.u = dot(p, r); v.v = -dot(p, up); v.mat = (float)layer; m.v.push_back(v); } for (unsigned e : { 0u, 1u, 2u, 0u, 2u, 3u }) m.idx.push_back(k + e); }
static void hexa(MB& m, const V3* p, V3 c, int l) {   // (its corners: x with bit 0, y with bit 1, z with bit 2)
    face(m, p[4], p[5], p[7], p[6], c, l); face(m, p[1], p[0], p[2], p[3], c, l); face(m, p[5], p[1], p[3], p[7], c, l); face(m, p[0], p[4], p[6], p[2], c, l); face(m, p[6], p[7], p[3], p[2], c, l); face(m, p[0], p[1], p[5], p[4], c, l); }
static void box(MB& m, float x0, float x1, float y0, float y1, float z0, float z1, V3 c, int l) { V3 p[8]; for (int k = 0; k < 8; k++) p[k] = V3(k & 1 ? x1 : x0, k & 2 ? y1 : y0, k & 4 ? z1 : z0); hexa(m, p, c, l); }
static void taper(MB& m, float x0, float x1, float y0, float y1, float z0, float z1, float ix0, float ix1, float iz1, V3 c, int l) { V3 p[8]; for (int k = 0; k < 8; k++) p[k] = V3(k & 1 ? x1 - (k & 2 ? ix1 : 0) : x0 + (k & 2 ? ix0 : 0), k & 2 ? y1 : y0, k & 4 ? z1 - (k & 2 ? iz1 : 0) : z0); hexa(m, p, c, l); }   // (drawn in at the top by so much at the left, the right and the front)
static void pipe(MB& m, V3 a, V3 b, float r, V3 c, int l) { const V3 d = norm(b - a), s = norm(cross(d, fabsf(d.y) < 0.9f ? V3(0, 1, 0) : V3(1, 0, 0))), t = cross(d, s); const int N = 12; const unsigned k = (unsigned)m.v.size(); const float L = len(b - a); for (int i = 0; i <= N; i++) { const float u = i * 6.2831853f / N; const V3 n = s * cosf(u) + t * sinf(u); for (int e = 0; e < 2; e++) { const V3 p = (e ? b : a) + n * r; Vtx v; v.px = p.x; v.py = p.y; v.pz = p.z; v.nx = n.x; v.ny = n.y; v.nz = n.z; v.r = c.x; v.g = c.y; v.b = c.z; v.u = u * r; v.v = e * L; v.mat = (float)l; m.v.push_back(v); } } for (int i = 0; i < N; i++) for (unsigned e : { 0u, 1u, 3u, 0u, 3u, 2u }) m.idx.push_back(k + i * 2 + e); }
}   // namespace deepart
#endif
