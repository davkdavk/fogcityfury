// skin.h - 2.9.9.22 smooth bodies for the people on foot (skinning, done on the CPU).
//
// The body's pose system (foot.h poseOf -> bodyMats) already works out a matrix for each of its ten parts in every
// pose it can take: torso, head, and each side's upper arm, forearm, thigh and shin. Drawn as they were, each part a
// rigid piece, they bend at hard creases. Here they're one body: the parts are put together in a standing pose (the
// bind pose), every vertex remembers the bone it belongs to, and the ones near a joint (neck, shoulders, elbows, hips,
// knees) lean on the bone the other side of it too, up to half and half at the joint itself. Each frame the vertices
// are moved by their bones' matrices (blended) and the body is drawn as one mesh. So every pose and animation there
// is bends smoothly, with nothing about the poses changed.
//
// 2.9.9.22 the arms and legs are each one unbroken tube now (shoulder to glove, hip to boot), weighted along their length
// across the elbow and knee and into the torso at the shoulder and hip: they bend like skin, with no caps at the joints.
//
// 2.9.9.29 on the graphics card. Each body is sent once, every vertex carrying its two bones and its weight packed into
// its material number (material + 8*bone0 + 128*bone1 + 0.9*weight1); each frame only the bones' matrices go, as
// uniforms uB0..uB29 (ten bones, three rows each), and the mesh vertex shaders (shaders.h VS_MESH, and the 360's
// lean_shaders WORLD_VS) bend it, with uSkin on. So the 360 has smooth bodies too, at any distance, and a body costs
// what a rigid one does. --cpuskin: the old way (bent on the CPU, sent each frame; PC). --noskin: the rigid parts.
namespace skin {

static const int NB = 10;
static const int PARENT[NB] = { -1, 0, 0, 2, 0, 4, 0, 6, 0, 8 };                       // (bodyMats' order)
static const float RAD[NB] = { 0, 0.10f, 0.12f, 0.09f, 0.13f, 0.10f, 0.12f, 0.09f, 0.13f, 0.10f };   // how far from its joint a part blends
struct SV { V3 p, n; int b0, b1; float w1; float r, g, b, u, v, mat; };   // (b0's weight 1 - w1, b1's w1)
static std::vector<SV> bind; static std::vector<uint32_t> idx; static M4 inv[NB]; static V3 joint[NB];
static bool built = false, on = true;
static std::vector<Mesh> meshes; static std::vector<float> doneAt; static std::vector<Vtx> scratch;
static int blended = 0, skinnedThisFrame = 0;   // (tests)
static const float FAR_M = 60;   // (--cpuskin: metres from the camera beyond which the rigid parts are drawn)
static bool gpu = true;          // (2.9.9.29 bent on the graphics card; --cpuskin turns it off)
static const int GPU_NB = 10;    // (bones the shaders take)
static int gpuDraws = 0, gpuUploads = 0;   // (tests)
// one vertex for the graphics card: its bind position, and its bones and weight in the material number
static bool packable(const std::vector<SV>& b) { for (const SV& v : b) if (v.mat < 0 || v.mat > 7.5f || v.b0 < 0 || v.b0 >= GPU_NB || v.b1 < 0 || v.b1 >= GPU_NB) return false; return true; }
static void upload(Mesh& m, const std::vector<SV>& b, const std::vector<uint32_t>& ix) {
    std::vector<Vtx> v(b.size());
    for (size_t k = 0; k < b.size(); k++) { const SV& s = b[k]; Vtx& o = v[k]; o.px = s.p.x; o.py = s.p.y; o.pz = s.p.z; o.nx = s.n.x; o.ny = s.n.y; o.nz = s.n.z;
        o.r = s.r; o.g = s.g; o.b = s.b; o.u = s.u; o.v = s.v; o.mat = floorf(s.mat + 0.5f) + 8 * s.b0 + 128 * s.b1 + 0.9f * clampf(s.b1 == s.b0 ? 0 : s.w1, 0, 0.999f); }
    gfx::mesh(m.buf, v.data(), (int)v.size(), ix.data(), (int)ix.size()); m.n = (int)ix.size(); gpuUploads++;
}
// the bones' matrices of the moment (bind to now), three rows each, then draw
static void gpuDraw(Prog& p, Mesh& m, const M4* S, int n) {
    static const char* BN[3 * GPU_NB] = { "uB0", "uB1", "uB2", "uB3", "uB4", "uB5", "uB6", "uB7", "uB8", "uB9", "uB10", "uB11", "uB12", "uB13", "uB14",
        "uB15", "uB16", "uB17", "uB18", "uB19", "uB20", "uB21", "uB22", "uB23", "uB24", "uB25", "uB26", "uB27", "uB28", "uB29" };
    for (int i = 0; i < GPU_NB; i++) { M4 q = i < n ? S[i] : ident(); for (int r = 0; r < 3; r++) p.v4(BN[3 * i + r], q.m[r], q.m[4 + r], q.m[8 + r], q.m[12 + r]); }
    p.f1("uSkin", 1); p.m4("uModel", ident()); m.draw(); p.f1("uSkin", 0); gpuDraws++;
}
static Mesh gpuMesh; static bool gpuUp = false;

static M4 invRigid(const M4& m) {   // (a turn and a move: the turn transposed, the move undone)
    M4 r = ident(); for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) r.m[j * 4 + i] = m.m[i * 4 + j];
    for (int i = 0; i < 3; i++) r.m[12 + i] = -(r.m[i] * m.m[12] + r.m[4 + i] * m.m[13] + r.m[8 + i] * m.m[14]);
    return r;
}
static V3 xfD(const M4& m, V3 d) { return V3(m.m[0] * d.x + m.m[4] * d.y + m.m[8] * d.z, m.m[1] * d.x + m.m[5] * d.y + m.m[9] * d.z, m.m[2] * d.x + m.m[6] * d.y + m.m[10] * d.z); }

// one limb as a single unbroken tube: rings, each in its own bone's frame (bind pose), joined end to end, every vertex
// weighted to the bones by its ring (weigh). paint as the parts' lofts: (ring's index in its own part, angle)
struct Ring { int bone; LoftSec s; int src; };
static void chain(const BodyMats& B, const std::vector<Ring>& rings, int seg, const std::function<void(const Ring&, float, V3&, float&)>& paint,
                  const std::function<void(const Ring&, int&, float&)>& weigh) {
    int R = (int)rings.size(); std::vector<V3> P(R * seg);
    for (int i = 0; i < R; i++) for (int j = 0; j < seg; j++) { const LoftSec& q = rings[i].s; float a = 2 * (float)M_PI * j / seg;
        P[i * seg + j] = xfP(B.m[rings[i].bone], V3(q.rx * sgnpow(cosf(a), 0.8f), q.y, q.oz + q.rz * sgnpow(sinf(a), 0.8f))); }
    MB m; emitGrid(m, P, R, seg, true, [&](int i, int j, V3& c, float& mat) { paint(rings[i], 2 * (float)M_PI * (j + 0.5f) / seg, c, mat); });
    uint32_t base = (uint32_t)bind.size(); size_t q = 0;
    for (int i = 0; i + 1 < R; i++) for (int j = 0; j < seg; j++) for (int k = 0; k < 4; k++, q++) {   // (emitGrid's order: four corners a quad, rings i and i + 1)
        const Vtx& v = m.v[q]; V3 pv(v.px, v.py, v.pz); bool lower = false; for (int jj = 0; jj < seg; jj++) if (len(pv - P[i * seg + jj]) < 1e-6f) { lower = true; break; }
        const Ring& rg = rings[lower ? i : i + 1]; SV sv; sv.p = pv; sv.n = V3(v.nx, v.ny, v.nz); sv.r = v.r; sv.g = v.g; sv.b = v.b; sv.u = v.u; sv.v = v.v; sv.mat = v.mat;
        sv.b0 = rg.bone; sv.b1 = rg.bone; sv.w1 = 0; int ob = rg.bone; float w = 0; weigh(rg, ob, w); if (w > 0 && ob != rg.bone) { sv.b1 = ob; sv.w1 = w; blended++; }
        bind.push_back(sv);
    }
    for (uint32_t k : m.idx) idx.push_back(base + k);
}
// a rigid piece on one bone (from that bone's frame), blended at a joint by the radius rule when 'blend' says so
static void piece(const BodyMats& B, int bone, const MB& m, bool blend) {
    uint32_t base = (uint32_t)bind.size();
    for (const Vtx& v : m.v) {
        SV s; s.p = xfP(B.m[bone], V3(v.px, v.py, v.pz)); s.n = norm(xfD(B.m[bone], V3(v.nx, v.ny, v.nz)));
        s.r = v.r; s.g = v.g; s.b = v.b; s.u = v.u; s.v = v.v; s.mat = v.mat; s.b0 = bone; s.b1 = bone; s.w1 = 0;
        if (blend) { int other = bone; float best = 0;   // (the neck: the head leans on the torso, the collar on the head)
            if (PARENT[bone] >= 0) { float d = len(s.p - joint[bone]); if (d < RAD[bone]) { best = 0.5f * (1 - d / RAD[bone]); other = PARENT[bone]; } }
            if (bone == 0) { float d = len(s.p - joint[1]); if (d < RAD[1]) { float w = 0.5f * (1 - d / RAD[1]); if (w > best) { best = w; other = 1; } } }
            if (other != bone) { s.b1 = other; s.w1 = best; blended++; } }
        bind.push_back(s);
    }
    for (uint32_t k : m.idx) idx.push_back(base + k);
}
static float ramp(float x, float a, float b) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
// the bind pose: someone standing at the origin facing +z, empty-handed. 2.9.9.22: the torso and head as they were
// (blended at the neck); each arm one tube from the shoulder to the glove, each leg one from the hip to the boot
static void build() {
    if (built) return; built = true;
    Fighter f; f.on = true; f.id = 1; f.pos = V3(); f.yaw = 0; f.gun = G_FISTS; f.run = 0;
    Pose P = poseOf(f); BodyMats B; bodyMats(f, P, B);
    if (B.n != NB) { on = false; return; }   // (the body's parts changed: drawn rigid until this is brought up to date)
    for (int i = 0; i < NB; i++) { inv[i] = invRigid(B.m[i]); joint[i] = V3(B.m[i].m[12], B.m[i].m[13], B.m[i].m[14]); }
    bind.clear(); idx.clear(); blended = 0;
    { MB m; bodyMB(FB_TORSO, m); piece(B, 0, m, true); }
    { MB m; bodyMB(FB_HEAD, m); piece(B, 1, m, true); }
    const V3 white(0.92f, 0.92f, 0.92f), dark(0.035f, 0.035f, 0.04f), pad(0.09f, 0.09f, 0.10f);
    for (int k = 0; k < 2; k++) {
        int up = 2 + 4 * k, fo = 3 + 4 * k, th = 4 + 4 * k, sh = 5 + 4 * k;
        // the arm: the upper arm's rings (its frame), then the forearm's and the glove (the forearm's frame)
        std::vector<Ring> arm = { { up, { 0.04f, 0.02f, 0.02f, 0 }, 0 }, { up, { 0.025f, 0.068f, 0.066f, 0 }, 1 }, { up, { -0.04f, 0.070f, 0.068f, 0 }, 2 }, { up, { -0.16f, 0.058f, 0.060f, 0 }, 3 }, { up, { -0.27f, 0.050f, 0.050f, 0 }, 4 },
            { fo, { -0.01f, 0.050f, 0.050f, 0 }, 1 }, { fo, { -0.12f, 0.046f, 0.046f, 0 }, 2 }, { fo, { -0.20f, 0.040f, 0.040f, 0 }, 3 }, { fo, { -0.215f, 0.056f, 0.054f, 0 }, 4 }, { fo, { -0.25f, 0.054f, 0.050f, 0 }, 5 },
            { fo, { -0.265f, 0.044f, 0.040f, 0.004f }, 6 }, { fo, { -0.32f, 0.050f, 0.036f, 0.008f }, 7 }, { fo, { -0.365f, 0.040f, 0.030f, 0.012f }, 8 }, { fo, { -0.38f, 0.006f, 0.006f, 0.012f }, 9 } };
        chain(B, arm, 10, [&](const Ring& r, float a, V3& c, float& mat) { c = V3(1, 1, 1); mat = 1;
                if (r.bone == up && r.src == 1 && sinf(a) < 0.5f) { c = white; mat = 0; } else if (r.bone == fo && r.src >= 4) { c = dark; mat = 5; } },
            [&](const Ring& r, int& ob, float& w) { float y = r.s.y;
                if (r.bone == up) { float wt = 0.5f * ramp(y, -0.08f, 0.04f), we = 0.45f * ramp(-y, 0.18f, 0.30f); if (wt >= we) { ob = 0; w = wt; } else { ob = fo; w = we; } }
                else { ob = up; w = 0.45f * ramp(y, -0.10f, 0.0f); } });
        // the leg: the thigh's rings, then the shin's and the boot
        std::vector<Ring> leg = { { th, { 0.05f, 0.03f, 0.03f, 0 }, 0 }, { th, { 0.0f, 0.090f, 0.096f, 0 }, 1 }, { th, { -0.14f, 0.086f, 0.090f, 0 }, 2 }, { th, { -0.30f, 0.070f, 0.074f, 0 }, 3 }, { th, { -0.42f, 0.060f, 0.062f, 0 }, 4 },
            { sh, { -0.01f, 0.060f, 0.062f, 0 }, 1 }, { sh, { -0.14f, 0.056f, 0.064f, -0.008f }, 2 }, { sh, { -0.28f, 0.046f, 0.050f, 0 }, 3 }, { sh, { -0.30f, 0.056f, 0.060f, 0 }, 4 },
            { sh, { -0.39f, 0.056f, 0.064f, 0.005f }, 5 }, { sh, { -0.44f, 0.058f, 0.118f, 0.055f }, 6 }, { sh, { -0.49f, 0.060f, 0.130f, 0.06f }, 7 }, { sh, { -0.50f, 0.012f, 0.03f, 0.06f }, 8 } };
        chain(B, leg, 12, [&](const Ring& r, float a, V3& c, float& mat) { c = V3(1, 1, 1); mat = 1;
                if (r.bone == th && fabsf(cosf(a)) > 0.9f && r.src > 0) { c = white; mat = 0; } else if (r.bone == sh && r.src >= 4) { c = dark; mat = 5; } },
            [&](const Ring& r, int& ob, float& w) { float y = r.s.y;
                if (r.bone == th) { float wt = 0.45f * ramp(y, -0.10f, 0.05f), wk = 0.45f * ramp(-y, 0.30f, 0.44f); if (wt >= wk) { ob = 0; w = wt; } else { ob = sh; w = wk; } }
                else { ob = th; w = 0.45f * ramp(y, -0.12f, 0.0f); } });
        { MB m; m.abox(V3(0, -0.487f, 0.06f), V3(0.064f, 0.014f, 0.135f), V3(0.02f, 0.02f, 0.02f), 5);   // the sole, the knee pad (rigid on the shin)
          m.abox(V3(0, -0.01f, 0.062f), V3(0.052f, 0.06f, 0.016f), pad, 5); m.abox(V3(0, -0.01f, 0.079f), V3(0.03f, 0.035f, 0.004f), white, 0); piece(B, sh, m, false); }
    }
}
// the body in this pose, vertex by vertex (into scratch)
static void pose(const BodyMats& B) {
    M4 S[NB]; for (int i = 0; i < NB; i++) S[i] = mul(B.m[i], inv[i]);
    scratch.resize(bind.size());
    for (size_t k = 0; k < bind.size(); k++) {
        const SV& s = bind[k]; Vtx& o = scratch[k]; V3 p = xfP(S[s.b0], s.p), n = xfD(S[s.b0], s.n);
        if (s.w1 > 0) { float w = s.w1; p = p * (1 - w) + xfP(S[s.b1], s.p) * w; n = n * (1 - w) + xfD(S[s.b1], s.n) * w; }
        n = norm(n); o.px = p.x; o.py = p.y; o.pz = p.z; o.nx = n.x; o.ny = n.y; o.nz = n.z; o.r = s.r; o.g = s.g; o.b = s.b; o.u = s.u; o.v = s.v; o.mat = s.mat;
    }
}
// draw fighter k's body as one smooth mesh; false: draw the rigid parts instead
static bool draw(Prog& p, int k, const BodyMats& B, float now) {
    if (!on || g_noGL || k < 0) return false;
    if (gpu) { build(); if (!on || !packable(bind)) { gpu = false; } else {
        if (!gpuUp) { upload(gpuMesh, bind, idx); gpuUp = true; }
        M4 S[NB]; for (int i = 0; i < NB; i++) S[i] = mul(B.m[i], inv[i]); gpuDraw(p, gpuMesh, S, NB); skinnedThisFrame++; return true; } }
#ifdef FCF_GFX_XSDK
    (void)now; return false;   // (the 360: no sending meshes each frame; the rigid parts)
#else
    if (len(V3(B.m[0].m[12], B.m[0].m[13], B.m[0].m[14]) - camPos) > FAR_M) return false;   // (far off: the rigid parts, which look the same from there and cost nothing)
    build(); if (!on) return false;
    if ((int)meshes.size() <= k) { meshes.resize(k + 1); doneAt.resize(k + 1, -1); }
    if (doneAt[k] != now) {   // (once a frame: the shadow pass and the lit pass share it)
        pose(B); gfx::mesh(meshes[k].buf, scratch.data(), (int)scratch.size(), idx.data(), (int)idx.size()); meshes[k].n = (int)idx.size(); doneAt[k] = now; skinnedThisFrame++;
    }
    p.m4("uModel", ident()); meshes[k].draw(); return true;
#endif
}
// tests: posed, how far a vertex that's all one bone's lands from where that bone's rigid part puts it (none), and
// how far the two sides of each joint's seam are apart (the rigid parts' gap, which the blend closes)
static float restErr() { build(); if (!on) return -1; Fighter f; f.on = true; f.id = 1; f.gun = G_FISTS; Pose P = poseOf(f); BodyMats B; bodyMats(f, P, B); pose(B); float e = 0; for (size_t k = 0; k < bind.size(); k++) e = std::max(e, len(V3(scratch[k].px, scratch[k].py, scratch[k].pz) - bind[k].p)); return e; }

// tests: through the poses the pose check uses (each held at a few points), every vertex finite, and the most any blended
// vertex strays from where its own bone alone would put it (a joint's bend: a few cm; a broken weight: far more)
static void audit(int& bad, float& stray) {
    build(); bad = 0; stray = 0; if (!on) { bad = -1; return; }
    for (int st = 0; st < 12; st++) for (int i = 0; i < 6; i++) {
        Fighter q; q.on = true; q.id = 1; q.gun = G_FISTS; float u = i / 5.0f; holdPoseFor(q, st, u);
        Pose P = poseOf(q); BodyMats B; bodyMats(q, P, B); pose(B); M4 S0[NB]; for (int b = 0; b < NB; b++) S0[b] = mul(B.m[b], inv[b]);
        for (size_t k = 0; k < bind.size(); k++) { V3 p(scratch[k].px, scratch[k].py, scratch[k].pz); if (!std::isfinite(p.x + p.y + p.z)) { bad++; continue; } stray = std::max(stray, len(p - xfP(S0[bind[k].b0], bind[k].p))); }
    }
}
// 2.9.9.23 any other skinned body (the Sand Elemental's): its own bones, its vertices each weighted to two of them.
// Built in its bind pose (the bones' bind matrices, which must be turns and moves only), drawn bent by the bones'
// matrices of the moment, once a frame. Not on the 360 (draw says false: draw it the old way)
struct Body {
    Mesh gmesh; bool gup = false;   // (2.9.9.29 on the graphics card: sent once)
    std::vector<SV> bind; std::vector<uint32_t> idx; std::vector<M4> inv; Mesh mesh; float doneAt = -1; std::vector<Vtx> out;
    void bones(const std::vector<M4>& B) { inv.resize(B.size()); for (size_t i = 0; i < B.size(); i++) inv[i] = invRigid(B[i]); }
    // a piece in bone b0's frame (bindM its bind matrix); weigh(world position, b1, w) may lean it on another bone
    void piece(const MB& m, const M4& bindM, int b0, const std::function<void(V3, int&, float&)>& weigh) {
        uint32_t base = (uint32_t)bind.size();
        for (const Vtx& v : m.v) { SV s; s.p = xfP(bindM, V3(v.px, v.py, v.pz)); s.n = norm(xfD(bindM, V3(v.nx, v.ny, v.nz))); s.r = v.r; s.g = v.g; s.b = v.b; s.u = v.u; s.v = v.v; s.mat = v.mat;
            s.b0 = b0; s.b1 = b0; s.w1 = 0; int ob = b0; float w = 0; if (weigh) weigh(s.p, ob, w); if (w > 0 && ob != b0) { s.b1 = ob; s.w1 = w; } bind.push_back(s); }
        for (uint32_t k : m.idx) idx.push_back(base + k);
    }
    // a tube of R rings of C points (P, bind positions), each ring weighted by weigh(ring, b0, b1, w)
    void tube(const std::vector<V3>& P, int R, int C, const std::function<void(int, int, V3&, float&)>& paint, const std::function<void(int, int&, int&, float&)>& weigh) {
        MB m; emitGrid(m, P, R, C, true, paint); uint32_t base = (uint32_t)bind.size(); size_t q = 0;
        for (int i = 0; i + 1 < R; i++) for (int j = 0; j < C; j++) for (int k = 0; k < 4; k++, q++) {
            const Vtx& v = m.v[q]; V3 pv(v.px, v.py, v.pz); bool lower = false; for (int jj = 0; jj < C; jj++) if (len(pv - P[i * C + jj]) < 1e-5f) { lower = true; break; }
            SV s; s.p = pv; s.n = V3(v.nx, v.ny, v.nz); s.r = v.r; s.g = v.g; s.b = v.b; s.u = v.u; s.v = v.v; s.mat = v.mat;
            int b0 = 0, b1 = 0; float w = 0; weigh(lower ? i : i + 1, b0, b1, w); s.b0 = b0; s.b1 = w > 0 ? b1 : b0; s.w1 = w > 0 ? w : 0; bind.push_back(s);
        }
        for (uint32_t k : m.idx) idx.push_back(base + k);
    }
    void pose(const std::vector<M4>& B) {
        std::vector<M4> S(B.size()); for (size_t i = 0; i < B.size(); i++) S[i] = mul(B[i], inv[i]);
        out.resize(bind.size());
        for (size_t k = 0; k < bind.size(); k++) { const SV& s = bind[k]; Vtx& o = out[k]; V3 p = xfP(S[s.b0], s.p), n = xfD(S[s.b0], s.n);
            if (s.w1 > 0) { p = p * (1 - s.w1) + xfP(S[s.b1], s.p) * s.w1; n = n * (1 - s.w1) + xfD(S[s.b1], s.n) * s.w1; }
            n = norm(n); o.px = p.x; o.py = p.y; o.pz = p.z; o.nx = n.x; o.ny = n.y; o.nz = n.z; o.r = s.r; o.g = s.g; o.b = s.b; o.u = s.u; o.v = s.v; o.mat = s.mat; }
    }
    bool draw(Prog& p, const std::vector<M4>& B, float now) {
        if (!on || g_noGL || bind.empty()) return false;
        if (gpu && (int)B.size() <= GPU_NB && packable(bind)) {
            if (!gup) { upload(gmesh, bind, idx); gup = true; }
            M4 S[GPU_NB]; for (size_t i = 0; i < B.size(); i++) S[i] = mul(B[i], inv[i]); gpuDraw(p, gmesh, S, (int)B.size()); return true;
        }
#ifdef FCF_GFX_XSDK
        (void)now; return false;
#else
        if (doneAt != now) { pose(B); gfx::mesh(mesh.buf, out.data(), (int)out.size(), idx.data(), (int)idx.size()); mesh.n = (int)idx.size(); doneAt = now; }
        p.m4("uModel", ident()); mesh.draw(); return true;
#endif
    }
};
}  // namespace skin
