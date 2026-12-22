// editors.h - the editors, where they are built in (fcfedit), and by touch and controller; what stands in for them in the game itself
// 6.0 out of game.cpp, word for word. Part of the one translation unit: it uses what is included above it (docs/MODULES.md).
#pragma once
#if !defined(FCF_GFX_XSDK) && defined(FCF_EVEDIT_APP)
#define FCF_EDITOR 1
#include "editor.h"
#include "evedit.h"
namespace director { static bool wxScripted() { return career::on || camp::on || evx::testing || g_wxAlways; } }   // (3.7.3 events.h: the editor's test drive plays the script's weather)   // the event editor (fcfedit): trigger lines and scripted events on a track
static bool selIsCustom() { return state == TRACKSEL && selTrack >= NTRACKS; }
static bool edTesting() { return ed::testing; } static int edToolNow() { return state == EDIT ? ed::tool : -1; }
// the editor by touch: one finger is the mouse (on empty map it moves the map); a second finger turns it into moving and
// zooming (pinch) until every finger is up
static struct { SDL_FingerID id[2]; float x[2], y[2]; int n = 0; bool gesture = false; } edt;
static int edPinches = 0;   // test metric
static void edTouchDown(SDL_FingerID id, float x, float y) {
    if (edt.n >= 2) return; int k = edt.n++; edt.id[k] = id; edt.x[k] = x; edt.y[k] = y;
    if (edt.n == 1 && !edt.gesture) { ed::mouseMove(x, y); ed::mouseDown(SDL_BUTTON_LEFT); if (!ed::drag) ed::pan = true; }
    else { ed::mouseUp(); edt.gesture = true; edPinches++; ed::mouseMove((edt.x[0] + edt.x[1]) / 2, (edt.y[0] + edt.y[1]) / 2); }
}
static void edTouchMove(SDL_FingerID id, float x, float y) {
    int k = -1; for (int i = 0; i < edt.n; i++) if (edt.id[i] == id) k = i; if (k < 0) return;
    if (edt.n == 1) { edt.x[0] = x; edt.y[0] = y; if (!edt.gesture) ed::mouseMove(x, y); return; }
    float d0 = hypotf(edt.x[0] - edt.x[1], edt.y[0] - edt.y[1]); edt.x[k] = x; edt.y[k] = y; float d1 = hypotf(edt.x[0] - edt.x[1], edt.y[0] - edt.y[1]);
    ed::pan = true; ed::mouseMove((edt.x[0] + edt.x[1]) / 2, (edt.y[0] + edt.y[1]) / 2); ed::pan = false;
    if (d0 > 20 && d1 > 20) ed::zoom(logf(d1 / d0) / 0.1278f);   // (zoom's step is a factor 0.88: ln(1 / 0.88))
}
static bool edTouchUp(SDL_FingerID id) {
    int k = -1; for (int i = 0; i < edt.n; i++) if (edt.id[i] == id) k = i; if (k < 0) return false;
    if (k == 0 && edt.n == 2) { edt.id[0] = edt.id[1]; edt.x[0] = edt.x[1]; edt.y[0] = edt.y[1]; } edt.n--;
    if (!edt.gesture) ed::mouseUp(); if (edt.n == 0) edt.gesture = false; return true;
}
// --edtouch (tests): fingers on the map. One finger drags the road's first point 60 px right; two pinch out (zoom in)
// and slide (the map moves); a tap on the yellow line adds a point. Returns what happened as "moved,zoomed,panned,added"
static std::string edTouchTest() {
    TrackDef& d = ed::def(); float sx, sy, x0 = d.ctrl[0]; int n0 = (int)d.ctrl.size(); ed::screenXZ(d.ctrl[0], d.ctrl[1], sx, sy);
    edTouchDown(1, sx, sy); edTouchMove(1, sx + 30, sy); edTouchMove(1, sx + 60, sy); edTouchUp(1); bool moved = d.ctrl[0] > x0 + 5 && (int)d.ctrl.size() == n0;
    float h0 = topH; V3 c0 = camTgt; edTouchDown(1, 500, 360); edTouchDown(2, 700, 360); edTouchMove(1, 400, 360); edTouchMove(2, 800, 360); bool zoomed = topH < h0 * 0.8f;
    edTouchMove(1, 400, 460); edTouchMove(2, 800, 460); bool panned = fabsf(camTgt.z - c0.z) > 5; edTouchUp(1); edTouchUp(2);
    std::vector<V3> sp; ed::spline(d, sp, 12); V3 m = sp[6]; ed::screenXZ(m.x, m.z, sx, sy); edTouchDown(3, sx, sy); edTouchUp(3); bool added = (int)d.ctrl.size() == n0 + 2;
    char b[32]; snprintf(b, sizeof b, "%d,%d,%d,%d", (int)moved, (int)zoomed, (int)panned, (int)added); return b;
}
// the editor with a controller: the left stick moves a pointer (the map follows at the edges), A is the mouse button,
// the right stick moves the map and the triggers zoom. The buttons: see the event loop
static void edPadFrame(float dt) {
    if (state != EDIT || !pad || ed::naming) return;
    auto ax = [](plat::PadAxis a) { float v = plat::padAxisRaw(pad, a) / 32767.f; return fabsf(v) < 0.18f ? 0.0f : v; };
    float lx = ax(plat::AX_LX), ly = ax(plat::AX_LY), rx = ax(plat::AX_RX), ry = ax(plat::AX_RY), zt = plat::padAxisRaw(pad, plat::AX_TRIG_R) / 32767.f - plat::padAxisRaw(pad, plat::AX_TRIG_L) / 32767.f;
    static bool held = false; bool a = plat::padButton(pad, plat::BT_A);
    if (lx || ly || rx || ry || fabsf(zt) > 0.1f || a != held) padUI = true;
    float sp = 380 + 520 * (lx * lx + ly * ly), nx = clampf(ed::mx + lx * sp * dt, 4, uiW - 4), ny = clampf(ed::my + ly * sp * dt, 60, 716);
    float ex = (nx < 60 ? -1.0f : nx > uiW - 60 ? 1.0f : 0.0f) * fabsf(lx) + rx, ez = (ny < 110 ? -1.0f : ny > 660 ? 1.0f : 0.0f) * fabsf(ly) + ry;   // at the edges the map moves under the pointer
    if (ex || ez) { camTgt.x = clampf(camTgt.x + ex * topH * 0.8f * dt, -800, 800); camTgt.z = clampf(camTgt.z + ez * topH * 0.8f * dt, -800, 800); }
    if (nx != ed::mx || ny != ed::my || ex || ez) ed::mouseMove(nx, ny);
    if (fabsf(zt) > 0.1f) ed::zoom(zt * 9 * dt);
    if (a && !held) ed::mouseDown(SDL_BUTTON_LEFT); if (!a && held) ed::mouseUp(); held = a;
}
#endif
#ifndef FCF_EDITOR
namespace director { static bool wxScripted() { return career::on || camp::on || g_wxAlways; } }   // (3.7.3 events.h)
#endif
#ifndef FCF_EDITOR
// the editor is PC-only; these keep the shared HUD / touch code linking on the 360
static bool selIsCustom() { return false; }
static bool edTesting() { return false; }
static int edToolNow() { return -1; }
#endif
