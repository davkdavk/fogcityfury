// xp.h - your level's points (rules: settings.h level()), kept in the file the career had beside the save. 6.6 the career and the championship are gone (the user: "Get
// rid of the career mode and the "Champ" mode as it's not needed"); the campaign has the races, the parts and the points.
#pragma once
namespace xps {
static std::string path() { std::string p = savePath(); return p.substr(0, p.size() - 3) + "career"; }
static void load() {
#ifndef FCF_GFX_XSDK
    if (noSave) return; FILE* f = fopen(path().c_str(), "r"); if (!f) return; 
    int x = 0; if (fscanf(f, " xp %d", &x) == 1) xp = std::max(0, x);   // (2.9.8.3 levelling up)
    fclose(f);
#endif
}
static void save() {
#ifndef FCF_GFX_XSDK
    if (noSave) return; FILE* f = fopen(path().c_str(), "w"); if (!f) return; fprintf(f, "xp %d\n", xp);
    fclose(f);
#endif
}
static void loadOnce() { static bool loaded = false; if (!loaded) { loaded = true; load(); } }   // (startGame)
}   // namespace xps
