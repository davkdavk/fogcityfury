// detail.h - how fine the picture is made: LEAN or HIGH
// 6.0 part of the one translation unit: it uses what is included above it (docs/MODULES.md).
#pragma once
// 3.4 detail: 0 LEAN (models' colours baked into their vertices: the Xbox 360, phones, the web) or 1 HIGH (real textures:
// base colour, normal and roughness/metal maps). The video page's DETAIL row; "detail N" in the settings file.
#if defined(FCF_GFX_XSDK) || defined(FCF_MOBILE) || defined(__EMSCRIPTEN__) || defined(__ANDROID__)
#define FCF_TEX_LEAN 1   // (these builds leave the texture data out altogether: model_guns_tex.h)
static int optDetail = 0; static const bool detailCanHigh = false;
#else
static int optDetail = 1; static const bool detailCanHigh = true;
#endif
static bool cliDetail = false;   // (--detail N: the settings file doesn't change it back)
static bool detailHigh() { return detailCanHigh && optDetail > 0; }
// 6.9.5 DRAW DISTANCE (the user: "popin with flowers etc is annoying. can we have a draw distance slider"), %: everything that stops being
// drawn at some distance asks drawFar how far that is now
static int optDraw = detailCanHigh ? 100 : 50; static const int DRAW_LO = 25, DRAW_HI = 100;   // (100 is all of it, and you turn it down from there: the user. Phones start at half)
static float drawK() { return optDraw * 0.02f;   /* (the distances in the code are those at 50%) */ }
static float drawFar(float m) { return m * drawK(); }
