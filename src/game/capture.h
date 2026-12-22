// capture.h - F12: a frame saved with all it takes to draw it again; and the cars' meshes built
// 6.0 out of game.cpp, word for word. Part of the one translation unit: it uses what is included above it (docs/MODULES.md).
#pragma once
static void doCapture(int fw, int fh) {
#ifdef __ANDROID__
    const char* base = plat::externalStorage(); if (!base) base = plat::internalStorage(); std::string dir = std::string(base ? base : ".") + "/captures";
#else
    std::string sp = savePath(); size_t cut = sp.find_last_of("/\\"); std::string dir = (cut == std::string::npos ? std::string(".") : sp.substr(0, cut)) + "/fcf-captures";
#endif
    trackMkdir(dir);
    time_t now = time(nullptr); struct tm tmv; char stamp[32];
#ifdef _WIN32
    localtime_s(&tmv, &now);
#else
    localtime_r(&now, &tmv);
#endif
    strftime(stamp, sizeof stamp, "%Y%m%d-%H%M%S", &tmv); capsMade++;
    std::string name = dir + "/fcf-" + stamp + "-" + std::to_string(capsMade), bmp = name + ".bmp", txt = name + ".txt";
    gfx::finish(); writeBMP(bmp.c_str(), fw, fh);
    FILE* f = fopen(txt.c_str(), "w"); if (!f) { say("COULD NOT SAVE THE CAPTURE", SAY_WARN, 3); return; }
    int t = W.id; std::string trk = t >= 0 && t < NTRACKS ? "--track " + std::to_string(t) : "--trackfile \"" + (t >= 0 && t < (int)TRACKS.size() ? TRACKS[t].file : std::string()) + "\"";
    fprintf(f, "# Fog City Fury capture: %s\n", stamp);
    fprintf(f, "args: %s --state 3 --mode %d --weather %d --rt %d --detail %d --size %d %d --cam %.2f %.2f %.2f %.2f %.2f %.2f%s\n", trk.c_str(), selMode, weather, rt::active() ? rt::preset() : 0, optDetail, fw, fh,
            capEye.x, capEye.y, capEye.z, capTgt.x, capTgt.y, capTgt.z, me.on ? " --onfoot" : "");
    fprintf(f, "player: %.2f %.2f %.2f yaw %.3f  ski %d %.2f %.2f %.2f yaw %.3f  onfoot %d %.2f %.2f %.2f  cammode %d  rtAvail %d\n", player.pos.x, player.pos.y, player.pos.z, player.yaw,
            (int)jet::isRiding(), jet::mine.pos.x, jet::mine.pos.y, jet::mine.pos.z, jet::mine.yaw, (int)me.on, me.pos.x, me.pos.y, me.pos.z, camMode, (int)rt::available());
    fprintf(f, "report: "); printJSON(f); fclose(f);
    char m[96]; snprintf(m, sizeof m, "CAPTURE SAVED: FCF-%s-%d", stamp, capsMade); say(m, SAY_COOL, 3);
    fprintf(stderr, "capture: %s\n", txt.c_str());
}
// 3.6.10.5 the cars' meshes and the wheel, for the DETAIL in force (cars.h carFine: HIGH builds them finer, glass lamps)
static void buildCarMeshes() {
    carFine = detailHigh();
    for (int t = 0; t < NCARS; t++) {
        MB m;
        if (const CarModel* cm = carModel(t)) {   // made in Blender: its body, its wheel (both sides) and its shading
            modelMesh(m, cm->bodyV, cm->bodyNV, cm->bodyI, cm->bodyNI, cm->scale, false);
            for (int s = 0; s < 2; s++) { MB w; modelMesh(w, cm->wheelV, cm->wheelNV, cm->wheelI, cm->wheelNI, 1.0f, s == 1); carWheel[t][s].upload(w); }
            if (!carTex[t]) modelTexture(carTex[t], *cm);
        } else buildCar(t, m);
        carMesh[t].upload(m);
    }
    { MB m; buildWheel(m); wheelMesh.upload(m); }
}   // (3.6.10.54 out of the #else below: inside it the web build had none, and has not linked since 3.6.10.5)
