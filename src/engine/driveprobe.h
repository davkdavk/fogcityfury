#pragma once
// 3.6.8 the drive probe: can this machine keep built tracks on its drive, and how fast?
//
// The track cache (built tracks stored compressed in the 360's own chunk format, see docs/ROADMAP.md) needs to write a
// folder of files where the game runs from, read them back intact, and never trust one half written (the Xbox button
// ends a title without closing its files). The 360 build had never written a file of its own (the log is xsdk's), so
// this checks each of those once, at boot, on its own thread, and logs the answer:
//   probe: <root> ...    each place tried, and whether a folder could be made there
//   probe: wrote 16 MB in X ms (Y MB/s); flushed in Z ms; read back in W ms (V MB/s); every byte right: yes/no
//   probe: rename over an existing file: yes/no; free: N MB
// and removes what it wrote. On a PC: --driveprobe (into the save folder), for the tests.
#include <thread>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#include <io.h>
#else
#include <unistd.h>
#include <sys/statvfs.h>
#endif

namespace driveprobe {
static bool cli = false;               // --driveprobe (PC)
static std::atomic<int> done{ 0 };     // 1 when it has run (tests)
static std::string summary;            // its last line (tests)
static void say(const char* fmt, ...) {
    char b[300]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a);
#ifdef FCF_GFX_XSDK
    xsdk_log_write("probe: %s", b);
#else
    fprintf(stderr, "probe: %s\n", b);
#endif
    summary = b;
}
static double ms(uint64_t a, uint64_t b) { return (b - a) * 1000.0 / prof::freq(); }
static bool makeDir(const std::string& p) {
#ifdef _WIN32
    int r = _mkdir(p.c_str());
#else
    int r = mkdir(p.c_str(), 0755);
#endif
    struct stat st; return r == 0 || (stat(p.c_str(), &st) == 0 && (st.st_mode & S_IFDIR));
}
static bool flushFile(FILE* f) {
    if (fflush(f) != 0) return false;
#ifdef _WIN32
    return _commit(_fileno(f)) == 0;
#else
    return fsync(fileno(f)) == 0;
#endif
}
static void run(std::vector<std::string> roots, const char* sep) {
    std::string dir;
    for (const std::string& r : roots) {
        std::string d = r + "fcfcache"; bool ok = makeDir(d);
        say("%s: folder %s", d.c_str(), ok ? "made (or there)" : "could not be made");
        if (ok && dir.empty()) dir = d;
    }
    if (dir.empty()) { say("nowhere to keep built tracks: every place refused a folder"); done = 1; return; }
    const size_t MB = 1 << 20, N = 16;
    std::vector<uint8_t> blk(MB); uint32_t s = 0x9e3779b9u;
    auto fill = [&](size_t k) { s = 0x9e3779b9u ^ (uint32_t)(k * 2654435761u); for (size_t i = 0; i < MB; i += 4) { s = s * 1664525u + 1013904223u; memcpy(&blk[i], &s, 4); } };
    std::string p = dir + sep + "probe.bin", q = dir + sep + "probe2.bin";
    uint64_t t0 = prof::now(); FILE* f = fopen(p.c_str(), "wb");
    if (!f) { say("%s: could not open a file for writing", p.c_str()); done = 1; return; }
    setvbuf(f, nullptr, _IOFBF, 1 << 20);   // (3.6.10.6.1 a 1 MB buffer: the default one made this a test of the C library, not the drive)
    bool wok = true; for (size_t k = 0; k < N && wok; k++) { fill(k); wok = fwrite(blk.data(), 1, MB, f) == MB; }
    uint64_t t1 = prof::now(); bool fok = flushFile(f); uint64_t t2 = prof::now(); bool cok = fclose(f) == 0; uint64_t t3 = prof::now();
    if (!wok || !cok) { say("%s: writing failed (write %s, close %s)", p.c_str(), wok ? "ok" : "FAILED", cok ? "ok" : "FAILED"); remove(p.c_str()); done = 1; return; }
    // (3.6.10.6.1 read in one request and timed alone; checked after. The check was inside the timing before)
    size_t bad = 0; std::vector<uint8_t> got(N * MB); f = fopen(p.c_str(), "rb"); uint64_t t4 = prof::now(); size_t rd = 0;
    if (f) { setvbuf(f, nullptr, _IOFBF, 1 << 20); rd = fread(got.data(), 1, N * MB, f); }
    uint64_t t5 = prof::now();
    if (f) { for (size_t k = 0; k < N; k++) { fill(k); if (rd < (k + 1) * MB || memcmp(got.data() + k * MB, blk.data(), MB)) bad++; } fclose(f); }
    double w = ms(t0, t1), fl = ms(t1, t2) + ms(t2, t3), r = ms(t4, t5);
    // rename over an existing file: how the cache replaces one safely (written beside it, then moved over it)
    bool ren = false;
    if (FILE* g = fopen(q.c_str(), "wb")) { fputs("probe", g); flushFile(g); fclose(g); ren = rename(q.c_str(), p.c_str()) == 0; if (!ren) { remove(p.c_str()); if (rename(q.c_str(), p.c_str())) {} } }
    char sz[8] = {}; if (FILE* g = fopen(p.c_str(), "rb")) { if (fread(sz, 1, 5, g)) {} fclose(g); }
    bool renOver = ren && !strcmp(sz, "probe");
    remove(p.c_str()); remove(q.c_str());
    double freeMB = -1;
#ifndef _WIN32
    struct statvfs v; if (statvfs(dir.c_str(), &v) == 0) freeMB = (double)v.f_bavail * v.f_frsize / MB;
#endif
    say("%s: wrote %u MB in %.0f ms (%.1f MB/s); flushed and closed in %.0f ms; read back in %.0f ms (%.1f MB/s, %u MB read); every byte right: %s",
        dir.c_str(), (unsigned)N, w, N * 1000.0 / std::max(1.0, w), fl, r, N * 1000.0 / std::max(1.0, r), (unsigned)(rd / MB), f && bad == 0 && rd == N * MB ? "yes" : "NO");
    say("rename over an existing file: %s; free there: %.0f MB", renOver ? "yes" : "no (the cache will remove, then rename)", freeMB);
    done = 1;
}
static void start() {
#ifdef FCF_GFX_XSDK
    // (where the XEX runs from first, then the hard disk by its device path: xsdk names only game:, docs/scope/54)
    std::vector<std::string> roots = { "game:\\", "\\Device\\Harddisk0\\Partition1\\" };
    std::thread([roots] { run(roots, "\\"); }).detach();
#else
    if (!cli) return;
    std::string sp = savePath(); size_t k = sp.find_last_of("/\\"); std::string root = k == std::string::npos ? "./" : sp.substr(0, k + 1);
    run({ root }, "/");   // (on the PC in place: the tests read the result straight after)
#endif
}
}  // namespace driveprobe
