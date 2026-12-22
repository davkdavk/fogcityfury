// walltex.h - 5.5.1 photographed materials on the buildings' walls (the user: "What can we do with building textures"):
// CC0 material scans (ambientCG, Poly Haven) that tools/walltex.py turns into src/walltex_data.h, decoded here when the
// game starts (stb_image, public domain) into one texture array, 1024 x 1024 a layer, mipmapped: two layers a material,
// colour (its ambient occlusion in) and height, then normal x, y and roughness. The world shader (FS_WORLD, a wall on
// HIGH) reads the one for the wall's kind in place of the pattern it draws; kinds with none keep the drawn ones. A PC
// only: Android and the 360 keep their drawn walls (the data is not even compiled there). --nowallphoto: without.
// 5.5.2 (the user's Poly Haven scans): stone, plaster, rusty steel, peeling paint. A kind can have two, the second its
// alternate, the shader picking one building by building. A scan of a bare surface (Mat::over) goes over the drawn
// pattern's relief (steel's ribs, weatherboard's laps) rather than in place of it: its size sent negative to say so.
// Part of game.cpp; included after facades.h.
#pragma once
#if !defined(FCF_GLES) && !defined(FCF_GFX_XSDK) && !defined(__EMSCRIPTEN__) && !defined(__ANDROID__)
#define FCF_WALLPHOTO 1
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#define STBI_NO_LINEAR
#define STBI_NO_HDR
#include "../../third_party/stb_image.h"
#include "../data/walltex_data.h"
#endif
namespace walltex {
static const int S = 1024, UNIT = 16;   // (its texture unit: the sixteen below are all taken)
static const char* const KIND[5] = { "brick", "stone", "concrete", "steel", "board" };   // (the shader's kinds, in its order)
static gfx::Tex tex = 0; static bool off = false; static int nMat = 0, every = -1; static float ms = 0;   // (every: --wallphoto N, tests: material N on every kind of wall)
static float mat[5] = { -1, -1, -1, -1, -1 }, size[5] = { 1, 1, 1, 1, 1 }, alt[5] = { -1, -1, -1, -1, -1 }, altSize[5] = { 1, 1, 1, 1, 1 };   // (a size below 0: over the pattern)
static void build() {
#ifdef FCF_WALLPHOTO
    if (off || g_noGL || walltex_data::NMAT == 0) return;
    uint64_t t0 = prof::now(); using namespace walltex_data;
    std::vector<uint8_t> all((size_t)S * S * 4 * 2 * NMAT, 255);
    for (int i = 0; i < NMAT; i++) {
        const Mat& m = MATS[i]; int w, h, c;
        unsigned char* col = stbi_load_from_memory(m.col, m.colN, &w, &h, &c, 3); bool ok = col && w == S && h == S;
        unsigned char* hgt = stbi_load_from_memory(m.hgt, m.hgtN, &w, &h, &c, 1); ok = ok && hgt && w == S && h == S;
        unsigned char* nrm = stbi_load_from_memory(m.nrm, m.nrmN, &w, &h, &c, 3); ok = ok && nrm && w == S && h == S;
        if (ok) {
            uint8_t* a = &all[(size_t)S * S * 4 * (2 * i)]; uint8_t* b = &all[(size_t)S * S * 4 * (2 * i + 1)];
            for (int p = 0; p < S * S; p++) { a[p * 4] = col[p * 3]; a[p * 4 + 1] = col[p * 3 + 1]; a[p * 4 + 2] = col[p * 3 + 2]; a[p * 4 + 3] = hgt[p];
                b[p * 4] = nrm[p * 3]; b[p * 4 + 1] = nrm[p * 3 + 1]; b[p * 4 + 2] = nrm[p * 3 + 2]; b[p * 4 + 3] = 255; }
            float sz = m.over ? -m.size : m.size;
            for (int k = 0; k < 5; k++) {
                if (every >= 0) { if (every == i) { mat[k] = (float)i; size[k] = sz; } }
                else if (!strcmp(m.kind, KIND[k])) { if (mat[k] < 0) { mat[k] = (float)i; size[k] = sz; } else if (alt[k] < 0) { alt[k] = (float)i; altSize[k] = sz; } }
            }
        }
        stbi_image_free(col); stbi_image_free(hgt); stbi_image_free(nrm);
    }
    gfx::Sampler s; s.mips = true; s.repeat = true; s.linear = true; gfx::tex2DArray(tex, S, S, 2 * NMAT, all.data(), s); gfx::aniso(tex, std::min(8, gfx::maxAniso())); nMat = NMAT;   // (a wall is mostly seen along a street, at a slant)
    ms = (float)((prof::now() - t0) / 1e6);
#endif
}
static void use(Prog& p) {   // (scene.h: the world's program, each frame)
    if (tex) gfx::bind(UNIT, tex);
    p.f1("uWallPhotoOn", tex ? 1.0f : 0.0f); p.v4("uPhotoMat", mat[0], mat[1], mat[2], mat[3]); p.v4("uPhotoSize", size[0], size[1], size[2], size[3]);
    p.f1("uPhotoMat4", mat[4]); p.f1("uPhotoSize4", size[4]);
    p.v4("uPhotoAlt", alt[0], alt[1], alt[2], alt[3]); p.v4("uPhotoAltSize", altSize[0], altSize[1], altSize[2], altSize[3]);
    p.f1("uPhotoAlt4", alt[4]); p.f1("uPhotoAltSize4", altSize[4]);
}
}   // namespace walltex
