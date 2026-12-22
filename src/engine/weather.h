// weather.h - the weather: its kinds, how it turns, what it does to sea and road
// 6.0 out of game.cpp, word for word. Part of the one translation unit: it uses what is included above it (docs/MODULES.md).
#pragma once
// Weather is chosen per track on the track-select screen (and by the server online). It changes how the
// sky and fog look, how much grip the road has, and what falls out of the sky.
enum Weather { W_CLEAR, W_RAIN, W_FOG, W_STORM, NWX };
struct WxDef { const char* name; const char* sub; float fog, sun, grey, grip, rain, wet, wind; bool bolts; };
static const WxDef WX[NWX] = {
    { "CLEAR",  "DRY ROAD - FULL GRIP",        1.0f, 1.00f, 0.00f, 1.00f, 0.0f, 0.0f, 0.00f, false },
    { "RAIN",   "WET ROAD - LESS GRIP",        2.3f, 0.52f, 0.55f, 0.82f, 1.0f, 1.0f, 0.25f, false },
    { "FOG",    "YOU CANNOT SEE THE CORNERS",  9.0f, 0.70f, 0.80f, 1.00f, 0.0f, 0.3f, 0.00f, false },
    { "STORM",  "HEAVY RAIN AND LIGHTNING",    3.4f, 0.34f, 0.70f, 0.74f, 1.7f, 1.0f, 0.55f, true } };
static bool g_wxAlways = false;   // 3.7.3 --wxscript: a script's weather plays in any race (tests)
static int weather = W_CLEAR;                    // what is being rendered and driven on right now (while it is turning: where it is going)
// Weather that turns in a race (a WEATHER event, or a track whose weather drifts: events.h): wx() blends from the
// weather it was to the weather it is becoming, over wxTurn seconds, so the sky greys, the rain thickens and the road
// loses its grip gradually. Lightning only once it is mostly storm.
static int wxFrom = W_CLEAR; static float wxMixK = 1, wxTurn = 8;
static float seaOf(int w) { static const float S[NWX] = { 0.18f, 0.55f, 0.08f, 1.0f }; return S[w]; }   // how rough the sea is
static const WxDef& wx() {
    if (wxMixK >= 1 || wxFrom == weather) return WX[weather];
    static WxDef m; const WxDef &a = WX[wxFrom], &b = WX[weather]; float k = wxMixK * wxMixK * (3 - 2 * wxMixK);
    auto L = [k](float x, float y) { return x + (y - x) * k; };
    m = b; m.fog = L(a.fog, b.fog); m.sun = L(a.sun, b.sun); m.grey = L(a.grey, b.grey); m.grip = L(a.grip, b.grip); m.rain = L(a.rain, b.rain); m.wet = L(a.wet, b.wet); m.wind = L(a.wind, b.wind);
    m.bolts = b.bolts && k > 0.7f; return m;
}
static float seaNow() { if (wxMixK >= 1) return seaOf(weather); float k = wxMixK * wxMixK * (3 - 2 * wxMixK); return seaOf(wxFrom) + (seaOf(weather) - seaOf(wxFrom)) * k; }
static void turnWeather(int to, float secs) { if (to == weather && wxMixK >= 1) return; wxFrom = weather; weather = ((to % NWX) + NWX) % NWX; wxMixK = 0; wxTurn = std::max(0.5f, secs); }
static void settleWeather() { wxMixK = 1; wxFrom = weather; }
