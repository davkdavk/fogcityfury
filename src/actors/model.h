// model.h - models from the Blender conduit (tools/blender/fcf_model.py writes src/model_<name>.h): turned into
// meshes and a texture at start-up. Nothing is read from disk, on any platform. Included by game.cpp after cars.h.
#pragma once
#include "../data/model_ronin.h"
#include "../data/model_stallion.h"   // 5.5.0 the Stallion GT: the user's saloon (models/stallion)
#include "../data/model_katana.h"     // 5.5.0 the Katana RS (models/katana/katana.py)
#include "../data/model_bruiser.h"    // 5.5.0 the Bruiser 4x4 (models/bruiser/bruiser.py)
#include "../data/model_ripdog.h"     // 5.5.0 the Ripdog (models/ripdog/ripdog.py)

// A car made in Blender: its body, its wheel (the one on +X, hub at the origin; the -X side gets a mirrored copy) and
// its ambient occlusion, baked onto the body's UVs. Positions are metres; the game draws the car `scale` times bigger
// (the game's cars are a little larger than life), and the wheels at the spec's radius.
struct CarModel {
    const float* bodyV; int bodyNV; const unsigned* bodyI; int bodyNI;
    const float* wheelV; int wheelNV; const unsigned* wheelI; int wheelNI;
    float wheelR; const unsigned char* ao; int aoN; float scale;
    const float* hub = nullptr;   // (5.5.0 set: the wheels drawn where the model has them, at its size, not the spec's: the Stallion, whose physics keep the car it replaced)
};
static const CarModel RONIN = { model_ronin::BODY_V, model_ronin::BODY_NV, model_ronin::BODY_I, model_ronin::BODY_NI,
    model_ronin::WHEEL_V, model_ronin::WHEEL_NV, model_ronin::WHEEL_I, model_ronin::WHEEL_NI,
    model_ronin::WHEEL_R, model_ronin::AO, model_ronin::AO_N, 1.12f };
#define FCF_MODEL(n, k) { model_##n::BODY_V, model_##n::BODY_NV, model_##n::BODY_I, model_##n::BODY_NI, model_##n::WHEEL_V, model_##n::WHEEL_NV, model_##n::WHEEL_I, model_##n::WHEEL_NI, model_##n::WHEEL_R, model_##n::AO, model_##n::AO_N, k }
static const CarModel STALLION = { model_stallion::BODY_V, model_stallion::BODY_NV, model_stallion::BODY_I, model_stallion::BODY_NI, model_stallion::WHEEL_V, model_stallion::WHEEL_NV, model_stallion::WHEEL_I, model_stallion::WHEEL_NI, model_stallion::WHEEL_R, model_stallion::AO, model_stallion::AO_N, 1.12f, model_stallion::HUB }, KATANA = FCF_MODEL(katana, 1.12f), BRUISER = FCF_MODEL(bruiser, 1.12f), RIPDOG = FCF_MODEL(ripdog, 1.12f);   // (5.5.0 the four built-in cars made in Blender: no more drawn in code)
#include "cars_extra.h"   // the cars added with tools/blender/fcf_car.py
static_assert(NBASECARS + NEXTRA == NALLCARS, "cars_extra.h and cars_extra_spec.inc disagree: run tools/blender/fcf_car.py -- --registry");
static const CarModel* carModel(int type) { return type == 0 ? &STALLION : type == 1 ? &KATANA : type == 2 ? &BRUISER : type == 3 ? &RIPDOG : type == 4 ? &RONIN : type >= NBASECARS && type < NALLCARS ? EXTRA_MODELS[type - NBASECARS] : nullptr; }   // (SPECS[4]: the Ronin 120)
// an added car with an unlock code is on the car screen once its code has been typed on the main menu (carUnlocked: the
// codes typed, saved with the settings)
static std::string carUnlocked = " "; static float codeT = -10; static char codeMsg[64] = "";   // (and the banner when one is typed: hud.h)
static bool carOpen(int t) {
    if (t < NBASECARS) return true; if (t >= NALLCARS) return false; const char* c = EXTRA_CODES[t - NBASECARS];
    return !c[0] || carUnlocked.find(std::string(" ") + c + " ") != std::string::npos;
}

// Vertex: position, normal, uv, colour, material (12 floats). mirror: the -X copy (x negated, windings reversed so the
// outside still faces out)
static void modelMesh(MB& m, const float* v, int nv, const unsigned* idx, int ni, float k, bool mirror) {
    unsigned base = (unsigned)m.v.size(); float sx = mirror ? -1.0f : 1.0f;
    for (int i = 0; i < nv; i++) {
        const float* q = v + i * 12;
        m.add(V3(q[0] * k * sx, q[1] * k, q[2] * k), V3(q[3] * sx, q[4], q[5]), V3(q[8], q[9], q[10]), q[6], q[7], q[11]);
    }
    for (int t = 0; t + 2 < ni; t += 3) {
        m.idx.push_back(base + idx[t]);
        m.idx.push_back(base + idx[t + (mirror ? 2 : 1)]);
        m.idx.push_back(base + idx[t + (mirror ? 1 : 2)]);
#ifdef FCF_XENOS_CULL
        m.triTags.push_back(m.cellTag);
#endif
    }
}

// the baked occlusion as an RGBA texture (grey in r, g, b; a 1): square and a power of two, so it gets mip maps
// everywhere, the 360 included
static void modelTexture(gfx::Tex& t, const CarModel& c) {
    std::vector<unsigned char> px((size_t)c.aoN * c.aoN * 4);
    for (int i = 0; i < c.aoN * c.aoN; i++) { unsigned char a = c.ao[i]; px[i * 4] = px[i * 4 + 1] = px[i * 4 + 2] = a; px[i * 4 + 3] = 255; }
    gfx::Sampler s; s.linear = true; s.mips = true; s.repeat = false; gfx::tex2D(t, gfx::RGBA8, c.aoN, c.aoN, px.data(), s);
}
