// tracks_dir.h - where your own tracks are kept
// 6.0 out of game.cpp, word for word. Part of the one translation unit: it uses what is included above it (docs/MODULES.md).
#pragma once
static std::string tracksDirOverride; static bool navWalkPending = false;
static std::string tracksDir() {
    if (!tracksDirOverride.empty()) return tracksDirOverride;
#if defined(FCF_GFX_XSDK)
    return ".";   // (2.9.9.21 the 360: beside its save file, no folder of their own: trackfile.h)
#elif defined(__ANDROID__)
    const char* h = plat::internalStorage(); return std::string(h ? h : ".") + "/tracks";
#elif defined(_WIN32)
    const char* h = getenv("APPDATA"); if (!h) h = getenv("USERPROFILE"); std::string d = std::string(h ? h : ".") + "\\fogcityfury"; trackMkdir(d); return d + "\\tracks";
#else
    const char* h = getenv("HOME"); std::string d = std::string(h ? h : ".") + "/.fogcityfury"; trackMkdir(d); return d + "/tracks";
#endif
}
