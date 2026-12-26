// shaders.h - all GLSL 3.30 sources
#pragma once

static const char* VS_MESH = R"(#version 330 core
layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec3 aC;
layout(location=3) in vec2 aUV; layout(location=4) in float aM;
uniform mat4 uVP, uModel;
uniform float uHideN; uniform vec4 uHide0, uHide1, uHide2, uHide3;   // fallen buildings (collapse.h): x, z, half sizes; ground in uHideY
uniform vec4 uHideY, uHideA;   // (3.6.10.71 uHideA: each lot's turn)
uniform float uPoseOn;   // 6.9.6 a falling building (crumble.h): aC.x = colour + 16*piece; uPose has where each piece is (its w: it has broken away) and how it is turned
)"
#ifndef FCF_GLES
R"(uniform sampler2D uPose;
vec3 turned(vec4 q, vec3 v){ return v + 2.0*cross(q.xyz, cross(q.xyz, v) + q.w*v); }
void posed(inout vec3 p, inout vec3 n, inout vec3 c, inout float m){ float id = floor(c.x/16.0); c.x -= id*16.0; vec4 a = texelFetch(uPose, ivec2(int(id), 0), 0), q = texelFetch(uPose, ivec2(int(id), 1), 0);
  p = a.xyz + turned(q, p); n = turned(q, n); if(a.w > 0.5 && m > 9.5 && m < 9.999 && fract((m - 9.5)*100.0) > 0.35) m -= 0.003; }   // (a room's wall out in the street is lit as the street is)
)"
#else
R"(void posed(inout vec3 p, inout vec3 n, inout vec3 c, inout float m){}
)"
#endif
R"(uniform float uSkin; uniform vec4 uB0, uB1, uB2, uB3, uB4, uB5, uB6, uB7, uB8, uB9, uB10, uB11, uB12, uB13, uB14, uB15, uB16, uB17, uB18, uB19, uB20, uB21, uB22, uB23, uB24, uB25, uB26, uB27, uB28, uB29;   // (2.9.9.29 skin.h: ten bones, three rows each)
out vec3 vP, vN, vC; out vec2 vUV; out float vMat;
)"
#ifndef FCF_GLES
R"(// a fallen building: whatever stood on its lot (above its ground) is flattened onto the ground; its rubble is drawn apart. 6.9.7 any number of them
// (the user: "It's a bit silly not being able to down buildings all of a sudden"; there had been four, a uniform each): uHideMap, 512 x 512 squares of 4 m,
// has the up to four lots that touch each; uHideTab each lot's place, half sizes, ground and turn. One look, however many are down
uniform sampler2D uHideMap, uHideTab;
void hide(inout vec4 w){
  if(uHideN < 0.5) return; ivec2 c = ivec2(floor(w.xz/4.0)) + 256; if(c.x < 0 || c.y < 0 || c.x > 511 || c.y > 511) return; vec4 k = floor(texelFetch(uHideMap, c, 0)*255.0 + 0.5); if(k.x < 0.5) return; vec3 p = w.xyz;
  for(int i = 0; i < 4; i++){ float q = k[i]; if(q < 0.5) break; vec4 b = texelFetch(uHideTab, ivec2(int(q) - 1, 0), 0), e = texelFetch(uHideTab, ivec2(int(q) - 1, 1), 0); vec2 o = p.xz - b.xy, d = abs(vec2(e.y*o.x - e.z*o.y, e.z*o.x + e.y*o.y)); if(d.x < b.z && d.y < b.w && p.y > e.x + 0.4) w.y = e.x + 0.05; } }
)"
#else
R"(// a fallen building: whatever stood on its lot (above its ground) is flattened onto the ground; its rubble is drawn apart
float hideAt(vec3 p, vec4 b, float gy, float a){ vec2 o = p.xz - b.xy, cs = vec2(cos(a), sin(a)); vec2 d = abs(vec2(cs.x*o.x - cs.y*o.y, cs.y*o.x + cs.x*o.y)); return step(d.x, b.z)*step(d.y, b.w)*step(gy + 0.4, p.y); }
void hide(inout vec4 w){
  float g = w.y; vec3 p = w.xyz;
  float h0 = hideAt(p, uHide0, uHideY.x, uHideA.x)*step(0.5, uHideN), h1 = hideAt(p, uHide1, uHideY.y, uHideA.y)*step(1.5, uHideN);
  float h2 = hideAt(p, uHide2, uHideY.z, uHideA.z)*step(2.5, uHideN), h3 = hideAt(p, uHide3, uHideY.w, uHideA.w)*step(3.5, uHideN);
  g = mix(g, uHideY.x + 0.05, h0); g = mix(g, uHideY.y + 0.05, h1); g = mix(g, uHideY.z + 0.05, h2); g = mix(g, uHideY.w + 0.05, h3);
  w.y = g;
}
)"
#endif
R"(void main(){
  vec3 sP = aP, sN = aN; float sM = aM;   // 2.9.9.29 skinned (skin.h): aM = material + 8*bone0 + 128*bone1 + 0.9*weight1;
  if(uSkin > 0.5){                        //  the bones matched by comparing, not indexing (the 360 has no uniform arrays)
    float q = floor(aM + 0.00001), w = (aM - q)/0.9, b1 = floor(q/128.0), r = q - b1*128.0, b0 = floor(r/8.0); sM = r - b0*8.0;
    vec4 r0 = vec4(0.0), r1 = vec4(0.0), r2 = vec4(0.0); float k;
    k = (1.0 - w)*(1.0 - step(0.5, abs(b0 - 0.0))) + w*(1.0 - step(0.5, abs(b1 - 0.0))); r0 += uB0*k; r1 += uB1*k; r2 += uB2*k;
    k = (1.0 - w)*(1.0 - step(0.5, abs(b0 - 1.0))) + w*(1.0 - step(0.5, abs(b1 - 1.0))); r0 += uB3*k; r1 += uB4*k; r2 += uB5*k;
    k = (1.0 - w)*(1.0 - step(0.5, abs(b0 - 2.0))) + w*(1.0 - step(0.5, abs(b1 - 2.0))); r0 += uB6*k; r1 += uB7*k; r2 += uB8*k;
    k = (1.0 - w)*(1.0 - step(0.5, abs(b0 - 3.0))) + w*(1.0 - step(0.5, abs(b1 - 3.0))); r0 += uB9*k; r1 += uB10*k; r2 += uB11*k;
    k = (1.0 - w)*(1.0 - step(0.5, abs(b0 - 4.0))) + w*(1.0 - step(0.5, abs(b1 - 4.0))); r0 += uB12*k; r1 += uB13*k; r2 += uB14*k;
    k = (1.0 - w)*(1.0 - step(0.5, abs(b0 - 5.0))) + w*(1.0 - step(0.5, abs(b1 - 5.0))); r0 += uB15*k; r1 += uB16*k; r2 += uB17*k;
    k = (1.0 - w)*(1.0 - step(0.5, abs(b0 - 6.0))) + w*(1.0 - step(0.5, abs(b1 - 6.0))); r0 += uB18*k; r1 += uB19*k; r2 += uB20*k;
    k = (1.0 - w)*(1.0 - step(0.5, abs(b0 - 7.0))) + w*(1.0 - step(0.5, abs(b1 - 7.0))); r0 += uB21*k; r1 += uB22*k; r2 += uB23*k;
    k = (1.0 - w)*(1.0 - step(0.5, abs(b0 - 8.0))) + w*(1.0 - step(0.5, abs(b1 - 8.0))); r0 += uB24*k; r1 += uB25*k; r2 += uB26*k;
    k = (1.0 - w)*(1.0 - step(0.5, abs(b0 - 9.0))) + w*(1.0 - step(0.5, abs(b1 - 9.0))); r0 += uB27*k; r1 += uB28*k; r2 += uB29*k;
    vec4 p4 = vec4(aP, 1.0); sP = vec3(dot(r0, p4), dot(r1, p4), dot(r2, p4)); sN = vec3(dot(r0.xyz, aN), dot(r1.xyz, aN), dot(r2.xyz, aN));
  }
  vec3 sC = aC; if(uPoseOn > 0.5) posed(sP, sN, sC, sM);
  vec4 w = uModel*vec4(sP,1.0); hide(w); vP = w.xyz; vN = mat3(uModel)*sN; vC = sC; vUV = aUV; vMat = sM; gl_Position = uVP*w; }
)";

// The sea: swells. Three long waves (70, 41 and 23 m, each at the speed deep water carries it, from three directions)
// lift and drop the surface; aC.x says how much at this vertex (0 at the shore, over a tunnel and far out, 1 in open
// water: world.h seaSurface). uSwell: how big (from the weather); uTide: the whole sea rising and falling, slowly.
// game.cpp seaY() is the same sum, for things that float.
static const char* VS_WATER = R"(#version 330 core
layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec3 aC;
layout(location=3) in vec2 aUV; layout(location=4) in float aM;
uniform mat4 uVP, uModel; uniform float uTime, uSwell, uTide; uniform vec4 uLakeA, uLakeB, uLakeC, uLakeD, uLakeE, uLakeF, uSea0, uSea1, uSea2, uSea3;   // (3.6.10.26 a lake's waves: game.cpp lakeH; 3.6.10.52 the rolls and the sea's zones)
// 3.6.10.52 the sea's kinds (game.cpp seaKind, seaWeights, seaRoll: the same): 0 calm, 1 swell, 2 slow rolls, 3 fast, 4 both
vec3 seaKind(float k){ return vec3(1.0 - min(abs(k - 1.0), 1.0), 1.0 - min(min(abs(k - 2.0), abs(k - 4.0)), 1.0), 1.0 - min(min(abs(k - 3.0), abs(k - 4.0)), 1.0)); }
vec3 seaZone(vec3 kw, vec4 z, vec2 p){ float f = clamp((z.z - length(p - z.xy))/max(0.3*z.z, 1.0), 0.0, 1.0); f = f*f*(3.0 - 2.0*f); return mix(kw, seaKind(z.w), f); }
// 3.6.10.68 (the user: once rolling waves pass over a sandbar or rocks they need to die away). uShN: four shoals, the nearest
// you (xy the middle, zw half its length along it), uShW: their half-widths (x) and how much each shelters (y). The rolls die
// in water shallower than 1.6 m (aC.z: 0 under 30 cm), and behind a shoal, the way they travel, the water is calm: most
// just behind it, the calm spreading a little to the sides and the waves coming back over 250 m. game.cpp lakeShelter the same
uniform vec4 uShN0, uShN1, uShN2, uShN3, uShW0, uShW1, uShW2, uShW3;
float shoalCalm(vec4 n, vec4 w, vec2 p, vec2 u){ vec2 v = vec2(-u.y, u.x), r = p - n.xy; float t = dot(r, u), b = abs(dot(r, v)), hs = abs(dot(n.zw, v)) + w.x;
  float al = smoothstep(-w.x, 0.0, t)*(1.0 - smoothstep(60.0, 250.0, t)), la = 1.0 - smoothstep(hs*0.7, hs + 0.25*max(t, 0.0) + 12.0, b); return 1.0 - max(w.y, 0.0)*al*la; }   // (one return: the 360's compiler takes no other; an empty slot (y 0) leaves the water alone)
float shelter(vec2 p, vec2 k){ vec2 u = k/max(length(k), 1e-5); return shoalCalm(uShN0, uShW0, p, u)*shoalCalm(uShN1, uShW1, p, u)*shoalCalm(uShN2, uShW2, p, u)*shoalCalm(uShN3, uShW3, p, u); }
vec2 seaRoll(float a, float l, float D){ float sl = sin(l), cl = cos(l), s = 0.5 + 0.5*sl, t = 0.5 + 0.5*(0.2675*sl + 0.9636*cl), q = s*s*s*s*s, p = t*t*t*t*t;
  return a*vec2(2.0*q*s - 0.3 + D*0.85*(2.0*p*t - 0.3), 6.0*q*cl + D*0.85*6.0*p*(0.2675*cl - 0.9636*sl)); }

out vec3 vP, vN, vC; out vec2 vUV; out float vMat;
// 2.9.9.16 four swells now, the longest 115 m, and Gerstner: each moves the water round in a circle as well as up and
// down, so the crests come to points and the troughs are broad and flat. aC.y: 1 on the fine sheet, 0 past 800 m
// (there the grid is too coarse for the short ones). game.cpp seaY() is the same height sum (without the sideways part)
void main(){
  vec4 w = uModel*vec4(aP,1.0); float a = uSwell*aC.x, t = uTime, s = aC.y;
  vec2 k0 = vec2(0.0459, -0.0337), k1 = vec2(0.0718, 0.0539), k2 = vec2(-0.0459, 0.1460), k3 = vec2(0.2594, -0.0819);
  float p0 = dot(w.xz, k0) - 0.744*t + 0.6, p1 = dot(w.xz, k1) - 0.938*t, p2 = dot(w.xz, k2) - 1.226*t + 1.7, p3 = dot(w.xz, k3) - 1.637*t + 4.1;
  float a0 = 0.50, a1 = 0.32, a2 = 0.13*s, a3 = 0.05*s;
  vec2 d0 = normalize(k0), d1 = normalize(k1), d2 = normalize(k2), d3 = normalize(k3);
  float q = 0.55;   // how sharp the crests (a steepness: 1 would fold over)
  vec2 sh = -q*a*(d0*(a0*cos(p0)) + d1*(a1*cos(p1)) + d2*(a2*cos(p2)) + d3*(a3*cos(p3)));
  w.xz += sh; w.y += a*(a0*sin(p0) + a1*sin(p1) + a2*sin(p2) + a3*sin(p3)) + uTide;
  vec2 g = a*(k0*(a0*cos(p0)) + k1*(a1*cos(p1)) + k2*(a2*cos(p2)) + k3*(a3*cos(p3)));
  if(abs(uLakeB.x) + abs(uLakeC.x) + uLakeD.x + uLakeE.x > 0.0){ vec2 dl = (w.xz - uLakeA.xy)/max(uLakeA.zw, vec2(1.0)); float q = dot(dl, dl), m = q < 0.5 ? 1.0 : clamp(1.0 - (q - 0.5)/0.5, 0.0, 1.0); m = m*m*(3.0 - 2.0*m);   // (3.6.10.26 the lake's waves)
    if(m > 0.0){ float l0 = dot(w.xz, uLakeB.yz) - uLakeB.w*uTime, l1 = dot(w.xz, uLakeC.yz) - uLakeC.w*uTime + 1.3, l2 = dot(w.xz, uLakeD.yz) - uLakeD.w*uTime, l3 = dot(w.xz, uLakeE.yz) - uLakeE.w*uTime;
      // (3.6.10.52 the sea's kind here: its swell, slow rolls, fast rolls; each roll a sharp crest, flat water behind; game.cpp lakeH the same)
      vec3 kw = seaZone(seaZone(seaZone(seaZone(seaKind(uLakeF.z), uSea0, w.xz), uSea1, w.xz), uSea2, w.xz), uSea3, w.xz);
      vec2 r2 = seaRoll(uLakeD.x, l2, uLakeF.x), r3 = seaRoll(uLakeE.x, l3, uLakeF.y);
      float dk = aC.z; kw *= dk*vec3(shelter(w.xz, uLakeB.yz), shelter(w.xz, uLakeD.yz), shelter(w.xz, uLakeE.yz));   // (3.6.10.68 shallows and the lee of a shoal: calm)
      w.y += m*(kw.x*(uLakeB.x*sin(l0) + uLakeC.x*sin(l1)) + kw.y*r2.x + kw.z*r3.x);
      g += m*(kw.x*(uLakeB.yz*(uLakeB.x*cos(l0)) + uLakeC.yz*(uLakeC.x*cos(l1))) + kw.y*uLakeD.yz*r2.y + kw.z*uLakeE.yz*r3.y); } }
  vP = w.xyz; vN = normalize(vec3(-g.x, 1.0, -g.y)); vC = aC; vUV = aUV; vMat = aM; gl_Position = uVP*w; }
)";

// 3.6.10.24 HIGH on OpenGL 4.x: the cars' bodies tessellated on the graphics card. Each triangle of a car near the camera
// is cut finer the more its surface bends across it (the angle between its corners' normals) and the nearer it is, and
// each new point is pushed out onto the curve the normals describe (Phong tessellation: the point is dropped onto each
// corner's tangent plane and the three are blended). Flat panels stay flat and cost nothing; a rounded wing, roof or
// bonnet loses its facets and its angular outline. An edge's cuts and its points depend only on that edge's two corners,
// so neighbours with shared normals meet without cracks. FS_CAR shades it as it does every car
static const char* VS_CAR_T = R"(#version 330 core
layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec3 aC; layout(location=3) in vec2 aUV; layout(location=4) in float aM;
uniform mat4 uModel;
out vec3 cP, cN, cC; out vec2 cUV; out float cMat;
void main(){ cP = (uModel*vec4(aP,1.0)).xyz; cN = normalize(mat3(uModel)*aN); cC = aC; cUV = aUV; cMat = aM; }
)";
static const char* TCS_CAR = R"(#version 330 core
layout(vertices = 3) out;
in vec3 cP[]; in vec3 cN[]; in vec3 cC[]; in vec2 cUV[]; in float cMat[];
out vec3 eP[]; out vec3 eN[]; out vec3 eC[]; out vec2 eUV[]; out float eMat[];
uniform vec3 uCamPos; uniform float uTessK;
float cuts(int a, int b){ float d = distance(uCamPos, 0.5*(cP[a] + cP[b])), bend = 1.0 - dot(cN[a], cN[b]);
  return clamp(1.0 + bend*26.0*uTessK*clamp(14.0/max(d, 1.0), 0.0, 1.0)*step(0.02, distance(cP[a], cP[b])), 1.0, 6.0); }   // (a 30 degree bend, close up: about 4 cuts; nothing under 2 cm long)
void main(){
  eP[gl_InvocationID] = cP[gl_InvocationID]; eN[gl_InvocationID] = cN[gl_InvocationID]; eC[gl_InvocationID] = cC[gl_InvocationID]; eUV[gl_InvocationID] = cUV[gl_InvocationID]; eMat[gl_InvocationID] = cMat[gl_InvocationID];
  if(gl_InvocationID == 0){
    float e0 = cuts(1, 2), e1 = cuts(2, 0), e2 = cuts(0, 1);
    gl_TessLevelOuter[0] = e0; gl_TessLevelOuter[1] = e1; gl_TessLevelOuter[2] = e2; gl_TessLevelInner[0] = max(e0, max(e1, e2)); }
}
)";
static const char* TES_CAR = R"(#version 330 core
layout(triangles, fractional_odd_spacing, ccw) in;
in vec3 eP[]; in vec3 eN[]; in vec3 eC[]; in vec2 eUV[]; in float eMat[];
uniform mat4 uVP; uniform float uTessK;
out vec3 vP, vN, vC; out vec2 vUV; out float vMat;
void main(){
  vec3 b = gl_TessCoord; vec3 p = b.x*eP[0] + b.y*eP[1] + b.z*eP[2];
  vec3 q = b.x*(p - dot(p - eP[0], eN[0])*eN[0]) + b.y*(p - dot(p - eP[1], eN[1])*eN[1]) + b.z*(p - dot(p - eP[2], eN[2])*eN[2]);
  vec3 w = mix(p, q, 0.62*clamp(uTessK, 0.0, 1.0));
  vP = w; vN = normalize(b.x*eN[0] + b.y*eN[1] + b.z*eN[2]); vC = b.x*eC[0] + b.y*eC[1] + b.z*eC[2]; vUV = b.x*eUV[0] + b.y*eUV[1] + b.z*eUV[2];
  vMat = eMat[0];   // (a triangle is of one material)
  gl_Position = uVP*vec4(w, 1.0);
}
)";

// 3.6.10.3 HIGH on OpenGL 4.x: the sea tessellated near the camera and its ripples simulated (watersim.h). VS_WATER_T hands
// the sheet's corners on; TCS_WATER cuts each triangle finer the nearer it is (an edge's cuts depend only on that edge,
// so neighbours meet without cracks); TES_WATER moves each new point by the swell, exactly as VS_WATER does (keep the
// two and game.cpp seaY() the same), plus the ripples' height inside their window
static const char* VS_WATER_T = R"(#version 330 core
layout(location=0) in vec3 aP; layout(location=2) in vec3 aC; layout(location=3) in vec2 aUV; layout(location=4) in float aM;
uniform mat4 uModel;
out vec3 cP, cC; out vec2 cUV; out float cMat;
void main(){ cP = (uModel*vec4(aP,1.0)).xyz; cC = aC; cUV = aUV; cMat = aM; }
)";
static const char* TCS_WATER = R"(#version 330 core
layout(vertices = 3) out;
in vec3 cP[]; in vec3 cC[]; in vec2 cUV[]; in float cMat[];
out vec3 eP[]; out vec3 eC[]; out vec2 eUV[]; out float eMat[];
uniform vec3 uCamPos;
float cuts(vec3 a, vec3 b){ float d = distance(uCamPos, 0.5*(a+b)); return clamp(distance(a, b)*28.0/max(d, 1.0), 1.0, 24.0); }   // (a piece about d/28 long: 0.35 m at 10 m, the mesh's own size past 300 m or so)
void main(){
  eP[gl_InvocationID] = cP[gl_InvocationID]; eC[gl_InvocationID] = cC[gl_InvocationID]; eUV[gl_InvocationID] = cUV[gl_InvocationID]; eMat[gl_InvocationID] = cMat[gl_InvocationID];
  if(gl_InvocationID == 0){
    float e0 = cuts(cP[1], cP[2]), e1 = cuts(cP[2], cP[0]), e2 = cuts(cP[0], cP[1]);
    gl_TessLevelOuter[0] = e0; gl_TessLevelOuter[1] = e1; gl_TessLevelOuter[2] = e2; gl_TessLevelInner[0] = max(e0, max(e1, e2)); }
}
)";
static const char* TES_WATER = R"(#version 330 core
layout(triangles, fractional_odd_spacing, ccw) in;
in vec3 eP[]; in vec3 eC[]; in vec2 eUV[]; in float eMat[];
uniform mat4 uVP; uniform float uTime, uSwell, uTide; uniform sampler2D uSim; uniform vec4 uSimWin, uLakeA, uLakeB, uLakeC, uLakeD, uLakeE, uLakeF, uSea0, uSea1, uSea2, uSea3;   // uSimWin: the window's corner x z, its size, a cell
out vec3 vP, vN, vC; out vec2 vUV; out float vMat;
// 3.6.10.52 the sea's kinds (game.cpp seaKind, seaWeights, seaRoll: the same): 0 calm, 1 swell, 2 slow rolls, 3 fast, 4 both
vec3 seaKind(float k){ return vec3(1.0 - min(abs(k - 1.0), 1.0), 1.0 - min(min(abs(k - 2.0), abs(k - 4.0)), 1.0), 1.0 - min(min(abs(k - 3.0), abs(k - 4.0)), 1.0)); }
vec3 seaZone(vec3 kw, vec4 z, vec2 p){ float f = clamp((z.z - length(p - z.xy))/max(0.3*z.z, 1.0), 0.0, 1.0); f = f*f*(3.0 - 2.0*f); return mix(kw, seaKind(z.w), f); }
// 3.6.10.68 (the user: once rolling waves pass over a sandbar or rocks they need to die away). uShN: four shoals, the nearest
// you (xy the middle, zw half its length along it), uShW: their half-widths (x) and how much each shelters (y). The rolls die
// in water shallower than 1.6 m (aC.z: 0 under 30 cm), and behind a shoal, the way they travel, the water is calm: most
// just behind it, the calm spreading a little to the sides and the waves coming back over 250 m. game.cpp lakeShelter the same
uniform vec4 uShN0, uShN1, uShN2, uShN3, uShW0, uShW1, uShW2, uShW3;
float shoalCalm(vec4 n, vec4 w, vec2 p, vec2 u){ vec2 v = vec2(-u.y, u.x), r = p - n.xy; float t = dot(r, u), b = abs(dot(r, v)), hs = abs(dot(n.zw, v)) + w.x;
  float al = smoothstep(-w.x, 0.0, t)*(1.0 - smoothstep(60.0, 250.0, t)), la = 1.0 - smoothstep(hs*0.7, hs + 0.25*max(t, 0.0) + 12.0, b); return 1.0 - max(w.y, 0.0)*al*la; }   // (one return: the 360's compiler takes no other; an empty slot (y 0) leaves the water alone)
float shelter(vec2 p, vec2 k){ vec2 u = k/max(length(k), 1e-5); return shoalCalm(uShN0, uShW0, p, u)*shoalCalm(uShN1, uShW1, p, u)*shoalCalm(uShN2, uShW2, p, u)*shoalCalm(uShN3, uShW3, p, u); }
vec2 seaRoll(float a, float l, float D){ float sl = sin(l), cl = cos(l), s = 0.5 + 0.5*sl, t = 0.5 + 0.5*(0.2675*sl + 0.9636*cl), q = s*s*s*s*s, p = t*t*t*t*t;
  return a*vec2(2.0*q*s - 0.3 + D*0.85*(2.0*p*t - 0.3), 6.0*q*cl + D*0.85*6.0*p*(0.2675*cl - 0.9636*sl)); }
// 3.6.10.34 a boat's wake (game.cpp wake::): its points newest first (x, z, ring radius, height; 0: none) and the stern
uniform vec4 uWk0, uWk1, uWk2, uWk3, uWk4, uWk5, uWk6, uWk7, uWk8, uWk9, uWk10, uWk11, uWk12, uWk13, uWk14, uWk15, uWk16, uWk17, uWk18, uWk19, uWk20, uWk21, uWk22, uWk23, uWk24, uWk25, uWk26, uWk27, uWk28, uWk29, uWk30, uWk31, uWkHead;
// one point: its ring's slope (xy) and height (z) added to o, and the churned trail from the one before it (w)
void wk1(vec4 s, vec2 p, inout vec4 o, inout vec2 prev){
  vec2 dv = p - s.xy; float d = length(dv) + 0.001, w = 0.5 + 0.08*s.z, u = (d - s.z)/w, v = u + 1.4, eu = exp(-u*u), ev = exp(-v*v);
  o.xy += dv/d*(s.w*(-2.0*u*eu + 0.9*v*ev)/w); o.z += s.w*(eu - 0.45*ev);
  vec2 sg = s.xy - prev, q = p - prev - sg*clamp(dot(p - prev, sg)/max(dot(sg, sg), 1e-4), 0.0, 1.0); float wf = 0.4 + 0.12*s.z;
  vec2 fw = prev - s.xy; float fl = length(fw), cs = fl > 0.01 ? dot(dv/d, fw/fl) : 0.33, vv = exp(-(cs - 0.33)*(cs - 0.33)*8.0);   // (vv: on the V, where the rings pile up: 70 degrees off the way it went)
  o.w = max(o.w, s.w*exp(-dot(q, q)/(wf*wf))*clamp(1.0 - s.z*0.055, 0.0, 1.0) + s.w*eu*vv*clamp(1.0 - s.z*0.08, 0.0, 1.0)*0.7);   // (the trail, and white on the V's young crests)
  if(s.w > 0.0) prev = s.xy; }
vec4 wk(vec2 p){ vec4 o = vec4(0.0); vec2 prev = uWkHead.z > 0.0 ? uWkHead.xy : uWk0.xy;
  if(uWk0.w <= 0.0) return o;
  wk1(uWk0, p, o, prev); wk1(uWk1, p, o, prev); wk1(uWk2, p, o, prev); wk1(uWk3, p, o, prev); wk1(uWk4, p, o, prev); wk1(uWk5, p, o, prev); wk1(uWk6, p, o, prev); wk1(uWk7, p, o, prev);
  wk1(uWk8, p, o, prev); wk1(uWk9, p, o, prev); wk1(uWk10, p, o, prev); wk1(uWk11, p, o, prev); wk1(uWk12, p, o, prev); wk1(uWk13, p, o, prev); wk1(uWk14, p, o, prev); wk1(uWk15, p, o, prev);
  wk1(uWk16, p, o, prev); wk1(uWk17, p, o, prev); wk1(uWk18, p, o, prev); wk1(uWk19, p, o, prev); wk1(uWk20, p, o, prev); wk1(uWk21, p, o, prev); wk1(uWk22, p, o, prev); wk1(uWk23, p, o, prev);
  wk1(uWk24, p, o, prev); wk1(uWk25, p, o, prev); wk1(uWk26, p, o, prev); wk1(uWk27, p, o, prev); wk1(uWk28, p, o, prev); wk1(uWk29, p, o, prev); wk1(uWk30, p, o, prev); wk1(uWk31, p, o, prev);
  return o; }
void main(){
  vec3 b = gl_TessCoord;
  vec3 wp = b.x*eP[0] + b.y*eP[1] + b.z*eP[2]; vec3 aC = b.x*eC[0] + b.y*eC[1] + b.z*eC[2];
  vec4 w = vec4(wp, 1.0); float a = uSwell*aC.x, t = uTime, s = aC.y;
  vec2 k0 = vec2(0.0459, -0.0337), k1 = vec2(0.0718, 0.0539), k2 = vec2(-0.0459, 0.1460), k3 = vec2(0.2594, -0.0819);
  float p0 = dot(w.xz, k0) - 0.744*t + 0.6, p1 = dot(w.xz, k1) - 0.938*t, p2 = dot(w.xz, k2) - 1.226*t + 1.7, p3 = dot(w.xz, k3) - 1.637*t + 4.1;
  float a0 = 0.50, a1 = 0.32, a2 = 0.13*s, a3 = 0.05*s;
  vec2 d0 = normalize(k0), d1 = normalize(k1), d2 = normalize(k2), d3 = normalize(k3);
  float q = 0.55;
  vec2 sh = -q*a*(d0*(a0*cos(p0)) + d1*(a1*cos(p1)) + d2*(a2*cos(p2)) + d3*(a3*cos(p3)));
  vec2 still = w.xz;   // (where the ripples are looked up: the water's place before the swell pushes it sideways)
  w.xz += sh; w.y += a*(a0*sin(p0) + a1*sin(p1) + a2*sin(p2) + a3*sin(p3)) + uTide;
  vec2 g = a*(k0*(a0*cos(p0)) + k1*(a1*cos(p1)) + k2*(a2*cos(p2)) + k3*(a3*cos(p3)));
  if(abs(uLakeB.x) + abs(uLakeC.x) + uLakeD.x + uLakeE.x > 0.0){ vec2 dl = (w.xz - uLakeA.xy)/max(uLakeA.zw, vec2(1.0)); float q = dot(dl, dl), m = q < 0.5 ? 1.0 : clamp(1.0 - (q - 0.5)/0.5, 0.0, 1.0); m = m*m*(3.0 - 2.0*m);   // (3.6.10.26 the lake's waves)
    if(m > 0.0){ float l0 = dot(w.xz, uLakeB.yz) - uLakeB.w*uTime, l1 = dot(w.xz, uLakeC.yz) - uLakeC.w*uTime + 1.3, l2 = dot(w.xz, uLakeD.yz) - uLakeD.w*uTime, l3 = dot(w.xz, uLakeE.yz) - uLakeE.w*uTime;
      // (3.6.10.52 the sea's kind here: its swell, slow rolls, fast rolls; each roll a sharp crest, flat water behind; game.cpp lakeH the same)
      vec3 kw = seaZone(seaZone(seaZone(seaZone(seaKind(uLakeF.z), uSea0, w.xz), uSea1, w.xz), uSea2, w.xz), uSea3, w.xz);
      vec2 r2 = seaRoll(uLakeD.x, l2, uLakeF.x), r3 = seaRoll(uLakeE.x, l3, uLakeF.y);
      float dk = aC.z; kw *= dk*vec3(shelter(w.xz, uLakeB.yz), shelter(w.xz, uLakeD.yz), shelter(w.xz, uLakeE.yz));   // (3.6.10.68 shallows and the lee of a shoal: calm)
      w.y += m*(kw.x*(uLakeB.x*sin(l0) + uLakeC.x*sin(l1)) + kw.y*r2.x + kw.z*r3.x);
      g += m*(kw.x*(uLakeB.yz*(uLakeB.x*cos(l0)) + uLakeC.yz*(uLakeC.x*cos(l1))) + kw.y*uLakeD.yz*r2.y + kw.z*uLakeE.yz*r3.y); } }
  if(uSimWin.z > 0.0){ vec2 suv = (still - uSimWin.xy)/uSimWin.z; float ed = min(min(suv.x, 1.0-suv.x), min(suv.y, 1.0-suv.y));   // (3.6.10.65 only with the simulated ripples: without them (a phone, the web) the window was 0, the
    if(ed > 0.0) w.y += texture(uSim, suv).r*smoothstep(0.0, 0.06, ed); }                                                       // divide by it infinite, and a phone's GPU, not bound to IEEE there, put blocks of height on the sea)
  w.y += wk(w.xz).z;   // (3.6.10.34 a boat's wake)
  vP = w.xyz; vN = normalize(vec3(-g.x, 1.0, -g.y)); vC = aC; vUV = b.x*eUV[0] + b.y*eUV[1] + b.z*eUV[2]; vMat = b.x*eMat[0] + b.y*eMat[1] + b.z*eMat[2];
  gl_Position = uVP*w; }
)";
// the ripples' simulation (watersim.h): one step of the wave equation. uPrev, uCur: the last two steps, each read
// where this cell's water was then (uShiftPrev, uShiftCur: how far the window has moved since, in cells)
static const char* CS_WATER = R"(#version 330 core
layout(local_size_x = 8, local_size_y = 8) in;
layout(r32f, binding = 0) uniform readonly image2D uPrev;
layout(r32f, binding = 1) uniform readonly image2D uCur;
layout(r32f, binding = 2) uniform writeonly image2D uNext;
uniform sampler2D uHeight; uniform ivec2 uShiftCur, uShiftPrev; uniform vec4 uWin; uniform vec4 uHit[8]; uniform float uK, uDamp, uTide;
float cur(ivec2 c){ ivec2 n = imageSize(uCur); return (c.x < 0 || c.y < 0 || c.x >= n.x || c.y >= n.y) ? 0.0 : imageLoad(uCur, c).r; }
float prv(ivec2 c){ ivec2 n = imageSize(uPrev); return (c.x < 0 || c.y < 0 || c.x >= n.x || c.y >= n.y) ? 0.0 : imageLoad(uPrev, c).r; }
void main(){
  ivec2 c = ivec2(gl_GlobalInvocationID.xy), n = imageSize(uNext); if(c.x >= n.x || c.y >= n.y) return;
  vec2 w = uWin.xy + (vec2(c) + 0.5)*uWin.z;
  vec2 huv = (w + 768.0)/1536.0; float th = (huv.x < 0.0 || huv.x > 1.0 || huv.y < 0.0 || huv.y > 1.0) ? -30.0 : textureLod(uHeight, huv, 0.0).r;
  float h = 0.0;
  if(th < uTide - 0.03){   // water: land stays 0, so ripples turn back at the shore
    ivec2 o = c + uShiftCur; float c0 = cur(o);
    float lap = cur(o + ivec2(1,0)) + cur(o - ivec2(1,0)) + cur(o + ivec2(0,1)) + cur(o - ivec2(0,1)) - 4.0*c0;
    h = (2.0*c0 - prv(c + uShiftPrev) + uK*lap)*uDamp;
    for(int i = 0; i < 8; i++) if(uHit[i].w != 0.0){ float d = length(w - uHit[i].xy)/uHit[i].z; if(d < 1.0){ float f = 1.0 - d*d; h -= uHit[i].w*f*f; } }
    float e = float(min(min(c.x, n.x - 1 - c.x), min(c.y, n.y - 1 - c.y)));
    h *= mix(0.90, 1.0, smoothstep(0.0, 20.0, e));   // (the window's edges soak the ripples up)
    h = clamp(h, -1.5, 1.5);
  }
  imageStore(uNext, c, vec4(h, 0.0, 0.0, 0.0));
}
)";

// Grass: the mesh shader, plus the wind and the fade. aUV.x: how far up its blade this corner is (the root stays put,
// the tip moves most); aUV.y: a number of the blade's own; aN: the corner's offset from its tuft's root. Gusts roll
// across the field (the slow wave), each blade flutters in them. uGrassFade: tufts grow from nothing between x and y
// metres from the camera and shrink back into the ground between z and w (so no square of grass is seen arriving).
// uGrassEnd: between these distances a blade takes the colour of the ground under it, so the last of the grass cannot
// be told from the bare hillside beyond
static const char* VS_GRASS = R"(#version 330 core
layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec3 aC;
layout(location=3) in vec2 aUV; layout(location=4) in float aM;
uniform mat4 uVP, uModel; uniform float uTime; uniform vec3 uCamPos; uniform vec4 uGrassFade; uniform vec2 uGrassEnd;
uniform sampler2D uHeight;   // 3.7.1 the land's heights (world.h htex, unit 2): the slope the tuft grows on
out vec3 vP, vN, vC; out vec2 vUV; out float vMat;
// 3.7.1 (the user: the grass lit more than the rest of the scene) the blades were lit as if they lay flat facing the sky: on a
// slope turned from the sun, or in a dip, the ground darkened and the grass did not. Now they take the ground's own normal,
// and a blade's lower part is shaded by the tuft round it
float hAt(vec2 p){ return textureLod(uHeight, clamp((p + 768.0)/1536.0, 0.0, 1.0), 0.0).r; }
void main(){
  vec3 root = aP - aN; float d = length(root.xz - uCamPos.xz);
  float sc = smoothstep(uGrassFade.x, uGrassFade.y, d)*(1.0 - smoothstep(uGrassFade.z, uGrassFade.w, d));
  float gust = 0.55 + 0.45*sin(uTime*0.9 + aP.x*0.07 + aP.z*0.05), k = aUV.x*aUV.x;
  vec3 p = root + aN*sc + (vec3(sin(uTime*2.3 + aP.x*0.6 + aUV.y), 0.0, cos(uTime*1.9 + aP.z*0.6 + aUV.y*1.7))*(0.07*gust*k) + vec3(0.16*gust*k, -0.03*gust*k, 0.07*gust*k))*sc;
  vec4 w = uModel*vec4(p,1.0); vP = w.xyz; const float e = 3.0; vN = normalize(vec3(hAt(root.xz - vec2(e, 0.0)) - hAt(root.xz + vec2(e, 0.0)), 2.0*e, hAt(root.xz - vec2(0.0, e)) - hAt(root.xz + vec2(0.0, e))));
  float far = smoothstep(uGrassEnd.x, uGrassEnd.y, d); vC = mix(aC*(0.92 + 0.16*gust*aUV.x)*mix(0.72, 1.0, aUV.x), aC/mix(0.78, 1.4, aUV.x), far); vUV = vec2(0.0); vMat = aM; gl_Position = uVP*w; }
)";

// 6.8 the PC's grass (game/meadow.h): a patch of blades stood on the ground it is drawn over. aP: where in the patch (xy, 0..1) and how far up the
// blade (z); aN: which edge (x), its own two numbers (yz); aC three more; aM 0 a blade, 1 a flower, 2 a seed head, aUV its head's corner.
// Lit with the ground's normal, so a whole slope is one colour with the light running over it; dark at the root, bright at the tip
#define FCF_LUSH "vec3 lush(vec3 c){ float k = smoothstep(-0.03, 0.07, c.g - max(c.b, c.r*0.9))*smoothstep(0.08, 0.16, c.g - c.b); return mix(c, vec3(c.r*1.02 + 0.015, c.g*1.32 + 0.03, c.b*0.62), k); }\n"
static const char* VS_MEADOW = "#version 330 core\n" FCF_LUSH R"(
layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec3 aC;
layout(location=3) in vec2 aUV; layout(location=4) in float aM;
uniform mat4 uVP; uniform float uTime; uniform vec3 uCamPos; uniform vec4 uGrassFade, uTile; uniform vec2 uBlade, uTall;
uniform sampler2D uHeight, uMow, uTread;
out vec3 vP, vN, vC; out vec2 vUV; out float vMat;
float hAt(vec2 p){ return textureLod(uHeight, ((clamp(p, -767.0, 767.0) + 768.0)/3.0 + 0.5)/513.0, 0.0).r; }
float h1(vec2 p){ return fract(sin(dot(p, vec2(127.1, 311.7)))*43758.5453); }
float wav(vec2 p){ vec2 i = floor(p), f = fract(p); f = f*f*(3.0 - 2.0*f); return mix(mix(h1(i), h1(i + vec2(1.0, 0.0)), f.x), mix(h1(i + vec2(0.0, 1.0)), h1(i + vec2(1.0, 1.0)), f.x), f.y); }
void main(){
  vec2 rp = uTile.xy + aP.xy*uTile.z; float d = length(rp - uCamPos.xz), t = aP.z; vec4 g = textureLod(uMow, rp/uTile.w, 0.0);   // (uTile.w: 256 m the map near you, 1024 the coarse one past it)
  float there = smoothstep(0.03, 0.10, g.r), tall = g.r*uTall.x, inn = smoothstep(uGrassFade.x, uGrassFade.y, d), out_ = 1.0 - smoothstep(uGrassFade.z, uGrassFade.w, d);
  float sc = there*clamp((inn*1.15 - 1.0 + aC.x)/0.15, 0.0, 1.0)*clamp((out_*1.15 - aC.x)/0.15, 0.0, 1.0);   // (one distance's blades go one by one as the next's come, each growing or sinking: nothing is seen to change)
  float y0 = hAt(rp);
  float kind = aM; if(kind > 0.5) sc *= step(aC.z, kind > 1.5 ? g.b*0.8*smoothstep(0.3, 0.6, tall) : g.b)*smoothstep(0.0, 0.25, 1.26/(1.0 + d*d/2200.0) - aC.y);   // (6.9.5 fewer the further off, each growing as you come, and bigger below: a field of them has no edge)
  float H = tall*(0.55 + 0.75*aC.y*(0.6 + 0.4*aN.z))*sc; if(kind > 0.5) H = tall*(kind > 1.5 ? 1.35 : 1.02 + 0.15*aN.z)*sc;
  // the wind: slow swells across the field, seen as light running over it; each blade shivers in them
  vec2 wd = normalize(vec2(0.86, 0.51)); float gust = wav(rp*0.055 - wd*uTime*0.42)*0.65 + wav(rp*0.16 - wd*uTime*0.95)*0.35; gust = smoothstep(0.25, 0.85, gust)*uTall.y;
  float a = aN.y*6.2832; vec2 dir = vec2(sin(a), cos(a)); vec2 bend = dir*(0.16 + 0.34*aN.z) + wd*(0.10 + 0.75*gust) + dir.yx*0.07*sin(uTime*(3.0 + 2.0*aN.z) + aN.z*40.0 + rp.x)*(0.4 + gust);
  vec4 tr = textureLod(uTread, rp/128.0, 0.0); vec2 td = tr.xy*2.0 - 1.0; float lie = tr.z*(1.0 - smoothstep(50.0, 60.0, d)); bend = mix(bend, td*1.05 + bend*0.25, lie);
  if(kind > 0.5) bend *= 0.55; float L = length(bend); float up = mix(sqrt(max(1.0 - min(L*L*0.62, 0.92), 0.02)), 0.16, lie);
  vec3 root = vec3(rp.x, y0 - 0.03, rp.y), p = root + vec3(bend.x, 0.0, bend.y)*(H*t*t) + vec3(0.0, H*t*mix(1.0, up, t), 0.0);
  vec2 toC = normalize(uCamPos.xz - rp + vec2(1e-4)), side = normalize(vec2(dir.y, -dir.x)*sign(dir.y*toC.y + dir.x*toC.x + 1e-5) + vec2(toC.y, -toC.x)*0.9);   // (turned a little to face you: no blade is seen edge on)
  float w = uBlade.x*(kind > 0.5 ? 0.55 : 0.7 + 0.6*aN.z)*sqrt(clamp(H/0.45, 0.15, 1.6))*(1.0 - 0.35*t); float lens = smoothstep(0.15, 2.6, length(p - uCamPos)); p.xz += side*aN.x*w*lens*step(0.0001, sc);   // (none in the lens: a blade there thins to nothing and stands as tall as ever; till 6.9.5 it sank, a hollow that followed the camera)
  const float e = 3.0; vec3 N = normalize(vec3(hAt(rp - vec2(e, 0.0)) - hAt(rp + vec2(e, 0.0)), 2.0*e, hAt(rp - vec2(0.0, e)) - hAt(rp + vec2(0.0, e))));
  vec3 base = lush(mix(vec3(0.20, 0.36, 0.12), vec3(0.42, 0.40, 0.18), g.g)); base = mix(base, base*vec3(1.16, 1.10, 0.8), g.a) ; float far = smoothstep(55.0, 112.0, d);
  float hue = aC.z - 0.5; vec3 tip = base*vec3(1.42, 1.34, 1.10)*(1.0 + 0.30*hue) + vec3(0.05, 0.04, 0.0) + base*vec3(0.55, 0.50, 0.35)*gust*smoothstep(0.3, 1.0, t), low = base*vec3(0.40, 0.52, 0.55);
  vec3 c = mix(low, tip, smoothstep(0.0, 0.95, t)); c = mix(c, c*0.8, lie*0.5); c = mix(c, base*(0.86 + 0.28*t), far); float part = 2.0;
  if(kind > 0.5 && abs(aUV.x) + abs(aUV.y) > 0.0005){   // the head: a flower turned up to the sky and a little to you, or a spindle of seeds
    vec2 r2 = vec2(toC.y, -toC.x); vec3 X = vec3(r2.x, 0.0, r2.y);
    if(kind > 1.5){ p += (X*aUV.x*0.015*lens + vec3(bend.x*0.5, 1.0, bend.y*0.5)*(aUV.y*0.10 + 0.08))*step(0.0001, sc); c = mix(vec3(0.62, 0.30, 0.13), vec3(0.78, 0.50, 0.24), 0.5 + 0.5*aUV.y)*(0.85 + 0.3*aN.z); }
    else { vec3 Y = normalize(vec3(toC.x*-0.45, 0.75, toC.y*-0.45)); float s = (0.026 + 0.018*aN.z)*(1.0 + min(d, 160.0)/60.0)*min(sc, 1.0)*lens; p += (X*aUV.x + Y*aUV.y)*s; float q = h1(floor(rp/9.0)) + 0.35*(aN.y - 0.5); vec3 fc = q < 0.38 ? vec3(0.95, 0.95, 0.90) : q < 0.62 ? vec3(0.35, 0.50, 0.98) : q < 0.85 ? vec3(1.0, 0.83, 0.16) : vec3(0.95, 0.42, 0.55); c = length(aUV) < 0.01 ? vec3(0.98, 0.72, 0.10) : fc; } part = 1.0; }
  vP = p; vN = normalize(N + vec3(side.x, 0.0, side.y)*aN.x*0.16*(1.0 - far)); vC = c; vUV = vec2(part, mix(mix(t, 1.0, step(part, 1.5)), 0.72, far)); vMat = 3.0; gl_Position = sc > 0.0001 ? uVP*vec4(p, 1.0) : vec4(0.0, 0.0, -2.0, 1.0); }
)";

// 6.4 the PC's trees (engine/trees.h): the mesh shader and the wind. aUV.x: how far it moves this corner, aUV.y a number of the
// leaf's own; aM 3 a leaf, 3.02 bark. The whole tree leans and rocks in the gusts, each leaf flutters in them
static const char* VS_TREE = R"(#version 330 core
layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec3 aC;
layout(location=3) in vec2 aUV; layout(location=4) in float aM;
uniform mat4 uVP, uModel; uniform float uTime, uWind; uniform vec3 uTint;
out vec3 vP, vN, vC; out vec2 vUV; out float vMat;
void main(){
  vec4 w = uModel*vec4(aP, 1.0); float leaf = 1.0 - step(3.01, aM), k = aUV.x*aUV.x;
  float gust = 0.5 + 0.35*sin(uTime*0.7 - w.x*0.045 - w.z*0.03) + 0.15*sin(uTime*1.9 - w.x*0.11);
  w.xz += vec2(0.9, 0.45)*(uWind*k*(0.16*gust + 0.05*sin(uTime*1.6 + w.x*0.35 + w.z*0.27)));
  w.xyz += vec3(sin(uTime*5.1 + aUV.y*3.0 + w.x), sin(uTime*4.3 + aUV.y*5.0), cos(uTime*4.7 + aUV.y*4.0 + w.z))*(0.022*leaf*uWind*aUV.x*(0.4 + gust));
  vP = w.xyz; vN = mat3(uModel)*aN; vC = aC*mix(vec3(1.0), uTint, leaf); vUV = vec2(leaf, 0.0); vMat = 3.0; gl_Position = uVP*w; }
)";

static const char* VS_SKY = R"(#version 330 core
out vec2 vNdc;
void main(){ vec2 p = vec2((gl_VertexID<<1)&2, gl_VertexID&2)*2.0-1.0; vNdc = p; gl_Position = vec4(p,1.0,1.0); }
)";

static const char* VS_PART = R"(#version 330 core
layout(location=0) in vec3 aP; layout(location=1) in vec2 aUV; layout(location=2) in vec4 aC; layout(location=3) in vec2 aMisc;
uniform mat4 uVP;
out vec3 vP; out vec2 vUV; out vec4 vC; out vec2 vMisc;
void main(){ vP = aP; vUV = aUV; vC = aC; vMisc = aMisc; gl_Position = uVP*vec4(aP,1.0); }
)";

static const char* VS_UI = R"(#version 330 core
layout(location=0) in vec2 aP; layout(location=1) in vec2 aUV; layout(location=2) in vec4 aC;
uniform vec2 uScr; out vec2 vUV; out vec4 vC;
void main(){ vUV = aUV; vC = aC; gl_Position = vec4(aP.x/uScr.x*2.0-1.0, 1.0-aP.y/uScr.y*2.0, 0.0, 1.0); }
)";

// shared by every lit fragment shader: sky model, fog, shadows, tonemapping
// 3.5 the HIGH tier's shader code (FCF_HIGH in GLSL): built in where HIGH can be picked (not the 360, phones or the web)
// 5.3.2 not left out of the Vulkan build on Android: its shaders are the desktop ones (vk_shaders.h, keyed by their text)
// 5.8.5 (the user: "5.8.4 has shader missing android") base.h defines FCF_MOBILE on Android, so that took the code out of
// the Vulkan build anyway: every key differed from vk_shaders.h. FCF_MOBILE leaves it out only where there's no Vulkan
#if defined(FCF_GFX_XSDK) || (defined(FCF_MOBILE) && !defined(FCF_GFX_VK)) || defined(__EMSCRIPTEN__) || (defined(__ANDROID__) && !defined(FCF_GFX_VK))
#define FCF_GLSL_HIGH ""
#else
#define FCF_GLSL_HIGH "#define FCF_HIGH 1\n"
#endif
// 3.6.10.73 ray-traced lighting (rt.h, docs/RT.md; built with -DFCF_RT). When uRtShadows is set, shadow() reads the traced
// sun visibility instead of the shadow map and leaves the traced ambient occlusion in gAO for ambient(). Units
// RT_UNIT_VIS (8: r sun, g occlusion) and RT_UNIT_POS (4: the traced surfaces' positions); uRtScr: this pass's size.
#ifdef FCF_RT
/* (as plain strings, line by line: a raw string across lines inside #define is an error to older g++, even in a skipped #ifdef) */
#define FCF_GLSL_RT \
"uniform int uRtShadows; uniform sampler2D uRtVis, uRtPos; uniform vec2 uRtScr;\n" \
"uniform float uRtLoose;   // 3.7.1 metres more to match by: the grass (not traced itself) takes the ground's light round it\n" \
"uniform int uRtLights; uniform sampler2D uRtLit;   // 3.7 the lamps' neon's and headlights' light traced, and the bounce: headlights() returns it\n" \
"vec3 gLit = vec3(0.0); bool gLitOk = false;\n" \
"float gSrc = 0.0;   // 3.7.1 --rtview 3: where this pixel's sunlight came from (1 traced, 2 the near shadow map, 3 the far one)\n" \
"uniform int uRtView;   // --rtview: 1 shows the sun's visibility, 2 the ambient occlusion\n" \
"// the (perhaps half-size) visibility brought to this pixel: the four nearest texels, each weighted by how near the surface it\n" \
"// traced is to this one, so a car's edge does not pick up the road's light. False if none is near\n" \
"bool shadowRt(vec3 wp, out vec2 va){\n" \
"  vec2 sz = vec2(textureSize(uRtVis, 0)), p = gl_FragCoord.xy/uRtScr*sz - 0.5, b = floor(p), f = p - b;\n" \
"  // (3.7.4 the user: a band across the road that moved down it as you looked up. Far off, seen edge on, one pixel spans\n" \
"  // metres of road, so the trace's texels round it missed by more than the tolerance and it fell back to the shadow map,\n" \
"  // in a band at the distance where that began. The tolerance now grows with the ground a pixel (of the trace) covers)\n" \
"  float tol = 0.06 + 0.004*length(wp - uCamPos) + uRtLoose + 1.5*length(fwidth(wp))*max(1.0, uRtScr.y/sz.y), ws = 0.0; va = vec2(0.0);\n" \
"  for(int i=0;i<4;i++){\n" \
"    ivec2 o = ivec2(i & 1, i >> 1), q = clamp(ivec2(b) + o, ivec2(0), ivec2(sz) - 1);\n" \
"    vec4 gp = texelFetch(uRtPos, q, 0); vec3 d = gp.xyz - wp;\n" \
"    float w = gp.w*((o.x == 1 ? f.x : 1.0 - f.x)*(o.y == 1 ? f.y : 1.0 - f.y) + 0.002)*exp(-dot(d, d)/(tol*tol));\n" \
"    va += texelFetch(uRtVis, q, 0).rg*w; ws += w; gLit += texelFetch(uRtLit, q, 0).rgb*w;\n" \
"  }\n" \
"  if(ws < 1e-4) return false;\n" \
"  va /= ws; gLit /= ws; gLitOk = uRtLights != 0; return true;\n" \
"}\n" \
"\n"
#define FCF_GLSL_RT_LIGHTS "  if(gLitOk) return gLit;\n"   /* (3.7: shadow() has already been called, and fetched it) */
#define FCF_GLSL_RT_SHADOW "  if(uRtShadows != 0){ vec2 va; if(shadowRt(wp, va)){ gAO = mix(0.35, 1.0, va.y); gSun = va.x; gSrc = 1.0; return va.x; } }\n"
#define FCF_GLSL_RT_SRC_NEAR "gSrc = 2.0;"
#define FCF_GLSL_RT_TRACED "(gSrc > 0.5 && gSrc < 1.5)"
#define FCF_GLSL_RT_LITOK "gLitOk"
#define FCF_GLSL_RT_SRC_FAR "gSrc = 3.0;"
#define FCF_GLSL_RT_VIEW "  if(uRtView > 0){ float v = uRtView == 1 ? gSun : (gAO - 0.35)/0.65; c = v < 0.0 ? vec3(0.5, 0.0, 0.5) : vec3(v)*1.6;\n" \
"    if(uRtView == 3) c = (gSrc > 2.5 ? vec3(0.1, 0.2, 1.0) : gSrc > 1.5 ? vec3(1.0, 0.15, 0.1) : gSrc > 0.5 ? vec3(0.1, 1.0, 0.2) : vec3(0.5, 0.0, 0.5))*(0.35 + 0.65*max(gSun, 0.0)); }\n"   /* (3.7.1 3: green traced, red the near shadow map, blue the far one; darker where shadowed) */   /* (magenta: no shadow() call: the sky, decals) */
#else
#define FCF_GLSL_RT ""
#define FCF_GLSL_RT_LIGHTS ""
#define FCF_GLSL_RT_SHADOW ""
#define FCF_GLSL_RT_VIEW ""
#define FCF_GLSL_RT_SRC_NEAR ""
#define FCF_GLSL_RT_SRC_FAR ""
#define FCF_GLSL_RT_TRACED "false"
#define FCF_GLSL_RT_LITOK "false"
#endif
static const char* FS_COMMON = "#version 330 core\n" FCF_GLSL_HIGH R"(
uniform vec3 uSunDir, uSunCol, uSkyTop, uSkyHor, uCamPos;
uniform float uTime, uFogDen, uHDR, uNight, uHeadOn, uWet, uRain, uOvercast, uFogNoise, uBoltI, uUseEnv, uBright, uSpace; uniform vec3 uHeadPos, uHeadDir, uBoltDir, uEnvPos;
uniform samplerCube uEnv;   // reflection cubemap around the player's car (not bound while it is being rendered)
uniform sampler2DShadow uShadow; uniform mat4 uLightVP;
#ifdef FCF_PERF_NOISE
uniform sampler2D uNoise;
#endif
out vec4 oCol;
float hash(vec2 p){ return fract(sin(dot(p, vec2(127.1,311.7)))*43758.5453); }
float vnoise(vec2 p){ vec2 i = floor(p), f = fract(p); f = f*f*(3.0-2.0*f);
#ifdef FCF_PERF_NOISE
  return texture(uNoise, (i + f + 0.5)/256.0).r;
#else
  return mix(mix(hash(i),hash(i+vec2(1,0)),f.x), mix(hash(i+vec2(0,1)),hash(i+vec2(1,1)),f.x), f.y);
#endif
}
float fbm(vec2 p){ float a = 0.5, s = 0.0; for(int i=0;i<4;i++){ s += a*vnoise(p); p = p*2.03+7.1; a *= 0.5; } return s; }
// Space (the secret track): black all round, three layers of stars of different sizes and colours, a faint band of
// nebula across the sky, and the sun as a hard white disc
vec3 spaceSky(vec3 d){
  vec3 c = vec3(0.003, 0.004, 0.010);
  float band = exp(-pow(dot(d, normalize(vec3(0.25, 0.9, 0.35)))*2.6, 2.0));
  vec2 bp = vec2(d.x*2.1 + d.y*1.3, d.z*2.1 - d.y*0.7);
  c += mix(vec3(0.10,0.025,0.16), vec3(0.015,0.07,0.15), fbm(bp*1.7 + 4.0))*band*smoothstep(0.35, 0.8, fbm(bp*2.3))*0.9;
  for(int L=0; L<3; L++){
    float sc = 55.0 + 65.0*float(L); vec3 q = d*sc, id = floor(q), f = fract(q) - 0.5;
    float h = hash(id.xy + id.z*17.31 + float(L)*3.7);
    if(h > 0.955){
      vec3 o = vec3(hash(id.yz + 1.3), hash(id.zx + 2.1), hash(id.xy + 5.7)) - 0.5; float r = length(f - o*0.6);
      float b = smoothstep(0.13, 0.0, r)*(0.5 + 3.5*pow(hash(id.zy + 9.1), 8.0))*(0.85 + 0.15*sin(uTime*2.3 + h*60.0));
      c += mix(vec3(1.0,0.82,0.65), vec3(0.65,0.78,1.0), hash(id.xz + 4.2))*b;
    }
  }
  float sd = max(dot(d, uSunDir), 0.0);
  return c + uSunCol*(pow(sd, 2500.0)*60.0 + pow(sd, 200.0)*0.5 + pow(sd, 12.0)*0.03);
}
vec3 skyColor(vec3 d){
  if(uSpace > 0.5) return spaceSky(d);
  float h = clamp(d.y, 0.0, 1.0);
  vec3 c = mix(uSkyHor, uSkyTop, pow(h, 0.55));
  float sd = max(dot(d, uSunDir), 0.0);
  c += uSunCol*(pow(sd,1800.0)*40.0 + pow(sd,90.0)*0.35 + pow(sd,8.0)*0.10)*(1.0-0.92*uOvercast);
  if(d.y > 0.0){
    vec2 cp = d.xz/(d.y+0.14)*1.4 + vec2(uTime*0.006, uTime*0.002);
    float cn = fbm(cp), ov = uOvercast;
    float cl = smoothstep(0.50-0.36*ov, 0.80-0.32*ov, cn)*smoothstep(0.0, 0.10, d.y);
    vec3 cc = mix(uSkyHor, vec3(1.0), 0.55*(1.0-0.75*ov)) + uSunCol*0.18*pow(sd, 3.0)*(1.0-ov);
    cc *= 1.0 - ov*(0.25 + 0.55*smoothstep(0.35, 0.75, fbm(cp*2.1+9.0)));     // heavy, uneven cloud bases
    if(uBoltI > 0.01 && d.y > 0.02){                                          // a jagged bolt on the horizon, lighting the cloud around it
      vec2 bd = normalize(uBoltDir.xz), dh = normalize(d.xz + vec2(1e-5));
      float ang = dh.x*bd.y - dh.y*bd.x, along = dot(dh, bd);
      float jag = (vnoise(vec2(d.y*24.0, uBoltDir.y*57.0))-0.5)*0.11 + (vnoise(vec2(d.y*95.0, uBoltDir.y*31.0))-0.5)*0.03;
      float w = abs(ang - jag), top = 1.0 - smoothstep(0.38, 0.55, d.y);
      c += vec3(0.75,0.82,1.0)*(exp(-w*1100.0)*16.0*top + exp(-w*14.0)*0.9)*step(0.0, along)*uBoltI;
      cc += vec3(0.6,0.66,0.85)*exp(-w*6.0)*step(0.0, along)*uBoltI*1.5;
    }
    if(uNight > 0.5){ vec2 sp = d.xz/(d.y+0.25)*90.0; vec2 f = fract(sp)-0.5; float st = step(0.975, hash(floor(sp)))*smoothstep(0.22, 0.0, length(f)); c += vec3(0.8,0.85,1.0)*st*(1.0-cl)*1.5*(1.0-uOvercast); cc *= 0.5; }
    c = mix(c, cc, cl*mix(0.85, 0.98, uOvercast));
  }
  return c;
}
float gAO = 1.0, gSun = -1.0;   // (3.6.10.73 the traced occlusion, set by shadow(); and the sun's visibility, for --rtview)
// 4.0 indoors (the user: interiors lit properly). The rooms near the camera (scene.h: up to 8 shop rooms, each its middle on
// the floor, its half width and depth, its floor and ceiling heights, the way along and in) and the lamps in them (up to
// 8: where, how far they reach, their colour). gIn: how far inside one this point is (0 out, 1 in), set by shadow() for
// ambient(): inside, the sky's light comes only through the windows and the room's lamps light it. The 360 has none
float gRoom = 0.0, gFar = 0.0;   // 6.9.2 (the user: "when i get about 50m away, all of a sudden the lights go dark") gRoom: this surface is an inside one, however far off (FS_WORLD: 1 a shop's, 2 a building's rooms); gFar: how far off, 0 by you to 1: by then a room is lit by its average, not its own few lamps
float gIn = 0.0, gDark = 0.0, gDay = 0.0, gEdge = 0.0, gPane = 1.0; vec3 gWP = vec3(0.0);   // (6.2 gDay: inside a tower, whose rooms are lit through real windows; gEdge: metres to its nearest outside wall)
#ifdef FCF_GLAPI
uniform vec4 uDarkT[16]; uniform int uDarkN;   // (6.9.2 the dark rooms within 250 m: x z, half size, height)
uniform vec4 uZoneA[8], uZoneB[8], uZoneC[8], uILP[8], uILC[8]; uniform int uZones, uILights; uniform float uCamIn; uniform float uRtBounce;   // (4.2 1: the ray tracer brings the bounce; ambient() then leaves out its own stand-in for it)
float indoorK(vec3 p){
  float k = 0.0; gDay = 0.0; gDark = 0.0; gPane = 1.0;
  for(int i = 0; i < 8; i++){ if(i >= uZones) break;
    vec3 d = p - uZoneA[i].xyz; float lx = dot(d.xz, uZoneC[i].xy), lz = dot(d.xz, uZoneC[i].zw);
    float e = max(abs(lx) - uZoneA[i].w, abs(lz) - uZoneB[i].x);
    float v = step(uZoneB[i].y - 0.3, p.y)*step(p.y, uZoneB[i].z + 0.3);
    float w = smoothstep(0.3, 0.05, e)*v*(1.0 - fract(uZoneB[i].w)*2.5); if(w > k){   // (6.5 a room about to be let go: faded out)
      gDay = uZoneB[i].w > 0.5 && uZoneB[i].w < 1.5 ? 1.0 : 0.0; gDark = uZoneB[i].w > 1.5 ? 1.0 : 0.0; gEdge = max(-e, 0.0); gPane = 1.0;
      if(gDay > 0.5){   // (6.2 the sun comes in at a tower's windows and not through its ceilings, which are thinner than the far map's texels: on its way to the sun, this point must be past the outside wall before it is above the window heads)
        vec2 l = vec2(lx, lz), s = vec2(dot(uSunDir.xz, uZoneC[i].xy), dot(uSunDir.xz, uZoneC[i].zw)), h = vec2(uZoneA[i].w, uZoneB[i].x);
        vec2 t = (h - l*sign(s))/max(abs(s), vec2(1e-4)); float out1 = max(min(t.x, t.y), 0.0), y0 = mod(p.y - uZoneB[i].y + 0.05, 4.0);   // (world.h TW_F)
        gPane = 1.0 - smoothstep(3.2, 3.36, y0 + uSunDir.y*out1); } } k = max(k, w); }   // (4.4 a room's own walls fully inside it: half in, the sun striped them)
  return k;
}
vec3 indoorLight(vec3 p, vec3 n){
  vec3 s = vec3(0.0);
  for(int i = 0; i < 8; i++){ if(i >= uILights) break;
    vec3 L = uILP[i].xyz - p; float d = length(L); float a = clamp(1.0 - d/uILP[i].w, 0.0, 1.0); a *= a; if(gDay > 0.5 && (L.y < -0.3 || L.y > 3.9)) a = 0.0;   // (6.2 not through a tower's floors)
   
    s += uILC[i].rgb*a*(0.35 + 0.65*max(dot(n, L/max(d, 1e-3)), 0.0)); }
  if(gRoom > 0.5) s = mix(s, vec3(1.0, 0.88, 0.70)*(gDay > 0.5 ? 0.62 : 0.80)*(0.80 + 0.20*abs(n.y)), gFar);   // (6.9.2 what a room's lamps come to on the whole)
  return s;
}
vec3 indoorAmb(vec3 a, vec3 n);
// 4.5.1 the cars near the camera (scene.h pickCarFeet: x y z yaw): how far p is under one, 0..1, soft round its edge
uniform vec4 uCarFoot[8]; uniform int uCarFeet;
float carUnder(vec3 p){
  float k = 0.0;
  for(int i = 0; i < 8; i++){ if(i >= uCarFeet) break;
    vec4 c = uCarFoot[i]; vec2 d = p.xz - c.xz; float cy = cos(c.w), sy = sin(c.w);
    float lx = d.x*cy - d.y*sy, lz = d.x*sy + d.y*cy;
    float e = max(abs(lx) - 0.95, abs(lz) - 2.2);
    k = max(k, smoothstep(0.55, -0.15, e)*step(abs(p.y - c.y), 2.0)); }
  return k;
}
// 4.5.2 (the user: "the car looks off the ground with a small shadow in the underneath centre") a soft contact shadow round
// each car's footprint: the ground under and just round a car gets little of the sky or the sun
float carContact(vec3 p){
  float k = 0.0;
  for(int i = 0; i < 8; i++){ if(i >= uCarFeet) break;
    vec4 c = uCarFoot[i]; vec2 d = p.xz - c.xz; float cy = cos(c.w), sy = sin(c.w);
    float lx = d.x*cy - d.y*sy, lz = d.x*sy + d.y*cy;
    float e = max(abs(lx) - 0.9, abs(lz) - 2.1);
    k = max(k, smoothstep(0.75, -0.35, e)*(1.0 - smoothstep(0.35, 0.9, abs(p.y - c.y)))); }
  return k;
}
// 4.4 the rooms' light probes (scene.h bakeProbes): four to a room, six directions each; rgb the lamps' light bounced off
// the room, a how much sky it sees through the front. Between the four by where p is, each read by which way n faces
#ifdef FCF_HIGH
uniform vec4 uProbe[192]; uniform float uProbesOn;
vec4 cubeAt(int b, vec3 n){ vec3 q = n*n;
  return q.x*(n.x > 0.0 ? uProbe[b] : uProbe[b+1]) + q.y*(n.y > 0.0 ? uProbe[b+2] : uProbe[b+3]) + q.z*(n.z > 0.0 ? uProbe[b+4] : uProbe[b+5]); }
vec4 probeAt(vec3 p, vec3 n){
  for(int i = 0; i < 8; i++){ if(i >= uZones) break;
    vec3 d = p - uZoneA[i].xyz; float lx = dot(d.xz, uZoneC[i].xy), lz = dot(d.xz, uZoneC[i].zw);
    if(abs(lx) > uZoneA[i].w + 0.25 || abs(lz) > uZoneB[i].x + 0.25 || p.y < uZoneB[i].y - 0.3 || p.y > uZoneB[i].z + 0.3) continue;
    float fx = clamp(lx/max(uZoneA[i].w, 0.1)*0.5 + 0.5, 0.0, 1.0), fz = clamp(lz/max(uZoneB[i].x, 0.1)*0.5 + 0.5, 0.0, 1.0);   // (the probes sit at a quarter and three quarters across and deep)
    fx = clamp(fx*2.0 - 0.5, 0.0, 1.0); fz = clamp(fz*2.0 - 0.5, 0.0, 1.0);
    // the cube's six directions are the world's: turn n into them as the bake did (x, y, z of the world)
    int b = i*24;
    return mix(mix(cubeAt(b, n), cubeAt(b + 6, n), fx), mix(cubeAt(b + 12, n), cubeAt(b + 18, n), fx), fz); }
  return vec4(0.0);
}
#endif
#endif
vec3 ambient(vec3 n){
  vec3 fill = vec3(0.05,0.045,0.04);   // (the light bounced up off the ground, guessed)
#ifdef FCF_GLAPI
  fill *= 1.0 - uRtBounce;   // (4.2 traced instead: on High, added on top of this, it lifted every shadow and the picture went flat)
#endif
  vec3 a = mix(uSkyHor*0.55 + fill, uSkyTop*0.6 + uSkyHor*0.35, n.y*0.5+0.5)*gAO;
#ifdef FCF_GLAPI
  if(gIn > 0.0) a = indoorAmb(a, n);   // (4.0 indoors: after the ray tracer's part, which says whether the sky is traced)
#endif
  return a;
}
)" FCF_GLSL_RT R"(
#ifdef FCF_HIGH
// 3.7.1 the far shadow map (game.cpp FCF_FAR_SHADOW): coarse, 840 m across, for where the near one does not reach
uniform sampler2DShadow uShadowFar; uniform mat4 uLightVPFar; uniform int uFarOn;
float shadowFar(vec3 wp, vec3 n){
  if(uFarOn == 0) return 1.0;
  vec4 lp = uLightVPFar*vec4(wp + n*0.7, 1.0); vec3 s = lp.xyz/lp.w*0.5+0.5;
  if(s.x<0.0||s.x>1.0||s.y<0.0||s.y>1.0||s.z>1.0) return 1.0;
  float r = 0.0; vec2 t = vec2(1.0/2048.0);
  for(int x=-1;x<=1;x++) for(int y=-1;y<=1;y++) r += texture(uShadowFar, vec3(s.xy + vec2(x,y)*t, s.z-0.0016));
  return mix(1.0, r/9.0, 1.0-smoothstep(0.40, 0.5, max(abs(s.x-0.5), abs(s.y-0.5))));
}
#ifdef FCF_GLAPI
#define FCF_FAR(wp, n) (gIn > 0.1 && gDay < 0.5 ? 1.0 : shadowFar(wp, n))   // (4.4 indoors the coarse map only shades the walls in stripes: the near one, or the room's own dark, does)
#else
#define FCF_FAR(wp, n) shadowFar(wp, n)
#endif
#else
#define FCF_FAR(wp, n) 1.0
#endif
#ifdef FCF_GLAPI
vec3 indoorAmb(vec3 a, vec3 n){   // (inside: the sky only through the windows, traced or a share of it; the room's lamps)
  if(gDay > 0.5){   // 6.2 (the user: "it sould mainly be lit from the light outside with slight enhancement by the internal lighting") a tower: the day comes in at its windows, strongest by them, thrown about by pale walls; the sun itself through the openings (shadow()). Its lamps add a little by day, and are the light at night
    float by = 0.55 + 0.45*exp(-gEdge/4.0), lampK = clamp(0.16 + 0.84*uNight + 0.25*uOvercast, 0.0, 1.0);
    if(!)" FCF_GLSL_RT_TRACED R"() a *= by*0.85;
    vec3 sky = uSkyHor*0.5 + uSkyTop*0.3; sky = mix(sky, vec3(dot(sky, vec3(0.3, 0.55, 0.15))), 0.45);
    a = mix(a, vec3(dot(a, vec3(0.3, 0.55, 0.15))), 0.35) + sky*0.36*by*(1.0 - 0.5*uRtBounce) + uSunCol*0.10*by*(0.7 + 0.3*max(-n.y, 0.0));
    return a + lampK*(vec3(1.0, 0.92, 0.78)*0.13*(0.75 + 0.25*n.y) + 0.45*indoorLight(gWP, n));
  }
  if(!)" FCF_GLSL_RT_TRACED R"() a *= mix(1.0, 0.22, gIn);   // (4.1 a share of the sky, less of it: rooms read lamp-lit, not sky-blue)
  a = mix(a, vec3(dot(a, vec3(0.3, 0.55, 0.15))), 0.5*gIn);
#ifdef FCF_HIGH
  if(uProbesOn > 0.5){ vec4 pr = probeAt(gWP, n); a += gIn*(1.0 - uRtBounce)*mix(pr.rgb*0.6 + pr.a*uSkyHor*0.35, vec3(0.10, 0.09, 0.07) + uSkyHor*0.10, gRoom > 0.5 ? gFar : 0.0); }   // (4.4 the bounce, from the probes: the ray tracer's on High)
#endif
  return a + gIn*indoorLight(gWP, n);
}
#endif
float shadow(vec3 wp, vec3 n){
#ifdef FCF_GLAPI
  gWP = wp; gIn = uZones > 0 ? indoorK(wp + n*0.22) : 0.0;
  if(gRoom > 0.5){   // 6.9.2 only the eight rooms nearest you are known one by one. The rest were lit as dark corners of the street; now as rooms, the same as those are by the time they are let go
    gFar = smoothstep(8.0, 26.0, length(wp - uCamPos)); float kn = gIn; if(kn < 0.5){ gDay = gRoom > 1.5 ? 1.0 : 0.0; gDark = 0.0; for(int i = 0; i < 16; i++){ if(i >= uDarkN) break; if(max(abs(wp.x - uDarkT[i].x), abs(wp.z - uDarkT[i].y)) < uDarkT[i].z && abs(wp.y - uDarkT[i].w) < 60.0) gDark = 1.0; } }
    gPane *= smoothstep(0.5, 1.0, kn)*(1.0 - gFar); gEdge = mix(gEdge, 2.4, max(gFar, 1.0 - kn)); gFar = max(gFar, 1.0 - kn); gIn = 1.0; }   // (6.2 from just off the surface: a building's outside wall is outdoors, however near the room. The user: "dark buildings dont need to be black on the outside")
 
  if(gIn > 0.5 && gDay < 0.5){ gSun = 0.0; return 0.0; }   // (4.4 well inside a room: no sun, and not the ray tracer's speckled guess at it; the probes and lamps light it)
#endif
)" FCF_GLSL_RT_SHADOW R"(
  vec4 lp = uLightVP*vec4(wp + n*0.12, 1.0); vec3 s = lp.xyz/lp.w*0.5+0.5;
  if(s.x<0.0||s.x>1.0||s.y<0.0||s.y>1.0||s.z>1.0){ )" FCF_GLSL_RT_SRC_FAR R"( gSun = FCF_FAR(wp, n)*gPane; return gSun; }   // (3.7.1 past the near map: the far one)
  float r = 0.0; vec2 t = vec2(1.0/2048.0);
  // (3.7.5 the user, on a phone: a dark band across the road ahead. Phones and the 360 draw the ground in 96 m cells, coarser
  // past 120 m (scene.h FCF_XENOS_LOD_NEAR), but the shadow map is drawn from the finest ground; where the coarse ground lay
  // below the fine, the fine shadowed it, up to the map's edge at about 130 m. Past 100 m the bias takes a coarse cell's
  // error, about 2.3 m)
  float lodB = 0.0026*smoothstep(100.0, 125.0, length(wp - uCamPos));
  for(int x=-1;x<=1;x++) for(int y=-1;y<=1;y++) r += texture(uShadow, vec3(s.xy + vec2(x,y)*t, s.z - 0.0012 - lodB));
  float edge = 1.0-smoothstep(0.30, 0.5, max(abs(s.x-0.5), abs(s.y-0.5)));   // (3.7.1 a wider hand-over, 0.30 from 0.42: the far map's softer shadow blends in)
  )" FCF_GLSL_RT_SRC_NEAR R"( gSun = mix(FCF_FAR(wp, n), r/9.0, edge)*gPane; return gSun;
}
// the fog's optical depth to d along rd, from the eye: thickest at the ground where you are (uFogBase) and thinning upwards (half
// as thick every 17 m), so roofs and hills stand out of it (3.5 HIGH; 3.6.10.66 every platform: a phone and the web had fog by
// distance alone, the same over a hilltop as down a street)
uniform float uFogBase;
float fogDepth(vec3 rd, float d, float bank){
  const float H = 25.0;
  float y0 = clamp(uCamPos.y - uFogBase, -40.0, 600.0), x = clamp(rd.y*d/H, -(y0 + 40.0)/H, 60.0);   // (Pub Dick's BG: from the plane, a ray down stops 40 m under the fog's base, not 300 m)
  float F = abs(x) > 1e-3 ? (1.0 - exp(-x))/x : 1.0 - 0.5*x;
  return d*uFogDen*bank*1.25*exp(-y0/H)*F;
}
#ifdef FCF_HIGH
// 3.5 HIGH: fog that lies in the streets and light in it. uVol is 1 when this frame drew the sun's shadow map.
// The fog is thickest at the ground (uFogBase, where you are) and thins upwards (half as thick every 17 m), so roofs
// and the hills stand out of it. Along each pixel's line of sight the air is walked in 14 steps (starting at a
// different fraction of a step on neighbouring pixels, so the steps don't show as bands): where the sun reaches a
// step, that air glows towards you, mostly when you look towards the sun; where a building's shadow falls it doesn't.
// That is what makes shafts of light between buildings. At night the headlights' cone lights the air the same way.
uniform float uVol, uVolPass;   // (3.6.10.66 uVolPass: the volumetric pass (FS_VOLFOG) lights the air this frame, so the surfaces don't)
float ign(vec2 p){ return fract(52.9829189*fract(dot(p, vec2(0.06711056, 0.00583715)))); }
float sunVis(vec3 p){
  vec4 lp = uLightVP*vec4(p, 1.0); vec3 s = lp.xyz/lp.w*0.5+0.5;
  if(s.x<0.0||s.x>1.0||s.y<0.0||s.y>1.0||s.z>1.0) return 1.0;
  return texture(uShadow, vec3(s.xy, s.z-0.002));
}
// 3.6 HIGH at night: the city's street lamps (a 49 x 49 grid, every other crossing; uLamps holds 1 and the ground's
// height where there is one) and the four nearest other cars' headlights light whatever is near them, and the fog
const vec3 LAMPC = vec3(0.85, 0.92, 1.0);
uniform sampler2D uLamps; uniform float uLampA; uniform vec4 uCarL[4]; uniform vec3 uCarLD[4];
ivec2 lampCell(vec2 xz){ return ivec2(floor((xz - uLampA)/27.0 + 0.5)); }
vec4 lampAt(ivec2 c){   // the lamp's head (xyz) and whether there is one (w)
  if(c.x < 0 || c.y < 0 || c.x > 48 || c.y > 48) return vec4(0.0);
  vec4 t = texelFetch(uLamps, c, 0);
  return vec4(uLampA + 27.0*float(c.x) - 0.45, t.g + 5.05, uLampA + 27.0*float(c.y) - 0.45, t.r);
}
float lampGlow(vec3 L, float d2){ return smoothstep(0.05, 0.55, L.y*inversesqrt(d2))/(d2 + 4.0); }   // (it shines down)
float carBeam(int k, vec3 p){   // other car k's headlights at p (a soft cone ahead of it)
  vec3 L = p - uCarL[k].xyz; float d = length(L);
  return uCarL[k].w*smoothstep(0.80, 0.97, dot(L/max(d, 0.01), uCarLD[k]))*22.0/(1.0 + 0.012*d*d);
}
vec3 nightLights(vec3 p, vec3 n){
  vec3 r = vec3(0.0); ivec2 c = lampCell(p.xz);
  for(int j = -1; j <= 1; j++) for(int i = -1; i <= 1; i++){
    vec4 l = lampAt(c + ivec2(i, j)); if(l.w < 0.5) continue;
    vec3 L = l.xyz - p; float d2 = max(dot(L, L), 1e-3);
    r += LAMPC*(90.0*lampGlow(L, d2)*max(dot(n, L*inversesqrt(d2)), 0.0));
  }
  for(int k = 0; k < 4; k++) if(uCarL[k].w > 0.5) r += vec3(1.0, 0.93, 0.78)*carBeam(k, p)*max(dot(n, normalize(uCarL[k].xyz - p)), 0.15);
  return r;
}
// 3.6 HIGH: the lights' reflections on wet ground at night: long streaks (a rough wet surface spreads a light's
// reflection up and down the view far more than across it). R: the reflected view; V: towards the eye
vec3 wetGlints(vec3 p, vec3 R, vec3 V, float pud){
  vec3 side = normalize(cross(V, vec3(0.0, 1.0, 0.0)) + vec3(1e-4)), r = vec3(0.0);
  float k1 = mix(900.0, 5000.0, pud), k2 = mix(14.0, 60.0, pud);
  ivec2 c = lampCell(p.xz);
  for(int j = -1; j <= 1; j++) for(int i = -1; i <= 1; i++){
    vec4 l = lampAt(c + ivec2(i, j)); if(l.w < 0.5) continue;
    vec3 Ld = l.xyz - p; float d2 = dot(Ld, Ld); vec3 e = R - Ld*inversesqrt(d2); float lat = dot(e, side), ver = length(e - side*lat);
    r += LAMPC*(9.0*exp(-lat*lat*k1 - ver*ver*k2)/(1.0 + d2*0.004));
  }
  for(int k = 0; k < 4; k++) if(uCarL[k].w > 0.5){   // the other cars' headlights, where they point your way
    vec3 Ld = uCarL[k].xyz - p; float d2 = dot(Ld, Ld); vec3 Ln = Ld*inversesqrt(d2); vec3 e = R - Ln; float lat = dot(e, side), ver = length(e - side*lat);
    r += vec3(1.0, 0.93, 0.78)*(14.0*smoothstep(0.3, 0.9, dot(-Ln, uCarLD[k]))*exp(-lat*lat*k1 - ver*ver*k2)/(1.0 + d2*0.004));
  }
  return r;
}
// 3.6 HIGH: ambient occlusion. uAO is a map of the world from above (2 m a texel), blurred: r, how much of the
// ground round a point is under a building; g, that building's foot height (times r). Near a wall, and most in a
// corner, the sky's light is cut, for the ground and for the foot of the walls, fading out 3 to 4 m up
uniform sampler2D uAO;
float aoAt(vec3 p){
  vec4 t = texture(uAO, (p.xz + 768.0)/1536.0);
  return 1.0 - 0.95*t.r*exp(-max(p.y - t.g/max(t.r, 1e-3), 0.0)/4.0);
}
vec3 fogLight(vec3 rd, float d){
  const int N = 14; float L = min(d, 150.0), dt = L/float(N), t = dt*ign(gl_FragCoord.xy);
  float cs = dot(rd, uSunDir), g = 0.70, ph = (1.0 - g*g)/(12.566*pow(1.0 + g*g - 2.0*g*cs, 1.5));
  float haze = (0.0012 + uFogDen*(1.5 + 5.0*uFogNoise))*(1.0 - uSpace)*(1.0 - 0.7*uOvercast);
  float head = uNight*uHeadOn;
  vec3 acc = vec3(0.0);
  for(int i = 0; i < N; i++){
    vec3 p = uCamPos + rd*t; float w = exp(-haze*t)*dt*haze;
    acc += uSunCol*(ph*sunVis(p)*w);
    if(uNight > 0.5){   // (3.6 the nearest street lamp's cone, and the other cars' beams)
      vec4 l = lampAt(lampCell(p.xz)); vec3 L = l.xyz - p;
      acc += LAMPC*(l.w*90.0*lampGlow(L, max(dot(L, L), 1e-3))*w*1.5);
      for(int k = 0; k < 4; k++) acc += vec3(1.0, 0.93, 0.78)*(carBeam(k, p)*0.9/22.0*w*4.0);
    }
    if(head > 0.0){
      vec3 Lh = p - uHeadPos; float dh = length(Lh);
      acc += vec3(1.0, 0.93, 0.78)*(head*smoothstep(0.80, 0.97, dot(Lh/max(dh, 0.01), uHeadDir))*0.9/(1.0 + 0.012*dh*dh)*w*4.0);
    }
    t += dt;
  }
  return acc;
}
#endif
vec3 applyFog(vec3 c, vec3 wp){
  c *= mix(1.0, 0.012, gDark*gIn);   // 6.2 (the user: "have some buildings dark inside for BR so that you need the IR goggles to find the loot") the power is cut: what is in there is all but black, glowing or not
  float d = length(wp-uCamPos);
  float bank = uFogNoise > 0.0 ? 1.0 + uFogNoise*(fbm(wp.xz*0.011 + vec2(uTime*0.035, uTime*0.02)) - 0.45)*1.5 : 1.0;
  vec3 fc = uSkyHor + uSunCol*0.12*pow(max(dot(normalize(wp-uCamPos),uSunDir),0.0), 6.0);
#ifdef FCF_HIGH
  if(uVol > 0.5){ vec3 rd = (wp-uCamPos)/max(d, 1e-3); float fin = 1.0;
#ifdef FCF_GLAPI
    fin = 1.0 - max(0.9*uCamIn, gIn*(gRoom > 0.5 ? 1.0 - smoothstep(10.0, 60.0, d) : 1.0));   // (4.0 as below)
#endif
    return mix(c, fc, (1.0-exp(-fogDepth(rd, d, bank)))*fin) + (uVolPass > 0.5 ? vec3(0.0) : fogLight(rd, d)*fin); }
#endif
  float f = 1.0-exp(-fogDepth((wp-uCamPos)/max(d, 1e-3), d, bank));   // (3.6.10.66 by height too)
#ifdef FCF_GLAPI
  f *= 1.0 - max(0.9*uCamIn, gIn*(gRoom > 0.5 ? 1.0 - smoothstep(10.0, 60.0, d) : 1.0));   // (4.0 indoors, or looking out from inside: hardly any of the outside's fog)
#endif
  return mix(c, fc, f);
}
float aoHigh(vec3 p){   // (3.6 ambient occlusion on HIGH; 1 elsewhere)
#ifdef FCF_HIGH
  if(uVol > 0.5) return aoAt(p);
#endif
  return 1.0;
}
float highOn(){
#ifdef FCF_HIGH
  return uVol;
#else
  return 0.0;
#endif
}
vec3 tonemap(vec3 c){ c *= 0.64*(uBright > 0.01 ? uBright : 1.0); c = (c*(2.51*c+0.03))/(c*(2.43*c+0.59)+0.14); return pow(clamp(c,0.0,1.0), vec3(1.0/2.2)); }
float roadGrain(vec2 p){ return vnoise(p*6.4) + 0.5*vnoise(p*15.0); }
// one raindrop ring per cell, expanding and fading; returns the surface slope it makes
vec2 ripple(vec2 p, float sc, float seed){
  vec2 q = p*sc, id = floor(q), f = fract(q) - 0.5;
  float h1 = hash(id + seed), h2 = hash(id + seed + 17.3);
  vec2 d = f - (vec2(h1, h2) - 0.5)*0.5; float r = length(d), t = fract(uTime*(0.8 + 0.7*h2) + h1), rr = t*0.42;
  float ring = sin((r - rr)*52.0)*(1.0 - smoothstep(0.0, 0.07, abs(r - rr)))*(1.0 - t);
  return r > 0.001 ? d/r*ring : vec2(0.0);
}
// player's headlights (night tracks): a soft cone ahead of the car
vec3 headlights(vec3 wp, vec3 n){
)" FCF_GLSL_RT_LIGHTS R"(
  vec3 L = wp - uHeadPos; float d = length(L); L /= max(d, 0.001);
  float cone = smoothstep(0.78, 0.97, dot(L, uHeadDir));
  vec3 r = vec3(1.0,0.93,0.78)*uNight*uHeadOn*cone*max(dot(n,-L), 0.15)*22.0/(1.0+0.012*d*d);
#ifdef FCF_HIGH
  if(uVol > 0.5 && uNight > 0.5) r += nightLights(wp, n);   // (3.6)
#endif
  return r;
}
float gHeat = 0.0;   // (5.8.1 a material's own difference from uTemp, set by its shader: FS_WORLD's earth cooler, tarmac warmer, lamps hot)
uniform float uHeatOut, uTemp;   // 5.8.1 while a heat view is on (kit::heatOut): a solid surface's temperature (0 cold to 1 hot, set per thing drawn) written into the alpha,
// 0.9 to 0.99 (the scene's alpha is read by nothing else; blended passes leave it as it was, gfx::keepAlpha)
void finish(vec3 c, float a){
  if(uHeatOut > 0.5 && a > 0.995) a = 0.9 + 0.09*clamp(uTemp + gHeat, 0.0, 1.0);
#ifdef FCF_GLAPI
  c *= 1.0 + 0.35*min(uCamIn, 1.0);   // (4.0 the eye, indoors: opened up to the room's light; the windows glare, as they do)
  if(uCamIn > 1.5 && uCamIn < 2.5) c = vec3(gIn, length(indoorLight(gWP, vec3(0.0,1.0,0.0)))*0.3, 0.0);   // (FCF_DEBUG_INDOOR=2: inside red, the lamps' light green)
#endif
)" FCF_GLSL_RT_VIEW R"(
  if(uHDR > 0.5) oCol = vec4(c, a); else oCol = vec4(tonemap(c), a); }
)";

static const char* FS_SKY = R"(
in vec2 vNdc; uniform vec3 uCamR, uCamU, uCamF; uniform vec2 uTan;
void main(){ vec3 d = normalize(uCamF + uCamR*vNdc.x*uTan.x + uCamU*vNdc.y*uTan.y);
  vec3 c = skyColor(d); if(d.y<0.0 && uSpace < 0.5) c = mix(c, uSkyHor*0.8, smoothstep(0.0,0.25,-d.y));
#ifdef FCF_HIGH
  if(uVol > 0.5 && uVolPass < 0.5) c += fogLight(d, 150.0);   // (3.5 the air between you and the sky: shafts against it; 3.6.10.66 or the volumetric pass)
#endif
  finish(c, 1.0);
}
)";

// terrain, road, buildings and props. vMat: 0 terrain 1 road 2 building wall 3 flat 4 checker 5 hazard stripes
static const char* FS_WORLD = FCF_LUSH R"(
uniform float uLush;   // 6.8 1: the ground under the PC's thick grass is as green as the grass
#ifdef FCF_TREE
uniform float uTreeK;   // 6.4 scene.h trees: how much of this level of detail there is
#endif
in vec3 vP, vN, vC; in vec2 vUV; in float vMat; uniform float uFade;   // (6.2 a building's far shell fading off its real one, scene.h tws)
uniform sampler2DArray uFacade; uniform float uFacadeOn, uWallTex, uIntBase;   // (3.8.3 uWallTex: the walls' textures are in it, layers 12 on: a PC)   // 3.6.10.57 the façades' layers (facades.h): 1 where they're made (not the 360)
uniform vec4 uKeySt;         // the backstreet to the key warehouse: x0, z0, x1, z1 (all zero if there is none)
#ifdef FCF_HIGH
uniform sampler2DArray uWallPhoto; uniform float uWallPhotoOn; uniform vec4 uPhotoMat, uPhotoSize; uniform float uPhotoMat4, uPhotoSize4;
uniform vec4 uPhotoAlt, uPhotoAltSize; uniform float uPhotoAlt4, uPhotoAltSize4;   // 5.5.2 each kind's alternate, -1 none; a size below 0: laid over the drawn pattern's relief   // 5.5.1 photographed materials (walltex.h): two layers each; the one per wall kind (brick, stone, concrete, steel; board), -1 none; a tile's metres
#endif
uniform vec4 uKeyLot;        // the warehouse's plot (min x, min z, max x, max z): one paved yard, no streets through it
#ifdef FCF_HIGH
// 3.6.10.22 wet roads mirror the world (HIGH on OpenGL 4.x, in the wet): the mirrored ray is walked through last frame's
// picture (uSsrTex, its depth uSsrDep, taken with uSsrVP). Where it passes behind something, that is what the road
// shows there: the cars, the people, the buildings where they stand. xyz the colour, w how much (0: nothing hit)
uniform sampler2D uSsrTex, uSsrDep; uniform mat4 uSsrVP; uniform float uSsrOn;
float ssrZ(float d){ return 2.0*0.3*6000.0/(6000.0 + 0.3 - (2.0*d - 1.0)*(6000.0 - 0.3)); }
vec4 roadSSR(vec3 P, vec3 R){
  float t = 0.25, dt = 0.35, tp = 0.0;
  for(int i = 0; i < 24; i++){
    vec4 c = uSsrVP*vec4(P + R*t, 1.0); if(c.w <= 0.05) break;
    vec3 s = c.xyz/c.w*0.5 + 0.5; if(s.x < 0.0 || s.x > 1.0 || s.y < 0.0 || s.y > 1.0) break;
    float zr = ssrZ(s.z);
    if(ssrZ(texture(uSsrDep, s.xy).r) < zr - 0.03){
      float a = tp, b = t; vec2 uv = s.xy;
      for(int k = 0; k < 5; k++){ float m = 0.5*(a + b); vec4 cm = uSsrVP*vec4(P + R*m, 1.0); vec3 sm = cm.xyz/cm.w*0.5 + 0.5;
        if(ssrZ(texture(uSsrDep, sm.xy).r) < ssrZ(sm.z) - 0.03) b = m; else a = m; uv = sm.xy; zr = ssrZ(sm.z); }
      if(abs(ssrZ(texture(uSsrDep, uv).r) - zr) < 0.8 + 0.05*zr){ vec2 ed = min(uv, 1.0 - uv); return vec4(texture(uSsrTex, uv).rgb, smoothstep(0.0, 0.06, min(ed.x, ed.y))); }
      break;
    }
    tp = t; t += dt; dt *= 1.25;
  }
  return vec4(0.0);
}
uniform float uHiMat;        // 3.6.10.21 HIGH is on (the tier is picked while the game runs): walls show what they are made of
#endif
#ifndef FCF_HIGH
uniform sampler2D uAO;       // (3.9.5 phones and the web: the ground map alone, its b; HIGH declares it for its shade too)
#endif
uniform float uGroundOn;     // 3.9.5 1 when uAO's b holds the buildings' aprons (scene.h): the ground laid from where they really stand
uniform sampler2D uDetail;   // unit 6: tileable ground detail (r grain, g speckle); mipmapped, anisotropically filtered per the video settings
void main(){
  // 3.6.10.73 the normal turned towards the camera by direction, not by winding: the road ribbon's triangles are wound
  // facing down, so the gl_FrontFacing test pointed the dry road's normal into the ground and it never had the sun on it
  // (nor cars' shadows). Found by the ray-tracing work (docs/RT.md); it brightens the dry road everywhere
  // 3.7.5 (the user: a dark band across the road ahead, round a corner on a hill, on every machine) turned by the surface
  // itself (its slope across the pixel), not the stored normal against the line of sight: the road's stored normal is
  // straight down, so wherever the road was higher than the camera (climbing ahead) the test kept it facing down, and the
  // road went dark from the height of your eyes on
  vec3 n = normalize(vN);
  { vec3 g = cross(dFdx(vP), dFdy(vP)); float gl = length(g);
    if(gl > 1e-12){ g /= gl; if(dot(g, uCamPos - vP) < 0.0) g = -g; if(dot(n, g) < 0.0) n = -n; } else if(dot(n, uCamPos - vP) < 0.0) n = -n; }
  vec3 V = normalize(uCamPos-vP); float dist = length(uCamPos-vP);
  vec3 alb = vC; float spec = 0.0; float gloss = 40.0; vec3 emis = vec3(0.0); vec3 refl = vec3(0.0); float alpha = 1.0;
  int m = int(vMat+0.5);
#ifdef FCF_GLAPI
  gRoom = m==10 && vMat < 9.999 && fract((vMat - 9.5)*100.0) > 0.35 ? 2.0 : vMat > 3.05 && vMat < 3.2 ? 1.0 : 0.0;   // (6.9.2)
#endif
  gHeat = m == 0 ? -0.06 : m == 1 ? 0.08 + 0.02*uNight : m == 6 ? 0.6 : 0.0;   // (5.8.1 the heat views: earth cooler, tarmac warmer and still warm at night, lamps hot)
  if(m==9){
    // The space road: green slime you can see through. Its surface heaves slowly (the normal follows a drifting noise),
    // it shines like something wet, and inside it hang gold and silver stars at three depths, which shift against
    // each other as you move (each layer is looked up where the eye's line reaches its depth)
    vec2 fq = vP.xz*0.32 + vec2(uTime*0.05, uTime*0.11);
    float h0 = fbm(fq), hx = fbm(fq + vec2(0.07, 0.0)), hz = fbm(fq + vec2(0.0, 0.07)), bl = vnoise(vP.xz*2.2 - uTime*0.3);
    n = normalize(n + vec3(h0 - hx, 0.0, h0 - hz)*9.0 + vec3(bl - 0.5, 0.0, vnoise(vP.zx*2.2 + uTime*0.27) - 0.5)*0.12);
    float F = 0.04 + 0.96*pow(1.0 - max(dot(n, V), 0.0), 5.0);
    alb = mix(vec3(0.05, 0.55, 0.16), vec3(0.30, 0.95, 0.35), smoothstep(0.35, 0.75, h0))*(0.8 + 0.3*bl);
    vec3 Rw = reflect(-V, n); refl = skyColor(normalize(Rw))*(0.15 + 0.85*F); spec = 1.6; gloss = 180.0;
    float vy = max(abs(V.y), 0.12);
    for(int L=0; L<3; L++){
      float dep = 0.12 + 0.24*float(L), sc = 1.1 + 0.35*float(L);
      vec2 pp = (vP.xz - V.xz*(dep/vy))/sc, id = floor(pp), f = fract(pp) - 0.5;
      float hs = hash(id + float(L)*7.3); if(hs < 0.74) continue;
      vec2 o = (vec2(hash(id + 1.7), hash(id + 3.1)) - 0.5)*0.5; vec2 q = f - o;
      float rot = hash(id + 5.9)*6.2832 + uTime*(hash(id + 8.1) - 0.5)*0.6, a = atan(q.y, q.x) + rot, r = length(q);
      float sz = 0.10 + 0.12*hash(id + 2.3), rad = sz*mix(0.42, 1.0, pow(0.5 + 0.5*cos(5.0*a), 2.0));
      float st = 1.0 - smoothstep(rad*0.8, rad, r);
      vec3 sc2 = hash(id + 4.4) > 0.5 ? vec3(1.0, 0.74, 0.22) : vec3(0.82, 0.88, 1.0);
      emis += sc2*st*(0.9 + 0.6*sin(uTime*3.0 + hs*40.0))*(1.0 - 0.25*float(L));
      alb = mix(alb, sc2, st*0.6);
    }
    emis += vec3(0.02, 0.18, 0.06)*(0.6 + 0.4*h0);   // its own faint glow
    alpha = clamp(0.58 + 0.35*F, 0.0, 0.95);
  } else if((m==10 && vMat > 9.999) || m==11){   // (4.5 not an interior's textured surfaces (9.505 + layer/100, also rounding to 10): they took the planet's blue rim of air, the blue rooms)
    // The planet (10: its sea and ice, 11: the islands' ground; the vertex colours are the map). Seen from a few km up:
    // the sun lights it with a soft, slightly warm edge to the night; thin clouds drift over it and shade the ground
    // under them; the sea catches the sun; the air glows blue round the rim; towns light up on the night side
    vec3 rn = normalize(vP - vec3(0.0, 60.0, 0.0));   // straight up from the planet's middle (World: SPACE_Y)
    if(dot(n, rn) < 0.0) n = -n;   // (the ground faces out, whichever way its triangles wind)
    vec3 w3 = rn*rn; float dr = uTime*0.004;   // (clouds looked up on three planes, mixed by which way the ground faces: no stretching)
    float cn = fbm(rn.yz*5.0 + vec2(dr, 0.0))*w3.x + fbm(rn.xz*5.0 + vec2(dr, 1.7))*w3.y + fbm(rn.xy*5.0 + vec2(-dr, 3.1))*w3.z;
    float cl = smoothstep(0.56, 0.76, cn), cs = smoothstep(0.50, 0.72, fbm(rn.xz*5.0 + rn.y*2.0 + vec2(dr + 0.02, 1.7)));   // the cloud, and its shadow (a little off)
    float sunUp = dot(rn, uSunDir), day = smoothstep(-0.08, 0.25, sunUp), night = 1.0 - smoothstep(-0.20, 0.05, sunUp);
    if(m==10){ float sea = clamp((vC.b - max(vC.r, vC.g))*5.0, 0.0, 1.0);
      vec2 wq = rn.xz*90.0 + uTime*0.05; n = normalize(n + vec3(vnoise(wq) - 0.5, 0.0, vnoise(wq.yx + 3.0) - 0.5)*0.06*sea);
      spec = sea*(1.0 - cl)*1.1; gloss = 90.0; }
    else { float town = clamp(vUV.x, 0.0, 1.0); emis = vec3(1.0, 0.72, 0.38)*town*night*(0.25 + 0.75*step(0.55, hash(floor(vP.xz*2.0))))*0.6; }
    alb = mix(vC*(1.0 - 0.45*cs*day), vec3(0.95), cl*0.9);
    alb *= mix(vec3(1.0), vec3(1.15, 0.92, 0.78), smoothstep(0.35, 0.0, abs(sunUp))*day);   // warm at the edge of the night
    float rim = pow(1.0 - max(dot(rn, V), 0.0), 3.0);
    emis += vec3(0.20, 0.45, 1.0)*rim*(0.08 + 1.3*day);
  } else if(m==0){
    if(uLush > 0.5) alb = lush(alb);
    float nz = fbm(vP.xz*0.21), n2 = 0.5*vnoise(vP.xz*2.7) + 0.5*texture(uDetail, vP.xz*0.045).r;
    alb *= (0.72+0.56*nz)*(0.9+0.2*n2)*(1.0 - 0.28*uWet);
    if(vUV.x > 0.01){
      // Town. Building lots are 27 m apart; half-way between every two runs a backstreet: worn tarmac with cobbles showing
      // through, a damp gutter, kerbstones, then paving slabs up to the walls. (The grid is World::GRID / GRID0 in world.h.)
      vec2 sgn = mod(vP.xz + 660.0, 27.0) - 13.5, a = abs(sgn); bool az = a.x < a.y;   // sgn: offset from the nearest backstreet centre line, per axis
      float al = min(a.x, a.y), along = az ? vP.z : vP.x, lat = az ? sgn.x : sgn.y;
      float aw = fwidth(al)*1.5 + 0.02, fade = clamp(1.0 - dist/110.0, 0.0, 1.0);
      vec2 dt = texture(uDetail, vP.xz*0.21).rg;
      vec3 tar = vec3(0.078,0.078,0.088)*(0.6 + 0.8*dt.r)*(1.0 + 0.8*dt.g);   // (3.9.5 one tarmac: the cobbles and worn patches that showed through it at random made the streets look laid over each other, the user)
      float mr = length(vec2(mod(along + 660.0, 27.0) - 7.0, lat - 0.9));                              // a manhole cover in every block
      tar = mix(tar, vec3(0.05,0.045,0.04)*(0.75 + 0.5*step(0.5, fract(mr*8.0))), (1.0 - smoothstep(0.42, 0.42 + aw, mr))*fade);
      vec3 kerb = vec3(0.40,0.39,0.37)*(0.85 + 0.3*dt.r)*(1.0 - 0.55*smoothstep(0.44, 0.5, abs(fract(along/1.2) - 0.5))*fade);
      vec2 sl = abs(fract(vP.xz/1.5) - 0.5); float joint = smoothstep(0.46, 0.5, max(sl.x, sl.y))*fade;
      vec3 pave = vec3(0.27,0.262,0.25)*(0.80 + 0.4*n2)*(1.0 - 0.4*joint);
      float yard = step(uKeyLot.x, vP.x)*step(vP.x, uKeyLot.z)*step(uKeyLot.y, vP.z)*step(vP.z, uKeyLot.w);
      vec2 thr = step(abs(mod(floor((vP.xz + 660.0)/27.0), 3.0) - 1.0), vec2(0.5));   // every third backstreet runs on through the row to the road: a side street (World::throughLine); 3.6.10.70 the rest end at the service lane
      float ll = abs(vUV.y - 44.0);   // the service lane behind the row, all the way along the road (World::LANE0..LANE1)
      // 3.9.5 (the user: "the terrain looks like different types overlapping due to moving buildings around. we need to
      // clearly have placed the different areas"). The ground laid in order from where things really are: tarmac (tsd,
      // metres inside it) on the backstreets and the lane, stopping 2.5 m short of any building (uAO's b: metres inside
      // the apron round each building's real footprint, at its own turn); a kerb along every edge of it; a footpath 2.6 m
      // wide along the kerbs and round every building; grass on the rest of the lot
      float apron = uGroundOn > 0.5 ? texture(uAO, (vP.xz + 768.0)/1536.0).b : -9.0;
      float c47 = smoothstep(46.5, 47.5, vUV.y), c17 = smoothstep(16.5, 17.5, vUV.y), cx = max(c47, thr.x*c17), cz = max(c47, thr.y*c17);   // (each way's backstreets on their own: one test for the nearer made bow ties where two crossed)
      // 5.0.2 (the user: "it needs to look like a fuckin city with smaller roads/paths down the sides of the buildings, and
      // everywhere else nice and paved or grass"). The backstreets (6 m now) and the service lane are tarmac only where
      // buildings line them: one runs on while a building stands within 10 m and ends, rounded, just past the last one
      // (apron: uAO's b, metres inside a building's apron; -9 from 11.5 m out), never across an empty lot or a field.
      // A kerb along every street and a footpath along the kerbs; paving out 8.5 m round every building (one paved square
      // where they stand together) with a low kerb at its edge; grass everywhere else
      float tsd = min(max(max(mix(-9.0, 3.0 - a.x, cx), mix(-9.0, 3.0 - a.y, cz)), 2.6 - ll), -apron);
      tsd = min(tsd, mix(9.0, (apron + 8.0)*6.0, uGroundOn)); tsd = mix(tsd, -9.0, yard);   // (steep: far from buildings it is well below the footpath's -3, so grass, not path)
      float road = smoothstep(-aw, aw, tsd);
      float kb = max(smoothstep(-0.4 - aw, -0.4 + aw, tsd), (smoothstep(-6.35 - aw, -6.35 + aw, apron) - smoothstep(-6.0 - aw, -6.0 + aw, apron))*uGroundOn*(1.0 - road));
      float path = max(max(smoothstep(-3.0 - aw, -3.0 + aw, tsd), smoothstep(-6.0 - aw, -6.0 + aw, apron)), max(yard, 1.0 - uGroundOn));
      vec3 lawn = alb;   // 5.0.2 the town's grass is the island's own ground, the same as the fields round it: no seam where the town ends, only the paving's and the streets' own kerbs
      tar *= 1.0 - 0.45*(1.0 - smoothstep(0.0, 0.9, tsd));   // the gutter, dark and damp
      vec3 cty = mix(mix(mix(lawn, pave, path), kerb, kb), tar, road);
      // Open strip from the kerb to the first buildings: grass verge, kerbstone and running-bond brick promenade.
      float strip = max(clamp(vUV.x - 1.0, 0.0, 1.0), 1.0 - smoothstep(13.0, 13.8, vUV.y));   // (6.9.3 the verge right down to the kerb: a building near the road had laid pavers under its grass)
      if(strip > 0.001){
        vec2 bq = vec2(vP.x/0.42 + 0.5*floor(vP.z/0.21), vP.z/0.21), bf = abs(fract(bq) - 0.5);
        float mortar = smoothstep(0.40, 0.48, max(bf.x, bf.y))*fade;
        vec3 brick = vec3(0.40,0.20,0.14)*(0.75 + 0.5*hash(floor(bq)))*(0.85 + 0.3*dt.r)*(1.0 - 0.55*mortar);
        float verge = 1.0 - smoothstep(13.8, 14.0, vUV.y), kstone = smoothstep(13.8, 14.0, vUV.y)*(1.0 - smoothstep(14.4, 14.6, vUV.y));
        vec3 prom = mix(brick, vec3(0.40,0.39,0.37)*(0.85 + 0.3*dt.r), kstone);
        cty = mix(cty, mix(prom, alb, verge), strip); road *= 1.0 - strip;
      }
      alb = mix(alb, cty*(1.0 - 0.30*uWet), clamp(vUV.x, 0.0, 1.0));
      if(uWet > 0.001){                                                                               // rain collects in the hollows of the street
        float F = 0.04 + 0.96*pow(1.0 - max(dot(n, V), 0.0), 5.0), pud = smoothstep(0.50, 0.58, fbm(vP.xz*0.13 + 1.3))*road*step(0.2, uRain);
        spec = mix(0.15, 0.6 + 0.8*pud, road)*uWet*clamp(vUV.x, 0.0, 1.0); gloss = mix(160.0, 600.0, pud);
        vec3 Rw = reflect(-V, n); Rw.y = abs(Rw.y) + 0.02; Rw = normalize(Rw); vec3 rc = skyColor(Rw);
#ifdef FCF_HIGH
        if(uVol > 0.5 && uUseEnv > 0.5){   // 3.6 HIGH: the wet pavement reflects the town (the cube round your car), and at night its lights
          vec3 ro = vP - uEnvPos; float bq = dot(ro, Rw), cq = dot(ro, ro) - 75.0*75.0;
          rc = mix(rc, textureLod(uEnv, ro + Rw*(-bq + sqrt(max(bq*bq - cq, 0.0))), mix(3.5, 0.8, pud)).rgb, 1.0 - smoothstep(55.0, 140.0, length(ro)));
          if(uNight > 0.5) rc += wetGlints(vP, Rw, V, pud)*mix(0.3, 1.0, pud)/max(0.03 + 0.25*F + 0.6*pud*F, 0.05);
        }
#endif
        refl += rc*uWet*clamp(vUV.x, 0.0, 1.0)*road*(0.03 + 0.25*F + 0.6*pud*F); alb *= 1.0 - 0.4*pud*vUV.x;
      }
      if(uNight > 0.5){                                                                               // pools of light under the street lamps (3.6: on HIGH the lamps light it themselves)
        vec2 id = floor((vP.xz + 646.5)/27.0 + 0.5), lp = id*27.0 - 646.5 + 3.15, dl = vP.xz - lp;
        float gl = exp(-dot(dl, dl)/42.0)*(1.0 - mod(id.x + id.y, 2.0))*step(48.0, vUV.y);   // (3.6.10.70 the grid's lamps stand behind the service lane)
        vec2 ka = uKeySt.xy, kb = uKeySt.zw - ka; float kl = dot(kb, kb);                              // and the orange ones down the street to the warehouse
        if(kl > 1.0){ vec2 kd = vP.xz - ka - kb*clamp(dot(vP.xz - ka, kb)/kl, -0.4, 1.0); gl += 0.0; emis += cty*vec3(1.0,0.55,0.2)*exp(-dot(kd, kd)/20.0)*2.2*clamp(vUV.x, 0.0, 1.0); }
        emis += cty*vec3(0.85,0.92,1.0)*gl*4.0*clamp(vUV.x, 0.0, 1.0)*(1.0 - highOn());
      }
    } else if(uGroundOn > 0.5){   // 5.0.2 a building out of town too: a footpath of paving 4 m round it, kerbed, on the island's own ground
       float ap = texture(uAO, (vP.xz + 768.0)/1536.0).b, aw2 = fwidth(ap)*1.5 + 0.02;
       if(ap > -5.0){ vec2 sl2 = abs(fract(vP.xz/1.5) - 0.5); float jn = smoothstep(0.46, 0.5, max(sl2.x, sl2.y))*clamp(1.0 - dist/110.0, 0.0, 1.0);
         vec3 pv = vec3(0.27,0.262,0.25)*(0.80 + 0.4*n2)*(1.0 - 0.4*jn), kc = vec3(0.40,0.39,0.37);
         float pp = smoothstep(-4.0 - aw2, -4.0 + aw2, ap), kk = smoothstep(-4.35 - aw2, -4.35 + aw2, ap) - pp;
         alb = mix(mix(alb, kc, kk), pv*(1.0 - 0.30*uWet), pp); } }
  } else if(m==1){
    float u = abs(vUV.x), v = vUV.y, aa = fwidth(vUV.x)*1.2+0.01;
    vec2 dtl = texture(uDetail, vP.xz*0.16).rg;
    float g = vnoise(vP.xz*3.1)*0.4 + dtl.r*0.6;
    alb = vec3(0.105,0.105,0.115)*(0.62+0.76*g)*(0.8+0.4*smoothstep(0.35,0.65,fbm(vP.xz*0.06)))*(1.0 + 0.9*dtl.g);
    // tyre-worn lanes
    alb *= 1.0-0.18*exp(-pow((u-2.0)/1.1,2.0))-0.18*exp(-pow((u-6.0)/1.1,2.0));
    float fade = clamp(1.0-aa*1.5, 0.0, 1.0);
    float yl = 1.0-smoothstep(0.07-aa, 0.07+aa, abs(u-0.17));
    float dash = (1.0-smoothstep(0.07-aa, 0.07+aa, abs(u-4.0)))*step(fract(v/9.0), 0.42);
    float edge = 1.0-smoothstep(0.08-aa, 0.08+aa, abs(u-7.5));
    alb = mix(alb, vec3(0.85,0.62,0.05), yl*fade*0.9);
    alb = mix(alb, vec3(0.82), max(dash,edge)*fade*0.85);
    if(u > 8.0){ alb = mix(vec3(0.75,0.08,0.06), vec3(0.85), step(0.5, fract(v/4.0))); }
    spec = 0.25; gloss = 30.0;
    if(vC.g < 0.5){   // 5.0 a course's loose road (colour green 0): gravel, or the rally's darker dirt (blue under 0.75); two worn ruts, no lines, no kerbs
      float gn = vnoise(vP.xz*2.3)*0.45 + dtl.r*0.55, rut = exp(-pow((u-3.0)/1.3,2.0));
      alb = (vC.b < 0.75 ? vec3(0.36,0.27,0.18) : vec3(0.43,0.36,0.26))*(0.68+0.64*gn)*(0.85+0.3*fbm(vP.xz*0.05))*(1.0-0.16*rut)*(1.0 - 0.25*smoothstep(7.6, 8.7, u));
      spec = 0.06; gloss = 8.0; }
    float wetR = uWet*clamp(vC.b, 0.0, 1.0);   // (vertex colour blue: 0 on the undersea tunnel's road, which stays dry)
    if(wetR > 0.001){
      vec2 p = vP.xz; float kd = 1.0/(1.0 + dist*0.035);                      // detail fades with distance so it does not shimmer
      // standing water collects in the hollows; more of it the harder it rains
      float pud = smoothstep(0.50-0.15*(uRain*clamp(vC.b, 0.0, 1.0)), 0.60-0.15*(uRain*clamp(vC.b, 0.0, 1.0)), fbm(p*0.10+3.7))*step(0.2, (uRain*clamp(vC.b, 0.0, 1.0)))*(1.0 - 0.5*step(8.0, u));
      // bump map: asphalt grain on damp tarmac, raindrop rings on the puddles
      float e = 0.07, g0 = roadGrain(p), gx = roadGrain(p+vec2(e,0.0)), gz = roadGrain(p+vec2(0.0,e));
      vec2 bump = vec2(g0-gx, g0-gz)/e*0.05*mix(1.0, 0.12, pud) + (ripple(p, 1.15, 0.0) + ripple(p, 2.05, 5.0))*0.42*pud*min((uRain*clamp(vC.b, 0.0, 1.0)), 1.3);
      vec3 nb = normalize(vec3(bump.x*kd, 1.0, bump.y*kd));
      vec3 Rw = reflect(-V, nb); Rw.y = abs(Rw.y) + 0.02; Rw = normalize(Rw);
      float F = 0.04 + 0.96*pow(1.0-max(dot(nb,V),0.0), 5.0);
      vec3 envc = skyColor(Rw);
      if(uUseEnv > 0.5){
        // sphere-projected cubemap: buildings and lit windows land roughly where they should on the road
        vec3 ro = vP - uEnvPos; float bq = dot(ro, Rw), cq = dot(ro, ro) - 75.0*75.0;
        vec3 dir = ro + Rw*(-bq + sqrt(max(bq*bq - cq, 0.0)));
        vec3 ec = textureLod(uEnv, dir, mix(4.0, 0.7, pud)).rgb;                 // blurred sheen on damp tarmac, near-mirror on water
        envc = mix(envc, ec, 1.0 - smoothstep(55.0, 140.0, length(ro)));
      }
#ifdef FCF_HIGH
      if(uSsrOn > 0.5 && dist < 90.0){ vec4 rr = roadSSR(vP + vec3(0.0, 0.03, 0.0), Rw); envc = mix(envc, rr.rgb, rr.w*mix(0.55, 1.0, pud)*(1.0 - smoothstep(60.0, 90.0, dist))); }
#endif
#ifdef FCF_GLAPI
      { float under = carUnder(vP); envc *= 1.0 - 0.92*under; }   // (4.5.1 under a car the water mirrors its dark underside, not the sky: the car sat on a sheet of light, as if off the ground)
#endif
      alb *= 1.0 - (0.40 + 0.28*pud)*wetR;
      refl += envc*wetR*mix(0.04 + 0.42*F, 0.08 + 0.92*F, pud);
#ifdef FCF_HIGH
      if(uVol > 0.5 && uNight > 0.5) refl += wetGlints(vP, Rw, V, pud)*wetR*mix(0.35, 1.0, pud);   // (3.6)
#endif
      spec = mix(0.55, 1.5, pud)*wetR; gloss = mix(110.0, 800.0, pud); n = nb;
    }
  } else if(m==6){
    emis = vC*3.0; alb = vC;                                                   // lamps
  } else if(m==2){
    vec2 cell = vec2(3.4, 3.3); vec2 q = vUV/cell; vec2 id = floor(q), f = fract(q);
    float aa = clamp(fwidth(q.x)*3.0, 0.0, 1.0);
    float win = step(0.2,f.x)*step(f.x,0.8)*step(0.28,f.y)*step(f.y,0.82);
    bool home = vMat > 2.15;   // 3.6.10.72 a house (World: HOME, 2.25): windows on its ground floor too, no shopfront
    if(vUV.y < 3.3 && !home) win = step(0.08,f.x)*step(f.x,0.92)*step(0.12,f.y)*step(f.y,0.78);
    win *= step(0.0, vUV.y)*(1.0-aa);
    // 3.6.10.72 each window in a frame with a sill under it, a house's sashes with glazing bars (they were bare grey holes
    // in the wall: the user). The frame is a ring round the glass; a shopfront keeps its plain wide glass
    bool shopRow = vUV.y < 3.3 && !home;
    float frame = 0.0, sill = 0.0;
    if(!shopRow){
      frame = max(step(0.165,f.x)*step(f.x,0.835)*step(0.245,f.y)*step(f.y,0.855)*step(0.0, vUV.y)*(1.0-aa) - win, 0.0);
      sill = step(0.15,f.x)*step(f.x,0.85)*step(0.21,f.y)*step(f.y,0.245)*step(0.0, vUV.y)*(1.0-aa);
      if(home){ float bars = max(step(abs(f.x - 0.5), 0.014), step(abs(f.y - 0.56), 0.014))*win; win -= bars; frame = max(frame, bars); }
    }
    float r = hash(id + floor(vC.xy*91.0));
    alb *= 0.85+0.3*vnoise(vP.xz*0.7+vP.y*0.9);
    alb *= 1.0 - 0.12*step(f.y, 0.06);
    // 3.6.10.57 the façade's layers (facades.h), each bay its own: chosen by the building (bid) and the bay (cid). Grime on
    // every wall; at street level shops (a sign and a striped awning in the shop's colour; some shut behind roller
    // shutters, more at night), posters, graffiti, rising damp; up the wall an air conditioner, a window box, cracked
    // plaster, a drainpipe; ivy up some buildings, an old painted advert high on others
    if(uFacadeOn > 0.5 && vUV.y >= 0.0){
      float bid = hash(floor(vC.xy*91.0) + 2.3), cid = hash(id + floor(vC.xy*91.0) + 7.7), bid2 = fract(bid*7.31);
      vec3 tint = bid2 < 0.25 ? vec3(0.72,0.12,0.12) : bid2 < 0.5 ? vec3(0.10,0.32,0.66) : bid2 < 0.75 ? vec3(0.10,0.46,0.24) : vec3(0.80,0.50,0.10);
      vec2 big = vUV/vec2(6.8, 6.6); float wall = 1.0 - win;
      vec4 gr = texture(uFacade, vec3(big, 0.0)); alb = mix(alb, gr.rgb, gr.a*(0.35 + 0.65*bid)*wall);
      if(vUV.y < 3.3 && !home){
        vec4 dm = texture(uFacade, vec3(big, 11.0)); alb = mix(alb, dm.rgb, dm.a*wall);
        if(bid < 0.45){
          if(cid < 0.25 + 0.45*uNight){ vec4 sh = texture(uFacade, vec3(f, 4.0)); alb = mix(alb, sh.rgb, sh.a); win *= 1.0 - sh.a; }   // shut
          vec4 sg = texture(uFacade, vec3(f, 3.0)); vec3 sc = mix(sg.rgb*2.0*tint, sg.rgb, step(0.9, sg.r)); alb = mix(alb, sc, sg.a); win *= 1.0 - sg.a*step(0.3, sg.a);
        } else if(cid < 0.45){ vec4 po = texture(uFacade, vec3(f, 2.0)); alb = mix(alb, po.rgb, po.a*wall); }
        if(cid > 0.72){ vec4 gf = texture(uFacade, vec3(f, 1.0)); alb = mix(alb, gf.rgb, gf.a*wall); }
      } else {
        if(cid < 0.10){ vec4 ac = texture(uFacade, vec3(f, 5.0)); alb = mix(alb, ac.rgb, ac.a*wall); }
        else if(cid < 0.22){ vec4 wb = texture(uFacade, vec3(f, 9.0)); vec3 fl = mix(vec3(0.95,0.25,0.35), vec3(0.95,0.85,0.2), step(0.5, fract(cid*13.0))); alb = mix(alb, mix(wb.rgb, wb.rgb*fl, step(0.9, wb.r)), wb.a*wall); }
        else if(cid < 0.28){ vec4 ck = texture(uFacade, vec3(f, 7.0)); alb = mix(alb, ck.rgb, ck.a*wall); }
        else if(cid < 0.33){ vec4 pp = texture(uFacade, vec3(f, 8.0)); alb = mix(alb, pp.rgb, pp.a*wall); }
        if(bid > 0.86 && vUV.y > 6.6){ vec4 gh = texture(uFacade, vec3(vUV/vec2(13.6, 13.2), 10.0)); alb = mix(alb, gh.rgb, gh.a*wall); }
      }
      if(bid > 0.55 && bid < 0.72 && vUV.y < 9.9){ vec4 iv = texture(uFacade, vec3(big, 6.0)); alb = mix(alb, iv.rgb, iv.a); win *= 1.0 - 0.85*iv.a; }   // ivy climbs over the glass too
    }
    vec3 R = reflect(-V, n); float F = 0.06+0.94*pow(1.0-max(dot(n,V),0.0), 4.0);
    // 6.9.2 (the user: "the windows that dont have floors behind them need floors cause the fake depth texture looks shit - it needs a better
    // texture in place of the windows or window bars on buildings you cant get into"). No made-up room behind the glass any more: a
    // building you cannot go into has its blinds down, its curtains drawn or its shades pulled, or plain dark glass with the sky in it; the
    // street's windows are behind steel bars or a roller shutter. At night the lit ones glow through the cloth. All of it lies flat behind the pane
    vec3 room = vec3(0.0); float cloth = 0.0, bars = 0.0;
    if(win > 0.0){
      vec2 bk = floor(vC.xy*91.0); float kh = hash(bk + 31.7); bool street = vUV.y < 3.3 && !home; float rw = hash(id + bk + 13.1), r2 = hash(id.yx + bk + 5.3), r3 = hash(id + bk*1.7 + 2.9);
      vec2 w = clamp((f - vec2(0.165, 0.245))/vec2(0.67, 0.61), 0.0, 1.0); if(shopRow) w = f; float px = max(fwidth(w.x), fwidth(w.y));
      bool office = !home && kh < 0.42; float lit = uNight*(office ? step(0.35, hash(vec2(id.y, 1.0) + bk)) : step(0.52, r3));   // (an office floor lit or dark together)
      vec3 lamp = office ? vec3(0.85,0.95,1.05)*1.3 : mix(vec3(1.0,0.72,0.38), vec3(0.75,0.85,1.0), step(0.88, r2))*(1.0+0.9*r2), dye;
      float day = 0.20 + 0.30*(1.0 - uNight); room = vec3(0.030,0.036,0.044)*(0.6 + 0.7*(1.0 - uNight)) + lamp*lit*0.16*(0.5 + 0.8*w.y);   // the dark of a room, a little of its light if it is on
      if(street){   // the street: a roller shutter down, or bars over dark glass
        if(hash(bk + floor(id.x/2.0) + 3.3) < 0.55){ float sl = fract(w.y*17.0), k = 1.0 - smoothstep(0.10, 0.45, px*17.0); dye = mix(vec3(0.44,0.45,0.46), mix(vec3(0.24,0.34,0.42), vec3(0.42,0.24,0.18), step(0.5, r2)), step(0.55, r3))*(1.0 - 0.45*k*smoothstep(0.55, 1.0, sl) + 0.10*k*smoothstep(0.25, 0.0, sl)); dye *= 0.80 + 0.35*vnoise(vUV*vec2(5.0, 1.3)); room = dye*(0.40 + 0.45*(1.0 - uNight)); cloth = 1.0; bars = 1.0; }
        else { float bx = abs(fract(w.x*13.0) - 0.5), by = min(abs(w.y - 0.33), abs(w.y - 0.70)), aa = px*13.0; float bar = max(1.0 - smoothstep(0.10, 0.10 + aa, bx), 1.0 - smoothstep(0.012, 0.012 + px, by)); room = mix(room, vec3(0.075,0.08,0.085)*(0.7 + 0.9*(1.0 - uNight)), bar); bars = bar; }
      } else if(office){   // venetian blinds, let down as far as each was left, by floors
        float drop = hash(vec2(id.y, 2.0) + bk) < 0.35 ? 1.0 : floor(rw*5.0)*0.25; cloth = 1.0 - smoothstep(-px, px, (1.0 - w.y) - drop); float n0 = 20.0, sl = fract(w.y*n0), k = 1.0 - smoothstep(0.15, 0.6, px*n0);
        dye = mix(vec3(0.74,0.74,0.71), vec3(0.58,0.61,0.64), step(0.5, hash(bk + 7.7)))*mix(0.80, 0.62 + 0.42*smoothstep(0.0, 0.7, sl) - 0.35*step(0.86, sl), k); dye *= 1.0 - 0.25*(1.0 - smoothstep(0.004, 0.004 + px, abs(abs(w.x - 0.5) - 0.32)));
        room = mix(room, dye*day + dye*lamp*lit*0.62, cloth);
      } else {   // flats, hotels, lofts, houses: curtains, a net between them, or a shade pulled part of the way
        dye = mix(mix(vec3(0.62,0.56,0.46), vec3(0.45,0.22,0.19), step(0.62, r2)), mix(vec3(0.30,0.38,0.46), vec3(0.56,0.58,0.50), step(0.5, r3)), step(0.45, hash(bk + 9.9)));
        float e = min(w.x, 1.0 - w.x), cut = rw < 0.28 ? 0.52 : rw < 0.80 ? 0.13 + 0.14*r3 : 0.0, wave = 0.012*sin(w.y*9.0 + r2*20.0), fold = 0.80 + 0.20*sin((w.x + 0.02*sin(w.y*5.0))*58.0)*(1.0 - smoothstep(0.02, 0.06, px)); float cur = 1.0 - smoothstep(cut - px, cut + px, e + wave);
        if(cut < 0.01){ float d2 = 0.30 + 0.45*r3; cur = 1.0 - smoothstep(-px, px, (1.0 - w.y) - d2); fold = 0.95 - 0.25*(1.0 - smoothstep(0.0, 0.02 + px, abs((1.0 - w.y) - d2 + 0.015))); dye = mix(dye, vec3(0.80,0.77,0.68), 0.7); }
        else if(cut < 0.5 && r2 > 0.45){ float net = 0.42 + 0.08*sin(w.x*90.0)*(1.0 - smoothstep(0.01, 0.03, px)); room = mix(room, vec3(0.80,0.80,0.77)*day + lamp*lit*0.50, net); }   // the net
        room = mix(room, dye*fold*day + dye*fold*lamp*lit*0.75*(0.75 + 0.4*w.y), cur); cloth = cur; }
      room *= 1.0 - 0.35*smoothstep(0.90, 1.0, w.y)*(1.0 - bars);   // the shade under the head of the window
    }
    vec3 glass = skyColor(vec3(R.x,abs(R.y),R.z))*(0.20+0.62*F)*(1.0 - 0.45*cloth)*(1.0 - 0.9*bars);   // (3.6.10.72 a little more sky in the glass head on, so a window reads as glass by day, not a grey hole)
#ifdef FCF_HIGH
    // 3.6.10.21 HIGH: what the wall is made of, by the building (its colour picks it, as its windows' pattern is picked):
    // warm colours are brick or cut stone, the rest cast concrete or steel cladding. Each has its own pattern in the
    // wall's own metres (vUV), its relief bending the light (the normal follows the pattern's height), and its shine.
    // Drawn only as near as it can be seen: past that it fades to the plain wall, so nothing shimmers far off
    {
      float see = uWallTex > 0.5 ? 1.0 - smoothstep(0.10, 0.6, max(fwidth(vUV.x), fwidth(vUV.y))) : 1.0 - smoothstep(0.025, 0.12, max(fwidth(vUV.x), fwidth(vUV.y)));   // (a pixel under about 2.5 cm: all of it; over 12 cm: none. 3.8.3 a texture, mipmapped, holds on to 60 cm)
      vec2 dUx = dFdx(vUV), dUy = dFdy(vUV);   // (3.8.3 the wall's texture is read in a branch: its mip from these)
      see *= uHiMat;
      float bh = hash(floor(vC.xy*91.0) + 5.7); bool warm = vC.r > vC.b*1.25;
      int kind = home ? (bh < 0.72 ? 4 : 0) : warm ? (bh < 0.6 ? 0 : 1) : (bh < 0.55 ? 2 : 3);   // 0 brick, 1 stone, 2 concrete, 3 steel, 4 weatherboard (3.6.10.72 most houses are timber, painted their own colour)
      float pm = uWallPhotoOn > 0.5 && uWallTex > 0.5 ? (kind == 0 ? uPhotoMat.x : kind == 1 ? uPhotoMat.y : kind == 2 ? uPhotoMat.z : kind == 3 ? uPhotoMat.w : uPhotoMat4) : -1.0;   // 5.5.1 a photographed material for this kind: mipmapped, it holds at every distance
      float ps = kind == 0 ? uPhotoSize.x : kind == 1 ? uPhotoSize.y : kind == 2 ? uPhotoSize.z : kind == 3 ? uPhotoSize.w : uPhotoSize4;
      float pa = kind == 0 ? uPhotoAlt.x : kind == 1 ? uPhotoAlt.y : kind == 2 ? uPhotoAlt.z : kind == 3 ? uPhotoAlt.w : uPhotoAlt4;
      if(pm >= 0.0 && pa >= 0.0 && hash(floor(vC.xy*91.0) + 11.3) < 0.45){   // 5.5.2 this building has its kind's other one
        pm = pa; ps = kind == 0 ? uPhotoAltSize.x : kind == 1 ? uPhotoAltSize.y : kind == 2 ? uPhotoAltSize.z : kind == 3 ? uPhotoAltSize.w : uPhotoAltSize4;
      }
      float seeC = pm >= 0.0 ? uHiMat : see;   // (its colour as far as the wall is seen; its relief fades as the pattern's did)
      if(seeC > 0.0 && vUV.y >= 0.0){
        vec3 Tw = normalize(cross(vec3(0.0, 1.0, 0.0), n)); vec2 g = vec2(0.0); float tone = 1.0, sp = 0.0, gl = 40.0; vec3 tint = vec3(1.0);
        if(kind == 0){          // brick: courses 10.5 cm high, bricks 29 cm long (a little over life size, to read from the road), every other course shifted half a brick
          vec2 b = vUV/vec2(0.29, 0.105); b.x += 0.5*mod(floor(b.y), 2.0); vec2 bi = floor(b), bf = fract(b);
          vec2 e = smoothstep(vec2(0.0), vec2(0.045, 0.12), bf)*smoothstep(vec2(0.0), vec2(0.045, 0.12), 1.0 - bf);
          float face = e.x*e.y, hb = hash(bi);
          g = vec2((bf.x < 0.045 ? 1.0 : bf.x > 0.955 ? -1.0 : 0.0), (bf.y < 0.12 ? 1.0 : bf.y > 0.88 ? -1.0 : 0.0))*0.55 + (vec2(vnoise(vUV*90.0), vnoise(vUV*90.0 + 7.0)) - 0.5)*0.35*face;
          tint = mix(vec3(0.62, 0.60, 0.56), mix(vec3(0.62, 0.27, 0.20), vec3(0.74, 0.40, 0.27), hb)*(0.85 + 0.3*hash(bi + 3.1)), face);
          tone = 0.9; sp = 0.04*face; gl = 16.0;
        } else if(kind == 1){   // cut stone: blocks 60 by 30 cm in courses, their edges bevelled, their faces rough
          vec2 b = vUV/vec2(0.62, 0.31); b.x += 0.37*mod(floor(b.y), 3.0); vec2 bi = floor(b), bf = fract(b);
          vec2 e = smoothstep(vec2(0.0), vec2(0.03, 0.06), bf)*smoothstep(vec2(0.0), vec2(0.03, 0.06), 1.0 - bf); float face = e.x*e.y;
          g = vec2((bf.x < 0.03 ? 1.0 : bf.x > 0.97 ? -1.0 : 0.0), (bf.y < 0.06 ? 1.0 : bf.y > 0.94 ? -1.0 : 0.0))*0.7
            + (vec2(vnoise(vUV*26.0), vnoise(vUV*26.0 + 3.0)) - 0.5)*0.5;
          tint = mix(vec3(0.45), vec3(0.86, 0.82, 0.74)*(0.82 + 0.3*hash(bi)), face)*(0.9 + 0.2*vnoise(vUV*4.0));
          sp = 0.08*face; gl = 24.0;
        } else if(kind == 2){   // cast concrete: panels a storey high with seams, the formwork's tie holes, rain streaks under the sills
          vec2 p = vUV/vec2(3.4, 3.3), pf = fract(p);
          float seam = 1.0 - smoothstep(0.0, 0.006, min(min(pf.x, 1.0 - pf.x), min(pf.y, 1.0 - pf.y)));
          vec2 hq = fract(vUV/vec2(0.85, 1.1)) - 0.5; float hole = 1.0 - smoothstep(0.012, 0.02, length(hq*vec2(0.85, 1.1)));
          float streak = smoothstep(0.6, 1.0, vnoise(vec2(vUV.x*2.6, floor(q.y)*3.1)))*(1.0 - smoothstep(0.0, 0.28, f.y))*0.35;
          g = vec2(vnoise(vUV*14.0) - 0.5, vnoise(vUV*14.0 + 9.0) - 0.5)*0.3 + vec2(0.0, seam*0.5);
          tint = vec3(0.80, 0.80, 0.78)*(0.88 + 0.2*fbm(vUV*1.3))*(1.0 - 0.45*seam)*(1.0 - 0.6*hole)*(1.0 - streak);
          sp = 0.05; gl = 20.0;
        } else if(kind == 4){   // 3.6.10.72 weatherboard: painted boards 18 cm high, each lapping the one below (a shadow line under each), the paint a little worn board by board
          vec2 b = vec2(vUV.x/4.6, vUV.y/0.18); vec2 bi = floor(b); float bf = fract(b.y);
          float lap = 1.0 - smoothstep(0.0, 0.14, bf);
          g = vec2(0.0, lap*0.9) + vec2(vnoise(vec2(vUV.x*3.0, b.y*7.0)) - 0.5, 0.0)*0.12;
          tint = vec3(1.0)*(0.94 + 0.08*hash(bi))*(1.0 - 0.38*lap)*(0.96 + 0.06*vnoise(vec2(vUV.x*0.8, vUV.y*12.0)));
          tone = 0.82; sp = 0.07; gl = 28.0;
        } else {                // steel cladding: ribbed sheets a metre wide with riveted joints; it shines and shows the sky
          float rib = fract(vUV.x/0.25); float joint = 1.0 - smoothstep(0.0, 0.012, abs(fract(vUV.x/1.0 + 0.5) - 0.5));
          vec2 rq = vec2(fract(vUV.x/1.0 + 0.5) - 0.5, fract(vUV.y/0.6) - 0.5)*vec2(1.0, 0.6); float rivet = (1.0 - smoothstep(0.012, 0.02, length(rq - vec2(0.03, 0.0))));
          g = vec2(cos(rib*6.2832)*0.35 + joint*0.6, 0.0);
          tint = vec3(0.62, 0.66, 0.70)*(0.9 + 0.12*vnoise(vec2(vUV.x*0.7, vUV.y*9.0)))*(1.0 - 0.35*joint) + 0.15*rivet;
          tone = 0.55; sp = 0.9; gl = 90.0;
          vec3 Rm = reflect(-V, normalize(n - Tw*g.x*0.25)); refl += skyColor(vec3(Rm.x, abs(Rm.y), Rm.z))*0.22*see*(1.0 - win);
        }
        if(uWallTex > 0.5){   // 3.8.3 the wall's own texture (facades.h buildWalls: layers 12 on), in place of the pattern above: its colours, and its height's slope bending the light
          float L = 12.0 + float(kind == 4 ? 4 : kind);
          vec2 tile = kind == 0 ? vec2(1.16, 0.84) : kind == 1 ? vec2(1.86, 1.24) : kind == 2 ? vec2(3.4, 3.3) : kind == 3 ? vec2(1.0) : vec2(1.0, 0.9);
          vec2 tu = vUV/tile, gx = dUx/tile, gy = dUy/tile; const float px = 1.0/256.0;
          vec4 t0 = textureGrad(uFacade, vec3(tu, L), gx, gy);
          float hx = textureGrad(uFacade, vec3(tu + vec2(px, 0.0), L), gx, gy).a, hy = textureGrad(uFacade, vec3(tu + vec2(0.0, px), L), gx, gy).a;
          float su = dot(dFdx(vP), Tw)*dUx.x + dot(dFdy(vP), Tw)*dUy.x;   // (the way u runs along the wall: Tw or back)
          tint = t0.rgb; g = vec2((hx - t0.a)*sign(su + 1e-6), hy - t0.a)*4.0;
        }
        vec3 wallC = mix(alb, alb*tint*1.25, tone);
        if(pm >= 0.0){   // 5.5.1 the photograph: its own colours (the building's tints them a little, so no two streets match), its normal map, its roughness the shine
          float over = ps < 0.0 ? 1.0 : 0.0, pz = abs(ps);   // (5.5.2 over: a bare surface on the drawn ribs or laps)
          vec2 pu = vUV/pz, pgx = dUx/pz, pgy = dUy/pz;
          vec4 c0 = textureGrad(uWallPhoto, vec3(pu, pm*2.0), pgx, pgy), c1 = textureGrad(uWallPhoto, vec3(pu, pm*2.0 + 1.0), pgx, pgy);
          float su = dot(dFdx(vP), Tw)*dUx.x + dot(dFdy(vP), Tw)*dUy.x; vec2 nt = c1.rg*2.0 - 1.0;
          g = -vec2(nt.x*sign(su + 1e-6), nt.y)*1.6 + g*over;
          wallC = alb*c0.rgb*(kind == 0 ? 2.1 : 2.4)*mix(1.0, clamp(dot(tint, vec3(0.333))/(kind == 4 ? 0.92 : 0.68), 0.4, 1.3), over);   // (over: the pattern's shading too, relative to its face (board 0.92, steel 0.68): a lap's shadow line, a joint)   // (the photograph's detail on the building's own colour: its mean is 0.5; brick a little deeper, as the drawn one)
          sp = (1.0 - c1.b)*0.35; gl = mix(70.0, 8.0, c1.b);
        }
        alb = mix(alb, wallC, seeC*(1.0 - win));
        n = normalize(n - (Tw*g.x + vec3(0.0, 1.0, 0.0)*g.y)*0.45*see*(1.0 - win));
        spec = max(spec, sp*see*(1.0 - win)); gloss = mix(gloss, gl, see*(1.0 - win));
      }
    }
    float wallSpec = spec, wallGloss = gloss;
    alb = mix(alb, vec3(0.02,0.025,0.03), win*0.999);
    refl = glass*win + refl*(1.0 - win); spec = mix(wallSpec, 1.0, win); gloss = mix(wallGloss, 200.0, win);
#else
    alb = mix(alb, vec3(0.02,0.025,0.03), win*0.999);
    refl = glass*win; spec = win; gloss = 200.0;
#endif
    alb = mix(alb, home ? vec3(0.93,0.92,0.88) : alb*0.55 + vec3(0.05), frame); alb = mix(alb, home ? vec3(0.95,0.94,0.9) : vec3(0.62,0.61,0.58), sill);   // (3.6.10.72 frames white on a house, a darker reveal on the rest; a pale sill)
    emis = room*win;   // (3.6.10.50 the room: lit or not)
    if(vUV.y < 0.0) alb = vec3(0.2,0.2,0.21);
  } else if(m==7){
    // 3.7.3 a shop's window (world.h shopFront): glass. The shop behind is real, drawn before it; the glass adds the sky as
    // it reflects it (fresnel: little head on, much at a glance) and the sun's glint. Drawn see-through
    vec3 R = reflect(-V, n); float F = 0.04 + 0.96*pow(1.0 - max(dot(n, V), 0.0), 5.0);
    alb = vec3(0.0); refl = skyColor(vec3(R.x, abs(R.y), R.z))*0.6; spec = 2.0; gloss = 600.0; alpha = clamp(0.04 + 0.6*F, 0.0, 0.62);   // (a street's glass mirrors the buildings opposite more than the sky: kept dim, so the shop shows)
  } else if(m==4){
    vec2 c = floor(vUV/0.7); alb = mix(vec3(0.03), vec3(0.95), mod(c.x+c.y, 2.0));
  } else if(m==5){
    float s = step(0.5, fract((vUV.x*3.0+vUV.y*6.0)));
    alb = mix(vec3(0.95,0.72,0.02), vec3(0.04), s);
  }
  float ndl = max(dot(n,uSunDir),0.0); float sh = shadow(vP, n);
  // 3.8.4 the styled buildings' walls (world.h: material 3.3 adobe's earth render, 3.35 corrugated iron): their textures
  // (facades.h buildWalls, layers 17 and 18), in the wall's own metres, the building's colour multiplied in
  if(m==3 && vMat > 3.25 && vMat < 3.45 && uWallTex > 0.5){
    bool iron = vMat > 3.325; float L = iron ? 18.0 : 17.0; vec2 tile = iron ? vec2(1.0) : vec2(2.0);
    vec2 dUx = dFdx(vUV), dUy = dFdy(vUV), tu = vUV/tile, gx = dUx/tile, gy = dUy/tile; const float px = 1.0/256.0;
    vec4 t0 = textureGrad(uFacade, vec3(tu, L), gx, gy);
    float hx = textureGrad(uFacade, vec3(tu + vec2(px, 0.0), L), gx, gy).a, hy = textureGrad(uFacade, vec3(tu + vec2(0.0, px), L), gx, gy).a;
    vec3 Tw = normalize(cross(vec3(0.0, 1.0, 0.0), n) + vec3(1e-5)); float su = dot(dFdx(vP), Tw)*dUx.x + dot(dFdy(vP), Tw)*dUy.x;
    float see = 1.0 - smoothstep(0.10, 0.6, max(fwidth(vUV.x), fwidth(vUV.y)));
    alb = mix(alb, alb*t0.rgb*1.15, see); n = normalize(n - (Tw*(hx - t0.a)*sign(su + 1e-6) + vec3(0.0, 1.0, 0.0)*(hy - t0.a))*(iron ? 1.6 : 1.0)*see);
    if(iron){ spec = max(spec, 0.35*see); gloss = mix(gloss, 60.0, see); }
  }
  // 4.0 an interior's textured surfaces (interior.h, from the .glb's materials): 9.505 + layer / 100, the layer after the
  // walls' in the façades' array; its colour times the tint, its alpha how much it shines
  if(m==10 && vMat < 9.999 && uFacadeOn > 0.5 && uWallTex > 0.5){
    vec4 t0 = texture(uFacade, vec3(vUV, uIntBase + floor((vMat - 9.5)*100.0)));
    alb = vC*t0.rgb; spec = 0.05 + 0.6*t0.a; gloss = mix(12.0, 90.0, t0.a);
  }
  vec3 H = normalize(V+uSunDir);
  // 3.7.3 inside a shop (world.h shopFront: material 3.1 shut, 3.15 open): the sky's light comes in only through the
  // windows. Traced, the sky light already knows that; without it, a share of it. An open shop's own lights: some by day,
  // and at night, where the ray tracer does not trace them, all of them
  vec3 amb = ambient(n)*aoHigh(vP), fill = vec3(0.0);
  if(((vMat > 3.05 && vMat < 3.2) || m==10) && gIn < 0.5){ if(!)" FCF_GLSL_RT_TRACED R"() amb *= 0.38;   // (4.0 an interior's surfaces too; where its room is known, ambient() does it, with its lamps)
    if(vMat > 3.125) fill = vec3(1.0, 0.9, 0.76)*((m==10 ? 0.34 : 0.22) + ()" FCF_GLSL_RT_LITOK R"( ? 0.0 : 0.6*uNight)); }
#ifdef FCF_BLADE
  { float up = clamp(vUV.y, 0.0, 1.0), back = max(dot(-V, uSunDir), 0.0); amb *= mix(0.42, 1.18, up);   // (6.8 deep in the grass little sky is seen; the sun comes through the blades, warm and yellow, the more so looking into it)
    fill += uSunCol*sh*vec3(1.05, 1.12, 0.30)*(0.10 + 0.55*back*back*back)*up*step(1.5, vUV.x); spec = 0.10*up; gloss = 10.0; alb *= mix(0.62, 1.0, up); }
#endif
#ifdef FCF_TREE
  if(uTreeK < 0.999 && fract(52.9829189*fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715)))) > uTreeK) discard;   // (6.4 one level of detail dissolving into the next)
  if(vUV.x > 0.5){   // a leaf: the sun behind it shines through, yellower; and from the side it is lit a little wherever it faces
    float thru = max(dot(-V, uSunDir), 0.0); fill += uSunCol*sh*vec3(1.05, 1.15, 0.35)*(0.10 + 0.75*thru*thru*thru); spec = 0.10; gloss = 14.0;
  } else {           // bark: rough, in ridges up the wood
    float a = atan(n.z, n.x); float b = vnoise(vec2(a*5.0, vP.y*2.3))*0.6 + vnoise(vec2(a*13.0, vP.y*7.0))*0.4; alb *= 0.62 + 0.75*b; spec = 0.02; gloss = 8.0; }
#endif
  vec3 col = alb*(amb + fill + uSunCol*ndl*sh + headlights(vP, n)) + refl + uSunCol*spec*sh*pow(max(dot(n,H),0.0), gloss)*(gloss>100.0?2.0:0.35) + emis;
#ifdef FCF_GLAPI
  if(uCarFeet > 0 && n.y > 0.6) col *= 1.0 - 0.62*carContact(vP);   // (4.5.2 the car's contact shadow on the ground under it)
  if(uCamIn > 3.5 && uCamIn < 4.5) col = amb; else if(uCamIn > 4.5 && uCamIn < 5.5) col = alb; else if(uCamIn > 5.5 && uCamIn < 6.4) col = refl + emis; else if(uCamIn > 6.4 && uCamIn < 7.5) col = alb*(uSunCol*ndl*sh + headlights(vP, n));   // (FCF_DEBUG_INDOOR=4 ambient, 5 albedo, 6 reflections, 7 sun and headlights)
#endif
  finish(applyFog(col, vP), alpha*(1.0 - uFade));
}
)";

// car paint with dynamic cubemap reflections. vMat: 0 plain 1 paint 2 glass 3 headlight 4 taillight 5 rubber
static const char* FS_CAR = R"(
in vec3 vP, vN, vC; in vec2 vUV; in float vMat;
uniform sampler2D uCarTex;   // a Blender car's baked ambient occlusion (r; white for the others)
#ifdef FCF_TEXMAT
uniform sampler2D uBase, uNrm, uMR;
#endif
// 3.4 HIGH detail, material 6: a model's own base colour, normal (x in alpha, y in green) and roughness (g) / metal (b)
uniform vec3 uPaint; uniform float uBrake, uChrome, uBurnt, uGone;   // uGone: 0 solid .. 1 faded away (wrecks dissolve through a dither pattern)
uniform float uGlassA;   // 5.6.0 above 0: glass you see through (a fighter's chest, ualbody.h drawGlass), this clear head on, more at a slant
void main(){
  vec3 n = normalize(vN); if(!gl_FrontFacing) n = -n;
  // 3.4 material 6: the surface's own maps. Read for every pixel (a texture read inside a branch has no mip level to go
  // by), used below only where the material is 6. The normal map bends n: its frame made from how the surface and its
  // UVs change across the screen (no tangents are stored).
#ifdef FCF_TEXMAT
  vec3 tB = texture(uBase, vUV).rgb; vec2 tN = texture(uNrm, vUV).ag*2.0 - 1.0; vec2 tM = texture(uMR, vUV).gb;
  vec3 dp1 = dFdx(vP), dp2 = dFdy(vP); vec2 d1 = dFdx(vUV), d2 = dFdy(vUV);
  bool tex = vMat > 5.5;
  if(tex){
    vec3 ta = cross(dp2, n), tb = cross(n, dp1); vec3 Tn = ta*d1.x + tb*d2.x, Bn = ta*d1.y + tb*d2.y;
    float ts = inversesqrt(max(max(dot(Tn,Tn), dot(Bn,Bn)), 1e-12));
    n = normalize(Tn*ts*tN.x + Bn*ts*tN.y + n*sqrt(max(0.0, 1.0 - dot(tN,tN))));
  }
#else
  vec3 tB = vec3(0.5); vec2 tM = vec2(0.8, 0.0); bool tex = false;   // (builds without the textures: phones, the web)
#endif
  vec3 V = normalize(uCamPos-vP); float ndv = max(dot(n,V),0.0);
  vec3 R = reflect(-V, n);
  vec3 env = textureLod(uEnv, R, tex ? 0.4 + 5.0*tM.x : int(vMat+0.5)==1 ? 1.3 : 0.4).rgb;
  float F = 0.05+0.95*pow(1.0-ndv, 5.0);
  float ndl = max(dot(n,uSunDir),0.0); float sh = shadow(vP, n);
  vec3 H = normalize(V+uSunDir); float ndh = max(dot(n,H),0.0);
  vec3 amb = ambient(n)*aoHigh(vP); vec3 col; int m = int(vMat+0.5);
  F = mix(F, min(1.0, F*1.5 + 0.04), uWet);                                   // rain makes everything glossier
  if(uGone > 0.001 && fract(52.9829189*fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715)))) < uGone) discard;
  if(uBurnt > 0.001){                                                        // a burnt-out wreck: soot, bare scorched metal, a few embers
    float soot = fbm(vP.xz*2.3 + vP.y*3.1), em = smoothstep(0.80, 0.93, vnoise(vP.xz*9.0 + vP.y*7.0 + uTime*0.25));
    vec3 base = mix(vec3(0.012,0.011,0.010), vec3(0.10,0.075,0.055), smoothstep(0.45, 0.8, soot));
    col = base*(amb + uSunCol*ndl*sh + headlights(vP, n)) + env*F*0.05 + vec3(1.6,0.45,0.06)*em*clamp(uBurnt - 1.0, 0.0, 1.0);
    finish(applyFog(col, vP), 1.0); return;
  }
  vec3 sunSpec = uSunCol*sh*(pow(ndh,500.0)*5.0 + pow(ndh,40.0)*0.22);
  if(m==1){
    vec3 base = uPaint*(amb + uSunCol*ndl*sh + headlights(vP, n));
    // two-layer paint: tinted metallic base under a clear coat
    vec3 metal = uPaint*env*0.55*(1.0-ndv*0.5);
    col = (base + metal)*(1.0-F) + env*(F + 0.07) + sunSpec;
    col = mix(col, env*mix(vec3(1.0),uPaint,0.75)*1.05 + sunSpec, uChrome);
  } else if(m==2){
    if(uGlassA > 0.0){ float Fg = 0.04 + 0.96*pow(1.0 - ndv, 5.0); col = env*(0.3 + 0.7*Fg) + sunSpec*1.6 + vec3(0.55,0.7,0.8)*0.04*amb; finish(applyFog(col, vP), clamp(uGlassA + Fg*0.75, 0.0, 0.92)); return; }
    col = vec3(0.012,0.016,0.02)*amb + env*(0.22+0.78*F) + sunSpec;
  } else if(m==3){
    col = vC*2.1 + env*0.3;
  } else if(m==4){
    col = vC*(0.25*(amb+uSunCol*ndl*sh) + 0.25 + uNight*1.2 + uBrake*2.6);
  } else if(m==5){
    if(vUV.x > 9.0){   // 5.6.1 the armour (ualbody.h): a two-by-two twill of flat tows a centimetre wide, each raised in its middle,
      // alternating across and along, far off settling to its mean. 5.6.4 (the user: "can we make the armour transparent
      // silver"): silver, mirroring the sky and sun with the weave in its sheen; worn (uGlassA over 0) see-through, more at a slant
      vec2 q = vec2(vUV.x - 10.0, vUV.y)*95.0; vec2 c = floor(q), fq = fract(q); float along = mod(floor((c.x + c.y)*0.5), 2.0);
      float raise = sin((along < 0.5 ? fq.y : fq.x)*3.14159); float fade = clamp(1.0 - max(fwidth(q.x), fwidth(q.y))*1.2, 0.0, 1.0);
      float shine = mix(0.6, 0.35 + 0.65*raise*raise, fade); vec3 silver = vec3(0.80, 0.82, 0.86);
      float Fs = 0.25 + 0.75*pow(1.0 - ndv, 4.0);
      col = silver*(0.22*amb + 0.25*uSunCol*ndl*sh) + env*silver*(0.45 + 0.55*Fs)*shine + sunSpec*1.6*shine;
      finish(applyFog(col, vP), uGlassA > 0.0 ? clamp(uGlassA + Fs*0.5 + 0.12*shine, 0.0, 0.9) : 1.0); return;
    }
    col = vC*(amb + uSunCol*ndl*sh);
#ifdef FCF_HIGH
  } else if(m==7 || m==8){   // 3.6.10.5 a lamp of glass (cars.h lens): vUV is the lens's own -1..1 across. What is behind
    // the glass is drawn here, seen through it with a little depth (parallax): a headlight's two chrome reflector bowls
    // with their rings and a hot bulb in each, a tail light's grid of red reflector cells. On it: the sky and the sun on
    // the glass, as glass reflects them (fresnel), and a sparkle where the lens curves
    vec3 dp1 = dFdx(vP), dp2 = dFdy(vP); vec2 d1 = dFdx(vUV), d2 = dFdy(vUV);
    vec3 ta = cross(dp2, n), tb = cross(n, dp1); vec3 Tn = ta*d1.x + tb*d2.x, Bn = ta*d1.y + tb*d2.y;
    float ts = inversesqrt(max(max(dot(Tn,Tn), dot(Bn,Bn)), 1e-12)); Tn *= ts; Bn *= ts;
    vec3 vt = vec3(dot(V, Tn), dot(V, Bn), max(dot(V, n), 0.15));
    vec2 q = vUV - vt.xy/vt.z*0.22;   // (where the eye meets what is behind the glass)
    vec3 inner; float hot = 0.0;
    if(m==7){
      vec2 c = vec2(q.x - sign(q.x)*0.48, q.y*1.6); float r = length(c);
      float bowl = 1.0 - smoothstep(0.40, 0.46, r), ring = 0.5 + 0.5*cos(r*70.0);
      vec3 chrome = textureLod(uEnv, reflect(-V, normalize(n + (Tn*c.x + Bn*c.y)*1.2)), 0.6).rgb;
      hot = exp(-r*r*120.0);
      inner = mix(vec3(0.02), chrome*(0.55 + 0.45*ring), bowl);
      float on = clamp(uHeadOn + uNight, 0.0, 1.0);
      inner += vC*(hot*(1.5 + 5.0*on) + bowl*on*0.35);
    } else {
      vec2 cell = fract(q*vec2(4.0, 2.5)) - 0.5; float cd = max(abs(cell.x), abs(cell.y));
      float facet = 0.55 + 0.45*(1.0 - smoothstep(0.30, 0.48, cd)), pip = exp(-dot(cell,cell)*30.0);
      float lit = 0.25 + uNight*1.2 + uBrake*2.6;
      inner = vC*(facet*(0.35*(amb + uSunCol*ndl*sh) + lit*(0.5 + 0.8*pip)));
    }
    float Fg = 0.04 + 0.96*pow(1.0 - ndv, 5.0);
    vec3 glass = textureLod(uEnv, R, 0.0).rgb;
    float rim = smoothstep(0.75, 1.0, max(abs(vUV.x), abs(vUV.y)));   // (the lens's curved edge catches more)
    col = inner*(1.0 - Fg) + glass*(Fg + 0.06 + rim*0.25) + uSunCol*sh*pow(ndh, 900.0)*9.0;
#endif
  } else if(m==6){   // 3.4 a textured model: its colour where it isn't metal, the sky in it where it is, a highlight as sharp as it is smooth
    float rough = clamp(tM.x, 0.08, 1.0), metal = tM.y, a2 = rough*rough; a2 *= a2;
    vec3 F0 = mix(vec3(0.04), tB, metal), Fs = F0 + (1.0 - F0)*pow(1.0 - ndv, 5.0)*(1.0 - rough);
    float dn = ndh*ndh*(a2 - 1.0) + 1.0, spec = min(a2/(3.14159*dn*dn), 40.0);
    col = tB*(1.0 - metal)*(amb + uSunCol*ndl*sh + headlights(vP, n)) + env*Fs*(1.0 - 0.6*rough) + uSunCol*sh*ndl*spec*Fs;
  } else {
    col = vC*(amb + uSunCol*ndl*sh)*(1.0-F*0.4) + env*F*0.4 + sunSpec*0.3;
  }
  if(m != 3 && m != 4 && m != 6) col *= mix(0.45, 1.0, texture(uCarTex, vUV).r);
  finish(applyFog(col, vP), 1.0);
}
)";

static const char* FS_WATER = R"(
in vec3 vP, vN, vC; in vec2 vUV; in float vMat;
uniform sampler2D uHeight;
#ifdef FCF_WSIM
uniform sampler2D uSim; uniform vec4 uSimWin;   // 3.6.10.3 the simulated ripples (watersim.h): their height, and the window's corner x z, size, a cell
uniform float uUnder;   // 3.6.10.20 seen from under the surface
uniform sampler2D uRefrTex, uRefrDep; uniform float uRefr, uSSR; uniform vec4 uRefrPx;   // 3.6.10.13 what is behind the sea and its depth; on or off; a pixel's size, the camera's near and far
float linZ(float d){ return 2.0*uRefrPx.z*uRefrPx.w/(uRefrPx.w + uRefrPx.z - (2.0*d - 1.0)*(uRefrPx.w - uRefrPx.z)); }
// 3.7.6 (the user: the jetski seen in the water ahead of it and under it, a lensing of it) the copy the water looks through
// holds the ski and its rider too, so the water showed them as if they were under it. A point of the copy is taken only if
// it lies below the water here (its height from its depth: uIVP, the inverse of the camera's view and projection)
uniform mat4 uIVP;
bool under(vec2 uv, float surfY){ vec4 w = uIVP*vec4(uv*2.0 - 1.0, texture(uRefrDep, uv).r*2.0 - 1.0, 1.0); return w.y/w.w < surfY - 0.05; }
uniform mat4 uVP;   // (3.6.10.22 for the reflections: where a point of the world is on the screen)
// 3.7.1 ray-traced refraction (rt.h; trace.comp traceRefr): for each pixel under the sea, where the bent ray met something
// (xyz) and its colour, packed (w; -1: nothing traced there). At the trace's size; uRtRScr the screen's
uniform sampler2D uRtRefr; uniform int uRtRefrOn; uniform vec2 uRtRScr;
vec3 unpackC(float w){ uint u = uint(w); vec3 q = vec3(float(u & 255u), float((u >> 8) & 255u), float((u >> 16) & 255u))/255.0; return q*q*2.0; }
// 3.6.10.22 reflections that show the world (HIGH, with the sea's refraction copy): the mirrored ray is walked through
// the picture taken before the sea was drawn; where it passes behind something, that is what the water shows there.
// xyz the colour, w how much of it (0: nothing hit, the sky stays)
vec4 seaSSR(vec3 P, vec3 R){
  float t = 0.6, dt = 0.9; vec3 hit = vec3(0.0); float got = 0.0; vec2 uv = vec2(0.0); float tp = 0.0;
  for(int i = 0; i < 28; i++){
    vec3 q = P + R*t; vec4 c = uVP*vec4(q, 1.0); if(c.w <= 0.05) break;
    vec3 s = c.xyz/c.w*0.5 + 0.5; if(s.x < 0.0 || s.x > 1.0 || s.y < 0.0 || s.y > 1.0) break;
    float zr = linZ(s.z), zs = linZ(texture(uRefrDep, s.xy).r);
    if(zs < zr - 0.05){
      // behind something: halve back to its face, then take it if the ray did not pass far behind it
      float a = tp, b = t;
      for(int k = 0; k < 5; k++){ float m = 0.5*(a + b); vec4 cm = uVP*vec4(P + R*m, 1.0); vec3 sm = cm.xyz/cm.w*0.5 + 0.5;
        if(linZ(texture(uRefrDep, sm.xy).r) < linZ(sm.z) - 0.05) b = m; else a = m; uv = sm.xy; zr = linZ(sm.z); }
      float zh = linZ(texture(uRefrDep, uv).r);
      // (3.6.10.26 not what stands in the water itself: a hit within a couple of metres of the surface is the side of
      // something floating, seen from above, where the water should show its underside: smeared hull. Those fade out)
      if(abs(zh - zr) < 1.5 + 0.06*zr){ vec2 ed = min(uv, 1.0 - uv); got = smoothstep(0.0, 0.06, min(ed.x, ed.y))*smoothstep(1.8, 4.5, a); hit = texture(uRefrTex, uv).rgb; }
      break;
    }
    tp = t; t += dt; dt *= 1.22;
  }
  return vec4(hit, got);
}
#endif
uniform float uSea;   // how rough the sea is, from the weather (0 flat calm, 0.18 a clear day, 1 a storm): the swell, its speed, whitecaps
float wh(vec2 p){ float t = uTime*(1.0 + 0.8*uSea);
  return fbm(p*0.09 + vec2(t*0.11, t*0.07))*(1.4 + 2.2*uSea) + vnoise(p*0.55 + vec2(-t*0.5, t*0.33))*(0.35 + 0.5*uSea) + vnoise(p*1.7 + vec2(t*0.9, -t*0.6))*0.10; }
// 3.6.10.34 a boat's wake (game.cpp wake::): its points newest first (x, z, ring radius, height; 0: none) and the stern
uniform vec4 uWk0, uWk1, uWk2, uWk3, uWk4, uWk5, uWk6, uWk7, uWk8, uWk9, uWk10, uWk11, uWk12, uWk13, uWk14, uWk15, uWk16, uWk17, uWk18, uWk19, uWk20, uWk21, uWk22, uWk23, uWk24, uWk25, uWk26, uWk27, uWk28, uWk29, uWk30, uWk31, uWkHead;
// one point: its ring's slope (xy) and height (z) added to o, and the churned trail from the one before it (w)
void wk1(vec4 s, vec2 p, inout vec4 o, inout vec2 prev){
  vec2 dv = p - s.xy; float d = length(dv) + 0.001, w = 0.5 + 0.08*s.z, u = (d - s.z)/w, v = u + 1.4, eu = exp(-u*u), ev = exp(-v*v);
  o.xy += dv/d*(s.w*(-2.0*u*eu + 0.9*v*ev)/w); o.z += s.w*(eu - 0.45*ev);
  vec2 sg = s.xy - prev, q = p - prev - sg*clamp(dot(p - prev, sg)/max(dot(sg, sg), 1e-4), 0.0, 1.0); float wf = 0.4 + 0.12*s.z;
  vec2 fw = prev - s.xy; float fl = length(fw), cs = fl > 0.01 ? dot(dv/d, fw/fl) : 0.33, vv = exp(-(cs - 0.33)*(cs - 0.33)*8.0);   // (vv: on the V, where the rings pile up: 70 degrees off the way it went)
  o.w = max(o.w, s.w*exp(-dot(q, q)/(wf*wf))*clamp(1.0 - s.z*0.055, 0.0, 1.0) + s.w*eu*vv*clamp(1.0 - s.z*0.08, 0.0, 1.0)*0.7);   // (the trail, and white on the V's young crests)
  if(s.w > 0.0) prev = s.xy; }
vec4 wk(vec2 p){ vec4 o = vec4(0.0); vec2 prev = uWkHead.z > 0.0 ? uWkHead.xy : uWk0.xy;
  if(uWk0.w <= 0.0) return o;
  wk1(uWk0, p, o, prev); wk1(uWk1, p, o, prev); wk1(uWk2, p, o, prev); wk1(uWk3, p, o, prev); wk1(uWk4, p, o, prev); wk1(uWk5, p, o, prev); wk1(uWk6, p, o, prev); wk1(uWk7, p, o, prev);
  wk1(uWk8, p, o, prev); wk1(uWk9, p, o, prev); wk1(uWk10, p, o, prev); wk1(uWk11, p, o, prev); wk1(uWk12, p, o, prev); wk1(uWk13, p, o, prev); wk1(uWk14, p, o, prev); wk1(uWk15, p, o, prev);
  wk1(uWk16, p, o, prev); wk1(uWk17, p, o, prev); wk1(uWk18, p, o, prev); wk1(uWk19, p, o, prev); wk1(uWk20, p, o, prev); wk1(uWk21, p, o, prev); wk1(uWk22, p, o, prev); wk1(uWk23, p, o, prev);
  wk1(uWk24, p, o, prev); wk1(uWk25, p, o, prev); wk1(uWk26, p, o, prev); wk1(uWk27, p, o, prev); wk1(uWk28, p, o, prev); wk1(uWk29, p, o, prev); wk1(uWk30, p, o, prev); wk1(uWk31, p, o, prev);
  return o; }
#ifdef FCF_RIPPLE
// Rings from splashes (x, z, age in seconds, strength; strength 0: none). Each is one band of waves that spreads and
// fades. Returns the slope of the water in x and z, and its height
uniform vec4 uRip0, uRip1, uRip2, uRip3, uRip4, uRip5, uRip6, uRip7; uniform float uRipScale, uRipAmp;   // the options' WATER RINGS: the size (1 as made) and the height of the waves
vec3 rip(vec4 r, vec2 p){
  if(r.w <= 0.0) return vec3(0.0);
  vec2 dv = (p - r.xy)/max(uRipScale, 0.1); float d = length(dv) + 0.001, rad = r.z*(3.0 + 1.6*r.w), life = clamp(1.0 - r.z/2.6, 0.0, 1.0);
  float w = exp(-(d-rad)*(d-rad)/(1.0 + r.z*1.4))*life*life*r.w*uRipAmp, ph = (d-rad)*4.2;
  return vec3(dv/d*cos(ph)*w, sin(ph)*w); }
#endif
void main(){
  vec2 huv = (vP.xz+768.0)/1536.0;
  float th = texture(uHeight, clamp(huv, 0.0, 1.0)).r;
  if(huv.x<0.0||huv.x>1.0||huv.y<0.0||huv.y>1.0) th = -30.0;
  float depth = vP.y - th;   // (the swell and the tide: VS_WATER)
  if(depth < -0.02) discard;
  float dist = length(uCamPos-vP);
  float e = 0.35;
  float h0 = wh(vP.xz), hx = wh(vP.xz+vec2(e,0.0)), hz = wh(vP.xz+vec2(0.0,e));
  float k = 0.9/(1.0+dist*0.012);
  vec3 n = vec3(-(hx-h0)/e*k + vN.x/vN.y, 1.0, -(hz-h0)/e*k + vN.z/vN.y); float crest = max(uSea - 0.35, 0.0)*smoothstep(0.62, 0.9, h0/(1.6 + 2.4*uSea))*1.6;   // (whitecaps on the swell's tops, rough weather only)
#ifdef FCF_WSIM
  { vec2 suv = (vP.xz - uSimWin.xy)/uSimWin.z; float ed = min(min(suv.x, 1.0-suv.x), min(suv.y, 1.0-suv.y));
    if(ed > 0.0){ float tx = uSimWin.w/uSimWin.z, fd = smoothstep(0.0, 0.06, ed);
      float hx = texture(uSim, suv + vec2(tx, 0.0)).r - texture(uSim, suv - vec2(tx, 0.0)).r, hz = texture(uSim, suv + vec2(0.0, tx)).r - texture(uSim, suv - vec2(0.0, tx)).r;
      n.xz -= vec2(hx, hz)/(2.0*uSimWin.w)*fd*2.5; crest = max(crest, max(texture(uSim, suv).r*3.0 - 0.25, 0.0)*fd); } }
#endif
#ifdef FCF_RIPPLE
  vec3 rp = rip(uRip0, vP.xz) + rip(uRip1, vP.xz) + rip(uRip2, vP.xz) + rip(uRip3, vP.xz) + rip(uRip4, vP.xz) + rip(uRip5, vP.xz) + rip(uRip6, vP.xz) + rip(uRip7, vP.xz);
  n.xz -= rp.xy*1.3; crest = max(crest, max(rp.z, 0.0));
#endif
#ifndef FCF_NOWAKE
  { vec4 wq = wk(vP.xz); n.xz -= wq.xy*1.8; crest = max(crest, min(wq.w*4.0, 1.0)); }
#endif   // (3.6.10.34 a boat's wake and its churned trail)
  n = normalize(n);
  vec3 V = normalize(uCamPos-vP);
  vec3 R = reflect(-V, n); R.y = abs(R.y)+0.02; R = normalize(R);
  float F = 0.03+0.97*pow(1.0-max(dot(n,V),0.0), 5.0);
  float sh = shadow(vP, vec3(0.0,1.0,0.0));
#ifdef FCF_WSIM
  if(uRefr > 0.5 || uRtRefrOn == 1) sh = mix(1.0, sh, 0.15);   // (3.7.6 seen through, the sea bed carries the shadows: the surface barely takes one, or each showed twice)
#endif
  vec3 sky = skyColor(R);
  vec3 deep = vec3(0.012,0.07,0.11), shallow = vec3(0.07,0.30,0.30);
  vec3 body = mix(shallow, deep, smoothstep(0.0, 5.0, depth))*(ambient(n)*1.4 + uSunCol*0.35*sh);
#ifdef FCF_WSIM
  // 3.6.10.13 refraction (from the author's Quake 3 water mod): through the surface, what is behind it, looked up a little
  // to the side by the surface's slope (less far away, nothing in the shallowest water, and not where that would pick up
  // something in front of the sea). The water between takes the red first, then the green; what is lost becomes the
  // water's own colour
  if(uUnder > 0.5){
    // 3.6.10.20 the surface from below. Straight up, within about 48 degrees, is the window the world above is seen
    // through (bent by the waves, bright); outside it the surface is a mirror of the dim water below. The sun through
    // the window; the far surface fades into the water
    vec3 nd = -n; float c = max(dot(V, nd), 0.0); float win = smoothstep(0.62, 0.74, c);
    vec2 s0 = gl_FragCoord.xy*uRefrPx.xy; vec3 above = uRefr > 0.5 ? texture(uRefrTex, clamp(s0 + n.xz*0.12, vec2(0.002), vec2(0.998))).rgb : sky;
    vec3 mirror = deep*(ambient(vec3(0.0, 1.0, 0.0))*0.9) + shallow*0.05;
    vec3 colU = mix(mirror, above*vec3(0.75, 0.95, 1.0) + uSunCol*pow(max(dot(-V, uSunDir), 0.0), 60.0)*1.5, win);
    finish(applyFog(colU, vP), 1.0); return;
  }
  bool rtR = false;
  if(uRtRefrOn == 1){
    // 3.7.1 traced: the ray bent where it entered the water and followed to what it met, so the sea bed shows where it
    // really is (nearer and shallower than straight through), and what is hidden from the camera, or off the screen,
    // still shows. The waves bend it a little more: a quarter of the surface's tilt, along the way through the water.
    // Where the screen's picture shows that very point, its colour (textured, lit as drawn); elsewhere the trace's own
    vec4 r = texelFetch(uRtRefr, ivec2(gl_FragCoord.xy/uRtRScr*vec2(textureSize(uRtRefr, 0))), 0);
    if(r.w > -0.5){
      rtR = true; vec3 H = r.xyz; float thick = clamp(length(H - vP), 0.0, 60.0);
      vec3 src = unpackC(r.w);
      // 3.7.6 (the user: the sea bed and the rider's shadow seen twice, a straight line across the water near the ski) the
      // picture of the sea bed comes from one place only: the screen's, looked up a little to the side by the waves as
      // before (not the bent point here and the straight one there, which doubled what was under the water and drew a
      // seam where they met). The trace gives how far the light went through the water (the tint), and the colour where
      // the screen has nothing behind the surface (a hull in the way, off the edge)
      if(uRefr > 0.5){
        vec2 s0 = gl_FragCoord.xy*uRefrPx.xy; float zs = linZ(gl_FragCoord.z);
        vec2 s1 = clamp(s0 + n.xz*0.05*clamp(depth*0.8, 0.0, 1.0)/(1.0 + zs*0.04), vec2(0.002), vec2(0.998));
        if(linZ(texture(uRefrDep, s1).r) < zs || !under(s1, vP.y)) s1 = s0;
        if(linZ(texture(uRefrDep, s1).r) > zs + 0.05 && under(s1, vP.y)) src = texture(uRefrTex, s1).rgb;
      }
      vec3 keep = exp(-thick*vec3(0.42, 0.11, 0.085));
      body = src*keep + body*(1.0 - dot(keep, vec3(0.3333)));
    }
  }
  if(!rtR && uRefr > 0.5){
    vec2 s0 = gl_FragCoord.xy*uRefrPx.xy; float zs = linZ(gl_FragCoord.z);
    vec2 s1 = clamp(s0 + n.xz*0.05*clamp(depth*0.8, 0.0, 1.0)/(1.0 + zs*0.04), vec2(0.002), vec2(0.998));
    float z1 = linZ(texture(uRefrDep, s1).r); if(z1 < zs || !under(s1, vP.y)){ s1 = s0; z1 = linZ(texture(uRefrDep, s0).r); }
    float thick = clamp(z1 - zs, 0.0, 60.0);
    vec3 keep = exp(-thick*vec3(0.42, 0.11, 0.085));
    if(under(s1, vP.y)) body = texture(uRefrTex, s1).rgb*keep + body*(1.0 - dot(keep, vec3(0.3333)));   // (3.7.6 nothing under the water to see there: the water's own colour)
  }
#endif
#ifdef FCF_WSIM
  vec3 mir = sky*mix(0.55,1.0,sh);
  if(uRefr > 0.5 && uSSR > 0.5){ vec4 rr = seaSSR(vP, R); mir = mix(mir, rr.rgb, rr.w); }
  vec3 col = mix(body, mir, F);
#else
  vec3 col = mix(body, sky*mix(0.55,1.0,sh), F);
#endif
  // shoreline foam, animated
  float fo = 1.0-smoothstep(0.0, 0.45, depth);
  float foam = fo*smoothstep(0.42, 0.75, vnoise(vP.xz*1.6 + vec2(uTime*0.4,0.0)) + fo*0.5 + 0.15*sin(depth*9.0 - uTime*2.5));
  col = mix(col, vec3(0.9)*(ambient(n)+uSunCol*0.6*sh), clamp(foam + crest*crest*0.6,0.0,1.0)*0.85);
  float a = clamp(depth*1.1+0.25, 0.0, 1.0);
#ifdef FCF_WSIM
  a = max(a, max(step(0.5, uRefr), rtR ? 1.0 : 0.0));   // (with refraction the sea is drawn solid: what is behind it is already in its colour)
#endif
  finish(applyFog(col, vP), a);
}
)";

static const char* FS_PART = R"(
in vec3 vP; in vec2 vUV; in vec4 vC; in vec2 vMisc;
void main(){
  float r = length(vUV); if(r > 1.0) discard;
  float nz = fbm(vUV*1.7 + vMisc.x*31.0);
  float a = (1.0-smoothstep(0.25, 1.0, r + (nz-0.5)*0.7))*vC.a*smoothstep(-1.0, -0.3, vUV.y);
  vec3 c = vC.rgb;
  if(vMisc.y < 0.5) c *= (ambient(vec3(0.0,1.0,0.0)) + uSunCol*0.45)*(0.75+0.5*nz);
  float d = length(vP-uCamPos); float f = 1.0-exp(-d*uFogDen);
  c = mix(c, uSkyHor, f*(1.0-vMisc.y));
  if(uHDR < 0.5) c = tonemap(c);
  oCol = vec4(c*a, a*(1.0-vMisc.y));
}
)";

#ifdef FCF_RT
// 3.6.10.73 the ray-tracing G-buffer (rt.h): the world position and normal of what the camera sees, at the trace's size
static const char* FS_GBUF = "#version 330 core\n" R"(
in vec3 vP, vN, vC; in vec2 vUV; in float vMat;
layout(location=0) out vec4 oPos; layout(location=1) out vec4 oNrm;
uniform vec3 uCamPos;
// 3.7.3 (the user: a black band across the road ahead, the light changing in a line) the normal is turned to the side of
// the surface the camera sees, found from the surface itself (its slope across the pixel), not from the stored normal
// against the line of sight: far off, seen edge on, that test could pick the wrong side of the road (its triangles are
// wound facing down), so the road ahead faced away from the sun and the trace left it in shadow
void main(){ vec3 n = normalize(vN), g = cross(dFdx(vP), dFdy(vP)); float gl = length(g);
  if(gl > 1e-12){ g /= gl; if(dot(g, uCamPos - vP) < 0.0) g = -g; if(dot(n, g) < 0.0) n = -n; } else if(dot(n, uCamPos - vP) < 0.0) n = -n;
  oPos = vec4(vP, 1.0); oNrm = vec4(n, 0.0); }
)";
#endif
static const char* FS_DEPTH = R"(
void main(){ oCol = vec4(1.0); }
)";

static const char* FS_UI_FULL = R"(#version 330 core
in vec2 vUV; in vec4 vC; uniform sampler2D uFont; out vec4 oCol;
// 3.6.10.61 text from the font's distance field (base.h UI::glyph): 0.5 is the letter's edge. A letter: its fill, ringed
// by a thin dark outline so it reads over anything; its shadow (u past 1.5): wider and soft. vUV.x < -0.5: a solid quad
void main(){
  if(vUV.x < -0.5){ oCol = vC; return; }
  bool sh = vUV.x > 1.5; float d = texture(uFont, vec2(vUV.x - (sh ? 2.0 : 0.0), vUV.y)).r, w = max(fwidth(d), 1e-4)*0.75;
  if(sh){ oCol = vec4(vC.rgb, vC.a*smoothstep(0.22, 0.5, d)*0.85); return; }
  float fill = smoothstep(0.5 - w, 0.5 + w, d), edge = smoothstep(0.41 - w, 0.41 + w, d);
  oCol = vec4(mix(vec3(0.03, 0.03, 0.04), vC.rgb, fill), vC.a*edge);
}
)";

static const char* FS_MARK = R"(
in vec3 vP; in vec2 vUV; in vec4 vC; in vec2 vMisc;
void main(){
  float e = vMisc.y > 0.5 ? 1.0 - smoothstep(0.25, 1.0, length(vUV)) : 1.0 - smoothstep(0.5, 1.0, abs(vUV.x));   // misc.y = 1: a soft round patch (the shadow where a car meets the ground)
  vec3 c = vC.rgb*(ambient(vec3(0.0,1.0,0.0)) + uSunCol*0.5); finish(applyFog(c, vP), vC.a*e);
}
)";

// 3.6.10.66 volumetric fog (the user: something nobody else has). Before, on HIGH every surface drawn walked its own 14 steps
// of air for the light in it (a building drawn over a road paid twice). Now, once a frame and at half the screen's size, each
// pixel's line of sight is walked in 24 steps from the depth buffer: through the haze, and through banks of fog that drift
// on the wind down the streets (two layers of 3D noise, thickest at street level, gone 30 m up). The sun lights the air
// where its shadow map says it reaches (shafts between buildings), the sky lights the banks softly from all round, and at
// night the street lamps, the other cars' beams and your own headlights light them. rgb: the light gathered, a: how much
// of what's behind still shows through the banks (the haze's own dimming stays in applyFog)
static const char* FS_VOLFOG = R"(
in vec2 vNdc; out vec4 oF;
uniform sampler2D uVDep; uniform mat4 uVInv; uniform float uBankK; uniform vec2 uWind;
uniform int uRtFog; uniform sampler2D uRtFogT;   // 3.7.2 the fog's light traced (trace.comp traceFog): 1 the share of this line of sight the sun reaches, 2 the share of the lamps' and beams' glow that gets through
float h1(float n){ return fract(sin(n)*43758.5453); }
float vn3(vec3 p){ vec3 i = floor(p), f = fract(p); f = f*f*(3.0-2.0*f); float n = dot(i, vec3(1.0, 57.0, 113.0));
  return mix(mix(mix(h1(n), h1(n+1.0), f.x), mix(h1(n+57.0), h1(n+58.0), f.x), f.y), mix(mix(h1(n+113.0), h1(n+114.0), f.x), mix(h1(n+170.0), h1(n+171.0), f.x), f.y), f.z); }
float bankAt(vec3 p){
  vec3 q = p*vec3(0.028, 0.06, 0.028) + vec3(uWind.x, 0.0, uWind.y)*uTime*0.03 + vec3(0.0, uTime*0.012, 0.0);
  float n = vn3(q)*0.62 + vn3(q*2.31 + vec3(3.1, 1.7, 5.3))*0.38;
  return smoothstep(0.38, 0.72, n)*exp(-max(p.y - uFogBase + 1.0, 0.0)/10.0);
}
void main(){
  vec2 uv = vNdc*0.5 + 0.5; float z = texture(uVDep, uv).r;
  vec4 h = uVInv*vec4(vNdc, z*2.0 - 1.0, 1.0); vec3 wp = h.xyz/h.w, rd = wp - uCamPos; float d = length(rd); rd /= max(d, 1e-3); if(z >= 0.99999) d = 400.0;
  const int N = 24; float L = min(d, 220.0), dt = L/float(N), t = dt*ign(gl_FragCoord.xy);
  float cs = dot(rd, uSunDir), g = 0.62, ph = (1.0 - g*g)/(12.566*pow(1.0 + g*g - 2.0*g*cs, 1.5));
  float haze = (0.0012 + uFogDen*(1.5 + 5.0*uFogNoise))*(1.0 - uSpace)*(1.0 - 0.7*uOvercast), head = uNight*uHeadOn;
  vec3 amb = (uSkyHor*0.5 + uSkyTop*0.3)*(1.0 - 0.6*uNight), acc = vec3(0.0); float T = 1.0;
  float rf = uRtFog > 0 ? texture(uRtFogT, uv).a : 1.0;
  for(int i = 0; i < N; i++){
    vec3 p = uCamPos + rd*t; float b = uBankK*bankAt(p), w = exp(-haze*t)*dt*haze;
#ifdef FCF_GLAPI
    if(uZones > 0){ float k = 1.0 - 0.95*indoorK(p); b *= k; w *= k; }   // (4.0 the air in a room: none of the outside's fog or haze)
#endif
    vec3 sun = uSunCol*(ph*(uRtFog == 1 ? rf : sunVis(p))), lit = vec3(0.0);
    if(uNight > 0.5){ vec4 l = lampAt(lampCell(p.xz)); vec3 Ld = l.xyz - p; lit += LAMPC*(l.w*90.0*lampGlow(Ld, max(dot(Ld, Ld), 1e-3))*1.5);
      for(int k = 0; k < 4; k++) lit += vec3(1.0, 0.93, 0.78)*(carBeam(k, p)*0.9/22.0*4.0); }
    if(head > 0.0){ vec3 Lh = p - uHeadPos; float dh = length(Lh); lit += vec3(1.0, 0.93, 0.78)*(head*smoothstep(0.80, 0.97, dot(Lh/max(dh, 0.01), uHeadDir))*0.9/(1.0 + 0.012*dh*dh)*4.0); }
    if(uRtFog == 2) lit *= rf;
    acc += T*((sun + lit)*w + (sun*0.5 + amb + lit*0.6)*(b*dt));
    T *= exp(-b*dt); t += dt;
  }
  oF = vec4(acc, T);
}
)";
static const char* FS_VOLCOMP = R"(#version 330 core
in vec2 vNdc; out vec4 o; uniform sampler2D uVolT;
void main(){ o = texture(uVolT, vNdc*0.5 + 0.5); }
)";

// the showdown's ring: a wall of light. vUV.x runs round it in metres, vUV.y from the ground (0) to its top (1); vMisc.y = 1 while it is closing in
static const char* FS_RING = R"(
in vec3 vP; in vec2 vUV; in vec4 vC; in vec2 vMisc;
void main(){
  float u = vUV.x, v = vUV.y;
  float bars = smoothstep(0.30, 0.5, abs(fract(u*0.35 - uTime*0.5 + v*1.6) - 0.5));       // slanted bands sliding round the wall
  float lines = smoothstep(0.90, 1.0, fract(v*5.0 - uTime*0.3));                           // thin lines climbing it
  float foot = exp(-v*11.0), fade = pow(clamp(1.0 - v, 0.0, 1.0), 1.5);
  float d = length(vP - uCamPos), near = 1.0 - smoothstep(6.0, 45.0, d);                   // it thickens as you come up to it
  float a = (0.05 + 0.16*bars + 0.30*lines + 1.5*foot)*fade*vC.a*(0.45 + 0.55*near);
  vec3 c = vC.rgb*(1.0 + 2.0*foot)*(1.0 + vMisc.y*0.35*sin(uTime*10.0));
  c = mix(c, uSkyHor, (1.0 - exp(-d*uFogDen))*0.5);
  if(uHDR < 0.5) c = tonemap(c);
  oCol = vec4(c*a, 0.0);
}
)";

// the undersea tunnel's glass: what you see through it is the sea. vUV.x runs along the tunnel in metres, vUV.y round the
// arch (0 at one sill, 0.5 overhead, 1 at the other); vMisc.x is how deep under the surface this point
// is. Blue-green deepening with depth, the sun's caustics rippling over it, shafts of light,.
// Drawn premultiplied over the world: the seabed, the fish and the surface above show through, dimmed and tinted.
static const char* FS_GLASS = R"(
in vec3 vP; in vec2 vUV; in vec4 vC; in vec2 vMisc;
void main(){
  // where the sea's surface meets the glass: a gentle swell, the same one-ish as the sea outside
  float wl = 0.22*sin(vP.x*0.40 + uTime*1.3) + 0.18*sin(vP.z*0.33 - uTime*1.1);
  float under = smoothstep(wl + 0.05, wl - 0.05, vP.y), depth = max(wl - vP.y, 0.0), k = clamp(depth/28.0, 0.0, 1.0);
  vec3 water = mix(vec3(0.07, 0.38, 0.44), vec3(0.012, 0.11, 0.17), k)*(0.55 + 0.25*(uSunCol.r + uSunCol.g + uSunCol.b)/3.0);
  vec2 q = vP.xz*0.32;
  float c1 = sin(q.x + uTime*1.1 + sin(q.y*1.3 + uTime*0.7)) + sin(q.y*1.1 - uTime*0.9 + sin(q.x*1.7 - uTime*0.5));
  float c2 = sin((q.x + q.y)*1.7 + uTime*1.6)*sin((q.x - q.y)*1.4 - uTime*1.2);
  float caus = (pow(clamp(1.0 - abs(c1)*0.55, 0.0, 1.0), 6.0) + 0.5*pow(clamp(1.0 - abs(c2), 0.0, 1.0), 8.0))*exp(-depth*0.06);
  float shaft = pow(0.5 + 0.5*sin(vUV.x*0.11 + vP.y*0.05 + uTime*0.25), 6.0)*0.5*exp(-depth*0.05);
  vec3 cw = water*(1.0 + 1.4*caus) + vec3(0.25, 0.45, 0.42)*shaft*uSunCol.g*0.4;
  float aw = mix(0.84, 0.62, sin(vUV.y*3.14159))*(0.9 + 0.1*k) - 0.15*caus;   // low down the arch you look out through more water than overhead
  // above it: clear glass, just a hint of tint and a sheen
  vec3 ca = vec3(0.55, 0.70, 0.75)*0.10 + uSkyHor*0.04; float aa = 0.10;
  vec3 c = mix(ca, cw, under); float a = mix(aa, aw, under);
  // the waterline itself: a bright band with a little froth, wobbling along
  float band = exp(-abs(vP.y - wl)*7.0)*(0.75 + 0.25*sin(vUV.x*2.3 + uTime*3.0));
  c += vec3(0.75, 0.92, 0.95)*band*0.9; a = max(a, band*0.8);
  float frame = 1.0 - smoothstep(0.0, 0.012, abs(fract(vUV.x*0.1 + 0.5) - 0.5));                        // thin window joins: one every 10 m, nothing along the arch
  c = mix(c, vec3(0.05, 0.06, 0.07), frame*0.9); a = mix(a, 0.96, frame);
  if(uHDR < 0.5) c = tonemap(c);
  oCol = vec4(c*a, a);
}
)";

// post chain. uMode 0: bright pass + downsample, 1: gaussian blur, 2: final composite
static const char* FS_POST = R"(#version 330 core
in vec2 vNdc; out vec4 oCol;
uniform sampler2D uTex, uBloom; uniform int uMode; uniform vec2 uDir, uPx; uniform float uBright, uBlur, uCA, uFlash, uVig, uSat, uRain, uTime, uFxaa; uniform vec3 uFlashCol;
uniform float uScope, uAsp, uWideOn; uniform vec2 uScopeEye; uniform sampler2D uWide;
// 3.6.10.56 motion blur and depth of field. Each pixel back into the world (uInvVP, from the depth when there is one:
// uHasDep; without, as if at the far plane: then only the camera's turning blurs, which needs no depth) and on into
// last frame's view (uPrevVP): the difference is how far it moved on the screen. You stay sharp (you ride along with
// the camera): with depth, whatever is within uCarR of you; without, your spot on the screen (uCarUV). Depth of field: out of focus by how far from uFocus (m) it lies.
uniform sampler2D uDep; uniform mat4 uInvVP, uPrevVP; uniform vec3 uEye, uCarPos; uniform vec2 uCarUV; uniform float uMB, uDof, uFocus, uHasDep, uCarR;   // (2.9.9.27 the AK's scope: how far in, the picture's width/height, where your eye sits off the scope's axis)
// 2.9.9.27 the scope's eyepiece, seen from your eye: a 3D ring of black anodised metal round the glass (lit from above,
// a bright machined lip at the glass, a knurled rubber cup beyond, all a touch out of focus as they're so close).
// (only built-ins the 360's shader compiler takes: no atan, no cos; mix/step for choices)
float scopeAng(vec2 p){   // the angle round the scope's axis, a polynomial (atan2 to about 0.01 rad)
  float ax = abs(p.x), ay = abs(p.y), a = min(ax, ay)/max(max(ax, ay), 1e-5), s2 = a*a;
  float r = ((-0.0464965*s2 + 0.1593142)*s2 - 0.3276228)*s2*a + a;
  r = mix(r, 1.5707963 - r, step(ax, ay)); r = mix(r, 3.1415927 - r, step(p.x, 0.0)); return r*(1.0 - 2.0*step(p.y, 0.0));
}
vec3 scopeRing(vec2 p, float r, float R, vec3 bg){
  float t = clamp((r - R)/(R*0.24), 0.0, 1.0); vec2 rd = p/max(r, 1e-4);
  float lip = 1.0 - step(0.18, t), cup = step(0.55, t);
  float prof = mix(1.5708 + (t - 0.18)/0.82*1.5708, t/0.18*1.5708, lip);   // (the lip rises steeply, then the body curves away)
  vec3 n = normalize(vec3(-rd*sin(prof + 1.5708)*1.2, sin(prof) + 0.15)), L = normalize(vec3(-0.35, 0.75, 0.6)), H = normalize(L + vec3(0.0, 0.0, 1.0));
  float dif = max(dot(n, L), 0.0), spc = pow(max(dot(n, H), 0.0), mix(18.0, 60.0, lip));
  float kn = mix(1.0, 0.65 + 0.35*smoothstep(-0.3, 0.3, sin(scopeAng(p)*72.0)), cup);   // (the rubber eye cup's ridges)
  vec3 base = mix(mix(vec3(0.045, 0.045, 0.05), vec3(0.03, 0.03, 0.03), cup), vec3(0.16, 0.16, 0.17), lip);
  vec3 c = (base*(0.25 + 1.1*dif) + vec3(0.9, 0.92, 1.0)*spc*mix(mix(0.35, 0.08, cup), 0.8, lip))*kn;
  return mix(c, bg, smoothstep(0.75, 1.0, t));   // (the cup's edge, soft, into the blurred world beyond)
}
uniform float uThermal;   // 5.7.0 seeing through the IR scope (kit.h): the picture in heat
uniform vec4 uIRApex, uIRDir; uniform float uIRK;   // 5.8.0 the IR goggles' cone: where it starts and how far it reaches, which way and how wide (its cosine), how far on
uniform vec4 uHolo; uniform float uHoloK;   // 5.7.2 the holographic sight's amber glass: its window's middle (0 to 1), half width and height as shares of the height, and how far up it is
uniform vec3 uHeat;   // 5.7.2 only inside the scope: its circle's centre (0 to 1) and radius (a share of the height)
vec3 tonemap(vec3 c){ c *= 0.64*(uBright > 0.01 ? uBright : 1.0); c = (c*(2.51*c+0.03))/(c*(2.43*c+0.59)+0.14); return pow(clamp(c,0.0,1.0), vec3(1.0/2.2)); }
// Edge smoothing after the tone map (FXAA). Multisampling averages the picture while it is still in its full range of
// brightness, so an edge between something very bright (a lit window, the sky, a lamp) and something dark stays
// jagged once it is tone-mapped. This finds such edges in the finished picture and blends along them.
vec3 fin(vec2 p){ return tonemap(texture(uTex, p).rgb + texture(uBloom, p).rgb*0.38); }
float lum(vec3 c){ return dot(c, vec3(0.299, 0.587, 0.114)); }
#ifdef FCF_GLAPI
// 6.7 bent air (game/warp.h): eight things at most, each a line on the screen (uWarpA: its ends, x times the picture's shape), how wide at each
// end, how strong and what (uWarpB: 0 a laser's rod of air, 1 a blast's ring, 2 hot air), and one over how far off (uWarpC). How far p's picture is moved
uniform vec4 uWarpA[8], uWarpB[8], uWarpC[8]; uniform float uWarpN;
float wNoise(vec2 p){ vec2 i = floor(p), f = fract(p); f = f*f*(3.0 - 2.0*f); vec4 h = fract(sin(vec4(dot(i, vec2(127.1, 311.7)), dot(i + vec2(1.0, 0.0), vec2(127.1, 311.7)), dot(i + vec2(0.0, 1.0), vec2(127.1, 311.7)), dot(i + vec2(1.0, 1.0), vec2(127.1, 311.7))))*43758.5453); return mix(mix(h.x, h.y, f.x), mix(h.z, h.w, f.x), f.y) - 0.5; }
vec2 warpAt(vec2 uv){
  vec2 P = vec2(uv.x*uAsp, uv.y), s = vec2(0.0); float inv = 0.0;
  if(uHasDep > 0.5){ vec4 wp = uInvVP*vec4(uv*2.0 - 1.0, texture(uDep, uv).r*2.0 - 1.0, 1.0); inv = 1.0/max(length(wp.xyz/wp.w - uEye), 0.05); }
  for(int i=0;i<8;i++){ if(float(i) >= uWarpN) break;
    vec2 a = uWarpA[i].xy, ab = uWarpA[i].zw - a; float h = clamp(dot(P - a, ab)/max(dot(ab, ab), 1e-7), 0.0, 1.0); vec2 v = P - a - ab*h; float d = length(v), r = max(mix(uWarpB[i].x, uWarpB[i].y, h), 1e-4), k = uWarpB[i].z, kind = uWarpB[i].w; vec2 n = v/max(d, 1e-5);
    float open = 1.0 - smoothstep(1.02, 1.25, inv/max(mix(uWarpC[i].x, uWarpC[i].y, h), 1e-5));   // (nearer than it: in front, not bent)
    if(kind < 0.5){ float x = d/r; if(x < 1.0){ float e = (1.0 - x*x); s += n*r*k*open*(1.15*x*e*e - 0.10*e*sin(x*16.0 - uWarpC[i].z*42.0)); } }   // (a rod of glass: what is behind is pulled in toward it, with ripples running out)
    else if(kind < 1.5){ float w = 0.05 + r*0.22, x = (d - r)/w; s += n*w*k*open*0.85*x*exp(-x*x*1.4) + n*w*k*open*0.35*exp(-x*x*2.0); }
    else { float x = d/r; if(x < 1.0){ vec2 q = P*(5.0/r); float t = uTime*3.2; s += vec2(wNoise(q + vec2(0.0, -t*2.0)), wNoise(q.yx*1.1 + vec2(-t*1.7, 9.0)))*r*k*open*0.22*(1.0 - x)*(1.0 - x)*4.0*(1.0 - 0.6*h); } }
  }
  float m = length(s); s *= min(1.0, 0.16/max(m, 1e-5));
  if(uHasDep > 0.5){ vec2 q = clamp(uv + s/vec2(max(uAsp, 0.1), 1.0), vec2(0.001), vec2(0.999)); vec4 wq = uInvVP*vec4(q*2.0 - 1.0, texture(uDep, q).r*2.0 - 1.0, 1.0); s *= smoothstep(1.4, 2.4, length(wq.xyz/wq.w - uEye))*(1.0 - smoothstep(0.45, 0.70, inv)); }   // 6.9.2 (the user: "the lensing distorting is effecting the rim of the rifle sight") what is in your hands is never bent, nor dragged into what is
  return s;
}
#endif
uniform float uAmbT, uSeaY, uSeaOn;   // 5.8.1 the heat views: the world's own warmth (night cooler), where the sea is (cold), whether there is one
float heatAt(vec2 h){   // 5.8.1 (the user: "Should the effect be light dependant?" No): how warm what is at h is, 0 cold to 1 hot, from what
  // it is rather than how lit it is. Solid things wrote their temperature in the alpha (FS_COMMON finish, 0.9 to 0.99), the
  // rest is the world's own warmth; flame and lamps (very bright) are hot; the sky and the sea cold; edges a little
  // brighter from the depth, as an infrared camera's picture shows shapes
  vec4 s = texture(uTex, h); float t = s.a > 0.898 && s.a < 0.995 ? (s.a - 0.9)/0.09 : uAmbT;
  t = max(t, 0.92*smoothstep(5.0, 14.0, dot(s.rgb, vec3(0.3, 0.59, 0.11))));
#ifdef FCF_GLAPI
  if(uHasDep > 0.5){   // (GL and Vulkan only: the 360's pixel shader has no registers to spare, and no heat views)
    vec2 px = uPx; float dz = texture(uDep, h).r;   // (uPx: a pixel, the final pass's; the depth is the scene's size)
    vec4 wp = uInvVP*vec4(h*2.0 - 1.0, dz*2.0 - 1.0, 1.0); wp /= wp.w;
    if(uSeaOn > 0.5 && wp.y < uSeaY + 0.3) t = min(t, 0.08);
    vec4 wr = uInvVP*vec4((h + vec2(px.x, 0.0))*2.0 - 1.0, texture(uDep, h + vec2(px.x, 0.0)).r*2.0 - 1.0, 1.0); wr /= wr.w;
    vec4 wu = uInvVP*vec4((h + vec2(0.0, px.y))*2.0 - 1.0, texture(uDep, h + vec2(0.0, px.y)).r*2.0 - 1.0, 1.0); wu /= wu.w;
    float d = length(wp.xyz - uEye), g = max(abs(length(wr.xyz - uEye) - d), abs(length(wu.xyz - uEye) - d))/max(d, 0.1);
    t += 0.14*smoothstep(0.012, 0.06, g);
    vec2 cell = floor(wp.xz*1.5 + wp.y*0.7); t += 0.035*(fract(sin(dot(cell, vec2(12.9898, 78.233)))*43758.5453) - 0.5);   // (a faint grain, from where it is in the world)
    if(dz > 0.99995) t = 0.02;   // (the sky: cold. One return only: the 360's compiler takes no early ones)
  }
#endif
  return clamp(t, 0.0, 1.0);
}
vec3 heatPal(float t){   // (cold black and blue, warm purple and orange, hot yellow and white)
  return t < 0.25 ? mix(vec3(0.0, 0.0, 0.02), vec3(0.05, 0.05, 0.35), t/0.25) : t < 0.5 ? mix(vec3(0.05, 0.05, 0.35), vec3(0.55, 0.05, 0.5), (t - 0.25)/0.25) : t < 0.75 ? mix(vec3(0.55, 0.05, 0.5), vec3(1.0, 0.55, 0.05), (t - 0.5)/0.25) : mix(vec3(1.0, 0.55, 0.05), vec3(1.0, 1.0, 0.9), (t - 0.75)/0.25);
}
void main(){
  vec2 uv = vNdc*0.5+0.5;
  if(uMode==0){
    vec3 c = (texture(uTex, uv+uDir*vec2(1,1)).rgb + texture(uTex, uv+uDir*vec2(-1,1)).rgb + texture(uTex, uv+uDir*vec2(1,-1)).rgb + texture(uTex, uv+uDir*vec2(-1,-1)).rgb)*0.25;
    float l = max(c.r, max(c.g, c.b)); oCol = vec4(min(c*smoothstep(2.0, 5.0, l), vec3(10.0)), 1.0);
  } else if(uMode==1){
    vec3 c = texture(uTex, uv).rgb*0.227;
    c += (texture(uTex, uv+uDir*1.385).rgb + texture(uTex, uv-uDir*1.385).rgb)*0.316;
    c += (texture(uTex, uv+uDir*3.231).rgb + texture(uTex, uv-uDir*3.231).rgb)*0.070;
    oCol = vec4(c, 1.0);
  } else {
    float wetm = 0.0;
    if(uRain > 0.01){                                                        // drops on the lens: each bends the picture behind it
      for(int L = 0; L < 2; L++){
        float sc = L == 0 ? 6.0 : 11.0; vec2 q = uv*vec2(sc*1.78, sc) + vec2(0.0, uTime*(L == 0 ? 0.035 : 0.08)); vec2 id = floor(q), f = fract(q) - 0.5;
        float h = fract(sin(dot(id + float(L)*7.0, vec2(127.1, 311.7)))*43758.5453), life = fract(uTime*(0.10 + 0.18*h) + h*7.0);
        vec2 dd = f - (vec2(fract(h*17.0), fract(h*31.0)) - 0.5)*0.6; float r = length(dd), rad = (0.07 + 0.10*h)*(1.0 - life*0.7)*step(h, 0.30*uRain);
        float k = rad > 0.0 ? 1.0 - smoothstep(rad*0.35, rad, r) : 0.0;
        uv -= dd*k*0.55/sc; wetm += k*(1.0 - life);
      }
    }
    vec2 wv = vec2(0.0);
#ifdef FCF_GLAPI
    if(uWarpN > 0.5){ wv = warpAt(uv)/vec2(max(uAsp, 0.1), 1.0); uv = clamp(uv + wv, vec2(0.001), vec2(0.999)); wv *= 0.16; }   // (6.7 and the colours part a little where it bends)
#endif
    vec2 d = uv - vec2(0.5, 0.54); float m = smoothstep(0.10, 0.70, length(d)); vec3 c = vec3(0.0);
    vec2 mv = vec2(0.0); float coc = 0.0;
    if(uMB + uDof > 0.0){
      float dz = uHasDep > 0.5 ? texture(uDep, uv).r : 1.0;
      vec4 wp = uInvVP*vec4(uv*2.0 - 1.0, dz*2.0 - 1.0, 1.0); wp /= wp.w;
      vec4 pp = uPrevVP*vec4(wp.xyz, 1.0); vec2 puv = pp.xy/pp.w*0.5 + 0.5; float dist = length(wp.xyz - uEye);
      float keep = uHasDep > 0.5 ? smoothstep(uCarR, uCarR*1.8, length(wp.xyz - uCarPos)) : smoothstep(0.09, 0.22, length((uv - uCarUV)*vec2(uAsp, 1.0)));   // (you: your car, or you on foot, kept sharp)
      mv = (uv - puv)*uMB*keep; float ml = length(mv); mv *= min(1.0, 0.035/max(ml, 1e-5));
      coc = min(uDof*max(abs(dist - uFocus)/max(dist, 1.0) - 0.10, 0.0), 0.010);
    }
    vec2 dv = vec2(1.0, 0.0);
    const int N = 10;
    for(int i=0;i<N;i++){ vec2 o = d*uBlur*m*(float(i)/float(N-1)) + mv*(float(i)/float(N-1) - 0.5) + dv*(coc*sqrt((float(i) + 0.5)/float(N)))*vec2(1.0/max(uAsp, 0.1), 1.0);
      dv = vec2(dv.x*-0.7374 - dv.y*0.6755, dv.x*0.6755 + dv.y*-0.7374);   // (the next tap round a golden-angle spiral: the lens's disc)
      c.r += texture(uTex, uv-o-d*uCA-wv).r; c.g += texture(uTex, uv-o).g; c.b += texture(uTex, uv-o+d*uCA+wv).b; }
    c /= float(N);
    c += texture(uBloom, uv).rgb*0.38; c *= 1.0 + 0.10*wetm;
    c = tonemap(c);
    if(uFxaa > 0.5){
      float lNW = lum(fin(uv + vec2(-0.5,-0.5)*uPx)), lNE = lum(fin(uv + vec2(0.5,-0.5)*uPx)), lSW = lum(fin(uv + vec2(-0.5,0.5)*uPx)), lSE = lum(fin(uv + vec2(0.5,0.5)*uPx)), lM = lum(c);
      float lMin = min(lM, min(min(lNW, lNE), min(lSW, lSE))), lMax = max(lM, max(max(lNW, lNE), max(lSW, lSE)));
      if(lMax - lMin > max(0.035, lMax*0.11)){
        vec2 dir = vec2(-((lNW + lNE) - (lSW + lSE)), (lNW + lSW) - (lNE + lSE));
        float rcp = 1.0/(min(abs(dir.x), abs(dir.y)) + max((lNW + lNE + lSW + lSE)*0.03125, 0.0078125));
        dir = clamp(dir*rcp, vec2(-8.0), vec2(8.0))*uPx;
        vec3 a = 0.5*(fin(uv + dir*(1.0/3.0 - 0.5)) + fin(uv + dir*(2.0/3.0 - 0.5)));
        vec3 b = a*0.5 + 0.25*(fin(uv - dir*0.5) + fin(uv + dir*0.5)); float lb = lum(b);
        c = mix((lb < lMin || lb > lMax) ? a : b, c, smoothstep(0.0, 0.004, uBlur*m + uCA));   // (not where the speed blur is already smearing the picture)
      }
    }
    c *= 1.0 - uVig*dot(d,d)*1.5;
    c = mix(vec3(dot(c, vec3(0.3,0.59,0.11))), c, uSat);
    // 2.9.9.27 through the AK's scope: the glass bends the picture (pulled in at its edge, the colours parting there),
    // light breaks into a thin bright ring at the glass's rim, the coatings tint it and throw faint ghosts, and with your
    // eye off the axis the tube's shadow eats in from one side. Round it, the eyepiece itself, in 3D.
    // (last in main, so nothing of it is held through the blur above: the 360 has few registers. The 360 builds its own
    //  plainer scope between these markers: xenon/transform.py SCOPE_360)
    vec2 heatUV = uv;   // (5.8.1 where the heat is read: inside the rifle's scope, where its glass looks)
    // @scope-begin
    {
      float ks = smoothstep(0.55, 1.0, uScope);   // (the glass coming up to your eye, late in the move)
      vec3 sc = vec3(0.0);
      if(ks > 0.001){
        float R = 0.46*mix(2.6, 1.0, ks); vec2 p = (uv - 0.5)*vec2(uAsp, 1.0); float r = length(p), rn = r/R;
        if(rn < 1.0){
          float bend = 1.0 + 0.13*rn*rn*rn + 0.04*rn*rn, ca = 0.014*rn*rn;
          vec2 q = p*bend; vec2 uR = q*(1.0 + ca)/vec2(uAsp, 1.0) + 0.5, uG = q/vec2(uAsp, 1.0) + 0.5, uB = q*(1.0 - ca)/vec2(uAsp, 1.0) + 0.5;
          sc = vec3(texture(uTex, uR).r, texture(uTex, uG).g, texture(uTex, uB).b); heatUV = uG;
          sc = mix(sc, texture(uBloom, uG).rgb*1.6 + sc*0.3, smoothstep(0.80, 1.0, rn)*0.55);   // (softer toward the edge)
          sc += texture(uBloom, uG).rgb*0.38;
          sc = tonemap(sc)*vec3(0.95, 1.0, 0.97);   // (the coatings' green-blue cast)
          sc *= 1.0 - 0.35*smoothstep(0.55, 1.0, rn);
          float rim = smoothstep(0.955, 0.985, rn)*(1.0 - smoothstep(0.985, 1.0, rn));   // (light caught in the glass's edge)
          sc += rim*vec3(0.55, 0.62, 0.75)*(0.6 + 0.4*dot(p/max(r, 1e-4), vec2(-0.45, 0.89)));
          sc += vec3(0.0, 0.025, 0.0)*smoothstep(0.92, 0.98, rn);   // (a green fringe where the edge refracts)
          vec2 g1 = p/R - vec2(-0.32, 0.38); float gh = exp(-dot(g1, g1)*55.0); sc += vec3(0.05, 0.025, 0.07)*gh;   // (a ghost off the coatings, purple)
          float arc = exp(-pow((length(p/R - vec2(0.05, -0.08)) - 0.62)*22.0, 2.0))*smoothstep(0.1, 0.6, dot(normalize(p + 1e-5), vec2(-0.7, 0.7)));
          sc += vec3(0.02, 0.045, 0.03)*arc;   // (and a green arc of reflected light)
          float sh = length(p - uScopeEye*R*2.2)/R; sc *= 1.0 - smoothstep(0.86, 1.0, sh)*0.97;   // (the tube's shadow with your eye off the axis)
          sc = mix(sc, vec3(0.0), smoothstep(0.995, 1.0, rn));
        } else {
          vec3 bg = texture(uBloom, uv).rgb*0.012; if(uWideOn > 0.5) bg = tonemap(texture(uWide, uv).rgb)*0.62*vec3(0.97, 0.98, 1.0);   // (the 360 has no wide view: never sample it there)   // (the world past the scope, out of focus; else just dark)
          bg *= 1.0 - 0.35*smoothstep(0.3, 0.9, length(p)/max(uAsp*0.5, 0.5));   // (darker toward the screen's corners)
          sc = scopeRing(p, r, R, bg);
        }
      }
      c = mix(c, sc, smoothstep(0.0, 0.3, ks));
    }
    // @scope-end
    if(uHoloK > 0.001){   // 5.7.2 through the holo's glass (the user: "the yellow tinge enhancement"): amber, a little more contrast, inside its rounded window
      float rr = min(uHolo.z, uHolo.w)*0.3; vec2 q = abs((uv - uHolo.xy)*vec2(uAsp, 1.0)) - uHolo.zw + rr; float inside = 1.0 - smoothstep(-0.002, 0.002, length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - rr);
      vec3 am = clamp((c - 0.5)*1.12 + 0.5, 0.0, 1.0)*vec3(1.08, 1.0, 0.62) + vec3(0.04, 0.032, 0.0); c = mix(c, am, inside*uHoloK);
    }
#ifdef FCF_GLAPI
    if(uIRK > 0.001){   // 5.8.0 (the user: "a cone out to the world of infrared sight, just like the headlights ... but it's IR"): each
      // pixel back into the world from the depth; inside the goggles' cone, softly edged and fading at its far end, the
      // world in the same heat palette as the IR scope's
      float dz = texture(uDep, uv).r; vec4 wp = uInvVP*vec4(uv*2.0 - 1.0, dz*2.0 - 1.0, 1.0); wp /= wp.w;
      vec3 v = wp.xyz - uIRApex.xyz; float d = length(v), ca = dot(v, uIRDir.xyz)/max(d, 0.001);
      float rel = clamp((1.0 - ca)/(1.0 - uIRDir.w), 0.0, 1.0), reach = uIRApex.w*(0.22 + 0.78*(1.0 - rel*rel));   // (5.8.3 the user: "a rounded curve at the back of the cone": furthest along its middle, less far to its sides, so its end is a dome, not a straight line)
      float cone = smoothstep(uIRDir.w, uIRDir.w + 0.035, ca)*(1.0 - smoothstep(reach*0.88, reach, d))*smoothstep(0.4, 1.2, d)*uIRK;
      float t = heatAt(uv);
      vec3 pal = heatPal(t);
      c = mix(c, pal, cone);
    }
#endif
    if(uThermal > 0.001){   // 5.7.0 heat, last of all (after the scope, which took the picture afresh and lost it): how bright the
      // picture is, as an infrared camera's palette (5.8.1 from what things are, not their light: heatAt), its grain moving
      float t = heatAt(heatUV);   // (5.8.1 through the rifle's scope, where its glass looks)
      vec3 pal = heatPal(t);
      float gr = fract(sin(dot(uv*vec2(1733.0, 977.0) + uTime*37.0, vec2(12.9898, 78.233)))*43758.5453);
      float inside = 1.0 - smoothstep(uHeat.z*0.985, uHeat.z, length((uv - uHeat.xy)*vec2(uAsp, 1.0)));   // (5.7.2 the user: "only the purple and heat in the scope")
      c = mix(c, pal*(0.92 + 0.16*gr), inside*uThermal);   // (5.8.1 faded in once the scope is at your eye)
    }
    oCol = vec4(mix(c, uFlashCol, uFlash), 1.0);
  }
}
)";
