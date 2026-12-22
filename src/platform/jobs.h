// jobs.h - 3.1 a job system: the game's work spread over the machine's cores.
//
// jobs::parallelFor(n, grain, fn) runs fn(a, b) over [0, n) in chunks of grain items, on the calling thread and a pool
// of workers at once, and returns when all of it is done. The workers are made once, on first use: one fewer than the
// machine's hardware threads (seven at most); on the Xbox 360, five, each pinned to its own hardware thread (1 to 5:
// the 360's kernel never moves a thread by itself, so unpinned they would all sit on the main thread's). No threads on
// the web (it has none here): there, and with --threads 1, fn just runs on the caller.
//
// The rule that keeps the game the same with any number of threads: a job writes only to its own items (slot i of an
// array sized beforehand), reads only what nothing is writing, and draws no random numbers from a shared generator.
// Then the result is the same bytes however the chunks fall. The tests check that (the world's checksum with one
// thread and with several). A parallelFor inside a job runs on the caller.
#pragma once
#include <atomic>
#include <functional>
#ifdef FCF_GFX_XSDK
#include <mutex>
#include <condition_variable>
#include <thread>
#endif
namespace jobs {
#if defined(FCF_GFX_XSDK)
struct Mx { std::mutex m; void lock() { m.lock(); } void unlock() { m.unlock(); } };
struct Cv { std::condition_variable_any c; void wait(Mx& m) { c.wait(m.m); } void all() { c.notify_all(); } };
#elif !defined(__EMSCRIPTEN__)
struct Mx { SDL_mutex* m = SDL_CreateMutex(); void lock() { SDL_LockMutex(m); } void unlock() { SDL_UnlockMutex(m); } };   // (SDL's, not std::thread: MinGW's win32 thread model has none)
struct Cv { SDL_cond* c = SDL_CreateCond(); void wait(Mx& m) { SDL_CondWait(c, m.m); } void all() { SDL_CondBroadcast(c); } };
#else
struct Mx { void lock() {} void unlock() {} }; struct Cv { void wait(Mx&) {} void all() {} };
#endif
static int want = -1, nWorkers = -1;   // want: --threads N (all told, the caller included; -1: by the machine). nWorkers: -1 until first use
static int runs = 0, serialRuns = 0;   // (tests)
struct Pool { Mx mx; Cv wake, done; int gen = 0, running = 0; const std::function<void(int, int)>* fn = nullptr; std::atomic<int> next{0}; int total = 0, grain = 1; std::atomic<bool> busy{false}; };
static Pool* pool = nullptr;
// 3.6.4 proof that the workers work: chunks done by each thread (0: the caller; 1..: the workers), counted until read
static std::atomic<int> chunks[8];
static void work(int who) { Pool& P = *pool; for (;;) { int a = P.next.fetch_add(P.grain); if (a >= P.total) break; (*P.fn)(a, std::min(P.total, a + P.grain)); chunks[who].fetch_add(1, std::memory_order_relaxed); } }
static void chunkReport(char* out, size_t cap) {   // "main 12 w1 9 w2 11 ...", then the counts start again
    size_t p = 0; out[0] = 0;
    for (int i = 0; i <= std::max(nWorkers, 0) && i < 8 && p + 1 < cap; i++) {
        int w = i ? snprintf(out + p, cap - p, " w%d %d", i, chunks[i].load()) : snprintf(out + p, cap - p, "main %d", chunks[0].load());
        if (w > 0) p += (size_t)w;
    }
    for (auto& c : chunks) c.store(0);
}
static void workerMain(int idx) {
#ifdef FCF_GFX_XSDK
    { NTSTATUS mv = xsdk_thread_move((uint32_t)(idx + 1));   // (its own hardware thread: 1 to 5; the game's is 0)
      xsdk_log_write("jobs: worker %d started, move to hardware thread %d %s (0x%08X), now on %u", idx + 1, idx + 1, mv == 0 ? "ok" : "FAILED", (unsigned)mv, (unsigned)xsdk_thread_hardware_thread()); }   // (3.6.4 proof in dbgprint.txt)
#endif
    (void)idx; Pool& P = *pool; int seen = 0;
    for (;;) {
        P.mx.lock(); while (P.gen == seen) P.wake.wait(P.mx); seen = P.gen; P.mx.unlock();
        work(idx + 1);
        P.mx.lock(); if (--P.running == 0) P.done.all(); P.mx.unlock();
    }
}
#if !defined(FCF_GFX_XSDK) && !defined(__EMSCRIPTEN__)
static int sdlWorker(void* p) { workerMain((int)(intptr_t)p); return 0; }
#endif
static void start() {
    nWorkers = 0;
#if defined(__EMSCRIPTEN__)
    return;
#else
#ifdef FCF_GFX_XSDK
    int hw = 6;
#else
    int hw = SDL_GetCPUCount();
#endif
    int n = (want > 0 ? want : hw) - 1; n = std::max(0, std::min(n, 7));
#ifdef FCF_GFX_XSDK
    n = std::min(n, 5);
#endif
    if (n == 0) return;
    pool = new Pool();
    for (int i = 0; i < n; i++) {
#ifdef FCF_GFX_XSDK
        std::thread([i] { workerMain(i); }).detach(); nWorkers++;
        xsdk_log_write("jobs: starting worker %d of %d", i + 1, n);
#else
        SDL_Thread* t = SDL_CreateThread(sdlWorker, "fcf-job", (void*)(intptr_t)i); if (!t) break; SDL_DetachThread(t); nWorkers++;
#endif
    }
#endif
}
static int threads() { if (nWorkers < 0) start(); return nWorkers + 1; }
static void parallelFor(int n, int grain, const std::function<void(int, int)>& fn) {
    if (n <= 0) return; if (nWorkers < 0) start(); grain = std::max(1, grain);
    if (nWorkers == 0 || n <= grain || pool->busy.exchange(true)) { serialRuns++; fn(0, n); return; }   // (3.6.4 two callers at once, the game and the background build: the second runs its own share alone)
    Pool& P = *pool; runs++;
    P.mx.lock(); P.fn = &fn; P.total = n; P.grain = grain; P.next.store(0); P.running = nWorkers; P.gen++; P.wake.all(); P.mx.unlock();
    work(0);
    P.mx.lock(); while (P.running > 0) P.done.wait(P.mx); P.mx.unlock();
    P.busy = false;
}
}  // namespace jobs
