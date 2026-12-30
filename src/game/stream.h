// stream.h - 7.0.5 --stream: the game played on this PC and watched somewhere else (an Xbox 360 with Moonlight 360, a phone, a TV), by way of
// Sunshine or Steam. Drawn at the size and speed the other end asked for, whatever this PC's own screen is; small text larger; the pad's buttons
// shown from the start. None of it is written to your settings. docs/STREAMING.md
// Part of game.cpp: before settings.h.
#pragma once
namespace stream {
static bool on = false; static int w = 1920, h = 1080, fps = 60;
static const float SMALL = 1.09f;   // how much larger the small text is
static void size(int nw, int nh, int nf) { if (nw >= 320 && nh >= 240) { w = std::min(nw, 7680); h = std::min(nh, 4320); } if (nf >= 10) fps = std::min(nf, 240); }
// "1280x720", "1280x720@30", "@30"; false: it is none of those
static bool parse(const char* s) {
    int a = 0, b = 0, f = 0, n = 0; if (sscanf(s, "@%d%n", &f, &n) == 1 && !s[n]) { size(0, 0, f); return true; }
    n = 0; if (sscanf(s, "%dx%d@%d%n", &a, &b, &f, &n) == 3 && n && !s[n]) { size(a, b, f); return true; }
    n = 0; if (sscanf(s, "%dx%d%n", &a, &b, &n) == 2 && n && !s[n]) { size(a, b, 0); return true; }
    return false;
}
// what the other end asked Sunshine for (it hands that to what it starts), then what was typed
static void start(const char* typed) {
    on = true; auto e = [](const char* n) { const char* v = getenv(n); return v ? atoi(v) : 0; };
    size(e("SUNSHINE_CLIENT_WIDTH"), e("SUNSHINE_CLIENT_HEIGHT"), e("SUNSHINE_CLIENT_FPS")); if (typed) parse(typed);
}
static bool paced = true;   // (false: this PC's screen already runs at that speed, and its own beat is the best one)
static void hints() { if (on) { SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1"); SDL_SetHint(SDL_HINT_VIDEO_MINIMIZE_ON_FOCUS_LOSS, "0"); } }   // (nobody is at this PC to click on the window)
static void opened(SDL_Window* win) {
    if (!on) return; SDL_DisplayMode dm; const int i = std::max(0, SDL_GetWindowDisplayIndex(win)); const int hz = SDL_GetDesktopDisplayMode(i, &dm) == 0 ? dm.refresh_rate : 0;
    paced = !(hz >= fps - 1 && hz <= fps + 1); plat::setVsync(!paced); SDL_ShowCursor(SDL_DISABLE); fprintf(stderr, "stream: %dx%d at %d, this screen %d Hz, %s\n", w, h, fps, hz, paced ? "paced by the game" : "paced by the screen");
}
// A frame every 1/fps second, evenly: two close together and then a gap is what looks like stutter at the other end
static void pace() {
    if (!on || !paced) return; static uint64_t next = 0; const uint64_t f = plat::tickFreq(), step = f / fps; uint64_t t = plat::ticks();
    if (!next || t > next + step) { next = t + step; return; }   // (late by a whole frame: from here on)
    while (t < next) { const uint64_t left = (next - t) * 1000 / f; if (left > 2) SDL_Delay((Uint32)(left - 1)); else SDL_Delay(0); t = plat::ticks(); }
    next += step;
}
static void closed(uint64_t from, long frames) { if (on) { const double s = (plat::ticks() - from) / (double)plat::tickFreq(); fprintf(stderr, "stream: %ld frames in %.1f s, %.1f a second\n", frames, s, frames / std::max(s, 0.001)); } }
}   // namespace stream
