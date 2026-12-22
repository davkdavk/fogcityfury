// saves.h - where the save file is kept
// 6.0 out of game.cpp, word for word. Part of the one translation unit: it uses what is included above it (docs/MODULES.md).
#pragma once
#ifdef __ANDROID__
// the app's own private folder: no permission needed, removed when the app is uninstalled
static std::string savePath() { const char* h = plat::internalStorage(); return std::string(h ? h : ".") + "/fogcityfury.sav"; }
#elif defined(_WIN32)
static std::string savePath() { const char* h = getenv("APPDATA"); if (!h) h = getenv("USERPROFILE"); return std::string(h ? h : ".") + "\\fogcityfury.sav"; }
// ask laptops with two GPUs for the fast one
extern "C" { __declspec(dllexport) unsigned long NvOptimusEnablement = 1; __declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1; }
#else
static std::string savePath() { const char* h = getenv("HOME"); return std::string(h ? h : ".") + "/.fogcityfury.sav"; }
#endif
