// prof.h - 3.7 named timers round the parts of a frame (main thread only).
//
//   PROF("ai");   // times from here to the end of the enclosing block, into the slot named "ai"
//
// --prof N (PC) runs the game for N frames and prints each slot's average time a frame, its share and how often it ran.
// On the Xbox 360 the slots are always timed, and the perf log each second names the five that took longest
// ("perf-top: ai=1.20 parts=0.80 ..." in ms a frame): the real console's own breakdown, in dbgprint.txt.
#pragma once
#include <cstdint>
#include <cstring>
#include <algorithm>
namespace prof {
// the profiler's own clock. On the 360, plat::ticks() (KeQuerySystemTime) moves only once a millisecond, too coarse to
// time a part of a frame; the CPU's time base counts at about 50 MHz. Its rate is measured against the system clock
// over the first quarter second (until then, Xenon's 49.875 MHz).
#ifdef FCF_GFX_XSDK
static inline uint64_t tbNow() {
    uint32_t hi, lo, hi2;
    do { __asm__ volatile("mftbu %0" : "=r"(hi)); __asm__ volatile("mftb %0" : "=r"(lo)); __asm__ volatile("mftbu %0" : "=r"(hi2)); } while (hi != hi2);
    return ((uint64_t)hi << 32) | lo;
}
static double tbFreq = 49875000.0; static uint64_t tb0 = 0, sys0 = 0; static bool tbSet = false;
static inline uint64_t now() {
    uint64_t t = tbNow();
    if (!tbSet) {
        uint64_t s = plat::ticks();
        if (!tb0) { tb0 = t; sys0 = s; }
        else if (s - sys0 >= 2500000) { tbFreq = (double)(t - tb0) / ((double)(s - sys0) / 1e7); tbSet = true; xsdk_log_write("prof: time base %.0f Hz", tbFreq); }
    }
    return t;
}
static inline double freq() { return tbFreq; }
#else
static inline uint64_t now() { return plat::ticks(); }
static inline double freq() { return plat::tickFreq(); }
#endif
static const int MAXS = 64;
struct Slot { const char* name; uint64_t t, tAll; uint32_t n, nAll; };
static Slot slot[MAXS]; static int nSlots = 0;
static bool on =
#ifdef FCF_GFX_XSDK
    true;
#else
    false;   // (--prof)
#endif
static int frames = 0, framesAll = 0;
static int find(const char* name) {
    for (int i = 0; i < nSlots; i++) if (!strcmp(slot[i].name, name)) return i;
    if (nSlots == MAXS) return MAXS - 1;
    slot[nSlots] = { name, 0, 0, 0, 0 }; return nSlots++;
}
struct Scope {
    int i; uint64_t t0;
    explicit Scope(int i_) : i(i_), t0(on ? now() : 0) {}
    ~Scope() { if (on) { uint64_t d = now() - t0; slot[i].t += d; slot[i].tAll += d; slot[i].n++; slot[i].nAll++; } }
};
// marks: the time from one mark to the next goes to the first mark's slot (for long functions with sections, such as
// drawScene, where scene.h's traceDraw already names each group of draws). mark(nullptr) ends the run of marks: every
// run must end in the function that started it (3.6.3: render's last mark, the HUD's, ran on into the next frame)
static int curMark = -1; static uint64_t markT0 = 0;
static void mark(const char* name) {
    if (!on) return; uint64_t t = now();
    if (curMark >= 0) { uint64_t d = t - markT0; slot[curMark].t += d; slot[curMark].tAll += d; slot[curMark].n++; slot[curMark].nAll++; }
    curMark = name ? find(name) : -1; markT0 = t;
}
static void frameDone() { frames++; framesAll++; }
// the k slowest slots since the last call, in ms a frame, written as "name=ms name=ms ..."; then starts afresh
static void top(char* out, size_t cap, int k) {
    int idx[MAXS]; for (int i = 0; i < nSlots; i++) idx[i] = i;
    std::sort(idx, idx + nSlots, [](int a, int b) { return slot[a].t > slot[b].t; });
    double ms = 1000.0 / freq() / std::max(frames, 1); size_t p = 0; out[0] = 0;
    for (int j = 0; j < std::min(k, nSlots) && p + 1 < cap; j++) { int w = snprintf(out + p, cap - p, "%s%s=%.2f", j ? " " : "", slot[idx[j]].name, slot[idx[j]].t * ms); if (w > 0) p += (size_t)w; }
    for (int i = 0; i < nSlots; i++) { slot[i].t = 0; slot[i].n = 0; } frames = 0;
}
// the whole table since the start (--prof): ms a frame, share of the frame's CPU time, calls a frame
static void print(double frameMs) {
    int idx[MAXS]; for (int i = 0; i < nSlots; i++) idx[i] = i;
    std::sort(idx, idx + nSlots, [](int a, int b) { return slot[a].tAll > slot[b].tAll; });
    double ms = 1000.0 / freq() / std::max(framesAll, 1);
    printf("prof: %d frames, %.3f ms a frame of CPU on the game thread\n", framesAll, frameMs);
    for (int j = 0; j < nSlots; j++) { const Slot& s = slot[idx[j]]; printf("  %-14s %8.3f ms  %5.1f%%  %6.2f calls\n", s.name, s.tAll * ms, frameMs > 0 ? 100.0 * s.tAll * ms / frameMs : 0.0, (double)s.nAll / std::max(framesAll, 1)); }
}
}  // namespace prof
#define PROF_CAT2(a, b) a##b
#define PROF_CAT(a, b) PROF_CAT2(a, b)
#define PROF(name) static const int PROF_CAT(profI_, __LINE__) = prof::find(name); prof::Scope PROF_CAT(profS_, __LINE__)(PROF_CAT(profI_, __LINE__))
