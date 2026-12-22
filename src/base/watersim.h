#pragma once
// 3.6.10.3 the sea's ripples, simulated on the graphics card (HIGH, OpenGL 4.x). From the author's Quake 3 water mod
// (github.com/davkdavk/Quake3-Watermod: water_sim.comp and its tessellation shaders), made for an open sea:
//   - the wave equation on a grid of N x N cells of CELL metres (256 m across), in a compute shader (CS_WATER);
//   - the grid is a window that follows the camera: each step reads the last two steps where the water was, not where
//     the texel was, so the ripples stay put in the world as the window moves;
//   - land is still water of height 0, so ripples bounce off the shore; the window's edges soak them up;
//   - anything that lands in the water (ripple::add: cars, rockets, dolphins, wading) is a push on it, and so is a car
//     or a person moving through it (a wake).
// The swell (the rolling waves, VS_WATER / seaY) is not part of this and is unchanged: the game's physics reads that.
// The ripples are looks only. Drawn by pWaterT: tessellated near the camera, displaced by the swell and this.
#if !defined(FCF_GLES) && !defined(FCF_GFX_XSDK) && !defined(__EMSCRIPTEN__)   // (5.1 and on Vulkan: gfx::texStorageR32F and gfx::dispatch)
namespace wsim {
static const int N = 512; static const float CELL = 0.5f;
static gfx::Tex tex[3] = {}; static int org[3][2] = {}; static int cur = 1, prev = 0;
static Prog cs; static bool ready = false; static float acc = 0, lastT = -1;
struct Hit { float x, z, r, a; }; static std::vector<Hit> q;
static int steps = 0, hits = 0;   // test metrics
static bool cliOff = false;       // --nowsim: the sea as before, to compare
static bool cliNoRefr = false;    // --norefr: the simulated sea without its refraction and fish, to compare
static bool cliDrop = false; static float dropX = 0, dropZ = 0, dropT = 0;   // --wsplash x z (tests): something dropped in there every 0.8 s
static bool can() { return gl4on && detailHigh() && !g_noGL && !cliOff; }
static void splash(float x, float z, float r, float a) { if (q.size() < 64) q.push_back({ x, z, r, a }); }
static void init() {
    cs = makeCompute(CS_WATER);
#ifdef FCF_GFX_VK
    for (int i = 0; i < 3; i++) gfx::texStorageR32F(tex[i], N, N);
#else
    for (int i = 0; i < 3; i++) {
        tex[i] = gfx::gl::newTex(GL_TEXTURE_2D); GLuint n = gfx::gl::tex[tex[i]].name;
        glActiveTexture(gfx::gl::SCRATCH); glBindTexture(GL_TEXTURE_2D, n); glTexStorage2D(GL_TEXTURE_2D, 1, GL_R32F, N, N);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glClearTexImage(n, 0, GL_RED, GL_FLOAT, nullptr); glBindTexture(GL_TEXTURE_2D, 0);
    }
#endif
    ready = true;
}
// once a frame, before the sea is drawn: the window moved to the camera, the simulation stepped (60 a second, at most 4
// a frame). htex: the ground's heights (unit 2 afterwards, as the sea's shader wants it)
static void step(V3 cam, float now, gfx::Tex htex, float tide) {
    if (!ready) init();
    float dt = lastT < 0 || now < lastT ? 0 : std::min(now - lastT, 0.1f); lastT = now; acc += dt;
    int n = std::min(4, (int)(acc * 60)); acc -= n / 60.0f; if (acc > 0.1f) acc = 0;
    if (cliDrop) { dropT -= dt; if (dropT <= 0) { dropT = 0.8f; splash(dropX, dropZ, 1.6f, 0.45f); } }
    int nx = (int)floorf(cam.x / CELL) - N / 2, nz = (int)floorf(cam.z / CELL) - N / 2;
    cs.use(); gfx::bind(2, htex); cs.i1("uHeight", 2); cs.f1("uTide", tide); cs.f1("uK", 0.02f); cs.f1("uDamp", 0.995f);   // (uK: ripples at sqrt(uK) cells a step, about 4 m/s, as the drawn rings were)
    for (int s = 0; s < n; s++) {
        int next = 3 - cur - prev; char nm[12];
        for (int i = 0; i < 8; i++) { snprintf(nm, sizeof nm, "uHit[%d]", i);
            if (s == 0 && i < (int)q.size()) { cs.v4(nm, q[i].x, q[i].z, q[i].r, q[i].a); hits++; } else cs.v4(nm, 0, 0, 1, 0); }
        if (s == 0) q.erase(q.begin(), q.begin() + std::min<size_t>(8, q.size()));
#ifdef FCF_GFX_VK
        cs.i2("uShiftCur", nx - org[cur][0], nz - org[cur][1]); cs.i2("uShiftPrev", nx - org[prev][0], nz - org[prev][1]);
        cs.v4("uWin", nx * CELL, nz * CELL, CELL, 0);
        { const gfx::ImgArg a[3] = { { "uPrev", tex[prev] }, { "uCur", tex[cur] }, { "uNext", tex[next] } }; gfx::dispatch(cs.id, N / 8, N / 8, a, 3); }
#else
        glUniform2i(cs.L("uShiftCur"), nx - org[cur][0], nz - org[cur][1]); glUniform2i(cs.L("uShiftPrev"), nx - org[prev][0], nz - org[prev][1]);
        cs.v4("uWin", nx * CELL, nz * CELL, CELL, 0);
        glBindImageTexture(0, gfx::gl::tex[tex[prev]].name, 0, GL_FALSE, 0, GL_READ_ONLY, GL_R32F);
        glBindImageTexture(1, gfx::gl::tex[tex[cur]].name, 0, GL_FALSE, 0, GL_READ_ONLY, GL_R32F);
        glBindImageTexture(2, gfx::gl::tex[tex[next]].name, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_R32F);
        glDispatchCompute(N / 8, N / 8, 1); glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);
#endif
        org[next][0] = nx; org[next][1] = nz; prev = cur; cur = next; steps++;
#ifndef FCF_GFX_VK
        if (getenv("FCF_WSIM_DEBUG") && steps % 20 == 0) { std::vector<float> px(N * N); glActiveTexture(gfx::gl::SCRATCH); glBindTexture(GL_TEXTURE_2D, gfx::gl::tex[tex[cur]].name); glGetTexImage(GL_TEXTURE_2D, 0, GL_RED, GL_FLOAT, px.data());
            float mx = 0; int nz0 = 0; for (float v : px) { mx = std::max(mx, fabsf(v)); if (v != 0) nz0++; } fprintf(stderr, "wsim: step %d hits %d max %.4f nonzero %d win %d %d\n", steps, hits, mx, nz0, nx, nz); }
#endif
    }
}
// the newest step on a texture unit, and where its window is, for the sea's shaders
static void bindTo(Prog& p, int unit) {
    gfx::bind(unit, tex[cur]); p.i1("uSim", unit); p.v4("uSimWin", org[cur][0] * CELL, org[cur][1] * CELL, N * CELL, CELL);
}
}  // namespace wsim
#else
namespace wsim { static int steps = 0, hits = 0; static bool cliOff = false, cliDrop = false, cliNoRefr = false; static float dropX = 0, dropZ = 0; static bool can() { return false; } static void splash(float, float, float, float) {} }
#endif
