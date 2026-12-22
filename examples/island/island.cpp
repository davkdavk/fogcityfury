// island.cpp - a whole small game on the A12 Engine, with nothing of Fog City Fury in it.
// Drive round an island in a little buggy and gather its eight lanterns. Arrows or WASD, SPACE to jump, R back to the
// road, N the next island, ESC quits. Build: make island. It is here to be copied, and to prove the engine stands alone
// (a test builds and plays it).
#include "engine/a12.h"

struct Buggy { V3 pos, vel; float yaw = 0; bool grounded = false; };
struct Lantern { V3 pos; bool got = false; };
static Buggy me; static std::vector<Lantern> lanterns; static int island = 0, found = 0; static float clockT = 0, bump = 0;
struct Pedals { float gas = 0, steer = 0; bool jump = false; };

static void toRoad(int i) { const TS& s = W.ts[(size_t)i % W.ts.size()]; me = Buggy(); me.pos = V3(s.x, s.y + 0.5f, s.z); me.yaw = atan2f(s.tx, s.tz); }
static void begin(int which) {
    island = which % NTRACKS_ORIG; W.build(island); found = 0; clockT = 0; lanterns.clear();
    const int n = (int)W.ts.size(); for (int i = 0; i < 8; i++) { const TS& s = W.ts[(size_t)(n * (i + 0.5f) / 8)]; lanterns.push_back({ V3(s.x, s.y + 1.6f, s.z) }); }   // (along the road: always somewhere you can get to)
    toRoad(0);
}
static void step(const Pedals& in, float dt) {
    clockT += found < 8 ? dt : 0; const V3 ahead(sinf(me.yaw), 0, cosf(me.yaw)); const float speed = dot(me.vel, ahead);
    if (me.grounded) {   // drive: the push along the way it points, its sideways slide scrubbed off
        const V3 side(ahead.z, 0, -ahead.x); const float slide = dot(me.vel, side);
        me.vel = me.vel + ahead * ((in.gas * 14 - speed * 0.35f) * dt) - side * (slide * std::min(1.0f, 6 * dt));
        me.yaw -= in.steer * clampf(speed / 9, -1, 1) * 1.7f * dt; if (in.jump) { me.vel.y = 7; me.grounded = false; tone(220, 0.15f, 0.3f, 2, 300); }
    }
    me.vel.y -= 18 * dt; me.pos = me.pos + me.vel * dt; float hit = 0; if (W.collide(me.pos, me.vel, 1.0f, hit) && hit > 4) { bump = 1; tone(90, 0.12f, 0.4f, 1, -30); }
    const float g = W.ground(me.pos.x, me.pos.z, me.pos.y); const bool was = me.grounded; me.grounded = me.pos.y <= g + (was ? 0.35f : 0.02f) && me.vel.y < 6; if (me.grounded) { me.pos.y = g; me.vel.y = std::max(me.vel.y, 0.0f) * 0.0f; }
    if (me.pos.y < -1) toRoad(W.nearest(me.pos.x, me.pos.z));   // (into the sea: back on the road)
    for (Lantern& l : lanterns) if (!l.got && len(l.pos - me.pos) < 3.2f) { l.got = true; found++; tone(520 + found * 60.0f, 0.25f, 0.4f, 2, 200); }
    bump = std::max(0.0f, bump - dt * 3);
}
static Pedals driver() {   // it drives itself, for the test: along the road, looking a little ahead
    const int n = (int)W.ts.size(), i = W.nearest(me.pos.x, me.pos.z); const TS& t = W.ts[(size_t)(i + 14) % n]; float d = atan2f(t.x - me.pos.x, t.z - me.pos.z) - me.yaw; while (d > 3.14159f) d -= 6.28318f; while (d < -3.14159f) d += 6.28318f;
    Pedals p; p.steer = clampf(-d * 3, -1, 1); p.gas = fabsf(d) > 0.5f ? 0.25f : 0.8f; return p;
}

// ---- drawn with shaders of its own: the engine's meshes, one sun, some haze
static const char* VS = R"(#version 330 core
layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec3 aC; layout(location=3) in vec2 aUV; layout(location=4) in float aM;
uniform mat4 uVP, uModel; out vec3 vN, vC, vP; out float vM;
void main(){ vM = aM; vec4 p = uModel*vec4(aP, 1.0); vP = p.xyz; vN = mat3(uModel)*aN; vC = aC; gl_Position = uVP*p; }
)";
static const char* FS = R"(#version 330 core
precision highp float; in vec3 vN, vC, vP; in float vM; uniform vec3 uSun, uCam, uSky, uTint; uniform float uGlow; out vec4 o;
void main(){ vec3 n = normalize(vN); vec3 vK = abs(vM - 1.0) < 0.3 ? vec3(0.20, 0.20, 0.22) : vC;   // (1 is the road, whose colour is the shader's to give)
  float d = max(dot(n, uSun), 0.0), up = 0.5 + 0.5*n.y; vec3 c = vK*uTint*(vec3(1.0, 0.93, 0.8)*d*0.95 + mix(vec3(0.25, 0.22, 0.2), uSky, up)*0.55); c = mix(c, vK*uTint, uGlow);
  o = vec4(mix(c, uSky, 1.0 - exp(-length(vP - uCam)*(length(vP - uCam) > 1390.0 ? 1.0 : 0.0011))), 1.0); }
)";
static Mesh buggyMesh, lanternMesh, seaMesh, skyMesh; static Prog prog, uiProg; static UI ui; static plat::Display display;
static void meshes() {
    { MB m; m.abox(V3(0, 0.75f, 0), V3(0.75f, 0.25f, 1.4f), V3(0.95f, 0.35f, 0.12f), 0); m.abox(V3(0, 1.2f, -0.25f), V3(0.6f, 0.25f, 0.6f), V3(0.12f, 0.14f, 0.18f), 0);
      for (float x : { -0.85f, 0.85f }) for (float z : { -0.95f, 0.95f }) m.abox(V3(x, 0.4f, z), V3(0.18f, 0.4f, 0.4f), V3(0.08f, 0.08f, 0.09f), 0); buggyMesh.upload(m); }
    { MB m; m.abox(V3(0, 0, 0), V3(0.35f, 0.5f, 0.35f), V3(1.0f, 0.78f, 0.25f), 0); m.abox(V3(0, 0.62f, 0), V3(0.45f, 0.08f, 0.45f), V3(0.35f, 0.2f, 0.08f), 0); lanternMesh.upload(m); }
    { MB m; m.abox(V3(0, -1.2f, 0), V3(3000, 0.4f, 3000), V3(0.10f, 0.34f, 0.46f), 0); seaMesh.upload(m); }
    { MB m; m.abox(V3(0, 0, 0), V3(1400, 1400, 1400), V3(1, 1, 1), 0); skyMesh.upload(m); }   // (far enough off that the haze is all there is of it)
}
static void draw(int w, int h) {
    const V3 sky = W.def->skyHor * 0.75f + W.def->skyTop * 0.35f, back(-sinf(me.yaw), 0, -cosf(me.yaw)); static V3 eye; V3 want = me.pos + back * 9 + V3(0, 4.2f, 0); want.y = std::max(want.y, W.ground(want.x, want.z, want.y) + 1.2f); if (len(eye - want) > 40) eye = want; eye = eye + (want - eye) * 0.12f;
    gfx::use(0, w, h); gfx::depthTest(true); gfx::depthWrite(true); gfx::clear(true, true); gfx::blend(gfx::B_OFF);
    const M4 vp = mul(perspective(1.05f, (float)w / h, 0.3f, 2600), lookAt(eye, me.pos + V3(0, 1.4f, 0), V3(0, 1, 0)));
    prog.use(); prog.m4("uVP", vp); prog.v3("uSun", W.def->sun); prog.v3("uCam", eye); prog.v3("uSky", sky); prog.v3("uTint", V3(1, 1, 1)); prog.f1("uGlow", 0); prog.m4("uModel", translate(eye)); gfx::depthWrite(false); skyMesh.draw(); gfx::depthWrite(true); prog.m4("uModel", ident());
    W.terrain.draw(); W.props.draw(); seaMesh.draw(); prog.v3("uTint", V3(1, 1, 1) * (1 + bump)); prog.m4("uModel", mul(translate(me.pos), rotY(me.yaw))); buggyMesh.draw(); prog.v3("uTint", V3(1, 1, 1)); prog.f1("uGlow", 0.9f);
    for (const Lantern& l : lanterns) if (!l.got) { prog.m4("uModel", mul(translate(l.pos + V3(0, 0.25f * sinf(clockT * 2 + l.pos.x), 0)), rotY(clockT))); lanternMesh.draw(); }
    gfx::depthTest(false); gfx::depthWrite(false); gfx::blend(gfx::B_ALPHA); ui.H = 720; ui.W = 720.0f * w / h; char b[96]; snprintf(b, sizeof b, "LANTERNS %d OF 8", found); ui.text(30, 30, 4, V3(1, 0.85f, 0.4f), b); snprintf(b, sizeof b, "%s   %d:%04.1f", W.def->name, (int)clockT / 60, fmodf(clockT, 60)); ui.text(30, 72, 2.4f, V3(1, 1, 1), b);
    if (found == 8) ui.text(ui.W / 2, 300, 7, V3(1, 0.85f, 0.4f), "ALL FOUND", 1); ui.flush(uiProg);
}
int main(int argc, char** argv) {
    float sim = 0; const char* shot = nullptr; int first = 0; for (int i = 1; i < argc; i++) { std::string a = argv[i]; if (a == "--sim" && i + 1 < argc) sim = (float)atof(argv[++i]); else if (a == "--shot" && i + 1 < argc) shot = argv[++i]; else if (a == "--island" && i + 1 < argc) first = atoi(argv[++i]); }
    initTracks(); interior::init();
    if (sim > 0) { g_noGL = true; begin(first); for (int i = 0; i < (int)(sim * 60); i++) step(driver(), 1 / 60.0f); printf("{\"island\":%d,\"found\":%d,\"x\":%.2f,\"y\":%.2f,\"z\":%.2f,\"clock\":%.2f}\n", island, found, me.pos.x, me.pos.y, me.pos.z, clockT); return 0; }
    if (!plat::openDisplay(display, "Island", 1280, 720, true, false, 4) || !loadGL()) { fprintf(stderr, "This needs OpenGL 3.3.\n"); return 1; }
    gfx::init(); ui.init(); prog = makeProg("island", VS, "", FS); uiProg = makeProg("ui", VS_UI, "", FS_UI_FULL); meshes(); begin(first);
    bool ok = false; auto dev = plat::audioOpen(audioCB, ok); if (ok) plat::audioPause(dev, false);
    std::vector<plat::Event> ev; double last = plat::nowSec(), left = 0; bool quit = false; int frames = 0;
    while (!quit) { Pedals p; plat::pollEvents(ev); for (auto& e : ev) { if (e.type == plat::EV_QUIT) quit = true; if (e.type == plat::EV_KEY_DOWN && !e.repeat) { if (e.key == SDLK_ESCAPE) quit = true; if (e.key == SDLK_r) toRoad(W.nearest(me.pos.x, me.pos.z)); if (e.key == SDLK_n) begin(island + 1); } }
        const Uint8* k = SDL_GetKeyboardState(nullptr); p.gas = (float)(k[SDL_SCANCODE_UP] || k[SDL_SCANCODE_W]) - (float)(k[SDL_SCANCODE_DOWN] || k[SDL_SCANCODE_S]); p.steer = (float)(k[SDL_SCANCODE_RIGHT] || k[SDL_SCANCODE_D]) - (float)(k[SDL_SCANCODE_LEFT] || k[SDL_SCANCODE_A]); p.jump = k[SDL_SCANCODE_SPACE]; if (shot) p = driver();
        const double now = plat::nowSec(); left += shot ? 1 / 60.0 : std::min(0.1, now - last); last = now; while (left >= 1 / 60.0 - 1e-6) { step(p, 1 / 60.0f); left -= 1 / 60.0; }
        int w, h; plat::beginFrame(display, w, h); draw(w, h); if (shot && ++frames == 240) { writeBMP(shot, w, h); quit = true; } plat::endFrame(display); }
    plat::closeDisplay(display); return 0;
}
